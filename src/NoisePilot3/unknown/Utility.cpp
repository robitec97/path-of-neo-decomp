// Utility.cpp - NoisePilot3 helpers (0x000F0697-0x000F0817, between CTicker's
// file and the disk manager back end). See Utility.h.
#include "NoisePilot3/unknown/Utility.h"

#include <pon/crt.h>

#include "NoisePilot3/unknown/Ticker.h"

#define MT_N 624
#define MT_M 397
#define MT_UPPER 0x80000000u
#define MT_LOWER 0x7FFFFFFFu

// Generator state: the next index (MT_N + 1 = never seeded), the twist
// constants (a function-level static in the original: .data between this
// file's type descriptors) and the state words (.bss).
PON_DATA(0x002D5958) s32 g_mtIndex_002D5958 = MT_N + 1;
PON_DATA(0x002D595C) u32 g_mtMag01_002D595C[2] = {0x0u, 0x9908B0DFu};
PON_DATA(0x0030ACF8) u32 g_mtState_0030ACF8[MT_N];

// PON_TEST: args={0|1|0x12345678|0xFFFFFFFF} ret=void seeds=16
PON_FUNC(0x000F0697) void NP3_SeedRandom(u32 seed) {
    g_mtState_0030ACF8[0] = seed;
    s32 i;
    for (i = 1; i < MT_N; i++) {
        u32 prev = g_mtState_0030ACF8[i - 1];
        g_mtState_0030ACF8[i] = 1812433253u * (prev ^ (prev >> 30)) + i;
    }
    g_mtIndex_002D5958 = i;
}

// The state words get values from a real seeding (execute) or pokes; the
// index picks a fresh generator (seeded from the stubbed clock), a full
// twist, or a plain draw.
// PON_TEST: ret=int seeds=64 execute=0x000F0697 poke=0x002D5958:{625|624|0|1|623|625}
// PON_TEST: poke=0x0030ACF8:{0|0x80000001|0x12345678} poke=0x0030ACFC:{0x7FFFFFFF|0x9908B0DF}
// PON_TEST: poke=0x0030AD00:{1|0xDEADBEEF} poke=0x0030B32C:{0|0xCAFEF00D} poke=0x0030B6B4:{0|0xFFFFFFFF}
PON_FUNC(0x000F06D0) u32 NP3_Random() {
    u32* mt = g_mtState_0030ACF8;
    u32 y;
    if (g_mtIndex_002D5958 >= MT_N) {
        if (g_mtIndex_002D5958 == MT_N + 1)
            NP3_SeedRandom(g_np3Ticker_0030ACE4.getTime());
        s32 kk;
        for (kk = 0; kk < MT_N - MT_M; kk++) {
            y = (mt[kk] & MT_UPPER) | (mt[kk + 1] & MT_LOWER);
            mt[kk] = mt[kk + MT_M] ^ (y >> 1) ^ g_mtMag01_002D595C[y & 1];
        }
        for (; kk < MT_N - 1; kk++) {
            y = (mt[kk] & MT_UPPER) | (mt[kk + 1] & MT_LOWER);
            mt[kk] = mt[kk + (MT_M - MT_N)] ^ (y >> 1) ^ g_mtMag01_002D595C[y & 1];
        }
        y = (mt[MT_N - 1] & MT_UPPER) | (mt[0] & MT_LOWER);
        mt[MT_N - 1] = mt[MT_M - 1] ^ (y >> 1) ^ g_mtMag01_002D595C[y & 1];
        g_mtIndex_002D5958 = 0;
    }
    y = mt[g_mtIndex_002D5958++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680u;
    y ^= (y << 15) & 0xEFC60000u;
    y ^= y >> 18;
    return y;
}

// A random number in lo..hi (unsigned; hi - lo + 1 == 0 divides by zero).
// PON_TEST: args={0|1|10|0x80000000},{0|5|10|0xFFFFFFFE} ret=int poke=0x002D5958:{3|100} execute=0x000F06D0
// PON_TEST: poke=0x0030AD04:{7|0x89ABCDEF} poke=0x0030AE88:{0x55555555|1}
PON_FUNC(0x000F07DB) u32 NP3_RandomRange(u32 lo, u32 hi) {
    return NP3_Random() % (hi - lo + 1) + lo;
}

// PON_TEST: args=ptr,ptr,{0|1|4|7|64} ret=ptr
PON_FUNC(0x000F07F4) void* NP3_MemCopy(void* dst, const void* src, u32 size) {
    memcpy(dst, src, size);
    return dst;
}

// The product stays on the x87 stack (exact: two 24-bit significands). The
// factor is 180 / pi computed in float (57.2957763671875, 0x0027F1E8).
// PON_TEST: args=float ret=double seeds=64
PON_FUNC(0x000F080D) x87 NP3_RadToDeg(f32 radians) {
    static const f32 kRadToDeg = 180.0f / 3.14159265f;
    return (x87)radians * (x87)kRadToDeg;
}
