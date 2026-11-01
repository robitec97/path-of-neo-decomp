// shadertest.c - checks the shader translators against the game's disc.
//
// Not part of PathOfNeo (everything is inside PON_SHADERS_TEST; build with
// port/host/d3d/shaders/tests/build.sh). It reads every Shaders\*.xvu / *.xpu
// from the disc image with port/host/iso.c, translates each with several
// state variants, compiles the GLSL with a real OpenGL 4.1 core context (hidden
// SDL3 window), links every vertex program with every pixel program, and renders
// a few programs to check the conventions (orientation, w-buffer depth, the
// combiner math and the XDK constant packing).
//
//   shadertest [--iso PATH] [--quick] [--fuzz N] [--dump NAME] [--verbose]
#ifdef PON_SHADERS_TEST
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl3.h>
#include <SDL3/SDL.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../shaders.h"
#include "iso.h"

// ---- the host functions the translators and iso.c use -------------------------------
static int g_verbose;
static int g_log_lines;
void pon_log(const char* sys, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    g_log_lines++;
    fprintf(stderr, "[%s] ", sys);
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
    va_end(ap);
}
void pon_log_once(const char* key, const char* fmt, ...) {
    static char seen[64][64];
    static int nseen;
    for (int i = 0; i < nseen; i++)
        if (!strcmp(seen[i], key)) return;
    if (nseen < 64) snprintf(seen[nseen++], sizeof seen[0], "%s", key);
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "[once] ");
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
    va_end(ap);
}

// ---- files -------------------------------------------------------------------------------
typedef struct File {
    char name[64];
    uint8_t* data;
    uint32_t size;
} File;
static File g_vsh[128], g_psh[64];
static int g_nvsh, g_npsh;

static int ends_with(const char* s, const char* suffix) {
    size_t n = strlen(s), m = strlen(suffix);
    return n >= m && !strcasecmp(s + n - m, suffix);
}

static void on_entry(const char* name, const PonIsoEntry* e, void* user) {
    (void)user;
    if (e->dir) return;
    File* f = NULL;
    if (ends_with(name, ".xvu") && g_nvsh < 128) f = &g_vsh[g_nvsh++];
    if (ends_with(name, ".xpu") && g_npsh < 64) f = &g_psh[g_npsh++];
    if (!f) return;
    snprintf(f->name, sizeof f->name, "%s", name);
    char path[128];
    snprintf(path, sizeof path, "Shaders\\%s", name);
    f->data = pon_iso_read_file(path, &f->size);
}

static int cmp_file(const void* a, const void* b) { return strcasecmp(((const File*)a)->name, ((const File*)b)->name); }

static const uint32_t* vsh_program(const File* f, uint32_t* n) {
    uint16_t type, count;
    memcpy(&type, f->data, 2);
    memcpy(&count, f->data + 2, 2);
    *n = count;
    return (const uint32_t*)(f->data + 4);
}
static const PonPshDef* psh_def(const File* f) { return (const PonPshDef*)(f->data + 4); }

// ---- GL ------------------------------------------------------------------------------------
static GLuint compile_check(GLenum type, const char* src, const char* what, int* failed) {
    GLuint sh = glCreateShader(type);
    glShaderSource(sh, 1, &src, NULL);
    glCompileShader(sh);
    GLint ok = 0;
    glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[4096];
        glGetShaderInfoLog(sh, sizeof log, NULL, log);
        fprintf(stderr, "FAIL compile %s:\n%s\n", what, log);
        if (g_verbose) fprintf(stderr, "%s\n", src);
        (*failed)++;
        glDeleteShader(sh);
        return 0;
    }
    return sh;
}

// The texture types a program's stages want by default: 2D, the normalization
// cube map for the DOT_STR stage, none for modes without a texture.
static void default_tex_types(const PonPshDef* d, PonPshState* st) {
    for (int i = 0; i < 4; i++) {
        int m = (d->texture_modes >> (5 * i)) & 0x1F;
        st->tex_type[i] = (m == 0 || m == 4 || m == 5 || m == 0xA || m == 0x11) ? PON_TEX_NONE
                          : (m == 0xD || m == 0xE || m == 3)                     ? PON_TEX_CUBE
                                                                                 : PON_TEX_2D;
    }
}

// ---- functional tests ----------------------------------------------------------------------
typedef struct Target {
    GLuint fbo, color, depth;
    int w, h;
} Target;

static Target make_target(int w, int h) {
    Target t = {0, 0, 0, w, h};
    glGenFramebuffers(1, &t.fbo);
    glGenTextures(1, &t.color);
    glBindTexture(GL_TEXTURE_2D, t.color);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glGenTextures(1, &t.depth);
    glBindTexture(GL_TEXTURE_2D, t.depth);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH24_STENCIL8, w, h, 0, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8, NULL);
    glBindFramebuffer(GL_FRAMEBUFFER, t.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.color, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_TEXTURE_2D, t.depth, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) fprintf(stderr, "FBO incomplete\n");
    glViewport(0, 0, w, h);
    return t;
}

static void free_target(Target* t) {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteFramebuffers(1, &t->fbo);
    glDeleteTextures(1, &t->color);
    glDeleteTextures(1, &t->depth);
}

static GLuint g_ubo[2];
static PonVshUniforms g_vu;
static PonPshUniforms g_pu;

static void upload_uniforms(void) {
    if (!g_ubo[0]) glGenBuffers(2, g_ubo);
    glBindBuffer(GL_UNIFORM_BUFFER, g_ubo[0]);
    glBufferData(GL_UNIFORM_BUFFER, sizeof g_vu, &g_vu, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, PON_UBO_VERTEX, g_ubo[0]);
    glBindBuffer(GL_UNIFORM_BUFFER, g_ubo[1]);
    glBufferData(GL_UNIFORM_BUFFER, sizeof g_pu, &g_pu, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, PON_UBO_PIXEL, g_ubo[1]);
}

static const File* find(File* files, int n, const char* name) {
    for (int i = 0; i < n; i++)
        if (!strcasecmp(files[i].name, name)) return &files[i];
    return NULL;
}

static GLuint program_for(const char* vname, const PonVshInfo* vi, const char* pname, const PonPshState* ps) {
    const File* v = find(g_vsh, g_nvsh, vname);
    const File* p = find(g_psh, g_npsh, pname);
    if (!v || !p) {
        fprintf(stderr, "missing %s or %s\n", vname, pname);
        return 0;
    }
    uint32_t n;
    const uint32_t* prog = vsh_program(v, &n);
    char* vs = pon_vsh_to_glsl(prog, n, vi, vname);
    char* fs = pon_psh_to_glsl(psh_def(p), ps, pname);
    GLuint pr = pon_shader_link(vs, fs, vname);
    free(vs);
    free(fs);
    return pr;
}

// Vertices: interleaved floats, attribute locations given by (loc, components) pairs.
static void draw(GLenum mode, const float* data, int nverts, int stride_floats, const int* layout, int nattr) {
    GLuint vao, vbo;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(sizeof(float) * stride_floats * nverts), data, GL_STATIC_DRAW);
    int off = 0;
    for (int i = 0; i < nattr; i++) {
        glEnableVertexAttribArray((GLuint)layout[2 * i]);
        glVertexAttribPointer((GLuint)layout[2 * i], layout[2 * i + 1], GL_FLOAT, GL_FALSE,
                              stride_floats * (int)sizeof(float), (void*)(intptr_t)(off * (int)sizeof(float)));
        off += layout[2 * i + 1];
    }
    glDrawArrays(mode, 0, nverts);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
}

static int g_func_fail, g_func_pass;
static void expect(int ok, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, ok ? "  ok   " : "  FAIL ");
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
    va_end(ap);
    if (ok)
        g_func_pass++;
    else
        g_func_fail++;
}

// Screen.xvu + Screen.xpu: orientation and texture * diffuse.
static void test_screen(void) {
    fprintf(stderr, "functional: SG_Shader_Screen (orientation, texture * diffuse)\n");
    Target t = make_target(64, 32);
    PonVshInfo vi = {0};
    vi.depth_mode = PON_DEPTH_Z;
    vi.specular_enable = 1;
    PonPshState ps = {0};
    ps.tex_type[0] = PON_TEX_2D;
    ps.specular_enable = 1;
    GLuint prog = program_for("SG_Shader_Screen.xvu", &vi, "SG_Shader_Screen.xpu", &ps);
    if (!prog) {
        expect(0, "program");
        return;
    }
    memset(&g_vu, 0, sizeof g_vu);
    memset(&g_pu, 0, sizeof g_pu);
    // The game's screen shader: c96 = (1, 0, 0, 0), c97 = (right, bottom, 0, 0).
    g_vu.c[96][0] = 1;
    g_vu.c[97][0] = 64;
    g_vu.c[97][1] = 32;
    g_vu.surface[0] = 64;
    g_vu.surface[1] = 32;
    g_vu.zclip[0] = 0;
    g_vu.zclip[1] = 16777215.0f;
    g_vu.zclip[2] = 16777215.0f;
    g_vu.zclip[3] = 1.0f / 16777215.0f;
    pon_psh_uniforms_from_def(&g_pu, psh_def(find(g_psh, g_npsh, "SG_Shader_Screen.xpu")));
    upload_uniforms();
    // A 2x2 texture: memory row 0 = red, green; row 1 = blue, white.
    static const uint8_t texels[16] = {255, 0, 0, 255, 0, 255, 0, 255, 0, 0, 255, 255, 255, 255, 255, 255};
    GLuint tex;
    glGenTextures(1, &tex);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 2, 2, 0, GL_RGBA, GL_UNSIGNED_BYTE, texels);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glUseProgram(prog);
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);
    // v0 = (u, v, 1), v3 = colour, v9 = (u, v); full-screen quad as a strip.
    const float c[4] = {1.0f, 0.5f, 1.0f, 1.0f};
    float verts[4 * 9];
    const float uv[4][2] = {{0, 0}, {1, 0}, {0, 1}, {1, 1}};
    for (int i = 0; i < 4; i++) {
        float* v = verts + 9 * i;
        v[0] = uv[i][0], v[1] = uv[i][1], v[2] = 1;
        v[3] = c[0], v[4] = c[1], v[5] = c[2], v[6] = c[3];
        v[7] = uv[i][0], v[8] = uv[i][1];
    }
    const int layout[] = {0, 3, 3, 4, 9, 2};
    draw(GL_TRIANGLE_STRIP, verts, 4, 9, layout, 3);
    uint8_t px[64 * 32 * 4];
    glReadPixels(0, 0, 64, 32, GL_RGBA, GL_UNSIGNED_BYTE, px);
    // GL row 0 (first in memory) must be Xbox row 0 = texel row 0 (red | green).
    const uint8_t* tl = px + (2 * 64 + 2) * 4;    // Xbox (2, 2)
    const uint8_t* tr = px + (2 * 64 + 60) * 4;   // Xbox (60, 2)
    const uint8_t* bl = px + (29 * 64 + 2) * 4;   // Xbox (2, 29)
    const uint8_t* br = px + (29 * 64 + 60) * 4;
    expect(tl[0] == 255 && tl[1] == 0 && tl[2] == 0, "Xbox top-left = texel (0,0) red: %d %d %d", tl[0], tl[1], tl[2]);
    expect(tr[0] == 0 && tr[1] >= 127 && tr[1] <= 128 && tr[2] == 0, "top-right = green * 0.5: %d %d %d", tr[0], tr[1],
           tr[2]);
    expect(bl[0] == 0 && bl[1] == 0 && bl[2] == 255, "bottom-left = blue: %d %d %d", bl[0], bl[1], bl[2]);
    expect(br[0] == 255 && br[1] >= 127 && br[1] <= 128 && br[2] == 255, "bottom-right = white * colour: %d %d %d",
           br[0], br[1], br[2]);
    glDeleteTextures(1, &tex);
    glDeleteProgram(prog);
    free_target(&t);
}

// Background_Unlit.xvu in W mode: the stored depth is the perspective-correct w.
static void test_wbuffer(int mode) {
    fprintf(stderr, "functional: w-buffer depth (SG_Shader_Background_Unlit, %s)\n",
            mode == PON_DEPTH_W ? "PON_DEPTH_W" : "PON_DEPTH_W_FAST");
    const int W = 64, H = 32;
    Target t = make_target(W, H);
    PonVshInfo vi = {0};
    vi.depth_mode = (uint8_t)mode;
    PonPshState ps = {0};
    ps.tex_type[0] = PON_TEX_2D;
    ps.depth_mode = (uint8_t)mode;
    GLuint prog = program_for("SG_Shader_Background_Unlit.xvu", &vi, "SG_Shader_Background.xpu", &ps);
    if (!prog) {
        expect(0, "program");
        return;
    }
    memset(&g_vu, 0, sizeof g_vu);
    memset(&g_pu, 0, sizeof g_pu);
    const float zscale = 16777215.0f, wscale = zscale / 100.0f;
    // Viewport scale / offset (the game's c0 / c1), projection rows c2..c5:
    // x' = x, y' = y, w = z (a 90-degree frustum), screen = x/w * W/2 + W/2.
    g_vu.c[0][0] = W / 2.0f, g_vu.c[0][1] = H / 2.0f, g_vu.c[0][2] = 1, g_vu.c[0][3] = wscale;
    g_vu.c[1][0] = W / 2.0f, g_vu.c[1][1] = H / 2.0f;
    g_vu.c[2][0] = 1;
    g_vu.c[3][1] = 1;
    g_vu.c[4][2] = 1;
    g_vu.c[5][2] = 1;
    g_vu.c[96][0] = 1, g_vu.c[96][1] = 1;   // texture coordinate scale
    g_vu.c[98][0] = g_vu.c[98][1] = g_vu.c[98][2] = g_vu.c[98][3] = 1;
    g_vu.surface[0] = (float)W;
    g_vu.surface[1] = (float)H;
    g_vu.zclip[0] = 10.0f * wscale;    // near: w = 10
    g_vu.zclip[1] = 100.0f * wscale;   // far: w = 100
    g_vu.zclip[2] = zscale;
    g_vu.zclip[3] = 1.0f / zscale;
    memcpy(g_pu.zclip, g_vu.zclip, sizeof g_pu.zclip);
    upload_uniforms();
    static const uint8_t white[4] = {255, 255, 255, 255};
    GLuint tex;
    glGenTextures(1, &tex);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glUseProgram(prog);
    glDepthRange(g_vu.zclip[0] / zscale, g_vu.zclip[1] / zscale);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_ALWAYS);
    glClearDepth(1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    // A plane slanted in depth: x from -20 at z = 20 to +60 at z = 80, y = +-20 * z/20.
    // v0 = position, v3 = colour, v9 = uv, v10 = uv2.
    float verts[4 * 13];
    const float pos[4][3] = {{-20, -20, 20}, {60, -80, 80}, {-20, 20, 20}, {60, 80, 80}};
    for (int i = 0; i < 4; i++) {
        float* v = verts + 13 * i;
        v[0] = pos[i][0], v[1] = pos[i][1], v[2] = pos[i][2], v[3] = 1;
        v[4] = v[5] = v[6] = v[7] = 1;
        v[8] = v[9] = v[10] = v[11] = v[12] = 0;
    }
    const int layout[] = {0, 4, 3, 4, 9, 2, 10, 3};
    draw(GL_TRIANGLE_STRIP, verts, 4, 13, layout, 4);
    float depth[64 * 32];
    glReadPixels(0, 0, W, H, GL_DEPTH_COMPONENT, GL_FLOAT, depth);
    // Expected at a pixel centre (sx, sy): the plane x = -20 + (z - 20) * 80/60,
    // screen sx = (x/z) * W/2 + W/2 -> x/z = k -> z = (-20 - 20*4/3) / (k - 4/3).
    double maxerr = 0, worst_sx = 0;
    int checked = 0;
    for (int sx = 0; sx < W; sx++) {
        double k = ((sx + 0.5) - W / 2.0) / (W / 2.0);
        double z = (-20.0 - 20.0 * 4.0 / 3.0) / (k - 4.0 / 3.0);
        if (z < 20 || z > 80) continue;
        double expect_d = z / 100.0;   // w * wscale / zscale
        double got = depth[(H / 2) * W + sx];
        if (mode == PON_DEPTH_W_FAST) {
            // monotonic mapping: n + (f - n) * (1 - zmin/w) / (1 - zmin/zmax)
            double n = 0.1, f = 1.0, zmin = 10, zmax = 100;
            expect_d = n + (f - n) * (1 - zmin / z) / (1 - zmin / zmax);
        }
        double err = fabs(got - expect_d);
        if (err > maxerr) maxerr = err, worst_sx = sx;
        checked++;
    }
    expect(checked > 10 && maxerr < 2e-5, "depth = %s at %d pixels, max error %.2g (at x %g)",
           mode == PON_DEPTH_W ? "w / zscale" : "monotonic(w)", checked, maxerr, worst_sx);
    glDepthRange(0, 1);
    glDisable(GL_DEPTH_TEST);
    glDeleteTextures(1, &tex);
    glDeleteProgram(prog);
    free_target(&t);
}

// ScreenColorSaturation.xpu: combiner dot product, mux-less sum, constants packed by
// pon_psh_set_constant, the default final combiner.
static void test_saturation(void) {
    fprintf(stderr, "functional: SG_Shader_ScreenColorSaturation (combiners + XDK constants)\n");
    Target t = make_target(8, 8);
    PonVshInfo vi = {0};
    vi.specular_enable = 1;
    PonPshState ps = {0};
    ps.tex_type[0] = PON_TEX_2D;
    ps.specular_enable = 1;
    GLuint prog = program_for("SG_Shader_Screen.xvu", &vi, "SG_Shader_ScreenColorSaturation.xpu", &ps);
    if (!prog) {
        expect(0, "program");
        return;
    }
    memset(&g_vu, 0, sizeof g_vu);
    memset(&g_pu, 0, sizeof g_pu);
    g_vu.c[96][0] = 1;
    g_vu.c[97][0] = 8;
    g_vu.c[97][1] = 8;
    g_vu.surface[0] = 8;
    g_vu.surface[1] = 8;
    g_vu.zclip[1] = g_vu.zclip[2] = 16777215.0f;
    const PonPshDef* def = psh_def(find(g_psh, g_npsh, "SG_Shader_ScreenColorSaturation.xpu"));
    pon_psh_uniforms_from_def(&g_pu, def);
    const float k[4] = {0.299f, 0.587f, 0.114f, 0.5f};   // the game's constant (saturation 0.5)
    pon_psh_set_constant(&g_pu, def, 0, k);
    upload_uniforms();
    static const uint8_t texel[4] = {204, 102, 51, 255};
    GLuint tex;
    glGenTextures(1, &tex);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, texel);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glUseProgram(prog);
    glClear(GL_COLOR_BUFFER_BIT);
    float verts[4 * 9];
    const float uv[4][2] = {{0, 0}, {1, 0}, {0, 1}, {1, 1}};
    for (int i = 0; i < 4; i++) {
        float* v = verts + 9 * i;
        v[0] = uv[i][0], v[1] = uv[i][1], v[2] = 1;
        v[3] = v[4] = v[5] = v[6] = 1;
        v[7] = uv[i][0], v[8] = uv[i][1];
    }
    const int layout[] = {0, 3, 3, 4, 9, 2};
    draw(GL_TRIANGLE_STRIP, verts, 4, 9, layout, 3);
    uint8_t px[4];
    glReadPixels(4, 4, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
    // Reference with the 8-bit constants: 76, 150, 29, 128 (round half even).
    double q[4] = {76 / 255.0, 150 / 255.0, 29 / 255.0, 128 / 255.0};
    double col[3] = {204 / 255.0, 102 / 255.0, 51 / 255.0};
    double lum = col[0] * q[0] + col[1] * q[1] + col[2] * q[2];
    int ok = 1;
    for (int i = 0; i < 3; i++) {
        double e = (q[3] * col[i] + (1 - q[3]) * lum) * 255.0;
        if (fabs(px[i] - e) > 1.5) ok = 0;
    }
    expect(pon_d3dcolor_from_float4(k) == 0x804C961Du, "D3DCOLOR packing of (0.299, 0.587, 0.114, 0.5) = %08X",
           pon_d3dcolor_from_float4(k));
    expect(ok, "saturated colour %d %d %d (lum %.1f)", px[0], px[1], px[2], lum * 255.0);
    glDeleteTextures(1, &tex);
    glDeleteProgram(prog);
    free_target(&t);
}

// ---- CPU reference for the vertex programs --------------------------------------------------
// An independent interpreter of the microcode (own field decoding), compared with
// what the generated GLSL computes (transform feedback) on random inputs.
typedef struct VState {
    float r[12][4];
    float o[16][4];   // outputs; o[0] = oPos = r12
    int a0;
} VState;

static uint64_t g_rng = 0x2545F4914F6CDD1Dull;
static float frand(float lo, float hi) {
    g_rng ^= g_rng << 13, g_rng ^= g_rng >> 7, g_rng ^= g_rng << 17;
    return lo + (hi - lo) * (float)((g_rng >> 11) & 0xFFFFFF) / 16777216.0f;
}

static float ref_mul(float a, float b) { return (a == 0.0f || b == 0.0f) ? 0.0f : a * b; }
static float ref_clamp_away(float t) {
    const float lo = 0x1p-64f, hi = 0x1p64f;
    if (t > 0.0f || (t == 0.0f && !signbit(t))) return t < lo ? lo : t > hi ? hi : t;
    return t > -lo ? -lo : t < -hi ? -hi : t;
}

static void ref_fetch(const VState* s, const float in[16][4], const float c[192][4], uint32_t mux, uint32_t reg,
                      uint32_t vidx, uint32_t cidx, int rel, uint32_t neg, const uint32_t sw[4], float out[4]) {
    const float* src;
    static const float zero[4];
    if (mux == 1)
        src = reg == 12 ? s->o[0] : reg < 12 ? s->r[reg] : zero;
    else if (mux == 2)
        src = in[vidx];
    else if (mux == 3) {
        int k = rel ? s->a0 + (int)cidx : (int)cidx;
        k = k < 0 ? 0 : k > 191 ? 191 : k;
        src = c[k];
    } else
        src = zero;
    for (int i = 0; i < 4; i++) out[i] = neg ? -src[sw[i]] : src[sw[i]];
}

static void ref_write(float* dst, uint32_t mask, const float v[4]) {
    for (int i = 0; i < 4; i++)
        if (mask & (8u >> i)) dst[i] = v[i];
}

static void ref_run(const uint32_t* prog, uint32_t n, const float in[16][4], const float c[192][4], VState* s) {
    memset(s, 0, sizeof *s);
    for (int i = 0; i < 16; i++) s->o[i][3] = 1.0f;
    for (uint32_t k = 0; k < n; k++) {
        const uint32_t* t = prog + 4 * k;
        uint32_t d1 = t[1], d2 = t[2], d3 = t[3];
        uint32_t ilu = (d1 >> 25) & 7, mac = (d1 >> 21) & 15, cidx = (d1 >> 13) & 0xFF, vidx = (d1 >> 9) & 15;
        int rel = (d3 >> 1) & 1;
        uint32_t swa[4] = {(d1 >> 6) & 3, (d1 >> 4) & 3, (d1 >> 2) & 3, d1 & 3};
        uint32_t swb[4] = {(d2 >> 23) & 3, (d2 >> 21) & 3, (d2 >> 19) & 3, (d2 >> 17) & 3};
        uint32_t swc[4] = {(d2 >> 8) & 3, (d2 >> 6) & 3, (d2 >> 4) & 3, (d2 >> 2) & 3};
        float A[4], B[4], C[4], M[4] = {0}, I[4] = {0};
        ref_fetch(s, in, c, (d2 >> 26) & 3, (d2 >> 28) & 15, vidx, cidx, rel, (d1 >> 8) & 1, swa, A);
        ref_fetch(s, in, c, (d2 >> 11) & 3, (d2 >> 13) & 15, vidx, cidx, rel, (d2 >> 25) & 1, swb, B);
        ref_fetch(s, in, c, (d3 >> 28) & 3, ((d2 & 3) << 2) | ((d3 >> 30) & 3), vidx, cidx, rel, (d2 >> 10) & 1, swc,
                  C);
        int new_a0 = s->a0;
        switch (mac) {
        case 1: memcpy(M, A, 16); break;
        case 2: for (int i = 0; i < 4; i++) M[i] = ref_mul(A[i], B[i]); break;
        case 3: for (int i = 0; i < 4; i++) M[i] = A[i] + C[i]; break;
        case 4: for (int i = 0; i < 4; i++) M[i] = ref_mul(A[i], B[i]) + C[i]; break;
        case 5: M[0] = M[1] = M[2] = M[3] = A[0] * B[0] + A[1] * B[1] + A[2] * B[2]; break;
        case 6: M[0] = M[1] = M[2] = M[3] = A[0] * B[0] + A[1] * B[1] + A[2] * B[2] + B[3]; break;
        case 7: M[0] = M[1] = M[2] = M[3] = A[0] * B[0] + A[1] * B[1] + A[2] * B[2] + A[3] * B[3]; break;
        case 8: M[0] = 1, M[1] = A[1] * B[1], M[2] = A[2], M[3] = B[3]; break;
        case 9: for (int i = 0; i < 4; i++) M[i] = fminf(A[i], B[i]); break;
        case 10: for (int i = 0; i < 4; i++) M[i] = fmaxf(A[i], B[i]); break;
        case 11: for (int i = 0; i < 4; i++) M[i] = A[i] < B[i]; break;
        case 12: for (int i = 0; i < 4; i++) M[i] = A[i] >= B[i]; break;
        case 13: new_a0 = (int)floorf(A[0] + 0.001f); break;
        }
        float x = C[0];
        switch (ilu) {
        case 1: memcpy(I, C, 16); break;
        case 2: I[0] = I[1] = I[2] = I[3] = 1.0f / x; break;
        case 3: I[0] = I[1] = I[2] = I[3] = ref_clamp_away(1.0f / x); break;
        case 4: I[0] = I[1] = I[2] = I[3] = x == 0 ? INFINITY : isinf(x) ? 0.0f : 1.0f / sqrtf(fabsf(x)); break;
        case 5: I[0] = exp2f(floorf(x)), I[1] = x - floorf(x), I[2] = exp2f(x), I[3] = 1; break;
        case 6: {
            float a = fabsf(x);
            if (a == 0) {
                I[0] = I[2] = -INFINITY, I[1] = I[3] = 1;
            } else {
                float e = floorf(log2f(a));
                I[0] = e, I[1] = a / exp2f(e), I[2] = log2f(a), I[3] = 1;
            }
            break;
        }
        case 7: {
            float sx = fmaxf(C[0], 0), sy = fmaxf(C[1], 0), sw = C[3];
            float eps = 1.0f / 256.0f;
            sw = sw < -(128 - eps) ? -(128 - eps) : sw > 128 - eps ? 128 - eps : sw;
            I[0] = 1, I[1] = sx, I[2] = sx > 0 ? exp2f(sw * log2f(sy)) : 0, I[3] = 1;
            break;
        }
        }
        uint32_t mac_mask = (d3 >> 24) & 15, out_r = (d3 >> 20) & 15, ilu_mask = (d3 >> 16) & 15;
        uint32_t o_mask = (d3 >> 12) & 15, orb = (d3 >> 11) & 1, oaddr = (d3 >> 3) & 0xFF, omux = (d3 >> 2) & 1;
        int paired = mac && ilu;
        if (mac == 13)
            s->a0 = new_a0;
        else if (mac && mac_mask && !(paired && out_r == 1))
            ref_write(out_r == 12 ? s->o[0] : s->r[out_r], mac_mask, M);
        if (ilu && ilu_mask) {
            uint32_t rr = paired ? 1 : out_r;
            ref_write(rr == 12 ? s->o[0] : s->r[rr], ilu_mask, I);
        }
        if (o_mask && orb == 1 && ((omux == 0 && mac && mac != 13) || (omux == 1 && ilu))) {
            const float* v = omux == 0 ? M : I;
            if ((oaddr & 15) == 5) {
                float f[4] = {v[(o_mask & 1) ? 3 : (o_mask & 2) ? 2 : (o_mask & 4) ? 1 : 0], 0, 0, 0};
                ref_write(s->o[5], 8, f);
            } else {
                ref_write(s->o[oaddr & 15], o_mask, v);
            }
        }
        if (d3 & 1) break;
    }
}

static int close_enough(float got, float want, float tol) {
    if (isnan(want)) return isnan(got);
    if (isinf(want)) return isinf(got) && signbit(got) == signbit(want);
    return fabsf(got - want) <= tol * fmaxf(1.0f, fabsf(want));
}

// Runs every vertex program on random vertices through the generated GLSL
// (transform feedback) and through ref_run; compares every output.
static void test_vsh_reference(int nverts) {
    fprintf(stderr, "functional: every vertex program vs a CPU interpreter (%d random vertices each)\n", nverts);
    enum { NOUT = 4 * 7 + 1 };
    static const char* const names[] = {"gl_Position", "pon_D0", "pon_D1", "pon_T0", "pon_T1",
                                        "pon_T2",      "pon_T3", "pon_Depth"};
    float* in = (float*)malloc(sizeof(float) * 64 * (size_t)nverts);
    float* tf = (float*)malloc(sizeof(float) * NOUT * (size_t)nverts);
    int bad_programs = 0, compared = 0;
    float worst = 0;
    const char* worst_name = "";
    GLuint vao, vbo[2], tfb;
    glGenVertexArrays(1, &vao);
    glGenBuffers(2, vbo);
    glGenBuffers(1, &tfb);
    for (int f = 0; f < g_nvsh; f++) {
        uint32_t n;
        const uint32_t* prog = vsh_program(&g_vsh[f], &n);
        for (int packed = 0; packed < 2; packed++) {
            PonVshInfo vi = {0};
            vi.depth_mode = PON_DEPTH_W;
            vi.specular_enable = 1;
            if (packed) vi.packed_attrs = 1u << 2;   // v2 as NORMPACKED3
            char* glsl = pon_vsh_to_glsl(prog, n, &vi, g_vsh[f].name);
            int failed = 0;
            GLuint vs = compile_check(GL_VERTEX_SHADER, glsl, g_vsh[f].name, &failed);
            free(glsl);
            if (!vs) {
                bad_programs++;
                continue;
            }
            GLuint p = glCreateProgram();
            glAttachShader(p, vs);
            glTransformFeedbackVaryings(p, 8, names, GL_INTERLEAVED_ATTRIBS);
            glLinkProgram(p);
            glDeleteShader(vs);
            GLint ok = 0;
            glGetProgramiv(p, GL_LINK_STATUS, &ok);
            if (!ok) {
                fprintf(stderr, "FAIL link (transform feedback) %s\n", g_vsh[f].name);
                bad_programs++;
                glDeleteProgram(p);
                continue;
            }
            GLuint idx = glGetUniformBlockIndex(p, "PonVertex");
            glUniformBlockBinding(p, idx, PON_UBO_VERTEX);
            // Random constants and vertices; packed v2 dwords.
            memset(&g_vu, 0, sizeof g_vu);
            for (int i = 0; i < 192; i++)
                for (int j = 0; j < 4; j++) g_vu.c[i][j] = frand(-2, 2);
            g_vu.surface[0] = 640, g_vu.surface[1] = 480;
            g_vu.zclip[0] = 1000, g_vu.zclip[1] = 16777215.0f, g_vu.zclip[2] = 16777215.0f;
            g_vu.zclip[3] = 1 / 16777215.0f;
            upload_uniforms();
            int32_t* packed_v2 = (int32_t*)malloc(sizeof(int32_t) * (size_t)nverts);
            for (int v = 0; v < nverts; v++) {
                for (int j = 0; j < 64; j++) in[v * 64 + j] = frand(-2, 2);
                uint32_t x = (uint32_t)(int)frand(-1024, 1024) & 0x7FF, y = (uint32_t)(int)frand(-1024, 1024) & 0x7FF;
                uint32_t z = (uint32_t)(int)frand(-512, 512) & 0x3FF;
                packed_v2[v] = (int32_t)(x | (y << 11) | (z << 22));
            }
            glUseProgram(p);
            glBindVertexArray(vao);
            glBindBuffer(GL_ARRAY_BUFFER, vbo[0]);
            glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(sizeof(float) * 64 * (size_t)nverts), in, GL_STATIC_DRAW);
            for (int a = 0; a < 16; a++) {
                if (packed && a == 2) continue;
                glEnableVertexAttribArray((GLuint)a);
                glVertexAttribPointer((GLuint)a, 4, GL_FLOAT, GL_FALSE, 64 * 4, (void*)(intptr_t)(a * 16));
            }
            if (packed) {
                glBindBuffer(GL_ARRAY_BUFFER, vbo[1]);
                glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(4 * (size_t)nverts), packed_v2, GL_STATIC_DRAW);
                glEnableVertexAttribArray(2);
                glVertexAttribIPointer(2, 1, GL_INT, 4, NULL);
            }
            glBindBuffer(GL_TRANSFORM_FEEDBACK_BUFFER, tfb);
            glBufferData(GL_TRANSFORM_FEEDBACK_BUFFER, (GLsizeiptr)(sizeof(float) * NOUT * (size_t)nverts), NULL,
                         GL_STATIC_READ);
            glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 0, tfb);
            glEnable(GL_RASTERIZER_DISCARD);
            glBeginTransformFeedback(GL_POINTS);
            glDrawArrays(GL_POINTS, 0, nverts);
            glEndTransformFeedback();
            glDisable(GL_RASTERIZER_DISCARD);
            glGetBufferSubData(GL_TRANSFORM_FEEDBACK_BUFFER, 0, (GLsizeiptr)(sizeof(float) * NOUT * (size_t)nverts), tf);
            for (int a = 0; a < 16; a++) glDisableVertexAttribArray((GLuint)a);

            int mismatches = 0;
            for (int v = 0; v < nverts; v++) {
                float vin[16][4];
                memcpy(vin, in + v * 64, sizeof vin);
                if (packed) {
                    int32_t w = packed_v2[v];
                    vin[2][0] = (float)((w << 21) >> 21) / 1023.0f;
                    vin[2][1] = (float)((w << 10) >> 21) / 1023.0f;
                    vin[2][2] = (float)(w >> 22) / 511.0f;
                    vin[2][3] = 1.0f;
                }
                VState s;
                ref_run(prog, n, vin, g_vu.c, &s);
                // Expected varyings (shaders.h "Position").
                float want[NOUT];
                float px = truncf(s.o[0][0] * 16.0f) / 16.0f, py = truncf(s.o[0][1] * 16.0f) / 16.0f;
                float w = ref_clamp_away(s.o[0][3]);
                want[0] = (2.0f * px / 640.0f - 1.0f) * w;
                want[1] = (2.0f * py / 480.0f - 1.0f) * w;
                want[2] = (2.0f * (w - 1000.0f) / (16777215.0f - 1000.0f) - 1.0f) * w;
                want[3] = w;
                const int outs[6] = {3, 4, 9, 10, 11, 12};
                for (int k = 0; k < 6; k++)
                    for (int j = 0; j < 4; j++) {
                        float x = s.o[outs[k]][j];
                        if (k < 2) x = isnan(x) ? 1.0f : x < 0 ? 0 : x > 1 ? 1 : x;
                        want[4 + 4 * k + j] = x;
                    }
                want[28] = w;
                const float* got = tf + v * NOUT;
                for (int j = 0; j < NOUT; j++) {
                    // Positions: one 1/16-pixel step of the snapping, scaled to clip space.
                    float tol = 2e-3f;
                    float extra = j < 2 ? fabsf(w) * (2.0f / (j == 0 ? 640.0f : 480.0f)) / 16.0f * 1.01f : 0.0f;
                    int ok = close_enough(got[j], want[j], tol) || fabsf(got[j] - want[j]) <= extra + tol;
                    if (!ok && !isnan(want[j]) && !isinf(want[j])) {
                        float err = fabsf(got[j] - want[j]) / fmaxf(1.0f, fabsf(want[j]));
                        if (err > worst) worst = err, worst_name = g_vsh[f].name;
                    }
                    if (!ok) {
                        if (mismatches < 3 && g_verbose)
                            fprintf(stderr, "  %s%s vertex %d output %d: got %g want %g\n", g_vsh[f].name,
                                    packed ? " (packed v2)" : "", v, j, got[j], want[j]);
                        mismatches++;
                    }
                }
                compared++;
            }
            if (mismatches) {
                fprintf(stderr, "  MISMATCH %s%s: %d values differ\n", g_vsh[f].name, packed ? " (packed v2)" : "",
                        mismatches);
                bad_programs++;
            }
            free(packed_v2);
            glDeleteProgram(p);
        }
    }
    glDeleteBuffers(2, vbo);
    glDeleteBuffers(1, &tfb);
    glDeleteVertexArrays(1, &vao);
    free(in);
    free(tf);
    expect(bad_programs == 0, "%d programs x 2 variants, %d vertices compared, %d programs differ%s%s", g_nvsh, compared,
           bad_programs, worst > 0 ? ", worst relative error in " : "", worst > 0 ? worst_name : "");
}

// ---- CPU reference for the register combiners -----------------------------------------------
// The NV2A combiner equations written from the register combiner description
// (NV_register_combiners / the XDK's D3DPIXELSHADERDEF), compared with the
// generated fragment shader on random colours, constants and 1x1 textures.
typedef struct CState {
    float reg[16][4];   // by PS_REGISTER number
    float stage_c0[9][4], stage_c1[9][4];
    int flags;          // PSCombinerCount >> 8
} CState;

static void cref_input(const CState* s, int stage, uint32_t byte, int alpha, float out[3]) {
    int r = byte & 15, chan = byte & 0x10, map = byte & 0xE0;
    const float* v = s->reg[r];
    if (r == 1) v = s->stage_c0[stage == 8 ? 8 : (s->flags & 0x10) ? stage : 0];
    if (r == 2) v = s->stage_c1[stage == 8 ? 8 : (s->flags & 0x100) ? stage : 0];
    float x[3];
    if (alpha)
        x[0] = x[1] = x[2] = chan ? v[3] : v[2];
    else if (chan)
        x[0] = x[1] = x[2] = v[3];
    else
        x[0] = v[0], x[1] = v[1], x[2] = v[2];
    for (int i = 0; i < 3; i++) {
        float p = fmaxf(x[i], 0.0f), y;
        switch (map) {
        case 0x00: y = p; break;
        case 0x20: y = 1.0f - fminf(p, 1.0f); break;
        case 0x40: y = 2.0f * p - 1.0f; break;
        case 0x60: y = 1.0f - 2.0f * p; break;
        case 0x80: y = p - 0.5f; break;
        case 0xA0: y = 0.5f - p; break;
        case 0xC0: y = x[i]; break;
        default: y = -x[i]; break;
        }
        out[i] = y;
    }
}

static float cref_map(float x, int mapping) {
    switch (mapping) {
    case 0x08: x -= 0.5f; break;
    case 0x10: x *= 2.0f; break;
    case 0x18: x = (x - 0.5f) * 2.0f; break;
    case 0x20: x *= 4.0f; break;
    case 0x30: x /= 2.0f; break;
    }
    return x < -1 ? -1 : x > 1 ? 1 : x;
}

static void cref_stage(CState* s, int stage, const PonPshDef* d) {
    float res[2][3][3];   // [portion][ab, cd, sum][component]
    uint32_t outs[2] = {d->rgb_outputs[stage], d->alpha_outputs[stage]};
    for (int portion = 0; portion < 2; portion++) {
        uint32_t in = portion ? d->alpha_inputs[stage] : d->rgb_inputs[stage];
        uint32_t fl = outs[portion] >> 12;
        float a[3], b[3], c[3], dd[3];
        cref_input(s, stage, in >> 24, portion, a);
        cref_input(s, stage, (in >> 16) & 0xFF, portion, b);
        cref_input(s, stage, (in >> 8) & 0xFF, portion, c);
        cref_input(s, stage, in & 0xFF, portion, dd);
        float ab[3], cd[3];
        for (int i = 0; i < 3; i++) ab[i] = a[i] * b[i], cd[i] = c[i] * dd[i];
        if (!portion && (fl & 2)) ab[0] = ab[1] = ab[2] = a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
        if (!portion && (fl & 1)) cd[0] = cd[1] = cd[2] = c[0] * dd[0] + c[1] * dd[1] + c[2] * dd[2];
        int msb = s->flags & 1;
        float r0a = s->reg[12][3];
        int pick_cd = msb ? r0a >= 0.5f : ((int)lrintf(fminf(fmaxf(r0a, 0), 1) * 255.0f) & 1);
        for (int i = 0; i < 3; i++) {
            float sum = (fl & 4) ? (pick_cd ? cd[i] : ab[i]) : ab[i] + cd[i];
            res[portion][0][i] = cref_map(ab[i], fl & 0x38);
            res[portion][1][i] = cref_map(cd[i], fl & 0x38);
            res[portion][2][i] = cref_map(sum, fl & 0x38);
        }
    }
    // Writes: rgb portion (with blue-to-alpha), then the alpha portion.
    for (int portion = 0; portion < 2; portion++) {
        uint32_t o = outs[portion], fl = o >> 12;
        int dst[3] = {(int)((o >> 4) & 15), (int)(o & 15), (int)((o >> 8) & 15)};
        for (int k = 0; k < 3; k++) {
            int r = dst[k];
            if (!(r == 4 || r == 5 || (r >= 8 && r <= 13))) continue;
            if (portion)
                s->reg[r][3] = res[1][k][0];
            else {
                for (int i = 0; i < 3; i++) s->reg[r][i] = res[0][k][i];
                if ((k == 0 && (fl & 0x80)) || (k == 1 && (fl & 0x40))) s->reg[r][3] = res[0][k][2];
            }
        }
    }
}

static void cref_final(CState* s, uint32_t abcd, uint32_t efg, float out[4]) {
    float e[3], f[3];
    cref_input(s, 8, efg >> 24, 0, e);
    cref_input(s, 8, (efg >> 16) & 0xFF, 0, f);
    for (int i = 0; i < 3; i++) s->reg[15][i] = e[i] * f[i];
    s->reg[15][3] = 0;
    int fl = efg & 0xFF;
    for (int i = 0; i < 3; i++) {
        float v1 = (fl & 0x40) ? 1 - s->reg[5][i] : s->reg[5][i];
        float r0 = (fl & 0x20) ? 1 - s->reg[12][i] : s->reg[12][i];
        float x = v1 + r0;
        if (fl & 0x80) x = x < 0 ? 0 : x > 1 ? 1 : x;
        s->reg[14][i] = x;
    }
    s->reg[14][3] = 0;
    float a[3], b[3], c[3], d[3], g[3];
    cref_input(s, 8, abcd >> 24, 0, a);
    cref_input(s, 8, (abcd >> 16) & 0xFF, 0, b);
    cref_input(s, 8, (abcd >> 8) & 0xFF, 0, c);
    cref_input(s, 8, abcd & 0xFF, 0, d);
    cref_input(s, 8, (efg >> 8) & 0xFF, 1, g);
    for (int i = 0; i < 3; i++) {
        float x = a[i] * b[i] + (1 - a[i]) * c[i] + d[i];
        out[i] = x < 0 ? 0 : x > 1 ? 1 : x;
    }
    out[3] = g[0] < 0 ? 0 : g[0] > 1 ? 1 : g[0];
}

static float sign_d3d(float x) { return (x * 255.0f - 128.0f) / 127.0f; }

static void test_psh_reference(int trials) {
    fprintf(stderr, "functional: every pixel program vs a CPU combiner model (%d random states each)\n", trials);
    static const char vs_src[] =
        "#version 410 core\n"
        "layout(location = 0) in vec2 pos;\n"
        "uniform vec4 d0, d1, tc[4];\n"
        "uniform float fogf;\n"
        "out vec4 pon_D0, pon_D1, pon_T0, pon_T1, pon_T2, pon_T3;\n"
        "out float pon_Fog, pon_Depth;\n"
        "void main() {\n"
        "  pon_D0 = d0; pon_D1 = d1; pon_T0 = tc[0]; pon_T1 = tc[1]; pon_T2 = tc[2]; pon_T3 = tc[3];\n"
        "  pon_Fog = fogf; pon_Depth = 0.0;\n"
        "  gl_Position = vec4(pos, 0.0, 1.0);\n"
        "}\n";
    Target t = make_target(4, 4);
    glDisable(GL_DEPTH_TEST);
    GLuint tex2d[4], cube;
    glGenTextures(4, tex2d);
    glGenTextures(1, &cube);
    int bad = 0, compared = 0;
    float worst = 0;
    for (int f = 0; f < g_npsh; f++) {
        const PonPshDef* def = psh_def(&g_psh[f]);
        PonPshState st = {0};
        default_tex_types(def, &st);
        st.specular_enable = 1;
        char* fs = pon_psh_to_glsl(def, &st, g_psh[f].name);
        GLuint prog = pon_shader_link(vs_src, fs, g_psh[f].name);
        free(fs);
        if (!prog) {
            bad++;
            continue;
        }
        glUseProgram(prog);
        uint32_t modes = pon_psh_texture_modes(def, &st);
        int mismatches = 0;
        for (int trial = 0; trial < trials; trial++) {
            CState s;
            memset(&s, 0, sizeof s);
            s.flags = (int)(def->combiner_count >> 8);
            // Random inputs.
            float d0[4], d1[4], tc[4][4], fogc[4], fogf = frand(0, 1);
            for (int i = 0; i < 4; i++) d0[i] = frand(0, 1), d1[i] = frand(0, 1), fogc[i] = frand(0, 1);
            memset(&g_pu, 0, sizeof g_pu);
            pon_psh_uniforms_from_def(&g_pu, def);
            for (int r = 0; r < 8; r++) {
                float k[4] = {frand(-0.2f, 1.2f), frand(-0.2f, 1.2f), frand(-0.2f, 1.2f), frand(-0.2f, 1.2f)};
                pon_psh_set_constant(&g_pu, def, (uint32_t)r, k);
            }
            memcpy(g_pu.fog_color, fogc, sizeof fogc);
            upload_uniforms();
            uint8_t texel[4][4], faces[6][4];
            for (int i = 0; i < 4; i++)
                for (int j = 0; j < 4; j++) texel[i][j] = (uint8_t)frand(0, 256);
            for (int i = 0; i < 6; i++)
                for (int j = 0; j < 4; j++) faces[i][j] = (uint8_t)frand(0, 256);
            for (int i = 0; i < 4; i++) {
                int m = (modes >> (5 * i)) & 31;
                for (int j = 0; j < 4; j++) tc[i][j] = frand(-0.2f, 1.2f);
                if (m == 1 || m == 15) tc[i][3] = 1.0f;
                if (m == 0x11 || m == 0xD || m == 0xE) {   // dot product rows
                    for (int j = 0; j < 3; j++) tc[i][j] = frand(-1, 1);
                }
                glActiveTexture(GL_TEXTURE0 + (GLenum)i);
                if (st.tex_type[i] == PON_TEX_CUBE) {
                    glBindTexture(GL_TEXTURE_CUBE_MAP, cube);
                    for (int k = 0; k < 6; k++)
                        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + (GLenum)k, 0, GL_RGBA8, 1, 1, 0, GL_RGBA,
                                     GL_UNSIGNED_BYTE, faces[k]);
                    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
                    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
                } else {
                    glBindTexture(GL_TEXTURE_2D, tex2d[i]);
                    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, texel[i]);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
                }
            }
            glUniform4fv(glGetUniformLocation(prog, "d0"), 1, d0);
            glUniform4fv(glGetUniformLocation(prog, "d1"), 1, d1);
            glUniform4fv(glGetUniformLocation(prog, "tc"), 4, &tc[0][0]);
            glUniform1f(glGetUniformLocation(prog, "fogf"), fogf);
            const float quad[8] = {-1, -1, 1, -1, -1, 1, 1, 1};
            const int layout[] = {0, 2};
            draw(GL_TRIANGLE_STRIP, quad, 4, 2, layout, 1);
            uint8_t px[4];
            glReadPixels(2, 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);

            // The CPU model.
            for (int i = 0; i < 9; i++) memcpy(s.stage_c0[i], g_pu.c0[i], 16), memcpy(s.stage_c1[i], g_pu.c1[i], 16);
            s.reg[3][0] = fogc[0], s.reg[3][1] = fogc[1], s.reg[3][2] = fogc[2], s.reg[3][3] = fogf;
            memcpy(s.reg[4], d0, 16);
            memcpy(s.reg[5], d1, 16);
            float dots[4] = {0};
            for (int i = 0; i < 4; i++) {
                int m = (modes >> (5 * i)) & 31;
                float* tv = s.reg[8 + i];
                const float* t0 = s.reg[8];
                switch (m) {
                case 0: tv[0] = tv[1] = tv[2] = 0, tv[3] = 1; break;
                case 1:
                case 15:
                    for (int j = 0; j < 4; j++) tv[j] = texel[i][j] / 255.0f;
                    break;
                case 4:
                    for (int j = 0; j < 4; j++) tv[j] = tc[i][j] < 0 ? 0 : tc[i][j] > 1 ? 1 : tc[i][j];
                    break;
                case 0x11:
                case 0xD:
                case 0xE:
                    dots[i] = tc[i][0] * sign_d3d(t0[0]) + tc[i][1] * sign_d3d(t0[1]) + tc[i][2] * sign_d3d(t0[2]);
                    tv[0] = tv[1] = tv[2] = tv[3] = 0;
                    if (m != 0x11) {
                        float x = dots[1], y = dots[2], z = dots[3], ax = fabsf(x), ay = fabsf(y), az = fabsf(z);
                        int face = (ax >= ay && ax >= az) ? (x > 0 ? 0 : 1) : (ay >= az) ? (y > 0 ? 2 : 3) : (z > 0 ? 4 : 5);
                        for (int j = 0; j < 4; j++) tv[j] = faces[face][j] / 255.0f;
                    }
                    break;
                default:
                    fprintf(stderr, "  (no CPU model for texture mode %d)\n", m);
                    break;
                }
            }
            s.reg[12][3] = ((modes & 31) != 0) ? s.reg[8][3] : 1.0f;
            int n = def->combiner_count & 0xFF;
            for (int i = 0; i < n; i++) cref_stage(&s, i, def);
            uint32_t abcd = def->final_abcd, efg = def->final_efg;
            if (!(abcd | efg)) abcd = 0x0E, efg = 0x1C80;   // D3D's default (specular on, no fog)
            float want[4];
            cref_final(&s, abcd, efg, want);
            int ok = 1;
            for (int j = 0; j < 4; j++) {
                float err = fabsf(px[j] / 255.0f - want[j]) * 255.0f;
                if (err > worst) worst = err;
                if (err > 1.6f) ok = 0;
            }
            if (!ok) {
                if (mismatches < 2 && g_verbose)
                    fprintf(stderr, "  %s trial %d: got %d %d %d %d want %.1f %.1f %.1f %.1f\n", g_psh[f].name, trial,
                            px[0], px[1], px[2], px[3], want[0] * 255, want[1] * 255, want[2] * 255, want[3] * 255);
                mismatches++;
            }
            compared++;
        }
        if (mismatches) {
            fprintf(stderr, "  MISMATCH %s: %d of %d trials\n", g_psh[f].name, mismatches, trials);
            bad++;
        }
        glDeleteProgram(prog);
    }
    glDeleteTextures(4, tex2d);
    glDeleteTextures(1, &cube);
    free_target(&t);
    expect(bad == 0, "%d programs, %d states compared, %d programs differ (worst %.2f / 255)", g_npsh, compared, bad,
           worst);
}

// ---- fuzzing: random programs must translate to GLSL that compiles ---------------------------
static void test_fuzz(int n) {
    fprintf(stderr, "fuzz: %d random vertex programs and %d random combiner programs\n", n, n);
    int vfail = 0, pfail = 0, vnull = 0, pnull = 0;
    uint32_t prog[PON_VSH_SLOTS * 4];
    for (int k = 0; k < n; k++) {
        uint32_t len = 1 + (uint32_t)frand(0, 40);
        for (uint32_t i = 0; i < len * 4; i++) {
            uint32_t x = (uint32_t)frand(0, 65536) | ((uint32_t)frand(0, 65536) << 16);
            prog[i] = x;
        }
        for (uint32_t i = 0; i < len; i++) {
            prog[4 * i + 3] &= ~1u;
            if ((prog[4 * i + 1] >> 21 & 15) > 13) prog[4 * i + 1] &= ~(15u << 21);   // valid MAC ops
            prog[4 * i + 3] = (prog[4 * i + 3] & ~(0xFFu << 3)) | ((uint32_t)(int)frand(0, 13) << 3);
        }
        prog[4 * (len - 1) + 3] |= 1;
        PonVshInfo vi = {0};
        vi.depth_mode = (uint8_t)(k % 3);
        vi.specular_enable = (uint8_t)(k & 1);
        vi.packed_attrs = (uint16_t)frand(0, 65536);
        vi.fog_mode = (uint8_t)(k % 8);
        char* glsl = pon_vsh_to_glsl(prog, len, &vi, "fuzz-vsh");
        if (!glsl) {
            vnull++;
            continue;
        }
        GLuint sh = compile_check(GL_VERTEX_SHADER, glsl, "fuzz vertex program", &vfail);
        if (sh) glDeleteShader(sh);
        free(glsl);
    }
    static const int valid_modes[4][19] = {
        {1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
        {1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0},
        {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 1, 1, 1, 0},
        {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 0, 1},
    };
    for (int k = 0; k < n; k++) {
        PonPshDef d;
        uint32_t* w = (uint32_t*)&d;
        for (size_t i = 0; i < sizeof d / 4; i++) w[i] = (uint32_t)frand(0, 65536) | ((uint32_t)frand(0, 65536) << 16);
        d.combiner_count = (uint32_t)frand(1, 9) | (d.combiner_count & 0x01011100u);
        d.texture_modes = 0;
        for (int i = 0; i < 4; i++) {
            int m;
            do m = (int)frand(0, 19); while (!valid_modes[i][m]);
            if (i == 2 && m == 0xB) {   // DOT_RFLCT_DIFF pairs with stage 3's DOT_RFLCT_SPEC
            }
            d.texture_modes |= (uint32_t)m << (5 * i);
        }
        if (k & 1) d.final_abcd = d.final_efg = 0;
        PonPshState st = {0};
        for (int i = 0; i < 4; i++) {
            st.tex_type[i] = (uint8_t)frand(0, 4);
            st.tex_flags[i] = (uint8_t)frand(0, 16);
        }
        st.alpha_test = (uint8_t)(k & 2);
        st.alpha_func = (uint8_t)frand(0, 8);
        st.fog_enable = (uint8_t)((k >> 2) & 1);
        st.specular_enable = (uint8_t)((k >> 3) & 1);
        st.depth_mode = (uint8_t)(k % 3);
        st.shadow_func = (uint8_t)frand(0, 8);
        char* glsl = pon_psh_to_glsl(&d, &st, "fuzz-psh");
        if (!glsl) {
            pnull++;
            continue;
        }
        GLuint sh = compile_check(GL_FRAGMENT_SHADER, glsl, "fuzz combiner program", &pfail);
        if (sh) glDeleteShader(sh);
        free(glsl);
    }
    expect(vfail == 0 && pfail == 0, "fuzz: vertex %d compile failures (%d rejected), pixel %d compile failures (%d rejected)",
           vfail, vnull, pfail, pnull);
}

// ---- main ------------------------------------------------------------------------------------
int main(int argc, char** argv) {
    const char* iso = NULL;
    const char* dump = NULL;
    int quick = 0, fuzz = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--iso") && i + 1 < argc)
            iso = argv[++i];
        else if (!strcmp(argv[i], "--dump") && i + 1 < argc)
            dump = argv[++i];
        else if (!strcmp(argv[i], "--fuzz") && i + 1 < argc)
            fuzz = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--quick"))
            quick = 1;
        else if (!strcmp(argv[i], "--verbose"))
            g_verbose = 1;
        else {
            fprintf(stderr, "usage: %s [--iso PATH] [--quick] [--fuzz N] [--dump NAME] [--verbose]\n", argv[0]);
            return 2;
        }
    }
    static char def_iso[512];
    if (!iso) {
        snprintf(def_iso, sizeof def_iso, "%s/tools/pon-xbox/pon.iso", getenv("HOME"));
        iso = getenv("PON_ISO") ? getenv("PON_ISO") : def_iso;
    }
    if (!pon_iso_open(iso)) {
        fprintf(stderr, "cannot open %s\n", iso);
        return 1;
    }
    pon_iso_list("Shaders", on_entry, NULL);
    qsort(g_vsh, (size_t)g_nvsh, sizeof(File), cmp_file);
    qsort(g_psh, (size_t)g_npsh, sizeof(File), cmp_file);
    fprintf(stderr, "disc: %d .xvu, %d .xpu in Shaders\\\n", g_nvsh, g_npsh);

    if (dump) {
        const File* v = find(g_vsh, g_nvsh, dump);
        const File* p = find(g_psh, g_npsh, dump);
        if (v) {
            uint32_t n;
            const uint32_t* prog = vsh_program(v, &n);
            char* d = pon_vsh_disassemble(prog, n);
            PonVshInfo vi = {0};
            vi.depth_mode = PON_DEPTH_W;
            vi.specular_enable = 1;
            char* g = pon_vsh_to_glsl(prog, n, &vi, dump);
            printf("%s\n%s", d, g ? g : "(error)\n");
            free(d);
            free(g);
        }
        if (p) {
            PonPshState st = {0};
            default_tex_types(psh_def(p), &st);
            st.specular_enable = 1;
            st.depth_mode = PON_DEPTH_W;
            char* d = pon_psh_disassemble(psh_def(p));
            char* g = pon_psh_to_glsl(psh_def(p), &st, dump);
            printf("%s\n%s", d, g ? g : "(error)\n");
            free(d);
            free(g);
        }
        if (!v && !p) fprintf(stderr, "%s: not found\n", dump);
        return v || p ? 0 : 1;
    }

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
    SDL_Window* win = SDL_CreateWindow("shadertest", 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (!win) {
        fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GLContext gl = SDL_GL_CreateContext(win);
    if (!gl) {
        fprintf(stderr, "SDL_GL_CreateContext: %s\n", SDL_GetError());
        return 1;
    }
    fprintf(stderr, "GL: %s / %s / GLSL %s\n", glGetString(GL_VERSION), glGetString(GL_RENDERER),
            glGetString(GL_SHADING_LANGUAGE_VERSION));

    int failed = 0, compiled = 0, bad_files = 0;
    Uint64 t0 = SDL_GetTicks();

    // Vertex programs: 3 depth modes x specular on/off, + one with packed attributes.
    static GLuint vs_obj[128];
    for (int i = 0; i < g_nvsh; i++) {
        File* f = &g_vsh[i];
        uint32_t n;
        if (!f->data || f->size < 4) {
            fprintf(stderr, "FAIL %s: unreadable\n", f->name);
            bad_files++;
            continue;
        }
        const uint32_t* prog = vsh_program(f, &n);
        uint16_t type;
        memcpy(&type, f->data, 2);
        uint32_t len = pon_vsh_length(prog, n);
        if (type != 0x2078 || f->size != 4 + 16 * n || len != n) {
            fprintf(stderr, "FAIL %s: header 0x%04X, %u instructions, size %u, FINAL at %u\n", f->name, type, n, f->size,
                    len);
            bad_files++;
        }
        for (int v = 0; v < 7; v++) {
            PonVshInfo vi = {0};
            vi.depth_mode = (uint8_t)(v % 3);
            vi.specular_enable = (uint8_t)((v / 3) & 1);
            if (v == 6) vi.packed_attrs = 0x1184;   // v2, v7, v8, v12 (the game's packed registers)
            char* glsl = pon_vsh_to_glsl(prog, n, &vi, f->name);
            if (!glsl) {
                failed++;
                continue;
            }
            char what[96];
            snprintf(what, sizeof what, "%s variant %d", f->name, v);
            GLuint sh = compile_check(GL_VERTEX_SHADER, glsl, what, &failed);
            if (sh) compiled++;
            if (v == 4 && sh)   // W, specular on: kept for the link test
                vs_obj[i] = sh;
            else if (sh)
                glDeleteShader(sh);
            free(glsl);
        }
    }
    int vs_compiled = compiled;
    fprintf(stderr, "vertex: %d programs, %d shaders compiled, %d failures\n", g_nvsh, vs_compiled, failed);

    // Pixel programs: the default texture types and several other states.
    static GLuint fs_obj[64];
    int fs_failed = 0, fs_compiled = 0;
    for (int i = 0; i < g_npsh; i++) {
        File* f = &g_psh[i];
        if (!f->data || f->size != 4 + sizeof(PonPshDef) || memcmp(f->data, "PSB0", 4)) {
            fprintf(stderr, "FAIL %s: size %u / magic\n", f->name, f->size);
            bad_files++;
            continue;
        }
        const PonPshDef* def = psh_def(f);
        int nvariants = quick ? 4 : 40;
        for (int v = 0; v < nvariants; v++) {
            PonPshState st = {0};
            default_tex_types(def, &st);
            st.specular_enable = 1;
            st.depth_mode = PON_DEPTH_W;
            switch (v) {
            case 0: break;
            case 1: st.depth_mode = PON_DEPTH_Z; st.specular_enable = 0; break;
            case 2: st.alpha_test = 1; st.alpha_func = 4; break;
            case 3: st.fog_enable = 1; break;
            default:
                if (v < 4 + 16) {   // alpha functions x fog
                    st.alpha_test = 1;
                    st.alpha_func = (uint8_t)(v & 7);
                    st.fog_enable = (uint8_t)((v >> 3) & 1);
                } else {   // texture types and flags per stage
                    int k = v - 20;
                    for (int s = 0; s < 4; s++) {
                        if (st.tex_type[s] == PON_TEX_NONE && (k & 1)) continue;
                        st.tex_type[s] = (uint8_t)(((k + s) % 3) + 1);
                        st.tex_flags[s] = (uint8_t)((k >> 2) & 3);   // rect, alphakill
                        if (k >= 16) st.tex_flags[s] = PON_TEXF_DEPTH24, st.shadow_func = (uint8_t)(k & 7);
                    }
                }
                break;
            }
            char* glsl = pon_psh_to_glsl(def, &st, f->name);
            if (!glsl) {
                fs_failed++;
                continue;
            }
            char what[96];
            snprintf(what, sizeof what, "%s variant %d", f->name, v);
            GLuint sh = compile_check(GL_FRAGMENT_SHADER, glsl, what, &fs_failed);
            if (sh) fs_compiled++;
            if (v == 0 && sh)
                fs_obj[i] = sh;
            else if (sh)
                glDeleteShader(sh);
            free(glsl);
        }
    }
    // The fixed-function default.
    {
        PonPshState st = {0};
        st.tex_type[0] = PON_TEX_2D;
        st.specular_enable = 1;
        char* glsl = pon_psh_to_glsl(NULL, &st, "fixed-function");
        GLuint sh = glsl ? compile_check(GL_FRAGMENT_SHADER, glsl, "fixed-function", &fs_failed) : 0;
        if (sh) fs_compiled++, glDeleteShader(sh);
        free(glsl);
    }
    fprintf(stderr, "pixel: %d programs, %d shaders compiled, %d failures\n", g_npsh, fs_compiled, fs_failed);

    // Every vertex program with every pixel program.
    int linked = 0, link_failed = 0;
    for (int i = 0; i < g_nvsh; i++) {
        for (int j = 0; j < g_npsh; j++) {
            if (!vs_obj[i] || !fs_obj[j]) continue;
            if (quick && j > 2) break;
            GLuint p = glCreateProgram();
            glAttachShader(p, vs_obj[i]);
            glAttachShader(p, fs_obj[j]);
            glLinkProgram(p);
            GLint ok = 0;
            glGetProgramiv(p, GL_LINK_STATUS, &ok);
            if (ok) {
                linked++;
            } else {
                char log[2048];
                glGetProgramInfoLog(p, sizeof log, NULL, log);
                fprintf(stderr, "FAIL link %s + %s: %s\n", g_vsh[i].name, g_psh[j].name, log);
                link_failed++;
            }
            glDeleteProgram(p);
        }
    }
    fprintf(stderr, "link: %d programs linked, %d failures\n", linked, link_failed);

    // The cache path.
    {
        const File* v = find(g_vsh, g_nvsh, "SG_Shader_4BoneLit.xvu");
        const File* p = find(g_psh, g_npsh, "SG_Shader_CharacterLit.xpu");
        if (v && p) {
            uint32_t n;
            const uint32_t* prog = vsh_program(v, &n);
            PonVshInfo vi = {0};
            PonPshState st = {0};
            default_tex_types(psh_def(p), &st);
            unsigned a = pon_shader_program(0, prog, n, &vi, 0, psh_def(p), &st);
            unsigned b = pon_shader_program(pon_vsh_key(prog, n, &vi), prog, n, &vi, pon_psh_key(psh_def(p), &st),
                                            psh_def(p), &st);
            expect(a && a == b, "pon_shader_program caches (%u, %u)", a, b);
            pon_shader_cache_clear();
        }
    }

    test_screen();
    test_wbuffer(PON_DEPTH_W);
    test_wbuffer(PON_DEPTH_W_FAST);
    test_saturation();
    test_vsh_reference(quick ? 16 : 256);
    test_psh_reference(quick ? 8 : 64);
    test_fuzz(fuzz ? fuzz : quick ? 50 : 500);
    GLenum err = glGetError();
    expect(err == GL_NO_ERROR, "glGetError = 0x%X", err);

    fprintf(stderr,
            "\nSUMMARY: %d .xvu + %d .xpu read (%d bad); vertex shaders compiled %d (failures %d); pixel shaders "
            "compiled %d (failures %d); programs linked %d (failures %d); functional checks %d passed, %d failed; "
            "%.1f s\n",
            g_nvsh, g_npsh, bad_files, vs_compiled, failed, fs_compiled, fs_failed, linked, link_failed, g_func_pass,
            g_func_fail, (SDL_GetTicks() - t0) / 1000.0);
    SDL_GL_DestroyContext(gl);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return (failed || fs_failed || link_failed || bad_files || g_func_fail) ? 1 : 0;
}
#endif   // PON_SHADERS_TEST
