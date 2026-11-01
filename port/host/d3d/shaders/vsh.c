// vsh.c - NV2A vertex program microcode -> GLSL 4.10 vertex shader.
//
// The instruction encoding (field table), the semantics of paired MAC/ILU
// instructions and the GLSL helpers for the NV2A's arithmetic (_MUL's 0 * inf = 0,
// RCC's clamp, EXP/LOG/LIT, ARL's bias, the screen-space -> clip-space
// conversion) follow xemu, hw/xbox/nv2a/pgraph/glsl/vsh-prog.c and vsh.c
// (commit dc10b4ce, GPL-2.0-or-later / LGPL-2.1-or-later; Copyright (c) 2012
// espes, 2014-2015 Jannik Vogel, 2020-2025 Matt Borgerson; based on Cxbx's
// VertexShader.cpp and Dxbx's uPushBuffer.pas). The code here is a rewrite for
// the port (no qemu types, one generator per instruction, parallel reads), so
// this file is under the GPL as well.
#include "shaders_internal.h"

// ---- the instruction fields ---------------------------------------------------------
// (dword, first bit, bits); dword 0 is unused.
enum {
    F_ILU, F_MAC, F_CONST, F_V,
    F_A_NEG, F_A_SWZ_X, F_A_SWZ_Y, F_A_SWZ_Z, F_A_SWZ_W, F_A_R, F_A_MUX,
    F_B_NEG, F_B_SWZ_X, F_B_SWZ_Y, F_B_SWZ_Z, F_B_SWZ_W, F_B_R, F_B_MUX,
    F_C_NEG, F_C_SWZ_X, F_C_SWZ_Y, F_C_SWZ_Z, F_C_SWZ_W, F_C_R_HIGH, F_C_R_LOW, F_C_MUX,
    F_OUT_MAC_MASK, F_OUT_R, F_OUT_ILU_MASK, F_OUT_O_MASK, F_OUT_ORB, F_OUT_ADDRESS, F_OUT_MUX,
    F_A0X, F_FINAL,
};
static const uint8_t k_fields[][3] = {
    [F_ILU] = {1, 25, 3},          [F_MAC] = {1, 21, 4},          [F_CONST] = {1, 13, 8},
    [F_V] = {1, 9, 4},             [F_A_NEG] = {1, 8, 1},         [F_A_SWZ_X] = {1, 6, 2},
    [F_A_SWZ_Y] = {1, 4, 2},       [F_A_SWZ_Z] = {1, 2, 2},       [F_A_SWZ_W] = {1, 0, 2},
    [F_A_R] = {2, 28, 4},          [F_A_MUX] = {2, 26, 2},        [F_B_NEG] = {2, 25, 1},
    [F_B_SWZ_X] = {2, 23, 2},      [F_B_SWZ_Y] = {2, 21, 2},      [F_B_SWZ_Z] = {2, 19, 2},
    [F_B_SWZ_W] = {2, 17, 2},      [F_B_R] = {2, 13, 4},          [F_B_MUX] = {2, 11, 2},
    [F_C_NEG] = {2, 10, 1},        [F_C_SWZ_X] = {2, 8, 2},       [F_C_SWZ_Y] = {2, 6, 2},
    [F_C_SWZ_Z] = {2, 4, 2},       [F_C_SWZ_W] = {2, 2, 2},       [F_C_R_HIGH] = {2, 0, 2},
    [F_C_R_LOW] = {3, 30, 2},      [F_C_MUX] = {3, 28, 2},        [F_OUT_MAC_MASK] = {3, 24, 4},
    [F_OUT_R] = {3, 20, 4},        [F_OUT_ILU_MASK] = {3, 16, 4}, [F_OUT_O_MASK] = {3, 12, 4},
    [F_OUT_ORB] = {3, 11, 1},      [F_OUT_ADDRESS] = {3, 3, 8},   [F_OUT_MUX] = {3, 2, 1},
    [F_A0X] = {3, 1, 1},           [F_FINAL] = {3, 0, 1},
};

static inline uint32_t fld(const uint32_t* t, int f) {
    return (t[k_fields[f][0]] >> k_fields[f][1]) & ((1u << k_fields[f][2]) - 1);
}

enum { MAC_NOP, MAC_MOV, MAC_MUL, MAC_ADD, MAC_MAD, MAC_DP3, MAC_DPH, MAC_DP4, MAC_DST, MAC_MIN, MAC_MAX,
       MAC_SLT, MAC_SGE, MAC_ARL };
enum { ILU_NOP, ILU_MOV, ILU_RCP, ILU_RCC, ILU_RSQ, ILU_EXP, ILU_LOG, ILU_LIT };
enum { MUX_NONE = 0, MUX_R = 1, MUX_V = 2, MUX_C = 3 };   // input source
enum { OMUX_MAC = 0, OMUX_ILU = 1 };
enum { ORB_C = 0, ORB_O = 1 };

static const char* const k_mac_name[16] = {"nop", "mov", "mul", "add", "mad", "dp3", "dph", "dp4",
                                           "dst", "min", "max", "slt", "sge", "arl", "mac14", "mac15"};
static const char* const k_mac_func[16] = {NULL, "_MOV", "_MUL", "_ADD", "_MAD", "_DP3", "_DPH", "_DP4",
                                           "_DST", "_MIN", "_MAX", "_SLT", "_SGE", NULL, NULL, NULL};
// Inputs of each MAC operation: bit 0 A, bit 1 B, bit 2 C.
static const uint8_t k_mac_inputs[16] = {0, 1, 3, 5, 7, 3, 3, 3, 3, 3, 3, 3, 3, 1, 0, 0};
static const char* const k_ilu_name[8] = {"nop", "mov", "rcp", "rcc", "rsq", "exp", "log", "lit"};
static const char* const k_ilu_func[8] = {NULL, "_MOV", "_RCP", "_RCC", "_RSQ", "_EXP", "_LOG", "_LIT"};
// Scalar ILU operations read the first selected component (the x swizzle).
static const uint8_t k_ilu_scalar[8] = {0, 0, 1, 1, 1, 1, 1, 0};

// Output registers (ORB = 1), by address & 0xF.
static const char* const k_out_name[16] = {"oPos", NULL, NULL, "oD0", "oD1", "oFog", "oPts", "oB0",
                                           "oB1", "oT0", "oT1", "oT2", "oT3", NULL, NULL, NULL};

static const char k_comp[4] = {'x', 'y', 'z', 'w'};

// ".xyz" for a 4-bit mask (bit 3 = x ... bit 0 = w); "" for none.
static void mask_str(char out[6], uint32_t mask) {
    int n = 0;
    out[n++] = '.';
    for (int i = 0; i < 4; i++)
        if (mask & (8u >> i)) out[n++] = k_comp[i];
    out[n] = 0;
    if (n == 1) out[0] = 0;
}

// The swizzle of input A/B/C (first field = the X swizzle field) as ".xyzw".
static void swizzle_str(char out[6], const uint32_t* t, int first, int scalar) {
    out[0] = '.';
    for (int i = 0; i < 4; i++) out[1 + i] = k_comp[fld(t, scalar ? first : first + i)];
    out[5] = 0;
}

// One input as GLSL (or as assembly when asm_style).
static void input_str(char* out, size_t cap, const uint32_t* t, int which, int scalar, int asm_style) {
    int neg_f = which == 0 ? F_A_NEG : which == 1 ? F_B_NEG : F_C_NEG;
    int mux = (int)fld(t, which == 0 ? F_A_MUX : which == 1 ? F_B_MUX : F_C_MUX);
    int r = which == 0 ? (int)fld(t, F_A_R)
          : which == 1 ? (int)fld(t, F_B_R)
                       : (int)((fld(t, F_C_R_HIGH) << 2) | fld(t, F_C_R_LOW));
    char reg[40];
    switch (mux) {
    case MUX_R:
        if (r > 12 && !asm_style) {   // no such register (r0-r12): reads as 0
            snprintf(reg, sizeof reg, "vec4(0.0)");
            mux = MUX_NONE;
        } else {
            snprintf(reg, sizeof reg, asm_style ? "r%d" : "R%d", r);
        }
        break;
    case MUX_V:
        snprintf(reg, sizeof reg, "v%u", fld(t, F_V));
        break;
    case MUX_C:
        if (fld(t, F_A0X))
            snprintf(reg, sizeof reg, asm_style ? "c[a0.x+%u]" : "c[clamp(A0 + %u, 0, 191)]", fld(t, F_CONST));
        else   // the field has 8 bits; slots above 191 do not exist (clamped)
            snprintf(reg, sizeof reg, asm_style ? "c%u" : "c[%u]",
                     asm_style || fld(t, F_CONST) < 192 ? fld(t, F_CONST) : 191u);
        break;
    default:
        snprintf(reg, sizeof reg, asm_style ? "?" : "vec4(0.0)");
        break;
    }
    char sw[6];
    swizzle_str(sw, t, neg_f + 1, scalar);
    if (asm_style && !strcmp(sw, ".xyzw")) sw[0] = 0;
    if (!asm_style && mux == MUX_NONE) sw[0] = 0;
    snprintf(out, cap, "%s%s%s", fld(t, neg_f) ? "-" : "", reg, sw);
}

uint32_t pon_vsh_length(const uint32_t* program, uint32_t max) {
    for (uint32_t i = 0; i < max; i++)
        if (fld(program + 4 * i, F_FINAL)) return i + 1;
    return 0;
}

// ---- disassembly ---------------------------------------------------------------------------
static void disasm_one(PonStr* s, const uint32_t* t) {
    uint32_t mac = fld(t, F_MAC), ilu = fld(t, F_ILU);
    uint32_t omux = fld(t, F_OUT_MUX), omask = fld(t, F_OUT_O_MASK);
    char out[24] = "";
    if (omask) {
        char m[6];
        mask_str(m, omask);
        uint32_t addr = fld(t, F_OUT_ADDRESS);
        if (fld(t, F_OUT_ORB) == ORB_O)
            snprintf(out, sizeof out, "%s%s", k_out_name[addr & 15] ? k_out_name[addr & 15] : "o?", m);
        else
            snprintf(out, sizeof out, "c%u%s", addr, m);
    }
    int any = 0;
    if (mac) {
        char m[6], a[48];
        mask_str(m, fld(t, F_OUT_MAC_MASK));
        pon_str_printf(s, "%s", k_mac_name[mac]);
        int first = 1;
        if (mac == MAC_ARL) {
            pon_str_puts(s, " a0.x");
            first = 0;
        } else if (m[0] && !(ilu && fld(t, F_OUT_R) == 1)) {
            pon_str_printf(s, " r%u%s", fld(t, F_OUT_R), m);
            first = 0;
        }
        if (omux == OMUX_MAC && out[0]) {
            pon_str_printf(s, "%s%s", first ? " " : ", ", out);
            first = 0;
        }
        for (int i = 0; i < 3; i++) {
            if (!(k_mac_inputs[mac] & (1 << i))) continue;
            input_str(a, sizeof a, t, i, 0, 1);
            pon_str_printf(s, "%s%s", first ? " " : ", ", a);
            first = 0;
        }
        any = 1;
    }
    if (ilu) {
        char m[6], a[48];
        mask_str(m, fld(t, F_OUT_ILU_MASK));
        pon_str_printf(s, "%s%s", any ? " + " : "", k_ilu_name[ilu]);
        int first = 1;
        if (m[0]) {
            pon_str_printf(s, " r%u%s", mac ? 1u : fld(t, F_OUT_R), m);
            first = 0;
        }
        if (omux == OMUX_ILU && out[0]) {
            pon_str_printf(s, "%s%s", first ? " " : ", ", out);
            first = 0;
        }
        input_str(a, sizeof a, t, 2, k_ilu_scalar[ilu], 1);
        pon_str_printf(s, "%s%s", first ? " " : ", ", a);
        any = 1;
    }
    if (!any) pon_str_puts(s, "nop");
    if (fld(t, F_FINAL)) pon_str_puts(s, "  [final]");
}

char* pon_vsh_disassemble(const uint32_t* program, uint32_t ninstr) {
    PonStr s = {0};
    for (uint32_t i = 0; i < ninstr; i++) {
        const uint32_t* t = program + 4 * i;
        pon_str_printf(&s, "%3u: %08X %08X %08X  ", i, t[1], t[2], t[3]);
        disasm_one(&s, t);
        pon_str_puts(&s, "\n");
        if (fld(t, F_FINAL)) break;
    }
    return pon_str_take(&s);
}

// ---- GLSL ----------------------------------------------------------------------------------
static const char k_vsh_helpers[] =
    "vec4 oPos = vec4(0.0, 0.0, 0.0, 1.0);\n"
    "vec4 oD0 = vec4(0.0, 0.0, 0.0, 1.0);\n"
    "vec4 oD1 = vec4(0.0, 0.0, 0.0, 1.0);\n"
    "vec4 oB0 = vec4(0.0, 0.0, 0.0, 1.0);\n"
    "vec4 oB1 = vec4(0.0, 0.0, 0.0, 1.0);\n"
    "vec4 oPts = vec4(0.0, 0.0, 0.0, 1.0);\n"
    "vec4 oFog = vec4(0.0, 0.0, 0.0, 1.0);\n"
    "vec4 oT0 = vec4(0.0, 0.0, 0.0, 1.0);\n"
    "vec4 oT1 = vec4(0.0, 0.0, 0.0, 1.0);\n"
    "vec4 oT2 = vec4(0.0, 0.0, 0.0, 1.0);\n"
    "vec4 oT3 = vec4(0.0, 0.0, 0.0, 1.0);\n"
    "vec4 R0 = vec4(0.0), R1 = vec4(0.0), R2 = vec4(0.0), R3 = vec4(0.0);\n"
    "vec4 R4 = vec4(0.0), R5 = vec4(0.0), R6 = vec4(0.0), R7 = vec4(0.0);\n"
    "vec4 R8 = vec4(0.0), R9 = vec4(0.0), R10 = vec4(0.0), R11 = vec4(0.0);\n"
    "#define R12 oPos\n"   // r12 reads the position output
    "int A0 = 0;\n"
    "\n"
    "#define INFINITY (1.0 / 0.0)\n"
    "#define FLOAT_MAX uintBitsToFloat(0x7F7FFFFFu)\n"
    // |t| in [2^-64, 2^64] keeping the sign (RCC and the position's w).
    "float clampAwayZeroInf(float t) {\n"
    "  if (t > 0.0 || floatBitsToUint(t) == 0u)\n"
    "    return clamp(t, uintBitsToFloat(0x1F800000u), uintBitsToFloat(0x5F800000u));\n"
    "  return clamp(t, uintBitsToFloat(0xDF800000u), uintBitsToFloat(0x9F800000u));\n"
    "}\n"
    "vec4 NaNToOne(vec4 v) { return mix(v, vec4(1.0), isnan(v)); }\n"
    "vec4 NaNToValue(vec4 v, float r) { return mix(v, vec4(r), isnan(v)); }\n"
    // 11:11:10 signed normalized (D3DVSDT_NORMPACKED3), as the NV2A decodes it.
    "vec4 pon_unpack_11_11_10(int v) {\n"
    "  return vec4(float(bitfieldExtract(v, 0, 11)) / 1023.0, float(bitfieldExtract(v, 11, 11)) / 1023.0,\n"
    "              float(bitfieldExtract(v, 22, 10)) / 511.0, 1.0);\n"
    "}\n"
    "vec4 _MOV(vec4 a) { return a; }\n"
    // The NV2A's multiply gives 0 when either factor is 0, even times inf/NaN.
    "vec4 _MUL(vec4 a, vec4 b) {\n"
    "  vec4 z = sign(NaNToOne(a)) * sign(NaNToOne(b));\n"
    "  vec4 r = a * b;\n"
    "  return mix(r, vec4(0.0), equal(z, vec4(0.0)));\n"
    "}\n"
    "vec4 _ADD(vec4 a, vec4 c) { return a + c; }\n"
    "vec4 _MAD(vec4 a, vec4 b, vec4 c) { return _MUL(a, b) + c; }\n"
    "vec4 _DP3(vec4 a, vec4 b) { return vec4(dot(a.xyz, b.xyz)); }\n"
    "vec4 _DPH(vec4 a, vec4 b) { return vec4(dot(vec4(a.xyz, 1.0), b)); }\n"
    "vec4 _DP4(vec4 a, vec4 b) { return vec4(dot(a, b)); }\n"
    "vec4 _DST(vec4 a, vec4 b) { return vec4(1.0, a.y * b.y, a.z, b.w); }\n"
    "vec4 _MIN(vec4 a, vec4 b) { return min(a, b); }\n"
    "vec4 _MAX(vec4 a, vec4 b) { return max(a, b); }\n"
    "vec4 _SLT(vec4 a, vec4 b) { return vec4(lessThan(a, b)); }\n"
    "vec4 _SGE(vec4 a, vec4 b) { return vec4(greaterThanEqual(a, b)); }\n"
    // ARL: the bias makes 16.99.. (a byte / 255 * 255) address 17 (xemu).
    "int _ARL(float a) { return int(floor(a + 0.001)); }\n"
    "vec4 _RCP(float a) { return vec4(1.0 / a); }\n"
    "vec4 _RCC(float a) { return vec4(clampAwayZeroInf(1.0 / a)); }\n"
    "vec4 _RSQ(float a) {\n"
    "  if (a == 0.0) return vec4(INFINITY);\n"
    "  if (isinf(a)) return vec4(0.0);\n"
    "  return vec4(inversesqrt(abs(a)));\n"
    "}\n"
    "vec4 _EXP(float a) { return vec4(exp2(floor(a)), a - floor(a), exp2(a), 1.0); }\n"
    "vec4 _LOG(float a) {\n"
    "  float t = abs(a);\n"
    "  if (t == 0.0) return vec4(-INFINITY, 1.0, -INFINITY, 1.0);\n"
    "  float e = floor(log2(t));\n"
    "  return vec4(e, t / exp2(e), log2(t), 1.0);\n"
    "}\n"
    "vec4 _LIT(vec4 s) {\n"
    "  float eps = 1.0 / 256.0;\n"
    "  s.w = clamp(s.w, -(128.0 - eps), 128.0 - eps);\n"
    "  s.x = max(s.x, 0.0);\n"
    "  s.y = max(s.y, 0.0);\n"
    "  return vec4(1.0, s.x, (s.x > 0.0) ? exp2(s.w * log2(s.y)) : 0.0, 1.0);\n"
    "}\n";

// One instruction as GLSL: all inputs are read before anything is written (the
// MAC and the ILU run in parallel and may write what the other reads).
static int emit_instruction(PonStr* s, const uint32_t* t, uint32_t slot, const char* name) {
    uint32_t mac = fld(t, F_MAC), ilu = fld(t, F_ILU);
    if (mac > MAC_ARL) {
        pon_log_once("vsh-mac", "%s: slot %u: unknown MAC operation %u (ignored)", name, slot, mac);
        mac = MAC_NOP;
    }
    if (mac == MAC_NOP && ilu == ILU_NOP) return 0;
    uint32_t omux = fld(t, F_OUT_MUX), omask = fld(t, F_OUT_O_MASK);
    uint32_t orb = fld(t, F_OUT_ORB), oaddr = fld(t, F_OUT_ADDRESS);
    uint32_t out_r = fld(t, F_OUT_R);
    uint32_t mac_mask = fld(t, F_OUT_MAC_MASK), ilu_mask = fld(t, F_OUT_ILU_MASK);
    int paired = mac != MAC_NOP && ilu != ILU_NOP;
    char a[64], m[6];

    pon_str_puts(s, "  { // ");
    disasm_one(s, t);
    pon_str_puts(s, "\n");
    if (mac != MAC_NOP) {
        static const char* const ab_names[3] = {"A", "B", "C"};
        for (int i = 0; i < 3; i++) {
            if (!(k_mac_inputs[mac] & (1 << i))) continue;
            input_str(a, sizeof a, t, i, 0, 0);
            pon_str_printf(s, "    vec4 %s = %s;\n", ab_names[i], a);
        }
    }
    if (ilu != ILU_NOP) {
        input_str(a, sizeof a, t, 2, k_ilu_scalar[ilu], 0);
        pon_str_printf(s, "    vec4 IC = %s;\n", a);
    }
    if (mac == MAC_ARL) {
        pon_str_puts(s, "    int ARL = _ARL(A.x);\n");
    } else if (mac != MAC_NOP) {
        switch (k_mac_inputs[mac]) {
        case 1: pon_str_printf(s, "    vec4 M = %s(A);\n", k_mac_func[mac]); break;
        case 3: pon_str_printf(s, "    vec4 M = %s(A, B);\n", k_mac_func[mac]); break;
        case 5: pon_str_printf(s, "    vec4 M = %s(A, C);\n", k_mac_func[mac]); break;
        case 7: pon_str_printf(s, "    vec4 M = %s(A, B, C);\n", k_mac_func[mac]); break;
        }
    }
    if (ilu != ILU_NOP) {
        if (k_ilu_scalar[ilu])
            pon_str_printf(s, "    vec4 I = %s(IC.x);\n", k_ilu_func[ilu]);
        else
            pon_str_printf(s, "    vec4 I = %s(IC);\n", k_ilu_func[ilu]);
    }

    // Writes. MAC -> R[out_r] (a paired MAC that targets R1 is dropped, as xemu
    // does: the ILU owns R1 then); ILU -> R1 when paired, else R[out_r].
    if (mac == MAC_ARL) {
        pon_str_puts(s, "    A0 = ARL;\n");
    } else if (mac != MAC_NOP && mac_mask && !(paired && out_r == 1)) {
        mask_str(m, mac_mask);
        if (out_r <= 12)
            pon_str_printf(s, "    R%u%s = M%s;\n", out_r, m, m);
        else
            pon_log_once("vsh-rwrite", "%s: slot %u writes r%u: no such register (ignored)", name, slot, out_r);
    }
    if (ilu != ILU_NOP && ilu_mask) {
        uint32_t r = paired ? 1u : out_r;
        mask_str(m, ilu_mask);
        if (r <= 12)
            pon_str_printf(s, "    R%u%s = I%s;\n", r, m, m);
        else
            pon_log_once("vsh-rwrite", "%s: slot %u writes r%u: no such register (ignored)", name, slot, r);
    }
    if (omask && ((omux == OMUX_MAC && mac != MAC_NOP && mac != MAC_ARL) || (omux == OMUX_ILU && ilu != ILU_NOP))) {
        const char* src = omux == OMUX_MAC ? "M" : "I";
        if (orb == ORB_C) {
            pon_log_once("vsh-cwrite", "%s: slot %u writes constant c%u: not supported (ignored)", name, slot, oaddr);
        } else {
            const char* reg = k_out_name[oaddr & 15];
            if (!reg) {
                pon_log_once("vsh-owrite", "%s: slot %u writes output register %u: none (ignored)", name, slot, oaddr);
            } else if ((oaddr & 15) == 5) {
                // oFog: the most significant written component lands in x (xemu).
                pon_str_printf(s, "    oFog.x = %s.%c;\n", src,
                               (omask & 1) ? 'w' : (omask & 2) ? 'z' : (omask & 4) ? 'y' : 'x');
            } else {
                mask_str(m, omask);
                pon_str_printf(s, "    %s%s = %s%s;\n", reg, m, src, m);
            }
        }
    }
    pon_str_puts(s, "  }\n");
    return 0;
}

char* pon_vsh_to_glsl(const uint32_t* program, uint32_t ninstr, const PonVshInfo* info, const char* name) {
    PonVshInfo zero = {0};
    if (!info) info = &zero;
    if (!name) name = "vsh";
    uint32_t n = pon_vsh_length(program, ninstr > PON_VSH_SLOTS ? PON_VSH_SLOTS : ninstr);
    if (n == 0) {
        pon_log("shaders", "%s: no FINAL instruction in %u slots", name, ninstr);
        return NULL;
    }
    PonStr s = {0};
    pon_str_puts(&s, PON_GLSL_VERSION);
    pon_str_printf(&s, "// %s: NV2A vertex program, %u instructions (port/host/d3d/shaders/vsh.c)\n", name, n);
    pon_str_puts(&s,
                 "layout(std140) uniform PonVertex {\n"
                 "  vec4 c[192];\n"
                 "  vec4 pon_surface;\n"
                 "  vec4 pon_zclip;\n"
                 "  vec4 pon_fog;\n"
                 "  vec4 pon_vreserved;\n"
                 "};\n");
    for (int i = 0; i < 16; i++) {
        if (info->packed_attrs & (1u << i))
            pon_str_printf(&s, "layout(location = %d) in int v%d_packed;\n", i, i);
        else
            pon_str_printf(&s, "layout(location = %d) in vec4 v%d;\n", i, i);
    }
    pon_str_puts(&s,
                 "out vec4 pon_D0;\n"
                 "out vec4 pon_D1;\n"
                 "out vec4 pon_T0;\n"
                 "out vec4 pon_T1;\n"
                 "out vec4 pon_T2;\n"
                 "out vec4 pon_T3;\n"
                 "out float pon_Fog;\n"
                 "out float pon_Depth;\n");
    pon_str_puts(&s, k_vsh_helpers);
    pon_str_puts(&s, "\nvoid main() {\n");
    for (int i = 0; i < 16; i++)
        if (info->packed_attrs & (1u << i)) pon_str_printf(&s, "  vec4 v%d = pon_unpack_11_11_10(v%d_packed);\n", i, i);
    for (uint32_t i = 0; i < n; i++) {
        if (emit_instruction(&s, program + 4 * i, i, name) < 0) {
            free(pon_str_take(&s));
            return NULL;
        }
    }

    // Fog (never enabled by this game; xemu's formulas, parameters in pon_fog.xy).
    if (info->fog_mode & 3) {
        pon_str_puts(&s, "  float fogDistance = oFog.x;\n  float fogFactor;\n");
        int abs_mode = (info->fog_mode & 4) != 0;
        float inf_result = 1.0f, nan_result = 1.0f;
        switch (info->fog_mode & 3) {
        case 1:
            pon_str_puts(&s, "  fogFactor = pon_fog.x + fogDistance * pon_fog.y - 1.0;\n");
            break;
        case 2:
            pon_str_puts(&s, "  fogFactor = pon_fog.x + exp2(fogDistance * pon_fog.y * 16.0) - 1.5;\n");
            if (abs_mode) inf_result = nan_result = 0.0f;
            break;
        default:
            pon_str_puts(&s, "  fogFactor = pon_fog.x + exp2(-fogDistance * fogDistance * pon_fog.y * pon_fog.y * 32.0) - 1.5;\n");
            inf_result = nan_result = 0.0f;
            break;
        }
        if (abs_mode) pon_str_puts(&s, "  fogFactor = abs(fogFactor);\n");
        pon_str_printf(&s,
                       "  if (isinf(fogDistance)) oFog = vec4(%.1f);\n"
                       "  else oFog = clamp(NaNToValue(vec4(fogFactor), %.1f), -FLOAT_MAX, FLOAT_MAX);\n"
                       "  pon_Fog = oFog.x;\n",
                       inf_result, nan_result);
    } else {
        pon_str_puts(&s, "  pon_Fog = 1.0;\n");
    }

    pon_str_puts(&s,
                 "  pon_D0 = clamp(NaNToOne(oD0), 0.0, 1.0);\n"
                 "  pon_T0 = oT0;\n"
                 "  pon_T1 = oT1;\n"
                 "  pon_T2 = oT2;\n"
                 "  pon_T3 = oT3;\n");
    if (info->specular_enable)
        pon_str_puts(&s, "  pon_D1 = clamp(NaNToOne(oD1), 0.0, 1.0);\n");
    else
        pon_str_puts(&s, "  pon_D1 = vec4(0.0, 0.0, 0.0, 1.0);\n");

    // Screen space (NV2A) -> clip space (GL); see shaders.h "Position".
    pon_str_puts(&s,
                 "  vec4 p = oPos;\n"
                 "  p.xy = trunc(p.xy * 16.0) / 16.0;\n"
                 "  float w = clampAwayZeroInf(p.w);\n"
                 "  vec2 ndc = 2.0 * (p.xy + pon_surface.zw) / pon_surface.xy - 1.0;\n");
    if (info->depth_mode == PON_DEPTH_Z)
        pon_str_puts(&s, "  float zd = p.z;\n");
    else
        pon_str_puts(&s, "  float zd = w;\n");
    if (info->depth_mode == PON_DEPTH_W_FAST)
        pon_str_puts(&s,
                     "  float zc = 0.0;\n"
                     "  if (pon_zclip.y > pon_zclip.x && pon_zclip.x > 0.0)\n"
                     "    zc = 2.0 * (w - pon_zclip.x) / (1.0 - pon_zclip.x / pon_zclip.y) - w;\n"
                     "  else if (pon_zclip.y > pon_zclip.x)   // no near plane: linear in w (approximate)\n"
                     "    zc = (2.0 * (zd - pon_zclip.x) / (pon_zclip.y - pon_zclip.x) - 1.0) * w;\n");
    else
        pon_str_puts(&s,
                     "  float zc = 0.0;\n"
                     "  if (pon_zclip.y > pon_zclip.x)\n"
                     "    zc = (2.0 * (zd - pon_zclip.x) / (pon_zclip.y - pon_zclip.x) - 1.0) * w;\n");
    pon_str_puts(&s,
                 "  pon_Depth = zd;\n"
                 "  gl_Position = vec4(ndc * w, zc, w);\n"
                 "}\n");
    return pon_str_take(&s);
}

uint64_t pon_vsh_key(const uint32_t* program, uint32_t ninstr, const PonVshInfo* info) {
    PonVshInfo zero = {0};
    if (!info) info = &zero;
    uint32_t n = pon_vsh_length(program, ninstr > PON_VSH_SLOTS ? PON_VSH_SLOTS : ninstr);
    uint64_t h = PON_FNV_SEED;
    h = pon_fnv1a(h, &n, sizeof n);
    h = pon_fnv1a(h, program, (size_t)n * 16);
    PonVshInfo k = *info;
    memset(k.reserved, 0, sizeof k.reserved);
    h = pon_fnv1a(h, &k, sizeof k);
    return h | 1;   // never 0
}
