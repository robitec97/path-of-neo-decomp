// Utility.h - NoisePilot3 helper functions between CTicker's file and the disk
// manager (0x000F0697-0x000F0817): a Mersenne Twister (MT19937) random-number
// generator, a random range, a memcpy wrapper and a radians-to-degrees scale.
//
// No strings or classes: the file name and every name here are descriptive
// (hypotheses). The generator is the reference MT19937 (init_genrand /
// genrand_int32 constants 1812433253, 0x9908B0DF, tempering masks
// 0x9D2C5680/0xEFC60000), except that it seeds itself from NoisePilot3's clock
// (g_np3Ticker_0030ACE4) instead of 5489 when used before being seeded. Callers
// are audio code (random range) and CCourier/CDiskManBack (memcpy wrapper).
#pragma once
#include <pon/pon.h>

void NP3_SeedRandom(u32 seed);                                // 0x000F0697
u32 NP3_Random();                                             // 0x000F06D0
u32 NP3_RandomRange(u32 lo, u32 hi);                          // 0x000F07DB: lo..hi inclusive
void* NP3_MemCopy(void* dst, const void* src, u32 size);      // 0x000F07F4
x87 NP3_RadToDeg(f32 radians);                                // 0x000F080D: unrounded ST0
