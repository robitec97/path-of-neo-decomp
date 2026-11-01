// psh.c - NV2A register combiners (D3DPIXELSHADERDEF) -> GLSL 4.10 fragment shader,
// and the XDK 5849 pixel shader constant handling.
//
// The combiner semantics (input mappings, output mappings, mux, blue-to-alpha,
// the final combiner, the texture modes and dot mappings) follow xemu,
// hw/xbox/nv2a/pgraph/glsl/psh.c (commit dc10b4ce, GPL-2.0-or-later;
// Copyright (c) 2013 espes, 2015 Jannik Vogel, 2020-2025 Matt Borgerson; based on
// Cxbx's PixelShader.cpp and Xeon's XBD3DPixelShader.cpp), rewritten for the port,
// so this file is under the GPL as well. What the XDK's D3D does around it
// (texture mode adjustment, the default final combiner, constants) was read from
// the game's XBE (D3D section, see docs/findings/port_d3d_shaders.md).
#include <math.h>

#include "shaders_internal.h"

// ---- PSDef fields -------------------------------------------------------------------------
enum {
    REG_ZERO = 0, REG_C0 = 1, REG_C1 = 2, REG_FOG = 3, REG_V0 = 4, REG_V1 = 5,
    REG_T0 = 8, REG_T1 = 9, REG_T2 = 10, REG_T3 = 11, REG_R0 = 12, REG_R1 = 13,
    REG_V1R0_SUM = 14, REG_EF_PROD = 15,
};
enum {
    MAP_UNSIGNED_IDENTITY = 0x00, MAP_UNSIGNED_INVERT = 0x20, MAP_EXPAND_NORMAL = 0x40,
    MAP_EXPAND_NEGATE = 0x60, MAP_HALFBIAS_NORMAL = 0x80, MAP_HALFBIAS_NEGATE = 0xA0,
    MAP_SIGNED_IDENTITY = 0xC0, MAP_SIGNED_NEGATE = 0xE0,
};
enum { CHAN_RGB_OR_BLUE = 0x00, CHAN_ALPHA = 0x10 };
enum {
    OUT_IDENTITY = 0x00, OUT_BIAS = 0x08, OUT_SHIFTLEFT_1 = 0x10, OUT_SHIFTLEFT_1_BIAS = 0x18,
    OUT_SHIFTLEFT_2 = 0x20, OUT_SHIFTRIGHT_1 = 0x30,
};
enum {   // output flags (PSRGBOutputs >> 12)
    OF_CD_DOT = 0x01, OF_AB_DOT = 0x02, OF_MUX = 0x04, OF_MAPPING = 0x38,
    OF_CD_BLUE_TO_ALPHA = 0x40, OF_AB_BLUE_TO_ALPHA = 0x80,
};
enum { CC_MUX_MSB = 0x1, CC_UNIQUE_C0 = 0x10, CC_UNIQUE_C1 = 0x100 };   // PSCombinerCount >> 8
enum { FC_CLAMP_SUM = 0x80, FC_COMPLEMENT_V1 = 0x40, FC_COMPLEMENT_R0 = 0x20 };
#define PS_GLOBALFLAGS_TEXMODE_ADJUST 0x100

enum {
    TM_NONE = 0x00, TM_PROJECT2D = 0x01, TM_PROJECT3D = 0x02, TM_CUBEMAP = 0x03, TM_PASSTHRU = 0x04,
    TM_CLIPPLANE = 0x05, TM_BUMPENVMAP = 0x06, TM_BUMPENVMAP_LUM = 0x07, TM_BRDF = 0x08, TM_DOT_ST = 0x09,
    TM_DOT_ZW = 0x0A, TM_DOT_RFLCT_DIFF = 0x0B, TM_DOT_RFLCT_SPEC = 0x0C, TM_DOT_STR_3D = 0x0D,
    TM_DOT_STR_CUBE = 0x0E, TM_DPNDNT_AR = 0x0F, TM_DPNDNT_GB = 0x10, TM_DOTPRODUCT = 0x11,
    TM_DOT_RFLCT_SPEC_CONST = 0x12,
};
static const char* const k_tm_name[32] = {
    "none", "project2d", "project3d", "cubemap", "passthru", "clipplane", "bumpenvmap", "bumpenvmap_lum",
    "brdf", "dot_st", "dot_zw", "dot_rflct_diff", "dot_rflct_spec", "dot_str_3d", "dot_str_cube", "dpndnt_ar",
    "dpndnt_gb", "dotproduct", "dot_rflct_spec_const"};

static const char* const k_dotmap_func[8] = {
    "dotmap_zero_to_one", "dotmap_minus1_to_1_d3d", "dotmap_minus1_to_1_gl", "dotmap_minus1_to_1",
    "dotmap_hilo_1", "dotmap_hilo_hemisphere_d3d", "dotmap_hilo_hemisphere_gl", "dotmap_hilo_hemisphere"};

// The final combiner D3D programs when the pixel shader has none (or for the
// fixed-function path): XBE 0x00226092 (fog on) / 0x002260FE (fog off).
static void default_final_combiner(const PonPshState* st, uint32_t* abcd, uint32_t* efg) {
    if (st->fog_enable)
        *abcd = 0x130C0300u + (st->specular_enable ? 0x20000u : 0);   // A fog.a, B r0 (v1+r0), C fog.rgb
    else
        *abcd = st->specular_enable ? 0x0Eu : 0x0Cu;                // D = r0 (v1 + r0)
    *efg = 0x1C80u;                                                // G = r0.a, clamp sum
}

// The texture mode of stage i: D3D's TEXMODE_ADJUST at draw time (XBE 0x00225B46):
// no texture -> NONE unless the mode needs none; PROJECT2D/3D/CUBEMAP follow the
// texture's type; DOT_STR_3D/CUBE follow cube or not.
static int stage_mode(const PonPshDef* def, const PonPshState* st, int i) {
    int mode = (def->texture_modes >> (5 * i)) & 0x1F;
    if (!(def->final_constants & PS_GLOBALFLAGS_TEXMODE_ADJUST)) return mode;
    int type = st->tex_type[i];
    if (type == PON_TEX_NONE) {
        if (mode == TM_PASSTHRU || mode == TM_CLIPPLANE || mode == TM_DOT_ZW || mode == TM_DOTPRODUCT) return mode;
        return TM_NONE;
    }
    if (mode >= TM_PROJECT2D && mode <= TM_CUBEMAP)
        return type == PON_TEX_CUBE ? TM_CUBEMAP : type == PON_TEX_3D ? TM_PROJECT3D : TM_PROJECT2D;
    if (mode == TM_DOT_STR_3D || mode == TM_DOT_STR_CUBE) return type == PON_TEX_CUBE ? TM_DOT_STR_CUBE : TM_DOT_STR_3D;
    return mode;
}

uint32_t pon_psh_texture_modes(const PonPshDef* def, const PonPshState* st) {
    PonPshDef ff;
    PonPshState zero = {0};
    if (!st) st = &zero;
    if (!def) {
        pon_psh_def_fixed_function(&ff);
        def = &ff;
    }
    uint32_t r = 0;
    for (int i = 0; i < 4; i++) r |= (uint32_t)stage_mode(def, st, i) << (5 * i);
    return r;
}

void pon_psh_def_fixed_function(PonPshDef* out) {
    memset(out, 0, sizeof *out);
    // Stage 0 (D3DTOP_MODULATE texture, diffuse; alpha D3DTOP_SELECTARG1 texture):
    // rgb A = t0.rgb, B = v0.rgb -> r0; alpha A = t0.a, B = 1 -> r0.a.
    out->rgb_inputs[0] = (REG_T0 << 24) | (REG_V0 << 16);
    out->rgb_outputs[0] = REG_R0 << 4;
    out->alpha_inputs[0] = ((REG_T0 | CHAN_ALPHA) << 24) | ((REG_ZERO | MAP_UNSIGNED_INVERT) << 16);
    out->alpha_outputs[0] = REG_R0 << 4;
    out->combiner_count = 1 | ((CC_MUX_MSB | CC_UNIQUE_C0 | CC_UNIQUE_C1) << 8);
    out->texture_modes = TM_PROJECT2D;
    out->c0_mapping = out->c1_mapping = 0xFFFFFFFFu;
    out->final_constants = PS_GLOBALFLAGS_TEXMODE_ADJUST | 0xFF;
}

// ---- generation ----------------------------------------------------------------------------
typedef struct Psh {
    const PonPshDef* def;
    const PonPshState* st;
    const char* name;
    int stage;            // current combiner stage (8 = final)
    int flags;            // PSCombinerCount >> 8
    int fc_flags;         // final combiner flags (PSFinalCombinerInputsEFG & 0xFF)
    int ef_ready;         // the final combiner's E * F exists (E and F cannot read it)
    PonStr* s;
} Psh;

// A register as a vec4 expression.
static void reg_expr(Psh* p, int reg, char* out, size_t cap) {
    switch (reg) {
    case REG_ZERO: snprintf(out, cap, "vec4(0.0)"); break;
    case REG_C0:
        snprintf(out, cap, "pon_c0[%d]", p->stage == 8 ? 8 : (p->flags & CC_UNIQUE_C0) ? p->stage : 0);
        break;
    case REG_C1:
        snprintf(out, cap, "pon_c1[%d]", p->stage == 8 ? 8 : (p->flags & CC_UNIQUE_C1) ? p->stage : 0);
        break;
    case REG_FOG: snprintf(out, cap, "fog"); break;
    case REG_V0: snprintf(out, cap, "v0"); break;
    case REG_V1: snprintf(out, cap, "v1"); break;
    case REG_T0: case REG_T1: case REG_T2: case REG_T3: snprintf(out, cap, "t%d", reg - REG_T0); break;
    case REG_R0: snprintf(out, cap, "r0"); break;
    case REG_R1: snprintf(out, cap, "r1"); break;
    case REG_V1R0_SUM:   // final combiner only
    case REG_EF_PROD:
        if (p->stage == 8 && (reg == REG_V1R0_SUM || p->ef_ready)) {
            snprintf(out, cap, reg == REG_V1R0_SUM ? "v1r0" : "ef");
        } else {
            pon_log_once("psh-src", "%s: stage %d reads register %d: reads as 0", p->name, p->stage, reg);
            snprintf(out, cap, "vec4(0.0)");
        }
        break;
    default:
        pon_log_once("psh-src", "%s: stage %d reads register %d: reads as 0", p->name, p->stage, reg);
        snprintf(out, cap, "vec4(0.0)");
        break;
    }
}

// An input (byte of a *Inputs dword) with channel and mapping; alpha = the alpha
// portion (float) or RGB (vec3).
static void input_expr(Psh* p, uint32_t v, int alpha, char* out, size_t cap) {
    int reg = v & 0xF, chan = v & 0x10, mod = v & 0xE0;
    char r[48], x[80];
    reg_expr(p, reg, r, sizeof r);
    if (alpha)
        snprintf(x, sizeof x, "%s.%c", r, chan == CHAN_ALPHA ? 'a' : 'b');
    else
        snprintf(x, sizeof x, chan == CHAN_ALPHA ? "%s.aaa" : "%s.rgb", r);
    switch (mod) {
    case MAP_UNSIGNED_IDENTITY: snprintf(out, cap, "max(%s, 0.0)", x); break;
    case MAP_UNSIGNED_INVERT: snprintf(out, cap, "(1.0 - clamp(%s, 0.0, 1.0))", x); break;
    case MAP_EXPAND_NORMAL: snprintf(out, cap, "(2.0 * max(%s, 0.0) - 1.0)", x); break;
    case MAP_EXPAND_NEGATE: snprintf(out, cap, "(-2.0 * max(%s, 0.0) + 1.0)", x); break;
    case MAP_HALFBIAS_NORMAL: snprintf(out, cap, "(max(%s, 0.0) - 0.5)", x); break;
    case MAP_HALFBIAS_NEGATE: snprintf(out, cap, "(-max(%s, 0.0) + 0.5)", x); break;
    case MAP_SIGNED_IDENTITY: snprintf(out, cap, "%s", x); break;
    default: snprintf(out, cap, "(-%s)", x); break;   // MAP_SIGNED_NEGATE
    }
}

static const char* out_map_fmt(int mapping) {
    switch (mapping) {
    case OUT_BIAS: return "(%s - 0.5)";
    case OUT_SHIFTLEFT_1: return "(%s * 2.0)";
    case OUT_SHIFTLEFT_1_BIAS: return "((%s - 0.5) * 2.0)";
    case OUT_SHIFTLEFT_2: return "(%s * 4.0)";
    case OUT_SHIFTRIGHT_1: return "(%s / 2.0)";
    default: return "%s";
    }
}

static int writable(int reg) {
    return reg == REG_V0 || reg == REG_V1 || (reg >= REG_T0 && reg <= REG_T3) || reg == REG_R0 || reg == REG_R1;
}

// One portion (rgb or alpha) of a general combiner stage: computes into
// temporaries (prefix "rgb_"/"a_"); the writes go to `w` (done after both portions).
static void stage_portion(Psh* p, uint32_t inputs, uint32_t outputs, int alpha, PonStr* w) {
    PonStr* s = p->s;
    const char* type = alpha ? "float" : "vec3";
    const char* pre = alpha ? "a" : "rgb";
    const char* sw = alpha ? "a" : "rgb";
    char a[128], b[128], c[128], d[128];
    input_expr(p, (inputs >> 24) & 0xFF, alpha, a, sizeof a);
    input_expr(p, (inputs >> 16) & 0xFF, alpha, b, sizeof b);
    input_expr(p, (inputs >> 8) & 0xFF, alpha, c, sizeof c);
    input_expr(p, inputs & 0xFF, alpha, d, sizeof d);
    int cd_dst = outputs & 0xF, ab_dst = (outputs >> 4) & 0xF, sum_dst = (outputs >> 8) & 0xF;
    int fl = (int)(outputs >> 12);
    int mapping = fl & OF_MAPPING;
    if (ab_dst == 0 && cd_dst == 0 && sum_dst == 0) return;
    if (!alpha && (fl & OF_AB_DOT))
        pon_str_printf(s, "  %s %s_ab = vec3(dot(%s, %s));\n", type, pre, a, b);
    else
        pon_str_printf(s, "  %s %s_ab = %s * %s;\n", type, pre, a, b);
    if (!alpha && (fl & OF_CD_DOT))
        pon_str_printf(s, "  %s %s_cd = vec3(dot(%s, %s));\n", type, pre, c, d);
    else
        pon_str_printf(s, "  %s %s_cd = %s * %s;\n", type, pre, c, d);
    const char* fmt = out_map_fmt(mapping);
    char tmp[160], mapped[256];
    if (ab_dst) {
        snprintf(tmp, sizeof tmp, "%s_ab", pre);
        snprintf(mapped, sizeof mapped, fmt, tmp);
        pon_str_printf(s, "  %s %s_abo = clamp(%s, -1.0, 1.0);\n", type, pre, mapped);
    }
    if (cd_dst) {
        snprintf(tmp, sizeof tmp, "%s_cd", pre);
        snprintf(mapped, sizeof mapped, fmt, tmp);
        pon_str_printf(s, "  %s %s_cdo = clamp(%s, -1.0, 1.0);\n", type, pre, mapped);
    }
    if (sum_dst) {
        if (fl & OF_MUX) {
            const char* cond = (p->flags & CC_MUX_MSB) ? "r0.a >= 0.5"
                                                        : "(uint(clamp(r0.a, 0.0, 1.0) * 255.0 + 0.5) & 1u) == 1u";
            snprintf(tmp, sizeof tmp, "((%s) ? %s_cd : %s_ab)", cond, pre, pre);
        } else {
            snprintf(tmp, sizeof tmp, "(%s_ab + %s_cd)", pre, pre);
        }
        snprintf(mapped, sizeof mapped, fmt, tmp);
        pon_str_printf(s, "  %s %s_sum = clamp(%s, -1.0, 1.0);\n", type, pre, mapped);
    }
    char r[48];
    struct { int dst; const char* suffix; int b2a; } outs[3] = {
        {ab_dst, "abo", !alpha && (fl & OF_AB_BLUE_TO_ALPHA)},
        {cd_dst, "cdo", !alpha && (fl & OF_CD_BLUE_TO_ALPHA)},
        {sum_dst, "sum", 0},
    };
    for (int k = 0; k < 3; k++) {
        if (!outs[k].dst) continue;
        if (!writable(outs[k].dst)) {
            pon_log_once("psh-dst", "%s: stage %d writes register %d: ignored", p->name, p->stage, outs[k].dst);
            continue;
        }
        reg_expr(p, outs[k].dst, r, sizeof r);
        pon_str_printf(w, "  %s.%s = %s_%s;\n", r, sw, pre, outs[k].suffix);
        if (outs[k].b2a) pon_str_printf(w, "  %s.a = %s_%s.b;\n", r, pre, outs[k].suffix);
    }
}

// Coordinates of a stage: rect textures take texels (* texel_scale).
static void coord2(Psh* p, int i, const char* expr, char* out, size_t cap) {
    if (p->st->tex_flags[i] & PON_TEXF_RECT)
        snprintf(out, cap, "((%s) * pon_texel_scale[%d].xy)", expr, i);
    else
        snprintf(out, cap, "(%s)", expr);
}
static void coord3(Psh* p, int i, const char* expr, char* out, size_t cap) {
    if (p->st->tex_flags[i] & PON_TEXF_RECT)
        snprintf(out, cap, "((%s) * pon_texel_scale[%d].xyz)", expr, i);
    else
        snprintf(out, cap, "(%s)", expr);
}

static const char* sampler_type(int type) {
    return type == PON_TEX_3D ? "sampler3D" : type == PON_TEX_CUBE ? "samplerCube" : "sampler2D";
}

// A texture lookup by a 3-component direction / coordinate, whatever the bound type.
static void sample3(Psh* p, int i, const char* v3, PonStr* s) {
    char c[160];
    switch (p->st->tex_type[i]) {
    case PON_TEX_CUBE: pon_str_printf(s, "  vec4 t%d = texture(pon_tex%d, %s);\n", i, i, v3); break;
    case PON_TEX_3D:
        coord3(p, i, v3, c, sizeof c);
        pon_str_printf(s, "  vec4 t%d = texture(pon_tex%d, %s);\n", i, i, c);
        break;
    default: {
        char v2[128];
        snprintf(v2, sizeof v2, "(%s).xy", v3);
        coord2(p, i, v2, c, sizeof c);
        pon_str_printf(s, "  vec4 t%d = texture(pon_tex%d, %s);\n", i, i, c);
        break;
    }
    }
}

// Shadow compare (depth formats): xemu's PROJECT3D comparison.
static void shadow_lookup(Psh* p, int i, PonStr* s) {
    static const char* const ops[8] = {NULL, "<", "==", "<=", ">", "!=", ">=", NULL};
    int f = p->st->shadow_func & 7;
    if (f == 0) {
        pon_str_printf(s, "  vec4 t%d = vec4(0.0);\n", i);
        return;
    }
    if (f == 7) {
        pon_str_printf(s, "  vec4 t%d = vec4(1.0);\n", i);
        return;
    }
    const char* max = (p->st->tex_flags[i] & PON_TEXF_DEPTH16) ? "65535.0" : "16777215.0";
    char x[64], cc[128];
    snprintf(x, sizeof x, "pon_T%d.xy / pon_T%d.w", i, i);
    coord2(p, i, x, cc, sizeof cc);
    pon_str_printf(s,
                   "  float t%d_d = texture(pon_tex%d, %s).x * %s;\n"
                   "  float t%d_r = clamp(pon_T%d.z / pon_T%d.w, 0.0, %s);\n"
                   "  vec4 t%d = vec4(t%d_d %s t%d_r ? 1.0 : 0.0);\n",
                   i, i, cc, max, i, i, i, max, i, i, ops[f], i);
}

static const char k_psh_helpers[] =
    "float sign1(float x) { x *= 255.0; return (x - 128.0) / 127.0; }\n"
    "float sign2(float x) { x *= 255.0; return x >= 128.0 ? (x - 255.5) / 127.5 : (x + 0.5) / 127.5; }\n"
    "float sign3(float x) { x *= 255.0; return x >= 128.0 ? (x - 256.0) / 127.0 : x / 127.0; }\n"
    "float sign3_to_0_to_1(float x) { return x >= 0.0 ? x / 2.0 : 1.0 + x / 2.0; }\n"
    "vec3 dotmap_zero_to_one(vec4 c) { return c.rgb; }\n"
    "vec3 dotmap_minus1_to_1_d3d(vec4 c) { return vec3(sign1(c.r), sign1(c.g), sign1(c.b)); }\n"
    "vec3 dotmap_minus1_to_1_gl(vec4 c) { return vec3(sign2(c.r), sign2(c.g), sign2(c.b)); }\n"
    "vec3 dotmap_minus1_to_1(vec4 c) { return vec3(sign3(c.r), sign3(c.g), sign3(c.b)); }\n"
    "vec3 dotmap_hilo_1(vec4 c) {\n"
    "  uint hi = uint(c.a * 255.0) << 8 | uint(c.r * 255.0);\n"
    "  uint lo = uint(c.g * 255.0) << 8 | uint(c.b * 255.0);\n"
    "  return vec3(float(hi) / 65535.0, float(lo) / 65535.0, 1.0);\n"
    "}\n"
    "vec3 dotmap_hilo_hemisphere_d3d(vec4 c) { return c.rgb; }\n"
    "vec3 dotmap_hilo_hemisphere_gl(vec4 c) { return c.rgb; }\n"
    "vec3 dotmap_hilo_hemisphere(vec4 c) { return c.rgb; }\n"
    "vec2 remapCubeTo2D(vec3 t) {\n"
    "  vec3 a = abs(t);\n"
    "  if (a.x > a.y && a.x > a.z) return (t.x > 0.0 ? vec2(-t.z, t.y) : vec2(t.z, t.y)) / a.x;\n"
    "  if (a.y > a.x && a.y > a.z) return (t.y > 0.0 ? vec2(t.x, -t.z) : vec2(t.x, t.z)) / a.y;\n"
    "  return (t.z > 0.0 ? vec2(t.x, t.y) : vec2(-t.x, t.y)) / a.z;\n"
    "}\n"
    "vec3 remap2DToCube(vec3 p) { vec2 st = p.xy / p.z; return normalize(vec3(1.0, st.y, -st.x)); }\n";

static int texture_stage(Psh* p, int i, int mode, int* input_tex, int* dot_map, PonStr* decl, PonStr* s) {
    const PonPshState* st = p->st;
    int type = st->tex_type[i];
    int needs_sampler = 1;
    char c[192], x[128];
    const char* dm = k_dotmap_func[dot_map[i] & 7];
    int in = input_tex[i];
    if (i > 0 && (in < 0 || in >= i)) in = 0;
    pon_str_printf(s, "  // stage %d: %s\n", i, k_tm_name[mode] ? k_tm_name[mode] : "?");
    if (mode != TM_NONE && mode != TM_PASSTHRU && mode != TM_CLIPPLANE && mode != TM_DOT_ZW && mode != TM_DOTPRODUCT &&
        type == PON_TEX_NONE) {
        pon_log_once("psh-notex", "%s: stage %d mode %s without a texture: (0,0,0,1)", p->name, i, k_tm_name[mode]);
        pon_str_printf(s, "  vec4 t%d = vec4(0.0, 0.0, 0.0, 1.0);\n", i);
        return 0;
    }
    switch (mode) {
    case TM_NONE:
        pon_str_printf(s, "  vec4 t%d = vec4(0.0, 0.0, 0.0, 1.0);\n", i);
        needs_sampler = 0;
        break;
    case TM_PROJECT2D:
    case TM_PROJECT3D:
        if (st->tex_flags[i] & (PON_TEXF_DEPTH16 | PON_TEXF_DEPTH24)) {
            type = PON_TEX_2D;
            shadow_lookup(p, i, s);
        } else if (type == PON_TEX_CUBE) {
            if (mode == TM_PROJECT2D)
                pon_str_printf(s, "  vec4 t%d = texture(pon_tex%d, remap2DToCube(pon_T%d.xyw));\n", i, i, i);
            else
                pon_str_printf(s, "  vec4 t%d = texture(pon_tex%d, pon_T%d.xyz);\n", i, i, i);
        } else if (type == PON_TEX_3D) {
            if (mode == TM_PROJECT2D) {
                snprintf(x, sizeof x, "pon_T%d.xy", i);
                coord2(p, i, x, c, sizeof c);
                pon_str_printf(s, "  vec4 t%d = textureProj(pon_tex%d, vec4(%s, 0.0, pon_T%d.w));\n", i, i, c, i);
            } else {
                snprintf(x, sizeof x, "pon_T%d.xyz", i);
                coord3(p, i, x, c, sizeof c);
                pon_str_printf(s, "  vec4 t%d = textureProj(pon_tex%d, vec4(%s, pon_T%d.w));\n", i, i, c, i);
            }
        } else {
            // PROJECT2D, and PROJECT3D with a 2D texture (xy / w)
            snprintf(x, sizeof x, "pon_T%d.xy", i);
            coord2(p, i, x, c, sizeof c);
            pon_str_printf(s, "  vec4 t%d = textureProj(pon_tex%d, vec3(%s, pon_T%d.w));\n", i, i, c, i);
        }
        break;
    case TM_CUBEMAP:
        if (type == PON_TEX_CUBE) {
            pon_str_printf(s, "  vec4 t%d = texture(pon_tex%d, pon_T%d.xyz);\n", i, i, i);
        } else if (type == PON_TEX_3D) {
            snprintf(x, sizeof x, "pon_T%d.xyz", i);
            coord3(p, i, x, c, sizeof c);
            pon_str_printf(s, "  vec4 t%d = texture(pon_tex%d, %s);\n", i, i, c);
        } else {
            pon_str_printf(s, "  vec4 t%d = texture(pon_tex%d, remapCubeTo2D(pon_T%d.xyz));\n", i, i, i);
        }
        break;
    case TM_PASSTHRU:
        pon_str_printf(s, "  vec4 t%d = clamp(pon_T%d, 0.0, 1.0);\n", i, i);
        needs_sampler = 0;
        break;
    case TM_CLIPPLANE:
        pon_str_printf(s, "  vec4 t%d = vec4(0.0);\n", i);
        for (int j = 0; j < 4; j++)
            pon_str_printf(s, "  if (pon_T%d.%c %s 0.0) discard;\n", i, "xyzw"[j],
                           ((p->def->compare_mode >> (4 * i + j)) & 1) ? ">=" : "<");
        needs_sampler = 0;
        break;
    case TM_BUMPENVMAP:
    case TM_BUMPENVMAP_LUM: {
        if (i == 0) goto bad_stage;
        int lum = mode == TM_BUMPENVMAP_LUM;
        pon_str_printf(s, "  vec2 dsdt%d = mat2(pon_bump_mat[%d]) * vec2(sign3(t%d.b), sign3(t%d.g));\n", i, i, in, in);
        if (type == PON_TEX_3D) {
            snprintf(x, sizeof x, "vec3(pon_T%d.xy + dsdt%d, pon_T%d.z)", i, i, i);
            coord3(p, i, x, c, sizeof c);
        } else {
            type = PON_TEX_2D;
            snprintf(x, sizeof x, "pon_T%d.xy + dsdt%d", i, i);
            coord2(p, i, x, c, sizeof c);
        }
        pon_str_printf(s, "  vec4 t%d = texture(pon_tex%d, %s);\n", i, i, c);
        if (lum)
            pon_str_printf(s, "  t%d *= pon_bump_lum[%d].x * t%d.r + pon_bump_lum[%d].y;\n", i, i, in, i);
        break;
    }
    case TM_DOT_ST:
        if (i < 2) goto bad_stage;
        pon_str_printf(s, "  dot%d = dot(pon_T%d.xyz, %s(t%d));\n", i, i, dm, in);
        if (type == PON_TEX_2D) {
            snprintf(x, sizeof x, "vec2(dot%d, dot%d)", i - 1, i);
            coord2(p, i, x, c, sizeof c);
            pon_str_printf(s, "  vec4 t%d = texture(pon_tex%d, %s);\n", i, i, c);
        } else {
            snprintf(x, sizeof x, "vec3(dot%d, dot%d, 0.0)", i - 1, i);
            sample3(p, i, x, s);
        }
        break;
    case TM_DOT_ZW:
        if (i < 2) goto bad_stage;
        pon_log_once("psh-dotzw", "%s: stage %d DOT_ZW (depth replace) not emulated", p->name, i);
        pon_str_printf(s, "  dot%d = dot(pon_T%d.xyz, %s(t%d));\n  vec4 t%d = vec4(0.0);\n", i, i, dm, in, i);
        needs_sampler = 0;
        break;
    case TM_DOTPRODUCT:
        if (i == 0) goto bad_stage;
        pon_str_printf(s, "  dot%d = dot(pon_T%d.xyz, %s(t%d));\n  vec4 t%d = vec4(0.0);\n", i, i, dm, in, i);
        needs_sampler = 0;
        break;
    case TM_DOT_RFLCT_DIFF: {
        if (i != 2) goto bad_stage;
        int in3 = input_tex[3] < 0 || input_tex[3] >= 2 ? 0 : input_tex[3];   // t2 is being computed
        pon_str_printf(s, "  dot%d = dot(pon_T%d.xyz, %s(t%d));\n", i, i, dm, in);
        pon_str_printf(s, "  float dot%d_n = dot(pon_T3.xyz, %s(t%d));\n", i, k_dotmap_func[dot_map[3] & 7], in3);
        char v3[96];
        snprintf(v3, sizeof v3, "vec3(dot%d, dot%d, dot%d_n)", i - 1, i, i);
        sample3(p, i, v3, s);
        break;
    }
    case TM_DOT_RFLCT_SPEC:
    case TM_DOT_RFLCT_SPEC_CONST: {
        if (i != 3) goto bad_stage;
        pon_str_printf(s, "  dot%d = dot(pon_T%d.xyz, %s(t%d));\n", i, i, dm, in);
        pon_str_printf(s, "  vec3 n_%d = vec3(dot1, dot2, dot3);\n", i);
        if (mode == TM_DOT_RFLCT_SPEC)
            pon_str_printf(s, "  vec3 e_%d = vec3(pon_T1.w, pon_T2.w, pon_T3.w);\n", i);
        else
            pon_str_printf(s, "  vec3 e_%d = pon_eye.xyz;\n", i);
        pon_str_printf(s, "  vec3 rv_%d = 2.0 * n_%d * dot(n_%d, e_%d) / dot(n_%d, n_%d) - e_%d;\n", i, i, i, i, i, i, i);
        char v3[16];
        snprintf(v3, sizeof v3, "rv_%d", i);
        sample3(p, i, v3, s);
        break;
    }
    case TM_DOT_STR_3D:
    case TM_DOT_STR_CUBE: {
        if (i != 3) goto bad_stage;
        pon_str_printf(s, "  dot%d = dot(pon_T%d.xyz, %s(t%d));\n", i, i, dm, in);
        sample3(p, i, "vec3(dot1, dot2, dot3)", s);
        break;
    }
    case TM_DPNDNT_AR:
    case TM_DPNDNT_GB: {
        if (i == 0) goto bad_stage;
        char v2[32];
        snprintf(v2, sizeof v2, mode == TM_DPNDNT_AR ? "t%d.ar" : "t%d.gb", in);
        if (type == PON_TEX_2D) {
            coord2(p, i, v2, c, sizeof c);
            pon_str_printf(s, "  vec4 t%d = texture(pon_tex%d, %s);\n", i, i, c);
        } else {
            char v3[48];
            snprintf(v3, sizeof v3, "vec3(%s, 0.0)", v2);
            sample3(p, i, v3, s);
        }
        break;
    }
    case TM_BRDF:
    default:
        pon_log_once("psh-tm", "%s: stage %d texture mode %d not emulated: (0,0,0,0)", p->name, i, mode);
        pon_str_printf(s, "  vec4 t%d = vec4(0.0);\n", i);
        needs_sampler = 0;
        break;
    }
    if (needs_sampler) {
        pon_str_printf(decl, "uniform %s pon_tex%d;\n", sampler_type(type == PON_TEX_NONE ? PON_TEX_2D : type), i);
        if (st->tex_flags[i] & PON_TEXF_ALPHAKILL) pon_str_printf(s, "  if (t%d.a == 0.0) discard;\n", i);
    }
    return 0;
bad_stage:
    pon_log("shaders", "%s: texture mode %s is invalid in stage %d", p->name, k_tm_name[mode], i);
    pon_str_printf(s, "  vec4 t%d = vec4(0.0);\n", i);
    return 0;
}

char* pon_psh_to_glsl(const PonPshDef* def, const PonPshState* st, const char* name) {
    PonPshDef ff;
    PonPshState zero = {0};
    if (!st) st = &zero;
    if (!def) {
        pon_psh_def_fixed_function(&ff);
        def = &ff;
    }
    if (!name) name = "psh";
    Psh p = {def, st, name, 0, (int)(def->combiner_count >> 8), 0, 0, NULL};
    int nstages = def->combiner_count & 0xFF;
    if (nstages > 8) {
        pon_log("shaders", "%s: %d combiner stages", name, nstages);
        nstages = 8;
    }
    uint32_t fabcd = def->final_abcd, fefg = def->final_efg;
    int own_final = (fabcd | fefg) != 0;
    if (!own_final) default_final_combiner(st, &fabcd, &fefg);
    p.fc_flags = (int)(fefg & 0xFF);

    PonStr head = {0}, decl = {0}, body = {0};
    p.s = &body;
    pon_str_puts(&head, PON_GLSL_VERSION);
    pon_str_printf(&head, "// %s: NV2A register combiners, %d stages%s (port/host/d3d/shaders/psh.c)\n", name, nstages,
                   own_final ? " + final combiner" : "");
    pon_str_puts(&head,
                 "layout(std140) uniform PonPixel {\n"
                 "  vec4 pon_c0[9];\n"
                 "  vec4 pon_c1[9];\n"
                 "  vec4 pon_fog_color;\n"
                 "  vec4 pon_alpha_ref;\n"
                 "  vec4 pon_bump_mat[4];\n"
                 "  vec4 pon_bump_lum[4];\n"
                 "  vec4 pon_texel_scale[4];\n"
                 "  vec4 pon_pzclip;\n"
                 "  vec4 pon_eye;\n"
                 "  vec4 pon_depth_bias;\n"
                 "};\n"
                 "in vec4 pon_D0;\n"
                 "in vec4 pon_D1;\n"
                 "in vec4 pon_T0;\n"
                 "in vec4 pon_T1;\n"
                 "in vec4 pon_T2;\n"
                 "in vec4 pon_T3;\n"
                 "in float pon_Fog;\n"
                 "in float pon_Depth;\n"
                 "layout(location = 0) out vec4 pon_Color;\n");
    pon_str_puts(&head, k_psh_helpers);

    // Texture stages.
    int modes[4], input_tex[4], dot_map[4];
    for (int i = 0; i < 4; i++) modes[i] = stage_mode(def, st, i);
    input_tex[0] = -1;
    input_tex[1] = 0;
    input_tex[2] = (int)((def->input_texture >> 16) & 0xF);
    input_tex[3] = (int)((def->input_texture >> 20) & 0xF);
    dot_map[0] = 0;
    dot_map[1] = (int)(def->dot_mapping & 0xF);
    dot_map[2] = (int)((def->dot_mapping >> 4) & 0xF);
    dot_map[3] = (int)((def->dot_mapping >> 8) & 0xF);
    pon_str_puts(&body, "  float dot0 = 0.0, dot1 = 0.0, dot2 = 0.0, dot3 = 0.0;\n");
    for (int i = 0; i < 4; i++) texture_stage(&p, i, modes[i], input_tex, dot_map, &decl, &body);

    pon_str_puts(&body,
                 "  vec4 v0 = pon_D0;\n"
                 "  vec4 v1 = pon_D1;\n"
                 "  vec4 fog = vec4(pon_fog_color.rgb, clamp(pon_Fog, 0.0, 1.0));\n");
    pon_str_printf(&body, "  vec4 r0 = vec4(0.0, 0.0, 0.0, %s);\n", modes[0] != TM_NONE ? "t0.a" : "1.0");
    pon_str_puts(&body, "  vec4 r1 = vec4(0.0);\n");

    for (int i = 0; i < nstages; i++) {
        p.stage = i;
        PonStr writes = {0};
        pon_str_printf(&body, "  { // combiner stage %d\n", i);
        stage_portion(&p, def->rgb_inputs[i], def->rgb_outputs[i], 0, &writes);
        stage_portion(&p, def->alpha_inputs[i], def->alpha_outputs[i], 1, &writes);
        if (writes.p) pon_str_puts(&body, writes.p);
        free(writes.p);
        pon_str_puts(&body, "  }\n");
    }

    // Final combiner: rgb = A * B + (1 - A) * C + D, alpha = G.
    p.stage = 8;
    char a[128], b[128], c[128], d[128], e[128], f[128], g[128];
    pon_str_printf(&body, "  // final combiner%s\n", own_final ? "" : " (D3D default)");
    pon_str_printf(&body, "  vec4 v1r0 = vec4(%s.rgb + %s.rgb, 0.0);\n", (p.fc_flags & FC_COMPLEMENT_V1) ? "(1.0 - v1)" : "v1",
                   (p.fc_flags & FC_COMPLEMENT_R0) ? "(1.0 - r0)" : "r0");
    if (p.fc_flags & FC_CLAMP_SUM) pon_str_puts(&body, "  v1r0 = clamp(v1r0, 0.0, 1.0);\n");
    input_expr(&p, (fefg >> 24) & 0xFF, 0, e, sizeof e);
    input_expr(&p, (fefg >> 16) & 0xFF, 0, f, sizeof f);
    pon_str_printf(&body, "  vec4 ef = vec4(%s * %s, 0.0);\n", e, f);
    p.ef_ready = 1;
    input_expr(&p, (fabcd >> 24) & 0xFF, 0, a, sizeof a);
    input_expr(&p, (fabcd >> 16) & 0xFF, 0, b, sizeof b);
    input_expr(&p, (fabcd >> 8) & 0xFF, 0, c, sizeof c);
    input_expr(&p, fabcd & 0xFF, 0, d, sizeof d);
    input_expr(&p, (fefg >> 8) & 0xFF, 1, g, sizeof g);
    pon_str_printf(&body, "  pon_Color.rgb = clamp(%s + mix(%s, %s, %s), 0.0, 1.0);\n", d, c, b, a);
    pon_str_printf(&body, "  pon_Color.a = clamp(%s, 0.0, 1.0);\n", g);

    // Alpha test (GL 4.1 core has none): the NV2A compares 8-bit integers.
    if (st->alpha_test && (st->alpha_func & 7) != 7) {
        static const char* const ops[8] = {NULL, "<", "==", "<=", ">", "!=", ">=", NULL};
        int fn = st->alpha_func & 7;
        if (fn == 0)
            pon_str_puts(&body, "  discard;\n");
        else
            pon_str_printf(&body, "  if (!(int(round(pon_Color.a * 255.0)) %s int(pon_alpha_ref.x))) discard;\n", ops[fn]);
    }
    if (st->depth_mode == PON_DEPTH_W)
        pon_str_puts(&body, "  gl_FragDepth = clamp((pon_Depth + pon_depth_bias.x) * pon_pzclip.w, 0.0, 1.0);\n");

    pon_str_puts(&head, decl.p ? decl.p : "");
    pon_str_puts(&head, "\nvoid main() {\n");
    pon_str_puts(&head, body.p);
    pon_str_puts(&head, "}\n");
    free(decl.p);
    free(body.p);
    return pon_str_take(&head);
}

uint64_t pon_psh_key(const PonPshDef* def, const PonPshState* st) {
    PonPshDef k;
    PonPshState zero = {0};
    if (!st) st = &zero;
    if (def)
        k = *def;
    else
        pon_psh_def_fixed_function(&k);
    // Constant values are uniforms, not code.
    memset(k.constant0, 0, sizeof k.constant0);
    memset(k.constant1, 0, sizeof k.constant1);
    k.final_constant0 = k.final_constant1 = 0;
    k.c0_mapping = k.c1_mapping = 0;
    k.final_constants &= PS_GLOBALFLAGS_TEXMODE_ADJUST;
    int n = k.combiner_count & 0xFF;
    for (int i = n; i < 8; i++) k.rgb_inputs[i] = k.rgb_outputs[i] = k.alpha_inputs[i] = k.alpha_outputs[i] = 0;
    PonPshState s = *st;
    memset(s.reserved, 0, sizeof s.reserved);
    // The final combiner state only matters when the program has none.
    if (k.final_abcd | k.final_efg) s.fog_enable = s.specular_enable = 0;
    if (!s.alpha_test) s.alpha_func = 0;
    s.alpha_func &= 7;
    s.shadow_func &= 7;
    if (s.depth_mode != PON_DEPTH_W) s.depth_mode = 0;   // the fragment shader only differs for W
    uint64_t h = pon_fnv1a(PON_FNV_SEED, &k, sizeof k);
    h = pon_fnv1a(h, &s, sizeof s);
    return h | 1;
}

// ---- constants ------------------------------------------------------------------------------
void pon_float4_from_d3dcolor(uint32_t argb, float out[4]) {
    out[0] = (float)((argb >> 16) & 0xFF) / 255.0f;
    out[1] = (float)((argb >> 8) & 0xFF) / 255.0f;
    out[2] = (float)(argb & 0xFF) / 255.0f;
    out[3] = (float)(argb >> 24) / 255.0f;
}

// XBE 0x0021D5B0: minps 1.0, maxps 0.0, mulps 255.0, cvtss2si (round to nearest even).
static uint32_t to_byte(float v) {
    if (v != v || v > 1.0f) v = 1.0f;   // minps returns the second operand (1.0) for NaN
    if (!(v > 0.0f)) v = 0.0f;
    return (uint32_t)lrintf(v * 255.0f) & 0xFF;   // cvtss2si: round half to even (MXCSR default)
}

uint32_t pon_d3dcolor_from_float4(const float v[4]) {
    return (to_byte(v[3]) << 24) | (to_byte(v[0]) << 16) | (to_byte(v[1]) << 8) | to_byte(v[2]);
}

void pon_psh_uniforms_from_def(PonPshUniforms* u, const PonPshDef* def) {
    for (int i = 0; i < 8; i++) {
        pon_float4_from_d3dcolor(def->constant0[i], u->c0[i]);
        pon_float4_from_d3dcolor(def->constant1[i], u->c1[i]);
    }
    pon_float4_from_d3dcolor(def->final_constant0, u->c0[8]);
    pon_float4_from_d3dcolor(def->final_constant1, u->c1[8]);
}

void pon_psh_set_constant(PonPshUniforms* u, const PonPshDef* def, uint32_t reg, const float v[4]) {
    float q[4];
    pon_float4_from_d3dcolor(pon_d3dcolor_from_float4(v), q);
    for (int s = 0; s < 8; s++) {
        if (((def->c0_mapping >> (4 * s)) & 0xF) == reg) memcpy(u->c0[s], q, sizeof q);
        if (((def->c1_mapping >> (4 * s)) & 0xF) == reg) memcpy(u->c1[s], q, sizeof q);
    }
    if ((def->final_constants & 0xF) == reg) memcpy(u->c0[8], q, sizeof q);
    if (((def->final_constants >> 4) & 0xF) == reg) memcpy(u->c1[8], q, sizeof q);
    if (reg == 0) {
        u->eye[0] = v[0];
        u->eye[1] = v[1];
        u->eye[2] = v[2];
    }
}

// ---- disassembly ------------------------------------------------------------------------------
static const char* const k_reg_name[16] = {"zero", "c0", "c1", "fog", "v0", "v1", "?6", "?7",
                                           "t0", "t1", "t2", "t3", "r0", "r1", "v1r0", "ef"};

static void dis_input(PonStr* s, uint32_t v, int alpha) {
    static const char* const maps[8] = {"", "1-", "bx2", "-bx2", "bias", "-bias", "s", "-"};
    const char* m = maps[(v >> 5) & 7];
    const char* ch = (v & 0x10) ? ".a" : alpha ? ".b" : ".rgb";
    if (m[0])
        pon_str_printf(s, "%s(%s%s)", m, k_reg_name[v & 15], ch);
    else
        pon_str_printf(s, "%s%s", k_reg_name[v & 15], ch);
}

static void dis_portion(PonStr* s, uint32_t in, uint32_t out, int alpha) {
    for (int k = 3; k >= 0; k--) {
        dis_input(s, (in >> (8 * k)) & 0xFF, alpha);
        pon_str_puts(s, k ? ", " : "");
    }
    uint32_t f = out >> 12;
    pon_str_printf(s, " -> ab %s, cd %s, sum %s", k_reg_name[(out >> 4) & 15], k_reg_name[out & 15],
                   k_reg_name[(out >> 8) & 15]);
    if (f & OF_AB_DOT) pon_str_puts(s, " ab=dot");
    if (f & OF_CD_DOT) pon_str_puts(s, " cd=dot");
    if (f & OF_MUX) pon_str_puts(s, " mux");
    switch (f & OF_MAPPING) {
    case OUT_BIAS: pon_str_puts(s, " bias"); break;
    case OUT_SHIFTLEFT_1: pon_str_puts(s, " x2"); break;
    case OUT_SHIFTLEFT_1_BIAS: pon_str_puts(s, " bx2"); break;
    case OUT_SHIFTLEFT_2: pon_str_puts(s, " x4"); break;
    case OUT_SHIFTRIGHT_1: pon_str_puts(s, " d2"); break;
    }
    if (f & OF_AB_BLUE_TO_ALPHA) pon_str_puts(s, " ab_b2a");
    if (f & OF_CD_BLUE_TO_ALPHA) pon_str_puts(s, " cd_b2a");
}

char* pon_psh_disassemble(const PonPshDef* def) {
    PonStr s = {0};
    int n = def->combiner_count & 0xFF;
    pon_str_printf(&s, "stages %d flags 0x%X texmodes", n, def->combiner_count >> 8);
    for (int i = 0; i < 4; i++) pon_str_printf(&s, " %s", k_tm_name[(def->texture_modes >> (5 * i)) & 0x1F]);
    pon_str_printf(&s, " dotmap 0x%X inputtex 0x%X compare 0x%X c0map 0x%08X c1map 0x%08X final_consts 0x%X\n",
                   def->dot_mapping, def->input_texture, def->compare_mode, def->c0_mapping, def->c1_mapping,
                   def->final_constants);
    for (int i = 0; i < n && i < 8; i++) {
        pon_str_printf(&s, "  %d rgb   ", i);
        dis_portion(&s, def->rgb_inputs[i], def->rgb_outputs[i], 0);
        pon_str_printf(&s, "   C0 %08X C1 %08X\n    alpha ", def->constant0[i], def->constant1[i]);
        dis_portion(&s, def->alpha_inputs[i], def->alpha_outputs[i], 1);
        pon_str_puts(&s, "\n");
    }
    if (def->final_abcd | def->final_efg) {
        pon_str_puts(&s, "  final ");
        for (int k = 3; k >= 0; k--) {
            dis_input(&s, (def->final_abcd >> (8 * k)) & 0xFF, 0);
            pon_str_puts(&s, ", ");
        }
        pon_str_puts(&s, "E ");
        dis_input(&s, (def->final_efg >> 24) & 0xFF, 0);
        pon_str_puts(&s, ", F ");
        dis_input(&s, (def->final_efg >> 16) & 0xFF, 0);
        pon_str_puts(&s, ", G ");
        dis_input(&s, (def->final_efg >> 8) & 0xFF, 1);
        pon_str_printf(&s, " flags 0x%X  C0 %08X C1 %08X\n", def->final_efg & 0xFF, def->final_constant0,
                       def->final_constant1);
    }
    return pon_str_take(&s);
}
