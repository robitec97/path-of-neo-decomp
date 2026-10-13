// Perlin.cpp - noise tables and 1D noise (0x00112721-0x0011283C).
//
// Translation unit bounds (see docs/findings/Matrix.md): between the matrix
// code (Matrix.cpp, ends 0x00112720) and the quaternion methods
// (Quaternion.cpp, 0x0011283D). Its only .rdata constant of its own, 2/32767
// (0x0029FECC), follows Matrix.cpp's. File name descriptive (class "Perlin").
//
// Noise1 interpolates the gradient ramps g[i] * t and g[i+1] * (t - 1) with the
// s-curve (3 - 2t) t^2 on the x87 stack (the curve of Perlin's original noise);
// the integer part comes from the CRT floor and __ftol2 (low 32 bits of the
// 64-bit conversion).
#include "Perlin.h"

extern "C" {
int rand();
double floor(double x);
}

// MSVC converts an x87 value to an integer by calling __ftol2 (0x001F9A34):
// ST0 truncated to 64 bits in EDX:EAX, ST0 popped, the control word untouched.
// Clang's inline conversion instead reloads the control word around a fistp;
// under the harness, whose x87 control word starts at 0 rather than the Xbox's
// 0x027F, that reload switches the emulated FPU to 24-bit precision for the rest
// of the function. Calling the CRT helper keeps the arithmetic identical.
static __forceinline s64 Ftol2(x87 v) {
    s64 r;
    __asm__("call __ftol2" : "=A"(r) : "t"(v) : "st", "ecx", "cc");
    return r;
}

// PON_TEST: conv=thiscall args=int ret=void seeds=16
PON_FUNC(0x00112721) void Perlin::Init(s32 seed) {
    for (int i = 0; i < 0x100; i++)
        m_perm[i] = (u8)i;
    for (int i = 0; i < 0x100; i++) {
        u8* other = &m_perm[rand() & 0xFF];
        u8 t = m_perm[i];
        m_perm[i] = *other;
        *other = t;
    }
    const f32 kScale = 0x1.0004p-14f;  // 6.103888e-05, about 2 / 32767
    for (int i = 0; i < 0x100; i++) {
        m_grad[0][i] = (f32)rand() * kScale - 1.0f;
        m_grad[1][i] = (f32)rand() * kScale - 1.0f;
        m_grad[2][i] = (f32)rand() * kScale - 1.0f;
    }
}

// Gradients of some cells (this + 0x100 + 4 * cell): 0-4, 232/233, 254/255.
// PON_FIXTURE grad: poke=0x4F000200:{0x3F800000|0xBF800000|0x3F3504F3|0xBEAAAAAB|0x3DCCCCCD|0x3F8CCCCD|0x3F7FBE77|0xBF000000|0|0x7FC00000|0x51000000}
// PON_FIXTURE grad: poke=0x4F000204:{0x3F800000|0xBF800000|0x3F3504F3|0xBEAAAAAB|0x3DCCCCCD|0x3F8CCCCD|0x3F7FBE77|0xBF000000|0|0x7FC00000|0x51000000}
// PON_FIXTURE grad: poke=0x4F000208:{0x3F800000|0xBF800000|0x3F3504F3|0xBEAAAAAB|0x3DCCCCCD|0x3F8CCCCD|0x3F7FBE77|0xBF000000|0|0x7FC00000|0x51000000}
// PON_FIXTURE grad: poke=0x4F00020C:{0x3F800000|0xBF800000|0x3F3504F3|0xBEAAAAAB|0x3DCCCCCD|0x3F8CCCCD|0x3F7FBE77|0xBF000000|0|0x7FC00000|0x51000000}
// PON_FIXTURE grad: poke=0x4F000210:{0x3F800000|0xBF800000|0x3F3504F3|0xBEAAAAAB|0x3DCCCCCD|0x3F8CCCCD|0x3F7FBE77|0xBF000000|0|0x7FC00000|0x51000000}
// PON_FIXTURE grad: poke=0x4F0005A0:{0x3F800000|0xBF800000|0x3F3504F3|0xBEAAAAAB|0x3DCCCCCD|0x3F8CCCCD|0x3F7FBE77|0xBF000000|0|0x7FC00000|0x51000000}
// PON_FIXTURE grad: poke=0x4F0005A4:{0x3F800000|0xBF800000|0x3F3504F3|0xBEAAAAAB|0x3DCCCCCD|0x3F8CCCCD|0x3F7FBE77|0xBF000000|0|0x7FC00000|0x51000000}
// PON_FIXTURE grad: poke=0x4F0005F8:{0x3F800000|0xBF800000|0x3F3504F3|0xBEAAAAAB|0x3DCCCCCD|0x3F8CCCCD|0x3F7FBE77|0xBF000000|0|0x7FC00000|0x51000000}
// PON_FIXTURE grad: poke=0x4F0005FC:{0x3F800000|0xBF800000|0x3F3504F3|0xBEAAAAAB|0x3DCCCCCD|0x3F8CCCCD|0x3F7FBE77|0xBF000000|0|0x7FC00000|0x51000000}

// x: 0.25, 1.5, 2.75, 3.333, -0.5, -1.25, +-0, 1, 0.99999994, +-1e-30, 2^24,
// 8388607.5, 1000.7, 254.9. floor is a stub (its results pick cells all over the
// table): the real CRT floor raises an inexact-result exception under the
// harness, whose x87 control word starts at 0 (precision exception unmasked)
// instead of the Xbox's 0x027F.
// PON_TEST: conv=thiscall ret=double seeds=256
// PON_TEST: args={0x3E800000|0x3FC00000|0x40300000|0x40555555|0xBF000000|0xBFA00000|0|0x80000000|0x3F800000|0x3F7FFFFF|0x0DA24260|0x8DA24260|0x4B800000|0x4AFFFFFF|0x447A2CCD|0x437EE666}
// PON_TEST: use=grad
PON_FUNC(0x001127C4) x87 Perlin::Noise1(f32 x) const {
    s32 i = (s32)Ftol2(floor(x));
    f32 t = x - (f32)i;
    f32 a = m_grad[0][i & 0xFF] * t;
    x87 d = (x87)a - ((x87)t - 1.0f) * m_grad[0][(i + 1) & 0xFF];
    return (x87)a - d * ((3.0f - ((x87)t + t)) * t * t);
}
