// d3d_texture.c - guest textures and render targets as GL objects.
//
// Render targets: a surface (or texture memory) the game draws into is a GL texture
// (RGBA8, or DEPTH24_STENCIL8 for depth formats) keyed by physical address, width and
// height, attached to an FBO. When the same memory is bound as a texture (post effects,
// the back buffer drawn into the frame buffer) the render target's GL texture is used,
// unless the CPU wrote that memory since (its hash changed): then memory wins again.
// LockRect reads a drawn target back into guest memory (swizzled if its format is).
// Render scale: a target's GL texture is g_d3d_scale times its size (d3d_internal.h);
// what goes between GL and guest memory is converted at the boundary (put_pixels,
// d3d_rt_readback).
//
// Textures: keyed by (physical address, Format, Size); the guest memory is hashed once per
// frame while a texture is in use and re-uploaded when it changed (the game writes texture
// memory with the CPU: movies, fonts, generated textures). DXT goes to GL as S3TC; other
// formats are converted to BGRA8 (chupathingy/xbox_texels.c).
#include "d3d_internal.h"
#include "settings.h"
#include "shaders/shaders.h"

#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#endif

// ---- render targets --------------------------------------------------------------------------
#define MAX_RT 256
typedef struct {
    RtEntry e;
    bool used;
    u64 mem_hash;          // guest memory when last drawn into (CPU writes since: memory wins)
    u64 hash_frame;        // frame the hash was taken in (+1; 0 never)
    u64 bind_check_frame;  // frame (+1) of the last check when bound as a texture
    u64 draws;             // draws into it (as a target)
    GLuint as_colour;      // a depth target as A8R8G8B8 (depth_as_colour)
    u64 as_colour_frame, as_colour_draws;
    u64 seq;               // g_seq of the last draw into it (the newest of aliased views wins)
    GLuint mips;           // level 0 of a mipmapped texture: the whole chain (mip_chain)
    u32 mip_levels;
    u64 mip_frame, mip_sig;
    GLuint cube;           // face 0 of a cube texture: the six faces (cube_from_faces)
    u32 cube_size;
    u64 cube_sig;
} RtSlot;
static RtSlot g_rt[MAX_RT];

typedef struct {
    GLuint color, depth, fbo;
} FboEntry;
#define MAX_FBO 64
static FboEntry g_fbo[MAX_FBO];
static int g_fbo_n;
static bool g_target_dirty = true;
static RtSlot* g_bound_c;   // the slots of the bound colour / depth target
static RtSlot* g_bound_z;

static u32 rt_bytes(const RtEntry* e) {
    xt_desc d;
    (void)d;
    return e->pitch * e->height;
}

// The size in memory of a surface or texture level 0.
static void surface_desc(u32 res, xt_desc* d) { xt_describe(rd32(res + XB_RES_FORMAT), rd32(res + XB_RES_SIZE), d); }

static void rt_upload_from_memory(RtEntry* e);

u32 g_d3d_scale = 1;

// Guest pixels (w x h, BGRA words) into `level` of `tex` (`face`: GL_TEXTURE_2D or a cube
// face) whose size is dw x dh: directly when the sizes agree, otherwise (render scale)
// through a scratch texture blitted with GL_NEAREST, i.e. each pixel replicated.
static GLuint g_up_tex, g_up_fbo[2];

static void put_pixels(GLenum face, GLuint tex, GLint level, u32 dw, u32 dh, const u32* px, u32 w, u32 h) {
    glActiveTexture(D3D_SCRATCH_UNIT);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    if (dw == w && dh == h) {
        glBindTexture(face == GL_TEXTURE_2D ? GL_TEXTURE_2D : GL_TEXTURE_CUBE_MAP, tex);
        glTexSubImage2D(face, level, 0, 0, (GLsizei)w, (GLsizei)h, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, px);
        return;
    }
    if (!g_up_tex) {
        glGenTextures(1, &g_up_tex);
        glGenFramebuffers(2, g_up_fbo);
    }
    glBindTexture(GL_TEXTURE_2D, g_up_tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, (GLsizei)w, (GLsizei)h, 0, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, px);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, g_up_fbo[0]);
    glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, g_up_tex, 0);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, g_up_fbo[1]);
    glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, face, tex, level);
    glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glBlitFramebuffer(0, 0, (GLint)w, (GLint)h, 0, 0, (GLint)dw, (GLint)dh, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, 0, 0);
    g_target_dirty = true;   // the framebuffer bindings changed
}

static RtSlot* rt_lookup(u32 gpu, u32 w, u32 h, bool depth) {
    for (int i = 0; i < MAX_RT; i++)
        if (g_rt[i].used && g_rt[i].e.gpu == gpu && g_rt[i].e.width == w && g_rt[i].e.height == h &&
            g_rt[i].e.depth == depth)
            return &g_rt[i];
    return NULL;
}

RtEntry* d3d_rt_find(u32 gpu, u32 w, u32 h, bool depth) {
    RtSlot* s = rt_lookup(gpu, w, h, depth);
    return s ? &s->e : NULL;
}

static void fbo_forget_tex(GLuint tex) {
    for (int i = 0; i < g_fbo_n; i++)
        if (g_fbo[i].color == tex || g_fbo[i].depth == tex) {
            glDeleteFramebuffers(1, &g_fbo[i].fbo);
            g_fbo[i] = g_fbo[--g_fbo_n];
            i--;
        }
}

static RtSlot* rt_create(u32 gpu, const xt_desc* d) {
    int free_i = -1;
    u64 oldest = ~0ull;
    int oldest_i = 0;
    for (int i = 0; i < MAX_RT; i++) {
        if (!g_rt[i].used) {
            free_i = i;
            break;
        }
        if (g_rt[i].e.last_used < oldest) {
            oldest = g_rt[i].e.last_used;
            oldest_i = i;
        }
    }
    if (free_i < 0) {
        free_i = oldest_i;
        fbo_forget_tex(g_rt[free_i].e.tex);
        glDeleteTextures(1, &g_rt[free_i].e.tex);
        if (g_rt[free_i].as_colour) glDeleteTextures(1, &g_rt[free_i].as_colour);
        if (g_rt[free_i].mips) glDeleteTextures(1, &g_rt[free_i].mips);
        if (g_rt[free_i].cube) glDeleteTextures(1, &g_rt[free_i].cube);
        if (g_bound_c == &g_rt[free_i] || g_bound_z == &g_rt[free_i]) g_target_dirty = true;
        pon_log_once("d3d-rt-evict", "d3d: more than %d render targets: evicting the oldest", MAX_RT);
    }
    RtSlot* s = &g_rt[free_i];
    memset(s, 0, sizeof *s);
    s->used = true;
    RtEntry* e = &s->e;
    e->gpu = gpu;
    e->width = d->width;
    e->height = d->height;
    e->sw = d->width * g_d3d_scale;
    e->sh = d->height * g_d3d_scale;
    e->format = d->format;
    e->pitch = d->linear ? d->pitch : d->width * d->bytes;
    e->depth = d->depth_format;
    e->linear = d->linear;
    e->last_used = g_d3d.frame;
    glGenTextures(1, &e->tex);
    glActiveTexture(D3D_SCRATCH_UNIT);
    glBindTexture(GL_TEXTURE_2D, e->tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    if (e->depth) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH24_STENCIL8, (GLsizei)e->sw, (GLsizei)e->sh, 0, GL_DEPTH_STENCIL,
                     GL_UNSIGNED_INT_24_8, NULL);
    } else {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, (GLsizei)e->sw, (GLsizei)e->sh, 0, GL_BGRA,
                     GL_UNSIGNED_INT_8_8_8_8_REV, NULL);
        rt_upload_from_memory(e);
    }
    pon_log("d3d", "render target %ux%u format 0x%02X at 0x%08X (%s)", e->width, e->height, e->format, gpu,
            e->depth ? "depth" : "colour");
    return s;
}

// A colour target's GL texture from guest memory (made, or the CPU wrote it).
static void rt_upload_from_memory(RtEntry* e) {
    if (e->depth) return;
    xt_desc d;
    memset(&d, 0, sizeof d);
    d.format = e->format;
    bool linear;
    xt_format_info(e->format, &d.kind, &d.bytes, &linear);
    d.width = e->width;
    d.height = e->height;
    d.depth = 1;
    d.levels = 1;
    d.linear = e->linear;
    d.pitch = e->pitch;
    u32* px = malloc((size_t)e->width * e->height * 4);
    if (!px) return;
    xt_decode_level(&d, 0, gptr(xb_cpu(e->gpu)), px);
    put_pixels(GL_TEXTURE_2D, e->tex, 0, e->sw, e->sh, px, e->width, e->height);
    free(px);
}

RtEntry* d3d_rt_for_surface(u32 surface) {
    if (!surface) return NULL;
    xt_desc d;
    surface_desc(surface, &d);
    u32 gpu = xb_gpu(rd32(surface + XB_RES_DATA));
    RtSlot* s = rt_lookup(gpu, d.width, d.height, d.depth_format);
    if (!s) s = rt_create(gpu, &d);
    s->e.last_used = g_d3d.frame;
    return &s->e;
}

GLuint d3d_surface_texture(u32 surface, u32* w, u32* h) {
    RtEntry* e = d3d_rt_for_surface(surface);
    if (!e) return 0;
    *w = e->sw;
    *h = e->sh;
    return e->tex;
}

void d3d_targets_invalidate(void) { g_target_dirty = true; }

static GLuint fbo_get(GLuint color, GLuint depth) {
    for (int i = 0; i < g_fbo_n; i++)
        if (g_fbo[i].color == color && g_fbo[i].depth == depth) return g_fbo[i].fbo;
    if (g_fbo_n == MAX_FBO) {
        glDeleteFramebuffers(1, &g_fbo[0].fbo);
        g_fbo[0] = g_fbo[--g_fbo_n];
    }
    GLuint fbo;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    if (color) glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color, 0);
    if (depth) glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_TEXTURE_2D, depth, 0);
    if (color) {
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        glReadBuffer(GL_COLOR_ATTACHMENT0);
    } else {
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
    }
    GLenum st = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (st != GL_FRAMEBUFFER_COMPLETE) pon_log_once("d3d-fbo", "d3d: framebuffer incomplete (0x%X)", st);
    g_fbo[g_fbo_n++] = (FboEntry){color, depth, fbo};
    return fbo;
}

// Records the guest memory hash of a target drawn into this frame (once per frame).
static void rt_note_drawn(RtEntry* e) {
    RtSlot* s = (RtSlot*)((char*)e - offsetof(RtSlot, e));
    if (s->hash_frame != g_d3d.frame + 1) {
        s->mem_hash = d3d_hash(gptr(xb_cpu(e->gpu)), rt_bytes(e));
        s->hash_frame = g_d3d.frame + 1;
    }
    e->rendered = true;
    e->last_used = g_d3d.frame;
}

// A draw or clear into the bound target(s) (keeps derived textures current).
static u64 g_seq;
void d3d_target_drawn(void) {
    g_seq++;
    if (g_bound_c) {
        g_bound_c->draws++;
        g_bound_c->seq = g_seq;
    }
    if (g_bound_z) {
        g_bound_z->draws++;
        g_bound_z->seq = g_seq;
    }
}

// Depth memory drawn into through a colour view (MG_Display's DownsampleFramebufferQuarter
// copies the depth buffer, read as A8R8G8B8, into the quarter-size depth buffer's memory
// through an A8R8G8B8 surface over it) and then used as a depth buffer: the colour bytes
// become depth again (d24 = A << 16 | R << 8 | G).
static GLuint g_cd_prog, g_cd_fbo, g_cd_vao;

static void colour_to_depth(RtSlot* c, RtSlot* z) {
    if (!g_cd_prog) {
        static const char* vs = "#version 410 core\n"
                                "void main() {\n"
                                "  vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);\n"
                                "  gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);\n"
                                "}\n";
        static const char* fs = "#version 410 core\n"
                                "uniform sampler2D colour;\n"
                                "void main() {\n"
                                "  vec4 c = texelFetch(colour, ivec2(gl_FragCoord.xy), 0) * 255.0 + 0.5;\n"
                                "  uint z = (uint(c.a) << 16) | (uint(c.r) << 8) | uint(c.g);\n"
                                "  gl_FragDepth = float(z) / 16777215.0;\n"
                                "}\n";
        GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(v, 1, &vs, NULL);
        glCompileShader(v);
        glShaderSource(f, 1, &fs, NULL);
        glCompileShader(f);
        g_cd_prog = glCreateProgram();
        glAttachShader(g_cd_prog, v);
        glAttachShader(g_cd_prog, f);
        glLinkProgram(g_cd_prog);
        glGenFramebuffers(1, &g_cd_fbo);
        glGenVertexArrays(1, &g_cd_vao);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, g_cd_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_TEXTURE_2D, z->e.tex, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glViewport(0, 0, (GLsizei)z->e.sw, (GLsizei)z->e.sh);
    glDepthRange(0.0, 1.0);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_ALWAYS);
    glDepthMask(GL_TRUE);
    glUseProgram(g_cd_prog);
    glActiveTexture(D3D_SCRATCH_UNIT);
    glBindTexture(GL_TEXTURE_2D, c->e.tex);
    glBindSampler(D3D_SCRATCH_UNIT - GL_TEXTURE0, 0);
    glUniform1i(glGetUniformLocation(g_cd_prog, "colour"), D3D_SCRATCH_UNIT - GL_TEXTURE0);
    glBindVertexArray(g_cd_vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    z->seq = c->seq;
    z->e.rendered = true;
    z->draws++;
    pon_log_once("d3d-colour-to-depth", "d3d: depth memory drawn through a colour view used as depth again");
}

static u32 g_bound_w, g_bound_h;

bool d3d_bind_target(u32* w, u32* h) {
    if (!g_target_dirty) {
        *w = g_bound_w;
        *h = g_bound_h;
        return g_bound_w != 0;
    }
    RtEntry* c = d3d_rt_for_surface(g_d3d.rt);
    RtEntry* z = d3d_rt_for_surface(g_d3d.ds);
    if (c && c->depth) {
        // A depth surface as the colour target (depth-only passes): draw depth only.
        if (!z) z = c;
        c = NULL;
    }
    if (z && !z->depth) {
        pon_log_once("d3d-ds-colour", "d3d: a colour surface as the depth buffer: ignored");
        z = NULL;
    }
    if (!c && !z) {
        g_bound_w = g_bound_h = 0;
        *w = *h = 0;
        return false;
    }
    if (z) {
        RtSlot* zs = (RtSlot*)((char*)z - offsetof(RtSlot, e));
        RtSlot* cv = rt_lookup(z->gpu, z->width, z->height, false);
        if (cv && cv->e.rendered && cv->seq > zs->seq) colour_to_depth(cv, zs);
    }
    GLuint fbo = fbo_get(c ? c->tex : 0, z ? z->tex : 0);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    if (c) rt_note_drawn(c);
    if (z) rt_note_drawn(z);
    g_bound_c = c ? (RtSlot*)((char*)c - offsetof(RtSlot, e)) : NULL;
    g_bound_z = z ? (RtSlot*)((char*)z - offsetof(RtSlot, e)) : NULL;
    g_bound_w = c ? c->width : z->width;
    g_bound_h = c ? c->height : z->height;
    g_target_dirty = false;
    *w = g_bound_w;
    *h = g_bound_h;
    return true;
}

// The picture of a target drawn into, written to guest memory in the surface's layout.
void d3d_rt_readback(u32 gpu, u32 width, u32 height) {
    for (int i = 0; i < MAX_RT; i++) {
        RtSlot* s = &g_rt[i];
        if (!s->used || s->e.gpu != gpu || !s->e.rendered || s->e.depth) continue;
        if (width && (s->e.width != width || s->e.height != height)) continue;
        RtEntry* e = &s->e;
        u32* px = malloc((size_t)e->sw * e->sh * 4);
        if (!px) return;
        glActiveTexture(D3D_SCRATCH_UNIT);
        glBindTexture(GL_TEXTURE_2D, e->tex);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glGetTexImage(GL_TEXTURE_2D, 0, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, px);
        if (e->sw != e->width || e->sh != e->height) {
            // render scale: each guest pixel is the average of its sx x sy block
            u32 sx = e->sw / e->width, sy = e->sh / e->height, n = sx * sy;
            for (u32 y = 0; y < e->height; y++)
                for (u32 x = 0; x < e->width; x++) {
                    u32 sum[4] = {0, 0, 0, 0};
                    for (u32 j = 0; j < sy; j++)
                        for (u32 i = 0; i < sx; i++) {
                            u32 v = px[(size_t)(y * sy + j) * e->sw + x * sx + i];
                            for (int c = 0; c < 4; c++) sum[c] += (v >> (8 * c)) & 0xFF;
                        }
                    u32 o = 0;
                    for (int c = 0; c < 4; c++) o |= ((sum[c] + n / 2) / n) << (8 * c);
                    px[(size_t)y * e->width + x] = o;   // never ahead of what is still to be read
                }
        }
        u8* mem = gptr(xb_cpu(e->gpu));
        u32 kind, bytes;
        bool linear;
        xt_format_info(e->format, &kind, &bytes, &linear);
        if (kind == XT_A8R8G8B8 || kind == XT_X8R8G8B8) {
            if (e->linear) {
                for (u32 y = 0; y < e->height; y++) memcpy(mem + y * e->pitch, px + y * e->width, e->width * 4);
            } else {
                xt_swizzle_rect((const u8*)px, e->width * 4, 0, 0, e->width, e->height, mem, e->width, e->height, 0,
                                0, 4);
            }
        } else {
            pon_log_once("d3d-readback-fmt", "d3d: reading back a render target of format 0x%X is not implemented",
                         e->format);
        }
        free(px);
        s->mem_hash = d3d_hash(mem, rt_bytes(e));
        s->hash_frame = g_d3d.frame + 1;
        // Memory and GL agree now; with a render scale the GL texture stays the picture
        // (sharper than memory) until the CPU writes the memory (the hash check at binding).
        if (e->sw == e->width && e->sh == e->height) e->rendered = false;
        return;
    }
}

// ---- textures -------------------------------------------------------------------------------
typedef struct TexEntry {
    struct TexEntry* next;
    u32 gpu, fmt_word, size_word;
    xt_desc desc;
    GLuint tex;
    GLenum target;
    u64 hash;
    u32 bytes;
    u64 checked;   // frame + 1 of the last hash check
    u64 used;
    bool valid;
} TexEntry;

#define TEX_BUCKETS 4096
static TexEntry* g_tex[TEX_BUCKETS];
static u32 g_tex_count, g_uploads_frame, g_upload_bytes_frame, g_hashed_bytes_frame;
static GLuint g_sampler[4];
static GLuint g_white;

static u32 tex_bucket(u32 gpu, u32 fw, u32 sw) { return ((gpu >> 5) ^ (fw * 2654435761u) ^ (sw * 40503u)) % TEX_BUCKETS; }

static GLenum gl_compressed_format(u32 kind) {
    switch (kind) {
    case XT_DXT1: return GL_COMPRESSED_RGBA_S3TC_DXT1_EXT;
    case XT_DXT3: return GL_COMPRESSED_RGBA_S3TC_DXT3_EXT;
    default: return GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
    }
}

static void tex_upload(TexEntry* t) {
    const xt_desc* d = &t->desc;
    const u8* base = gptr(xb_cpu(t->gpu));
    u32 faces = d->cube ? 6 : 1;
    u32 face_size = xt_face_size(d);
    glActiveTexture(D3D_SCRATCH_UNIT);
    glBindTexture(t->target, t->tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glTexParameteri(t->target, GL_TEXTURE_BASE_LEVEL, 0);
    glTexParameteri(t->target, GL_TEXTURE_MAX_LEVEL, (GLint)d->levels - 1);
    u32* conv = NULL;
    if (!d->compressed) conv = malloc((size_t)d->width * d->height * 4);
    for (u32 f = 0; f < faces; f++) {
        GLenum target = d->cube ? GL_TEXTURE_CUBE_MAP_POSITIVE_X + f : GL_TEXTURE_2D;
        for (u32 l = 0; l < d->levels; l++) {
            const u8* src = base + f * face_size + xt_level_offset(d, l);
            GLsizei w = (GLsizei)xt_level_dim(d->width, l), h = (GLsizei)xt_level_dim(d->height, l);
            if (d->compressed) {
                glCompressedTexImage2D(target, (GLint)l, gl_compressed_format(d->kind), w, h, 0,
                                       (GLsizei)xt_level_bytes(d, l), src);
            } else if (conv) {
                xt_decode_level(d, l, src, conv);
                glTexImage2D(target, (GLint)l, GL_RGBA8, w, h, 0, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, conv);
            }
        }
    }
    free(conv);
    g_uploads_frame++;
    g_upload_bytes_frame += t->bytes;
}

static TexEntry* tex_get(u32 res, const xt_desc* d) {
    u32 gpu = xb_gpu(rd32(res + XB_RES_DATA)), fw = rd32(res + XB_RES_FORMAT), sw = rd32(res + XB_RES_SIZE);
    if ((rd32(res) & XB_COMMON_TYPE_MASK) == XB_TYPE_SURFACE) fw &= ~0xF0000u;   // a surface: one level
    u32 b = tex_bucket(gpu, fw, sw);
    TexEntry* t;
    for (t = g_tex[b]; t; t = t->next)
        if (t->gpu == gpu && t->fmt_word == fw && t->size_word == sw) break;
    if (!t) {
        t = calloc(1, sizeof *t);
        t->gpu = gpu;
        t->fmt_word = fw;
        t->size_word = sw;
        t->desc = *d;
        if ((rd32(res) & XB_COMMON_TYPE_MASK) == XB_TYPE_SURFACE) t->desc.levels = 1;
        t->target = d->cube ? GL_TEXTURE_CUBE_MAP : GL_TEXTURE_2D;
        t->bytes = xt_total_size(&t->desc);
        glGenTextures(1, &t->tex);
        t->next = g_tex[b];
        g_tex[b] = t;
        g_tex_count++;
    }
    t->used = g_d3d.frame;
    if (t->checked != g_d3d.frame + 1) {
        t->checked = g_d3d.frame + 1;
        u64 h = d3d_hash(gptr(xb_cpu(gpu)), t->bytes);
        g_hashed_bytes_frame += t->bytes;
        if (!t->valid || h != t->hash) {
            t->hash = h;
            t->valid = true;
            tex_upload(t);
        }
    }
    return t;
}

// The CPU is about to write the memory at `gpu` (D3DTexture_LockRect: the game writes movie
// frames and generated textures there and "unlocks" without a D3D call): every texture over
// it is checked again at its next use, even within the same frame.
void d3d_texture_invalidate(u32 gpu) {
    for (u32 b = 0; b < TEX_BUCKETS; b++)
        for (TexEntry* t = g_tex[b]; t; t = t->next)
            if (gpu >= t->gpu && gpu < t->gpu + t->bytes) t->checked = 0;
    for (int i = 0; i < MAX_RT; i++)
        if (g_rt[i].used && gpu >= g_rt[i].e.gpu && gpu < g_rt[i].e.gpu + rt_bytes(&g_rt[i].e))
            g_rt[i].bind_check_frame = 0;
}

// Frees textures not used for a while (their memory is likely something else now).
void d3d_texture_frame_end(void) {
    g_uploads_frame = g_upload_bytes_frame = g_hashed_bytes_frame = 0;
    if (g_d3d.frame % 300) return;
    for (u32 b = 0; b < TEX_BUCKETS; b++)
        for (TexEntry** p = &g_tex[b]; *p;) {
            TexEntry* t = *p;
            if (g_d3d.frame - t->used > 1800) {
                glDeleteTextures(1, &t->tex);
                *p = t->next;
                free(t);
                g_tex_count--;
            } else {
                p = &t->next;
            }
        }
}

void d3d_texture_stats(char* buf, size_t n) {
    int rts = 0;
    for (int i = 0; i < MAX_RT; i++) rts += g_rt[i].used;
    snprintf(buf, n, "%u textures, %d render targets, %d FBOs; this frame %u uploads (%u KB), %u KB hashed",
             g_tex_count, rts, g_fbo_n, g_uploads_frame, g_upload_bytes_frame >> 10, g_hashed_bytes_frame >> 10);
}

// Totals for the soak statistics (port/host/soak/soak.c; takes the renderer lock).
void d3d_soak_totals(u32* textures, u64* tex_bytes, u32* targets, u64* target_bytes, u32* fbos, u32* programs) {
    D3D_ENTER();
    u64 tb = 0, rb = 0;
    u32 nt = 0, nr = 0;
    for (u32 b = 0; b < TEX_BUCKETS; b++)
        for (TexEntry* t = g_tex[b]; t; t = t->next) {
            nt++;
            tb += t->bytes;
        }
    for (int i = 0; i < MAX_RT; i++) {
        if (!g_rt[i].used) continue;
        nr++;
        u64 one = (u64)g_rt[i].e.sw * g_rt[i].e.sh * 4;
        rb += one;
        if (g_rt[i].as_colour) rb += one;
        if (g_rt[i].mips) rb += one + one / 3;
        if (g_rt[i].cube) rb += (u64)g_rt[i].cube_size * g_rt[i].cube_size * 4 * 6;
    }
    unsigned vs, fs, progs;
    pon_shader_cache_counts(&vs, &fs, &progs);
    *textures = nt;
    *tex_bytes = tb;
    *targets = nr;
    *target_bytes = rb;
    *fbos = (u32)g_fbo_n;
    *programs = progs;
    D3D_LEAVE();
}

// ---- samplers -----------------------------------------------------------------------------------
static GLint gl_wrap(u32 a) {
    switch (a) {
    case 1: return GL_REPEAT;
    case 2: return GL_MIRRORED_REPEAT;
    case 3: return GL_CLAMP_TO_EDGE;   // D3DTADDRESS_CLAMP
    case 4: return GL_CLAMP_TO_BORDER;
    case 5: return GL_CLAMP_TO_EDGE;   // CLAMPTOEDGE
    default: return GL_REPEAT;
    }
}

static void sampler_apply(int stage, bool mipmaps) {
    if (!g_sampler[stage]) glGenSamplers(1, &g_sampler[stage]);
    GLuint s = g_sampler[stage];
    const u32* t = g_d3d.tss[stage];
    glSamplerParameteri(s, GL_TEXTURE_WRAP_S, gl_wrap(t[XTSS_ADDRESSU]));
    glSamplerParameteri(s, GL_TEXTURE_WRAP_T, gl_wrap(t[XTSS_ADDRESSV]));
    glSamplerParameteri(s, GL_TEXTURE_WRAP_R, gl_wrap(t[XTSS_ADDRESSW]));
    bool mag_lin = t[XTSS_MAGFILTER] >= 2, min_lin = t[XTSS_MINFILTER] >= 2;
    u32 mip = mipmaps ? t[XTSS_MIPFILTER] : 0;
    glSamplerParameteri(s, GL_TEXTURE_MAG_FILTER, mag_lin ? GL_LINEAR : GL_NEAREST);
    GLint minf;
    if (mip == 0) minf = min_lin ? GL_LINEAR : GL_NEAREST;
    else if (mip == 1) minf = min_lin ? GL_LINEAR_MIPMAP_NEAREST : GL_NEAREST_MIPMAP_NEAREST;
    else minf = min_lin ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_LINEAR;
    glSamplerParameteri(s, GL_TEXTURE_MIN_FILTER, minf);
    glSamplerParameterf(s, GL_TEXTURE_LOD_BIAS, u2f(t[XTSS_MIPMAPLODBIAS]));
    glSamplerParameterf(s, GL_TEXTURE_MIN_LOD, (float)t[XTSS_MAXMIPLEVEL]);
    float aniso = (t[XTSS_MINFILTER] == 3 || t[XTSS_MAGFILTER] == 3) ? (float)(t[XTSS_MAXANISOTROPY] ? t[XTSS_MAXANISOTROPY] : 1) : 1.0f;
    glSamplerParameterf(s, GL_TEXTURE_MAX_ANISOTROPY_EXT, aniso);
    u32 bc = t[XTSS_BORDERCOLOR];
    float border[4] = {((bc >> 16) & 0xFF) / 255.0f, ((bc >> 8) & 0xFF) / 255.0f, (bc & 0xFF) / 255.0f, (bc >> 24) / 255.0f};
    glSamplerParameterfv(s, GL_TEXTURE_BORDER_COLOR, border);
    glBindSampler((GLuint)stage, s);
}

static void bind_white(int stage) {
    if (!g_white) {
        glActiveTexture(D3D_SCRATCH_UNIT);
        glGenTextures(1, &g_white);
        glBindTexture(GL_TEXTURE_2D, g_white);
        u32 px = 0xFFFFFFFFu;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, &px);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    }
    glActiveTexture(GL_TEXTURE0 + stage);
    glBindTexture(GL_TEXTURE_2D, g_white);
    glBindSampler((GLuint)stage, 0);
}

// A depth target read as a colour texture (the game's depth of field reads its depth
// buffer as A8R8G8B8 through a remapped header): the D24S8 words in the Xbox's byte order,
// A = depth bits 23..16, R = 15..8, G = 7..0, B = stencil (not available: 0).
static GLuint g_dc_prog, g_dc_fbo, g_dc_vao;

static GLuint depth_as_colour(RtSlot* z) {
    glActiveTexture(D3D_SCRATCH_UNIT);
    if (!z->as_colour) {
        glGenTextures(1, &z->as_colour);
        glBindTexture(GL_TEXTURE_2D, z->as_colour);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, (GLsizei)z->e.sw, (GLsizei)z->e.sh, 0, GL_BGRA,
                     GL_UNSIGNED_INT_8_8_8_8_REV, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    }
    if (z->as_colour_frame == g_d3d.frame + 1 && z->as_colour_draws == z->draws) return z->as_colour;
    if (!g_dc_prog) {
        static const char* vs = "#version 410 core\n"
                                "void main() {\n"
                                "  vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);\n"
                                "  gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);\n"
                                "}\n";
        static const char* fs = "#version 410 core\n"
                                "uniform sampler2D depth;\n"
                                "out vec4 color;\n"
                                "void main() {\n"
                                "  float d = texelFetch(depth, ivec2(gl_FragCoord.xy), 0).r;\n"
                                "  uint z = uint(clamp(d, 0.0, 1.0) * 16777215.0 + 0.5);\n"
                                "  color = vec4(float((z >> 8) & 255u), float(z & 255u), 0.0, float(z >> 16)) / 255.0;\n"
                                "}\n";
        GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(v, 1, &vs, NULL);
        glCompileShader(v);
        glShaderSource(f, 1, &fs, NULL);
        glCompileShader(f);
        g_dc_prog = glCreateProgram();
        glAttachShader(g_dc_prog, v);
        glAttachShader(g_dc_prog, f);
        glBindFragDataLocation(g_dc_prog, 0, "color");
        glLinkProgram(g_dc_prog);
        glGenFramebuffers(1, &g_dc_fbo);
        glGenVertexArrays(1, &g_dc_vao);
    }
    GLint prev_prog = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &prev_prog);
    glBindFramebuffer(GL_FRAMEBUFFER, g_dc_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, z->as_colour, 0);
    glViewport(0, 0, (GLsizei)z->e.sw, (GLsizei)z->e.sh);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glUseProgram(g_dc_prog);
    glActiveTexture(D3D_SCRATCH_UNIT);
    glBindTexture(GL_TEXTURE_2D, z->e.tex);
    glBindSampler(D3D_SCRATCH_UNIT - GL_TEXTURE0, 0);
    glUniform1i(glGetUniformLocation(g_dc_prog, "depth"), D3D_SCRATCH_UNIT - GL_TEXTURE0);
    glBindVertexArray(g_dc_vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glUseProgram((GLuint)prev_prog);
    z->as_colour_frame = g_d3d.frame + 1;
    z->as_colour_draws = z->draws;
    g_target_dirty = true;   // the draw that asked rebinds its target and state
    return z->as_colour;
}

// A mipmapped texture whose levels the game drew as separate surfaces (sgRenderSurface_Xbox
// makes one per level; GenerateMipmaps draws each from the one above): the levels' render
// targets (or memory, for levels not drawn) blitted into one GL texture, rebuilt when a
// level was drawn into since.
static GLuint g_mip_fbo[2];

// Level l of a GL mip chain whose level 0 is the scaled top level (GL's own rule, which
// differs from "scale x the guest level" once one side of a non-square texture is 1).
static u32 gl_level_dim(u32 guest_dim, u32 l) {
    u32 v = (guest_dim * g_d3d_scale) >> l;
    return v ? v : 1;
}

static GLuint mip_chain(RtSlot* top, const xt_desc* d) {
    u32 levels = d->levels;
    RtSlot* lv[16] = {0};
    u64 sig = 0;
    for (u32 l = 0; l < levels && l < 16; l++) {
        u32 w = xt_level_dim(d->width, l), h = xt_level_dim(d->height, l);
        lv[l] = l == 0 ? top : rt_lookup(top->e.gpu + xt_level_offset(d, l), w, h, false);
        if (lv[l] && lv[l]->e.rendered) sig = sig * 31 + lv[l]->draws + 1;
        else sig = sig * 31;
    }
    if (top->mips && top->mip_levels == levels && top->mip_sig == sig) return top->mips;
    glActiveTexture(D3D_SCRATCH_UNIT);
    if (!top->mips || top->mip_levels != levels) {
        if (!top->mips) glGenTextures(1, &top->mips);
        glBindTexture(GL_TEXTURE_2D, top->mips);
        for (u32 l = 0; l < levels; l++)
            glTexImage2D(GL_TEXTURE_2D, (GLint)l, GL_RGBA8, (GLsizei)gl_level_dim(d->width, l),
                         (GLsizei)gl_level_dim(d->height, l), 0, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, (GLint)levels - 1);
        top->mip_levels = levels;
    }
    if (!g_mip_fbo[0]) glGenFramebuffers(2, g_mip_fbo);
    u32* px = NULL;
    for (u32 l = 0; l < levels; l++) {
        u32 w = xt_level_dim(d->width, l), h = xt_level_dim(d->height, l);
        u32 gw = gl_level_dim(d->width, l), gh = gl_level_dim(d->height, l);
        if (lv[l] && lv[l]->e.rendered) {
            glBindFramebuffer(GL_READ_FRAMEBUFFER, g_mip_fbo[0]);
            glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, lv[l]->e.tex, 0);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, g_mip_fbo[1]);
            glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, top->mips, (GLint)l);
            glDisable(GL_SCISSOR_TEST);
            glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
            glBlitFramebuffer(0, 0, (GLint)lv[l]->e.sw, (GLint)lv[l]->e.sh, 0, 0, (GLint)gw, (GLint)gh,
                              GL_COLOR_BUFFER_BIT, GL_NEAREST);
        } else {
            if (!px) px = malloc((size_t)d->width * d->height * 4);
            if (!px) continue;
            xt_decode_level(d, l, gptr(xb_cpu(top->e.gpu) + xt_level_offset(d, l)), px);
            put_pixels(GL_TEXTURE_2D, top->mips, (GLint)l, gw, gh, px, w, h);
        }
    }
    free(px);
    top->mip_sig = sig;
    top->mip_frame = g_d3d.frame + 1;
    g_target_dirty = true;   // the draw that asked rebinds its target
    return top->mips;
}

// A cube texture whose faces the game drew as separate surfaces (sgTextureCube_Xbox makes
// a texture and a surface per face; the specular cube of the normal-map passes is drawn
// every frame): the faces' targets (or memory, for faces not drawn) copied into one GL
// cube map, level 0 only, rebuilt when a face was drawn into since.
static GLuint cube_from_faces(RtSlot* face0, const xt_desc* d) {
    u32 face_size = xt_face_size(d);
    RtSlot* f[6];
    u64 sig = 0;
    for (u32 i = 0; i < 6; i++) {
        f[i] = i == 0 ? face0 : rt_lookup(face0->e.gpu + i * face_size, d->width, d->height, false);
        sig = sig * 31 + (f[i] && f[i]->e.rendered ? f[i]->draws + 1 : 0);
    }
    u32 edge = d->width * g_d3d_scale;   // the faces' targets are scaled
    if (face0->cube && face0->cube_size == edge && face0->cube_sig == sig) return face0->cube;
    glActiveTexture(D3D_SCRATCH_UNIT);
    if (!face0->cube || face0->cube_size != edge) {
        if (!face0->cube) glGenTextures(1, &face0->cube);
        glBindTexture(GL_TEXTURE_CUBE_MAP, face0->cube);
        for (u32 i = 0; i < 6; i++)
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGBA8, (GLsizei)edge, (GLsizei)edge, 0, GL_BGRA,
                         GL_UNSIGNED_INT_8_8_8_8_REV, NULL);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_BASE_LEVEL, 0);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAX_LEVEL, 0);
        face0->cube_size = edge;
    }
    if (!g_mip_fbo[0]) glGenFramebuffers(2, g_mip_fbo);
    u32* px = NULL;
    for (u32 i = 0; i < 6; i++) {
        if (f[i] && f[i]->e.rendered) {
            glBindFramebuffer(GL_READ_FRAMEBUFFER, g_mip_fbo[0]);
            glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, f[i]->e.tex, 0);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, g_mip_fbo[1]);
            glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_CUBE_MAP_POSITIVE_X + i,
                                   face0->cube, 0);
            glDisable(GL_SCISSOR_TEST);
            glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
            glBlitFramebuffer(0, 0, (GLint)f[i]->e.sw, (GLint)f[i]->e.sh, 0, 0, (GLint)edge, (GLint)edge,
                              GL_COLOR_BUFFER_BIT, GL_NEAREST);
        } else {
            if (!px) px = malloc((size_t)d->width * d->height * 4);
            if (!px) continue;
            xt_decode_level(d, 0, gptr(xb_cpu(face0->e.gpu) + i * face_size), px);
            put_pixels(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, face0->cube, 0, edge, edge, px, d->width, d->height);
        }
    }
    free(px);
    face0->cube_sig = sig;
    g_target_dirty = true;
    return face0->cube;
}

bool d3d_bind_texture(int stage, BoundTexture* out) {
    memset(out, 0, sizeof *out);
    // Uploads below bind on the active unit: make it this stage's.
    glActiveTexture(GL_TEXTURE0 + stage);
    u32 res = g_d3d.tex[stage];
    if (!res) {
        bind_white(stage);
        return false;
    }
    u32 type = rd32(res) & XB_COMMON_TYPE_MASK;
    if (type != XB_TYPE_TEXTURE && type != XB_TYPE_SURFACE) {
        pon_log_once("d3d-tex-type", "d3d: texture stage bound to a resource of type 0x%X", type);
        bind_white(stage);
        return false;
    }
    xt_desc d;
    surface_desc(res, &d);
    u32 gpu = xb_gpu(rd32(res + XB_RES_DATA));
    if (d.depth != 1) pon_log_once("d3d-volume", "d3d: volume textures are not implemented");
    out->width = d.width;
    out->height = d.height;
    out->linear = d.linear;
    out->format = d.format;
    out->levels = type == XB_TYPE_SURFACE ? 1 : d.levels;
    // A cube map whose faces were drawn as render targets.
    if (d.cube && !d.compressed && !d.linear) {
        RtSlot* f0 = rt_lookup(gpu, d.width, d.height, false);
        bool any = false;
        for (u32 i = 0; i < 6 && f0; i++) {
            RtSlot* fi = rt_lookup(gpu + i * xt_face_size(&d), d.width, d.height, false);
            if (fi && fi->e.rendered) any = true;
        }
        if (f0 && any) {
            if (d.levels > 1) pon_log_once("d3d-cube-mips", "d3d: a mipmapped cube map over render targets: level 0 only");
            GLuint tex = cube_from_faces(f0, &d);
            glActiveTexture(GL_TEXTURE0 + stage);
            glBindTexture(GL_TEXTURE_CUBE_MAP, tex);
            out->tex = tex;
            out->target = GL_TEXTURE_CUBE_MAP;
            out->levels = 1;
            sampler_apply(stage, false);
            f0->e.last_used = g_d3d.frame;
            return true;
        }
    }
    // Memory a render target was drawn into: its GL texture, unless the CPU wrote it since.
    if (!d.cube) {
        RtSlot* s = rt_lookup(gpu, d.width, d.height, d.depth_format);
        RtSlot* zs = d.depth_format ? NULL : rt_lookup(gpu, d.width, d.height, true);
        if (zs && zs->e.rendered && (!s || !s->e.rendered || zs->seq > s->seq)) {
            // the depth view was drawn last
            if (d.kind == XT_A8R8G8B8 || d.kind == XT_X8R8G8B8) {
                GLuint tex = depth_as_colour(zs);
                glActiveTexture(GL_TEXTURE0 + stage);
                glBindTexture(GL_TEXTURE_2D, tex);
                out->tex = tex;
                out->target = GL_TEXTURE_2D;
                out->levels = 1;
                sampler_apply(stage, false);
                return true;
            }
            if (zs && zs->e.rendered)
                pon_log_once("d3d-depth-as-colour", "d3d: a depth buffer read as a %ux%u texture of format 0x%X: "
                             "not implemented, memory used", d.width, d.height, d.format);
        }
        if (s && s->e.rendered) {
            if (s->bind_check_frame != g_d3d.frame + 1) {
                s->bind_check_frame = g_d3d.frame + 1;
                u64 h = d3d_hash(gptr(xb_cpu(gpu)), rt_bytes(&s->e));
                if (s->hash_frame && h != s->mem_hash) {
                    // the CPU wrote the memory: it is a texture again
                    rt_upload_from_memory(&s->e);
                    s->e.rendered = false;
                    s->mem_hash = h;
                }
            }
            if (s->e.rendered && out->levels > 1 && !d.linear && !d.compressed) {
                GLuint tex = mip_chain(s, &d);
                glActiveTexture(GL_TEXTURE0 + stage);
                glBindTexture(GL_TEXTURE_2D, tex);
                out->tex = tex;
                out->target = GL_TEXTURE_2D;
                sampler_apply(stage, true);
                s->e.last_used = g_d3d.frame;
                return true;
            }
            if (s->e.rendered) {
                if (out->levels > 1)
                    pon_log_once("d3d-rt-mips", "d3d: a mipmapped texture over a render target: level 0 only");
                glActiveTexture(GL_TEXTURE0 + stage);
                glBindTexture(GL_TEXTURE_2D, s->e.tex);
                out->tex = s->e.tex;
                out->target = GL_TEXTURE_2D;
                out->levels = 1;
                sampler_apply(stage, false);
                s->e.last_used = g_d3d.frame;
                return true;
            }
        }
    }
    TexEntry* t = tex_get(res, &d);
    glActiveTexture(GL_TEXTURE0 + stage);
    glBindTexture(t->target, t->tex);
    out->tex = t->tex;
    out->target = t->target;
    sampler_apply(stage, out->levels > 1);
    return true;
}

// ---- GL init --------------------------------------------------------------------------------------
void d3d_gl_init(void) {
    static bool done;
    if (done) return;
    done = true;
    const char* ver = (const char*)glGetString(GL_VERSION);
    const char* ren = (const char*)glGetString(GL_RENDERER);
    pon_log("d3d", "OpenGL %s on %s", ver ? ver : "?", ren ? ren : "?");
    g_d3d_scale = pon_settings.render_scale >= 1 && pon_settings.render_scale <= 4 ? (u32)pon_settings.render_scale : 1;
    pon_log("d3d", "render scale %u: render targets at %u x their size", g_d3d_scale, g_d3d_scale);
    d3d_draw_init();
}
