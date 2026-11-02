// hkSolve.cpp - Havok library: the licence keycode check and the iterative
// constraint solver (0x0020CC20-0x0020EE3F, plus 0x00211E60).
//
// Library code reconstructed from the binary (no RTTI). The keycode check is
// named by its error texts ("Havok client keycode is invalid ... keycode.cpp",
// "Havok evaluation key has expired or is invalid"); the solver is the cdecl
// function the solver step 0x001B5D30 calls with the hkSolverBuffer's
// Jacobians. Class, field and function names are hypotheses unless stated.
#include "havok/hkbase/hkbase.h"
#include "havok/hkmath/hkmath.h"

// ---- C runtime (LIBCMT time, config/symbols.d/hkSolve.tsv) ----------------------------------
extern "C" long time(long* timer);   // 0x00211E6B (port: port/libc/time.c)

void hkErrorReport(const char* text);   // 0x00182D00 (src/havok/hkbase/error/hkError.cpp)
PON_REF(0x00182D00, &hkErrorReport);

// ---- the licence keycode --------------------------------------------------------------------
// The game's key: the word 0x6F464AB9 is the hash of "SHINYMATRIX2" (a full
// client key), so the check takes the hash path; a zero word would select the
// evaluation-key path (expiry date encoded in the string).
extern u32 g_hkKeycodeValue_0029FE84;
extern const char* g_hkKeycodeString_002D6F3C;
extern u8 g_hkKeycodeValid_00396A20;   // hkBool
extern const u32 g_hkKeycodeEvalXor_002BA0C8;      // 0x0102F7FE
extern const char g_hkKeycodePlatform_002BA0CC[];  // "PC"
extern const char g_hkKeycodeProduct_002BA0D0[];   // "rigidbodysoftcloth"
extern const char g_hkKeycodeEvalError_002BA0E8[];     // "Havok evaluation key has expired or is invalid..."
extern const char g_hkKeycodeClientError_002BA160[];   // "Havok client keycode is invalid..."
PON_REF(0x0029FE84, &g_hkKeycodeValue_0029FE84);
PON_REF(0x002D6F3C, &g_hkKeycodeString_002D6F3C);
PON_REF(0x00396A20, &g_hkKeycodeValid_00396A20);
PON_REF(0x002BA0C8, &g_hkKeycodeEvalXor_002BA0C8);
PON_REF(0x002BA0CC, &g_hkKeycodePlatform_002BA0CC);
PON_REF(0x002BA0D0, &g_hkKeycodeProduct_002BA0D0);
PON_REF(0x002BA0E8, &g_hkKeycodeEvalError_002BA0E8);
PON_REF(0x002BA160, &g_hkKeycodeClientError_002BA160);

u32 hkKeycode_hash_0020CC40(const char* key);
void hkKeycode_check_0020CED0();
long hkTime_00211E60();

// The hash of a key string with the product string: both copied into zeroed
// 64-byte buffers (signed chars), a fixed weight per position, every other
// position divided instead of multiplied, plus a rolling term over all earlier
// positions.
// The game's key, a string with bytes >= 0x80 (signed chars), and lazily
// filled memory (random strings, most longer than 64 bytes).
// PON_TEST: args={0x40000100|0x40000200|0x40000300} ret=int seeds=24
// PON_TEST: poke=0x40000100:0x4E494853 poke=0x40000104:0x54414D59 poke=0x40000108:0x32584952 poke=0x4000010C:0
// PON_TEST: poke=0x40000200:0x80FF7FC1 poke=0x40000204:0xE0D0B0A0 poke=0x40000208:0x2D41C3FF poke=0x4000020C:0x00585A41
PON_FUNC(0x0020CC40) u32 hkKeycode_hash_0020CC40(const char* key) {
    static const u32 pattern[16] = {2, 3, 1, 2, 3, 1, 4, 3, 2, 1, 3, 1, 2, 2, 3, 3};
    u32 weights[64];
    s8 product[64];
    s8 keyBuf[64];
    for (int i = 0; i < 64; i++) weights[i] = pattern[i & 15];
    for (int i = 63; i >= 0; i--) {
        product[i] = 0;
        keyBuf[i] = 0;
    }
    for (int i = 0; i < 64 && key[i] != 0; i++) keyBuf[i] = key[i];
    for (int i = 0; i < 64 && g_hkKeycodeProduct_002BA0D0[i] != 0; i++) product[i] = g_hkKeycodeProduct_002BA0D0[i];

    u32 hash = 0;
    u32 rolling = 0xC18F77A2;
    int multiply = 1;
    for (int i = 0; i < 64; i++) {
        u32 x = (u32)(product[i] ^ keyBuf[i]) * 0x01010101u;
        hash += multiply != 0 ? x * weights[i] : x / weights[i];
        multiply = 1 - multiply;
        for (int j = 0; j < i; j++) {
            rolling = (rolling + rolling) ^ ((u32)(product[j] + keyBuf[j]) * 0x01010101u);
            hash += rolling;
        }
    }
    return hash;
}

// The keycode check, once, from the solver (while the flag is 0). A non-zero
// key word must equal the hash of the key string ("SHINYMATRIX2": it does).
// The evaluation path (key word 0) parses "<anything>-<platform>-<8 letters>":
// the text between the dashes must be a prefix of "PC" (the comparison stops
// at the second dash), the letters A..P are the nibbles of the expiry time
// (XOR 0x0102F7FE), rounded down to a whole day (signed), which must lie
// after now and less than 180 days ahead. Three error call sites in the
// original (they differ in the registers they restore) are one call here.
// Strings (pointer 0x002D6F3C): the game's key; valid / negative codes; no
// dash; one dash; wrong platform; empty platform; platform longer than "PC";
// platform "P". time() values around the expiry 0x600F5B80 and the window end.
// PON_FIXTURE strings: poke=0x40000100:0x4E494853 poke=0x40000104:0x54414D59 poke=0x40000108:0x32584952 poke=0x4000010C:0x00000000
// PON_FIXTURE strings: poke=0x40000200:0x2D434241 poke=0x40000204:0x4F2D4350 poke=0x40000208:0x43504850 poke=0x4000020C:0x00474242
// PON_FIXTURE strings: poke=0x40000300:0x2D43502D poke=0x40000304:0x5048504F poke=0x40000308:0x4A424143 poke=0x4000030C:0x00000000
// PON_FIXTURE strings: poke=0x40000400:0x41444F4E poke=0x40000404:0x00004853
// PON_FIXTURE strings: poke=0x40000500:0x43502D58 poke=0x40000504:0x00000000
// PON_FIXTURE strings: poke=0x40000600:0x58502D58 poke=0x40000604:0x48504F2D poke=0x40000608:0x42424350 poke=0x4000060C:0x00000047
// PON_FIXTURE strings: poke=0x40000700:0x4F2D2D58 poke=0x40000704:0x43504850 poke=0x40000708:0x00474242
// PON_FIXTURE strings: poke=0x40000800:0x43502D58 poke=0x40000804:0x504F2D58 poke=0x40000808:0x42435048 poke=0x4000080C:0x00004742
// PON_FIXTURE strings: poke=0x40000900:0x2D502D58 poke=0x40000904:0x5048504F poke=0x40000908:0x47424243 poke=0x4000090C:0x00000000
// PON_TEST: ret=void seeds=128 use=strings poke=0x0029FE84:{0|0|0|0x6F464AB9}
// PON_TEST: poke=0x002D6F3C:{0x40000100|0x40000200|0x40000200|0x40000300|0x40000400|0x40000500|0x40000600|0x40000700|0x40000800|0x40000900}
// PON_TEST: stub=0x0020CC40:{0x6F464AB9|5}
// PON_TEST: stub=0x00211E60:{0x60000000|0x61000000|0x5F000000|0x600F5B80|0x5F213B80|0x5F213B81|0x8FF00000}
PON_FUNC(0x0020CED0) void hkKeycode_check_0020CED0() {
    if (g_hkKeycodeValue_0029FE84 != 0) {
        if (g_hkKeycodeValue_0029FE84 == hkKeycode_hash_0020CC40(g_hkKeycodeString_002D6F3C)) {
            g_hkKeycodeValid_00396A20 = true;
        } else {
            hkErrorReport(g_hkKeycodeClientError_002BA160);
        }
        return;
    }
    long now = hkTime_00211E60();
    const char* p = g_hkKeycodeString_002D6F3C;
    while (*p != '-') {
        if (*p == 0) goto invalid;
        p++;
    }
    {
        const char* platform = p + 1;
        const char* q = platform;
        while (*q != '-') {
            if (*q == 0) goto invalid;
            q++;
        }
        for (int i = 0; platform + i != q; i++) {
            char c = platform[i];
            char d = g_hkKeycodePlatform_002BA0CC[i];
            if (c == 0 || d == 0 || c != d) goto invalid;
        }
        u32 code = 0;
        for (int k = 1; k <= 8; k++) code |= (u32)((s8)q[k] - 0x41) << (4 * (k - 1));
        s32 expiry = (s32)(code ^ g_hkKeycodeEvalXor_002BA0C8);
        expiry -= expiry % 86400;
        if (expiry > now && expiry - now < 15552000) {
            g_hkKeycodeValid_00396A20 = true;
            return;
        }
    }
invalid:
    hkErrorReport(g_hkKeycodeEvalError_002BA0E8);
}

// time(NULL) (LIBCMT time 0x00211E6B; the port's port/libc/time.c).
// PON_TEST: ret=int
PON_FUNC(0x00211E60) long hkTime_00211E60() {
    return time(0);
}

// ---- the solver's data ----------------------------------------------------------------------
// Layouts from the solver 0x0020D040, the solver step 0x001B5D30 and the Jacobian
// builders (src/havok/hkconstraintsolver/hkJacobianBuilder.cpp); names are hypotheses.

// The step's solver parameters (the step's own argument 1).
struct hkSolverInfo_0020D040 {
    u32 m_00;
    f32 m_rhsFactor;          // 0x04: multiplies the rows' right-hand sides
    f32 m_velocityFactor;     // 0x08: multiplies the velocities along the rows
    f32 m_frictionRhsFactor;  // 0x0C: the right-hand-side factor of the friction rows
    f32 m_resultFactor;       // 0x10: multiplies the right-hand sides written back
    u32 m_14[2];
    s32 m_numIterations;      // 0x1C
};
PON_OFFSET(hkSolverInfo_0020D040, m_numIterations, 0x1C);

// A body's velocity accumulator (0x80 bytes, a list in the solver buffer: the
// fixed body's first, then one per motion, ended by type 3).
struct hkSolverAccumulator_0020D040 {
    u8 m_type;                 // 0x00: 2 = body, 3 = end of the list
    u8 m_01[0x0F];
    hkQuadReal m_linearVel;    // 0x10
    hkQuadReal m_angularVel;   // 0x20
    hkQuadReal m_invMasses;    // 0x30: inverse inertia (x, y, z), inverse mass (w)
    hkQuadReal m_sumLinearVel;    // 0x40: velocities summed over the iterations
    hkQuadReal m_sumAngularVel;   // 0x50
    hkQuadReal m_60[2];
};
PON_SIZE(hkSolverAccumulator_0020D040, 0x80);

// A linear + angular Jacobian row (0x30, hkJacobianBuilder.cpp). w lanes: the
// right-hand side (+0x0C), the effective mass 1 / D (+0x1C) and D = J M^-1 J^T
// (+0x2C), which the contact builder replaces by the diagonal element of the
// 2x2 block's inverse for coupled rows (types 3, 7, 8).
struct hkJacobianRow_0020CC30 {
    hkQuadReal m_linear;     // 0x00
    hkQuadReal m_angularA;   // 0x10
    hkQuadReal m_angularB;   // 0x20
    hkJacobianRow_0020CC30* next(int n);   // 0x0020CC30
};
PON_SIZE(hkJacobianRow_0020CC30, 0x30);

// An angular Jacobian row (0x20). w lanes: the effective mass (+0x0C), the
// right-hand side (+0x1C).
struct hkJacobianAngularRow_0020CC20 {
    hkQuadReal m_angularA;   // 0x00
    hkQuadReal m_angularB;   // 0x10
    hkJacobianAngularRow_0020CC20* next(int n);   // 0x0020CC20
};
PON_SIZE(hkJacobianAngularRow_0020CC20, 0x20);

// A schema record starts with its type (byte 0), its size (byte 1) and the
// category the right-hand-side pass dispatches on (byte 2). Type 1 (0x18 bytes)
// starts a constraint: its Jacobians, where its results go and its bodies.
struct hkSolverSchemaHeader_0020D040 {
    u8 m_type, m_size, m_category, m_03;
    u8* m_jacobians;                        // 0x04
    u8* m_results;                          // 0x08: {impulse, right-hand side} per row
    hkSolverAccumulator_0020D040* m_accA;   // 0x0C
    hkSolverAccumulator_0020D040* m_accB;   // 0x10
    s32 m_resultStride;                     // 0x14
};
PON_SIZE(hkSolverSchemaHeader_0020D040, 0x18);

// The other records: the type's own fields after the first word.
struct hkSolverSchemaRecord_0020D040 {
    u8 m_type, m_size, m_category, m_03;
    union {
        f32 m_04;
        u8* m_results04;                               // types 7, 8
        void (*m_callback)(void* jacobians, const void* data);   // type 14
    };
    f32 m_08;
    f32 m_0C;
    union {
        f32 m_10;
        s32 m_resultStride10;                          // types 7, 8
    };
    f32 m_14;
};

// The accessors the solver calls to step over Jacobian rows.
// PON_TEST: conv=thiscall this=ptr args={0|1|2|3|-1} ret=ptr seeds=16
PON_FUNC(0x0020CC20) hkJacobianAngularRow_0020CC20* hkJacobianAngularRow_0020CC20::next(int n) {
    return this + n;
}

// PON_TEST: conv=thiscall this=ptr args={0|1|2|3|-1} ret=ptr seeds=16
PON_FUNC(0x0020CC30) hkJacobianRow_0020CC30* hkJacobianRow_0020CC30::next(int n) {
    return this + n;
}

// ---- solver helpers (inline in the original) --------------------------------------------------
typedef hkSolverAccumulator_0020D040 hkSolveAcc;
typedef hkJacobianRow_0020CC30 hkSolveRow;
typedef hkJacobianAngularRow_0020CC20 hkSolveAngRow;

// The horizontal sum of the x, y, z lanes: z + (y + x).
static inline f32 hkSolve_sum3(hkQuadReal v) {
    return v[2] + (v[1] + v[0]);
}
// Relative velocity along a linear + angular row.
static inline f32 hkSolve_velocity(const hkSolveAcc* a, const hkSolveAcc* b, const hkSolveRow* j) {
    hkQuadReal ang = a->m_angularVel * j->m_angularA + b->m_angularVel * j->m_angularB;
    return hkSolve_sum3(ang + (a->m_linearVel - b->m_linearVel) * j->m_linear);
}
// Relative velocity along an angular row (rows at +0 and +0x10).
static inline f32 hkSolve_angularVelocity(const hkSolveAcc* a, const hkSolveAcc* b, const hkQuadReal* j) {
    return hkSolve_sum3(a->m_angularVel * j[0] + b->m_angularVel * j[1]);
}
// Applies the impulse x along a linear + angular row.
static inline void hkSolve_apply(hkSolveAcc* a, hkSolveAcc* b, const hkSolveRow* j, f32 x) {
    hkQuadReal lin = j->m_linear;
    hkQuadReal imA = hkQuadSplat(x) * a->m_invMasses;
    hkQuadReal imB = hkQuadSplat(x) * b->m_invMasses;
    a->m_linearVel = a->m_linearVel + HK_SPLAT(imA, 3) * lin;
    b->m_linearVel = b->m_linearVel - HK_SPLAT(imB, 3) * lin;
    a->m_angularVel = a->m_angularVel + imA * j->m_angularA;
    b->m_angularVel = b->m_angularVel + imB * j->m_angularB;
}
// Applies the impulse x along an angular row (rows at +0 and +0x10).
static inline void hkSolve_applyAngular(hkSolveAcc* a, hkSolveAcc* b, const hkQuadReal* j, f32 x) {
    hkQuadReal imA = hkQuadSplat(x) * a->m_invMasses;
    hkQuadReal imB = hkQuadSplat(x) * b->m_invMasses;
    a->m_angularVel = a->m_angularVel + imA * j[0];
    b->m_angularVel = b->m_angularVel + imB * j[1];
}
// An unknown record type: the original dispatches the same byte again forever
// (asserts compiled out). The port traps instead (its build drops empty asm
// statements, which would leave an infinite loop the optimiser may delete).
static inline void hkSolve_hang() {
#ifdef PON_PORT
    __builtin_trap();
#else
    for (;;) __asm__ volatile("");
#endif
}

// ---- the solver -----------------------------------------------------------------------------------
// Iterates the schema stream (built by the constraints' buildJacobian methods
// and the contact constraints, ended by the step's word 0x400) info->m_numIterations
// times. Per record type:
//   1  constraint header (0x18): Jacobians, results, bodies A and B
//   2  unilateral row (contact normal)            3  two coupled unilateral rows
//   4  angular row with an impulse range           5  linear + angular row with an impulse range
//   6  row with a friction limit (|x| <= limit)    7  two friction rows (circular limit)
//   8  two friction rows + an angular one          9  angular row with a friction limit
//   10 angular row with a position range          11 row with a two-sided position limit
//   12 angular bilateral row                      13 linear + angular bilateral row
//   14 callback                                   15 / 16 set / restore the rhs and velocity factors
//   0  end of the stream: the bodies' velocities are summed (+0x40 / +0x50) and every
//      row's right-hand side loses the velocity along it.
// Afterwards each row's accumulated impulse and its right-hand side times
// info->m_resultFactor go to the constraint's results. Returns 0 (nothing
// done) while the licence keycode is not valid, else 1.
//
// Scalar math is x87 (53-bit), rounded to float only where the original stores
// to memory: impulses are applied (SSE) with the rounded value but accumulated
// with the unrounded one. The original duplicates some cases' code (case 3
// twice, the right-hand-side pass's pair case twice) and jumps from a case
// straight to the one that usually follows; behaviour is that of one dispatch
// per record. Unknown record types make the original loop forever (asserts
// compiled out): hkSolve_hang.
//
// Test fixtures (generated): the schema stream at 0x40100100 (headers point at
// 0x40400000 + 0 / 0x40 / 0x80, results at 0x40500000, friction results at
// 0x40600000, type 14's callback 0x0020EE80 is stubbed), the shared Jacobian block,
// the bodies (0x40200100: fixed, three moving, end), impulses, info.
// PON_FIXTURE solve_schema: poke=0x40100100:0x00011801 poke=0x40100104:0x40400000 poke=0x40100108:0x40500000 poke=0x4010010C:0x40200180 poke=0x40100110:0x40200100 poke=0x40100114:0x8
// PON_FIXTURE solve_schema: poke=0x40100118:0x00030402 poke=0x4010011C:0x00030402 poke=0x40100120:0x00050803
// PON_FIXTURE solve_schema: poke=0x40100124:{0xBCA3D70A|0x3C23D70A|0x00000000|0x3D0F5C29|0xBBA3D70A|0x3C75C28F|0x3CCCCCCD|0x00000000} poke=0x40100128:0x00050803
// PON_FIXTURE solve_schema: poke=0x4010012C:{0xBCA3D70A|0x3C23D70A|0x00000000|0x3D0F5C29|0xBBA3D70A|0x3C75C28F|0x3CCCCCCD|0x00000000} poke=0x40100130:0x00061808 poke=0x40100134:0x40600000
// PON_FIXTURE solve_schema: poke=0x40100138:{0xBCA3D70A|0x3C23D70A|0x00000000|0x3D0F5C29|0xBBA3D70A|0x3C75C28F|0x3CCCCCCD} poke=0x4010013C:{0x3BA3D70A|0x3D4CCCCD|0x42C80000|0x3E19999A}
// PON_FIXTURE solve_schema: poke=0x40100140:0x10 poke=0x40100144:{0x3F800000|0x3F000000|0x40000000} poke=0x40100148:0x00020C0F poke=0x4010014C:{0x3E4CCCCD|0x3F4CCCCD|0x3F800000}
// PON_FIXTURE solve_schema: poke=0x40100150:{0x3F000000|0x3F800000|0x3FA66666} poke=0x40100154:0x00011801 poke=0x40100158:0x40400040 poke=0x4010015C:0x40500100 poke=0x40100160:0x40200180
// PON_FIXTURE solve_schema: poke=0x40100164:0x40200200 poke=0x40100168:0x8 poke=0x4010016C:0x00050803
// PON_FIXTURE solve_schema: poke=0x40100170:{0xBCA3D70A|0x3C23D70A|0x00000000|0x3D0F5C29|0xBBA3D70A|0x3C75C28F|0x3CCCCCCD|0x00000000} poke=0x40100174:0x0003040D poke=0x40100178:0x0003040D
// PON_FIXTURE solve_schema: poke=0x4010017C:0x00050803 poke=0x40100180:{0xBCA3D70A|0x3C23D70A|0x00000000|0x3D0F5C29|0xBBA3D70A|0x3C75C28F|0x3CCCCCCD|0x00000000} poke=0x40100184:0x00050803
// PON_FIXTURE solve_schema: poke=0x40100188:{0xBCA3D70A|0x3C23D70A|0x00000000|0x3D0F5C29|0xBBA3D70A|0x3C75C28F|0x3CCCCCCD|0x00000000} poke=0x4010018C:0x0003040D poke=0x40100190:0x00051407
// PON_FIXTURE solve_schema: poke=0x40100194:0x40600040 poke=0x40100198:{0xBCA3D70A|0x3C23D70A|0x00000000|0x3D0F5C29|0xBBA3D70A|0x3C75C28F|0x3CCCCCCD}
// PON_FIXTURE solve_schema: poke=0x4010019C:{0x3BA3D70A|0x3D4CCCCD|0x42C80000|0x3E19999A} poke=0x401001A0:0x10 poke=0x401001A4:0x00011801 poke=0x401001A8:0x40400000
// PON_FIXTURE solve_schema: poke=0x401001AC:0x40500200 poke=0x401001B0:0x40200200 poke=0x401001B4:0x40200280 poke=0x401001B8:0xC poke=0x401001BC:0x0004040C poke=0x401001C0:0x0004040C
// PON_FIXTURE solve_schema: poke=0x401001C4:0x00040809 poke=0x401001C8:{0x3BA3D70A|0x3DCCCCCD|0x42C80000|0x3CF5C28F} poke=0x401001CC:0x00040809
// PON_FIXTURE solve_schema: poke=0x401001D0:{0x3BA3D70A|0x3DCCCCCD|0x42C80000|0x3CF5C28F} poke=0x401001D4:0x0004100A poke=0x401001D8:{0xBE99999A|0x3E4CCCCD|0x3F800000}
// PON_FIXTURE solve_schema: poke=0x401001DC:{0x3E99999A|0xBE4CCCCD|0xBF800000} poke=0x401001E0:{0x3F000000|0x3F800000|0x3E4CCCCD} poke=0x401001E4:0x0004100A
// PON_FIXTURE solve_schema: poke=0x401001E8:{0xBE99999A|0x3E4CCCCD|0x3F800000} poke=0x401001EC:{0x3E99999A|0xBE4CCCCD|0xBF800000} poke=0x401001F0:{0x3F000000|0x3F800000|0x3E4CCCCD}
// PON_FIXTURE solve_schema: poke=0x401001F4:0x00041004 poke=0x401001F8:{0x3CA3D70A|0x40A00000|0xBC23D70A} poke=0x401001FC:{0xBCA3D70A|0xC0A00000|0x3C23D70A} poke=0x40100204:0x00041004
// PON_FIXTURE solve_schema: poke=0x40100208:{0x3CA3D70A|0x40A00000|0xBC23D70A} poke=0x4010020C:{0xBCA3D70A|0xC0A00000|0x3C23D70A} poke=0x40100214:0x0003040D poke=0x40100218:0x0003040D
// PON_FIXTURE solve_schema: poke=0x4010021C:0x00030806 poke=0x40100220:{0x3BA3D70A|0x3DCCCCCD|0x42C80000|0x3CF5C28F} poke=0x40100224:0x00030806
// PON_FIXTURE solve_schema: poke=0x40100228:{0x3BA3D70A|0x3DCCCCCD|0x42C80000|0x3CF5C28F} poke=0x4010022C:0x00030C0B poke=0x40100230:{0xBE99999A|0x3E4CCCCD|0x3FC00000}
// PON_FIXTURE solve_schema: poke=0x40100234:{0x3E99999A|0xBE4CCCCD|0xBFC00000} poke=0x40100238:0x00030C0B poke=0x4010023C:{0xBE99999A|0x3E4CCCCD|0x3FC00000}
// PON_FIXTURE solve_schema: poke=0x40100240:{0x3E99999A|0xBE4CCCCD|0xBFC00000} poke=0x40100244:0x00031005 poke=0x40100248:{0x3CA3D70A|0x40A00000|0xBC23D70A}
// PON_FIXTURE solve_schema: poke=0x4010024C:{0xBCA3D70A|0xC0A00000|0x3C23D70A} poke=0x40100254:0x00031005 poke=0x40100258:{0x3CA3D70A|0x40A00000|0xBC23D70A}
// PON_FIXTURE solve_schema: poke=0x4010025C:{0xBCA3D70A|0xC0A00000|0x3C23D70A} poke=0x40100264:0x00030402 poke=0x40100268:0x0002100E poke=0x4010026C:0x0020EE80 poke=0x40100270:0x12345678
// PON_FIXTURE solve_schema: poke=0x40100274:0x9ABCDEF0 poke=0x40100278:0x00020410 poke=0x4010027C:0x00051407 poke=0x40100280:0x40600080
// PON_FIXTURE solve_schema: poke=0x40100284:{0xBCA3D70A|0x3C23D70A|0x00000000|0x3D0F5C29|0xBBA3D70A|0x3C75C28F|0x3CCCCCCD} poke=0x40100288:{0x3BA3D70A|0x3D4CCCCD|0x42C80000|0x3E19999A}
// PON_FIXTURE solve_schema: poke=0x4010028C:0x10 poke=0x40100290:0x0003040D poke=0x40100294:0x00061808 poke=0x40100298:0x406000C0
// PON_FIXTURE solve_schema: poke=0x4010029C:{0xBCA3D70A|0x3C23D70A|0x00000000|0x3D0F5C29|0xBBA3D70A|0x3C75C28F|0x3CCCCCCD} poke=0x401002A0:{0x3BA3D70A|0x3D4CCCCD|0x42C80000|0x3E19999A}
// PON_FIXTURE solve_schema: poke=0x401002A4:0x10 poke=0x401002A8:{0x3F800000|0x3F000000|0x40000000} poke=0x401002AC:0x00011801 poke=0x401002B0:0x40400080 poke=0x401002B4:0x40500300
// PON_FIXTURE solve_schema: poke=0x401002B8:0x40200280 poke=0x401002BC:0x40200180 poke=0x401002C0:0x8 poke=0x401002C4:0x00050803
// PON_FIXTURE solve_schema: poke=0x401002C8:{0xBCA3D70A|0x3C23D70A|0x00000000|0x3D0F5C29|0xBBA3D70A|0x3C75C28F|0x3CCCCCCD|0x00000000} poke=0x401002CC:0x00000400
// PON_FIXTURE solve_jacobians: poke=0x40400000:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400004:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400008:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040000C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400010:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400014:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400018:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040001C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400020:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400024:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400028:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040002C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400030:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400034:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400038:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040003C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400040:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400044:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400048:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040004C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400050:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400054:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400058:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040005C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400060:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400064:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400068:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040006C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400070:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400074:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400078:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040007C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400080:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400084:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400088:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040008C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400090:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400094:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400098:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040009C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404000A0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404000A4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404000A8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404000AC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404000B0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404000B4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404000B8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404000BC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404000C0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404000C4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404000C8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404000CC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404000D0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404000D4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404000D8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404000DC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404000E0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404000E4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404000E8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404000EC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404000F0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404000F4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404000F8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404000FC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400100:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400104:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400108:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040010C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400110:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400114:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400118:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040011C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400120:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400124:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400128:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040012C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400130:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400134:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400138:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040013C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400140:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400144:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400148:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040014C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400150:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400154:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400158:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040015C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400160:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400164:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400168:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040016C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400170:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400174:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400178:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040017C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400180:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400184:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400188:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040018C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400190:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400194:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400198:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040019C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404001A0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404001A4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404001A8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404001AC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404001B0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404001B4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404001B8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404001BC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404001C0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404001C4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404001C8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404001CC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404001D0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404001D4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404001D8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404001DC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404001E0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404001E4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404001E8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404001EC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404001F0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404001F4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404001F8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404001FC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400200:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400204:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400208:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040020C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400210:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400214:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400218:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040021C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400220:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400224:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400228:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040022C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400230:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400234:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400238:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040023C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400240:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400244:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400248:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040024C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400250:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400254:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400258:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040025C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400260:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400264:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400268:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040026C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400270:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400274:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400278:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040027C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400280:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400284:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400288:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040028C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400290:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400294:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400298:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040029C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404002A0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404002A4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404002A8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404002AC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404002B0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404002B4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404002B8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404002BC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404002C0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404002C4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404002C8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404002CC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404002D0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404002D4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404002D8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404002DC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404002E0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404002E4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404002E8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404002EC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404002F0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404002F4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404002F8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404002FC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400300:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400304:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400308:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040030C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400310:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400314:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400318:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040031C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400320:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400324:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400328:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040032C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400330:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400334:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400338:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040033C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400340:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400344:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400348:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040034C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400350:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400354:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400358:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040035C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400360:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400364:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400368:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040036C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400370:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400374:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400378:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040037C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400380:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400384:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400388:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040038C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x40400390:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400394:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x40400398:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x4040039C:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404003A0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404003A4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404003A8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404003AC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404003B0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404003B4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404003B8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404003BC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404003C0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404003C4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404003C8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404003CC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404003D0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404003D4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404003D8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404003DC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404003E0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404003E4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404003E8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404003EC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_jacobians: poke=0x404003F0:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404003F4:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404003F8:{0x3F19999A|0xBF4CCCCD|0x3DCCCCCD|0xBE99999A|0x3F3504F4|0x3E800000|0x00000000|0xBEE66666}
// PON_FIXTURE solve_jacobians: poke=0x404003FC:{0x3D4CCCCD|0x3E000000|0xBD23D70A|0x3E4CCCCD|0x3C23D70A|0xBE2E147B|0x3CF5C28F|0x3DB851EC|0x00000000|0x3D8F5C29}
// PON_FIXTURE solve_bodies: poke=0x40200100:0x2 poke=0x40200110:0 poke=0x40200120:0 poke=0x40200130:0 poke=0x40200114:0 poke=0x40200124:0 poke=0x40200134:0 poke=0x40200118:0
// PON_FIXTURE solve_bodies: poke=0x40200128:0 poke=0x40200138:0 poke=0x4020011C:0 poke=0x4020012C:0 poke=0x4020013C:0 poke=0x40200180:0x2
// PON_FIXTURE solve_bodies: poke=0x40200190:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000}
// PON_FIXTURE solve_bodies: poke=0x402001A0:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000} poke=0x402001B0:{0x3F000000|0x3F800000|0x3E4CCCCD|0x3F400000}
// PON_FIXTURE solve_bodies: poke=0x40200194:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000}
// PON_FIXTURE solve_bodies: poke=0x402001A4:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000} poke=0x402001B4:{0x3F000000|0x3F800000|0x3E4CCCCD|0x3F400000}
// PON_FIXTURE solve_bodies: poke=0x40200198:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000}
// PON_FIXTURE solve_bodies: poke=0x402001A8:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000} poke=0x402001B8:{0x3F000000|0x3F800000|0x3E4CCCCD|0x3F400000}
// PON_FIXTURE solve_bodies: poke=0x4020019C:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000}
// PON_FIXTURE solve_bodies: poke=0x402001AC:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000} poke=0x402001BC:{0x3DCCCCCD|0x3F800000|0x3F000000|0x3C4CCCCD}
// PON_FIXTURE solve_bodies: poke=0x40200200:0x2 poke=0x40200210:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000}
// PON_FIXTURE solve_bodies: poke=0x40200220:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000} poke=0x40200230:{0x3F000000|0x3F800000|0x3E4CCCCD|0x3F400000}
// PON_FIXTURE solve_bodies: poke=0x40200214:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000}
// PON_FIXTURE solve_bodies: poke=0x40200224:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000} poke=0x40200234:{0x3F000000|0x3F800000|0x3E4CCCCD|0x3F400000}
// PON_FIXTURE solve_bodies: poke=0x40200218:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000}
// PON_FIXTURE solve_bodies: poke=0x40200228:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000} poke=0x40200238:{0x3F000000|0x3F800000|0x3E4CCCCD|0x3F400000}
// PON_FIXTURE solve_bodies: poke=0x4020021C:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000}
// PON_FIXTURE solve_bodies: poke=0x4020022C:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000} poke=0x4020023C:{0x3DCCCCCD|0x3F800000|0x3F000000|0x3C4CCCCD}
// PON_FIXTURE solve_bodies: poke=0x40200280:0x2 poke=0x40200290:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000}
// PON_FIXTURE solve_bodies: poke=0x402002A0:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000} poke=0x402002B0:{0x3F000000|0x3F800000|0x3E4CCCCD|0x3F400000}
// PON_FIXTURE solve_bodies: poke=0x40200294:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000}
// PON_FIXTURE solve_bodies: poke=0x402002A4:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000} poke=0x402002B4:{0x3F000000|0x3F800000|0x3E4CCCCD|0x3F400000}
// PON_FIXTURE solve_bodies: poke=0x40200298:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000}
// PON_FIXTURE solve_bodies: poke=0x402002A8:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000} poke=0x402002B8:{0x3F000000|0x3F800000|0x3E4CCCCD|0x3F400000}
// PON_FIXTURE solve_bodies: poke=0x4020029C:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000}
// PON_FIXTURE solve_bodies: poke=0x402002AC:{0xC0466666|0x3ECCCCCD|0x3FF33333|0xBF19999A|0x00000000|0x40B00000|0xBE800000} poke=0x402002BC:{0x3DCCCCCD|0x3F800000|0x3F000000|0x3C4CCCCD}
// PON_FIXTURE solve_bodies: poke=0x40200300:0x3
// PON_FIXTURE solve_impulses: poke=0x40300100:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x40300104:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_impulses: poke=0x40300108:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x4030010C:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_impulses: poke=0x40300110:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x40300114:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_impulses: poke=0x40300118:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x4030011C:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_impulses: poke=0x40300120:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x40300124:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_impulses: poke=0x40300128:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x4030012C:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_impulses: poke=0x40300130:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x40300134:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_impulses: poke=0x40300138:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x4030013C:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_impulses: poke=0x40300140:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x40300144:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_impulses: poke=0x40300148:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x4030014C:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_impulses: poke=0x40300150:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x40300154:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_impulses: poke=0x40300158:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x4030015C:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_impulses: poke=0x40300160:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x40300164:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_impulses: poke=0x40300168:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x4030016C:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_impulses: poke=0x40300170:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x40300174:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_impulses: poke=0x40300178:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x4030017C:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_impulses: poke=0x40300180:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x40300184:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_impulses: poke=0x40300188:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x4030018C:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_impulses: poke=0x40300190:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x40300194:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_impulses: poke=0x40300198:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x4030019C:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_impulses: poke=0x403001A0:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x403001A4:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_impulses: poke=0x403001A8:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x403001AC:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_impulses: poke=0x403001B0:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x403001B4:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_impulses: poke=0x403001B8:{0x00000000|0x00000000|0x3F000000|0xBE800000} poke=0x403001BC:{0x00000000|0x00000000|0x3F000000|0xBE800000}
// PON_FIXTURE solve_info: poke=0x40000104:{0x3F19999A|0x3F800000|0x3E99999A} poke=0x40000108:{0x3F800000|0x3F4CCCCD|0x3F99999A} poke=0x4000010C:{0x3F000000|0x3F800000}
// PON_FIXTURE solve_info: poke=0x40000110:{0x42700000|0x3F000000|0x41F00000} poke=0x4000011C:{-1|0|1|2|2|3|3|3}
//
// Test: four constraints over four bodies (the fixed body's accumulator first,
// then three moving ones), every record type, rows sharing one Jacobian block
// (0x40400000), several iterations (also 0 and -1), friction limits that clamp
// or not, a NaN coupling in the last constraint; the keycode flag poked (the
// stubbed check sets it or not); the accessors run for real.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=int seeds=96 use=solve_schema,solve_jacobians,solve_bodies,solve_impulses,solve_info
// PON_TEST: execute=0x0020CC20,0x0020CC30 poke=0x00396A20:{1|1|1|1|1|1|1|0} out=0x0020CED0:*0x00396A20:{0|1}
PON_FUNC(0x0020D040) int hkSolveConstraints_0020D040(hkSolverInfo_0020D040* info, u8* schemaStart,
                                                      hkSolveAcc* accumulators, f32* impulses) {
    if (!g_hkKeycodeValid_00396A20) {
        hkKeycode_check_0020CED0();
        if (!g_hkKeycodeValid_00396A20) return 0;
    }
    for (int iteration = 0; iteration < info->m_numIterations; iteration++) {
        f32 savedRhsFactor = info->m_rhsFactor;
        f32 savedVelocityFactor = info->m_velocityFactor;
        u8* s = schemaStart;
        f32* imp = impulses;
        u8* jac;
        hkSolveAcc* a;
        hkSolveAcc* b;
    header:
        {
            hkSolverSchemaHeader_0020D040* h = (hkSolverSchemaHeader_0020D040*)s;
            a = h->m_accA;
            b = h->m_accB;
            jac = h->m_jacobians;
            s += 0x18;
        }
        for (;;) {
            hkSolverSchemaRecord_0020D040* r = (hkSolverSchemaRecord_0020D040*)s;
            switch ((s8)r->m_type) {
            case 0:
                goto endOfPass;
            case 1:
                goto header;
            case 2:
                do {
                    hkSolveRow* j = (hkSolveRow*)jac;
                    f32 v = hkSolve_velocity(a, b, j);
                    x87 rhs = (x87)j->m_linear[3] * info->m_rhsFactor - (x87)v * info->m_velocityFactor;
                    if (rhs > 0) {
                        x87 x = rhs * j->m_angularA[3];
                        hkSolve_apply(a, b, j, (f32)x);
                        *imp = (f32)(x + *imp);
                    }
                    s += 4;
                    jac += 0x30;
                    imp += 1;
                } while (*s == 2);
                break;
            case 3:
                do {
                    hkSolveRow* j = (hkSolveRow*)jac;
                    f32 coupling = ((hkSolverSchemaRecord_0020D040*)s)->m_04;
                    f32 v0 = hkSolve_velocity(a, b, &j[0]);
                    f32 v1 = hkSolve_velocity(a, b, &j[1]);
                    f32 rhs0 = (f32)((x87)j[0].m_linear[3] * info->m_rhsFactor - (x87)v0 * info->m_velocityFactor);
                    x87 rhs1 = (x87)j[1].m_linear[3] * info->m_rhsFactor - (x87)v1 * info->m_velocityFactor;
                    f32 x0 = (f32)((x87)j[0].m_angularB[3] * rhs0 + rhs1 * coupling);
                    f32 x1 = (f32)((x87)rhs0 * coupling + (x87)j[1].m_angularB[3] * rhs1);
                    if (x0 > 0 && x1 > 0) {
                        hkSolve_apply(a, b, &j[0], x0);
                        imp[0] = (f32)((x87)x0 + imp[0]);
                        hkSolve_apply(a, b, &j[1], x1);
                        imp[1] = (f32)((x87)x1 + imp[1]);
                    } else {
                        if (!(x0 > 0)) {
                            // Row 1 alone (taken for NaN too).
                            x87 y1 = rhs1 * j[1].m_angularA[3];
                            if (!(y1 <= 0)) {
                                hkSolve_apply(a, b, &j[1], (f32)y1);
                                imp[1] = (f32)(y1 + imp[1]);
                                goto next3;
                            }
                        }
                        x87 y0 = (x87)rhs0 * j[0].m_angularA[3];
                        if (y0 > 0) {
                            hkSolve_apply(a, b, &j[0], (f32)y0);
                            imp[0] = (f32)(y0 + imp[0]);
                        }
                    }
                next3:
                    s += 8;
                    jac += 0x60;
                    imp += 2;
                } while (*s == 3);
                break;
            case 4:
                do {
                    hkSolverSchemaRecord_0020D040* rec = (hkSolverSchemaRecord_0020D040*)s;
                    hkSolveAngRow* j = (hkSolveAngRow*)jac;
                    f32 v = hkSolve_angularVelocity(a, b, &j->m_angularA);
                    x87 x = (((x87)j->m_angularB[3] - v) * j->m_angularA[3]) * info->m_rhsFactor;
                    if (x > rec->m_04) {
                        x = x * ((x87)rec->m_04 / x);
                    } else if (x < rec->m_08) {
                        x = x * ((x87)rec->m_08 / x);
                    }
                    hkSolve_applyAngular(a, b, &j->m_angularA, (f32)x);
                    *imp = (f32)(x + *imp);
                    s += 0x10;
                    jac += 0x20;
                    imp += 1;
                } while (*s == 4);
                break;
            case 5:
                do {
                    hkSolverSchemaRecord_0020D040* rec = (hkSolverSchemaRecord_0020D040*)s;
                    hkSolveRow* j = (hkSolveRow*)jac;
                    f32 v = hkSolve_velocity(a, b, j);
                    x87 x = (((x87)j->m_linear[3] - v) * j->m_angularA[3]) * info->m_rhsFactor;
                    if (x > rec->m_04) {
                        x = x * ((x87)rec->m_04 / x);
                    } else if (x < rec->m_08) {
                        x = x * ((x87)rec->m_08 / x);
                    }
                    hkSolve_apply(a, b, j, (f32)x);
                    *imp = (f32)(x + *imp);
                    jac = (u8*)j->next(1);
                    s += 0x10;
                    imp += 1;
                } while (*s == 5);
                break;
            case 6:
                do {
                    hkSolveRow* j = (hkSolveRow*)jac;
                    f32 limit = ((hkSolverSchemaRecord_0020D040*)s)->m_04;
                    f32 v = hkSolve_velocity(a, b, j);
                    x87 x = ((x87)j->m_linear[3] * info->m_frictionRhsFactor - (x87)v * info->m_velocityFactor) *
                            j->m_angularA[3];
                    x87 ax = __builtin_fabsl(x);
                    if (ax > limit) {
                        x87 k = (x87)limit / ax;
                        x = x * k;
                        j->m_linear[3] = (f32)(k * j->m_linear[3]);
                    }
                    hkSolve_apply(a, b, j, (f32)x);
                    *imp = (f32)(x + *imp);
                    s += 8;
                    jac += 0x30;
                    imp += 1;
                } while (*s == 6);
                break;
            case 7: {
                hkSolverSchemaRecord_0020D040* rec = r;
                hkSolveRow* j = (hkSolveRow*)jac;
                f32 v0 = hkSolve_velocity(a, b, &j[0]);
                f32 v1 = hkSolve_velocity(a, b, &j[1]);
                f32 rhs0 = (f32)((x87)j[0].m_linear[3] * info->m_frictionRhsFactor - (x87)v0 * info->m_velocityFactor);
                f32 rhs1 = (f32)((x87)j[1].m_linear[3] * info->m_frictionRhsFactor - (x87)v1 * info->m_velocityFactor);
                f32 limit2 = (f32)((x87)rec->m_0C * rec->m_0C);
                x87 x0 = (x87)j[0].m_angularB[3] * rhs0 + (x87)rhs1 * rec->m_08;
                x87 x1 = (x87)j[1].m_angularB[3] * rhs1 + (x87)rhs0 * rec->m_08;
                x87 sum = x0 * x0 + x1 * x1;
                if (sum > limit2) {
                    x87 k = hkFsqrt((x87)limit2 / sum);
                    x0 = x0 * k;
                    x1 = x1 * k;
                    j[0].m_linear[3] = (f32)(k * j[0].m_linear[3]);
                    j[1].m_linear[3] = (f32)(k * j[1].m_linear[3]);
                }
                hkSolve_apply(a, b, &j[0], (f32)x0);
                imp[0] = (f32)(x0 + imp[0]);
                hkSolve_apply(a, b, &j[1], (f32)x1);
                imp[1] = (f32)(x1 + imp[1]);
                s += 0x14;
                jac += 0x60;
                imp += 2;
                break;
            }
            case 8: {
                hkSolverSchemaRecord_0020D040* rec = r;
                hkSolveRow* j = (hkSolveRow*)jac;
                hkSolveAngRow* ja = (hkSolveAngRow*)(jac + 0x60);
                f32 v0 = hkSolve_velocity(a, b, &j[0]);
                f32 v1 = hkSolve_velocity(a, b, &j[1]);
                f32 v2 = hkSolve_angularVelocity(a, b, &ja->m_angularA);
                f32 x2f = (f32)(((x87)ja->m_angularB[3] * info->m_frictionRhsFactor - (x87)v2 * info->m_velocityFactor) *
                                ja->m_angularA[3]);
                f32 rhs0 = (f32)((x87)j[0].m_linear[3] * info->m_frictionRhsFactor - (x87)v0 * info->m_velocityFactor);
                f32 rhs1 = (f32)((x87)j[1].m_linear[3] * info->m_frictionRhsFactor - (x87)v1 * info->m_velocityFactor);
                x87 x0 = (x87)rhs0 * j[0].m_angularB[3] + (x87)rhs1 * rec->m_08;
                x87 x1 = (x87)rhs1 * j[1].m_angularB[3] + (x87)rhs0 * rec->m_08;
                x87 x2 = x2f;
                x87 sum = (x2 * x2 + x1 * x1) + x0 * x0;
                if (sum > (x87)rec->m_0C * rec->m_0C) {
                    x87 k = (x87)rec->m_0C / hkFsqrt(sum);
                    x0 = x0 * k;
                    x1 = x1 * k;
                    x2 = x2 * k;
                    j[0].m_linear[3] = (f32)(k * j[0].m_linear[3]);
                    j[1].m_linear[3] = (f32)(k * j[1].m_linear[3]);
                    ja->m_angularB[3] = (f32)(k * ja->m_angularB[3]);
                }
                f32 y2 = (f32)(x2 * rec->m_14);
                hkSolve_apply(a, b, &j[0], (f32)x0);
                imp[0] = (f32)(x0 + imp[0]);
                hkSolve_apply(a, b, &j[1], (f32)x1);
                imp[1] = (f32)(x1 + imp[1]);
                hkSolve_applyAngular(a, b, &ja->m_angularA, y2);
                imp[2] = (f32)((x87)y2 + imp[2]);
                s += 0x18;
                jac += 0x80;
                imp += 3;
                break;
            }
            case 9:
                do {
                    hkSolveAngRow* j = (hkSolveAngRow*)jac;
                    f32 limit = ((hkSolverSchemaRecord_0020D040*)s)->m_04;
                    f32 v = hkSolve_angularVelocity(a, b, &j->m_angularA);
                    x87 x = ((x87)j->m_angularB[3] * info->m_frictionRhsFactor - (x87)v * info->m_velocityFactor) *
                            j->m_angularA[3];
                    x87 ax = __builtin_fabsl(x);
                    if (ax > limit) {
                        x87 k = (x87)limit / ax;
                        x = x * k;
                        j->m_angularB[3] = (f32)(k * j->m_angularB[3]);
                    }
                    hkSolve_applyAngular(a, b, &j->m_angularA, (f32)x);
                    *imp = (f32)(x + *imp);
                    s += 8;
                    jac += 0x20;
                    imp += 1;
                } while (*s == 9);
                break;
            case 10:
                do {
                    hkSolverSchemaRecord_0020D040* rec = (hkSolverSchemaRecord_0020D040*)s;
                    hkSolveAngRow* j = (hkSolveAngRow*)jac;
                    f32 v = hkSolve_angularVelocity(a, b, &j->m_angularA);
                    x87 dv = (x87)v * info->m_velocityFactor;
                    x87 lo = ((x87)j->m_angularB[3] - rec->m_04) * rec->m_0C - dv;
                    f32 lof = (f32)lo;
                    x87 x;
                    if (lo > 0) {
                        x = (x87)lof * j->m_angularA[3];
                    } else {
                        x87 hi = ((x87)j->m_angularB[3] - rec->m_08) * rec->m_0C - dv;
                        if (!(hi < 0)) goto next10;
                        x = hi * j->m_angularA[3];
                    }
                    hkSolve_applyAngular(a, b, &j->m_angularA, (f32)x);
                    *imp = (f32)(x + *imp);
                next10:
                    s += 0x10;
                    jac += 0x20;
                    imp += 1;
                } while (*s == 10);
                break;
            case 11:
                do {
                    hkSolverSchemaRecord_0020D040* rec = (hkSolverSchemaRecord_0020D040*)s;
                    hkSolveRow* j = (hkSolveRow*)jac;
                    f32 v = hkSolve_velocity(a, b, j);
                    x87 dv = (x87)v * info->m_velocityFactor;
                    x87 lo = ((x87)j->m_linear[3] - rec->m_04) * info->m_rhsFactor - dv;
                    if (lo > 0) {
                        x87 x = lo * j->m_angularA[3];
                        hkSolve_apply(a, b, j, (f32)x);
                        *imp = (f32)(x + *imp);
                    }
                    x87 hi = ((x87)j->m_linear[3] - rec->m_08) * info->m_rhsFactor - dv;
                    if (hi < 0) {
                        x87 x = hi * j->m_angularA[3];
                        hkSolve_apply(a, b, j, (f32)x);
                        *imp = (f32)(x + *imp);
                    }
                    s += 0xC;
                    jac += 0x30;
                    imp += 1;
                } while (*s == 11);
                break;
            case 12:
                do {
                    hkSolveAngRow* j = (hkSolveAngRow*)jac;
                    f32 v = hkSolve_angularVelocity(a, b, &j->m_angularA);
                    x87 x = ((x87)j->m_angularB[3] * info->m_rhsFactor - (x87)v * info->m_velocityFactor) *
                            j->m_angularA[3];
                    s += 4;
                    jac += 0x20;
                    imp += 1;
                    hkSolve_applyAngular(a, b, &j->m_angularA, (f32)x);
                    imp[-1] = (f32)(x + imp[-1]);
                } while (*s == 12);
                break;
            case 13:
                do {
                    hkSolveRow* j = (hkSolveRow*)jac;
                    f32 v = hkSolve_velocity(a, b, j);
                    x87 x = ((x87)j->m_linear[3] * info->m_rhsFactor - (x87)v * info->m_velocityFactor) *
                            j->m_angularA[3];
                    s += 4;
                    jac += 0x30;
                    imp += 1;
                    hkSolve_apply(a, b, j, (f32)x);
                    imp[-1] = (f32)(x + imp[-1]);
                } while (*s == 13);
                break;
            case 14:
                r->m_callback(jac, s + 8);
                s += r->m_size;
                break;
            case 15:
                savedVelocityFactor = info->m_velocityFactor;
                savedRhsFactor = info->m_rhsFactor;
                info->m_velocityFactor = r->m_08;
                info->m_rhsFactor = r->m_04;
                s += 0xC;
                break;
            case 16:
                info->m_rhsFactor = savedRhsFactor;
                info->m_velocityFactor = savedVelocityFactor;
                s += 4;
                break;
            default:
                hkSolve_hang();
            }
        }
    endOfPass:
        // The bodies' velocities summed over the iterations.
        {
            hkSolveAcc* acc = accumulators;
            u8 type = acc->m_type;
            if (iteration == 0) {
                while (type == 2) {
                    acc->m_sumAngularVel = acc->m_angularVel;
                    acc->m_sumLinearVel = acc->m_linearVel;
                    acc++;
                    type = acc->m_type;
                }
            } else {
                while (type == 2) {
                    acc->m_sumAngularVel = acc->m_sumAngularVel + acc->m_angularVel;
                    acc->m_sumLinearVel = acc->m_sumLinearVel + acc->m_linearVel;
                    acc++;
                    type = acc->m_type;
                }
            }
            if (type != 3) hkSolve_hang();
        }
        // Every row's right-hand side loses the velocity along it.
        s = schemaStart;
    header2:
        {
            hkSolverSchemaHeader_0020D040* h = (hkSolverSchemaHeader_0020D040*)s;
            a = h->m_accA;
            b = h->m_accB;
            jac = h->m_jacobians;
            s += 0x18;
        }
        for (;;) {
            switch ((s8)s[2]) {
            case 0:
                goto endOfIteration;
            case 1:
                goto header2;
            case 2:
                s += s[1];
                break;
            case 3:
                do {
                    hkSolveRow* j = (hkSolveRow*)jac;
                    f32 v = hkSolve_velocity(a, b, j);
                    j->m_linear[3] = (f32)((x87)j->m_linear[3] - v);
                    jac += 0x30;
                    s += s[1];
                } while (s[2] == 3);
                break;
            case 4:
                do {
                    hkSolveAngRow* j = (hkSolveAngRow*)jac;
                    f32 v = hkSolve_angularVelocity(a, b, &j->m_angularA);
                    j->m_angularB[3] = (f32)((x87)j->m_angularB[3] - v);
                    jac += 0x20;
                    s += s[1];
                } while (s[2] == 4);
                break;
            case 5: {
                hkSolveRow* j = (hkSolveRow*)jac;
                f32 v1 = hkSolve_velocity(a, b, &j[1]);
                f32 v0 = hkSolve_velocity(a, b, &j[0]);
                j[0].m_linear[3] = (f32)((x87)j[0].m_linear[3] - v0);
                j[1].m_linear[3] = (f32)((x87)j[1].m_linear[3] - v1);
                jac += 0x60;
                s += s[1];
                break;
            }
            case 6: {
                hkSolveRow* j = (hkSolveRow*)jac;
                hkSolveAngRow* ja = (hkSolveAngRow*)(jac + 0x60);
                f32 v1 = hkSolve_velocity(a, b, &j[1]);
                f32 v0 = hkSolve_velocity(a, b, &j[0]);
                j[0].m_linear[3] = (f32)((x87)j[0].m_linear[3] - v0);
                j[1].m_linear[3] = (f32)((x87)j[1].m_linear[3] - v1);
                f32 v2 = hkSolve_angularVelocity(a, b, &ja->m_angularA);
                ja->m_angularB[3] = (f32)((x87)ja->m_angularB[3] - v2);
                jac += 0x80;
                s += s[1];
                break;
            }
            default:
                hkSolve_hang();
            }
        }
    endOfIteration:;
    }

    // The results: per row the accumulated impulse and the remaining right-hand
    // side times info->m_resultFactor.
    {
        u8* s = schemaStart;
        f32* imp = impulses;
        u8* jac;
        u8* out;
        s32 stride;
    header3:
        {
            hkSolverSchemaHeader_0020D040* h = (hkSolverSchemaHeader_0020D040*)s;
            stride = h->m_resultStride;
            jac = h->m_jacobians;
            out = h->m_results;
            s += 0x18;
        }
        for (;;) {
            hkSolverSchemaRecord_0020D040* r = (hkSolverSchemaRecord_0020D040*)s;
            s32 type = (s8)r->m_type;
            switch (type) {
            case 0:
                return 1;
            case 1:
                goto header3;
            case 2:
            case 5:
            case 6:
            case 11:
            case 13:
                do {
                    hkSolveRow* j = (hkSolveRow*)jac;
                    ((u32*)out)[0] = *(u32*)imp;
                    ((f32*)out)[1] = (f32)((x87)j->m_linear[3] * info->m_resultFactor);
                    out += stride;
                    jac = (u8*)j->next(1);
                    s += s[1];
                    imp += 1;
                } while ((s8)*s == type);
                break;
            case 3: {
                hkSolveRow* j = (hkSolveRow*)jac;
                ((u32*)out)[0] = *(u32*)&imp[0];
                ((f32*)out)[1] = (f32)((x87)j[0].m_linear[3] * info->m_resultFactor);
                out += stride;
                ((u32*)out)[0] = *(u32*)&imp[1];
                ((f32*)out)[1] = (f32)((x87)j[1].m_linear[3] * info->m_resultFactor);
                out += stride;
                jac = (u8*)j->next(2);
                imp += 2;
                s += 8;
                break;
            }
            case 4:
            case 9:
            case 10:
            case 12:
                do {
                    hkSolveAngRow* j = (hkSolveAngRow*)jac;
                    ((u32*)out)[0] = *(u32*)imp;
                    ((f32*)out)[1] = (f32)((x87)j->m_angularB[3] * info->m_resultFactor);
                    out += stride;
                    jac = (u8*)j->next(1);
                    s += s[1];
                    imp += 1;
                } while ((s8)*s == type);
                break;
            case 7: {
                // Friction rows write to their own results (record +4, stride +0x10).
                hkSolveRow* j = (hkSolveRow*)jac;
                u8* res = r->m_results04;
                ((u32*)res)[0] = *(u32*)&imp[0];
                ((f32*)res)[1] = (f32)((x87)j[0].m_linear[3] * info->m_resultFactor);
                res += r->m_resultStride10;
                ((u32*)res)[0] = *(u32*)&imp[1];
                ((f32*)res)[1] = (f32)((x87)j[1].m_linear[3] * info->m_resultFactor);
                jac = (u8*)j->next(2);
                imp += 2;
                s += 0x14;
                break;
            }
            case 8: {
                hkSolveRow* j = (hkSolveRow*)jac;
                hkSolveAngRow* ja = (hkSolveAngRow*)(jac + 0x60);
                u8* res = r->m_results04;
                ((u32*)res)[0] = *(u32*)&imp[0];
                ((f32*)res)[1] = (f32)((x87)j[0].m_linear[3] * info->m_resultFactor);
                res += r->m_resultStride10;
                ((u32*)res)[0] = *(u32*)&imp[1];
                ((f32*)res)[1] = (f32)((x87)j[1].m_linear[3] * info->m_resultFactor);
                res += r->m_resultStride10;
                ((u32*)res)[0] = *(u32*)&imp[2];
                ((f32*)res)[1] = (f32)((x87)ja->m_angularB[3] * info->m_resultFactor);
                // The original clears the header's result pointer here (contact
                // constraints end with this record, a header follows).
                out = 0;
                jac = (u8*)ja->next(1);
                imp += 3;
                s += 0x18;
                break;
            }
            case 14:
            case 15:
            case 16:
                s += r->m_size;
                break;
            default:
                hkSolve_hang();
            }
        }
    }
}
