// d3d_draw.c - draws and clears: GL state from the D3D render states, vertex streams
// from guest memory into a streaming buffer, Xbox primitive types on GL ones.
//
// Xbox render state values are mostly GL enums already (D3DCMP 0x200.., D3DBLEND 0x300..,
// D3DBLENDOP 0x8006.., D3DSTENCILOP 0x1E00.., D3DFILL 0x1B00.., D3DCULL 0x900/0x901).
// Winding: render target FBOs keep the D3D row order (GL row 0 = D3D row 0), which mirrors
// the screen vertically, so a triangle clockwise on the D3D screen is counter-clockwise for GL.
#include "d3d_internal.h"

#define VB_RING (32u << 20)
#define IB_RING (8u << 20)
static GLuint g_vao, g_vbo, g_ibo;
static u32 g_vbo_off, g_ibo_off;

void d3d_draw_init(void) {
    glGenVertexArrays(1, &g_vao);
    glBindVertexArray(g_vao);
    glGenBuffers(1, &g_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, g_vbo);
    glBufferData(GL_ARRAY_BUFFER, VB_RING, NULL, GL_STREAM_DRAW);
    glGenBuffers(1, &g_ibo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g_ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, IB_RING, NULL, GL_STREAM_DRAW);
    glEnable(GL_PROGRAM_POINT_SIZE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
}

// Appends data to a streaming buffer (bound to `target` here); returns its offset. The
// space is written through an unsynchronized mapping: Apple's GL on Metal turns every
// glBufferSubData into a blit command buffer and stalls once its pool runs out (thousands
// of small draws per frame did). The buffer is only appended to and orphaned when full,
// so the GPU never reads what is being written.
u32 d3d_stream_put(GLenum target, GLuint buf, u32* off, u32 cap, u32 align, const void* data, u32 size) {
    glBindBuffer(target, buf);
    if (size > cap) {
        pon_log_once("d3d-ring", "d3d: %u bytes of vertex data in one draw: too many", size);
        size = cap;
    }
    u32 at = (*off + align - 1) & ~(align - 1);
    if (at + size > cap) {
        glBufferData(target, cap, NULL, GL_STREAM_DRAW);   // orphan
        at = 0;
    }
    void* p = glMapBufferRange(target, at, size ? size : 1,
                               GL_MAP_WRITE_BIT | GL_MAP_UNSYNCHRONIZED_BIT | GL_MAP_INVALIDATE_RANGE_BIT);
    if (p) {
        memcpy(p, data, size);
        glUnmapBuffer(target);
    } else {
        pon_log_once("d3d-map", "d3d: glMapBufferRange failed");
        glBufferSubData(target, at, size, data);
    }
    *off = at + size;
    return at;
}

static u32 ring_put(GLenum target, GLuint buf, u32* off, u32 cap, const void* data, u32 size) {
    return d3d_stream_put(target, buf, off, cap, 64, data, size);
}

// ---- state ---------------------------------------------------------------------------------------
static GLenum gl_cmp(u32 v) { return v >= 0x200 && v <= 0x207 ? v : GL_ALWAYS; }
static GLenum gl_blend(u32 v) {
    switch (v) {
    case 0: case 1: case 0x300: case 0x301: case 0x302: case 0x303: case 0x304: case 0x305: case 0x306: case 0x307:
    case 0x308: case 0x8001: case 0x8002: case 0x8003: case 0x8004:
        return v;
    default:
        pon_log_once("d3d-blend", "d3d: blend factor 0x%X", v);
        return GL_ONE;
    }
}
static GLenum gl_blendop(u32 v) {
    switch (v) {
    case 0x8006: case 0x800A: case 0x800B: case 0x8007: case 0x8008: return v;
    default:
        pon_log_once("d3d-blendop", "d3d: blend op 0x%X (signed variants not implemented)", v);
        return GL_FUNC_ADD;
    }
}
static GLenum gl_stencilop(u32 v) {
    switch (v) {
    case 0: case 0x1E00: case 0x1E01: case 0x1E02: case 0x1E03: case 0x150A: case 0x8507: case 0x8508: return v;
    default: return GL_KEEP;
    }
}

void d3d_apply_state(u32 rt_w, u32 rt_h) {
    const u32* rs = g_d3d.rs;
    const u32 sc = g_d3d_scale;
    // The vertex program writes screen coordinates (guest pixels; the shader divides by the
    // guest size): the GL viewport is the whole target at its GL size; the D3D viewport clips.
    glViewport(0, 0, (GLsizei)(rt_w * sc), (GLsizei)(rt_h * sc));
    XbViewport vp = g_d3d.vp;
    u32 x0 = vp.x < rt_w ? vp.x : rt_w, y0 = vp.y < rt_h ? vp.y : rt_h;
    u32 x1 = vp.x + vp.w < rt_w ? vp.x + vp.w : rt_w, y1 = vp.y + vp.h < rt_h ? vp.y + vp.h : rt_h;
    glEnable(GL_SCISSOR_TEST);
    glScissor((GLint)(x0 * sc), (GLint)(y0 * sc), (GLsizei)((x1 - x0) * sc), (GLsizei)((y1 - y0) * sc));
    // depth
    u32 zenable = rs[XRS_ZENABLE];
    if (zenable) {
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(gl_cmp(rs[XRS_ZFUNC]));
    } else {
        glDisable(GL_DEPTH_TEST);
    }
    glDepthMask(rs[XRS_ZWRITEENABLE] ? GL_TRUE : GL_FALSE);
    float zbias = (float)rs[XRS_ZBIAS];
    if (rs[XRS_SOLIDOFFSETENABLE] || rs[XRS_WIREFRAMEOFFSETENABLE] || rs[XRS_POINTOFFSETENABLE] || zbias != 0.0f) {
        // the slope term is per pixel: N x the pixels, 1/N of the depth slope each
        float slope = rs[XRS_SOLIDOFFSETENABLE] ? u2f(rs[XRS_POLYGONOFFSETZSLOPESCALE]) * (float)sc : 0.0f;
        float units = rs[XRS_SOLIDOFFSETENABLE] ? u2f(rs[XRS_POLYGONOFFSETZOFFSET]) : 0.0f;
        glEnable(GL_POLYGON_OFFSET_FILL);
        glEnable(GL_POLYGON_OFFSET_LINE);
        glEnable(GL_POLYGON_OFFSET_POINT);
        glPolygonOffset(slope, units - zbias);
    } else {
        glDisable(GL_POLYGON_OFFSET_FILL);
        glDisable(GL_POLYGON_OFFSET_LINE);
        glDisable(GL_POLYGON_OFFSET_POINT);
    }
    // stencil
    if (rs[XRS_STENCILENABLE]) {
        glEnable(GL_STENCIL_TEST);
        glStencilFunc(gl_cmp(rs[XRS_STENCILFUNC]), (GLint)rs[XRS_STENCILREF], rs[XRS_STENCILMASK]);
        glStencilOp(gl_stencilop(rs[XRS_STENCILFAIL]), gl_stencilop(rs[XRS_STENCILZFAIL]),
                    gl_stencilop(rs[XRS_STENCILPASS]));
        glStencilMask(rs[XRS_STENCILWRITEMASK]);
    } else {
        glDisable(GL_STENCIL_TEST);
    }
    // blending
    if (rs[XRS_ALPHABLENDENABLE]) {
        glEnable(GL_BLEND);
        glBlendFunc(gl_blend(rs[XRS_SRCBLEND]), gl_blend(rs[XRS_DESTBLEND]));
        glBlendEquation(gl_blendop(rs[XRS_BLENDOP]));
        u32 bc = rs[XRS_BLENDCOLOR];
        glBlendColor(((bc >> 16) & 0xFF) / 255.0f, ((bc >> 8) & 0xFF) / 255.0f, (bc & 0xFF) / 255.0f,
                     (bc >> 24) / 255.0f);
    } else {
        glDisable(GL_BLEND);
    }
    u32 cw = rs[XRS_COLORWRITEENABLE];
    glColorMask((cw >> 16) & 1, (cw >> 8) & 1, cw & 1, (cw >> 24) & 1);
    // culling (see the file comment for the winding)
    u32 cull = rs[XRS_CULLMODE];
    if (cull == 0x900 || cull == 0x901) {
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glFrontFace(cull == 0x900 ? GL_CW : GL_CCW);
    } else {
        glDisable(GL_CULL_FACE);
    }
    // fill mode: the game also writes D3D__RenderState[D3DRS_FILLMODE] itself
    u32 fill = rd32(XB_RENDERSTATE_ADDR + 4 * XRS_FILLMODE);
    glPolygonMode(GL_FRONT_AND_BACK, fill == 0x1B00 ? GL_POINT : fill == 0x1B01 ? GL_LINE : GL_FILL);
}

// ---- vertex input ----------------------------------------------------------------------------------
typedef struct {
    u32 cpu;       // guest address of the stream's vertex 0
    u32 stride;
    bool ok;
} StreamSrc;

static StreamSrc stream_src(int s, u32 up_data, u32 up_stride) {
    StreamSrc r = {0, 0, false};
    if (up_data) {
        if (s == 0) r = (StreamSrc){up_data, up_stride, true};
        return r;
    }
    u32 vb = g_d3d.stream[s].vb;
    if (!vb) return r;
    r.cpu = xb_cpu(rd32(vb + XB_RES_DATA));
    r.stride = g_d3d.stream[s].stride;
    r.ok = true;
    return r;
}

static int vsdt_size(u32 type) {
    switch (type) {
    case 0x11: return 2;
    case 0x12: return 4;
    case 0x14: return 1;
    case 0x15: return 2;
    case 0x16: return 4;
    case 0x21: return 4;
    case 0x22: return 8;
    case 0x24: return 2;
    case 0x25: return 4;
    case 0x31: return 6;
    case 0x32: return 12;
    case 0x34: return 3;
    case 0x35: return 6;
    case 0x40: return 4;
    case 0x41: return 8;
    case 0x42: return 16;
    case 0x44: return 4;
    case 0x45: return 8;
    case 0x72: return 12;
    default: return 0;
    }
}

// Reads one attribute of one vertex as 4 floats (for stride 0 and for conversions).
static void attr_read(u32 type, const u8* p, float out[4]) {
    out[0] = out[1] = out[2] = 0;
    out[3] = 1;
    int comps = type >> 4;
    switch (type & 0xF) {
    case 2:   // FLOATn
        if (type == 0x72) {   // FLOAT2H: x, y, w
            memcpy(&out[0], p, 4);
            memcpy(&out[1], p + 4, 4);
            memcpy(&out[3], p + 8, 4);
            return;
        }
        for (int i = 0; i < comps; i++) memcpy(&out[i], p + 4 * i, 4);
        return;
    case 0:   // D3DCOLOR
        out[0] = p[2] / 255.0f;
        out[1] = p[1] / 255.0f;
        out[2] = p[0] / 255.0f;
        out[3] = p[3] / 255.0f;
        return;
    case 1: for (int i = 0; i < comps; i++) { s16 v; memcpy(&v, p + 2 * i, 2); out[i] = v / 32767.0f; } return;
    case 5: for (int i = 0; i < comps; i++) { s16 v; memcpy(&v, p + 2 * i, 2); out[i] = v; } return;
    case 4: for (int i = 0; i < comps; i++) out[i] = p[i] / 255.0f; return;
    case 6: {   // NORMPACKED3: x 11 bits, y 11 bits, z 10 bits, signed
        u32 v;
        memcpy(&v, p, 4);
        s32 x = (s32)(v << 21) >> 21, y = (s32)(v << 10) >> 21, z = (s32)v >> 22;
        out[0] = x / 1023.0f;
        out[1] = y / 1023.0f;
        out[2] = z / 511.0f;
        return;
    }
    }
}

// Registers whose data is D3DVSDT_NORMPACKED3: passed to the shader as raw ints (the
// generated vertex shader decodes them like the NV2A).
u16 d3d_packed_mask(void) {
    u16 m = 0;
    for (int i = 0; i < 16; i++)
        if (g_d3d.attr[i].type == XVSDT_NORMPACKED3) m |= (u16)(1u << i);
    return m;
}

// Binds the attribute arrays for vertices first..first+count-1 (the buffer holds them
// from index 0 on). false if a used stream is missing.
static bool setup_attributes(u32 first, u32 count, u32 up_data, u32 up_stride) {
    glBindVertexArray(g_vao);
    glBindBuffer(GL_ARRAY_BUFFER, g_vbo);
    u32 stream_off[16];
    bool stream_done[16] = {0};
    for (int i = 0; i < 16; i++) {
        const XbAttr* a = &g_d3d.attr[i];
        u32 type = a->type;
        if (type == XVSDT_NONE || vsdt_size(type) == 0) {
            if (type != XVSDT_NONE && type != 0) {
                char key[32];
                snprintf(key, sizeof key, "d3d-vsdt-%X", type);
                pon_log_once(key, "d3d: vertex data type 0x%X not handled", type);
            }
            glDisableVertexAttribArray((GLuint)i);
            glVertexAttrib4fv((GLuint)i, g_d3d.vdata[i]);
            continue;
        }
        u32 s = a->stream & 15;
        StreamSrc src = stream_src((int)s, up_data, up_stride);
        if (!src.ok) {
            pon_log_once("d3d-no-stream", "d3d: a vertex register reads a stream without a buffer");
            glDisableVertexAttribArray((GLuint)i);
            if (type == XVSDT_NORMPACKED3) glVertexAttribI4i((GLuint)i, 0, 0, 0, 0);
            else glVertexAttrib4fv((GLuint)i, g_d3d.vdata[i]);
            continue;
        }
        if (type == XVSDT_NORMPACKED3 && src.stride == 0) {
            s32 packed;
            memcpy(&packed, gptr(src.cpu + a->offset), 4);
            glDisableVertexAttribArray((GLuint)i);
            glVertexAttribI4i((GLuint)i, packed, 0, 0, 0);
            continue;
        }
        if (src.stride == 0) {
            float v[4];
            attr_read(type, gptr(src.cpu + a->offset), v);
            glDisableVertexAttribArray((GLuint)i);
            glVertexAttrib4fv((GLuint)i, v);
            continue;
        }
        if (type == XVSDT_FLOAT2H) {
            // converted to float4 per vertex
            float* conv = malloc((size_t)count * 16);
            if (!conv) continue;
            for (u32 v = 0; v < count; v++) attr_read(type, gptr(src.cpu + (first + v) * src.stride + a->offset), conv + 4 * v);
            u32 off = ring_put(GL_ARRAY_BUFFER, g_vbo, &g_vbo_off, VB_RING, conv, count * 16);
            free(conv);
            glEnableVertexAttribArray((GLuint)i);
            glVertexAttribPointer((GLuint)i, 4, GL_FLOAT, GL_FALSE, 16, (const void*)(uintptr_t)off);
            continue;
        }
        if (!stream_done[s]) {
            u32 bytes = count * src.stride;
            stream_off[s] = ring_put(GL_ARRAY_BUFFER, g_vbo, &g_vbo_off, VB_RING, gptr(src.cpu + first * src.stride), bytes);
            stream_done[s] = true;
        }
        const void* ptr = (const void*)(uintptr_t)(stream_off[s] + a->offset);
        GLsizei stride = (GLsizei)src.stride;
        glEnableVertexAttribArray((GLuint)i);
        int comps = (int)(type >> 4);
        switch (type & 0xF) {
        case 2: glVertexAttribPointer((GLuint)i, comps, GL_FLOAT, GL_FALSE, stride, ptr); break;
        case 0: glVertexAttribPointer((GLuint)i, GL_BGRA, GL_UNSIGNED_BYTE, GL_TRUE, stride, ptr); break;
        case 1: glVertexAttribPointer((GLuint)i, comps, GL_SHORT, GL_TRUE, stride, ptr); break;
        case 5: glVertexAttribPointer((GLuint)i, comps, GL_SHORT, GL_FALSE, stride, ptr); break;
        case 4: glVertexAttribPointer((GLuint)i, comps, GL_UNSIGNED_BYTE, GL_TRUE, stride, ptr); break;
        case 6: glVertexAttribIPointer((GLuint)i, 1, GL_INT, stride, ptr); break;   // NORMPACKED3
        default: glDisableVertexAttribArray((GLuint)i); break;
        }
    }
    return true;
}

// ---- the draw ------------------------------------------------------------------------------------
// Xbox D3DPRIMITIVETYPE: 1 points, 2 lines, 3 line loop, 4 line strip, 5 triangles,
// 6 strip, 7 fan, 8 quads, 9 quad strip, 10 polygon.
static GLenum gl_prim(u32 type) {
    switch (type) {
    case 1: return GL_POINTS;
    case 2: return GL_LINES;
    case 3: return GL_LINE_LOOP;
    case 4: return GL_LINE_STRIP;
    case 5: return GL_TRIANGLES;
    case 6: return GL_TRIANGLE_STRIP;
    case 7: return GL_TRIANGLE_FAN;
    case 8: return GL_TRIANGLES;   // quads: triangulated through indices
    case 9: return GL_TRIANGLE_STRIP;
    case 10: return GL_TRIANGLE_FAN;
    default: return 0;
    }
}

static u32 g_draws_frame;
extern bool g_d3d_draw_up;

// ---- tracing (PON_D3D_TRACE=frame: every draw of that frame in the log) ---------------------------
static const char* dk_string(u32 str, char* buf, size_t n) {
    // the game's std::string (MSVC 7.1): buffer or pointer at +4, size +0x14, capacity +0x18
    u32 size = rd32(str + 0x14), res = rd32(str + 0x18);
    u32 p = res >= 16 ? rd32(str + 4) : str + 4;
    if (size >= n) size = (u32)n - 1;
    memcpy(buf, gptr(p), size);
    buf[size] = 0;
    return buf;
}

// Shader names from the game's shader manager (sgShaderManager::s_instance, 0x0036788C).
static void shader_names(char* vn, char* pn, size_t n) {
    snprintf(vn, n, "vs@%08X", g_d3d.vs_program);
    snprintf(pn, n, "ps@%08X", g_d3d.ps);
    u32 mgr = rd32(0x0036788C);
    if (!mgr) return;
    u32 first = rd32(mgr + 8), last = rd32(mgr + 0xC);
    for (u32 p = first; p && p < last; p += 4) {
        u32 r = rd32(p);
        if (!r) continue;
        if (rd32(r + 0x5C) == g_d3d.vs_program) dk_string(r + 0x24, vn, n);
        if (g_d3d.ps && rd32(r + 0x60) == g_d3d.ps) dk_string(r + 0x40, pn, n);
    }
}

static bool trace_on(void) {
    static long long frame = -2;
    if (frame == -2) frame = getenv("PON_D3D_TRACE") ? atoll(getenv("PON_D3D_TRACE")) : -1;
    return frame >= 0 && (u64)frame == g_d3d.frame;
}

static void trace_draw(const char* what, u32 type, u32 count) {
    if (!trace_on()) return;
    char vn[64], pn[64], tx[4][64];
    shader_names(vn, pn, sizeof vn);
    for (int i = 0; i < 4; i++) {
        u32 t = g_d3d.tex[i];
        if (!t) {
            snprintf(tx[i], sizeof tx[i], "-");
            continue;
        }
        xt_desc d;
        xt_describe(rd32(t + XB_RES_FORMAT), rd32(t + XB_RES_SIZE), &d);
        snprintf(tx[i], sizeof tx[i], "%08X:%02X:%ux%u%s%s", xb_gpu(rd32(t + XB_RES_DATA)), d.format, d.width, d.height,
                 d.cube ? "c" : "", d.levels > 1 ? "m" : "");
    }
    const u32* rs = g_d3d.rs;
    pon_log("trace", "%s prim %u n %u | %s %s | rt %08X ds %08X | t0 %s t1 %s t2 %s t3 %s | z %u/%u/%X blend %u %X %X %X atest %u %X %u cull %X cw %X",
            what, type, count, vn, pn, g_d3d.rt ? xb_gpu(rd32(g_d3d.rt + 4)) : 0,
            g_d3d.ds ? xb_gpu(rd32(g_d3d.ds + 4)) : 0, tx[0], tx[1], tx[2], tx[3], rs[XRS_ZENABLE],
            rs[XRS_ZWRITEENABLE], rs[XRS_ZFUNC], rs[XRS_ALPHABLENDENABLE], rs[XRS_SRCBLEND], rs[XRS_DESTBLEND],
            rs[XRS_BLENDOP], rs[XRS_ALPHATESTENABLE], rs[XRS_ALPHAFUNC], rs[XRS_ALPHAREF], rs[XRS_CULLMODE],
            rs[XRS_COLORWRITEENABLE]);
}

// Debugging (lv-late, 2026-11-05): PON_D3D_TRACE_DUMP=1 with PON_D3D_TRACE=FRAME saves each 2D
// texture of the traced frame the first time a draw uses it ($PON_DATA/trace_<GL name>_<w>x<h>.png,
// render targets as they are at that draw) and logs the first vertices of each drawUP.
bool d3d_save_texture_png(GLuint tex, u32 w, u32 h, const char* path);   // d3d_device.c
static bool trace_dump_on(void) {
    static int on = -1;
    if (on < 0) on = getenv("PON_D3D_TRACE_DUMP") && atoi(getenv("PON_D3D_TRACE_DUMP")) && getenv("PON_DATA");
    return on && trace_on();
}

static void trace_dump_textures(const BoundTexture tex[4], const bool ok[4]) {
    static GLuint done[512];
    static int ndone;
    GLint prev = 0;
    glGetIntegerv(GL_ACTIVE_TEXTURE, &prev);
    if (ok[0]) {
        const u32* t = g_d3d.tss[0];
        pon_log("trace", "  s0 address %u %u %u border %08X filter %u/%u/%u", t[XTSS_ADDRESSU], t[XTSS_ADDRESSV],
                t[XTSS_ADDRESSW], t[XTSS_BORDERCOLOR], t[XTSS_MAGFILTER], t[XTSS_MINFILTER], t[XTSS_MIPFILTER]);
    }
    for (int s = 0; s < 4; s++) {
        if (!ok[s] || tex[s].target != GL_TEXTURE_2D || !tex[s].tex || ndone >= 512) continue;
        bool seen = false;
        for (int i = 0; i < ndone; i++) seen |= done[i] == tex[s].tex;
        if (seen) continue;
        done[ndone++] = tex[s].tex;
        char path[1024];
        snprintf(path, sizeof path, "%s/trace_%u_%ux%u.png", getenv("PON_DATA"), tex[s].tex, tex[s].width,
                 tex[s].height);
        glActiveTexture(D3D_SCRATCH_UNIT);
        bool saved = d3d_save_texture_png(tex[s].tex, tex[s].width, tex[s].height, path);
        pon_log("trace", "t%d (GL %u, format %02X) saved to %s%s", s, tex[s].tex, tex[s].format, path,
                saved ? "" : " (failed)");
    }
    glActiveTexture((GLenum)prev);
}

static void trace_vertices(u32 data, u32 stride, u32 count) {
    for (u32 v = 0; v < count && v < 4; v++) {
        char line[256];
        int n = 0;
        for (u32 k = 0; k < stride / 4 && k < 12; k++)
            n += snprintf(line + n, sizeof line - (size_t)n, " %g", rdf32(data + v * stride + k * 4));
        pon_log("trace", "  v%u:%s", v, line);
    }
}

// Everything before the vertex upload: target, state, textures, program. false: skip.
static bool draw_begin(void) {
    if (!g_d3d.created) return false;
    // textures first: binding one may run a conversion pass (depth read as colour)
    BoundTexture tex[4];
    bool ok[4];
    for (int s = 0; s < 4; s++) ok[s] = d3d_bind_texture(s, &tex[s]);
    if (trace_dump_on()) trace_dump_textures(tex, ok);
    u32 w, h;
    if (!d3d_bind_target(&w, &h)) {
        pon_log_once("d3d-no-target", "d3d: draw without a render target");
        return false;
    }
    d3d_apply_state(w, h);
    if (!d3d_program_bind(tex, ok, w, h)) return false;
    d3d_target_drawn();
    g_draws_frame++;
    return true;
}

// Indices for `count` quad-list vertices (or quad-list indices `src`), rebased by `base`.
static u16* quad_indices(u32 count, const u16* src, u32 base, u32* out_n) {
    u32 quads = count / 4;
    u16* idx = malloc((size_t)quads * 6 * 2 + 2);
    if (!idx) return NULL;
    for (u32 q = 0; q < quads; q++) {
        u32 v[4];
        for (int k = 0; k < 4; k++) v[k] = src ? (u32)src[q * 4 + k] - base : q * 4 + k;
        u16* o = idx + q * 6;
        o[0] = (u16)v[0];
        o[1] = (u16)v[1];
        o[2] = (u16)v[2];
        o[3] = (u16)v[0];
        o[4] = (u16)v[2];
        o[5] = (u16)v[3];
    }
    *out_n = quads * 6;
    return idx;
}

static void draw_arrays(u32 type, u32 start, u32 count, u32 up_data, u32 up_stride) {
    GLenum mode = gl_prim(type);
    if (!mode || !count) {
        if (!mode) pon_log_once("d3d-prim", "d3d: primitive type %u", type);
        return;
    }
    g_d3d_draw_up = up_data != 0;
    trace_draw(up_data ? "drawUP" : "draw", type, count);
    if (up_data && trace_dump_on()) trace_vertices(up_data, up_stride, count);
    if (!draw_begin()) return;
    setup_attributes(start, count, up_data, up_stride);
    if (type == 8) {
        u32 n;
        u16* idx = quad_indices(count, NULL, 0, &n);
        if (!idx) return;
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g_ibo);
        u32 off = ring_put(GL_ELEMENT_ARRAY_BUFFER, g_ibo, &g_ibo_off, IB_RING, idx, n * 2);
        free(idx);
        glDrawElements(GL_TRIANGLES, (GLsizei)n, GL_UNSIGNED_SHORT, (const void*)(uintptr_t)off);
    } else {
        glDrawArrays(mode, 0, (GLsizei)count);
    }
    d3d_log_gl_errors("draw");
}

void w2c_pon_D3DDevice_DrawVertices(struct w2c_pon* ctx, u32 type, u32 start, u32 count) {
    (void)ctx;
    D3D_ENTER();
    draw_arrays(type, start, count, 0, 0);
    D3D_LEAVE();
}

void w2c_pon_D3DDevice_DrawVerticesUP(struct w2c_pon* ctx, u32 type, u32 count, u32 data, u32 stride) {
    (void)ctx;
    if (!data) return;
    D3D_ENTER();
    draw_arrays(type, 0, count, data, stride);
    D3D_LEAVE();
}

// DrawIndexedVertices(type, index count, WORD indices (a CPU pointer)).
void w2c_pon_D3DDevice_DrawIndexedVertices(struct w2c_pon* ctx, u32 type, u32 count, u32 indices) {
    (void)ctx;
    GLenum mode = gl_prim(type);
    if (!mode || !count || !indices) return;
    D3D_ENTER();
    g_d3d_draw_up = false;
    trace_draw("drawIdx", type, count);
    if (draw_begin()) {
        const u16* src = gptr(indices);
        u32 lo = 0xFFFF, hi = 0;
        for (u32 i = 0; i < count; i++) {
            u32 v = src[i];
            if (v < lo) lo = v;
            if (v > hi) hi = v;
        }
        setup_attributes(lo, hi - lo + 1, 0, 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g_ibo);
        if (type == 8) {
            u32 n;
            u16* idx = quad_indices(count, src, lo, &n);
            if (idx) {
                u32 off = ring_put(GL_ELEMENT_ARRAY_BUFFER, g_ibo, &g_ibo_off, IB_RING, idx, n * 2);
                glDrawElements(GL_TRIANGLES, (GLsizei)n, GL_UNSIGNED_SHORT, (const void*)(uintptr_t)off);
                free(idx);
            }
        } else {
            u32 off = ring_put(GL_ELEMENT_ARRAY_BUFFER, g_ibo, &g_ibo_off, IB_RING, src, count * 2);
            glDrawElementsBaseVertex(mode, (GLsizei)count, GL_UNSIGNED_SHORT, (const void*)(uintptr_t)off, -(GLint)lo);
        }
        d3d_log_gl_errors("draw indexed");
    }
    D3D_LEAVE();
}

// ---- clear ------------------------------------------------------------------------------------------
// Clear(count, D3DRECT* rects, flags, colour, z, stencil): flags D3DCLEAR_TARGET_R/G/B/A
// 0x10/0x20/0x40/0x80, ZBUFFER 1, STENCIL 2; no rectangles: the viewport.
void w2c_pon_D3DDevice_Clear(struct w2c_pon* ctx, u32 count, u32 rects, u32 flags, u32 colour, f32 z, u32 stencil) {
    (void)ctx;
    D3D_ENTER();
    if (trace_on())
        pon_log("trace", "clear flags %X colour %08X z %g | rt %08X ds %08X", flags, colour, (double)z,
                g_d3d.rt ? xb_gpu(rd32(g_d3d.rt + 4)) : 0, g_d3d.ds ? xb_gpu(rd32(g_d3d.ds + 4)) : 0);
    u32 w, h;
    if (g_d3d.created && d3d_bind_target(&w, &h)) {
        GLbitfield mask = 0;
        if (flags & 0xF0) {
            glColorMask((flags >> 4) & 1, (flags >> 5) & 1, (flags >> 6) & 1, (flags >> 7) & 1);
            glClearColor(((colour >> 16) & 0xFF) / 255.0f, ((colour >> 8) & 0xFF) / 255.0f, (colour & 0xFF) / 255.0f,
                         (colour >> 24) / 255.0f);
            mask |= GL_COLOR_BUFFER_BIT;
        }
        if (flags & 1) {
            glDepthMask(GL_TRUE);
            glClearDepth(z);
            mask |= GL_DEPTH_BUFFER_BIT;
        }
        if (flags & 2) {
            glStencilMask(0xFF);
            glClearStencil((GLint)stencil);
            mask |= GL_STENCIL_BUFFER_BIT;
        }
        glEnable(GL_SCISSOR_TEST);
        const s32 sc = (s32)g_d3d_scale;   // guest pixels -> GL pixels
        if (count && rects) {
            for (u32 i = 0; i < count; i++) {
                s32 x1 = (s32)rd32(rects + 16 * i), y1 = (s32)rd32(rects + 16 * i + 4);
                s32 x2 = (s32)rd32(rects + 16 * i + 8), y2 = (s32)rd32(rects + 16 * i + 12);
                glScissor(x1 * sc, y1 * sc, (x2 - x1) * sc, (y2 - y1) * sc);
                glClear(mask);
            }
        } else {
            XbViewport vp = g_d3d.vp;
            glScissor((GLint)vp.x * sc, (GLint)vp.y * sc, (GLsizei)vp.w * sc, (GLsizei)vp.h * sc);
            glClear(mask);
        }
        d3d_target_drawn();
        d3d_log_gl_errors("clear");
    }
    D3D_LEAVE();
}
