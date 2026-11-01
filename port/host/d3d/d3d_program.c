// d3d_program.c - the GL program and uniforms of a draw, through the d3d-shaders module
// (port/host/d3d/shaders/shaders.h: NV2A vertex programs and register combiners to GLSL).
//
// Per draw: the vertex program the game loaded (LoadVertexShaderProgram: header dword with
// the instruction count, then 16-byte instructions), the pixel shader (D3DPIXELSHADERDEF at
// handle + 0xC, or the fixed-function default for handle 0), the depth mode and what is
// bound at each texture stage select a cached program; the constants go into two uniform
// blocks (PonVertex, PonPixel) appended to a streaming buffer.
//
// Pixel shader constants follow the XDK: SetPixelShader loads the definition's own
// constants, SetPixelShaderConstant writes (8-bit quantised) through PSC0/PSC1Mapping.
//
// PON_D3D_FALLBACK=1 draws only screen-space draws with a trivial program (debugging).
#include "d3d_internal.h"
#include "shaders/shaders.h"

bool g_d3d_draw_up;   // the current draw is DrawVerticesUP (set by d3d_draw.c)

// ---- pixel shader constants ------------------------------------------------------------------
static PonPshUniforms g_psu;
static PonPshDef g_ff_def;
static bool g_ff_def_made;

static const PonPshDef* ps_def(u32 handle) {
    if (!handle) {
        if (!g_ff_def_made) {
            pon_psh_def_fixed_function(&g_ff_def);
            g_ff_def_made = true;
        }
        return &g_ff_def;
    }
    return (const PonPshDef*)gptr(rd32(handle + 8));
}

void d3d_ps_set(u32 handle) { pon_psh_uniforms_from_def(&g_psu, ps_def(handle)); }

void d3d_ps_constant(u32 reg, const float v[4]) { pon_psh_set_constant(&g_psu, ps_def(g_d3d.ps), reg, v); }

// ---- uniform buffer ring ------------------------------------------------------------------------
#define UBO_RING (8u << 20)
static GLuint g_ubo;
static u32 g_ubo_off;
static GLint g_ubo_align = 256;
static PonVshUniforms g_last_vu;
static PonPshUniforms g_last_pu;
static u32 g_last_vu_off = ~0u, g_last_pu_off = ~0u;

u32 d3d_stream_put(GLenum target, GLuint buf, u32* off, u32 cap, u32 align, const void* data, u32 size);

static u32 ubo_put(const void* data, u32 size) {
    u32 before = g_ubo_off;
    u32 at = d3d_stream_put(GL_UNIFORM_BUFFER, g_ubo, &g_ubo_off, UBO_RING, (u32)g_ubo_align, data, size);
    if (at < before) g_last_vu_off = g_last_pu_off = ~0u;   // orphaned: older blocks are gone
    return at;
}

static void ubo_init(void) {
    glGenBuffers(1, &g_ubo);
    glBindBuffer(GL_UNIFORM_BUFFER, g_ubo);
    glBufferData(GL_UNIFORM_BUFFER, UBO_RING, NULL, GL_STREAM_DRAW);
    glGetIntegerv(GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT, &g_ubo_align);
    if (g_ubo_align < 16) g_ubo_align = 16;
}

// ---- the fallback (PON_D3D_FALLBACK=1) ------------------------------------------------------
static GLuint g_fb_prog;
static GLint g_fb_vp, g_fb_rt, g_fb_tscale, g_fb_afunc, g_fb_aref, g_fb_t0;

static GLuint compile(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, NULL);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[4096];
        glGetShaderInfoLog(s, sizeof log, NULL, log);
        pon_log("d3d", "fallback shader: %s", log);
    }
    return s;
}

static void fallback_init(void) {
    static const char* vs =
        "#version 410 core\n"
        "layout(location = 0) in vec4 v0;\n"
        "layout(location = 3) in vec4 v3;\n"
        "layout(location = 9) in vec4 v9;\n"
        "uniform vec4 u_vp;\n"
        "uniform vec2 u_rt;\n"
        "out vec4 col;\n"
        "out vec2 uv;\n"
        "void main() {\n"
        "  vec2 p = u_vp.xy + v0.xy * u_vp.zw;\n"
        "  gl_Position = vec4(p / u_rt * 2.0 - 1.0, 0.0, 1.0);\n"
        "  col = v3;\n"
        "  uv = v9.xy;\n"
        "}\n";
    static const char* fs =
        "#version 410 core\n"
        "in vec4 col;\n"
        "in vec2 uv;\n"
        "uniform sampler2D t0;\n"
        "uniform vec2 u_tscale;\n"
        "uniform int u_afunc;\n"
        "uniform float u_aref;\n"
        "out vec4 o;\n"
        "void main() {\n"
        "  vec4 c = texture(t0, uv * u_tscale) * col;\n"
        "  float a = floor(c.a * 255.0 + 0.5);\n"
        "  bool pass = true;\n"
        "  if (u_afunc == 0) pass = false;\n"
        "  else if (u_afunc == 1) pass = a < u_aref;\n"
        "  else if (u_afunc == 2) pass = a == u_aref;\n"
        "  else if (u_afunc == 3) pass = a <= u_aref;\n"
        "  else if (u_afunc == 4) pass = a > u_aref;\n"
        "  else if (u_afunc == 5) pass = a != u_aref;\n"
        "  else if (u_afunc == 6) pass = a >= u_aref;\n"
        "  if (!pass) discard;\n"
        "  o = c;\n"
        "}\n";
    g_fb_prog = glCreateProgram();
    glAttachShader(g_fb_prog, compile(GL_VERTEX_SHADER, vs));
    glAttachShader(g_fb_prog, compile(GL_FRAGMENT_SHADER, fs));
    glBindFragDataLocation(g_fb_prog, 0, "o");
    glLinkProgram(g_fb_prog);
    g_fb_vp = glGetUniformLocation(g_fb_prog, "u_vp");
    g_fb_rt = glGetUniformLocation(g_fb_prog, "u_rt");
    g_fb_tscale = glGetUniformLocation(g_fb_prog, "u_tscale");
    g_fb_afunc = glGetUniformLocation(g_fb_prog, "u_afunc");
    g_fb_aref = glGetUniformLocation(g_fb_prog, "u_aref");
    g_fb_t0 = glGetUniformLocation(g_fb_prog, "t0");
}

static bool fallback_bind(const BoundTexture tex[4], const bool tex_ok[4], u32 rt_w, u32 rt_h) {
    if (!g_d3d_draw_up) return false;
    if (tex_ok[0] && tex[0].target != GL_TEXTURE_2D) return false;
    if (!g_fb_prog) fallback_init();
    glUseProgram(g_fb_prog);
    const XbViewport* vp = &g_d3d.vp;
    glUniform4f(g_fb_vp, (float)vp->x, (float)vp->y, (float)vp->w, (float)vp->h);
    glUniform2f(g_fb_rt, (float)rt_w, (float)rt_h);
    if (tex_ok[0] && tex[0].linear) glUniform2f(g_fb_tscale, 1.0f / tex[0].width, 1.0f / tex[0].height);
    else glUniform2f(g_fb_tscale, 1.0f, 1.0f);
    u32 afunc = g_d3d.rs[XRS_ALPHATESTENABLE] ? g_d3d.rs[XRS_ALPHAFUNC] - 0x200 : 7;
    glUniform1i(g_fb_afunc, (GLint)afunc);
    glUniform1f(g_fb_aref, (float)(g_d3d.rs[XRS_ALPHAREF] & 0xFF));
    glUniform1i(g_fb_t0, 0);
    glDepthRange(0.0, 1.0);
    return true;
}

// ---- the program ---------------------------------------------------------------------------------
static int g_depth_mode_w = -1;   // PON_DEPTH_W or PON_DEPTH_W_FAST for D3DZB_USEW

static bool is_depth24(u32 fmt) { return fmt == 0x2A || fmt == 0x2B || fmt == 0x2E || fmt == 0x2F; }
static bool is_depth16(u32 fmt) { return fmt == 0x2C || fmt == 0x2D || fmt == 0x30 || fmt == 0x31; }

// The depth buffer's maximum (zscale): D24S8 16777215, D16 65535.
static float depth_max(void) {
    if (g_d3d.ds) {
        u32 fmt = (rd32(g_d3d.ds + XB_RES_FORMAT) >> 8) & 0xFF;
        if (is_depth16(fmt)) return 65535.0f;
    }
    return 16777215.0f;
}

u16 d3d_packed_mask(void);

bool d3d_program_bind(const BoundTexture tex[4], const bool tex_ok[4], u32 rt_w, u32 rt_h) {
    static int fallback = -1;
    if (fallback < 0) fallback = getenv("PON_D3D_FALLBACK") && atoi(getenv("PON_D3D_FALLBACK"));
    if (fallback) return fallback_bind(tex, tex_ok, rt_w, rt_h);
    if (g_depth_mode_w < 0) {
        g_depth_mode_w = getenv("PON_DEPTH_FAST") && atoi(getenv("PON_DEPTH_FAST")) ? PON_DEPTH_W_FAST : PON_DEPTH_W;
        if (!g_ubo) ubo_init();
    }
    const u32* rs = g_d3d.rs;
    u32 program = g_d3d.vs_program;
    if (!program) {
        pon_log_once("d3d-no-vs", "d3d: draw without a vertex program");
        return false;
    }
    u32 ninstr = rd16(program + 2);
    if (ninstr == 0 || ninstr > PON_VSH_SLOTS) {
        pon_log_once("d3d-vs-len", "d3d: vertex program 0x%08X with %u instructions", program, ninstr);
        return false;
    }
    const uint32_t* words = (const uint32_t*)gptr(program + 4);
    u32 zenable = rs[XRS_ZENABLE];
    u8 depth_mode = zenable == 2 ? (u8)g_depth_mode_w : PON_DEPTH_Z;

    PonVshInfo vinfo;
    memset(&vinfo, 0, sizeof vinfo);
    vinfo.packed_attrs = d3d_packed_mask();
    vinfo.depth_mode = depth_mode;
    vinfo.specular_enable = rs[XRS_SPECULARENABLE] != 0;
    vinfo.fog_mode = 0;

    PonPshState st;
    memset(&st, 0, sizeof st);
    for (int i = 0; i < 4; i++) {
        if (!tex_ok[i]) continue;
        st.tex_type[i] = tex[i].target == GL_TEXTURE_CUBE_MAP ? PON_TEX_CUBE : PON_TEX_2D;
        if (tex[i].linear) st.tex_flags[i] |= PON_TEXF_RECT;
        if (g_d3d.tss[i][XTSS_ALPHAKILL]) st.tex_flags[i] |= PON_TEXF_ALPHAKILL;
        if (is_depth24(tex[i].format)) st.tex_flags[i] |= PON_TEXF_DEPTH24;
        if (is_depth16(tex[i].format)) st.tex_flags[i] |= PON_TEXF_DEPTH16;
    }
    st.alpha_test = rs[XRS_ALPHATESTENABLE] != 0;
    st.alpha_func = (u8)(rs[XRS_ALPHAFUNC] & 7);
    st.fog_enable = rs[XRS_FOGENABLE] != 0;
    st.specular_enable = rs[XRS_SPECULARENABLE] != 0;
    st.depth_mode = depth_mode;
    st.shadow_func = (u8)(rs[XRS_SHADOWFUNC] & 7);

    const PonPshDef* def = g_d3d.ps ? ps_def(g_d3d.ps) : NULL;
    // The keys hash the programs: recomputed only when the shader or the state changes
    // (the game loads the same vertex program before every draw).
    static u32 last_vprog, last_ninstr, last_ps;
    static u8 last_vhead[20];
    static PonVshInfo last_vinfo;
    static PonPshState last_st;
    static uint64_t vkey, pkey;
    if (!vkey || program != last_vprog || ninstr != last_ninstr || memcmp(&vinfo, &last_vinfo, sizeof vinfo) ||
        memcmp(last_vhead, gptr(program), sizeof last_vhead)) {
        vkey = pon_vsh_key(words, ninstr, &vinfo);
        last_vprog = program;
        last_ninstr = ninstr;
        last_vinfo = vinfo;
        memcpy(last_vhead, gptr(program), sizeof last_vhead);
    }
    if (!pkey || g_d3d.ps != last_ps || memcmp(&st, &last_st, sizeof st)) {
        pkey = pon_psh_key(def, &st);
        last_ps = g_d3d.ps;
        last_st = st;
    }
    GLuint prog = pon_shader_program(vkey, words, ninstr, &vinfo, pkey, def, &st);
    if (!prog) return false;
    glUseProgram(prog);

    // depth clip range (D3D default 0..zscale)
    float zmax = depth_max();
    float cn = g_d3d.clip_near, cf = g_d3d.clip_far;
    if (cf <= cn) {
        cn = 0;
        cf = zmax;
    }
    glDepthRange(cn / zmax, cf / zmax > 1.0f ? 1.0 : cf / zmax);

    // PonVertex
    PonVshUniforms vu;
    memcpy(vu.c, g_d3d.vsc, sizeof vu.c);
    vu.surface[0] = (float)rt_w;
    vu.surface[1] = (float)rt_h;
    vu.surface[2] = 0.0f;
    vu.surface[3] = 0.0f;
    vu.zclip[0] = cn;
    vu.zclip[1] = cf;
    vu.zclip[2] = zmax;
    vu.zclip[3] = 1.0f / zmax;
    memset(vu.fog, 0, sizeof vu.fog);
    memset(vu.reserved, 0, sizeof vu.reserved);

    // PonPixel: the combiner constants plus state
    PonPshUniforms pu = g_psu;
    u32 fc = rs[XRS_FOGCOLOR];
    pon_float4_from_d3dcolor(fc, pu.fog_color);
    pu.alpha_ref[0] = (float)(rs[XRS_ALPHAREF] & 0xFF);
    pu.alpha_ref[1] = pu.alpha_ref[2] = pu.alpha_ref[3] = 0;
    for (int i = 0; i < 4; i++) {
        const u32* t = g_d3d.tss[i];
        pu.bump_mat[i][0] = u2f(t[22]);   // BUMPENVMAT00
        pu.bump_mat[i][1] = u2f(t[23]);   // BUMPENVMAT01
        pu.bump_mat[i][2] = u2f(t[25]);   // BUMPENVMAT10
        pu.bump_mat[i][3] = u2f(t[24]);   // BUMPENVMAT11
        pu.bump_lum[i][0] = u2f(t[26]);   // BUMPENVLSCALE
        pu.bump_lum[i][1] = u2f(t[27]);   // BUMPENVLOFFSET
        pu.bump_lum[i][2] = pu.bump_lum[i][3] = 0;
        if (tex_ok[i] && tex[i].width && tex[i].height) {
            pu.texel_scale[i][0] = 1.0f / tex[i].width;
            pu.texel_scale[i][1] = 1.0f / tex[i].height;
        } else {
            pu.texel_scale[i][0] = pu.texel_scale[i][1] = 1.0f;
        }
        pu.texel_scale[i][2] = 1.0f;
        pu.texel_scale[i][3] = 0.0f;
    }
    memcpy(pu.zclip, vu.zclip, sizeof pu.zclip);
    // ZBIAS / polygon offset: GL's glPolygonOffset does not reach gl_FragDepth (W mode)
    pu.depth_bias[0] = depth_mode == PON_DEPTH_W && rs[XRS_SOLIDOFFSETENABLE] ? u2f(rs[XRS_POLYGONOFFSETZOFFSET]) : 0.0f;
    pu.depth_bias[1] = pu.depth_bias[2] = pu.depth_bias[3] = 0;

    glBindBuffer(GL_UNIFORM_BUFFER, g_ubo);
    if (g_ubo_off + 2 * (sizeof vu + sizeof pu + (u32)g_ubo_align) > UBO_RING) {
        glBufferData(GL_UNIFORM_BUFFER, UBO_RING, NULL, GL_STREAM_DRAW);   // orphan before both
        g_ubo_off = 0;
        g_last_vu_off = g_last_pu_off = ~0u;
    }
    if (g_last_vu_off == ~0u || memcmp(&vu, &g_last_vu, sizeof vu)) {
        g_last_vu = vu;
        g_last_vu_off = ubo_put(&vu, sizeof vu);
    }
    if (g_last_pu_off == ~0u || memcmp(&pu, &g_last_pu, sizeof pu)) {
        g_last_pu = pu;
        g_last_pu_off = ubo_put(&pu, sizeof pu);
        if (g_last_vu_off == ~0u) g_last_vu_off = ubo_put(&vu, sizeof vu);
    }
    glBindBufferRange(GL_UNIFORM_BUFFER, PON_UBO_VERTEX, g_ubo, g_last_vu_off, sizeof vu);
    glBindBufferRange(GL_UNIFORM_BUFFER, PON_UBO_PIXEL, g_ubo, g_last_pu_off, sizeof pu);
    return true;
}
