// Quaternion.cpp - quaternion (x, y, z, w) methods (0x0011283D-0x00112C56).
//
// Translation unit bounds (see docs/findings/Matrix.md): after the Perlin
// noise code (Perlin.cpp, ends 0x0011283C) and before VectorMath.cpp
// (0x00112C57, a static helper of the vector code). Alphabetical object order
// Matrix < Perlin < Quaternion < Vector... (file names are descriptive; the
// directory is probably Z:\M3\Code\SU\sumath, hypothesis).
//
// Float code: scalar SSE in the association and operand order of the original;
// SetAxisAngle multiplies the axis by sin's unrounded ST0 result on the x87
// stack.
#include "VectorMath.h"

extern "C" {
double cos(double x);
// The CRT sin (0x001FA0A4), declared with its x87 result: MSVC multiplies the
// value left in ST0 without rounding it to double first.
x87 Sin_x87(double x) __asm__("_sin");
}

// ---- test fixtures ----------------------------------------------------------------
// `this` is 0x4F000100, pointer arguments 0x40000100 + i * 0x100000.
// gen: 0, +-1, 0.5, 0.7071, -3, 1.1, 0.1, 8192, +-2^35, 1/3, NaN, a denormal, -0, 2^23+1.
// qthis: zeros (|q| = 0 takes its own branch) and full-mantissa values near 1
// (0.7071, 1.1, 1/3, 0.1, 0.99999994, 0.50000006, 4096.5, 0.6, -0.8), whose squares round.
// qbig: mostly +-2^35 and +-2^31, so that sums cancel and their association order shows.
// PON_FIXTURE qthis: poke=0x4F000100:{0|0|0|0|0x80000000|0x3F800000|0x3F3504F3|0x3F8CCCCD|0x3EAAAAAB|0x3DCCCCCD|0x3F7FFFFF|0x3F000001|0x45800800|0x3F19999A|0xBF4CCCCD|0x7FC00000}
// PON_FIXTURE qthis: poke=0x4F000104:{0|0|0|0|0x80000000|0x3F800000|0x3F3504F3|0x3F8CCCCD|0x3EAAAAAB|0x3DCCCCCD|0x3F7FFFFF|0x3F000001|0x45800800|0x3F19999A|0xBF4CCCCD|0x7FC00000}
// PON_FIXTURE qthis: poke=0x4F000108:{0|0|0|0|0x80000000|0x3F800000|0x3F3504F3|0x3F8CCCCD|0x3EAAAAAB|0x3DCCCCCD|0x3F7FFFFF|0x3F000001|0x45800800|0x3F19999A|0xBF4CCCCD|0x7FC00000}
// PON_FIXTURE qthis: poke=0x4F00010C:{0|0|0|0|0x80000000|0x3F800000|0x3F3504F3|0x3F8CCCCD|0x3EAAAAAB|0x3DCCCCCD|0x3F7FFFFF|0x3F000001|0x45800800|0x3F19999A|0xBF4CCCCD|0x7FC00000}
// PON_FIXTURE qbig: poke=0x4F000100:{0x51000000|0xD1000000|0x51000000|0xD1000000|0x4F000000|0xCF000000|0x3F800000|0x3F8CCCCD|0x46000000|0x3EAAAAAB|0x7FC00000|0}
// PON_FIXTURE qbig: poke=0x4F000104:{0x51000000|0xD1000000|0x51000000|0xD1000000|0x4F000000|0xCF000000|0x3F800000|0x3F8CCCCD|0x46000000|0x3EAAAAAB|0x7FC00000|0}
// PON_FIXTURE qbig: poke=0x4F000108:{0x51000000|0xD1000000|0x51000000|0xD1000000|0x4F000000|0xCF000000|0x3F800000|0x3F8CCCCD|0x46000000|0x3EAAAAAB|0x7FC00000|0}
// PON_FIXTURE qbig: poke=0x4F00010C:{0x51000000|0xD1000000|0x51000000|0xD1000000|0x4F000000|0xCF000000|0x3F800000|0x3F8CCCCD|0x46000000|0x3EAAAAAB|0x7FC00000|0}
// PON_FIXTURE q: poke=0x40000100:{0|0x3F800000|0xBF800000|0x3F000000|0x3F3504F3|0xC0400000|0x3F8CCCCD|0x3DCCCCCD|0x46000000|0x51000000|0xD1000000|0x3EAAAAAB|0x7FC00000|1|0x80000000|0x4B000001}
// PON_FIXTURE q: poke=0x40000104:{0|0x3F800000|0xBF800000|0x3F000000|0x3F3504F3|0xC0400000|0x3F8CCCCD|0x3DCCCCCD|0x46000000|0x51000000|0xD1000000|0x3EAAAAAB|0x7FC00000|1|0x80000000|0x4B000001}
// PON_FIXTURE q: poke=0x40000108:{0|0x3F800000|0xBF800000|0x3F000000|0x3F3504F3|0xC0400000|0x3F8CCCCD|0x3DCCCCCD|0x46000000|0x51000000|0xD1000000|0x3EAAAAAB|0x7FC00000|1|0x80000000|0x4B000001}
// PON_FIXTURE q: poke=0x4000010C:{0|0x3F800000|0xBF800000|0x3F000000|0x3F3504F3|0xC0400000|0x3F8CCCCD|0x3DCCCCCD|0x46000000|0x51000000|0xD1000000|0x3EAAAAAB|0x7FC00000|1|0x80000000|0x4B000001}
// PON_FIXTURE axis: poke=0x40100100:{0|0x3F800000|0xBF800000|0x3F000000|0x3F3504F3|0xC0400000|0x3F8CCCCD|0x3DCCCCCD|0x46000000|0x51000000|0xD1000000|0x3EAAAAAB|0x7FC00000|1|0x80000000|0x4B000001}
// PON_FIXTURE axis: poke=0x40100104:{0|0x3F800000|0xBF800000|0x3F000000|0x3F3504F3|0xC0400000|0x3F8CCCCD|0x3DCCCCCD|0x46000000|0x51000000|0xD1000000|0x3EAAAAAB|0x7FC00000|1|0x80000000|0x4B000001}
// PON_FIXTURE axis: poke=0x40100108:{0|0x3F800000|0xBF800000|0x3F000000|0x3F3504F3|0xC0400000|0x3F8CCCCD|0x3DCCCCCD|0x46000000|0x51000000|0xD1000000|0x3EAAAAAB|0x7FC00000|1|0x80000000|0x4B000001}
// PON_FIXTURE b3: poke=0x40100100:{0|0x3F800000|0xBF800000|0x3F000000|0x3F3504F3|0xC0400000|0x3F8CCCCD|0x3DCCCCCD|0x46000000|0x51000000|0xD1000000|0x3EAAAAAB|0x7FC00000|1|0x80000000|0x4B000001}
// PON_FIXTURE b3: poke=0x40100104:{0|0x3F800000|0xBF800000|0x3F000000|0x3F3504F3|0xC0400000|0x3F8CCCCD|0x3DCCCCCD|0x46000000|0x51000000|0xD1000000|0x3EAAAAAB|0x7FC00000|1|0x80000000|0x4B000001}
// PON_FIXTURE b3: poke=0x40100108:{0|0x3F800000|0xBF800000|0x3F000000|0x3F3504F3|0xC0400000|0x3F8CCCCD|0x3DCCCCCD|0x46000000|0x51000000|0xD1000000|0x3EAAAAAB|0x7FC00000|1|0x80000000|0x4B000001}

// half = angle * 0.5 on the x87 stack: sin gets it unrounded (as a double), cos
// the float-rounded value.
// angle: +-0, 1, +-pi, 0.7071, 1000, a denormal, 0.1, +-90, 2^23+1.
// PON_TEST: conv=thiscall args={0|0x80000000|0x3F800000|0x40490FDB|0xC0490FDB|0x3F3504F3|0x447A0000|0x00000003|0x3DCCCCCD|0x42B40000|0xC2B40000|0x4B000001},ptr
// PON_TEST: ret=void seeds=128 use=axis execute=0x001FA0A4,0x001F9FF4
PON_FUNC(0x0011283D) void Quat::SetAxisAngle(f32 angle, const Vec3* axis) {
    x87 half = (x87)angle * 0.5f;
    f32 halfF = (f32)half;
    x87 s = Sin_x87((double)half);
    x = (f32)(s * axis->x);
    y = (f32)(s * axis->y);
    z = (f32)(s * axis->z);
    w = (f32)cos((double)halfF);
}

// Rotation part of a matrix from this quaternion, scaled by 2 / |q|^2 (1 when
// |q| is 0); the other elements of `out` are kept.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=512 use=qthis
PON_FUNC(0x00112885) void Quat::ToMatrix(Mat4* out) const {
    f32 n = x * x + y * y + z * z + w * w;
    f32 s = n == 0.0f ? 1.0f : 2.0f / n;
    f32 xs = x * s;
    f32 ys = y * s;
    f32 zs = s * z;
    f32 wx = xs * w;
    f32 xx = x * xs;
    f32 wy = ys * w;
    f32 wz = zs * w;
    f32 xy = x * ys;
    f32 xz = x * zs;
    f32 yy = y * ys;
    f32 yz = y * zs;
    f32 zz = zs * z;
    out->m[1] = xy - wz;
    out->m[4] = xy + wz;
    out->m[2] = xz + wy;
    out->m[8] = xz - wy;
    out->m[0] = 1.0f - (zz + yy);
    out->m[5] = 1.0f - (zz + xx);
    out->m[6] = yz - wx;
    out->m[9] = yz + wx;
    out->m[10] = 1.0f - (yy + xx);
}

// this = this * q (Hamilton product); all of q is read before this is written.
// The empty asm statements keep the four components scalar: clang otherwise
// vectorizes them and turns the subtractions into additions of negated
// products, which gives NaN results the opposite sign.
#define KEEP_SCALAR(v) __asm__("" : "+x"(v))
// PON_TEST: conv=thiscall args={0x40000100|0x4F000100} ret=void seeds=256 use=q use=qbig
PON_FUNC(0x001129D7) void Quat::Multiply(const Quat* q) {
    f32 nw = w * q->w - q->x * x - y * q->y - z * q->z;
    f32 nx = w * q->x + x * q->w + y * q->z - z * q->y;
    f32 ny = q->y * w + y * q->w + z * q->x - q->z * x;
    f32 nz = q->z * w + q->y * x + z * q->w - y * q->x;
    KEEP_SCALAR(nw);
    KEEP_SCALAR(nx);
    KEEP_SCALAR(ny);
    KEEP_SCALAR(nz);
    x = nx;
    y = ny;
    z = nz;
    w = nw;
}

// v rotated by this quaternion: t = q * (v, 0), then t * conj(q) (q assumed unit).
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr seeds=256 use=qbig use=b3
PON_FUNC(0x00112AB9) Vec3 Quat::Rotate(const Vec3* v) const {
    f32 tx = v->x * w - z * v->y + y * v->z;
    f32 ty = v->y * w - v->z * x + z * v->x;
    f32 tz = v->z * w - y * v->x + v->y * x;
    f32 tw = z * v->z + y * v->y + v->x * x;
    Vec3 r;
    r.x = y * tz + x * tw + tx * w - z * ty;
    r.y = z * tx + y * tw + ty * w - x * tz;
    r.z = z * tw + x * ty + tz * w - y * tx;
    return r;
}

// From four shorts in units of 1/32767 (hypothesis: a constructor; its callers
// run it on fresh locals and it returns this).
// PON_TEST: conv=thiscall args=ptr ret=ptr seeds=64
PON_FUNC(0x00112BEA) Quat::Quat(const s16* packed) {
    const f32 k = 0x1.0002p-15f;  // 3.0518509e-05, 1 / 32767 rounded
    x = (f32)packed[0] * k;
    y = (f32)packed[1] * k;
    z = (f32)packed[2] * k;
    w = (f32)packed[3] * k;
}

// PON_TEST: conv=thiscall args=ptr,float ret=ptr
PON_FUNC(0x00112C3D) Quat::Quat(const Vec3* axis, f32 angle) {
    SetAxisAngle(angle, axis);
}
