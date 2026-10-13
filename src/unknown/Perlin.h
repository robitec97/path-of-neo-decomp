// Perlin.h - noise generator of Perlin.cpp (0x00112721-0x0011283C): a
// permutation table and three gradient tables. Class name from the label the
// particle system gives the 0xD00-byte allocation ("Perlin", 0x00137D7E in
// SoGlo\particleMain.cpp's init, which calls Init(100)); a second user
// (0x0015C59C) initializes one at +0xC of its object with Init(0x1F9).
#pragma once
#include <pon/pon.h>

class Perlin {
public:
    u8 m_perm[0x100];         // 0x000: shuffled 0..255 (not read by Noise1)
    f32 m_grad[3][0x100];     // 0x100, 0x500, 0x900: rand() * 2/32767 - 1

    void Init(s32 seed);      // 0x00112721: the argument is not used
    x87 Noise1(f32 x) const;  // 0x001127C4: 1D gradient noise, unrounded x87 result
};
PON_SIZE(Perlin, 0xD00);
