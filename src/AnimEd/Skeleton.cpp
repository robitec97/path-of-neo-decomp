// Skeleton.cpp - Z:\M3\Code\AnimEd\Skeleton.cpp (__FILE__ of the allocations
// from 0x0006B0B7 on), functions from 0x00067607. See Skeleton.h and
// docs/findings/Skeleton.md.
//
// Float code: scalar SSE in the original's operand order (it decides which
// NaN survives); values returned in ST0 and double math (sqrt/sin/cos
// arguments) are written with double / x87 so they round where MSVC rounds.
#include "Skeleton.h"

#include <pon/crt.h>

#include "unknown/SXAlloc.h"
#include "unknown/RimTrace.h"
#include "AnimEd/LTFFile.h"

#define SKELETON_CPP "Z:\\M3\\Code\\AnimEd\\Skeleton.cpp"

// ---- externals -------------------------------------------------------------------------
// Tracked operator new (SXAlloc.cpp, 0x00046D5B). Declared non-throwing so that
// the result is tested for NULL before the constructor runs, as MSVC does.
void* operator new(unsigned int size, const char* file, int line) throw();
void operator delete(void* p);   // 0x0004697B (SXAlloc.cpp)

extern "C" {
double sin(double x);    // 0x001FA0A4
double cos(double x);    // 0x001F9FF4
double sqrt(double x);   // 0x001F91A8
}

// ==== math helpers ================================================================================
// PON_TEST: args={0|0x40|0x80|0xFF|0x100|0x17F|0x1FF|0x200|0x2C0|0x300|0x380|0x3FF|0xFFFFFFFF|0x12345},ptr,ptr ret=void
PON_FUNC(0x00067607) void Sk_UnpackDirection(u32 code, f32* a, f32* b) {
    const f32 k1 = 0.70710677f;            // 0x3F3504F3
    const f32 k2 = 0.82842707633972168f;   // 0x3F5413CC
    f32 t = (f32)(s32)(code & 0xFF) * (1.0f / 256.0f);
    u32 quarter = code & 0x300;
    f32 ra, rb;
    if (quarter == 0) {
        f32 u = t - 0.5f;
        f32 c = k1 - u * u * k2;
        ra = c + u;
        rb = c - u;
    } else if (quarter == 0x100) {
        f32 v = 0.5f - t;
        f32 c = k1 - v * v * k2;
        ra = c + v;
        rb = v - c;
    } else if (quarter == 0x200) {
        f32 u = t - 0.5f;
        f32 n = u * u * k2 - k1;
        ra = n - u;
        rb = n + u;
    } else {
        f32 u = t - 0.5f;
        f32 c = k1 - u * u * k2;
        ra = u - c;
        rb = c + u;
    }
    *a = ra;
    *b = rb;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x000676F4) SkMat3* __thiscall SkMat3_Copy(SkMat3* self, const SkMat3* src) {
    for (s32 i = 0; i < 9; i++)
        self->m[i] = src->m[i];
    return self;
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=void
PON_FUNC(0x00067731) void __thiscall Mat4_FromMat3Trans(Mat4* self, const SkMat3* r, const Vec3* t) {
    self->m[0] = r->m[0];
    self->m[1] = r->m[1];
    self->m[2] = r->m[2];
    self->m[4] = r->m[3];
    self->m[5] = r->m[4];
    self->m[6] = r->m[5];
    self->m[8] = r->m[6];
    self->m[9] = r->m[7];
    self->m[10] = r->m[8];
    for (s32 i = 0; i < 3; i++)
        self->m[i * 4 + 3] = 0.0f;
    const f32* tv = &t->x;
    for (s32 i = 0; i < 3; i++)
        self->m[12 + i] = tv[i];
    self->m[15] = 1.0f;
}

// sin gets the product unrounded (a double), cos the product rounded to float.
// PON_TEST: args={0|0x3F800000|0x42B40000|0xC3340000|0x43B40000|0x3DCCCCCD|0x7FC00000|0x4E6E6B28},ptr,ptr ret=void
PON_FUNC(0x000677A5) void Sk_SinCosDegrees(f32 degrees, f32* s, f32* c) {
    double radians = (double)degrees * (double)0.017453292f;
    *s = (f32)sin(radians);
    *c = (f32)cos((double)(f32)radians);
}

// Fixture "mats": 3x3 matrices at this and 0x40000100 with values whose sums round
// (0.1, 1e8, -1e8, 0.3, 3, 1e-8, -1).
// PON_FIXTURE mats: poke=0x4F000100:{0x3DCCCCCD|0x4CBEBC20|0xCCBEBC20|0x3E99999A|0x40400000|0x322BCC77|0xBF800000} poke=0x4F000104:{0x3DCCCCCD|0x4CBEBC20|0xCCBEBC20|0x3E99999A|0x40400000|0x322BCC77|0xBF800000} poke=0x4F000108:{0x3DCCCCCD|0x4CBEBC20|0xCCBEBC20|0x3E99999A|0x40400000|0x322BCC77|0xBF800000} poke=0x4F00010C:{0x3DCCCCCD|0x4CBEBC20|0xCCBEBC20|0x3E99999A|0x40400000|0x322BCC77|0xBF800000} poke=0x4F000110:{0x3DCCCCCD|0x4CBEBC20|0xCCBEBC20|0x3E99999A|0x40400000|0x322BCC77|0xBF800000}
// PON_FIXTURE mats: poke=0x4F000114:{0x3DCCCCCD|0x4CBEBC20|0xCCBEBC20|0x3E99999A|0x40400000|0x322BCC77|0xBF800000} poke=0x4F000118:{0x3DCCCCCD|0x4CBEBC20|0xCCBEBC20|0x3E99999A|0x40400000|0x322BCC77|0xBF800000} poke=0x4F00011C:{0x3DCCCCCD|0x4CBEBC20|0xCCBEBC20|0x3E99999A|0x40400000|0x322BCC77|0xBF800000} poke=0x4F000120:{0x3DCCCCCD|0x4CBEBC20|0xCCBEBC20|0x3E99999A|0x40400000|0x322BCC77|0xBF800000}
// PON_FIXTURE mats: poke=0x40000100:{0x3DCCCCCD|0x4CBEBC20|0xCCBEBC20|0x3E99999A|0x40400000|0x322BCC77|0xBF800000} poke=0x40000104:{0x3DCCCCCD|0x4CBEBC20|0xCCBEBC20|0x3E99999A|0x40400000|0x322BCC77|0xBF800000} poke=0x40000108:{0x3DCCCCCD|0x4CBEBC20|0xCCBEBC20|0x3E99999A|0x40400000|0x322BCC77|0xBF800000} poke=0x4000010C:{0x3DCCCCCD|0x4CBEBC20|0xCCBEBC20|0x3E99999A|0x40400000|0x322BCC77|0xBF800000} poke=0x40000110:{0x3DCCCCCD|0x4CBEBC20|0xCCBEBC20|0x3E99999A|0x40400000|0x322BCC77|0xBF800000}
// PON_FIXTURE mats: poke=0x40000114:{0x3DCCCCCD|0x4CBEBC20|0xCCBEBC20|0x3E99999A|0x40400000|0x322BCC77|0xBF800000} poke=0x40000118:{0x3DCCCCCD|0x4CBEBC20|0xCCBEBC20|0x3E99999A|0x40400000|0x322BCC77|0xBF800000} poke=0x4000011C:{0x3DCCCCCD|0x4CBEBC20|0xCCBEBC20|0x3E99999A|0x40400000|0x322BCC77|0xBF800000} poke=0x40000120:{0x3DCCCCCD|0x4CBEBC20|0xCCBEBC20|0x3E99999A|0x40400000|0x322BCC77|0xBF800000}
// PON_TEST: conv=thiscall args=ptr,0x40000100 ret=ptr execute=0x000676F4 use=mats seeds=128
PON_FUNC(0x000677D7) SkMat3* __thiscall SkMat3_Mul(const SkMat3* self, SkMat3* result, const SkMat3* b) {
    const f32* A = self->m;
    const f32* B = b->m;
    SkMat3 r;
    r.m[0] = B[3] * A[1] + B[0] * A[0] + A[2] * B[6];
    r.m[1] = B[7] * A[2] + B[1] * A[0] + B[4] * A[1];
    r.m[2] = B[5] * A[1] + B[8] * A[2] + A[0] * B[2];
    r.m[3] = A[5] * B[6] + B[3] * A[4] + A[3] * B[0];
    r.m[4] = B[7] * A[5] + B[4] * A[4] + B[1] * A[3];
    r.m[5] = A[3] * B[2] + B[8] * A[5] + B[5] * A[4];
    r.m[6] = B[3] * A[7] + A[8] * B[6] + A[6] * B[0];
    r.m[7] = B[7] * A[8] + B[4] * A[7] + A[6] * B[1];
    r.m[8] = A[6] * B[2] + B[8] * A[8] + B[5] * A[7];
    SkMat3_Copy(result, &r);
    return result;
}

// PON_TEST: conv=thiscall args=0x40000100 ret=ptr execute=0x000676F4,0x000677D7 use=mats seeds=128
PON_FUNC(0x00067970) SkMat3* __thiscall SkMat3_MulAssign(SkMat3* self, const SkMat3* b) {
    SkMat3 r;
    SkMat3_Copy(self, SkMat3_Mul(self, &r, b));
    return self;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00067994) void __thiscall SkMat3_SetIdentity(SkMat3* self) {
    self->m[0] = 1.0f;
    self->m[1] = 0.0f;
    self->m[2] = 0.0f;
    self->m[3] = 0.0f;
    self->m[4] = 1.0f;
    self->m[5] = 0.0f;
    self->m[6] = 0.0f;
    self->m[7] = 0.0f;
    self->m[8] = 1.0f;
}

// PON_TEST: conv=thiscall args=float ret=void out=0x000677A5:1:float out=0x000677A5:2:float
PON_FUNC(0x000679CC) void __thiscall SkMat3_RotateY(SkMat3* self, f32 degrees) {
    f32 s, c;
    Sk_SinCosDegrees(degrees, &s, &c);
    for (s32 i = 0; i < 3; i++) {
        f32* m = self->m;
        f32 row2 = m[i] * s + m[6 + i] * c;
        m[i] = m[i] * c - m[6 + i] * s;
        m[6 + i] = row2;
    }
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x00067A31) void __thiscall SkMat3_FromQuat(SkMat3* self, const Quat* q) {
    f32 x2 = q->x * 2.0f;
    f32 y2 = q->y * 2.0f;
    f32 z2 = q->z * 2.0f;
    f32 xx = q->x * x2;
    f32 yz = q->y * z2;
    f32 xy = q->x * y2;
    f32 yy = q->y * y2;
    f32 wx = q->w * x2;
    f32 wy = q->w * y2;
    f32 wz = q->w * z2;
    f32 xz = q->x * z2;
    f32 zz = q->z * z2;
    f32* m = self->m;
    m[0] = 1.0f - (zz + yy);
    m[1] = xy - wz;
    m[2] = wy + xz;
    m[3] = wz + xy;
    m[4] = 1.0f - (zz + xx);
    m[5] = yz - wx;
    m[6] = xz - wy;
    m[7] = wx + yz;
    m[8] = 1.0f - (yy + xx);
}

// Shoemake's matrix to quaternion. The square root runs in double; w (or the
// largest component) is half the unrounded root, the scale 0.5 / root uses
// the root rounded to float (and stays the root itself when it is 0).
// Fixture "m3": a 3x3 matrix at 0x40000100 with chosen diagonals.
// PON_FIXTURE m3: poke=0x40000100:{0x3F800000|0xBF800000|0x3F000000|0xBF000000|0|0x7FC00000|0x40000000}
// PON_FIXTURE m3: poke=0x40000110:{0x3F800000|0xBF800000|0x3F000000|0xBF000000|0|0x40000000}
// PON_FIXTURE m3: poke=0x40000120:{0x3F800000|0xBF800000|0x3F000000|0xBF000000|0|0x40000000|0xC0000000}
// PON_TEST: conv=thiscall args=0x40000100 ret=ptr use=m3 seeds=192
// PON_TEST: stub=0x001F91A8:f{0|0.5|1|2|1e-30|1.4142135623730951|nan|1.5123456789e-38} argmask=0x001F91A8:2:0 argmask=0x001F91A8:3:0
PON_FUNC(0x00067B45) Quat* __thiscall Quat_FromMat3(Quat* self, const SkMat3* mat) {
    const f32* m = mat->m;
    s32 next[3] = {1, 2, 0};
    f32 trace = m[4] + m[0] + m[8];
    if (trace > 0.0f) {
        double root = sqrt((double)trace + 1.0);
        f32 s = (f32)root;
        self->w = (f32)(root * 0.5);
        f32 scale = 0.5f / s;
        self->x = (m[7] - m[5]) * scale;
        self->y = (m[2] - m[6]) * scale;
        self->z = (m[3] - m[1]) * scale;
        return self;
    }
    s32 i = 0;
    if (m[4] > m[0])
        i = 1;
    if (m[8] > m[i * 4])
        i = 2;
    s32 j = next[i];
    s32 k = next[j];
    f32 q[4];
    double root = sqrt(((double)m[i * 4] - ((double)m[k * 4] + (double)m[j * 4])) + 1.0);
    f32 s = (f32)root;
    q[i] = (f32)(0.5 * root);
    f32 scale = root != 0.0 ? 0.5f / s : s;
    q[3] = (m[k * 3 + j] - m[j * 3 + k]) * scale;
    q[j] = (m[i * 3 + j] + m[j * 3 + i]) * scale;
    q[k] = (m[i * 3 + k] + m[k * 3 + i]) * scale;
    self->x = q[0];
    self->y = q[1];
    self->z = q[2];
    self->w = q[3];
    return self;
}

// The same for the rotation part of a 4x4 matrix.
// PON_FIXTURE m4: poke=0x40000100:{0x3F800000|0xBF800000|0x3F000000|0xBF000000|0|0x7FC00000|0x40000000}
// PON_FIXTURE m4: poke=0x40000114:{0x3F800000|0xBF800000|0x3F000000|0xBF000000|0|0x40000000}
// PON_FIXTURE m4: poke=0x40000128:{0x3F800000|0xBF800000|0x3F000000|0xBF000000|0|0x40000000|0xC0000000}
// PON_TEST: conv=thiscall args=0x40000100 ret=ptr use=m4 seeds=192
// PON_TEST: stub=0x001F91A8:f{0|0.5|1|2|1e-30|1.4142135623730951|nan|1.5123456789e-38} argmask=0x001F91A8:2:0 argmask=0x001F91A8:3:0
PON_FUNC(0x00067D16) Quat* __thiscall Quat_FromMat4(Quat* self, const Mat4* mat) {
    const f32* m = mat->m;
    s32 next[3] = {1, 2, 0};
    f32 trace = m[5] + m[0] + m[10];
    if (trace > 0.0f) {
        double root = sqrt((double)trace + 1.0);
        f32 s = (f32)root;
        self->w = (f32)(root * 0.5);
        f32 scale = 0.5f / s;
        self->x = (m[9] - m[6]) * scale;
        self->y = (m[2] - m[8]) * scale;
        self->z = (m[4] - m[1]) * scale;
        return self;
    }
    s32 i = 0;
    if (m[5] > m[0])
        i = 1;
    if (m[10] > m[i * 5])
        i = 2;
    s32 j = next[i];
    s32 k = next[j];
    f32 q[4];
    double root = sqrt(((double)m[i * 5] - ((double)m[k * 5] + (double)m[j * 5])) + 1.0);
    f32 s = (f32)root;
    q[i] = (f32)(0.5 * root);
    f32 scale = root != 0.0 ? 0.5f / s : s;
    q[3] = (m[k * 4 + j] - m[j * 4 + k]) * scale;
    q[j] = (m[j * 4 + i] + m[i * 4 + j]) * scale;
    q[k] = (m[k * 4 + i] + m[i * 4 + k]) * scale;
    self->x = q[0];
    self->y = q[1];
    self->z = q[2];
    self->w = q[3];
    return self;
}

// PON_TEST: conv=thiscall args=0x40000100 ret=ptr use=mats seeds=128
PON_FUNC(0x00067EDA) Quat* __thiscall Quat_MulAssign(Quat* self, const Quat* b) {
    f32 ax = self->x, ay = self->y, az = self->z, aw = self->w;
    f32 x = b->w * ax + ay * b->z + aw * b->x - az * b->y;
    f32 y = aw * b->y + b->w * ay + az * b->x - ax * b->z;
    f32 z = aw * b->z + b->w * az + b->y * ax - ay * b->x;
    f32 w = aw * b->w - b->x * ax - b->y * ay - az * b->z;
    self->w = w;
    self->x = x;
    self->y = y;
    self->z = z;
    return self;
}

// PON_TEST: conv=thiscall args=ptr,0x40000100 ret=ptr use=mats seeds=128
PON_FUNC(0x00067FBE) Quat* __thiscall Quat_Mul(const Quat* self, Quat* result, const Quat* b) {
    f32 ax = self->x, ay = self->y, az = self->z, aw = self->w;
    f32 w = aw * b->w - b->x * ax - ay * b->y - az * b->z;
    f32 z = b->z * aw + b->y * ax + az * b->w - ay * b->x;
    f32 y = b->y * aw + ay * b->w + az * b->x - b->z * ax;
    f32 x = aw * b->x + ax * b->w + ay * b->z - az * b->y;
    result->x = x;
    result->y = y;
    result->z = z;
    result->w = w;
    return result;
}

// Atan2_00027528(y, x): atan2 in radians, unrounded in ST0 (another file).
x87 Atan2_00027528(f32 y, f32 x);
PON_REF(0x00027528, &Atan2_00027528);

// PON_TEST: conv=thiscall ret=double stub=0x00027528:f{0|1|-1.5707963267948966|3.141592653589793|0.1|nan}
PON_FUNC(0x000680A4) x87 __thiscall Vec3_HeadingXDegrees(const Vec3* self) {
    return Atan2_00027528(0.0f - self->z, self->x) * (x87)57.2957763671875f;
}

// PON_TEST: conv=thiscall ret=double stub=0x00027528:f{0|1|-1.5707963267948966|3.141592653589793|0.1|nan}
PON_FUNC(0x000680C7) x87 __thiscall Vec3_HeadingZDegrees(const Vec3* self) {
    return Atan2_00027528(0.0f - self->x, 0.0f - self->z) * (x87)57.2957763671875f;
}

// PON_FIXTURE sincos: out=0x000677A5:1:float out=0x000677A5:2:float
// PON_TEST: conv=thiscall args=float ret=void use=sincos,mats seeds=96
PON_FUNC(0x000680F1) void __thiscall Mat4_RotateRowsY(Mat4* self, f32 degrees) {
    f32 s, c;
    Sk_SinCosDegrees(degrees, &s, &c);
    f32* m = self->m;
    for (s32 i = 0; i < 4; i++) {
        f32 row2 = m[i] * s + m[8 + i] * c;
        m[i] = m[i] * c - m[8 + i] * s;
        m[8 + i] = row2;
    }
}

// Rotates the rows about x, then y, then z (degrees). The y and z steps use the
// sine and cosine the other way round from the x step (as the original does;
// fixed 2026-10-15 by the harness agent: with sin = cos in every stub the old
// harness could not tell).
// PON_TEST: conv=thiscall args=float,float,float ret=void use=sincos,mats seeds=96
PON_FUNC(0x00068156) void __thiscall Mat4_RotateRowsXYZ(Mat4* self, f32 x, f32 y, f32 z) {
    f32 sx, cx, sy, cy, sz, cz;
    Sk_SinCosDegrees(x, &sx, &cx);
    Sk_SinCosDegrees(y, &sy, &cy);
    Sk_SinCosDegrees(z, &sz, &cz);
    f32* m = self->m + 4;
    for (s32 i = 0; i < 4; i++, m++) {
        f32 r2 = m[4] * cx - m[0] * sx;
        m[0] = m[4] * sx + m[0] * cx;
        m[4] = r2;
        f32 t2 = m[-4] * sy + r2 * cy;
        f32 t0 = m[-4] * cy - m[4] * sy;
        m[4] = t2;
        m[-4] = t0;
        f32 u1 = t0 * sz + m[0] * cz;
        f32 u0 = m[-4] * cz - m[0] * sz;
        m[-4] = u0;
        m[0] = u1;
    }
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00068257) void __thiscall Mat4_SetIdentity_00068257(Mat4* self) {
    Mat4 identity;
    f32* m = identity.m;
    m[0] = 1.0f;
    m[1] = 0.0f;
    m[2] = 0.0f;
    m[3] = 0.0f;
    m[4] = 0.0f;
    m[5] = 1.0f;
    m[6] = 0.0f;
    m[7] = 0.0f;
    m[8] = 0.0f;
    m[9] = 0.0f;
    m[10] = 1.0f;
    m[11] = 0.0f;
    m[12] = 0.0f;
    m[13] = 0.0f;
    m[14] = 0.0f;
    m[15] = 1.0f;
    for (s32 i = 0; i < 16; i++)
        self->m[i] = identity.m[i];
}

// Rotates the columns about x, then y, then z (degrees); the y and z steps use
// sine and cosine like Mat4_RotateRowsXYZ (fixed 2026-10-15).
// PON_TEST: conv=thiscall args=float,float,float ret=void use=sincos,mats seeds=96
PON_FUNC(0x000682C8) void __thiscall Mat4_RotateColumnsXYZ(Mat4* self, f32 x, f32 y, f32 z) {
    f32 sx, cx, sy, cy, sz, cz;
    Sk_SinCosDegrees(x, &sx, &cx);
    Sk_SinCosDegrees(y, &sy, &cy);
    Sk_SinCosDegrees(z, &sz, &cz);
    f32* m = self->m + 1;
    for (s32 i = 0; i < 4; i++, m += 4) {
        f32 r2 = m[1] * cx - m[0] * sx;
        m[0] = m[1] * sx + m[0] * cx;
        m[1] = r2;
        f32 t2 = m[-1] * sy + r2 * cy;
        f32 t0 = m[-1] * cy - m[1] * sy;
        m[1] = t2;
        m[-1] = t0;
        f32 u1 = t0 * sz + m[0] * cz;
        f32 u0 = m[-1] * cz - m[0] * sz;
        m[-1] = u0;
        m[0] = u1;
    }
}

// PON_TEST: conv=thiscall args=float ret=void execute=0x00067607 use=mats seeds=96
PON_FUNC(0x000683C9) void __thiscall Vec3_RotateYApprox(Vec3* self, f32 degrees) {
    f32 a, b;
    Sk_UnpackDirection((u32)(s32)(degrees * 2.84444451f), &a, &b);
    f32 z = self->z * b + self->x * a;
    self->x = self->x * b - self->z * a;
    self->z = z;
}

// PON_TEST: conv=thiscall args=float ret=void use=sincos,mats seeds=96
PON_FUNC(0x0006842E) void __thiscall Mat4_RotateColumnsY(Mat4* self, f32 degrees) {
    f32 s, c;
    Sk_SinCosDegrees(degrees, &s, &c);
    f32* m = self->m;
    for (s32 i = 0; i < 4; i++, m += 4) {
        f32 col2 = m[0] * s + m[2] * c;
        m[0] = m[0] * c - m[2] * s;
        m[2] = col2;
    }
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00068493) void __thiscall Mat4_InvertRigidApprox(Mat4* self) {
    f32* m = self->m;
    f32 t = m[4];
    m[4] = m[1];
    m[1] = t;
    t = m[8];
    m[8] = m[2];
    m[2] = t;
    t = m[9];
    m[9] = m[6];
    m[6] = t;
    m[12] = 0.0f - m[12];
    m[13] = 0.0f - m[13];
    m[14] = 0.0f - m[14];
}

// Mat4 assignment through the x87 stack (FightAI.cpp's header helper), returning this.
Mat4* __thiscall Mat4_Assign_00056CDB(Mat4* self, const Mat4* src);
// Normalizes in place, (1, 0, 0) when the length is 0 (FightAI.cpp's header helper).
void __thiscall Vec3_Normalize_00056D17(Vec3* v);
// acos of the clamped argument, unrounded in ST0 (two out-of-line copies elsewhere).
x87 Acos_00023F1D(f32 x);
PON_REF(0x00023F1D, &Acos_00023F1D);
x87 Acos_0004AE43(f32 x);
PON_REF(0x0004AE43, &Acos_0004AE43);

// .bss 0x002FBB2C: the origin (zero vector) for Mat4_RotateAboutAxis.
PON_DATA(0x002FBB2C) Vec3 g_skOrigin;

// Fixture "mat4": a rigid-looking 4x4 matrix at this and 0x40000100 with
// values whose sums round.
// PON_FIXTURE mat4: use=mats
// PON_FIXTURE mat4: poke=0x4F000124:{0x3DCCCCCD|0x4CBEBC20|0xBF800000} poke=0x4F000128:{0x3E99999A|0x40400000}
// PON_FIXTURE mat4: poke=0x4F000130:{0x3DCCCCCD|0x4CBEBC20|0xCCBEBC20} poke=0x4F000134:{0x40400000|0x322BCC77}
// PON_FIXTURE mat4: poke=0x4F000138:{0x3E99999A|0xBF800000}
// PON_FIXTURE mat4: poke=0x40000124:{0x3DCCCCCD|0x4CBEBC20|0xBF800000} poke=0x40000128:{0x3E99999A|0x40400000}
// PON_FIXTURE mat4: poke=0x40000130:{0x3DCCCCCD|0x4CBEBC20|0xCCBEBC20} poke=0x40000134:{0x40400000|0x322BCC77}
// PON_FIXTURE mat4: poke=0x40000138:{0x3E99999A|0xBF800000}
// PON_TEST: conv=thiscall args=ptr,0x40000100 ret=ptr use=mat4 seeds=128 execute=0x00056CDB
PON_FUNC(0x000684EB) Mat4* __thiscall Mat4_MulRigidInverse(const Mat4* self, Mat4* result, const Mat4* b) {
    const f32* A = self->m;
    const f32* B = b->m;
    Mat4 r;
    r.m[0] = B[1] * A[1] + B[0] * A[0] + A[2] * B[2];
    r.m[1] = B[6] * A[2] + B[4] * A[0] + B[5] * A[1];
    r.m[2] = B[9] * A[1] + B[10] * A[2] + A[0] * B[8];
    r.m[3] = 0.0f;
    r.m[4] = B[1] * A[5] + A[6] * B[2] + A[4] * B[0];
    r.m[5] = B[6] * A[6] + B[5] * A[5] + B[4] * A[4];
    r.m[6] = A[4] * B[8] + B[10] * A[6] + B[9] * A[5];
    r.m[7] = 0.0f;
    r.m[8] = B[1] * A[9] + A[10] * B[2] + A[8] * B[0];
    r.m[9] = A[10] * B[6] + A[9] * B[5] + A[8] * B[4];
    r.m[10] = A[8] * B[8] + B[10] * A[10] + B[9] * A[9];
    r.m[11] = 0.0f;
    f32 dz = A[14] - B[14];
    f32 dx = A[12] - B[12];
    f32 dy = A[13] - B[13];
    r.m[12] = B[1] * dy + B[0] * dx + dz * B[2];
    r.m[13] = B[4] * dx + B[6] * dz + B[5] * dy;
    r.m[14] = B[10] * dz + B[9] * dy + dx * B[8];
    r.m[15] = 1.0f;
    Mat4_Assign_00056CDB(result, &r);
    return result;
}

// PON_TEST: conv=thiscall args=0x40000100 ret=ptr use=mat4 seeds=128 execute=0x00056CDB,0x000684EB
PON_FUNC(0x00068733) Mat4* __thiscall Mat4_MulRigidInverseAssign(Mat4* self, const Mat4* b) {
    Mat4 r;
    Mat4_Assign_00056CDB(self, Mat4_MulRigidInverse(self, &r, b));
    return self;
}

// PON_TEST: conv=thiscall args=ptr,0x40000100 ret=ptr use=mat4 seeds=128 execute=0x00056CDB
PON_FUNC(0x00068757) Mat4* __thiscall Mat4_MulAffine(const Mat4* self, Mat4* result, const Mat4* b) {
    const f32* A = self->m;
    const f32* B = b->m;
    Mat4 r;
    r.m[0] = B[4] * A[1] + B[0] * A[0] + A[2] * B[8];
    r.m[1] = B[9] * A[2] + B[1] * A[0] + B[5] * A[1];
    r.m[2] = B[6] * A[1] + B[10] * A[2] + A[0] * B[2];
    r.m[3] = 0.0f;
    r.m[4] = A[6] * B[8] + B[4] * A[5] + A[4] * B[0];
    r.m[5] = B[9] * A[6] + B[5] * A[5] + B[1] * A[4];
    r.m[6] = A[4] * B[2] + B[10] * A[6] + B[6] * A[5];
    r.m[7] = 0.0f;
    r.m[8] = B[4] * A[9] + A[10] * B[8] + A[8] * B[0];
    r.m[9] = B[9] * A[10] + A[9] * B[5] + A[8] * B[1];
    r.m[10] = A[8] * B[2] + B[10] * A[10] + B[6] * A[9];
    r.m[11] = 0.0f;
    r.m[12] = B[4] * A[13] + A[14] * B[8] + A[12] * B[0] + B[12];
    r.m[13] = A[14] * B[9] + A[13] * B[5] + A[12] * B[1] + B[13];
    r.m[14] = A[12] * B[2] + B[10] * A[14] + B[6] * A[13] + B[14];
    r.m[15] = 1.0f;
    Mat4_Assign_00056CDB(result, &r);
    return result;
}

// PON_TEST: conv=thiscall args=0x40000100 ret=ptr use=mat4 seeds=128
PON_FUNC(0x0006899E) Mat4* __thiscall Mat4_MulAffineAssign(Mat4* self, const Mat4* b) {
    f32* A = self->m;
    const f32* B = b->m;
    f32 x0 = B[4] * A[1] + B[0] * A[0] + A[2] * B[8];
    f32 x1 = B[9] * A[2] + B[1] * A[0] + B[5] * A[1];
    f32 x2 = B[6] * A[1] + B[10] * A[2] + A[0] * B[2];
    A[1] = x1;
    A[2] = x2;
    A[0] = x0;
    f32 x4 = A[6] * B[8] + B[4] * A[5] + A[4] * B[0];
    f32 x5 = B[9] * A[6] + B[5] * A[5] + B[1] * A[4];
    f32 x6 = A[4] * B[2] + B[10] * A[6] + B[6] * A[5];
    A[6] = x6;
    A[5] = x5;
    A[4] = x4;
    f32 x8 = B[4] * A[9] + A[10] * B[8] + A[8] * B[0];
    f32 x9 = B[9] * A[10] + A[9] * B[5] + A[8] * B[1];
    f32 x10 = A[8] * B[2] + B[10] * A[10] + B[6] * A[9];
    A[10] = x10;
    A[9] = x9;
    A[8] = x8;
    f32 x12 = B[4] * A[13] + A[14] * B[8] + A[12] * B[0] + B[12];
    f32 x13 = A[14] * B[9] + A[13] * B[5] + A[12] * B[1] + B[13];
    f32 x14 = A[12] * B[2] + B[10] * A[14] + B[6] * A[13] + B[14];
    A[14] = x14;
    A[12] = x12;
    A[13] = x13;
    return self;
}

// PON_TEST: args=0x40400000,0x4F000100,0x40000100 ret=void use=mats seeds=96
// PON_TEST: execute=0x00068257,0x00056D17,0x00019E36,0x001F91A8
PON_FUNC(0x00068BB2) void Mat4_FromSegment_00068BB2(Mat4* out, const Vec3* from, const Vec3* to) {
    Mat4_SetIdentity_00068257(out);
    f32* m = out->m;
    m[12] = from->x;
    m[13] = from->y;
    m[14] = from->z;
    Vec3* z = (Vec3*)&m[8];
    f32 dx = to->x - from->x;
    f32 dy = to->y - from->y;
    f32 dz = to->z - from->z;
    z->x = dx;
    z->y = dy;
    z->z = dz;
    Vec3_Normalize_00056D17(z);
    f32 z2 = m[10];
    f32 nx = 0.0f - z->x;
    f32 y2 = m[9];
    m[0] = nx * z->y - z2 * z->z;
    m[1] = y2 * z->z - z->x * nx;
    m[2] = z->x * z2 - y2 * z->y;
    Vec3_Normalize_00056D17((Vec3*)&m[0]);
    f32 r1x = z->y * m[2] - z->z * m[1];
    f32 r1y = z->z * m[0] - z->x * m[2];
    f32 r1z = m[1] * z->x - z->y * m[0];
    m[4] = r1x;
    m[5] = r1y;
    m[6] = r1z;
}

// self = self * inverse(F) * Rz(degrees) (translation kept) * F, F the frame
// of the segment from the origin to `axis`.
// PON_TEST: conv=thiscall args=0x40000100,float ret=void use=mat4 seeds=96
// PON_TEST: execute=0x00068BB2,0x00068257,0x00056D17,0x00019E36,0x001F91A8,0x00068733,0x000684EB,0x00056CDB
// PON_TEST: execute=0x000682C8,0x000677A5,0x0006899E stub=0x001FA0A4:f{0|0.5|-1|0.7071067811865476} stub=0x001F9FF4:f{1|0|0.5|-0.25}
PON_FUNC(0x00068CC1) void __thiscall Mat4_RotateAboutAxis(Mat4* self, const Vec3* axis, f32 degrees) {
    Mat4 frame;
    Mat4_FromSegment_00068BB2(&frame, &g_skOrigin, axis);
    Mat4_MulRigidInverseAssign(self, &frame);
    Vec3 t = *(Vec3*)&self->m[12];
    Mat4_RotateColumnsXYZ(self, 0.0f, 0.0f, degrees);
    self->m[12] = t.x;
    self->m[13] = t.y;
    self->m[14] = t.z;
    Mat4_MulAffineAssign(self, &frame);
}

// PON_TEST: conv=thiscall args=0x40000100 ret=float use=mats seeds=128
// PON_TEST: execute=0x00056D17,0x00019E36,0x001F91A8 stub=0x00023F1D:f{0|1|3.14159|0.5|nan}
PON_FUNC(0x00068D46) f32 __thiscall Vec3_AngleXZDegrees(const Vec3* self, const Vec3* b) {
    Vec3 u = *self;
    Vec3 v = *b;
    u.y = 0.0f;
    v.y = 0.0f;
    Vec3_Normalize_00056D17(&u);
    Vec3_Normalize_00056D17(&v);
    f32 d = u.x * v.x + v.z * u.z + v.y * u.y;
    f32 angle;
    if (d >= 1.0f)
        angle = 0.0f;
    else if (d <= -1.0f)
        angle = 180.0f;
    else
        angle = (f32)(Acos_00023F1D(d) * (x87)57.2957763671875f);
    if (v.x * u.z - v.z * u.x >= 0.0f)
        angle = 0.0f - angle;
    return angle;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr use=mat4 seeds=192
// PON_TEST: stub=0x0004AE43:f{0|1.5707963267948966|1.5707963|3.14159|-1.5707963|1.5707962|nan|-1.6|-1.5707964|1.57079641}
// PON_TEST: stub=0x00027528:f{0|1|-1.5707963267948966|3.141592653589793|0.1|nan}
PON_FUNC(0x00068E26) Vec3* __thiscall Mat4_ToEulerDegrees(const Mat4* self, Vec3* result) {
    const f32* m = self->m;
    x87 b = Acos_0004AE43(m[2]) * (x87)57.2957763671875f;
    f32 y = (f32)b;
    f32 x, z;
    if ((x87)90.0f > b) {
        if (y > -90.0f) {
            x = (f32)(Atan2_00027528(0.0f - m[6], m[10]) * (x87)57.2957763671875f);
            z = (f32)(Atan2_00027528(0.0f - m[1], m[0]) * (x87)57.2957763671875f);
        } else {
            z = 0.0f;
            x = (f32)(Atan2_00027528(m[4], m[5]) * (x87)-57.2957763671875f);
        }
    } else {
        z = 0.0f;
        x = (f32)(Atan2_00027528(m[4], m[5]) * (x87)57.2957763671875f);
    }
    result->x = x;
    result->y = y;
    result->z = z;
    return result;
}

// sin and cos get the unrounded products (doubles).
// PON_TEST: conv=thiscall args=0x40000100 ret=void use=mats seeds=96 execute=0x00068757,0x00056CDB
// PON_TEST: stub=0x001FA0A4:f{0|0.5|-1|0.7071067811865476|0.1} stub=0x001F9FF4:f{1|0|0.5|-0.25|0.3}
PON_FUNC(0x00068EFC) void __thiscall Mat4_SetEulerDegrees(Mat4* self, const Vec3* angles) {
    const f32 k = 0.017453292f;
    f32 cx = (f32)cos((double)angles->x * (double)k);
    double sx = sin((double)angles->x * (double)k);
    Mat4 rx;
    rx.m[0] = 1.0f;
    rx.m[1] = 0.0f;
    rx.m[2] = 0.0f;
    rx.m[3] = 0.0f;
    rx.m[4] = 0.0f;
    rx.m[5] = cx;
    rx.m[6] = (f32)-sx;
    rx.m[7] = 0.0f;
    rx.m[8] = 0.0f;
    rx.m[9] = (f32)sx;
    rx.m[10] = cx;
    rx.m[11] = 0.0f;
    rx.m[12] = 0.0f;
    rx.m[13] = 0.0f;
    rx.m[14] = 0.0f;
    rx.m[15] = 1.0f;
    f32 cy = (f32)cos((double)angles->y * (double)k);
    double sy = sin((double)angles->y * (double)k);
    Mat4 ry;
    ry.m[0] = cy;
    ry.m[1] = 0.0f;
    ry.m[2] = (f32)sy;
    ry.m[3] = 0.0f;
    ry.m[4] = 0.0f;
    ry.m[5] = 1.0f;
    ry.m[6] = 0.0f;
    ry.m[7] = 0.0f;
    ry.m[8] = (f32)-sy;
    ry.m[9] = 0.0f;
    ry.m[10] = cy;
    ry.m[11] = 0.0f;
    ry.m[12] = 0.0f;
    ry.m[13] = 0.0f;
    ry.m[14] = 0.0f;
    ry.m[15] = 1.0f;
    f32 cz = (f32)cos((double)angles->z * (double)k);
    double sz = sin((double)angles->z * (double)k);
    Mat4 rz;
    rz.m[0] = cz;
    rz.m[1] = (f32)-sz;
    rz.m[2] = 0.0f;
    rz.m[3] = 0.0f;
    rz.m[4] = (f32)sz;
    rz.m[5] = cz;
    rz.m[6] = 0.0f;
    rz.m[7] = 0.0f;
    rz.m[8] = 0.0f;
    rz.m[9] = 0.0f;
    rz.m[10] = 1.0f;
    rz.m[11] = 0.0f;
    rz.m[12] = 0.0f;
    rz.m[13] = 0.0f;
    rz.m[14] = 0.0f;
    rz.m[15] = 1.0f;
    Mat4 t;
    Mat4_MulAffine(&ry, &t, &rz);
    Mat4_Assign_00056CDB(self, Mat4_MulAffine(&rx, &ry, &t));
}

// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},0x40100100 ret=void use=mats seeds=96
// PON_TEST: execute=0x00067A31,0x00067731
PON_FUNC(0x000690D0) void __thiscall Mat4_FromQuatTrans_000690D0(Mat4* self, const Quat* q, const Vec3* t) {
    if (q != NULL) {
        SkMat3 r;
        SkMat3_FromQuat(&r, q);
        Mat4_FromMat3Trans(self, &r, t);
        return;
    }
    f32* m = self->m;
    for (s32 i = 0; i < 12; i++)
        ((u32*)m)[i] = 0;
    m[0] = 1.0f;
    m[5] = 1.0f;
    m[10] = 1.0f;
    m[15] = 1.0f;
    const f32* tv = &t->x;
    for (s32 i = 0; i < 3; i++)
        m[12 + i] = tv[i];
}

extern "C" {
double fmod(double x, double y);                                     // 0x001FACD4
int vsprintf(char* buffer, const char* format, char* args);          // 0x001FACF6
int _stricmp(const char* a, const char* b);                          // 0x001FC68A
}
// Debug printf (formats into a local buffer when debug output is on; another file).
void Sk_DebugPrintf_00156F2E(const char* format, ...);
PON_REF(0x00156F2E, &Sk_DebugPrintf_00156F2E);
// A brain stat by class and difficulty, in ST0 (another file).
x87 Sk_BrainGetStat_00021E6B(SkBrain* brain, s32 stat);
PON_REF(0x00021E6B, &Sk_BrainGetStat_00021E6B);
PON_REF(0x0009C298, &SkFaction::Check_0009C298);
// Loads a whole file (SG_ShaderManager_Xbox.cpp's File_Incbin_001576CD).
void* SkFile_Incbin_001576CD(const char* name, s32 inWad, s32 a3);
PON_REF(0x001576CD, &SkFile_Incbin_001576CD);

extern SkGamePointers* g_skGamePointers_002EEC54;
PON_REF(0x002EEC54, &g_skGamePointers_002EEC54);

// .data 0x002D0644: face bones looked up for heads ("S_Head"), NULL-terminated.
PON_DATA(0x002D0644) const char* g_skFaceBoneNames[9] = {
    "s_root", "f_llid", "f_rlid", "f_llowlid", "f_rlowlid", "f_jaw", "f_leyeball", "f_reyeball", NULL,
};
// .bss 0x002FBD78: their indices in the last head skeleton.
PON_DATA(0x002FBD78) s32 g_skFaceBones[8];

// ==== small helpers ==============================================================================
// math.h's float fmod (out of line).
// PON_TEST: args=float,float ret=double
PON_FUNC(0x0006913B) x87 FModF(f32 x, f32 y) {
    return fmod((double)x, (double)y);
}

// PON_FIXTURE eq: poke=0x4F000100:{0|0x3F800000|0x7FC00000} poke=0x4F000104:{0|0x80000000|0x3F800000}
// PON_FIXTURE eq: poke=0x4F000108:{0x40000000|0} poke=0x40000100:{0|0x3F800000|0x7FC00000}
// PON_FIXTURE eq: poke=0x40000104:{0|0x80000000} poke=0x40000108:{0x40000000|0}
// PON_TEST: conv=thiscall args=0x40000100 ret=bool use=eq seeds=128
PON_FUNC(0x00069156) bool __thiscall Vec3_Equal(const Vec3* self, const Vec3* b) {
    return b->x == self->x && b->y == self->y && b->z == self->z;
}

// PON_TEST: conv=thiscall args=0x40000100 ret=double use=mats seeds=96
PON_FUNC(0x0006918E) x87 __thiscall Vec3_DistanceSq_0006918E(const Vec3* self, const Vec3* b) {
    x87 dz = (x87)self->z - b->z;
    x87 dy = (x87)self->y - b->y;
    x87 dx = (x87)self->x - b->x;
    return dx * dx + dy * dy + dz * dz;
}

// PON_TEST: conv=thiscall args=0x40000100 ret=double use=mats seeds=96
PON_FUNC(0x000691BB) x87 __thiscall Vec3_DistanceSqXZ_000691BB(const Vec3* self, const Vec3* b) {
    x87 dz = (x87)self->z - b->z;
    x87 dx = (x87)self->x - b->x;
    return dx * dx + dz * dz;
}

// PON_TEST: conv=thiscall args={0|1|-1|500|0x7FFFFFFF} ret=void poke=0x002EEC54:0x4A000000
// PON_TEST: poke=0x4A0006B0:{0|1000|-5|0x7FFFFFF0} poke=0x4F00030C:{0|999|1000|1500|0x80000000}
PON_FUNC(0x000691DA) void __thiscall SkBrain_ExtendTime(SkBrain* self, s32 ms) {
    s32 t = g_skGamePointers_002EEC54->time + ms;
    if (t > SK_FIELD(s32, self, 0x20C))
        SK_FIELD(s32, self, 0x20C) = t;
}

// The actor's brain stat 3 times its fight AI's percentage +0x69, / 100.
// PON_TEST: args=0x4B000000 ret=double poke=0x4B000178:0x4C000000 poke=0x4C000864:0x4D000000
// PON_TEST: poke=0x4D000068:{0|0x01000000|0x7F000000|0x80000000|0xFF000000} stub=0x00021E6B:f{0|1|2.5|-3|0.1}
PON_FUNC(0x000691FA) x87 Sk_ActorStat3Scaled(SkActor* actor) {
    x87 stat = Sk_BrainGetStat_00021E6B(actor->brain, 3);
    s32 percent = actor->ai->fightAI->m_69;
    return stat * (x87)percent * (x87)0.0099999998f;
}

// Index of the bone called `name` (case-insensitive), or -1.
// PON_FIXTURE skel: poke=0x4000014C:0x40100000 poke=0x40100000:{0|1|2|3}
// PON_FIXTURE skel: poke=0x40100014:0x40200000 poke=0x40100090:0x40200010 poke=0x4010010C:0x40200020
// PON_FIXTURE skel: poke=0x40200000:0x6F6F725F poke=0x40200004:0x74 poke=0x40200010:0x65485F53 poke=0x40200014:0x6461
// PON_FIXTURE skel: poke=0x40200020:0x6C6C5F66 poke=0x40200024:0x6469
// PON_TEST: args=0x40000100,str:S_Head|f_llid|_root|x|s_head|F_LLID ret=int use=skel seeds=96
PON_FUNC(0x0006922F) s32 Sk_FindBone(SkModel* model, const char* name) {
    for (s32 i = 0; i < model->def->numBones; i++) {
        if (_stricmp(*(const char**)((u8*)model->def + 0x14 + i * 0x7C), name) == 0)
            return i;
    }
    return -1;
}

// For a head skeleton (it has "S_Head"), the indices of the face bones.
// PON_TEST: args=ptr ret=void stub=0x0006922F:{-1|0|3|7|-1}
PON_FUNC(0x0006926A) void Sk_FindFaceBones(SkModel* model) {
    if (Sk_FindBone(model, "S_Head") == -1 || g_skFaceBoneNames[0] == NULL)
        return;
    for (s32 i = 0; g_skFaceBoneNames[i] != NULL; i++)
        g_skFaceBones[i] = Sk_FindBone(model, g_skFaceBoneNames[i]);
}

// ==== target search ===============================================================================
// Up to `maxCount` (at most 3 in every caller) other characters within
// `radius` of `pos` in the XZ plane, sorted by distance, whose height above
// pos (in units of their height) lies in [minHeight, maxHeight], that are not
// in a state >= maxState, flagged 0x200 (unless includeFlagged) or of a
// related faction (unless anyFaction). Returns how many were stored; 1 at
// once when `wanted` qualifies (stored alone) or when `out` is NULL.
// Fixture "targets": gamepointers 0x4A000000 with three actors (0x4B000000,
// 0x4B001000, 0x4B002000) whose AIs are 0x4C000000.. (positions/heights below);
// the searching AI is this (its actor 0x4B003000 with brain 0x4B803000).
// PON_FIXTURE targets: poke=0x002EEC54:0x4A000000 poke=0x4A00014C:{0x4B000000|0x4B000000|0x4B000000|0x4B000000|0}
// PON_FIXTURE targets: poke=0x4F00051C:0x4B003000 poke=0x4B00316C:{0x4B803000|0x4B803000|0x4B803000|0} poke=0x4B80305C:0x4B903000
// PON_FIXTURE targets: poke=0x4B000080:{0x4B001000|0x4B001000|0x4B001000|0} poke=0x4B001080:{0x4B002000|0x4B002000|0} poke=0x4B002080:0
// PON_FIXTURE targets: poke=0x4B000144:0x4B800000 poke=0x4B001144:0x4B801000 poke=0x4B002144:0x4B802000
// PON_FIXTURE targets: poke=0x4B800028:{10|10|10|10|10|9} poke=0x4B80002C:{1|1|1|1|1|0xE1}
// PON_FIXTURE targets: poke=0x4B801028:{10|10|10|10|10|3} poke=0x4B80102C:{0|0|0|0|0xE1}
// PON_FIXTURE targets: poke=0x4B802028:10 poke=0x4B80202C:{5|5|5|5|0xE1}
// PON_FIXTURE targets: poke=0x4B00016C:{0x4B810000|0x4B810000|0x4B810000|0x4B810000|0} poke=0x4B81005C:0x4B910000
// PON_FIXTURE targets: poke=0x4B00116C:0x4B811000 poke=0x4B81105C:0x4B911000 poke=0x4B00216C:0x4B812000 poke=0x4B81205C:0x4B912000
// PON_FIXTURE targets: poke=0x4B000088:{0x20000000|0x20000000|0x20000000|0x20000000|0} poke=0x4B001088:{0x20000000|0x20000000|0x20000000|0x10}
// PON_FIXTURE targets: poke=0x4B002088:0x20000000
// PON_FIXTURE targets: poke=0x4B000178:{0x4C000000|0x4C000000|0x4C000000|0x4C000000|0x4F000100|0} poke=0x4B001178:{0x4C001000|0x4C001000|0x4C001000|0}
// PON_FIXTURE targets: poke=0x4B002178:0x4C002000
// PON_FIXTURE targets: poke=0x4C00041C:0x4B000000 poke=0x4C00141C:{0x4B001000|0x4B001000|0x4B001000|0x4B002000} poke=0x4C00241C:0x4B002000
// PON_FIXTURE targets: poke=0x4C0005D4:{0|0|0|0x200} poke=0x4C0015D4:{0|0|0|0x200} poke=0x4C0025D4:0
// PON_FIXTURE targets: poke=0x4C000694:{0|0|0|5|20} poke=0x4C001694:{0|0|9|10} poke=0x4C002694:0
// PON_FIXTURE targets: poke=0x4C0005F4:{0x42C80000|0x42C80000|0x3F800000|0} poke=0x4C0015F4:{0x42C80000|0x42C80000|0x40000000} poke=0x4C0025F4:0x42C80000
// PON_FIXTURE targets: poke=0x4C000070:{0x41200000|0x41200000|0x40A00000|0x42C80000|0x7FC00000} poke=0x4C000074:{0|0|0|0x42C80000} poke=0x4C000078:{0x41200000|0|0x40A00000}
// PON_FIXTURE targets: poke=0x4C001070:{0x41A00000|0x41200000|0x40A00000} poke=0x4C001074:0 poke=0x4C001078:{0|0x41200000|0x41A00000|0x40A00000}
// PON_FIXTURE targets: poke=0x4C002070:{0x40A00000|0x41200000|0x40000000} poke=0x4C002074:{0|0|0|0xC2C80000} poke=0x4C002078:{0x40A00000|0|0x41200000}
// PON_FIXTURE targets: poke=0x40000100:0 poke=0x40000104:{0|0|0x42480000} poke=0x40000108:0
// PON_TEST: conv=thiscall args=0x40000100,{0x41F00000|0x41F00000|0x42C80000|0x41200000|0},{10|10|0},{0xC1200000|0},{0x43340000|0x3F800000},{3|2|3|1},{0|1},{1|1|0},{0x40500000|0x40500000|0x40500000|0},{0|0|0|0x4C001000}
// PON_TEST: ret=int use=targets seeds=768 stub=0x0009C298:{0|0|1}
PON_FUNC(0x000692AC) s32 __thiscall SkAI_FindActorsInRange(SkAI* self, const Vec3* pos, f32 radius, s32 maxState,
                                                            f32 minHeight, f32 maxHeight, s32 maxCount,
                                                            u8 includeFlagged, u8 anyFaction, SkAI** out,
                                                            SkAI* wanted) {
    s32 count = 0;
    f32 dist[3];
    if (self->actor->brain == NULL)
        return 0;
    for (SkActor* actor = g_skGamePointers_002EEC54->actors; actor != NULL; actor = actor->next) {
        SkAI* ai = actor->ai;
        if (actor->typeInfo->m_28 != 10 || actor->typeInfo->m_2C == 0xE1)
            continue;
        if (!anyFaction) {
            if (actor->brain == NULL)
                continue;
            if (self->actor->brain->faction->Check_0009C298(actor->brain->faction))
                continue;
        }
        if (!(actor->flags88 & 0x20000000) || ai == NULL || ai == self)
            continue;
        if (ai->actor->typeInfo->m_28 != 10 || ai->actor->typeInfo->m_2C == 0xE1)
            continue;
        if (!includeFlagged && (ai->flags5D4 & 0x200))
            continue;
        if (ai->m_694 != 0 && ai->m_694 >= maxState)
            continue;
        f32 h = (pos->y - ai->pos.y) / ai->height;
        if (minHeight > h || h > maxHeight)
            continue;
        f32 dx = ai->pos.x - pos->x;
        f32 dz = ai->pos.z - pos->z;
        f32 d2 = dz * dz + dx * dx;
        if (d2 > radius * radius)
            continue;
        if (wanted == ai) {
            *out = ai;
            return 1;
        }
        s32 i;
        for (i = 0; i < count; i++) {
            if (dist[i] > d2)
                break;
        }
        if (i < count) {
            if (count == maxCount)
                count--;
            for (s32 j = count - 1; j >= i; j--) {
                dist[j + 1] = dist[j];
                out[j + 1] = out[j];
            }
        }
        if (i < maxCount) {
            dist[i] = d2;
            if (out == NULL)
                return 1;
            count++;
            out[i] = ai;
        }
    }
    return count;
}

// Whether `other` is the player's AI or one of self's actor's chain (+0x84).
// PON_TEST: conv=thiscall args={0x4C000000|0x4C001000|0x4C002000|0x4F000100} ret=bool seeds=128
// PON_TEST: poke=0x002EEC54:0x4A000000 poke=0x4A000144:0x4B009000 poke=0x4B009178:{0x4C009000|0x4C000000|0x4F000100}
// PON_TEST: poke=0x4F00051C:0x4B003000 poke=0x4B003084:{0x4B000000|0x4B001000|0} poke=0x4B000084:{0x4B001000|0}
// PON_TEST: poke=0x4B001084:{0x4B002000|0} poke=0x4B002084:0 poke=0x4C00041C:0x4B000000 poke=0x4C00141C:0x4B001000
// PON_TEST: poke=0x4C00241C:{0x4B002000|0x4B005000}
PON_FUNC(0x000694BB) bool __thiscall SkAI_IsLinkedTo(SkAI* self, SkAI* other) {
    SkAI* player = g_skGamePointers_002EEC54->playerActor->ai;
    if (other == player)
        return true;
    if (self == player)
        return false;
    for (SkActor* a = self->actor->m_84; a != NULL; a = a->m_84) {
        if (a == other->actor)
            return true;
    }
    return false;
}

// Formats a message and prints "AnimEd Error: %s" through the debug output.
// PON_TEST: args=str:bad %d|x,int,int ret=void
PON_FUNC(0x00069505) void AnimEdError(const char* format, ...) {
    char text[512];
    __builtin_va_list args;
    __builtin_va_start(args, format);
    vsprintf(text, format, (char*)args);
    Sk_DebugPrintf_00156F2E("AnimEd Error: %s\n", text);
    __builtin_va_end(args);
}

// A category (0-11) of a type byte; 0 for the types not listed.
// PON_TEST: args={7|9|0x1E|0x28|0x1D|0xE9|0x29|0x3D|0x2B|0x47|0x71|0x100|0|0xFE|0xFC|0x5D|0xFD|0x255|0x355} ret=int seeds=128
PON_FUNC(0x00069537) s32 Sk_TypeCategory(u32 type) {
    switch ((u8)type) {
    case 0x1E: case 0x2A: case 0x33: case 0x34: case 0x3E: case 0x4F: case 0x52: case 0x53:
    case 0x54: case 0x5B: case 0x5D: case 0x60: case 0x6A: case 0x6B: case 0x9C: case 0x9D:
    case 0xB7: case 0xB8: case 0xBA: case 0xBB: case 0xEA: case 0xFC:
        return 1;
    case 0x28: case 0x30: case 0x67: case 0x72: case 0xDD: case 0xE0: case 0xE1: case 0xE2:
    case 0xE3: case 0xE4: case 0xE5: case 0xF6: case 0xFB:
        return 2;
    case 0x1D: case 0x39: case 0x4E: case 0x56: case 0x58: case 0x59: case 0xC6:
        return 3;
    case 0xE9: case 0xFD:
        return 4;
    case 0x29: case 0x50:
        return 5;
    case 0x3D:
        return 6;
    case 0x2B:
        return 7;
    case 0x47: case 0x48: case 0x55:
        return 8;
    case 0x71:
        return 11;
    default:
        return 0;
    }
}

// PON_TEST: args=str:a.asb,{0|1|0x101} ret=ptr
PON_FUNC(0x000696A2) void* Sk_LoadFile(const char* name, s32 a2) {
    return SkFile_Incbin_001576CD(name, 1, a2);
}

// PON_TEST: args={0|-1|0x7FFF|0x8000|0x80000000|5} ret=bool
PON_FUNC(0x000696B5) bool Sk_IsBadId(s32 id) {
    return id >= 0x8000 || id < 0;
}

// ==== damage ======================================================================================
PON_REF(0x000AF083, &SkActor::IsPlayer_000AF083);
PON_REF(0x000AF515, &SkActor::Fn_000AF515);
PON_REF(0x000B0F7D, &SkActor::Fn_000B0F7D);
PON_REF(0x000B2046, &SkActor::Fn_000B2046);
PON_REF(0x000B4C89, &SkActor::SetHealth_000B4C89);
PON_REF(0x000B3F36, &SkActor::SubtractHealth_000B3F36);
PON_REF(0x0005D31A, &SkFightAI::GetMoveParams_0005D31A);

// The player state (CSX3Player, SX3Player.cpp; *0x002CF220).
struct SkPlayer {
    bool IsFlag94Set_00047DAB(s32 bit);
    void HandleCharacterHurt_000488AC(SkActor* hurt, SkActor* by, s32 damage);
};
PON_REF(0x00047DAB, &SkPlayer::IsFlag94Set_00047DAB);
PON_REF(0x000488AC, &SkPlayer::HandleCharacterHurt_000488AC);
extern SkPlayer* g_skPlayer_002CF220;
PON_REF(0x002CF220, &g_skPlayer_002CF220);

extern SkDebugSettings* g_skDebugSettings_002EF594;
PON_REF(0x002EF594, &g_skDebugSettings_002EF594);

// The RIM run-time (rimRunTime.cpp, the object at 0x0030F7B4).
struct SkRimRunTime {
    void AddActorRim_0012CC6A(s32 id, SkActor* actor, s32 param);
};
PON_REF(0x0012CC6A, &SkRimRunTime::AddActorRim_0012CC6A);
extern SkRimRunTime g_skRimRunTime_0030F7B4;
PON_REF(0x0030F7B4, &g_skRimRunTime_0030F7B4);

// The attacker's stat 5 scaled by its fight AI's +0x6A (WeaponScript.cpp).
x87 Sk_WS_Stat5Scaled_0002E237(SkActor* actor);
PON_REF(0x0002E237, &Sk_WS_Stat5Scaled_0002E237);

// The damage of `move` (FightAI::GetMoveParams) times `scale` + 0.001 and the
// brain's stat 1; for the player also the move's two other values (applied
// to the actor, the second also as health while player flag 0x2F is set).
// `kind` receives GetMoveParams' result.
// PON_FIXTURE mdmg: poke=0x4F000964:{0x4D000000|0x4D000000|0} poke=0x4F00051C:0x4B000000 poke=0x4B00016C:0x4B800000
// PON_FIXTURE mdmg: poke=0x002CF220:0x40D00000
// PON_TEST: conv=thiscall args=int,{0x3F800000|0x40000000|0xBF800000|0x3DCCCCCD},{0x40100000|0} ret=float use=mdmg seeds=128
// PON_TEST: stub=0x000AF083:{0|1|0x100} out=0x0005D31A:1:{0x40000000|0x3F000000|0x3DCCCCCD|0x3EAAAAAB} out=0x0005D31A:2:{0|0x40000000|0xBF800000}
// PON_TEST: out=0x0005D31A:3:{0|0x3F800000|0xC0000000} stub=0x00021E6B:f{1|0.5|3|0.3|0.7} stub=0x00047DAB:{0|1}
PON_FUNC(0x000696CB) f32 __thiscall SkAI_MoveDamage(SkAI* self, s32 move, f32 scale, s32* kind) {
    scale = scale + 0.001f;
    if (self == NULL || self->fightAI == NULL)
        return 0.0f;
    u8 player = self->actor->IsPlayer_000AF083();
    f32 damage = 0.0f;
    f32 b = 0.0f;
    f32 c = 0.0f;
    s32 result = self->fightAI->GetMoveParams_0005D31A(move, &damage, &b, &c, player);
    f32 stat = (f32)Sk_BrainGetStat_00021E6B(self->actor->brain, 1);
    if (kind != NULL)
        *kind = result;
    c = c * scale;
    b = b * scale;
    damage = damage * scale * stat;
    if (player) {
        if (b > 0.0f)
            self->actor->Fn_000B0F7D(b);
        if (c > 0.0f) {
            self->actor->Fn_000B2046(c);
            if (g_skPlayer_002CF220->IsFlag94Set_00047DAB(0x2F))
                self->actor->SetHealth_000B4C89(c);
        }
    }
    return damage;
}

// Applies a hit of `damage` from `attacker` (may be NULL) with `move`:
// cheats, the attacker's damage reduction stat (1 - v), blocks (moves
// 0x38/0x3B), the health, the hit animation, death (+0x5F0) and the stun
// built up from the damage (fight AI +0x428 against stat 0x19 * +0x84; a
// stun of stat 0xC * +0x7F * 2 starts RIM 0x70F03909). Returns the damage.
// Fixture "hit": this (actor 0x4B000000, fight AI 0x4D000000), attacker
// 0x40100000 (actor 0x4B100000), gamepointers 0x4A000000, debug settings
// 0x4A100000, the player state 0x40D00000.
// PON_FIXTURE hit: poke=0x4F00051C:0x4B000000 poke=0x4B00016C:0x4B800000 poke=0x002EEC54:0x4A000000
// PON_FIXTURE hit: poke=0x002EF594:0x4A100000 poke=0x002CF220:0x40D00000 poke=0x4A000144:0x4B900000
// PON_FIXTURE hit: poke=0x4A100314:{0|4|4} poke=0x4A00044C:{0x10000|0x30000|0} poke=0x4A1000B0:{0|0|0|1}
// PON_FIXTURE hit: poke=0x4A1000D4:{0|0|0|1} poke=0x4A1002C8:{0|0|1}
// PON_FIXTURE hit: poke=0x4F000964:{0x4D000000|0x4D000000|0x4D000000|0|0xFFFFFFF0}
// PON_FIXTURE hit: poke=0x4010051C:{0x4B100000|0x4B100000|0} poke=0x4B100420:{0|0x4B200000|0x4B200000}
// PON_FIXTURE hit: poke=0x4B200088:{0|0|4} poke=0x4B20043C:{0x4B300000|0x4B300000|0} poke=0x4B30012C:{1|1|0}
// PON_FIXTURE hit: poke=0x4F000968:{0x38|0x3B|0} poke=0x4F00096C:{0x42B40000|0x42B40001|0}
// PON_FIXTURE hit: poke=0x4B000088:{0|0|0x40} poke=0x401007D4:{0x4C100000|0x4C100000|0} poke=0x4F0007D4:{0x4C200000|0}
// PON_FIXTURE hit: poke=0x4C100034:0x4C300000 poke=0x4C200034:0x4C300010 poke=0x4C300000:0x00070000 poke=0x4C300010:0xFFFE0000
// PON_FIXTURE hit: poke=0x4C100054:{0x41200000|0x40400000} poke=0x4C200054:0x3F800000
// PON_FIXTURE hit: poke=0x4B0003C0:{0x42C80000|0x42C80000|0x42C80000|0x3C23D70A|0x3C23D70B|0}
// PON_FIXTURE hit: poke=0x4D0003AC:{0|4|5} poke=0x4F0003B8:{0|0|0|0x3F800000|0x7FC00000}
// PON_FIXTURE hit: poke=0x4D000428:{0|50|99|0x7FFFFFF0} poke=0x4D000084:{100|1|0x7FFF} poke=0x4D00007F:{0|5|0xFFFFFFFF}
// PON_FIXTURE hit: poke=0x4F0005F0:0x7C000000
// PON_TEST: conv=thiscall args={0x41200000|0x42C80000|0x3F800000|0},{0x40100000|0x40100000|0},{0x38|0x3B|5} ret=float
// PON_TEST: use=hit seeds=768 stub=0x000AF083:{0|0|1} stub=0x00047DAB:{0|0|1} stub=0x000AF515:{0|1}
// PON_TEST: stub=0x0002E237:f{0.5|0|-1|1} stub=0x000691FA:f{0.25|0|2} stub=0x00021E6B:f{1|0.5|2|0}
PON_FUNC(0x000697FE) f32 __thiscall SkAI_TakeHit(SkAI* self, f32 damage, SkAI* attacker, s32 move) {
    if (self->actor->IsPlayer_000AF083()) {
        if (g_skDebugSettings_002EF594->levelType == 4) {
            SkGamePointers* gp = g_skGamePointers_002EEC54;
            u32 flags = gp->rimFlags;
            if ((flags & 0x10000) && !(flags & 0x20000))
                gp->m_45C++;
        }
        self->actor->wasHit = 1;
        if (g_skDebugSettings_002EF594->m_0B0 != 0)
            return damage;
        if (g_skPlayer_002CF220->IsFlag94Set_00047DAB(0x2E))
            return damage;
    } else {
        if (attacker != NULL && attacker->actor != NULL)
            g_skPlayer_002CF220->HandleCharacterHurt_000488AC(self->actor, attacker->actor, (s32)damage);
        if (g_skDebugSettings_002EF594->m_0D4 != 0)
            return damage;
        if (g_skDebugSettings_002EF594->m_2C8 != 0 &&
            g_skGamePointers_002EEC54->playerActor->Fn_000AF515(self->actor))
            return damage;
    }
    self->actor->wasHit = 1;
    SkFightAI* fightAI = self->fightAI;
    // The original also tests the address of the fight AI's merged mood (+0x10).
    if (fightAI == NULL || (u32)fightAI + 0x10 == 0)
        return damage;
    if (attacker != NULL) {
        attacker->actor->wasHit = 1;
        SkActorLink* link = attacker->actor->link;
        f32 reduction;
        if (link != NULL && !(link->flags88 & 4) && link->m_43C != NULL && link->m_43C->m_12C != 0) {
            ((u8*)&attacker->actor->link->flags88)[2] |= 0x40;
            reduction = (f32)Sk_WS_Stat5Scaled_0002E237(self->actor);
        } else {
            reduction = (f32)Sk_ActorStat3Scaled(self->actor);
        }
        if (reduction > 0.0f)
            damage = (1.0f - reduction) * damage;
    }
    if ((move == 0x38 || move == 0x3B) && self->m_868 == move && 90.0f >= self->m_86C)
        damage = 0.0f;
    if (!(self->actor->flags88 & 0x40))
        self->actor->SubtractHealth_000B3F36(damage);
    SkAnimState* anim = attacker != NULL ? attacker->anim : self->anim;
    self->hitAnim = anim != NULL ? anim->ref->id : 0;
    self->hitFrame = anim != NULL ? (s32)anim->frame : 0;
    if (0.0099999998f >= self->actor->health) {
        self->m_5F0(100, self, 0);
        return damage;
    }
    fightAI = self->fightAI;
    if (fightAI == NULL)
        return damage;
    if (fightAI->flags3AC & 4)
        fightAI->flags3AC &= ~4u;
    if (self->stunTime > 0.0f) {
        self->stunTime = 0.0f;
        fightAI->damageTaken = 0;
        return damage;
    }
    fightAI->damageTaken += (s32)damage;
    SkFightAI* f = self->fightAI;
    SkActor* actor = self->actor;
    f32 taken = (f32)f->damageTaken;
    x87 threshold = Sk_BrainGetStat_00021E6B(actor->brain, 0x19) * (x87)(s32)f->m_84;
    if ((x87)taken < threshold)
        return damage;
    self->flags5D4 |= 0x400;
    u8 wasStunned = self->stunTime > 0.0f;
    f32 stun = (f32)(Sk_BrainGetStat_00021E6B(actor->brain, 0xC) * (x87)(s32)f->m_7F * 2);
    self->stunTime = stun;
    if (!wasStunned && stun > 0.0f)
        g_skRimRunTime_0030F7B4.AddActorRim_0012CC6A(0x70F03909, actor, -1);
    self->fightAI->damageTaken = 0;
    return damage;
}

// ==== action scripts ===============================================================================
// Relocates a loaded action script in place: walks the 32-bit command words
// (opcode in the top 5 bits, sub-opcode in bits 16-22), skips each command's
// operands and adds `dataBase` / `scriptBase` to its non-zero pointer
// operands. Sub-op 0x45 of opcode 0x58 continues at its (relocated) target;
// the word before a target is set to -1, so a block is relocated once.
// Opcode 0 ends the script. Fixture "script": random command words.
// PON_FIXTURE script: poke=0x40100000:{0x0|0x8000000|0x10000000|0x48000000|0x50000000|0x58070000|0x581B0000|0x58450000|0x586D0000|0x58010000|0x581F0000|0x60060000|0x60240000|0x603F0000|0x60730000|0x60500000|0x60440000|0x60410000|0x40100100|0x18000000|0x20000000|0x38000000|0x28000000|0x30000000|0x580A0000|0x58110000|0x58120000|0x581D0000|0x60250000|0x606E0000|0x60230000|0x58080000}
// PON_FIXTURE script: poke=0x40100004:{0x681E0029|0x682C0071|0x68300029|0x68130000|0x68160000|0x682B0000|0x68640000|0x687C0000|0x68000000|0x68330000|0x68590000|0x68610000|0x78000000|0x88000000|0x90000000|0xA0000000|0xB0000000|0xB8000000|0xC0000000|0xC8000000|0xF8000000|0xE0000000|0x40100040|0x98000000|0xA8000000|0xD0000000|0x682F0000|0x68340000|0x68380000|0x68580000|0x687D0000|0x68140000|0x80000000|0xF0000000|0xD8000000|0xE8000000}
// PON_FIXTURE script: poke=0x40100008:{0x0|0x8000000|0x10000000|0x48000000|0x50000000|0x58070000|0x581B0000|0x58450000|0x586D0000|0x58010000|0x581F0000|0x60060000|0x60240000|0x603F0000|0x60730000|0x60500000|0x60440000|0x60410000|0x40100100|0x18000000|0x20000000|0x38000000|0x28000000|0x30000000|0x580A0000|0x58110000|0x58120000|0x581D0000|0x60250000|0x606E0000|0x60230000|0x58080000}
// PON_FIXTURE script: poke=0x4010000C:{0x681E0029|0x682C0071|0x68300029|0x68130000|0x68160000|0x682B0000|0x68640000|0x687C0000|0x68000000|0x68330000|0x68590000|0x68610000|0x78000000|0x88000000|0x90000000|0xA0000000|0xB0000000|0xB8000000|0xC0000000|0xC8000000|0xF8000000|0xE0000000|0x40100040|0x98000000|0xA8000000|0xD0000000|0x682F0000|0x68340000|0x68380000|0x68580000|0x687D0000|0x68140000|0x80000000|0xF0000000|0xD8000000|0xE8000000}
// PON_FIXTURE script: poke=0x40100010:{0x0|0x8000000|0x10000000|0x48000000|0x50000000|0x58070000|0x581B0000|0x58450000|0x586D0000|0x58010000|0x581F0000|0x60060000|0x60240000|0x603F0000|0x60730000|0x60500000|0x60440000|0x60410000|0x40100100|0x18000000|0x20000000|0x38000000|0x28000000|0x30000000|0x580A0000|0x58110000|0x58120000|0x581D0000|0x60250000|0x606E0000|0x60230000|0x58080000}
// PON_FIXTURE script: poke=0x40100014:{0x681E0029|0x682C0071|0x68300029|0x68130000|0x68160000|0x682B0000|0x68640000|0x687C0000|0x68000000|0x68330000|0x68590000|0x68610000|0x78000000|0x88000000|0x90000000|0xA0000000|0xB0000000|0xB8000000|0xC0000000|0xC8000000|0xF8000000|0xE0000000|0x40100040|0x98000000|0xA8000000|0xD0000000|0x682F0000|0x68340000|0x68380000|0x68580000|0x687D0000|0x68140000|0x80000000|0xF0000000|0xD8000000|0xE8000000}
// PON_FIXTURE script: poke=0x40100018:{0x0|0x8000000|0x10000000|0x48000000|0x50000000|0x58070000|0x581B0000|0x58450000|0x586D0000|0x58010000|0x581F0000|0x60060000|0x60240000|0x603F0000|0x60730000|0x60500000|0x60440000|0x60410000|0x40100100|0x18000000|0x20000000|0x38000000|0x28000000|0x30000000|0x580A0000|0x58110000|0x58120000|0x581D0000|0x60250000|0x606E0000|0x60230000|0x58080000}
// PON_FIXTURE script: poke=0x4010001C:{0x681E0029|0x682C0071|0x68300029|0x68130000|0x68160000|0x682B0000|0x68640000|0x687C0000|0x68000000|0x68330000|0x68590000|0x68610000|0x78000000|0x88000000|0x90000000|0xA0000000|0xB0000000|0xB8000000|0xC0000000|0xC8000000|0xF8000000|0xE0000000|0x40100040|0x98000000|0xA8000000|0xD0000000|0x682F0000|0x68340000|0x68380000|0x68580000|0x687D0000|0x68140000|0x80000000|0xF0000000|0xD8000000|0xE8000000}
// PON_FIXTURE script: poke=0x40100020:{0x0|0x8000000|0x10000000|0x48000000|0x50000000|0x58070000|0x581B0000|0x58450000|0x586D0000|0x58010000|0x581F0000|0x60060000|0x60240000|0x603F0000|0x60730000|0x60500000|0x60440000|0x60410000|0x40100100|0x18000000|0x20000000|0x38000000|0x28000000|0x30000000|0x580A0000|0x58110000|0x58120000|0x581D0000|0x60250000|0x606E0000|0x60230000|0x58080000}
// PON_FIXTURE script: poke=0x40100024:{0x681E0029|0x682C0071|0x68300029|0x68130000|0x68160000|0x682B0000|0x68640000|0x687C0000|0x68000000|0x68330000|0x68590000|0x68610000|0x78000000|0x88000000|0x90000000|0xA0000000|0xB0000000|0xB8000000|0xC0000000|0xC8000000|0xF8000000|0xE0000000|0x40100040|0x98000000|0xA8000000|0xD0000000|0x682F0000|0x68340000|0x68380000|0x68580000|0x687D0000|0x68140000|0x80000000|0xF0000000|0xD8000000|0xE8000000}
// PON_FIXTURE script: poke=0x40100028:{0x0|0x8000000|0x10000000|0x48000000|0x50000000|0x58070000|0x581B0000|0x58450000|0x586D0000|0x58010000|0x581F0000|0x60060000|0x60240000|0x603F0000|0x60730000|0x60500000|0x60440000|0x60410000|0x40100100|0x18000000|0x20000000|0x38000000|0x28000000|0x30000000|0x580A0000|0x58110000|0x58120000|0x581D0000|0x60250000|0x606E0000|0x60230000|0x58080000}
// PON_FIXTURE script: poke=0x4010002C:{0x681E0029|0x682C0071|0x68300029|0x68130000|0x68160000|0x682B0000|0x68640000|0x687C0000|0x68000000|0x68330000|0x68590000|0x68610000|0x78000000|0x88000000|0x90000000|0xA0000000|0xB0000000|0xB8000000|0xC0000000|0xC8000000|0xF8000000|0xE0000000|0x40100040|0x98000000|0xA8000000|0xD0000000|0x682F0000|0x68340000|0x68380000|0x68580000|0x687D0000|0x68140000|0x80000000|0xF0000000|0xD8000000|0xE8000000}
// PON_FIXTURE script: poke=0x40100030:{0x0|0x8000000|0x10000000|0x48000000|0x50000000|0x58070000|0x581B0000|0x58450000|0x586D0000|0x58010000|0x581F0000|0x60060000|0x60240000|0x603F0000|0x60730000|0x60500000|0x60440000|0x60410000|0x40100100|0x18000000|0x20000000|0x38000000|0x28000000|0x30000000|0x580A0000|0x58110000|0x58120000|0x581D0000|0x60250000|0x606E0000|0x60230000|0x58080000}
// PON_FIXTURE script: poke=0x40100034:{0x681E0029|0x682C0071|0x68300029|0x68130000|0x68160000|0x682B0000|0x68640000|0x687C0000|0x68000000|0x68330000|0x68590000|0x68610000|0x78000000|0x88000000|0x90000000|0xA0000000|0xB0000000|0xB8000000|0xC0000000|0xC8000000|0xF8000000|0xE0000000|0x40100040|0x98000000|0xA8000000|0xD0000000|0x682F0000|0x68340000|0x68380000|0x68580000|0x687D0000|0x68140000|0x80000000|0xF0000000|0xD8000000|0xE8000000}
// PON_FIXTURE script: poke=0x40100038:{0x0|0x8000000|0x10000000|0x48000000|0x50000000|0x58070000|0x581B0000|0x58450000|0x586D0000|0x58010000|0x581F0000|0x60060000|0x60240000|0x603F0000|0x60730000|0x60500000|0x60440000|0x60410000|0x40100100|0x18000000|0x20000000|0x38000000|0x28000000|0x30000000|0x580A0000|0x58110000|0x58120000|0x581D0000|0x60250000|0x606E0000|0x60230000|0x58080000}
// PON_FIXTURE script: poke=0x4010003C:{0x681E0029|0x682C0071|0x68300029|0x68130000|0x68160000|0x682B0000|0x68640000|0x687C0000|0x68000000|0x68330000|0x68590000|0x68610000|0x78000000|0x88000000|0x90000000|0xA0000000|0xB0000000|0xB8000000|0xC0000000|0xC8000000|0xF8000000|0xE0000000|0x40100040|0x98000000|0xA8000000|0xD0000000|0x682F0000|0x68340000|0x68380000|0x68580000|0x687D0000|0x68140000|0x80000000|0xF0000000|0xD8000000|0xE8000000}
// PON_FIXTURE script: poke=0x40100040:{0x0|0x8000000|0x10000000|0x48000000|0x50000000|0x58070000|0x581B0000|0x58450000|0x586D0000|0x58010000|0x581F0000|0x60060000|0x60240000|0x603F0000|0x60730000|0x60500000|0x60440000|0x60410000|0x40100100|0x18000000|0x20000000|0x38000000|0x28000000|0x30000000|0x580A0000|0x58110000|0x58120000|0x581D0000|0x60250000|0x606E0000|0x60230000|0x58080000}
// PON_FIXTURE script: poke=0x40100044:{0x681E0029|0x682C0071|0x68300029|0x68130000|0x68160000|0x682B0000|0x68640000|0x687C0000|0x68000000|0x68330000|0x68590000|0x68610000|0x78000000|0x88000000|0x90000000|0xA0000000|0xB0000000|0xB8000000|0xC0000000|0xC8000000|0xF8000000|0xE0000000|0x40100040|0x98000000|0xA8000000|0xD0000000|0x682F0000|0x68340000|0x68380000|0x68580000|0x687D0000|0x68140000|0x80000000|0xF0000000|0xD8000000|0xE8000000}
// PON_FIXTURE script: poke=0x40100048:{0x0|0x8000000|0x10000000|0x48000000|0x50000000|0x58070000|0x581B0000|0x58450000|0x586D0000|0x58010000|0x581F0000|0x60060000|0x60240000|0x603F0000|0x60730000|0x60500000|0x60440000|0x60410000|0x40100100|0x18000000|0x20000000|0x38000000|0x28000000|0x30000000|0x580A0000|0x58110000|0x58120000|0x581D0000|0x60250000|0x606E0000|0x60230000|0x58080000}
// PON_FIXTURE script: poke=0x4010004C:{0x681E0029|0x682C0071|0x68300029|0x68130000|0x68160000|0x682B0000|0x68640000|0x687C0000|0x68000000|0x68330000|0x68590000|0x68610000|0x78000000|0x88000000|0x90000000|0xA0000000|0xB0000000|0xB8000000|0xC0000000|0xC8000000|0xF8000000|0xE0000000|0x40100040|0x98000000|0xA8000000|0xD0000000|0x682F0000|0x68340000|0x68380000|0x68580000|0x687D0000|0x68140000|0x80000000|0xF0000000|0xD8000000|0xE8000000}
// PON_FIXTURE script: poke=0x40100050:{0x0|0x8000000|0x10000000|0x48000000|0x50000000|0x58070000|0x581B0000|0x58450000|0x586D0000|0x58010000|0x581F0000|0x60060000|0x60240000|0x603F0000|0x60730000|0x60500000|0x60440000|0x60410000|0x40100100|0x18000000|0x20000000|0x38000000|0x28000000|0x30000000|0x580A0000|0x58110000|0x58120000|0x581D0000|0x60250000|0x606E0000|0x60230000|0x58080000}
// PON_FIXTURE script: poke=0x40100054:{0x681E0029|0x682C0071|0x68300029|0x68130000|0x68160000|0x682B0000|0x68640000|0x687C0000|0x68000000|0x68330000|0x68590000|0x68610000|0x78000000|0x88000000|0x90000000|0xA0000000|0xB0000000|0xB8000000|0xC0000000|0xC8000000|0xF8000000|0xE0000000|0x40100040|0x98000000|0xA8000000|0xD0000000|0x682F0000|0x68340000|0x68380000|0x68580000|0x687D0000|0x68140000|0x80000000|0xF0000000|0xD8000000|0xE8000000}
// PON_FIXTURE script: poke=0x40100058:{0x0|0x8000000|0x10000000|0x48000000|0x50000000|0x58070000|0x581B0000|0x58450000|0x586D0000|0x58010000|0x581F0000|0x60060000|0x60240000|0x603F0000|0x60730000|0x60500000|0x60440000|0x60410000|0x40100100|0x18000000|0x20000000|0x38000000|0x28000000|0x30000000|0x580A0000|0x58110000|0x58120000|0x581D0000|0x60250000|0x606E0000|0x60230000|0x58080000}
// PON_FIXTURE script: poke=0x4010005C:{0x681E0029|0x682C0071|0x68300029|0x68130000|0x68160000|0x682B0000|0x68640000|0x687C0000|0x68000000|0x68330000|0x68590000|0x68610000|0x78000000|0x88000000|0x90000000|0xA0000000|0xB0000000|0xB8000000|0xC0000000|0xC8000000|0xF8000000|0xE0000000|0x40100040|0x98000000|0xA8000000|0xD0000000|0x682F0000|0x68340000|0x68380000|0x68580000|0x687D0000|0x68140000|0x80000000|0xF0000000|0xD8000000|0xE8000000}
// PON_FIXTURE script: poke=0x401000FC:{0|0|1} poke=0x40100100:0x58450000 poke=0x40100104:0x40100100
// PON_FIXTURE script: poke=0x4010003C:{0|0|0xFFFFFFFF|0x98000000|0xA8000000|0xD0000000|0x682F0000|0x68340000|0x68380000|0x68580000|0x687D0000|0x68140000|0x80000000|0xF0000000|0xD8000000|0xE8000000}
// PON_TEST: args={0|0|0x100},{0x40100000|0x40100000|0},{0|0x1000|0x40000000} ret=void use=script seeds=512
// PON_TEST: execute=0x00069537
PON_FUNC(0x00069B6A) void Sk_RelocateScript(u32 dataBase, u32* p, u32 scriptBase) {
    while (p != NULL) {
        u32 w = *p++;
        switch (w & 0xF8000000) {
        case 0x00000000:
            return;
        case 0x08000000: case 0x10000000: case 0x18000000: case 0x20000000: case 0x28000000:
        case 0x30000000: case 0x38000000: case 0x40000000: case 0xA0000000: case 0xA8000000:
        case 0xB8000000: case 0xC0000000: case 0xC8000000: case 0xD0000000:
            p += 1;
            break;
        case 0x48000000: case 0x78000000: case 0xF8000000:
            p += 12;
            break;
        case 0x88000000:
            if (p[16] != 0)
                p[16] += scriptBase;
            if (p[17] != 0)
                p[17] += scriptBase;
            p += 18;
            break;
        case 0x90000000: case 0x98000000:
            p += 2;
            break;
        case 0x68000000:
            switch (w & 0x7F0000) {
            case 0x1E0000:
                p += Sk_TypeCategory(w & 0xFFFF);
                break;
            case 0x2C0000: case 0x300000:
                p += Sk_TypeCategory(w & 0xFFFF) + 1;
                break;
            case 0x130000: case 0x140000: case 0x610000: case 0x7C0000: case 0x7D0000:
                p += 4;
                break;
            case 0x160000:
                p += 3;
                if (p[-1] != 0)
                    p[-1] += scriptBase;
                break;
            case 0x2B0000: case 0x2F0000: case 0x330000: case 0x340000: case 0x380000:
            case 0x580000: case 0x590000:
                p += 3;
                break;
            case 0x640000:
                p += 5;
                break;
            }
            break;
        case 0x60000000:
            switch (w & 0x7F0000) {
            case 0x060000: case 0x230000: case 0x440000:
                p += 2;
                if (p[-1] != 0)
                    p[-1] += scriptBase;
                break;
            case 0x240000: case 0x250000: case 0x410000: case 0x6E0000: case 0x730000:
                if (p[0] != 0)
                    p[0] += scriptBase;
                p += 2;
                break;
            default:
                p += 2;
                break;
            }
            break;
        case 0x58000000:
            switch (w & 0x7F0000) {
            case 0x070000: case 0x080000: case 0x0A0000: case 0x110000: case 0x120000:
            case 0x1D0000: case 0x1F0000:
                p += 1;
                if (p[-1] != 0)
                    p[-1] += scriptBase;
                break;
            case 0x1B0000: case 0x6D0000:
                if (p[0] != 0)
                    p[0] += dataBase;
                p += 1;
                break;
            case 0x450000: {
                if (p[0] != 0)
                    p[0] += dataBase;
                // Integer arithmetic: with pointer arithmetic clang would infer
                // p[0] != 0 (NULL - 1 is undefined) and drop the test above.
                u32 target = p[0];
                u32* marker = (u32*)(target - 4);
                p = (u32*)target;
                if (*marker != 0)
                    return;
                *marker = 0xFFFFFFFF;
                break;
            }
            default:
                p += 1;
                break;
            }
            break;
        default:
            break;
        }
    }
}

// ==== animation files =============================================================================
extern "C" {
char* strcpy(char* dst, const char* src);                     // 0x001FA1D0
char* strcat(char* dst, const char* src);                     // 0x001FA1E0
int sprintf(char* buffer, const char* format, ...);           // 0x001FA2C8
}

// Relocates a skeleton file (.asb): the skeleton definition (+0x4C) and its
// bone names, the tables at +0x50/+0x54/+0x5C/+0x64/+0x6C, the optional
// pointers of the +0x64 records (0x18 bytes, +0x60 of them) and the +0xBC
// records listed at +0xC0 (their +0xA word is inverted). Old files are freed.
// Fixture "asb": file at 0x40100000 (base), definition at +0x1000 (two bones),
// four +0x64 records, two +0xC0 records.
// PON_FIXTURE asb: poke=0x40100000:{0x28|0x28|0x29|0x27|0} poke=0x4010004C:0x1000 poke=0x40101000:{2|0|1}
// PON_FIXTURE asb: poke=0x40101010:0x2000 poke=0x40101014:0x3000 poke=0x40101090:0x3010
// PON_FIXTURE asb: poke=0x40100050:0x10 poke=0x40100054:{0|0x20} poke=0x4010006C:0x30 poke=0x4010005C:0x40
// PON_FIXTURE asb: poke=0x40100060:{4|1|0} poke=0x40100064:0x4000 poke=0x40104010:{0x100|0} poke=0x40104028:{0|0x200}
// PON_FIXTURE asb: poke=0x40104040:0x300 poke=0x40104058:{0x400|0}
// PON_FIXTURE asb: poke=0x401000BC:{2|1|0} poke=0x401000C0:0x5000 poke=0x40105000:0x5100 poke=0x40105004:0x5200
// PON_FIXTURE asb: poke=0x40105100:0x10 poke=0x4010510A:{0x1234|0} poke=0x40105200:0x20 poke=0x4010520A:{0xFFFF|0x8001}
// PON_TEST: args={0x40100000|0x40100000|0},str:x ret=ptr use=asb seeds=128 stub=0x0006926A:{0}
PON_FUNC(0x00069ED5) void* Sk_FixupSkeleton(void* file, const char* name) {
    if (file == NULL)
        return NULL;
    if (SK_FIELD(s32, file, 0) < 0x28) {
        operator delete(file);
        return NULL;
    }
    u32 base = (u32)file;
    SK_FIELD(u32, file, 0x4C) += base;
    SK_FIELD(u32, SK_FIELD(u8*, file, 0x4C), 0x10) += base;
    for (s32 i = 0; i < SK_FIELD(s32, SK_FIELD(u8*, file, 0x4C), 0); i++)
        SK_FIELD(u32, SK_FIELD(u8*, file, 0x4C), 0x14 + i * 0x7C) += base;
    SK_FIELD(u32, file, 0x50) += base;
    SK_FIELD(u32, file, 0x54) += base;
    SK_FIELD(u32, file, 0x6C) += base;
    SK_FIELD(u32, file, 0x5C) += base;
    SK_FIELD(u32, file, 0x64) += base;
    for (s32 i = 0; i < SK_FIELD(s32, file, 0x60); i++) {
        u32* p = &SK_FIELD(u32, SK_FIELD(u8*, file, 0x64), 0x10 + i * 0x18);
        if (*p != 0)
            *p += base;
    }
    SK_FIELD(u32, file, 0xC0) += base;
    for (s32 i = 0; i < SK_FIELD(s32, file, 0xBC); i++) {
        SK_FIELD(u8**, file, 0xC0)[i] += base;
        u8* rec = SK_FIELD(u8**, file, 0xC0)[i];
        SK_FIELD(u16, rec, 0xA) = ~SK_FIELD(u16, rec, 0xA);
        SK_FIELD(u32, SK_FIELD(u8**, file, 0xC0)[i], 0) += base;
    }
    Sk_FindFaceBones((SkModel*)file);
    return file;
}

// Relocates an action file (.ach): the action list (+0x38 count, pointers
// from +0x3C), each action's script (relocated with Sk_RelocateScript) and
// its animations (+0x27 entries of 0x10 bytes from +0x34); an animation is
// fixed once (marker 0x4921 at +0x32; versions before 0xF / 0x1D get
// defaults). Then each action's script start skips leading 0x58450000 jumps.
// Fixture "ach": file 0x40100000 with two actions (0x40102000, 0x40103000),
// animations at +0x4000/+0x5000.
// PON_FIXTURE ach: poke=0x40100000:{0x28|0x28|0x29|0x27|0x28} poke=0x40100038:{2|1|0} poke=0x4010003C:0x2000 poke=0x40100040:0x3000
// PON_FIXTURE ach: poke=0x40102030:{0x6000|0} poke=0x40102027:{0x02|0x01|0x00|0x81} poke=0x40102034:{0x4000|0}
// PON_FIXTURE ach: poke=0x40102040:{0x7000|0} poke=0x40102044:0x5000 poke=0x40102050:{0x7100|0}
// PON_FIXTURE ach: poke=0x40103030:0x6100 poke=0x40103027:1 poke=0x40103034:0x4000 poke=0x40103040:0
// PON_FIXTURE ach: poke=0x40104030:{0|0x0200} poke=0x40104032:{0|0x4921|0x4922} poke=0x4010402C:0x00FF0000
// PON_FIXTURE ach: poke=0x4010401C:0x10 poke=0x40104034:0x20 poke=0x40104038:0x30
// PON_FIXTURE ach: poke=0x40105030:{0|0x0200} poke=0x40105032:0 poke=0x4010501C:0x40 poke=0x40105034:0x50 poke=0x40105038:0x60
// PON_FIXTURE ach: poke=0x40106000:{0x58450000|0|0x10000000} poke=0x40106004:0x40106100
// PON_FIXTURE ach: poke=0x40106100:{0x58450000|0} poke=0x40106104:{0x40106200|0} poke=0x40106200:0x10000000
// The defaults for versions before 0xF / 0x1D cannot be applied: those files
// were rejected (version < 0x28) at the top, so 0x0006A03A and
// 0x0006A044-0x0006A04D never run.
// PON_TEST: args={0x40100000|0x40100000|0x40100000|0},str:x,{0x1000|0x1000|0} ret=ptr use=ach seeds=192
// PON_TEST: stub=0x00069B6A:{0} dead=0x0006A03A-0x0006A03A dead=0x0006A044-0x0006A049
PON_FUNC(0x00069F93) void* Sk_FixupActions(void* file, const char* name, u32 scriptBase) {
    if (file == NULL || scriptBase == 0)
        return NULL;
    if (SK_FIELD(s32, file, 0) < 0x28) {
        operator delete(file);
        return NULL;
    }
    u32 base = (u32)file;
    u8** actions = &SK_FIELD(u8*, file, 0x3C);
    for (s32 i = 0; i < SK_FIELD(s32, file, 0x38); i++)
        actions[i] += base;
    for (s32 i = 0; i < SK_FIELD(s32, file, 0x38); i++) {
        u8* action = actions[i];
        if (SK_FIELD(u32, action, 0x30) != 0)
            SK_FIELD(u32, action, 0x30) += base;
        Sk_RelocateScript(base, SK_FIELD(u32*, action, 0x30), scriptBase);
        for (s32 j = 0; j < SK_FIELD(s8, action, 0x27); j++) {
            u32* entry = &SK_FIELD(u32, action, 0x34 + j * 0x10);
            if (entry[0] == 0)
                continue;
            u32 other = entry[3];
            u8* anim = (u8*)(entry[0] + base);
            entry[0] = (u32)anim;
            if (other != 0)
                entry[3] = other + base;
            if (SK_FIELD(u16, anim, 0x32) == 0x4921)
                continue;
            SK_FIELD(u16, anim, 0x2E) = ~SK_FIELD(u16, anim, 0x2E);
            SK_FIELD(u16, anim, 0x32) = 0x4921;
            if (SK_FIELD(s32, file, 0) < 0xF)
                SK_FIELD(u16, anim, 0x30) = 0;
            if (SK_FIELD(s32, file, 0) < 0x1D) {
                SK_FIELD(f32, anim, 0x18) = 0.0f;
                SK_FIELD(f32, anim, 0xC) = 0.0f;
            }
            SK_FIELD(u32, anim, 0x1C) += scriptBase;
            SK_FIELD(u32, anim, 0x34) += base;
            if (!(SK_FIELD(u8, anim, 0x31) & 2))
                SK_FIELD(u32, anim, 0x38) += base;
        }
    }
    for (s32 i = 0; i < SK_FIELD(s32, file, 0x38); i++) {
        u32* script = &SK_FIELD(u32, actions[i], 0x30);
        while (*script != 0) {
            u32* cmd = (u32*)*script;
            if (cmd[0] != 0x58450000)
                break;
            *script = cmd[1];
        }
    }
    return file;
}

// Fixture "acttab": file 0x40100000 with two actions (ids 3 and 5, variants
// at +2), table 0x40200000 (slots at +0xC8).
// PON_FIXTURE acttab: poke=0x40100038:{2|1|0} poke=0x4010003C:0x40102000 poke=0x40100040:0x40103000
// PON_FIXTURE acttab: poke=0x40102000:{0x00070003|0x00010003} poke=0x40103000:{0x00020005|0x00030005}
// PON_FIXTURE acttab: poke=0x4010202C:{0x40104000|0} poke=0x4010302C:{0|0x40102000}
// PON_FIXTURE acttab: poke=0x402000D4:{7|1|0x40105000|0x40102000} poke=0x402000DC:{2|0x40103000|0x40106000|3}
// PON_FIXTURE acttab: poke=0x40105000:{0x00070003|0x00010003} poke=0x40106000:{0x00020005|0x00080005}
// PON_FIXTURE acttab: poke=0x4010502C:{0x40102000|0|0x40107000} poke=0x4010602C:{0x40103000|0|0x40107000}
// PON_FIXTURE acttab: poke=0x4010702C:{0x40102000|0x40103000|0}
// PON_TEST: args=0x40100000,0x40200000 ret=void use=acttab seeds=192 execute=0x000696B5
PON_FUNC(0x0006A0B6) void Sk_RegisterActions(void* file, void* table) {
    u8** actions = &SK_FIELD(u8*, file, 0x3C);
    for (s32 i = 0; i < SK_FIELD(s32, file, 0x38); i++) {
        u8* action = actions[i];
        u8** slot = &SK_FIELD(u8*, table, 0xC8 + SK_FIELD(s16, action, 0) * 4);
        u8* current = *slot;
        if (Sk_IsBadId((s32)current)) {
            if (SK_FIELD(u16, current, 2) != SK_FIELD(u16, action, 2))
                return;
            SK_FIELD(u8*, action, 0x2C) = current;
        } else {
            if ((s32)current != SK_FIELD(s16, action, 2))
                return;
            SK_FIELD(u8*, action, 0x2C) = NULL;
        }
        *slot = action;
    }
}

// PON_TEST: args=0x40100000,0x40200000 ret=void use=acttab seeds=192 execute=0x000696B5
PON_FUNC(0x0006A11B) void Sk_UnregisterActions(void* file, void* table) {
    u8** actions = &SK_FIELD(u8*, file, 0x3C);
    for (s32 i = 0; i < SK_FIELD(s32, file, 0x38); i++) {
        u8* action = actions[i];
        u8** slot = &SK_FIELD(u8*, table, 0xC8 + SK_FIELD(s16, action, 0) * 4);
        u8* current = *slot;
        if (current == action) {
            u8* previous = SK_FIELD(u8*, action, 0x2C);
            *slot = previous != NULL ? previous : (u8*)(s32)SK_FIELD(s16, action, 2);
        } else if (Sk_IsBadId((s32)current)) {
            for (u8* p = current; p != NULL;) {
                u8* next = SK_FIELD(u8*, p, 0x2C);
                if (next == action) {
                    SK_FIELD(u8*, p, 0x2C) = SK_FIELD(u8*, action, 0x2C);
                    break;
                }
                p = next;
            }
        }
        SK_FIELD(u8*, action, 0x2C) = NULL;
    }
}

// "<name>_40" (file version 0x28).
// PON_TEST: args=str:common\animation\neo.asb ret=ptr execute=0x001FA1D0 deref=0x000696A2:0:32
PON_FUNC(0x0006A188) void* Sk_LoadSkeleton(const char* name) {
    char path[512];
    strcpy(path, name);
    sprintf(path + strlen(path), "_%d", 0x28);
    return Sk_FixupSkeleton(Sk_LoadFile(path, 0), path);
}

// PON_TEST: args=str:common\animation\neo.ach,int ret=ptr execute=0x001FA1D0 deref=0x000696A2:0:32
PON_FUNC(0x0006A1E3) void* Sk_LoadActions(const char* name, u32 scriptBase) {
    char path[512];
    strcpy(path, name);
    sprintf(path + strlen(path), "_%d", 0x28);
    return Sk_FixupActions(Sk_LoadFile(path, 0), path, scriptBase);
}

// PON_TEST: args={0|8|0x3FF8|0x3FFF|0x4008|0x7FFF|0x0123|0xFFFF|0x12345|0x400F} ret=float
PON_FUNC(0x0006A241) f32 Sk_UnpackFloatA(u32 code) {
    s32 m = (s32)((code & 0x3FF8) << ((code & 7) * 2));
    f32 v = (f32)m * 0x1.001002p-27f;
    if (code & 0x4000)
        v = 0.0f - v;
    return v;
}

// PON_TEST: args={0|8|0x3FF8|0x3FFF|0x4008|0x7FFF|0x0123|0xFFFF|0x12345|0x400F} ret=float
PON_FUNC(0x0006A27F) f32 Sk_UnpackFloatB(u32 code) {
    s32 m = (s32)((code & 0x3FF8) << ((code & 7) * 2));
    f32 v = (f32)m * 0x1.6a20f4p-28f;
    if (code & 0x4000)
        v = 0.0f - v;
    return v;
}

// PON_TEST: args=ptr,ptr,int,{0|1|2|3|4|0x100} ret=int
PON_FUNC(0x0006A2BD) s32 Sk_DecodeRawVec3(void* out, const void* in, s32 a3, u32 format) {
    if (format & 3)
        return 0;
    memcpy(out, in, 12);
    return 12;
}

// ==== animation keys ==============================================================================
// The three stored components and the derived one (slot `idx`, sign `neg`) of
// a 14-bit packed quaternion key (formats 0 and 8).
static inline void Sk_DecodePackedQuat(f32* out, const void* in, const f32* base, f32 (*unpack)(u32)) {
    u32 x = ((const u16*)in)[0];
    u32 y = ((const u16*)in)[1];
    u32 z = ((const u16*)in)[2];
    s32 idx = ((s32)x >> 14 & 2) + ((s32)y >> 15 & 1);
    u32 neg = z & 0x8000;
    f32 a, b, c;
    x87 ua = unpack(x);
    if (base != NULL) {
        a = (f32)ua;
        b = unpack(y);
        c = unpack(z);
        switch (idx) {
        case 0:
            a = base[1] + a;
            b = base[2] + b;
            c = base[3] + c;
            break;
        case 1:
            a = base[0] + a;
            b = base[2] + b;
            c = base[3] + c;
            break;
        case 2:
            a = base[0] + a;
            b = base[1] + b;
            c = base[3] + c;
            break;
        case 3:
            a = base[0] + a;
            b = base[1] + b;
            c = base[2] + c;
            break;
        }
    } else {
        a = (f32)(ua * (x87)0.5f);
        b = (f32)((x87)unpack(y) * (x87)0.5f);
        c = (f32)((x87)unpack(z) * (x87)0.5f);
    }
    f32 w = (f32)sqrt(((1.0 - (double)a * a) - (double)b * b) - (double)c * c);
    if (neg)
        w = 0.0f - w;
    switch (idx) {
    case 0:
        out[0] = w;
        out[1] = a;
        out[2] = b;
        out[3] = c;
        break;
    case 1:
        out[0] = a;
        out[1] = w;
        out[2] = b;
        out[3] = c;
        break;
    case 2:
        out[0] = a;
        out[1] = b;
        out[2] = w;
        out[3] = c;
        break;
    case 3:
        out[0] = a;
        out[1] = b;
        out[2] = c;
        out[3] = w;
        break;
    }
}

// Fixture "qkey": the skeleton header at 0x40300000 (bone count at +4, bone
// records of 0x7C bytes with a version byte at +0x8C), keys at 0x40100000.
// PON_FIXTURE qkey: poke=0x40300004:{4|4|1} poke=0x4030008C:{0x28|0x29|0} poke=0x40300108:{0x29|0x28}
// PON_FIXTURE qkey: poke=0x40100000:{0x12345678|0x80000000|0x7FFFFFFF|0x3F000000|0x3E800000|0x00010203|0xC0001000|0x12345679|0x1234567A|0xC000C000|0x80018001|0x40000000|0x40200000|0xC0000000}
// PON_FIXTURE qkey: poke=0x40100004:{0x3F000000|0xBE800000|0x80008000|0x40400000|0xC0400000|0x7FFF4321|0x3F800000}
// PON_FIXTURE qkey: poke=0x40100008:{0x3E000000|0xBF000000|0x12340000|0x00001234|0}
// PON_FIXTURE qkey: poke=0x40200000:{0x3DCCCCCD|0} poke=0x40200004:{0x3E99999A|0xBF000000}
// PON_FIXTURE qkey: poke=0x40200008:{0x3F000000|0x3C23D70A} poke=0x4020000C:{0x3F400000|0}
// PON_TEST: args=0x40400000,0x40100000,{0x40200000|0x40200000|0},{0|4|8|0xC|0x30|0x40|0x80|0xC0|0x3C|0xFF|0x4C},{0|1|5|-1},0x40300000
// PON_TEST: ret=int use=qkey seeds=512 execute=0x0006A241,0x0006A27F
// PON_TEST: stub=0x001F91A8:f{0|0.5|1|0.7071067811865476|0.123456789} argmask=0x001F91A8:2:0 argmask=0x001F91A8:3:0
// PON_TEST: argmask=0x001F91A8:4:0 argmask=0x0006A241:1:0 argmask=0x0006A27F:1:0
// format & 0xC takes all four values, so the "unknown format" return
// (0x0006A329) cannot run.
// PON_TEST: dead=0x0006A329-0x0006A32B
PON_FUNC(0x0006A2DD) s32 Sk_DecodeQuatKey(f32* out, const void* in, const f32* base, s32 format, s32 bone,
                                           const void* skel) {
    if (bone >= SK_FIELD(s32, skel, 4))
        format >>= 4;
    else if (SK_FIELD(s8, skel, 0x8C + bone * 0x7C) > 0x28)
        format >>= 2;
    switch (format & 0xC) {
    case 0xC: {
        u32 word = *(const u32*)in;
        const f32 k = 0x1.00804p-9f;   // 1/511
        double a = (double)((s32)((word >> 2) & 0x3FF) - 0x200) * (double)k;
        double b = (double)((s32)((word >> 12) & 0x3FF) - 0x200) * (double)k;
        double c = (double)((s32)((word >> 22) & 0x3FF) - 0x200) * (double)k;
        f32 w = (f32)sqrt(((1.0 - a * a) - b * b) - c * c);
        switch (word & 3) {
        case 0:
            out[0] = w;
            out[1] = (f32)a;
            out[2] = (f32)b;
            out[3] = (f32)c;
            break;
        case 1:
            out[0] = (f32)a;
            out[1] = w;
            out[2] = (f32)b;
            out[3] = (f32)c;
            break;
        case 2:
            out[0] = (f32)a;
            out[1] = (f32)b;
            out[2] = w;
            out[3] = (f32)c;
            break;
        case 3:
            out[0] = (f32)a;
            out[1] = (f32)b;
            out[2] = (f32)c;
            out[3] = w;
            break;
        }
        return 4;
    }
    case 8:
        Sk_DecodePackedQuat(out, in, base, Sk_UnpackFloatB);
        return 6;
    case 4: {
        const f32* v = (const f32*)in;
        f32 x = v[0];
        f32 y = v[1];
        f32 z = v[2];
        s32 idx = 0;
        if (x >= 2.0f) {
            x = x - 2.0f;
            idx = 1;
        } else if (-2.0f >= x) {
            x = x + 2.0f;
            idx = 1;
        }
        if (y >= 2.0f) {
            y = y - 2.0f;
            idx |= 2;
        } else if (-2.0f >= y) {
            y = y + 2.0f;
            idx |= 2;
        }
        f32 w = (f32)sqrt(((1.0 - (double)x * x) - (double)y * y) - (double)z * z);
        switch (idx) {
        case 0:
            out[0] = x;
            out[1] = y;
            out[2] = z;
            out[3] = w;
            break;
        case 1:
            out[0] = x;
            out[1] = y;
            out[2] = w;
            out[3] = z;
            break;
        case 2:
            out[0] = x;
            out[1] = w;
            out[2] = y;
            out[3] = z;
            break;
        case 3:
            out[0] = w;
            out[1] = x;
            out[2] = y;
            out[3] = z;
            break;
        }
        return 0xC;
    }
    case 0:
        Sk_DecodePackedQuat(out, in, base, Sk_UnpackFloatA);
        return 6;
    }
    return 0;
}

// ==== paths =======================================================================================
// Fixture "path": keys at 0x40100000 (+4..+0xA), points from +0xC.
// PON_FIXTURE path: poke=0x40100004:{0x000A0000|0x00050000|0x00140000|0x000A000A|0x000F0000} poke=0x40100008:{0x001E0014|0x00320014|0x00200014|0x00140014|0x00160014}
// PON_FIXTURE path: poke=0x4010000C:{0|0x3F800000|0x7FC00000} poke=0x40100010:0x40000000 poke=0x40100014:0xBF800000
// PON_FIXTURE path: poke=0x4010001C:0x41200000 poke=0x40100020:0x3DCCCCCD poke=0x40100024:0x40A00000
// PON_FIXTURE path: poke=0x4010002C:0x41A00000 poke=0x40100030:0xC0400000 poke=0x40100034:0x3E99999A
// PON_FIXTURE path: poke=0x4010003C:0x41F00000 poke=0x40100040:0x3F000000 poke=0x40100044:0x42C80000
// PON_TEST: args=0x40100000,0x40400000,{0|0x40A00000|0x41200000|0x41700000|0x41A00000|0x41C80000|0x41F00000|0x42200000|0xC0000000|0x7FC00000|0x3F800000} ret=void use=path seeds=256
PON_FUNC(0x0006A7CA) void Sk_PathLerp(const SkPath* path, Vec3* out, f32 t) {
    const Vec3* a;
    f32 dx, dy, dz, inv;
    if ((f32)path->key[1] > t) {
        f32 d = t - (f32)path->key[0];
        a = &path->point[0].p;
        const Vec3* b = &path->point[1].p;
        dx = (b->x - a->x) * d;
        dy = (b->y - a->y) * d;
        dz = (b->z - a->z) * d;
        inv = 1.0f / (f32)(path->key[1] - path->key[0]);
    } else if (t > (f32)path->key[2]) {
        f32 d = t - (f32)path->key[2];
        a = &path->point[2].p;
        const Vec3* b = &path->point[3].p;
        dx = (b->x - a->x) * d;
        dy = (b->y - a->y) * d;
        dz = (b->z - a->z) * d;
        inv = 1.0f / (f32)(path->key[3] - path->key[2]);
        out->x = dx * inv + a->x;
        out->y = a->y + dy * inv;
        out->z = a->z + dz * inv;
        return;
    } else {
        f32 d = t - (f32)path->key[1];
        a = &path->point[1].p;
        const Vec3* b = &path->point[2].p;
        dx = (b->x - a->x) * d;
        dy = (b->y - a->y) * d;
        dz = (b->z - a->z) * d;
        inv = 1.0f / (f32)(path->key[2] - path->key[1]);
    }
    out->x = a->x + dx * inv;
    out->y = a->y + dy * inv;
    out->z = a->z + dz * inv;
}

// PON_TEST: args=0x40100000,0x40400000,{0|0x40A00000|0x41200000|0x41700000|0x41A00000|0x41C80000|0x41F00000|0x42200000|0xC0000000|0x7FC00000|0x3F800000|0x41100000|0x41300000} ret=void use=path seeds=384
PON_FUNC(0x0006A96A) void Sk_PathSpline(const SkPath* path, Vec3* out, f32 t) {
    f32 w0, w1, w2, w3;
    if ((f32)path->key[1] > t) {
        s32 k1 = path->key[1];
        f32 span = (f32)(k1 - path->key[0]);
        f32 u = (t - (f32)path->key[0]) / span;
        f32 r = span / (f32)(path->key[2] - k1);
        if (1.0f > r) {
            f32 q = r + 1.0f - 2.0f;
            u = ((((r - 1.0f) - q * 3.0f) * 0.5f + q * u) * u + 1.0f) * u;
        }
        f32 s = u * 0.5f;
        f32 c = 1.0f - s;
        f32 cs = c * s;
        w3 = 0.0f;
        w1 = cs * 4.0f;
        w2 = s * s - cs;
        w0 = c * c - cs;
    } else if (t > (f32)path->key[2]) {
        s32 k2 = path->key[2];
        f32 span = (f32)(path->key[3] - k2);
        f32 u = (t - (f32)k2) / span;
        f32 r = span / (f32)(k2 - path->key[1]);
        if (1.0f > r) {
            f32 q = r + 1.0f - 2.0f;
            u = ((((1.0f - r) - q * 3.0f) * 0.5f + q * u) * u + r) * u;
        }
        if (u > 1.0f)
            u = 1.0f;
        f32 s = (u + 1.0f) * 0.5f;
        w0 = 0.0f;
        f32 c = 1.0f - s;
        f32 cs = c * s;
        w2 = cs * 4.0f;
        w3 = s * s - cs;
        w1 = c * c - cs;
    } else {
        s32 k1 = path->key[1];
        s32 k2 = path->key[2];
        f32 span = (f32)(k2 - k1);
        f32 u = (t - (f32)k1) / span;
        f32 a = span / (f32)(k1 - path->key[0]);
        f32 b = span / (f32)(path->key[3] - k2);
        if (1.0f > a || 1.0f > b) {
            if (a > 1.0f)
                a = 1.0f;
            if (b > 1.0f)
                b = 1.0f;
            f32 q = b + a - 2.0f;
            u = ((((b - a) - q * 3.0f) * 0.5f + q * u) * u + a) * u;
        }
        f32 v = 1.0f - u;
        f32 h = v * 0.5f;
        f32 hc = h * (1.0f - h);
        f32 g = h + 0.5f;
        f32 gc = g * (1.0f - g);
        w0 = (h * h - hc) * v;
        w1 = (g * g - gc) * u + hc * 4.0f * v;
        w2 = gc * 4.0f * u + ((1.0f - h) * (1.0f - h) - hc) * v;
        w3 = ((1.0f - g) * (1.0f - g) - gc) * u;
    }
    out->x = path->point[3].p.x * w3 + path->point[2].p.x * w2 + path->point[1].p.x * w1 + path->point[0].p.x * w0;
    out->y = path->point[3].p.y * w3 + path->point[2].p.y * w2 + path->point[1].p.y * w1 + path->point[0].p.y * w0;
    out->z = path->point[3].p.z * w3 + path->point[2].p.z * w2 + path->point[1].p.z * w1 + path->point[0].p.z * w0;
}

// ==== moving the action player =====================================================================
// Fixture "chain": this AI with a chain of two (0x4C000000, 0x4C001000).
// PON_FIXTURE chain: poke=0x4F000784:{0|0|0x4C009000} poke=0x4F0006D8:{0|0x40000000}
// PON_FIXTURE chain: poke=0x4F000780:{0x4C000000|0x4C000000|0} poke=0x4C000680:{0x4C001000|0} poke=0x4C001680:0
// PON_FIXTURE chain: poke=0x4C0005D8:{0|0|0x40000000} poke=0x4C0015D8:{0|0x40000000}
// PON_FIXTURE chain: poke=0x4F000170:0x41200000 poke=0x4F000178:0xC1200000 poke=0x4F000314:0x42C80000 poke=0x4F00031C:0x3F800000
// PON_FIXTURE chain: poke=0x4C000070:0x41A00000 poke=0x4C000078:0x40400000 poke=0x4C000214:0x40000000 poke=0x4C00021C:0x3DCCCCCD
// PON_FIXTURE chain: poke=0x4C001070:0xC0A00000 poke=0x4C001078:0x40E00000 poke=0x4C001214:0x41000000 poke=0x4C00121C:0x3E99999A
// PON_TEST: conv=thiscall args={0|0x42B40000|0x3F800000|0xC1F00000|0x7FC00000|0x80000000} ret=void use=chain seeds=192
// PON_TEST: stub=0x001FA0A4:f{0|1|0.5|-0.7071067811865476|0.123456789} stub=0x001F9FF4:f{1|0|0.5|0.3}
PON_FUNC(0x0006ACDD) void __thiscall SkAI_TurnDegrees(SkAI* self, f32 degrees) {
    if (self->chainParent != NULL && !(self->flags5D8 & 0x40000000))
        return;
    if (degrees == 0.0f)
        return;
    f32 dx = self->target.x - self->pos.x;
    f32 dz = self->target.z - self->pos.z;
    Mat4_RotateRowsY(SkAI_Matrix(self), degrees);
    double radians = (double)degrees * (double)-0.017453292f;
    f32 s = (f32)sin(radians);
    f32 c = (f32)cos((double)(f32)radians);
    self->target.x = c * dx - s * dz - dx + self->target.x;
    self->target.z = c * dz + s * dx - dz + self->target.z;
    for (SkAI* a = self->chainNext; a != NULL; a = a->chainNext) {
        if (a->flags5D8 & 0x40000000)
            break;
        Vec3 p = a->pos;
        Mat4_RotateRowsY(SkAI_Matrix(a), degrees);
        a->pos = p;
        f32 tx = a->target.x - self->pos.x;
        f32 tz = a->target.z - self->pos.z;
        a->target.x = tx * c - tz * s - tx + a->target.x;
        a->target.z = tz * c + tx * s - tz + a->target.z;
        f32 px = a->pos.x - self->pos.x;
        f32 pz = a->pos.z - self->pos.z;
        a->pos.x = px * c - pz * s - px + a->pos.x;
        a->pos.z = pz * c + px * s - pz + a->pos.z;
    }
}

// PON_FIXTURE move: poke=0x4F000140:{0x3F800000|0x3F3504F3} poke=0x4F000148:{0|0xBF3504F3} poke=0x4F000160:{0|0x3F3504F3}
// PON_FIXTURE move: poke=0x4F000168:{0x3F800000|0x3E99999A} poke=0x4F0006F4:{0x42C80000|0x3DCCCCCD}
// PON_TEST: conv=thiscall args={0|0x3F800000|0xBDCCCCCD},{0x3F800000|0x40400000|0} ret=void use=chain,move seeds=192
PON_FUNC(0x0006AEF3) void __thiscall SkAI_MoveLocal(SkAI* self, f32 x, f32 z) {
    if (self->chainParent != NULL && !(self->flags5D8 & 0x40000000))
        return;
    f32 dx = (self->matrix[0] * x + self->matrix[8] * z) * self->height;
    f32 dz = (self->matrix[2] * x + self->matrix[10] * z) * self->height;
    self->target.x = self->target.x + dx;
    self->target.z = self->target.z + dz;
    self->pos.x = self->pos.x + dx;
    self->pos.z = self->pos.z + dz;
    SkAI* a = self->chainNext;
    if (a == NULL)
        return;
    do {
        a->target.x = a->target.x + dx;
        a->target.z = a->target.z + dz;
        a->pos.x = a->pos.x + dx;
        a->pos.z = a->pos.z + dz;
        a = a->chainNext;
    } while (a != NULL && !(a->flags5D8 & 0x40000000));
}

// PON_FIXTURE head: poke=0x4C009684:{0|0x4C00A000} poke=0x4C0095D8:{0|0x40000000} poke=0x4C00A684:0 poke=0x4C009680:{0x4F000100|0}
// PON_TEST: conv=thiscall args=0x40100000 ret=void use=chain,head seeds=192
// PON_TEST: poke=0x40100000:{0x3F800000|0x3DCCCCCD} poke=0x40100004:{0xC0000000|0x4CBEBC20} poke=0x40100008:{0|0x3E99999A}
PON_FUNC(0x0006AFF0) void __thiscall SkAI_MoveBy(SkAI* self, const Vec3* d) {
    SkAI* a = self;
    while (a->chainParent != NULL) {
        if (a->flags5D8 & 0x40000000)
            break;
        a = a->chainParent;
    }
    do {
        a->target.x = a->target.x + d->x;
        a->target.y = d->y + a->target.y;
        a->target.z = d->z + a->target.z;
        a->pos.x = a->pos.x + d->x;
        a->pos.y = a->pos.y + d->y;
        a->pos.z = a->pos.z + d->z;
        a->m_73C.x = a->m_73C.x + d->x;
        a->m_73C.y = a->m_73C.y + d->y;
        a->m_73C.z = a->m_73C.z + d->z;
        a = a->chainNext;
    } while (a != NULL && !(a->flags5D8 & 0x40000000));
}

// ==== skeleton set-up and actions ==================================================================
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
// The folded empty constructor (hkVector4's) of the bone arrays' elements.
void SkEmptyCtor_000FA33B();
PON_REF(0x000FA33B, &SkEmptyCtor_000FA33B);
// Actor functions (another file): 0x000ABCAD frees the actor's buffer at
// +0x180 (platform free of the smaller of +0x180/+0x184).
void Actor_FreeBuffer_000ABCAD(SkActor* actor);
PON_REF(0x000ABCAD, &Actor_FreeBuffer_000ABCAD);
void Actor_Fn_000ABCE1(SkActor* actor);
PON_REF(0x000ABCE1, &Actor_Fn_000ABCE1);

// Hides a pointer's value from the optimiser (keeps the NULL test of `new`).
template <class T>
static inline T* SkOpaque(T* p) {
    __asm__("" : "+r"(p));
    return p;
}

// Fixture "init": this AI with actor 0x4B000000 (type 0x4B800000 -> +0x48
// 0x4B900000 -> +0x40 model 0x4BA00000), model skeleton 0x4BB00000.
// PON_FIXTURE init: poke=0x4F00051C:{0x4B000000|0x4B000000|0x4B000000|0} poke=0x4B000144:0x4B800000
// PON_FIXTURE init: poke=0x4B800048:0x4B900000 poke=0x4B900040:{0x4BA00000|0x4BA00000|0}
// PON_FIXTURE init: poke=0x4F000700:{0|0x40500000} poke=0x4F000704:{0|0x40600000} poke=0x4F0007EC:0x4BC00000
// PON_FIXTURE init: poke=0x4BC0000C:5 poke=0x4BC00010:7 poke=0x4BA00014:0x42C80000 poke=0x4BA0001C:0x4BD00000
// PON_FIXTURE init: poke=0x4BA0003C:{0x4BB00000|0x4BB00000|0} poke=0x4BB00000:{3|0|20} poke=0x4BB00004:9
// PON_FIXTURE init: poke=0x4BB00008:11 poke=0x4BB00014:0x4BE00000 poke=0x4BE00008:{2|0|5}
// PON_TEST: conv=thiscall ret=void use=init seeds=128 stub=0x00046D5B:{0x40800000|0|0x40900000}
PON_FUNC(0x0006B0B7) void __thiscall SkAI_InitSkeleton(SkAI* self) {
    SkActor* actor = self->actor;
    if (actor != NULL)
        self->model = *(SkModelData**)(SK_FIELD(u8*, actor->typeInfo, 0x48) + 0x40);
    else
        self->model = NULL;
    if (actor != NULL) {
        Actor_FreeBuffer_000ABCAD(actor);
        Actor_Fn_000ABCE1(self->actor);
    }
    if (self->boneStates != NULL)
        operator delete(self->boneStates);
    self->boneStates = NULL;
    if (self->m_604 != NULL)
        operator delete(self->m_604);
    self->m_604 = NULL;
    self->skeleton = NULL;
    self->m_608 = 6;
    self->m_850 = SK_FIELD(s32, self->m_6EC, 0x10);
    self->m_84C = SK_FIELD(s32, self->m_6EC, 0xC);
    SkModelData* model = self->model;
    if (model != NULL && model->skeleton != NULL) {
        self->skeleton = model->skeleton;
        s32 n = model->skeleton->numBones;
        void* states = SkOpaque(operator new(n * 0x30, SKELETON_CPP, 0x1EF6));
        if (states != NULL)
            VectorConstructorIterator_00011087(states, 0x30, n, (void*)&SkEmptyCtor_000FA33B);
        self->boneStates = states;
        s32 m = self->skeleton->m_14[2] * 2;
        void* entries = SkOpaque(operator new(m * 0x18, SKELETON_CPP, 0x1EF8));
        if (entries != NULL)
            VectorConstructorIterator_00011087(entries, 0x18, m, (void*)&SkEmptyCtor_000FA33B);
        self->m_604 = entries;
        self->m_850 = self->model->skeleton->m_08;
        self->m_84C = self->model->skeleton->m_04;
    }
    model = self->model;
    if (model != NULL) {
        SK_FIELD(f32, model->m_1C, 0x108) = 0.0f;
        SK_FIELD(f32, self->model->m_1C, 0x10C) = 0.0f;
        SK_FIELD(f32, self->model->m_1C, 0x110) = 0.0f;
        SK_FIELD(f32, self->model->m_1C, 0x114) = 0.0f;
        SK_FIELD(f32, self->model->m_1C, 0x118) = 0.0f;
        SK_FIELD(f32, self->model->m_1C, 0x11C) = 0.0f;
        *(u32*)&self->height = *(u32*)&self->model->height;
    } else {
        self->height = 1.0f;
    }
}

// The id of a table slot: the action's id (+2) or the id kept in the slot.
static inline s32 Sk_SlotId(u32 slot) {
    return Sk_IsBadId((s32)slot) ? *(s16*)(slot + 2) : (s32)slot;
}

// Fixture "actions": table 0x40100000 (count at +0xC4) with ids
// {2, 5, 5 (action 0x40200000), 9 (action 0x40200010), 12, 20}.
// PON_FIXTURE actions: poke=0x4F000520:0x40100000 poke=0x401000C4:{6|6|6|1|2|0|5}
// PON_FIXTURE actions: poke=0x401000C8:2 poke=0x401000CC:{5|9} poke=0x401000D0:{0x40200000|5} poke=0x401000D4:{0x40200010|9}
// PON_FIXTURE actions: poke=0x401000D8:12 poke=0x401000DC:{20|0x40200020} poke=0x40200000:0x00050000
// PON_FIXTURE actions: poke=0x40200010:0x00090001 poke=0x40200020:0x00140002
// PON_TEST: conv=thiscall args={0|2|5|9|12|20|21|1|7|-1} ret=ptr use=actions seeds=256 execute=0x000696B5
PON_FUNC(0x0006B2BF) void* __thiscall SkAI_FindAction(SkAI* self, s32 id) {
    SkActionTable* table = self->actionTable;
    s32 count = table->count;
    if (count == 0)
        return NULL;
    s32 step = count / 2 + 1;
    if (step >= count)
        step = count - 1;
    s32 lo = 0;
    while (step != 0) {
        s32 i = lo + step;
        s32 v = Sk_SlotId(table->slot[i]);
        if (v == id)
            break;
        if (v < id)
            lo = i;
        step /= 2;
    }
    while (lo != 0 && Sk_SlotId(table->slot[lo - 1]) == id)
        lo--;
    count = table->count;
    while (lo < count && id > Sk_SlotId(table->slot[lo]))
        lo++;
    if (lo < count) {
        u32 slot = table->slot[lo];
        bool isAction = Sk_IsBadId((s32)slot);
        s32 v = isAction ? *(s16*)(slot + 2) : (s32)slot;
        if (id == v)
            return isAction ? (void*)slot : NULL;
    }
    Sk_DebugPrintf_00156F2E("Hello, couldn't start action %d\n", id);
    return NULL;
}

// ==== collision points =============================================================================
// out = the AI's matrix applied to out (rows 0-2) plus its position.
static inline void Sk_TransformByAI(SkAI* self, Vec3* out, bool swapX) {
    const f32* m = self->matrix;
    f32 z = out->z;
    f32 x = m[8] * z + m[4] * out->y + (swapX ? out->x * m[0] : m[0] * out->x) + self->pos.x;
    f32 y = m[1] * out->x + m[9] * z + m[5] * out->y + self->pos.y;
    f32 zz = m[2] * out->x + m[10] * z + m[6] * out->y + self->pos.z;
    out->z = zz;
    out->x = x;
    out->y = y;
}

// Fixture "colpt": vectors of this AI at +0x214, +0x2C4, +0x2D0, +0x328,
// +0x34C, +0x754, +0x788/+0x794, matrix and position.
// PON_FIXTURE colpt: poke=0x4F000140:0x3F800000 poke=0x4F000144:0x3DCCCCCD poke=0x4F000148:0 poke=0x4F000150:0x3E99999A
// PON_FIXTURE colpt: poke=0x4F000154:0x3F800000 poke=0x4F000158:0x40400000 poke=0x4F000160:0 poke=0x4F000164:0xBF000000
// PON_FIXTURE colpt: poke=0x4F000168:0x3F800000 poke=0x4F000170:0x41200000 poke=0x4F000174:0x4CBEBC20 poke=0x4F000178:0xC1200000
// PON_FIXTURE colpt: poke=0x4F0003C4:{0x3F800000|0x40000000} poke=0x4F0003C8:0x40400000 poke=0x4F0003CC:{0|0x40800000}
// PON_FIXTURE colpt: poke=0x4F0003D0:{0x40000000|0} poke=0x4F0003D4:0x3DCCCCCD poke=0x4F0003D8:{0x3F800000|0}
// PON_FIXTURE colpt: poke=0x4F000888:{0x3F800000|0x40000000|0x7FC00000} poke=0x4F000894:{0x40000000|0x3F800000}
// PON_FIXTURE colpt: poke=0x40100000:{0x3F800000|0|0xBF800000} poke=0x40100008:{0|0x3F800000}
// PON_TEST: conv=thiscall args={0x10|0x20|0x30|0x40|0x70|0x80|0x90|0|0x50|0xA0|0x110|0x220|0x330|0x440|0x580|0x690|0x700|0x800|0x120|0x3A0|0x5FF},0x40400000,0x40100000
// PON_TEST: ret=void use=colpt seeds=384
PON_FUNC(0x0006B3C7) void __thiscall SkAI_CollisionPoint(SkAI* self, u32 mode, Vec3* out, const Vec3* dir) {
    switch (mode & 0xF0) {
    case 0x10:
        *out = SK_FIELD(Vec3, self, 0x754);
        break;
    case 0x20: {
        const Vec3* p = &SK_FIELD(Vec3, self, 0x2C4);
        ((u32*)out)[0] = ((const u32*)p)[0];
        ((u32*)out)[1] = ((const u32*)p)[1];
        out->z = p->z;
        Sk_TransformByAI(self, out, true);
        break;
    }
    case 0x30: {
        const Vec3* p = &SK_FIELD(Vec3, self, 0x2D0);
        ((u32*)out)[0] = ((const u32*)p)[0];
        ((u32*)out)[1] = ((const u32*)p)[1];
        out->z = p->z;
        Sk_TransformByAI(self, out, false);
        break;
    }
    case 0x40:
        *out = self->target;
        break;
    case 0x70:
        *out = SK_FIELD(Vec3, self, 0x328);
        break;
    case 0x80: {
        const Vec3* a = &SK_FIELD(Vec3, self, 0x2C4);
        const Vec3* b = &SK_FIELD(Vec3, self, 0x2D0);
        f32 da = a->z * dir->z + a->x * dir->x;
        f32 db = b->z * dir->z + b->x * dir->x;
        const Vec3* p = db > da ? a : b;
        ((u32*)out)[0] = ((const u32*)p)[0];
        ((u32*)out)[1] = ((const u32*)p)[1];
        ((u32*)out)[2] = ((const u32*)p)[2];
        Sk_TransformByAI(self, out, false);
        break;
    }
    case 0x90:
        *out = SK_FIELD(Vec3, self, 0x34C);
        break;
    default:
        AnimEdError("In checkcollision: Illegal XZ-copying mode");
        break;
    }
    switch (mode & 0xF00) {
    case 0:
        break;
    case 0x100:
        ((u32*)out)[1] = SK_FIELD(u32, self, 0x758);
        break;
    case 0x200:
        out->y = self->pos.y + SK_FIELD(f32, self, 0x2C8);
        break;
    case 0x300:
        out->y = self->pos.y + SK_FIELD(f32, self, 0x2D4);
        break;
    case 0x400:
        ((u32*)out)[1] = SK_FIELD(u32, self, 0x218);
        break;
    case 0x500:
        out->y = SK_FIELD(f32, self, 0x788);
        if (SK_FIELD(f32, self, 0x788) > SK_FIELD(f32, self, 0x794))
            ((u32*)out)[1] = SK_FIELD(u32, self, 0x794);
        break;
    case 0x600:
        out->y = SK_FIELD(f32, self, 0x788);
        if (SK_FIELD(f32, self, 0x794) > SK_FIELD(f32, self, 0x788))
            ((u32*)out)[1] = SK_FIELD(u32, self, 0x794);
        break;
    case 0x700:
        ((u32*)out)[1] = SK_FIELD(u32, self, 0x32C);
        break;
    default:
        AnimEdError("In checkcollision: Illegal Y-copying mode");
        break;
    }
}

// ==== key decompression caches =====================================================================
void Sk_SetThreadHeap_0004655D(s32 heap, s32 flag);   // SXAlloc_SetThreadHeap (SXAlloc.cpp)
PON_REF(0x0004655D, &Sk_SetThreadHeap_0004655D);
void SkLabel_00023ECD(const void* object, const char* label);
PON_REF(0x00023ECD, &SkLabel_00023ECD);

// .bss 0x002FBD9C-0x002FBDAF: the two lists.
PON_DATA(0x002FBD9C) SkCacheNode* g_skCacheFirst;
PON_DATA(0x002FBDA0) SkCacheNode* g_skCacheLast;
PON_DATA(0x002FBDA4) s32 g_skCacheCount;
PON_DATA(0x002FBDA8) SkDecompBlock* g_skDecompFirst;
PON_DATA(0x002FBDAC) SkDecompBlock* g_skDecompLast;

// Frees both lists (entry jumps to the first loop test). The head of a list
// has no predecessor, so the "predecessor's next" branches only run for a
// head with a predecessor, which is never removed from the head pointer: the
// loop would not end. They are excluded (0x0006B74A-0x0006B756,
// 0x0006B79A-0x0006B79E).
// PON_TEST: dead=0x0006B74A-0x0006B756 dead=0x0006B79A-0x0006B79E
// PON_TEST: ret=void seeds=128 poke=0x002FBD9C:{0x40100000|0x40100000|0} poke=0x002FBDA0:0x40200000 poke=0x002FBDA4:{2|5}
// PON_TEST: poke=0x40100208:0x40200000 poke=0x4010020C:0 poke=0x40200208:0 poke=0x4020020C:0x40100000
// PON_TEST: poke=0x002FBDA8:{0x40400000|0x40400000|0} poke=0x002FBDAC:0x40500000 poke=0x40400000:0x40500000
// PON_TEST: poke=0x40400004:0 poke=0x40500000:0 poke=0x40500004:0x40400000
PON_FUNC(0x0006B71A) void Sk_FreeDecompLists() {
    SkCacheNode* node;
    while ((node = g_skCacheFirst) != NULL) {
        if (node->next != NULL)
            node->next->prev = node->prev;
        else
            g_skCacheLast = node->prev;
        if (node->prev != NULL)
            node->prev->next = node->next;
        else
            g_skCacheFirst = node->next;
        operator delete(node);
        g_skCacheCount--;
    }
    SkDecompBlock* block;
    while ((block = g_skDecompFirst) != NULL) {
        if (block->next != NULL)
            block->next->prev = block->prev;
        else
            g_skDecompLast = block->prev;
        if (block->prev != NULL)
            block->prev->next = block->next;
        else
            g_skDecompFirst = block->next;
        operator delete(block);
    }
}

// A new block of `count` entries in the main heap, put first in the list.
// PON_TEST: args={0|1|3|-1} ret=ptr seeds=96 stub=0x00046D5B:{0x40100000} poke=0x002FBDA8:{0|0x40400000}
PON_FUNC(0x0006B7B9) SkDecompBlock* Sk_NewDecompBlock(s32 count) {
    Sk_SetThreadHeap_0004655D(0, 0);
    SkDecompBlock* block = (SkDecompBlock*)operator new((count * 5 - 5) * 16 + 0x70, SKELETON_CPP, 0x2087);
    Sk_SetThreadHeap_0004655D(-1, 1);
    SkLabel_00023ECD(block, "AP_Decomp");
    block->next = g_skDecompFirst;
    block->prev = NULL;
    if (g_skDecompFirst != NULL)
        g_skDecompFirst->prev = block;
    else
        g_skDecompLast = block;
    g_skDecompFirst = block;
    block->freeCount = count;
    block->total = count;
    block->firstFree = NULL;
    block->lastFree = NULL;
    SkDecompEntry* e = block->entries;
    for (s32 i = count; i > 0; i--, e++) {
        e->prev = block->lastFree;
        e->next = NULL;
        if (block->lastFree != NULL)
            block->lastFree->next = e;
        else
            block->firstFree = e;
        block->lastFree = e;
        e->block = block;
    }
    return block;
}

// Fixture "cache": instance this with definition 0x40100000 (+0x1C ->
// 0x40110000, +0xA = 3 tracks), entries in block 0x40200000.
// PON_FIXTURE cache: poke=0x4F000138:{0x40100000|0x40100000|0} poke=0x4010001C:0x40110000 poke=0x40110008:{0x00030000|0x00010000|0}
// PON_FIXTURE cache: poke=0x4F000170:{0x40200020|0} poke=0x4F000174:{0x40200070|0x40200020} poke=0x4F000178:0
// PON_FIXTURE cache: poke=0x40200020:0x40200000 poke=0x40200070:0x40200000 poke=0x40200008:{0|0x402000C0}
// PON_FIXTURE cache: poke=0x40200010:{0|1|2} poke=0x40200014:2
// PON_FIXTURE cache: poke=0x002FBDA8:{0x40200000|0x40300000|0x40300000} poke=0x40200000:{0|0|0x40600000} poke=0x40200004:{0|0x40500000|0x40300000}
// PON_FIXTURE cache: poke=0x40300000:{0x40400000|0x40400000|0x40200000|0} poke=0x40300004:0 poke=0x40300010:4 poke=0x40300014:4
// PON_FIXTURE cache: poke=0x40400000:{0x40500000|0x40500000|0x40200000} poke=0x40400010:1 poke=0x40400014:1
// PON_FIXTURE cache: poke=0x40500000:{0x40200000|0x40200000|0} poke=0x40500010:5 poke=0x40500014:{5|5|6}
// PON_FIXTURE cache: poke=0x40600000:0 poke=0x40600004:0x40200000 poke=0x40600010:3 poke=0x40600014:4
// PON_TEST: conv=thiscall ret=void use=cache seeds=768
PON_FUNC(0x0006B85C) void __thiscall SkAnimInst_ReleaseCache(SkAnimInst* self) {
    if (self->def == NULL)
        return;
    for (s32 i = 0; i < SK_FIELD(s16, SK_FIELD(u8*, self->def, 0x1C), 0xA); i++) {
        SkDecompEntry* e = self->cache[i];
        if (e == NULL)
            continue;
        SkDecompBlock* block = e->block;
        e->next = block->firstFree;
        self->cache[i]->prev = NULL;
        if (block->firstFree != NULL)
            block->firstFree->prev = self->cache[i];
        else
            block->lastFree = self->cache[i];
        block->freeCount++;
        block->firstFree = self->cache[i];
        if (block->freeCount == block->total) {
            s32 empty = 0;
            for (SkDecompBlock* b = g_skDecompFirst; b != NULL; b = b->next) {
                if (b->total == b->freeCount)
                    empty++;
            }
            if (empty > 3) {
                if (block->next != NULL)
                    block->next->prev = block->prev;
                else
                    g_skDecompLast = block->prev;
                if (block->prev != NULL)
                    block->prev->next = block->next;
                else
                    g_skDecompFirst = block->next;
                operator delete(block);
            }
        }
        self->cache[i] = NULL;
    }
}

// The decoder of a track: raw vectors (track flag +2) or rotations.
static inline s32 Sk_DecodeTrackKey(SkAnimInst* self, s32 track, f32* out, const u8* in, f32* base, s32 format) {
    u8* tracks = SK_FIELD(u8*, self->def, 0x1C);
    if (tracks[0x12 + track * 8] != 0)
        return Sk_DecodeRawVec3(out, in, (s32)base, format);
    return Sk_DecodeQuatKey(out, in, base, format, SK_FIELD(s16, tracks, 0x10 + track * 8),
                            SK_FIELD(void*, self->owner, 0x6EC));
}

// Fixture "keys": instance this (owner 0x4C000000), definition 0x40100000
// (tracks at 0x40110000: count +0xA, records of 8 bytes from +0x10), key
// stream 0x40120000, cache entries in block 0x40200000.
// PON_FIXTURE keys: poke=0x4F000130:0x4C000000 poke=0x4C0006EC:0x40300000 poke=0x4F000138:0x40100000
// PON_FIXTURE keys: poke=0x40100030:{0|0|0x0C|0x200|0x08} poke=0x40100034:0x1234 poke=0x40100038:0x40120000
// PON_FIXTURE keys: poke=0x4010001C:0x40110000 poke=0x40110008:{0x00030000|0x00020000|0x00010000|0}
// PON_FIXTURE keys: poke=0x40110010:{0x00000002|0x00010002} poke=0x40110018:{0x00010000|0x00000005} poke=0x40110020:0x00010001
// PON_FIXTURE keys: poke=0x40120000:{0x0201FFFE|0x82030201|0x05FF04FF|0xFE} poke=0x40120004:{0x01020304|0x0403FFFE}
// PON_FIXTURE keys: poke=0x40120008:{0xFEFF0102|0x01010101} poke=0x4012000C:{0x0201FF04|0x8100FE00}
// PON_FIXTURE keys: poke=0x4F000170:{0|0x40200020} poke=0x4F000174:{0|0x40200070} poke=0x4F000178:0
// PON_FIXTURE keys: poke=0x40200020:0x40200000 poke=0x40200070:{0x40200000|0x40600000} poke=0x402000C0:0x40200000
// PON_FIXTURE keys: poke=0x40600008:0 poke=0x4060000C:0 poke=0x40600010:0
// PON_FIXTURE keys: poke=0x002FBDA8:{0x40200000|0x40200000|0} poke=0x40200000:{0|0x40400000} poke=0x40200010:{0|1|2}
// PON_FIXTURE keys: poke=0x40200008:0x402000C0 poke=0x4020000C:0x402000C0 poke=0x402000C4:0 poke=0x402000C8:0
// PON_FIXTURE keys: poke=0x40400000:0 poke=0x40400010:{0|3} poke=0x40400008:0x40400020 poke=0x40400028:{0|0x40400070}
// PON_FIXTURE keys: poke=0x40400020:0x40400000 poke=0x40400024:0 poke=0x40400070:0x40400000 poke=0x40400074:0x40400020
// PON_TEST: conv=thiscall ret=void use=keys seeds=384 stub=0x0006A2BD:{12|0|4} stub=0x0006A2DD:{6|4|12}
// PON_TEST: stub=0x0006B7B9:{0x40500000} poke=0x40500008:0x40500020 poke=0x40500020:0x40500000 poke=0x40500028:0 poke=0x40500024:0
PON_FUNC(0x0006B939) void __thiscall SkAnimInst_DecodeKeys(SkAnimInst* self) {
    u8* def = self->def;
    u16 flags = SK_FIELD(u16, def, 0x30);
    if (flags & 0x200) {
        self->keyFrame = 0;
        self->keys = NULL;
        return;
    }
    s32 format = (s16)flags;
    self->keyFrame = 0;
    self->keys = SK_FIELD(u8*, def, 0x34);
    const u8* p = SK_FIELD(const u8*, def, 0x38);
    SkDecompBlock* block = g_skDecompFirst;
    for (s32 track = 0; track < SK_FIELD(s16, SK_FIELD(u8*, self->def, 0x1C), 0xA); track++) {
        SkDecompEntry** slot = &self->cache[track];
        if (*p == 0xFE) {
            p++;
            SkDecompEntry* e = *slot;
            if (e != NULL) {
                SkDecompBlock* b = e->block;
                SkDecompEntry* first = b->firstFree;
                e->prev = NULL;
                e->next = first;
                if (b->firstFree != NULL)
                    b->firstFree->prev = e;
                else
                    b->lastFree = e;
                e->block->firstFree = e;
            }
            *slot = NULL;
            continue;
        }
        if (*slot == NULL) {
            while (block != NULL && block->freeCount == 0)
                block = block->next;
            if (block == NULL)
                block = Sk_NewDecompBlock(0x40);
            SkDecompEntry* e = block->firstFree;
            if (e->next != NULL)
                e->next->prev = e->prev;
            else
                block->lastFree = e->prev;
            if (e->prev != NULL)
                e->prev->next = e->next;
            else
                block->firstFree = e->next;
            block->freeCount--;
            *slot = e;
        }
        u8* e = (u8*)*slot;
        if (*p == 0xFF) {
            SK_FIELD(u16, e, 8) = 0xFFFF;
            p++;
            p += Sk_DecodeTrackKey(self, track, (f32*)(e + 0x10), p, NULL, format);
        } else {
            s32 frame = 0;
            for (s32 k = 0; k < 4; k++) {
                u32 delta = *p++;
                if (delta & 0x80) {
                    delta = ((delta & 0x7F) << 8) + *p;
                    p++;
                }
                frame += delta;
                SK_FIELD(u16, e, 8 + k * 2) = (u16)frame;
                f32* base = k != 0 ? (f32*)(e + 0x10 * k) : NULL;
                p += Sk_DecodeTrackKey(self, track, (f32*)(e + 0x10 + 0x10 * k), p, base, format);
            }
        }
    }
}

// Fixture "stream": instance this (owner 0x4C000000, definition 0x40100000:
// 0x30 format, 0x2E frame count), cache entries 0x40200000/0x40200050, key
// stream 0x40120000.
// PON_FIXTURE stream: poke=0x4F000130:0x4C000000 poke=0x4C0006EC:0x40300000 poke=0x4F000138:{0x40100000|0x40100000|0}
// PON_FIXTURE stream: poke=0x4010002C:{0x00100000|0x00030000|0x7FFF0000} poke=0x40100030:{0|0x0C|0x200|0x08}
// PON_FIXTURE stream: poke=0x4010001C:0x40110000 poke=0x40110010:{0x00000002|0x00010002} poke=0x40110018:{0x00010000|0x00000005}
// PON_FIXTURE stream: poke=0x4F000154:{0x40A00000|0x41200000|0|0x3F800000|0x42C80000} poke=0x4F000164:{0|0|1}
// PON_FIXTURE stream: poke=0x4F000168:{0|2|5|6|20} poke=0x4F00016C:0x40120000
// PON_FIXTURE stream: poke=0x40120000:{0x03000102|0x05820001|0xFF|0x01800000|0x00020001} poke=0x40120004:{0x00010101|0x0081FF02|0x01020300}
// PON_FIXTURE stream: poke=0x40120008:{0x01010101|0xFF000101} poke=0x4012000C:{0xFF|0x01010100} poke=0x40120010:0xFFFFFFFF
// PON_FIXTURE stream: poke=0x40120014:0xFFFFFFFF poke=0x40120018:0xFFFFFFFF poke=0x4012001C:0xFFFFFFFF poke=0x40120020:0xFFFFFFFF
// PON_FIXTURE stream: poke=0x4F000170:0x40200000 poke=0x4F000174:0x40200050
// PON_TEST: conv=thiscall ret=void use=stream seeds=384 stub=0x0006A2BD:{12|0|4} stub=0x0006A2DD:{6|4|12} stub=0x0006B939:{0}
PON_FUNC(0x0006BB63) void __thiscall SkAnimInst_StreamKeys(SkAnimInst* self) {
    u8* def = self->def;
    u16 flags = SK_FIELD(u16, def, 0x30);
    if (flags & 0x200)
        return;
    if (*(u8*)&self->flags64 & 1)
        return;
    if (SkOpaque(def) == NULL)
        return;
    s32 format = (s16)flags;
    s32 frame = (s32)self->frame;
    s32 last = SK_FIELD(s16, def, 0x2E) - 1;
    if (frame > last)
        frame = last;
    if (frame < self->keyFrame - 1)
        SkAnimInst_DecodeKeys(self);
    while (frame >= self->keyFrame) {
        u8 n = *self->keys;
        if (n == 0xFF)
            return;
        self->keys++;
        for (s32 i = n; i > 0; i--) {
            u32 track = *self->keys++;
            u32 delta = *self->keys++;
            if (delta & 0x80) {
                delta = ((delta & 0x7F) << 8) + *self->keys;
                self->keys++;
            }
            u8* e = (u8*)self->cache[track];
            SK_FIELD(u16, e, 8) = SK_FIELD(u16, e, 0xA);
            SK_FIELD(u16, e, 0xA) = SK_FIELD(u16, e, 0xC);
            u32 f3 = SK_FIELD(u16, e, 0xE);
            SK_FIELD(u16, e, 0xC) = (u16)f3;
            SK_FIELD(u16, e, 0xE) = (u16)(f3 + delta);
            memcpy(e + 0x10, e + 0x20, 0x10);
            memcpy(e + 0x20, e + 0x30, 0x10);
            memcpy(e + 0x30, e + 0x40, 0x10);
            self->keys += Sk_DecodeTrackKey(self, track, (f32*)(e + 0x40), self->keys, (f32*)(e + 0x40), format);
        }
        self->keyFrame++;
    }
}

// ==== starting actions =============================================================================
// The current viewport (SXCamera.cpp, 0x002EEC5C) and the nominal frame time (0x002EECA4).
extern u8* g_skViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_skViewport_002EEC5C);
extern f32 g_skFrameTime_002EECA4;
PON_REF(0x002EECA4, &g_skFrameTime_002EECA4);

// PON_FIXTURE slowmo: poke=0x4F0006D8:{0x04000000|0x04000000|0} poke=0x4F0006D4:{0|0x400000} poke=0x4F0006F0:{0x7C000000|0}
// PON_FIXTURE slowmo: poke=0x002EEC5C:0x4A200000 poke=0x4A2002B4:{0x3D088889|0x3F800000|0x7FC00000} poke=0x002EECA4:0x3D088889
// PON_FIXTURE slowmo: poke=0x4F000340:{0x40000000|0x41200000|0x42C80000|0x7FC00000}
// PON_TEST: conv=thiscall ret=void use=slowmo seeds=128
PON_FUNC(0x0006BCBC) void __thiscall SkAI_EndSlowMotion(SkAI* self) {
    if (self->flags5D8 & 0x04000000) {
        if (!(self->flags5D4 & 0x400000)) {
            x87 (*callback)(s32, SkAI*, s32) = self->m_5F0;
            if (callback != NULL)
                callback(0x1D, self, 0);
        }
        f32* scale = &SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B4);
        if (*scale != g_skFrameTime_002EECA4) {
            *scale = g_skFrameTime_002EECA4;
            SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B8) = 30.0f;
        }
    }
    self->flags5D4 &= ~0x100u;
    SK_FIELD(f32, self, 0x23C) = 1.0f;
    f32* m240 = &SK_FIELD(f32, self, 0x240);
    if (10.0f > *m240)
        *m240 = 10.0f;
}

// The camera blender (Camera.h): finds (or creates) a camera by id.
struct SkCamBlender {
    void* FindCamera_00054C97(s32 id, bool create, f32 blend);
};
PON_REF(0x00054C97, &SkCamBlender::FindCamera_00054C97);
struct SkCamera {
    void FadeOut_0004CE27(s32 frames);
};
PON_REF(0x0004CE27, &SkCamera::FadeOut_0004CE27);

// The action kinds (.rdata 0x002858D0, 12 bytes each): a flag and two
// motion classes (3 and 4 keep the corresponding motion state).
struct SkActionKind {
    u8 flag;
    u8 m_01[3];
    s32 a;
    s32 b;
};
extern const SkActionKind g_skActionKinds_002858D0[];
PON_REF(0x002858D0, &g_skActionKinds_002858D0);

// Fixture "prep": this AI (actor 0x4B000000), instance 0x40100000 with its
// action definition 0x40110000.
// PON_FIXTURE prep: poke=0x4F00051C:{0x4B000000|0x4B000000|0} poke=0x40100034:0x40110000
// PON_FIXTURE prep: poke=0x40110018:{0|0x100|0x400000|0x401} poke=0x4011001C:{0|0x104|0xFFFFFFFF}
// PON_FIXTURE prep: poke=0x40110028:{0|0x02000000|0x20200300|0x80000600|0x00200100|0x00A00200|0x00800400|0x00000900|0x00200A00}
// PON_FIXTURE prep: poke=0x4F0006F8:{0|0x20000|0x8000|0x20002} poke=0x4F0006D4:{0|0x100|0x400600|0x500}
// PON_FIXTURE prep: poke=0x4F0006E0:{0|0x80000} poke=0x4F0003B8:{0|0x3F800000} poke=0x4F000480:{0|1|2|5|4|8|11}
// PON_FIXTURE prep: poke=0x002EEC5C:0x4A200000 poke=0x4A2002AC:0x4A300000 poke=0x4A30009C:{0x4F000100|0}
// PON_TEST: conv=thiscall args=0x40100000,{0|0|1|0x100} ret=void use=prep seeds=512
// PON_TEST: stub=0x00054C97:{0|0x4D000000} stub=0x0006BCBC:{0}
PON_FUNC(0x0006BD5A) void __thiscall SkAI_PrepareAction(SkAI* self, SkAnimInst* inst, u8 keep) {
    SK_FIELD(f32, self, 0x85C) = 0.0f;
    SK_FIELD(f32, self, 0x858) = 0.0f;
    SK_FIELD(f32, self, 0x860) = 0.0f;
    u8* action = SK_FIELD(u8*, inst, 0x34);
    if (self->actor != NULL && !keep && !(action[0x2B] & 2)) {
        SK_FIELD(s32, self->actor, 0xB0) = 0;
        SK_FIELD(s32, self->actor, 0xB8) = 0;
        SK_FIELD(s32, self->actor, 0xC0) = 0;
        SK_FIELD(s32, self->actor, 0xB4) = 0;
        SK_FIELD(s32, self->actor, 0xBC) = 0;
        SK_FIELD(s32, self->actor, 0xC4) = 0;
    }
    SK_FIELD(u8, self, 0x5F9) &= 0x7F;
    u32 flags5F8 = SK_FIELD(u32, self, 0x5F8);
    SK_FIELD(s32, self, 0x5CC) = -1;
    SK_FIELD(u8, self, 0x5E3) |= 4;
    if ((flags5F8 & 0x20000) && !(SK_FIELD(u8*, inst, 0x34)[0x2A] & 2)) {
        SkCamBlender* blender = SK_FIELD(SkCamBlender*, g_skViewport_002EEC5C, 0x2AC);
        if (SK_FIELD(SkAI*, blender, 0x9C) == self) {
            SkCamera* camera = (SkCamera*)blender->FindCamera_00054C97(5, false, 1.0f);
            if (camera != NULL)
                camera->FadeOut_0004CE27(0);
        }
        SK_FIELD(u8, self, 0x5FA) &= 0xFD;
    }
    if (SK_FIELD(u8*, inst, 0x34)[0x2A] & 0x20) {
        if (!(SK_FIELD(u8, self, 0x5E2) & 8))
            SK_FIELD(u8, self, 0x5D5) &= 0xFE;
        if (!(SK_FIELD(u8, self, 0x5D5) & 1) || (SK_FIELD(u32, SK_FIELD(u8*, inst, 0x34), 0x18) & 0x400600)) {
            if (!(SK_FIELD(u8, self, 0x5F8) & 2)) {
                if (keep) {
                    SK_FIELD(s32, self, 0x674) = 0;
                    return;
                }
                SkAI_EndSlowMotion(self);
            }
        }
    }
    if (keep) {
        SK_FIELD(s32, self, 0x674) = 0;
        return;
    }
    if (!(0.0f < self->stunTime) && !(SK_FIELD(u8*, inst, 0x34)[0x19] & 4))
        SK_FIELD(u8, self, 0x5D5) &= 0xFB;
    self->flags5D4 &= ~SK_FIELD(u32, SK_FIELD(u8*, inst, 0x34), 0x1C);
    u32 set = SK_FIELD(u32, SK_FIELD(u8*, inst, 0x34), 0x18);
    SK_FIELD(s32, self, 0x738) = -1;
    self->flags5D4 = set | self->flags5D4;
    u32 kind = SK_FIELD(u8*, inst, 0x34)[0x29];
    u32 current = SK_FIELD(u32, self, 0x380);
    if (current != kind) {
        if (g_skActionKinds_002858D0[current].a != g_skActionKinds_002858D0[kind].a ||
            g_skActionKinds_002858D0[current].b != g_skActionKinds_002858D0[kind].b)
            SK_FIELD(f32, self, 0x324) = 10.0f;
        SK_FIELD(u32, self, 0x380) = SK_FIELD(u8*, inst, 0x34)[0x29];
    }
    const SkActionKind* k = &g_skActionKinds_002858D0[SK_FIELD(u32, self, 0x380)];
    if (k->a != 3 && k->b != 3) {
        SK_FIELD(f32, self, 0x304) = 0.0f;
        SK_FIELD(Vec3, self, 0x2EC).x = 0.0f;
        SK_FIELD(Vec3, self, 0x2EC).y = 0.0f;
        SK_FIELD(Vec3, self, 0x2EC).z = 0.0f;
        SK_FIELD(Vec3, self, 0x2F8).x = 0.0f;
        SK_FIELD(Vec3, self, 0x2F8).y = 0.0f;
        SK_FIELD(Vec3, self, 0x2F8).z = 0.0f;
    }
    k = &g_skActionKinds_002858D0[SK_FIELD(u32, self, 0x380)];
    if (k->a != 4 && k->b != 4) {
        SK_FIELD(f32, self, 0x320) = 0.0f;
        SK_FIELD(Vec3, self, 0x308).x = 0.0f;
        SK_FIELD(Vec3, self, 0x308).y = 0.0f;
        SK_FIELD(Vec3, self, 0x308).z = 0.0f;
        SK_FIELD(Vec3, self, 0x314).x = 0.0f;
        SK_FIELD(Vec3, self, 0x314).y = 0.0f;
        SK_FIELD(Vec3, self, 0x314).z = 0.0f;
    }
    if (g_skActionKinds_002858D0[SK_FIELD(u32, self, 0x380)].flag != 0)
        SK_FIELD(u8, self, 0x5D5) |= 8;
    if (!(SK_FIELD(u8*, inst, 0x34)[0x2A] & 0x80))
        SK_FIELD(f32, self, 0x230) = 0.69999999f;
    SK_FIELD(u32, inst, 0x64) &= ~6u;
    SK_FIELD(s32, inst, 0x60) = 0;
    SK_FIELD(f32, self, 0x248) = (self->flags5D4 & 0x400600) ? -0.1f : 0.1f;
    SK_FIELD(s32, self, 0x674) = 0;
}

// ==== choosing animations ===========================================================================
// PON_FIXTURE alist: poke=0x4F0007D4:{0x40100000|0x40100000|0} poke=0x40100208:{0x40200000|0} poke=0x40200208:{0x40300000|0}
// PON_FIXTURE alist: poke=0x40300208:0 poke=0x40100050:{0|0x3F800000|0xBF800000|0x7FC00000} poke=0x40200050:{0x3F000000|0x80000000}
// PON_FIXTURE alist: poke=0x40300050:{0xBF800000|0x3F800000} poke=0x40100034:0x40400000 poke=0x40200034:0x40400010
// PON_FIXTURE alist: poke=0x40300034:0x40400020 poke=0x40400028:0x00810000 poke=0x40400038:0x01000000 poke=0x40400048:0x80020000
// PON_TEST: conv=thiscall ret=int use=alist seeds=128
PON_FUNC(0x0006C038) u32 __thiscall SkAI_ActiveAnimFlags(SkAI* self) {
    u32 flags = 0;
    for (u8* a = (u8*)self->anim; a != NULL; a = SK_FIELD(u8*, a, 0x208)) {
        if (SK_FIELD(f32, a, 0x50) >= 0.0f)
            flags |= SK_FIELD(u16, SK_FIELD(u8*, a, 0x34), 0x2A);
    }
    return flags;
}

// Fixture "choose": this AI, target 0x4C000000 (heights +0x764/+0x7E8/+0x7F4,
// position), action 0x40100000 with three animations whose conditions are
// at 0x40200000/0x40200040/0x40200080.
// PON_FIXTURE choose: poke=0x4F000768:{0x4C000000|0x4C000000|0x4C000000|0} poke=0x4C000864:{0x42C80000|0} poke=0x4C0008E8:{0x42A00000|0x43480000}
// PON_FIXTURE choose: poke=0x4C0008F4:{0x42B40000|0} poke=0x4F000174:{0|0x42200000} poke=0x4C000170:0x42C80000 poke=0x4C000178:0
// PON_FIXTURE choose: poke=0x4F000170:0 poke=0x4F000178:0 poke=0x4F0006D8:{0|0x04000000|0x100} poke=0x002EF594:0x4A100000 poke=0x4A100314:{0|3}
// PON_FIXTURE choose: poke=0x4F0006E0:{0|0x80000} poke=0x4C0005D4:{0|0x10|0x30}
// PON_FIXTURE choose: poke=0x40100024:{0x03000000|0x03000000|0x02000000|0|0xFF000000}
// PON_FIXTURE choose: poke=0x40100038:{0|0x80000000|0x40000000|0x20000000} poke=0x40100040:{0x40200000|0x40200000|0}
// PON_FIXTURE choose: poke=0x40100048:{0|0x80000000} poke=0x40100050:{0x40200040|0x40200040|0}
// PON_FIXTURE choose: poke=0x40100058:{0|0x40000000} poke=0x40100060:0x40200080
// PON_FIXTURE choose: poke=0x4020002C:{0|0x10} poke=0x40200030:{0|0x10|0x20} poke=0x40200014:{0x42480000|0xC2C80000|0x43960000}
// PON_FIXTURE choose: poke=0x4020006C:0 poke=0x40200070:0 poke=0x40200054:{0x41200000|0x7FC00000} poke=0x402000AC:0 poke=0x402000B0:0
// PON_FIXTURE choose: poke=0x40200094:{0|0x42200000}
// PON_TEST: conv=thiscall args=0x40100000 ret=int use=choose seeds=512
// PON_TEST: stub=0x001F91A8:f{100|0|60|200|25.5|-50|1e30} argmask=0x001F91A8:2:0 argmask=0x001F91A8:3:0
PON_FUNC(0x0006C064) s32 __thiscall SkAI_ChooseAnimForTarget(SkAI* self, u8* action) {
    s32 i = 0;
    SkAI* target = SK_FIELD(SkAI*, self, 0x668);
    if (target == NULL)
        return 0;
    f32 lo = SK_FIELD(f32, target, 0x764) - 20.0f;
    f32 hi = SK_FIELD(f32, target, 0x764) + 20.0f;
    f32 t = SK_FIELD(f32, target, 0x7E8) - 10.0f;
    if (lo > t)
        lo = t;
    t = SK_FIELD(f32, target, 0x7E8) + 10.0f;
    if (t > hi)
        hi = t;
    t = SK_FIELD(f32, target, 0x7F4) - 10.0f;
    if (lo > t)
        lo = t;
    t = SK_FIELD(f32, target, 0x7F4) + 10.0f;
    if (t > hi)
        hi = t;
    f32 above = hi - self->pos.y;
    f32 below = lo - self->pos.y;
    f32 dx = target->pos.x - self->pos.x;
    f32 dz = target->pos.z - self->pos.z;
    f32 d2 = dx * dx + dz * dz;
    f32 dist = (f32)sqrt((double)d2);
    s32 best = -1;
    if ((self->flags5D8 & 0x04000000) || g_skDebugSettings_002EF594->levelType == 3)
        best = 0;
    for (; i < SK_FIELD(s8, action, 0x27); i++) {
        u32 f = SK_FIELD(u32, action, 0x38 + i * 0x10);
        if (f & 0xF0000000) {
            if ((s32)f < 0 && !(SK_FIELD(u8, self, 0x5E2) & 8))
                continue;
            if ((f & 0x40000000) && (SK_FIELD(u8, self, 0x5E2) & 8))
                continue;
        }
        u8* cond = SK_FIELD(u8*, action, 0x40 + i * 0x10);
        if (cond == NULL)
            break;
        if ((SK_FIELD(u32, cond, 0x2C) & target->flags5D4) != SK_FIELD(u32, cond, 0x30))
            continue;
        if (below >= SK_FIELD(f32, cond, 0x14) || SK_FIELD(f32, cond, 0x14) >= above)
            continue;
        f32 r2 = SK_FIELD(f32, cond, 0x10) * SK_FIELD(f32, cond, 0x10) + SK_FIELD(f32, cond, 0x18) * SK_FIELD(f32, cond, 0x18);
        f32 diff = (f32)((x87)dist - (x87)sqrt((double)r2));
        if (!(diff > -100.0f))
            continue;
        if (50.0f > diff)
            break;
        if (110.0f > diff)
            best = i;
    }
    if (i != SK_FIELD(s8, action, 0x27))
        return i;
    if (best >= 0)
        return best;
    SK_FIELD(u8, self, 0x5D9) &= 0xFE;
    return 0;
}

// ==== motions ======================================================================================
// Fixture "motion": this AI (position, target) with a chain member
// 0x4C000000 that has a motion of its own.
// PON_FIXTURE motion: poke=0x4F000780:{0x4C000000|0x4C000000|0} poke=0x4C000680:{0|0x4C001000} poke=0x4C001680:0 poke=0x4C0006AC:{0x41200000|0|0xBF800000|0x7FC00000}
// PON_FIXTURE motion: poke=0x4C0006B0:0x3F800000 poke=0x4C0006B4:0x3DCCCCCD poke=0x4C0006B8:0xC0000000 poke=0x4C0006BC:0x40400000
// PON_FIXTURE motion: poke=0x4C000170:0x41A00000 poke=0x4C000174:0x3F000000 poke=0x4C000178:0xC1200000
// PON_FIXTURE motion: poke=0x4F000170:0x41200000 poke=0x4F000174:0 poke=0x4F000178:0x40A00000
// PON_FIXTURE motion: poke=0x4F000314:{0|0x42C80000} poke=0x4F000318:0x3F800000 poke=0x4F00031C:{0x40000000|0x7FC00000}
// PON_TEST: conv=thiscall args={0x41200000|0|0xC2C80000},{0|0x3F800000},{0x40400000|0},{0x42B40000|0|0x3F800000|0xC1F00000},{1|10|30|0}
// PON_TEST: ret=void use=motion seeds=384 execute=0x000683C9,0x00067607
// PON_TEST: stub=0x001FA0A4:f{0|0.5|-0.7071067811865476|0.123456789} stub=0x001F9FF4:f{1|0.5|-0.25|0.3}
PON_FUNC(0x0006C283) void __thiscall SkAI_SetMotion(SkAI* self, Vec3 move, f32 turn, s32 frames) {
    SkAI* next = self->chainNext;
    if (next != NULL) {
        Vec3 m = move;
        f32 t = turn;
        f32 n = SK_FIELD(f32, next, 0x6AC);
        if (n > 0.0f) {
            const Vec3* v = &SK_FIELD(Vec3, next, 0x6B0);
            Vec3 d;
            d.x = next->pos.x + n * v->x - self->pos.x;
            d.y = next->pos.y + v->y * n - self->pos.y;
            d.z = next->pos.z + v->z * n - self->pos.z;
            Vec3_RotateYApprox(&d, 0.0f - turn);
            next = self->chainNext;
            d.x = d.x + self->pos.x;
            d.y = self->pos.y + d.y;
            d.z = self->pos.z + d.z;
            m.x = d.x - next->pos.x + m.x;
            m.y = m.y + (d.y - next->pos.y);
            m.z = m.z + (d.z - next->pos.z);
            t = SK_FIELD(f32, next, 0x6BC) * SK_FIELD(f32, next, 0x6AC) + turn;
        }
        SkAI_SetMotion(next, m, t, frames);
    }
    SK_FIELD(u32, self, 0x5F8) &= ~8u;
    f32 count = (f32)frames;
    SK_FIELD(f32, self, 0x6AC) = count;
    f32 inv = 1.0f / count;
    Vec3* velocity = &SK_FIELD(Vec3, self, 0x6B0);
    velocity->y = move.y * inv;
    velocity->x = move.x * inv;
    velocity->z = move.z * inv;
    f32 rate = turn / count;
    SK_FIELD(f32, self, 0x6C0) = 0.0f;
    SK_FIELD(f32, self, 0x6BC) = rate;
    if (SK_FIELD(f32, self, 0x6AC) == 0.0f || rate == 0.0f)
        return;
    f32 rx = self->pos.x - self->target.x;
    f32 ry = self->pos.y - self->target.y;
    f32 rz = self->pos.z - self->target.z;
    double angle = (double)rate * (double)SK_FIELD(f32, self, 0x6AC) * (double)0.017453292f;
    f32 s = (f32)sin(angle);
    f32 c = (f32)cos((double)(f32)angle);
    f32 dx = rx - (rx * c - rz * s);
    f32 dy = ry - ry;
    f32 dz = rz - (rz * c + rx * s);
    f32 k = 1.0f / SK_FIELD(f32, self, 0x6AC);
    velocity->x = velocity->x + dx * k;
    velocity->y = velocity->y + dy * k;
    velocity->z = velocity->z + dz * k;
}

static inline f32 Sk_Wrap180(f32 a) {
    while (a > 180.0f)
        a -= 360.0f;
    while (-180.0f > a)
        a += 360.0f;
    return a;
}

// The height difference of the two models (+0x1C -> +4), when both have one.
static inline bool Sk_ModelHeights(SkAI* self, SkAI* other, f32* diff) {
    if (self->model == NULL || other->model == NULL)
        return false;
    *diff = SK_FIELD(f32, other->model->m_1C, 4) - SK_FIELD(f32, self->model->m_1C, 4);
    return true;
}

// Stops this AI's motion and gives `other` one towards `v` turning `turn`.
static inline void Sk_MoveOther(SkAI* self, SkAI* other, Vec3 v, f32 turn, s32 frames) {
    SK_FIELD(u32, self, 0x5F8) &= ~8u;
    SK_FIELD(f32, self, 0x6B8) = 0.0f;
    SK_FIELD(f32, self, 0x6B4) = 0.0f;
    SK_FIELD(f32, self, 0x6B0) = 0.0f;
    SK_FIELD(f32, self, 0x6BC) = 0.0f;
    SK_FIELD(f32, self, 0x6C0) = 0.0f;
    SK_FIELD(f32, self, 0x6AC) = 0.0f;
    SkAI_SetMotion(other, v, turn, frames);
}

// Fixture "align": this AI and the other (0x4C000000): matrices (heading
// rows), positions, targets, models (heights at +0x1C -> +4), parameters
// 0x40100000.
// PON_FIXTURE align: poke=0x4F000140:{0x3F800000|0x3F3504F3|0} poke=0x4F000148:{0|0x3F3504F3|0xBF800000}
// PON_FIXTURE align: poke=0x4C000140:{0xBF800000|0x3F3504F3} poke=0x4C000148:{0|0xBF3504F3}
// PON_FIXTURE align: poke=0x4F000170:0x41200000 poke=0x4F000174:0 poke=0x4F000178:0x40A00000
// PON_FIXTURE align: poke=0x4C000170:0x42C80000 poke=0x4C000174:0x3F800000 poke=0x4C000178:0xC1A00000
// PON_FIXTURE align: poke=0x4F000314:{0x42200000|0} poke=0x4F00031C:0x40000000 poke=0x4F000318:0
// PON_FIXTURE align: poke=0x4F0006B8:{0x4D000000|0} poke=0x4C0005B8:{0x4D100000|0} poke=0x4D00001C:0x4D200000
// PON_FIXTURE align: poke=0x4D10001C:0x4D300000 poke=0x4D200004:0x42C80000 poke=0x4D300004:0x42B40000
// PON_FIXTURE align: poke=0x40100000:{0x42480000|0} poke=0x40100004:{0x42340000|0xC3480000|0|0x44160000}
// PON_FIXTURE align: poke=0x40100008:{0x41200000|0xC1200000} poke=0x4010000C:{0x43870000|0x42B40000|0|0xC3960000}
// PON_TEST: conv=thiscall args=0x4C000000,{0x0A|0x200A|0x6014|0x810A|0xA101|0xC30A|0xE00A|0x4005|0x2300|0x8000|0xC000},0x40100000
// PON_TEST: ret=void use=align seeds=768 execute=0x000680A4,0x000683C9,0x00067607 stub=0x0006C283:{0}
// PON_TEST: stub=0x00027528:f{0|1|-1.5707963267948966|3.141592653589793|0.1|2.5}
// PON_TEST: stub=0x001FA0A4:f{0|0.5|-0.7071067811865476|0.123456789} stub=0x001F9FF4:f{1|0.5|-0.25|0.3}
PON_FUNC(0x0006C572) void __thiscall SkAI_AlignWith(SkAI* self, SkAI* other, u32 mode, const f32* p) {
    f32 myHeading = (f32)-Vec3_HeadingXDegrees((Vec3*)self->matrix);
    f32 otherHeading = (f32)-Vec3_HeadingXDegrees((Vec3*)other->matrix);
    f32 dirAngle = (f32)-(Atan2_00027528(other->pos.x - self->pos.x, other->pos.z - self->pos.z) *
                          (x87)57.2957763671875f);
    s32 frames = mode & 0xFF;
    f32 diff;
    Vec3 v;
    switch (mode & 0xE000) {
    case 0x2000: {
        v.x = 0.0f;
        v.y = 0.0f - p[2];
        v.z = 0.0f - p[0];
        if (Sk_ModelHeights(self, other, &diff))
            v.y = diff + v.y;
        f32 a = Sk_Wrap180(dirAngle - otherHeading + p[3] - p[1]);
        f32 b = a + otherHeading;
        Vec3_RotateYApprox(&v, 0.0f - (p[3] - b - p[1]));
        v.x = other->pos.x + v.x - self->pos.x;
        v.y = other->pos.y + v.y - self->pos.y;
        v.z = other->pos.z + v.z - self->pos.z;
        f32 t = Sk_Wrap180(b - p[3] - myHeading);
        Vec3 zero;
        zero.x = 0.0f;
        zero.y = 0.0f;
        zero.z = 0.0f;
        SkAI_SetMotion(other, zero, a, frames);
        f32 n = (f32)frames;
        SK_FIELD(u32, self, 0x5F8) &= ~8u;
        SK_FIELD(f32, self, 0x6AC) = n;
        f32 inv = 1.0f / n;
        SK_FIELD(f32, self, 0x6B8) = v.z * inv;
        SK_FIELD(f32, self, 0x6B0) = inv * v.x;
        SK_FIELD(f32, self, 0x6B4) = inv * v.y;
        SK_FIELD(f32, self, 0x6BC) = t / SK_FIELD(f32, self, 0x6AC);
        SK_FIELD(f32, self, 0x6C0) = 0.0f;
        break;
    }
    case 0x6000: {
        v.x = 0.0f;
        v.y = 0.0f - p[2];
        v.z = 0.0f - p[0];
        if (Sk_ModelHeights(self, other, &diff))
            v.y = diff + v.y;
        Vec3_RotateYApprox(&v, p[1] + p[3] + otherHeading);
        v.x = other->pos.x + v.x - self->pos.x;
        v.y = other->pos.y + v.y - self->pos.y;
        v.z = other->pos.z + v.z - self->pos.z;
        f32 t = Sk_Wrap180(otherHeading - p[3] - myHeading);
        SK_FIELD(u32, self, 0x5F8) &= ~8u;
        f32 n = (f32)frames;
        SK_FIELD(f32, self, 0x6AC) = n;
        f32 inv = 1.0f / n;
        SK_FIELD(f32, self, 0x6B0) = inv * v.x;
        SK_FIELD(f32, self, 0x6B4) = inv * v.y;
        SK_FIELD(f32, self, 0x6B8) = v.z * inv;
        SK_FIELD(f32, self, 0x6BC) = t / SK_FIELD(f32, self, 0x6AC);
        SK_FIELD(f32, self, 0x6C0) = 0.0f;
        break;
    }
    case 0x8000: {
        v.x = 0.0f;
        v.y = p[2];
        v.z = p[0];
        if (Sk_ModelHeights(self, other, &diff))
            v.y = p[2] - diff;
        Vec3_RotateYApprox(&v, 0.0f - (0.0f - myHeading - p[1]));
        v.x = self->pos.x + v.x - other->pos.x;
        v.y = self->pos.y + v.y - other->pos.y;
        v.z = self->pos.z + v.z - other->pos.z;
        f32 t = Sk_Wrap180(p[3] + myHeading - otherHeading);
        Sk_MoveOther(self, other, v, t, frames);
        break;
    }
    case 0xA000: {
        f32 a = dirAngle - myHeading - p[1];
        f32 b = dirAngle - otherHeading + p[3] - p[1];
        a = Sk_Wrap180(a);
        b = Sk_Wrap180(b);
        v.x = 0.0f;
        v.y = 0.0f - p[2];
        v.z = 0.0f - p[0];
        if (Sk_ModelHeights(self, other, &diff))
            v.y = diff + v.y;
        Vec3_RotateYApprox(&v, dirAngle);
        f32 hx = (other->pos.x + v.x - self->pos.x) * 0.5f;
        f32 hy = (other->pos.y + v.y - self->pos.y) * 0.5f;
        f32 hz = (other->pos.z + v.z - self->pos.z) * 0.5f;
        SK_FIELD(u32, self, 0x5F8) &= ~8u;
        f32 n = (f32)frames;
        f32 inv = 1.0f / n;
        SK_FIELD(f32, self, 0x6AC) = n;
        SK_FIELD(f32, self, 0x6B0) = inv * hx;
        SK_FIELD(f32, self, 0x6B4) = inv * hy;
        SK_FIELD(f32, self, 0x6B8) = hz * inv;
        SK_FIELD(f32, self, 0x6BC) = a / SK_FIELD(f32, self, 0x6AC);
        SK_FIELD(f32, self, 0x6C0) = 0.0f;
        v.x = 0.0f - hx;
        v.y = 0.0f - hy;
        v.z = 0.0f - hz;
        SkAI_SetMotion(other, v, b, frames);
        break;
    }
    case 0xC000: {
        v.x = 0.0f;
        v.y = 0.0f - p[2];
        v.z = 0.0f - p[0];
        if (Sk_ModelHeights(self, other, &diff))
            v.y = diff + v.y;
        Vec3_RotateYApprox(&v, p[3] + p[1] + otherHeading);
        v.x = other->pos.x + v.x - self->pos.x;
        v.y = other->pos.y + v.y - self->pos.y;
        v.z = other->pos.z + v.z - self->pos.z;
        SK_FIELD(u32, self, 0x5F8) &= ~8u;
        f32 n = (f32)frames;
        SK_FIELD(f32, self, 0x6AC) = n;
        f32 inv = 1.0f / n;
        SK_FIELD(f32, self, 0x6B0) = inv * v.x;
        SK_FIELD(f32, self, 0x6B4) = inv * v.y;
        SK_FIELD(f32, self, 0x6B8) = v.z * inv;
        SK_FIELD(f32, self, 0x6BC) = 0.0f;
        SK_FIELD(f32, self, 0x6C0) = 0.0f;
        break;
    }
    case 0xE000: {
        v.x = 0.0f;
        v.y = p[2];
        v.z = p[0];
        if (Sk_ModelHeights(self, other, &diff))
            v.y = p[2] - diff;
        Vec3_RotateYApprox(&v, 0.0f - (0.0f - myHeading - p[1]));
        v.x = self->pos.x + v.x - other->pos.x;
        v.y = self->pos.y + v.y - other->pos.y;
        v.z = self->pos.z + v.z - other->pos.z;
        Sk_MoveOther(self, other, v, 0.0f, frames);
        break;
    }
    default: {
        v.x = 0.0f;
        v.y = p[2];
        v.z = p[0];
        if (Sk_ModelHeights(self, other, &diff))
            v.y = p[2] - diff;
        f32 a = Sk_Wrap180(dirAngle - myHeading - p[1]);
        f32 b = a + myHeading;
        Vec3_RotateYApprox(&v, 0.0f - (0.0f - b - p[1]));
        v.x = v.x + self->pos.x - other->pos.x;
        v.y = self->pos.y + v.y - other->pos.y;
        v.z = self->pos.z + v.z - other->pos.z;
        f32 t = Sk_Wrap180(p[3] + b - otherHeading);
        SkAI_SetMotion(other, v, t, frames);
        SK_FIELD(u32, self, 0x5F8) &= ~8u;
        SK_FIELD(f32, self, 0x6AC) = (f32)frames;
        SK_FIELD(f32, self, 0x6B0) = 0.0f;
        SK_FIELD(f32, self, 0x6B4) = 0.0f;
        SK_FIELD(f32, self, 0x6B8) = 0.0f;
        SK_FIELD(f32, self, 0x6BC) = a / SK_FIELD(f32, self, 0x6AC);
        SK_FIELD(f32, self, 0x6C0) = 0.0f;
        break;
    }
    }
    if (mode & 0x100) {
        SK_FIELD(f32, other, 0x6C0) = 0.0f;
        SK_FIELD(f32, other, 0x6BC) = 0.0f;
    }
    if (mode & 0x200) {
        SK_FIELD(f32, self, 0x6C0) = 0.0f;
        SK_FIELD(f32, self, 0x6BC) = 0.0f;
    }
    if (SK_FIELD(f32, self, 0x6AC) == 0.0f || SK_FIELD(f32, self, 0x6BC) == 0.0f)
        return;
    f32 rx = self->pos.x - self->target.x;
    f32 ry = self->pos.y - self->target.y;
    f32 rz = self->pos.z - self->target.z;
    double angle = (double)SK_FIELD(f32, self, 0x6AC) * (double)SK_FIELD(f32, self, 0x6BC) * (double)0.017453292f;
    f32 s = (f32)sin(angle);
    f32 c = (f32)cos((double)(f32)angle);
    SK_FIELD(u32, self, 0x5F8) &= ~8u;
    f32 dx = rx - (rx * c - rz * s);
    f32 dy = ry - ry;
    f32 dz = rz - (rz * c + rx * s);
    f32 k = 1.0f / SK_FIELD(f32, self, 0x6AC);
    Vec3* velocity = &SK_FIELD(Vec3, self, 0x6B0);
    velocity->y = dy * k + velocity->y;
    velocity->x = dx * k + velocity->x;
    velocity->z = dz * k + velocity->z;
}

// PON_TEST: conv=thiscall args=0x4C000000,{0x0A|0x200A|0x810A|0xA101|0x8300|0x8000|0|0x300|0xE00A|0x4001},0x40100000
// PON_TEST: ret=void use=align seeds=512 execute=0x000680A4,0x000683C9,0x00067607
// PON_TEST: poke=0x4F0007AC:{0|0x41200000} poke=0x4F0007BC:{0|0x3F800000|0x7FC00000}
// PON_TEST: stub=0x00027528:f{0|1|-1.5707963267948966|3.141592653589793|0.1|2.5}
// PON_TEST: stub=0x001FA0A4:f{0|0.5|-0.7071067811865476|0.123456789} stub=0x001F9FF4:f{1|0.5|-0.25|0.3}
PON_FUNC(0x0006D1A6) void __thiscall SkAI_AlignTargetWith(SkAI* self, SkAI* other, u32 mode, const f32* p) {
    f32 myHeading = (f32)-Vec3_HeadingXDegrees((Vec3*)self->matrix);
    f32 otherHeading = (f32)-Vec3_HeadingXDegrees((Vec3*)other->matrix);
    f32 n = (f32)(s32)(mode & 0xFF);
    switch (mode & 0xE000) {
    case 0x2000:
    case 0x4000:
    case 0x6000:
    case 0xA000:
    case 0xC000:
    case 0xE000:
        return;
    case 0x8000: {
        Vec3 v;
        v.x = 0.0f;
        v.y = p[2];
        v.z = p[0];
        f32 diff;
        if (Sk_ModelHeights(self, other, &diff))
            v.y = p[2] - diff;
        Vec3_RotateYApprox(&v, 0.0f - (0.0f - myHeading - p[1]));
        v.y = self->target.y + v.y - other->target.y;
        v.x = self->target.x + v.x - other->target.x;
        v.z = self->target.z + v.z - other->target.z;
        f32 t = Sk_Wrap180(p[3] + myHeading - otherHeading);
        SK_FIELD(u32, self, 0x5F8) &= ~8u;
        SK_FIELD(f32, self, 0x6B0) = 0.0f;
        SK_FIELD(f32, self, 0x6B4) = 0.0f;
        SK_FIELD(f32, self, 0x6B8) = 0.0f;
        SK_FIELD(f32, self, 0x6BC) = 0.0f;
        SK_FIELD(f32, self, 0x6C0) = 0.0f;
        SK_FIELD(f32, self, 0x6AC) = 0.0f;
        SK_FIELD(u32, other, 0x5F8) &= ~8u;
        f32 inv = 1.0f / n;
        SK_FIELD(f32, other, 0x6AC) = n;
        SK_FIELD(f32, other, 0x6B0) = inv * v.x;
        SK_FIELD(f32, other, 0x6B4) = inv * v.y;
        SK_FIELD(f32, other, 0x6B8) = v.z * inv;
        SK_FIELD(f32, other, 0x6C0) = 0.0f;
        SK_FIELD(f32, other, 0x6BC) = t / n;
        break;
    }
    default:
        break;
    }
    if (mode & 0x100) {
        SK_FIELD(f32, other, 0x6C0) = 0.0f;
        SK_FIELD(f32, other, 0x6BC) = 0.0f;
    }
    if (mode & 0x200) {
        SK_FIELD(f32, self, 0x6C0) = 0.0f;
        SK_FIELD(f32, self, 0x6BC) = 0.0f;
    }
    if (SK_FIELD(f32, self, 0x6AC) == 0.0f || SK_FIELD(f32, self, 0x6BC) == 0.0f)
        return;
    f32 rx = self->pos.x - self->target.x;
    f32 ry = self->pos.y - self->target.y;
    f32 rz = self->pos.z - self->target.z;
    double angle = (double)SK_FIELD(f32, self, 0x6BC) * (double)SK_FIELD(f32, self, 0x6AC) * (double)0.017453292f;
    f32 s = (f32)sin(angle);
    f32 c = (f32)cos((double)(f32)angle);
    SK_FIELD(u32, self, 0x5F8) &= ~8u;
    f32 dx = rx - (rx * c - rz * s);
    f32 dy = ry - ry;
    f32 dz = rz - (rz * c + rx * s);
    f32 k = 1.0f / SK_FIELD(f32, self, 0x6AC);
    Vec3* velocity = &SK_FIELD(Vec3, self, 0x6B0);
    velocity->x = velocity->x + dx * k;
    velocity->y = velocity->y + dy * k;
    velocity->z = velocity->z + dz * k;
}

// ==== chains and lines of sight =====================================================================
// The action state of an AI from its first animation's action (+0x34 -> +0x26).
static inline s32 Sk_AnimState(SkAI* ai) {
    u8* a = (u8*)ai->anim;
    if (a != NULL && SK_FIELD(u8*, a, 0x34) != NULL)
        return SK_FIELD(s8, SK_FIELD(u8*, a, 0x34), 0x26);
    return 0;
}

// Fixture "unchain": this AI (actor, brain), chain member 0x4C000000.
// PON_FIXTURE unchain: poke=0x4F00051C:0x4B000000 poke=0x4B00016C:0x4B800000 poke=0x4F000780:{0x4C000000|0x4C000000|0}
// PON_FIXTURE unchain: poke=0x4C00041C:0x4B001000 poke=0x4B00116C:0x4B801000 poke=0x4F000784:{0|0|0x4C009000}
// PON_FIXTURE unchain: poke=0x4F0007D4:{0x40100000|0} poke=0x40100034:{0x40110000|0} poke=0x40110024:{0x00050000|0x000B0000|0xFF000000|0x000A0000}
// PON_FIXTURE unchain: poke=0x4C0007D4:{0x40200000|0} poke=0x40200034:0x40210000 poke=0x40210024:{0x00030000|0x000C0000}
// PON_FIXTURE unchain: poke=0x4C000680:{0|0x4C001000} poke=0x4C001680:0 poke=0x4F000794:{3|11|10} poke=0x4C000794:{2|20}
// PON_FIXTURE unchain: poke=0x4F0006F8:{0|2} poke=0x4C0005F8:{0|2|0x4000000} poke=0x4F0006B8:{0x4D000000|0} poke=0x4C0005B8:{0x4D100000|0}
// PON_FIXTURE unchain: poke=0x4D000014:0x42C80000 poke=0x4D100014:0x42B40000
// PON_TEST: conv=thiscall ret=void use=unchain seeds=192
PON_FUNC(0x0006D51F) void __thiscall SkAI_Unchain(SkAI* self) {
    SkBrain_ExtendTime(self->actor->brain, 0x1E);
    if (self->chainNext != NULL)
        SkBrain_ExtendTime(self->chainNext->actor->brain, 0x1E);
    if (self->chainParent == NULL)
        self->m_694 = Sk_AnimState(self);
    f32 h = 1.0f;
    if (self->m_694 < 11 && !(SK_FIELD(u8, self, 0x5F8) & 2) && self->model != NULL)
        h = self->model->height;
    self->height = h;
    SkAI* next = self->chainNext;
    if (next != NULL) {
        SK_FIELD(u8, next, 0x5DB) &= 0xBF;
        next = self->chainNext;
        if (next->chainNext == NULL)
            next->m_694 = Sk_AnimState(next);
        next = self->chainNext;
        f32 h2 = 1.0f;
        if (next->m_694 < 11 && !(SK_FIELD(u8, next, 0x5F8) & 2) && next->model != NULL)
            h2 = next->model->height;
        next->height = h2;
        self->chainNext->chainParent = NULL;
    }
    self->chainNext = NULL;
}

// The collision sweep (SX3Collide.cpp) with all thirteen pushed words.
void* SkSweep_00047263(Vec3* start, Vec3* end, f32 radius, s32 a4, s32 a5, s32 a6, void* collider, u32 mask,
                       u32 flags, s32 a10, s32 a11, s32 a12, s32 a13);
PON_REF(0x00047263, &SkSweep_00047263);

// A sweep from `from` to `to` with the actor's collider (+0x1B0), its +0xEC
// cleared around it; true when it hit (+0xBC bit 0).
static inline u8 Sk_SweepBlocked(SkAI* self, Vec3* from, Vec3* to, u32 mask) {
    f32* skin = &SK_FIELD(f32, SK_FIELD(u8*, self->actor, 0x1B0), 0xEC);
    f32 saved = *skin;
    *skin = 0.0f;
    SkSweep_00047263(from, to, 0.0f, 0, 0, 0, SK_FIELD(void*, self->actor, 0x1B0), mask, 0x40081000, 0, 0, 0, 0);
    SK_FIELD(f32, SK_FIELD(u8*, self->actor, 0x1B0), 0xEC) = saved;
    return SK_FIELD(u8, SK_FIELD(u8*, self->actor, 0x1B0), 0xBC) & 1;
}

// Fixture "los": this AI (actor 0x4B000000, collider 0x4B900000), other
// 0x4C000000 (actor 0x4B001000); the cached result at +0x40C/+0x410.
// PON_FIXTURE los: poke=0x4F00051C:0x4B000000 poke=0x4B0001B0:0x4B900000 poke=0x4B9000EC:0x41200000
// PON_FIXTURE los: poke=0x4B9000BC:{0|1|0|0x100} poke=0x4C00041C:0x4B001000 poke=0x4B000088:{0|0|0|1} poke=0x4B001088:{0|0|0|1}
// PON_FIXTURE los: poke=0x4C000410:{0|0x4F000100|0x4F000100} poke=0x4C00040C:{100|95|80|90} poke=0x4B001094:100
// PON_FIXTURE los: poke=0x4F000510:{0|0x4C000000} poke=0x4F00050C:{97|50} poke=0x4B000094:105
// PON_FIXTURE los: poke=0x4C0006F8:{0|0x10000|0x10001} poke=0x4F0006F8:{0|0x10000} poke=0x4F0006D8:{0|0x04000000}
// PON_FIXTURE los: poke=0x4F000170:0x41200000 poke=0x4F000174:0x40000000 poke=0x4C000174:0x41000000
// PON_TEST: conv=thiscall args={0x4C000000|0x4C000000|0},{0|0|0x40100000} ret=bool use=los seeds=384
// PON_TEST: poke=0x40100004:0x42C80000 stub=0x00047263:{0} deref=0x00047263:0:12 deref=0x00047263:1:12
PON_FUNC(0x0006D63C) u8 __thiscall SkAI_IsLineBlocked(SkAI* self, SkAI* other, const Vec3* offset) {
    u32 mask = (self->flags5D8 & 0x04000000) ? 0xB000 : 0xF000;
    if (offset != NULL) {
        Vec3 from = self->pos;
        Vec3 to = other->pos;
        from.y = offset->y;
        to.y = offset->y;
        return Sk_SweepBlocked(self, &from, &to, mask);
    }
    if (other == NULL || (SK_FIELD(u8, self->actor, 0x88) & 1))
        return 0;
    SkActor* otherActor = other->actor;
    if (SK_FIELD(u8, otherActor, 0x88) & 1)
        return 0;
    if (SK_FIELD(SkAI*, other, 0x410) == self && SK_FIELD(s32, otherActor, 0x94) - SK_FIELD(s32, other, 0x40C) < 10)
        return (SK_FIELD(u32, other, 0x5F8) & 0x10000) >> 16;
    if (SK_FIELD(SkAI*, self, 0x410) == other && SK_FIELD(s32, self->actor, 0x94) - SK_FIELD(s32, self, 0x40C) < 10)
        return (SK_FIELD(u32, self, 0x5F8) & 0x10000) >> 16;
    SK_FIELD(s32, other, 0x40C) = SK_FIELD(s32, otherActor, 0x94);
    SK_FIELD(SkAI*, other, 0x410) = self;
    Vec3 from = self->pos;
    Vec3 to = other->pos;
    from.y = from.y + 50.0f;
    to.y = to.y + 50.0f;
    u8 blocked = 0;
    if (Sk_SweepBlocked(self, &from, &to, mask)) {
        blocked = 1;
    } else {
        Vec3 from2 = self->pos;
        Vec3 to2 = other->pos;
        from2.y = from2.y + 150.0f;
        to2.y = to2.y + 150.0f;
        if (Sk_SweepBlocked(self, &from2, &to2, mask))
            blocked = 1;
    }
    u32* flags = &SK_FIELD(u32, other, 0x5F8);
    *flags ^= ((u32)blocked << 16 ^ *flags) & 0x10000;
    return blocked;
}

// ==== turning ======================================================================================
// The highest turn speed (+0x238) in the AI's chain (WeaponScript.cpp).
struct SkWsAI {
    f32 ChainMax238_0002E04A();
};
PON_REF(0x0002E04A, &SkWsAI::ChainMax238_0002E04A);
extern "C" double fabs(double x);

// The heading (degrees) from the AI to a point, as the turn code computes it.
static inline f32 Sk_HeadingTo(SkAI* self, const Vec3* p) {
    f32 dx = (f32)((x87)p->x - (x87)self->pos.x);
    return (f32)-(Atan2_00027528(dx, 0.0f - (p->z - self->pos.z)) * (x87)57.2957763671875f);
}

// PON_FIXTURE turn: poke=0x40100000:{0x42C80000|0x4CBEBC20|0xC1200000} poke=0x40100008:{0x41200000|0xC2C80000}
// PON_FIXTURE turn: poke=0x4F000170:0x3DCCCCCD poke=0x4F000178:0x41A00000
// PON_TEST: conv=thiscall args=0x40100000 ret=void use=turn seeds=192 stub=0x0006ACDD:{0}
// PON_TEST: stub=0x00027528:f{0|1|-1.5707963267948966|3.141592653589793|9.5|-12.4}
// PON_TEST: stub=0x000680A4:f{0|90|-179.5|300|-400.25|1000|33.123456789012345}
PON_FUNC(0x0006D93E) void __thiscall SkAI_TurnTowards(SkAI* self, const Vec3* point) {
    Vec3 p = *point;
    f32 heading = Sk_HeadingTo(self, &p);
    f32 d = (f32)((x87)heading - Vec3_HeadingXDegrees((Vec3*)self->matrix));
    d = Sk_Wrap180(d);
    SkAI_TurnDegrees(self, d);
}

// PON_FIXTURE turnlim: poke=0x4F000784:{0|0|0|0x4C000000} poke=0x4F000780:{0|0|0|0x4C000000}
// PON_FIXTURE turnlim: poke=0x4F000958:{0|0|0x3F800000|0x7FC00000} poke=0x4F00095C:{0x40000000|0}
// PON_FIXTURE turnlim: poke=0x002EEC5C:0x4A200000 poke=0x4A2002B0:{0x3F800000|0x40000000}
// PON_TEST: conv=thiscall args=0x40100000,{0|0x41200000|0xC3480000},int,int,int ret=void use=turn,turnlim seeds=384
// PON_TEST: stub=0x0006ACDD:{0} stub=0x00027528:f{0|1|-1.5707963267948966|3.141592653589793|9.5|-12.4}
// PON_TEST: stub=0x000680A4:f{0|90|-179.5|300|-400.25|1000|33.123456789012345} stub=0x0002E04A:f{2|0.5|10|0}
// PON_TEST: stub=0x001F9F1B:f{0|30|45|60|100}
PON_FUNC(0x0006D9F5) void __thiscall SkAI_TurnTowardsLimited(SkAI* self, const Vec3* point, f32 extra, s32 a3,
                                                               s32 a4, s32 a5) {
    if (self->chainParent != NULL || self->chainNext != NULL)
        return;
    Vec3 p = *point;
    f32 heading = Sk_HeadingTo(self, &p);
    x87 mine = Vec3_HeadingXDegrees((Vec3*)self->matrix) + (x87)extra;
    f32 d = (f32)((x87)heading - mine);
    if (SK_FIELD(f32, self, 0x858) != 0.0f)
        d = (f32)(Atan2_00027528(SK_FIELD(f32, self, 0x85C), 0.0f - SK_FIELD(f32, self, 0x858)) *
                      (x87)57.2957763671875f +
                  (x87)d);
    d = Sk_Wrap180(d);
    f32 speed = (f32)((x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0));
    f32 limit = speed;
    if (SK_FIELD(f32, self, 0x858) != 0.0f && (x87)fabs((double)d) > (x87)45.0f)
        limit = speed * 2.0f;
    f32 lo = limit * -5.0f;
    if (lo > d)
        d = lo;
    f32 hi = limit * 5.0f;
    if (d > hi)
        d = hi;
    SkAI_TurnDegrees(self, d);
}

// ==== action variants and chains ====================================================================
// Fixture "prio": table 0x40100000 (+0x68 columns, +0x6C matrix 0x40200000).
// PON_FIXTURE prio: poke=0x4F000520:0x40100000 poke=0x40100068:{3|4} poke=0x4010006C:0x40200000
// PON_FIXTURE prio: poke=0x40200000:0x01FF0502 poke=0x40200004:0x7F800304 poke=0x40200008:0x02030405 poke=0x4020000C:0x06070809
// PON_TEST: conv=thiscall args={0|1|2|3},{0|1|2} ret=int use=prio seeds=96
PON_FUNC(0x0006DB8C) s32 __thiscall SkAI_ActionPriority(SkAI* self, s32 column, s32 row) {
    u8* table = (u8*)self->actionTable;
    return (s8)SK_FIELD(u8*, table, 0x6C)[SK_FIELD(s32, table, 0x68) * row + column];
}

// PON_FIXTURE variants: poke=0x4F0006E8:{0|1|2} poke=0x40300028:{0|1|2|3} poke=0x4030002C:{0x40310000|0}
// PON_FIXTURE variants: poke=0x40310028:{2|3|0} poke=0x4031002C:{0x40320000|0} poke=0x40320028:1 poke=0x4032002C:0
// PON_FIXTURE variants: poke=0x40300030:{0x10|0} poke=0x40310030:{0x10|0} poke=0x40320030:0x10
// PON_TEST: conv=thiscall args={0x40300000|0x40300000|5|0} ret=ptr use=prio,variants seeds=192 execute=0x000696B5,0x0006DB8C
PON_FUNC(0x0006DBA8) u8* __thiscall SkAI_BestVariant(SkAI* self, u8* action) {
    if (!Sk_IsBadId((s32)action))
        return NULL;
    s32 best = -1;
    u8* pick = action;
    if (action == NULL)
        return NULL;
    s32 row = SK_FIELD(s32, self, 0x5E8);
    for (u8* a = action; a != NULL; a = SK_FIELD(u8*, a, 0x2C)) {
        s32 v = SkAI_ActionPriority(self, a[0x28], row);
        if (v > best) {
            pick = a;
            best = v;
        }
    }
    if (pick != NULL && SK_FIELD(u32, pick, 0x30) != 0)
        return pick;
    return NULL;
}

// PON_FIXTURE keyed: poke=0x40100058:{3|1|0} poke=0x4010005C:0x40400000 poke=0x40400000:{7|5} poke=0x40400004:{0|1}
// PON_FIXTURE keyed: poke=0x4040004C:{7|7|2} poke=0x40400050:{2|3} poke=0x40400098:7 poke=0x4040009C:{1|2}
// PON_TEST: conv=thiscall args={0|1|2},{0x40500000|0},{0x40600000|0},{7|5|9} ret=void use=prio,keyed seeds=192
// PON_TEST: execute=0x0006DB8C
PON_FUNC(0x0006DC04) void __thiscall SkAI_FindKeyedRecord(SkAI* self, s32 row, void** where, u32* value, s32 key) {
    u8* table = (u8*)self->actionTable;
    s32 best = -1;
    u8* found = NULL;
    s32 n = SK_FIELD(s32, table, 0x58);
    if (n <= 0)
        return;
    u8* rec = SK_FIELD(u8*, table, 0x5C);
    for (; n != 0; n--, rec += 0x4C) {
        if (SK_FIELD(s32, rec, 0) != key)
            continue;
        s32 v = SkAI_ActionPriority(self, SK_FIELD(s32, rec, 4), row);
        if (found == NULL || v > best) {
            found = rec;
            best = v;
        }
    }
    if (found == NULL)
        return;
    if (where != NULL)
        *where = found + 0xC;
    if (value != NULL)
        *value = SK_FIELD(u32, found, 8);
}

// Fixture "chainto": this AI (actor 0x4B000000) and other 0x4C000000
// (actor 0x4B001000); faction checks are stubs.
// PON_FIXTURE chainto: poke=0x4F00051C:0x4B000000 poke=0x4C00041C:0x4B001000 poke=0x4B000144:0x4B800000 poke=0x4B001144:0x4B801000
// PON_FIXTURE chainto: poke=0x4B80002C:{5|6} poke=0x4B80102C:5 poke=0x4B00016C:0x4B900000 poke=0x4B00116C:0x4B901000
// PON_FIXTURE chainto: poke=0x4F000784:{0|0|0x4C002000|0x4C000000} poke=0x4C002684:{0|0x4C000000|0x4C003000} poke=0x4C000684:{0|0|0|0x4C003000}
// PON_FIXTURE chainto: poke=0x4F000780:{0|0|0|0x4C004000} poke=0x4C000680:{0|0x4C005000} poke=0x4C005680:0
// PON_FIXTURE chainto: poke=0x4C002680:0x4F000100 poke=0x002EEC54:0x4A000000 poke=0x4A000000:{0|0x10}
// PON_FIXTURE chainto: poke=0x4C003684:0 poke=0x4C003680:0 poke=0x4C00341C:0x4B002000 poke=0x4C004684:0 poke=0x4C004680:0
// PON_FIXTURE chainto: poke=0x4C00241C:0x4B002000 poke=0x4B002144:0x4B802000 poke=0x4B80202C:5 poke=0x4B00216C:0x4B902000
// PON_FIXTURE chainto: poke=0x4F0006F8:{0|1|0x81} poke=0x4C0005F8:{0|2}
// PON_TEST: conv=thiscall args={0x4C000000|0x4C000000|0},{0|1|0x100|0x101} ret=void use=chainto seeds=384
// PON_TEST: stub=0x0009C298:{0|1} stub=0x0006D51F:{0}
PON_FUNC(0x0006DC70) void __thiscall SkAI_Chain(SkAI* self, SkAI* other, u8 flag) {
    if (other == NULL)
        return;
    SkAI** top = &SK_FIELD(SkAI*, other, 0x68C);
    *top = self;
    while ((*top)->chainParent != NULL)
        *top = (*top)->chainParent;
    if (other->chainParent != NULL || self->chainNext != NULL)
        return;
    for (SkAI* p = self->chainParent; p != NULL; p = p->chainParent) {
        if (p == other) {
            SkAI_Unchain(p);
            return;
        }
    }
    SK_FIELD(u32, other, 0x5F8) |= 0x80;
    SK_FIELD(u32, self, 0x5F8) |= 0x80;
    self->chainNext = other;
    SkAI** root = &SK_FIELD(SkAI*, self, 0x660);
    if (self->chainParent != NULL) {
        *root = self->chainParent;
        while ((*root)->chainParent != NULL)
            *root = (*root)->chainParent;
    } else {
        *root = other;
        while ((*root)->chainNext != NULL)
            *root = (*root)->chainNext;
    }
    if (!(SK_FIELD(u8, g_skGamePointers_002EEC54, 0) & 0x10)) {
        SkActor* a = (*root)->actor;
        SkActor* b = self->actor;
        if (a->typeInfo->m_2C == b->typeInfo->m_2C)
            a->brain->faction->Check_0009C298(b->brain->faction);
    }
    SK_FIELD(u32, self, 0x5F8) ^= ((u32)flag ^ SK_FIELD(u32, self, 0x5F8)) & 1;
    other->chainParent = self;
    SkAI** head = &SK_FIELD(SkAI*, other, 0x688);
    *head = self;
    while ((*head)->chainParent != NULL)
        *head = (*head)->chainParent;
    SkAI** otherRoot = &SK_FIELD(SkAI*, other, 0x660);
    *otherRoot = self;
    while ((*otherRoot)->chainParent != NULL)
        *otherRoot = (*otherRoot)->chainParent;
    if (!(SK_FIELD(u8, g_skGamePointers_002EEC54, 0) & 0x10)) {
        SkActor* a = (*otherRoot)->actor;
        SkActor* b = other->actor;
        if (b->typeInfo->m_2C == a->typeInfo->m_2C)
            b->brain->faction->Check_0009C298(a->brain->faction);
    }
    self->height = 1.0f;
    self->m_694 = 11;
    other->height = 1.0f;
    other->m_694 = 11;
    SK_FIELD(SkAI*, other, 0x650) = self;
    SK_FIELD(f32, self, 0x248) = -0.1f;
    if (self->chainNext != NULL)
        SK_FIELD(f32, self->chainNext, 0x248) = -0.1f;
}

// PON_FIXTURE setturn: poke=0x4F0007A8:{0|0x42B40000|0xC3B40000} poke=0x4F0007AC:{0|0x41200000|0xBF800000|0x7FC00000}
// PON_TEST: conv=thiscall args={1|10|0},{0|0x43480000|0xC3E10000|0x447A0000} ret=void use=setturn seeds=192
PON_FUNC(0x0006DE9C) void __thiscall SkAI_SetTurn(SkAI* self, s32 frames, f32 target) {
    f32* start = &SK_FIELD(f32, self, 0x6A8);
    f32 d = 0.0f - (*start - target);
    *start = 0.0f;
    d = Sk_Wrap180(d);
    if (0.0f >= SK_FIELD(f32, self, 0x6AC)) {
        f32 n = (f32)frames;
        SK_FIELD(u32, self, 0x5F8) |= 8;
        SK_FIELD(f32, self, 0x6AC) = n;
        SK_FIELD(f32, self, 0x6BC) = 0.0f;
        SK_FIELD(f32, self, 0x6C0) = d / n;
        SK_FIELD(f32, self, 0x6B0) = 0.0f;
        SK_FIELD(f32, self, 0x6B4) = 0.0f;
        SK_FIELD(f32, self, 0x6B8) = 0.0f;
    } else {
        SK_FIELD(f32, self, 0x6C0) = d / SK_FIELD(f32, self, 0x6AC);
    }
}

// The corridor of an actor (AIHeader.cpp): a point, its corner and the next
// corner, the half width.
void SkGetCorridor_000854C2(SkActor* actor, Vec3* point, Vec3* corner, Vec3* nextCorner, f32* halfWidth, f32* a6);
PON_REF(0x000854C2, &SkGetCorridor_000854C2);
// Vector length (thiscall, another file), unrounded.
x87 __thiscall SkVec3_Length_00019E36(const Vec3* v);
PON_REF(0x00019E36, &SkVec3_Length_00019E36);

// PON_FIXTURE corr: out=0x000854C2:2@0:float out=0x000854C2:2@4:float out=0x000854C2:2@8:float
// PON_FIXTURE corr: out=0x000854C2:3@0:float out=0x000854C2:3@4:float out=0x000854C2:3@8:float
// PON_FIXTURE corr: poke=0x4F000170:0x41200000 poke=0x4F000174:0x3DCCCCCD poke=0x4F000178:0xC2C80000
// PON_TEST: conv=thiscall args={0|1|0x100} ret=double use=corr seeds=192 stub=0x00019E36:f{100|1|0.5|1e-3|33.333333333}
// PON_TEST: deref=0x00019E36:ecx:12
PON_FUNC(0x0006DF43) x87 __thiscall SkAI_CorridorDistance(SkAI* self, u8 along) {
    Vec3 corner;
    Vec3 next;
    Vec3 point;
    f32 width;
    corner.x = 100.0f;
    corner.y = 0.0f;
    corner.z = 0.0f;
    next.x = 100.0f;
    next.y = 0.0f;
    next.z = 100.0f;
    SkGetCorridor_000854C2(self->actor, &point, &corner, &next, &width, &width);
    Vec3 d;
    d.x = next.x - corner.x;
    d.y = next.y - corner.y;
    d.z = next.z - corner.z;
    Vec3 dir = d;
    f32 len = (f32)SkVec3_Length_00019E36(&dir);
    f32 inv = 1.0f / len;
    f32 nx = d.x * inv;
    f32 ny = d.y * inv;
    f32 nz = d.z * inv;
    f32 t = (self->pos.z - corner.z) * nz + (self->pos.y - corner.y) * ny + (self->pos.x - corner.x) * nx;
    if (along)
        return t;
    return (x87)len - (x87)t;
}

// ==== per-frame state ===============================================================================
// The level's physics (SX2CharacterController.cpp): removes an actor's ragdoll.
struct SkPhysics {
    void RemoveRagdoll_000FCB83(SkActor* actor);
    void DeactivateRagdoll_000FC900(SkActor* actor);     // SX2Physics_DeactivateRagdoll
    void UpdateRagdoll_000FC87C(SkActor* actor, Mat4* bones);   // SX2Physics_UpdateRagdoll
};
PON_REF(0x000FC87C, &SkPhysics::UpdateRagdoll_000FC87C);
PON_REF(0x000FCB83, &SkPhysics::RemoveRagdoll_000FCB83);
PON_REF(0x000FC900, &SkPhysics::DeactivateRagdoll_000FC900);
// Hurts the actor of `ai` (type, ai, amount pointer); a float in ST0 (another file).
x87 SkActor_Hurt_000B65AB(s32 type, SkAI* ai, f32* amount);
PON_REF(0x000B65AB, &SkActor_Hurt_000B65AB);
// The focus record of an object (+0xAC: a signed byte) (another file).
struct SkFocusOwner {
    u8* GetFocusInfo_000AF102();
    void Fn_000B2046(f32 amount);
};
PON_REF(0x000AF102, &SkFocusOwner::GetFocusInfo_000AF102);
PON_REF(0x000B2046, &SkFocusOwner::Fn_000B2046);

// Fixture "phys": this AI (actor 0x4B000000, brain 0x4B800000), the
// gamepointers, the player state and two spring records.
// PON_FIXTURE phys: poke=0x4F00051C:0x4B000000 poke=0x4B00016C:{0x4B800000|0x4B800000|0} poke=0x002EEC54:0x4A000000
// PON_FIXTURE phys: poke=0x4A000144:{0x4B009000|0x4B000000} poke=0x002CF220:0x40D00000 poke=0x40D001A8:{0|1}
// PON_FIXTURE phys: poke=0x4F0006D4:{0|4|0x80000|0x400000|0x400004} poke=0x4F000760:{0|0x4C000000}
// PON_FIXTURE phys: poke=0x4F00048C:0x41200000 poke=0x4F000490:0x3F800000 poke=0x4F000494:0xC0000000 poke=0x4F000498:0x3DCCCCCD
// PON_FIXTURE phys: poke=0x4F00049C:0x3F800000 poke=0x4F0004A0:0x3E99999A poke=0x4F0004A4:0x40000000 poke=0x4F0004A8:0x3F000000
// PON_FIXTURE phys: poke=0x4F0004AC:0x3F4CCCCD poke=0x4F0004B0:0x3E4CCCCD poke=0x4F0004B4:0x3E800000 poke=0x4F0004B8:0x3F333333
// PON_FIXTURE phys: poke=0x4F0006E0:{0|0x800000} poke=0x4F0006D8:{0|0x04000000|0x00004000} poke=0x4B8000B1:{0|0x80}
// PON_FIXTURE phys: poke=0x002EF594:0x4A100000 poke=0x4A100314:{0|3} poke=0x4F000784:{0|0x4C001000} poke=0x4F000780:{0|0x4C002000}
// PON_FIXTURE phys: poke=0x4F000350:{6|5|10} poke=0x4B000144:0x4B810000 poke=0x4B810048:0x4B820000 poke=0x4B820040:{0x4B830000|0}
// PON_FIXTURE phys: poke=0x002EEC5C:0x4A200000 poke=0x4A2002B0:{0x3F800000|0x3E800000} poke=0x4A0001BC:0x4A300000
// PON_FIXTURE phys: poke=0x4B000088:{0|0x10} poke=0x4B8001D8:{0x4B840000|0} poke=0x4B84008A:{2|0} poke=0x4F0003BC:{0x41F00000|0x41000000}
// PON_FIXTURE phys: poke=0x4B0003EC:{0x4B100000|0} poke=0x4B000420:{0|0x4B200000} poke=0x4B100080:{0x4B101000|0}
// PON_FIXTURE phys: poke=0x4B101080:0 poke=0x4B100144:0x4B110000 poke=0x4B101144:0x4B111000 poke=0x4B110028:{0x11|0x13|5}
// PON_FIXTURE phys: poke=0x4B111028:{0x19|0xD} poke=0x4B8002D7:{2|0} poke=0x4B10043C:0x4B120000 poke=0x4B10143C:0x4B121000
// PON_TEST: conv=thiscall ret=void use=phys seeds=512 stub=0x000AF102:{0x4B850000} poke=0x4B8500AC:{0x05|0xFB}
PON_FUNC(0x0006E059) void __thiscall SkAI_UpdatePhysicsState(SkAI* self) {
    u32 f = self->flags5D4;
    bool ragdoll;
    if (f & 4)
        ragdoll = SK_FIELD(SkAI*, self, 0x660) != NULL;
    else if (g_skGamePointers_002EEC54->playerActor == self->actor)
        ragdoll = SK_FIELD(s32, g_skPlayer_002CF220, 0x1A8) != 0;
    else
        ragdoll = (f & 0x80000) != 0;
    if (ragdoll)
        SK_FIELD(u32, self, 0x5E0) |= 0x400000;
    else
        SK_FIELD(u8, self, 0x5E2) &= 0xBF;
    u8* m = (u8*)self + 0x38C;
    for (s32 k = 2; k != 0; k--, m += 0x30) {
        SK_FIELD(f32, m, 0x0) = SK_FIELD(f32, m, 0x10) + SK_FIELD(f32, m, 0x0);
        SK_FIELD(f32, m, 0x4) = SK_FIELD(f32, m, 0x14) + SK_FIELD(f32, m, 0x4);
        SK_FIELD(f32, m, 0x8) = SK_FIELD(f32, m, 0x8) + SK_FIELD(f32, m, 0x18);
        SK_FIELD(f32, m, 0x10) = SK_FIELD(f32, m, 0x10) * SK_FIELD(f32, m, 0x24);
        SK_FIELD(f32, m, 0x14) = SK_FIELD(f32, m, 0x14) * SK_FIELD(f32, m, 0x24);
        SK_FIELD(f32, m, 0x18) = SK_FIELD(f32, m, 0x18) * SK_FIELD(f32, m, 0x24);
        f32 dx = g_skOrigin.x - SK_FIELD(f32, m, 0x0);
        f32 dy = g_skOrigin.y - SK_FIELD(f32, m, 0x4);
        f32 dz = g_skOrigin.z - SK_FIELD(f32, m, 0x8);
        f32 ax = SK_FIELD(f32, m, 0x28) * dx;
        f32 ay = SK_FIELD(f32, m, 0x28) * dy;
        f32 az = SK_FIELD(f32, m, 0x28) * dz;
        SK_FIELD(f32, m, 0x10) = SK_FIELD(f32, m, 0x10) + ax;
        SK_FIELD(f32, m, 0x14) = SK_FIELD(f32, m, 0x14) + ay;
        SK_FIELD(f32, m, 0x18) = SK_FIELD(f32, m, 0x18) + az;
        f32 a = SK_FIELD(f32, m, 0xC) + SK_FIELD(f32, m, 0x1C);
        f32 spring = (0.0f - a) * SK_FIELD(f32, m, 0x2C);
        SK_FIELD(f32, m, 0xC) = a;
        SK_FIELD(f32, m, 0x1C) = spring + SK_FIELD(f32, m, 0x20) * SK_FIELD(f32, m, 0x1C);
    }
    if (!(SK_FIELD(u8, self, 0x5E2) & 0x80) && (self->flags5D8 & 0x04000000)) {
        u8* brain = (u8*)self->actor->brain;
        if (!(brain[0xB1] & 0x80))
            SK_FIELD(f32, brain, 0x244) = 0.0f;
    }
    if (g_skDebugSettings_002EF594->levelType == 3)
        self->flags5D4 = (self->flags5D4 & 0xFDEFFF7E) | 4;
    if (!(self->flags5D4 & 0x400000))
        return;
    if (self->chainParent == NULL && self->chainNext == NULL && SK_FIELD(s32, self, 0x250) >= 6) {
        SkActor* actor = self->actor;
        if (SK_FIELD(u8*, SK_FIELD(u8*, actor->typeInfo, 0x48), 0x40) != NULL &&
            SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0) > 0.5f) {
            SK_FIELD(SkPhysics*, g_skGamePointers_002EEC54, 0x1BC)->RemoveRagdoll_000FCB83(actor);
            SK_FIELD(s32, self, 0x250) = -2;
        }
    }
    self->actor->health = 0.0f;
    SkActor* actor = self->actor;
    if (!(actor->flags88 & 0x10) && actor->brain != NULL) {
        SkFocusOwner* owner = SK_FIELD(SkFocusOwner*, actor->brain, 0x1D8);
        if (owner != NULL && (SK_FIELD(u8, owner, 0x8A) & 2)) {
            s32 v = (s8)owner->GetFocusInfo_000AF102()[0xAC];
            SK_FIELD(SkFocusOwner*, self->actor->brain, 0x1D8)->Fn_000B2046((f32)v);
        }
    }
    if (!(SK_FIELD(f32, self, 0x2BC) >= 30.0f))
        return;
    actor = self->actor;
    if (actor == g_skGamePointers_002EEC54->playerActor || SK_FIELD(SkActor*, actor, 0x3EC) == NULL)
        return;
    if (actor->link != NULL && !(self->flags5D8 & 0xFE4000))
        SkActor_Hurt_000B65AB(0x24, self, NULL);
    SkActor_Hurt_000B65AB(9, self, NULL);
    SK_FIELD(s32, self->actor, 0x424) = 0;
    SK_FIELD(s32, self->actor, 0x430) = 0;
    SK_FIELD(s32, self->actor, 0x42C) = 0;
    SK_FIELD(s32, self->actor, 0x428) = 0;
    for (SkActor* x = SK_FIELD(SkActor*, self->actor, 0x3EC); x != NULL; x = x->next) {
        s32 t = x->typeInfo->m_28;
        if (t != 0x11 && t != 0xD && t != 0x17 && t != 0x18 && t != 0x19 && t != 0x13)
            continue;
        if (SK_FIELD(u8, self->actor->brain, 0x2D7) & 2) {
            u8** obj = &SK_FIELD(u8*, x, 0x43C);
            SK_FIELD(f32, *obj, 0x98) = 300.0f;
            SK_FIELD(u16, *obj, 0x9E) = 0;
            SK_FIELD(u16, *obj, 0x9C) = 0;
            x->health = 0.0f;
        }
        SK_FIELD(u8, x, 0x8B) |= 0x40;
    }
}

// A wall probe sweep with the actor's collider; returns the result bits (+0xBC).
static inline u32 Sk_ProbeSweep(SkAI* self, Vec3* from, Vec3* to, u32 mask) {
    f32* skin = &SK_FIELD(f32, SK_FIELD(u8*, self->actor, 0x1B0), 0xEC);
    f32 saved = *skin;
    *skin = 0.0f;
    SkSweep_00047263(from, to, 0.0f, 0, 0, 0, SK_FIELD(void*, self->actor, 0x1B0), mask, 0x40001000, 0, 0, 0, 0);
    SK_FIELD(f32, SK_FIELD(u8*, self->actor, 0x1B0), 0xEC) = saved;
    return SK_FIELD(u32, SK_FIELD(u8*, self->actor, 0x1B0), 0xBC);
}

// The sweep through the probe point along the current direction.
static inline u32 Sk_ProbeCentre(SkAI* self, u32 mask) {
    Vec3* dir = &SK_FIELD(Vec3, self, 0x368);
    Vec3* at = &SK_FIELD(Vec3, self, 0x374);
    Vec3 from;
    Vec3 to;
    from.x = dir->x + at->x;
    from.y = dir->y + at->y;
    from.z = dir->z + at->z;
    to.x = at->x - dir->x;
    to.y = at->y - dir->y;
    to.z = at->z - dir->z;
    return Sk_ProbeSweep(self, &from, &to, mask);
}

// Fixture "probe": this AI (actor 0x4B000000, collider 0x4B900000, its hit
// normals at +0x7C/+0x88), direction, probe point, width; sweep results.
// PON_FIXTURE probe: poke=0x4F00051C:0x4B000000 poke=0x4B0001B0:0x4B900000 poke=0x4B9000EC:0x41200000
// PON_FIXTURE probe: poke=0x002EEC54:0x4A000000 poke=0x4A000144:0x4B009000 poke=0x4B009178:{0x4F000100|0}
// PON_FIXTURE probe: poke=0x4F0006F8:{0|0x400|0x2000|0x800|0x2800} poke=0x4F000468:0x3F800000 poke=0x4F00046C:0x3DCCCCCD
// PON_FIXTURE probe: poke=0x4F000470:{0x40000000|0x3F000000} poke=0x4F000474:0x41200000 poke=0x4F000478:0x3F800000 poke=0x4F00047C:0xC1200000
// PON_FIXTURE probe: poke=0x4B90007C:0x3F000000 poke=0x4B900080:0x3E800000 poke=0x4B900084:0xBF000000
// PON_FIXTURE probe: poke=0x4B900088:0x3F333333 poke=0x4B90008C:{0x3F7FBE77|0x3F800000|0xBF000000} poke=0x4B900090:0x3E99999A
// PON_TEST: conv=thiscall ret=ptr use=probe seeds=512 stub=0x00047263:{0} execute=0x00056D17,0x00019E36,0x001F91A8
// PON_TEST: deref=0x00047263:0:12 deref=0x00047263:1:12 stub=0x001F9F1B:f{0|0.5|0.998|0.9980000257492065|1}
// PON_TEST: poke=0x4B9000BC:{0|2|4|6|0x10} out=0x00047263:6@0xBC:{0|0|2|4|6}
PON_FUNC(0x0006E40F) Vec3* __thiscall SkAI_ProbeWall(SkAI* self) {
    Vec3* dir = &SK_FIELD(Vec3, self, 0x368);
    u32 flags = SK_FIELD(u32, self, 0x5F8);
    if (flags & 0x400)
        return dir;
    u32 mask = self != g_skGamePointers_002EEC54->playerActor->ai ? 0x5000 : 0x3000;
    u32 hit = 0;
    if (!(flags & 0x2000)) {
        hit = Sk_ProbeCentre(self, mask);
        if (hit & 4)
            goto wall;
        if (hit & 2)
            goto floor;
    }
    for (s32 i = 0; i < 2; i++) {
        bool side = (SK_FIELD(u8, self, 0x5F9) & 8) != 0;
        Vec3* at = &SK_FIELD(Vec3, self, 0x374);
        f32 x1 = dir->x + at->x;
        f32 z1 = dir->z + at->z;
        f32 x2 = at->x - dir->x;
        f32 z2 = at->z - dir->z;
        Vec3 from;
        Vec3 to;
        from.y = dir->y + at->y;
        to.y = at->y - dir->y;
        f32 s = SK_FIELD(f32, self, 0x370) * 0.5f;
        if (side) {
            to.x = s + x2;
            from.x = s + x1;
            f32 h = dir->x * 0.5f;
            from.z = z1 - h;
            to.z = z2 - h;
        } else {
            from.x = x1 - s;
            to.x = x2 - s;
            f32 h = dir->x * 0.5f;
            from.z = h + z1;
            to.z = h + z2;
        }
        u32 r = Sk_ProbeSweep(self, &from, &to, mask);
        if (r & 4) {
            *dir = SK_FIELD(Vec3, SK_FIELD(u8*, self->actor, 0x1B0), 0x7C);
            SK_FIELD(u8, self, 0x5F9) |= 0x20;
            goto done;
        }
        if (r & 2) {
            u8* c = SK_FIELD(u8*, self->actor, 0x1B0);
            if ((x87)0.99800003f > (x87)fabs((double)SK_FIELD(f32, c, 0x8C)))
                *dir = SK_FIELD(Vec3, SK_FIELD(u8*, self->actor, 0x1B0), 0x88);
            SK_FIELD(u8, self, 0x5F9) |= 8;
            goto done;
        }
        if (i == 0)
            SK_FIELD(u32, self, 0x5F8) ^= 0x800;
    }
    if (!(SK_FIELD(u8, self, 0x5F9) & 0x20))
        goto done;
    hit = Sk_ProbeCentre(self, mask);
    if (!(hit & 4)) {
        if (!(hit & 2))
            goto done;
        goto floor;
    }
wall:
    *dir = SK_FIELD(Vec3, SK_FIELD(u8*, self->actor, 0x1B0), 0x7C);
    SK_FIELD(u8, self, 0x5F9) &= 0xF7;
    goto done;
floor:
    {
        u8* c = SK_FIELD(u8*, self->actor, 0x1B0);
        if ((x87)0.99800003f > (x87)fabs((double)SK_FIELD(f32, c, 0x8C)))
            *dir = SK_FIELD(Vec3, SK_FIELD(u8*, self->actor, 0x1B0), 0x88);
        SK_FIELD(u8, self, 0x5F9) &= 0xF7;
    }
done:
    SK_FIELD(f32, self, 0x36C) = 0.0f;
    Vec3_Normalize_00056D17(dir);
    SK_FIELD(u8, self, 0x5F9) |= 4;
    return dir;
}

// Kind 0: blend towards (0, minY, 0).
static inline void Sk_FocusOrigin(Vec3* out, f32 minY, f32 blend) {
    if (blend > 0.0f) {
        out->x = out->x * blend;
        out->z = out->z * blend;
        out->y = (out->y - minY) * blend + minY;
    } else {
        out->x = 0.0f;
        out->y = minY;
        out->z = 0.0f;
    }
    if (minY > out->y)
        out->y = minY;
}

// Kinds 3/4: blend towards the vector v (y offset by minY).
static inline void Sk_FocusVector(Vec3* out, const Vec3* v, f32 minY, f32 blend) {
    if (blend > 0.0f) {
        out->x = out->x - v->x;
        out->y = out->y - v->y;
        f32 z = out->z - v->z;
        f32 y = out->y - minY;
        out->z = z;
        out->x = out->x * blend;
        y = y * blend + minY;
        out->y = y;
        z = out->z * blend;
        out->z = z;
        out->x = out->x + v->x;
        out->y = v->y + y;
        out->z = v->z + z;
    } else {
        out->x = v->x;
        ((u32*)out)[1] = ((const u32*)v)[1];
        ((u32*)out)[2] = ((const u32*)v)[2];
        out->y = out->y + minY;
    }
}

// Fixture "focus": the AI's local frame (+0), position, target points.
// PON_FIXTURE focus: poke=0x4F000100:0x3F800000 poke=0x4F000104:0x3DCCCCCD poke=0x4F000108:0 poke=0x4F000110:0
// PON_FIXTURE focus: poke=0x4F000114:0x3F800000 poke=0x4F000118:0x3E99999A poke=0x4F000120:0xBE4CCCCD poke=0x4F000124:0
// PON_FIXTURE focus: poke=0x4F000128:0x3F800000 poke=0x4F000130:0x41200000 poke=0x4F000134:0x3F800000 poke=0x4F000138:0xC1200000
// PON_FIXTURE focus: poke=0x4F000170:{0x41200000|0x41300000} poke=0x4F000174:{0x3F800000|0x40000000} poke=0x4F000178:{0xC1200000|0xC1300000}
// PON_FIXTURE focus: poke=0x4F0006F8:{0|0x4000} poke=0x4F000860:0x42C80000 poke=0x4F000864:0x42F00000 poke=0x4F000868:0x41A00000
// PON_FIXTURE focus: poke=0x4F0008CC:0x41200000 poke=0x4F0008D0:0x42480000 poke=0x4F0008D4:{0x3F800000|0x42C80000}
// PON_FIXTURE focus: poke=0x4F0008D8:0xC1A00000 poke=0x4F0008DC:0x42200000 poke=0x4F0008E0:{0x41000000|0x43160000}
// PON_FIXTURE focus: poke=0x4F0003F8:0x3F800000 poke=0x4F0003FC:0x40000000 poke=0x4F000400:0xBF800000
// PON_FIXTURE focus: poke=0x4F000414:0x41200000 poke=0x4F000418:0x3DCCCCCD poke=0x4F00041C:0x42C80000
// PON_FIXTURE focus: poke=0x40100000:0x41000000 poke=0x40100004:{0x41F00000|0} poke=0x40100008:0xC0A00000
// PON_TEST: conv=thiscall args=0x40100000,{0|1|2|3|4|5|-1},{0x41200000|0|0x42C80000},{0x3F000000|0|0x3F800000|0xBDCCCCCD|0x7FC00000}
// PON_TEST: ret=void use=focus seeds=512
// (Cases 1 and 2 measure from the translation of the matrix at +0x00 (m[12..14], the
// placement before this frame's move), not from `pos` (+0x70): found by the port's
// differential replay; the fixture now gives +0x70 other values.)
PON_FUNC(0x0006E8F0) void __thiscall SkAI_BlendFocus(SkAI* self, Vec3* out, s32 kind, f32 minY, f32 blend) {
    const f32* m = (const f32*)self;
    switch (kind) {
    case 0:
        Sk_FocusOrigin(out, minY, blend);
        return;
    case 1: {
        if (SK_FIELD(u8, self, 0x5F9) & 0x40) {
            Sk_FocusOrigin(out, minY, blend);
            return;
        }
        Vec3 p = SK_FIELD(Vec3, self, 0x760);
        f32 dx = p.x - m[12];
        f32 dy = p.y - m[13];
        f32 dz = p.z - m[14];
        f32 lx = m[2] * dz + m[1] * dy + m[0] * dx;
        f32 ly = m[6] * dz + m[4] * dx + m[5] * dy;
        f32 lz = m[10] * dz + m[8] * dx + m[9] * dy;
        ly = ly - minY * 0.30000001f;
        if (blend > 0.0f) {
            f32 x = (out->x - lx) * blend + lx;
            f32 y = (out->y - ly) * blend + ly;
            f32 z = (out->z - lz) * blend + lz;
            out->x = x;
            out->y = y;
            out->z = z;
        } else {
            out->x = lx;
            out->y = ly;
            out->z = lz;
        }
        if (minY > out->y)
            out->y = minY;
        return;
    }
    case 2: {
        if (SK_FIELD(u8, self, 0x5F9) & 0x40) {
            Sk_FocusOrigin(out, minY, blend);
            return;
        }
        Vec3 p = SK_FIELD(Vec3, self, 0x7D8);
        f32 dx = p.x - m[12];
        f32 dy = p.y - m[13];
        f32 dz = p.z - m[14];
        f32 ax = m[0] * dx + dz * m[2] + dy * m[1];
        f32 ay = m[4] * dx + m[6] * dz + m[5] * dy;
        f32 az = m[10] * dz + m[9] * dy + dx * m[8];
        p = SK_FIELD(Vec3, self, 0x7CC);
        dx = p.x - m[12];
        dy = p.y - m[13];
        dz = p.z - m[14];
        f32 bx = m[0] * dx + dz * m[2] + dy * m[1];
        f32 by = m[4] * dx + m[6] * dz + m[5] * dy + ay;
        f32 bz = m[10] * dz + m[9] * dy + dx * m[8];
        if (bz > az)
            az = bz;
        f32 x = (bx + ax) * 0.5f;
        f32 y = by * 0.5f;
        if (blend > 0.0f) {
            out->x = (out->x - x) * blend + x;
            out->z = (out->z - az) * blend + az;
            out->y = (out->y - minY * -0.2f - y) * blend + y - minY * 0.2f;
        } else {
            out->x = x;
            out->z = az;
            out->y = y - minY * 0.2f;
        }
        if (minY > out->y)
            out->y = minY;
        return;
    }
    case 3:
        Sk_FocusVector(out, &SK_FIELD(Vec3, self, 0x2F8), minY, blend);
        return;
    case 4:
        Sk_FocusVector(out, &SK_FIELD(Vec3, self, 0x314), minY, blend);
        return;
    default:
        return;
    }
}

// ==== the animation library ========================================================================
// Returns its argument (a folded identity function, another file).
const char* Sk_Identity_00040344(const char* s);
PON_REF(0x00040344, &Sk_Identity_00040344);

// Unlinks `node` (links at +0x28 next / +0x2C prev) from a list (first, last).
static inline void Sk_Unlink28(u8* node, u8** first, u8** last) {
    if (SK_FIELD(u8*, node, 0x28) != NULL)
        SK_FIELD(u8*, SK_FIELD(u8*, node, 0x28), 0x2C) = SK_FIELD(u8*, node, 0x2C);
    else
        *last = SK_FIELD(u8*, node, 0x2C);
    if (SK_FIELD(u8*, node, 0x2C) != NULL)
        SK_FIELD(u8*, SK_FIELD(u8*, node, 0x2C), 0x28) = SK_FIELD(u8*, node, 0x28);
    else
        *first = SK_FIELD(u8*, node, 0x28);
}

// Puts `node` first in a list (first, last).
static inline void Sk_PushFront28(u8* node, u8** first, u8** last) {
    SK_FIELD(u8*, node, 0x2C) = NULL;
    SK_FIELD(u8*, node, 0x28) = *first;
    if (*first != NULL)
        SK_FIELD(u8*, *first, 0x2C) = node;
    else
        *last = node;
    *first = node;
}

// Fixture "lib": the library 0x4F000100 with skeletons 0x40100000 ("neo")
// and 0x40200000 ("smith"); names at +8.
// PON_FIXTURE lib: poke=0x4F000100:{0x40100000|0x40100000|0} poke=0x4F000104:0x40200000 poke=0x40100028:{0x40200000|0}
// PON_FIXTURE lib: poke=0x40200028:0 poke=0x4010002C:0 poke=0x4020002C:0x40100000
// PON_FIXTURE lib: poke=0x40100008:0x006F656E poke=0x40200008:0x74696D73 poke=0x4020000C:0x68
// PON_TEST: conv=thiscall args=str:smith|NEO|x ret=ptr use=lib seeds=96
PON_FUNC(0x0006EE26) void* __thiscall SkLib_FindSkeleton(void* self, const char* name) {
    for (u8* s = SK_FIELD(u8*, self, 0); s != NULL; s = SK_FIELD(u8*, s, 0x28)) {
        if (_stricmp(name, (const char*)(s + 8)) == 0)
            return s;
    }
    return NULL;
}

// PON_TEST: conv=thiscall args=str:neo|smith|neo_x,{0|0x40300000} ret=ptr use=lib seeds=128
// PON_TEST: poke=0x4F00010C:0x40400000 poke=0x40400000:0x006F656E stub=0x00069ED5:{0x40500000} stub=0x0006A188:{0x40600000}
// PON_TEST: execute=0x001FA1D0,0x001FA1E0 deref=0x0006A188:0:22
PON_FUNC(0x0006EE4F) void* __thiscall SkLib_AddSkeleton(void* self, const char* name, void* file) {
    u8** first = &SK_FIELD(u8*, self, 0);
    u8** last = &SK_FIELD(u8*, self, 4);
    if (file != NULL) {
        u8* s = (u8*)Sk_FixupSkeleton(file, name);
        Sk_PushFront28(s, first, last);
        return s;
    }
    if (_stricmp(name, SK_FIELD(const char*, self, 0xC)) == 0)
        name = Sk_Identity_00040344(name);
    char path[512];
    strcpy(path, "common\\animation\\");
    strcat(path, name);
    strcat(path, ".asb");
    u8* s = (u8*)Sk_LoadSkeleton(path);
    Sk_PushFront28(s, first, last);
    strcpy((char*)(s + 8), name);
    return s;
}

// Fixture "sets": the set 0x40100000 (+0x38 references) with files
// 0x40200000 / 0x40300000 ("run" / "walk"), listed in the library.
// PON_FIXTURE sets: poke=0x40100038:{1|1|2} poke=0x40100030:{0x40200000|0x40200000|0} poke=0x40100034:0x40300000
// PON_FIXTURE sets: poke=0x40200028:{0x40300000|0} poke=0x4020002C:0 poke=0x40300028:0 poke=0x4030002C:0x40200000
// PON_FIXTURE sets: poke=0x40200008:0x006E7572 poke=0x40300008:0x6B6C6177 poke=0x4030000C:0 poke=0x40200030:{1|2} poke=0x40300030:{1|3}
// PON_FIXTURE sets: poke=0x4F000100:{0x40100000|0x40400000} poke=0x4F000104:{0x40100000|0x40400000} poke=0x40100028:{0|0x40400000}
// PON_FIXTURE sets: poke=0x4010002C:{0|0x40400000} poke=0x40400028:0x40100000 poke=0x4040002C:0x40100000 poke=0x002EFB0C:0x7C100000
// PON_TEST: conv=thiscall args=0x40100000 ret=void use=sets seeds=128 stub=0x0006A11B:{0}
// PON_TEST: poke=0x4020002C:{0|0|0x40100008}
PON_FUNC(0x0006EF17) void __thiscall SkLib_ReleaseSet(void* self, u8* set) {
    if (--SK_FIELD(s32, set, 0x38) != 0)
        return;
    while (SK_FIELD(u8*, set, 0x30) != NULL) {
        u8* file = SK_FIELD(u8*, set, 0x30);
        Sk_UnregisterActions(file, set);
        Sk_Unlink28(file, &SK_FIELD(u8*, set, 0x30), &SK_FIELD(u8*, set, 0x34));
        g_pfnFree(file);
    }
    Sk_Unlink28(set, &SK_FIELD(u8*, self, 0), &SK_FIELD(u8*, self, 4));
    g_pfnFree(set);
}

// PON_TEST: conv=thiscall args=0x40100000,str:walk|RUN|jump ret=ptr use=sets seeds=96
PON_FUNC(0x0006EFA6) u8* __thiscall SkLib_FindActionFile(void* self, u8* set, const char* name) {
    u8* f;
    for (f = SK_FIELD(u8*, set, 0x30); f != NULL; f = SK_FIELD(u8*, f, 0x28)) {
        if (_stricmp(name, (const char*)(f + 8)) == 0)
            break;
    }
    return f;
}

// PON_TEST: conv=thiscall args=0x40100000,str:walk|RUN|jump,{0|0x40500000} ret=void use=sets seeds=128
// PON_TEST: poke=0x40100008:0x006F656E stub=0x00069F93:{0x40600000} stub=0x0006A1E3:{0x40700000} stub=0x0006A0B6:{0}
// PON_TEST: execute=0x001FA1D0,0x001FA1E0 deref=0x0006A1E3:0:30
PON_FUNC(0x0006EFD0) void __thiscall SkLib_AddActionFile(void* self, u8* set, const char* name, void* file) {
    u8* f;
    for (f = SK_FIELD(u8*, set, 0x30); f != NULL; f = SK_FIELD(u8*, f, 0x28)) {
        if (_stricmp(name, (const char*)(f + 8)) == 0)
            break;
    }
    if (f == NULL) {
        if (file == NULL) {
            char path[512];
            strcpy(path, "common\\animation\\");
            strcat(path, (const char*)(set + 8));
            strcat(path, "_");
            strcat(path, name);
            strcat(path, ".ach");
            f = (u8*)Sk_LoadActions(path, (u32)set);
        } else {
            f = (u8*)Sk_FixupActions(file, name, (u32)set);
        }
        Sk_PushFront28(f, &SK_FIELD(u8*, set, 0x30), &SK_FIELD(u8*, set, 0x34));
        Sk_RegisterActions(f, set);
    }
    SK_FIELD(s32, f, 0x30)++;
}

// PON_TEST: conv=thiscall args=0x40100000,str:walk|RUN|jump ret=void use=sets seeds=128 stub=0x0006A11B:{0}
PON_FUNC(0x0006F0AF) void __thiscall SkLib_ReleaseActionFile(void* self, u8* set, const char* name) {
    u8* f;
    for (f = SK_FIELD(u8*, set, 0x30); f != NULL; f = SK_FIELD(u8*, f, 0x28)) {
        if (_stricmp(name, (const char*)(f + 8)) == 0)
            break;
    }
    if (f == NULL || --SK_FIELD(s32, f, 0x30) != 0)
        return;
    Sk_UnregisterActions(f, set);
    Sk_Unlink28(f, &SK_FIELD(u8*, set, 0x30), &SK_FIELD(u8*, set, 0x34));
    g_pfnFree(f);
}

// ==== frames =======================================================================================
// PON_TEST: args=0x40400000,0x4F000100,0x40000100,0x40100100 ret=void use=mats seeds=96
// PON_TEST: poke=0x40100100:{0|0x3DCCCCCD} poke=0x40100104:0x3F800000 poke=0x40100108:{0|0x3E99999A}
// PON_TEST: execute=0x00068257,0x00056D17,0x00019E36,0x001F91A8
PON_FUNC(0x0006F11F) void Mat4_FromYAxis(Mat4* out, const Vec3* from, const Vec3* to, const Vec3* up) {
    Mat4_SetIdentity_00068257(out);
    f32* m = out->m;
    ((u32*)m)[12] = ((const u32*)from)[0];
    ((u32*)m)[13] = ((const u32*)from)[1];
    ((u32*)m)[14] = ((const u32*)from)[2];
    Vec3* y = (Vec3*)&m[4];
    f32 dx = from->x - to->x;
    f32 dy = from->y - to->y;
    f32 dz = from->z - to->z;
    y->x = dx;
    y->y = dy;
    y->z = dz;
    Vec3_Normalize_00056D17(y);
    f32 x0 = y->y * up->z - up->y * y->z;
    f32 x1 = y->z * up->x - y->x * up->z;
    f32 x2 = up->y * y->x - y->y * up->x;
    m[0] = x0;
    m[1] = x1;
    m[2] = x2;
    Vec3_Normalize_00056D17((Vec3*)&m[0]);
    f32 z0 = y->z * m[1] - m[2] * y->y;
    f32 z1 = m[2] * y->x - m[0] * y->z;
    f32 z2 = y->y * m[0] - m[1] * y->x;
    m[8] = z0;
    m[9] = z1;
    m[10] = z2;
}

// PON_TEST: args=0x40400000,0x40000100,0x40100100 ret=void use=mats seeds=96
// PON_TEST: poke=0x40100100:{0|0x3DCCCCCD} poke=0x40100104:0x3F800000 poke=0x40100108:{0|0x3E99999A}
// PON_TEST: execute=0x00068257,0x00056D17,0x00019E36,0x001F91A8
PON_FUNC(0x0006F22C) void Mat4_FromZAxis(Mat4* out, const Vec3* dir, const Vec3* up) {
    Mat4_SetIdentity_00068257(out);
    f32* m = out->m;
    Vec3* z = (Vec3*)&m[8];
    ((u32*)z)[0] = ((const u32*)dir)[0];
    ((u32*)z)[1] = ((const u32*)dir)[1];
    ((u32*)z)[2] = ((const u32*)dir)[2];
    Vec3_Normalize_00056D17(z);
    f32 x0 = up->y * z->z - up->z * z->y;
    f32 x1 = up->z * z->x - z->z * up->x;
    f32 x2 = z->y * up->x - up->y * z->x;
    m[0] = x0;
    m[1] = x1;
    m[2] = x2;
    Vec3_Normalize_00056D17((Vec3*)&m[0]);
    f32 y0 = m[2] * z->y - z->z * m[1];
    f32 y1 = m[0] * z->z - z->x * m[2];
    f32 y2 = z->x * m[1] - m[0] * z->y;
    m[4] = y0;
    m[5] = y1;
    m[6] = y2;
}

// The euler angles come from a stub (out=), so every clamp range is reached;
// deref= compares the clamped angles handed to Mat4_SetEulerDegrees.
// PON_TEST: conv=stdcall args=0x40800000,0x40000100,{0|1|2},{0|1|3},{2|3|0},int,0x40100000 ret=void seeds=256
// PON_TEST: out=0x00068E26:0@0:{0|0x43020000|0xC3020000|0x42480000|0xC2480000|0x41200000|0xC32A0000|0x432A0000|0x43480000}
// PON_TEST: out=0x00068E26:0@4:{0|0x428C0000|0xC28C0000|0x41200000|0xC1200000|0x40400000|0x7FC00000}
// PON_TEST: out=0x00068E26:0@8:{0|0x42C80000|0xC2C80000|0x42340000|0x7FC00000}
// PON_TEST: deref=0x00068EFC:0:12
PON_FUNC(0x0006F30A) void __stdcall Sk_AimBone(Mat4* bones, const Vec3* target, s32 bone, s32 parent, s32 child,
                                               s32 unused, const Mat4* ref) {
    (void)unused;
    Mat4* head = &bones[bone];
    Vec3 dir;
    dir.x = target->x - head->m[12];
    dir.y = target->y - head->m[13];
    dir.z = target->z - head->m[14];
    Vec3_Normalize_00056D17(&dir);
    Mat4 local;
    Mat4_FromZAxis(&local, &dir, (const Vec3*)&ref->m[4]);
    Mat4_MulRigidInverseAssign(&local, ref);
    Vec3_Normalize_00056D17((Vec3*)&local);
    Vec3 e;
    Mat4_ToEulerDegrees(&local, &e);
    if (e.z > 90.0f || -90.0f > e.z) {
        e.x -= 180.0f;
        if (-180.0f > e.x)
            e.x += 360.0f;
        e.y = 0.0f - e.y;
    }
    e.z = 0.0f;
    if (e.x > 120.0f)
        e.x = 360.0f - e.x * 2.0f;
    if (-120.0f > e.x)
        e.x = -360.0f - e.x * 2.0f;
    if (e.y > 60.0f)
        e.y = 180.0f - e.y * 2.0f;
    if (-60.0f > e.y)
        e.y = -180.0f - e.y * 2.0f;
    if (e.y > 8.0f)
        e.y = 8.0f;
    if (-8.0f > e.y)
        e.y = -8.0f;
    if (e.x > 40.0f)
        e.x = 40.0f;
    if (-40.0f > e.x)
        e.x = -40.0f;
    Mat4_SetEulerDegrees(&local, &e);
    Mat4_MulAffineAssign(&local, ref);
    Mat4* p = &bones[parent];
    Mat4* c = &bones[child];
    Mat4_MulRigidInverseAssign(c, p);
    Mat4_MulRigidInverseAssign(p, head);
    Vec3 pos = *(Vec3*)&head->m[12];
    Mat4 t1, t2;
    Mat4_Assign_00056CDB(head, Mat4_MulAffine(Mat4_MulRigidInverse(head, &t1, ref), &t2, &local));
    head->m[12] = pos.x;
    head->m[13] = pos.y;
    head->m[14] = pos.z;
    Mat4_MulAffineAssign(p, head);
    Mat4_MulAffineAssign(c, p);
}

// CRT acos (0x001F9E64: fxch before fpatan, error record "acos"); the result stays in ST0.
x87 Crt_Acos_001F9E64(double x);
PON_REF(0x001F9E64, &Crt_Acos_001F9E64);

// Fixture "aimrig": actor 0x4B000000 (position +0xCC), mount 0x4B100000, brain
// 0x4B200000 with target object 0x4B300000 (position +0xFC), model data 0x4B500000.
// PON_FIXTURE aimrig: poke=0x4F00051C:0x4B000000 poke=0x4B000170:{0|0x4B100000} poke=0x4B00016C:{0|0x4B200000|0x4B200000}
// PON_FIXTURE aimrig: poke=0x4B2001B4:{0|0x4B300000|0x4B300000|0x4B300000} poke=0x4B0000CC:{0x3F800000|0xC1200000|0x41200000}
// PON_FIXTURE aimrig: poke=0x4B0000D0:{0|0x40400000} poke=0x4B0000D4:{0x40000000|0xC0A00000|0} poke=0x4B3000FC:{0|0x41200000}
// PON_FIXTURE aimrig: poke=0x4B300100:{0x3F800000|0} poke=0x4B300104:{0|0x41A00000|0xC1A00000} poke=0x4F0006B8:0x4B400000
// PON_FIXTURE aimrig: poke=0x4B40001C:0x4B500000
// PON_TEST: conv=thiscall args=0x40800000 ret=void use=aimrig seeds=192
// PON_TEST: stub=0x001F9E64:f{0|0.5|1.5707963267948966|3.141592653589793|2}
PON_FUNC(0x0006F578) void __thiscall SkAI_PoseAimRig(SkAI* self, Mat4* bones) {
    f32 pitch = 0.0f;
    f32 yaw = 0.0f;
    u8 aimed = 0;
    SkActor* actor = self->actor;
    Mat4* mount = SK_FIELD(Mat4*, actor, 0x170);
    if (actor != NULL && actor->brain != NULL && SK_FIELD(u8*, actor->brain, 0x1B4) != NULL) {
        const Vec3* from = &SK_FIELD(Vec3, actor, 0xCC);
        const Vec3* to = &SK_FIELD(Vec3, SK_FIELD(u8*, actor->brain, 0x1B4), 0xFC);
        f32 dx = from->x - to->x;
        f32 dy = from->y - to->y;
        f32 dz = from->z - to->z;
        aimed = 1;
        Vec3 d;
        d.x = dx;
        d.y = dy;
        d.z = dz;
        d.Normalize_00023E46();
        pitch = (f32)((x87)90.0f - Crt_Acos_001F9E64(d.y) * (x87)0.31830987334251404f * (x87)180.0f);
        u8 negative = 0.0f > dx;
        Vec2 h;
        h.x = dx;
        h.y = dz;
        h.Normalize_00022716();
        yaw = (f32)(Crt_Acos_001F9E64(h.y) * (x87)0.31830987334251404f * (x87)180.0f);
        if (!negative)
            yaw = 0.0f - yaw;
    }
    Mat4* base = bones;
    Mat4* pitchBone = (Mat4*)((u8*)bones + 0x80);
    Mat4_SetIdentity_00068257(base);
    Mat4_SetIdentity_00068257(pitchBone);
    Mat4_SetIdentity_00068257((Mat4*)((u8*)bones + 0x180));
    Mat4_RotateRowsXYZ(base, -90.0f, 0.0f, 180.0f);
    Mat4 r;
    Mat4_SetIdentity_00068257(&r);
    Mat4_RotateRowsXYZ(&r, pitch, 0.0f, 0.0f);
    Mat4_MulAffineAssign(pitchBone, &r);
    Mat4_SetIdentity_00068257(&r);
    Mat4_RotateRowsXYZ(&r, 0.0f, 0.0f, yaw);
    Mat4 t;
    Mat4_Assign_00056CDB(base, Mat4_MulAffine(&r, &t, base));
    if (mount != NULL) {
        ((u32*)&self->target)[0] = ((u32*)mount)[12];
        ((u32*)&self->target)[1] = ((u32*)mount)[13];
        ((u32*)&self->target)[2] = ((u32*)mount)[14];
        if (aimed)
            Mat4_SetIdentity_00068257((Mat4*)self->matrix);
        else
            Mat4_Assign_00056CDB((Mat4*)self->matrix, SK_FIELD(Mat4*, self->actor, 0x170));
        ((u32*)&self->pos)[0] = ((u32*)&self->target)[0];
        ((u32*)&self->pos)[1] = ((u32*)&self->target)[1];
        ((u32*)&self->pos)[2] = ((u32*)&self->target)[2];
    }
    const u32* offs = (const u32*)self->model->m_1C;
    ((u32*)base)[12] = offs[0];
    ((u32*)base)[13] = offs[1];
    ((u32*)base)[14] = offs[2];
    Mat4_MulAffineAssign(base, (Mat4*)self->matrix);
    const u32* offs2 = (const u32*)(self->model->m_1C + 0x18);
    ((u32*)pitchBone)[12] = offs2[0];
    ((u32*)pitchBone)[13] = offs2[1];
    ((u32*)pitchBone)[14] = offs2[2];
    Mat4_MulAffineAssign(pitchBone, base);
}

// PON_TEST: conv=thiscall args=0x40800000,0x40900000 ret=void use=aimrig seeds=96
PON_FUNC(0x0006F810) void __thiscall SkAI_PoseAimRigFrom(SkAI* self, Mat4* bones, u8* state) {
    Mat4* base = bones;
    Mat4* pitchBone = (Mat4*)((u8*)bones + 0x80);
    Mat4* turnBone = (Mat4*)((u8*)bones + 0x180);
    Mat4_SetIdentity_00068257(base);
    Mat4_SetIdentity_00068257(pitchBone);
    Mat4_SetIdentity_00068257(turnBone);
    Mat4_RotateRowsXYZ(base, -90.0f, 0.0f, 180.0f);
    Mat4 r;
    Mat4_SetIdentity_00068257(&r);
    Mat4_RotateRowsXYZ(&r, 0.0f, 0.0f, SK_FIELD(f32, state, 0xEC));
    Mat4_RotateRowsXYZ(pitchBone, SK_FIELD(f32, state, 0xE8), 0.0f, 0.0f);
    Mat4_MulAffineAssign(pitchBone, &r);
    Mat4_RotateRowsY(turnBone, SK_FIELD(f32, state, 0xF0));
    Mat4* mount = SK_FIELD(Mat4*, self->actor, 0x170);
    if (mount != NULL) {
        Mat4_Assign_00056CDB((Mat4*)self->matrix, mount);
        ((u32*)&self->pos)[0] = ((u32*)&self->target)[0];
        ((u32*)&self->pos)[1] = ((u32*)&self->target)[1];
        ((u32*)&self->pos)[2] = ((u32*)&self->target)[2];
    }
    const u32* offs = (const u32*)self->model->m_1C;
    ((u32*)base)[12] = offs[0];
    ((u32*)base)[13] = offs[1];
    ((u32*)base)[14] = offs[2];
    Mat4_MulAffineAssign(base, (Mat4*)self->matrix);
    offs = (const u32*)(self->model->m_1C + 0x18);
    ((u32*)pitchBone)[12] = offs[0];
    ((u32*)pitchBone)[13] = offs[1];
    ((u32*)pitchBone)[14] = offs[2];
    Mat4_MulAffineAssign(pitchBone, base);
    offs = (const u32*)(self->model->m_1C + 0x48);
    ((u32*)turnBone)[12] = offs[0];
    ((u32*)turnBone)[13] = offs[1];
    ((u32*)turnBone)[14] = offs[2];
    Mat4_MulAffineAssign(turnBone, pitchBone);
    Mat4* out = (Mat4*)(state + 0xA5);
    *out = *pitchBone;
    f32* m = out->m;
    f32 k = -1.0f;
    __asm__("" : "+x"(k));      // a real multiply: NaN signs stay as they are (x * -1 is not -x)
    f32 r1x = m[4], r1y = m[5], r1z = m[6];
    m[0] = m[0] * k;
    m[1] = m[1] * k;
    m[2] = m[2] * k;
    m[4] = m[8] * k;
    m[5] = m[9] * k;
    m[6] = m[10] * k;
    m[8] = r1x * k;
    m[9] = r1y * k;
    m[10] = r1z * k;
}

// FightAI.cpp: *value = max(*value, 3).
void ClampMin3_00056D97(s32* value);

// PON_TEST: conv=thiscall ret=void seeds=32 poke=0x4F0006FC:{0|0x4B800000}
PON_FUNC(0x0006FA41) void __thiscall SkAI_ClampMin608(SkAI* self) {
    if (self->skeleton != NULL)
        ClampMin3_00056D97(&self->m_608);
}

// Fixture "reset": actor 0x4B000000 whose type's model is 0x4B400000 or not;
// physics 0x4A100000; skeleton optional; per-action heights through +0x6EC
// (0x7C-byte records) or the model's +0x20 table (12-byte records).
// PON_FIXTURE reset: poke=0x4F00051C:{0|0x4B000000|0x4B000000} poke=0x4B000144:0x4B600000 poke=0x4B600048:0x4B610000
// PON_FIXTURE reset: poke=0x4B610040:{0x4B400000|0x4B700000} poke=0x4F0006B8:{0x4B400000|0x4B400000|0}
// PON_FIXTURE reset: poke=0x002EEC54:0x4A000000 poke=0x4A0001BC:0x4A100000 poke=0x4F0006FC:{0|0x4B800000}
// PON_FIXTURE reset: poke=0x002EF594:0x4A200000 poke=0x4A200314:{0|0|4} poke=0x4F0007EC:{0|0x4BA00000|0x4BA00000}
// PON_FIXTURE reset: poke=0x4F000520:0x4BB00000 poke=0x4B400020:0x4B900000
// PON_FIXTURE reset: poke=0x4BB00070:{0|1} poke=0x4BB00074:{2|0} poke=0x4BB00078:1 poke=0x4BB0007C:{0|2|1}
// PON_FIXTURE reset: poke=0x4BB00080:3 poke=0x4BB00084:{1|0} poke=0x4BB00088:2 poke=0x4BB0008C:0 poke=0x4BB00090:1
// PON_FIXTURE reset: poke=0x4BB00094:{3|1} poke=0x4BB00098:0 poke=0x4BB0009C:2 poke=0x4BB000A0:1 poke=0x4BB000A4:{0|3}
// PON_TEST: conv=thiscall ret=void use=reset seeds=128 execute=0x00056D97
PON_FUNC(0x0006FA58) void __thiscall SkAI_Reset(SkAI* self) {
    if (self->actor == NULL || self->model != SK_FIELD(SkModelData*, SK_FIELD(u8*, self->actor->typeInfo, 0x48), 0x40))
        SkAI_InitSkeleton(self);
    SK_FIELD(u8, self, 0x5F9) |= 0x40;
    f32* q = &SK_FIELD(f32, self, 0x100);
    q[0] = 0.0f;
    q[1] = 0.0f;
    q[2] = 0.0f;
    q[3] = 1.0f;
    SK_FIELD(SkPhysics*, g_skGamePointers_002EEC54, 0x1BC)->DeactivateRagdoll_000FC900(self->actor);
    if (self->skeleton != NULL)         // SkAI_ClampMin608, inlined
        ClampMin3_00056D97(&self->m_608);
    if (g_skDebugSettings_002EF594->levelType != 0)
        return;
    SK_FIELD(u16, self, 0x5F8) |= 0x380;
    SK_FIELD(f32, self, 0x82C) = -10000.0f;
    Vec3* v = &SK_FIELD(Vec3, self, 0x220);
    v->x = 0.0f;
    v->y = 0.0f;
    v->z = 0.0f;
    for (s32 i = 0; i < 14; i++) {
        Vec3* p = &SK_FIELD(Vec3, self, 0x754 + i * 12);
        ((u32*)p)[0] = ((u32*)&self->pos)[0];
        ((u32*)p)[1] = ((u32*)&self->pos)[1];
        ((u32*)p)[2] = ((u32*)&self->pos)[2];
        u8* records = self->m_6EC;
        if (records == NULL)
            continue;
        s32 id = SK_FIELD(s32, self->actionTable, 0x70 + i * 4);
        f32 h;
        if (self->model == NULL)
            h = SK_FIELD(f32, records, id * 0x7C + 0x1C);
        else
            h = SK_FIELD(f32, SK_FIELD(u8*, self->model, 0x20), id * 12 + 4);
        p->y = h + p->y;
    }
}

PON_REF(0x000626CE, &SkFightAI::Update_000626CE);

// PON_TEST: conv=thiscall args=int ret=void seeds=64 poke=0x002EF594:0x4A200000 poke=0x4A2000B4:{0|0|1}
// PON_TEST: poke=0x4F000964:{0|0x4BC00000|0x4BC00000}
PON_FUNC(0x0006FB8A) void __thiscall SkAI_UpdateFightAI(SkAI* self, s32 mode) {
    if (SK_FIELD(s32, g_skDebugSettings_002EF594, 0xB4) == 0 && self->fightAI != NULL)
        self->fightAI->Update_000626CE(mode);
}

// Fixture "hardpoints": model 0x4B400000 with three records at 0x4B410000 (ids 5/7, 7/9, 9/5).
// PON_FIXTURE hardpoints: poke=0x4F0006B8:{0|0x4B400000|0x4B400000|0x4B400000} poke=0x4B400044:{0|0x4B410000|0x4B410000}
// PON_FIXTURE hardpoints: poke=0x4B400040:{0|1|3|0x10003} poke=0x4B410000:{5|7} poke=0x4B410094:{7|9} poke=0x4B410128:{9|5}
// PON_FIXTURE hardpoints: poke=0x4B410004:{0|1} poke=0x4B410098:{2|1} poke=0x4B41012C:3
// PON_TEST: conv=thiscall args={5|7|9|1} ret=ptr use=hardpoints seeds=128
PON_FUNC(0x0006FBAA) s32* __thiscall SkAI_FindHardpoint(SkAI* self, s32 id) {
    SkModelData* model = self->model;
    if (model == NULL || SK_FIELD(u8*, model, 0x44) == NULL)
        return NULL;
    s32 n = SK_FIELD(u16, model, 0x40);
    s32* hp = SK_FIELD(s32*, model, 0x44);
    for (s32 i = 0; i < n; i++) {
        if (hp[0] == id)
            return hp;
        hp = (s32*)((u8*)hp + 0x94);
    }
    return NULL;
}

// PON_TEST: conv=thiscall args={5|7|9|1},0x40900000,{0|1|2|3} ret=bool use=hardpoints seeds=192
// PON_TEST: poke=0x4F0005F8:{0|0x4000} poke=0x4F00051C:0x4B000000 poke=0x4F0008FC:0x4BD00000
// PON_TEST: execute=0x0006FBAA,0x00110192,0x001101ED,0x0011012B,0x001121A1,0x00023E46,0x001F91A8
// PON_TEST: execute=0x00110AB3,0x00110A64,0x0011209F,0x00110F9A
PON_FUNC(0x0006FBDE) bool __thiscall SkAI_GetHardpointMatrix(SkAI* self, s32 id, Mat4* out, u8 flags) {
    s32* hp = SkAI_FindHardpoint(self, id);
    if (hp == NULL || self->model == NULL)
        return false;
    Mat4 a;
    if (SK_FIELD(u8, self, 0x5F9) & 0x40) {
        a.SetIdentity();
        *out = a;
        ((u32*)out)[12] = SK_FIELD(u32, self->actor, 0x70);
        ((u32*)out)[13] = SK_FIELD(u32, self->actor, 0x74);
        ((u32*)out)[14] = SK_FIELD(u32, self->actor, 0x78);
        return true;
    }
    a = *(Mat4*)(SK_FIELD(u8*, self, 0x7FC) + hp[1] * 64);
    const Mat4* offset = (const Mat4*)(hp + 2);
    Mat4 b(*offset);
    b.NormalizeColumns();
    if (flags & 1) {
        Vec3 t1 = a.GetTranslation();
        Vec3 t2 = offset->GetTranslation();
        Vec3 sum;
        sum.x = t2.x + t1.x;
        sum.y = t2.y + t1.y;
        sum.z = t2.z + t1.z;
        b.SetIdentity();
        b.SetTranslation(&sum);
    } else {
        b.Concatenate(&a);
    }
    *out = b;
    return true;
}

// The actor's x goes through the x87 stack (fld/fstp: a signalling NaN comes out quiet).
// PON_TEST: conv=thiscall args={5|7|9|1},0x40900000,{0|1|2|3} ret=bool use=hardpoints seeds=192
// PON_TEST: poke=0x4F0005F8:{0|0x4000} poke=0x4F00051C:0x4B000000 poke=0x4F0008FC:0x4BD00000
// PON_TEST: poke=0x4B000070:{0x3F800000|0x7F800001|0xFF812345|0xC2C80000}
// PON_TEST: execute=0x0006FBAA,0x00110192,0x001101ED,0x0011012B,0x001121A1,0x00023E46,0x001F91A8
// PON_TEST: execute=0x00110AB3,0x00110A64,0x0011209F,0x00110F9A
PON_FUNC(0x0006FD17) bool __thiscall SkAI_GetHardpointPos(SkAI* self, s32 id, Vec3* out, u8 flags) {
    if (SK_FIELD(u8, self, 0x5F9) & 0x40) {
        x87 x = SK_FIELD(f32, self->actor, 0x70);
        __asm__("" : "+t"(x));
        out->x = (f32)x;
        ((u32*)out)[1] = SK_FIELD(u32, self->actor, 0x74);
        ((u32*)out)[2] = SK_FIELD(u32, self->actor, 0x78);
        return true;
    }
    s32* hp = SkAI_FindHardpoint(self, id);
    if (hp == NULL || self->model == NULL)
        return false;
    Mat4 a(*(Mat4*)(SK_FIELD(u8*, self, 0x7FC) + hp[1] * 64));
    const Mat4* offset = (const Mat4*)(hp + 2);
    Mat4 b(*offset);
    b.NormalizeColumns();
    if (flags & 1) {
        Vec3 t1 = a.GetTranslation();
        Vec3 t2 = offset->GetTranslation();
        Vec3 sum;
        sum.x = t2.x + t1.x;
        sum.y = t2.y + t1.y;
        sum.z = t2.z + t1.z;
        b.SetIdentity();
        b.SetTranslation(&sum);
    } else {
        b.Concatenate(&a);
    }
    out->x = b.m[12];
    out->y = b.m[13];
    out->z = b.m[14];
    return true;
}

// Bit `bit` of the set at obj +0xE4 (another file).
bool Sk_TestBit_00023ECE(const void* obj, s32 bit);
PON_REF(0x00023ECE, &Sk_TestBit_00023ECE);
// The CRT atan through its thunk (SXCamera.cpp's Crt_atan_001FA81C): result in ST0.
x87 Crt_atan_001FA81C(double x);
PON_REF(0x001FA81C, &Crt_atan_001FA81C);

// Fixture "points": actor 0x4B000000 with points 0x4BE00000 (three records at
// 0x4BE10000), a query at 0x40900000 and this AI's placement.
// PON_FIXTURE points: poke=0x4F00051C:0x4B000000 poke=0x4B0001A0:0x4BE00000 poke=0x4BE00034:{0|1|3|3|3}
// PON_FIXTURE points: poke=0x4BE0006C:0x4BE10000 poke=0x4F000780:{0|0|0|0x4C000000} poke=0x4F000784:{0|0|0|0|0x4C000000}
// PON_FIXTURE points: poke=0x40900000:{0|0x10000|0x20000|0x400000|0x800000|0xC30000|0x30000}
// PON_FIXTURE points: poke=0x40900004:{0|0|0x41200000} poke=0x40900008:{0x47C35000|0x47C35000|0x42C80000}
// PON_FIXTURE points: poke=0x4090000C:{0|0|0x42B40000} poke=0x40900010:{0x43340000|0x43340000|0x42340000}
// PON_FIXTURE points: poke=0x40900014:{0|0|0xC2B40000} poke=0x40900018:{0x43340000|0x43340000|0x41F00000}
// PON_FIXTURE points: poke=0x4090001C:{0xC2C80000|0xC2C80000|0} poke=0x40900020:{0x42C80000|0x42C80000|0x41200000}
// PON_FIXTURE points: poke=0x40900028:{3|3|4}
// PON_FIXTURE points: poke=0x4BE10064:{3|3|4|0x10003} poke=0x4BE100EC:{3|4} poke=0x4BE10174:{3|3|4}
// PON_FIXTURE points: poke=0x4BE10030:{0|0|0x200|0x8000000} poke=0x4BE100B8:{0|0x8000000} poke=0x4BE10140:0
// PON_FIXTURE points: poke=0x4BE10038:{0|0x41200000|0xC1200000|0x42480000|0x3FB504F3} poke=0x4BE1003C:{0|0x41200000|0xC3480000}
// PON_FIXTURE points: poke=0x4BE10040:{0x41200000|0xC1200000|0} poke=0x4BE100C0:{0x41200000|0xC1200000}
// PON_FIXTURE points: poke=0x4BE100C4:{0|0x40000000} poke=0x4BE100C8:{0|0x41A00000} poke=0x4BE10148:{0xC1200000|0x40A00000}
// PON_FIXTURE points: poke=0x4BE1014C:0 poke=0x4BE10150:{0x41200000|0x40A00000}
// PON_FIXTURE points: poke=0x4F000170:{0|0x40A00000|0x40490FDB} poke=0x4F000174:0 poke=0x4F000178:{0|0xC0A00000}
// PON_FIXTURE points: poke=0x4F000140:{0x3F800000|0|0xBF800000|0x3F3504F3} poke=0x4F000148:{0|0x3F800000|0x3F000000|0x3E99999A}
// PON_FIXTURE points: poke=0x4F000160:{0|0x3F800000|0x3F3504F3} poke=0x4F000168:{0x3F800000|0|0xBF800000|0x3E99999A|0x3F3504F3} poke=0x4F0006E4:{0|0x42340000|0x43FA0000}
// PON_TEST: conv=thiscall args=0x40900000,{0|0|1} ret=ptr use=points seeds=512
// PON_TEST: stub=0x00023ECE:{0|1|1|1|1} stub=0x001FA81C:f{0|0.5|-1|1.5|-0.2|nan}
// PON_TEST: stub=0x0004AE43:f{0|1|3.14159|2|0.3} execute=0x000680C7 stub=0x00027528:f{0|1|-1.5707963267948966|3.141592653589793|-3|2.5}
PON_FUNC(0x0006FE57) u8* __thiscall SkAI_FindPoint(SkAI* self, const u8* query, u8 first) {
    if (self->chainParent != NULL && !(query[2] & 2))
        return NULL;
    if (self->chainNext != NULL && !(query[2] & 1))
        return NULL;
    u8* best = NULL;
    f32 bestDist = -1.0f;
    u8* points = SK_FIELD(u8*, self->actor, 0x1A0);
    u8* rec = SK_FIELD(u8*, points, 0x6C);
    if (!Sk_TestBit_00023ECE(points, SK_FIELD(s32, query, 0x28)))
        return best;
    s32 n = SK_FIELD(s32, SK_FIELD(u8*, self->actor, 0x1A0), 0x34);
    if (n <= 0)
        return best;
    const f32* m = self->matrix;
    do {
        if (SK_FIELD(s32, query, 0x28) != SK_FIELD(s16, rec, 0x64))
            goto next;
        {
            u32 flags = SK_FIELD(u32, rec, 0x30);
            if (flags & 0x200)
                goto next;
            if ((query[2] & 0x80) && (flags & 0x8000000))
                goto next;
            Vec3 p = SK_FIELD(Vec3, rec, 0x38);
            f32 sx = self->pos.x - p.x;
            f32 sy = self->pos.y - p.y;
            f32 sz = self->pos.z - p.z;
            f32 dist = sx * sx + sz * sz + sy * sy;
            f32 ex = 0.0f - (p.x - self->pos.x);
            f32 ez = 0.0f - (p.z - self->pos.z);
            f32 h = ez * ez + ex * ex;
            if (h > SK_FIELD(f32, query, 8) || SK_FIELD(f32, query, 4) > h)
                goto next;
            f32 dy = p.y - self->pos.y;
            if (dy > SK_FIELD(f32, query, 0x20) || SK_FIELD(f32, query, 0x1C) > dy)
                goto next;
            x87 num = (x87)ez * (x87)m[2] + (x87)ex * (x87)m[0];
            f32 den = (f32)((x87)ez * (x87)m[10] + (x87)ex * (x87)m[8]);
            f32 a = (f32)(Crt_atan_001FA81C((double)(num / (x87)den)) * (x87)57.2957763671875f);
            f32 bearing = (query[2] & 0x40) ? SK_FIELD(f32, self, 0x5E4) + a : a;
            if (0.0f > den)
                bearing = bearing + 180.0f;
            bearing = bearing - SK_FIELD(f32, query, 0xC);
            if (bearing > 180.0f)
                bearing = bearing - 360.0f;
            if (bearing > SK_FIELD(f32, query, 0x10) || 0.0f - SK_FIELD(f32, query, 0x10) > bearing)
                goto next;
            f32 facing = (f32)(Acos_0004AE43(m[2]) * (x87)57.2957763671875f);
            if (0.0f > m[0])
                facing = 180.0f - facing;
            f32 heading = (f32)Vec3_HeadingZDegrees(&SK_FIELD(Vec3, rec, 0x48));
            f32 d = facing - heading + SK_FIELD(f32, query, 0x14);
            while (d > 180.0f)
                d = d - 360.0f;
            while (-180.0f > d)
                d = d + 360.0f;
            if (d > SK_FIELD(f32, query, 0x18) || 0.0f - SK_FIELD(f32, query, 0x18) > d)
                goto next;
            if (first)
                return rec;
            if (bestDist > dist || bestDist == -1.0f) {
                best = rec;
                bestDist = dist;
            }
        }
    next:
        rec += 0x88;
    } while (--n > 0);
    return best;
}

// Fixture "seek": three actors 0x4B000000.. (AIs 0x4C000000..) in the game list and a query at 0x40900000.
// PON_FIXTURE seek: poke=0x002EEC54:0x4A000000 poke=0x4A00014C:0x4B000000 poke=0x4F00051C:0x4B00F000 poke=0x4B00F16C:0x4B90F000
// PON_FIXTURE seek: poke=0x4F000780:{0|0|0|0|0|0|0x4C00E000} poke=0x4F000784:{0|0|0|0|0|0|0|0x4C00E000} poke=0x4F000760:{0|0|0|0x4C000000|0x4C001000|0x4C002000}
// PON_FIXTURE seek: poke=0x4F000170:{0|0x40A00000|0x40490FDB} poke=0x4F000174:0 poke=0x4F000178:{0|0xC0A00000}
// PON_FIXTURE seek: poke=0x4F000140:{0x3F800000|0|0xBF800000|0x3F3504F3} poke=0x4F000148:{0|0x3F800000|0x3F000000|0x3E99999A}
// PON_FIXTURE seek: poke=0x4F000160:{0|0x3F800000|0x3F3504F3} poke=0x4F000168:{0x3F800000|0|0xBF800000|0x3E99999A} poke=0x4F0006E4:{0|0x42340000|0x43FA0000}
// PON_FIXTURE seek: poke=0x40900000:{5|5|5|0x10005|0x20005|0x40005|0x80005|0x100005|0x200005|0x400005|10|0xC0005|0x30005|0x200005|0x400005}
// PON_FIXTURE seek: poke=0x40900004:{0|0|0|0|0x41200000} poke=0x40900008:{0x47C35000|0x47C35000|0x47C35000|0x47C35000|0x42C80000}
// PON_FIXTURE seek: poke=0x4090000C:{0|0|0|0x42B40000|0x43340000} poke=0x40900010:{0x43340000|0x43340000|0x43340000|0x42340000}
// PON_FIXTURE seek: poke=0x40900014:{0|0|0|0xC2B40000|0x43FA0000} poke=0x40900018:{0x43340000|0x43340000|0x43340000|0x41F00000}
// PON_FIXTURE seek: poke=0x4090001C:{0xC2C80000|0xC2C80000|0xC2C80000|0} poke=0x40900020:{0x42C80000|0x42C80000|0x42C80000|0x41200000}
// PON_FIXTURE seek: poke=0x40900024:{0|0|0|0|0|0x10|0x100} poke=0x40900028:{0|0|0|0|0|0x01000000|0x10|0x100}
// PON_FIXTURE seek: poke=0x4B000080:0x4B001000 poke=0x4B000498:{1|1|1|1|1|1|1|0} poke=0x4B000144:0x4B600000 poke=0x4B600028:{10|10|10|10|10|10|15} poke=0x4B60002C:{5|5|5|5|5|5|5|0xE1} poke=0x4B00016C:{0x4B900000|0x4B900000|0x4B900000|0x4B900000|0x4B900000|0x4B900000|0x4B900000|0}
// PON_FIXTURE seek: poke=0x4B000088:{0x20000000|0x20000000|0x20000000|0x20000000|0x20000000|0x20000000|0} poke=0x4B000178:{0x4C000000|0x4C000000|0x4C000000|0x4C000000|0x4C000000|0x4C000000|0|0x4F000100} poke=0x4C00041C:0x4B000000 poke=0x4C000684:{0|0|0|0|0|0x4C00E000} poke=0x4C000680:{0|0|0|0|0|0|0x4C00E000}
// PON_FIXTURE seek: poke=0x4C000668:{0|0|0x4F000100} poke=0x4C0006D4:{0|0x4C800000} poke=0x4C800060:{0|1} poke=0x4C0005D4:{0|0|0|0|0x10|0xFFFFFFFF} poke=0x4C0005D8:{0|0|0|0x2000000|0xFFFFFFFF} poke=0x4C000694:{0|0|0|3|10}
// PON_FIXTURE seek: poke=0x4C000264:{0x41200000|0x41200000|0x41200000|0} poke=0x4C000294:{0x41200000|0x41200000|0x40000000} poke=0x4C000070:{0x41200000|0xC1200000|0|0x3FB504F3} poke=0x4C000074:{0|0x40A00000|0|0xC3480000} poke=0x4C000078:{0x41200000|0|0xC1200000}
// PON_FIXTURE seek: poke=0x4C000040:{0x3F800000|0xBF800000|0x3F3504F3} poke=0x4C000048:{0|0x3F800000|0x3E99999A}
// PON_FIXTURE seek: poke=0x4B001080:0x4B002000 poke=0x4B001498:{1|1|1|1|1|1|1|0} poke=0x4B001144:0x4B601000 poke=0x4B601028:{10|10|10|10|10|10|15} poke=0x4B60102C:{5|5|5|5|5|5|5|0xE1} poke=0x4B00116C:{0x4B901000|0x4B901000|0x4B901000|0x4B901000|0x4B901000|0x4B901000|0x4B901000|0}
// PON_FIXTURE seek: poke=0x4B001088:{0x20000000|0x20000000|0x20000000|0x20000000|0x20000000|0x20000000|0} poke=0x4B001178:{0x4C001000|0x4C001000|0x4C001000|0x4C001000|0x4C001000|0x4C001000|0x4C001000|0} poke=0x4C00141C:0x4B001000 poke=0x4C001684:{0|0|0|0|0|0x4C00E000} poke=0x4C001680:{0|0|0|0|0|0|0x4C00E000}
// PON_FIXTURE seek: poke=0x4C001668:{0|0|0x4F000100} poke=0x4C0016D4:{0|0x4C801000} poke=0x4C801060:{0|1} poke=0x4C0015D4:{0|0|0|0|0x10|0xFFFFFFFF} poke=0x4C0015D8:{0|0|0|0x2000000|0xFFFFFFFF} poke=0x4C001694:{0|0|0|3|10}
// PON_FIXTURE seek: poke=0x4C001264:{0x41200000|0x41200000|0x41200000|0} poke=0x4C001294:{0x41200000|0x41200000|0x40000000} poke=0x4C001070:{0x41200000|0xC1200000|0|0x3FB504F3} poke=0x4C001074:{0|0x40A00000|0|0xC3480000} poke=0x4C001078:{0x41200000|0|0xC1200000}
// PON_FIXTURE seek: poke=0x4C001040:{0x3F800000|0xBF800000|0x3F3504F3} poke=0x4C001048:{0|0x3F800000|0x3E99999A}
// PON_FIXTURE seek: poke=0x4B002080:0x00000000 poke=0x4B002498:{1|1|1|1|1|1|1|0} poke=0x4B002144:0x4B602000 poke=0x4B602028:{10|10|10|10|10|10|15} poke=0x4B60202C:{5|5|5|5|5|5|5|0xE1} poke=0x4B00216C:{0x4B902000|0x4B902000|0x4B902000|0x4B902000|0x4B902000|0x4B902000|0x4B902000|0}
// PON_FIXTURE seek: poke=0x4B002088:{0x20000000|0x20000000|0x20000000|0x20000000|0x20000000|0x20000000|0} poke=0x4B002178:{0x4C002000|0x4C002000|0x4C002000|0x4C002000|0x4C002000|0x4C002000|0x4C002000|0} poke=0x4C00241C:0x4B002000 poke=0x4C002684:{0|0|0|0|0|0x4C00E000} poke=0x4C002680:{0|0|0|0|0|0|0x4C00E000}
// PON_FIXTURE seek: poke=0x4C002668:{0|0|0x4F000100} poke=0x4C0026D4:{0|0x4C802000} poke=0x4C802060:{0|1} poke=0x4C0025D4:{0|0|0|0|0x10|0xFFFFFFFF} poke=0x4C0025D8:{0|0|0|0x2000000|0xFFFFFFFF} poke=0x4C002694:{0|0|0|3|10}
// PON_FIXTURE seek: poke=0x4C002264:{0x41200000|0x41200000|0x41200000|0} poke=0x4C002294:{0x41200000|0x41200000|0x40000000} poke=0x4C002070:{0x41200000|0xC1200000|0|0x3FB504F3} poke=0x4C002074:{0|0x40A00000|0|0xC3480000} poke=0x4C002078:{0x41200000|0|0xC1200000}
// PON_FIXTURE seek: poke=0x4C002040:{0x3F800000|0xBF800000|0x3F3504F3} poke=0x4C002048:{0|0x3F800000|0x3E99999A}
// PON_TEST: conv=thiscall args=0x40900000,{0|0|0|0x4C000000|0x4C001000} ret=ptr use=seek seeds=1024
// PON_TEST: stub=0x0009C298:{0|0|0|0|0|1} stub=0x0006D63C:{0|0|0|0|1} stub=0x001FA81C:f{0|0.5|-1|1.5|-0.2|nan}
// PON_TEST: stub=0x0004AE43:f{0|1|3.14159|2|0.3|1.7}
PON_FUNC(0x00070144) SkAI* __thiscall SkAI_FindTarget(SkAI* self, const u8* query, SkAI* only) {
    SkAI* found = NULL;
    if (self->chainParent != NULL && !(query[2] & 2))
        return NULL;
    if (self->chainNext != NULL && !(query[2] & 1))
        return NULL;
    if (self->actor->brain == NULL)
        return NULL;
    SkActor* a = g_skGamePointers_002EEC54->actors;
    if (only != NULL)
        a = only->actor;
    const f32* m = self->matrix;
    for (; a != NULL; a = a->next) {
        if (SK_FIELD(u8, a, 0x498) == 0)
            continue;
        if (a->typeInfo->m_28 == 0xF || a->typeInfo->m_2C == 0xE1)
            continue;
        if (a->brain == NULL)
            continue;
        if (SK_FIELD(u8, query, 0x2B) & 1) {
            if (!self->actor->brain->faction->Check_0009C298(a->brain->faction))
                continue;
        } else {
            if (self->actor->brain->faction->Check_0009C298(a->brain->faction))
                continue;
        }
        if (!(SK_FIELD(u8, a, 0x8B) & 0x20))
            continue;
        SkAI* ai = a->ai;
        if (ai == NULL || ai == self)
            continue;
        if (ai->actor->typeInfo->m_28 != 10 || ai->actor->typeInfo->m_2C == 0xE1)
            continue;
        u16 qf = SK_FIELD(u16, query, 2);
        if (ai->chainParent != NULL) {
            if (!(qf & 8))
                continue;
        } else if (qf & 8) {
            continue;
        }
        if (ai->chainNext != NULL) {
            if (!(qf & 4))
                continue;
        } else if (qf & 4) {
            continue;
        }
        if (SK_FIELD(SkAI*, ai, 0x668) == self && ai->anim != NULL && SK_FIELD(s32, ai->anim, 0x60) != 0 &&
            !(qf & 0x10))
            continue;
        if (only != NULL && only != ai)
            return found;
        if (found != NULL && SK_FIELD(SkAI*, self, 0x660) != ai)
            continue;
        u32 mask = SK_FIELD(u32, query, 0x24);
        u32 want = SK_FIELD(u32, query, 0x28);
        if (((ai->flags5D4 & mask) ^ want) & 0xFFFFFF)
            continue;
        if ((((mask >> 8) & ai->flags5D8) ^ (want >> 8)) & 0xFE0000)
            continue;
        if (ai->m_694 != 0 && ai->m_694 >= SK_FIELD(s16, query, 0))
            continue;
        if (query[2] & 0x20) {
            if (5.0f > SK_FIELD(f32, ai, 0x264) || 5.0f > SK_FIELD(f32, ai, 0x294))
                continue;
        }
        f32 ex = 0.0f - (ai->pos.x - self->pos.x);
        f32 ez = 0.0f - (ai->pos.z - self->pos.z);
        f32 h = ez * ez + ex * ex;
        if (h > SK_FIELD(f32, query, 8) || SK_FIELD(f32, query, 4) > h)
            continue;
        f32 dy = ai->pos.y - self->pos.y;
        if (dy > SK_FIELD(f32, query, 0x20) || SK_FIELD(f32, query, 0x1C) > dy)
            continue;
        if (0.01f > h)
            continue;
        x87 num = (x87)ez * (x87)m[2] + (x87)ex * (x87)m[0];
        f32 den = (f32)((x87)ez * (x87)m[10] + (x87)ex * (x87)m[8]);
        f32 t = (f32)(Crt_atan_001FA81C((double)(num / (x87)den)) * (x87)57.2957763671875f);
        f32 bearing = (query[2] & 0x40) ? SK_FIELD(f32, self, 0x5E4) + t : t;
        if (0.0f > den)
            bearing = bearing + 180.0f;
        bearing = bearing - SK_FIELD(f32, query, 0xC);
        while (bearing > 180.0f)
            bearing = bearing - 360.0f;
        while (-180.0f > bearing)
            bearing = bearing + 360.0f;
        if (bearing > SK_FIELD(f32, query, 0x10) || 0.0f - SK_FIELD(f32, query, 0x10) > bearing)
            continue;
        f32 facing = (f32)(Acos_0004AE43(m[2]) * (x87)57.2957763671875f);
        if (0.0f > m[0])
            facing = 180.0f - facing;
        f32 other = (f32)(Acos_0004AE43(ai->matrix[2]) * (x87)57.2957763671875f);
        f32 otherFacing = (0.0f > ai->matrix[0]) ? -180.0f - other : other;
        f32 d = facing - otherFacing + SK_FIELD(f32, query, 0x14);
        while (d > 180.0f)
            d = d - 360.0f;
        if (d > SK_FIELD(f32, query, 0x18) || 0.0f - SK_FIELD(f32, query, 0x18) > d)
            continue;
        if (SkAI_IsLineBlocked(self, ai, NULL))
            continue;
        found = ai;
        if (SK_FIELD(SkAI*, self, 0x660) == NULL || SK_FIELD(SkAI*, self, 0x660) == ai)
            return found;
    }
    return found;
}

// FightAI.cpp: spherical interpolation, self = slerp(a, b, t).
void __thiscall Quat_Slerp_00057DBB(Quat* self, const Quat* a, const Quat* b, f32 t);

// PON_TEST: args=0x40900000,ptr,{0x40A00000|0x41300000|0x41800000|0x41A00000|0xC0000000|0x7FC00000|0x41400000|0x41700000}
// PON_TEST: ret=void seeds=128 poke=0x40900004:{0x000A0000|0x00050002|0xFFFF0001|0x000A000A}
// PON_TEST: poke=0x40900008:{0x0014000F|0x001E000A|0x000F000F}
PON_FUNC(0x0007056D) void Sk_SampleQuatTrack4(const u8* track, Quat* out, f32 t) {
    s32 k1 = SK_FIELD(s16, track, 6);
    if ((f32)k1 > t) {
        s32 k0 = SK_FIELD(s16, track, 4);
        Quat_Slerp_00057DBB(out, (const Quat*)(track + 0xC), (const Quat*)(track + 0x1C),
                            (t - (f32)k0) / (f32)(k1 - k0));
        return;
    }
    s32 k2 = SK_FIELD(s16, track, 8);
    if (t > (f32)k2) {
        s32 k3 = SK_FIELD(s16, track, 0xA);
        Quat_Slerp_00057DBB(out, (const Quat*)(track + 0x2C), (const Quat*)(track + 0x3C),
                            (t - (f32)k2) / (f32)(k3 - k2));
        return;
    }
    Quat_Slerp_00057DBB(out, (const Quat*)(track + 0x1C), (const Quat*)(track + 0x2C),
                        (t - (f32)k1) / (f32)(k2 - k1));
}

// PON_TEST: args=0x40900000,0x40A00000,{0|0x40A00000|0x41200000|0x41400000|0x41700000|0x41880000|0x41A00000|0x41C80000|0x40000000|0x40600000|0x40E00000|0x41F00000|0xC0400000|0x7FC00000}
// PON_TEST: ret=void seeds=768 poke=0x40900004:{0x000A0000|0x00050002|0x00040000|0x000A000A}
// PON_TEST: poke=0x40900008:{0x0014000F|0x001E000A|0x00070006|0x000F000F}
PON_FUNC(0x000705FA) void Sk_SampleQuatTrack4Smooth(const u8* track, Quat* out, f32 t) {
    f32 wa, wb, wc, wd;         // weights of the keys at +0x1C, +0x2C, +0x3C and +0xC
    s32 k1 = SK_FIELD(s16, track, 6);
    if ((f32)k1 > t) {
        s32 k0 = SK_FIELD(s16, track, 4);
        s32 d01 = k1 - k0;
        f32 u = (t - (f32)k0) / (f32)d01;
        f32 r = (f32)d01 / (f32)(SK_FIELD(s16, track, 8) - k1);
        if (1.0f > r) {
            f32 q = (r + 1.0f) - 2.0f;
            u = ((((r - 1.0f) - q * 3.0f) * 0.5f + q * u) * u + 1.0f) * u;
        }
        f32 s = u * 0.5f;
        f32 v = 1.0f - s;
        f32 vs = v * s;
        wd = v * v - vs;
        wa = vs * 4.0f;
        wb = s * s - vs;
        wc = 0.0f;
    } else {
        s32 k2 = SK_FIELD(s16, track, 8);
        if (t > (f32)k2) {
            s32 d23 = SK_FIELD(s16, track, 0xA) - k2;
            f32 u = (t - (f32)k2) / (f32)d23;
            f32 r = (f32)d23 / (f32)(k2 - k1);
            if (1.0f > r) {
                f32 q = (r + 1.0f) - 2.0f;
                u = ((((1.0f - r) - q * 3.0f) * 0.5f + q * u) * u + r) * u;
            }
            if (u > 1.0f)
                u = 1.0f;
            f32 s = (u + 1.0f) * 0.5f;
            wd = 0.0f;
            f32 v = 1.0f - s;
            f32 vs = v * s;
            wa = v * v - vs;
            wb = vs * 4.0f;
            wc = s * s - vs;
        } else {
            s32 d12 = k2 - k1;
            s32 k0 = SK_FIELD(s16, track, 4);
            f32 u = (t - (f32)k1) / (f32)d12;
            f32 r1 = (f32)d12 / (f32)(k1 - k0);
            f32 r2 = (f32)d12 / (f32)(SK_FIELD(s16, track, 0xA) - k2);
            if (1.0f > r1 || 1.0f > r2) {
                if (r1 > 1.0f)
                    r1 = 1.0f;
                if (r2 > 1.0f)
                    r2 = 1.0f;
                f32 q = (r2 + r1) - 2.0f;
                u = ((((r2 - r1) - q * 3.0f) * 0.5f + q * u) * u + r1) * u;
            }
            f32 v = 1.0f - u;
            f32 a = v * 0.5f;
            f32 b = a + 0.5f;
            f32 aa = a * (1.0f - a);
            wd = (a * a - aa) * v;
            f32 bb = b * (1.0f - b);
            wa = (b * b - bb) * u + aa * 4.0f * v;
            wb = bb * 4.0f * u + ((1.0f - a) * (1.0f - a) - aa) * v;
            wc = ((1.0f - b) * (1.0f - b) - bb) * u;
        }
    }
    const Quat* q0 = (const Quat*)(track + 0xC);
    const Quat* q1 = (const Quat*)(track + 0x1C);
    const Quat* q2 = (const Quat*)(track + 0x2C);
    const Quat* q3 = (const Quat*)(track + 0x3C);
    if (wa == 1.0f) {
        *out = *q1;
    } else if (wb == 1.0f) {
        *out = *q2;
    } else if (wc == 1.0f) {
        *out = *q3;
    } else if (wd == 0.0f) {
        Quat_Slerp_00057DBB(out, q1, q2, wb / (wb + wa));
        Quat_Slerp_00057DBB(out, out, q3, wc / ((wc + wb) + wa));
    } else if (wd == 1.0f) {
        *out = *q0;
    } else {
        Quat_Slerp_00057DBB(out, q0, q1, wa / (wa + wd));
        Quat_Slerp_00057DBB(out, out, q2, wb / ((wb + wa) + wd));
        if (wc != 0.0f)
            Quat_Slerp_00057DBB(out, out, q3, wc / (((wc + wb) + wa) + wd));
    }
}

// The actor's character controller (actor +0x468, SX2CharacterController.cpp).
struct SkCharController {
    bool IsRagdollIdle_000FC9BB();
};
PON_REF(0x000FC9BB, &SkCharController::IsRagdollIdle_000FC9BB);

static inline void Sk_NormalizeColumn(f32* m, s32 c) {
    Vec3 v;
    v.x = m[c];
    v.y = m[c + 4];
    v.z = m[c + 8];
    Vec3_Normalize_00056D17(&v);
    m[c] = v.x;
    m[c + 4] = v.y;
    m[c + 8] = v.z;
}

// Fixture "rootmotion": actor/controller, animation 0x4C000000 (definition
// 0x4C100000, tracks 0x4C200000, root paths 0x4C300000 / 0x4C400000).
// PON_FIXTURE rootmotion: poke=0x4F00051C:{0|0x4B000000|0x4B000000} poke=0x4B000468:{0|0x4B100000}
// PON_FIXTURE rootmotion: poke=0x4F0007D4:{0|0x4C000000|0x4C000000|0x4C000000|0x4C000000}
// PON_FIXTURE rootmotion: poke=0x4C000054:{0|0x80000000|0x3F800000|0x40000000|0x40400000|0x40800000|0x40A00000|0x40C00000|0x40F00000|0xBF800000|0x7FC00000|0x42C80000|0x41040000}
// PON_FIXTURE rootmotion: poke=0x4C000038:{0|0x4C100000|0x4C100000|0x4C100000}
// PON_FIXTURE rootmotion: poke=0x4C100028:{0x00020001|0x0000FFFF|0x00050003|0x0000FFFF} poke=0x4C10002C:{0x0040000A|0x00080006}
// PON_FIXTURE rootmotion: poke=0x4C100000:{0|0|0x3FC00000} poke=0x4C100004:{0|0|0x3FC00000} poke=0x4C100010:{0|0x3F000000}
// PON_FIXTURE rootmotion: poke=0x4C100014:{0|0x40000000} poke=0x4C100018:{0|0x40400000} poke=0x4C10001C:0x4C200000
// PON_FIXTURE rootmotion: poke=0x4C200010:{0x00010000|0|0x00010001|0x00010000} poke=0x4C200018:{0|0|5}
// PON_FIXTURE rootmotion: poke=0x4C000070:{0x4C300000|0x4C300000|0} poke=0x4C000074:{0x4C400000|0x4C400000|0}
// PON_FIXTURE rootmotion: poke=0x4C300008:{0xFFFF|0x00050000|0x00020000} poke=0x4C30000C:{0x000A0008|0x00300010}
// PON_FIXTURE rootmotion: poke=0x4C400008:{0xFFFF|0x00050000} poke=0x4C40000C:0x000A0008
// PON_FIXTURE rootmotion: poke=0x4C000214:{0|0x41200000} poke=0x4C000034:0x4C500000 poke=0x4C50000C:{0|0x40A00000}
// PON_FIXTURE rootmotion: poke=0x4F0006F4:{0x3F800000|0x40000000|0x3FC00000} poke=0x4F0006B8:{0|0x4B400000} poke=0x4B40001C:0x4B500000
// PON_TEST: conv=thiscall ret=void use=rootmotion seeds=512 stub=0x000FC9BB:{0|0|1} execute=0x0006A96A
// PON_TEST: deref=0x00056D17:ecx:12
PON_FUNC(0x00070A4C) void __thiscall SkAI_ApplyRootMotion(SkAI* self) {
    if (self->actor != NULL && SK_FIELD(SkCharController*, self->actor, 0x468) != NULL &&
        SK_FIELD(SkCharController*, self->actor, 0x468)->IsRagdollIdle_000FC9BB())
        return;
    f32* m = self->matrix;
    if (self->anim != NULL) {
        switch ((s32)self->anim->frame & 0x1F) {
        case 0:
            Vec3_Normalize_00056D17((Vec3*)&m[0]);
            break;
        case 1:
            Vec3_Normalize_00056D17((Vec3*)&m[8]);
            break;
        case 2:
            Sk_NormalizeColumn(m, 0);
            break;
        case 3:
            Sk_NormalizeColumn(m, 2);
            break;
        case 4:
            Vec3_Normalize_00056D17((Vec3*)&m[4]);
            break;
        case 5:
            Sk_NormalizeColumn(m, 1);
            break;
        }
    }
    f32 rx = 0.0f, rz = 0.0f, ry = 0.0f, lift = 0.0f;
    SkAnimInst* anim = (SkAnimInst*)self->anim;
    if (anim != NULL && anim->def != NULL) {
        u8* def = anim->def;
        if (SK_FIELD(s16, def, 0x28) < 0 && SK_FIELD(f32, def, 0) == 0.0f && SK_FIELD(f32, def, 4) == 0.0f &&
            SK_FIELD(f32, def, 0x14) == 0.0f && SK_FIELD(f32, def, 0x10) == 0.0f)
            goto place;
        {
            u8* e = SK_FIELD(u8*, def, 0x1C) + 0xC;
            SkPath* track = (SkPath*)anim->cache[0];
            if (e[6] == 0) {
                track = (SkPath*)anim->cache[1];
                e += 8;
            }
            if (SK_FIELD(s16, e, 4) != 0 || track == NULL)
                goto place;
            f32 f = anim->frame;
            if (0.0f >= f)
                f = 0.0f;
            f32 last = (f32)(SK_FIELD(s16, def, 0x2E) - 1);
            if (f > last)
                f = last;
            SkAnimInst_StreamKeys(anim);
            Vec3 p;
            SkPath* path = (SkPath*)((u8*)track + 4);
            if (path->key[0] < 0)
                p = path->point[0].p;
            else
                Sk_PathSpline(path, &p, f);
            f32 turn = SK_FIELD(f32, anim, 0x214);
            if (turn != 0.0f || SK_FIELD(f32, SK_FIELD(u8*, anim, 0x34), 0xC) != 0.0f)
                Vec3_RotateYApprox(&p, 0.0f - (SK_FIELD(f32, anim, 0x214) - SK_FIELD(f32, SK_FIELD(u8*, anim, 0x34), 0xC)));
            u8* d = anim->def;
            f32 rise = ry;
            if (f >= (f32)SK_FIELD(s16, d, 0x2A)) {
                if ((f32)SK_FIELD(s16, d, 0x2C) > f) {
                    s32 from = SK_FIELD(s16, d, 0x2A);
                    rise = (f - (f32)from) * SK_FIELD(f32, d, 0x14) / (f32)(SK_FIELD(s16, d, 0x2C) - from);
                } else {
                    rise = SK_FIELD(f32, d, 0x14);
                }
            }
            rx = p.x;
            rz = p.z;
            lift = p.y;
            ry = SK_FIELD(f32, anim->def, 0x10) * f + rise;
            if (SK_FIELD(f32, anim->def, 0x18) != 0.0f)
                ry = (p.y - SK_FIELD(f32, d, 0x18)) + ry;
        }
    }
place:
    f32 a = self->height * rx;
    f32 b = self->height * rz;
    self->pos.x = m[8] * b + m[0] * a + self->target.x;
    self->pos.y = self->height * ry + self->target.y;
    self->pos.z = m[10] * b + m[2] * a + self->target.z;
    f32* rootHeight = &SK_FIELD(f32, self, 0x234);
    f32 h = self->height * lift;
    *rootHeight = h;
    if (self->model != NULL)
        *rootHeight = SK_FIELD(f32, self->model->m_1C, 4) + h;
}

// The CRT sin/cos (config/symbols.d: _sin, _cos) with their ST0 result kept unrounded.
x87 Crt_sin_001FA0A4(double x);
PON_REF(0x001FA0A4, &Crt_sin_001FA0A4);
x87 Crt_cos_001F9FF4(double x);
PON_REF(0x001F9FF4, &Crt_cos_001F9FF4);

// Fixture "commit": this animation (owner 0x4C000000, definition 0x4C100000 as in
// "rootmotion", action 0x4C500000).
// PON_FIXTURE commit: poke=0x4F000154:{0|0x80000000|0x40D00000|0x3F800000|0x40000000|0x40800000|0x40F00000|0xBF800000|0x7FC00000|0x42C80000|0x41040000|0x40E00000}
// PON_FIXTURE commit: poke=0x4F000138:{0|0x4C100000|0x4C100000|0x4C100000} poke=0x4F000130:0x4C000000
// PON_FIXTURE commit: poke=0x4C0006D4:{0x4F000100|0x4F000100|0x4F000100|0x4C700000}
// PON_FIXTURE commit: poke=0x4C100028:{0x00020001|0x0000FFFF|0x00050003|0x0000FFFF} poke=0x4C10002C:{0x0008000A|0x00080006}
// PON_FIXTURE commit: poke=0x4C100000:{0|0|0x3FC00000|0x3F99999A} poke=0x4C100004:{0|0|0x3FC00000|0xBF000000} poke=0x4C100010:{0|0x3F000000}
// PON_FIXTURE commit: poke=0x4C100014:{0|0x40000000} poke=0x4C100018:{0|0x40400000} poke=0x4C10001C:0x4C200000
// PON_FIXTURE commit: poke=0x4C200010:{0x00010000|0|0x00010001|0x00010000} poke=0x4C200018:{0|0|5}
// PON_FIXTURE commit: poke=0x4F000170:{0x4C300000|0x4C300000|0} poke=0x4F000174:{0x4C400000|0x4C400000|0}
// PON_FIXTURE commit: poke=0x4C300008:{0xFFFF|0x00050000|0x00020000} poke=0x4C30000C:{0x000A0008|0x00300010}
// PON_FIXTURE commit: poke=0x4C400008:{0xFFFF|0x00050000} poke=0x4C40000C:0x000A0008
// PON_FIXTURE commit: poke=0x4F000314:{0|0x41200000} poke=0x4F000134:0x4C500000 poke=0x4C50000C:{0|0x40A00000|0x42B40000}
// PON_FIXTURE commit: poke=0x4C0005F4:{0x3F800000|0x40000000|0x3FC00000}
// PON_TEST: conv=thiscall args={0|1} ret=void use=commit seeds=512 execute=0x0006A96A,0x001FA0A4,0x001F9FF4
// PON_TEST: argmask=0x001FA0A4:2:0 argmask=0x001FA0A4:3:0 argmask=0x001FA0A4:4:0 argmask=0x001F9FF4:2:0 argmask=0x001F9FF4:3:0 argmask=0x001F9FF4:4:0
PON_FUNC(0x00070E37) void __thiscall SkAnimInst_CommitRootMotion(SkAnimInst* self, u8 undo) {
    if (0.0f >= self->frame)
        return;
    u8* def = self->def;
    if (def == NULL)
        return;
    if ((SkAnimInst*)self->owner->anim != self)
        return;
    if (SK_FIELD(s16, def, 0x28) < 0 && SK_FIELD(f32, def, 0) == 0.0f && SK_FIELD(f32, def, 4) == 0.0f &&
        SK_FIELD(f32, def, 0x14) == 0.0f && SK_FIELD(f32, def, 0x10) == 0.0f)
        return;
    u8* e = SK_FIELD(u8*, def, 0x1C) + 0xC;
    SkPath* track = (SkPath*)self->cache[0];
    if (e[6] == 0) {
        track = (SkPath*)self->cache[1];
        e += 8;
    }
    if (SK_FIELD(s16, e, 4) != 0 || track == NULL)
        return;
    f32 x, y, z;
    f32 f = self->frame;
    f32 rise = 0.0f;
    if (f >= (f32)(SK_FIELD(s16, def, 0x2E) - 1)) {
        u8* action = SK_FIELD(u8*, self, 0x34);
        if (SK_FIELD(f32, action, 0xC) != 0.0f) {
            f32 s = (f32)Crt_sin_001FA0A4((double)((x87)SK_FIELD(f32, action, 0xC) * (x87)-0.01745329238474369f));
            x87 c = Crt_cos_001F9FF4(
                (double)((x87)SK_FIELD(f32, SK_FIELD(u8*, self, 0x34), 0xC) * (x87)-0.01745329238474369f));
            u8* d = self->def;
            x = (f32)(c * (x87)SK_FIELD(f32, d, 0) - (x87)s * (x87)SK_FIELD(f32, d, 4));
            z = (f32)(c * (x87)SK_FIELD(f32, d, 4) + (x87)s * (x87)SK_FIELD(f32, d, 0));
        } else {
            x = SK_FIELD(f32, self->def, 0);
            z = SK_FIELD(f32, self->def, 4);
        }
        u8* d = self->def;
        y = (f32)(SK_FIELD(s16, d, 0x2E) - 1) * SK_FIELD(f32, d, 0x10) + SK_FIELD(f32, d, 0x14);
        if (SK_FIELD(f32, d, 0x18) != 0.0f)
            y = y - SK_FIELD(f32, self->def, 0x18);
    } else {
        SkAnimInst_StreamKeys(self);
        Vec3 p;
        SkPath* path = (SkPath*)((u8*)track + 4);
        if (path->key[0] < 0)
            p = path->point[0].p;
        else
            Sk_PathSpline(path, &p, f);
        if (SK_FIELD(f32, self, 0x214) != 0.0f || SK_FIELD(f32, SK_FIELD(u8*, self, 0x34), 0xC) != 0.0f)
            Vec3_RotateYApprox(&p, 0.0f - (SK_FIELD(f32, self, 0x214) - SK_FIELD(f32, SK_FIELD(u8*, self, 0x34), 0xC)));
        u8* d = self->def;
        f32 f2 = self->frame;
        x = p.x;
        z = p.z;
        if (f2 >= (f32)SK_FIELD(s16, d, 0x2A)) {
            if ((f32)SK_FIELD(s16, d, 0x2C) > f2) {
                s32 from = SK_FIELD(s16, d, 0x2A);
                rise = (f2 - (f32)from) * SK_FIELD(f32, d, 0x14) / (f32)(SK_FIELD(s16, d, 0x2C) - from);
            } else {
                rise = SK_FIELD(f32, d, 0x14);
            }
        }
        y = SK_FIELD(f32, self->def, 0x10) * self->frame + rise;
        if (SK_FIELD(f32, self->def, 0x18) != 0.0f)
            y = (p.y - SK_FIELD(f32, d, 0x18)) + y;
    }
    SkAI* owner = self->owner;
    f32 hy = owner->height * y;
    f32 hx = owner->height * x;
    f32 hz = owner->height * z;
    f32 dx = owner->matrix[8] * hz + owner->matrix[0] * hx;
    if (!undo) {
        owner->target.x = dx + owner->target.x;
        self->owner->target.y = hy + self->owner->target.y;
        SkAI* o = self->owner;
        o->target.z = (o->matrix[10] * hz + o->matrix[2] * hx) + o->target.z;
    } else {
        owner->target.x = owner->target.x - dx;
        self->owner->target.y = self->owner->target.y - hy;
        SkAI* o = self->owner;
        o->target.z = o->target.z - (o->matrix[10] * hz + o->matrix[2] * hx);
    }
}

// PON_TEST: conv=thiscall args={0x40900000|0} ret=ptr seeds=32 poke=0x40900000:{0|0x40A00000}
PON_FUNC(0x00071193) u8* __thiscall SkAI_BestVariantOf(SkAI* self, u8** list) {
    if (list == NULL)
        return NULL;
    return SkAI_BestVariant(self, *list);
}

extern "C" int rand();
// Action names, 32 bytes each (gameRimExeAI.h).
extern char (*g_actionNames_002FBDB0)[32];
PON_REF(0x002FBDB0, &g_actionNames_002FBDB0);

// Fixture "restart": this animation, owner 0x4C000000 (other AI 0x4C600000),
// action 0x4C500000 with variant slots at +0x34 (16 bytes each; motion
// definitions 0x4C100000 / 0x4C110000, tracks 0x4C200000).
// PON_FIXTURE restart: poke=0x4F000130:0x4C000000 poke=0x4F000134:{0x4C500000|0x4C500000|0x4C500000|0}
// PON_FIXTURE restart: poke=0x4C500040:{0|0|1} poke=0x4C000668:{0|0x4C600000|0x4C600000} poke=0x4C6005F8:{0|0x4000}
// PON_FIXTURE restart: poke=0x4C500024:{0x03000000|0x04000000|0x01000000|0|0x02000000} poke=0x4C500000:{0x00050000|0x00010000}
// PON_FIXTURE restart: poke=0x4C500038:{0x1000|0x80000000|0x40000000|0xC0000000|0x7000} poke=0x4C500048:{0x3000|0x80000000|0x40000000|0}
// PON_FIXTURE restart: poke=0x4C500058:{0x5000|0x40000000|0}
// PON_FIXTURE restart: poke=0x4C500034:{0x4C100000|0x4C100000|0} poke=0x4C500044:{0x4C110000|0} poke=0x4C500054:0x4C100000
// PON_FIXTURE restart: poke=0x4C500064:{0x4C110000|0}
// PON_FIXTURE restart: poke=0x4C10001C:0x4C200000 poke=0x4C11001C:0x4C210000 poke=0x4C200008:{0x00030000|0x00660000|0x00700000}
// PON_FIXTURE restart: poke=0x4C210008:{0x00010000|0x00650000} poke=0x4C0005E0:{0|0x80000}
// PON_FIXTURE restart: poke=0x002FBDB0:{0|0x4CA00000} poke=0x4C500010:{0x12345678|0}
// PON_TEST: conv=thiscall args={-1|-1|-1|0|1|2|-2} ret=void use=restart seeds=512
// PON_TEST: stub=0x0006C064:{-1|0|1|2|-2} stub=0x001F9A11:{0|0x2000|0x6000|0x7FFF|0x18000|0x7FFFFFFF}
PON_FUNC(0x000711A9) void __thiscall SkAnimInst_Restart(SkAnimInst* self, s32 variant) {
    SK_FIELD(s32, self, 0x24)++;
    SkAnimInst_CommitRootMotion(self, 0);
    u8* action = SK_FIELD(u8*, self, 0x34);
    if (SK_FIELD(u32, action, 0x40) != 0) {
        SkAI* other = SK_FIELD(SkAI*, self->owner, 0x668);
        if (other != NULL && !(SK_FIELD(u8, other, 0x5F9) & 0x40)) {
            if (variant != -1)
                goto chosen;
            variant = SkAI_ChooseAnimForTarget(self->owner, action);
            if (variant < 0)
                variant = 0;
        }
        if (variant == -1)
            variant = 0;
    } else {
        if (variant != -1)
            goto chosen;
        variant = 0;
        if (SkOpaque(action) == NULL || SK_FIELD(s8, action, 0x27) <= 1)   // NULL check kept (action +0x40 was read)
            goto set;
        s32 r = rand() & 0x7FFF;
        if (SK_FIELD(s8, SK_FIELD(u8*, self, 0x34), 0x27) - 1 <= 0)
            goto set;
        u32* weight = (u32*)(SK_FIELD(u8*, self, 0x34) + 0x38);
        do {
            u32 c = *weight;
            if (c & 0xF0000000) {
                if ((c & 0x80000000) && (SK_FIELD(u32, self->owner, 0x5E0) & 0x80000))
                    break;
                if ((c & 0x40000000) && !(SK_FIELD(u32, self->owner, 0x5E0) & 0x80000))
                    break;
            } else if (r < (s32)(c & 0x0FFFFFFF)) {
                break;
            }
            weight += 4;
            variant++;
        } while (variant < SK_FIELD(s8, SK_FIELD(u8*, self, 0x34), 0x27) - 1);
    }
chosen:
    if (variant == -2)
        goto decode;
set:
    action = SkOpaque(SK_FIELD(u8*, self, 0x34));
    if (action != NULL && SK_FIELD(s8, action, 0x27) != 0 && SK_FIELD(u8*, action, 0x34 + variant * 16) != NULL) {
        u8** slot = &SK_FIELD(u8*, action, 0x34 + variant * 16);
        SK_FIELD(u8**, self, 0x3C) = slot;
        self->def = *slot;
        SK_FIELD(s32, self, 0x210) = SK_FIELD(s16, SK_FIELD(u8*, self->def, 0x1C), 0xA);
    } else {
        SK_FIELD(u8**, self, 0x3C) = NULL;
        self->def = NULL;
        SK_FIELD(s32, self, 0x210) = 0;
    }
decode:
    if (self->def != NULL) {
        if (SK_FIELD(s32, self, 0x210) >= 0x66) {
            const char* name = g_actionNames_002FBDB0 != NULL
                                   ? g_actionNames_002FBDB0[SK_FIELD(s16, SK_FIELD(u8*, self, 0x34), 2)]
                                   : "UNKNOWN";
            AnimEdError("a motion in action %s(ID:%d) has too many animation channels - email the animation scripters",
                        name, (s32)SK_FIELD(s16, SK_FIELD(u8*, self, 0x34), 2));
        }
        SkAnimInst_DecodeKeys(self);
    }
    SK_FIELD(f32, self, 0x214) = 0.0f;
    SK_FIELD(u32, self, 0x40) = SK_FIELD(u32, SK_FIELD(u8*, self, 0x34), 0x10);
}

// PON_TEST: conv=thiscall args=0x40900000 ret=void seeds=128 poke=0x40900208:{0|0x40A00000} poke=0x4090020C:{0|0x40B00000|0x40B00000}
// PON_TEST: poke=0x002FBDA4:{0|20|21|5} poke=0x002FBD9C:{0|0x40C00000}
PON_FUNC(0x00071332) void __thiscall SkAI_StopAnim(SkAI* self, SkAnimInst* inst) {
    SkAnimInst_CommitRootMotion(inst, 0);
    SkCacheNode* node = (SkCacheNode*)inst;
    if (node->next != NULL)
        node->next->prev = node->prev;
    else
        SK_FIELD(SkCacheNode*, self, 0x6D8) = node->prev;
    if (node->prev != NULL)
        node->prev->next = node->next;
    else
        SK_FIELD(SkCacheNode*, self, 0x6D4) = node->next;
    SK_FIELD(s32, self, 0x6DC)--;
    SkAnimInst_ReleaseCache(inst);
    if (g_skCacheCount > 20) {
        operator delete(inst);
        return;
    }
    node->prev = NULL;
    node->next = g_skCacheFirst;
    if (g_skCacheFirst != NULL)
        g_skCacheFirst->prev = node;
    else
        g_skCacheLast = node;
    g_skCacheCount++;
    g_skCacheFirst = node;
}

// .bss 0x002FBDC0: nesting depth of SkAI_UpdateAnim (-1 after running too deep).
PON_DATA(0x002FBDC0) s32 g_skAnimUpdateDepth;

static inline x87 Sk_FrameStep(SkAI* self) {
    return (x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0);
}

// One fade: value += step * rate, clamped to [0, 1] (the test against 0 uses the unrounded sum).
static inline void Sk_AdvanceFade(SkAI* self, f32* value) {
    x87 v = Sk_FrameStep(self) * (x87)value[1] + (x87)value[0];
    f32 vf = (f32)v;
    value[0] = vf;
    f32 r;
    if ((x87)0.0f > v)
        r = 0.0f;
    else if (vf > 1.0f)
        r = 1.0f;
    else
        r = vf;
    value[0] = r;
}

// Fixture "animupd": this AI with the instance 0x40900000 (definition 0x4C100000).
// PON_FIXTURE animupd: poke=0x002EEC5C:0x4A200000 poke=0x4A2002B0:{0x3D088889|0x3F800000} poke=0x4A200288:0x4A300000
// PON_FIXTURE animupd: poke=0x40900004:{0|0x3F000000|0xBF000000|0x40000000} poke=0x40900008:{0|0x3F800000|0xC1F00000|0x41F00000|0x80000001}
// PON_FIXTURE animupd: poke=0x4090000C:{0x3F000000|0xBF000000} poke=0x40900010:{0x3F800000|0xC1F00000|0x41F00000}
// PON_FIXTURE animupd: poke=0x40900014:{0x3F000000|0} poke=0x40900018:{0x3F800000|0xC1F00000|0x41F00000}
// PON_FIXTURE animupd: poke=0x4090001C:{0x3F000000|0x3F800000} poke=0x40900020:{0x3F800000|0xC1F00000|0x41F00000|0x2F800000}
// PON_FIXTURE animupd: poke=0x002FBDC0:{0|0|-1|7|3|0|6}
// PON_FIXTURE animupd: poke=0x40900038:{0|0x4C100000|0x4C100000|0x4C100000} poke=0x4C10002C:{0x0008000A|0x00200006}
// PON_FIXTURE animupd: poke=0x4C100028:{0x00020001|0x0000FFFF|0x00000005} poke=0x4C100008:{0|0x41200000|0xC1200000|0x41200000}
// PON_FIXTURE animupd: poke=0x40900054:{0|0x40E00000|0x41000000|0x3F800000} poke=0x40900040:{0x3F800000|0}
// PON_FIXTURE animupd: poke=0x4090005C:{0|0x3F000000} poke=0x40900044:{0|0x01000001|0x01000000}
// PON_FIXTURE animupd: poke=0x4090004C:{0x3F800000|0x3F000000|0|0|0x3F800000} poke=0x40900050:{0|0|0x3F800000|0xC1200000|0x3D800000}
// PON_FIXTURE animupd: poke=0x40900214:{0|0x40A00000|0x41A00000|0xC0A00000} poke=0x40900058:{0|0x40A00000}
// PON_FIXTURE animupd: poke=0x4F0007D4:{0x40900000|0x40900000|0} poke=0x4F0006D8:{0|0x80} poke=0x4F000350:{0|-20|-10}
// PON_FIXTURE animupd: poke=0x4F00051C:{0x4B000000|0x4B100000} poke=0x002EEC54:0x4A000000 poke=0x4A000144:0x4B000000
// PON_FIXTURE animupd: poke=0x40900034:0x4C500000
// PON_TEST: conv=thiscall args=0x40900000 ret=void use=animupd seeds=1024 stub=0x0002E04A:f{1|0.5|2|1}
PON_FUNC(0x000713E4) void __thiscall SkAI_UpdateAnim(SkAI* self, SkAnimInst* inst) {
    f32* fades = &SK_FIELD(f32, inst, 4);
    Sk_AdvanceFade(self, &fades[0]);
    Sk_AdvanceFade(self, &fades[2]);
    Sk_AdvanceFade(self, &fades[4]);
    Sk_AdvanceFade(self, &fades[6]);
    SK_FIELD(SkAnimInst*, self, 0x6E8) = inst;
    s32 depth = g_skAnimUpdateDepth;
    if (depth < 0)
        depth = 0;
    depth++;
    g_skAnimUpdateDepth = depth;
    if (depth > 7) {
        g_skAnimUpdateDepth = -1;
        return;
    }
    x87 step = Sk_FrameStep(self);
    u8* def = inst->def;
    f32 carry = SK_FIELD(f32, inst, 0x5C);
    SK_FIELD(f32, inst, 0x5C) = 0.0f;
    inst->frame = (f32)(step * (x87)SK_FIELD(f32, inst, 0x40) + (x87)carry + (x87)inst->frame);
    s32 frame = (s32)inst->frame;
    if (def != NULL && frame >= SK_FIELD(s16, def, 0x2E) - 1)
        SK_FIELD(u32, inst, 0x44) |= 1;
    else
        SK_FIELD(u32, inst, 0x44) &= ~1u;
    u32 flags = self->flags5D8 | SK_FIELD(u32, inst, 0x44);
    if (inst == (SkAnimInst*)self->anim)
        flags |= 0x80;
    if (SK_FIELD(s32, self, 0x250) < -10)
        SK_FIELD(f32, inst, 0x50) = SK_FIELD(f32, inst, 0x50) - 0.1f;
    x87 w = Sk_FrameStep(self) * (x87)SK_FIELD(f32, inst, 0x50) + (x87)SK_FIELD(f32, inst, 0x4C);
    SK_FIELD(f32, inst, 0x4C) = (f32)w;
    if (w > (x87)1.0f)
        SK_FIELD(f32, inst, 0x4C) = 1.0f;
    if (0.0f > SK_FIELD(f32, inst, 0x4C)) {
        SkAI_StopAnim(self, inst);
        goto out;
    }
    {
        f32 blend = SK_FIELD(f32, inst, 0x4C);
        f32 weight = (3.0f - blend * 2.0f) * SK_FIELD(f32, inst, 0x4C) * SK_FIELD(f32, inst, 0x4C);
        SK_FIELD(f32, inst, 0x48) = weight;
        if (def == NULL || !(SK_FIELD(f32, def, 8) != 0.0f))
            goto events;
        s16 start = SK_FIELD(s16, def, 0x28);
        if (start < 0) {
            f32 x = self->pos.x;
            f32 z = self->pos.z;
            x87 a = Sk_FrameStep(self) * (x87)SK_FIELD(f32, def, 8) * (x87)SK_FIELD(f32, inst, 0x40) * (x87)weight;
            Mat4_RotateRowsY((Mat4*)self->matrix, (f32)-a);
            self->pos.x = x;
            self->pos.z = z;
            goto events;
        }
        f32 turn = SK_FIELD(f32, def, 8) * weight;
        if (inst->frame < (f32)start)
            goto events;
        if (SK_FIELD(f32, def, 8) > 0.0f) {
            if (!(turn > SK_FIELD(f32, inst, 0x214)))
                goto other;
        } else {
        other:
            if (!(0.0f > SK_FIELD(f32, def, 8)) || !(SK_FIELD(f32, inst, 0x214) > turn))
                goto events;
        }
        if (weight == 0.0f && self->actor == g_skGamePointers_002EEC54->playerActor)
            SK_FIELD(s32, SK_FIELD(u8*, g_skViewport_002EEC5C, 0x288), 0x304) = 2;
        f32 x = self->pos.x;
        f32 z = self->pos.z;
        Mat4_RotateRowsY((Mat4*)self->matrix, 0.0f - (turn - SK_FIELD(f32, inst, 0x214)));
        if (flags & 0x80) {
            Vec3_RotateYApprox(&SK_FIELD(Vec3, self, 0x2EC), 0.0f - (turn - SK_FIELD(f32, inst, 0x214)));
            Vec3_RotateYApprox(&SK_FIELD(Vec3, self, 0x308), 0.0f - (turn - SK_FIELD(f32, inst, 0x214)));
            Vec3_RotateYApprox(&SK_FIELD(Vec3, self, 0x2F8), 0.0f - (turn - SK_FIELD(f32, inst, 0x214)));
            Vec3_RotateYApprox(&SK_FIELD(Vec3, self, 0x314), 0.0f - (turn - SK_FIELD(f32, inst, 0x214)));
        }
        SK_FIELD(f32, inst, 0x214) = turn;
        self->pos.x = x;
        self->pos.z = z;
    }
events:
    SkAI_RunEvents(self, inst, SK_FIELD(u8*, SK_FIELD(u8*, inst, 0x34), 0x30), frame,
                     (s32)SK_FIELD(f32, inst, 0x58), &flags);
    SK_FIELD(u32, inst, 0x58) = SK_FIELD(u32, inst, 0x54);
    SK_FIELD(u8, inst, 0x47) &= 0xFE;
out:
    if (g_skAnimUpdateDepth > 0)
        g_skAnimUpdateDepth--;
}

PON_REF(0x0005A6BD, &SkFightAI::AdaptToDamage_0005A6BD);
PON_REF(0x00091BCD, &SkBrain::NoteHit_00091BCD);
// The CRT sqrt with its ST0 result kept unrounded.
x87 Crt_sqrt_001F91A8(double x);
PON_REF(0x001F91A8, &Crt_sqrt_001F91A8);
// Physics impulse at a point (gameRimExeAI.h's Physics_BGImpulse_000C3740).
void Sk_BGImpulse_000C3740(SkGamePointers* gp, SkActor* actor, f32 radius, f32 force, const Vec3* pos, f32 c,
                           const Vec3* dir, s32 mode, u32* hit);
PON_REF(0x000C3740, &Sk_BGImpulse_000C3740);
extern "C" int sprintf(char* buffer, const char* format, ...);

static inline void Sk_FactionCheck(SkAI* a, SkAI* b) {
    if (!(SK_FIELD(u8, g_skGamePointers_002EEC54, 0) & 0x10) && a->actor->typeInfo->m_2C == b->actor->typeInfo->m_2C)
        a->actor->brain->faction->Check_0009C298(b->actor->brain->faction);
}

// Quirk: when the attacker has no FightAI, SkAI_MoveDamage leaves `kind` unset and
// AdaptToDamage gets a stale stack value (in the original the slot of the heading /
// reach temporaries); the test has the MoveDamage stub write it (out=).
// Fixture "strike": this AI (target 0x4C000000), the event 0x40900000, the instance
// 0x40A00000, state 0x40B00000; found AIs 0x4C000000.. come through out=.
// PON_FIXTURE strike: poke=0x4F0007D4:{0|0x40A00000|0x40C00000} poke=0x40C0003C:{0|1|1} poke=0x40C00060:{0|0x40D00000|0x40D00000} poke=0x40D00000:0x00050000
// PON_FIXTURE strike: poke=0x4F000828:{0x41200000|0} poke=0x4F00082C:{0xC61C4000|0x3F800000|0xC61C4000} poke=0x4F000830:{0|0x40A00000}
// PON_FIXTURE strike: poke=0x4F000834:{0x41A00000|0} poke=0x4F000838:{0xC61C4000|0x40000000|0x40000000} poke=0x4F00083C:{0|0x42C80000}
// PON_FIXTURE strike: poke=0x4F000768:{0|0x4C000000|0x4C000000|0x4C000000} poke=0x4F000794:{0|0|0|11} poke=0x4F00076C:{0|0|0x4C000000}
// PON_FIXTURE strike: poke=0x4F000170:{0|0x40A00000} poke=0x4F000174:0 poke=0x4F000178:{0|0xC0A00000} poke=0x4F000314:{0|0x41200000}
// PON_FIXTURE strike: poke=0x4F000318:{0|0x40000000} poke=0x4F00031C:{0|0xC1200000} poke=0x4F000140:{0x3F800000|0x3F3504F3} poke=0x4F000148:{0|0x3F3504F3}
// PON_FIXTURE strike: poke=0x4F000160:{0|0xBF3504F3} poke=0x4F000168:{0x3F800000|0x3F3504F3} poke=0x4F0006E4:{0|0x42340000} poke=0x4F0002D0:{0x40A00000|0x41F00000|0x40A00000|0}
// PON_FIXTURE strike: poke=0x4F000338:{0x3F800000|0x40000000}
// PON_FIXTURE strike: poke=0x002EF594:0x4A400000 poke=0x4A400314:{0|4|3|4} poke=0x002EEC5C:0x4A500000 poke=0x4A5002B0:{0x3D088889|0x3F800000}
// PON_FIXTURE strike: poke=0x4A500288:{0|0x4A600000} poke=0x4A6002D4:{0|1} poke=0x002EEC54:0x4A000000 poke=0x4A000000:{0|0|0x10}
// PON_FIXTURE strike: poke=0x4A000144:{0x4B000000|0} poke=0x4F00051C:{0x4B000000|0x4B000000|0x4B000000|0} poke=0x4B000144:0x4B600000 poke=0x4B00016C:0x4B900000
// PON_FIXTURE strike: poke=0x4B000420:{0|0x4B700000|0x4B700000} poke=0x4B700088:{0|4|0} poke=0x4B70043C:{0x4B710000|0} poke=0x4B71012C:{1|0}
// PON_FIXTURE strike: poke=0x4B00014C:7 poke=0x4F000520:0x4B800000 poke=0x4B800054:0x4B810000 poke=0x4B810000:{0xBF800000|0x3E4CCCCD}
// PON_FIXTURE strike: poke=0x4B810004:{0x3F800000|0x3E4CCCCD} poke=0x4B810010:{0x3F800000|0x40000000} poke=0x4B810014:{0x3FC00000|0x40400000}
// PON_FIXTURE strike: poke=0x40900000:{0x05000300|0x64001400|0x10000C00|0x05000300} poke=0x40900004:0x07000000
// PON_FIXTURE strike: poke=0x40900008:{0x000A000C|0x000A000A|0x0008000C|0x000A000C} poke=0x4090000C:{0x0000000B|0x005A000B|0x0000000A|0x0000000B}
// PON_FIXTURE strike: poke=0x4090001C:{0x41200000|0} poke=0x40900020:{0x41A00000|0x40000000} poke=0x40900024:{0x42480000|0x41200000}
// PON_FIXTURE strike: poke=0x40900028:{0|0x42340000|0} poke=0x40900034:{0x40A00000|0x41200000|0} poke=0x40900038:{0x41400000|0x41200000|0x40A00000}
// PON_FIXTURE strike: poke=0x40900040:0x40900100 poke=0x40900044:0x40900104
// PON_FIXTURE strike: poke=0x40A00034:0x4C500000 poke=0x4C500000:{0x00030000|0x00040000} poke=0x40A00044:{0|0x2000} poke=0x40A00054:{0x40A00000|0x41000000|0}
// PON_FIXTURE strike: poke=0x40A00058:{0x40800000|0} poke=0x40A00064:{0|0|2|4} poke=0x40A00214:{0|0x41200000|0}
// PON_FIXTURE strike: poke=0x40B00000:{0|0x01000000|0x04000000|0x05000000} poke=0x40B00100:{0|1}
// PON_FIXTURE strike: poke=0x4C000264:{0x41200000|0x41200000|0x3F000000|0x3C23D70A} poke=0x4C000294:{0x41200000|0x41200000|0x3F000000}
// PON_FIXTURE strike: poke=0x4C000674:{0|0x4F000100} poke=0x4C000858:{0x41200000|0} poke=0x4C00085C:{0x40A00000|0}
// PON_FIXTURE strike: poke=0x4C000650:{0|0|0|0x4F000100} poke=0x4C000654:{0|0|0|0x3F800000} poke=0x4C0006D4:{0x4C800000|0x4C800000|0} poke=0x4C000690:{0|0|0|0x40E00000} poke=0x4C0005D8:{0|0x4000000} poke=0x4C000660:{0|0x4F000100}
// PON_FIXTURE strike: poke=0x4C0001C8:{3|4} poke=0x4C000070:{0x41200000|0|0xC1200000} poke=0x4C000074:{0|0x41200000|0xC1200000} poke=0x4C000078:{0x41200000|0|0x41A00000} poke=0x4C0005F4:{0x41200000|0x40000000} poke=0x4C0005B8:{0|0x4B400000}
// PON_FIXTURE strike: poke=0x4C0005F8:{0|2} poke=0x4C000040:{0x3F800000|0} poke=0x4C000238:{0x3F800000|0x40000000} poke=0x4C00041C:0x4B001000 poke=0x4B00116C:{0|0x4B901000} poke=0x4B001144:0x4B600000 poke=0x4C000864:{0|0x4BA00000}
// PON_FIXTURE strike: poke=0x4C800044:{0|0x2000} poke=0x4C800050:{0|0xBF800000}
// PON_FIXTURE strike: poke=0x4C001264:{0x41200000|0x41200000|0x41200000|0x3C23D70A} poke=0x4C001294:{0x41200000|0x41200000|0x3C23D70A} poke=0x4C001674:{0|0x4F000100}
// PON_FIXTURE strike: poke=0x4C001650:{0|0|0|0x4F000100} poke=0x4C001654:{0|0|0|0x3F800000} poke=0x4C0016D4:{0x4C801000|0x4C801000|0} poke=0x4C001690:{0|0|0|0x40E00000} poke=0x4C0015D8:{0|0x4000000} poke=0x4C001660:{0|0x4F000100}
// PON_FIXTURE strike: poke=0x4C0011C8:{3|4} poke=0x4C001070:{0x41200000|0|0xC1200000} poke=0x4C001074:{0|0x41200000|0xC1200000} poke=0x4C001078:{0x41200000|0|0x41A00000} poke=0x4C0015F4:{0x41200000|0x40000000} poke=0x4C0015B8:{0|0x4B400000}
// PON_FIXTURE strike: poke=0x4C0015F8:{0|2} poke=0x4C001040:{0x3F800000|0} poke=0x4C001238:{0x3F800000|0x40000000} poke=0x4C00141C:0x4B002000 poke=0x4B00216C:{0|0x4B901000} poke=0x4B002144:0x4B600000 poke=0x4C001864:{0|0x4BA00000}
// PON_FIXTURE strike: poke=0x4C801044:{0|0x2000} poke=0x4C801050:{0|0xBF800000}
// PON_FIXTURE strike: poke=0x4C002264:{0x41200000|0x41200000|0x41200000|0x3C23D70A} poke=0x4C002294:{0x41200000|0x41200000|0x3C23D70A} poke=0x4C002674:{0|0x4F000100}
// PON_FIXTURE strike: poke=0x4C002650:{0|0|0|0x4F000100} poke=0x4C002654:{0|0|0|0x3F800000} poke=0x4C0026D4:{0x4C802000|0x4C802000|0} poke=0x4C002690:{0|0|0|0x40E00000} poke=0x4C0025D8:{0|0x4000000} poke=0x4C002660:{0|0x4F000100}
// PON_FIXTURE strike: poke=0x4C0021C8:{3|4} poke=0x4C002070:{0x41200000|0|0xC1200000} poke=0x4C002074:{0|0x41200000|0xC1200000} poke=0x4C002078:{0x41200000|0|0x41A00000} poke=0x4C0025F4:{0x41200000|0x40000000} poke=0x4C0025B8:{0|0x4B400000}
// PON_FIXTURE strike: poke=0x4C0025F8:{0|2} poke=0x4C002040:{0x3F800000|0} poke=0x4C002238:{0x3F800000|0x40000000} poke=0x4C00241C:0x4B003000 poke=0x4B00316C:{0|0x4B901000} poke=0x4B003144:0x4B600000 poke=0x4C002864:{0|0x4BA00000}
// PON_FIXTURE strike: poke=0x4C802044:{0|0x2000} poke=0x4C802050:{0|0xBF800000}
// PON_FIXTURE strike: poke=0x4B400014:0x3FC00000 poke=0x40E00030:0x40F00000 poke=0x4F000238:{0x3F800000|0x40000000}
// PON_TEST: conv=thiscall args=0x40900000,0x40A00000,{0|5|9|10|12|11},{5|10|11|12|15|11},0,0x40B00000,0x40B00100
// PON_TEST: ret=void use=strike seeds=2048 out=0x0006FBDE:1@0x30:{0x41200000|0x41300000} out=0x0006FBDE:1@0x34:{0x3F800000|0}
// PON_TEST: out=0x0006FBDE:1@0x38:{0|0x40A00000|0x40000000} stub=0x0006FBDE:{0|1|1} execute=0x00069156
// PON_TEST: out=0x000692AC:8@0:{0x4C000000|0x4C001000|0x4C002000} out=0x000692AC:8@4:{0x4C001000|0x4C002000}
// PON_TEST: out=0x000692AC:8@8:{0x4C002000|0x4C000000} stub=0x000692AC:{0|1|2|3|1}
// PON_TEST: stub=0x0006D63C:{0|0|0|1} stub=0x000694BB:{0|1} stub=0x00071193:{0|0x40E00000|0x40E00000}
// PON_TEST: stub=0x000680A4:f{0|0|90|-179.5|300|33.25|0|-400} stub=0x000680C7:f{0|45|-200|-400|600} stub=0x00027528:f{0|1|-3|2.5}
// PON_TEST: stub=0x00019E36:f{10|1|0.5|300} stub=0x0006918E:f{0|20000|5} stub=0x0002E04A:f{1|0.5|2}
// PON_TEST: stub=0x001F91A8:f{0|100|400|1000} stub=0x000696CB:f{5|10} stub=0x000697FE:f{3|7.5}
// PON_TEST: argmask=0x001F91A8:2:0 argmask=0x001F91A8:3:0 argmask=0x001F91A8:4:0
// PON_TEST: out=0x000696CB:2:{0|3|8} out=0x000C3740:8:{0|0|1}
PON_FUNC(0x0007184D) void __thiscall SkAI_EventStrike(SkAI* self, u8* ev, SkAnimInst* inst, s32 from, s32 to,
                                                      s32 unused, u8* state, u8* flags) {
    (void)unused;
    SkAnimInst* cur = (SkAnimInst*)self->anim;
    if (cur != NULL && SK_FIELD(void*, cur, 0x3C) != NULL && SK_FIELD(u8*, cur, 0x60) != NULL) {
        Mat4 m;
        if (SkAI_GetHardpointMatrix(self, SK_FIELD(u8*, cur, 0x60)[2], &m, 0)) {
            Vec3* last = &SK_FIELD(Vec3, self, 0x828);
            if (!Vec3_Equal((Vec3*)&m.m[12], last)) {
                u32* prev = &SK_FIELD(u32, self, 0x834);
                prev[0] = ((u32*)last)[0];
                prev[1] = ((u32*)last)[1];
                prev[2] = ((u32*)last)[2];
                last->x = m.m[12];
                last->y = m.m[13];
                last->z = m.m[14];
            }
        } else {
            SK_FIELD(f32, self, 0x82C) = -10000.0f;
        }
    }
    if (SK_FIELD(SkAI*, self, 0x668) != NULL)
        SK_FIELD(SkAI*, SK_FIELD(SkAI*, self, 0x668), 0x670) = self;
    SK_FIELD(u8*, inst, 0x60) = ev;
    if (!(SK_FIELD(u8, inst, 0x64) & 2) && from < SK_FIELD(s16, ev, 0xC) && self->m_694 < 11 &&
        SK_FIELD(f32, ev, 0x38) > (f32)from && (f32)to >= SK_FIELD(f32, ev, 0x34) &&
        !(SK_FIELD(f32, ev, 0x38) == SK_FIELD(f32, ev, 0x34))) {
        if (state[3] & 1) {
            f32 h = (f32)Vec3_HeadingXDegrees((Vec3*)self->matrix);
            SK_FIELD(f32, self, 0x1D0) = h;
            if (*flags & 0xF)
                SK_FIELD(f32, self, 0x1D0) = h - SK_FIELD(f32, self, 0x5E4);
        }
        SkAI* tgt = SK_FIELD(SkAI*, self, 0x668);
        if (tgt != NULL) {
            if (1.0f >= SK_FIELD(f32, tgt, 0x264) || 1.0f >= SK_FIELD(f32, tgt, 0x294)) {
                inst->flags64 |= 2;
                goto hits;
            }
        }
        if (tgt != NULL && !(0.01f > SK_FIELD(f32, tgt, 0x264))) {
            f32 rate;
            f32 left = SK_FIELD(f32, ev, 0x38) - inst->frame;
            if (left > 0.0f) {
                rate = (inst->frame - SK_FIELD(f32, inst, 0x58)) * 1.3f / left;
                if (rate > 1.0f)
                    rate = 1.0f;
                if (0.0f > rate)
                    rate = 1.0f;
            } else {
                rate = 1.0f;
            }
            Vec3 d;
            d.x = tgt->pos.x - self->target.x;
            d.y = 0.0f;
            d.z = tgt->pos.z - self->target.z;
            f32 ang = (f32)-(Atan2_00027528(d.x, 0.0f - d.z) * (x87)57.2957763671875f);
            f32 head = (f32)Vec3_HeadingXDegrees((Vec3*)self->matrix);
            f32 diff = ang - (SK_FIELD(f32, inst, 0x214) + SK_FIELD(f32, ev, 0x28) + head);
            while (diff > 180.0f)
                diff = diff - 360.0f;
            while (-180.0f > diff)
                diff = diff + 360.0f;
            f32 turn = diff * rate;
            if (turn > 15.0f)
                turn = 15.0f;
            if (-15.0f > turn)
                turn = -15.0f;
            SkAI_TurnDegrees(self, turn);
            if (inst->flags64 & 4)
                goto hits;
            f32 dist = (f32)Crt_sqrt_001F91A8((double)((x87)d.z * (x87)d.z + (x87)d.x * (x87)d.x));
            f32 reach2 = SK_FIELD(f32, ev, 0x1C) * SK_FIELD(f32, ev, 0x1C) + SK_FIELD(f32, ev, 0x24) * SK_FIELD(f32, ev, 0x24);
            f32 gap = (f32)((x87)dist - Crt_sqrt_001F91A8((double)reach2));
            tgt = SK_FIELD(SkAI*, self, 0x668);
            if (tgt != NULL && SK_FIELD(SkAI*, tgt, 0x674) == self) {
                f32 r2 = SK_FIELD(f32, tgt, 0x858) * SK_FIELD(f32, tgt, 0x858) +
                         SK_FIELD(f32, tgt, 0x85C) * SK_FIELD(f32, tgt, 0x85C);
                gap = (f32)((x87)gap - Crt_sqrt_001F91A8((double)r2));
            }
            f32 maxRatio = 40.0f, maxStep = 60.0f, minGap = 350.0f;
            if (g_skDebugSettings_002EF594->levelType == 4) {
                maxRatio = 100.0f;
                maxStep = 150.0f;
                minGap = 500.0f;
            }
            if (minGap > gap) {
                f32 step = gap * rate;
                if (maxStep > step && maxRatio > gap / (SK_FIELD(f32, ev, 0x38) - inst->frame)) {
                    x87 k = (x87)step / SkVec3_Length_00019E36(&d);
                    d.x = (f32)((x87)d.x * k);
                    d.y = (f32)((x87)0.0f * k);
                    d.z = (f32)(k * (x87)d.z);
                    SkAI_MoveBy(self, &d);
                    goto hits;
                }
            }
            inst->flags64 |= 4;
            goto hits;
        }
        if (g_skDebugSettings_002EF594->levelType == 4) {
            f32 a = (f32)((x87)SK_FIELD(f32, self, 0x1D0) - Vec3_HeadingXDegrees((Vec3*)self->matrix));
            a = a - (SK_FIELD(f32, inst, 0x214) + SK_FIELD(f32, ev, 0x28));
            while (a > 180.0f)
                a = a - 360.0f;
            while (-180.0f > a)
                a = a + 360.0f;
            f32 full = a;
            f32 c = a;
            if (c > 8.0f)
                c = 8.0f;
            if (-8.0f > c)
                c = -8.0f;
            x87 s = Sk_FrameStep(self) * (x87)c;
            f32 t = (f32)s;
            if (s / (x87)full > (x87)1.0f)
                t = full;
            SkAI_TurnDegrees(self, t);
        }
    }
hits:
    {
        u8 crossed = 0;
        s32 kC = SK_FIELD(s16, ev, 0xC);
        if (to >= kC && from < kC) {
            crossed = 1;
        } else {
            s16 kA = SK_FIELD(s16, ev, 0xA);
            if (to >= kA && (from < kA || to < SK_FIELD(s16, ev, 8))) {
                // inside the strike frames
            } else if ((state[3] & 4) && to >= kA && from < SK_FIELD(s16, ev, 8) && kA != SK_FIELD(s16, ev, 8)) {
                // a strike that is held
            } else {
                return;
            }
        }
        s32 kA = SK_FIELD(s16, ev, 0xA);
        if (to >= kA && from < kA && g_skGamePointers_002EEC54 != NULL)
            SK_FIELD(s32, g_skGamePointers_002EEC54, 0x1EC)++;
        Vec3 p = SK_FIELD(Vec3, ev, 0x1C);
        Vec3_RotateYApprox(&p, 0.0f - SK_FIELD(f32, inst, 0x214));
        const f32* m = self->matrix;
        f32 px = ((((m[8] * p.z + m[4] * p.y) + p.x * m[0]) + self->pos.x) - self->pos.x) + self->target.x;
        f32 py = self->target.y + ((((m[9] * p.z + m[5] * p.y) + m[1] * p.x) + self->pos.y) - self->pos.y);
        f32 pz = self->target.z + ((((m[10] * p.z + m[6] * p.y) + m[2] * p.x) + self->pos.z) - self->pos.z);
        p.x = px;
        p.y = py;
        p.z = pz;
        Vec3 hit;
        if (SK_FIELD(f32, self, 0x82C) == -10000.0f) {
            hit = p;
        } else {
            hit.x = SK_FIELD(f32, self, 0x828);
            hit.y = SK_FIELD(f32, self, 0x82C);
            hit.z = SK_FIELD(f32, self, 0x830);
        }
        f32 radius = 58.0f;
        Vec3 dir;
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = -20.0f;
        x87 hd = Vec3_HeadingXDegrees((Vec3*)self->matrix);
        s32 turnBy = SK_FIELD(s16, ev, 0xE);
        Vec3_RotateYApprox(&dir, (f32)(hd + (x87)turnBy));
        u32 hitSomething = 0;
        if (SK_FIELD(s16, ev, 0xA) == SK_FIELD(s16, ev, 8)) {
            Sk_BGImpulse_000C3740(g_skGamePointers_002EEC54, self->actor, 58.0f, 25.0f, &p, 3.5f, &dir, 2,
                                  &hitSomething);
        } else {
            Vec3* last = &SK_FIELD(Vec3, self, 0x828);
            Vec3* prev = &SK_FIELD(Vec3, self, 0x834);
            if (Vec3_DistanceSq_0006918E(prev, last) > (x87)10092.0f) {
                radius = 72.5f;
                Vec3 mid = *prev;
                mid.x = (last->x + mid.x) * 0.5f + hit.x;
                mid.y = (last->y + mid.y) * 0.5f + hit.y;
                mid.z = (last->z + mid.z) * 0.5f + hit.z;
                Sk_BGImpulse_000C3740(g_skGamePointers_002EEC54, self->actor, 72.5f, 25.0f, &mid, 3.5f, &dir, 2,
                                      &hitSomething);
            }
            Sk_BGImpulse_000C3740(g_skGamePointers_002EEC54, self->actor, radius, 25.0f, &hit, 3.5f, &dir, 2,
                                  &hitSomething);
        }
        if (hitSomething != 0)
            SK_FIELD(u32, self, 0x5DC) |= 2;
        f32 reach = g_skDebugSettings_002EF594->levelType == 3 ? 75.0f : 95.0f;
        u8* cam = SK_FIELD(u8*, g_skViewport_002EEC5C, 0x288);
        if ((cam == NULL || SK_FIELD(s32, cam, 0x2D4) != 1) && g_skGamePointers_002EEC54->playerActor == self->actor)
            reach = reach + 20.0f;
        Vec3 a;
        a.x = hit.x - self->pos.x;
        a.z = hit.z - self->pos.z;
        a.y = 0.0f;
        f32 s = (f32)((x87)-1.0f / SkVec3_Length_00019E36(&a) * (x87)40.0f);
        a.z = a.z * s + hit.z;
        a.x = a.x * s + hit.x;
        a.y = hit.y + s * 0.0f;
        Vec3 b;
        b.x = p.x - self->pos.x;
        b.z = p.z - self->pos.z;
        b.y = 0.0f;
        f32 s2 = (f32)((x87)-1.0f / SkVec3_Length_00019E36(&b) * (x87)40.0f);
        b.x = b.x * s2 + p.x;
        b.z = b.z * s2 + p.z;
        b.y = p.y + s2 * 0.0f;
        for (s32 pass = 0; pass < 2; pass++) {
            SkAI* found[3];
            s32 n;
            if (pass == 0) {
                if (!crossed)
                    continue;
                n = SkAI_FindActorsInRange(self, &b, reach, 10, -10.0f, 180.0f, 1, 0, 0, found,
                                           SK_FIELD(SkAI*, self, 0x668));
                hit = p;
            } else {
                if (SK_FIELD(s16, ev, 0xA) == SK_FIELD(s16, ev, 8))
                    continue;
                n = SkAI_FindActorsInRange(self, &a, reach * 1.3f, 10, -10.0f, 180.0f, 3, 0, 0, found, NULL);
            }
            if (n == 0)
                continue;
            for (s32 i = 0; i < n; i++) {
                SkAI* o = found[i];
                if (o == SK_FIELD(SkAI*, self, 0x668)) {
                    if (pass != 0)
                        continue;
                } else {
                    Vec3 u, v;
                    if (pass == 0) {
                        u.x = b.x - self->pos.x;
                        u.z = b.z - self->pos.z;
                    } else {
                        u.x = a.x - self->pos.x;
                        u.z = a.z - self->pos.z;
                    }
                    v.x = o->pos.x - self->pos.x;
                    v.z = o->pos.z - self->pos.z;
                    u.y = 0.0f;
                    v.y = 0.0f;
                    Vec3_Normalize_00056D17(&u);
                    Vec3_Normalize_00056D17(&v);
                    f32 dot = v.y * u.y + v.z * u.z + v.x * u.x;
                    f32 minDot = pass != 0 ? 0.5f : 0.9063000082969666f;
                    if (minDot > dot)
                        continue;
                }
                if (0.01f > SK_FIELD(f32, o, 0x264) || 0.01f > SK_FIELD(f32, o, 0x294))
                    continue;
                if (SkAI_IsLineBlocked(self, o, &hit))
                    continue;
                if (SK_FIELD(SkAI*, o, 0x650) == self || SK_FIELD(f32, o, 0x654) > 0.0f) {
                    SK_FIELD(f32, o, 0x654) = 2.0f;
                    continue;
                }
                if (o->anim == NULL || SK_FIELD(u8*, o, 0x690) != NULL)
                    goto next;
                if (SK_FIELD(SkAI*, o, 0x674) == self &&
                    ((SK_FIELD(u8, o, 0x5DB) & 4) || SK_FIELD(SkAI*, o, 0x660) == self) &&
                    SK_FIELD(s32, o, 0x1C8) == SK_FIELD(s16, SK_FIELD(u8*, inst, 0x34), 2)) {
                    // blocked
                    if (SK_FIELD(SkAI*, self, 0x66C) == NULL) {
                        SK_FIELD(SkAI*, self, 0x660) = o;
                        Sk_FactionCheck(o, self);
                    }
                    if (SK_FIELD(s8, ev, 1) != 0x14) {
                        char text[512];
                        sprintf(text, "Block Succeeded: frame %.1f\n", (double)self->anim->frame);
                        SkActorLink* link = self->actor->link;
                        if (link != NULL && !(link->flags88 & 4) && link->m_43C != NULL && link->m_43C->m_12C != 0)
                            SK_FIELD(u8, self->actor->link, 0x8A) |= 0x40;
                        self->flags5D4 = (self->flags5D4 & 0xFDEFFF7E) | 4;
                        if (!(SK_FIELD(u32, inst, 0x44) & 0x2000)) {
                            state[1] |= 0x30;
                            SK_FIELD(u32, inst, 0x44) |= 0x2000;
                        }
                        if (!(SK_FIELD(u32, o->anim, 0x44) & 0x2000))
                            SK_FIELD(u8, found[i]->anim, 0x45) |= 0x30;
                        SK_FIELD(f32, o, 0x360) = 20.0f;
                        continue;
                    }
                }
                {
                    u8* zone = SK_FIELD(u8*, self->actionTable, 0x54);
                    f32 dy = hit.y - found[i]->pos.y;
                    f32 rel = dy / found[i]->height;
                    if (-5.0f > dy)
                        continue;
                    if (SK_FIELD(f32, zone, 4) > rel) {
                        if (!(rel > SK_FIELD(f32, zone, 0)))
                            continue;
                    } else if (!(SK_FIELD(f32, zone, 0x10) > rel) && !(SK_FIELD(f32, zone, 0x14) > rel)) {
                        continue;
                    }
                    if (SK_FIELD(SkAI*, o, 0x660) == NULL) {
                        SK_FIELD(SkAI*, o, 0x660) = self;
                        Sk_FactionCheck(o, self);
                    }
                    if (SK_FIELD(SkAI*, self, 0x66C) == NULL) {
                        SK_FIELD(SkAI*, self, 0x660) = o;
                        Sk_FactionCheck(o, self);
                    }
                    SkAI* t = found[i];
                    SK_FIELD(SkAI*, t, 0x650) = self;
                    SK_FIELD(f32, t, 0x654) = 2.0f;
                    SK_FIELD(s32, t, 0x658) = SK_FIELD(s16, SK_FIELD(u8*, inst, 0x34), 2);
                    state[1] |= 8;
                    SK_FIELD(u8*, o, 0x690) =
                        SkAI_BestVariantOf(o, o == SK_FIELD(SkAI*, self, 0x668) ? SK_FIELD(u8**, ev, 0x40)
                                                                                 : SK_FIELD(u8**, ev, 0x44));
                    if (SK_FIELD(u8*, o, 0x690) == NULL)
                        break;
                    f32 oh = (f32)Vec3_HeadingXDegrees((Vec3*)o->matrix);
                    x87 from_;
                    if (SK_FIELD(f32, self, 0x82C) != -10000.0f && SK_FIELD(f32, self, 0x838) != -10000.0f && !crossed) {
                        Vec3 dv;
                        dv.x = SK_FIELD(f32, self, 0x828) - SK_FIELD(f32, self, 0x834);
                        dv.y = SK_FIELD(f32, self, 0x82C) - SK_FIELD(f32, self, 0x838);
                        dv.z = SK_FIELD(f32, self, 0x830) - SK_FIELD(f32, self, 0x83C);
                        from_ = Vec3_HeadingZDegrees(&dv);
                    } else {
                        x87 hh = Vec3_HeadingXDegrees((Vec3*)self->matrix);
                        s32 e = SK_FIELD(s16, ev, 0xE);
                        from_ = hh + (x87)e;
                    }
                    f32 side = (f32)((x87)180.0f - ((x87)oh - from_));
                    while (side > 180.0f)
                        side = side - 360.0f;
                    while (-180.0f > side)
                        side = side + 360.0f;
                    s32 sev = SK_FIELD(s8, ev, 1);
                    if (sev == 0x14)
                        sev = 7;
                    SkAI* h = found[i];
                    h->m_694 = sev;
                    f32 height;
                    if (sev < 11 && !(SK_FIELD(u8, o, 0x5F8) & 2) && o->model != NULL)
                        height = o->model->height;
                    else
                        height = 1.0f;
                    h = found[i];
                    h->height = height;
                    h->flags5D4 = (h->flags5D4 & 0xFDEFFF7E) | 4;
                    SK_FIELD(f32, h, 0x69C) = side;
                    SK_FIELD(f32, h, 0x6A8) = side;
                    SK_FIELD(f32, h, 0x6A0) = 0.0f;
                    SK_FIELD(u32, self, 0x5DC) |= 1;
                    SK_FIELD(f32, o, 0x6A4) = rel;
                    if (SK_FIELD(u8, ev, 3) < 0x64) {
                        s32 kind;
                        f32 damage;
                        if (o == SK_FIELD(SkAI*, self, 0x668))
                            damage = SkAI_MoveDamage(self, SK_FIELD(u8, ev, 3), 1.0f, &kind);
                        else
                            damage = SkAI_MoveDamage(self, SK_FIELD(u8, ev, 7), 1.0f, &kind);
                        SK_FIELD(s32, o, 0x868) = SK_FIELD(u8, ev, 3);
                        f32 taken = SkAI_TakeHit(found[i], damage, self, SK_FIELD(s32, found[i], 0x868));
                        if (o->fightAI != NULL)
                            o->fightAI->AdaptToDamage_0005A6BD(kind);
                        SkAI* r = found[i];
                        SK_FIELD(SkAI*, r, 0x68C) = self;
                        SK_FIELD(f32, r, 0x86C) = 0.0f;
                        SK_FIELD(f32, r, 0x870) = taken;
                        SK_FIELD(s32, found[i], 0x874) = self->actor != NULL ? SK_FIELD(s32, self->actor, 0x14C) : -1;
                        if (found[i]->actor->brain != NULL)
                            o->actor->brain->NoteHit_00091BCD(self->actor, (s32)taken, 1);
                    }
                    if (SK_FIELD(f32, o, 0x238) != SK_FIELD(f32, self, 0x238)) {
                        SkAI* r = found[i];
                        SK_FIELD(f32, r, 0x23C) = 1.0f;
                        SK_FIELD(f32, r, 0x240) = 50.0f;
                        SK_FIELD(u32, r, 0x238) = SK_FIELD(u32, self, 0x238);
                    }
                    SkAI* r = found[i];
                    SK_FIELD(s32, r->actor, 0x3DC) = -50;
                    SK_FIELD(f32, r, 0x2BC) = 0.0f;
                    if (SkAI_IsLinkedTo(self, r)) {
                        SkAI* q = found[i];
                        u8* events = SK_FIELD(u8*, SK_FIELD(u8*, q, 0x690), 0x30);
                        SK_FIELD(s32, q, 0x690) = -1;
                        if (q->anim != NULL) {
                            u32 fl = q->flags5D8 | 0x80;
                            if (0.0f > SK_FIELD(f32, q->anim, 0x50))
                                SK_FIELD(f32, o->anim, 0x50) = 0.0f;
                            SkAI_RunEvents(found[i], (SkAnimInst*)found[i]->anim, events, 0, 0, &fl);
                            SK_FIELD(u8, found[i]->anim, 0x47) &= 0xFE;
                        }
                    }
                }
            next:
                if (SK_FIELD(s16, ev, 0xA) == SK_FIELD(s16, ev, 8))
                    return;
            }
        }
    }
}

// The empty debug-draw stub (0x00023ECD, also SkLabel_00023ECD) with a sweep's arguments.
void Sk_DebugDraw_00023ECD(s32 colour, const Vec3* a, const Vec3* b, s32 flag, f32 size);
PON_REF(0x00023ECD, &Sk_DebugDraw_00023ECD);

// Fixture "hide": the actor's brain (+0x2C8 hiding) and the corridor through out=.
// PON_FIXTURE hide: poke=0x4F00051C:0x4B000000 poke=0x4B00016C:{0|0x4B900000|0x4B900000} poke=0x4B9002C8:{1|1|0}
// PON_FIXTURE hide: poke=0x4B00014C:9 poke=0x4F000160:{0|0x3F3504F3} poke=0x4F000164:0 poke=0x4F000168:{0x3F800000|0x3F3504F3}
// PON_FIXTURE hide: out=0x000854C2:1@0:{0x3F800000|0|0xBF3504F3|0x40000000} out=0x000854C2:1@4:{0|0} out=0x000854C2:1@8:{0|0x3F800000|0x3F3504F3}
// PON_FIXTURE hide: out=0x000854C2:2@0:{0x42C80000|0x41200000} out=0x000854C2:2@4:{0|0x40000000} out=0x000854C2:2@8:{0x42C80000|0x42480000}
// PON_FIXTURE hide: out=0x000854C2:3@0:{0x42C80000|0|0x41200000} out=0x000854C2:3@4:0 out=0x000854C2:3@8:{0|0x41200000}
// PON_FIXTURE hide: out=0x000854C2:4:{0|0x41200000|0x42C80000} out=0x000854C2:5:{0|0x40A00000|0x42480000}
// PON_FIXTURE hide: poke=0x4F000170:{0x42C80000|0x41200000|0x43480000} poke=0x4F000174:{0|0x40000000}
// PON_FIXTURE hide: poke=0x4F000178:{0x42480000|0|0xC2C80000|0x43160000} poke=0x002EF594:0x4A400000 poke=0x4A40018C:{0|1}
// PON_TEST: conv=thiscall args={0x41200000|0x3F800000},{0|0x42340000|0x7F800001},{0|0x40A00000|0xC2C80000},{0|0x40A00000},{0|1|2|3}
// PON_TEST: ret=void use=hide seeds=768 stub=0x00019E36:f{100|50|0.5|1e-3} deref=0x00019E36:ecx:12 deref=0x000683C9:ecx:12
// PON_TEST: stub=0x0004AE43:f{0|1|3.14159|2|0.3|-1|-4|5}
PON_FUNC(0x000729EE) void __thiscall SkAI_StartHideInterpolate(SkAI* self, f32 frames, f32 turn, f32 offset,
                                                               f32 margin, u32 mode) {
    Vec3 fwd = *(Vec3*)&self->matrix[8];
    x87 t87 = turn;
    __asm__("" : "+t"(t87));        // through the x87 stack (fld/fstp)
    Vec3_RotateYApprox(&fwd, (f32)t87);
    SkActor* actor = self->actor;
    if (actor->brain != NULL && SK_FIELD(s32, actor->brain, 0x2C8) == 0) {
        RimTrace("WARNING: Animation tried to do a hide node interpolate on a character that was not hiding!(ID# %d)!!",
                 SK_FIELD(s32, actor, 0x14C));
        return;
    }
    Vec3 n, a, b;
    n.x = 1.0f;
    n.y = 0.0f;
    n.z = 0.0f;
    b.x = 100.0f;
    b.y = 0.0f;
    b.z = 0.0f;
    a.x = 100.0f;
    a.y = 0.0f;
    a.z = 100.0f;
    f32 startIn = 0.0f;
    f32 endIn = 0.0f;
    SkGetCorridor_000854C2(actor, &n, &a, &b, &startIn, &endIn);
    startIn = startIn + margin;
    endIn = endIn + margin;
    f32 k = -1.0f;
    __asm__("" : "+x"(k));          // real multiplies (x * -1 is not -x for NaN)
    f32 ny = n.y * k;
    f32 nz = n.z * k;
    f32 nx = n.x * k;
    f32 cross = fwd.z * nx - fwd.x * nz;
    f32 dot = fwd.y * ny + nz * fwd.z + fwd.x * nx;
    if (cross > 1.0f)
        cross = 1.0f;
    if (-1.0f > cross)
        cross = -1.0f;
    f32 ang = (f32)(Acos_0004AE43(0.0f - cross) * (x87)57.2957763671875f);
    if (0.0f > dot)
        ang = 180.0f - ang;
    while (ang > 180.0f)
        ang = ang - 360.0f;
    while (-180.0f > ang)
        ang = ang + 360.0f;
    f32 d = (b.y - self->pos.y) * ny + (b.z - self->pos.z) * nz + (b.x - self->pos.x) * nx - offset;
    if ((d > 80.0f || -80.0f > d) && SK_FIELD(s32, g_skDebugSettings_002EF594, 0x18C) != 0)
        Sk_DebugDraw_00023ECD(0xC8, &b, &a, 0, 5.0f);
    f32 rx = d * nx;
    f32 rz = d * nz;
    Vec3 e;
    e.x = a.x - b.x;
    e.y = a.y - b.y;
    e.z = a.z - b.z;
    Vec3 e2 = e;
    f32 len = (f32)SkVec3_Length_00019E36(&e2);
    f32 inv = 1.0f / len;
    f32 ux = e.x * inv;
    f32 uy = e.y * inv;
    f32 uz = e.z * inv;
    f32 t = (self->pos.z - b.z) * uz + (self->pos.y - b.y) * uy + (self->pos.x - b.x) * ux;
    if (startIn > len - endIn) {
        startIn = (len - endIn - startIn) * 0.5f + startIn;
        endIn = len - startIn;
    }
    u32 low = mode & 1;
    f32 ox = rx, oz = rz;
    if (low == 0 && (startIn > t || (mode & 2))) {
        f32 over = t - startIn;
        ox = rx - ux * over;
        oz = rz - uz * over;
    }
    if (!(mode & 2)) {
        f32 hi = len - endIn;
        if (t > hi || low != 0) {
            f32 over = t - hi;
            ox = ox - ux * over;
            oz = oz - uz * over;
        }
    }
    SK_FIELD(u32, self, 0x5F8) |= 8;
    f32 r = 1.0f / frames;
    SK_FIELD(f32, self, 0x6AC) = frames;
    SK_FIELD(f32, self, 0x6B0) = ox * r;
    SK_FIELD(f32, self, 0x6B4) = r * 0.0f;
    SK_FIELD(f32, self, 0x6B8) = oz * r;
    SK_FIELD(f32, self, 0x6BC) = ang / frames;
    SK_FIELD(f32, self, 0x6C0) = 0.0f;
}

// .rdata 0x00285850: the eight directions of a 4-bit input direction (-1: none).
PON_DATA(0x00285850) const s32 g_skInputDirIndex[16] = {-1, 0, 4, -1, 6, 7, 5, -1, 2, 1, 3, -1, -1, -1, -1, -1};
// .rdata 0x00285890 / 0x002858B0: their local z and x components.
PON_DATA(0x00285890) const f32 g_skInputDirZ[8] = {1.0f, 0.7071f, 0.0f, -0.7071f, -1.0f, -0.7071f, 0.0f, 0.707f};
PON_DATA(0x002858B0) const f32 g_skInputDirX[8] = {0.0f, 0.7071f, 1.0f, 0.7071f, 0.0f, -0.7071f, -1.0f, -0.707f};

// PON_TEST: conv=thiscall args={0|0x40A00000|0x3F800000|0x7FC00000},{1|2|4|5|8|9|0x21|0x42|0x81|0x61|0xA4|3|0x88|0x29}
// PON_TEST: ret=void seeds=2048 poke=0x4F0007AC:{0xBF800000|0xBF800000|0|0x7FC00000} poke=0x4F00051C:0x4B000000
// PON_TEST: poke=0x4B000094:{5|6} poke=0x4F00032C:{5|6|6} poke=0x002EEC54:0x4A000000 poke=0x4A000144:0x4B000000
// PON_TEST: poke=0x4B000178:{0x4F000100|0x4F000100|0x4C000000} poke=0x4F0006D8:{0x8000|0x8000|0}
// PON_TEST: poke=0x4F000140:{0x3F800000|0x3F3504F3} poke=0x4F000148:{0|0x3F3504F3} poke=0x4F000150:{0|0x3F000000}
// PON_TEST: poke=0x4F000160:{0|0xBF3504F3} poke=0x4F000168:{0x3F800000|0x3F3504F3} poke=0x4F000158:{0|0x3F000000}
// PON_TEST: stub=0x0006E40F:{0x40900000} poke=0x40900000:{0x3F800000|0xBF800000|0|0x3F3504F3|0x3E800000|0x40000000|0xC0000000|0xC0000000|0xBE8F5C29}
// PON_TEST: poke=0x40900008:{0|0x3F800000|0xBF3504F3|0x3F7D70A4|0xBF000000} stub=0x0004AE43:f{0|1|3.14159|2|0.3}
PON_FUNC(0x00072E21) void __thiscall SkAI_SteerFromWall(SkAI* self, f32 rate, u32 mode) {
    if (SK_FIELD(f32, self, 0x6AC) >= 0.0f)
        return;
    u32 stamp = SK_FIELD(u32, self->actor, 0x94);
    if (SK_FIELD(u32, self, 0x22C) == stamp)
        return;
    SK_FIELD(u32, self, 0x22C) = stamp;
    if (g_skGamePointers_002EEC54->playerActor->ai != self)
        return;
    if (!(SK_FIELD(u8, self, 0x5D9) & 0x80))
        return;
    s32 dir = g_skInputDirIndex[mode & 0xF];
    if (dir < 0)
        return;
    const f32* m = self->matrix;
    f32 cz = g_skInputDirZ[dir];
    f32 cx = g_skInputDirX[dir];
    f32 fx = m[8] * cz + m[0] * cx + m[4] * 0.0f;
    f32 fz = m[10] * cz + m[2] * cx + m[6] * 0.0f;
    Vec3* w = SkAI_ProbeWall(self);
    f32 dot = w->z * fz + w->x * fx;
    f32 cross = w->x * fz - w->z * fx;
    if (!(dot > 0.0f))
        return;
    if (!(mode & 0x80) && (0.866f > dot || (mode & 0x60))) {
        f32 s = rate;
        if (rate == 0.0f)
            s = 1.0f;
        f32 a;
        if (0.0f > cross) {
            if (!(mode & 0x20) && (mode & 0x40))
                return;
            a = dot * s * 2.0f;
        } else {
            if (!(mode & 0x40) && (mode & 0x20))
                return;
            a = dot * s * -2.0f;
        }
        SkAI_TurnDegrees(self, a);
        return;
    }
    if (rate == 0.0f) {
        if (cross > 1.0f)
            cross = 1.0f;
        if (-1.0f > cross)
            cross = -1.0f;
        x87 c87 = cross;
        __asm__("" : "+t"(c87));
        SkAI_TurnDegrees(self, (f32)(Acos_0004AE43((f32)c87) * (x87)-57.2957763671875f));
    } else if (cross > rate * 0.06f) {
        x87 r87 = rate;
        __asm__("" : "+t"(r87));
        SkAI_TurnDegrees(self, (f32)r87);
    } else if (rate * -0.06f > cross) {
        SkAI_TurnDegrees(self, 0.0f - rate);
    } else {
        SkAI_TurnDegrees(self, cross * 10.0f);
    }
}

// Fixture "vel": flying-level gating, a chain (parent 0x4C000000 with +0x5DB
// bit 0x40 or not), velocities and gravity.
// PON_FIXTURE vel: poke=0x002EF594:0x4A400000 poke=0x4A400314:{0|4|4|4} poke=0x002EEC54:0x4A000000
// PON_FIXTURE vel: poke=0x4A00044C:{0|0x10000|0x10000|0x800} poke=0x4A000000:{0|0x10} poke=0x4A00051C:{0x4B100000|0|0x4B100000}
// PON_FIXTURE vel: poke=0x4A000570:{0x4B200000|0x4B200000|0} poke=0x4B100178:{0x4C100000|0x4F000100|0x4C100000}
// PON_FIXTURE vel: poke=0x4B200178:{0x4C200000|0x4C200000|0x4F000100} poke=0x4F00051C:0x4B000000 poke=0x4B000144:0x4B600000
// PON_FIXTURE vel: poke=0x4B60002C:{5|5|5|0xB7|0xB2} poke=0x4F000784:{0|0|0x4C000000} poke=0x4F0006DB:{0|0x40}
// PON_FIXTURE vel: poke=0x4C000684:{0|0x4C010000} poke=0x4C0005D8:{0|0x40000000} poke=0x4C010684:0
// PON_FIXTURE vel: poke=0x002EEC5C:0x4A500000 poke=0x4A5002B0:{0x3D088889|0x3F800000}
// PON_FIXTURE vel: poke=0x4F000308:{0x41200000|0xC1200000|0} poke=0x4F00030C:{0|0x41A00000|0xC3480000} poke=0x4F000310:{0x40A00000|0}
// PON_FIXTURE vel: poke=0x4C000208:{0x41200000|0} poke=0x4C00020C:{0xC1200000|0x43480000} poke=0x4C000210:{0|0x40A00000}
// PON_FIXTURE vel: poke=0x4F0006D8:{0|0x8000|0x10000|0x40000000|0x8000} poke=0x4F000480:{0|1|2|5|8} poke=0x4F000330:{0|0x41200000|0xC1200000}
// PON_FIXTURE vel: poke=0x4F0006F8:{0|2}
// PON_TEST: conv=thiscall ret=void use=vel seeds=768 stub=0x0002E04A:f{1|2|0.5} stub=0x0006E40F:{0x40900000}
// PON_TEST: poke=0x40900000:{0x3F800000|0|0xBF3504F3} poke=0x40900004:{0|0x3F800000} poke=0x40900008:{0|0x3F3504F3|0xBF800000}
// PON_TEST: deref=0x0006AFF0:0:12
PON_FUNC(0x0007304B) void __thiscall SkAI_ApplyVelocity(SkAI* self) {
    if (g_skDebugSettings_002EF594->levelType == 4) {
        SkGamePointers* gp = g_skGamePointers_002EEC54;
        u32 rf = gp->rimFlags;
        if (rf & 0x10000) {
            SkActor* p1 = SK_FIELD(SkActor*, gp, 0x51C);
            SkActor* p2 = SK_FIELD(SkActor*, gp, 0x570);
            if (p1 == NULL || p2 == NULL)
                return;
            if (self == p1->ai || self == p2->ai)
                return;
        } else if (!(rf & 0x800) && !(SK_FIELD(u8, gp, 0) & 0x10)) {
            return;
        }
    }
    s32 type = self->actor->typeInfo->m_2C;
    if (type == 0xB7 || type == 0xB2)
        return;
    SkAI* mover = self;
    while (mover->chainParent != NULL && !(SK_FIELD(u8, mover, 0x5DB) & 0x40))
        mover = mover->chainParent;
    f32 c = (f32)((SkWsAI*)self)->ChainMax238_0002E04A();
    f32 ft = SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0);
    Vec3* mv = &SK_FIELD(Vec3, mover, 0x208);
    Vec3 d;
    d.x = mv->x * ft * c;
    d.y = mv->y * ft * c;
    d.z = mv->z * ft * c;
    SkAI_MoveBy(self, &d);
    Vec3* v = &SK_FIELD(Vec3, self, 0x208);
    if (SK_FIELD(u8, self, 0x5D9) & 0x80) {
        Vec3* w = SkAI_ProbeWall(self);
        f32 dot = mv->y * w->y + mv->z * w->z + w->x * mv->x;
        if (0.0f > dot) {
            f32 nx = w->x * dot;
            f32 ny = w->y * dot;
            f32 nz = dot * w->z;
            f32 x = mv->x - nx;
            mv->y = mv->y - ny;
            mv->z = mv->z - nz;
            mv->x = x;
        }
        v->x = v->x * 0.99f;
        v->y = v->y * 0.99f;
        v->z = v->z * 0.99f;
    }
    f32 limit = 200.0f;
    f32 minus1 = -1.0f, one = 1.0f;
    __asm__("" : "+x"(minus1), "+x"(one));     // real multiplies (NaN signs)
    if (g_skActionKinds_002858D0[SK_FIELD(u32, self, 0x380)].m_01[0] != 0 && SK_FIELD(f32, self, 0x230) != 0.0f) {
        u32 f = self->flags5D8;
        if ((f & 0x10000) || (self->chainParent != NULL && !(f & 0x40000000)) || (SK_FIELD(u8, self, 0x5F8) & 2)) {
            v->x = v->x * 0.8f;
            v->y = v->y * 0.8f;
            v->z = v->z * 0.8f;
            limit = 0.0f;
        } else {
            f32 g = (f32)(Sk_FrameStep(self) * (x87)SK_FIELD(f32, self, 0x230));
            f32 g0 = g * 0.0f;
            v->y = g * minus1 + v->y;
            v->z = g0 + v->z;
            v->x = g0 + v->x;
        }
    }
    if (!(SK_FIELD(f32, self, 0x230) > 0.0f))
        return;
    f32 s = (v->z + v->x) * 0.0f - v->y * one;
    if (s > limit) {
        f32 over = s - limit;
        f32 o0 = over * 0.0f;
        f32 x = v->x - o0;
        v->y = v->y - over * minus1;
        v->z = v->z - o0;
        v->x = x;
    }
}

extern "C" int isalnum(int c);

// PON_TEST: conv=thiscall args=str:hero:walk;run_2|str:a:b.c:d;e|str::x|str:solo|str:p:q;|str:z:,{0|0x40700000}
// PON_TEST: ret=ptr seeds=128 execute=0x001FA9F6,0x001FA140,0x001FA1D0,0x001F9AB0 stub=0x00046D5B:{0x40400000|0x40500000}
// PON_TEST: stub=0x0006EE26:{0|0x40200000} stub=0x0006EE4F:{0x40300000|0x40310000}
PON_FUNC(0x000733C0) void* __thiscall SkLib_Construct(void* self, const char* spec, void* file) {
    char* copy = (char*)operator new(strlen(spec) + 1, SKELETON_CPP, 0x478C);
    SK_FIELD(char*, self, 8) = copy;
    strcpy(copy, spec);
    SK_FIELD(u8*, self, 0) = NULL;
    SK_FIELD(u8*, self, 4) = NULL;
    SK_FIELD(char*, self, 0xC) = NULL;
    u8* set = NULL;
    const char* p = spec;
    for (;;) {
        const char* start = p;
        while (isalnum(*p) || *p == '_')
            p++;
        s32 n = (s32)(p - start);
        char name[64];
        memcpy(name, start, n);
        name[n] = 0;
        if (*p == ':') {
            if (set == NULL) {
                char* first = (char*)operator new(strlen(name) + 1, SKELETON_CPP, 0x47A4);
                SK_FIELD(char*, self, 0xC) = first;
                strcpy(first, name);
            }
            set = (u8*)SkLib_FindSkeleton(self, name);
            if (set == NULL)
                set = (u8*)SkLib_AddSkeleton(self, name, file);
            SK_FIELD(s32, set, 0x38)++;
        } else {
            SK_FIELD(s32, set, 0x38)++;
            SkLib_AddActionFile(self, set, name, NULL);
        }
        if (*p == 0)
            break;
        p++;
        if (*p == 0)
            break;
    }
    return self;
}

// PON_TEST: conv=thiscall ret=void seeds=128 execute=0x001FA9F6,0x001F9AB0 poke=0x4F000108:0x40600000
// PON_TEST: poke=0x40600000:{0x6F726568|0x6F726568|0x6F6C6F73} poke=0x40600004:{0x6C61773A|0x6C61773A|0}
// PON_TEST: poke=0x40600008:{0x75723B6B|0x003B6B} poke=0x4060000C:{0x0000006E|0x3A6E}
// PON_TEST: poke=0x4F00010C:{0|0x40800000} stub=0x0006EE26:{0x40200000|0x40210000}
// PON_TEST: poke=0x4F000100:{0x40900000|0} poke=0x4F000104:0x40910000 poke=0x40900028:0x40910000 poke=0x4090002C:0
// PON_TEST: poke=0x40910028:0 poke=0x4091002C:0x40900000 poke=0x40900038:1 poke=0x40910038:1 poke=0x40900030:0
// PON_TEST: poke=0x40910030:0 poke=0x40200038:5 poke=0x40210038:5 poke=0x002EFB0C:0x7C100000
// PON_TEST: execute=0x0006EF17 stub=0x0006A11B:{0}
PON_FUNC(0x000734B9) void __thiscall SkLib_Destruct(void* self) {
    u8* set = NULL;
    const char* start = SK_FIELD(const char*, self, 8);
    for (;;) {
        const char* p = start;
        while (isalnum(*p) || *p == '_')
            p++;
        s32 n = (s32)(p - start);
        char name[64];
        memcpy(name, start, n);
        name[n] = 0;
        if (*p == ':') {
            set = (u8*)SkLib_FindSkeleton(self, name);
            SkLib_ReleaseSet(self, set);
        } else {
            SkLib_ReleaseActionFile(self, set, name);
            SkLib_ReleaseSet(self, set);
        }
        if (*p == 0)
            break;
        p++;
        if (*p == 0)
            break;
        start = p;
    }
    while (SK_FIELD(u8*, self, 0) != NULL)
        SkLib_ReleaseSet(self, SK_FIELD(u8*, self, 0));
    if (SK_FIELD(char*, self, 0xC) != NULL)
        operator delete(SK_FIELD(char*, self, 0xC));
    operator delete(SK_FIELD(char*, self, 8));
}

// Distance of two points (thiscall, AITutorialScript.cpp), unrounded.
x87 __thiscall SkVec3_Distance_00011030(const Vec3* self, const Vec3* other);
PON_REF(0x00011030, &SkVec3_Distance_00011030);

// PON_TEST: conv=stdcall args=0x40100000,0x40200000,0x40300000,0x40400000 ret=void seeds=256
// PON_TEST: poke=0x40400000:{0|0x40A00000|0xC0A00000} poke=0x40400004:{0|0x41200000} poke=0x40400008:{0|0x3F800000}
// PON_TEST: stub=0x00011030:f{10|12|0.5|30} stub=0x0006918E:f{100|400|0|1000|2000} stub=0x00023F1D:f{0|1|2.5|3.14159}
// PON_TEST: deref=0x00056D17:ecx:12 deref=0x00068CC1:0:12 deref=0x0006918E:ecx:12
PON_FUNC(0x00073565) void __stdcall Sk_SolveTwoBoneIK(Mat4* hip, Mat4* knee, Mat4* foot, const Vec3* move) {
    Vec3* footPos = (Vec3*)&foot->m[12];
    Vec3 goal;
    goal.x = footPos->x + move->x;
    goal.y = footPos->y + move->y;
    goal.z = footPos->z + move->z;
    Vec3* hipPos = (Vec3*)&hip->m[12];
    Vec3* kneePos = (Vec3*)&knee->m[12];
    f32 upper = (f32)SkVec3_Distance_00011030(hipPos, kneePos);
    x87 lower = SkVec3_Distance_00011030(kneePos, footPos);
    f32 sumSq = (f32)(lower * lower + (x87)upper * (x87)upper);
    f32 twice = (f32)(lower * (x87)upper + lower * (x87)upper);
    f32 c = (f32)(((x87)sumSq - Vec3_DistanceSq_0006918E(&goal, hipPos)) / (x87)twice);
    if ((x87)c > (x87)1.0f)
        c = 1.0f;
    if (-1.0f > c)
        c = -1.0f;
    f32 wanted = (f32)(Acos_00023F1D(c) * (x87)57.2957763671875f);
    c = (f32)(((x87)sumSq - Vec3_DistanceSq_0006918E(footPos, hipPos)) / (x87)twice);
    if ((x87)c > (x87)1.0f)
        c = 1.0f;
    f32 current = (f32)(Acos_00023F1D(c) * (x87)57.2957763671875f);
    f32 ay = hipPos->y - footPos->y;
    f32 az = hipPos->z - footPos->z;
    f32 bz = kneePos->z - footPos->z;
    f32 by = kneePos->y - footPos->y;
    Vec3 axis;
    axis.x = ay * bz - az * by;
    f32 bx = kneePos->x - footPos->x;
    f32 ax = hipPos->x - footPos->x;
    axis.y = bx * az - ax * bz;
    axis.z = ax * by - bx * ay;
    Vec3_Normalize_00056D17(&axis);
    const f32* k = knee->m;
    Vec3 cp = *footPos;
    f32 dz = cp.z - kneePos->z;
    f32 dx = cp.x - kneePos->x;
    f32 dy = cp.y - kneePos->y;
    f32 lx = (k[0] * dx + dz * k[2]) + dy * k[1];
    f32 ly = (k[4] * dx + k[6] * dz) + k[5] * dy;
    f32 lz = (k[10] * dz + k[9] * dy) + dx * k[8];
    Mat4_RotateAboutAxis(knee, &axis, 0.0f - (wanted - current));
    Vec3 end;
    end.x = ((k[0] * lx + k[4] * ly) + lz * k[8]) + kneePos->x;
    end.y = ((k[5] * ly + k[9] * lz) + lx * k[1]) + kneePos->y;
    end.z = ((k[6] * ly + k[10] * lz) + lx * k[2]) + kneePos->z;
    Vec3 u, v;
    u.x = end.x - hipPos->x;
    v.x = goal.x - hipPos->x;
    v.y = goal.y - hipPos->y;
    v.z = goal.z - hipPos->z;
    u.y = end.y - hipPos->y;
    u.z = end.z - hipPos->z;
    Vec3_Normalize_00056D17(&u);
    Vec3_Normalize_00056D17(&v);
    f32 c2 = v.z * u.z + v.y * u.y + v.x * u.x;
    if (c2 > 1.0f)
        c2 = 1.0f;
    if (-1.0f > c2)
        c2 = -1.0f;
    f32 swing = (f32)(Acos_00023F1D(c2) * (x87)57.2957763671875f);
    f32 gz = goal.z - hipPos->z;
    f32 ey = end.y - hipPos->y;
    f32 ez = end.z - hipPos->z;
    f32 gy = goal.y - hipPos->y;
    f32 gx = goal.x - hipPos->x;
    f32 ex = end.x - hipPos->x;
    axis.x = ey * gz - gy * ez;
    axis.y = gx * ez - ex * gz;
    axis.z = ex * gy - ey * gx;
    Vec3_Normalize_00056D17(&axis);
    f32 dy2 = end.y - kneePos->y;
    f32 dx2 = end.x - kneePos->x;
    f32 dz2 = end.z - kneePos->z;
    f32 lx2 = (k[0] * dx2 + dz2 * k[2]) + dy2 * k[1];
    f32 ly2 = (k[4] * dx2 + k[6] * dz2) + k[5] * dy2;
    f32 lz2 = (k[10] * dz2 + k[9] * dy2) + dx2 * k[8];
    Mat4_MulRigidInverseAssign(knee, hip);
    Mat4_RotateAboutAxis(hip, &axis, swing);
    Mat4_MulAffineAssign(knee, hip);
    footPos->x = ((k[4] * ly2 + k[0] * lx2) + lz2 * k[8]) + kneePos->x;
    footPos->y = ((k[5] * ly2 + k[9] * lz2) + lx2 * k[1]) + kneePos->y;
    footPos->z = ((k[6] * ly2 + k[10] * lz2) + lx2 * k[2]) + kneePos->z;
}

// The actor's lip-sync clock (actor +0x4E0, SX3Ticker.cpp's CSX3Ticker).
struct SkTicker {
    u32 GetTrackedTime_00049647();
};
PON_REF(0x00049647, &SkTicker::GetTrackedTime_00049647);
// .data 0x002D0780-0x002D0793: lip-sync tuning (a forced curve, -1: none; the
// time offset; a forced time, < 0: none; frames per second; fade length in ms).
PON_DATA(0x002D0780) s32 g_skLipForcedCurve = -1;
PON_DATA(0x002D0784) f32 g_skLipTimeOffset = -3.0f;
PON_DATA(0x002D0788) f32 g_skLipForcedTime = -1.0f;
PON_DATA(0x002D078C) f32 g_skLipRate = 3.90625f;
PON_DATA(0x002D0790) u32 g_skLipFadeMs = 250;
// .bss 0x002FBDD4-0x002FBDDF: a second forced curve and the forced weights.
PON_DATA(0x002FBDD4) f32 g_skLipForcedWeight2;
PON_DATA(0x002FBDD8) s32 g_skLipForcedCurve2;
PON_DATA(0x002FBDDC) f32 g_skLipForcedWeight;

// Fixture "lips": actor 0x4B000000 with lip data 0x4B200000 (ticker
// 0x4B300000), face action 0x40800000 (frames 0x40900000, tracks 0x40A00000).
// PON_FIXTURE lips: poke=0x4F00051C:0x4B000000 poke=0x4B0004DC:{0x4B200000|0x4B200000|0x4B200000|0}
// PON_FIXTURE lips: poke=0x4B0004E0:{0x4B300000|0x4B300000|0} poke=0x4B200018:{0x40000000|0x3F000000|0x40A00000}
// PON_FIXTURE lips: poke=0x002D0790:{250|250|250|0xFFFFFFF0} poke=0x4B200008:{2|3|1} poke=0x002D0780:{-1|-1|0|1} poke=0x002D0788:{0xBF800000|0xBF800000|0x40000000}
// PON_FIXTURE lips: poke=0x002FBDD8:{1|2} poke=0x002FBDD4:{0x3F000000|0} poke=0x002FBDDC:{0x3F800000|0x40000000}
// PON_FIXTURE lips: poke=0x4B000144:0x4B600000 poke=0x4B600058:7 poke=0x40800034:{0x40900000|0x40900000|0}
// PON_FIXTURE lips: poke=0x4090002C:{0x00040000|0x00030000|0x00050000} poke=0x40900030:{0x200|0x200|0}
// PON_FIXTURE lips: poke=0x4090001C:0x40A00000 poke=0x40A00008:{0x00030000|0x00020000|0} poke=0x40900038:{0x60|0x48}
// PON_FIXTURE lips: poke=0x40900034:0x40B00000 poke=0x40A00010:{0x00000000|0x00010001|0x00000002}
// PON_FIXTURE lips: poke=0x40A00018:{0x00000001|0x00010003} poke=0x40A00020:{0x00010002|0x00000005}
// PON_FIXTURE lips: poke=0x4F0007EC:0x4BA00000 poke=0x4BA00004:{3|2|10} poke=0x4F0007F0:{1|1|0}
// PON_FIXTURE lips: poke=0x4F0007F4:{0|5} poke=0x4F0007F8:{4|8} poke=0x4F0007FC:{8|12} poke=0x4F000950:0x4BB00000
// PON_FIXTURE lips: poke=0x4BB00000:{0x00020003|0x00050004} poke=0x4BB00004:{0x00040006|0x00100008} poke=0x4BB00008:0x00400040
// PON_FIXTURE lips: poke=0x40C00000:{0|0x3F800000} poke=0x40C00004:{0|0x3F000000} poke=0x40C00010:{0|0x3F800000}
// PON_FIXTURE lips: poke=0x40D00000:{0|0x3F800000} poke=0x40D00004:{0|0x3F000000} poke=0x40D00010:{0|0x3F800000}
// PON_TEST: conv=thiscall args=0x40E00000,0x40F00000,0x40C00000,0x40D00000 ret=void use=lips seeds=512
// PON_TEST: stub=0x00049647:{0|100|300|1000|0x80000010|1950} stub=0x00066BD0:{0x41000000|0x41000000|0}
// PON_TEST: poke=0x41000000:{0x3F800000|0x3F000000|0|0xBF800000} poke=0x41000004:{0x3F000000|0x40000000}
// PON_TEST: poke=0x41000008:{0x3E800000|0} stub=0x0006B2BF:{0x40800000|0x40800000|0}
// PON_TEST: deref=0x00057DBB:0:16 deref=0x00057DBB:1:16 deref=0x00067FBE:1:16
PON_FUNC(0x00073ACF) void __thiscall SkAI_ApplyLipSync(SkAI* self, Quat* rots, Vec3* trans, f32* rotWeights,
                                                       f32* transWeights) {
    f32 fade = 1.0f;
    u8* def = NULL;
    s32 count = 0;
    SkActor* actor = self->actor;
    LTFFile* lip = SK_FIELD(LTFFile*, actor, 0x4DC);
    if (lip == NULL)
        return;
    SkTicker* ticker = SK_FIELD(SkTicker*, actor, 0x4E0);
    u32 t = ticker != NULL ? ticker->GetTrackedTime_00049647() : 0;
    u32 fadeLen = g_skLipFadeMs;
    s32 end = (s32)(SK_FIELD(f32, SK_FIELD(u8*, self->actor, 0x4DC), 0x18) * g_skLipRate);
    if (t < fadeLen)
        fade = (f32)((x87)t / (x87)(s32)g_skLipFadeMs);
    u32 left = (u32)end - t;
    if (left < fadeLen)
        fade = (f32)((x87)left / (x87)(s32)g_skLipFadeMs);
    if (0.0f >= fade)
        return;
    f32 when = (f32)((x87)t * (x87)0.001f - (x87)g_skLipTimeOffset * (x87)0.033333335f);
    if (g_skLipForcedTime >= 0.0f)
        when = g_skLipForcedTime * 0.033333335f;
    f32* weights = SK_FIELD(LTFFile*, self->actor, 0x4DC)->Evaluate(when);
    u8* action = (u8*)SkAI_FindAction(self, SK_FIELD(s32, self->actor->typeInfo, 0x58));
    if (action != NULL) {
        def = SK_FIELD(u8*, action, 0x34);
        count = SK_FIELD(s16, def, 0x2E) - 1;
        if (count > SK_FIELD(s32, SK_FIELD(u8*, self->actor, 0x4DC), 8))
            count = SK_FIELD(s32, SK_FIELD(u8*, self->actor, 0x4DC), 8);
    }
    if (weights == NULL || def == NULL || !(SK_FIELD(u8, def, 0x31) & 2))
        return;
    u8* tracks = SK_FIELD(u8*, def, 0x1C);
    for (s32 i = 0; i < count; i++) {
        f32 w = weights[i] * fade;
        if (g_skLipForcedCurve >= 0) {
            if (i == g_skLipForcedCurve)
                w = g_skLipForcedWeight;
            else if (i == g_skLipForcedCurve2)
                w = g_skLipForcedWeight2;
            else
                w = 0.0f;
        }
        if (0.0f >= w)
            continue;
        if (w > 1.0f)
            w = 1.0f;
        s32 limit = SK_FIELD(s32, self->m_6EC, 4);
        s32 frameSize = SK_FIELD(s32, def, 0x38) / SK_FIELD(s16, def, 0x2E);
        s32 seg = -1;
        s32 base = 0;
        u8* keys = SK_FIELD(u8*, def, 0x34) + frameSize * (i + 1);
        if (SK_FIELD(s16, tracks, 0xA) <= 0)
            continue;
        u8* tr = tracks + 0x10;
        s32 k = 0;
        do {
            s32 bone = SK_FIELD(s16, tr, 0);
            while (bone >= limit) {
                if (SK_FIELD(s32, self, 0x6F0) == 0)
                    return;
                seg++;
                base = SK_FIELD(s32, self, 0x6F4 + seg * 4);
                s16* range = (s16*)(SK_FIELD(u8*, self, 0x850) + seg * 4);
                limit = range[1] + range[0];
            }
            s32 slot = bone + base;
            if (tr[2] == 0) {
                f32* rw = &rotWeights[slot];
                if (*rw == 0.0f)
                    rots[slot] = *(Quat*)(self->m_6EC + bone * 0x7C + 0x78);
                *rw = w * 100.0f + *rw;
                Quat q = *(Quat*)keys;
                Quat id;
                id.x = 0.0f;
                id.y = 0.0f;
                id.z = 0.0f;
                id.w = 1.0f;
                Quat_Slerp_00057DBB(&q, &id, &q, w);
                Quat r;
                rots[slot] = *Quat_Mul(&q, &r, &rots[slot]);
                keys += 0x10;
            } else {
                f32* tw = &transWeights[slot];
                if (*tw == 0.0f) {
                    trans[slot].x = 0.0f;
                    trans[slot].y = 0.0f;
                    trans[slot].z = 0.0f;
                }
                Vec3* v = &trans[slot];
                const f32* kv = (const f32*)keys;
                v->x = v->x + kv[0] * w;
                v->y = v->y + kv[1] * w;
                v->z = v->z + kv[2] * w;
                *tw = w * 100.0f + *tw;
                keys += 0xC;
            }
            k++;
            tr += 8;
        } while (k < SK_FIELD(s16, tracks, 0xA));
    }
}

// ==== pose ===========================================================================================
// .bss 0x002FBDB4 / 0x002FBDB8: the rotation and translation track samplers in
// use (Sk_SampleQuatTrack4(Smooth), Sk_PathSpline...; set by 0x000760AD).
PON_DATA(0x002FBDB4) void (*g_skSampleRotation)(const u8* track, Quat* out, f32 t);
PON_DATA(0x002FBDB8) void (*g_skSampleTranslation)(const SkPath* path, Vec3* out, f32 t);
// .bss 0x002FBDC8: how far the ragdoll moved the root this frame.
PON_DATA(0x002FBDC8) Vec3 g_skRagdollShift;
// .data 0x002D0794 / 0x002D0798: the bone the head look is relative to (7) and
// "always look fully" (1).
PON_DATA(0x002D0794) s32 g_skLookReferenceBone = 7;
PON_DATA(0x002D0798) u8 g_skLookAlways = 1;

// Squared vector length (thiscall, another file), unrounded.
x87 __thiscall SkVec3_LengthSq_00056CF8(const Vec3* v);
PON_REF(0x00056CF8, &SkVec3_LengthSq_00056CF8);

static inline s32 Sk_FloatBits(f32 f) {
    union {
        f32 f;
        s32 i;
    } u;
    u.f = f;
    return u.i;
}

// 3u^2 - 2u^3 (smoothstep), in the original's operation order.
static inline f32 Sk_Smooth(f32 u) {
    f32 u2 = u * u;
    return u2 * 3.0f - u2 * u * 2.0f;
}

// One limb's grab: blends the bone towards the held object's matrix (+0x110 /
// +0x150 keeps the offset when the grab starts) and solves the limb's IK.
// Returns nothing; written out in SkAI_BuildPose for the two limbs.

// Fixture "pose": two animation instances (0x41000000/0x41100000) over shared
// tracks 0x42200000, skeleton definitions 0x43000000 (a chain), the callback
// (+0x5F0) pointed at the Acos stub so its "point" can be 0.
// PON_FIXTURE pose: poke=0x4F0006F0:0x00023F1D poke=0x002FBDB4:0x0007056D poke=0x002FBDB8:0x0006A96A poke=0x002EF594:0x4A400000
// PON_FIXTURE pose: poke=0x4A400178:{0|0|1} poke=0x4A40017C:{0|0|1} poke=0x002EEC54:0x4A000000 poke=0x4A0001BC:0x4A100000
// PON_FIXTURE pose: poke=0x002D0798:{1|0}
// PON_FIXTURE pose: poke=0x4F0007EC:0x43000000 poke=0x43000004:{0x14|0x14|0x18}
// PON_FIXTURE pose: poke=0x4F0007F4:0 poke=0x4F0007F8:0 poke=0x4F0007FC:4 poke=0x4F000950:0x43800000
// PON_FIXTURE pose: poke=0x43800000:0x00100014 poke=0x43800004:{0x00100018|0x00100024} poke=0x43800008:0x0010001C poke=0x4380000C:0x00100030
// PON_FIXTURE pose: poke=0x4F0007D4:{0x41000000|0x41000000|0x41000000|0} poke=0x41000208:{0|0x41100000|0x41100000} poke=0x41100208:0
// PON_FIXTURE pose: poke=0x41000038:{0x42000000|0x42000000|0x42000000|0} poke=0x41100038:{0x42100000|0x42100000|0}
// PON_FIXTURE pose: poke=0x42000030:{0|0|0x100|0x200|0} poke=0x42100030:{0x100|0|0x100}
// PON_FIXTURE pose: poke=0x4200001C:{0x42200000|0x42200000|0} poke=0x4210001C:0x42300000
// PON_FIXTURE pose: poke=0x42300008:0x00020000 poke=0x4230000C:0x42C80000 poke=0x42300010:0x15 poke=0x42300014:0x42480000 poke=0x42300018:0x00010002
// PON_FIXTURE pose: poke=0x4200002C:{0x00080000|0x00100000} poke=0x4210002C:0x00080000 poke=0x42000028:{0x0000FFFF|0x00000002}
// PON_FIXTURE pose: poke=0x42100028:{0x0000FFFF|0x00000001} poke=0x4200000C:{0|0x40A00000} poke=0x42000018:{0|0x3F800000}
// PON_FIXTURE pose: poke=0x4210000C:0x40000000 poke=0x42100018:{0x3F800000|0}
// PON_FIXTURE pose: poke=0x42200008:{0x00040000|0x00020000|0x00040000|0}
// PON_FIXTURE pose: poke=0x4220000C:{0x42C80000|0x42480000} poke=0x42200010:{0|1|0x15} poke=0x42200014:{0x42480000|0x42C80000}
// PON_FIXTURE pose: poke=0x42200018:{0x00010002|0x00010000} poke=0x4220001C:{0x42C80000|0x41F00000} poke=0x42200020:{0x00000015|0x00000003}
// PON_FIXTURE pose: poke=0x42200024:{0x41F00000|0x42C80000} poke=0x42200028:{0x00010000|0x00010016}
// PON_FIXTURE pose: poke=0x41000004:{0|0x3F000000|0x3F800000} poke=0x4100000C:{0|0x3F000000|0x3F800000|0x3F800000} poke=0x41000014:{0|0x3F000000|0x3F800000} poke=0x4100001C:{0|0x3F000000|0x40000000}
// PON_FIXTURE pose: poke=0x41000034:0x42800000 poke=0x41000048:{0x3F800000|0x3F000000|0x3F800000} poke=0x41000050:{0|0xBF800000|0} poke=0x41000054:{0|0x40400000|0x40F00000|0xC0000000|0x41700000}
// PON_FIXTURE pose: poke=0x41000070:{0x44000000|0} poke=0x41000074:{0x44100000|0} poke=0x41000078:{0x44200000|0} poke=0x4100007C:{0x44300000|0} poke=0x41000214:{0|0x41F00000} poke=0x41000218:{0|0x41200000} poke=0x4100021C:{0|0x40A00000}
// PON_FIXTURE pose: poke=0x41100004:{0|0x3F000000|0x3F800000} poke=0x4110000C:{0|0x3F000000|0x3F800000|0x3F800000} poke=0x41100014:{0|0x3F000000|0x3F800000} poke=0x4110001C:{0|0x3F000000|0x40000000}
// PON_FIXTURE pose: poke=0x41100034:0x42800000 poke=0x41100048:{0x3F800000|0x3F000000|0x3F800000} poke=0x41100050:{0|0xBF800000|0} poke=0x41100054:{0|0x40400000|0x40F00000|0xC0000000|0x41700000}
// PON_FIXTURE pose: poke=0x41100070:{0x44000000|0} poke=0x41100074:{0x44100000|0} poke=0x41100078:{0x44200000|0} poke=0x4110007C:{0x44300000|0} poke=0x41100214:{0|0x41F00000} poke=0x41100218:{0|0x41200000} poke=0x4110021C:{0|0x40A00000}
// PON_FIXTURE pose: poke=0x42800014:{0|0|0xBF800000} poke=0x4280000C:{0|0x41200000}
// PON_FIXTURE pose: poke=0x44000008:{0xFFFF|0x0005|0x0005}
// PON_FIXTURE pose: poke=0x44100008:{0xFFFF|0x0005|0x0005}
// PON_FIXTURE pose: poke=0x44200008:{0xFFFF|0x0005|0x0005}
// PON_FIXTURE pose: poke=0x44300008:{0xFFFF|0x0005|0x0005}
// PON_FIXTURE pose: poke=0x4F0006B8:0x4B400000 poke=0x4B40001C:0x4B500000 poke=0x4F000520:0x4BB00000 poke=0x4BB000AC:{3|0x40|5}
// PON_FIXTURE pose: poke=0x4BB000B0:{4|0x41|6} poke=0x4F00051C:0x4B000000
// PON_FIXTURE pose: poke=0x4F0007C8:{0|0|0x3F000000} poke=0x4F0007CC:{0|0x3E000000|0} poke=0x4F0007D0:{0|0|0xBF000000}
// PON_FIXTURE pose: poke=0x4F00075C:{0|0x41200000} poke=0x4F0006F4:{0x3F800000|0x40000000} poke=0x4F0002D4:{0|0x41200000}
// PON_FIXTURE pose: poke=0x4F0002D8:{0|0x40A00000} poke=0x4F0002DC:{0x41200000|0} poke=0x4F0002C0:{0|0x3F800000} poke=0x4F0002C4:{0|0x3F800000}
// PON_FIXTURE pose: poke=0x4F000498:{0|0x3DCCCCCD|0} poke=0x4F00048C:{0|0x3F800000} poke=0x4F000490:0 poke=0x4F000494:0
// PON_FIXTURE pose: poke=0x4F0004C8:{0|0xBDCCCCCD} poke=0x4F0004BC:{0|0x3F800000} poke=0x4F0004C0:0 poke=0x4F0004C4:0
// PON_FIXTURE pose: poke=0x4F00029C:{0|0x45000000|0x45000000} poke=0x4F0002A0:{0x3F000000|0x40000000} poke=0x4F000294:{2|3}
// PON_FIXTURE pose: poke=0x4F000298:0x45100000 poke=0x4F000290:{1|4} poke=0x4F0002B4:{0|0x45200000|0x45200000} poke=0x4F0002B8:{0x3F000000|0x40000000}
// PON_FIXTURE pose: poke=0x4F0002AC:{2|5} poke=0x4F0002B0:0x45300000 poke=0x4F0002A8:{1|6} poke=0x4F0006F9:{0|1|2|3}
// PON_FIXTURE pose: poke=0x4F000344:{0|0x3F800000|0x3F800000} poke=0x4F000350:{0xFFFFFFFF|0}
// PON_FIXTURE pose: poke=0x43000088:0xFFFF poke=0x43000048:0x00000000 poke=0x4300004C:0x00000000 poke=0x43000050:0x00000000 poke=0x43000054:0x3F800000 poke=0x43000058:0x00000000
// PON_FIXTURE pose: poke=0x4300005C:0x00000000 poke=0x43000060:0x00000000 poke=0x43000064:0x3F800000 poke=0x43000068:0x00000000 poke=0x4300006C:0x00000000 poke=0x43000070:0x00000000
// PON_FIXTURE pose: poke=0x43000074:0x3F800000 poke=0x43000078:0x00000000 poke=0x4300007C:0x00000000 poke=0x43000080:0x00000000 poke=0x43000084:0x3F800000 poke=0x43000104:0x0000
// PON_FIXTURE pose: poke=0x430000C4:0x00000000 poke=0x430000C8:0x41200000 poke=0x430000CC:0x40A00000 poke=0x430000D0:0x3F800000 poke=0x430000D4:0x00000000 poke=0x430000D8:0x00000000
// PON_FIXTURE pose: poke=0x430000DC:0x00000000 poke=0x430000E0:0x3F800000 poke=0x430000E4:0x00000000 poke=0x430000E8:0x00000000 poke=0x430000EC:0x00000000 poke=0x430000F0:0x3F800000
// PON_FIXTURE pose: poke=0x430000F4:0x00000000 poke=0x430000F8:0x3F3504F3 poke=0x430000FC:0x00000000 poke=0x43000100:0x3F3504F3 poke=0x43000180:0x0000 poke=0x43000140:0x00000000
// PON_FIXTURE pose: poke=0x43000144:0x41A00000 poke=0x43000148:0x40A00000 poke=0x4300014C:0x3F800000 poke=0x43000150:0x00000000 poke=0x43000154:0x00000000 poke=0x43000158:0x00000000
// PON_FIXTURE pose: poke=0x4300015C:0x3F800000 poke=0x43000160:0x00000000 poke=0x43000164:0x00000000 poke=0x43000168:0x00000000 poke=0x4300016C:0x3F800000 poke=0x43000170:0x00000000
// PON_FIXTURE pose: poke=0x43000174:0x00000000 poke=0x43000178:0x00000000 poke=0x4300017C:0x3F800000 poke=0x430001FC:0x0000 poke=0x430001BC:0x00000000 poke=0x430001C0:0x00000000
// PON_FIXTURE pose: poke=0x430001C4:0x40A00000 poke=0x430001C8:0x3F800000 poke=0x430001CC:0x00000000 poke=0x430001D0:0x00000000 poke=0x430001D4:0x00000000 poke=0x430001D8:0x3F800000
// PON_FIXTURE pose: poke=0x430001DC:0x00000000 poke=0x430001E0:0x00000000 poke=0x430001E4:0x00000000 poke=0x430001E8:0x3F800000 poke=0x430001EC:0x00000000 poke=0x430001F0:0x3F3504F3
// PON_FIXTURE pose: poke=0x430001F4:0x00000000 poke=0x430001F8:0x3F3504F3 poke=0x43000278:0x0000 poke=0x43000238:0x00000000 poke=0x4300023C:0x41200000 poke=0x43000240:0x40A00000
// PON_FIXTURE pose: poke=0x43000244:0x3F800000 poke=0x43000248:0x00000000 poke=0x4300024C:0x00000000 poke=0x43000250:0x00000000 poke=0x43000254:0x3F800000 poke=0x43000258:0x00000000
// PON_FIXTURE pose: poke=0x4300025C:0x00000000 poke=0x43000260:0x00000000 poke=0x43000264:0x3F800000 poke=0x43000268:0x00000000 poke=0x4300026C:0x00000000 poke=0x43000270:0x00000000
// PON_FIXTURE pose: poke=0x43000274:0x3F800000 poke=0x430002F4:0x0000 poke=0x430002B4:0x00000000 poke=0x430002B8:0x41A00000 poke=0x430002BC:0x40A00000 poke=0x430002C0:0x3F800000
// PON_FIXTURE pose: poke=0x430002C4:0x00000000 poke=0x430002C8:0x00000000 poke=0x430002CC:0x00000000 poke=0x430002D0:0x3F800000 poke=0x430002D4:0x00000000 poke=0x430002D8:0x00000000
// PON_FIXTURE pose: poke=0x430002DC:0x00000000 poke=0x430002E0:0x3F800000 poke=0x430002E4:0x00000000 poke=0x430002E8:0x3F3504F3 poke=0x430002EC:0x00000000 poke=0x430002F0:0x3F3504F3
// PON_FIXTURE pose: poke=0x43000370:0x0000 poke=0x43000330:0x00000000 poke=0x43000334:0x00000000 poke=0x43000338:0x40A00000 poke=0x4300033C:0x3F800000 poke=0x43000340:0x00000000
// PON_FIXTURE pose: poke=0x43000344:0x00000000 poke=0x43000348:0x00000000 poke=0x4300034C:0x3F800000 poke=0x43000350:0x00000000 poke=0x43000354:0x00000000 poke=0x43000358:0x00000000
// PON_FIXTURE pose: poke=0x4300035C:0x3F800000 poke=0x43000360:0x00000000 poke=0x43000364:0x00000000 poke=0x43000368:0x00000000 poke=0x4300036C:0x3F800000 poke=0x430003EC:0x0000
// PON_FIXTURE pose: poke=0x430003AC:0x00000000 poke=0x430003B0:0x41200000 poke=0x430003B4:0x40A00000 poke=0x430003B8:0x3F800000 poke=0x430003BC:0x00000000 poke=0x430003C0:0x00000000
// PON_FIXTURE pose: poke=0x430003C4:0x00000000 poke=0x430003C8:0x3F800000 poke=0x430003CC:0x00000000 poke=0x430003D0:0x00000000 poke=0x430003D4:0x00000000 poke=0x430003D8:0x3F800000
// PON_FIXTURE pose: poke=0x430003DC:0x00000000 poke=0x430003E0:0x3F3504F3 poke=0x430003E4:0x00000000 poke=0x430003E8:0x3F3504F3 poke=0x43000468:0x0000 poke=0x43000428:0x00000000
// PON_FIXTURE pose: poke=0x4300042C:0x41A00000 poke=0x43000430:0x40A00000 poke=0x43000434:0x3F800000 poke=0x43000438:0x00000000 poke=0x4300043C:0x00000000 poke=0x43000440:0x00000000
// PON_FIXTURE pose: poke=0x43000444:0x3F800000 poke=0x43000448:0x00000000 poke=0x4300044C:0x00000000 poke=0x43000450:0x00000000 poke=0x43000454:0x3F800000 poke=0x43000458:0x00000000
// PON_FIXTURE pose: poke=0x4300045C:0x00000000 poke=0x43000460:0x00000000 poke=0x43000464:0x3F800000 poke=0x430004E4:0x0000 poke=0x430004A4:0x00000000 poke=0x430004A8:0x00000000
// PON_FIXTURE pose: poke=0x430004AC:0x40A00000 poke=0x430004B0:0x3F800000 poke=0x430004B4:0x00000000 poke=0x430004B8:0x00000000 poke=0x430004BC:0x00000000 poke=0x430004C0:0x3F800000
// PON_FIXTURE pose: poke=0x430004C4:0x00000000 poke=0x430004C8:0x00000000 poke=0x430004CC:0x00000000 poke=0x430004D0:0x3F800000 poke=0x430004D4:0x00000000 poke=0x430004D8:0x3F3504F3
// PON_FIXTURE pose: poke=0x430004DC:0x00000000 poke=0x430004E0:0x3F3504F3 poke=0x43000560:0x0000 poke=0x43000520:0x00000000 poke=0x43000524:0x41200000 poke=0x43000528:0x40A00000
// PON_FIXTURE pose: poke=0x4300052C:0x3F800000 poke=0x43000530:0x00000000 poke=0x43000534:0x00000000 poke=0x43000538:0x00000000 poke=0x4300053C:0x3F800000 poke=0x43000540:0x00000000
// PON_FIXTURE pose: poke=0x43000544:0x00000000 poke=0x43000548:0x00000000 poke=0x4300054C:0x3F800000 poke=0x43000550:0x00000000 poke=0x43000554:0x00000000 poke=0x43000558:0x00000000
// PON_FIXTURE pose: poke=0x4300055C:0x3F800000 poke=0x430005DC:0x0000 poke=0x4300059C:0x00000000 poke=0x430005A0:0x41A00000 poke=0x430005A4:0x40A00000 poke=0x430005A8:0x3F800000
// PON_FIXTURE pose: poke=0x430005AC:0x00000000 poke=0x430005B0:0x00000000 poke=0x430005B4:0x00000000 poke=0x430005B8:0x3F800000 poke=0x430005BC:0x00000000 poke=0x430005C0:0x00000000
// PON_FIXTURE pose: poke=0x430005C4:0x00000000 poke=0x430005C8:0x3F800000 poke=0x430005CC:0x00000000 poke=0x430005D0:0x3F3504F3 poke=0x430005D4:0x00000000 poke=0x430005D8:0x3F3504F3
// PON_FIXTURE pose: poke=0x43000658:0x0000 poke=0x43000618:0x00000000 poke=0x4300061C:0x00000000 poke=0x43000620:0x40A00000 poke=0x43000624:0x3F800000 poke=0x43000628:0x00000000
// PON_FIXTURE pose: poke=0x4300062C:0x00000000 poke=0x43000630:0x00000000 poke=0x43000634:0x3F800000 poke=0x43000638:0x00000000 poke=0x4300063C:0x00000000 poke=0x43000640:0x00000000
// PON_FIXTURE pose: poke=0x43000644:0x3F800000 poke=0x43000648:0x00000000 poke=0x4300064C:0x00000000 poke=0x43000650:0x00000000 poke=0x43000654:0x3F800000 poke=0x430006D4:0x0000
// PON_FIXTURE pose: poke=0x43000694:0x00000000 poke=0x43000698:0x41200000 poke=0x4300069C:0x40A00000 poke=0x430006A0:0x3F800000 poke=0x430006A4:0x00000000 poke=0x430006A8:0x00000000
// PON_FIXTURE pose: poke=0x430006AC:0x00000000 poke=0x430006B0:0x3F800000 poke=0x430006B4:0x00000000 poke=0x430006B8:0x00000000 poke=0x430006BC:0x00000000 poke=0x430006C0:0x3F800000
// PON_FIXTURE pose: poke=0x430006C4:0x00000000 poke=0x430006C8:0x3F3504F3 poke=0x430006CC:0x00000000 poke=0x430006D0:0x3F3504F3 poke=0x43000750:0x0000 poke=0x43000710:0x00000000
// PON_FIXTURE pose: poke=0x43000714:0x41A00000 poke=0x43000718:0x40A00000 poke=0x4300071C:{0x3F800000|0xBF800000} poke=0x43000720:0 poke=0x43000724:0 poke=0x43000728:0
// PON_FIXTURE pose: poke=0x4300072C:{0x3F800000|0xBF800000} poke=0x43000730:0 poke=0x43000734:0 poke=0x43000738:0 poke=0x4300073C:0x3F800000 poke=0x43000740:0x00000000
// PON_FIXTURE pose: poke=0x43000744:0x00000000 poke=0x43000748:0x00000000 poke=0x4300074C:0x3F800000 poke=0x430007CC:0x0000 poke=0x4300078C:0x00000000 poke=0x43000790:0x00000000
// PON_FIXTURE pose: poke=0x43000794:0x40A00000 poke=0x43000798:{0x3F800000|0x3F800000} poke=0x4300079C:0 poke=0x430007A0:0 poke=0x430007A4:0 poke=0x430007A8:{0x3F800000|0xBF800000}
// PON_FIXTURE pose: poke=0x430007AC:0 poke=0x430007B0:0 poke=0x430007B4:0 poke=0x430007B8:{0x3F800000|0xBF800000} poke=0x430007BC:0x00000000 poke=0x430007C0:0x3F3504F3
// PON_FIXTURE pose: poke=0x430007C4:0x00000000 poke=0x430007C8:0x3F3504F3 poke=0x43000848:0x0000 poke=0x43000808:0x00000000 poke=0x4300080C:0x41200000 poke=0x43000810:0x40A00000
// PON_FIXTURE pose: poke=0x43000814:0x3F800000 poke=0x43000818:0x00000000 poke=0x4300081C:0x00000000 poke=0x43000820:0x00000000 poke=0x43000824:0x3F800000 poke=0x43000828:0x00000000
// PON_FIXTURE pose: poke=0x4300082C:0x00000000 poke=0x43000830:0x00000000 poke=0x43000834:0x3F800000 poke=0x43000838:0x00000000 poke=0x4300083C:0x00000000 poke=0x43000840:0x00000000
// PON_FIXTURE pose: poke=0x43000844:0x3F800000 poke=0x430008C4:0x0000 poke=0x43000884:0x00000000 poke=0x43000888:0x41A00000 poke=0x4300088C:0x40A00000 poke=0x43000890:0x3F800000
// PON_FIXTURE pose: poke=0x43000894:0x00000000 poke=0x43000898:0x00000000 poke=0x4300089C:0x00000000 poke=0x430008A0:0x3F800000 poke=0x430008A4:0x00000000 poke=0x430008A8:0x00000000
// PON_FIXTURE pose: poke=0x430008AC:0x00000000 poke=0x430008B0:0x3F800000 poke=0x430008B4:0x00000000 poke=0x430008B8:0x3F3504F3 poke=0x430008BC:0x00000000 poke=0x430008C0:0x3F3504F3
// PON_FIXTURE pose: poke=0x43000940:0x0000 poke=0x43000900:0x00000000 poke=0x43000904:0x00000000 poke=0x43000908:0x40A00000 poke=0x4300090C:0x3F800000 poke=0x43000910:0x00000000
// PON_FIXTURE pose: poke=0x43000914:0x00000000 poke=0x43000918:0x00000000 poke=0x4300091C:0x3F800000 poke=0x43000920:0x00000000 poke=0x43000924:0x00000000 poke=0x43000928:0x00000000
// PON_FIXTURE pose: poke=0x4300092C:0x3F800000 poke=0x43000930:0x00000000 poke=0x43000934:0x00000000 poke=0x43000938:0x00000000 poke=0x4300093C:0x3F800000 poke=0x430009BC:0x0000
// PON_FIXTURE pose: poke=0x4300097C:0x00000000 poke=0x43000980:0x41200000 poke=0x43000984:0x40A00000 poke=0x43000988:0x3F800000 poke=0x4300098C:0x00000000 poke=0x43000990:0x00000000
// PON_FIXTURE pose: poke=0x43000994:0x00000000 poke=0x43000998:0x3F800000 poke=0x4300099C:0x00000000 poke=0x430009A0:0x00000000 poke=0x430009A4:0x00000000 poke=0x430009A8:0x3F800000
// PON_FIXTURE pose: poke=0x430009AC:0x00000000 poke=0x430009B0:0x3F3504F3 poke=0x430009B4:0x00000000 poke=0x430009B8:0x3F3504F3 poke=0x43000A38:0x0000 poke=0x430009F8:0x00000000
// PON_FIXTURE pose: poke=0x430009FC:0x41A00000 poke=0x43000A00:0x40A00000 poke=0x43000A04:0x3F800000 poke=0x43000A08:0x00000000 poke=0x43000A0C:0x00000000 poke=0x43000A10:0x00000000
// PON_FIXTURE pose: poke=0x43000A14:0x3F800000 poke=0x43000A18:0x00000000 poke=0x43000A1C:0x00000000 poke=0x43000A20:0x00000000 poke=0x43000A24:0x3F800000 poke=0x43000A28:0x00000000
// PON_FIXTURE pose: poke=0x43000A2C:0x00000000 poke=0x43000A30:0x00000000 poke=0x43000A34:0x3F800000 poke=0x43000AB4:0x0001 poke=0x43000A74:0x00000000 poke=0x43000A78:0x00000000
// PON_FIXTURE pose: poke=0x43000A7C:0x40A00000 poke=0x43000A80:0x3F800000 poke=0x43000A84:0x00000000 poke=0x43000A88:0x00000000 poke=0x43000A8C:0x00000000 poke=0x43000A90:0x3F800000
// PON_FIXTURE pose: poke=0x43000A94:0x00000000 poke=0x43000A98:0x00000000 poke=0x43000A9C:0x00000000 poke=0x43000AA0:0x3F800000 poke=0x43000AA4:0x00000000 poke=0x43000AA8:0x3F3504F3
// PON_FIXTURE pose: poke=0x43000AAC:0x00000000 poke=0x43000AB0:0x3F3504F3 poke=0x43000B30:0x0001 poke=0x43000AF0:0x00000000 poke=0x43000AF4:0x41200000 poke=0x43000AF8:0x40A00000
// PON_FIXTURE pose: poke=0x43000AFC:0x3F800000 poke=0x43000B00:0x00000000 poke=0x43000B04:0x00000000 poke=0x43000B08:0x00000000 poke=0x43000B0C:0x3F800000 poke=0x43000B10:0x00000000
// PON_FIXTURE pose: poke=0x43000B14:0x00000000 poke=0x43000B18:0x00000000 poke=0x43000B1C:0x3F800000 poke=0x43000B20:0x00000000 poke=0x43000B24:0x00000000 poke=0x43000B28:0x00000000
// PON_FIXTURE pose: poke=0x43000B2C:0x3F800000 poke=0x43000BAC:0x0000 poke=0x43000B6C:0x00000000 poke=0x43000B70:0x41A00000 poke=0x43000B74:0x40A00000 poke=0x43000B78:0x3F800000
// PON_FIXTURE pose: poke=0x43000B7C:0x00000000 poke=0x43000B80:0x00000000 poke=0x43000B84:0x00000000 poke=0x43000B88:0x3F800000 poke=0x43000B8C:0x00000000 poke=0x43000B90:0x00000000
// PON_FIXTURE pose: poke=0x43000B94:0x00000000 poke=0x43000B98:0x3F800000 poke=0x43000B9C:0x00000000 poke=0x43000BA0:0x3F3504F3 poke=0x43000BA4:0x00000000 poke=0x43000BA8:0x3F3504F3
// PON_FIXTURE pose: poke=0x43000C28:0x0000 poke=0x43000BE8:0x00000000 poke=0x43000BEC:0x00000000 poke=0x43000BF0:0x40A00000 poke=0x43000BF4:0x3F800000 poke=0x43000BF8:0x00000000
// PON_FIXTURE pose: poke=0x43000BFC:0x00000000 poke=0x43000C00:0x00000000 poke=0x43000C04:0x3F800000 poke=0x43000C08:0x00000000 poke=0x43000C0C:0x00000000 poke=0x43000C10:0x00000000
// PON_FIXTURE pose: poke=0x43000C14:0x3F800000 poke=0x43000C18:0x00000000 poke=0x43000C1C:0x00000000 poke=0x43000C20:0x00000000 poke=0x43000C24:0x3F800000 poke=0x43000CA4:0x0000
// PON_FIXTURE pose: poke=0x43000C64:0x00000000 poke=0x43000C68:0x41200000 poke=0x43000C6C:0x40A00000 poke=0x43000C70:0x3F800000 poke=0x43000C74:0x00000000 poke=0x43000C78:0x00000000
// PON_FIXTURE pose: poke=0x43000C7C:0x00000000 poke=0x43000C80:0x3F800000 poke=0x43000C84:0x00000000 poke=0x43000C88:0x00000000 poke=0x43000C8C:0x00000000 poke=0x43000C90:0x3F800000
// PON_FIXTURE pose: poke=0x43000C94:0x00000000 poke=0x43000C98:0x3F3504F3 poke=0x43000C9C:0x00000000 poke=0x43000CA0:0x3F3504F3 poke=0x43000D20:0x0000 poke=0x43000CE0:0x00000000
// PON_FIXTURE pose: poke=0x43000CE4:0x41A00000 poke=0x43000CE8:0x40A00000 poke=0x43000CEC:0x3F800000 poke=0x43000CF0:0x00000000 poke=0x43000CF4:0x00000000 poke=0x43000CF8:0x00000000
// PON_FIXTURE pose: poke=0x43000CFC:0x3F800000 poke=0x43000D00:0x00000000 poke=0x43000D04:0x00000000 poke=0x43000D08:0x00000000 poke=0x43000D0C:0x3F800000 poke=0x43000D10:0x00000000
// PON_FIXTURE pose: poke=0x43000D14:0x00000000 poke=0x43000D18:0x00000000 poke=0x43000D1C:0x3F800000 poke=0x43000D9C:0x0000 poke=0x43000D5C:0x00000000 poke=0x43000D60:0x00000000
// PON_FIXTURE pose: poke=0x43000D64:0x40A00000 poke=0x43000D68:0x3F800000 poke=0x43000D6C:0x00000000 poke=0x43000D70:0x00000000 poke=0x43000D74:0x00000000 poke=0x43000D78:0x3F800000
// PON_FIXTURE pose: poke=0x43000D7C:0x00000000 poke=0x43000D80:0x00000000 poke=0x43000D84:0x00000000 poke=0x43000D88:0x3F800000 poke=0x43000D8C:0x00000000 poke=0x43000D90:0x3F3504F3
// PON_FIXTURE pose: poke=0x43000D94:0x00000000 poke=0x43000D98:0x3F3504F3 poke=0x43000E18:0x0000 poke=0x43000DD8:0x00000000 poke=0x43000DDC:0x41200000 poke=0x43000DE0:0x40A00000
// PON_FIXTURE pose: poke=0x43000DE4:0x3F800000 poke=0x43000DE8:0x00000000 poke=0x43000DEC:0x00000000 poke=0x43000DF0:0x00000000 poke=0x43000DF4:0x3F800000 poke=0x43000DF8:0x00000000
// PON_FIXTURE pose: poke=0x43000DFC:0x00000000 poke=0x43000E00:0x00000000 poke=0x43000E04:0x3F800000 poke=0x43000E08:0x00000000 poke=0x43000E0C:0x00000000 poke=0x43000E10:0x00000000
// PON_FIXTURE pose: poke=0x43000E14:0x3F800000 poke=0x43000E94:0x0000 poke=0x43000E54:0x00000000 poke=0x43000E58:0x41A00000 poke=0x43000E5C:0x40A00000 poke=0x43000E60:0x3F800000
// PON_FIXTURE pose: poke=0x43000E64:0x00000000 poke=0x43000E68:0x00000000 poke=0x43000E6C:0x00000000 poke=0x43000E70:0x3F800000 poke=0x43000E74:0x00000000 poke=0x43000E78:0x00000000
// PON_FIXTURE pose: poke=0x43000E7C:0x00000000 poke=0x43000E80:0x3F800000 poke=0x43000E84:0x00000000 poke=0x43000E88:0x3F3504F3 poke=0x43000E8C:0x00000000 poke=0x43000E90:0x3F3504F3
// PON_FIXTURE pose: poke=0x43000F10:0x0000 poke=0x43000ED0:0x00000000 poke=0x43000ED4:0x00000000 poke=0x43000ED8:0x40A00000 poke=0x43000EDC:0x3F800000 poke=0x43000EE0:0x00000000
// PON_FIXTURE pose: poke=0x43000EE4:0x00000000 poke=0x43000EE8:0x00000000 poke=0x43000EEC:0x3F800000 poke=0x43000EF0:0x00000000 poke=0x43000EF4:0x00000000 poke=0x43000EF8:0x00000000
// PON_FIXTURE pose: poke=0x43000EFC:0x3F800000 poke=0x43000F00:0x00000000 poke=0x43000F04:0x00000000 poke=0x43000F08:0x00000000 poke=0x43000F0C:0x3F800000 poke=0x43000F8C:0x0000
// PON_FIXTURE pose: poke=0x43000F4C:0x00000000 poke=0x43000F50:0x41200000 poke=0x43000F54:0x40A00000 poke=0x43000F58:0x3F800000 poke=0x43000F5C:0x00000000 poke=0x43000F60:0x00000000
// PON_FIXTURE pose: poke=0x43000F64:0x00000000 poke=0x43000F68:0x3F800000 poke=0x43000F6C:0x00000000 poke=0x43000F70:0x00000000 poke=0x43000F74:0x00000000 poke=0x43000F78:0x3F800000
// PON_FIXTURE pose: poke=0x43000F7C:0x00000000 poke=0x43000F80:0x3F3504F3 poke=0x43000F84:0x00000000 poke=0x43000F88:0x3F3504F3
// PON_FIXTURE pose: poke=0x4B500000:0x00000000 poke=0x4B500004:0x00000000 poke=0x4B500008:0x3F800000 poke=0x4B50000C:0x00000000 poke=0x4B500010:0x40400000 poke=0x4B500014:0x3F800000
// PON_FIXTURE pose: poke=0x4B500018:0x00000000 poke=0x4B50001C:0x40C00000 poke=0x4B500020:0x3F800000 poke=0x4B500024:0x00000000 poke=0x4B500028:0x41100000 poke=0x4B50002C:0x3F800000
// PON_FIXTURE pose: poke=0x4B500030:0x00000000 poke=0x4B500034:0x41400000 poke=0x4B500038:0x3F800000 poke=0x4B50003C:0x00000000 poke=0x4B500040:0x41700000 poke=0x4B500044:0x3F800000
// PON_FIXTURE pose: poke=0x4B500048:0x00000000 poke=0x4B50004C:0x41900000 poke=0x4B500050:0x3F800000 poke=0x4B500054:0x00000000 poke=0x4B500058:0x41A80000 poke=0x4B50005C:0x3F800000
// PON_FIXTURE pose: poke=0x4B500060:0x00000000 poke=0x4B500064:0x41C00000 poke=0x4B500068:0x3F800000 poke=0x4B50006C:0x00000000 poke=0x4B500070:0x41D80000 poke=0x4B500074:0x3F800000
// PON_FIXTURE pose: poke=0x4B500078:0x00000000 poke=0x4B50007C:0x41F00000 poke=0x4B500080:0x3F800000 poke=0x4B500084:0x00000000 poke=0x4B500088:0x42040000 poke=0x4B50008C:0x3F800000
// PON_FIXTURE pose: poke=0x4B500090:0x00000000 poke=0x4B500094:0x42100000 poke=0x4B500098:0x3F800000 poke=0x4B50009C:0x00000000 poke=0x4B5000A0:0x421C0000 poke=0x4B5000A4:0x3F800000
// PON_FIXTURE pose: poke=0x4B5000A8:0x00000000 poke=0x4B5000AC:0x42280000 poke=0x4B5000B0:0x3F800000 poke=0x4B5000B4:0x00000000 poke=0x4B5000B8:0x42340000 poke=0x4B5000BC:0x3F800000
// PON_FIXTURE pose: poke=0x4B5000C0:0x00000000 poke=0x4B5000C4:0x42400000 poke=0x4B5000C8:0x3F800000 poke=0x4B5000CC:0x00000000 poke=0x4B5000D0:0x424C0000 poke=0x4B5000D4:0x3F800000
// PON_FIXTURE pose: poke=0x4B5000D8:0x00000000 poke=0x4B5000DC:0x42580000 poke=0x4B5000E0:0x3F800000 poke=0x4B5000E4:0x00000000 poke=0x4B5000E8:0x42640000 poke=0x4B5000EC:0x3F800000
// PON_FIXTURE pose: poke=0x4B5000F0:0x00000000 poke=0x4B5000F4:0x42700000 poke=0x4B5000F8:0x3F800000 poke=0x4B5000FC:0x00000000 poke=0x4B500100:0x427C0000 poke=0x4B500104:0x3F800000
// PON_FIXTURE pose: poke=0x4B500108:0x00000000 poke=0x4B50010C:0x42840000 poke=0x4B500110:0x3F800000 poke=0x4B500114:0x00000000 poke=0x4B500118:0x428A0000 poke=0x4B50011C:0x3F800000
// PON_FIXTURE pose: poke=0x4B500120:0x00000000 poke=0x4B500124:0x42900000 poke=0x4B500128:0x3F800000 poke=0x4B50012C:0x00000000 poke=0x4B500130:0x42960000 poke=0x4B500134:0x3F800000
// PON_FIXTURE pose: poke=0x4B500138:0x00000000 poke=0x4B50013C:0x429C0000 poke=0x4B500140:0x3F800000 poke=0x4B500144:0x00000000 poke=0x4B500148:0x42A20000 poke=0x4B50014C:0x3F800000
// PON_FIXTURE pose: poke=0x4B500150:0x00000000 poke=0x4B500154:0x42A80000 poke=0x4B500158:0x3F800000 poke=0x4B50015C:0x00000000 poke=0x4B500160:0x42AE0000 poke=0x4B500164:0x3F800000
// PON_FIXTURE pose: poke=0x4B500168:0x00000000 poke=0x4B50016C:0x42B40000 poke=0x4B500170:0x3F800000 poke=0x4B500174:0x00000000 poke=0x4B500178:0x42BA0000 poke=0x4B50017C:0x3F800000
// PON_FIXTURE pose: poke=0x44000010:0x00000000 poke=0x44000014:0x3F19999A poke=0x44000018:0x00000000 poke=0x4400001C:0x3F4CCCCD poke=0x44100010:0x3F800000 poke=0x44100014:0x40000000
// PON_FIXTURE pose: poke=0x44100018:0x40400000 poke=0x4410001C:0x00000000 poke=0x44200010:0x00000000 poke=0x44200014:0x3F19999A poke=0x44200018:0x00000000 poke=0x4420001C:0x3F4CCCCD
// PON_FIXTURE pose: poke=0x44300010:0x3F800000 poke=0x44300014:0x40000000 poke=0x44300018:0x40400000 poke=0x4430001C:0x00000000
// PON_FIXTURE pose: poke=0x4F000140:0x3F800000 poke=0x4F000144:0 poke=0x4F000148:0 poke=0x4F000150:0 poke=0x4F000154:0x3F800000 poke=0x4F000158:0
// PON_FIXTURE pose: poke=0x4F000160:0 poke=0x4F000164:0 poke=0x4F000168:0x3F800000 poke=0x4F000170:{0|0x41200000} poke=0x4F000174:0 poke=0x4F000178:{0|0xC1200000}
// The matrix/quaternion helpers run for real (so the frames and angles are
// deterministic); the samplers are Sk_SampleQuatTrack4 and Sk_PathSpline.
// PON_TEST: conv=thiscall args={0x18|0x20|0x18},{0|1|3|2},0x40800000,0,0,0 ret=void use=pose seeds=1024
// PON_TEST: stub=0x00023F1D:f{0|0.5|1|2.5|0} stub=0x00027528:f{0|1|-2|3|-4|3.5} stub=0x0004AE43:f{0|1|2}
// PON_TEST: execute=0x00068257,0x00056CDB,0x0006899E,0x00068757,0x000690D0,0x00067731,0x000676F4,0x00067A31
// PON_TEST: execute=0x00067994,0x000679CC,0x000677A5,0x00067970,0x000677D7,0x00067B45,0x00067D16,0x00067EDA
// PON_TEST: execute=0x00067FBE,0x000684EB,0x00068493,0x00068156,0x0006842E,0x00068EFC,0x00068E26,0x00057DBB
// PON_TEST: execute=0x0006A96A,0x000683C9,0x00067607,0x00019E36,0x00056CF8,0x0006F11F,0x00056D17,0x0007056D
// PON_TEST: execute=0x001F91A8,0x001FA0A4,0x001F9FF4,0x001F9F1B
// PON_TEST: argmask=0x001F91A8:2:0 argmask=0x001F91A8:3:0 argmask=0x001F91A8:4:0 argmask=0x001FA0A4:2:0
// PON_TEST: argmask=0x001FA0A4:3:0 argmask=0x001FA0A4:4:0 argmask=0x001F9FF4:2:0 argmask=0x001F9FF4:3:0
// PON_TEST: argmask=0x001F9FF4:4:0 argmask=0x001F9F1B:2:0 argmask=0x001F9F1B:3:0 argmask=0x001F9F1B:4:0
PON_FUNC(0x00073EC5) void __thiscall SkAI_BuildPose(SkAI* self, s32 count, u32 segments, Mat4* bones, s32 unused1,
                                                    s32 unused2, f32 unused3) {
    (void)unused1;
    (void)unused2;
    (void)unused3;
    Quat quats[96];
    f32 rotW[96];
    f32 transW[96];
    Vec3 trans[96];
    s32 cbOut = 0;
    g_skRagdollShift.x = 0.0f;
    g_skRagdollShift.y = 0.0f;
    g_skRagdollShift.z = 0.0f;
    f32 rootWeight = 0.0f;
    x87 (*callback)(s32, SkAI*, s32*) = (x87(*)(s32, SkAI*, s32*))self->m_5F0;
    f32 lookAt = (f32)callback(0x27, self, &cbOut);     // a Vec3 pointer passed through ST0
    if (count > 0) {
        memset(transW, 0, count * 4);
        memset(rotW, 0, count * 4);
    }
    s32 pass = 0;
    f32 turn = 0.0f;
    f32 bendB = 0.0f;
    f32 bendC = 0.0f;
    f32 grabHoldA = 0.0f;   // +0x0C weights: limb A's hold blend
    f32 grabA = 0.0f;       // +0x04 weights
    f32 grabHoldB = 0.0f;   // +0x1C weights
    f32 grabB = 0.0f;       // +0x14 weights
    for (;;) {
        SkAnimInst* inst = (SkAnimInst*)self->anim;
        u8 additive = 0;
        if (inst == NULL)
            break;
        do {
            u8* def = inst->def;
            u8* tracks;
            if (def == NULL || (tracks = SK_FIELD(u8*, def, 0x1C)) == NULL)
                goto nextInst;
            {
                u16 dflags = SK_FIELD(u16, def, 0x30);
                if (pass == 0) {
                    grabHoldA = SK_FIELD(f32, inst, 0xC) * SK_FIELD(f32, inst, 0x48) + grabHoldA;
                    grabA = SK_FIELD(f32, inst, 4) * SK_FIELD(f32, inst, 0x48) + grabA;
                    grabHoldB = SK_FIELD(f32, inst, 0x1C) * SK_FIELD(f32, inst, 0x48) + grabHoldB;
                    grabB = SK_FIELD(f32, inst, 0x14) * SK_FIELD(f32, inst, 0x48) + grabB;
                    if (dflags & 0x100) {
                        additive = 1;
                        goto nextInst;
                    }
                } else if (!(dflags & 0x100)) {
                    goto nextInst;
                }
                if (dflags & 0x200)
                    goto nextInst;
                u8* te = tracks + 0xC;
                if (SK_FIELD(f32, SK_FIELD(u8*, inst, 0x34), 0x14) >= 0.0f && SK_FIELD(f32, inst, 0x50) >= 0.0f) {
                    // Face the target (+0x1D4, local to the placement) by moving through the
                    // animation (a full turn over the animation's frames).
                    s32 root = SK_FIELD(s16, SK_FIELD(u8*, def, 0x1C), 0x10);
                    rootWeight = SK_FIELD(f32, inst, 0x48) + rootWeight;
                    Mat4 frame;
                    if (root > 0) {
                        s32 b = SK_FIELD(s16, self->m_6EC + root * 0x7C, 0x88);
                        Mat4_SetIdentity_00068257(&frame);
                        while (b >= 0) {
                            Mat4 t;
                            if (rotW[b] != 0.0f) {
                                Mat4_FromQuatTrans_000690D0(&t, &quats[b], (const Vec3*)(self->m_6EC + b * 0x7C + 0x48));
                            } else {
                                u8* rec = self->m_6EC + b * 0x7C;
                                SkMat3 r;
                                SkMat3_Copy(&r, (const SkMat3*)(rec + 0x54));
                                Mat4_FromMat3Trans(&t, &r, (const Vec3*)(rec + 0x48));
                            }
                            Mat4_MulAffineAssign(&frame, &t);
                            b = SK_FIELD(s16, self->m_6EC + b * 0x7C, 0x88);
                        }
                    } else {
                        Mat4 z;
                        f32* zm = z.m;
                        zm[0] = 1.0f;
                        zm[1] = 0.0f;
                        zm[2] = 0.0f;
                        zm[3] = 0.0f;
                        zm[4] = 0.0f;
                        zm[5] = 0.0f;
                        zm[6] = -1.0f;
                        zm[7] = 0.0f;
                        zm[8] = 0.0f;
                        zm[9] = 1.0f;
                        zm[10] = 0.0f;
                        zm[11] = 0.0f;
                        zm[12] = 0.0f;
                        zm[13] = 0.0f;
                        zm[14] = 0.0f;
                        zm[15] = 1.0f;
                        Mat4_Assign_00056CDB(&frame, &z);
                    }
                    Mat4_MulAffineAssign(&frame, (const Mat4*)self->matrix);
                    const f32* m = self->matrix;
                    f32 tx = SK_FIELD(f32, self, 0x1D4);
                    f32 ty = SK_FIELD(f32, self, 0x1D8);
                    f32 tz = SK_FIELD(f32, self, 0x1DC);
                    f32 dx = (((m[8] * tz + m[4] * ty) + tx * m[0]) + self->pos.x) - frame.m[12];
                    f32 dy = (((m[9] * tz + m[5] * ty) + m[1] * tx) + self->pos.y) - frame.m[13];
                    f32 dz = (((m[10] * tz + m[6] * ty) + m[2] * tx) + self->pos.z) - frame.m[14];
                    const f32* f = frame.m;
                    Vec3 l;
                    l.x = (f[0] * dx + dy * f[1]) + f[2] * dz;
                    l.y = (dy * f[5] + dx * f[4]) + f[6] * dz;
                    l.z = (dy * f[9] + dx * f[8]) + f[10] * dz;
                    f32 ang = (f32)(Atan2_00027528(0.0f - l.x, 0.0f - l.y) * (x87)57.2957763671875f);
                    SkVec3_Length_00019E36(&l);
                    f32 last = (f32)SK_FIELD(s16, inst->def, 0x2E) - 1.0f;
                    f32 rate = last * 0.0027777778f;
                    SkMat3 unusedRot;
                    SkMat3_FromQuat(&unusedRot, &quats[0]);
                    f32 a = ang;
                    if (-180.0f > ang) {
                        do
                            a = a + 360.0f;
                        while (-180.0f > a);
                    }
                    while (a >= 180.0f)
                        a = a - 360.0f;
                    f32 diff = a - inst->frame / rate - SK_FIELD(f32, self, 0x65C);
                    while (-180.0f >= diff)
                        diff = diff + 360.0f;
                    f32 fr = diff * rate + inst->frame;
                    inst->frame = fr;
                    if (fr >= last) {
                        do
                            fr = fr - last;
                        while (fr >= last);
                        inst->frame = fr;
                    }
                    if (0.0f >= inst->frame) {
                        f32 g = inst->frame;
                        do
                            g = last + g;
                        while (0.0f >= g);
                        inst->frame = g;
                    }
                    SK_FIELD(u32, inst, 0x58) = SK_FIELD(u32, inst, 0x54);
                }
                if (SK_FIELD(f32, inst, 0x218) != 0.0f)
                    bendB = SK_FIELD(f32, inst, 0x48) * SK_FIELD(f32, inst, 0x218) + bendB;
                if (SK_FIELD(f32, inst, 0x21C) != 0.0f)
                    bendC = SK_FIELD(f32, inst, 0x48) * SK_FIELD(f32, inst, 0x21C) + bendC;
                f32 at = inst->frame;
                if (0.0f > at)
                    at = 0.0f;
                s32 lastFrame = SK_FIELD(s16, inst->def, 0x2E) - 1;
                if ((s32)at > lastFrame)
                    at = (f32)lastFrame;
                f32 w = SK_FIELD(f32, inst, 0x48);
                SkAnimInst_StreamKeys(inst);
                s32 seg = -1;
                s32 limit = SK_FIELD(s32, self->m_6EC, 4);
                SkDecompEntry** cache = &inst->cache[0];
                s32 base = 0;
                for (s32 k = 0; k < SK_FIELD(s16, tracks, 0xA); k++, te += 8, cache++) {
                    s32 bone = SK_FIELD(s16, te, 4);
                    while (bone >= limit) {
                        if (segments == 0)
                            goto nextInst;
                        seg++;
                        base = SK_FIELD(s32, self, 0x6F4 + seg * 4);
                        s16* range = (s16*)(SK_FIELD(u8*, self, 0x850) + seg * 4);
                        limit = range[1] + range[0];
                    }
                    s32 slot = bone + base;
                    f32 tf = SK_FIELD(f32, te, 0);
                    f32 tw;
                    if (w == 1.0f)
                        tw = tf;
                    else if (tf == 100.0f)
                        tw = SK_FIELD(f32, te, 0) * w;
                    else
                        tw = 100.0f / (1.0f - tf * w / (SK_FIELD(f32, te, 0) + 100.0f)) - 100.0f;
                    SkDecompEntry* e = *cache;
                    const Quat* rest = (const Quat*)(self->m_6EC + bone * 0x7C + 0x78);
                    if (e == NULL) {
                        if (te[6] != 0)
                            continue;
                        f32* rw = &rotW[slot];
                        if (*rw == 0.0f) {
                            quats[slot] = *rest;
                            *rw = tw;
                        } else {
                            Quat r = *rest;
                            f32 sum = *rw + tw;
                            Quat_Slerp_00057DBB(&quats[slot], &quats[slot], &r, tw / sum);
                            *rw = sum;
                        }
                        continue;
                    }
                    if (te[6] == 0) {
                        Quat q;
                        if (SK_FIELD(s16, e, 8) < 0)
                            q = SK_FIELD(Quat, e, 0x10);
                        else
                            g_skSampleRotation((const u8*)e + 4, &q, at);
                        if (bone == 0) {
                            if (SK_FIELD(f32, inst, 0x214) != 0.0f) {
                                SkMat3 qa, qb;
                                SkMat3_FromQuat(&qa, &q);
                                SkMat3_SetIdentity(&qb);
                                SkMat3_RotateY(&qb, SK_FIELD(f32, inst, 0x214));
                                SkMat3_MulAssign(&qa, &qb);
                                Quat_FromMat3(&q, &qa);
                            }
                            turn = turn - SK_FIELD(f32, SK_FIELD(u8*, inst, 0x34), 0xC) * tw * 0.01f;
                        }
                        f32* rw = &rotW[slot];
                        if (pass != 0) {
                            if (*rw == 0.0f) {
                                *rw = 100.0f;
                                quats[slot] = *(const Quat*)(self->m_6EC + bone * 0x7C + 0x78);
                            }
                            Quat r;
                            quats[slot] = *Quat_Mul(&q, &r, &quats[slot]);
                        } else if (*rw == 0.0f) {
                            quats[slot] = q;
                            *rw = tw;
                        } else {
                            f32 sum = *rw + tw;
                            Quat_Slerp_00057DBB(&quats[slot], &quats[slot], &q, tw / sum);
                            *rw = sum;
                        }
                    } else {
                        Vec3 p;
                        if (SK_FIELD(s16, e, 8) < 0) {
                            p.x = SK_FIELD(f32, e, 0x10);
                            p.y = SK_FIELD(f32, e, 0x14);
                            p.z = SK_FIELD(f32, e, 0x18);
                        } else if (transW[slot] == 0.0f) {
                            Sk_PathSpline((const SkPath*)((u8*)e + 4), &p, at);
                        } else {
                            g_skSampleTranslation((const SkPath*)((u8*)e + 4), &p, at);
                        }
                        if (bone == 0) {
                            u8* d = inst->def;
                            if (SK_FIELD(s16, d, 0x28) >= 0) {
                                p.x = 0.0f;
                                p.z = 0.0f;
                            }
                            if (SK_FIELD(f32, d, 0x18) != 0.0f)
                                p.y = SK_FIELD(f32, d, 0xC);
                        }
                        f32* tw2 = &transW[slot];
                        Vec3* t = &trans[slot];
                        if (*tw2 == 0.0f) {
                            t->x = p.x;
                            t->y = p.y;
                            t->z = p.z;
                            *tw2 = tw;
                        } else {
                            f32 sum = *tw2 + tw;
                            f32 inv = 1.0f / sum;
                            f32 k1 = inv * *tw2;
                            t->x = t->x * k1;
                            f32 z1 = k1 * t->z;
                            f32 y1 = k1 * t->y;
                            t->z = z1;
                            t->y = y1;
                            f32 k2 = inv * tw;
                            f32 px = k2 * p.x;
                            f32 py = k2 * p.y;
                            f32 pz = k2 * p.z;
                            f32 ny = py + t->y;
                            f32 nz = pz + t->z;
                            t->x = t->x + px;
                            t->y = ny;
                            t->z = nz;
                            *tw2 = sum;
                        }
                    }
                }
            }
        nextInst:
            inst = SK_FIELD(SkAnimInst*, inst, 0x208);
        } while (inst != NULL);
        if (!additive)
            break;
        if (++pass >= 2)
            break;
    }
    SkAI_ApplyLipSync(self, quats, trans, rotW, transW);
    {
        s32 seg = -1;
        s32 limit = SK_FIELD(s32, self->m_6EC, 4);
        s32 shift = 0;
        u32 bit = 1;
        for (s32 i = 0; i < count; i++) {
            while (i >= limit) {
                if (segments == 0)
                    goto done;
                s32 n = ((s16*)(SK_FIELD(u8*, self, 0x850) + (seg + 1) * 4))[1];
                seg++;
                if (bit & segments)
                    limit += n;
                else
                    shift -= n;
                bit <<= 1;
            }
            {
                f32 tw = transW[i];
                f32 rw = rotW[i];
                s32 b = i - shift;
                Mat4* out = &bones[i];
                u8* rec = self->m_6EC + b * 0x7C + 0x14;
                Vec3* tp;
                if (tw != 0.0f) {
                    tp = &trans[i];
                    if (i == 0 || i >= SK_FIELD(s32, self->m_6EC, 4)) {
                        if (100.0f > tw) {
                            f32 k = tw * 0.01f;
                            tp->x = tp->x * k;
                            f32 y = k * tp->y;
                            f32 z = k * tp->z;
                            tp->y = y;
                            tp->z = z;
                        }
                        if (i == 0) {
                            tp->x = tp->x * self->height;
                            tp->y = self->height * tp->y;
                            tp->z = self->height * tp->z;
                        }
                    }
                    const f32* off = (const f32*)(self->model->m_1C + b * 12);
                    tp->x = tp->x + off[0];
                    tp->y = off[1] + tp->y;
                    tp->z = off[2] + tp->z;
                } else {
                    tp = (Vec3*)(self->model->m_1C + b * 12);
                }
                if (rw > 0.0f) {
                    if (100.0f > rw && i >= SK_FIELD(s32, self->m_6EC, 4)) {
                        Quat r = *(const Quat*)(rec + 0x64);
                        Quat_Slerp_00057DBB(&quats[i], &r, &quats[i], rw * 0.01f);
                    }
                    Mat4_FromQuatTrans_000690D0(out, &quats[i], tp);
                } else {
                    Mat4_FromMat3Trans(out, (const SkMat3*)(rec + 0x40), tp);
                }
                if (i == 0) {
                    f32 tiltA = SK_FIELD(f32, self, 0x6C8);
                    f32 tiltB = SK_FIELD(f32, self, 0x6CC);
                    f32 tiltC = SK_FIELD(f32, self, 0x6D0);
                    if ((double)tiltA > 0.01 || -0.01 > (double)tiltA || (double)tiltB > 0.01 || -0.01 > (double)tiltB ||
                        (double)tiltC > 0.01 || -0.01 > (double)tiltC) {
                        Mat4 t;
                        Mat4_SetIdentity_00068257(&t);
                        Mat4_RotateRowsXYZ(&t, 0.0f, 0.0f, SK_FIELD(f32, self, 0x6C8) * 3.5f + SK_FIELD(f32, self, 0x6D0));
                        Mat4_MulAffineAssign(bones, &t);
                        Mat4_RotateRowsXYZ(bones, 0.0f - SK_FIELD(f32, self, 0x6CC), 0.0f, 0.0f);
                    }
                    turn = turn - SK_FIELD(f32, self, 0x65C);
                    if (turn != 0.0f)
                        Mat4_RotateColumnsY(bones, 0.0f - turn);
                    Mat4_MulAffineAssign(bones, (const Mat4*)self->matrix);
                    continue;
                }
                s32 parent = SK_FIELD(s16, rec, 0x74);
                s32 skelCount = SK_FIELD(s32, self->m_6EC, 4);
                if (parent >= skelCount)
                    parent += shift;
                Mat4* pm = &bones[parent];
                if (i >= skelCount) {
                    Mat4_MulAffineAssign(out, pm);
                    if (i != 0xF)
                        continue;
                    goto ragdoll;
                }
                u8* table;
                table = (u8*)self->actionTable;
                if (i == SK_FIELD(s32, table, 0xAC)) {
                    if (bendC != 0.0f)
                        Mat4_RotateRowsXYZ(out, 0.0f, 0.0f, bendC * 0.5f);
                    Mat4_MulAffineAssign(out, pm);
                    if (bendB != 0.0f) {
                        Vec3 e;
                        e.x = 0.0f;
                        e.y = 0.0f;
                        e.z = bendB * 0.5f;
                        Mat4 rot, tmp;
                        Mat4_SetEulerDegrees(&rot, &e);
                        Mat4_Assign_00056CDB(out, Mat4_MulAffine(&rot, &tmp, out));
                    }
                    continue;
                }
                if (i == SK_FIELD(s32, table, 0xB0)) {
                    if (bendC != 0.0f)
                        Mat4_RotateRowsXYZ(out, 0.0f, 0.0f, bendC * 0.5f);
                    Mat4_MulAffineAssign(out, pm);
                    if (bendB != 0.0f) {
                        Vec3 e;
                        e.x = 0.0f;
                        e.y = 0.0f;
                        e.z = bendB * 0.5f;
                        Mat4 rot, tmp;
                        Mat4_SetEulerDegrees(&rot, &e);
                        Mat4_Assign_00056CDB(out, Mat4_MulAffine(&rot, &tmp, out));
                    }
                    continue;
                }
                Mat4_MulAffineAssign(out, pm);
                if (i == 0x17 || i == 0x11) {
                    if (i == 0x11 && count > 0x16)
                        continue;
                    if (rootWeight != 0.0f) {
                        if (rootWeight > 1.0f)
                            rootWeight = 1.0f;
                        const f32* m = self->matrix;
                        f32 tx = SK_FIELD(f32, self, 0x1D4);
                        f32 ty = SK_FIELD(f32, self, 0x1D8);
                        f32 tz = SK_FIELD(f32, self, 0x1DC);
                        Vec3 tgt;
                        tgt.x = ((m[8] * tz + m[4] * ty) + tx * m[0]) + self->pos.x;
                        tgt.y = ((m[9] * tz + m[5] * ty) + m[1] * tx) + self->pos.y;
                        tgt.z = ((m[10] * tz + m[6] * ty) + m[2] * tx) + self->pos.z;
                        if (SK_FIELD(f32, self, 0x1C0) != 0.0f) {
                            Mat4 ref;
                            Mat4_MulAffine((const Mat4*)((u8*)self + 0x80), &ref, &bones[0x11]);
                            Sk_AimBone(bones, &tgt, 0xB, 0xD, 0x11, Sk_FloatBits(SK_FIELD(f32, self, 0x1C0) * rootWeight), &ref);
                        }
                        if (SK_FIELD(f32, self, 0x1C4) != 0.0f) {
                            Mat4 ref;
                            Mat4_MulAffine((const Mat4*)((u8*)self + 0xC0), &ref, &bones[0x10]);
                            Sk_AimBone(bones, &tgt, 0xA, 0xC, 0x10, Sk_FloatBits(rootWeight * SK_FIELD(f32, self, 0x1C4)), &ref);
                        }
                    }
                    if ((x87)fabs((double)SK_FIELD(f32, self, 0x398)) > (x87)0.05f ||
                        SkVec3_LengthSq_00056CF8(&SK_FIELD(Vec3, self, 0x38C)) > (x87)0.05f) {
                        Vec3 e;
                        e.x = 0.0f - SK_FIELD(f32, self, 0x398);
                        e.y = 0.0f;
                        e.z = 0.0f;
                        Mat4 rot, tmp;
                        Mat4_SetEulerDegrees(&rot, &e);
                        Mat4_Assign_00056CDB(&bones[0x11], Mat4_MulAffine(&rot, &tmp, &bones[0x11]));
                        Sk_SolveTwoBoneIK(&bones[0xB], &bones[0xD], &bones[0x11], &SK_FIELD(Vec3, self, 0x38C));
                    }
                    if ((x87)fabs((double)SK_FIELD(f32, self, 0x3C8)) > (x87)0.05f ||
                        SkVec3_LengthSq_00056CF8(&SK_FIELD(Vec3, self, 0x3BC)) > (x87)0.05f) {
                        Vec3 e;
                        e.x = 0.0f - SK_FIELD(f32, self, 0x3C8);
                        e.y = 0.0f;
                        e.z = 0.0f;
                        Mat4 rot, tmp;
                        Mat4_SetEulerDegrees(&rot, &e);
                        Mat4_Assign_00056CDB(&bones[0x10], Mat4_MulAffine(&rot, &tmp, &bones[0x10]));
                        Sk_SolveTwoBoneIK(&bones[0xA], &bones[0xC], &bones[0x10], &SK_FIELD(Vec3, self, 0x3BC));
                    }
                    if (grabA > 0.0f && SK_FIELD(Mat4*, self, 0x19C) != NULL) {
                        if (grabA > 1.0f)
                            grabA = 1.0f;
                        Mat4 r;
                        if (1.0f > SK_FIELD(f32, self, 0x1A0)) {
                            f32 s = Sk_Smooth(SK_FIELD(f32, self, 0x1A0));
                            Mat4 c, d;
                            __builtin_memcpy((void*)&c, SK_FIELD(Mat4*, self, 0x19C), sizeof(Mat4));
                            Mat4_MulAffineAssign(&c, &bones[SK_FIELD(s32, self, 0x194)]);
                            __builtin_memcpy((void*)&d, SK_FIELD(Mat4*, self, 0x198), sizeof(Mat4));
                            Mat4_MulAffineAssign(&d, &bones[SK_FIELD(s32, self, 0x190)]);
                            Quat qc, qd, q;
                            Quat_FromMat4(&qc, &c);
                            Quat_FromMat4(&qd, &d);
                            Quat_Slerp_00057DBB(&q, &qd, &qc, s);
                            Vec3 p;
                            p.x = (c.m[12] - d.m[12]) * s + d.m[12];
                            p.y = (c.m[13] - d.m[13]) * s + d.m[13];
                            p.z = (c.m[14] - d.m[14]) * s + d.m[14];
                            Mat4_FromQuatTrans_000690D0(&r, &q, &p);
                        } else {
                            Mat4_Assign_00056CDB(&r, SK_FIELD(Mat4*, self, 0x19C));
                            Mat4_MulAffineAssign(&r, &bones[SK_FIELD(s32, self, 0x194)]);
                        }
                        if (grabHoldA > 0.0f) {
                            if (SK_FIELD(u8, self, 0x5F9) & 1) {
                                Mat4 inv;
                                Mat4_Assign_00056CDB((Mat4*)((u8*)self + 0x110), Mat4_MulRigidInverse(&r, &inv, &bones[0x10]));
                                SK_FIELD(u8, self, 0x5F9) &= 0xFE;
                            } else {
                                Mat4 e;
                                Mat4_MulAffine((const Mat4*)((u8*)self + 0x110), &e, &bones[0x10]);
                                if (grabHoldA >= 1.0f) {
                                    Mat4_Assign_00056CDB(&r, &e);
                                } else {
                                    f32 s2 = Sk_Smooth(grabHoldA);
                                    Quat qe, qr, q;
                                    Quat_FromMat4(&qe, &e);
                                    Quat_FromMat4(&qr, &r);
                                    Quat_Slerp_00057DBB(&q, &qr, &qe, s2);
                                    Vec3 p;
                                    p.x = (e.m[12] - r.m[12]) * s2 + r.m[12];
                                    p.y = (e.m[13] - r.m[13]) * s2 + r.m[13];
                                    p.z = (e.m[14] - r.m[14]) * s2 + r.m[14];
                                    Mat4_FromQuatTrans_000690D0(&r, &q, &p);
                                }
                            }
                        } else {
                            SK_FIELD(u8, self, 0x5F9) |= 1;
                        }
                        if (grabHoldA > 1.0f)
                            grabHoldA = 1.0f;
                        Vec3 dp;
                        dp.x = (r.m[12] - bones[0x10].m[12]) * grabA;
                        dp.y = (r.m[13] - bones[0x10].m[13]) * grabA;
                        dp.z = (r.m[14] - bones[0x10].m[14]) * grabA;
                        Vec3 p;
                        p.x = bones[0x10].m[12];
                        p.y = bones[0x10].m[13];
                        p.z = bones[0x10].m[14];
                        Quat qr2, qb, q;
                        Quat_FromMat4(&qr2, &r);
                        Quat_FromMat4(&qb, &bones[0x10]);
                        Quat_Slerp_00057DBB(&q, &qb, &qr2, grabA);
                        Mat4_FromQuatTrans_000690D0(&bones[0x10], &q, &p);
                        Sk_SolveTwoBoneIK(&bones[0xA], &bones[0xC], &bones[0x10], &dp);
                    }
                    if (grabB > 0.0f && SK_FIELD(Mat4*, self, 0x1B4) != NULL) {
                        if (grabB > 1.0f)
                            grabB = 1.0f;
                        Mat4 r;
                        if (1.0f > SK_FIELD(f32, self, 0x1B8)) {
                            f32 s = Sk_Smooth(SK_FIELD(f32, self, 0x1B8));
                            Mat4 c, d;
                            __builtin_memcpy((void*)&c, SK_FIELD(Mat4*, self, 0x1B4), sizeof(Mat4));
                            Mat4_MulAffineAssign(&c, &bones[SK_FIELD(s32, self, 0x1AC)]);
                            __builtin_memcpy((void*)&d, SK_FIELD(Mat4*, self, 0x1B0), sizeof(Mat4));
                            Mat4_MulAffineAssign(&d, &bones[SK_FIELD(s32, self, 0x1A8)]);
                            Quat qc, qd, q;
                            Quat_FromMat4(&qc, &c);
                            Quat_FromMat4(&qd, &d);
                            Quat_Slerp_00057DBB(&q, &qd, &qc, s);
                            Vec3 p;
                            p.x = (c.m[12] - d.m[12]) * s + d.m[12];
                            p.y = (c.m[13] - d.m[13]) * s + d.m[13];
                            p.z = (c.m[14] - d.m[14]) * s + d.m[14];
                            Mat4_FromQuatTrans_000690D0(&r, &q, &p);
                        } else {
                            Mat4_Assign_00056CDB(&r, SK_FIELD(Mat4*, self, 0x1B4));
                            Mat4_MulAffineAssign(&r, &bones[SK_FIELD(s32, self, 0x1AC)]);
                        }
                        if (grabHoldB > 0.0f) {
                            if (SK_FIELD(u8, self, 0x5F9) & 2) {
                                Mat4 inv;
                                Mat4_Assign_00056CDB((Mat4*)((u8*)self + 0x150), Mat4_MulRigidInverse(&r, &inv, &bones[0x11]));
                                SK_FIELD(u8, self, 0x5F9) &= 0xFD;
                            } else {
                                Mat4 e;
                                Mat4_MulAffine((const Mat4*)((u8*)self + 0x150), &e, &bones[0x11]);
                                if (grabHoldB >= 1.0f) {
                                    Mat4_Assign_00056CDB(&r, &e);
                                } else {
                                    f32 s2 = Sk_Smooth(grabHoldB);
                                    Quat qe, qr, q;
                                    Quat_FromMat4(&qe, &e);
                                    Quat_FromMat4(&qr, &r);
                                    Quat_Slerp_00057DBB(&q, &qr, &qe, s2);
                                    Vec3 p;
                                    p.x = (e.m[12] - r.m[12]) * s2 + r.m[12];
                                    p.y = (e.m[13] - r.m[13]) * s2 + r.m[13];
                                    p.z = (e.m[14] - r.m[14]) * s2 + r.m[14];
                                    Mat4_FromQuatTrans_000690D0(&r, &q, &p);
                                }
                            }
                        } else {
                            SK_FIELD(u8, self, 0x5F9) |= 2;
                        }
                        if (grabHoldB > 1.0f)
                            grabHoldB = 1.0f;
                        Vec3 dp;
                        dp.x = (r.m[12] - bones[0x11].m[12]) * grabB;
                        dp.y = (r.m[13] - bones[0x11].m[13]) * grabB;
                        dp.z = (r.m[14] - bones[0x11].m[14]) * grabB;
                        Vec3 p;
                        p.x = bones[0x11].m[12];
                        p.y = bones[0x11].m[13];
                        p.z = bones[0x11].m[14];
                        Quat qr2, qb, q;
                        Quat_FromMat4(&qr2, &r);
                        Quat_FromMat4(&qb, &bones[0x11]);
                        Quat_Slerp_00057DBB(&q, &qb, &qr2, grabB);
                        Mat4_FromQuatTrans_000690D0(&bones[0x11], &q, &p);
                        Sk_SolveTwoBoneIK(&bones[0xB], &bones[0xD], &bones[0x11], &dp);
                    }
                }
                if (i != 0xF)
                    continue;
                if (Sk_FloatBits(lookAt) != 0 && SK_FIELD(f32, self, 0x244) != 0.0f) {
                    const f32* b7 = bones[7].m;
                    const f32* b14 = bones[14].m;
                    const f32* b15 = bones[15].m;
                    f32 dA = (b7[6] * b15[6] + b7[5] * b15[5]) + b15[4] * b7[4];
                    f32 dB = (b7[10] * b15[10] + b7[9] * b15[9]) + b7[8] * b15[8];
                    f32 c1 = dA - (1.0f - dB);
                    f32 dC = (b15[6] * b14[6] + b15[5] * b14[5]) + b14[4] * b15[4];
                    f32 dD = (b14[10] * b15[10] + b14[9] * b15[9]) + b14[8] * b15[8];
                    f32 c2 = dC - (1.0f - dD);
                    f32 c = c1;
                    if (c1 > c2)
                        c = c2;
                    if (c > 1.0f)
                        c = 1.0f;
                    if (-1.0f > c)
                        c = -1.0f;
                    f32 w = (f32)((x87)1.0f - Acos_00023F1D(c) * (x87)0.8185111284255981f);
                    if (g_skLookAlways != 0)
                        w = 1.0f;
                    if (0.0f > w)
                        w = 0.0f;
                    Vec3 hp;
                    ((u32*)&hp)[0] = ((u32*)out)[12];
                    ((u32*)&hp)[1] = ((u32*)out)[13];
                    ((u32*)&hp)[2] = ((u32*)out)[14];
                    Mat4 look;
                    Mat4_FromYAxis(&look, &hp, (const Vec3*)Sk_FloatBits(lookAt), (const Vec3*)&bones[0xF].m[8]);
                    Quat ql, qref, qinv;
                    Quat_FromMat4(&ql, &look);
                    Quat_FromMat4(&qref, &bones[g_skLookReferenceBone]);
                    Mat4 inv;
                    __builtin_memcpy((void*)&inv, &bones[g_skLookReferenceBone], sizeof(Mat4));
                    Mat4_InvertRigidApprox(&inv);
                    Quat_FromMat4(&qinv, &inv);
                    Quat_MulAssign(&ql, &qinv);
                    Mat4 e;
                    Mat4_FromQuatTrans_000690D0(&e, &ql, &g_skOrigin);
                    f32 yawMax = w * SK_FIELD(f32, self, 0x244) * 50.0f;
                    f32 yawMin = w * SK_FIELD(f32, self, 0x244) * -40.0f;
                    f32 yawEnd = w * SK_FIELD(f32, self, 0x244) * 75.0f;
                    f32 pitchLim = w * SK_FIELD(f32, self, 0x244) * 80.0f;
                    f32 rollLim = w * SK_FIELD(f32, self, 0x244) * 135.0f;
                    Vec3 eul;
                    u8 changed = 0;
                    Mat4_ToEulerDegrees(&e, &eul);
                    f32 ex = eul.x;
                    f32 ezOrig = eul.z;
                    if (ex > yawMax) {
                        f32 r = (yawEnd - ex) / (yawEnd - yawMax);
                        if (0.0f > r)
                            r = 0.0f;
                        eul.z = Sk_Smooth(r) * eul.z;
                        ex = yawMax;
                        eul.x = yawMax;
                        changed = 1;
                    }
                    if (yawMin > ex) {
                        f32 r = (ex + yawEnd) / (yawEnd + yawMin);
                        if (0.0f > r)
                            r = 0.0f;
                        eul.z = Sk_Smooth(r) * eul.z;
                        eul.x = yawMin;
                        changed = 1;
                    }
                    if (eul.z > pitchLim) {
                        eul.z = pitchLim;
                        changed = 1;
                    }
                    if (0.0f - pitchLim > eul.z) {
                        eul.z = 0.0f - pitchLim;
                        changed = 1;
                    }
                    f32 az = (f32)fabs((double)ezOrig);
                    if (az > rollLim) {
                        f32 r = (180.0f - az) / (180.0f - rollLim);
                        eul.z = Sk_Smooth(r) * eul.z;
                    }
                    if (changed) {
                        Mat4_SetEulerDegrees(&e, &eul);
                        Quat_FromMat4(&ql, &e);
                    }
                    Quat_MulAssign(&ql, &qref);
                    Mat4_FromQuatTrans_000690D0(out, &ql, &hp);
                }
            ragdoll:
                if (SK_FIELD(s32, self, 0x250) != -1) {
                    g_skRagdollShift.x = bones[0].m[12];
                    g_skRagdollShift.y = bones[0].m[13];
                    g_skRagdollShift.z = bones[0].m[14];
                    SK_FIELD(SkPhysics*, g_skGamePointers_002EEC54, 0x1BC)->UpdateRagdoll_000FC87C(self->actor, bones);
                    g_skRagdollShift.x = g_skRagdollShift.x - bones[0].m[12];
                    g_skRagdollShift.y = g_skRagdollShift.y - bones[0].m[13];
                    g_skRagdollShift.z = g_skRagdollShift.z - bones[0].m[14];
                }
            }
        }
    }
done:
    if (SK_FIELD(s32, g_skDebugSettings_002EF594, 0x178) != 0 && Sk_FloatBits(lookAt) != 0)
        Sk_DebugDraw_00023ECD(1, (const Vec3*)&bones[0xF].m[12], (const Vec3*)Sk_FloatBits(lookAt), 0, 5.0f);
    if (SK_FIELD(s32, g_skDebugSettings_002EF594, 0x17C) != 0) {
        f32 other = (f32)callback(0x91, self, &cbOut);
        Sk_DebugDraw_00023ECD(1, (const Vec3*)&bones[0x11].m[12], (const Vec3*)Sk_FloatBits(other), 0, 5.0f);
        x87 heading = callback(0x26, self, &cbOut);
        Vec3 v;
        v.x = 0.0f;
        v.y = 100.0f;
        v.z = -200.0f;
        Vec3_RotateYApprox(&v, (f32)heading);
        const f32* m = self->matrix;
        f32 wx = ((m[8] * v.z + m[4] * v.y) + v.x * m[0]) + self->pos.x;
        f32 wy = ((m[1] * v.x + m[9] * v.z) + m[5] * v.y) + self->pos.y;
        f32 wz = ((m[2] * v.x + m[10] * v.z) + m[6] * v.y) + self->pos.z;
        Vec3 from;
        ((u32*)&from)[0] = ((u32*)&self->pos)[0];
        ((u32*)&from)[1] = ((u32*)&self->pos)[1];
        ((u32*)&from)[2] = ((u32*)&self->pos)[2];
        v.x = wx;
        from.y = from.y + 100.0f;
        v.z = wz;
        v.y = wy;
        Sk_DebugDraw_00023ECD(1, &from, &v, 0, 5.0f);
        Sk_DebugDraw_00023ECD(1, (const Vec3*)((u8*)bones + 0x5B0), (const Vec3*)&bones[0].m[12], 0, 5.0f);
        Sk_DebugDraw_00023ECD(1, (const Vec3*)((u8*)bones + 0x5F0), (const Vec3*)&bones[0].m[12], 0, 5.0f);
    }
    return;
}

// The main viewport (0x002EF590), the time scale (0x002EECB0), the shared bone
// matrix buffer (0x003069B8) and the game flags (0x002EED30, bit 0: paused).
extern u8* g_skMainViewport_002EF590;
PON_REF(0x002EF590, &g_skMainViewport_002EF590);
extern f32 g_skTimeScale_002EECB0;
PON_REF(0x002EECB0, &g_skTimeScale_002EECB0);
extern Mat4* g_skBoneBuffer_003069B8;
PON_REF(0x003069B8, &g_skBoneBuffer_003069B8);
extern u8 g_skGameFlags_002EED30;
PON_REF(0x002EED30, &g_skGameFlags_002EED30);
// FightAI.cpp's cloth (ClothStep) and BuildBoneMatrices, called with the AI's
// extra arguments.
void Sk_ClothStep_00057F17(void* points, void* capsules, void* skeleton, s32* settle, f32 dt, Mat4* prevRoot,
                           Mat4* bones, void* defs, void* model, f32* depth, f32* stretch, f32* wind);
PON_REF(0x00057F17, &Sk_ClothStep_00057F17);
void Sk_BuildBoneMatrices_00057A47(void* points, void* skeleton, Mat4* out, void* defs, void* model);
PON_REF(0x00057A47, &Sk_BuildBoneMatrices_00057A47);

// Fixture "skelupd": the bone definitions 0x43000000, two animation instances,
// the shared bone buffer 0x40800000, cameras and debug switches.
// PON_FIXTURE skelupd: poke=0x4F00051C:0x4B000000 poke=0x4B000144:0x4B600000 poke=0x4B600048:0x4B610000 poke=0x4B610040:{0x4B400000|0x4B400000|0x4B700000}
// PON_FIXTURE skelupd: poke=0x4F0006B8:{0x4B400000|0x4B400000|0} poke=0x4B000468:0x4B100000 poke=0x4B0004DC:{0|1} poke=0x4B00014C:{0|0x400|0x401}
// PON_FIXTURE skelupd: poke=0x4B000094:{0|0x400} poke=0x4F000350:{0|5|-1|-2|-50|-100|-101} poke=0x002EED30:{0|0|1}
// PON_FIXTURE skelupd: poke=0x4F0006FC:{0|0x4B800000|0x4B800000} poke=0x4B80000C:{0|8} poke=0x4B800000:2
// PON_FIXTURE skelupd: poke=0x4F0007EC:{0x43000000|0x43000000|0x43000000|0} poke=0x43000004:{6|8} poke=0x43000008:{4|6|3} poke=0x4300000C:{0|2|3}
// PON_FIXTURE skelupd: poke=0x43000000:4
// PON_FIXTURE skelupd: poke=0x43000010:{0|2|5|-3} poke=0x43000088:0 poke=0x4300008C:{0|2|5|-3} poke=0x43000104:0 poke=0x43000108:{0|2|5|-3} poke=0x43000180:1
// PON_FIXTURE skelupd: poke=0x43000184:{0|2|5|-3} poke=0x430001FC:2 poke=0x43000200:{0|2|5|-3} poke=0x43000278:3 poke=0x4300027C:{0|2|5|-3} poke=0x430002F4:4
// PON_FIXTURE skelupd: poke=0x430002F8:{0|2|5|-3} poke=0x43000370:5 poke=0x43000374:{0|2|5|-3} poke=0x430003EC:6 poke=0x430003F0:{0|2|5|-3} poke=0x43000468:7
// PON_FIXTURE skelupd: poke=0x4300046C:{0|2|5|-3} poke=0x430004E4:8
// PON_FIXTURE skelupd: poke=0x4F0007D4:{0x41000000|0x41000000|0} poke=0x41000208:{0|0x41100000} poke=0x41100208:0
// PON_FIXTURE skelupd: poke=0x41000038:{0x42000000|0} poke=0x41100038:{0x42100000|0x42000000} poke=0x4200001C:0x42200000 poke=0x4210001C:{0x42300000|0}
// PON_FIXTURE skelupd: poke=0x42200004:{0x0201|0x0100|0} poke=0x42300004:{0x0302|0x0001}
// PON_FIXTURE skelupd: poke=0x4F00094C:{0|2|3} poke=0x4F000950:0x43800000 poke=0x43800000:0x00020004 poke=0x43800004:{0x00020006|0x00010006}
// PON_FIXTURE skelupd: poke=0x43800008:0x00020008 poke=0x4380000C:0x0002000A
// PON_FIXTURE skelupd: poke=0x4BB00070:{0|0|1} poke=0x4BB00074:{0|1|1} poke=0x4BB00078:{0|2|1} poke=0x4BB0007C:{0|3|1} poke=0x4BB00080:{0|4|1} poke=0x4BB00084:{0|5|1} poke=0x4BB00088:{0|0|1}
// PON_FIXTURE skelupd: poke=0x4BB0008C:{0|1|1} poke=0x4BB00090:{0|2|1} poke=0x4BB00094:{0|3|1} poke=0x4BB00098:{0|4|1} poke=0x4BB0009C:{0|5|1} poke=0x4BB000A0:{0|0|1} poke=0x4BB000A4:{0|1|1}
// PON_FIXTURE skelupd: poke=0x4F000520:0x4BB00000 poke=0x4BB00074:{2|0}
// PON_FIXTURE skelupd: poke=0x002EF590:0x4A700000 poke=0x4A7002AC:0x4A710000 poke=0x4A70047C:0x4A720000 poke=0x4A720144:0x4B000000
// PON_FIXTURE skelupd: poke=0x4B000178:{0x4F000100|0x4F000100|0} poke=0x002EEC5C:0x4A200000 poke=0x4A2002B0:{0x3D088889|0x3F800000|0x40A00000}
// PON_FIXTURE skelupd: poke=0x4B60002C:{5|5|0xB7}
// PON_FIXTURE skelupd: poke=0x002EECB0:{0x3F800000|0x3F000000} poke=0x002EF594:0x4A400000 poke=0x4A40016C:{0|0|1} poke=0x4A400170:{0|1|0}
// PON_FIXTURE skelupd: poke=0x4F000838:{-1|0|2|1} poke=0x4F0006F8:{0|0x80|0x20|0x40|0x30|0x50|0x10}
// PON_FIXTURE skelupd: poke=0x4F0006F0:{0|0x00023F1D} poke=0x4F00074C:{0|1} poke=0x4F000708:{0|3} poke=0x003069B8:0x40800000
// PON_FIXTURE skelupd: poke=0x4B400018:0x4B450000 poke=0x4B400020:0x4B460000
// PON_TEST: conv=thiscall args={0|1|1},{0|1|3|-1|5} ret=void use=skelupd seeds=768
// PON_TEST: stub=0x0002E04A:f{1|2} stub=0x00054C97:{0|0|0x4AA00000} stub=0x000FC9BB:{0|0|1}
// PON_TEST: stub=0x00023F1D:f{0|1} execute=0x00056D97,0x00056CDB
PON_FUNC(0x000760AD) void __thiscall SkAI_UpdateSkeleton(SkAI* self, u8 smooth, s32 lod) {
    if (self->model != SK_FIELD(SkModelData*, SK_FIELD(u8*, self->actor->typeInfo, 0x48), 0x40))
        SkAI_InitSkeleton(self);
    s32 rd = SK_FIELD(s32, self, 0x250);
    SK_FIELD(u8, self, 0x5F9) &= 0xBF;
    if (rd >= 0) {
        rd++;
        SK_FIELD(s32, self, 0x250) = rd;
        if ((g_skGameFlags_002EED30 & 1) || self->model == NULL)
            SK_FIELD(s32, self, 0x250) = 0;
    } else if (rd <= -2 && rd >= -100 && !(g_skGameFlags_002EED30 & 1)) {
        SK_FIELD(s32, self, 0x250) = rd - 1;
    }
    if (smooth) {
        g_skSampleTranslation = Sk_PathSpline;
        g_skSampleRotation = Sk_SampleQuatTrack4Smooth;
    } else {
        g_skSampleTranslation = Sk_PathLerp;
        g_skSampleRotation = Sk_SampleQuatTrack4;
    }
    u8* skel = (u8*)self->skeleton;
    u8 cloth = 1;
    if (skel == NULL || !smooth) {
        cloth = 0;
        if (skel != NULL)
            ClampMin3_00056D97(&self->m_608);
    }
    u8* defs = self->m_6EC;
    if (defs == NULL)
        return;
    Mat4* bones = g_skBoneBuffer_003069B8;
    SK_FIELD(u32, self, 0x6F0) = 0;
    s32 count;
    if (smooth) {
        count = SK_FIELD(s32, defs, 4);
        for (SkAnimInst* inst = (SkAnimInst*)self->anim; inst != NULL; inst = SK_FIELD(SkAnimInst*, inst, 0x208)) {
            if (inst->def != NULL && SK_FIELD(u8*, inst->def, 0x1C) != NULL)
                SK_FIELD(u32, self, 0x6F0) |= SK_FIELD(u8, SK_FIELD(u8*, inst->def, 0x1C), 4);
        }
        if (SK_FIELD(void*, self->actor, 0x4DC) != NULL && SK_FIELD(s32, self, 0x84C) >= 3)
            SK_FIELD(u32, self, 0x6F0) |= 4;
        if (cloth)
            SK_FIELD(u32, self, 0x6F0) |= SK_FIELD(u32, self->skeleton, 0xC);
        if (SK_FIELD(u32, self, 0x6F0) == 0) {
            smooth = 0;
            for (s32 k = 0; k < SK_FIELD(s32, self, 0x84C); k++)
                SK_FIELD(s32, self, 0x6F4 + k * 4) = 0;
        } else {
            u32 bit = 1;
            s32 k = 0;
            if (SK_FIELD(s32, self, 0x84C) > 0) {
                do {
                    s16* range = (s16*)(SK_FIELD(u8*, self, 0x850) + k * 4);
                    SK_FIELD(s32, self, 0x6F4 + k * 4) = count - range[0];
                    if (SK_FIELD(u32, self, 0x6F0) & bit)
                        count += ((s16*)(SK_FIELD(u8*, self, 0x850) + k * 4))[1];
                    bit <<= 1;
                    k++;
                } while (k < SK_FIELD(s32, self, 0x84C));
            }
            SK_FIELD(s32, self, 0x6F4 + k * 4) = SK_FIELD(s32, self, 0x6F0 + k * 4);
        }
    } else {
        for (s32 k = 0; k < SK_FIELD(s32, self, 0x84C); k++)
            SK_FIELD(s32, self, 0x6F4 + k * 4) = 0;
        s32 extra = 0;
        for (SkAnimInst* inst = (SkAnimInst*)self->anim; inst != NULL; inst = SK_FIELD(SkAnimInst*, inst, 0x208)) {
            if (inst->def != NULL) {
                s32 v = SK_FIELD(u8, SK_FIELD(u8*, inst->def, 0x1C), 5);
                if (v > extra)
                    extra = v;
            }
        }
        count = SK_FIELD(s32, self->m_6EC, 8) + extra;
        if (extra == 0) {
            s32 c = count;
            u8* rec = self->m_6EC + c * 0x7C + 0x10;
            if (lod < SK_FIELD(s8, rec, 0)) {
                do {
                    rec -= 0x7C;
                    c--;
                } while (lod < SK_FIELD(s8, rec, 0));
                count = c;
            }
        }
    }
    s32 full = count;
    if (cloth)
        count = count - SK_FIELD(s32, self->skeleton, 0);
    SK_FIELD(s32, self, 0x1F8) = count;
    f32 dt = SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0) * g_skTimeScale_002EECB0 * 0.5f;
    void* cam = SK_FIELD(SkCamBlender*, g_skMainViewport_002EF590, 0x2AC)->FindCamera_00054C97(0xC, false, 1.0f);
    if (cam != NULL && SK_FIELD(SkActor*, SK_FIELD(u8*, g_skMainViewport_002EF590, 0x47C), 0x144)->ai == self) {
        SkAI_PoseAimRigFrom(self, bones, (u8*)cam);
        s32 j = SK_FIELD(s32, self->actionTable, 0x74);
        ((u32*)&bones[j])[12] = ((u32*)bones)[12];
        ((u32*)&bones[j])[13] = ((u32*)bones)[13];
        ((u32*)&bones[j])[14] = ((u32*)bones)[14];
    } else if (self->actor->typeInfo->m_2C == 0xB7) {
        SkAI_PoseAimRig(self, bones);
    } else {
        SkAI_BuildPose(self, count, SK_FIELD(u32, self, 0x6F0), bones, 0, 0, dt);
    }
    if (SK_FIELD(s32, g_skDebugSettings_002EF594, 0x16C) != 0 || SK_FIELD(s32, g_skDebugSettings_002EF594, 0x170) != 0) {
        Vec3 p;
        ((u32*)&p)[0] = ((u32*)&self->pos)[0];
        ((u32*)&p)[1] = ((u32*)&self->pos)[1];
        ((u32*)&p)[2] = ((u32*)&self->pos)[2];
        x87 heading = SK_FIELD(f32, self, 0x65C);
        p.y = p.y + 10.0f;
        Vec3 d;
        ((u32*)&d)[0] = ((u32*)self->matrix)[8];
        ((u32*)&d)[1] = ((u32*)self->matrix)[9];
        ((u32*)&d)[2] = ((u32*)self->matrix)[10];
        d.x = d.x * -100.0f;
        d.y = d.y * -100.0f;
        d.z = d.z * -100.0f;
        Vec3 e = d;
        Vec3_RotateYApprox(&e, (f32)heading);
        d.x = p.x + d.x;
        d.y = d.y + p.y;
        d.z = p.z + d.z;
        e.x = e.x + p.x;
        e.y = e.y + p.y;
        e.z = e.z + p.z;
        if (SK_FIELD(s32, g_skDebugSettings_002EF594, 0x16C) != 0)
            Sk_DebugDraw_00023ECD(1, &p, &d, 0, 5.0f);
        if (SK_FIELD(s32, g_skDebugSettings_002EF594, 0x170) != 0)
            Sk_DebugDraw_00023ECD(1, &p, &e, 0, 5.0f);
    }
    if (SK_FIELD(SkCharController*, self->actor, 0x468)->IsRagdollIdle_000FC9BB()) {
        ((u32*)&self->pos)[0] = ((u32*)bones)[12];
        ((u32*)&self->pos)[1] = ((u32*)bones)[13];
        ((u32*)&self->pos)[2] = ((u32*)bones)[14];
    }
    s32 rootBone = SK_FIELD(s32, self, 0x738);
    if (rootBone >= 0) {
        u32 f = SK_FIELD(u32, self, 0x5F8);
        Vec3* last = &SK_FIELD(Vec3, self, 0x73C);
        if (f & 0x80) {
            SK_FIELD(u32, self, 0x5F8) = f & 0xFFFFFF7F;
            ((u32*)last)[0] = ((u32*)&bones[rootBone])[12];
            ((u32*)last)[1] = ((u32*)&bones[rootBone])[13];
            ((u32*)last)[2] = ((u32*)&bones[rootBone])[14];
        } else {
            Vec3 bp;
            ((u32*)&bp)[0] = ((u32*)&bones[rootBone])[12];
            ((u32*)&bp)[1] = ((u32*)&bones[rootBone])[13];
            ((u32*)&bp)[2] = ((u32*)&bones[rootBone])[14];
            f32 dx = bp.x - last->x;
            f32 dy = bp.y - last->y;
            f32 dz = bp.z - last->z;
            const f32* m = self->matrix;
            if (f & 0x20) {
                f32 a = (m[5] * dy + m[6] * dz) + m[4] * dx;
                f32 b = (m[9] * dy + m[10] * dz) + m[8] * dx;
                dx = (m[8] * b + m[4] * a) + m[0] * 0.0f;
                dy = (m[9] * b + m[5] * a) + m[1] * 0.0f;
                dz = (m[10] * b + m[6] * a) + m[2] * 0.0f;
            } else if (f & 0x40) {
                f32 a = (m[1] * dy + m[2] * dz) + m[0] * dx;
                f32 b = (m[5] * dy + m[6] * dz) + m[4] * dx;
                dx = (m[4] * b + a * m[0]) + m[8] * 0.0f;
                dy = (m[5] * b + m[1] * a) + m[9] * 0.0f;
                dz = (m[6] * b + m[2] * a) + m[10] * 0.0f;
            }
            self->pos.x = self->pos.x - dx;
            self->pos.z = self->pos.z - dz;
            self->target.x = self->target.x - dx;
            self->target.z = self->target.z - dz;
            if (f & 0x10) {
                self->pos.y = self->pos.y - dy;
                self->target.y = self->target.y - dy;
            }
        }
    } else {
        SK_FIELD(u8, self, 0x5F8) |= 0x80;
    }
    SkAnimInst* cur = (SkAnimInst*)self->anim;
    if (cur == NULL || SK_FIELD(void*, cur, 0x3C) == NULL || SK_FIELD(void*, cur, 0x60) == NULL)
        SK_FIELD(f32, self, 0x82C) = -10000.0f;
    Vec3 v;
    v.x = bones[0].m[12] - SK_FIELD(f32, self, 0x754);
    v.y = bones[0].m[13] - SK_FIELD(f32, self, 0x758);
    v.z = bones[0].m[14] - SK_FIELD(f32, self, 0x75C);
    f32 inv = (f32)((x87)1.0f / ((x87)g_skTimeScale_002EECB0 / Sk_FrameStep(self)));
    SK_FIELD(f32, self, 0x220) = v.x * inv;
    SK_FIELD(f32, self, 0x224) = v.y * inv;
    SK_FIELD(f32, self, 0x228) = v.z * inv;
    for (s32 k = 0; k < 14; k++) {
        s32 b = SK_FIELD(s32, self->actionTable, 0x70 + k * 4);
        u32* dst = &SK_FIELD(u32, self, 0x754 + k * 12);
        dst[0] = ((u32*)&bones[b])[12];
        dst[1] = ((u32*)&bones[b])[13];
        dst[2] = ((u32*)&bones[b])[14];
    }
    Quat q;
    Quat_FromMat4(&q, &bones[SK_FIELD(s32, self->actionTable, 0x70)]);
    SkMat3_FromQuat((SkMat3*)((u8*)self + 0x800), &q);
    Mat4_Assign_00056CDB((Mat4*)self, (const Mat4*)self->matrix);
    SK_FIELD(f32, self, 0x30) = SK_FIELD(f32, self, 0x30) - g_skRagdollShift.x;
    SK_FIELD(f32, self, 0x34) = SK_FIELD(f32, self, 0x34) - g_skRagdollShift.y;
    SK_FIELD(f32, self, 0x38) = SK_FIELD(f32, self, 0x38) - g_skRagdollShift.z;
    x87 (*callback)(s32, SkAI*, Mat4*) = (x87(*)(s32, SkAI*, Mat4*))self->m_5F0;
    if (callback != NULL)
        callback(1, self, bones);
    if (cloth) {
        if (SK_FIELD(s32, self, 0x64C) != 0 || self->m_608 != 0) {
            if (dt > 2.4f)
                dt = 2.4f;
            Sk_ClothStep_00057F17(SK_FIELD(void*, self, 0x600), SK_FIELD(void*, self, 0x604), self->skeleton,
                                  &self->m_608, dt, (Mat4*)((u8*)self + 0x60C), bones, self->m_6EC, self->model,
                                  &SK_FIELD(f32, self, 0x1E8), &SK_FIELD(f32, self, 0x1EC), &SK_FIELD(f32, self, 0x1F0));
            SK_FIELD(s32, self, 0x64C) = 0;
        }
        Sk_BuildBoneMatrices_00057A47(SK_FIELD(void*, self, 0x600), self->skeleton, &bones[count], self->m_6EC, self->model);
    }
    {
        s32 seg = -1;
        s32 shift = 0;
        u32 bit = 1;
        s32 limit = SK_FIELD(s32, self->m_6EC, 4);
        for (s32 i = 0; i < full; i++) {
            if (i >= limit) {
                for (;;) {
                    if (!smooth)
                        goto copy;
                    if (seg == SK_FIELD(s32, self->m_6EC, 0xC) - 1) {
                        limit = full;
                        shift = count - SK_FIELD(s32, self->m_6EC, 0);
                        break;
                    }
                    seg++;
                    s32 n = ((s16*)(SK_FIELD(u8*, self, 0x850) + seg * 4))[1];
                    if (SK_FIELD(u32, self, 0x6F0) & bit)
                        limit += n;
                    else
                        shift -= n;
                    bit <<= 1;
                    if (!(i >= limit))
                        break;
                }
            }
            s32 b = i - shift;
            f32* M = bones[i].m;
            const f32* ib;
            if (self->model != NULL)
                ib = (const f32*)(SK_FIELD(u8*, self->model, 0x18) + b * 36);
            else
                ib = (const f32*)(self->m_6EC + b * 0x7C + 0x24);
            f32 r00 = (ib[6] * M[8] + M[0] * ib[0]) + ib[3] * M[4];
            f32 r01 = (ib[6] * M[9] + ib[3] * M[5]) + M[1] * ib[0];
            f32 r02 = (ib[6] * M[10] + ib[3] * M[6]) + M[2] * ib[0];
            f32 r10 = (M[8] * ib[7] + M[4] * ib[4]) + M[0] * ib[1];
            f32 r11 = (M[9] * ib[7] + M[5] * ib[4]) + M[1] * ib[1];
            f32 r12 = (M[10] * ib[7] + M[6] * ib[4]) + M[2] * ib[1];
            f32 r20 = (M[8] * ib[8] + M[4] * ib[5]) + M[0] * ib[2];
            f32 r21 = (M[9] * ib[8] + M[5] * ib[5]) + M[1] * ib[2];
            f32 r22 = (M[10] * ib[8] + M[6] * ib[5]) + M[2] * ib[2];
            M[0] = r00;
            M[1] = r01;
            M[2] = r02;
            M[4] = r10;
            M[5] = r11;
            M[6] = r12;
            M[8] = r20;
            M[9] = r21;
            M[10] = r22;
            const f32* off = (const f32*)(SK_FIELD(u8*, self->model, 0x20) + b * 12);
            M[12] = M[12] - ((off[2] * r20 + off[1] * r10) + off[0] * r00);
            M[13] = M[13] - ((off[2] * r21 + off[1] * r11) + off[0] * r01);
            M[14] = M[14] - ((off[2] * r22 + off[1] * r12) + off[0] * r02);
        }
    }
copy:
    {
        SkActor* actor = self->actor;
        u8 ortho = ((SK_FIELD(u32, actor, 0x14C) ^ SK_FIELD(u32, actor, 0x94)) & 0x3FF) == 0;
        if (count < SK_FIELD(s32, self->m_6EC, 4)) {
            for (s32 j = count; j < SK_FIELD(s32, self->m_6EC, 4); j++)
                memcpy((void*)&bones[j], &bones[SK_FIELD(s16, self->m_6EC + j * 0x7C, 0x88)], 0x40);
            if (ortho) {
                for (s32 j = count; j < SK_FIELD(s32, self->m_6EC, 4); j++)
                    bones[j].Orthonormalize();
            }
        }
        memcpy(SK_FIELD(void*, self, 0x7FC), bones, SK_FIELD(s32, self->m_6EC, 4) << 6);
        if (ortho) {
            for (s32 j = 0; j < SK_FIELD(s32, self->m_6EC, 4); j++)
                SK_FIELD(Mat4*, self, 0x7FC)->Orthonormalize();   // the same matrix each time
        }
    }
}

// Fixture "startanim": the recycle list (0x002FBD9C), this AI's instance list,
// the action 0x42800000 and other instances 0x41100000/0x41200000.
// PON_FIXTURE startanim: poke=0x002FBD9C:{0|0x41000000} poke=0x002FBDA0:{0x41000000|0x41300000} poke=0x002FBDA4:{1|3}
// PON_FIXTURE startanim: poke=0x41000208:{0|0x41300000} poke=0x4100020C:{0|0|0x41500000} poke=0x4130020C:0x41000000
// PON_FIXTURE startanim: poke=0x4F0007D4:{0x41100000|0x41100000|0} poke=0x4F0007D8:{0x41200000|0x41100000|0} poke=0x00000208:0
// PON_FIXTURE startanim: poke=0x41100038:{0|0x42000000|0x42000000} poke=0x41100208:{0|0x41200000|0x41200000}
// PON_FIXTURE startanim: poke=0x4110020C:0 poke=0x41200038:{0x42100000|0|0x42100000} poke=0x41200208:0
// PON_FIXTURE startanim: poke=0x4120020C:0x41100000 poke=0x42800024:{1|4|1|0} poke=0x4280002A:{0|1|0x04|0x0100}
// PON_FIXTURE startanim: poke=0x4200001C:0x42200000 poke=0x4210001C:0x42300000 poke=0x42200008:{1|2|8|3}
// PON_FIXTURE startanim: poke=0x42300008:{1|2|4} poke=0x4200002C:{0x00050000|0x00010000} poke=0x4210002C:0x00030000
// PON_FIXTURE startanim: poke=0x41100064:{0|8|8} poke=0x41200064:{8|0} poke=0x41100054:{0|0x40C00000|0x40000000}
// PON_FIXTURE startanim: poke=0x41200054:{0x40000000|0x40C00000} poke=0x41100034:{0x42900000|0x42A00000}
// PON_FIXTURE startanim: poke=0x41200034:{0x42A00000|0x42900000} poke=0x4290002A:{0|1|0x10} poke=0x42A0002A:{1|0x08|0}
// PON_FIXTURE startanim: poke=0x41100050:{0|0xBF800000|0xBE800000|0x3F800000} poke=0x41200050:{0xBF000000|0}
// PON_FIXTURE startanim: poke=0x4F000768:{0|0x4C000000} poke=0x002EEC5C:0x4A200000 poke=0x4A2002B0:{0x3D088889|0x3F800000}
// PON_TEST: conv=thiscall args=0x42800000,{0|1|-1},{0|1|1} ret=ptr use=startanim seeds=512
// PON_TEST: stub=0x0002E04A:f{1|2} stub=0x00046D5B:{0x41400000} stub=0x000711A9:{0}
// PON_TEST: out=0x000711A9:ecx@0x38:{0|0x42000000|0x42100000} out=0x000711A9:ecx@0x3C:{0|0x42400000}
// PON_TEST: out=0x000711A9:ecx@0x40:{0x3F800000|0x40000000} poke=0x42400000:{0|0|5} poke=0x4240000C:{0|1}
PON_FUNC(0x00076DD4) SkAnimInst* __thiscall SkAI_StartAnim(SkAI* self, u8* action, s32 variant, u8 front) {
    SK_FIELD(u8, self, 0x5E3) |= 4;
    SkCacheNode* node = g_skCacheFirst;
    if (node != NULL) {
        if (node->next != NULL)
            node->next->prev = node->prev;
        else
            g_skCacheLast = node->prev;
        if (node->prev != NULL)
            node->prev->next = node->next;
        else
            g_skCacheFirst = node->next;
        g_skCacheCount--;
    } else {
        Sk_SetThreadHeap_0004655D(0, 0);
        node = (SkCacheNode*)operator new(0x224, SKELETON_CPP, 0x22DF);
        Sk_SetThreadHeap_0004655D(-1, 1);
        SkLabel_00023ECD(node, "AP_ActionPlr");
    }
    SkAnimInst* inst = (SkAnimInst*)node;
    memset((u8*)inst + 0x70, 0, 0x66 * 4);
    SK_FIELD(u32, inst, 0x64) &= 0xFFFFFFF6;
    SK_FIELD(u32, inst, 0x2C) = 0;
    u32 f64 = SK_FIELD(u32, inst, 0x64);
    SK_FIELD(f32, inst, 4) = 0.0f;
    SK_FIELD(f32, inst, 8) = 0.0f;
    SK_FIELD(f32, inst, 0xC) = 0.0f;
    SK_FIELD(f32, inst, 0x10) = 0.0f;
    SK_FIELD(f32, inst, 0x14) = 0.0f;
    SK_FIELD(f32, inst, 0x18) = 0.0f;
    SK_FIELD(f32, inst, 0x1C) = 0.0f;
    SK_FIELD(f32, inst, 0x20) = 0.0f;
    SK_FIELD(f32, inst, 0x28) = 0.0f;
    inst->owner = self;
    SkAnimInst* a = (SkAnimInst*)self->anim;
    while (a != NULL && a->def == NULL)
        a = SK_FIELD(SkAnimInst*, a, 0x208);
    if (a == NULL) {
        SK_FIELD(f32, inst, 0x4C) = 1.0f;
        SK_FIELD(f32, inst, 0x48) = 1.0f;
        SK_FIELD(f32, inst, 0x50) = 0.0f;
    } else {
        SK_FIELD(f32, inst, 0x4C) = 0.0f;
        SK_FIELD(f32, inst, 0x48) = 0.0f;
        u8 frames = action[0x24];
        if (frames != 1)
            SK_FIELD(f32, inst, 0x50) = 1.0f / (f32)frames;
        else
            SK_FIELD(f32, inst, 0x50) = (f32)((x87)1.0f / Sk_FrameStep(self));
    }
    SK_FIELD(u8*, inst, 0x34) = action;
    SK_FIELD(u32, inst, 0x44) = 0x1000000;
    inst->frame = 0.0f;
    SK_FIELD(f32, inst, 0x5C) = 0.0f;
    SK_FIELD(u32, inst, 0x64) = f64 & 0xFFFFFFF9;
    SK_FIELD(void*, inst, 0x60) = NULL;
    SK_FIELD(f32, inst, 0x214) = 0.0f;
    SK_FIELD(f32, inst, 0x218) = 0.0f;
    SK_FIELD(f32, inst, 0x220) = 0.0f;
    SK_FIELD(f32, inst, 0x21C) = 0.0f;
    SK_FIELD(s32, self, 0x6DC)++;
    SkCacheNode* in = (SkCacheNode*)inst;
    if (front) {
        if (self->anim != NULL)
            SkAnimInst_CommitRootMotion((SkAnimInst*)self->anim, 0);
        SkAI_PrepareAction(self, inst, 0);
        in->prev = NULL;
        in->next = SK_FIELD(SkCacheNode*, self, 0x6D4);
        if (SK_FIELD(SkCacheNode*, self, 0x6D4) != NULL)
            SK_FIELD(SkCacheNode*, self, 0x6D4)->prev = in;
        else
            SK_FIELD(SkCacheNode*, self, 0x6D8) = in;
        SK_FIELD(SkCacheNode*, self, 0x6D4) = in;
    } else {
        in->prev = SK_FIELD(SkCacheNode*, self, 0x6D8);
        in->next = NULL;
        if (SK_FIELD(SkCacheNode*, self, 0x6D8) != NULL)
            SK_FIELD(SkCacheNode*, self, 0x6D8)->next = in;
        else
            SK_FIELD(SkCacheNode*, self, 0x6D4) = in;
        SK_FIELD(SkCacheNode*, self, 0x6D8) = in;
    }
    SK_FIELD(s32, inst, 0x24) = 0;
    SkAnimInst_Restart(inst, variant);
    x87 left = (x87)9.999999747378752e-05f - Sk_FrameStep(self) * (x87)SK_FIELD(f32, inst, 0x40);
    inst->frame = (f32)left;
    SK_FIELD(f32, inst, 0x58) = (f32)(left - (x87)1.0f);
    if (front) {
        u8* slot = SK_FIELD(u8*, inst, 0x3C);
        if (slot != NULL && SK_FIELD(s32, slot, 0xC) == 0) {
            SK_FIELD(SkAI*, self, 0x668) = NULL;
            SK_FIELD(SkAI*, self, 0x66C) = NULL;
        } else if (SK_FIELD(SkAI*, self, 0x668) == NULL) {
            SK_FIELD(SkAI*, self, 0x668) = NULL;
            SK_FIELD(SkAI*, self, 0x66C) = NULL;
        }
    }
    u8* def = inst->def;
    if (def == NULL && !(SK_FIELD(u8, inst, 0x64) & 1))
        return inst;
    s32 mask = SK_FIELD(s16, SK_FIELD(u8*, def, 0x1C), 8);
    if (mask == 8)
        mask = 0;
    SkAnimInst* o = SK_FIELD(SkAnimInst*, self->anim, 0x208);
    u8 first = 1;
    for (; o != NULL; o = SK_FIELD(SkAnimInst*, o, 0x208)) {
        if (o == inst)
            continue;
        u8* od = o->def;
        if (od == NULL) {
            SK_FIELD(f32, o, 0x50) = -1.0f;
            SK_FIELD(f32, o, 0x48) = 0.0f;
            SK_FIELD(f32, o, 0x4C) = 0.0f;
            continue;
        }
        if ((front && first) || (SK_FIELD(s16, SK_FIELD(u8*, od, 0x1C), 8) & mask) ||
            (front && (SK_FIELD(u8, SK_FIELD(u8*, o, 0x34), 0x2A) & 1))) {
            if ((SK_FIELD(u8, o, 0x64) & 8) && !(o->frame > (f32)SK_FIELD(s16, od, 0x2E))) {
                // not yet at its end
            } else if (!(SK_FIELD(u8, SK_FIELD(u8*, o, 0x34), 0x2A) & 0x1C)) {
                f32 r = -1.0f / (f32)SK_FIELD(u8, SK_FIELD(u8*, inst, 0x34), 0x24);
                if (r == -1.0f) {
                    SK_FIELD(f32, o, 0x50) = -1.0f;
                    SK_FIELD(f32, o, 0x48) = 0.0f;
                    SK_FIELD(f32, o, 0x4C) = 0.0f;
                } else if (SK_FIELD(f32, o, 0x50) >= r) {
                    SK_FIELD(f32, o, 0x50) = r;
                }
            }
        }
        first = 0;
    }
    return inst;
}

// PON_TEST: conv=thiscall args={0|1} ret=void seeds=128 stub=0x00070A4C:{0} stub=0x00071332:{0}
// PON_TEST: poke=0x4F0007D4:{0|0x41000000|0x41000000} poke=0x41000208:{0|0x41100000} poke=0x41100208:{0|0x41200000}
// PON_TEST: poke=0x41200208:0 poke=0x41000064:{0|8} poke=0x41100064:{8|0} poke=0x41200064:{0|8}
PON_FUNC(0x00077168) void __thiscall SkAI_ResetState(SkAI* self, u8 keep) {
    SK_FIELD(s32, self, 0x5D0) = -1;
    SK_FIELD(SkAI*, self, 0x670) = NULL;
    SK_FIELD(s32, self, 0x1C8) = 0;
    SK_FIELD(f32, self, 0x1CC) = 0.0f;
    SK_FIELD(f32, self, 0x698) = -1.0f;
    SK_FIELD(f32, self, 0x1D4) = 0.0f;
    SK_FIELD(f32, self, 0x1D8) = 0.0f;
    SK_FIELD(f32, self, 0x1DC) = 0.0f;
    SK_FIELD(u8, self, 0x5F9) |= 0x40;
    for (s32 k = 0; k < 2; k++) {
        f32* leg = &SK_FIELD(f32, self, 0x38C + k * 0x30);
        for (s32 j = 0; j < 12; j++)
            leg[j] = 0.0f;
    }
    self->flags5D4 &= 0xFE540201;
    SK_FIELD(u8, self, 0x5D9) &= 0xF8;
    SK_FIELD(f32, self, 0x65C) = 0.0f;
    self->m_694 = 0;
    SK_FIELD(f32, self, 0x1E0) = 1000.0f;
    SK_FIELD(f32, self, 0x1E4) = 1000.0f;
    SkAI_ApplyRootMotion(self);
    Vec3 p;
    ((u32*)&p)[0] = ((u32*)&self->pos)[0];
    ((u32*)&p)[1] = ((u32*)&self->pos)[1];
    ((u32*)&p)[2] = ((u32*)&self->pos)[2];
    SkAnimInst* a = (SkAnimInst*)self->anim;
    SkAnimInst* next = a != NULL ? SK_FIELD(SkAnimInst*, a, 0x208) : NULL;
    while (a != NULL) {
        if (!keep || !(SK_FIELD(u8, a, 0x64) & 8))
            SkAI_StopAnim(self, a);
        a = next;
        next = next != NULL ? SK_FIELD(SkAnimInst*, next, 0x208) : NULL;
    }
    self->target.x = p.x;
    self->target.y = p.y;
    self->target.z = p.z;
    self->pos.x = p.x;
    self->pos.y = p.y;
    self->pos.z = p.z;
}

// PON_TEST: conv=thiscall args={0|1} ret=void seeds=32 poke=0x4F000780:{0|0x4C000000} poke=0x4F000784:{0|0x4C100000}
// PON_TEST: stub=0x0006D51F:{0} stub=0x00077168:{0}
PON_FUNC(0x000772C9) void __thiscall SkAI_ResetUnchained(SkAI* self, u8 keep) {
    if (self->chainNext != NULL)
        SkAI_Unchain(self);
    if (self->chainParent != NULL)
        SkAI_Unchain(self->chainParent);
    SkAI_ResetState(self, keep);
}

// The NP3 sound engine (0x002EA6D8, MoviePlayer.cpp's view): stop a sound and
// release it; created on first use by 0x00022E10.
struct SkNP3 {
    s32 Fn_000CB2B9(s32 id, s32 sub, s32 a3, s32 a4, s32 a5);
    s32 Fn_000CABF9(s32 id, s32 sub);
    // CNP3::play / setPosition / setMinMaxDistanceMultiplier (NP3.h).
    s32 Play_000CB7B3(u16 soundId, s32 type, void* callback, SkAI* user1, SkAnimInst* user2, s32* outHandle);
    s32 SetPosition_000CAF7C(s32 handle, s32 type, f32 x, f32 y, f32 z);
    s32 SetMinMaxDistanceMultiplier_000CB0B7(s32 handle, s32 type, f32 multiplier);
};
PON_REF(0x000CB7B3, &SkNP3::Play_000CB7B3);
PON_REF(0x000CAF7C, &SkNP3::SetPosition_000CAF7C);
PON_REF(0x000CB0B7, &SkNP3::SetMinMaxDistanceMultiplier_000CB0B7);
PON_REF(0x000CB2B9, &SkNP3::Fn_000CB2B9);
PON_REF(0x000CABF9, &SkNP3::Fn_000CABF9);
extern SkNP3* g_skNP3_002EA6D8;
PON_REF(0x002EA6D8, &g_skNP3_002EA6D8);
bool SkNP3_Ensure_00022E10();
PON_REF(0x00022E10, &SkNP3_Ensure_00022E10);

// PON_TEST: conv=thiscall args={0|1|3|6|7} ret=void seeds=128 poke=0x002EA6D8:0x4A800000
// PON_TEST: poke=0x4F0004EC:{0x0001FFFF|0x00020005} poke=0x4F0004F0:{0x00010003|0xFFFF} poke=0x4F0004F4:{0x00020004|0xFFFF}
// PON_TEST: poke=0x4F0004F8:{0x0001FFFF|0x00010006} poke=0x4F0004FC:{0x00030007|0xFFFF} poke=0x4F000500:{0xFFFF|0x00010008}
// PON_TEST: poke=0x4F000504:{0x00020009|0xFFFF} poke=0x4F000508:{0x0003000A|0xFFFF}
PON_FUNC(0x000772F8) void __thiscall SkAI_StopSound(SkAI* self, u32 index) {
    u16* e = &SK_FIELD(u16, self, 0x3EC + index * 4);
    if (e[0] != 0xFFFF) {
        u32 id = e[0];
        if (id != 0xFFFFFFFF) {
            u32 sub = e[1];
            SkNP3_Ensure_00022E10();
            g_skNP3_002EA6D8->Fn_000CB2B9(id, sub, 0, 0, 0);
        }
    }
    for (; index < 7; index++, e += 2) {
        u32 v = *(u32*)(e + 2);
        *(u32*)e = v;
        if ((u16)v == 0xFFFF)
            break;
    }
    if (index == 7)
        SK_FIELD(u32, self, 0x408) = 0xFFFF;
}

// PON_TEST: conv=thiscall ret=void seeds=128 poke=0x002EA6D8:0x4A800000
// PON_TEST: poke=0x4F0004EC:{0x0001FFFF|0x00020005} poke=0x4F0004F0:{0x00010003|0xFFFF} poke=0x4F0004F4:{0x00020004|0xFFFF}
// PON_TEST: poke=0x4F0004F8:{0x0001FFFF|0x00010006} poke=0x4F0004FC:{0x00030007|0xFFFF} poke=0x4F000500:{0xFFFF|0x00010008}
// PON_TEST: poke=0x4F000504:{0x00020009|0xFFFF} poke=0x4F000508:{0x0003000A|0xFFFF}
PON_FUNC(0x0007736C) void __thiscall SkAI_StopAllSounds(SkAI* self) {
    SkNP3_Ensure_00022E10();
    SkNP3* np3 = g_skNP3_002EA6D8;
    u16* e = &SK_FIELD(u16, self, 0x3EC);
    for (s32 k = 8; k != 0; k--, e += 2) {
        if (e[0] == 0xFFFF)
            continue;
        u32 id = e[0];
        if (id == 0xFFFFFFFF)
            continue;
        u32 sub = e[1];
        np3->Fn_000CB2B9(id, sub, 0, 0, 0);
        np3->Fn_000CABF9(id, sub);
        *(u32*)e = 0xFFFF;
    }
}

// FightAI.h's FightActorAI::CreateFightAI ("NEWFightAI") on this AI.
struct SkFightActorAI {
    void CreateFightAI_00062925();
};
PON_REF(0x00062925, &SkFightActorAI::CreateFightAI_00062925);
// The MSVC array constructor helper and the element constructor it is given.
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
void SkHkVector4_Construct_000FA33B();
PON_REF(0x000FA33B, &SkHkVector4_Construct_000FA33B);

// PON_TEST: conv=thiscall ret=void seeds=256 poke=0x4F0006B8:{0|0x4B400000|0x4B400000} poke=0x4B40001C:0x4B500000
// PON_TEST: poke=0x4B40003C:{0|0x4B800000|0x4B800000} poke=0x4B800000:{2|5} poke=0x4B800014:0x4B810000 poke=0x4B810008:{1|3}
// PON_TEST: poke=0x4F000700:{0|0x41700000} poke=0x4F000704:{0|0x41710000} poke=0x4F0007EC:{0|0x43000000}
// PON_TEST: poke=0x4300004C:0x3F800000 poke=0x4F000520:0x4BB00000 poke=0x4BB00070:{0|1} poke=0x4BB00074:{2|0}
// PON_TEST: poke=0x4BB00078:1 poke=0x4BB0007C:0 poke=0x4BB00080:{3|1} poke=0x4BB00084:0 poke=0x4BB00088:2 poke=0x4BB0008C:1
// PON_TEST: poke=0x4BB00090:0 poke=0x4BB00094:{1|2} poke=0x4BB00098:0 poke=0x4BB0009C:1 poke=0x4BB000A0:2 poke=0x4BB000A4:0
// PON_TEST: poke=0x4B400020:0x4B900000 poke=0x4F0007D4:{0|0x41000000} poke=0x41000208:0 poke=0x4100020C:0
// PON_TEST: poke=0x4F0007D8:{0|0x41000000} poke=0x002FBDA4:{3|30} poke=0x002FBD9C:0
// PON_TEST: out=0x00071332:ecx@0x6D4:{0} stub=0x00046D5B:{0x41800000|0}
PON_FUNC(0x000773CD) void __thiscall SkAI_Reinit(SkAI* self) {
    SK_FIELD(f32, self, 0x85C) = 0.0f;
    SK_FIELD(f32, self, 0x858) = 0.0f;
    SK_FIELD(f32, self, 0x860) = 0.0f;
    SK_FIELD(f32, self, 0x368) = 0.0f;
    SK_FIELD(f32, self, 0x36C) = 0.0f;
    SK_FIELD(f32, self, 0x370) = 0.0f;
    SK_FIELD(u32, self, 0x5F8) = (SK_FIELD(u32, self, 0x5F8) & 0xFFFF7FFF) | 0x404;
    static const u16 kLimits[14] = {0x294, 0x290, 0x264, 0x260, 0x268, 0x26C, 0x270,
                                    0x274, 0x27C, 0x278, 0x280, 0x284, 0x288, 0x28C};
    for (s32 k = 0; k < 14; k++)
        SK_FIELD(f32, self, kLimits[k]) = 1000.0f;
    SK_FIELD(s32, self, 0x6E0) = 0;
    SK_FIELD(s32, self, 0x6E4) = 0;
    SK_FIELD(s32, self, 0x414) = 0;
    SK_FIELD(f32, self, 0x418) = 0.0f;
    SK_FIELD(f32, self, 0x1D0) = 0.0f;
    SK_FIELD(s32, self, 0x250) = -1;
    SK_FIELD(f32, self, 0x298) = 0.0f;
    SK_FIELD(s32, self, 0x1F4) = 0;
    SK_FIELD(f32, self, 0x100) = 0.0f;
    SK_FIELD(f32, self, 0x104) = 0.0f;
    SK_FIELD(f32, self, 0x108) = 0.0f;
    SK_FIELD(f32, self, 0x10C) = 1.0f;
    SK_FIELD(f32, self, 0x854) = 1.0f;
    SK_FIELD(s32, self, 0x194) = -1;
    SK_FIELD(s32, self, 0x190) = -1;
    SK_FIELD(void*, self, 0x19C) = NULL;
    SK_FIELD(void*, self, 0x198) = NULL;
    SK_FIELD(f32, self, 0x1A0) = 1.0f;
    SK_FIELD(f32, self, 0x1A4) = 0.0f;
    Mat4_SetIdentity_00068257((Mat4*)((u8*)self + 0x110));
    SK_FIELD(u8, self, 0x5F9) |= 1;
    SK_FIELD(f32, self, 0x1B8) = 1.0f;
    SK_FIELD(s32, self, 0x1AC) = -1;
    SK_FIELD(s32, self, 0x1A8) = -1;
    SK_FIELD(void*, self, 0x1B4) = NULL;
    SK_FIELD(void*, self, 0x1B0) = NULL;
    SK_FIELD(f32, self, 0x1BC) = 0.0f;
    Mat4_SetIdentity_00068257((Mat4*)((u8*)self + 0x150));
    SK_FIELD(f32, self, 0x24C) = 1000.0f;
    SK_FIELD(f32, self, 0x244) = 1.0f;
    SK_FIELD(f32, self, 0x248) = 0.1f;
    SK_FIELD(f32, self, 0x1E4) = 0.0f;
    SK_FIELD(f32, self, 0x1E0) = 0.0f;
    SK_FIELD(f32, self, 0x1E8) = 0.0f;
    SK_FIELD(f32, self, 0x1EC) = 0.0f;
    SK_FIELD(f32, self, 0x1F0) = 0.0f;
    SK_FIELD(f32, self, 0x65C) = 0.0f;
    SK_FIELD(s32, self, 0x64C) = 1;
    u32 flags = SK_FIELD(u32, self, 0x5F8);
    SK_FIELD(s32, self, 0x1F8) = 0;
    SK_FIELD(f32, self, 0x230) = 0.7f;
    SK_FIELD(u32, self, 0x5F8) = (flags & 0xFFFDFFFF) | 0x200;
    for (s32 k = 0; k < 3; k++) {
        SK_FIELD(f32, self, 0x1FC + k * 4) = 0.0f;
        SK_FIELD(f32, self, 0x220 + k * 4) = 0.0f;
        SK_FIELD(f32, self, 0x208 + k * 4) = 0.0f;
    }
    SK_FIELD(u8, self, 0x5FA) &= 0xFE;
    SK_FIELD(f32, self, 0x2C0) = 0.0f;
    SK_FIELD(f32, self, 0x364) = 0.0f;
    SK_FIELD(s32, self, 0x824) = 0;
    SK_FIELD(f32, self, 0x360) = 0.0f;
    SK_FIELD(s32, self, 0x410) = 0;
    SK_FIELD(f32, self, 0x2BC) = 0.0f;
    SK_FIELD(s32, self, 0x22C) = 0;
    SK_FIELD(f32, self, 0x2B4) = 0.0f;
    SK_FIELD(f32, self, 0x2B8) = 0.0f;
    ((SkFightActorAI*)self)->CreateFightAI_00062925();
    SK_FIELD(s32, self, 0x6E8) = 0;
    SK_FIELD(f32, self, 0x654) = 0.0f;
    SK_FIELD(s32, self, 0x658) = 0;
    SK_FIELD(s32, self, 0x650) = 0;
    SK_FIELD(s32, self, 0x2A4) = 0;
    SK_FIELD(s32, self, 0x29C) = 0;
    SK_FIELD(s32, self, 0x2A0) = 0;
    SK_FIELD(f32, self, 0x2A8) = 10000.0f;
    SK_FIELD(f32, self, 0x2AC) = 10000.0f;
    SK_FIELD(f32, self, 0x2B0) = 10000.0f;
    while (self->anim != NULL)
        SkAI_StopAnim(self, (SkAnimInst*)self->anim);
    self->target.x = 0.0f;
    self->target.y = 0.0f;
    self->target.z = 0.0f;
    Mat4_SetIdentity_00068257((Mat4*)self->matrix);
    SK_FIELD(u32, self, 0x5F8) &= 0xFFFBFFF7;
    SK_FIELD(f32, self, 0x5C4) = 0.0f;
    SK_FIELD(f32, self, 0x69C) = 0.0f;
    SK_FIELD(f32, self, 0x6A8) = 0.0f;
    SK_FIELD(f32, self, 0x6A0) = 0.0f;
    SK_FIELD(f32, self, 0x6A4) = 0.0f;
    self->m_694 = 0;
    SK_FIELD(s32, self, 0x690) = 0;
    SK_FIELD(f32, self, 0x6AC) = -1.0f;
    static const u16 kLinks[9] = {0x660, 0x664, 0x668, 0x66C, 0x68C, 0x674, 0x680, 0x684, 0x688};
    for (s32 k = 0; k < 9; k++)
        SK_FIELD(s32, self, kLinks[k]) = 0;
    self->flags5D8 = 0;
    SK_FIELD(u32, self, 0x5DC) = 0;
    self->flags5D4 = 0;
    Mat4_SetIdentity_00068257((Mat4*)self->matrix);
    self->target.x = 0.0f;
    self->target.y = 0.0f;
    self->target.z = 0.0f;
    SK_FIELD(f32, self, 0x234) = 0.0f;
    if (self->model != NULL)
        SK_FIELD(u32, self, 0x234) = SK_FIELD(u32, self->model->m_1C, 4);
    else if (self->m_6EC != NULL)
        SK_FIELD(u32, self, 0x234) = SK_FIELD(u32, self->m_6EC, 0x4C);
    SK_FIELD(u32, self, 0x748) = ((u32*)&self->target)[0];
    SK_FIELD(u32, self, 0x74C) = ((u32*)&self->target)[1];
    SK_FIELD(u32, self, 0x750) = ((u32*)&self->target)[2];
    Mat4_Assign_00056CDB((Mat4*)self, (const Mat4*)self->matrix);
    SK_FIELD(f32, self, 0x82C) = -10000.0f;
    Mat4_SetIdentity_00068257((Mat4*)((u8*)self + 0x80));
    Mat4_SetIdentity_00068257((Mat4*)((u8*)self + 0xC0));
    SK_FIELD(f32, self, 0x1C0) = 0.0f;
    SK_FIELD(f32, self, 0x1C4) = 0.0f;
    for (s32 i = 0; i < 14; i++) {
        Vec3* p = &SK_FIELD(Vec3, self, 0x754 + i * 12);
        ((u32*)p)[0] = ((u32*)&self->pos)[0];
        ((u32*)p)[1] = ((u32*)&self->pos)[1];
        ((u32*)p)[2] = ((u32*)&self->pos)[2];
        u8* records = self->m_6EC;
        if (records == NULL)
            continue;
        s32 id = SK_FIELD(s32, self->actionTable, 0x70 + i * 4);
        f32 h;
        if (self->model == NULL)
            h = SK_FIELD(f32, records, id * 0x7C + 0x1C);
        else
            h = SK_FIELD(f32, SK_FIELD(u8*, self->model, 0x20), id * 12 + 4);
        p->y = h + p->y;
    }
    SkMat3_SetIdentity((SkMat3*)((u8*)self + 0x800));
    SK_FIELD(s32, self, 0x738) = -1;
    SK_FIELD(u8, self, 0x5F8) |= 0x80;
    SK_FIELD(u32, self, 0x5E0) = 0;
    SK_FIELD(f32, self, 0x5E4) = 0.0f;
    SK_FIELD(f32, self, 0x6C4) = 0.0f;
    SK_FIELD(f32, self, 0x6C8) = 0.0f;
    SK_FIELD(f32, self, 0x6CC) = 0.0f;
    SK_FIELD(f32, self, 0x6D0) = 0.0f;
    SkAI_Reset(self);
    SK_FIELD(f32, self, 0x2E8) = 42.5f;
    for (s32 k = 0; k < 3; k++) {
        Vec3* v = &SK_FIELD(Vec3, self, 0x2C4 + k * 12);
        v->x = 0.0f;
        v->y = SK_FIELD(f32, self, 0x2E8);
        v->z = 0.0f;
    }
    SK_FIELD(s32, self, 0x380) = 1;
    SK_FIELD(s32, self, 0x868) = -1;
    SK_FIELD(f32, self, 0x86C) = 0.0f;
    SK_FIELD(f32, self, 0x870) = 0.0f;
    SK_FIELD(s32, self, 0x874) = -1;
    SK_FIELD(f32, self, 0x324) = 0.0f;
    SK_FIELD(f32, self, 0x304) = 0.0f;
    for (s32 k = 0; k < 3; k++) {
        SK_FIELD(f32, self, 0x2EC + k * 4) = 0.0f;
        SK_FIELD(f32, self, 0x2F8 + k * 4) = 0.0f;
    }
    SK_FIELD(f32, self, 0x320) = 0.0f;
    for (s32 k = 0; k < 3; k++) {
        SK_FIELD(f32, self, 0x308 + k * 4) = 0.0f;
        SK_FIELD(f32, self, 0x314 + k * 4) = 0.0f;
    }
    SK_FIELD(f32, self, 0x238) = 1.0f;
    SK_FIELD(f32, self, 0x23C) = 1.0f;
    SK_FIELD(f32, self, 0x240) = 0.0f;
    SK_FIELD(f32, self, 0x328) = 0.0f;
    SK_FIELD(f32, self, 0x32C) = 0.0f;
    SK_FIELD(f32, self, 0x330) = 0.0f;
    SK_FIELD(f32, self, 0x35C) = -100000000.0f;
    if (SK_FIELD(void*, self, 0x600) != NULL) {
        operator delete(SK_FIELD(void*, self, 0x600));
        SK_FIELD(void*, self, 0x600) = NULL;
    }
    if (SK_FIELD(void*, self, 0x604) != NULL) {
        operator delete(SK_FIELD(void*, self, 0x604));
        SK_FIELD(void*, self, 0x604) = NULL;
    }
    if (self->model != NULL && self->model->skeleton != NULL) {
        SkSkeletonData* skel = self->model->skeleton;
        self->skeleton = skel;
        s32 n = SK_FIELD(s32, skel, 0);
        void* points = operator new(n * 0x30, SKELETON_CPP, 0xDC8);
        if (points != NULL) {
            VectorConstructorIterator_00011087(points, 0x30, n, (void*)SkHkVector4_Construct_000FA33B);
        }
        SK_FIELD(void*, self, 0x600) = points;
        s32 m = SK_FIELD(s32, SK_FIELD(u8*, self->skeleton, 0x14), 8) * 2;
        void* caps = operator new(m * 0x18, SKELETON_CPP, 0xDCA);
        if (caps != NULL) {
            VectorConstructorIterator_00011087(caps, 0x18, m, (void*)SkHkVector4_Construct_000FA33B);
        }
        SK_FIELD(void*, self, 0x604) = caps;
        self->m_608 = 6;
    } else {
        self->skeleton = NULL;
    }
    Mat4_SetIdentity_00068257((Mat4*)((u8*)self + 0x60C));
    SkAI_ResetUnchained(self, 0);
}

// ---------------------------------------------------------------------------
// The script commands (0x00077B79).

// The x87 copy of a float (fld/fstp: a signalling NaN comes out quiet).
static inline f32 Sk_Fld(f32 v) {
    x87 x = v;
    __asm__("" : "+t"(x));
    return (f32)x;
}

// CDialogMan (another file): the dialog manager singleton.
struct SkDialogMan {
    static SkDialogMan* GetInstance_00149747();
    void StifleDefault_00148F78(SkActor* actor, s32 voice, s32 dialogId);
};
PON_REF(0x00149747, &SkDialogMan::GetInstance_00149747);
PON_REF(0x00148F78, &SkDialogMan::StifleDefault_00148F78);
PON_REF(0x0008D271, &SkBrain::EnterMelee_0008D271);

// Plane_Distance_00023EAD (another file): signed distance of a point to a
// plane (normal, d), in ST0.
x87 Sk_PlaneDistance_00023EAD(const Vec3* point, const f32* plane);
PON_REF(0x00023EAD, &Sk_PlaneDistance_00023EAD);
// B13_WrapDegrees (another file): an angle wrapped to [-180, 180), in ST0.
x87 Sk_WrapDegrees_00017DEF(f32 degrees);
PON_REF(0x00017DEF, &Sk_WrapDegrees_00017DEF);
// Counts the probe sweeps of command 0x2B (another file's counter).
extern s32 g_skSweepCount_002EF6D0;
PON_REF(0x002EF6D0, &g_skSweepCount_002EF6D0);

// The command function's statics (guard bits 1/2 at 0x002FBDFC, trivial
// constructors): the offset command 0x39 sets for the next placement (0x29/
// 0x3D, turned by the AI's heading) and the one 0xC6 sets for the next jump
// (in the AI's frame); both are used once. 0x002FBDE0 keeps the last random
// number of command 0x46.
PON_DATA(0x002FBDE0) f32 g_skScriptRandom_002FBDE0;
PON_DATA(0x002FBDE4) Vec3 g_skScriptPlaceOffset_002FBDE4;
PON_DATA(0x002FBDF0) Vec3 g_skScriptJumpOffset_002FBDF0;
PON_DATA(0x002FBDFC) u32 g_skScriptStatics_002FBDFC;

// Commands 0x58/0x59: switches the grab record (the AI's keyed table +0x5E8)
// to key `params[1]` with speed `params[2]`; the blend restarts at 0 (1 for
// the first), or turns around when going back to the previous record.
static inline x87 Sk_GrabSwitch(SkAI* self, const f32* params, u32 speedOff, u32 curOff, u32 prevOff, u32 blendOff,
                                u32 curIdxOff, u32 prevIdxOff) {
    s32 key = ((const s32*)params)[1];
    void* where = NULL;
    u32 value = 0;
    SK_FIELD(f32, self, speedOff) = Sk_Fld(params[2]);
    SkAI_FindKeyedRecord(self, SK_FIELD(s32, self, 0x5E8), &where, &value, key);
    void* cur = SK_FIELD(void*, self, curOff);
    if (cur == where)
        return 0.0f;
    f32* blend = &SK_FIELD(f32, self, blendOff);
    if (cur == NULL) {
        *blend = 1.0f;
    } else if (where == SK_FIELD(void*, self, prevOff)) {
        *blend = 1.0f - *blend;
        if (0.0f > *blend)
            *blend = 0.0f;
        if (*blend > 1.0f)
            *blend = 1.0f;
    } else {
        *blend = 0.0f;
    }
    SK_FIELD(void*, self, prevOff) = cur;
    SK_FIELD(void*, self, curOff) = where;
    SK_FIELD(u32, self, prevIdxOff) = SK_FIELD(u32, self, curIdxOff);
    SK_FIELD(u32, self, curIdxOff) = value;
    return 0.0f;
}

// The launch velocity that takes `mover` to `to` plus the scripted offset
// (0x002FBDF0, in self's frame, consumed) at `speed`: horizontal speed over
// the flight time; a pending jump height (self +0x698, >= 0, consumed) sets
// the mover's gravity (+0x230) so the apex is reached halfway.
static inline void Sk_ScriptLaunch(SkAI* self, SkAI* mover, const Vec3* to, f32 speed) {
    const f32* m = self->matrix;
    Vec3* s = &g_skScriptJumpOffset_002FBDF0;
    f32 dy = to->y - mover->pos.y;
    f32 dx = to->x - mover->pos.x;
    f32 dz = to->z - mover->pos.z;
    Vec3 v;
    v.x = ((m[8] * s->z + m[4] * s->y) + m[0] * s->x) + dx;
    v.y = ((m[9] * s->z + m[5] * s->y) + m[1] * s->x) + dy;
    v.z = ((m[10] * s->z + m[6] * s->y) + m[2] * s->x) + dz;
    f32 r2 = v.z * v.z + v.x * v.x;
    s->x = 0.0f;
    s->y = 0.0f;
    s->z = 0.0f;
    f32 t;
    if (r2 == 0.0f) {
        t = 10.0f;
    } else {
        t = (f32)(Crt_sqrt_001F91A8((double)r2) / (x87)speed);
        f32 k = 1.0f / t;
        v.x = k * v.x;
        v.y = v.y * k;
        v.z = v.z * k;
    }
    if (SK_FIELD(f32, self, 0x698) >= 0.0f) {
        SK_FIELD(f32, mover, 0x230) = SK_FIELD(f32, self, 0x698) / ((t + 1.0f) * t) * 8.0f;
        SK_FIELD(f32, self, 0x698) = -1.0f;
    }
    f32 vy = SK_FIELD(f32, mover, 0x230) * t * 0.5f + v.y;
    SK_FIELD(f32, mover, 0x208) = v.x;
    SK_FIELD(f32, mover, 0x20C) = vy;
    SK_FIELD(f32, mover, 0x210) = v.z;
    SK_FIELD(u8, mover, 0x5DA) &= 0xFE;
}

// The chain member `n` links behind self (+0x680), or NULL.
static inline SkAI* Sk_ChainMember(SkAI* self, s32 n) {
    SkAI* m = self->chainNext;
    if (m == NULL)
        return NULL;
    while (n != 0) {
        m = m->chainNext;
        n--;
        if (m == NULL)
            break;
    }
    return m;
}

// The AI side of the animation scripts: command `cmd & 0xFF` with its
// parameters (bits 8-11 pick a chain member for 0x67/0xB7/0xBA/0xBB). Tests
// and queries return their value, actions mostly 0 or 1; unknown commands 0.
// PON_FIXTURE cmds: poke=0x002EEC54:0x4A000000 poke=0x4A000000:{0|0x10} poke=0x4A000144:{0x4C000000|0x4C500000}
// PON_FIXTURE cmds: poke=0x4C000178:{0x4B000000|0} poke=0x002EF594:0x4A400000 poke=0x4A400174:{0|1} poke=0x4A400180:{0|1}
// PON_FIXTURE cmds: poke=0x4A400314:{0|3} poke=0x002EEC5C:0x4A800000 poke=0x4A8002B0:{0x3D088889|0x3F800000}
// PON_FIXTURE cmds: poke=0x002CF220:0x4A600000 poke=0x4B00041C:{0x4C000000|0x4C000000|0x4C000000|0} poke=0x000001A0:0x4C100000
// PON_FIXTURE cmds: poke=0x4C0001A0:0x4C100000 poke=0x4C100034:{0|1|2|3} poke=0x4C10006C:0x4C200000
// PON_FIXTURE cmds: poke=0x4C200030:{0x40040|0x40041|0} poke=0x4C200064:{0|7} poke=0x4C2000B8:{0x40040|0} poke=0x4C2000EC:{0|7}
// PON_FIXTURE cmds: poke=0x4E000064:{0|7} poke=0x4C0001B0:0x4C300000 poke=0x4C3000BC:{0|1|3} poke=0x4C300074:{0x3F400000|0|0x3F800000}
// PON_FIXTURE cmds: poke=0x4C000420:{0|0x4C400000} poke=0x4C400144:0x4C410000 poke=0x4C410028:{0x11|0} poke=0x4C000144:{0x4C600000|0}
// PON_FIXTURE cmds: poke=0x4B0006D4:{0x4D000000|0x4D000000|0x4D000000|0} poke=0x4B0006E8:{0x4D000000|0x4D000000|0}
// PON_FIXTURE cmds: poke=0x4D000054:{0|0x41200000|0x42C80000|0xC1200000} poke=0x4D000040:{0x3F800000|0x40000000|0|0x41A00000}
// PON_FIXTURE cmds: poke=0x4B00029C:{0x4E000000|0x4E000000|0} poke=0x4E000030:{2|2|1|0|0x202} poke=0x4E00005C:0x4E100000
// PON_FIXTURE cmds: poke=0x4B000664:{0|0x4B100000} poke=0x4B000660:{0|0x4B100000|0x4B200000} poke=0x4B000668:{0|0x4B100000}
// PON_FIXTURE cmds: poke=0x4B000674:{0|0x4B100000} poke=0x4B100660:{0x4B000000|0} poke=0x4B100674:{0x4B000000|0}
// PON_FIXTURE cmds: poke=0x4B10066C:{0|0x4B000000|0x4B100000} poke=0x4B1005D4:{0|0x400|0x200|0x100|0x400400|4|0x400}
// PON_FIXTURE cmds: poke=0x4B200660:{0x4B000000|0} poke=0x4B2005D4:{0|0x100|0x400} poke=0x4B000680:{0|0x4B200000|0x4B200000}
// PON_FIXTURE cmds: poke=0x4B200680:{0|0x4B300000} poke=0x4B2005D8:{0|0x40000000} poke=0x4B000684:{0|0x4B200000}
// PON_FIXTURE cmds: poke=0x4B0002A4:{0|0x4E200000} poke=0x4E200030:{2|1|0} poke=0x4E20005C:0x4E300000 poke=0x4B0002A0:{0|0x4E000000}
// PON_FIXTURE cmds: poke=0x4B0005E0:{1|2|3|0x11|0x22|0|4|0x10000001} poke=0x4B0005D8:{0x8000|0|0x04008000|0x04000000}
// PON_FIXTURE cmds: poke=0x4B0002B0:{0x461C4000|0} poke=0x4B0002A8:{0x461C4000|0} poke=0x4B0002AC:{0x461C4000|0}
// PON_FIXTURE cmds: poke=0x4B000698:{0x41200000|0xBF800000|0} poke=0x4B000388:{0x43480000|0x41200000} poke=0x4B0005F0:0x00023F1D
// PON_FIXTURE cmds: poke=0x4B000360:{0|0x3F800000|0xBF800000} poke=0x4B000364:{0|0xC2000000|0x41200000} poke=0x4B000384:{0|1|2|3}
// PON_FIXTURE cmds: poke=0x4B0001F4:{0|4|5|6} poke=0x4B000260:{0|0x40400000|0x3F800000} poke=0x4B000264:{0|0x40400000|0x3F800000}
// PON_FIXTURE cmds: poke=0x4B000268:{0|0x40400000|0x3F800000} poke=0x4B00026C:{0|0x40400000|0x3F800000}
// PON_FIXTURE cmds: poke=0x4B000270:{0|0x3F800000} poke=0x4B000274:{0|0x3F800000}
// PON_FIXTURE cmds: poke=0x40900000:{5|30|0|0xFFFFFFFB|0x43480000|0xBF800000}
// PON_FIXTURE cmds: poke=0x40900004:{0x1D|0x19|0x1C|0x18|0x1B|0x1A|4|0x14|0x15|7|0x10|1|2|0x11|0|3}
// PON_FIXTURE cmds: poke=0x40900010:{0xC1200000|0x41200000|0} poke=0x40900014:{0xC28C0000|0x42B40000|0|0xC3340000}
// PON_FIXTURE cmds: poke=0x40900018:{0|1|2|8|0x2000|0x2008|0x4001|0x8000|0x1000|0xF00B|0x600B}
// PON_FIXTURE cmds: stub=0x0006E40F:{0x4E400000} poke=0x4E400000:{0x3F800000|0xBF800000|0|0x3F000000}
// PON_FIXTURE cmds: poke=0x4E400008:{0x3F800000|0xBF800000|0|0x3F000000}
// PON_FIXTURE cmds: stub=0x0002E04A:f{1|2|0.5|0} stub=0x000680A4:f{0|90|-90|170|-170|45|200|-200}
// PON_FIXTURE cmds: stub=0x000680C7:f{0|90|-90|170|-170|45|300|-300} stub=0x0006918E:f{0|100|1000000|250000|62500}
// PON_FIXTURE cmds: stub=0x000691BB:f{0|100|4|1000000} stub=0x00027528:f{0|1|-1|3|-3|0.5} stub=0x00019E36:f{100|1|0.5|0}
// PON_FIXTURE cmds: stub=0x00023EAD:f{0|1|-1|-5|-2} stub=0x000692AC:{0|1|2|3|0xFFFFFFFF}
// PON_FIXTURE cmds: out=0x000692AC:8@0:{0x4B100000|0x4B200000} out=0x000692AC:8@4:{0x4B200000|0x4B100000}
// PON_FIXTURE cmds: out=0x000692AC:8@8:{0x4B100000|0x4B200000}
// PON_FIXTURE cmds: out=0x0006B3C7:1@0:float out=0x0006B3C7:1@4:float out=0x0006B3C7:1@8:float deref=0x0006B3C7:2:12
// PON_FIXTURE cmds: deref=0x000683C9:ecx:12 deref=0x00019E36:ecx:12 deref=0x00056D17:ecx:12 deref=0x00047263:0:12
// PON_FIXTURE cmds: deref=0x00047263:1:12 deref=0x00023ECD:1:12 deref=0x00023ECD:2:12 deref=0x000680C7:ecx:12
// PON_FIXTURE cmds: out=0x0006DC04:1@0:{0|0x4E500000|0x4E600000} out=0x0006DC04:2@0:{0|5} poke=0x4B10026C:{0|0x3F800000}
// PON_FIXTURE cmds: poke=0x4B000058:{0|0x3F800000|0x7F800000|0x3F000000}
// PON_FIXTURE cmds: poke=0x4E000038:{0x42C80000|0x42C80000|0} poke=0x4B100070:{0x42C80000|0}
// PON_FIXTURE cmds: poke=0x4B0001B4:{0|0x4E500000|0x4E600000} poke=0x4B0001B0:{0|0x4E500000|0x4E600000}
// PON_FIXTURE cmds: poke=0x4B00019C:{0|0x4E500000|0x4E600000} poke=0x4B000198:{0|0x4E500000|0x4E600000}
// PON_FIXTURE cmds: poke=0x4B0001B8:{0|0xBF800000|0x40000000|0x3F000000} poke=0x4B0001A0:{0|0xBF800000|0x40000000|0x3F000000}
// PON_TEST: args={0x3|0x4|0xd|0x10|0x17|0x19|0x1a|0x1b|0x1c|0x20|0x21|0x22|0x22|0x29|0x2b|0x37|0x38|0x39|0x3a|0x3b|0x3c|0x3d|0x45|0x46|0x49|0x4b|0x4c|0x4f|0x58|0x59|0x5a|0x5c|0x5f|0x60|0x61|0x62|0x63|0x65|0x66|0x67|0x68|0x69|0x6a|0x6b|0x6c|0x6d|0x6e|0x6f|0x70|0x72|0x8d|0x8e|0x8f|0x90|0x97|0x98|0x99|0x9e|0x9f|0xa0|0xa1|0xa2|0xa3|0xa4|0xa5|0xa6|0xa7|0xa8|0xa9|0xaa|0xab|0xac|0xad|0xae|0xaf|0xb0|0xb1|0xb2|0xb3|0xb4|0xb5|0xb6|0xb7|0xba|0xbb|0xc4|0xc5|0xc6|0xc7|0xc8|0xc9|0xca|0xcb|0xcc|0xd1|0xd2|0xd3|0xd4|0xd5|0xd9|0xda|0xdb|0xdc|0xe4|0xea|0xeb|0xec|0xed|0xee|0xef|0xf0|0xf2|0xf8|0xfe|0x0|0x1|0x2|0xff|0x100|0x167|0x367|0xf67|0x1b7|0x2ba|0x3bb|0x13d|0x137|0x13c|0x29|0x29|0x29|0x29|0x29|0x29|0x29|0x29|0x29|0x29|0x29|0x29|0x29|0x29|0x3d|0x3d|0x3d|0x3d|0x3d|0x3d|0x2b|0x2b|0x2b|0x2b|0x2b|0x2b|0x2b|0x2b|0x37|0x38|0x3c|0x37|0x38|0x3c|0xf0|0xf0|0x60|0x6a|0x6b|0xbb|0xb7|0xba|0xa7|0xa7|0xa7|0xad|0x58|0x59|0x58|0x59|0x58|0x59|0x58|0x59|0x58|0x59|0x58|0x59|0x29|0x29|0x29|0x29|0x29|0x29|0x29|0x29|0x29|0x29|0x29|0x29|0x29|0x29|0x29|0x29|0x3d|0x3d|0x3d|0x3d|0xba|0x2ba|0xb7|0xbb|0xba|0x2ba|0xb7|0xbb|0xba|0x2ba|0xb7|0xbb|0x29|0x29|0x29|0x29|0x29|0x29|0x22|0x22|0x22|0x22},0x4B000000,0x40900000 ret=double use=cmds seeds=5120
PON_FUNC(0x00077B79) x87 SkAI_ScriptCommand(u32 cmd, SkAI* self, f32* params) {
    if (!(g_skScriptStatics_002FBDFC & 1))
        g_skScriptStatics_002FBDFC |= 1;
    if (!(g_skScriptStatics_002FBDFC & 2))
        g_skScriptStatics_002FBDFC |= 2;
    u32 op = cmd & 0xFF;
    switch (op) {
    case 0x72:
        SK_FIELD(f32, self, 0x85C) = Sk_Fld(params[0]);
        SK_FIELD(u32, self, 0x858) = ((u32*)params)[1];
        return 0.0f;
    case 0x19:
        return (f32)((SK_FIELD(u8, self, 0x384) & 1) ? 1.0f : 0.0f);
    case 0x1C:
        return (f32)((SK_FIELD(u8, self, 0x384) & 2) ? 1.0f : 0.0f);
    case 0x1A:
        SK_FIELD(u32, self, 0x384) |= 1;
        return 1.0f;
    case 0x1B:
        SK_FIELD(u32, self, 0x384) |= 2;
        return 1.0f;
    case 0x17:
        return SK_FIELD(f32, self, 0x2B4);
    case 0x0D: {
        SkAI* a = SK_FIELD(SkAI*, self, 0x660);
        if (a != NULL && (a->flags5D4 & 0x100))
            return 1.0f;
        a = SK_FIELD(SkAI*, self, 0x674);
        if (a != NULL && (a->flags5D4 & 0x100))
            return 1.0f;
        a = SK_FIELD(SkAI*, self, 0x668);
        if (a == NULL || !(a->flags5D4 & 0x100))
            return 0.0f;
        return 1.0f;
    }
    case 0x10: {
        SkAI* t = SK_FIELD(SkAI*, self, 0x668);
        if (t == NULL || SK_FIELD(SkAI*, t, 0x674) != self)
            return 0.0f;
        return 1.0f;
    }
    case 0xFE:
        SK_FIELD(SkAI*, self, 0x674) = NULL;
        return 0.0f;
    case 0xF2: {
        u8* held = SK_FIELD(u8*, self, 0x29C);
        if (held == NULL)
            return 1.0f;
        return (held[0x31] & 2) ? 1.0f : 0.0f;
    }
    case 0x04:
        SkAI_StopAllSounds(self);
        SkDialogMan::GetInstance_00149747()->StifleDefault_00148F78(self->actor, -1, -1);
        return 0.0f;
    case 0xF0: {
        u8* path = SK_FIELD(u8*, self, 0x2A4);
        if (path == NULL) {
            SK_FIELD(u32, self, 0x1FC) = ((u32*)&self->pos)[0];
            SK_FIELD(u32, self, 0x200) = ((u32*)&self->pos)[1];
            SK_FIELD(u32, self, 0x204) = ((u32*)&self->pos)[2];
            return 1.0f;
        }
        u32 kind = SK_FIELD(u32, path, 0x30) & 0xF;
        if (kind == 2) {
            u8* planes = SK_FIELD(u8*, path, 0x5C) + 0x20;
            s32 best = -1;
            f32 bestD = 0.0f;
            u8* pl = planes;
            for (s32 k = 0; k < 4; k++, pl += 0x10) {
                f32 d = (f32)Sk_PlaneDistance_00023EAD(&self->pos, (const f32*)pl);
                if (best < 0 || d > bestD) {
                    bestD = d;
                    best = k;
                }
            }
            if (0.0f > bestD)
                bestD = 0.0f;
            SK_FIELD(u32, self, 0x1FC) = ((u32*)&self->pos)[0];
            SK_FIELD(u32, self, 0x200) = ((u32*)&self->pos)[1];
            SK_FIELD(u32, self, 0x204) = ((u32*)&self->pos)[2];
            f32 m = bestD + 75.0f;
            Vec3 n;
            n.x = self->pos.x - SK_FIELD(f32, path, 0x38);
            n.z = self->pos.z - SK_FIELD(f32, path, 0x40);
            n.y = 0.0f;
            Vec3_Normalize_00056D17(&n);
            const f32* plane = (const f32*)(planes + best * 16);
            f32 ax = plane[0] * m;
            f32 ay = plane[1] * m;
            f32 az = plane[2] * m;
            SK_FIELD(f32, self, 0x1FC) = SK_FIELD(f32, self, 0x1FC) + ax;
            SK_FIELD(f32, self, 0x200) = SK_FIELD(f32, self, 0x200) + ay;
            SK_FIELD(f32, self, 0x204) = SK_FIELD(f32, self, 0x204) + az;
            return 1.0f;
        }
        if (kind == 1) {
            Vec3 d;
            d.x = self->pos.x - SK_FIELD(f32, path, 0x38);
            d.y = self->pos.y - SK_FIELD(f32, path, 0x3C);
            d.z = self->pos.z - SK_FIELD(f32, path, 0x40);
            f32 len = (f32)SkVec3_Length_00019E36(&d);
            u8* p2 = SK_FIELD(u8*, self, 0x2A4);
            f32 r = SK_FIELD(f32, p2, 0x54) + 75.0f;
            f32 dx = d.x;
            if (r > len) {
                f32 s = r / len;
                d.y = d.y * s;
                d.z = d.z * s;
                dx = dx * s;
            }
            SK_FIELD(f32, self, 0x1FC) = dx + SK_FIELD(f32, p2, 0x38);
            SK_FIELD(f32, self, 0x200) = SK_FIELD(f32, p2, 0x3C) + d.y;
            SK_FIELD(f32, self, 0x204) = SK_FIELD(f32, p2, 0x40) + d.z;
            return 1.0f;
        }
        return 1.0f;
    }
    case 0x67: {
        SkAI* a = self->chainNext;
        s32 n = ((s32)cmd >> 8) & 0xF;
        if (a == NULL)
            return 0.0f;
        while (n != 0) {
            a = a->chainNext;
            n--;
            if (a == NULL)
                break;
        }
        if (a == NULL)
            return 0.0f;
        SkAI_ScriptCommand(0xE0, a, params);
        return 0.0f;
    }
    case 0xE4: {
        SkAI* a = SK_FIELD(SkAI*, self, 0x664);
        if (a == NULL)
            return 0.0f;
        SkAI_ScriptCommand(0xE0, a, params);
        return 0.0f;
    }
    case 0xEB:
        return (f32)((SK_FIELD(u8, self, 0x5F9) & 0x80) ? 1.0f : 0.0f);
    case 0xDA:
        SK_FIELD(u8, self, 0x5F9) |= 0x80;
        return 0.0f;
    case 0xDB:
        SK_FIELD(u8, self, 0x5F9) &= 0x7F;
        return 0.0f;
    case 0xD9:
        return SK_FIELD(f32, self, 0x230);
    case 0x03: {
        SkAnimInst* inst = (SkAnimInst*)self->anim;
        return (f32)(inst != NULL ? (f32)SK_FIELD(s32, inst, 0x24) : 0.0f);
    }
    case 0xC4:
        return SK_FIELD(void*, self, 0x2A0) != NULL ? 1.0f : 0.0f;
    case 0xC5:
        SK_FIELD(void*, self, 0x29C) = SK_FIELD(void*, self, 0x2A0);
        SK_FIELD(void*, self, 0x2A0) = NULL;
        return 0.0f;
    case 0xAD: {
        SkAI* t = SK_FIELD(SkAI*, self, 0x660);
        if (t == NULL || SK_FIELD(SkAI*, t, 0x660) != self || !(SK_FIELD(f32, t, 0x26C) == 0.0f))
            return 0.0f;
        return 1.0f;
    }
    case 0xB1: {
        SkAI* t = SK_FIELD(SkAI*, self, 0x660);
        return t != NULL ? SK_FIELD(f32, t, 0x268) : 1000.0f;
    }
    case 0xB2: {
        SkAI* t = SK_FIELD(SkAI*, self, 0x660);
        return t != NULL ? SK_FIELD(f32, t, 0x260) : 1000.0f;
    }
    case 0xB3: {
        SkAI* t = SK_FIELD(SkAI*, self, 0x660);
        return t != NULL ? SK_FIELD(f32, t, 0x26C) : 1000.0f;
    }
    case 0xB4: {
        SkAI* t = SK_FIELD(SkAI*, self, 0x660);
        return t != NULL ? SK_FIELD(f32, t, 0x280) : 1000.0f;
    }
    case 0xB5: {
        SkAI* t = SK_FIELD(SkAI*, self, 0x660);
        return t != NULL ? SK_FIELD(f32, t, 0x278) : 1000.0f;
    }
    case 0xB6: {
        SkAI* t = SK_FIELD(SkAI*, self, 0x660);
        return t != NULL ? SK_FIELD(f32, t, 0x284) : 1000.0f;
    }
    case 0xAE:
        return SK_FIELD(f32, self, 0x268);
    case 0xAF:
        return SK_FIELD(f32, self, 0x260);
    case 0xF8:
        SK_FIELD(f32, self, 0x260) = 1.0f;
        return 0.0f;
    case 0xB0:
        return SK_FIELD(f32, self, 0x26C);
    case 0xAC: {
        SkAI* t = SK_FIELD(SkAI*, self, 0x660);
        if (t == NULL)
            return 0.0f;
        Vec3 d;
        d.x = t->pos.x - self->pos.x;
        d.y = t->pos.y - self->pos.y;
        d.z = t->pos.z - self->pos.z;
        f32 a = (f32)-Vec3_HeadingZDegrees(&d);
        f32 r = (f32)(Vec3_HeadingXDegrees((const Vec3*)self->matrix) + (x87)a);
        if ((x87)r > (x87)180.0f) {
            do
                r = r - 360.0f;
            while (r > 180.0f);
        }
        while (-180.0f > r)
            r = r + 360.0f;
        return r;
    }
    case 0x70:
        SK_FIELD(f32, self, 0x294) = 0.0f;
        return 0.0f;
    case 0xA6:
        if (SK_FIELD(f32, self, 0x264) == 0.0f) {
            SK_FIELD(f32, self, 0x27C) = 0.0f;
        } else if (SK_FIELD(f32, self, 0x264) > 2.5f && self->actor->IsPlayer_000AF083()) {
            SK_FIELD(s32, g_skPlayer_002CF220, 0x1B8)++;
        }
        SK_FIELD(f32, self, 0x264) = 0.0f;
        return 0.0f;
    case 0xA7: {
        if (SK_FIELD(f32, self, 0x260) == 0.0f) {
            SK_FIELD(f32, self, 0x278) = 0.0f;
        } else if (SK_FIELD(f32, self, 0x260) > 2.5f && self->actor->IsPlayer_000AF083()) {
            SK_FIELD(s32, g_skPlayer_002CF220, 0x1AC)++;
        }
        SkAI** tp = &SK_FIELD(SkAI*, self, 0x668);
        if (*tp != NULL && !(*tp)->actor->IsPlayer_000AF083()) {
            SkAI* t = *tp;
            if (!(SK_FIELD(u8, t, 0x5D4) & 4) && (x87)640000.0f > Vec3_DistanceSq_0006918E(&t->pos, &self->pos))
                t->actor->brain->EnterMelee_0008D271(0);
        }
        SK_FIELD(f32, self, 0x260) = 0.0f;
        return 0.0f;
    }
    case 0xA9:
        if (SK_FIELD(f32, self, 0x26C) == 0.0f) {
            SK_FIELD(f32, self, 0x284) = 0.0f;
        } else if (SK_FIELD(f32, self, 0x26C) > 2.5f && self->actor->IsPlayer_000AF083()) {
            SK_FIELD(s32, g_skPlayer_002CF220, 0x1B4)++;
        }
        SK_FIELD(f32, self, 0x26C) = 0.0f;
        return 0.0f;
    case 0xAA: {
        f32* v = &SK_FIELD(f32, self, 0x270);
        if (*v == 0.0f)
            SK_FIELD(f32, self, 0x288) = 0.0f;
        *v = 0.0f;
        return 0.0f;
    }
    case 0xD1: {
        f32* v = &SK_FIELD(f32, self, 0x274);
        if (*v == 0.0f)
            SK_FIELD(f32, self, 0x28C) = 0.0f;
        *v = 0.0f;
        return 0.0f;
    }
    case 0xA8:
        if (SK_FIELD(f32, self, 0x268) == 0.0f) {
            SK_FIELD(f32, self, 0x280) = 0.0f;
        } else if (SK_FIELD(f32, self, 0x268) > 2.5f) {
            if (self->actor->IsPlayer_000AF083())
                SK_FIELD(s32, g_skPlayer_002CF220, 0x1B0)++;
            SK_FIELD(f32, self, 0x290) = 0.0f;
        }
        SK_FIELD(f32, self, 0x268) = 0.0f;
        return 0.0f;
    case 0xD2:
        SK_FIELD(u32, self, 0x5BC) = SK_FIELD(u32, self, 0x5E0);
        SK_FIELD(u32, self, 0x5C0) = SK_FIELD(u32, self, 0x5E4);
        return 0.0f;
    case 0xD3: {
        u32 v = SK_FIELD(u32, self, 0x5BC);
        SK_FIELD(u32, self, 0x5BC) = 0;
        SK_FIELD(u32, self, 0x5E0) = v;
        SK_FIELD(u32, self, 0x5E4) = SK_FIELD(u32, self, 0x5C0);
        SK_FIELD(f32, self, 0x5C0) = 0.0f;
        return 0.0f;
    }
    case 0xDC:
        SK_FIELD(u32, self, 0x5E0) |= SK_FIELD(u32, self, 0x5BC) & 0xFF777F30;
        SK_FIELD(u32, self, 0x5BC) = 0;
        SK_FIELD(f32, self, 0x5C0) = 0.0f;
        return 0.0f;
    case 0xD5: {
        SkActor* actor = self->actor;
        if (actor == NULL || actor->typeInfo == NULL)
            return 0.0f;
        return (SK_FIELD(u8, actor->typeInfo, 0) & 0x80) ? 1.0f : 0.0f;
    }
    case 0xD4: {
        SkAI* a = SK_FIELD(SkAI*, self, 0x674);
        if (a == NULL || SK_FIELD(SkAI*, a, 0x66C) == NULL)
            return 0.0f;
        return SK_FIELD(SkAI*, a, 0x66C) != self ? 1.0f : 0.0f;
    }
    case 0xA5: {
        SkAI* t = SK_FIELD(SkAI*, self, 0x660);
        if (t == NULL || SK_FIELD(SkAI*, t, 0x660) != self)
            return 0.0f;
        return 1.0f;
    }
    case 0xAB:
        return SK_FIELD(SkAI*, self, 0x660) != NULL ? 1.0f : 0.0f;
    case 0xA0:
        SK_FIELD(s32, self, 0x1F4) = 0;
        return 0.0f;
    case 0xA2:
        SK_FIELD(s32, self, 0x1F4)++;
        return 0.0f;
    case 0xA3:
        return (x87)SK_FIELD(s32, self, 0x1F4);
    case 0xA1:
        return SK_FIELD(s32, self, 0x1F4) >= 5 ? 1.0f : 0.0f;
    case 0x59:
        return Sk_GrabSwitch(self, params, 0x1BC, 0x1B4, 0x1B0, 0x1B8, 0x1AC, 0x1A8);
    case 0x58:
        return Sk_GrabSwitch(self, params, 0x1A4, 0x19C, 0x198, 0x1A0, 0x194, 0x190);
    case 0x99:
        return SK_FIELD(f32, self, 0x24C);
    case 0x97:
        SK_FIELD(f32, self, 0x248) = -0.1f;
        return 0.0f;
    case 0x90:
        return SK_FIELD(f32, self, 0x1E0);
    case 0x8F:
        return SK_FIELD(f32, self, 0x1E4);
    case 0x8D:
        return SkAI_CorridorDistance(self, 0);
    case 0x8E:
        return SkAI_CorridorDistance(self, 1);
    case 0x2B: {
        // Probe: a segment local to the AI (or world, flags 0x2008), turned by the
        // AI's yaw (2) or its velocity (0x2000), re-based on the last wall normal
        // (8), offset by the collision point, swept against the level.
        Vec3 from, to;
        from.x = params[0];
        from.y = params[1];
        from.z = params[2];
        to.x = params[3];
        to.y = params[4];
        to.z = params[5];
        u32 flags = ((u32*)params)[6];
        u8 high = 0;
        if (to.y == -10.0f && to.z == -70.0f)
            high = 1;
        if (!(flags & 0x2008)) {
            const f32* m = self->matrix;
            f32 x0 = (m[8] * from.z + m[4] * from.y) + m[0] * from.x;
            f32 y0 = (m[9] * from.z + m[5] * from.y) + m[1] * from.x;
            f32 z0 = (m[10] * from.z + m[6] * from.y) + m[2] * from.x;
            f32 x1 = (m[8] * to.z + m[4] * to.y) + m[0] * to.x;
            f32 y1 = (m[9] * to.z + m[5] * to.y) + m[1] * to.x;
            f32 z1 = (m[10] * to.z + m[6] * to.y) + m[2] * to.x;
            from.x = x0;
            from.y = y0;
            from.z = z0;
            to.x = x1;
            to.y = y1;
            to.z = z1;
        }
        Vec3 dir;
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 1.0f;
        if (flags & 2) {
            f32 s = (f32)Crt_sin_001FA0A4((double)((x87)SK_FIELD(f32, self, 0x5E4) * (x87)0.01745329238474369f));
            x87 c = Crt_cos_001F9FF4((double)((x87)SK_FIELD(f32, self, 0x5E4) * (x87)0.01745329238474369f));
            f32 cf = (f32)c;
            f32 fx = (f32)(c * (x87)from.x - (x87)from.z * (x87)s);
            from.z = s * from.x + from.z * cf;
            from.x = fx;
            f32 tz = cf * to.z + s * to.x;
            f32 tx = (f32)(c * (x87)to.x - (x87)s * (x87)to.z);
            to.z = tz;
            to.x = tx;
            dir.x = s;
            dir.z = (f32)c;
        }
        if (flags & 0x2000) {
            f32 mvz = 0.0f - SK_FIELD(f32, self, 0x210);
            f32 vx = SK_FIELD(f32, self, 0x208);
            f32 r2 = vx * vx + SK_FIELD(f32, self, 0x210) * SK_FIELD(f32, self, 0x210);
            f32 len = (f32)Crt_sqrt_001F91A8((double)r2);
            f32 inv = 1.0f / len;
            f32 a = inv * vx;
            f32 b = inv * mvz;
            f32 fz = a * from.x + from.z * b;
            f32 fx = b * from.x - from.z * a;
            f32 tx = b * to.x - a * to.z;
            f32 tz = b * to.z + a * to.x;
            from.z = fz;
            from.x = fx;
            to.x = tx;
            to.z = tz;
        }
        if (flags & 8) {
            f32 nx = SK_FIELD(f32, self, 0x340);
            f32 ny = SK_FIELD(f32, self, 0x344);
            f32 nz = SK_FIELD(f32, self, 0x348);
            f32 mnx = nx * -1.0f;
            f32 mny = ny * -1.0f;
            f32 mnz = nz * -1.0f;
            f32 ny0 = ny * 0.0f;
            f32 c1 = nz - ny0;
            f32 c2 = ny0 - nx;
            f32 c3 = nx * 0.0f - nz * 0.0f;
            f32 fy0 = from.y * 0.0f;
            f32 ty0 = to.y * 0.0f;
            f32 fx = (c1 * from.x + from.z * mnx) + fy0;
            f32 fy = (mny * from.z + c3 * from.x) + from.y;
            f32 fz = (mnz * from.z + c2 * from.x) + fy0;
            f32 tx = (to.z * mnx + c1 * to.x) + ty0;
            f32 ty = (mny * to.z + c3 * to.x) + to.y;
            f32 tz = (mnz * to.z + c2 * to.x) + ty0;
            from.x = fx;
            from.y = fy;
            from.z = fz;
            to.x = tx;
            to.y = ty;
            to.z = tz;
        }
        Vec3 cp;
        SkAI_CollisionPoint(self, flags, &cp, &dir);
        from.x = cp.x + from.x;
        to.x = cp.x + to.x;
        from.y = cp.y + from.y;
        to.y = cp.y + to.y;
        from.z = cp.z + from.z;
        to.z = cp.z + to.z;
        Vec3 a = from;
        Vec3 b = to;
        u32 mask = ((flags & 0x1000) | 0x0F000000) >> 12;
        SkSweep_00047263(&from, &to, 0.0f, 0, 0, 0, SK_FIELD(void*, self->actor, 0x1B0), mask, 0x40081000, 0, 0, 0, 0);
        if (high) {
            u8* col = SK_FIELD(u8*, self->actor, 0x1B0);
            if ((SK_FIELD(u8, col, 0xBC) & 1) && SK_FIELD(f32, col, 0x74) > 0.5f && 0.866f > SK_FIELD(f32, col, 0x74))
                SK_FIELD(u32, col, 0xBC) &= 0xFFFFFFFE;
        }
        u8 hit;
        if (SK_FIELD(u8, SK_FIELD(u8*, self->actor, 0x1B0), 0xBC) & 1) {
            hit = 1;
            if (flags & 1) {
                SK_FIELD(f32, self, 0x328) = from.x;
                SK_FIELD(f32, self, 0x32C) = from.y;
                SK_FIELD(f32, self, 0x330) = from.z;
                u32* n = (u32*)(SK_FIELD(u8*, self->actor, 0x1B0) + 0x70);
                SK_FIELD(u32, self, 0x334) = n[0];
                SK_FIELD(u32, self, 0x338) = n[1];
                SK_FIELD(u32, self, 0x33C) = n[2];
            }
            if (flags & 0x8000) {
                u32* n = (u32*)(SK_FIELD(u8*, self->actor, 0x1B0) + 0x70);
                SK_FIELD(u32, self, 0x340) = n[0];
                SK_FIELD(u32, self, 0x344) = n[1];
                SK_FIELD(u32, self, 0x348) = n[2];
                SK_FIELD(f32, self, 0x34C) = from.x;
                SK_FIELD(f32, self, 0x350) = from.y;
                SK_FIELD(f32, self, 0x354) = from.z;
            }
            if (SK_FIELD(s32, g_skDebugSettings_002EF594, 0x174) != 0 && SK_FIELD(s32, g_skDebugSettings_002EF594, 0x180) == 0) {
                Sk_DebugDraw_00023ECD(0x32, &a, &from, 0, 5.0f);
                Sk_DebugDraw_00023ECD(0x32, &b, &from, 0, 5.0f);
            }
        } else {
            hit = 0;
            if (SK_FIELD(s32, g_skDebugSettings_002EF594, 0x174) != 0 && SK_FIELD(s32, g_skDebugSettings_002EF594, 0x180) == 0)
                Sk_DebugDraw_00023ECD(0x32, &a, &b, 0, 5.0f);
        }
        g_skSweepCount_002EF6D0++;
        if (!hit)
            return 0.0f;
        f32 r;
        if (flags & 0x4000) {
            Vec3 d;
            d.x = to.x - from.x;
            d.y = to.y - from.y;
            d.z = to.z - from.z;
            Vec3_Normalize_00056D17(&d);
            f32 vx = SK_FIELD(f32, self, 0x334);
            f32 vy0 = SK_FIELD(f32, self, 0x338) * 0.0f;
            f32 vz0 = SK_FIELD(f32, self, 0x33C) * 0.0f;
            f32 vx0 = vx * 0.0f;
            r = ((vy0 - SK_FIELD(f32, self, 0x33C)) * d.x + (SK_FIELD(f32, self, 0x334) - vy0) * d.z) + (vz0 - vx0) * d.y;
        } else {
            r = 0.0f;
        }
        SK_FIELD(f32, self, 0x358) = r;
        return 1.0f;
    }
    case 0x29:
    case 0x3D: {
        // Moves the AI onto the held object (+0x29C) over the rest of the
        // animation: `params[2..4]` turned by the object's heading, or a point on
        // one of the object's planes (box objects, kind 1/2/4/7/0x10/0x11/0x14/
        // 0x15); kinds 0x18/0x19/0x1B/0x1C turn towards the object (0x19/0x1C
        // towards +0x664 when set), 0x1A-0x1C only turn.
        u8* inst = (u8*)self->anim;
        if (SK_FIELD(u8*, self, 0x6E8) != inst)
            return 0.0f;
        f32 frames = (f32)((s32*)params)[0];
        x87 end = (x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)SK_FIELD(f32, inst, 0x40) * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0);
        end = end + end;
        end = end + (x87)frames;
        if ((x87)SK_FIELD(f32, inst, 0x54) >= end)
            return 0.0f;
        s32 kind = ((s32*)params)[1];
        u8* held = SK_FIELD(u8*, self, 0x29C);
        if (held == NULL)
            return 0.0f;
        if (frames == 0.0f)
            frames = (f32)((x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0));
        f32 turn = (f32)Vec3_HeadingZDegrees(&SK_FIELD(Vec3, held, 0x48));
        Vec3 off;
        off.x = params[2];
        off.y = params[3];
        off.z = params[4];
        Vec3_RotateYApprox(&off, -turn);
        f32 extra = 0.0f;
        if (cmd == 0x3D)
            extra = params[5];
        Vec3 v;
        if (kind == 0x1D) {
            turn = 0.0f;
            goto place;
        }
        if ((kind == 0x19 || kind == 0x1C) && SK_FIELD(SkAI*, self, 0x664) != NULL) {
            SkAI* other = SK_FIELD(SkAI*, self, 0x664);
            Vec3 d;
            d.x = other->pos.x - self->pos.x;
            d.y = other->pos.y - self->pos.y;
            d.z = other->pos.z - self->pos.z;
            if (!(d.x * d.x + d.y * d.y + d.z * d.z > 100.0f)) {
                turn = 0.0f;
                goto turned;
            }
            f32 hz = (f32)Vec3_HeadingZDegrees(&d);
            turn = (f32)-((Vec3_HeadingXDegrees((Vec3*)self->matrix) - (x87)hz) + (x87)extra);
            if (turn > 180.0f)
                turn = turn - 360.0f;
            if (-180.0f > turn)
                turn = turn + 360.0f;
            goto turned;
        }
        if (kind == 0x18 || kind == 0x1B || kind == 0x19 || kind == 0x1C) {
            Vec3 d;
            d.x = SK_FIELD(f32, held, 0x38) - self->pos.x;
            d.y = SK_FIELD(f32, held, 0x3C) - self->pos.y;
            d.z = SK_FIELD(f32, held, 0x40) - self->pos.z;
            if (!(d.x * d.x + d.z * d.z + d.y * d.y > 100.0f)) {
                turn = 0.0f;
                goto turned;
            }
            f32 hz = (f32)Vec3_HeadingZDegrees(&d);
            turn = (f32)-((Vec3_HeadingXDegrees((Vec3*)self->matrix) - (x87)hz) + (x87)extra);
            if (turn > 180.0f)
                turn = turn - 360.0f;
            if (-180.0f > turn)
                turn = turn + 360.0f;
            goto turned;
        }
        {
            u8 flip = 0;
            if ((SK_FIELD(u32, held, 0x30) & 0xF) == 2) {
                if (kind == 4)
                    turn = turn + 180.0f;
                else if (kind > 0x13 && kind <= 0x15)
                    flip = 1;
            }
            turn = (f32)(((x87)turn - Vec3_HeadingXDegrees((Vec3*)self->matrix)) + (x87)extra);
            if (flip) {
                while (-90.0f > turn)
                    turn = turn + 360.0f;
                while (turn >= 270.0f)
                    turn = turn - 360.0f;
                if (turn > 90.0f) {
                    turn = turn - 180.0f;
                    off.x = off.x * -1.0f;
                }
            } else {
                while (-180.0f > turn)
                    turn = turn + 360.0f;
                while (turn >= 180.0f)
                    turn = turn - 360.0f;
            }
        }
    turned:
        if (kind == 0x1A || kind == 0x1B || kind == 0x1C) {
            v.x = 0.0f;
            v.y = 0.0f;
            v.z = 0.0f;
            goto move;
        }
    place: {
        off.x = off.x + SK_FIELD(f32, held, 0x38);
        off.y = SK_FIELD(f32, held, 0x3C) + off.y;
        off.z = SK_FIELD(f32, held, 0x40) + off.z;
        g_skScriptJumpOffset_002FBDF0.x = 0.0f;
        g_skScriptJumpOffset_002FBDF0.y = 0.0f;
        g_skScriptJumpOffset_002FBDF0.z = 0.0f;
        x87 a = (Vec3_HeadingXDegrees((Vec3*)self->matrix) + (x87)turn) * (x87)-0.01745329238474369f;
        f32 af = (f32)a;
        f32 s = (f32)Crt_sin_001FA0A4((double)a);
        f32 c = (f32)Crt_cos_001F9FF4((double)af);
        Vec3* o = &g_skScriptPlaceOffset_002FBDE4;
        off.x = off.x + (c * o->x - s * o->z);
        off.y = off.y + o->y;
        off.z = off.z + (c * o->z + s * o->x);
        o->x = 0.0f;
        o->y = 0.0f;
        o->z = 0.0f;
        Vec3 pt = off;
        if ((SK_FIELD(u32, held, 0x30) & 0xF) == 2) {
            // A box: project the anchor (+0x214) onto one of its planes.
            u8* box = SK_FIELD(u8*, held, 0x5C);
            const Vec3* anc = &self->target;
            switch (kind) {
            case 7:
            case 0x10: {
                // Looks for another box of the same group; the result is unused.
                u8* list = SK_FIELD(u8*, self->actor, 0x1A0);
                u8* e = SK_FIELD(u8*, list, 0x6C);
                for (s32 i = 0; i < SK_FIELD(s32, list, 0x34); i++, e += 0x88) {
                    if (e != held && (SK_FIELD(u32, e, 0x30) & 0xC0240) == 0x40040 && SK_FIELD(u16, e, 0x64) == SK_FIELD(u16, held, 0x64))
                        break;
                    list = SK_FIELD(u8*, self->actor, 0x1A0);
                }
                __asm__ volatile("" : : "r"(e));
                const f32* ax = (const f32*)(box + 0x30);
                f32 d = (((anc->z - SK_FIELD(f32, held, 0x40)) * ax[2] + (anc->y - SK_FIELD(f32, held, 0x3C)) * ax[1])
                         + (anc->x - SK_FIELD(f32, held, 0x38)) * ax[0]) - params[4];
                pt.x = anc->x - d * ax[0];
                pt.y = anc->y - d * ax[1];
                pt.z = anc->z - d * ax[2];
                break;
            }
            case 1:
            case 4: {
                const f32* n = (const f32*)(box + 0x10);
                f32 d = 0.0f - (SK_FIELD(f32, box, 0x1C) + SK_FIELD(f32, box, 0xC));
                pt.x = off.x + d * n[0];
                pt.y = n[1] * d + off.y;
                pt.z = n[2] * d + off.z;
                break;
            }
            case 2: {
                const f32* ax = (const f32*)(box + 0x10);
                f32 d = ((anc->z - SK_FIELD(f32, held, 0x40)) * ax[2] + (anc->y - SK_FIELD(f32, held, 0x3C)) * ax[1])
                        + ax[0] * (anc->x - SK_FIELD(f32, held, 0x38));
                pt.x = off.x + d * ax[0];
                pt.y = ax[1] * d + off.y;
                pt.z = ax[2] * d + off.z;
                break;
            }
            case 0x11: {
                const f32* ax = (const f32*)(box + 0x20);
                f32 d = ((anc->z - SK_FIELD(f32, held, 0x40)) * ax[2] + (anc->y - SK_FIELD(f32, held, 0x3C)) * ax[1])
                        + (anc->x - SK_FIELD(f32, held, 0x38)) * ax[0];
                pt.x = off.x + d * ax[0];
                pt.y = d * ax[1] + off.y;
                pt.z = d * ax[2] + off.z;
                break;
            }
            case 0x14: {
                const f32* ax = (const f32*)(box + 0x30);
                f32 d = (ax[0] * (anc->x - SK_FIELD(f32, held, 0x38)) + (anc->z - SK_FIELD(f32, held, 0x40)) * ax[2])
                        + (anc->y - SK_FIELD(f32, held, 0x3C)) * ax[1];
                pt.x = off.x + ax[0] * d;
                pt.y = d * ax[1] + off.y;
                pt.z = d * ax[2] + off.z;
                break;
            }
            case 0x15: {
                f32 oy = off.y - (SK_FIELD(f32, box, 0x1C) + SK_FIELD(f32, box, 0xC));
                const f32* ax = (const f32*)(box + 0x30);
                f32 d = (ax[0] * (anc->x - SK_FIELD(f32, held, 0x38)) + (anc->z - SK_FIELD(f32, held, 0x40)) * ax[2])
                        + (anc->y - SK_FIELD(f32, held, 0x3C)) * ax[1];
                pt.x = off.x + ax[0] * d;
                pt.y = ax[1] * d + oy;
                pt.z = ax[2] * d + off.z;
                break;
            }
            }
        }
        v.x = pt.x - self->target.x;
        v.y = pt.y - self->target.y;
        v.z = pt.z - self->target.z;
    }
    move: {
        inst = (u8*)self->anim;
        f32 rem = frames - SK_FIELD(f32, inst, 0x54);
        if (0.0f >= rem) {
            if (v.y * v.y + v.x * v.x + v.z * v.z > 9.0f)
                SK_FIELD(u32, inst, 0x44) |= 0x10;
            return 1.0f;
        }
        if (SK_FIELD(f32, inst, 0x40) > rem)
            rem = SK_FIELD(f32, inst, 0x40);
        f32 k = 1.0f / rem;
        v.z = v.z * k;
        v.x = v.x * k;
        v.y = v.y * k;
        f32 t = k * turn;
        v.x = SK_FIELD(f32, inst, 0x40) * v.x;
        v.y = SK_FIELD(f32, inst, 0x40) * v.y;
        v.z = SK_FIELD(f32, inst, 0x40) * v.z;
        SK_FIELD(f32, self, 0x6B0) = v.x;
        SK_FIELD(f32, self, 0x6B4) = v.y;
        SK_FIELD(f32, self, 0x6B8) = v.z;
        t = t * SK_FIELD(f32, self->anim, 0x40);
        SK_FIELD(f32, self, 0x6BC) = 0.0f - t;
        SK_FIELD(f32, self, 0x6C0) = 0.0f;
        SK_FIELD(f32, self, 0x6AC) = (f32)((x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0));
        SK_FIELD(u32, self, 0x5F8) &= 0xFFFFFFF7;
        SkAI* next = self->chainNext;
        if (next == NULL || (SK_FIELD(u8, next, 0x5DB) & 0x40))
            return 1.0f;
        SkAI_SetMotion(self, v, t, 1);
        return 1.0f;
    }
    }
    case 0x6D:
        return (x87)SK_FIELD(f32, self, 0x20C);
    case 0x6E: {
        f32 r2 = SK_FIELD(f32, self, 0x210) * SK_FIELD(f32, self, 0x210) + SK_FIELD(f32, self, 0x208) * SK_FIELD(f32, self, 0x208);
        return Crt_sqrt_001F91A8((double)r2);
    }
    case 0x68: {
        SkAI* p = self->chainParent;
        if (p != NULL)
            SK_FIELD(void*, self, 0x29C) = SK_FIELD(void*, p, 0x29C);
        return 1.0f;
    }
    case 0x6C: {
        SkAI* p = self->chainParent;
        if (p == NULL)
            return 1.0f;
        SkAI* t = SK_FIELD(SkAI*, p, 0x664);
        SK_FIELD(SkAI*, self, 0x664) = t;
        if (!(SK_FIELD(u8, g_skGamePointers_002EEC54, 0) & 0x10)) {
            SkActor* a = self->actor;
            SkActor* b = t->actor;
            if (a->typeInfo->m_2C == b->typeInfo->m_2C)
                a->brain->faction->Check_0009C298(b->brain->faction);   // result unused
        }
        SK_FIELD(SkAI*, self, 0x660) = SK_FIELD(SkAI*, self, 0x664);
        return 1.0f;
    }
    case 0x69: {
        u8* held = SK_FIELD(u8*, self, 0x29C);
        if (held != NULL)
            SK_FIELD(u16, held, 0x64) = 0;
        return 1.0f;
    }
    case 0x61:
        return SkVec3_Distance_00011030(&self->pos, &SK_FIELD(Vec3, self, 0x1FC));
    case 0x62:
        return (x87)SK_FIELD(f32, self, 0x200) - (x87)self->pos.y;
    case 0xC6:
        g_skScriptJumpOffset_002FBDF0.x = params[0];
        g_skScriptJumpOffset_002FBDF0.y = params[1];
        g_skScriptJumpOffset_002FBDF0.z = params[2];
        return 1.0f;
    case 0x39:
        g_skScriptPlaceOffset_002FBDE4.x = params[0];
        g_skScriptPlaceOffset_002FBDE4.y = params[1];
        g_skScriptPlaceOffset_002FBDE4.z = params[2];
        return 1.0f;
    case 0xC7: {
        u8* held = SK_FIELD(u8*, self, 0x29C);
        if (held == NULL)
            return 0.0f;
        return Crt_sqrt_001F91A8((double)Vec3_DistanceSqXZ_000691BB(&SK_FIELD(Vec3, held, 0x38), &self->pos));
    }
    case 0xC8: {
        SkAI* o = SK_FIELD(SkAI*, self, 0x664);
        if (o == NULL)
            return 0.0f;
        return Crt_sqrt_001F91A8((double)Vec3_DistanceSqXZ_000691BB(&o->pos, &self->pos));
    }
    case 0xC9:
        return Crt_sqrt_001F91A8((double)Vec3_DistanceSqXZ_000691BB(&SK_FIELD(Vec3, self, 0x1FC), &self->pos));
    case 0xEF: {
        u8* held = SK_FIELD(u8*, self, 0x29C);
        if (held == NULL)
            return 0.0f;
        return Crt_sqrt_001F91A8((double)Vec3_DistanceSq_0006918E(&SK_FIELD(Vec3, held, 0x38), &self->pos));
    }
    case 0xEE: {
        SkAI* o = SK_FIELD(SkAI*, self, 0x664);
        if (o == NULL)
            return 0.0f;
        return Crt_sqrt_001F91A8((double)Vec3_DistanceSq_0006918E(&o->pos, &self->pos));
    }
    case 0xED:
        return Crt_sqrt_001F91A8((double)Vec3_DistanceSq_0006918E(&SK_FIELD(Vec3, self, 0x1FC), &self->pos));
    case 0xCA: {
        // Elevation (degrees) of the held object.
        u8* held = SK_FIELD(u8*, self, 0x29C);
        if (held == NULL)
            return 0.0f;
        x87 d = Crt_sqrt_001F91A8((double)Vec3_DistanceSqXZ_000691BB(&SK_FIELD(Vec3, held, 0x38), &self->pos));
        held = SK_FIELD(u8*, self, 0x29C);
        return Crt_atan_001FA81C((double)(((x87)SK_FIELD(f32, held, 0x3C) - (x87)self->pos.y) / d)) * (x87)57.2957763671875f;
    }
    case 0xCB: {
        SkAI* o = SK_FIELD(SkAI*, self, 0x664);
        if (o == NULL)
            return 0.0f;
        x87 d = Crt_sqrt_001F91A8((double)Vec3_DistanceSqXZ_000691BB(&o->pos, &self->pos));
        o = SK_FIELD(SkAI*, self, 0x664);
        return Crt_atan_001FA81C((double)(((x87)o->pos.y - (x87)self->pos.y) / d)) * (x87)57.2957763671875f;
    }
    case 0xCC: {
        x87 d = Crt_sqrt_001F91A8((double)Vec3_DistanceSqXZ_000691BB(&SK_FIELD(Vec3, self, 0x1FC), &self->pos));
        return Crt_atan_001FA81C((double)(((x87)SK_FIELD(f32, self, 0x200) - (x87)self->pos.y) / d)) * (x87)57.2957763671875f;
    }
    case 0x4F:
        SK_FIELD(f32, self, 0x388) = Sk_Fld(params[0]);
        return 0.0f;
    case 0x60:
    case 0x6A:
    case 0x6B: {
        // Jump to the stored point (+0x1FC), the held object or +0x664.
        const Vec3* to;
        if (op == 0x60) {
            to = &SK_FIELD(Vec3, self, 0x1FC);
        } else if (op == 0x6A) {
            u8* held = SK_FIELD(u8*, self, 0x29C);
            if (held == NULL)
                return 1.0f;
            to = &SK_FIELD(Vec3, held, 0x38);
        } else {
            SkAI* o = SK_FIELD(SkAI*, self, 0x664);
            if (o == NULL)
                return 1.0f;
            to = &o->pos;
        }
        f32 speed = params[0];
        if (0.0f > speed)
            speed = SK_FIELD(f32, self, 0x388);
        Sk_ScriptLaunch(self, self, to, speed);
        return 1.0f;
    }
    case 0xBB:
    case 0xB7:
    case 0xBA: {
        // The same for chain member (cmd >> 8) & 0xF.
        const Vec3* to;
        if (op == 0xBB) {
            to = &SK_FIELD(Vec3, self, 0x1FC);
        } else if (op == 0xB7) {
            u8* held = SK_FIELD(u8*, self, 0x29C);
            if (held == NULL)
                return 1.0f;
            to = &SK_FIELD(Vec3, held, 0x38);
        } else {
            SkAI* o = SK_FIELD(SkAI*, self, 0x664);
            if (o == NULL)
                return 1.0f;
            to = &o->pos;
        }
        SkAI* m = Sk_ChainMember(self, ((s32)cmd >> 8) & 0xF);
        if (m == NULL)
            return 1.0f;
        f32 speed = params[0];
        if (0.0f > speed)
            speed = SK_FIELD(f32, self, 0x388);
        Sk_ScriptLaunch(self, m, to, speed);
        SkAI_ApplyVelocity(m);
        return 1.0f;
    }
    case 0xEA:
        SK_FIELD(f32, self, 0x698) = Sk_Fld(params[0]);
        return 0.0f;
    case 0x5F:
        return (f32)((SK_FIELD(u8, self, 0x5E3) & 0x10) ? 1.0f : 0.0f);
    case 0x66:
        return (x87)SK_FIELD(f32, self, 0x5E4);
    case 0x6F:
        return Sk_WrapDegrees_00017DEF((f32)((x87)SK_FIELD(f32, self, 0x5E4) - self->m_5F0(0x26, self, 0)));
    case 0x65:
        return (x87)SK_FIELD(f32, self, 0x358);
    case 0x3A:
        return (x87)SK_FIELD(f32, self, 0x338);
    case 0x3B:
        return (x87)SK_FIELD(f32, self, 0x35C) - (x87)self->pos.y;
    case 0x22: {
        // True when no enemy (state 0xB, flags 0x400200 clear) is within the
        // fight range (425 / 525 with +0x5E0 bit 1, 100 less with bit 2).
        if (SK_FIELD(s32, g_skDebugSettings_002EF594, 0x314) == 3)
            return 1.0f;
        u32 f = SK_FIELD(u32, self, 0x5E0);
        f32 range = 425.0f;
        if (f & 1)
            range = 525.0f;
        if (f & 2)
            range = range - 100.0f;
        SkAI* t = SK_FIELD(SkAI*, self, 0x660);
        if (t != NULL && !(t->flags5D4 & 0x400200)) {
            u32 tf = t->flags5D4;
            f32 d2 = (f32)Vec3_DistanceSq_0006918E(&t->pos, &self->pos);
            f32 r = range;
            if ((tf & 0x400) && !(tf & 0x400000))
                r = r + 100.0f;
            if (r * r > d2)
                return 1.0f;
        }
        SkAI* found[3];
        s32 n = SkAI_FindActorsInRange(self, &self->pos, range, 0xB, -210.0f, 180.0f, 3, 0, 0, found, NULL);
        if (n == 0)
            return 0.0f;
        for (s32 i = 0; i < n; i++)
            if (!(found[i]->flags5D4 & 0x400200))
                return 1.0f;
        return 0.0f;
    }
    case 0x20:
        return SkAI_FindActorsInRange(self, &self->pos, 225.0f, 0xB, -210.0f, 180.0f, 1, 0, 0, NULL, NULL) != 0 ? 1.0f : 0.0f;
    case 0x21: {
        SkAI* found[3];
        s32 n = SkAI_FindActorsInRange(self, &self->pos, 275.0f, 0xB, -210.0f, 180.0f, 3, 1, 0, found, NULL);
        for (s32 i = 0; i < n; i++)
            if (!(found[i]->flags5D4 & 0x400))
                return 0.0f;
        return n != 0 ? 1.0f : 0.0f;
    }
    case 0x46: {
        x87 r = (x87)(s32)(rand() & 0xFFF) * (x87)0.00024420025874860585f;
        g_skScriptRandom_002FBDE0 = (f32)r;
        return r;
    }
    case 0x45:
        return (x87)g_skScriptRandom_002FBDE0;
    case 0x5A:
        return SK_FIELD(f32, self, 0x360) > 0.0f ? 1.0f : 0.0f;
    case 0x5C:
        if (!(SK_FIELD(u8, self, 0x5DB) & 4))
            return 0.0f;
        return SK_FIELD(f32, self, 0x364) > -30.0f ? 1.0f : 0.0f;
    case 0x4B: {
        // Bearing (degrees, cached in +0x2B0 until reset to 10000) of the AI
        // seen from the path (+0x2A4) or held object, against its heading.
        u8* obj = SK_FIELD(u8*, self, 0x2A4);
        if (obj == NULL) {
            obj = SK_FIELD(u8*, self, 0x29C);
            if (obj == NULL)
                return 0.0f;
        }
        if (SK_FIELD(f32, self, 0x2B0) == 10000.0f) {
            f32 h = (f32)Vec3_HeadingZDegrees(&SK_FIELD(Vec3, obj, 0x48));
            x87 a = Atan2_00027528(self->pos.x - SK_FIELD(f32, obj, 0x38), self->pos.z - SK_FIELD(f32, obj, 0x40)) * (x87)57.2957763671875f
                    - (x87)h;
            f32 r = (f32)a;
            if ((x87)-180.0f > a) {
                do
                    r = r + 360.0f;
                while (-180.0f > r);
            }
            while (r >= 180.0f)
                r = r - 360.0f;
            SK_FIELD(f32, self, 0x2B0) = r;
        }
        return (x87)SK_FIELD(f32, self, 0x2B0);
    }
    case 0x4C: {
        // True when the path (or held object) lies within 45 degrees of the
        // stick direction (+0x5E4).
        if (!(SK_FIELD(u8, self, 0x5E0) & 0xF))
            return 0.0f;
        u8* obj = SK_FIELD(u8*, self, 0x2A4);
        if (obj == NULL) {
            obj = SK_FIELD(u8*, self, 0x29C);
            if (obj == NULL)
                return 0.0f;
        }
        f32 a = SK_FIELD(f32, self, 0x5E4) + 180.0f;
        Vec3 dir = *(Vec3*)&self->matrix[8];
        Vec3_RotateYApprox(&dir, a);
        Vec3 d;
        d.x = SK_FIELD(f32, obj, 0x38) - self->pos.x;
        d.y = 0.0f;
        d.z = SK_FIELD(f32, obj, 0x40) - self->pos.z;
        f32 len = (f32)SkVec3_Length_00019E36(&d);
        f32 c = (d.x * dir.x + dir.z * d.z) + dir.y * 0.0f;
        return c / len > 0.707f ? 1.0f : 0.0f;
    }
    case 0x49: {
        // The path's (or held object's) heading relative to the AI's, cached
        // in +0x2A8 until reset to 10000.
        u8* obj = SK_FIELD(u8*, self, 0x2A4);
        if (obj == NULL) {
            obj = SK_FIELD(u8*, self, 0x29C);
            if (obj == NULL)
                return 0.0f;
        }
        if (SK_FIELD(f32, self, 0x2A8) == 10000.0f) {
            f32 h = (f32)Vec3_HeadingZDegrees(&SK_FIELD(Vec3, obj, 0x48));
            x87 a = (x87)h - Vec3_HeadingXDegrees((Vec3*)self->matrix);
            f32 r = (f32)a;
            if ((x87)-180.0f > a) {
                do
                    r = r + 360.0f;
                while (-180.0f > r);
            }
            while (r >= 180.0f)
                r = r - 360.0f;
            SK_FIELD(f32, self, 0x2A8) = r;
        }
        return (x87)SK_FIELD(f32, self, 0x2A8);
    }
    case 0xEC: {
        // Bearing of the target (+0x668) relative to the AI's heading, cached
        // in +0x2AC until reset to 10000.
        SkAI* t = SK_FIELD(SkAI*, self, 0x668);
        if (t == NULL)
            return 0.0f;
        if (SK_FIELD(f32, self, 0x2AC) == 10000.0f) {
            Vec3 p = t->pos;
            f32 dx = (f32)((x87)p.x - (x87)self->pos.x);
            f32 dz = 0.0f - (p.z - self->pos.z);
            f32 a = (f32)-(Atan2_00027528(dx, dz) * (x87)57.2957763671875f);
            f32 r = (f32)((x87)a - Vec3_HeadingXDegrees((Vec3*)self->matrix));
            if (r > 180.0f) {
                do
                    r = r - 360.0f;
                while (r > 180.0f);
            }
            while (-180.0f > r)
                r = r + 360.0f;
            SK_FIELD(f32, self, 0x2AC) = r;
        }
        return (x87)SK_FIELD(f32, self, 0x2AC);
    }
    case 0x37:
    case 0x38:
    case 0x3C: {
        // The player's stick against the wall found by SkAI_ProbeWall: 0 when
        // pushing away from it; within 30 degrees of it 0x3C is true, else
        // 0x37 true, 0x38 true when pushing to its left.
        if (g_skGamePointers_002EEC54->playerActor->ai != self)
            return 0.0f;
        if (!(SK_FIELD(u8, self, 0x5D9) & 0x80))
            return 0.0f;
        if (g_skInputDirIndex[SK_FIELD(u32, self, 0x5E0) & 0xF] < 0)
            return 0.0f;
        f32 c = (f32)Crt_cos_001F9FF4((double)((x87)SK_FIELD(f32, self, 0x5E4) * (x87)0.01745329238474369f));
        f32 ns = (f32)-Crt_sin_001FA0A4((double)((x87)SK_FIELD(f32, self, 0x5E4) * (x87)0.01745329238474369f));
        const f32* m = self->matrix;
        f32 fx = (m[8] * c + m[4] * 0.0f) + m[0] * ns;
        f32 fz = (m[2] * ns + m[10] * c) + m[6] * 0.0f;
        const Vec3* w = SkAI_ProbeWall(self);
        f32 dot = fx * w->x + fz * w->z;
        if (0.0f > dot)
            return 0.0f;
        if (0.866f > dot) {
            if (cmd == 0x37)
                return 1.0f;
            if (cmd == 0x3C)
                return 0.0f;
            if (0.0f > fx * w->z - fz * w->x)
                return 1.0f;
        }
        return cmd == 0x3C ? 1.0f : 0.0f;
    }
    case 0x98: {
        // Sweeps from +0x808 back along the forward row (+0x60), 90 (120 on a
        // type 0x11 vehicle) long, with the collider radius +0xEC zeroed.
        SkActor* actor = self->actor;
        f32 reach = 90.0f;
        if (SkOpaque(actor) != NULL && actor->link != NULL && SK_FIELD(s32, SK_FIELD(u8*, actor->link, 0x144), 0x28) == 0x11)
            reach = 120.0f;
        Vec3 from = SK_FIELD(Vec3, self, 0x808);
        Vec3 dir = *(Vec3*)&self->matrix[8];
        f32 k = 0.0f - reach;
        Vec3 to;
        to.x = from.x + dir.x * k;
        to.y = from.y + dir.y * k;
        to.z = from.z + dir.z * k;
        u8* col = SK_FIELD(u8*, actor, 0x1B0);
        f32 saved = SK_FIELD(f32, col, 0xEC);
        SK_FIELD(f32, col, 0xEC) = 0.0f;
        SkSweep_00047263(&from, &to, 0.0f, 0, 0, 0, SK_FIELD(void*, self->actor, 0x1B0), 0xF000, 0x40081000, 0, 0, 0, 0);
        SK_FIELD(f32, SK_FIELD(u8*, self->actor, 0x1B0), 0xEC) = saved;
        return (SK_FIELD(u8, SK_FIELD(u8*, self->actor, 0x1B0), 0xBC) & 1) ? 1.0f : 0.0f;
    }
    case 0x63:
        return 1.0f;
    case 0x9E:
    case 0x9F:
        return 0.0f;
    }
    return 0.0f;
}

// ---------------------------------------------------------------------------
// Construction, destruction and the sound slots (0x0007AC8F-0x0007AF14).

extern "C" char* strncpy(char* dst, const char* src, u32 n);   // 0x001FA350
// Forgets the actor in the table at 0x00307138 (another file).
void Sk_ForgetActor_000BB050(SkActor* actor);
PON_REF(0x000BB050, &Sk_ForgetActor_000BB050);
// FightAI.h's FightActorAI::DeleteFightAI on this AI.
struct SkFightActorAIDel {
    void DeleteFightAI_0005E7C6();
};
PON_REF(0x0005E7C6, &SkFightActorAIDel::DeleteFightAI_0005E7C6);

// PON_TEST: conv=thiscall args=0x4C000000,ptr,int,{0|1|2|0xFF} ret=ptr seeds=128 stub=0x00046D5B:{0x41800000|0}
// PON_TEST: poke=0x4C00004C:{0|0x4C100000|0x4C100000} poke=0x4C100004:{2|5} poke=0x00000004:3
PON_FUNC(0x0007AC8F) SkAI* __thiscall SkAI_Construct(SkAI* self, SkActionTable* table, const char* name, s32 unused,
                                                     u8 flag) {
    VectorConstructorIterator_00011087((u8*)self + 0x38C, 0x30, 2, (void*)SkHkVector4_Construct_000FA33B);
    VectorConstructorIterator_00011087((u8*)self + 0x754, 0xC, 0xE, (void*)SkHkVector4_Construct_000FA33B);
    self->model = NULL;
    u8* defs = SK_FIELD(u8*, table, 0x4C);
    self->m_6EC = defs != NULL ? defs : NULL;
    s32 n = SK_FIELD(s32, self->m_6EC, 4);
    void* mats = operator new(n << 6, SKELETON_CPP, 0x1EAD);
    if (mats != NULL)
        VectorConstructorIterator_00011087(mats, 0x40, n, (void*)SkHkVector4_Construct_000FA33B);
    else
        mats = NULL;
    SK_FIELD(void*, self, 0x7FC) = mats;
    self->fightAI = NULL;
    self->skeleton = NULL;
    self->boneStates = NULL;
    self->m_604 = NULL;
    self->m_608 = 0;
    Mat4_SetIdentity_00068257((Mat4*)((u8*)self + 0x60C));
    self->m_5F0 = NULL;
    self->actor = NULL;
    SK_FIELD(u32, self, 0x5E8) = 0;
    strncpy((char*)self + 0x840, name, 0xB);
    SK_FIELD(u32, self, 0x5F8) ^= (((u32)flag << 1) ^ SK_FIELD(u32, self, 0x5F8)) & 2;
    self->actionTable = table;
    SK_FIELD(u8, self, 0x84B) = 0;
    SK_FIELD(void*, self, 0x6D4) = NULL;
    SK_FIELD(void*, self, 0x6D8) = NULL;
    SK_FIELD(s32, self, 0x6DC) = 0;
    self->m_604 = NULL;
    self->boneStates = NULL;
    u32* slots = &SK_FIELD(u32, self, 0x3EC);
    for (s32 i = 0; i < 8; i++)
        slots[i] = 0xFFFF;
    SkAI_InitSkeleton(self);
    SkAI_Reinit(self);
    return self;
}

// PON_TEST: conv=thiscall ret=void seeds=128 poke=0x002EEC5C:0x4A800000 poke=0x4A8002AC:0x4A900000
// PON_TEST: poke=0x4A90009C:{0x4F000100|0|0x4B300000} poke=0x4F0008FC:{0|0x4B000000} poke=0x4F000700:{0|0x4B100000}
// PON_TEST: poke=0x4F000704:{0|0x4B200000}
PON_FUNC(0x0007ADF3) void __thiscall SkAI_Destruct(SkAI* self) {
    Sk_ForgetActor_000BB050(self->actor);
    if (SK_FIELD(void*, self, 0x7FC) != NULL)
        operator delete(SK_FIELD(void*, self, 0x7FC));
    if (self->boneStates != NULL)
        operator delete(self->boneStates);
    if (self->m_604 != NULL)
        operator delete(self->m_604);
    SkAI** focus = &SK_FIELD(SkAI*, SK_FIELD(SkCamBlender*, g_skViewport_002EEC5C, 0x2AC), 0x9C);
    if (*focus == self)
        *focus = NULL;
    ((SkFightActorAIDel*)self)->DeleteFightAI_0005E7C6();
    self->model = NULL;
    SkAI_ResetUnchained(self, 0);
}

// PON_TEST: conv=thiscall args={0xFFFFFFFF|5|0x80012345|0x80012345|0},{7|0x10007|0xFFFF} ret=void seeds=256
// PON_TEST: poke=0x4F0004EC:{0xFFFF|0x30002|0x30002|0x30002|0x30002} poke=0x4F0004F0:{0xFFFF|0x30002|0x30002|0x30002|0x30002} poke=0x4F0004F4:{0xFFFF|0x30002|0x30002|0x30002|0x30002}
// PON_TEST: poke=0x4F0004F8:{0xFFFF|0x30002|0x30002|0x30002|0x30002} poke=0x4F0004FC:{0xFFFF|0x30002|0x2FFFF} poke=0x4F000500:{0xFFFF|0x30002|0x30002|0x30002|0x30002}
// PON_TEST: poke=0x4F000504:{0xFFFF|0x30002|0x30002|0x30002|0x30002} poke=0x4F000508:{0xFFFF|0x30002|0x30002|0x30002|0x30002}
PON_FUNC(0x0007AE65) void __thiscall SkAI_AddSound(SkAI* self, s32 id, s32 sub) {
    if (id == -1)
        return;
    u16* slots = &SK_FIELD(u16, self, 0x3EC);
    u32 i;
    for (i = 0; i < 8; i++) {
        if (slots[i * 2] == 0xFFFF) {
            SK_FIELD(u32, self, 0x3EC + i * 4) = ((u32)(u16)sub << 16) | (u16)id;
            break;
        }
    }
    if (i == 8) {
        SkAI_StopSound(self, 0);
        SK_FIELD(u32, self, 0x408) = ((u32)(u16)sub << 16) | (u16)id;
    }
}

// PON_TEST: conv=thiscall args={2|5|0xFFFF|0x10002},{3|0|0xFFFF} ret=void seeds=192
// PON_TEST: poke=0x4F0004EC:{0x30002|5} poke=0x4F0004F0:{0x30002|0xFFFF0005} poke=0x4F0004F4:{0x30005|0xFFFF}
// PON_TEST: poke=0x4F0004F8:{0x30002|0} poke=0x4F0004FC:{0x30002|0xFFFFFFFF} poke=0x4F000500:{0x30002|0x2}
// PON_TEST: poke=0x4F000504:{0xFFFF|0x30002} poke=0x4F000508:{0xFFFFFFFF|0x30002}
PON_FUNC(0x0007AEC5) void __thiscall SkAI_StopSoundById(SkAI* self, s32 id, s32 sub) {
    u16* slots = &SK_FIELD(u16, self, 0x3EC);
    for (u32 i = 0; i < 8; i++) {
        if (id == (s32)slots[i * 2] && sub == (s32)slots[i * 2 + 1]) {
            SkAI_StopSound(self, i);
            return;
        }
    }
}

// PON_TEST: args={2|9|0|1},int,int,ptr ret=void seeds=64
PON_FUNC(0x0007AEF6) void Sk_SoundEvent(s32 event, s32 sub, s32 id, SkAI* ai) {
    switch (event) {
    case 2:
        break;
    case 9:
        SkAI_StopSoundById(ai, id, sub);
        break;
    }
}

// ---------------------------------------------------------------------------
// The event runner (0x0007AF15).

// The counter search's range and attack-start window (.data, tunable).
PON_DATA(0x002D06B0) f32 g_skCounterFrames_002D06B0 = 2.0f;
PON_DATA(0x002D079C) f32 g_skCounterRange_002D079C = 360.0f;

// Unless factions are ignored (game pointers byte 0 bit 0x10), `other`'s
// faction is checked against this AI's when both have the same type id
// (the result is not used).
static inline void Sk_CheckAlly(SkAI* self, SkAI* other) {
    if (!(SK_FIELD(u8, g_skGamePointers_002EEC54, 0) & 0x10)) {
        SkActor* o = other->actor;
        SkActor* me = self->actor;
        if (o->typeInfo->m_2C == me->typeInfo->m_2C)
            o->brain->faction->Check_0009C298(me->brain->faction);
    }
}

// The counter search took `t`: counts it, remembers its animation and frame.
static inline void Sk_TakeCounter(SkAI* self, SkAI* t) {
    if (SkOpaque(g_skGamePointers_002EEC54) != NULL)
        SK_FIELD(s32, g_skGamePointers_002EEC54, 0x1F4)++;
    SK_FIELD(SkAI*, self, 0x674) = t;
    Sk_CheckAlly(self, t);
    SK_FIELD(u32, self, 0x678) = SK_FIELD(u32, t->anim, 0x34);
    SK_FIELD(u32, self, 0x67C) = SK_FIELD(u32, t->anim, 0x54);
}

// True when the AI's animation is still `g_skCounterFrames` frames before its
// hit frame (animation +0x60 -> +0xC).
static inline bool Sk_EarlyInAttack(u8* anim) {
    return 0.0f - g_skCounterFrames_002D06B0 > SK_FIELD(f32, anim, 0x54) - (f32)SK_FIELD(s16, SK_FIELD(u8*, anim, 0x60), 0xC);
}

// Ss_PlayHitEffects / Ss_PlayWeaponSound (another file): effect or sound `id`
// at a point for the AI, its actor and animation.
void Sk_PlayHitEffects_0002CD9D(u32 id, f32 x, f32 y, f32 z, SkAI* ai, SkActor* actor, SkAnimInst* inst);
PON_REF(0x0002CD9D, &Sk_PlayHitEffects_0002CD9D);
void Sk_PlayWeaponSound_0002D0DD(u32 id, f32 x, f32 y, f32 z, SkAI* ai, SkActor* actor, SkAnimInst* inst);
PON_REF(0x0002D0DD, &Sk_PlayWeaponSound_0002D0DD);

// Limits a turn step to [-7, 7] degrees (NaN gives -7).
static inline f32 Sk_LimitTurn(f32 v) {
    f32 m = v > -7.0f ? v : -7.0f;
    if (7.0f > m)
        return v > -7.0f ? v : -7.0f;
    return 7.0f;
}

// Lets the strafe angle (+0x65C) decay towards 0.
static inline void Sk_DecayStrafe(SkAI* self, f32 ft) {
    f32 m = SK_FIELD(f32, self, 0x65C);
    f32 d = ft * 0.050000001f * m;
    f32 f3 = ft * 3.0f;
    if (m > 0.0f) {
        d = d + f3;
        SK_FIELD(f32, self, 0x65C) = SK_FIELD(f32, self, 0x65C) - d;
        if (0.0f > SK_FIELD(f32, self, 0x65C))
            SK_FIELD(f32, self, 0x65C) = 0.0f;
    } else {
        d = d - f3;
        SK_FIELD(f32, self, 0x65C) = SK_FIELD(f32, self, 0x65C) - d;
        if (SK_FIELD(f32, self, 0x65C) > 0.0f)
            SK_FIELD(f32, self, 0x65C) = 0.0f;
    }
}

// XBDebug_Printf (another file).
void Sk_DebugPrintf_00156F2E(const char* format, ...);
PON_REF(0x00156F2E, &Sk_DebugPrintf_00156F2E);

// Sets frame-dependent state after a frame jump: past the definition's turn
// frame (+0x28) the instance takes its turn (+8 -> +0x214).
static inline void Sk_CheckTurnFrame(SkAnimInst* ni) {
    u8* def = SK_FIELD(u8*, ni, 0x38);
    if (def != NULL && SK_FIELD(s16, def, 0x28) >= 0 && SK_FIELD(f32, ni, 0x54) >= (f32)SK_FIELD(s16, def, 0x28))
        SK_FIELD(u32, ni, 0x214) = SK_FIELD(u32, def, 8);
}

// Caps the fade-outs of the instances after `ni` at its fade-in rate.
static inline void Sk_CapFadeOuts(SkAnimInst* ni) {
    for (u8* e = SK_FIELD(u8*, ni, 0x208); e != NULL; e = SK_FIELD(u8*, e, 0x208)) {
        if (0.0f > SK_FIELD(f32, e, 0x50)) {
            f32 m = 0.0f - SK_FIELD(f32, ni, 0x50);
            if (SK_FIELD(f32, e, 0x50) > m)
                SK_FIELD(f32, e, 0x50) = m;
        }
    }
}

// True when the angle `d` lies in [r[0], r[1]] (wrapping when r[0] > r[1]).
static inline bool Sk_InAngleRange(f32 d, const f32* r) {
    if (d >= r[0] && r[1] >= d)
        return true;
    if (!(r[0] > r[1]))
        return false;
    if (d >= r[0])
        return true;
    return r[1] >= d;
}

// The height of the AI's model base (model +0x1C -> +4, else its bone
// definitions' +0x4C).
static inline f32 Sk_ModelBase(SkAI* ai) {
    if (ai->model != NULL)
        return SK_FIELD(f32, SK_FIELD(u8*, ai->model, 0x1C), 4);
    return SK_FIELD(f32, ai->m_6EC, 0x4C);
}

// Compares an actor type id (+0x144 -> +0x44) with ((w & 0xFF00) << 8) |
// (w & 0xFF): the whole id when a class byte is given, else the low byte (7
// also accepts 8).
static inline bool Sk_TypeMatches(u32 v, SkActor* actor) {
    if (v & 0xFF0000)
        return v == SK_FIELD(u32, actor->typeInfo, 0x44);
    u32 k = SK_FIELD(u32, actor->typeInfo, 0x44) & 0xFF;
    if (v == k)
        return true;
    if (v != 7)
        return false;
    return k == 8;
}

// Camera views used by the camera action (another file): CTargetLockCamera
// and CSpecialMoveCamLinkUp.
struct SkCamLink {
    void Release_0004E95F(s32 frames);
    void ClearC5_0004EE1A();
};
PON_REF(0x0004E95F, &SkCamLink::Release_0004E95F);
PON_REF(0x0004EE1A, &SkCamLink::ClearC5_0004EE1A);

// The "events disabled" switch (byte; set elsewhere).
PON_DATA(0x002FBE00) u8 g_skNoEvents_002FBE00;

// The callback (+0x5F0) with the low half of the event word; its result
// stays unrounded in ST0.
static inline x87 Sk_EventCallback(SkAI* self, u32 w, const void* arg) {
    return self->m_5F0((s32)(w & 0xFFFF), self, (s32)arg);
}

// Runs an animation's event program: 32-bit words, the top five bits (signed)
// the kind: frame windows and flag tests guard blocks (a skip offset follows
// the test; a following 0x586F0000 word starts the else part), flag updates,
// target and point searches, and the actions (kinds 10-13, (w >> 16) & 0x7F).
// The moves and turn collected are applied at the end (flags bit 0x80).
// Fixture: random event programs over fixed objects, generated (eight successive generations
// of the generator's output follow; a poke's random choice is seeded by its position in the
// spec, so the earlier generations stay, and for an address poked twice the later poke wins).
// The last line adds targeted inputs (2026-10-15); the edits before it replace one element
// of a list by another (same length: seeds that did not draw that element keep their inputs):
// - attacker +0x674 may be O3 (0x4B400000, last line): it targets this AI, has no chain links
//   and one animation at frame 8 of a hit at frame 10 (window end 15) with hit angle -180, so
//   the counter timing (0x1C) gets a speed ratio in (0, 1) and the block (0x1F) an angle
//   below -180;
// - +0x7F4 may be 10 (above +0x7E8: hit effect point 0xC);
// - FModF may return a negative remainder (negative dividend): action 0x0A's phase below 0;
// - ACT2's program (0x40100180) calls an action more often: calls nested 15 deep;
// - word 5's else markers are angles 270, 300 and -270: action 0x64 read 1e15 there as its
//   turn and wrapped it forever (timeouts);
// - SkAI_UpdateAnim (it runs the new animation's events) may change the target +0x660.
// Still inconclusive (timeouts alike in both builds): inconsistent random links (the
// target's chain parent +0x684 is this AI while this AI has no chain child: action 0x0E
// walks the parents forever; the second animation is the list head but its +0x20C names the
// first: the fade cap walks a self-loop) and a program that jumped into random memory.
// PON_FIXTURE events: poke=0x002FBE00:{0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x1} poke=0x002EEC5C:0x4A800000 poke=0x002EEC54:0x4A000000 poke=0x002EF594:0x4A400000 poke=0x002EA6D8:0x4AB00000 poke=0x002FBDC0:{0x0|0x0|0x0|0x0|0xFFFFFFFF} poke=0x002EECA4:{0x3D088889|0x3F800000} poke=0x4A8002B0:{0x3D088889|0x3F800000} poke=0x4A800278:{0x4C000000|0x4C000000|0x0} poke=0x4A8002AC:0x4A900000 poke=0x4A90009C:0x0 poke=0x4A000000:{0x0|0x10} poke=0x4A0001E0:{0x0|0x6|0x80004} poke=0x4A400314:{0x0|0x3} poke=0x4F000350:{0x0|0x0|0x0|0x0|0x0|0x0|0x0|0xFFFFFFEC} poke=0x4F00051C:{0x4C000000|0x4C000000|0x4C000000|0x4C000000|0x4C000000|0x0} poke=0x4F000520:0x4C700000 poke=0x4F0006F0:{0x23F1D|0x23F1D|0x23F1D|0x0} poke=0x4F0006B8:{0x0|0x4C800000} poke=0x4F0006F4:{0x3F800000|0x40000000} poke=0x4F0007EC:0x4C900000 poke=0x4F0007D4:{0x4D000000|0x4D000000|0x4D000000|0x4D000000|0x4D600000} poke=0x4F000760:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000764:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000768:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000774:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F00076C:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000780:{0x0|0x0|0x4B200000} poke=0x4F000784:{0x0|0x0|0x4B100000} poke=0x4F000788:0x0 poke=0x4F0006D4:{0x0|0x4|0x80000|0x100|0x1104|0x400000|0x80804|0x8000|0x804|0x900} poke=0x4F0006D8:{0x0|0x20FE4000|0x8000000|0x2000000|0x80000} poke=0x4F0006E0:{0x0|0x1|0x30004|0x30008|0x30002|0x10000|0x80000F|0x40002|0x8000040A|0x8F|0x80003} poke=0x4F0006E4:{0x0|0x42340000|0xC32A0000|0x43480000|0xC3480000} poke=0x4F0006F8:{0x0|0x2|0x8|0x10000} poke=0x4F00075C:{0x0|0x41200000|0xC1200000|0x3F800000|0xBF800000} poke=0x4F000778:{0x4D100000|0x4D100000|0x0} poke=0x4F00077C:{0x0|0x40A00000|0x42480000} poke=0x4F000794:{0x0|0xB|0x5} poke=0x4F00079C:{0x0|0x41F00000|0xC2C80000} poke=0x4F0007A4:{0x0|0x3F800000} poke=0x4F0007AC:{0x0|0xBF800000|0x40A00000} poke=0x4F0003AC:{0x0|0x461C4000} poke=0x4F0003B4:{0x0|0x40A00000} poke=0x4F0003B8:{0x0|0x40A00000} poke=0x4F000330:{0x0|0x3F333333} poke=0x4F000340:{0x0|0x40A00000} poke=0x4F000364:{0x0|0x41200000} poke=0x4F00039C:{0x0|0x4E000000} poke=0x4F000480:{0x0|0x2|0x8|0x1} poke=0x4F000514:{0x0|0x5} poke=0x4F0007C4:{0x0|0x40400000} poke=0x4F0008E8:{0x0|0x40A00000} poke=0x4F0008F4:{0x0|0x40400000} poke=0x4F000960:{0x0|0x44FA0000} poke=0x4C800014:0x3FC00000 poke=0x4C80001C:0x4C810000 poke=0x4D000064:{0x0|0x0|0x0|0x0|0x0|0x1} poke=0x4D000034:0x4D100000 poke=0x4D000038:{0x4D200000|0x4D200000|0x4D200000|0x0} poke=0x4D00003C:{0x4D100034|0x4D100044|0x0} poke=0x4D000040:{0x3F800000|0x40000000} poke=0x4D000050:{0x3F800000|0x3F800000|0xBF800000|0x0} poke=0x4D000054:{0x0|0x41200000|0xC0400000|0x42200000} poke=0x4D000208:{0x0|0x4D500000|0x4D600000} poke=0x4D600208:0x0 poke=0x4D500208:{0x0|0x4D600000} poke=0x4D700208:0x0 poke=0x4D600034:{0x4D300000|0x0} poke=0x4D600050:{0x3F800000|0xBF800000|0xBD4CCCCD} poke=0x4D60004C:{0x3F000000|0x0} poke=0x4D60020C:{0x4D000000|0x0} poke=0x4D600208:{0x0|0x4D800000}
// PON_FIXTURE events: poke=0x4D800208:0x0 poke=0x4D600038:{0x4D200000|0x0} poke=0x4D600060:{0x0|0x4D710000} poke=0x4D100024:{0x3000004|0xA|0x200000A} poke=0x4D100030:0x40100180 poke=0x4D100038:{0x4000|0x80000000|0x40000000} poke=0x4D100048:{0x7FFF|0x100} poke=0x4D100020:{0x0|0x41F00000} poke=0x4D100044:{0x4D200000|0x0} poke=0x4D100034:{0x4D200000|0x0} poke=0x4D20002E:{0x1E|0x10010} poke=0x4D200028:{0xFFFF0000|0x5} poke=0x4D200024:{0x2|0x5|0x1|0xFFFFFFFF} poke=0x4D200020:{0xC69C4000|0x3F000000|0xBF000000} poke=0x4D20001C:0x4D720000 poke=0x4D720008:{0x1|0x2} poke=0x4D300004:{0x0|0x0|0x4} poke=0x4D300008:{0x0|0x0|0x4} poke=0x4D300024:{0x1050004|0xC0001|0x50002} poke=0x4D300028:{0x0|0x40000|0x1000000|0x1040000|0x100000} poke=0x4D300030:0x40100100 poke=0x4D300034:0x4D200000 poke=0x4D300000:{0x0|0x70000} poke=0x4D400004:{0x0|0x0|0x4} poke=0x4D400008:{0x0|0x0|0x4} poke=0x4D400024:{0x1050004|0xC0001|0x50002} poke=0x4D400028:{0x0|0x40000|0x1000000|0x1040000|0x100000} poke=0x4D400030:0x40100180 poke=0x4D400034:0x4D200000 poke=0x4D400000:{0x0|0x70000} poke=0x4D500038:{0x4D200000|0x4D730000|0x0} poke=0x4D730020:{0x3F000000|0xBF000000} poke=0x4D73002C:0x1E0000 poke=0x4D730024:{0x1|0xFFFFFFFF|0x2} poke=0x4D730028:0x5 poke=0x4D73001C:0x4D720000 poke=0x4D500040:{0x3F800000|0x3F000000} poke=0x4D500050:0x0 poke=0x4B10041C:0x4C100000 poke=0x4B1006D4:{0x4D700000|0x4D700000|0x0} poke=0x4B100668:{0x4F000100|0x4F000100|0x0|0x4B200000} poke=0x4B1005D4:{0x0|0x1000|0x40000|0x41000|0x400} poke=0x4B1005D5:{0x0|0x2} poke=0x4B100684:{0x0|0x0} poke=0x4B100680:{0x0|0x4F000100} poke=0x4B1005F4:0x3F800000 poke=0x4B1005B8:{0x0|0x4C800000} poke=0x4B1006EC:0x4C900000 poke=0x4B100660:{0x0|0x4F000100} poke=0x4B10026C:{0x0|0x3F800000} poke=0x4B20041C:0x4C100000 poke=0x4B2006D4:{0x4D700000|0x4D700000|0x0} poke=0x4B200668:{0x4F000100|0x4F000100|0x0|0x4B100000} poke=0x4B2005D4:{0x0|0x1000|0x40000|0x41000|0x400} poke=0x4B2005D5:{0x0|0x2} poke=0x4B200684:{0x0|0x4B100000|0x4F000100} poke=0x4B200680:{0x0|0x4B100000} poke=0x4B2005F4:0x3F800000 poke=0x4B2005B8:{0x0|0x4C800000} poke=0x4B2006EC:0x4C900000 poke=0x4B200660:{0x0|0x4F000100} poke=0x4B20026C:{0x0|0x3F800000} poke=0x4D700060:{0x4D710000|0x4D710000|0x0} poke=0x4D700054:{0x0|0x40400000|0x41A00000|0x41000000} poke=0x4D700034:{0x4D100000|0x4D100000|0x4D300000} poke=0x4D700050:{0x3F800000|0xBF800000} poke=0x4D71000C:{0xA|0x2} poke=0x4D710008:{0xF|0x1} poke=0x4D71000E:{0x0|0x5A} poke=0x4D710020:{0x3F800000|0x42C80000|0x3F000000} poke=0x4D71001C:{0x0|0x41200000} poke=0x4D710024:{0x0|0x41200000} poke=0x4C100144:0x4C610000 poke=0x4C61002C:{0x1|0x2} poke=0x4C610044:{0x7|0x8|0x10007|0x5} poke=0x4C000144:0x4C600000 poke=0x4C60002C:{0x1|0x2} poke=0x4C600044:{0x7|0x8|0x10007|0x5} poke=0x4C000420:{0x0|0x4C100000} poke=0x4C00041C:{0x0|0x4C100000} poke=0x4C0000C8:{0x0|0x4C200000} poke=0x4C0000B8:{0x0|0xFFFFFFFF|0x4} poke=0x4C0000BC:{0x0|0x1} poke=0x4C0000C0:{0x0|0xFFFFFFFF|0x2} poke=0x4C0000C4:{0x0|0x1} poke=0x4C700050:0x4C710000
// PON_FIXTURE events: poke=0x4C700054:0x4C720000 poke=0x4C710000:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C710004:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C710008:{0x0|0x0|0x0|0x3F800000} poke=0x4C720000:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C720004:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C71000C:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C710010:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C710014:{0x0|0x0|0x0|0x3F800000} poke=0x4C720008:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C72000C:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C710018:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C71001C:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C710020:{0x0|0x0|0x0|0x3F800000} poke=0x4C720010:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C720014:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C710024:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C710028:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C71002C:{0x0|0x0|0x0|0x3F800000} poke=0x4C720018:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C72001C:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C90004C:0x40000000 poke=0x4C810004:0x3F800000 poke=0x400FFFFC:0x0
// PON_FIXTURE events: poke=0x40100000:{0x80000005|0x80012345|0x88000000|0x90000007|0x98000007|0xA0000004|0xA0000800|0xA8000003|0xB0000000|0xB8000003|0xC0004001|0xC0050023|0xC8000000|0xC8000001|0xD0000004|0xD0000800|0xD8000100|0xE0000080|0xE8000002|0xF0000002|0xF8000000|0x1|0x0|0x8028005|0x800A000|0x805000F|0x10000080|0x10000003|0x18000004|0x18000080|0x20000080|0x20000100|0x28000002|0x28000001|0x30000002|0x30000001|0x38000002|0x38000001|0x40000002|0x40000020|0x40000025|0x48000000|0x70000010|0x78000000|0x50010000|0x50010001|0x50020000|0x50020001|0x50030004|0x5004E007|0x50050000|0x50050001|0x50061805|0x50060000|0x50070000|0x50070001|0x50070004|0x50070002|0x50070008|0x50080000|0x50080001|0x50090000|0x50090001|0x500A0000|0x500B0000|0x500B0001|0x500C0000|0x500C0001|0x500D0001|0x500D8001|0x500D0000|0x500E0000|0x500E0001|0x500F0000|0x500F0001|0x500F0002|0x50100000|0x50100001|0x50100002|0x50110103|0x50110003|0x50120003|0x50120103|0x50130000|0x50130400|0x50140000|0x50140400|0x50150000|0x50150001|0x50160011|0x50160000|0x50170000|0x50170001|0x50180000|0x50180001|0x50190000|0x50190001|0x501A0000|0x501A0001|0x501B0000|0x501B0001|0x501C0000|0x501C0003|0x501D0011|0x501D0000|0x501E0003|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50210032|0x50210000|0x50220000|0x50220001|0x50231805|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50260000|0x50260001|0x50270000|0x50270001|0x50280000|0x50280001|0x50290000|0x50290001|0x502A0002|0x502A0008|0x502A0001|0x502B0003|0x502C0003|0x502D0000|0x502D0001|0x502E0000|0x502E0001|0x502F0003|0x50300003|0x5031000A|0x50310000|0x50320000|0x50320001|0x50330000|0x50330001|0x50340000|0x50340001|0x50350000|0x50350001|0x50360000|0x50360001|0x50370000|0x50370001|0x50380000|0x50380001|0x50390003|0x50390000|0x503A0003|0x503A0000|0x503B0000|0x503B0001|0x503C0000|0x503C0001|0x503D0007|0x503D0007|0x503D0005|0x503E0007|0x503F0007|0x503E0005|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50400000|0x50400001|0x50410000|0x50410003|0x50420007|0x50430007|0x50430005|0x50430000|0x50430005|0x50441805|0x50450000|0x50450001|0x50460000|0x50460001|0x50470000|0x50470001|0x50480000|0x50480001|0x50490000|0x50490400|0x504A0000|0x504A0400|0x504B0000|0x504B0001|0x504C0007|0x504D0007|0x504D0003|0x504E0000|0x504E0001|0x504F0000|0x504F0001|0x504F0003|0x504F0002|0x50500000|0x50500001|0x50510000|0x50510001|0x50520000|0x50520001|0x50530000|0x50530001|0x50540000|0x50540001|0x50550000|0x50550001|0x50560000|0x50560001|0x50570000|0x50570001|0x50580000|0x50580001|0x50590000|0x50590001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x505C0003|0x505C0000|0x505D0003|0x505D0023|0x505D8003|0x505D8023|0x505E0000|0x505E0001|0x505F0005|0x505F0000|0x50600000|0x50600001|0x50610000|0x50610001|0x50620000|0x50620001|0x50630005|0x50640005|0x50650000|0x50650001|0x50660004|0x50670004|0x50680000|0x50680001|0x50690000|0x50690001|0x506A0004|0x506B0000|0x506B0001|0x506C0000|0x506C0001|0x506D0000|0x506D0001|0x506E0000|0x506E0001|0x506F0000|0x506F0001|0x50700000|0x50700001|0x50710000|0x50710001|0x50720000|0x50720001|0x50730000|0x50730001|0x50740000|0x50740001|0x50750001|0x50750002|0x50760001|0x50760002|0x50770001|0x50770002|0x50780004|0x50790004|0x507A0000|0x507A0001|0x507B0004|0x507C0000|0x507C0400|0x507D0000|0x507D0001|0x507E0005|0x507E0003|0x507F0003|0x507F0023|0x586F0000|0x58180000|0x58180001|0x581C0000|0x581C0003|0x581D0011|0x581D0000|0x581F4011|0x581F8011|0x581F0000|0x581FC000|0x580A0000|0x58200805|0x5820F003|0x5820F803|0x58200003|0x58200C05|0x5820F405|0x58070000|0x58070001|0x58070004|0x58070002|0x58070008|0x58370000|0x58370001|0x58150000|0x58150001|0x583F0100|0x583F0101|0x583F0107|0x583F0108|0x583F0109|0x583F010A|0x583F010B|0x583F0050|0x583F0200|0x58160011|0x58160000|0x58061805|0x58060000|0x58640005|0x580E0000|0x580E0001|0x58080000|0x58080001|0x586E0000|0x586E0001|0x58730000|0x58730001|0x58190000|0x58190001|0x583C0000|0x583C0001|0x58110103|0x58110003|0x58120003|0x58120103|0x50070000|0x50070001|0x50070004|0x50070002|0x50070008|0x50070000|0x50070001|0x50070004|0x50070002|0x50070008|0x50070000|0x50070001|0x50070004|0x50070002|0x50070008|0x500A0000|0x500A0000|0x500A0000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x503D0007|0x503D0007|0x503D0005|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50430005|0x50430000|0x50430005|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50110103|0x50110003|0x50110103|0x50110003|0x50120003|0x50120103|0x50120003|0x50120103|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50370000|0x50370001|0x50370000|0x50370001|0x50150000|0x50150001|0x50150000|0x50150001|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50160011|0x50160000|0x50160011|0x50160000|0x50061805|0x50060000|0x50061805|0x50060000|0x50231805|0x50231805|0x50441805|0x50441805|0x50190000|0x50190001|0x50190000|0x50190001|0x503C0000|0x503C0001|0x50740000|0x50740001|0x50560000|0x50560001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x50600000|0x50600001|0x50640005|0x502A0002|0x502A0008|0x502A0001|0x503E0007|0x503F0007|0x503E0005|0x50420007|0x50430007|0x504C0007|0x504D0007|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50410000|0x50410003|0x50630005|0x502C0003|0x50300003|0x50330000|0x50330001|0x50340000|0x50340001|0x502D0000|0x502D0001|0x502E0000|0x502E0001|0x50490000|0x50490400|0x50100000|0x50100001|0x50100002|0x507C0000|0x507C0400|0x50130000|0x50130400|0x50140000|0x50140400|0x500D0001|0x500D8001|0x500D0000|0x500F0000|0x500F0001|0x500F0002|0x50030004|0x505D0003|0x505D0023|0x505D8003|0x505D8023|0x50080000|0x50080001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x50730000|0x50730001|0xF8000000|0x48000000|0x78000000|0x88000000|0xF8000000|0x48000000|0x78000000|0x88000000}
// PON_FIXTURE events: poke=0x40100004:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0xFFFFFFFE} poke=0x40100008:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x4010000C:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100010:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100014:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100018:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x4010001C:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001}
// PON_FIXTURE events: poke=0x40100020:{0x80000005|0x80012345|0x88000000|0x90000007|0x98000007|0xA0000004|0xA0000800|0xA8000003|0xB0000000|0xB8000003|0xC0004001|0xC0050023|0xC8000000|0xC8000001|0xD0000004|0xD0000800|0xD8000100|0xE0000080|0xE8000002|0xF0000002|0xF8000000|0x1|0x0|0x8028005|0x800A000|0x805000F|0x10000080|0x10000003|0x18000004|0x18000080|0x20000080|0x20000100|0x28000002|0x28000001|0x30000002|0x30000001|0x38000002|0x38000001|0x40000002|0x40000020|0x40000025|0x48000000|0x70000010|0x78000000|0x50010000|0x50010001|0x50020000|0x50020001|0x50030004|0x5004E007|0x50050000|0x50050001|0x50061805|0x50060000|0x50070000|0x50070001|0x50070004|0x50070002|0x50070008|0x50080000|0x50080001|0x50090000|0x50090001|0x500A0000|0x500B0000|0x500B0001|0x500C0000|0x500C0001|0x500D0001|0x500D8001|0x500D0000|0x500E0000|0x500E0001|0x500F0000|0x500F0001|0x500F0002|0x50100000|0x50100001|0x50100002|0x50110103|0x50110003|0x50120003|0x50120103|0x50130000|0x50130400|0x50140000|0x50140400|0x50150000|0x50150001|0x50160011|0x50160000|0x50170000|0x50170001|0x50180000|0x50180001|0x50190000|0x50190001|0x501A0000|0x501A0001|0x501B0000|0x501B0001|0x501C0000|0x501C0003|0x501D0011|0x501D0000|0x501E0003|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50210032|0x50210000|0x50220000|0x50220001|0x50231805|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50260000|0x50260001|0x50270000|0x50270001|0x50280000|0x50280001|0x50290000|0x50290001|0x502A0002|0x502A0008|0x502A0001|0x502B0003|0x502C0003|0x502D0000|0x502D0001|0x502E0000|0x502E0001|0x502F0003|0x50300003|0x5031000A|0x50310000|0x50320000|0x50320001|0x50330000|0x50330001|0x50340000|0x50340001|0x50350000|0x50350001|0x50360000|0x50360001|0x50370000|0x50370001|0x50380000|0x50380001|0x50390003|0x50390000|0x503A0003|0x503A0000|0x503B0000|0x503B0001|0x503C0000|0x503C0001|0x503D0007|0x503D0007|0x503D0005|0x503E0007|0x503F0007|0x503E0005|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50400000|0x50400001|0x50410000|0x50410003|0x50420007|0x50430007|0x50430005|0x50430000|0x50430005|0x50441805|0x50450000|0x50450001|0x50460000|0x50460001|0x50470000|0x50470001|0x50480000|0x50480001|0x50490000|0x50490400|0x504A0000|0x504A0400|0x504B0000|0x504B0001|0x504C0007|0x504D0007|0x504D0003|0x504E0000|0x504E0001|0x504F0000|0x504F0001|0x504F0003|0x504F0002|0x50500000|0x50500001|0x50510000|0x50510001|0x50520000|0x50520001|0x50530000|0x50530001|0x50540000|0x50540001|0x50550000|0x50550001|0x50560000|0x50560001|0x50570000|0x50570001|0x50580000|0x50580001|0x50590000|0x50590001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x505C0003|0x505C0000|0x505D0003|0x505D0023|0x505D8003|0x505D8023|0x505E0000|0x505E0001|0x505F0005|0x505F0000|0x50600000|0x50600001|0x50610000|0x50610001|0x50620000|0x50620001|0x50630005|0x50640005|0x50650000|0x50650001|0x50660004|0x50670004|0x50680000|0x50680001|0x50690000|0x50690001|0x506A0004|0x506B0000|0x506B0001|0x506C0000|0x506C0001|0x506D0000|0x506D0001|0x506E0000|0x506E0001|0x506F0000|0x506F0001|0x50700000|0x50700001|0x50710000|0x50710001|0x50720000|0x50720001|0x50730000|0x50730001|0x50740000|0x50740001|0x50750001|0x50750002|0x50760001|0x50760002|0x50770001|0x50770002|0x50780004|0x50790004|0x507A0000|0x507A0001|0x507B0004|0x507C0000|0x507C0400|0x507D0000|0x507D0001|0x507E0005|0x507E0003|0x507F0003|0x507F0023|0x586F0000|0x58180000|0x58180001|0x581C0000|0x581C0003|0x581D0011|0x581D0000|0x581F4011|0x581F8011|0x581F0000|0x581FC000|0x580A0000|0x58200805|0x5820F003|0x5820F803|0x58200003|0x58200C05|0x5820F405|0x58070000|0x58070001|0x58070004|0x58070002|0x58070008|0x58370000|0x58370001|0x58150000|0x58150001|0x583F0100|0x583F0101|0x583F0107|0x583F0108|0x583F0109|0x583F010A|0x583F010B|0x583F0050|0x583F0200|0x58160011|0x58160000|0x58061805|0x58060000|0x58640005|0x580E0000|0x580E0001|0x58080000|0x58080001|0x586E0000|0x586E0001|0x58730000|0x58730001|0x58190000|0x58190001|0x583C0000|0x583C0001|0x58110103|0x58110003|0x58120003|0x58120103|0x50070000|0x50070001|0x50070004|0x50070002|0x50070008|0x50070000|0x50070001|0x50070004|0x50070002|0x50070008|0x50070000|0x50070001|0x50070004|0x50070002|0x50070008|0x500A0000|0x500A0000|0x500A0000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x503D0007|0x503D0007|0x503D0005|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50430005|0x50430000|0x50430005|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50110103|0x50110003|0x50110103|0x50110003|0x50120003|0x50120103|0x50120003|0x50120103|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50370000|0x50370001|0x50370000|0x50370001|0x50150000|0x50150001|0x50150000|0x50150001|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50160011|0x50160000|0x50160011|0x50160000|0x50061805|0x50060000|0x50061805|0x50060000|0x50231805|0x50231805|0x50441805|0x50441805|0x50190000|0x50190001|0x50190000|0x50190001|0x503C0000|0x503C0001|0x50740000|0x50740001|0x50560000|0x50560001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x50600000|0x50600001|0x50640005|0x502A0002|0x502A0008|0x502A0001|0x503E0007|0x503F0007|0x503E0005|0x50420007|0x50430007|0x504C0007|0x504D0007|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50410000|0x50410003|0x50630005|0x502C0003|0x50300003|0x50330000|0x50330001|0x50340000|0x50340001|0x502D0000|0x502D0001|0x502E0000|0x502E0001|0x50490000|0x50490400|0x50100000|0x50100001|0x50100002|0x507C0000|0x507C0400|0x50130000|0x50130400|0x50140000|0x50140400|0x500D0001|0x500D8001|0x500D0000|0x500F0000|0x500F0001|0x500F0002|0x50030004|0x505D0003|0x505D0023|0x505D8003|0x505D8023|0x50080000|0x50080001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x50730000|0x50730001|0xF8000000|0x48000000|0x78000000|0x88000000|0xF8000000|0x48000000|0x78000000|0x88000000|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0}
// PON_FIXTURE events: poke=0x40100024:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100028:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x4010002C:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100030:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0x1|0x1|0x1} poke=0x40100034:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0x586F0000|0x586F0000|0x586F0000|0x586F0000} poke=0x40100038:{0x0} poke=0x4010003C:{0x0} poke=0x40100040:{0x0} poke=0x40100044:{0x0} poke=0x40100048:{0x0} poke=0x4010004C:{0x0} poke=0x40100050:{0x0} poke=0x40100054:{0x0} poke=0x40100058:{0x0} poke=0x4010005C:{0x0} poke=0x40100060:{0x0} poke=0x40100064:{0x0} poke=0x40100068:{0x0} poke=0x4010006C:{0x0} poke=0x40100070:{0x0} poke=0x40100074:{0x0} poke=0x40100078:{0x0} poke=0x4010007C:{0x0} poke=0x40100080:{0x0} poke=0x40100084:{0x0} poke=0x40100088:{0x0} poke=0x4010008C:{0x0} poke=0x40100090:{0x0} poke=0x40100094:{0x0} poke=0x40100098:{0x0} poke=0x4010009C:{0x0} poke=0x40100100:0x50080000 poke=0x40100104:0x40100100 poke=0x40100108:0x0 poke=0x4010010C:0x0 poke=0x40100110:0x0 poke=0x40100114:0x0 poke=0x40100118:0x0 poke=0x4010011C:0x0 poke=0x40100120:0x0 poke=0x40100124:0x0 poke=0x40100128:0x0 poke=0x4010012C:0x0 poke=0x40100130:0x0 poke=0x40100134:0x0 poke=0x40100138:0x0 poke=0x4010013C:0x0 poke=0x40100180:{0x1|0x0|0x50450000|0x50170000|0x10000080|0x50080000|0x506E0000} poke=0x40100184:{0x0|0x40100190|0x2} poke=0x40100188:{0x0|0x1} poke=0x4010018C:0x0 poke=0x40100190:{0x0|0x1} poke=0x40100194:0x0 poke=0x40100198:0x0 poke=0x4010019C:0x0 poke=0x401001A0:0x0 poke=0x401001A4:0x0 poke=0x401001A8:0x0 poke=0x401001AC:0x0 poke=0x401001B0:0x0 poke=0x401001B4:0x0 poke=0x401001B8:0x0 poke=0x401001BC:0x0 poke=0x4A700000:{0x80|0x80|0x4000080|0x8000080|0x1000080|0x10080|0x8080|0x81|0x0|0x10000|0x4000000|0x8000000|0x4008081} stub=0x00071193:{0x4D300000|0x4D300000|0x4D300000|0x4D400000|0x0} stub=0x00076DD4:{0x0|0x4D500000|0x4D500000} stub=0x00070144:{0x0|0x4B100000} stub=0x0006FE57:{0x0|0x4E000000} stub=0x000692AC:{0x0|0x1|0x2|0x3} out=0x000692AC:8@0:{0x4B100000|0x4B200000} out=0x000692AC:8@4:{0x4B200000|0x4B100000} out=0x000692AC:8@8:{0x4B100000|0x4B200000} stub=0x0006C064:{0xFFFFFFFF|0x0|0x2} stub=0x000694BB:{0x0|0x1} stub=0x0006D63C:{0x0|0x0|0x0|0x1} stub=0x00069537:{0x0|0x1|0x2} stub=0x0002E04A:f{1|2|0.5} stub=0x000680A4:f{0|90|-90|170|-170|200} stub=0x000680C7:f{0|90|-90|170|300}
// PON_FIXTURE events: stub=0x00027528:f{0|1|-1|3|0.5} stub=0x00023F1D:f{0|1|-1|200|-200|0} stub=0x00068D46:f{0|90|-45|200} stub=0x0006913B:f{0|0.5|0.25|0.99} stub=0x00011030:f{0|100|1000} stub=0x00054C97:{0x0|0x4AA00000} stub=0x000CB7B3:{0x0|0x1} stub=0x0006C038:{0x0|0x4|0xFF} out=0x0006B3C7:1@0:float out=0x0006B3C7:1@4:float out=0x0006B3C7:1@8:float deref=0x0006B3C7:2:12 deref=0x000683C9:ecx:12 deref=0x00056D17:ecx:12 deref=0x000680C7:ecx:12 deref=0x00023ECD:1:12 deref=0x00023ECD:2:12 deref=0x000692AC:0:12 deref=0x00023F1D:2:4 argmask=0x00076DD4:2:0xFF execute=0x00069537
// PON_FIXTURE events: poke=0x002FBE00:{0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x1} poke=0x002EEC5C:0x4A800000 poke=0x002EEC54:0x4A000000 poke=0x002EF594:0x4A400000 poke=0x002EA6D8:0x4AB00000 poke=0x002FBDC0:{0x0|0x0|0x0|0x0|0xFFFFFFFF} poke=0x002EECA4:{0x3D088889|0x3F800000} poke=0x4A8002B0:{0x3D088889|0x3F800000} poke=0x4A800278:{0x4C000000|0x4C000000|0x0} poke=0x4A8002AC:0x4A900000 poke=0x4A90009C:0x0 poke=0x4A000000:{0x0|0x10} poke=0x4A0001E0:{0x0|0x6|0x80004} poke=0x4A400314:{0x0|0x3} poke=0x4F000350:{0x0|0x0|0x0|0x0|0x0|0x0|0x0|0xFFFFFFEC} poke=0x4F00051C:{0x4C000000|0x4C000000|0x4C000000|0x4C000000|0x4C000000|0x0} poke=0x4F000520:0x4C700000 poke=0x4F0006F0:{0x23F1D|0x23F1D|0x23F1D|0x0} poke=0x4F0006B8:{0x0|0x4C800000} poke=0x4F0006F4:{0x3F800000|0x40000000} poke=0x4F0007EC:0x4C900000 poke=0x4F0007D4:{0x4D000000|0x4D000000|0x4D000000|0x4D000000|0x4D600000} poke=0x4F000760:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000764:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000768:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000774:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F00076C:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000780:{0x0|0x0|0x4B200000} poke=0x4F000784:{0x0|0x0|0x4B100000} poke=0x4F000788:0x0 poke=0x4F0006D4:{0x0|0x4|0x80000|0x100|0x1104|0x400000|0x80804|0x8000|0x804|0x900} poke=0x4F0006D8:{0x0|0x20FE4000|0x8000000|0x2000000|0x80000} poke=0x4F0006E0:{0x0|0x1|0x30004|0x30008|0x30002|0x10000|0x80000F|0x40002|0x8000040A|0x8F|0x80003|0x4A} poke=0x4F0006E4:{0x0|0x42340000|0xC32A0000|0x43480000|0xC3480000} poke=0x4F0006F8:{0x0|0x2|0x8|0x10000} poke=0x4F00075C:{0x0|0x41200000|0xC1200000|0x3F800000|0xBF800000} poke=0x4F000778:{0x4D100000|0x4D100000|0x0} poke=0x4F00077C:{0x0|0x40A00000|0x42480000} poke=0x4F000794:{0x0|0xB|0x5} poke=0x4F00079C:{0x0|0x41F00000|0xC2C80000} poke=0x4F0007A4:{0x0|0x3F800000} poke=0x4F0007AC:{0x0|0xBF800000|0x40A00000} poke=0x4F0003AC:{0x0|0x461C4000} poke=0x4F0003B4:{0x0|0x40A00000} poke=0x4F0003B8:{0x0|0x40A00000} poke=0x4F000330:{0x0|0x3F333333} poke=0x4F000340:{0x0|0x40A00000} poke=0x4F000364:{0x0|0x41200000} poke=0x4F00039C:{0x0|0x4E000000} poke=0x4F000480:{0x0|0x2|0x8|0x1} poke=0x4F000514:{0x0|0x5} poke=0x4F0007C4:{0x0|0x40400000} poke=0x4F0008E8:{0x0|0x40A00000} poke=0x4F0008F4:{0x0|0x40400000} poke=0x4F000960:{0x0|0x44FA0000} poke=0x4C800014:0x3FC00000 poke=0x4C80001C:0x4C810000 poke=0x4D000064:{0x0|0x0|0x0|0x0|0x0|0x1} poke=0x4D000034:0x4D100000 poke=0x4D000038:{0x4D200000|0x4D200000|0x4D200000|0x0} poke=0x4D00003C:{0x4D100034|0x4D100044|0x0} poke=0x4D000040:{0x3F800000|0x40000000} poke=0x4D000050:{0x3F800000|0x3F800000|0xBF800000|0x0} poke=0x4D000054:{0x0|0x41200000|0xC0400000|0x42200000} poke=0x4D000208:{0x0|0x4D500000|0x4D600000} poke=0x4D000044:{0x0|0x0|0x8} poke=0x4D600208:0x0 poke=0x4D500208:{0x0|0x4D600000} poke=0x4D700208:0x0 poke=0x4D600034:{0x4D300000|0x0} poke=0x4D600050:{0x3F800000|0xBF800000|0xBD4CCCCD} poke=0x4D60004C:{0x3F000000|0x0} poke=0x4D60020C:{0x4D000000|0x0}
// PON_FIXTURE events: poke=0x4D600208:{0x0|0x4D800000} poke=0x4D800208:0x0 poke=0x4D600038:{0x4D200000|0x0} poke=0x4D600060:{0x0|0x4D710000} poke=0x4D100024:{0x3000004|0xA|0x200000A} poke=0x4D100030:0x40100180 poke=0x4D100038:{0x4000|0x80000000|0x40000000} poke=0x4D100048:{0x7FFF|0x100} poke=0x4D100020:{0x0|0x41F00000} poke=0x4D100044:{0x4D200000|0x0} poke=0x4D100034:{0x4D200000|0x0} poke=0x4D20002E:{0x1E|0x10010} poke=0x4D200028:{0xFFFF0000|0x5} poke=0x4D200024:{0x2|0x5|0x1|0xFFFFFFFF} poke=0x4D200020:{0xC69C4000|0x3F000000|0xBF000000} poke=0x4D20001C:0x4D720000 poke=0x4D720008:{0x1|0x2} poke=0x4D300004:{0x0|0x0|0x4} poke=0x4D300008:{0x0|0x0|0x4} poke=0x4D300024:{0x1050004|0xC0001|0x50002} poke=0x4D300028:{0x0|0x40000|0x1000000|0x1040000|0x100000} poke=0x4D300030:0x40100100 poke=0x4D300034:0x4D200000 poke=0x4D300000:{0x0|0x70000} poke=0x4D400004:{0x0|0x0|0x4} poke=0x4D400008:{0x0|0x0|0x4} poke=0x4D400024:{0x1050004|0xC0001|0x50002} poke=0x4D400028:{0x0|0x40000|0x1000000|0x1040000|0x100000} poke=0x4D400030:0x40100180 poke=0x4D400034:0x4D200000 poke=0x4D400000:{0x0|0x70000} poke=0x4D500038:{0x4D200000|0x4D730000|0x0} poke=0x4D730020:{0x3F000000|0xBF000000} poke=0x4D73002C:0x1E0000 poke=0x4D730024:{0x1|0xFFFFFFFF|0x2} poke=0x4D730028:0x5 poke=0x4D73001C:0x4D720000 poke=0x4D500040:{0x3F800000|0x3F000000} poke=0x4D500050:0x0 poke=0x4B10041C:0x4C100000 poke=0x4B1006D4:{0x4D700000|0x4D700000|0x0} poke=0x4B100668:{0x4F000100|0x4F000100|0x0|0x4B200000} poke=0x4B1005D4:{0x0|0x1000|0x40000|0x41000|0x400} poke=0x4B1005D5:{0x0|0x2} poke=0x4B100684:{0x0|0x0} poke=0x4B100680:{0x0|0x4F000100} poke=0x4B1005F4:0x3F800000 poke=0x4B1005B8:{0x0|0x4C800000} poke=0x4B1006EC:0x4C900000 poke=0x4B100660:{0x0|0x4F000100} poke=0x4B10026C:{0x0|0x3F800000} poke=0x4B20041C:0x4C100000 poke=0x4B2006D4:{0x4D700000|0x4D700000|0x0} poke=0x4B200668:{0x4F000100|0x4F000100|0x0|0x4B100000} poke=0x4B2005D4:{0x0|0x1000|0x40000|0x41000|0x400} poke=0x4B2005D5:{0x0|0x2} poke=0x4B200684:{0x0|0x4B100000|0x4F000100} poke=0x4B200680:{0x0|0x4B100000} poke=0x4B2005F4:0x3F800000 poke=0x4B2005B8:{0x0|0x4C800000} poke=0x4B2006EC:0x4C900000 poke=0x4B200660:{0x0|0x4F000100} poke=0x4B20026C:{0x0|0x3F800000} poke=0x4D700060:{0x4D710000|0x4D710000|0x0} poke=0x4D700054:{0x41000000|0x41000000|0x0|0x40400000|0x41A00000} poke=0x4D700034:{0x4D100000|0x4D100000|0x4D300000} poke=0x4D700050:{0x3F800000|0xBF800000} poke=0x4D71000C:{0xA|0xA|0x2} poke=0x4D710008:{0xF|0xF|0x1} poke=0x4D71000E:{0x0|0x5A} poke=0x4D710020:{0x3F800000|0x42C80000|0x3F000000} poke=0x4D71001C:{0x0|0x41200000} poke=0x4D710024:{0x0|0x41200000} poke=0x4C100144:0x4C610000 poke=0x4C61002C:{0x1|0x2} poke=0x4C610044:{0x7|0x8|0x10007|0x5} poke=0x4C000144:0x4C600000 poke=0x4C60002C:{0x1|0x2} poke=0x4C600044:{0x7|0x8|0x10007|0x5} poke=0x4C000420:{0x0|0x4C100000} poke=0x4C00041C:{0x0|0x4C100000} poke=0x4C0000C8:{0x0|0x4C200000} poke=0x4C0000B8:{0x0|0xFFFFFFFF|0x4} poke=0x4C0000BC:{0x0|0x1} poke=0x4C0000C0:{0x0|0xFFFFFFFF|0x2}
// PON_FIXTURE events: poke=0x4C0000C4:{0x0|0x1} poke=0x4C700050:0x4C710000 poke=0x4C700054:0x4C720000 poke=0x4C710000:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C710004:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C710008:{0x0|0x0|0x0|0x3F800000} poke=0x4C720000:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C720004:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C71000C:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C710010:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C710014:{0x0|0x0|0x0|0x3F800000} poke=0x4C720008:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C72000C:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C710018:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C71001C:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C710020:{0x0|0x0|0x0|0x3F800000} poke=0x4C720010:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C720014:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C710024:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C710028:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C71002C:{0x0|0x0|0x0|0x3F800000} poke=0x4C720018:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C72001C:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C90004C:0x40000000 poke=0x4C810004:0x3F800000 poke=0x400FFFFC:0x0
// PON_FIXTURE events: poke=0x40100000:{0x80000005|0x80012345|0x88000000|0x90000007|0x98000007|0xA0000004|0xA0000800|0xA8000003|0xB0000000|0xB8000003|0xC0004001|0xC0050023|0xC8000000|0xC8000001|0xD0000004|0xD0000800|0xD8000100|0xE0000080|0xE8000002|0xF0000002|0xF8000000|0x1|0x0|0x8028005|0x800A000|0x805000F|0x10000080|0x10000003|0x18000004|0x18000080|0x20000080|0x20000100|0x28000002|0x28000001|0x30000002|0x30000001|0x38000002|0x38000001|0x40000002|0x40000020|0x40000025|0x48000000|0x70000010|0x78000000|0x50010000|0x50010001|0x50020000|0x50020001|0x50030004|0x5004E007|0x50050000|0x50050001|0x50061805|0x50060000|0x50070000|0x50070001|0x50070004|0x50070002|0x50070008|0x50080000|0x50080001|0x50090000|0x50090001|0x500A0000|0x500B0000|0x500B0001|0x500C0000|0x500C0001|0x500D0001|0x500D8001|0x500D0000|0x500E0000|0x500E0001|0x500F0000|0x500F0001|0x500F0002|0x50100000|0x50100001|0x50100002|0x50110103|0x50110003|0x50120003|0x50120103|0x50130000|0x50130400|0x50140000|0x50140400|0x50150000|0x50150001|0x50160011|0x50160000|0x50170000|0x50170001|0x50180000|0x50180001|0x50190000|0x50190001|0x501A0000|0x501A0001|0x501B0000|0x501B0001|0x501C0000|0x501C0003|0x501D0011|0x501D0000|0x501E0003|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50210032|0x50210000|0x50220000|0x50220001|0x50231805|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50260000|0x50260001|0x50270000|0x50270001|0x50280000|0x50280001|0x50290000|0x50290001|0x502A0002|0x502A0008|0x502A0001|0x502B0003|0x502C0003|0x502D0000|0x502D0001|0x502E0000|0x502E0001|0x502F0003|0x50300003|0x5031000A|0x50310000|0x50320000|0x50320001|0x50330000|0x50330001|0x50340000|0x50340001|0x50350000|0x50350001|0x50360000|0x50360001|0x50370000|0x50370001|0x50380000|0x50380001|0x50390003|0x50390000|0x503A0003|0x503A0000|0x503B0000|0x503B0001|0x503C0000|0x503C0001|0x503D0007|0x503D0107|0x503D0005|0x503E0007|0x503E0107|0x503E0005|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50400000|0x50400001|0x50410000|0x50410003|0x50420007|0x50420107|0x50430005|0x50430000|0x50430005|0x50441805|0x50450000|0x50450001|0x50460000|0x50460001|0x50470000|0x50470001|0x50480000|0x50480001|0x50490000|0x50490400|0x504A0000|0x504A0400|0x504B0000|0x504B0001|0x504C0007|0x504C0107|0x504D0003|0x504E0000|0x504E0001|0x504F0000|0x504F0001|0x504F0003|0x504F0002|0x50500000|0x50500001|0x50510000|0x50510001|0x50520000|0x50520001|0x50530000|0x50530001|0x50540000|0x50540001|0x50550000|0x50550001|0x50560000|0x50560001|0x50570000|0x50570001|0x50580000|0x50580001|0x50590000|0x50590001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x505C0003|0x505C0000|0x505D0003|0x505D0023|0x505D8003|0x505D8023|0x505E0000|0x505E0001|0x505F0005|0x505F0000|0x50600000|0x50600001|0x50610000|0x50610001|0x50620000|0x50620001|0x50630005|0x50640005|0x50650000|0x50650001|0x50660004|0x50670004|0x50680000|0x50680001|0x50690000|0x50690001|0x506A0004|0x506B0000|0x506B0001|0x506C0000|0x506C0001|0x506D0000|0x506D0001|0x506E0000|0x506E0001|0x506F0000|0x506F0001|0x50700000|0x50700001|0x50710000|0x50710001|0x50720000|0x50720001|0x50730000|0x50730001|0x50740000|0x50740001|0x50750001|0x50750002|0x50760001|0x50760002|0x50770001|0x50770002|0x50780004|0x50790004|0x507A0000|0x507A0001|0x507B0004|0x507C0000|0x507C0400|0x507D0000|0x507D0001|0x507E0005|0x507E0003|0x507F0003|0x507F0023|0x586F0000|0x58180000|0x58180001|0x581C0000|0x581C0003|0x581D0011|0x581D0000|0x581F4011|0x581F8011|0x581F0000|0x581FC000|0x580A0000|0x58200805|0x5820F003|0x5820F803|0x58200003|0x58200C05|0x5820F405|0x58070000|0x58070001|0x58070004|0x58070002|0x58070008|0x58370000|0x58370001|0x58150000|0x58150001|0x583F0100|0x583F0101|0x583F0107|0x583F0108|0x583F0109|0x583F010A|0x583F010B|0x583F0050|0x583F0200|0x58160011|0x58160000|0x58061805|0x58060000|0x58640005|0x580E0000|0x580E0001|0x58080000|0x58080001|0x586E0000|0x586E0001|0x58730000|0x58730001|0x58190000|0x58190001|0x583C0000|0x583C0001|0x58110103|0x58110003|0x58120003|0x58120103|0x50070000|0x50070001|0x50070004|0x50070002|0x50070008|0x50070000|0x50070001|0x50070004|0x50070002|0x50070008|0x50070000|0x50070001|0x50070004|0x50070002|0x50070008|0x500A0000|0x500A0000|0x500A0000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x503D0007|0x503D0107|0x503D0005|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50231805|0x50231805|0x50231805|0x50231805|0x50231805|0x50430005|0x50430000|0x50430005|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50110103|0x50110003|0x50110103|0x50110003|0x50120003|0x50120103|0x50120003|0x50120103|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50370000|0x50370001|0x50370000|0x50370001|0x50150000|0x50150001|0x50150000|0x50150001|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50160011|0x50160000|0x50160011|0x50160000|0x50061805|0x50060000|0x50061805|0x50060000|0x50441805|0x50441805|0x50190000|0x50190001|0x50190000|0x50190001|0x503C0000|0x503C0001|0x50740000|0x50740001|0x50560000|0x50560001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x50600000|0x50600001|0x50640005|0x502A0002|0x502A0008|0x502A0001|0x503E0007|0x503E0107|0x503E0005|0x50420007|0x50420107|0x504C0007|0x504C0107|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50410000|0x50410003|0x50630005|0x502C0003|0x50300003|0x50330000|0x50330001|0x50340000|0x50340001|0x502D0000|0x502D0001|0x502E0000|0x502E0001|0x50490000|0x50490400|0x50100000|0x50100001|0x50100002|0x507C0000|0x507C0400|0x50130000|0x50130400|0x50140000|0x50140400|0x500D0001|0x500D8001|0x500D0000|0x500F0000|0x500F0001|0x500F0002|0x50030004|0x505D0003|0x505D0023|0x505D8003|0x505D8023|0x50080000|0x50080001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x50730000|0x50730001|0xF8000000|0x48000000|0x78000000|0x88000000|0xF8000000|0x48000000|0x78000000|0x88000000}
// PON_FIXTURE events: poke=0x40100004:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0xFFFFFFFE} poke=0x40100008:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x4010000C:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100010:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100014:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100018:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x4010001C:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001}
// PON_FIXTURE events: poke=0x40100020:{0x80000005|0x80012345|0x88000000|0x90000007|0x98000007|0xA0000004|0xA0000800|0xA8000003|0xB0000000|0xB8000003|0xC0004001|0xC0050023|0xC8000000|0xC8000001|0xD0000004|0xD0000800|0xD8000100|0xE0000080|0xE8000002|0xF0000002|0xF8000000|0x1|0x0|0x8028005|0x800A000|0x805000F|0x10000080|0x10000003|0x18000004|0x18000080|0x20000080|0x20000100|0x28000002|0x28000001|0x30000002|0x30000001|0x38000002|0x38000001|0x40000002|0x40000020|0x40000025|0x48000000|0x70000010|0x78000000|0x50010000|0x50010001|0x50020000|0x50020001|0x50030004|0x5004E007|0x50050000|0x50050001|0x50061805|0x50060000|0x50070000|0x50070001|0x50070004|0x50070002|0x50070008|0x50080000|0x50080001|0x50090000|0x50090001|0x500A0000|0x500B0000|0x500B0001|0x500C0000|0x500C0001|0x500D0001|0x500D8001|0x500D0000|0x500E0000|0x500E0001|0x500F0000|0x500F0001|0x500F0002|0x50100000|0x50100001|0x50100002|0x50110103|0x50110003|0x50120003|0x50120103|0x50130000|0x50130400|0x50140000|0x50140400|0x50150000|0x50150001|0x50160011|0x50160000|0x50170000|0x50170001|0x50180000|0x50180001|0x50190000|0x50190001|0x501A0000|0x501A0001|0x501B0000|0x501B0001|0x501C0000|0x501C0003|0x501D0011|0x501D0000|0x501E0003|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50210032|0x50210000|0x50220000|0x50220001|0x50231805|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50260000|0x50260001|0x50270000|0x50270001|0x50280000|0x50280001|0x50290000|0x50290001|0x502A0002|0x502A0008|0x502A0001|0x502B0003|0x502C0003|0x502D0000|0x502D0001|0x502E0000|0x502E0001|0x502F0003|0x50300003|0x5031000A|0x50310000|0x50320000|0x50320001|0x50330000|0x50330001|0x50340000|0x50340001|0x50350000|0x50350001|0x50360000|0x50360001|0x50370000|0x50370001|0x50380000|0x50380001|0x50390003|0x50390000|0x503A0003|0x503A0000|0x503B0000|0x503B0001|0x503C0000|0x503C0001|0x503D0007|0x503D0107|0x503D0005|0x503E0007|0x503E0107|0x503E0005|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50400000|0x50400001|0x50410000|0x50410003|0x50420007|0x50420107|0x50430005|0x50430000|0x50430005|0x50441805|0x50450000|0x50450001|0x50460000|0x50460001|0x50470000|0x50470001|0x50480000|0x50480001|0x50490000|0x50490400|0x504A0000|0x504A0400|0x504B0000|0x504B0001|0x504C0007|0x504C0107|0x504D0003|0x504E0000|0x504E0001|0x504F0000|0x504F0001|0x504F0003|0x504F0002|0x50500000|0x50500001|0x50510000|0x50510001|0x50520000|0x50520001|0x50530000|0x50530001|0x50540000|0x50540001|0x50550000|0x50550001|0x50560000|0x50560001|0x50570000|0x50570001|0x50580000|0x50580001|0x50590000|0x50590001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x505C0003|0x505C0000|0x505D0003|0x505D0023|0x505D8003|0x505D8023|0x505E0000|0x505E0001|0x505F0005|0x505F0000|0x50600000|0x50600001|0x50610000|0x50610001|0x50620000|0x50620001|0x50630005|0x50640005|0x50650000|0x50650001|0x50660004|0x50670004|0x50680000|0x50680001|0x50690000|0x50690001|0x506A0004|0x506B0000|0x506B0001|0x506C0000|0x506C0001|0x506D0000|0x506D0001|0x506E0000|0x506E0001|0x506F0000|0x506F0001|0x50700000|0x50700001|0x50710000|0x50710001|0x50720000|0x50720001|0x50730000|0x50730001|0x50740000|0x50740001|0x50750001|0x50750002|0x50760001|0x50760002|0x50770001|0x50770002|0x50780004|0x50790004|0x507A0000|0x507A0001|0x507B0004|0x507C0000|0x507C0400|0x507D0000|0x507D0001|0x507E0005|0x507E0003|0x507F0003|0x507F0023|0x586F0000|0x58180000|0x58180001|0x581C0000|0x581C0003|0x581D0011|0x581D0000|0x581F4011|0x581F8011|0x581F0000|0x581FC000|0x580A0000|0x58200805|0x5820F003|0x5820F803|0x58200003|0x58200C05|0x5820F405|0x58070000|0x58070001|0x58070004|0x58070002|0x58070008|0x58370000|0x58370001|0x58150000|0x58150001|0x583F0100|0x583F0101|0x583F0107|0x583F0108|0x583F0109|0x583F010A|0x583F010B|0x583F0050|0x583F0200|0x58160011|0x58160000|0x58061805|0x58060000|0x58640005|0x580E0000|0x580E0001|0x58080000|0x58080001|0x586E0000|0x586E0001|0x58730000|0x58730001|0x58190000|0x58190001|0x583C0000|0x583C0001|0x58110103|0x58110003|0x58120003|0x58120103|0x50070000|0x50070001|0x50070004|0x50070002|0x50070008|0x50070000|0x50070001|0x50070004|0x50070002|0x50070008|0x50070000|0x50070001|0x50070004|0x50070002|0x50070008|0x500A0000|0x500A0000|0x500A0000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x503D0007|0x503D0107|0x503D0005|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50231805|0x50231805|0x50231805|0x50231805|0x50231805|0x50430005|0x50430000|0x50430005|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50110103|0x50110003|0x50110103|0x50110003|0x50120003|0x50120103|0x50120003|0x50120103|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50370000|0x50370001|0x50370000|0x50370001|0x50150000|0x50150001|0x50150000|0x50150001|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50160011|0x50160000|0x50160011|0x50160000|0x50061805|0x50060000|0x50061805|0x50060000|0x50441805|0x50441805|0x50190000|0x50190001|0x50190000|0x50190001|0x503C0000|0x503C0001|0x50740000|0x50740001|0x50560000|0x50560001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x50600000|0x50600001|0x50640005|0x502A0002|0x502A0008|0x502A0001|0x503E0007|0x503E0107|0x503E0005|0x50420007|0x50420107|0x504C0007|0x504C0107|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50410000|0x50410003|0x50630005|0x502C0003|0x50300003|0x50330000|0x50330001|0x50340000|0x50340001|0x502D0000|0x502D0001|0x502E0000|0x502E0001|0x50490000|0x50490400|0x50100000|0x50100001|0x50100002|0x507C0000|0x507C0400|0x50130000|0x50130400|0x50140000|0x50140400|0x500D0001|0x500D8001|0x500D0000|0x500F0000|0x500F0001|0x500F0002|0x50030004|0x505D0003|0x505D0023|0x505D8003|0x505D8023|0x50080000|0x50080001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x50730000|0x50730001|0xF8000000|0x48000000|0x78000000|0x88000000|0xF8000000|0x48000000|0x78000000|0x88000000|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0}
// PON_FIXTURE events: poke=0x40100024:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100028:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x4010002C:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100030:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0x1|0x1|0x1} poke=0x40100034:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0x586F0000|0x586F0000|0x586F0000|0x586F0000} poke=0x40100038:{0x0} poke=0x4010003C:{0x0} poke=0x40100040:{0x0} poke=0x40100044:{0x0} poke=0x40100048:{0x0} poke=0x4010004C:{0x0} poke=0x40100050:{0x0} poke=0x40100054:{0x0} poke=0x40100058:{0x0} poke=0x4010005C:{0x0} poke=0x40100060:{0x0} poke=0x40100064:{0x0} poke=0x40100068:{0x0} poke=0x4010006C:{0x0} poke=0x40100070:{0x0} poke=0x40100074:{0x0} poke=0x40100078:{0x0} poke=0x4010007C:{0x0} poke=0x40100080:{0x0} poke=0x40100084:{0x0} poke=0x40100088:{0x0} poke=0x4010008C:{0x0} poke=0x40100090:{0x0} poke=0x40100094:{0x0} poke=0x40100098:{0x0} poke=0x4010009C:{0x0} poke=0x40100100:0x50080000 poke=0x40100104:0x40100100 poke=0x40100108:0x0 poke=0x4010010C:0x0 poke=0x40100110:0x0 poke=0x40100114:0x0 poke=0x40100118:0x0 poke=0x4010011C:0x0 poke=0x40100120:0x0 poke=0x40100124:0x0 poke=0x40100128:0x0 poke=0x4010012C:0x0 poke=0x40100130:0x0 poke=0x40100134:0x0 poke=0x40100138:0x0 poke=0x4010013C:0x0 poke=0x40100180:{0x1|0x0|0x50450000|0x50170000|0x10000080|0x50080000|0x506E0000} poke=0x40100184:{0x0|0x40100190|0x2} poke=0x40100188:{0x0|0x1} poke=0x4010018C:0x0 poke=0x40100190:{0x0|0x1} poke=0x40100194:0x0 poke=0x40100198:0x0 poke=0x4010019C:0x0 poke=0x401001A0:0x0 poke=0x401001A4:0x0 poke=0x401001A8:0x0 poke=0x401001AC:0x0 poke=0x401001B0:0x0 poke=0x401001B4:0x0 poke=0x401001B8:0x0 poke=0x401001BC:0x0 poke=0x4A700000:{0x80|0x80|0x4000080|0x8000080|0x1000080|0x10080|0x8080|0x81|0x0|0x10000|0x4000000|0x8000000|0x4008081} stub=0x00071193:{0x4D300000|0x4D300000|0x4D300000|0x4D400000|0x0} stub=0x00076DD4:{0x0|0x4D500000|0x4D500000} stub=0x00070144:{0x0|0x4B100000} stub=0x0006FE57:{0x0|0x4E000000} stub=0x000692AC:{0x0|0x1|0x2|0x3} out=0x000692AC:8@0:{0x4B100000|0x4B200000} out=0x000692AC:8@4:{0x4B200000|0x4B100000} out=0x000692AC:8@8:{0x4B100000|0x4B200000} stub=0x0006C064:{0xFFFFFFFF|0x0|0x2} stub=0x000694BB:{0x0|0x1} stub=0x0006D63C:{0x0|0x0|0x0|0x1} stub=0x00069537:{0x0|0x1|0x2} stub=0x0002E04A:f{1|2|0.5} stub=0x000680A4:f{0|90|-90|170|-170|200} stub=0x000680C7:f{0|90|-90|170|300}
// PON_FIXTURE events: stub=0x00027528:f{0|1|-1|3|0.5} stub=0x00023F1D:f{0|1|-1|200|-200|0} stub=0x00068D46:f{0|90|-45|200} stub=0x0006913B:f{0|0.5|0.25|0.99} stub=0x00011030:f{0|100|1000} stub=0x00054C97:{0x0|0x4AA00000} stub=0x000CB7B3:{0x0|0x1} stub=0x0006C038:{0x0|0x4|0xFF} out=0x0006B3C7:1@0:float out=0x0006B3C7:1@4:float out=0x0006B3C7:1@8:float deref=0x0006B3C7:2:12 deref=0x000683C9:ecx:12 deref=0x00056D17:ecx:12 deref=0x000680C7:ecx:12 deref=0x00023ECD:1:12 deref=0x00023ECD:2:12 deref=0x000692AC:0:12 deref=0x00023F1D:2:4 argmask=0x00076DD4:2:0xFF execute=0x00069537
// PON_FIXTURE events: poke=0x002FBE00:{0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x1} poke=0x002EEC5C:0x4A800000 poke=0x002EEC54:0x4A000000 poke=0x002EF594:0x4A400000 poke=0x002EA6D8:0x4AB00000 poke=0x002FBDC0:{0x0|0x0|0x0|0x0|0xFFFFFFFF} poke=0x002EECA4:{0x3D088889|0x3F800000} poke=0x4A8002B0:{0x3D088889|0x3F800000} poke=0x4A800278:{0x4C000000|0x4C000000|0x0} poke=0x4A8002AC:0x4A900000 poke=0x4A90009C:0x0 poke=0x4A000000:{0x0|0x10} poke=0x4A0001E0:{0x0|0x6|0x80004} poke=0x4A400314:{0x0|0x3} poke=0x4F000350:{0x0|0x0|0x0|0x0|0x0|0x0|0x0|0xFFFFFFEC} poke=0x4F00051C:{0x4C000000|0x4C000000|0x4C000000|0x4C000000|0x4C000000|0x0} poke=0x4F000520:0x4C700000 poke=0x4F0006F0:{0x23F1D|0x23F1D|0x23F1D|0x0} poke=0x4F0006B8:{0x0|0x4C800000} poke=0x4F0006F4:{0x3F800000|0x40000000} poke=0x4F0007EC:0x4C900000 poke=0x4F0007D4:{0x4D000000|0x4D000000|0x4D000000|0x4D000000|0x4D600000} poke=0x4F000760:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000764:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000768:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000774:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F00076C:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000780:{0x0|0x0|0x4B200000} poke=0x4F000784:{0x0|0x0|0x4B100000} poke=0x4F000788:0x0 poke=0x4F0006D4:{0x0|0x4|0x80000|0x100|0x1104|0x400000|0x80804|0x8000|0x804|0x900} poke=0x4F0006D8:{0x0|0x20FE4000|0x8000000|0x2000000|0x80000} poke=0x4F0006E0:{0x0|0x1|0x30004|0x30008|0x30002|0x10000|0x80000F|0x40002|0x8000040A|0x8F|0x80003|0x4A} poke=0x4F0006E4:{0x0|0x42340000|0xC32A0000|0x43480000|0xC3480000} poke=0x4F0006F8:{0x0|0x2|0x8|0x10000} poke=0x4F00075C:{0x0|0x41200000|0xC1200000|0x3F800000|0xBF800000} poke=0x4F000778:{0x4D100000|0x4D100000|0x0} poke=0x4F00077C:{0x0|0x40A00000|0x42480000} poke=0x4F000794:{0x0|0xB|0x5} poke=0x4F00079C:{0x0|0x41F00000|0xC2C80000} poke=0x4F0007A4:{0x0|0x3F800000} poke=0x4F0007AC:{0x0|0xBF800000|0x40A00000} poke=0x4F0003AC:{0x0|0x461C4000} poke=0x4F0003B4:{0x0|0x40A00000} poke=0x4F0003B8:{0x0|0x40A00000} poke=0x4F000330:{0x0|0x3F333333} poke=0x4F000340:{0x0|0x40A00000} poke=0x4F000364:{0x0|0x41200000} poke=0x4F00039C:{0x0|0x4E000000} poke=0x4F000480:{0x0|0x2|0x8|0x1} poke=0x4F000514:{0x0|0x5} poke=0x4F0007C4:{0x0|0x40400000} poke=0x4F0008E8:{0x0|0x40A00000} poke=0x4F0008F4:{0x0|0x40400000} poke=0x4F000960:{0x0|0x44FA0000} poke=0x4C800014:0x3FC00000 poke=0x4C80001C:0x4C810000 poke=0x4D000064:{0x0|0x0|0x0|0x0|0x0|0x1} poke=0x4D000034:0x4D100000 poke=0x4D000038:{0x4D200000|0x4D200000|0x4D200000|0x0} poke=0x4D00003C:{0x4D100034|0x4D100044|0x0} poke=0x4D000040:{0x3F800000|0x40000000} poke=0x4D000050:{0x3F800000|0x3F800000|0xBF800000|0x0} poke=0x4D000054:{0x0|0x41200000|0xC0400000|0x42200000} poke=0x4D000208:{0x0|0x4D500000|0x4D600000} poke=0x4D000044:{0x0|0x0|0x8} poke=0x4D600208:0x0 poke=0x4D500208:{0x0|0x4D600000} poke=0x4D700208:0x0 poke=0x4D600034:{0x4D300000|0x0} poke=0x4D600050:{0x3F800000|0xBF800000|0xBD4CCCCD} poke=0x4D60004C:{0x3F000000|0x0} poke=0x4D60020C:{0x4D000000|0x0}
// PON_FIXTURE events: poke=0x4D600208:{0x0|0x4D800000} poke=0x4D800208:0x0 poke=0x4D600038:{0x4D200000|0x0} poke=0x4D600060:{0x0|0x4D710000} poke=0x4D100024:{0x3000004|0xA|0x200000A} poke=0x4D100030:0x40100180 poke=0x4D100038:{0x4000|0x80000000|0x40000000} poke=0x4D100048:{0x7FFF|0x100} poke=0x4D100020:{0x0|0x41F00000} poke=0x4D100044:{0x4D200000|0x0} poke=0x4D100034:{0x4D200000|0x0} poke=0x4D20002E:{0x1E|0x10010} poke=0x4D200028:{0xFFFF0000|0x5} poke=0x4D200024:{0x2|0x5|0x1|0xFFFFFFFF} poke=0x4D200020:{0xC69C4000|0x3F000000|0xBF000000} poke=0x4D20001C:0x4D720000 poke=0x4D720008:{0x1|0x2} poke=0x4D300004:{0x0|0x0|0x4} poke=0x4D300008:{0x0|0x0|0x4} poke=0x4D300024:{0x1050004|0xC0001|0x50002} poke=0x4D300028:{0x0|0x40000|0x1000000|0x1040000|0x100000} poke=0x4D300030:0x40100100 poke=0x4D300034:0x4D200000 poke=0x4D300000:{0x0|0x70000} poke=0x4D400004:{0x0|0x0|0x4} poke=0x4D400008:{0x0|0x0|0x4} poke=0x4D400024:{0x1050004|0xC0001|0x50002} poke=0x4D400028:{0x0|0x40000|0x1000000|0x1040000|0x100000} poke=0x4D400030:0x40100180 poke=0x4D400034:0x4D200000 poke=0x4D400000:{0x0|0x70000} poke=0x4D500038:{0x4D200000|0x4D730000|0x0} poke=0x4D730020:{0x3F000000|0xBF000000} poke=0x4D73002C:0x1E0000 poke=0x4D730024:{0x1|0xFFFFFFFF|0x2} poke=0x4D730028:0x5 poke=0x4D73001C:0x4D720000 poke=0x4D500040:{0x3F800000|0x3F000000} poke=0x4D500050:0x0 poke=0x4B10041C:0x4C100000 poke=0x4B1006D4:{0x4D700000|0x4D700000|0x0} poke=0x4B100668:{0x4F000100|0x4F000100|0x0|0x4B200000} poke=0x4B1005D4:{0x0|0x1000|0x40000|0x41000|0x400} poke=0x4B1005D5:{0x0|0x2} poke=0x4B100684:{0x0|0x0} poke=0x4B100680:{0x0|0x4F000100} poke=0x4B1005F4:0x3F800000 poke=0x4B1005B8:{0x0|0x4C800000} poke=0x4B1006EC:0x4C900000 poke=0x4B100660:{0x0|0x4F000100} poke=0x4B10026C:{0x0|0x3F800000} poke=0x4B20041C:0x4C100000 poke=0x4B2006D4:{0x4D700000|0x4D700000|0x0} poke=0x4B200668:{0x4F000100|0x4F000100|0x0|0x4B100000} poke=0x4B2005D4:{0x0|0x1000|0x40000|0x41000|0x400} poke=0x4B2005D5:{0x0|0x2} poke=0x4B200684:{0x0|0x4B100000|0x4F000100} poke=0x4B200680:{0x0|0x4B100000} poke=0x4B2005F4:0x3F800000 poke=0x4B2005B8:{0x0|0x4C800000} poke=0x4B2006EC:0x4C900000 poke=0x4B200660:{0x0|0x4F000100} poke=0x4B20026C:{0x0|0x3F800000} poke=0x4D700060:{0x4D710000|0x4D710000|0x0} poke=0x4D700054:{0x41000000|0x41000000|0x0|0x40400000|0x41A00000} poke=0x4D700034:{0x4D100000|0x4D100000|0x4D300000} poke=0x4D700050:{0x3F800000|0xBF800000} poke=0x4D71000C:{0xA|0xA|0x2} poke=0x4D710008:{0xF|0xF|0x1} poke=0x4D71000E:{0x0|0x5A} poke=0x4D710020:{0x3F800000|0x42C80000|0x3F000000} poke=0x4D71001C:{0x0|0x41200000} poke=0x4D710024:{0x0|0x41200000} poke=0x4C100144:0x4C610000 poke=0x4C61002C:{0x1|0x2} poke=0x4C610044:{0x7|0x8|0x10007|0x5} poke=0x4C000144:0x4C600000 poke=0x4C60002C:{0x1|0x2} poke=0x4C600044:{0x7|0x8|0x10007|0x5} poke=0x4C000420:{0x0|0x4C100000} poke=0x4C00041C:{0x0|0x4C100000} poke=0x4C0000C8:{0x0|0x4C200000} poke=0x4C0000B8:{0x0|0xFFFFFFFF|0x4} poke=0x4C0000BC:{0x0|0x1} poke=0x4C0000C0:{0x0|0xFFFFFFFF|0x2}
// PON_FIXTURE events: poke=0x4C0000C4:{0x0|0x1} poke=0x4C700050:0x4C710000 poke=0x4C700054:0x4C720000 poke=0x4C710000:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C710004:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C710008:{0x0|0x0|0x0|0x3F800000} poke=0x4C720000:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C720004:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C71000C:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C710010:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C710014:{0x0|0x0|0x0|0x3F800000} poke=0x4C720008:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C72000C:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C710018:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C71001C:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C710020:{0x0|0x0|0x0|0x3F800000} poke=0x4C720010:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C720014:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C710024:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C710028:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C71002C:{0x0|0x0|0x0|0x3F800000} poke=0x4C720018:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C72001C:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C90004C:0x40000000 poke=0x4C810004:0x3F800000 poke=0x400FFFFC:0x0 poke=0x40100000:{0x501F0011|0x501F4011|0x501F8011|0x501FC011} poke=0x40100004:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0xFFFFFFFE} poke=0x40100008:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x4010000C:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100010:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100014:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100018:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x4010001C:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001}
// PON_FIXTURE events: poke=0x40100020:{0x80000005|0x80012345|0x88000000|0x90000007|0x98000007|0xA0000004|0xA0000800|0xA8000003|0xB0000000|0xB8000003|0xC0004001|0xC0050023|0xC8000000|0xC8000001|0xD0000004|0xD0000800|0xD8000100|0xE0000080|0xE8000002|0xF0000002|0xF8000000|0x1|0x0|0x8028005|0x800A000|0x805000F|0x10000080|0x10000003|0x18000004|0x18000080|0x20000080|0x20000100|0x28000002|0x28000001|0x30000002|0x30000001|0x38000002|0x38000001|0x40000002|0x40000020|0x40000025|0x48000000|0x70000010|0x78000000|0x50010000|0x50010001|0x50020000|0x50020001|0x50030004|0x5004E007|0x50050000|0x50050001|0x50061805|0x50060000|0x50070000|0x50070001|0x50070004|0x50070002|0x50070008|0x50080000|0x50080001|0x50090000|0x50090001|0x500A0000|0x500B0000|0x500B0001|0x500C0000|0x500C0001|0x500D0001|0x500D8001|0x500D0000|0x500E0000|0x500E0001|0x500F0000|0x500F0001|0x500F0002|0x50100000|0x50100001|0x50100002|0x50110103|0x50110003|0x50120003|0x50120103|0x50130000|0x50130400|0x50140000|0x50140400|0x50150000|0x50150001|0x50160011|0x50160000|0x50170000|0x50170001|0x50180000|0x50180001|0x50190000|0x50190001|0x501A0000|0x501A0001|0x501B0000|0x501B0001|0x501C0000|0x501C0003|0x501D0011|0x501D0000|0x501E0003|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50210032|0x50210000|0x50220000|0x50220001|0x50231805|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50260000|0x50260001|0x50270000|0x50270001|0x50280000|0x50280001|0x50290000|0x50290001|0x502A0002|0x502A0008|0x502A0001|0x502B0003|0x502C0003|0x502D0000|0x502D0001|0x502E0000|0x502E0001|0x502F0003|0x50300003|0x5031000A|0x50310000|0x50320000|0x50320001|0x50330000|0x50330001|0x50340000|0x50340001|0x50350000|0x50350001|0x50360000|0x50360001|0x50370000|0x50370001|0x50380000|0x50380001|0x50390003|0x50390000|0x503A0003|0x503A0000|0x503B0000|0x503B0001|0x503C0000|0x503C0001|0x503D0007|0x503D0107|0x503D0005|0x503E0007|0x503E0107|0x503E0005|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50400000|0x50400001|0x50410000|0x50410003|0x50420007|0x50420107|0x50430005|0x50430000|0x50430005|0x50441805|0x50450000|0x50450001|0x50460000|0x50460001|0x50470000|0x50470001|0x50480000|0x50480001|0x50490000|0x50490400|0x504A0000|0x504A0400|0x504B0000|0x504B0001|0x504C0007|0x504C0107|0x504D0003|0x504E0000|0x504E0001|0x504F0000|0x504F0001|0x504F0003|0x504F0002|0x50500000|0x50500001|0x50510000|0x50510001|0x50520000|0x50520001|0x50530000|0x50530001|0x50540000|0x50540001|0x50550000|0x50550001|0x50560000|0x50560001|0x50570000|0x50570001|0x50580000|0x50580001|0x50590000|0x50590001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x505C0003|0x505C0000|0x505D0003|0x505D0023|0x505D8003|0x505D8023|0x505E0000|0x505E0001|0x505F0005|0x505F0000|0x50600000|0x50600001|0x50610000|0x50610001|0x50620000|0x50620001|0x50630005|0x50640005|0x50650000|0x50650001|0x50660004|0x50670004|0x50680000|0x50680001|0x50690000|0x50690001|0x506A0004|0x506B0000|0x506B0001|0x506C0000|0x506C0001|0x506D0000|0x506D0001|0x506E0000|0x506E0001|0x506F0000|0x506F0001|0x50700000|0x50700001|0x50710000|0x50710001|0x50720000|0x50720001|0x50730000|0x50730001|0x50740000|0x50740001|0x50750001|0x50750002|0x50760001|0x50760002|0x50770001|0x50770002|0x50780004|0x50790004|0x507A0000|0x507A0001|0x507B0004|0x507C0000|0x507C0400|0x507D0000|0x507D0001|0x507E0005|0x507E0003|0x507F0003|0x507F0023|0x586F0000|0x58180000|0x58180001|0x581C0000|0x581C0003|0x581D0011|0x581D0000|0x581F4011|0x581F8011|0x581F0000|0x581FC000|0x580A0000|0x58200805|0x5820F003|0x5820F803|0x58200003|0x58200C05|0x5820F405|0x58070000|0x58070001|0x58070004|0x58070002|0x58070008|0x58370000|0x58370001|0x58150000|0x58150001|0x583F0100|0x583F0101|0x583F0107|0x583F0108|0x583F0109|0x583F010A|0x583F010B|0x583F0050|0x583F0200|0x58160011|0x58160000|0x58061805|0x58060000|0x58640005|0x580E0000|0x580E0001|0x58080000|0x58080001|0x586E0000|0x586E0001|0x58730000|0x58730001|0x58190000|0x58190001|0x583C0000|0x583C0001|0x58110103|0x58110003|0x58120003|0x58120103|0x50070000|0x50070001|0x50070004|0x50070002|0x50070008|0x50070000|0x50070001|0x50070004|0x50070002|0x50070008|0x50070000|0x50070001|0x50070004|0x50070002|0x50070008|0x500A0000|0x500A0000|0x500A0000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x503D0007|0x503D0107|0x503D0005|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50231805|0x50231805|0x50231805|0x50231805|0x50231805|0x50430005|0x50430000|0x50430005|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50110103|0x50110003|0x50110103|0x50110003|0x50120003|0x50120103|0x50120003|0x50120103|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50370000|0x50370001|0x50370000|0x50370001|0x50150000|0x50150001|0x50150000|0x50150001|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50160011|0x50160000|0x50160011|0x50160000|0x50061805|0x50060000|0x50061805|0x50060000|0x50441805|0x50441805|0x50190000|0x50190001|0x50190000|0x50190001|0x503C0000|0x503C0001|0x50740000|0x50740001|0x50560000|0x50560001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x50600000|0x50600001|0x50640005|0x502A0002|0x502A0008|0x502A0001|0x503E0007|0x503E0107|0x503E0005|0x50420007|0x50420107|0x504C0007|0x504C0107|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50410000|0x50410003|0x50630005|0x502C0003|0x50300003|0x50330000|0x50330001|0x50340000|0x50340001|0x502D0000|0x502D0001|0x502E0000|0x502E0001|0x50490000|0x50490400|0x50100000|0x50100001|0x50100002|0x507C0000|0x507C0400|0x50130000|0x50130400|0x50140000|0x50140400|0x500D0001|0x500D8001|0x500D0000|0x500F0000|0x500F0001|0x500F0002|0x50030004|0x505D0003|0x505D0023|0x505D8003|0x505D8023|0x50080000|0x50080001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x50730000|0x50730001|0xF8000000|0x48000000|0x78000000|0x88000000|0xF8000000|0x48000000|0x78000000|0x88000000|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0}
// PON_FIXTURE events: poke=0x40100024:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100028:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x4010002C:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100030:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0x1|0x1|0x1} poke=0x40100034:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0x586F0000|0x586F0000|0x586F0000|0x586F0000} poke=0x40100038:{0x0} poke=0x4010003C:{0x0} poke=0x40100040:{0x0} poke=0x40100044:{0x0} poke=0x40100048:{0x0} poke=0x4010004C:{0x0} poke=0x40100050:{0x0} poke=0x40100054:{0x0} poke=0x40100058:{0x0} poke=0x4010005C:{0x0} poke=0x40100060:{0x0} poke=0x40100064:{0x0} poke=0x40100068:{0x0} poke=0x4010006C:{0x0} poke=0x40100070:{0x0} poke=0x40100074:{0x0} poke=0x40100078:{0x0} poke=0x4010007C:{0x0} poke=0x40100080:{0x0} poke=0x40100084:{0x0} poke=0x40100088:{0x0} poke=0x4010008C:{0x0} poke=0x40100090:{0x0} poke=0x40100094:{0x0} poke=0x40100098:{0x0} poke=0x4010009C:{0x0} poke=0x40100100:0x50080000 poke=0x40100104:0x40100100 poke=0x40100108:0x0 poke=0x4010010C:0x0 poke=0x40100110:0x0 poke=0x40100114:0x0 poke=0x40100118:0x0 poke=0x4010011C:0x0 poke=0x40100120:0x0 poke=0x40100124:0x0 poke=0x40100128:0x0 poke=0x4010012C:0x0 poke=0x40100130:0x0 poke=0x40100134:0x0 poke=0x40100138:0x0 poke=0x4010013C:0x0 poke=0x40100180:{0x1|0x0|0x50450000|0x50170000|0x10000080|0x50080000|0x506E0000} poke=0x40100184:{0x0|0x40100190|0x2} poke=0x40100188:{0x0|0x1} poke=0x4010018C:0x0 poke=0x40100190:{0x0|0x1} poke=0x40100194:0x0 poke=0x40100198:0x0 poke=0x4010019C:0x0 poke=0x401001A0:0x0 poke=0x401001A4:0x0 poke=0x401001A8:0x0 poke=0x401001AC:0x0 poke=0x401001B0:0x0 poke=0x401001B4:0x0 poke=0x401001B8:0x0 poke=0x401001BC:0x0 poke=0x4A700000:{0x80|0x80|0x4000080|0x8000080|0x1000080|0x10080|0x8080|0x81|0x0|0x10000|0x4000000|0x8000000|0x4008081} stub=0x00071193:{0x4D300000|0x4D300000|0x4D300000|0x4D400000|0x0} stub=0x00076DD4:{0x0|0x4D500000|0x4D500000} stub=0x00070144:{0x0|0x4B100000} stub=0x0006FE57:{0x0|0x4E000000} stub=0x000692AC:{0x0|0x1|0x2|0x3} out=0x000692AC:8@0:{0x4B100000|0x4B200000} out=0x000692AC:8@4:{0x4B200000|0x4B100000} out=0x000692AC:8@8:{0x4B100000|0x4B200000} stub=0x0006C064:{0xFFFFFFFF|0x0|0x2} stub=0x000694BB:{0x0|0x1} stub=0x0006D63C:{0x0|0x0|0x0|0x1} stub=0x00069537:{0x0|0x1|0x2} stub=0x0002E04A:f{1|2|0.5} stub=0x000680A4:f{0|90|-90|170|-170|200} stub=0x000680C7:f{0|90|-90|170|300}
// PON_FIXTURE events: stub=0x00027528:f{0|1|-1|3|0.5} stub=0x00023F1D:f{0|1|-1|200|-200|0} stub=0x00068D46:f{0|90|-45|200} stub=0x0006913B:f{0|0.5|0.25|0.99} stub=0x00011030:f{0|100|1000} stub=0x00054C97:{0x0|0x4AA00000} stub=0x000CB7B3:{0x0|0x1} stub=0x0006C038:{0x0|0x4|0xFF} out=0x0006B3C7:1@0:float out=0x0006B3C7:1@4:float out=0x0006B3C7:1@8:float deref=0x0006B3C7:2:12 deref=0x000683C9:ecx:12 deref=0x00056D17:ecx:12 deref=0x000680C7:ecx:12 deref=0x00023ECD:1:12 deref=0x00023ECD:2:12 deref=0x000692AC:0:12 deref=0x00023F1D:2:4 argmask=0x00076DD4:2:0xFF execute=0x00069537
// PON_FIXTURE events: poke=0x002FBE00:{0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x1} poke=0x002EEC5C:0x4A800000 poke=0x002EEC54:0x4A000000 poke=0x002EF594:0x4A400000 poke=0x002EA6D8:0x4AB00000 poke=0x002FBDC0:{0x0|0x0|0x0|0x0|0xFFFFFFFF} poke=0x002EECA4:{0x3D088889|0x3F800000} poke=0x4A8002B0:{0x3D088889|0x3F800000} poke=0x4A800278:{0x4C000000|0x4C000000|0x0} poke=0x4A8002AC:0x4A900000 poke=0x4A90009C:0x0 poke=0x4A000000:{0x0|0x10} poke=0x4A0001E0:{0x0|0x6|0x80004} poke=0x4A400314:{0x0|0x3} poke=0x4F000350:{0x0|0x0|0x0|0x0|0x0|0x0|0x0|0xFFFFFFEC} poke=0x4F00051C:{0x4C000000|0x4C000000|0x4C000000|0x4C000000|0x4C000000|0x0} poke=0x4F000520:0x4C700000 poke=0x4F0006F0:{0x23F1D|0x23F1D|0x23F1D|0x0} poke=0x4F0006B8:{0x0|0x4C800000} poke=0x4F0006F4:{0x3F800000|0x40000000} poke=0x4F0007EC:0x4C900000 poke=0x4F0007D4:{0x4D000000|0x4D000000|0x4D000000|0x4D000000|0x4D600000} poke=0x4F000760:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000764:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000768:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000774:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F00076C:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000760:{0x0|0x4B100000|0x4B200000|0x4B100000|0x4B300000} poke=0x4B300680:0x0 poke=0x4B300684:0x0 poke=0x4B3006D4:0x0 poke=0x4B30041C:0x4C100000 poke=0x4B300668:0x0 poke=0x4B3005D4:0x0 poke=0x4F000780:{0x0|0x0|0x4B200000} poke=0x4F000784:{0x0|0x0|0x4B100000} poke=0x4F000788:0x0 poke=0x4F0006D4:{0x0|0x4|0x80000|0x100|0x1104|0x400000|0x80804|0x8000|0x804|0x900} poke=0x4F0006D8:{0x0|0x20FE4000|0x8000000|0x2000000|0x80000} poke=0x4F0006E0:{0x0|0x1|0x30004|0x30008|0x30002|0x10000|0x80000F|0x40002|0x8000040A|0x8F|0x80003|0x4A} poke=0x4F0006E4:{0x0|0x42340000|0xC32A0000|0x43480000|0xC3480000} poke=0x4F0006F8:{0x0|0x2|0x8|0x10000} poke=0x4F00075C:{0x0|0x41200000|0xC1200000|0x3F800000|0xBF800000} poke=0x4F000778:{0x4D100000|0x4D100000|0x0} poke=0x4F00077C:{0x0|0x40A00000|0x42480000} poke=0x4F000794:{0x0|0xB|0x5} poke=0x4F00079C:{0x0|0x41F00000|0xC2C80000} poke=0x4F0007A4:{0x0|0x3F800000} poke=0x4F0007AC:{0x0|0xBF800000|0x40A00000} poke=0x4F0003AC:{0x0|0x461C4000} poke=0x4F0003B4:{0x0|0x40A00000} poke=0x4F0003B8:{0x0|0x40A00000} poke=0x4F000330:{0x0|0x3F333333} poke=0x4F000340:{0x0|0x40A00000} poke=0x4F000364:{0x0|0x41200000} poke=0x4F00039C:{0x0|0x4E000000} poke=0x4F000480:{0x0|0x2|0x8|0x1} poke=0x4F000514:{0x0|0x5} poke=0x4F0007C4:{0x0|0x40400000} poke=0x4F0008E8:{0x0|0x40A00000} poke=0x4F0008F4:{0x0|0x40400000} poke=0x4F000960:{0x0|0x44FA0000} poke=0x4C800014:0x3FC00000 poke=0x4C80001C:0x4C810000 poke=0x4D000064:{0x0|0x0|0x0|0x0|0x0|0x1} poke=0x4D000034:0x4D100000 poke=0x4D000038:{0x4D200000|0x4D200000|0x4D200000|0x0} poke=0x4D00003C:{0x4D100034|0x4D100044|0x0} poke=0x4D000040:{0x3F800000|0x40000000} poke=0x4D000050:{0x3F800000|0x3F800000|0xBF800000|0x0} poke=0x4D000054:{0x0|0x41200000|0xC0400000|0x42200000} poke=0x4D000208:{0x0|0x4D500000|0x4D600000} poke=0x4D000044:{0x0|0x0|0x8} poke=0x4D600208:0x0
// PON_FIXTURE events: poke=0x4D500208:{0x0|0x4D600000} poke=0x4D700208:0x0 poke=0x4D600034:{0x4D300000|0x0} poke=0x4D600050:{0x3F800000|0xBF800000|0xBD4CCCCD} poke=0x4D60004C:{0x3F000000|0x0} poke=0x4D60020C:{0x4D000000|0x0} poke=0x4D600208:{0x0|0x4D800000} poke=0x4D800208:0x0 poke=0x4D600038:{0x4D200000|0x0} poke=0x4D600060:{0x0|0x4D710000} poke=0x4D100024:{0x3000004|0xA|0x200000A} poke=0x4D100030:0x40100180 poke=0x4D100038:{0x4000|0x80000000|0x40000000} poke=0x4D100048:{0x7FFF|0x100} poke=0x4D100020:{0x0|0x41F00000} poke=0x4D100044:{0x4D200000|0x0} poke=0x4D100034:{0x4D200000|0x0} poke=0x4D20002E:{0x1E|0x10010} poke=0x4D200028:{0xFFFF0000|0x5} poke=0x4D200024:{0x2|0x5|0x1|0xFFFFFFFF} poke=0x4D200020:{0xC69C4000|0x3F000000|0xBF000000} poke=0x4D20001C:0x4D720000 poke=0x4D720008:{0x1|0x2} poke=0x4D300004:{0x0|0x0|0x4} poke=0x4D300008:{0x0|0x0|0x4} poke=0x4D300024:{0x1050004|0xC0001|0x50002} poke=0x4D300028:{0x0|0x40000|0x1000000|0x1040000|0x100000} poke=0x4D300030:0x40100100 poke=0x4D300034:0x4D200000 poke=0x4D300000:{0x0|0x70000} poke=0x4D400004:{0x0|0x0|0x4} poke=0x4D400008:{0x0|0x0|0x4} poke=0x4D400024:{0x1050004|0xC0001|0x50002} poke=0x4D400028:{0x0|0x40000|0x1000000|0x1040000|0x100000} poke=0x4D400030:0x40100180 poke=0x4D400034:0x4D200000 poke=0x4D400000:{0x0|0x70000} poke=0x4D500038:{0x4D200000|0x4D730000|0x0} poke=0x4D500034:{0x4D300000|0x0|0x0} poke=0x4D730020:{0x3F000000|0xBF000000} poke=0x4D73002C:0x1E0000 poke=0x4D730024:{0x1|0xFFFFFFFF|0x2} poke=0x4D730028:0x5 poke=0x4D73001C:0x4D720000 poke=0x4D500040:{0x3F800000|0x3F000000} poke=0x4D500050:0x0 poke=0x4B10041C:0x4C100000 poke=0x4B1006D4:{0x4D700000|0x4D700000|0x0} poke=0x4B100668:{0x4F000100|0x4F000100|0x0|0x4B200000} poke=0x4B1005D4:{0x0|0x1000|0x40000|0x41000|0x400|0x200|0x41000} poke=0x4B100684:{0x0|0x0} poke=0x4B100680:{0x0|0x4F000100} poke=0x4B1005F4:0x3F800000 poke=0x4B1005B8:{0x0|0x4C800000} poke=0x4B1006EC:0x4C900000 poke=0x4B100660:{0x0|0x4F000100} poke=0x4B10026C:{0x0|0x3F800000} poke=0x4B20041C:0x4C100000 poke=0x4B2006D4:{0x4D700000|0x4D700000|0x0} poke=0x4B200668:{0x4F000100|0x4F000100|0x0|0x4B100000} poke=0x4B2005D4:{0x0|0x1000|0x40000|0x41000|0x400|0x200|0x41000} poke=0x4B200684:{0x0|0x4B100000|0x4F000100} poke=0x4B200680:{0x0|0x4B100000} poke=0x4B2005F4:0x3F800000 poke=0x4B2005B8:{0x0|0x4C800000} poke=0x4B2006EC:0x4C900000 poke=0x4B200660:{0x0|0x4F000100} poke=0x4B20026C:{0x0|0x3F800000} poke=0x4D700060:{0x4D710000|0x4D710000|0x0} poke=0x4D700054:{0x41000000|0x41000000|0x0|0x40400000|0x41A00000} poke=0x4D700034:{0x4D100000|0x4D100000|0x4D300000} poke=0x4D700050:{0x3F800000|0xBF800000} poke=0x4D71000C:{0xA|0xA|0x2|0x5A000A|0x5A0002} poke=0x4D710008:{0xF|0xF|0x1} poke=0x4D710020:{0x3F800000|0x42C80000|0x3F000000} poke=0x4D71001C:{0x0|0x41200000} poke=0x4D710024:{0x0|0x41200000} poke=0x4C100144:0x4C610000 poke=0x4C61002C:{0x1|0x2} poke=0x4C610044:{0x7|0x8|0x10007|0x5} poke=0x4C000144:0x4C600000 poke=0x4C60002C:{0x1|0x2} poke=0x4C600044:{0x7|0x8|0x10007|0x5}
// PON_FIXTURE events: poke=0x4C000420:{0x0|0x4C100000} poke=0x4C00041C:{0x0|0x4C100000} poke=0x4C0000C8:{0x0|0x4C200000} poke=0x4C0000B8:{0x0|0xFFFFFFFF|0x4} poke=0x4C0000BC:{0x0|0x1} poke=0x4C0000C0:{0x0|0xFFFFFFFF|0x2} poke=0x4C0000C4:{0x0|0x1} poke=0x4C700050:0x4C710000 poke=0x4C700054:0x4C720000 poke=0x4C710000:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C710004:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C710008:{0x0|0x0|0x0|0x3F800000} poke=0x4C720000:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C720004:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C71000C:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C710010:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C710014:{0x0|0x0|0x0|0x3F800000} poke=0x4C720008:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C72000C:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C710018:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C71001C:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C710020:{0x0|0x0|0x0|0x3F800000} poke=0x4C720010:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C720014:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C710024:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C710028:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C71002C:{0x0|0x0|0x0|0x3F800000} poke=0x4C720018:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C72001C:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C90004C:0x40000000 poke=0x4C810004:0x3F800000 poke=0x400FFFFC:0x0 poke=0x40100000:{0x500A0000} poke=0x40100004:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0xFFFFFFFE} poke=0x40100008:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0x1|0x1|0x1} poke=0x4010000C:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0x586F0000|0x586F0000|0x586F0000} poke=0x40100010:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100014:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100018:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x4010001C:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001}
// PON_FIXTURE events: poke=0x40100020:{0x80000005|0x80012345|0x88000000|0x90000007|0x98000007|0xA0000004|0xA0000800|0xA8000003|0xB0000000|0xB8000003|0xC0004001|0xC0050023|0xC8000000|0xC8000001|0xD0000004|0xD0000800|0xD8000100|0xE0000080|0xE8000002|0xF0000002|0xF8000000|0x1|0x0|0x8028005|0x800A000|0x805000F|0x10000080|0x10000003|0x18000004|0x18000080|0x20000080|0x20000100|0x28000002|0x28000001|0x30000002|0x30000001|0x38000002|0x38000001|0x40000002|0x40000020|0x40000025|0x48000000|0x70000010|0x78000000|0x50010000|0x50010001|0x50020000|0x50020001|0x50030004|0x5004E007|0x50050000|0x50050001|0x50061805|0x50060000|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50080000|0x50080001|0x50090000|0x50090001|0x500A0000|0x500B0000|0x500B0001|0x500C0000|0x500C0001|0x500D0001|0x500D8001|0x500D0000|0x500E0000|0x500E0001|0x500F0000|0x500F0001|0x500F0002|0x50100000|0x50100001|0x50100002|0x50110103|0x50110003|0x50120003|0x50120103|0x50130000|0x50130400|0x50140000|0x50140400|0x50150000|0x50150001|0x50160011|0x50160000|0x50170000|0x50170001|0x50180000|0x50180001|0x50190000|0x50190001|0x501A0000|0x501A0001|0x501B0000|0x501B0001|0x501C0000|0x501C0003|0x501D0011|0x501D0000|0x501E0003|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50210032|0x50210000|0x50220000|0x50220001|0x50231805|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50260000|0x50260001|0x50270000|0x50270001|0x50280000|0x50280001|0x50290000|0x50290001|0x502A0002|0x502A0008|0x502A0001|0x502B0003|0x502C0003|0x502D0000|0x502D0001|0x502E0000|0x502E0001|0x502F0003|0x50300003|0x5031000A|0x50310000|0x50320000|0x50320001|0x50330000|0x50330001|0x50340000|0x50340001|0x50350000|0x50350001|0x50360000|0x50360001|0x50370000|0x50370001|0x50380000|0x50380001|0x50390003|0x50390000|0x503A0003|0x503A0000|0x503B0000|0x503B0001|0x503C0000|0x503C0001|0x503D0007|0x503D0107|0x503D0005|0x503E0007|0x503E0107|0x503E0005|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50400000|0x50400001|0x50410000|0x50410003|0x50420007|0x50420107|0x50430005|0x50430000|0x50430005|0x50441805|0x50450000|0x50450001|0x50460000|0x50460001|0x50470000|0x50470001|0x50480000|0x50480001|0x50490000|0x50490400|0x504A0000|0x504A0400|0x504B0000|0x504B0001|0x504C0007|0x504C0107|0x504D0003|0x504E0000|0x504E0001|0x504F0000|0x504F0001|0x504F0003|0x504F0002|0x50500000|0x50500001|0x50510000|0x50510001|0x50520000|0x50520001|0x50530000|0x50530001|0x50540000|0x50540001|0x50550000|0x50550001|0x50560000|0x50560001|0x50570000|0x50570001|0x50580000|0x50580001|0x50590000|0x50590001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x505C0003|0x505C0000|0x505D0003|0x505D0023|0x505D8003|0x505D8023|0x505E0000|0x505E0001|0x505F0005|0x505F0000|0x50600000|0x50600001|0x50610000|0x50610001|0x50620000|0x50620001|0x50630005|0x50640005|0x50650000|0x50650001|0x50660004|0x50670004|0x50680000|0x50680001|0x50690000|0x50690001|0x506A0004|0x506B0000|0x506B0001|0x506C0000|0x506C0001|0x506D0000|0x506D0001|0x506E0000|0x506E0001|0x506F0000|0x506F0001|0x50700000|0x50700001|0x50710000|0x50710001|0x50720000|0x50720001|0x50730000|0x50730001|0x50740000|0x50740001|0x50750001|0x50750002|0x50760001|0x50760002|0x50770001|0x50770002|0x50780004|0x50790004|0x507A0000|0x507A0001|0x507B0004|0x507C0000|0x507C0400|0x507D0000|0x507D0001|0x507E0005|0x507E0003|0x507F0003|0x507F0023|0x586F0000|0x58180000|0x58180001|0x581C0000|0x581C0003|0x581D0011|0x581D0000|0x581F4011|0x581F8011|0x581F0000|0x581FC000|0x580A0000|0x58200805|0x5820F003|0x5820F803|0x58200003|0x58200C05|0x5820F405|0x58070004|0x58070004|0x58070004|0x58070000|0x58070001|0x58070002|0x58070008|0x58370000|0x58370001|0x58150000|0x58150001|0x583F0100|0x583F0101|0x583F0107|0x583F0108|0x583F0109|0x583F010A|0x583F010B|0x583F0050|0x583F0200|0x58160011|0x58160000|0x58061805|0x58060000|0x58640005|0x580E0000|0x580E0001|0x58080000|0x58080001|0x586E0000|0x586E0001|0x58730000|0x58730001|0x58190000|0x58190001|0x583C0000|0x583C0001|0x58110103|0x58110003|0x58120003|0x58120103|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x500A0000|0x500A0000|0x500A0000|0x50190000|0x50190001|0x50190000|0x50190001|0x50190000|0x50190001|0x50190000|0x50190001|0x50190000|0x50190001|0x50061805|0x50060000|0x50061805|0x50060000|0x50061805|0x50060000|0x50061805|0x50060000|0x50061805|0x50060000|0x50441805|0x50441805|0x50441805|0x50441805|0x50441805|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x503D0007|0x503D0107|0x503D0005|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50231805|0x50231805|0x50231805|0x50231805|0x50231805|0x50430005|0x50430000|0x50430005|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50110103|0x50110003|0x50110103|0x50110003|0x50120003|0x50120103|0x50120003|0x50120103|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50370000|0x50370001|0x50370000|0x50370001|0x50150000|0x50150001|0x50150000|0x50150001|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50160011|0x50160000|0x50160011|0x50160000|0x503C0000|0x503C0001|0x50740000|0x50740001|0x50560000|0x50560001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x50600000|0x50600001|0x50640005|0x502A0002|0x502A0008|0x502A0001|0x503E0007|0x503E0107|0x503E0005|0x50420007|0x50420107|0x504C0007|0x504C0107|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50410000|0x50410003|0x50630005|0x502C0003|0x50300003|0x50330000|0x50330001|0x50340000|0x50340001|0x502D0000|0x502D0001|0x502E0000|0x502E0001|0x50490000|0x50490400|0x50100000|0x50100001|0x50100002|0x507C0000|0x507C0400|0x50130000|0x50130400|0x50140000|0x50140400|0x500D0001|0x500D8001|0x500D0000|0x500F0000|0x500F0001|0x500F0002|0x50030004|0x505D0003|0x505D0023|0x505D8003|0x505D8023|0x50080000|0x50080001|0x50730000|0x50730001|0xF8000000|0x48000000|0x78000000|0x88000000|0xF8000000|0x48000000|0x78000000|0x88000000|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0}
// PON_FIXTURE events: poke=0x40100024:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100028:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x4010002C:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100030:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0x1|0x1|0x1} poke=0x40100034:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0x586F0000|0x586F0000|0x586F0000|0x586F0000} poke=0x40100038:{0x0} poke=0x4010003C:{0x0} poke=0x40100040:{0x0} poke=0x40100044:{0x0} poke=0x40100048:{0x0} poke=0x4010004C:{0x0} poke=0x40100050:{0x0} poke=0x40100054:{0x0} poke=0x40100058:{0x0} poke=0x4010005C:{0x0} poke=0x40100060:{0x0} poke=0x40100064:{0x0} poke=0x40100068:{0x0} poke=0x4010006C:{0x0} poke=0x40100070:{0x0} poke=0x40100074:{0x0} poke=0x40100078:{0x0} poke=0x4010007C:{0x0} poke=0x40100080:{0x0} poke=0x40100084:{0x0} poke=0x40100088:{0x0} poke=0x4010008C:{0x0} poke=0x40100090:{0x0} poke=0x40100094:{0x0} poke=0x40100098:{0x0} poke=0x4010009C:{0x0} poke=0x40100100:0x50080000 poke=0x40100104:0x40100100 poke=0x40100108:0x0 poke=0x4010010C:0x0 poke=0x40100110:0x0 poke=0x40100114:0x0 poke=0x40100118:0x0 poke=0x4010011C:0x0 poke=0x40100120:0x0 poke=0x40100124:0x0 poke=0x40100128:0x0 poke=0x4010012C:0x0 poke=0x40100130:0x0 poke=0x40100134:0x0 poke=0x40100138:0x0 poke=0x4010013C:0x0 poke=0x40100180:{0x1|0x1|0x0|0x0|0x50450000|0x50170000|0x10000080|0x50080000|0x506E0000} poke=0x40100184:{0x0|0x40100190|0x2} poke=0x40100188:{0x0|0x1} poke=0x4010018C:0x0 poke=0x40100190:{0x0|0x1} poke=0x40100194:0x0 poke=0x40100198:0x0 poke=0x4010019C:0x0 poke=0x401001A0:0x0 poke=0x401001A4:0x0 poke=0x401001A8:0x0 poke=0x401001AC:0x0 poke=0x401001B0:0x0 poke=0x401001B4:0x0 poke=0x401001B8:0x0 poke=0x401001BC:0x0 poke=0x4A700000:{0x80|0x80|0x4000080|0x8000080|0x1000080|0x10080|0x8080|0x81|0x0|0x10000|0x4000000|0x8000000|0x4008081} stub=0x00071193:{0x4D300000|0x4D400000|0x4D400000|0x4D300000|0x0} stub=0x00076DD4:{0x0|0x4D500000|0x4D500000} stub=0x00070144:{0x0|0x4B100000} stub=0x0006FE57:{0x0|0x4E000000} stub=0x000692AC:{0x0|0x1|0x2|0x3} out=0x000692AC:8@0:{0x4B100000|0x4B200000} out=0x000692AC:8@4:{0x4B200000|0x4B100000} out=0x000692AC:8@8:{0x4B100000|0x4B200000} stub=0x0006C064:{0xFFFFFFFF|0x0|0x2} stub=0x000694BB:{0x0|0x1} stub=0x0006D63C:{0x0|0x0|0x0|0x1} stub=0x00069537:{0x0|0x1|0x2} stub=0x0002E04A:f{1|2|0.5} stub=0x000680A4:f{0|90|-90|170|-170|200}
// PON_FIXTURE events: stub=0x000680C7:f{0|90|-90|170|300} stub=0x00027528:f{0|1|-1|3|0.5} stub=0x00023F1D:f{0|1|-1|200|-200|0} stub=0x00068D46:f{0|90|-45|200} stub=0x0006913B:f{0|0.5|0.25|0.99} stub=0x00011030:f{0|100|1000} stub=0x00054C97:{0x0|0x4AA00000} stub=0x000CB7B3:{0x0|0x1} stub=0x0006C038:{0x0|0x4|0xFF} out=0x0006B3C7:1@0:float out=0x0006B3C7:1@4:float out=0x0006B3C7:1@8:float deref=0x0006B3C7:2:12 deref=0x000683C9:ecx:12 deref=0x00056D17:ecx:12 deref=0x000680C7:ecx:12 deref=0x00023ECD:1:12 deref=0x00023ECD:2:12 deref=0x000692AC:0:12 deref=0x00023F1D:2:4 argmask=0x00076DD4:2:0xFF execute=0x00069537
// PON_FIXTURE events: poke=0x002FBE00:{0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x1} poke=0x002EEC5C:0x4A800000 poke=0x002EEC54:0x4A000000 poke=0x002EF594:0x4A400000 poke=0x002EA6D8:0x4AB00000 poke=0x002FBDC0:{0x0|0x0|0x0|0x0|0xFFFFFFFF} poke=0x002EECA4:{0x3D088889|0x3F800000} poke=0x4A8002B0:{0x3D088889|0x3F800000} poke=0x4A800278:{0x4C000000|0x4C000000|0x0} poke=0x4A8002AC:0x4A900000 poke=0x4A90009C:0x0 poke=0x4A000000:{0x0|0x10} poke=0x4A0001E0:{0x0|0x6|0x80004} poke=0x4A400314:{0x0|0x3} poke=0x4F000350:{0x0|0x0|0x0|0x0|0x0|0x0|0x0|0xFFFFFFEC} poke=0x4F00051C:{0x4C000000|0x4C000000|0x4C000000|0x4C000000|0x4C000000|0x0} poke=0x4F000520:0x4C700000 poke=0x4F0006F0:{0x23F1D|0x23F1D|0x23F1D|0x0} poke=0x4F0006B8:{0x0|0x4C800000} poke=0x4F0006F4:{0x3F800000|0x40000000} poke=0x4F0007EC:0x4C900000 poke=0x4F0007D4:{0x4D000000|0x4D000000|0x4D000000|0x4D000000|0x4D600000} poke=0x4F000760:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000764:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000768:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000774:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F00076C:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000760:{0x0|0x4B100000|0x4B200000|0x4B100000|0x4B300000} poke=0x4B300680:0x0 poke=0x4B300684:0x0 poke=0x4B3006D4:0x0 poke=0x4B30041C:0x4C100000 poke=0x4B300668:0x0 poke=0x4B3005D4:0x0 poke=0x4F000780:{0x0|0x0|0x4B200000} poke=0x4F000784:{0x0|0x0|0x4B100000} poke=0x4F000788:0x0 poke=0x4F0006D4:{0x0|0x4|0x80000|0x100|0x1104|0x400000|0x80804|0x8000|0x804|0x900} poke=0x4F0006D8:{0x0|0x20FE4000|0x8000000|0x2000000|0x80000} poke=0x4F0006E0:{0x0|0x1|0x30004|0x30008|0x30002|0x10000|0x80000F|0x40002|0x8000040A|0x8F|0x80003|0x4A} poke=0x4F0006E4:{0x0|0x42340000|0xC32A0000|0x43480000|0xC3480000} poke=0x4F0006F8:{0x0|0x2|0x8|0x10000} poke=0x4F00075C:{0x0|0x41200000|0xC1200000|0x3F800000|0xBF800000} poke=0x4F000778:{0x4D100000|0x4D100000|0x0} poke=0x4F00077C:{0x0|0x40A00000|0x42480000} poke=0x4F000794:{0x0|0xB|0x5} poke=0x4F00079C:{0x0|0x41F00000|0xC2C80000} poke=0x4F0007A4:{0x0|0x3F800000} poke=0x4F0007AC:{0x0|0xBF800000|0x40A00000} poke=0x4F0003AC:{0x0|0x461C4000} poke=0x4F0003B4:{0x0|0x40A00000} poke=0x4F0003B8:{0x0|0x40A00000} poke=0x4F000330:{0x0|0x3F333333} poke=0x4F000340:{0x0|0x40A00000} poke=0x4F000364:{0x0|0x41200000} poke=0x4F00039C:{0x0|0x4E000000} poke=0x4F000480:{0x0|0x2|0x8|0x1} poke=0x4F000514:{0x0|0x5} poke=0x4F0007C4:{0x0|0x40400000} poke=0x4F0008E8:{0x0|0x40A00000} poke=0x4F0008F4:{0x0|0x40400000} poke=0x4F000960:{0x0|0x44FA0000} poke=0x4C800014:0x3FC00000 poke=0x4C80001C:0x4C810000 poke=0x4D000064:{0x0|0x0|0x0|0x0|0x0|0x1} poke=0x4D000034:0x4D100000 poke=0x4D000038:{0x4D200000|0x4D200000|0x4D200000|0x0} poke=0x4D00003C:{0x4D100034|0x4D100044|0x0} poke=0x4D000040:{0x3F800000|0x40000000} poke=0x4D000050:{0x3F800000|0x3F800000|0xBF800000|0x0} poke=0x4D000054:{0x0|0x41200000|0xC0400000|0x42200000} poke=0x4D000208:{0x0|0x4D500000|0x4D600000} poke=0x4D000044:{0x0|0x0|0x8} poke=0x4D600208:0x0
// PON_FIXTURE events: poke=0x4D500208:{0x0|0x4D600000} poke=0x4D700208:0x0 poke=0x4D600034:{0x4D300000|0x0} poke=0x4D600050:{0x3F800000|0xBF800000|0xBD4CCCCD} poke=0x4D60004C:{0x3F000000|0x0} poke=0x4D60020C:{0x4D000000|0x0} poke=0x4D600208:{0x0|0x4D800000} poke=0x4D800208:0x0 poke=0x4D600038:{0x4D200000|0x0} poke=0x4D600060:{0x0|0x4D710000} poke=0x4D100024:{0x3000004|0xA|0x200000A} poke=0x4D100030:0x40100180 poke=0x4D100038:{0x4000|0x80000000|0x40000000} poke=0x4D100048:{0x7FFF|0x100} poke=0x4D100020:{0x0|0x41F00000} poke=0x4D100044:{0x4D200000|0x0} poke=0x4D100034:{0x4D200000|0x0} poke=0x4D20002E:{0x1E|0x10010} poke=0x4D200028:{0xFFFF0000|0x5} poke=0x4D200024:{0x2|0x5|0x1|0xFFFFFFFF} poke=0x4D200020:{0xC69C4000|0x3F000000|0xBF000000} poke=0x4D20001C:0x4D720000 poke=0x4D720008:{0x1|0x2} poke=0x4D300004:{0x0|0x0|0x4} poke=0x4D300008:{0x0|0x0|0x4} poke=0x4D300024:{0x1050004|0xC0001|0x50002} poke=0x4D300028:{0x0|0x40000|0x1000000|0x1040000|0x100000} poke=0x4D300030:0x40100100 poke=0x4D300034:0x4D200000 poke=0x4D300000:{0x0|0x70000} poke=0x4D400004:{0x0|0x0|0x4} poke=0x4D400008:{0x0|0x0|0x4} poke=0x4D400024:{0x1050004|0xC0001|0x50002} poke=0x4D400028:{0x0|0x40000|0x1000000|0x1040000|0x100000} poke=0x4D400030:0x40100180 poke=0x4D400034:0x4D200000 poke=0x4D400000:{0x0|0x70000} poke=0x4D500038:{0x4D200000|0x4D730000|0x0} poke=0x4D500034:{0x4D300000|0x0|0x0} poke=0x4D730020:{0x3F000000|0xBF000000} poke=0x4D73002C:0x1E0000 poke=0x4D730024:{0x1|0xFFFFFFFF|0x2} poke=0x4D730028:0x5 poke=0x4D73001C:0x4D720000 poke=0x4D500040:{0x3F800000|0x3F000000} poke=0x4D500050:0x0 poke=0x4B10041C:0x4C100000 poke=0x4B1006D4:{0x4D700000|0x4D700000|0x0} poke=0x4B100668:{0x4F000100|0x4F000100|0x0|0x4B200000} poke=0x4B1005D4:{0x0|0x1000|0x40000|0x41000|0x400|0x200|0x41000} poke=0x4B100684:{0x0|0x0} poke=0x4B100680:{0x0|0x4F000100} poke=0x4B1005F4:0x3F800000 poke=0x4B1005B8:{0x0|0x4C800000} poke=0x4B1006EC:0x4C900000 poke=0x4B100660:{0x0|0x4F000100} poke=0x4B10026C:{0x0|0x3F800000} poke=0x4B20041C:0x4C100000 poke=0x4B2006D4:{0x4D700000|0x4D700000|0x0} poke=0x4B200668:{0x4F000100|0x4F000100|0x0|0x4B100000} poke=0x4B2005D4:{0x0|0x1000|0x40000|0x41000|0x400|0x200|0x41000} poke=0x4B200684:{0x0|0x4B100000|0x4F000100} poke=0x4B200680:{0x0|0x4B100000} poke=0x4B2005F4:0x3F800000 poke=0x4B2005B8:{0x0|0x4C800000} poke=0x4B2006EC:0x4C900000 poke=0x4B200660:{0x0|0x4F000100} poke=0x4B20026C:{0x0|0x3F800000} poke=0x4D700060:{0x4D710000|0x4D710000|0x0} poke=0x4D700054:{0x41000000|0x41000000|0x0|0x40400000|0x41A00000} poke=0x4D700034:{0x4D100000|0x4D100000|0x4D300000} poke=0x4D700050:{0x3F800000|0xBF800000} poke=0x4D71000C:{0xA|0xA|0x2|0x5A000A|0x5A0002} poke=0x4D710008:{0xF|0xF|0x1} poke=0x4D710020:{0x3F800000|0x42C80000|0x3F000000} poke=0x4D71001C:{0x0|0x41200000} poke=0x4D710024:{0x0|0x41200000} poke=0x4C100144:0x4C610000 poke=0x4C61002C:{0x1|0x2} poke=0x4C610044:{0x7|0x8|0x10007|0x5} poke=0x4C000144:0x4C600000 poke=0x4C60002C:{0x1|0x2} poke=0x4C600044:{0x7|0x8|0x10007|0x5}
// PON_FIXTURE events: poke=0x4C000420:{0x0|0x4C100000} poke=0x4C00041C:{0x0|0x4C100000} poke=0x4C0000C8:{0x0|0x4C200000} poke=0x4C0000B8:{0x0|0xFFFFFFFF|0x4} poke=0x4C0000BC:{0x0|0x1} poke=0x4C0000C0:{0x0|0xFFFFFFFF|0x2} poke=0x4C0000C4:{0x0|0x1} poke=0x4C700050:0x4C710000 poke=0x4C700054:0x4C720000 poke=0x4C710000:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C710004:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C710008:{0x0|0x0|0x0|0x3F800000} poke=0x4C720000:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C720004:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C71000C:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C710010:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C710014:{0x0|0x0|0x0|0x3F800000} poke=0x4C720008:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C72000C:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C710018:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C71001C:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C710020:{0x0|0x0|0x0|0x3F800000} poke=0x4C720010:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C720014:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C710024:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C710028:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C71002C:{0x0|0x0|0x0|0x3F800000} poke=0x4C720018:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C72001C:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C90004C:0x40000000 poke=0x4C810004:0x3F800000 poke=0x400FFFFC:0x0
// PON_FIXTURE events: poke=0x40100000:{0x80000005|0x80012345|0x88000000|0x90000007|0x98000007|0xA0000004|0xA0000800|0xA8000003|0xB0000000|0xB8000003|0xC0004001|0xC0050023|0xC8000000|0xC8000001|0xD0000004|0xD0000800|0xD8000100|0xE0000080|0xE8000002|0xF0000002|0xF8000000|0x1|0x0|0x8028005|0x800A000|0x805000F|0x10000080|0x10000003|0x18000004|0x18000080|0x20000080|0x20000100|0x28000002|0x28000001|0x30000002|0x30000001|0x38000002|0x38000001|0x40000002|0x40000020|0x40000025|0x48000000|0x70000010|0x78000000|0x50010000|0x50010001|0x50020000|0x50020001|0x50030004|0x5004E007|0x50050000|0x50050001|0x50061805|0x50060000|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50080000|0x50080001|0x50090000|0x50090001|0x500A0000|0x500B0000|0x500B0001|0x500C0000|0x500C0001|0x500D0001|0x500D8001|0x500D0000|0x500E0000|0x500E0001|0x500F0000|0x500F0001|0x500F0002|0x50100000|0x50100001|0x50100002|0x50110103|0x50110003|0x50120003|0x50120103|0x50130000|0x50130400|0x50140000|0x50140400|0x50150000|0x50150001|0x50160011|0x50160000|0x50170000|0x50170001|0x50180000|0x50180001|0x50190000|0x50190001|0x501A0000|0x501A0001|0x501B0000|0x501B0001|0x501C0000|0x501C0003|0x501D0011|0x501D0000|0x501E0003|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50210032|0x50210000|0x50220000|0x50220001|0x50231805|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50260000|0x50260001|0x50270000|0x50270001|0x50280000|0x50280001|0x50290000|0x50290001|0x502A0002|0x502A0008|0x502A0001|0x502B0003|0x502C0003|0x502D0000|0x502D0001|0x502E0000|0x502E0001|0x502F0003|0x50300003|0x5031000A|0x50310000|0x50320000|0x50320001|0x50330000|0x50330001|0x50340000|0x50340001|0x50350000|0x50350001|0x50360000|0x50360001|0x50370000|0x50370001|0x50380000|0x50380001|0x50390003|0x50390000|0x503A0003|0x503A0000|0x503B0000|0x503B0001|0x503C0000|0x503C0001|0x503D0007|0x503D0107|0x503D0005|0x503E0007|0x503E0107|0x503E0005|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50400000|0x50400001|0x50410000|0x50410003|0x50420007|0x50420107|0x50430005|0x50430000|0x50430005|0x50441805|0x50450000|0x50450001|0x50460000|0x50460001|0x50470000|0x50470001|0x50480000|0x50480001|0x50490000|0x50490400|0x504A0000|0x504A0400|0x504B0000|0x504B0001|0x504C0007|0x504C0107|0x504D0003|0x504E0000|0x504E0001|0x504F0000|0x504F0001|0x504F0003|0x504F0002|0x50500000|0x50500001|0x50510000|0x50510001|0x50520000|0x50520001|0x50530000|0x50530001|0x50540000|0x50540001|0x50550000|0x50550001|0x50560000|0x50560001|0x50570000|0x50570001|0x50580000|0x50580001|0x50590000|0x50590001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x505C0003|0x505C0000|0x505D0003|0x505D0023|0x505D8003|0x505D8023|0x505E0000|0x505E0001|0x505F0005|0x505F0000|0x50600000|0x50600001|0x50610000|0x50610001|0x50620000|0x50620001|0x50630005|0x50640005|0x50650000|0x50650001|0x50660004|0x50670004|0x50680000|0x50680001|0x50690000|0x50690001|0x506A0004|0x506B0000|0x506B0001|0x506C0000|0x506C0001|0x506D0000|0x506D0001|0x506E0000|0x506E0001|0x506F0000|0x506F0001|0x50700000|0x50700001|0x50710000|0x50710001|0x50720000|0x50720001|0x50730000|0x50730001|0x50740000|0x50740001|0x50750001|0x50750002|0x50760001|0x50760002|0x50770001|0x50770002|0x50780004|0x50790004|0x507A0000|0x507A0001|0x507B0004|0x507C0000|0x507C0400|0x507D0000|0x507D0001|0x507E0005|0x507E0003|0x507F0003|0x507F0023|0x586F0000|0x58180000|0x58180001|0x581C0000|0x581C0003|0x581D0011|0x581D0000|0x581F4011|0x581F8011|0x581F0000|0x581FC000|0x580A0000|0x58200805|0x5820F003|0x5820F803|0x58200003|0x58200C05|0x5820F405|0x58070004|0x58070004|0x58070004|0x58070000|0x58070001|0x58070002|0x58070008|0x58370000|0x58370001|0x58150000|0x58150001|0x583F0100|0x583F0101|0x583F0107|0x583F0108|0x583F0109|0x583F010A|0x583F010B|0x583F0050|0x583F0200|0x58160011|0x58160000|0x58061805|0x58060000|0x58640005|0x580E0000|0x580E0001|0x58080000|0x58080001|0x586E0000|0x586E0001|0x58730000|0x58730001|0x58190000|0x58190001|0x583C0000|0x583C0001|0x58110103|0x58110003|0x58120003|0x58120103|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x500A0000|0x500A0000|0x500A0000|0x50190000|0x50190001|0x50190000|0x50190001|0x50190000|0x50190001|0x50190000|0x50190001|0x50190000|0x50190001|0x50061805|0x50060000|0x50061805|0x50060000|0x50061805|0x50060000|0x50061805|0x50060000|0x50061805|0x50060000|0x50441805|0x50441805|0x50441805|0x50441805|0x50441805|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x503D0007|0x503D0107|0x503D0005|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50231805|0x50231805|0x50231805|0x50231805|0x50231805|0x50430005|0x50430000|0x50430005|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50110103|0x50110003|0x50110103|0x50110003|0x50120003|0x50120103|0x50120003|0x50120103|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50370000|0x50370001|0x50370000|0x50370001|0x50150000|0x50150001|0x50150000|0x50150001|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50160011|0x50160000|0x50160011|0x50160000|0x503C0000|0x503C0001|0x50740000|0x50740001|0x50560000|0x50560001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x50600000|0x50600001|0x50640005|0x502A0002|0x502A0008|0x502A0001|0x503E0007|0x503E0107|0x503E0005|0x50420007|0x50420107|0x504C0007|0x504C0107|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50410000|0x50410003|0x50630005|0x502C0003|0x50300003|0x50330000|0x50330001|0x50340000|0x50340001|0x502D0000|0x502D0001|0x502E0000|0x502E0001|0x50490000|0x50490400|0x50100000|0x50100001|0x50100002|0x507C0000|0x507C0400|0x50130000|0x50130400|0x50140000|0x50140400|0x500D0001|0x500D8001|0x500D0000|0x500F0000|0x500F0001|0x500F0002|0x50030004|0x505D0003|0x505D0023|0x505D8003|0x505D8023|0x50080000|0x50080001|0x50730000|0x50730001|0xF8000000|0x48000000|0x78000000|0x88000000|0xF8000000|0x48000000|0x78000000|0x88000000}
// PON_FIXTURE events: poke=0x40100004:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0xFFFFFFFE} poke=0x40100008:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0x1|0x1|0x1} poke=0x4010000C:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0x586F0000|0x586F0000|0x586F0000} poke=0x40100010:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100014:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100018:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x4010001C:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001}
// PON_FIXTURE events: poke=0x40100020:{0x80000005|0x80012345|0x88000000|0x90000007|0x98000007|0xA0000004|0xA0000800|0xA8000003|0xB0000000|0xB8000003|0xC0004001|0xC0050023|0xC8000000|0xC8000001|0xD0000004|0xD0000800|0xD8000100|0xE0000080|0xE8000002|0xF0000002|0xF8000000|0x1|0x0|0x8028005|0x800A000|0x805000F|0x10000080|0x10000003|0x18000004|0x18000080|0x20000080|0x20000100|0x28000002|0x28000001|0x30000002|0x30000001|0x38000002|0x38000001|0x40000002|0x40000020|0x40000025|0x48000000|0x70000010|0x78000000|0x50010000|0x50010001|0x50020000|0x50020001|0x50030004|0x5004E007|0x50050000|0x50050001|0x50061805|0x50060000|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50080000|0x50080001|0x50090000|0x50090001|0x500A0000|0x500B0000|0x500B0001|0x500C0000|0x500C0001|0x500D0001|0x500D8001|0x500D0000|0x500E0000|0x500E0001|0x500F0000|0x500F0001|0x500F0002|0x50100000|0x50100001|0x50100002|0x50110103|0x50110003|0x50120003|0x50120103|0x50130000|0x50130400|0x50140000|0x50140400|0x50150000|0x50150001|0x50160011|0x50160000|0x50170000|0x50170001|0x50180000|0x50180001|0x50190000|0x50190001|0x501A0000|0x501A0001|0x501B0000|0x501B0001|0x501C0000|0x501C0003|0x501D0011|0x501D0000|0x501E0003|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50210032|0x50210000|0x50220000|0x50220001|0x50231805|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50260000|0x50260001|0x50270000|0x50270001|0x50280000|0x50280001|0x50290000|0x50290001|0x502A0002|0x502A0008|0x502A0001|0x502B0003|0x502C0003|0x502D0000|0x502D0001|0x502E0000|0x502E0001|0x502F0003|0x50300003|0x5031000A|0x50310000|0x50320000|0x50320001|0x50330000|0x50330001|0x50340000|0x50340001|0x50350000|0x50350001|0x50360000|0x50360001|0x50370000|0x50370001|0x50380000|0x50380001|0x50390003|0x50390000|0x503A0003|0x503A0000|0x503B0000|0x503B0001|0x503C0000|0x503C0001|0x503D0007|0x503D0107|0x503D0005|0x503E0007|0x503E0107|0x503E0005|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50400000|0x50400001|0x50410000|0x50410003|0x50420007|0x50420107|0x50430005|0x50430000|0x50430005|0x50441805|0x50450000|0x50450001|0x50460000|0x50460001|0x50470000|0x50470001|0x50480000|0x50480001|0x50490000|0x50490400|0x504A0000|0x504A0400|0x504B0000|0x504B0001|0x504C0007|0x504C0107|0x504D0003|0x504E0000|0x504E0001|0x504F0000|0x504F0001|0x504F0003|0x504F0002|0x50500000|0x50500001|0x50510000|0x50510001|0x50520000|0x50520001|0x50530000|0x50530001|0x50540000|0x50540001|0x50550000|0x50550001|0x50560000|0x50560001|0x50570000|0x50570001|0x50580000|0x50580001|0x50590000|0x50590001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x505C0003|0x505C0000|0x505D0003|0x505D0023|0x505D8003|0x505D8023|0x505E0000|0x505E0001|0x505F0005|0x505F0000|0x50600000|0x50600001|0x50610000|0x50610001|0x50620000|0x50620001|0x50630005|0x50640005|0x50650000|0x50650001|0x50660004|0x50670004|0x50680000|0x50680001|0x50690000|0x50690001|0x506A0004|0x506B0000|0x506B0001|0x506C0000|0x506C0001|0x506D0000|0x506D0001|0x506E0000|0x506E0001|0x506F0000|0x506F0001|0x50700000|0x50700001|0x50710000|0x50710001|0x50720000|0x50720001|0x50730000|0x50730001|0x50740000|0x50740001|0x50750001|0x50750002|0x50760001|0x50760002|0x50770001|0x50770002|0x50780004|0x50790004|0x507A0000|0x507A0001|0x507B0004|0x507C0000|0x507C0400|0x507D0000|0x507D0001|0x507E0005|0x507E0003|0x507F0003|0x507F0023|0x586F0000|0x58180000|0x58180001|0x581C0000|0x581C0003|0x581D0011|0x581D0000|0x581F4011|0x581F8011|0x581F0000|0x581FC000|0x580A0000|0x58200805|0x5820F003|0x5820F803|0x58200003|0x58200C05|0x5820F405|0x58070004|0x58070004|0x58070004|0x58070000|0x58070001|0x58070002|0x58070008|0x58370000|0x58370001|0x58150000|0x58150001|0x583F0100|0x583F0101|0x583F0107|0x583F0108|0x583F0109|0x583F010A|0x583F010B|0x583F0050|0x583F0200|0x58160011|0x58160000|0x58061805|0x58060000|0x58640005|0x580E0000|0x580E0001|0x58080000|0x58080001|0x586E0000|0x586E0001|0x58730000|0x58730001|0x58190000|0x58190001|0x583C0000|0x583C0001|0x58110103|0x58110003|0x58120003|0x58120103|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x500A0000|0x500A0000|0x500A0000|0x50190000|0x50190001|0x50190000|0x50190001|0x50190000|0x50190001|0x50190000|0x50190001|0x50190000|0x50190001|0x50061805|0x50060000|0x50061805|0x50060000|0x50061805|0x50060000|0x50061805|0x50060000|0x50061805|0x50060000|0x50441805|0x50441805|0x50441805|0x50441805|0x50441805|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x503D0007|0x503D0107|0x503D0005|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50231805|0x50231805|0x50231805|0x50231805|0x50231805|0x50430005|0x50430000|0x50430005|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50110103|0x50110003|0x50110103|0x50110003|0x50120003|0x50120103|0x50120003|0x50120103|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50370000|0x50370001|0x50370000|0x50370001|0x50150000|0x50150001|0x50150000|0x50150001|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50160011|0x50160000|0x50160011|0x50160000|0x503C0000|0x503C0001|0x50740000|0x50740001|0x50560000|0x50560001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x50600000|0x50600001|0x50640005|0x502A0002|0x502A0008|0x502A0001|0x503E0007|0x503E0107|0x503E0005|0x50420007|0x50420107|0x504C0007|0x504C0107|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50410000|0x50410003|0x50630005|0x502C0003|0x50300003|0x50330000|0x50330001|0x50340000|0x50340001|0x502D0000|0x502D0001|0x502E0000|0x502E0001|0x50490000|0x50490400|0x50100000|0x50100001|0x50100002|0x507C0000|0x507C0400|0x50130000|0x50130400|0x50140000|0x50140400|0x500D0001|0x500D8001|0x500D0000|0x500F0000|0x500F0001|0x500F0002|0x50030004|0x505D0003|0x505D0023|0x505D8003|0x505D8023|0x50080000|0x50080001|0x50730000|0x50730001|0xF8000000|0x48000000|0x78000000|0x88000000|0xF8000000|0x48000000|0x78000000|0x88000000|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0}
// PON_FIXTURE events: poke=0x40100024:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100028:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x4010002C:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100030:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0x1|0x1|0x1} poke=0x40100034:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0x586F0000|0x586F0000|0x586F0000|0x586F0000} poke=0x40100038:{0x0} poke=0x4010003C:{0x0} poke=0x40100040:{0x0} poke=0x40100044:{0x0} poke=0x40100048:{0x0} poke=0x4010004C:{0x0} poke=0x40100050:{0x0} poke=0x40100054:{0x0} poke=0x40100058:{0x0} poke=0x4010005C:{0x0} poke=0x40100060:{0x0} poke=0x40100064:{0x0} poke=0x40100068:{0x0} poke=0x4010006C:{0x0} poke=0x40100070:{0x0} poke=0x40100074:{0x0} poke=0x40100078:{0x0} poke=0x4010007C:{0x0} poke=0x40100080:{0x0} poke=0x40100084:{0x0} poke=0x40100088:{0x0} poke=0x4010008C:{0x0} poke=0x40100090:{0x0} poke=0x40100094:{0x0} poke=0x40100098:{0x0} poke=0x4010009C:{0x0} poke=0x40100100:0x50080000 poke=0x40100104:0x40100100 poke=0x40100108:0x0 poke=0x4010010C:0x0 poke=0x40100110:0x0 poke=0x40100114:0x0 poke=0x40100118:0x0 poke=0x4010011C:0x0 poke=0x40100120:0x0 poke=0x40100124:0x0 poke=0x40100128:0x0 poke=0x4010012C:0x0 poke=0x40100130:0x0 poke=0x40100134:0x0 poke=0x40100138:0x0 poke=0x4010013C:0x0 poke=0x40100180:{0x1|0x1|0x0|0x0|0x50450000|0x50170000|0x10000080|0x50080000|0x506E0000} poke=0x40100184:{0x0|0x40100190|0x2} poke=0x40100188:{0x0|0x1} poke=0x4010018C:0x0 poke=0x40100190:{0x0|0x1} poke=0x40100194:0x0 poke=0x40100198:0x0 poke=0x4010019C:0x0 poke=0x401001A0:0x0 poke=0x401001A4:0x0 poke=0x401001A8:0x0 poke=0x401001AC:0x0 poke=0x401001B0:0x0 poke=0x401001B4:0x0 poke=0x401001B8:0x0 poke=0x401001BC:0x0 poke=0x4A700000:{0x80|0x80|0x4000080|0x8000080|0x1000080|0x10080|0x8080|0x81|0x0|0x10000|0x4000000|0x8000000|0x4008081} stub=0x00071193:{0x4D300000|0x4D400000|0x4D400000|0x4D300000|0x0} stub=0x00076DD4:{0x0|0x4D500000|0x4D500000} stub=0x00070144:{0x0|0x4B100000} stub=0x0006FE57:{0x0|0x4E000000} stub=0x000692AC:{0x0|0x1|0x2|0x3} out=0x000692AC:8@0:{0x4B100000|0x4B200000} out=0x000692AC:8@4:{0x4B200000|0x4B100000} out=0x000692AC:8@8:{0x4B100000|0x4B200000} stub=0x0006C064:{0xFFFFFFFF|0x0|0x2} stub=0x000694BB:{0x0|0x1} stub=0x0006D63C:{0x0|0x0|0x0|0x1} stub=0x00069537:{0x0|0x1|0x2} stub=0x0002E04A:f{1|2|0.5} stub=0x000680A4:f{0|90|-90|170|-170|200}
// PON_FIXTURE events: stub=0x000680C7:f{0|90|-90|170|300} stub=0x00027528:f{0|1|-1|3|0.5} stub=0x00023F1D:f{0|1|-1|200|-200|0} stub=0x00068D46:f{0|90|-45|200} stub=0x0006913B:f{0|0.5|0.25|0.99} stub=0x00011030:f{0|100|1000} stub=0x00054C97:{0x0|0x4AA00000} stub=0x000CB7B3:{0x0|0x1} stub=0x0006C038:{0x0|0x4|0xFF} out=0x0006B3C7:1@0:float out=0x0006B3C7:1@4:float out=0x0006B3C7:1@8:float deref=0x0006B3C7:2:12 deref=0x000683C9:ecx:12 deref=0x00056D17:ecx:12 deref=0x000680C7:ecx:12 deref=0x00023ECD:1:12 deref=0x00023ECD:2:12 deref=0x000692AC:0:12 deref=0x00023F1D:2:4 argmask=0x00076DD4:2:0xFF execute=0x00069537
// PON_FIXTURE events: poke=0x002FBE00:{0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x1} poke=0x002EEC5C:0x4A800000 poke=0x002EEC54:0x4A000000 poke=0x002EF594:0x4A400000 poke=0x002EA6D8:0x4AB00000 poke=0x002FBDC0:{0x0|0x0|0x0|0x0|0xFFFFFFFF} poke=0x002EECA4:{0x3D088889|0x3F800000} poke=0x4A8002B0:{0x3D088889|0x3F800000} poke=0x4A800278:{0x4C000000|0x4C000000|0x0} poke=0x4A8002AC:0x4A900000 poke=0x4A90009C:0x0 poke=0x4A000000:{0x0|0x10} poke=0x4A0001E0:{0x0|0x6|0x80004} poke=0x4A400314:{0x0|0x3} poke=0x4F000350:{0x0|0x0|0x0|0x0|0x0|0x0|0x0|0xFFFFFFEC} poke=0x4F00051C:{0x4C000000|0x4C000000|0x4C000000|0x4C000000|0x4C000000|0x0} poke=0x4F000520:0x4C700000 poke=0x4F0006F0:{0x23F1D|0x23F1D|0x23F1D|0x0} poke=0x4F0006B8:{0x0|0x4C800000} poke=0x4F0006F4:{0x3F800000|0x40000000} poke=0x4F0007EC:0x4C900000 poke=0x4F0007D4:{0x4D000000|0x4D000000|0x4D000000|0x4D000000|0x4D600000} poke=0x4F000760:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000764:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000768:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000774:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F00076C:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000760:{0x0|0x4B100000|0x4B200000|0x4B100000|0x4B300000} poke=0x4B300680:0x0 poke=0x4B300684:0x0 poke=0x4B3006D4:0x0 poke=0x4B30041C:0x4C100000 poke=0x4B300668:0x0 poke=0x4B3005D4:0x0 poke=0x4F000780:{0x0|0x0|0x4B200000} poke=0x4F000784:{0x0|0x0|0x4B100000} poke=0x4F000788:0x0 poke=0x4F0006D4:{0x0|0x4|0x80000|0x100|0x1104|0x400000|0x80804|0x8000|0x804|0x900} poke=0x4F0006D8:{0x0|0x20FE4000|0x8000000|0x2000000|0x80000} poke=0x4F0006E0:{0x0|0x1|0x30004|0x30008|0x30002|0x10000|0x80000F|0x40002|0x8000040A|0x8F|0x80003|0x4A} poke=0x4F0006E4:{0x0|0x42340000|0xC32A0000|0x43480000|0xC3480000} poke=0x4F0006F8:{0x0|0x2|0x8|0x10000} poke=0x4F00075C:{0x0|0x41200000|0xC1200000|0x3F800000|0xBF800000} poke=0x4F000778:{0x4D100000|0x4D100000|0x0} poke=0x4F00077C:{0x0|0x40A00000|0x42480000} poke=0x4F000794:{0x0|0xB|0x5} poke=0x4F00079C:{0x0|0x41F00000|0xC2C80000} poke=0x4F0007A4:{0x0|0x3F800000} poke=0x4F0007AC:{0x0|0xBF800000|0x40A00000} poke=0x4F0003AC:{0x0|0x461C4000} poke=0x4F0003B4:{0x0|0x40A00000} poke=0x4F0003B8:{0x0|0x40A00000} poke=0x4F000330:{0x0|0x3F333333} poke=0x4F000340:{0x0|0x40A00000} poke=0x4F000364:{0x0|0x41200000} poke=0x4F00039C:{0x0|0x4E000000} poke=0x4F000480:{0x0|0x2|0x8|0x1} poke=0x4F000514:{0x0|0x5} poke=0x4F0007C4:{0x0|0x40400000} poke=0x4F0008E8:{0x0|0x40A00000} poke=0x4F0008F4:{0x0|0x40400000} poke=0x4F000960:{0x0|0x44FA0000} poke=0x4C800014:0x3FC00000 poke=0x4C80001C:0x4C810000 poke=0x4D000064:{0x0|0x0|0x0|0x0|0x0|0x1} poke=0x4D000034:0x4D100000 poke=0x4D000038:{0x4D200000|0x4D200000|0x4D200000|0x0} poke=0x4D00003C:{0x4D100034|0x4D100044|0x0} poke=0x4D000040:{0x3F800000|0x40000000} poke=0x4D000050:{0x3F800000|0x3F800000|0xBF800000|0x0} poke=0x4D000054:{0x0|0x41200000|0xC0400000|0x42200000} poke=0x4D000208:{0x0|0x4D500000|0x4D600000} poke=0x4D000044:{0x0|0x0|0x8} poke=0x4D600208:0x0
// PON_FIXTURE events: poke=0x4D500208:{0x0|0x4D600000} poke=0x4D700208:0x0 poke=0x4D600034:{0x4D300000|0x0} poke=0x4D600050:{0x3F800000|0xBF800000|0xBD4CCCCD} poke=0x4D60004C:{0x3F000000|0x0} poke=0x4D60020C:{0x4D000000|0x0} poke=0x4D600208:{0x0|0x4D800000} poke=0x4D800208:0x0 poke=0x4D600038:{0x4D200000|0x0} poke=0x4D600060:{0x0|0x4D710000} poke=0x4D100024:{0x3000004|0xA|0x200000A} poke=0x4D100030:0x40100180 poke=0x4D100038:{0x4000|0x80000000|0x40000000} poke=0x4D100048:{0x7FFF|0x100} poke=0x4D100020:{0x0|0x41F00000} poke=0x4D100044:{0x4D200000|0x0} poke=0x4D100034:{0x4D200000|0x0} poke=0x4D20002E:{0x1E|0x10010} poke=0x4D200028:{0xFFFF0000|0x5} poke=0x4D200024:{0x2|0x5|0x1|0xFFFFFFFF} poke=0x4D200020:{0xC69C4000|0x3F000000|0xBF000000} poke=0x4D20001C:0x4D720000 poke=0x4D720008:{0x1|0x2} poke=0x4D300004:{0x0|0x0|0x4} poke=0x4D300008:{0x0|0x0|0x4} poke=0x4D300024:{0x1050004|0xC0001|0x50002} poke=0x4D300028:{0x0|0x40000|0x1000000|0x1040000|0x100000} poke=0x4D300030:0x40100100 poke=0x4D300034:0x4D200000 poke=0x4D300000:{0x0|0x70000} poke=0x4D400004:{0x0|0x0|0x4} poke=0x4D400008:{0x0|0x0|0x4} poke=0x4D400024:{0x1050004|0xC0001|0x50002} poke=0x4D400028:{0x0|0x40000|0x1000000|0x1040000|0x100000} poke=0x4D400030:0x40100180 poke=0x4D400034:0x4D200000 poke=0x4D400000:{0x0|0x70000} poke=0x4D500038:{0x4D200000|0x4D730000|0x0} poke=0x4D500034:{0x4D300000|0x0|0x0} poke=0x4D730020:{0x3F000000|0xBF000000} poke=0x4D73002C:0x1E0000 poke=0x4D730024:{0x1|0xFFFFFFFF|0x2} poke=0x4D730028:0x5 poke=0x4D73001C:0x4D720000 poke=0x4D500040:{0x3F800000|0x3F000000} poke=0x4D500050:0x0 poke=0x4B10041C:0x4C100000 poke=0x4B1006D4:{0x4D700000|0x4D700000|0x0} poke=0x4B100668:{0x4F000100|0x4F000100|0x0|0x4B200000} poke=0x4B1005D4:{0x0|0x1000|0x40000|0x41000|0x400|0x200|0x41000} poke=0x4B100684:{0x0|0x0} poke=0x4B100680:{0x0|0x4F000100} poke=0x4B1005F4:0x3F800000 poke=0x4B1005B8:{0x0|0x4C800000} poke=0x4B1006EC:0x4C900000 poke=0x4B100660:{0x0|0x4F000100} poke=0x4B10026C:{0x0|0x3F800000} poke=0x4B20041C:0x4C100000 poke=0x4B2006D4:{0x4D700000|0x4D700000|0x0} poke=0x4B200668:{0x4F000100|0x4F000100|0x0|0x4B100000} poke=0x4B2005D4:{0x0|0x1000|0x40000|0x41000|0x400|0x200|0x41000} poke=0x4B200684:{0x0|0x4B100000|0x4F000100} poke=0x4B200680:{0x0|0x4B100000} poke=0x4B2005F4:0x3F800000 poke=0x4B2005B8:{0x0|0x4C800000} poke=0x4B2006EC:0x4C900000 poke=0x4B200660:{0x0|0x4F000100} poke=0x4B20026C:{0x0|0x3F800000} poke=0x4D700060:{0x4D710000|0x4D710000|0x0} poke=0x4D700054:{0x41000000|0x41000000|0x0|0x40400000|0x41A00000} poke=0x4D700034:{0x4D100000|0x4D100000|0x4D300000} poke=0x4D700050:{0x3F800000|0xBF800000} poke=0x4D71000C:{0xA|0xA|0x2|0x5A000A|0x5A0002} poke=0x4D710008:{0xF|0xF|0x1} poke=0x4D710020:{0x3F800000|0x42C80000|0x3F000000} poke=0x4D71001C:{0x0|0x41200000} poke=0x4D710024:{0x0|0x41200000} poke=0x4C100144:0x4C610000 poke=0x4C61002C:{0x1|0x2} poke=0x4C610044:{0x7|0x8|0x10007|0x5} poke=0x4C000144:0x4C600000 poke=0x4C60002C:{0x1|0x2} poke=0x4C600044:{0x7|0x8|0x10007|0x5}
// PON_FIXTURE events: poke=0x4C000420:{0x0|0x4C100000} poke=0x4C00041C:{0x0|0x4C100000} poke=0x4C0000C8:{0x0|0x4C200000} poke=0x4C0000B8:{0x0|0xFFFFFFFF|0x4} poke=0x4C0000BC:{0x0|0x1} poke=0x4C0000C0:{0x0|0xFFFFFFFF|0x2} poke=0x4C0000C4:{0x0|0x1} poke=0x4C700050:0x4C710000 poke=0x4C700054:0x4C720000 poke=0x4C710000:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C710004:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C710008:{0x0|0x0|0x0|0x3F800000} poke=0x4C720000:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C720004:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C71000C:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C710010:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C710014:{0x0|0x0|0x0|0x3F800000} poke=0x4C720008:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C72000C:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C710018:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C71001C:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C710020:{0x0|0x0|0x0|0x3F800000} poke=0x4C720010:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C720014:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C710024:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C710028:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C71002C:{0x0|0x0|0x0|0x3F800000} poke=0x4C720018:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C72001C:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C90004C:0x40000000 poke=0x4C810004:0x3F800000 poke=0x400FFFFC:0x0
// PON_FIXTURE events: poke=0x40100000:{0x500A0000|0x500A0000|0x500A0000|0x500A0000|0x500A0000|0x500A0000|0x500A0000|0x500A0000|0x500A0000|0x500A0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x50190000|0x50190001|0x50190000|0x50190001|0x50190000|0x50190001|0x50190000|0x50190001|0x50061805|0x50060000|0x50061805|0x50060000|0x50061805|0x50060000|0x50231805|0x50231805|0x50231805|0x50441805|0x50441805|0x50441805|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x50730000|0x50730001|0x50730000|0x50730001|0x50730000|0x50730001|0x50080000|0x50080001|0x50080000|0x50080001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50110103|0x50110003|0x50110103|0x50110003|0x50110103|0x50110003|0x50120003|0x50120103|0x50120003|0x50120103|0x50120003|0x50120103|0x50370000|0x50370001|0x50370000|0x50370001|0x50370000|0x50370001|0x50150000|0x50150001|0x50150000|0x50150001|0x50150000|0x50150001|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50160011|0x50160000|0x50160011|0x50160000|0x50160011|0x50160000|0x50640005|0x50640005|0x503C0000|0x503C0001|0x503C0000|0x503C0001|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50410000|0x50410003|0x503D0007|0x503D0107|0x503D0005|0x503D0007|0x503D0107|0x503D0005|0x503E0007|0x503E0107|0x503E0005|0x50420007|0x50420107|0x504C0007|0x504C0107|0x50740000|0x50740001|0x50740000|0x50740001|0x50560000|0x50560001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x50600000|0x50600001|0x50600000|0x50600001|0x502A0002|0x502A0008|0x502A0001|0x50430005|0x50430000|0x50430005|0x50430005|0x50430000|0x50430005|0x50010000|0x50010001|0x50210032|0x50210000|0xF8000000|0x48000000|0x78000000|0xF8000000|0x48000000|0x78000000|0xF8000000|0x48000000|0x78000000}
// PON_FIXTURE events: poke=0x40100004:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0xFFFFFFFE} poke=0x40100008:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0x1|0x1|0x1} poke=0x4010000C:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0x586F0000|0x586F0000|0x586F0000} poke=0x40100010:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100014:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100018:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x4010001C:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001}
// PON_FIXTURE events: poke=0x40100020:{0x80000005|0x80012345|0x88000000|0x90000007|0x98000007|0xA0000004|0xA0000800|0xA8000003|0xB0000000|0xB8000003|0xC0004001|0xC0050023|0xC8000000|0xC8000001|0xD0000004|0xD0000800|0xD8000100|0xE0000080|0xE8000002|0xF0000002|0xF8000000|0x1|0x0|0x8028005|0x800A000|0x805000F|0x10000080|0x10000003|0x18000004|0x18000080|0x20000080|0x20000100|0x28000002|0x28000001|0x30000002|0x30000001|0x38000002|0x38000001|0x40000002|0x40000020|0x40000025|0x48000000|0x70000010|0x78000000|0x50010000|0x50010001|0x50020000|0x50020001|0x50030004|0x5004E007|0x50050000|0x50050001|0x50061805|0x50060000|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50080000|0x50080001|0x50090000|0x50090001|0x500A0000|0x500B0000|0x500B0001|0x500C0000|0x500C0001|0x500D0001|0x500D8001|0x500D0000|0x500E0000|0x500E0001|0x500F0000|0x500F0001|0x500F0002|0x50100000|0x50100001|0x50100002|0x50110103|0x50110003|0x50120003|0x50120103|0x50130000|0x50130400|0x50140000|0x50140400|0x50150000|0x50150001|0x50160011|0x50160000|0x50170000|0x50170001|0x50180000|0x50180001|0x50190000|0x50190001|0x501A0000|0x501A0001|0x501B0000|0x501B0001|0x501C0000|0x501C0003|0x501D0011|0x501D0000|0x501E0003|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50210032|0x50210000|0x50220000|0x50220001|0x50231805|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50260000|0x50260001|0x50270000|0x50270001|0x50280000|0x50280001|0x50290000|0x50290001|0x502A0002|0x502A0008|0x502A0001|0x502B0003|0x502C0003|0x502D0000|0x502D0001|0x502E0000|0x502E0001|0x502F0003|0x50300003|0x5031000A|0x50310000|0x50320000|0x50320001|0x50330000|0x50330001|0x50340000|0x50340001|0x50350000|0x50350001|0x50360000|0x50360001|0x50370000|0x50370001|0x50380000|0x50380001|0x50390003|0x50390000|0x503A0003|0x503A0000|0x503B0000|0x503B0001|0x503C0000|0x503C0001|0x503D0007|0x503D0107|0x503D0005|0x503E0007|0x503E0107|0x503E0005|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50400000|0x50400001|0x50410000|0x50410003|0x50420007|0x50420107|0x50430005|0x50430000|0x50430005|0x50441805|0x50450000|0x50450001|0x50460000|0x50460001|0x50470000|0x50470001|0x50480000|0x50480001|0x50490000|0x50490400|0x504A0000|0x504A0400|0x504B0000|0x504B0001|0x504C0007|0x504C0107|0x504D0003|0x504E0000|0x504E0001|0x504F0000|0x504F0001|0x504F0003|0x504F0002|0x50500000|0x50500001|0x50510000|0x50510001|0x50520000|0x50520001|0x50530000|0x50530001|0x50540000|0x50540001|0x50550000|0x50550001|0x50560000|0x50560001|0x50570000|0x50570001|0x50580000|0x50580001|0x50590000|0x50590001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x505C0003|0x505C0000|0x505D0003|0x505D0023|0x505D8003|0x505D8023|0x505E0000|0x505E0001|0x505F0005|0x505F0000|0x50600000|0x50600001|0x50610000|0x50610001|0x50620000|0x50620001|0x50630005|0x50640005|0x50650000|0x50650001|0x50660004|0x50670004|0x50680000|0x50680001|0x50690000|0x50690001|0x506A0004|0x506B0000|0x506B0001|0x506C0000|0x506C0001|0x506D0000|0x506D0001|0x506E0000|0x506E0001|0x506F0000|0x506F0001|0x50700000|0x50700001|0x50710000|0x50710001|0x50720000|0x50720001|0x50730000|0x50730001|0x50740000|0x50740001|0x50750001|0x50750002|0x50760001|0x50760002|0x50770001|0x50770002|0x50780004|0x50790004|0x507A0000|0x507A0001|0x507B0004|0x507C0000|0x507C0400|0x507D0000|0x507D0001|0x507E0005|0x507E0003|0x507F0003|0x507F0023|0x586F0000|0x58180000|0x58180001|0x581C0000|0x581C0003|0x581D0011|0x581D0000|0x581F4011|0x581F8011|0x581F0000|0x581FC000|0x580A0000|0x58200805|0x5820F003|0x5820F803|0x58200003|0x58200C05|0x5820F405|0x58070004|0x58070004|0x58070004|0x58070000|0x58070001|0x58070002|0x58070008|0x58370000|0x58370001|0x58150000|0x58150001|0x583F0100|0x583F0101|0x583F0107|0x583F0108|0x583F0109|0x583F010A|0x583F010B|0x583F0050|0x583F0200|0x58160011|0x58160000|0x58061805|0x58060000|0x58640005|0x580E0000|0x580E0001|0x58080000|0x58080001|0x586E0000|0x586E0001|0x58730000|0x58730001|0x58190000|0x58190001|0x583C0000|0x583C0001|0x58110103|0x58110003|0x58120003|0x58120103|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x500A0000|0x500A0000|0x500A0000|0x50190000|0x50190001|0x50190000|0x50190001|0x50190000|0x50190001|0x50190000|0x50190001|0x50190000|0x50190001|0x50061805|0x50060000|0x50061805|0x50060000|0x50061805|0x50060000|0x50061805|0x50060000|0x50061805|0x50060000|0x50441805|0x50441805|0x50441805|0x50441805|0x50441805|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x503D0007|0x503D0107|0x503D0005|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50231805|0x50231805|0x50231805|0x50231805|0x50231805|0x50430005|0x50430000|0x50430005|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50110103|0x50110003|0x50110103|0x50110003|0x50120003|0x50120103|0x50120003|0x50120103|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50370000|0x50370001|0x50370000|0x50370001|0x50150000|0x50150001|0x50150000|0x50150001|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50160011|0x50160000|0x50160011|0x50160000|0x503C0000|0x503C0001|0x50740000|0x50740001|0x50560000|0x50560001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x50600000|0x50600001|0x50640005|0x502A0002|0x502A0008|0x502A0001|0x503E0007|0x503E0107|0x503E0005|0x50420007|0x50420107|0x504C0007|0x504C0107|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50410000|0x50410003|0x50630005|0x502C0003|0x50300003|0x50330000|0x50330001|0x50340000|0x50340001|0x502D0000|0x502D0001|0x502E0000|0x502E0001|0x50490000|0x50490400|0x50100000|0x50100001|0x50100002|0x507C0000|0x507C0400|0x50130000|0x50130400|0x50140000|0x50140400|0x500D0001|0x500D8001|0x500D0000|0x500F0000|0x500F0001|0x500F0002|0x50030004|0x505D0003|0x505D0023|0x505D8003|0x505D8023|0x50080000|0x50080001|0x50730000|0x50730001|0xF8000000|0x48000000|0x78000000|0x88000000|0xF8000000|0x48000000|0x78000000|0x88000000|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0}
// PON_FIXTURE events: poke=0x40100024:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100028:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x4010002C:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100030:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0x1|0x1|0x1} poke=0x40100034:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0x586F0000|0x586F0000|0x586F0000|0x586F0000} poke=0x40100038:{0x0} poke=0x4010003C:{0x0} poke=0x40100040:{0x0} poke=0x40100044:{0x0} poke=0x40100048:{0x0} poke=0x4010004C:{0x0} poke=0x40100050:{0x0} poke=0x40100054:{0x0} poke=0x40100058:{0x0} poke=0x4010005C:{0x0} poke=0x40100060:{0x0} poke=0x40100064:{0x0} poke=0x40100068:{0x0} poke=0x4010006C:{0x0} poke=0x40100070:{0x0} poke=0x40100074:{0x0} poke=0x40100078:{0x0} poke=0x4010007C:{0x0} poke=0x40100080:{0x0} poke=0x40100084:{0x0} poke=0x40100088:{0x0} poke=0x4010008C:{0x0} poke=0x40100090:{0x0} poke=0x40100094:{0x0} poke=0x40100098:{0x0} poke=0x4010009C:{0x0} poke=0x40100100:0x50080000 poke=0x40100104:0x40100100 poke=0x40100108:0x0 poke=0x4010010C:0x0 poke=0x40100110:0x0 poke=0x40100114:0x0 poke=0x40100118:0x0 poke=0x4010011C:0x0 poke=0x40100120:0x0 poke=0x40100124:0x0 poke=0x40100128:0x0 poke=0x4010012C:0x0 poke=0x40100130:0x0 poke=0x40100134:0x0 poke=0x40100138:0x0 poke=0x4010013C:0x0 poke=0x40100180:{0x1|0x1|0x0|0x0|0x50450000|0x50170000|0x10000080|0x50080000|0x506E0000} poke=0x40100184:{0x0|0x40100190|0x2} poke=0x40100188:{0x0|0x1} poke=0x4010018C:0x0 poke=0x40100190:{0x0|0x1} poke=0x40100194:0x0 poke=0x40100198:0x0 poke=0x4010019C:0x0 poke=0x401001A0:0x0 poke=0x401001A4:0x0 poke=0x401001A8:0x0 poke=0x401001AC:0x0 poke=0x401001B0:0x0 poke=0x401001B4:0x0 poke=0x401001B8:0x0 poke=0x401001BC:0x0 poke=0x4A700000:{0x80|0x80|0x4000080|0x8000080|0x1000080|0x10080|0x8080|0x81|0x0|0x10000|0x4000000|0x8000000|0x4008081} stub=0x00071193:{0x4D300000|0x4D400000|0x4D400000|0x4D300000|0x0} stub=0x00076DD4:{0x0|0x4D500000|0x4D500000} stub=0x00070144:{0x0|0x4B100000} stub=0x0006FE57:{0x0|0x4E000000} stub=0x000692AC:{0x0|0x1|0x2|0x3} out=0x000692AC:8@0:{0x4B100000|0x4B200000} out=0x000692AC:8@4:{0x4B200000|0x4B100000} out=0x000692AC:8@8:{0x4B100000|0x4B200000} stub=0x0006C064:{0xFFFFFFFF|0x0|0x2} stub=0x000694BB:{0x0|0x1} stub=0x0006D63C:{0x0|0x0|0x0|0x1} stub=0x00069537:{0x0|0x1|0x2} stub=0x0002E04A:f{1|2|0.5} stub=0x000680A4:f{0|90|-90|170|-170|200}
// PON_FIXTURE events: stub=0x000680C7:f{0|90|-90|170|300} stub=0x00027528:f{0|1|-1|3|0.5} stub=0x00023F1D:f{0|1|-1|200|-200|0} stub=0x00068D46:f{0|90|-45|200} stub=0x0006913B:f{0|0.5|0.25|0.99} stub=0x00011030:f{0|100|1000} stub=0x00054C97:{0x0|0x4AA00000} stub=0x000CB7B3:{0x0|0x1} stub=0x0006C038:{0x0|0x4|0xFF} out=0x0006B3C7:1@0:float out=0x0006B3C7:1@4:float out=0x0006B3C7:1@8:float deref=0x0006B3C7:2:12 deref=0x000683C9:ecx:12 deref=0x00056D17:ecx:12 deref=0x000680C7:ecx:12 deref=0x00023ECD:1:12 deref=0x00023ECD:2:12 deref=0x000692AC:0:12 deref=0x00023F1D:2:4 argmask=0x00076DD4:2:0xFF execute=0x00069537
// PON_FIXTURE events: poke=0x002FBE00:{0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x1} poke=0x002EEC5C:0x4A800000 poke=0x002EEC54:0x4A000000 poke=0x002EF594:0x4A400000 poke=0x002EA6D8:0x4AB00000 poke=0x002FBDC0:{0x0|0x0|0x0|0x0|0xFFFFFFFF} poke=0x002EECA4:{0x3D088889|0x3F800000} poke=0x4A8002B0:{0x3D088889|0x3F800000} poke=0x4A800278:{0x4C000000|0x4C000000|0x0} poke=0x4A8002AC:0x4A900000 poke=0x4A90009C:0x0 poke=0x4A000000:{0x0|0x10} poke=0x4A0001E0:{0x0|0x6|0x80004} poke=0x4A400314:{0x0|0x3} poke=0x4F000350:{0x0|0x0|0x0|0x0|0x0|0x0|0x0|0xFFFFFFEC} poke=0x4F00051C:{0x4C000000|0x4C000000|0x4C000000|0x4C000000|0x4C000000|0x0} poke=0x4F000520:0x4C700000 poke=0x4F0006F0:{0x23F1D|0x23F1D|0x23F1D|0x0} poke=0x4F0006B8:{0x0|0x4C800000} poke=0x4F0006F4:{0x3F800000|0x40000000} poke=0x4F0007EC:0x4C900000 poke=0x4F0007D4:{0x4D000000|0x4D000000|0x4D000000|0x4D000000|0x4D600000} poke=0x4F000760:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000764:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000768:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000774:{0x0|0x4B100000|0x4B200000|0x4B400000} poke=0x4F00076C:{0x0|0x4B100000|0x4B200000|0x4B100000} poke=0x4F000760:{0x0|0x4B100000|0x4B200000|0x4B100000|0x4B300000} poke=0x4B300680:0x0 poke=0x4B300684:0x0 poke=0x4B3006D4:0x0 poke=0x4B30041C:0x4C100000 poke=0x4B300668:0x0 poke=0x4B3005D4:0x0 poke=0x4F000780:{0x0|0x0|0x4B200000} poke=0x4F000784:{0x0|0x0|0x4B100000} poke=0x4F000788:0x0 poke=0x4F0006D4:{0x0|0x4|0x80000|0x100|0x1104|0x400000|0x80804|0x8000|0x804|0x900} poke=0x4F0006D8:{0x0|0x20FE4000|0x8000000|0x2000000|0x80000} poke=0x4F0006E0:{0x0|0x1|0x30004|0x30008|0x30002|0x10000|0x80000F|0x40002|0x8000040A|0x8F|0x80003|0x4A} poke=0x4F0006E4:{0x0|0x42340000|0xC32A0000|0x43480000|0xC3480000} poke=0x4F0006F8:{0x0|0x2|0x8|0x10000} poke=0x4F00075C:{0x0|0x41200000|0xC1200000|0x3F800000|0xBF800000} poke=0x4F000778:{0x4D100000|0x4D100000|0x0} poke=0x4F00077C:{0x0|0x40A00000|0x42480000} poke=0x4F000794:{0x0|0xB|0x5} poke=0x4F00079C:{0x0|0x41F00000|0xC2C80000} poke=0x4F0007A4:{0x0|0x3F800000} poke=0x4F0007AC:{0x0|0xBF800000|0x40A00000} poke=0x4F0003AC:{0x0|0x461C4000} poke=0x4F0003B4:{0x0|0x40A00000} poke=0x4F0003B8:{0x0|0x40A00000} poke=0x4F000330:{0x0|0x3F333333} poke=0x4F000340:{0x0|0x40A00000} poke=0x4F000364:{0x0|0x41200000} poke=0x4F00039C:{0x0|0x4E000000} poke=0x4F000480:{0x0|0x2|0x8|0x1} poke=0x4F000514:{0x0|0x5} poke=0x4F0007C4:{0x0|0x40400000} poke=0x4F0008E8:{0x0|0x40A00000} poke=0x4F0008F4:{0x41200000|0x40400000} poke=0x4F000960:{0x0|0x44FA0000} poke=0x4C800014:0x3FC00000 poke=0x4C80001C:0x4C810000 poke=0x4D000064:{0x0|0x0|0x0|0x0|0x0|0x1} poke=0x4D000034:0x4D100000 poke=0x4D000038:{0x4D200000|0x4D200000|0x4D200000|0x0} poke=0x4D00003C:{0x4D100034|0x4D100044|0x0} poke=0x4D000040:{0x3F800000|0x40000000} poke=0x4D000050:{0x3F800000|0x3F800000|0xBF800000|0x0} poke=0x4D000054:{0x0|0x41200000|0xC0400000|0x42200000} poke=0x4D000208:{0x0|0x4D500000|0x4D600000} poke=0x4D000044:{0x0|0x0|0x8} poke=0x4D600208:0x0
// PON_FIXTURE events: poke=0x4D500208:{0x0|0x4D600000} poke=0x4D700208:0x0 poke=0x4D600034:{0x4D300000|0x0} poke=0x4D600050:{0x3F800000|0xBF800000|0xBD4CCCCD} poke=0x4D60004C:{0x3F000000|0x0} poke=0x4D60020C:{0x4D000000|0x0} poke=0x4D600208:{0x0|0x4D800000} poke=0x4D800208:0x0 poke=0x4D600038:{0x4D200000|0x0} poke=0x4D600060:{0x0|0x4D710000} poke=0x4D100024:{0x3000004|0xA|0x200000A} poke=0x4D100030:0x40100180 poke=0x4D100038:{0x4000|0x80000000|0x40000000} poke=0x4D100048:{0x7FFF|0x100} poke=0x4D100020:{0x0|0x41F00000} poke=0x4D100044:{0x4D200000|0x0} poke=0x4D100034:{0x4D200000|0x0} poke=0x4D20002E:{0x1E|0x10010} poke=0x4D200028:{0xFFFF0000|0x5} poke=0x4D200024:{0x2|0x5|0x1|0xFFFFFFFF} poke=0x4D200020:{0xC69C4000|0x3F000000|0xBF000000} poke=0x4D20001C:0x4D720000 poke=0x4D720008:{0x1|0x2} poke=0x4D300004:{0x0|0x0|0x4} poke=0x4D300008:{0x0|0x0|0x4} poke=0x4D300024:{0x1050004|0xC0001|0x50002} poke=0x4D300028:{0x0|0x40000|0x1000000|0x1040000|0x100000} poke=0x4D300030:0x40100100 poke=0x4D300034:0x4D200000 poke=0x4D300000:{0x0|0x70000} poke=0x4D400004:{0x0|0x0|0x4} poke=0x4D400008:{0x0|0x0|0x4} poke=0x4D400024:{0x1050004|0xC0001|0x50002} poke=0x4D400028:{0x0|0x40000|0x1000000|0x1040000|0x100000} poke=0x4D400030:0x40100180 poke=0x4D400034:0x4D200000 poke=0x4D400000:{0x0|0x70000} poke=0x4D500038:{0x4D200000|0x4D730000|0x0} poke=0x4D500034:{0x4D300000|0x0|0x0} poke=0x4D730020:{0x3F000000|0xBF000000} poke=0x4D73002C:0x1E0000 poke=0x4D730024:{0x1|0xFFFFFFFF|0x2} poke=0x4D730028:0x5 poke=0x4D73001C:0x4D720000 poke=0x4D500040:{0x3F800000|0x3F000000} poke=0x4D500050:0x0 poke=0x4B10041C:0x4C100000 poke=0x4B1006D4:{0x4D700000|0x4D700000|0x0} poke=0x4B100668:{0x4F000100|0x4F000100|0x0|0x4B200000} poke=0x4B1005D4:{0x0|0x1000|0x40000|0x41000|0x400|0x200|0x41000} poke=0x4B100684:{0x0|0x0} poke=0x4B100680:{0x0|0x4F000100} poke=0x4B1005F4:0x3F800000 poke=0x4B1005B8:{0x0|0x4C800000} poke=0x4B1006EC:0x4C900000 poke=0x4B100660:{0x0|0x4F000100} poke=0x4B10026C:{0x0|0x3F800000} poke=0x4B20041C:0x4C100000 poke=0x4B2006D4:{0x4D700000|0x4D700000|0x0} poke=0x4B200668:{0x4F000100|0x4F000100|0x0|0x4B100000} poke=0x4B2005D4:{0x0|0x1000|0x40000|0x41000|0x400|0x200|0x41000} poke=0x4B200684:{0x0|0x4B100000|0x4F000100} poke=0x4B200680:{0x0|0x4B100000} poke=0x4B2005F4:0x3F800000 poke=0x4B2005B8:{0x0|0x4C800000} poke=0x4B2006EC:0x4C900000 poke=0x4B200660:{0x0|0x4F000100} poke=0x4B20026C:{0x0|0x3F800000} poke=0x4D700060:{0x4D710000|0x4D710000|0x0} poke=0x4D700054:{0x41000000|0x41000000|0x0|0x40400000|0x41A00000} poke=0x4D700034:{0x4D100000|0x4D100000|0x4D300000} poke=0x4D700050:{0x3F800000|0xBF800000} poke=0x4D71000C:{0xA|0xA|0x2|0x5A000A|0x5A0002} poke=0x4D710008:{0xF|0xF|0x1} poke=0x4D710020:{0x3F800000|0x42C80000|0x3F000000} poke=0x4D71001C:{0x0|0x41200000} poke=0x4D710024:{0x0|0x41200000} poke=0x4C100144:0x4C610000 poke=0x4C61002C:{0x1|0x2} poke=0x4C610044:{0x7|0x8|0x10007|0x5} poke=0x4C000144:0x4C600000 poke=0x4C60002C:{0x1|0x2} poke=0x4C600044:{0x7|0x8|0x10007|0x5}
// PON_FIXTURE events: poke=0x4C000420:{0x0|0x4C100000} poke=0x4C00041C:{0x0|0x4C100000} poke=0x4C0000C8:{0x0|0x4C200000} poke=0x4C0000B8:{0x0|0xFFFFFFFF|0x4} poke=0x4C0000BC:{0x0|0x1} poke=0x4C0000C0:{0x0|0xFFFFFFFF|0x2} poke=0x4C0000C4:{0x0|0x1} poke=0x4C700050:0x4C710000 poke=0x4C700054:0x4C720000 poke=0x4C710000:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C710004:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C710008:{0x0|0x0|0x0|0x3F800000} poke=0x4C720000:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C720004:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C71000C:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C710010:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C710014:{0x0|0x0|0x0|0x3F800000} poke=0x4C720008:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C72000C:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C710018:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C71001C:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C710020:{0x0|0x0|0x0|0x3F800000} poke=0x4C720010:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C720014:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C710024:{0xC3480000|0xC3480000|0xC1F00000|0x43160000} poke=0x4C710028:{0x43480000|0x43480000|0x41F00000|0xC3160000} poke=0x4C71002C:{0x0|0x0|0x0|0x3F800000} poke=0x4C720018:{0xC47A0000|0xC47A0000|0x00000000|0x42480000} poke=0x4C72001C:{0x447A0000|0x447A0000|0x43480000|0x3F000000} poke=0x4C90004C:0x40000000 poke=0x4C810004:0x3F800000 poke=0x400FFFFC:0x0
// PON_FIXTURE events: poke=0x40100000:{0x500A0000|0x500A0000|0x500A0000|0x500A0000|0x500A0000|0x500A0000|0x500A0000|0x500A0000|0x500A0000|0x500A0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x50190000|0x50190001|0x50190000|0x50190001|0x50190000|0x50190001|0x50190000|0x50190001|0x50061805|0x50060000|0x50061805|0x50060000|0x50061805|0x50060000|0x50231805|0x50231805|0x50231805|0x50441805|0x50441805|0x50441805|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x50730000|0x50730001|0x50730000|0x50730001|0x50730000|0x50730001|0x50080000|0x50080001|0x50080000|0x50080001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50110103|0x50110003|0x50110103|0x50110003|0x50110103|0x50110003|0x50120003|0x50120103|0x50120003|0x50120103|0x50120003|0x50120103|0x50370000|0x50370001|0x50370000|0x50370001|0x50370000|0x50370001|0x50150000|0x50150001|0x50150000|0x50150001|0x50150000|0x50150001|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50160011|0x50160000|0x50160011|0x50160000|0x50160011|0x50160000|0x50640005|0x50640005|0x503C0000|0x503C0001|0x503C0000|0x503C0001|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50410000|0x50410003|0x503D0007|0x503D0107|0x503D0005|0x503D0007|0x503D0107|0x503D0005|0x503E0007|0x503E0107|0x503E0005|0x50420007|0x50420107|0x504C0007|0x504C0107|0x50740000|0x50740001|0x50740000|0x50740001|0x50560000|0x50560001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x50600000|0x50600001|0x50600000|0x50600001|0x502A0002|0x502A0008|0x502A0001|0x50430005|0x50430000|0x50430005|0x50430005|0x50430000|0x50430005|0x50010000|0x50010001|0x50210032|0x50210000|0xF8000000|0x48000000|0x78000000|0xF8000000|0x48000000|0x78000000|0xF8000000|0x48000000|0x78000000|0x80000005|0x80012345|0x88000000|0x90000007|0x98000007|0xA0000004|0xA0000800|0xA8000003|0xB0000000|0xB8000003|0xC0004001|0xC0050023|0xC8000000|0xC8000001|0xD0000004|0xD0000800|0xD8000100|0xE0000080|0xE8000002|0xF0000002|0xF8000000|0x1|0x0|0x8028005|0x800A000|0x805000F|0x10000080|0x10000003|0x18000004|0x18000080|0x20000080|0x20000100|0x28000002|0x28000001|0x30000002|0x30000001|0x38000002|0x38000001|0x40000002|0x40000020|0x40000025|0x48000000|0x70000010|0x78000000|0x50010000|0x50010001|0x50020000|0x50020001|0x50030004|0x5004E007|0x50050000|0x50050001|0x50061805|0x50060000|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50080000|0x50080001|0x50090000|0x50090001|0x500A0000|0x500B0000|0x500B0001|0x500C0000|0x500C0001|0x500D0001|0x500D8001|0x500D0000|0x500E0000|0x500E0001|0x500F0000|0x500F0001|0x500F0002|0x50100000|0x50100001|0x50100002|0x50110103|0x50110003|0x50120003|0x50120103|0x50130000|0x50130400|0x50140000|0x50140400|0x50150000|0x50150001|0x50160011|0x50160000|0x50170000|0x50170001|0x50180000|0x50180001|0x50190000|0x50190001|0x501A0000|0x501A0001|0x501B0000|0x501B0001|0x501C0000|0x501C0003|0x501D0011|0x501D0000|0x501E0003|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50210032|0x50210000|0x50220000|0x50220001|0x50231805|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50260000|0x50260001|0x50270000|0x50270001|0x50280000|0x50280001|0x50290000|0x50290001|0x502A0002|0x502A0008|0x502A0001|0x502B0003|0x502C0003|0x502D0000|0x502D0001|0x502E0000|0x502E0001|0x502F0003|0x50300003|0x5031000A|0x50310000|0x50320000|0x50320001|0x50330000|0x50330001|0x50340000|0x50340001|0x50350000|0x50350001|0x50360000|0x50360001|0x50370000|0x50370001|0x50380000|0x50380001|0x50390003|0x50390000|0x503A0003|0x503A0000|0x503B0000|0x503B0001|0x503C0000|0x503C0001|0x503D0007|0x503D0107|0x503D0005|0x503E0007|0x503E0107|0x503E0005|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50400000|0x50400001|0x50410000|0x50410003|0x50420007|0x50420107|0x50430005|0x50430000|0x50430005|0x50441805|0x50450000|0x50450001|0x50460000|0x50460001|0x50470000|0x50470001|0x50480000|0x50480001|0x50490000|0x50490400|0x504A0000|0x504A0400|0x504B0000|0x504B0001|0x504C0007|0x504C0107|0x504D0003|0x504E0000|0x504E0001|0x504F0000|0x504F0001|0x504F0003|0x504F0002|0x50500000|0x50500001|0x50510000|0x50510001|0x50520000|0x50520001|0x50530000|0x50530001|0x50540000|0x50540001|0x50550000|0x50550001|0x50560000|0x50560001|0x50570000|0x50570001|0x50580000|0x50580001|0x50590000|0x50590001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x505C0003|0x505C0000|0x505D0003|0x505D0023|0x505D8003|0x505D8023|0x505E0000|0x505E0001|0x505F0005|0x505F0000|0x50600000|0x50600001|0x50610000|0x50610001|0x50620000|0x50620001|0x50630005|0x50640005|0x50650000|0x50650001|0x50660004|0x50670004|0x50680000|0x50680001|0x50690000|0x50690001|0x506A0004|0x506B0000|0x506B0001|0x506C0000|0x506C0001|0x506D0000|0x506D0001|0x506E0000|0x506E0001|0x506F0000|0x506F0001|0x50700000|0x50700001|0x50710000|0x50710001|0x50720000|0x50720001|0x50730000|0x50730001|0x50740000|0x50740001|0x50750001|0x50750002|0x50760001|0x50760002|0x50770001|0x50770002|0x50780004|0x50790004|0x507A0000|0x507A0001|0x507B0004|0x507C0000|0x507C0400|0x507D0000|0x507D0001|0x507E0005|0x507E0003|0x507F0003|0x507F0023|0x586F0000|0x58180000|0x58180001|0x581C0000|0x581C0003|0x581D0011|0x581D0000|0x581F4011|0x581F8011|0x581F0000|0x581FC000|0x580A0000|0x58200805|0x5820F003|0x5820F803|0x58200003|0x58200C05|0x5820F405|0x58070004|0x58070004|0x58070004|0x58070000|0x58070001|0x58070002|0x58070008|0x58370000|0x58370001|0x58150000|0x58150001|0x583F0100|0x583F0101|0x583F0107|0x583F0108|0x583F0109|0x583F010A|0x583F010B|0x583F0050|0x583F0200|0x58160011|0x58160000|0x58061805|0x58060000|0x58640005|0x580E0000|0x580E0001|0x58080000|0x58080001|0x586E0000|0x586E0001|0x58730000|0x58730001|0x58190000|0x58190001|0x583C0000|0x583C0001|0x58110103|0x58110003|0x58120003|0x58120103|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x500A0000|0x500A0000|0x500A0000|0x50190000|0x50190001|0x50190000|0x50190001|0x50190000|0x50190001|0x50190000|0x50190001|0x50190000|0x50190001|0x50061805|0x50060000|0x50061805|0x50060000|0x50061805|0x50060000|0x50061805|0x50060000|0x50061805|0x50060000|0x50441805|0x50441805|0x50441805|0x50441805|0x50441805|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x503D0007|0x503D0107|0x503D0005|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50231805|0x50231805|0x50231805|0x50231805|0x50231805|0x50430005|0x50430000|0x50430005|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50110103|0x50110003|0x50110103|0x50110003|0x50120003|0x50120103|0x50120003|0x50120103|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50370000|0x50370001|0x50370000|0x50370001|0x50150000|0x50150001|0x50150000|0x50150001|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50160011|0x50160000|0x50160011|0x50160000|0x503C0000|0x503C0001|0x50740000|0x50740001|0x50560000|0x50560001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x50600000|0x50600001|0x50640005|0x502A0002|0x502A0008|0x502A0001|0x503E0007|0x503E0107|0x503E0005|0x50420007|0x50420107|0x504C0007|0x504C0107|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50410000|0x50410003|0x50630005|0x502C0003|0x50300003|0x50330000|0x50330001|0x50340000|0x50340001|0x502D0000|0x502D0001|0x502E0000|0x502E0001|0x50490000|0x50490400|0x50100000|0x50100001|0x50100002|0x507C0000|0x507C0400|0x50130000|0x50130400|0x50140000|0x50140400|0x500D0001|0x500D8001|0x500D0000|0x500F0000|0x500F0001|0x500F0002|0x50030004|0x505D0003|0x505D0023|0x505D8003|0x505D8023|0x50080000|0x50080001|0x50730000|0x50730001|0xF8000000|0x48000000|0x78000000|0x88000000|0xF8000000|0x48000000|0x78000000|0x88000000}
// PON_FIXTURE events: poke=0x40100004:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0xFFFFFFFE} poke=0x40100008:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0x1|0x1|0x1} poke=0x4010000C:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0x586F0000|0x586F0000|0x586F0000} poke=0x40100010:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100014:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x43870000|0x43960000|0xC3870000} poke=0x40100018:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x4010001C:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001}
// PON_FIXTURE events: poke=0x40100020:{0x80000005|0x80012345|0x88000000|0x90000007|0x98000007|0xA0000004|0xA0000800|0xA8000003|0xB0000000|0xB8000003|0xC0004001|0xC0050023|0xC8000000|0xC8000001|0xD0000004|0xD0000800|0xD8000100|0xE0000080|0xE8000002|0xF0000002|0xF8000000|0x1|0x0|0x8028005|0x800A000|0x805000F|0x10000080|0x10000003|0x18000004|0x18000080|0x20000080|0x20000100|0x28000002|0x28000001|0x30000002|0x30000001|0x38000002|0x38000001|0x40000002|0x40000020|0x40000025|0x48000000|0x70000010|0x78000000|0x50010000|0x50010001|0x50020000|0x50020001|0x50030004|0x5004E007|0x50050000|0x50050001|0x50061805|0x50060000|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50080000|0x50080001|0x50090000|0x50090001|0x500A0000|0x500B0000|0x500B0001|0x500C0000|0x500C0001|0x500D0001|0x500D8001|0x500D0000|0x500E0000|0x500E0001|0x500F0000|0x500F0001|0x500F0002|0x50100000|0x50100001|0x50100002|0x50110103|0x50110003|0x50120003|0x50120103|0x50130000|0x50130400|0x50140000|0x50140400|0x50150000|0x50150001|0x50160011|0x50160000|0x50170000|0x50170001|0x50180000|0x50180001|0x50190000|0x50190001|0x501A0000|0x501A0001|0x501B0000|0x501B0001|0x501C0000|0x501C0003|0x501D0011|0x501D0000|0x501E0003|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50210032|0x50210000|0x50220000|0x50220001|0x50231805|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50260000|0x50260001|0x50270000|0x50270001|0x50280000|0x50280001|0x50290000|0x50290001|0x502A0002|0x502A0008|0x502A0001|0x502B0003|0x502C0003|0x502D0000|0x502D0001|0x502E0000|0x502E0001|0x502F0003|0x50300003|0x5031000A|0x50310000|0x50320000|0x50320001|0x50330000|0x50330001|0x50340000|0x50340001|0x50350000|0x50350001|0x50360000|0x50360001|0x50370000|0x50370001|0x50380000|0x50380001|0x50390003|0x50390000|0x503A0003|0x503A0000|0x503B0000|0x503B0001|0x503C0000|0x503C0001|0x503D0007|0x503D0107|0x503D0005|0x503E0007|0x503E0107|0x503E0005|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50400000|0x50400001|0x50410000|0x50410003|0x50420007|0x50420107|0x50430005|0x50430000|0x50430005|0x50441805|0x50450000|0x50450001|0x50460000|0x50460001|0x50470000|0x50470001|0x50480000|0x50480001|0x50490000|0x50490400|0x504A0000|0x504A0400|0x504B0000|0x504B0001|0x504C0007|0x504C0107|0x504D0003|0x504E0000|0x504E0001|0x504F0000|0x504F0001|0x504F0003|0x504F0002|0x50500000|0x50500001|0x50510000|0x50510001|0x50520000|0x50520001|0x50530000|0x50530001|0x50540000|0x50540001|0x50550000|0x50550001|0x50560000|0x50560001|0x50570000|0x50570001|0x50580000|0x50580001|0x50590000|0x50590001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x505C0003|0x505C0000|0x505D0003|0x505D0023|0x505D8003|0x505D8023|0x505E0000|0x505E0001|0x505F0005|0x505F0000|0x50600000|0x50600001|0x50610000|0x50610001|0x50620000|0x50620001|0x50630005|0x50640005|0x50650000|0x50650001|0x50660004|0x50670004|0x50680000|0x50680001|0x50690000|0x50690001|0x506A0004|0x506B0000|0x506B0001|0x506C0000|0x506C0001|0x506D0000|0x506D0001|0x506E0000|0x506E0001|0x506F0000|0x506F0001|0x50700000|0x50700001|0x50710000|0x50710001|0x50720000|0x50720001|0x50730000|0x50730001|0x50740000|0x50740001|0x50750001|0x50750002|0x50760001|0x50760002|0x50770001|0x50770002|0x50780004|0x50790004|0x507A0000|0x507A0001|0x507B0004|0x507C0000|0x507C0400|0x507D0000|0x507D0001|0x507E0005|0x507E0003|0x507F0003|0x507F0023|0x586F0000|0x58180000|0x58180001|0x581C0000|0x581C0003|0x581D0011|0x581D0000|0x581F4011|0x581F8011|0x581F0000|0x581FC000|0x580A0000|0x58200805|0x5820F003|0x5820F803|0x58200003|0x58200C05|0x5820F405|0x58070004|0x58070004|0x58070004|0x58070000|0x58070001|0x58070002|0x58070008|0x58370000|0x58370001|0x58150000|0x58150001|0x583F0100|0x583F0101|0x583F0107|0x583F0108|0x583F0109|0x583F010A|0x583F010B|0x583F0050|0x583F0200|0x58160011|0x58160000|0x58061805|0x58060000|0x58640005|0x580E0000|0x580E0001|0x58080000|0x58080001|0x586E0000|0x586E0001|0x58730000|0x58730001|0x58190000|0x58190001|0x583C0000|0x583C0001|0x58110103|0x58110003|0x58120003|0x58120103|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x50070004|0x50070004|0x50070004|0x50070000|0x50070001|0x50070002|0x50070008|0x500A0000|0x500A0000|0x500A0000|0x50190000|0x50190001|0x50190000|0x50190001|0x50190000|0x50190001|0x50190000|0x50190001|0x50190000|0x50190001|0x50061805|0x50060000|0x50061805|0x50060000|0x50061805|0x50060000|0x50061805|0x50060000|0x50061805|0x50060000|0x50441805|0x50441805|0x50441805|0x50441805|0x50441805|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x506E0000|0x506E0001|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501F4011|0x501F8011|0x501F0000|0x501FC000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x501D0011|0x501D0000|0x503D0007|0x503D0107|0x503D0005|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x501C0000|0x501C0003|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x500E0000|0x500E0001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50380000|0x50380001|0x50231805|0x50231805|0x50231805|0x50231805|0x50231805|0x50430005|0x50430000|0x50430005|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50200805|0x5020F003|0x5020F803|0x50200003|0x50200C05|0x5020F405|0x50110103|0x50110003|0x50110103|0x50110003|0x50120003|0x50120103|0x50120003|0x50120103|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50180000|0x50180001|0x50370000|0x50370001|0x50370000|0x50370001|0x50150000|0x50150001|0x50150000|0x50150001|0x503F0100|0x503F0101|0x503F0107|0x503F0108|0x503F0109|0x503F010A|0x503F010B|0x503F0050|0x503F0200|0x50160011|0x50160000|0x50160011|0x50160000|0x503C0000|0x503C0001|0x50740000|0x50740001|0x50560000|0x50560001|0x505A0000|0x505A0001|0x505B0000|0x505B0001|0x50600000|0x50600001|0x50640005|0x502A0002|0x502A0008|0x502A0001|0x503E0007|0x503E0107|0x503E0005|0x50420007|0x50420107|0x504C0007|0x504C0107|0x50240000|0x50240001|0x50240002|0x50240003|0x50250000|0x50250001|0x50410000|0x50410003|0x50630005|0x502C0003|0x50300003|0x50330000|0x50330001|0x50340000|0x50340001|0x502D0000|0x502D0001|0x502E0000|0x502E0001|0x50490000|0x50490400|0x50100000|0x50100001|0x50100002|0x507C0000|0x507C0400|0x50130000|0x50130400|0x50140000|0x50140400|0x500D0001|0x500D8001|0x500D0000|0x500F0000|0x500F0001|0x500F0002|0x50030004|0x505D0003|0x505D0023|0x505D8003|0x505D8023|0x50080000|0x50080001|0x50730000|0x50730001|0xF8000000|0x48000000|0x78000000|0x88000000|0xF8000000|0x48000000|0x78000000|0x88000000|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0|0x0}
// PON_FIXTURE events: poke=0x40100024:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100028:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x4010002C:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001} poke=0x40100030:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0x1|0x1|0x1} poke=0x40100034:{0x0|0x0|0x0|0x1|0x2|0x3|0x5|0xE|0xE|0x3F800000|0x3F000000|0xBF800000|0x41200000|0x43480000|0xC3480000|0x40100100|0x28|0x1|0x805000F|0x586F0000|0x586F0000|0x50170001|0x586F0000|0x586F0000|0x586F0000|0x586F0000} poke=0x40100038:{0x0} poke=0x4010003C:{0x0} poke=0x40100040:{0x0} poke=0x40100044:{0x0} poke=0x40100048:{0x0} poke=0x4010004C:{0x0} poke=0x40100050:{0x0} poke=0x40100054:{0x0} poke=0x40100058:{0x0} poke=0x4010005C:{0x0} poke=0x40100060:{0x0} poke=0x40100064:{0x0} poke=0x40100068:{0x0} poke=0x4010006C:{0x0} poke=0x40100070:{0x0} poke=0x40100074:{0x0} poke=0x40100078:{0x0} poke=0x4010007C:{0x0} poke=0x40100080:{0x0} poke=0x40100084:{0x0} poke=0x40100088:{0x0} poke=0x4010008C:{0x0} poke=0x40100090:{0x0} poke=0x40100094:{0x0} poke=0x40100098:{0x0} poke=0x4010009C:{0x0} poke=0x40100100:0x50080000 poke=0x40100104:0x40100100 poke=0x40100108:0x0 poke=0x4010010C:0x0 poke=0x40100110:0x0 poke=0x40100114:0x0 poke=0x40100118:0x0 poke=0x4010011C:0x0 poke=0x40100120:0x0 poke=0x40100124:0x0 poke=0x40100128:0x0 poke=0x4010012C:0x0 poke=0x40100130:0x0 poke=0x40100134:0x0 poke=0x40100138:0x0 poke=0x4010013C:0x0 poke=0x40100180:{0x1|0x50080000|0x0|0x506E0000|0x50450000|0x50170000|0x10000080|0x50080000|0x506E0000} poke=0x40100184:{0x0|0x40100190|0x2} poke=0x40100188:{0x0|0x1} poke=0x4010018C:0x0 poke=0x40100190:{0x0|0x1} poke=0x40100194:0x0 poke=0x40100198:0x0 poke=0x4010019C:0x0 poke=0x401001A0:0x0 poke=0x401001A4:0x0 poke=0x401001A8:0x0 poke=0x401001AC:0x0 poke=0x401001B0:0x0 poke=0x401001B4:0x0 poke=0x401001B8:0x0 poke=0x401001BC:0x0 poke=0x4A700000:{0x80|0x80|0x4000080|0x8000080|0x1000080|0x10080|0x8080|0x81|0x0|0x10000|0x4000000|0x8000000|0x4008081} stub=0x00071193:{0x4D300000|0x4D400000|0x4D400000|0x4D300000|0x0} stub=0x00076DD4:{0x0|0x4D500000|0x4D500000} stub=0x00070144:{0x0|0x4B100000} stub=0x0006FE57:{0x0|0x4E000000} stub=0x000692AC:{0x0|0x1|0x2|0x3} out=0x000692AC:8@0:{0x4B100000|0x4B200000} out=0x000692AC:8@4:{0x4B200000|0x4B100000} out=0x000692AC:8@8:{0x4B100000|0x4B200000} stub=0x0006C064:{0xFFFFFFFF|0x0|0x2} stub=0x000694BB:{0x0|0x1} stub=0x0006D63C:{0x0|0x0|0x0|0x1} stub=0x00069537:{0x0|0x1|0x2} stub=0x0002E04A:f{1|2|0.5} stub=0x000680A4:f{0|90|-90|170|-170|200}
// PON_FIXTURE events: stub=0x000680C7:f{0|90|-90|170|300} stub=0x00027528:f{0|1|-1|3|0.5} stub=0x00023F1D:f{0|1|-1|200|-200|0} stub=0x00068D46:f{0|90|-45|200} stub=0x0006913B:f{0|0.5|-0.25|0.99} stub=0x00011030:f{0|100|1000} stub=0x00054C97:{0x0|0x4AA00000} stub=0x000CB7B3:{0x0|0x1} stub=0x0006C038:{0x0|0x4|0xFF} out=0x0006B3C7:1@0:float out=0x0006B3C7:1@4:float out=0x0006B3C7:1@8:float deref=0x0006B3C7:2:12 deref=0x000683C9:ecx:12 deref=0x00056D17:ecx:12 deref=0x000680C7:ecx:12 deref=0x00023ECD:1:12 deref=0x00023ECD:2:12 deref=0x000692AC:0:12 deref=0x00023F1D:2:4 argmask=0x00076DD4:2:0xFF execute=0x00069537
// PON_FIXTURE events: poke=0x4B40041C:0x4C100000 poke=0x4B4006D4:0x4D740000 poke=0x4B4006D8:0x4D740000 poke=0x4B400668:0x4F000100 poke=0x4B400660:0x4F000100 poke=0x4B4005D4:0x1000 poke=0x4B4005D8:0x0 poke=0x4B400680:0x0 poke=0x4B400684:0x0 poke=0x4B4005F4:0x3F800000 poke=0x4B4005B8:0x0 poke=0x4B4006EC:0x4C900000 poke=0x4B40026C:0x3F800000 poke=0x4B400234:0x0 poke=0x4B400070:0x0 poke=0x4B400074:0x0 poke=0x4B400078:0x0 poke=0x4B400214:0x42480000 poke=0x4B400218:0x0 poke=0x4B40021C:0x42480000 poke=0x4D740054:0x41000000 poke=0x4D740034:0x4D100000 poke=0x4D740060:0x4D750000 poke=0x4D740050:0x3F800000 poke=0x4D740208:0x0 poke=0x4D74020C:0x0 poke=0x4D740038:0x4D200000 poke=0x4D750008:0xF poke=0x4D75000C:0xFF4C000A poke=0x4D750010:0x0 poke=0x4D75001C:0x41200000 poke=0x4D750020:0x3F800000 poke=0x4D750024:0x41200000 out=0x000713E4:*0x4F000760:{0x4B400000|0x0}
// Dead code: action 0x0E sets the target's +0x694 to 11 just before testing it for less than 11
// (0x0007C1AA-0x0007C1BD); action 0x0A tests the old definition's phase (+0x20) for more than -10000 and
// then tests the same value for less than -10000 (0x0007E4AB-0x0007E4AE); the counter search's third pass
// (action 0x18) only sees entries whose animation has no hit frame, the second pass decided the rest
// (0x0007BC4E-0x0007BC72).
// PON_TEST: dead=0x0007C1AA-0x0007C1BD dead=0x0007E4AB-0x0007E4AE dead=0x0007BC4E-0x0007BC72
// PON_TEST: conv=thiscall this=0x4F000100 args=0x4D000000,0x40100000,{0x0|0x5|0xA|0x28|0x64},{0xFFFFFFFF|0x0|0x4|0x1E|0x27},0x4A700000 ret=void use=events seeds=16384
PON_FUNC(0x0007AF15) void __thiscall SkAI_RunEvents(SkAI* self, SkAnimInst* inst, u8* events, s32 frame, s32 prevFrame,
                                                    u32* flags) {
    if (SK_FIELD(s32, self, 0x250) < -10)
        return;
    if (g_skNoEvents_002FBE00 != 0)
        return;
    if (inst != NULL && (inst->flags64 & 1))
        return;
    if (events == NULL)
        return;
    if (self->chainNext != NULL)
        *flags |= 0x20;
    if (self->chainParent != NULL)
        *flags |= 0x40;
    if (SK_FIELD(void*, self, 0x664) != NULL)
        *flags |= 0x200;
    if (SK_FIELD(void*, self, 0x668) != NULL)
        *flags |= 0x100;
    if (SK_FIELD(void*, self, 0x674) != NULL)
        *flags |= 0x400;
    u32* ev = (u32*)events;
    s32 depth = 0;
    u32* stack[15];
    f32 moveX = 0.0f;
    f32 moveY = 0.0f;
    f32 moveZ = 0.0f;
    f32 turn = 0.0f;
    u8 skipElse = 0;
    f32 saStart = 0.0f;
    f32 saSpeed = 0.0f;
    f32 saBlend = 0.0f;
    s32 saVariant = -1;
    for (;;) {
        u32 w = *ev++;
        switch ((s32)w >> 27) {
        case -16:
            SK_FIELD(u32, inst, 0x44) &= ~(w & 0x7FFFFFF);
            *flags &= ~(w & 0x7FFFFFF);
            continue;
        case -15: {
            // Strike (0x48 bytes), while its action is the instance's current one.
            u8* p = (u8*)ev;
            ev += 0x12;
            if (!(*flags & 0x80))
                continue;
            if (SK_FIELD(u8*, inst, 0x34) + (s8)p[0] * 16 + 0x34 != SK_FIELD(u8*, inst, 0x3C))
                continue;
            SkAI_EventStrike(self, p, inst, prevFrame, frame, (s32)&self->flags5D4, (u8*)flags, &SK_FIELD(u8, self, 0x5E0));
            continue;
        }
        case -14: {
            f32 v = *(f32*)ev;
            ev++;
            if (self->m_5F0 == NULL)
                goto L_false;
            if ((x87)v > self->m_5F0((s32)(w & 0xFFFF), self, 0))
                goto L_false;
            goto L_true;
        }
        case -13: {
            f32 v = *(f32*)ev;
            ev++;
            if (self->m_5F0 == NULL)
                goto L_false;
            if (self->m_5F0((s32)(w & 0xFFFF), self, 0) >= (x87)v)
                goto L_false;
            goto L_true;
        }
        case -12:
            if ((~self->flags5D4 & w & 0x7FFFFFF) == 0)
                goto L_true;
            goto L_false;
        case -11:
            if (self->m_5F0 == NULL)
                goto L_false;
            if (Sk_EventCallback(self, w, ev) != (x87)0.0f)
                goto L_true;
            goto L_false;
        case -10:
            AnimEdError("Illegal command - What are you doing?\n");
            return;
        case -9:
            if (self->m_5F0 == NULL)
                goto L_false;
            if (Sk_EventCallback(self, w, ev) == (x87)0.0f)
                goto L_true;
            goto L_false;
        case -8: {
            // Frame window counted from the end of the animation.
            u8* def = SK_FIELD(u8*, inst, 0x38);
            if (def == NULL)
                goto L_false;
            s32 n = SK_FIELD(s16, def, 0x2E);
            s32 a = n - (s32)((w >> 13) & 0x1FFF) - 1;
            s32 b = n - (s32)(w & 0x1FFF) - 1;
            if (a < 0)
                a = 0;
            if (b < -1)
                b = -1;
            if (frame < b)
                goto L_false;
            if (prevFrame < b)
                goto L_true;
            if (frame < a)
                goto L_true;
            goto L_false;
        }
        case -7:
            if (SK_FIELD(u8*, inst, 0x38) == SK_FIELD(u8*, SK_FIELD(u8*, inst, 0x34) + (w & 0xFFFF) * 16, 0x34))
                goto L_true;
            goto L_false;
        case -6:
            if ((self->flags5D4 & w & 0x7FFFFFF) == 0)
                goto L_true;
            goto L_false;
        case -5: {
            u32 bits = w & 0x7FFFFFF;
            if (!(*flags & 0x80))
                bits &= 0xFF0D7928;
            self->flags5D4 |= bits;
            continue;
        }
        case -4: {
            u32 bits = w & 0x7FFFFFF;
            if (!(*flags & 0x80))
                bits &= 0xFF0D7928;
            self->flags5D4 &= ~bits;
            continue;
        }
        case -3:
            SK_FIELD(u32, self, 0x5E0) |= w & 0x7FFFFFF;
            continue;
        case -2:
            SK_FIELD(u32, self, 0x5E0) &= ~(w & 0x7FFFFFF);
            continue;
        case -1: {
            // Target search (a 0x2C-byte query) keeping the current target as a hint.
            if (inst != (SkAnimInst*)self->anim) {
                ev += 11;
                goto L_false;
            }
            SK_FIELD(SkAI*, self, 0x664) = NULL;
            *flags &= ~0x300u;
            SkAI* hint = SK_FIELD(SkAI*, self, 0x660);
            SK_FIELD(SkAI*, self, 0x668) = NULL;
            if (hint != NULL && self->chainParent == NULL && self->chainNext == NULL) {
                SkAI* t = SkAI_FindTarget(self, (const u8*)ev, hint);
                SK_FIELD(SkAI*, self, 0x664) = t;
                if (t != NULL) {
                    *flags |= 0x300;
                    Sk_CheckAlly(self, SK_FIELD(SkAI*, self, 0x664));
                    SK_FIELD(SkAI*, self, 0x660) = SK_FIELD(SkAI*, self, 0x664);
                    SK_FIELD(SkAI*, self, 0x668) = SK_FIELD(SkAI*, self, 0x664);
                    SK_FIELD(f32, self, 0x2AC) = 10000.0f;
                }
            }
            ev += 11;
            if (SK_FIELD(SkAI*, self, 0x668) != NULL)
                goto L_true;
            goto L_false;
        }
        case 0:
            skipElse = (u8)(~w & 1);
            goto L_endBlock;
        case 1: {
            // Frame window.
            s32 b = (s32)(w & 0x1FFF);
            s32 a = (s32)((w >> 13) & 0x1FFF);
            if (frame < b)
                goto L_false;
            if (prevFrame < b)
                goto L_true;
            if (frame < a)
                goto L_true;
            goto L_false;
        }
        case 2:
            if ((*flags & (w & 0x7FFFFFF)) == (w & 0x7FFFFFF))
                goto L_true;
            goto L_false;
        case 3:
            if ((*flags & w & 0x7FFFFFF) == 0)
                goto L_true;
            goto L_false;
        case 4:
            if ((*flags & w & 0x7FFFFFF) != 0)
                goto L_true;
            goto L_false;
        case 5:
            if ((SK_FIELD(u32, self, 0x5E0) & (w & 0x7FFFFFF)) == (w & 0x7FFFFFF))
                goto L_true;
            goto L_false;
        case 6:
            if ((SK_FIELD(u32, self, 0x5E0) & w & 0x7FFFFFF) == 0)
                goto L_true;
            goto L_false;
        case 7:
            if ((SK_FIELD(u32, self, 0x5E0) & w & 0x7FFFFFF) != 0)
                goto L_true;
            goto L_false;
        case 8: {
            // Actor state bit (64 bits at actor +0xB8).
            SkActor* actor = self->actor;
            if (actor == NULL)
                goto L_false;
            u32 bit = w & 0x7FFFFFF;
            u32 bits;
            if ((s32)bit >= 0x20) {
                bits = SK_FIELD(u32, actor, 0xBC);
                bit -= 0x20;
            } else {
                bits = SK_FIELD(u32, actor, 0xB8);
            }
            u32 mask = 1u << (bit & 31);
            if ((mask & bits) == mask)
                goto L_true;
            goto L_false;
        }
        case 9: {
            // Point search (a 0x2C-byte query) into the held object (+0x29C).
            if (inst != (SkAnimInst*)self->anim) {
                ev += 11;
                goto L_false;
            }
            u8* p = SkAI_FindPoint(self, (const u8*)ev, 0);
            ev += 11;
            SK_FIELD(u8*, self, 0x29C) = p;
            if (p != NULL)
                goto L_true;
            goto L_false;
        }
        case 10:
        case 11:
        case 12:
        case 13:
            break;
        case 14:
            SK_FIELD(u32, inst, 0x44) |= w & 0x7FFFFFF;
            *flags |= w & 0x7FFFFFF;
            continue;
        case 15: {
            // Target search without a hint.
            if (inst != (SkAnimInst*)self->anim) {
                ev += 11;
                goto L_false;
            }
            SkAI* t = SkAI_FindTarget(self, (const u8*)ev, NULL);
            SK_FIELD(SkAI*, self, 0x664) = t;
            if (t != NULL) {
                *flags |= 0x200;
                Sk_CheckAlly(self, SK_FIELD(SkAI*, self, 0x664));
                SK_FIELD(SkAI*, self, 0x660) = SK_FIELD(SkAI*, self, 0x664);
            } else {
                *flags &= ~0x200u;
            }
            ev += 11;
            if (SK_FIELD(SkAI*, self, 0x664) == NULL)
                goto L_false;
            goto L_true;
        }
        }
        // Actions.
        switch ((w >> 16) & 0x7F) {
        case 0x52:
        case 0x55:
            continue;
        case 0x6F:
            goto L_false;       // else: skip its part
        case 0x46:
            if (inst == (SkAnimInst*)self->anim && (SK_FIELD(u8, self, 0x5D5) & 1) && !(SK_FIELD(u8, self, 0x5E2) & 8))
                SkAI_EndSlowMotion(self);
            continue;
        case 0x35:
            if ((*flags & 0x4000000) && (*flags & 0x80))
                SkAI_SteerFromWall(self, Sk_Fld(*(f32*)ev), w & 0xFF);
            goto L_true;
        case 0x29:
        case 0x6D:
            goto L_true;
        case 0x61:
            if (*flags & 0x80) {
                const f32* p = (const f32*)ev;
                SkAI_StartHideInterpolate(self, Sk_Fld(p[0]), Sk_Fld(p[1]), Sk_Fld(p[2]), Sk_Fld(p[3]), w & 0xFF);
            }
            ev += 4;
            continue;
        case 0x7D:
            ev += 4;
            continue;
        case 0x48:
            SkAI_SetTurn(self, (s32)(w & 0xFFFF), Sk_Fld(*(f32*)ev));
            goto L_true;
        case 0x33: {
            // Slow motion for the camera's actor: scale and length.
            u8* vp = g_skViewport_002EEC5C;
            if (self->actor == SK_FIELD(SkActor*, vp, 0x278) && inst == (SkAnimInst*)self->anim
                && !(SK_FIELD(u8, self, 0x5F8) & 2) && (SK_FIELD(u8, self, 0x5D5) & 1)) {
                const f32* p = (const f32*)ev;
                SK_FIELD(f32, vp, 0x2B4) = p[1] * g_skFrameTime_002EECA4;
                SK_FIELD(u32, self, 0x23C) = ((const u32*)p)[2];
                SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B8) = p[0] * 3.0f;
                SK_FIELD(u32, self, 0x240) = ((const u32*)p)[0];
            }
            ev += 3;
            continue;
        }
        case 0x34: {
            u8* vp = g_skViewport_002EEC5C;
            if (self->actor == SK_FIELD(SkActor*, vp, 0x278) && inst == (SkAnimInst*)self->anim
                && !(SK_FIELD(u8, self, 0x5F8) & 2)) {
                u32 f = self->flags5D4;
                if (!(f & 0x400000) && (f & 0x100))
                    self->m_5F0(0x1D, self, (s32)ev);
            }
            ev += 3;
            continue;
        }
        case 0x2D: {
            u8* vp = g_skViewport_002EEC5C;
            if (self->actor == SK_FIELD(SkActor*, vp, 0x278) && SK_FIELD(f32, inst, 0x50) >= 0.0f
                && !(SK_FIELD(u8, self, 0x5F8) & 2)) {
                const f32* p = (const f32*)ev;
                SK_FIELD(f32, vp, 0x2B4) = p[0] * g_skFrameTime_002EECA4;
                SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B8) = p[1] * 3.0f;
            }
            ev += 2;
            continue;
        }
        case 0x2E:
            if (inst == (SkAnimInst*)self->anim) {
                SK_FIELD(u32, self, 0x23C) = ev[0];
                if (((const f32*)ev)[1] > SK_FIELD(f32, self, 0x240))
                    SK_FIELD(u32, self, 0x240) = ev[1];
            }
            ev += 2;
            continue;
        case 0x1E: {
            // Script call: its parameters (Sk_TypeCategory words) go to the callback.
            u32* args = ev;
            ev += Sk_TypeCategory(w & 0xFFFF);
            if (self->m_5F0 != NULL)
                Sk_EventCallback(self, w, args);
            *flags ^= (SK_FIELD(u32, self, 0x5D8) ^ *flags) & 0x20FE4000;
            continue;
        }
        case 0x2C:
        case 0x30: {
            // Script test: 0x2C enters when the callback returns non-zero, 0x30 when zero.
            u32* args = ev;
            ev += Sk_TypeCategory(w & 0xFFFF);
            f32 r = 0.0f;
            if (self->m_5F0 != NULL)
                r = (f32)Sk_EventCallback(self, w, args);
            *flags ^= (SK_FIELD(u32, self, 0x5D8) ^ *flags) & 0x20FE4000;
            if ((w & 0x7F0000) == 0x2C0000) {
                if (r != 0.0f)
                    goto L_true;
            } else {
                if (r == 0.0f)
                    goto L_true;
            }
            goto L_false;
        }
        case 0x1A:
            if (inst == (SkAnimInst*)self->anim) {
                SK_FIELD(SkAI*, self, 0x674) = NULL;
                *flags &= ~0x400u;
            }
            continue;
        case 0x18: {
            // Counter search: keeps the attacker (+0x674) while its attack
            // has not hit yet, else looks for AIs (state 0xC) around a point 70
            // behind... in front of the AI that attack it early in their swing.
            if (inst != (SkAnimInst*)self->anim)
                continue;
            SkAI* a = SK_FIELD(SkAI*, self, 0x674);
            bool keep = false;
            if (a != NULL && SK_FIELD(SkAI*, a, 0x668) == self) {
                u8* ai = (u8*)a->anim;
                if (ai != NULL && SK_FIELD(u8*, ai, 0x60) != NULL
                    && (f32)SK_FIELD(s16, SK_FIELD(u8*, ai, 0x60), 0xC) > SK_FIELD(f32, ai, 0x54))
                    keep = true;
            }
            if (!keep)
                SK_FIELD(SkAI*, self, 0x674) = NULL;
            const f32* m = self->matrix;
            Vec3 p;
            p.x = ((m[4] + m[0]) * 0.0f - m[8] * 70.0f) + self->pos.x;
            p.y = ((m[5] + m[1]) * 0.0f - m[9] * 70.0f) + self->pos.y;
            p.z = ((m[6] + m[2]) * 0.0f - m[10] * 70.0f) + self->pos.z;
            SkAI* wanted = NULL;
            if ((*flags & 0x4000000) && !(SK_FIELD(u8, self, 0x5E0) & 0xF))
                wanted = SK_FIELD(SkAI*, self, 0x660);
            SkAI* list[3];
            s32 n = SkAI_FindActorsInRange(self, &p, Sk_Fld(g_skCounterRange_002D079C), 0xC, -410.0f, 480.0f, 3, 0, 0, list,
                                           wanted);
            if ((*flags & 0x4000000) && wanted == NULL) {
                // Keeps those within 60 degrees of the stick direction; the
                // original tests the first entry every time.
                s32 last = n - 1;
                for (s32 i = 0; i < n; i++) {
                    SkAI* e = list[0];
                    Vec3 d;
                    d.x = e->pos.x - self->pos.x;
                    d.y = e->pos.y - self->pos.y;
                    d.z = e->pos.z - self->pos.z;
                    f32 hz = (f32)Vec3_HeadingZDegrees(&d);
                    f32 ang = (f32)((x87)hz - Vec3_HeadingXDegrees((Vec3*)self->matrix));
                    ang = ang + SK_FIELD(f32, self, 0x5E4);
                    while (ang > 180.0f)
                        ang = ang - 360.0f;
                    while (-180.0f > ang)
                        ang = ang + 360.0f;
                    if (60.0f > ang && ang > -60.0f)
                        continue;
                    for (s32 j = i; j < last; j++)
                        list[j] = list[j + 1];
                    i--;
                    n--;
                    last--;
                }
            }
            if (n != 0) {
                // Its attackers early in their swing first,
                for (s32 i = 0; i < n; i++) {
                    SkAI* e = list[i];
                    if (SK_FIELD(SkAI*, e, 0x668) != self)
                        continue;
                    u8* ei = (u8*)e->anim;
                    if (ei != NULL && SK_FIELD(u8*, ei, 0x60) != NULL && Sk_EarlyInAttack(ei)) {
                        Sk_TakeCounter(self, list[i]);
                        break;
                    }
                    list[i] = NULL;
                }
                // then anyone early in a swing,
                if (SK_FIELD(SkAI*, self, 0x674) == NULL) {
                    for (s32 i = 0; i < n; i++) {
                        SkAI* e = list[i];
                        if (e == NULL)
                            continue;
                        u8* ei = (u8*)e->anim;
                        if (ei == NULL || SK_FIELD(u8*, ei, 0x60) == NULL)
                            continue;
                        if (Sk_EarlyInAttack(ei)) {
                            Sk_TakeCounter(self, list[i]);
                            break;
                        }
                        list[i] = NULL;
                    }
                }
                // then anyone with a target and an attack that has no hit frame or is early.
                if (SK_FIELD(SkAI*, self, 0x674) == NULL) {
                    for (s32 i = 0; i < n; i++) {
                        SkAI* e = list[i];
                        if (e == NULL || SK_FIELD(SkAI*, e, 0x668) == NULL)
                            continue;
                        u8* ei = (u8*)e->anim;
                        if (ei != NULL && (SK_FIELD(u8*, ei, 0x60) == NULL || Sk_EarlyInAttack(ei))) {
                            Sk_TakeCounter(self, list[i]);
                            break;
                        }
                        list[i] = NULL;
                    }
                }
            }
            if ((*flags & 0x4000000) && 5.0f > SK_FIELD(f32, self, 0x264)) {
                SkAI* t = SK_FIELD(SkAI*, self, 0x674);
                if (t != NULL && t == SK_FIELD(SkAI*, self, 0x660))
                    SK_FIELD(SkAI*, self, 0x674) = NULL;
            }
            if (SK_FIELD(SkAI*, self, 0x674) == NULL) {
                *flags &= ~0x400u;
                continue;
            }
            *flags |= 0x400;
            SK_FIELD(SkAI*, self, 0x660) = SK_FIELD(SkAI*, self, 0x674);
            Sk_CheckAlly(self, SK_FIELD(SkAI*, self, 0x674));
            SK_FIELD(u8, self, 0x5FA) |= 4;
            continue;
        }
        case 0x64: {
            // Moves onto the last wall point (+0x328) minus an offset turned
            // to the wall (normal +0x334) over `w & 0xFF` frames, turning by
            // the angle to the wall plus `p[4]`; unless a move is running.
            if (!(0.0f > SK_FIELD(f32, self, 0x6AC)))
                goto L_skip5;
            {
                const f32* p = (const f32*)ev;
                Vec3 dir;
                dir.x = 0.0f;
                dir.y = 0.0f;
                f32 frames = (f32)(s32)(w & 0xFF);
                u32 mode = ev[3];
                dir.z = 1.0f;
                Vec3 cp;
                SkAI_CollisionPoint(self, mode, &cp, &dir);
                Vec3 off;
                off.x = p[0];
                off.y = p[1];
                off.z = p[2];
                f32 extra = p[4];
                x87 a87 = -(x87)Vec3_AngleXZDegrees(&SK_FIELD(Vec3, self, 0x334), (const Vec3*)&self->matrix[8]) + (x87)extra;
                f32 ang = (f32)a87;
                if ((x87)-180.0f > a87) {
                    do
                        ang = ang + 360.0f;
                    while (-180.0f > ang);
                }
                while (ang > 180.0f)
                    ang = ang - 360.0f;
                Vec3 n = SK_FIELD(Vec3, self, 0x334);
                n.y = 0.0f;
                Vec3_Normalize_00056D17(&n);
                f32 mnz = 0.0f - n.z;
                f32 rx = off.x * mnz - off.z * n.x;
                f32 rz = off.z * mnz + n.x * off.x;
                Vec3 t;
                t.x = SK_FIELD(f32, self, 0x328) - rx;
                t.y = SK_FIELD(f32, self, 0x32C) - off.y;
                t.z = SK_FIELD(f32, self, 0x330) - rz;
                Sk_DebugDraw_00023ECD(0xC8, &t, &cp, 0, 5.0f);
                f32 vx = t.x - cp.x;
                f32 vy = t.y - cp.y;
                f32 vz = t.z - cp.z;
                SK_FIELD(f32, self, 0x6AC) = frames;
                f32 k = 1.0f / frames;
                SK_FIELD(f32, self, 0x6B0) = k * vx;
                SK_FIELD(f32, self, 0x6B4) = vy * k;
                SK_FIELD(f32, self, 0x6B8) = vz * k;
                if (mode & 0x10000) {
                    SK_FIELD(u32, self, 0x5F8) |= 8;
                    SK_FIELD(f32, self, 0x6B4) = 0.0f;
                } else {
                    SK_FIELD(u32, self, 0x5F8) &= 0xFFFFFFF7;
                }
                SK_FIELD(f32, self, 0x6C0) = 0.0f;
                SK_FIELD(f32, self, 0x6BC) = ang / SK_FIELD(f32, self, 0x6AC);
            }
        L_skip5:
            ev += 5;
            continue;
        }
        case 0x0D: {
            // Chains member `w & 0xFF` of the chain to the target (+0x664).
            if (!(SK_FIELD(f32, inst, 0x50) >= 0.0f))
                continue;
            SkAI* c = self;
            for (u32 n = w & 0xFF; n != 0; n--) {
                c = c->chainNext;
                if (c == NULL)
                    break;
            }
            if (c != NULL)
                SkAI_Chain(c, SK_FIELD(SkAI*, self, 0x664), (u8)((w >> 15) & 1));
            if (self->chainNext != NULL)
                *flags |= 0x20;
            continue;
        }
        case 0x0E: {
            // Attaches the target (+0x664) behind this AI (or detaches it when
            // it is already in the chain).
            if (!(SK_FIELD(f32, inst, 0x50) >= 0.0f))
                continue;
            SkAI* t = SK_FIELD(SkAI*, self, 0x664);
            if (t == NULL || t->chainNext != NULL || self->chainParent != NULL)
                continue;
            SkAI* c = self->chainNext;
            if (c != NULL) {
                while (c != t) {
                    c = c->chainNext;
                    if (c == NULL)
                        break;
                }
                if (c != NULL) {
                    if (c->chainParent == self)
                        *flags &= 0xFFFFFFDF;
                    SkAI_Unchain(c->chainParent);
                    continue;
                }
            }
            SK_FIELD(u32, t, 0x5F8) |= 0x80;
            SK_FIELD(u32, self, 0x5F8) |= 0x80;
            t = SK_FIELD(SkAI*, self, 0x664);
            self->chainParent = t;
            SK_FIELD(SkAI*, self, 0x688) = t;
            if (t->chainParent != NULL) {
                SkAI* r;
                do {
                    r = SK_FIELD(SkAI*, self, 0x688)->chainParent;
                    SK_FIELD(SkAI*, self, 0x688) = r;
                } while (r->chainParent != NULL);
            }
            SK_FIELD(SkAI*, self, 0x660) = t;
            Sk_CheckAlly(self, t);
            SK_FIELD(SkAI*, self, 0x664)->chainNext = self;
            SK_FIELD(SkAI*, SK_FIELD(SkAI*, self, 0x664), 0x660) = self;
            *flags |= 0x40;
            t = SK_FIELD(SkAI*, self, 0x664);
            self->m_694 = 11;
            self->height = 1.0f;
            t->m_694 = 11;
            t = SK_FIELD(SkAI*, self, 0x664);
            {
                f32 h = 1.0f;
                if (t->m_694 < 11 && !(SK_FIELD(u8, t, 0x5F8) & 2) && t->model != NULL)
                    h = SK_FIELD(f32, t->model, 0x14);
                t->height = h;
            }
            SK_FIELD(f32, self, 0x248) = -0.1f;
            if (self->chainParent != NULL)
                SK_FIELD(f32, self->chainParent, 0x248) = -0.1f;
            continue;
        }
        case 0x50:
            SK_FIELD(u32, self, 0x35C) = ((u32*)&self->pos)[1];
            continue;
        case 0x49: {
            if (!(SK_FIELD(f32, inst, 0x50) >= 0.0f))
                continue;
            SkAI* c = self->chainNext;
            if (c == NULL)
                continue;
            for (s32 n = ((s32)w >> 10) & 7; n != 0; n--) {
                c = c->chainNext;
                if (c == NULL)
                    break;
            }
            if (c != NULL)
                SK_FIELD(u8, c, 0x5DB) |= 0x40;
            continue;
        }
        case 0x4A: {
            if (!(SK_FIELD(f32, inst, 0x50) >= 0.0f))
                continue;
            SkAI* c = self;
            for (s32 n = ((s32)w >> 10) & 7; n != 0; n--) {
                c = c->chainParent;
                if (c == NULL)
                    break;
            }
            c = SkOpaque(c);    // may be NULL here: the original reads and writes page 0 then
            if (c->chainParent != NULL)
                SK_FIELD(u8, c, 0x5DB) |= 0x40;
            continue;
        }
        case 0x4B:
            if (inst == (SkAnimInst*)self->anim && (*flags & 0x4000000))
                SK_FIELD(u32, g_skGamePointers_002EEC54, 0x1D4) = w & 0xFFFF;
            continue;
        case 0x0F: {
            // Detaches chain member `w & 0xFF`.
            if (!(SK_FIELD(f32, inst, 0x50) >= 0.0f))
                continue;
            SkAI* c = self;
            u32 n = w & 0xFF;
            bool gone = false;
            while (n != 0) {
                if (c == NULL) {
                    gone = true;
                    break;
                }
                n--;
                c = c->chainNext;
            }
            if (gone || c == NULL)
                continue;
            if (c == self)
                *flags &= 0xFFFFFFDF;
            SkAI_Unchain(c);
            continue;
        }
        case 0x10: {
            // Detaches from parent `w & 0xFF` up the chain.
            if (!(SK_FIELD(f32, inst, 0x50) >= 0.0f))
                continue;
            SkAI* c = self->chainParent;
            u32 n = w & 0xFF;
            if (c == NULL)
                continue;
            for (; n != 0; n--) {
                c = c->chainParent;
                if (c == NULL)
                    break;
            }
            if (c == NULL)
                continue;
            if (c->chainNext == self)
                *flags &= 0xFFFFFFBF;
            SkAI_Unchain(c);
            continue;
        }
        case 0x7C:
        case 0x13: {
            // Aligns chain member ((w >> 10) & 7) with this AI.
            SkAI* c = self->chainNext;
            if (c == NULL)
                goto L_skip4;
            for (s32 n = ((s32)w >> 10) & 7; n != 0; n--) {
                c = c->chainNext;
                if (c == NULL)
                    break;
            }
            if (c == NULL)
                goto L_skip4;
            if (((w >> 16) & 0x7F) == 0x7C)
                SkAI_AlignTargetWith(self, c, w, (const f32*)ev);
            else
                SkAI_AlignWith(self, c, w, (const f32*)ev);
            goto L_skip4;
        }
        case 0x14: {
            // Aligns a member of the parent's chain with this AI.
            SkAI* c = self->chainParent;
            if (c == NULL)
                goto L_skip4;
            for (s32 n = ((s32)w >> 10) & 7; n != 0; n--) {
                c = c->chainNext;
                if (c == NULL)
                    break;
            }
            if (c == NULL)
                goto L_skip4;
            SkAI_AlignWith(c, self, w, (const f32*)ev);
            goto L_skip4;
        }
        case 0x2A: {
            // Sets the action kind (motion classes 3 and 4 keep their state).
            if (!(*flags & 0x80))
                continue;
            u32 kind = w & 0xFFFF;
            u32 cur = SK_FIELD(u32, self, 0x380);
            if (g_skActionKinds_002858D0[cur].a != g_skActionKinds_002858D0[kind].a
                || g_skActionKinds_002858D0[cur].b != g_skActionKinds_002858D0[kind].b)
                SK_FIELD(f32, self, 0x324) = 10.0f;
            SK_FIELD(u32, self, 0x380) = kind;
            if (g_skActionKinds_002858D0[kind].a != 3 && g_skActionKinds_002858D0[kind].b != 3) {
                SK_FIELD(f32, self, 0x304) = 0.0f;
                SK_FIELD(Vec3, self, 0x2EC).x = 0.0f;
                SK_FIELD(Vec3, self, 0x2EC).y = 0.0f;
                SK_FIELD(Vec3, self, 0x2EC).z = 0.0f;
                SK_FIELD(Vec3, self, 0x2F8).x = 0.0f;
                SK_FIELD(Vec3, self, 0x2F8).y = 0.0f;
                SK_FIELD(Vec3, self, 0x2F8).z = 0.0f;
            }
            const SkActionKind* k = &g_skActionKinds_002858D0[SK_FIELD(u32, self, 0x380)];
            if (k->a != 4 && k->b != 4) {
                SK_FIELD(f32, self, 0x320) = 0.0f;
                SK_FIELD(Vec3, self, 0x308).x = 0.0f;
                SK_FIELD(Vec3, self, 0x308).y = 0.0f;
                SK_FIELD(Vec3, self, 0x308).z = 0.0f;
                SK_FIELD(Vec3, self, 0x314).x = 0.0f;
                SK_FIELD(Vec3, self, 0x314).y = 0.0f;
                SK_FIELD(Vec3, self, 0x314).z = 0.0f;
            }
            if (g_skActionKinds_002858D0[SK_FIELD(u32, self, 0x380)].flag != 0)
                SK_FIELD(u8, self, 0x5D5) |= 8;
            else
                SK_FIELD(u8, self, 0x5D5) &= 0xF7;
            continue;
        }
        case 0x5D: {
            // Sets (bit 15 clear: +0xB0/+0xB4, resetting the bit's timers at
            // actor +0xC8) or clears (+0xB8/+0xBC) actor state bit `w & 0x7FFF`.
            if (!(*flags & 0x80))
                continue;
            SkActor* actor = self->actor;
            if (actor == NULL)
                continue;
            u32 bit = w & 0x7FFF;
            if (w & 0x8000) {
                u32* p = &SK_FIELD(u32, actor, 0xB8);
                if ((s32)bit >= 0x20) {
                    p = &SK_FIELD(u32, actor, 0xBC);
                    bit -= 0x20;
                }
                *p &= ~(1u << (bit & 31));
            } else {
                u32* p;
                if ((s32)bit >= 0x20) {
                    p = &SK_FIELD(u32, actor, 0xB4);
                    bit -= 0x20;
                } else {
                    p = &SK_FIELD(u32, actor, 0xB0);
                    u8* timers = SK_FIELD(u8*, actor, 0xC8);
                    if (timers != NULL) {
                        SK_FIELD(f32, timers, bit * 4 + 0xB4) = 0.0f;
                        SK_FIELD(u32, SK_FIELD(u8*, self->actor, 0xC8), bit * 4 + 0x34) = 0;
                    }
                }
                *p |= 1u << (bit & 31);
            }
            continue;
        }
        case 0x7F: {
            // Tests actor state bit `w & 0xFFFF` (+0xC0/+0xC4).
            SkActor* actor = self->actor;
            if (actor == NULL)
                goto L_false;
            u32 bit = w & 0xFFFF;
            u32 bits;
            if ((s32)bit >= 0x20) {
                bits = SK_FIELD(u32, actor, 0xC4);
                bit -= 0x20;
            } else {
                bits = SK_FIELD(u32, actor, 0xC0);
            }
            u32 mask = 1u << (bit & 31);
            if ((mask & bits) == mask)
                goto L_true;
            goto L_false;
        }
        case 0x38: {
            // Steering by the stick (+0x5E4 / +0x5E0): a step of `p[1]` (less
            // when backing off), not backwards for `p[0] >= 0`, turned by `p[0]`.
            if (!(*flags & 0x80) || !(SK_FIELD(u8, self, 0x5D5) & 8))
                goto L_skip3;
            if ((w & 1)
                && (g_skActionKinds_002858D0[SK_FIELD(u32, self, 0x380)].m_01[0] == 0 || SK_FIELD(f32, self, 0x230) == 0.0f))
                goto L_skip3;
            {
                f32 a = ((const f32*)ev)[0];
                f32 s = ((const f32*)ev)[1];
                ev += 3;
                u32 f = SK_FIELD(u32, self, 0x5E0);
                if (!(f & 0xF))
                    continue;
                Vec3 v;
                v.x = 0.0f;
                v.y = 0.0f;
                if (f & 0x40)
                    v.z = 0.0f - s;
                else if (f & 0x80)
                    v.z = s * -0.66f;
                else
                    v.z = s * -0.33f;
                Vec3_RotateYApprox(&v, SK_FIELD(f32, self, 0x5E4) - a);
                if (a >= 0.0f && 0.0f > v.z)
                    v.z = 0.0f;
                Vec3_RotateYApprox(&v, Sk_Fld(a));
                SkAI_MoveLocal(self, Sk_Fld(v.x), Sk_Fld(v.z));
            }
            continue;
        }
        case 0x2B:
            if (!(*flags & 0x80))
                goto L_skip3;
            SK_FIELD(f32, self, 0x304) = (f32)(s32)(w & 0xFFFF);
            SK_FIELD(u32, self, 0x2EC) = ev[0];
            SK_FIELD(u32, self, 0x2F0) = ev[1];
            SK_FIELD(u32, self, 0x2F4) = ev[2];
            goto L_skip3;
        case 0x2F:
            if (!(*flags & 0x80))
                goto L_skip3;
            SK_FIELD(f32, self, 0x320) = (f32)(s32)(w & 0xFFFF);
            SK_FIELD(u32, self, 0x308) = ev[0];
            SK_FIELD(u32, self, 0x30C) = ev[1];
            SK_FIELD(u32, self, 0x310) = ev[2];
            goto L_skip3;
        case 0x54:
            // Velocity in the AI's frame (x, z).
            if (*flags & 0x80) {
                f32 x = ((const f32*)ev)[0];
                f32 z = ((const f32*)ev)[1];
                const f32* m = self->matrix;
                SK_FIELD(f32, self, 0x208) = (m[8] * z + x * m[0]) + m[4] * 0.0f;
                SK_FIELD(f32, self, 0x210) = (m[10] * z + m[2] * x) + m[6] * 0.0f;
            }
            ev += 2;
            continue;
        case 0x51:
            if (*flags & 0x80)
                SK_FIELD(u32, self, 0x20C) = ev[0];
            goto L_true;
        case 0x57:
            if (*flags & 0x80)
                SK_FIELD(f32, self, 0x230) = ((const f32*)ev)[0] * 0.69999999f;
            goto L_true;
        case 0x72:
            if ((*flags & 0x80) && self->chainNext != NULL)
                SK_FIELD(f32, self->chainNext, 0x230) = ((const f32*)ev)[0] * 0.69999999f;
            goto L_true;
        case 0x53: {
            // Adds a velocity (x, z per frame, scaled to the frame time) in the AI's frame.
            if (*flags & 0x80) {
                const f32* p = (const f32*)ev;
                f32* ft = &SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0);
                f32 sx = (f32)((x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)*ft * (x87)p[0]);
                f32 sz = (f32)((x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)p[1] * (x87)*ft);
                const f32* m = self->matrix;
                f32 vx = (m[8] * sz + m[0] * sx) + m[4] * 0.0f;
                f32 vy = ((m[1] * sx + m[9] * sz) + m[5] * 0.0f) + SK_FIELD(f32, self, 0x20C);
                f32 vz = ((m[2] * sx + m[10] * sz) + m[6] * 0.0f) + SK_FIELD(f32, self, 0x210);
                SK_FIELD(f32, self, 0x208) = SK_FIELD(f32, self, 0x208) + vx;
                SK_FIELD(f32, self, 0x20C) = vy;
                SK_FIELD(f32, self, 0x210) = vz;
            }
            ev += 2;
            continue;
        }
        case 0x47:
            if (*flags & 0x80)
                SK_FIELD(f32, self, 0x20C) = (f32)((x87)((SkWsAI*)self)->ChainMax238_0002E04A()
                                                       * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0)
                                                       * (x87)((const f32*)ev)[0]
                                                   + (x87)SK_FIELD(f32, self, 0x20C));
            goto L_true;
        case 0x74: {
            // Turns by the callback's angle (event 0x26) over `p[0]` frames
            // (or the running move's).
            if (*flags & 0x80) {
                f32 res = 0.0f;
                res = (f32)self->m_5F0(0x26, self, (s32)&res);
                if (0.0f >= SK_FIELD(f32, self, 0x6AC)) {
                    SK_FIELD(u32, self, 0x5F8) |= 8;
                    SK_FIELD(f32, self, 0x6B0) = 0.0f;
                    SK_FIELD(f32, self, 0x6B4) = 0.0f;
                    SK_FIELD(f32, self, 0x6B8) = 0.0f;
                    SK_FIELD(f32, self, 0x6AC) = (f32)(s32)ev[0];
                }
                SK_FIELD(f32, self, 0x6BC) = 0.0f;
                f32 r = res;
                if (r > 180.0f)
                    r = r - 360.0f;
                if (-180.0f > r)
                    r = r + 360.0f;
                SK_FIELD(f32, self, 0x6C0) = r / SK_FIELD(f32, self, 0x6AC);
            }
            ev += 2;
            continue;
        }
        case 0x56:
        case 0x5A:
        case 0x5B: {
            // Turns over `p[0]` frames (or the running move's) by `p[1]` plus
            // the angle to the velocity (0x56), the held object (0x5A) or
            // the target (0x5B).
            u32 op = (w >> 16) & 0x7F;
            if (op == 0x5A && SK_FIELD(u8*, self, 0x29C) == NULL)
                goto L_skip2;
            if (op == 0x5B && SK_FIELD(SkAI*, self, 0x664) == NULL)
                goto L_skip2;
            if (!(*flags & 0x80))
                goto L_skip2;
            {
                f32 extra = ((const f32*)ev)[1];
                if (0.0f >= SK_FIELD(f32, self, 0x6AC)) {
                    SK_FIELD(u32, self, 0x5F8) |= 8;
                    SK_FIELD(f32, self, 0x6B0) = 0.0f;
                    SK_FIELD(f32, self, 0x6B4) = 0.0f;
                    SK_FIELD(f32, self, 0x6B8) = 0.0f;
                    SK_FIELD(f32, self, 0x6BC) = 0.0f;
                    SK_FIELD(f32, self, 0x6C0) = 0.0f;
                    SK_FIELD(f32, self, 0x6AC) = (f32)(s32)ev[0];
                }
                f32 r;
                if (op == 0x56) {
                    f32 hx = (f32)Vec3_HeadingXDegrees((Vec3*)self->matrix);
                    r = (f32)(((x87)hx - Vec3_HeadingZDegrees(&SK_FIELD(Vec3, self, 0x208))) + (x87)extra);
                } else {
                    const Vec3* to = op == 0x5A ? &SK_FIELD(Vec3, SK_FIELD(u8*, self, 0x29C), 0x38)
                                                : &SK_FIELD(SkAI*, self, 0x664)->pos;
                    Vec3 d;
                    d.x = to->x - self->pos.x;
                    d.y = to->y - self->pos.y;
                    d.z = to->z - self->pos.z;
                    f32 hz = (f32)Vec3_HeadingZDegrees(&d);
                    r = (f32)((Vec3_HeadingXDegrees((Vec3*)self->matrix) - (x87)hz) + (x87)extra);
                }
                if (r > 180.0f)
                    r = r - 360.0f;
                if (-180.0f > r)
                    r = r + 360.0f;
                SK_FIELD(f32, self, 0x6C0) = r / SK_FIELD(f32, self, 0x6AC) + SK_FIELD(f32, self, 0x6C0);
            }
            goto L_skip2;
        }
        case 0x58:
        case 0x59: {
            // Stores a point given in the AI's frame (0x58: turned by the
            // stick direction first) as world coordinates in +0x1FC.
            if (!(*flags & 0x80))
                goto L_skip3;
            Vec3* p = &SK_FIELD(Vec3, self, 0x1FC);
            ((u32*)p)[0] = ev[0];
            ((u32*)p)[1] = ev[1];
            ((u32*)p)[2] = ev[2];
            const f32* m = self->matrix;
            f32 x, y, z;
            if (((w >> 16) & 0x7F) == 0x58) {
                Vec3_RotateYApprox(p, Sk_Fld(SK_FIELD(f32, self, 0x5E4)));
                x = ((m[8] * p->z + m[4] * p->y) + p->x * m[0]) + self->pos.x;
                y = ((m[9] * p->z + m[1] * p->x) + m[5] * p->y) + self->pos.y;
                z = ((m[10] * p->z + m[2] * p->x) + m[6] * p->y) + self->pos.z;
            } else {
                x = ((m[4] * p->y + m[8] * p->z) + m[0] * p->x) + self->pos.x;
                y = ((m[1] * p->x + m[5] * p->y) + m[9] * p->z) + self->pos.y;
                z = ((m[2] * p->x + m[6] * p->y) + m[10] * p->z) + self->pos.z;
            }
            p->z = z;
            p->x = x;
            p->y = y;
            goto L_skip3;
        }
        case 0x26:
            SK_FIELD(u32, inst, 0x218) = ev[0];
            goto L_true;
        case 0x5E:
            SK_FIELD(u32, inst, 0x220) = ev[0];
            goto L_true;
        case 0x36:
            SK_FIELD(u32, inst, 0x21C) = ev[0];
            goto L_true;
        case 0x27: {
            f32 v = ((const f32*)ev)[0];
            ev++;
            if (v > SK_FIELD(f32, self, 0x6C4))
                SK_FIELD(f32, self, 0x6C4) = v;
            continue;
        }
        case 0x28: {
            // Speeds the animation up by the stick amount (+0x5E4 * p[0]).
            f32 s = SK_FIELD(f32, self, 0x5E4) * ((const f32*)ev)[0];
            ev++;
            if (0.0f > s)
                s = 0.0f - s;
            x87 cm = ((SkWsAI*)self)->ChainMax238_0002E04A();
            SK_FIELD(f32, inst, 0x5C) = (f32)(((x87)s - (x87)1.0f) * cm * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0)
                                                  * (x87)SK_FIELD(f32, inst, 0x40)
                                              + (x87)SK_FIELD(f32, inst, 0x5C));
            continue;
        }
        case 0x37: {
            // Frame sync: with flags bit 0x10000 speeds the animation up to
            // reach frame `p[1]`; else (at most 1200 frames) eases into the
            // window [p[0], p[1]] when the callback (event 0x2B) agrees.
            f32 a = (f32)(s32)ev[0];
            ev++;
            f32 b = (f32)(s32)ev[0];
            ev++;
            if (*flags & 0x10000) {
                f32 fr = (f32)frame;
                if (!(b > fr))
                    continue;
                if (SK_FIELD(u8*, inst, 0x38) == NULL)
                    continue;
                x87 cm = ((SkWsAI*)self)->ChainMax238_0002E04A();
                SK_FIELD(f32, inst, 0x5C) = (f32)(((x87)b - (x87)fr) * (x87)0.2f * cm
                                                      * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0)
                                                  + (x87)SK_FIELD(f32, inst, 0x5C));
                continue;
            }
            SK_FIELD(f32, self, 0x860) = SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0) + SK_FIELD(f32, self, 0x860);
            if (SK_FIELD(f32, self, 0x860) > 1200.0f)
                continue;
            {
                x87 t = (x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0);
                t = t * (x87)SK_FIELD(f32, inst, 0x40);
                f32 h = (b - a) * 0.5f;
                f32 mid = b - h;
                f32 nf = (f32)(t + (x87)frame);
                if (nf > mid && self->m_5F0 != NULL) {
                    f32 q[7];
                    q[0] = 0.0f;
                    q[1] = 0.0f;
                    q[3] = 0.0f;
                    q[4] = -80.0f;
                    q[2] = 20.0f;
                    q[5] = 40.0f;
                    ((s32*)q)[6] = 0x20;
                    if (self->m_5F0(0x2B, self, (s32)q) == (x87)0.0f) {
                        x87 cm = ((SkWsAI*)self)->ChainMax238_0002E04A();
                        SK_FIELD(f32, inst, 0x5C) = (f32)(((((x87)b - (x87)nf) / (x87)h - (x87)1.0f) * (x87)0.97000003f) * cm
                                                              * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0)
                                                              * (x87)SK_FIELD(f32, inst, 0x40)
                                                          + (x87)SK_FIELD(f32, inst, 0x5C));
                    }
                }
            }
            if (*flags & 0x8000)
                SK_FIELD(f32, inst, 0x5C) = SK_FIELD(f32, inst, 0x5C) + 0.1f;
            continue;
        }
        case 0x65:
            SK_FIELD(u32, inst, 0x28) = ev[0];
            goto L_true;
        case 0x71: {
            f32 v = ((const f32*)ev)[0];
            ev++;
            SK_FIELD(f32, inst, 0x5C) = (f32)((x87)((SkWsAI*)self)->ChainMax238_0002E04A()
                                                  * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0)
                                                  * (x87)SK_FIELD(f32, inst, 0x40) * (x87)v
                                              + (x87)SK_FIELD(f32, inst, 0x5C));
            continue;
        }
        case 0x09: {
            // Speed change inside the enclosing frame window (the test two
            // words back), ramped over its first and last 6 frames.
            f32 v = ((const f32*)ev)[0];
            u32 cond = ev[-3];
            ev++;
            s32 b = (s32)(cond & 0x1FFF);
            s32 a = ((s32)cond >> 13) & 0x1FFF;
            if (b > 0xFFF)
                b -= 0x2000;
            if ((f32)(b + 6) > SK_FIELD(f32, inst, 0x54))
                v = (SK_FIELD(f32, inst, 0x54) - (f32)b) * v * 0.16666667f;
            if (SK_FIELD(f32, inst, 0x54) > (f32)(a - 6))
                v = ((f32)a - SK_FIELD(f32, inst, 0x54)) * v * 0.16666667f;
            SK_FIELD(f32, inst, 0x5C) = (f32)((x87)((SkWsAI*)self)->ChainMax238_0002E04A()
                                                  * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0)
                                                  * (x87)SK_FIELD(f32, inst, 0x40) * (x87)v
                                              + (x87)SK_FIELD(f32, inst, 0x5C));
            continue;
        }
        case 0x21: {
            // Skips ahead to frame `w & 0xFFF` (root motion committed around the jump).
            f32 f = (f32)(s32)(w & 0xFFF);
            if (!(f > SK_FIELD(f32, inst, 0x54)))
                continue;
            SkAnimInst_CommitRootMotion(inst, 0);
            SK_FIELD(f32, inst, 0x54) = f;
            SkAnimInst_CommitRootMotion(inst, 1);
            frame = (s32)SK_FIELD(f32, inst, 0x54);
            prevFrame = frame - 1;
            SK_FIELD(f32, inst, 0x58) = SK_FIELD(f32, inst, 0x54) - 1.0f;
            u8* def = SK_FIELD(u8*, inst, 0x38);
            if (def == NULL)
                continue;
            s16 k = SK_FIELD(s16, def, 0x28);
            if (k < 0)
                continue;
            if (SK_FIELD(f32, inst, 0x54) >= (f32)k)
                SK_FIELD(u32, inst, 0x214) = SK_FIELD(u32, def, 8);
            continue;
        }
        case 0x66:
            SK_FIELD(f32, inst, 8) = 1.0f / (f32)(s32)(w & 0xFF);
            continue;
        case 0x67:
            SK_FIELD(f32, inst, 8) = -1.0f / (f32)(s32)(w & 0xFF);
            continue;
        case 0x6A:
            SK_FIELD(f32, inst, 0x10) = -1.0f / (f32)(s32)(w & 0xFF);
            continue;
        case 0x69:
            SK_FIELD(f32, inst, 0xC) = 1.0f;
            SK_FIELD(f32, inst, 0x10) = 0.0f;
            continue;
        case 0x78:
            SK_FIELD(f32, inst, 0x18) = 1.0f / (f32)(s32)(w & 0xFF);
            continue;
        case 0x79:
            SK_FIELD(f32, inst, 0x18) = -1.0f / (f32)(s32)(w & 0xFF);
            continue;
        case 0x7B:
            SK_FIELD(f32, inst, 0x20) = -1.0f / (f32)(s32)(w & 0xFF);
            continue;
        case 0x7A:
            SK_FIELD(f32, inst, 0x1C) = 1.0f;
            SK_FIELD(f32, inst, 0x20) = 0.0f;
            continue;
        case 0x31: {
            // Sets the frame to `w & 0xFFF`.
            f32 f = (f32)(s32)(w & 0xFFF);
            frame = (s32)f;
            prevFrame = frame - 1;
            u8* def = SK_FIELD(u8*, inst, 0x38);
            SK_FIELD(f32, inst, 0x54) = f;
            SK_FIELD(f32, inst, 0x58) = f - 1.0f;
            if (def == NULL)
                continue;
            s16 k = SK_FIELD(s16, def, 0x28);
            if (k < 0)
                continue;
            if (f >= (f32)k)
                SK_FIELD(u32, inst, 0x214) = SK_FIELD(u32, def, 8);
            continue;
        }
        case 0x6C:
            if (inst != NULL)
                SK_FIELD(u8, inst, 0x47) &= 0xEF;
            continue;
        case 0x6B:
            if (inst != NULL)
                SK_FIELD(u8, inst, 0x47) |= 0x10;
            continue;
        case 0x4E:
            if (inst != NULL)
                SK_FIELD(u8, inst, 0x47) &= 0x7F;
            continue;
        case 0x4D:
            if (inst != NULL) {
                SK_FIELD(u8, inst, 0x47) |= 0x80;
                SK_FIELD(f32, self, 0x2C0) = (f32)(s32)(w & 0xFFFF);
            }
            continue;
        case 0x4F: {
            // Game flags (game pointers +0x1E0) and the counter +0x1F8.
            SkGamePointers* gp = g_skGamePointers_002EEC54;
            switch (w & 0xFF) {
            case 0:
                if (gp != NULL && (SK_FIELD(u32, gp, 0x1E0) & 4))
                    SK_FIELD(u32, gp, 0x1E0) |= 4;
                break;
            case 1:
                if (SkOpaque(gp) != NULL && (SK_FIELD(u32, gp, 0x1E0) & 2)) {
                    SK_FIELD(u32, gp, 0x1E0) |= 2;
                    gp = g_skGamePointers_002EEC54;
                }
                SK_FIELD(s32, gp, 0x1F8)++;
                break;
            case 3:
                if (gp != NULL && (SK_FIELD(u32, gp, 0x1E0) & 0x80000))
                    SK_FIELD(u32, gp, 0x1E0) |= 0x80000;
                break;
            }
            continue;
        }
        case 0x1C: {
            // Counter timing against the attacker (+0x674, else +0x660):
            // adjusts this animation's speed (+0x5C) so its frame `w & 0xFFFF`
            // meets the attacker's hit frame, turning towards it; past the
            // window marks the animation (+0x44 bit 8, flags 8).
            u32 fl = *flags;
            if (!(fl & 0x80) || (fl & 0x1000000))
                continue;
            SkAI* a = SK_FIELD(SkAI*, self, 0x674);
            if (a == NULL) {
                a = SK_FIELD(SkAI*, self, 0x660);
                SK_FIELD(SkAI*, self, 0x674) = a;
                if (a == NULL)
                    continue;
            }
            u8* ai = (u8*)a->anim;
            if (ai == NULL || SK_FIELD(u8*, ai, 0x60) == NULL)
                continue;
            u8* my = (u8*)self->anim;
            s32 target = (s32)(w & 0xFFFF) - 1;
            if (SK_FIELD(u32, my, 0x44) & 8)
                continue;
            if (!(SK_FIELD(f32, self, 0x67C) > SK_FIELD(f32, ai, 0x54)) && SK_FIELD(u32, ai, 0x34) == SK_FIELD(u32, self, 0x678)) {
                ai = (u8*)a->anim;
                f32 r = ((f32)SK_FIELD(s16, SK_FIELD(u8*, ai, 0x60), 0xC) - SK_FIELD(f32, ai, 0x54))
                        / (SK_FIELD(f32, ai, 0x54) - SK_FIELD(f32, self, 0x67C));
                if (!SkAI_IsLinkedTo(self, a))
                    r = r - 1.0f;
                ai = (u8*)a->anim;
                if (!(SK_FIELD(f32, ai, 0x54) > (f32)SK_FIELD(s16, SK_FIELD(u8*, ai, 0x60), 8))) {
                    if ((f32)SK_FIELD(s16, SK_FIELD(u8*, ai, 0x60), 0xC) > SK_FIELD(f32, ai, 0x54)) {
                        if (0.0f >= r) {
                            x87 cm = ((SkWsAI*)self)->ChainMax238_0002E04A();
                            SK_FIELD(f32, inst, 0x5C) = (f32)-(cm * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0)
                                                               * (x87)SK_FIELD(f32, inst, 0x40));
                        } else {
                            x87 cm = ((SkWsAI*)self)->ChainMax238_0002E04A();
                            x87 v = -(cm * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0) * (x87)SK_FIELD(f32, inst, 0x40));
                            f32 vf = (f32)v;
                            SK_FIELD(f32, inst, 0x5C) = vf;
                            if (1.0f > r)
                                r = 1.0f;
                            SK_FIELD(f32, inst, 0x5C) = ((f32)target - SK_FIELD(f32, inst, 0x54)) / r + vf;
                        }
                    }
                    s32 st = self->m_694;
                    SkAI* t = SK_FIELD(SkAI*, self, 0x674);
                    SK_FIELD(u32, self, 0x67C) = SK_FIELD(u32, t->anim, 0x54);
                    if (st < 11)
                        SkAI_TurnTowardsLimited(self, &t->pos, 0.0f, 0, 0, 0);
                    continue;
                }
            }
            SK_FIELD(u32, my, 0x44) |= 8;
            *flags |= 8;
            continue;
        }
        case 0x01: {
            // Loops the animation (only on flags bit 1 with `w & 1`) and its events.
            if ((w & 1) && !(*flags & 1))
                continue;
            f32 over = SK_FIELD(f32, inst, 0x54) - (f32)((s32)SK_FIELD(s16, SK_FIELD(u8*, inst, 0x38), 0x2E) - 1);
            SkAnimInst_Restart(inst, -2);
            SK_FIELD(f32, inst, 0x54) = over;
            SK_FIELD(f32, inst, 0x58) = -1.0f;
            prevFrame = -1;
            *flags &= ~1u;
            frame = (s32)over;
            if (*flags & 0x80)
                SkAI_PrepareAction(self, inst, 1);
            ev = SK_FIELD(u32*, SK_FIELD(u8*, inst, 0x34), 0x30);
            depth = 0;
            continue;
        }
        case 0x1B: {
            u32 text = ev[0];
            ev++;
            AnimEdError("%s\n", (const char*)text);
            continue;
        }
        case 0x43:
        case 0x5F: {
            // Hit effect `w & 0xFFFF` at point `kind` (+0x754, 12 bytes each;
            // 0xE: the lower foot) on the ground height (+0x35C).
            u32 kind = 0;
            if ((w & 0x7F0000) == 0x430000) {
                kind = ev[0];
                ev++;
            }
            u32 id = w & 0xFFFF;
            if (id == 0)
                continue;
            if (kind == 0xE)
                kind = SK_FIELD(f32, self, 0x7F4) > SK_FIELD(f32, self, 0x7E8) ? 0xC : 0xD;
            if (SK_FIELD(u8, self, 0x5F8) & 2)
                continue;
            const f32* pt = &SK_FIELD(f32, self, 0x754 + kind * 12);
            Sk_PlayHitEffects_0002CD9D(id, Sk_Fld(pt[0]), Sk_Fld(SK_FIELD(f32, self, 0x35C)), Sk_Fld(pt[2]), self, self->actor,
                                       inst);
            continue;
        }
        case 0x63: {
            // Plays sound `w` on the actor (position, distance multiplier +0x4E4)
            // and records it in the sound slots.
            if (SK_FIELD(u8, self, 0x5F8) & 2)
                continue;
            SkNP3_Ensure_00022E10();
            SkNP3* np = g_skNP3_002EA6D8;
            s32 handle = -1;
            if (np->Play_000CB7B3((u16)w, 1, (void*)&Sk_SoundEvent, self, inst, &handle) != 1)
                continue;
            SkActor* actor = self->actor;
            np->SetPosition_000CAF7C(handle, 1, Sk_Fld(SK_FIELD(f32, actor, 0xCC)), Sk_Fld(SK_FIELD(f32, actor, 0xD0)),
                                     Sk_Fld(SK_FIELD(f32, actor, 0xD4)));
            np->SetMinMaxDistanceMultiplier_000CB0B7(handle, 1, Sk_Fld(SK_FIELD(f32, self->actor, 0x4E4)));
            SkAI_AddSound(self, handle, 1);
            continue;
        }
        case 0x22:
            if (!(SK_FIELD(u8, self, 0x5F8) & 2))
                Sk_PlayWeaponSound_0002D0DD(w & 0xFFFF, Sk_Fld(self->pos.x), Sk_Fld(self->pos.y), Sk_Fld(self->pos.z), self,
                                            self->actor, inst);
            continue;
        case 0x02:
            // Stops the animation and ends the program (no moves applied).
            if ((w & 1) && !(*flags & 1))
                continue;
            SkAI_StopAnim(self, inst);
            return;
        case 0x03: {
            if (*flags & 0x80)
                continue;
            f32 v = -1.0f / (f32)(s32)(w & 0xFFFF);
            if (SK_FIELD(f32, inst, 0x50) > v)
                SK_FIELD(f32, inst, 0x50) = v;
            continue;
        }
        case 0x39:
        case 0x5C: {
            // Stun for `w & 0xFFFF` frames (0x5C: more), with the stun rim.
            u8 was = self->stunTime > 0.0f;
            f32 t = (f32)(s32)(w & 0xFFFF);
            if (((w >> 16) & 0x7F) == 0x5C)
                t = t + self->stunTime;
            self->stunTime = t;
            if (t == 0.0f)
                continue;
            if (!was)
                g_skRimRunTime_0030F7B4.AddActorRim_0012CC6A(0x70F03909, self->actor, -1);
            SK_FIELD(u8, self, 0x5D5) |= 4;
            continue;
        }
        case 0x3A: {
            u8 was = SK_FIELD(f32, self, 0x2B4) > 0.0f;
            SK_FIELD(f32, self, 0x2B4) = (f32)(s32)(w & 0xFFFF);
            if (self->actor->IsPlayer_000AF083() && !was && SK_FIELD(f32, self, 0x2B4) > 0.0f)
                g_skRimRunTime_0030F7B4.AddActorRim_0012CC6A(0x70F03909, self->actor, -1);
            if (SK_FIELD(s32, g_skDebugSettings_002EF594, 0x314) == 3)
                SK_FIELD(f32, self, 0x2B4) = SK_FIELD(f32, self, 0x2B4) * 0.33333334f;
            continue;
        }
        case 0x04:
            if ((*flags & 0x80) && !(self->flags5D4 & 4)) {
                SK_FIELD(u32, self, 0x738) = w & 0xFF;
                u32 bits = ((((w >> 13) & 1) << 1 | ((w >> 14) & 1)) << 1 | ((w >> 15) & 1)) << 4;
                SK_FIELD(u32, self, 0x5F8) = bits | (SK_FIELD(u32, self, 0x5F8) & 0xFFFFFF8F);
            }
            continue;
        case 0x05: {
            f32 v = ((const f32*)ev)[0];
            ev++;
            turn = (f32)((x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0)
                             * (x87)v
                         + (x87)turn);
            continue;
        }
        case 0x15: {
            // Turns (at `p[0] * 0.7`, at most 7 degrees a frame) towards the
            // target (+0x660, state bit 4), the callback's angle (event 0x26,
            // state bit 0x80000) or the stick (+0x5E4); with bit 0x80000 the
            // strafe angle (+0x65C) follows, else it decays.
            if (!(*flags & 0x80))
                goto L_true;
            f32 rate = ((const f32*)ev)[0] * 0.69999999f;
            ev++;
            u32 f = self->flags5D4;
            s32 tmp = 0;
            f32 strafe = 0.0f;
            f32 a;
            if ((f & 4) && SK_FIELD(SkAI*, self, 0x660) != NULL) {
                Vec3 tp = SK_FIELD(SkAI*, self, 0x660)->pos;
                f32 dx = (f32)((x87)tp.x - (x87)self->pos.x);
                f32 dz = tp.z - self->pos.z;
                f32 h = (f32)-(Atan2_00027528(dx, 0.0f - dz) * (x87)57.2957763671875f);
                a = (f32)((x87)h - Vec3_HeadingXDegrees((Vec3*)self->matrix));
            } else if (f & 0x80000) {
                a = (f32)-self->m_5F0(0x26, self, (s32)&tmp);
            } else {
                a = 0.0f - SK_FIELD(f32, self, 0x5E4);
            }
            while (-180.0f > a)
                a = a + 360.0f;
            while (a > 180.0f)
                a = a - 360.0f;
            f32 c = Sk_LimitTurn(a * rate);
            f32 ft = g_skFrameTime_002EECA4;
            turn = c * ft + turn;
            if (SK_FIELD(u8, self, 0x5D6) & 8) {
                strafe = ((SK_FIELD(f32, SK_FIELD(u8*, inst, 0x34), 0x20) + SK_FIELD(f32, self, 0x65C)) - SK_FIELD(f32, self, 0x5E4)) + c;
                while (-180.0f > strafe)
                    strafe = strafe + 360.0f;
                while (strafe > 180.0f)
                    strafe = strafe - 360.0f;
            } else {
                Sk_DecayStrafe(self, ft);
                ft = g_skFrameTime_002EECA4;
            }
            SK_FIELD(f32, self, 0x65C) = SK_FIELD(f32, self, 0x65C) - Sk_LimitTurn(strafe * rate) * ft;
            continue;
        }
        case 0x60: {
            // Turns by the stick at `p[0] * 0.7` (not limited); the strafe angle decays.
            if (!(*flags & 0x80))
                goto L_true;
            f32 rate = ((const f32*)ev)[0] * 0.69999999f;
            ev++;
            f32 a = 0.0f - SK_FIELD(f32, self, 0x5E4);
            while (-180.0f > a)
                a = a + 360.0f;
            while (a > 180.0f)
                a = a - 360.0f;
            f32 ft = g_skFrameTime_002EECA4;
            turn = a * rate * ft + turn;
            Sk_DecayStrafe(self, ft);
            continue;
        }
        case 0x0B: {
            // Moves (x, z per frame) in the frame of the animation's action (+0x34 -> +0x20 yaw).
            if (!(*flags & 0x80))
                goto L_skip2;
            f32* ft = &SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0);
            Vec3 v;
            v.x = (f32)((x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)*ft * (x87)((const f32*)ev)[0]);
            ev++;
            v.y = 0.0f;
            v.z = (f32)((x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)*ft * (x87)((const f32*)ev)[0]);
            ev++;
            u8* a = (u8*)self->anim;
            if (a != NULL)
                Vec3_RotateYApprox(&v, Sk_Fld(SK_FIELD(f32, SK_FIELD(u8*, a, 0x34), 0x20)));
            moveX = v.x + moveX;
            moveZ = v.z + moveZ;
            continue;
        }
        case 0x62: {
            // Moves backwards `p[0]` per frame relative to the stick and strafe angles.
            if (!(*flags & 0x80))
                goto L_true;
            f32 s = ((const f32*)ev)[0];
            ev++;
            Vec3 v;
            v.x = 0.0f;
            v.y = 0.0f;
            x87 t = (x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0);
            f32 ang = SK_FIELD(f32, self, 0x5E4) - SK_FIELD(f32, self, 0x65C);
            v.z = (f32)-(t * (x87)s);
            Vec3_RotateYApprox(&v, ang);
            moveZ = (f32)((x87)v.z + (x87)moveZ);
            moveX = v.x + moveX;
            continue;
        }
        case 0x0C:
            if (*flags & 0x80)
                moveY = (f32)((x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)self->height
                                  * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0) * (x87)((const f32*)ev)[0]
                              + (x87)moveY);
            goto L_true;
        case 0x20: {
            // Starts variant `(w >> 11) & 0x1F` of the instance's action, or a
            // random one by weight (0xF000; 0xF800: not the current one),
            // cross-fading over the action's blend time plus `(w & 0x7FF) - 0x3FF`.
            if (!(SK_FIELD(f32, inst, 0x50) >= 0.0f))
                continue;
            u32 sel = w & 0xF800;
            s32 bias = (s32)(w & 0x7FF) - 0x3FF;
            u8 notSame = 0;
            s32 idx;
            if (sel == 0xF800 || sel == 0xF000) {
                if (sel == 0xF800)
                    notSame = 1;
                if (SK_FIELD(u8*, inst, 0x34) == NULL)
                    continue;
                s32 r = rand() & 0x7FFF;
                u8* act = SK_FIELD(u8*, inst, 0x34);
                s32 i = 0;
                if (SK_FIELD(s8, act, 0x27) > 0) {
                    u32* p = &SK_FIELD(u32, act, 0x38);
                    do {
                        u32 e = *p;
                        if (e & 0xF0000000) {
                            if ((s32)e < 0 && (SK_FIELD(u8, self, 0x5E2) & 8))
                                break;
                            if ((e & 0x40000000) && !(SK_FIELD(u8, self, 0x5E2) & 8))
                                break;
                        } else if (r <= (s32)(e & 0xFFFFFFF)) {
                            break;
                        }
                        p += 4;
                        i++;
                    } while (i < SK_FIELD(s8, SK_FIELD(u8*, inst, 0x34), 0x27));
                }
                if (i >= SK_FIELD(s8, act, 0x27))
                    continue;
                if (SK_FIELD(u8*, inst, 0x38) == SK_FIELD(u8*, act + i * 16, 0x34) && notSame)
                    continue;
                idx = i;
            } else {
                idx = (s32)sel >> 11;
            }
            u8 isMain = (u8)((*flags >> 7) & 1);
            SkAnimInst* n = SkAI_StartAnim(self, SK_FIELD(u8*, inst, 0x34), idx, isMain);
            if (n == NULL)
                continue;
            if (SK_FIELD(u8*, inst, 0x38) == NULL) {
                SK_FIELD(f32, n, 0x50) = 2.0f;
                SK_FIELD(f32, inst, 0x50) = -2.0f;
            } else {
                f32 k = 1.0f / (f32)((s32)SK_FIELD(u8, SK_FIELD(u8*, inst, 0x34), 0x24) + bias);
                SK_FIELD(f32, n, 0x50) = k;
                SK_FIELD(f32, inst, 0x50) = 0.0f - k;
                for (u8* e = SK_FIELD(u8*, n, 0x208); e != NULL; e = SK_FIELD(u8*, e, 0x208)) {
                    if (0.0f > SK_FIELD(f32, e, 0x50)) {
                        f32 m = 0.0f - SK_FIELD(f32, n, 0x50);
                        if (SK_FIELD(f32, e, 0x50) > m)
                            SK_FIELD(f32, e, 0x50) = m;
                    }
                }
            }
            f32 sp = SK_FIELD(f32, inst, 0x40);
            SK_FIELD(f32, n, 0x40) = sp;
            x87 t = (x87)0.0001f - (x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0) * (x87)sp;
            SK_FIELD(f32, n, 0x54) = (f32)t;
            SK_FIELD(f32, n, 0x58) = (f32)(t - (x87)1.0f);
            if (!isMain && !(*flags & 0x8000000) && SK_FIELD(SkAnimInst*, inst, 0x208) != n)
                continue;
            SkAI_UpdateAnim(self, n);
            SK_FIELD(SkAnimInst*, self, 0x6E8) = inst;
            if (g_skAnimUpdateDepth >= 0)
                continue;
            return;
        }
        case 0x11:
        case 0x12: {
            // Starts the best variant of action `p[0]` on chain member
            // ((w >> 8) & 7) + 1 (0x11) or on that master up the chain (0x12),
            // `w & 0xFF` frames in.
            s32 n = ((s32)w >> 8) & 7;
            SkAI* other;
            if ((w & 0x7F0000) == 0x120000) {
                other = self->chainParent;
                if (other != NULL) {
                    for (; n != 0; n--) {
                        other = other->chainParent;
                        if (other == NULL)
                            break;
                    }
                }
            } else {
                other = self;
                for (n++; n != 0; n--) {
                    other = other->chainNext;
                    if (other == NULL)
                        break;
                }
            }
            if (other == NULL) {
                ev++;
                Sk_DebugPrintf_00156F2E("Tried to setAction to a slave or master, but there is no slave or master");
                continue;
            }
            u8* act = SkAI_BestVariantOf(other, (u8**)ev[0]);
            ev++;
            if (act == NULL)
                continue;
            if (!(*flags & 0x80))
                continue;
            SkAnimInst* old = (SkAnimInst*)other->anim;
            SkAnimInst* ni = SkAI_StartAnim(other, act, -1, 1);
            if (ni == NULL)
                continue;
            f32 k = 1.0f / (f32)(s32)SK_FIELD(u8, act, 0x24);
            SK_FIELD(f32, ni, 0x50) = k;
            if (old != NULL)
                SK_FIELD(f32, old, 0x50) = 0.0f - k;
            Sk_CapFadeOuts(ni);
            u32 skip = w & 0xFF;
            f32 fs = (f32)(s32)skip;
            x87 t = (x87)((SkWsAI*)other)->ChainMax238_0002E04A() * (x87)SK_FIELD(f32, ni, 0x40)
                    * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0);
            t = (x87)fs - t + (x87)0.0001f;
            SK_FIELD(f32, ni, 0x54) = (f32)t;
            SK_FIELD(f32, ni, 0x58) = (f32)(t - (x87)1.0f);
            Sk_CheckTurnFrame(ni);
            if (SkAI_IsLinkedTo(self, other)) {
                SkAI_UpdateAnim(other, ni);
                SK_FIELD(SkAnimInst*, other, 0x6E8) = NULL;
                if (g_skAnimUpdateDepth < 0)
                    return;
            }
            if (skip == 0)
                continue;
            SkAnimInst_CommitRootMotion(ni, 1);
            continue;
        }
        case 0x0A: {
            // Switches to the best variant of action `p[0]` (when the stick
            // state +0x5E0 matches the action's mask/value): restarts it, or
            // brings an instance already playing it to the front; keeps the
            // walk phase (definition +0x20) across the switch.
            if (0.0f > SK_FIELD(f32, inst, 0x50))
                goto L_true;
            u8* act = SkAI_BestVariantOf(self, (u8**)ev[0]);
            ev++;
            if (act == NULL)
                continue;
            if ((SK_FIELD(u32, act, 8) & SK_FIELD(u32, self, 0x5E0)) != SK_FIELD(u32, act, 4))
                continue;
            if (act == SK_FIELD(u8*, inst, 0x34))
                continue;
            if (!(*flags & 0x80))
                continue;
            if (self->chainNext != NULL)
                SkAI_Unchain(self);
            SkAI* par = self->chainParent;
            bool chained = false;
            if (par != NULL) {
                if (SK_FIELD(u8, par, 0x5D5) & 2)
                    SkAI_Unchain(par);
                chained = self->chainParent != NULL;
            }
            if (!chained && self->chainNext == NULL)
                self->m_694 = SK_FIELD(s8, act, 0x26);
            {
                f32 h = 1.0f;
                if (self->m_694 < 11 && !(SK_FIELD(u8, self, 0x5F8) & 2) && self->model != NULL)
                    h = SK_FIELD(f32, self->model, 0x14);
                self->height = h;
            }
            SkAnimInst* head = (SkAnimInst*)self->anim;
            SkAnimInst* e = head;
            while (e != NULL && SK_FIELD(u8*, e, 0x34) != act)
                e = SK_FIELD(SkAnimInst*, e, 0x208);
            u8 found = e != NULL;
            SkAnimInst* ni;
            if (!found) {
                ni = SkAI_StartAnim(self, act, -1, 1);
            } else {
                SkAnimInst_CommitRootMotion(head, 0);
                SkAI_PrepareAction(self, e, 0);
                SkAnimInst* nx = SK_FIELD(SkAnimInst*, e, 0x208);
                if (nx != NULL)
                    SK_FIELD(SkAnimInst*, nx, 0x20C) = SK_FIELD(SkAnimInst*, e, 0x20C);
                else
                    SK_FIELD(SkAnimInst*, self, 0x6D8) = SK_FIELD(SkAnimInst*, e, 0x20C);
                SkAnimInst* pv = SK_FIELD(SkAnimInst*, e, 0x20C);
                if (pv != NULL)
                    SK_FIELD(SkAnimInst*, pv, 0x208) = SK_FIELD(SkAnimInst*, e, 0x208);
                else
                    SK_FIELD(SkAnimInst*, self, 0x6D4) = SK_FIELD(SkAnimInst*, e, 0x208);
                SK_FIELD(SkAnimInst*, e, 0x20C) = NULL;
                SK_FIELD(SkAnimInst*, e, 0x208) = SK_FIELD(SkAnimInst*, self, 0x6D4);
                if (SK_FIELD(SkAnimInst*, self, 0x6D4) != NULL)
                    SK_FIELD(SkAnimInst*, SK_FIELD(SkAnimInst*, self, 0x6D4), 0x20C) = e;
                else
                    SK_FIELD(SkAnimInst*, self, 0x6D8) = e;
                SK_FIELD(SkAnimInst*, self, 0x6D4) = e;
                ni = e;
            }
            if (ni == NULL)
                continue;
            if (SK_FIELD(SkAI*, self, 0x668) != NULL)
                *flags |= 0x100;
            else
                *flags &= ~0x100u;
            *flags &= ~0x80u;
            if (SK_FIELD(u8*, inst, 0x38) == NULL) {
                if (SK_FIELD(u8*, ni, 0x38) != NULL) {
                    f32 k = 1.0f / (f32)(s32)SK_FIELD(u8, act, 0x24);
                    SK_FIELD(f32, ni, 0x50) = k;
                    SK_FIELD(f32, inst, 0x50) = 0.0f - k;
                }
            } else {
                f32 k = 1.0f / (f32)(s32)SK_FIELD(u8, act, 0x24);
                SK_FIELD(f32, ni, 0x50) = k;
                SK_FIELD(f32, inst, 0x50) = 0.0f - k;
                Sk_CapFadeOuts(ni);
            }
            u8* def = SK_FIELD(u8*, inst, 0x38);
            if (!found && def != NULL && (x87)SK_FIELD(f32, def, 0x20) > (x87)-10000.0) {
                u8* ndef = SK_FIELD(u8*, ni, 0x38);
                if (ndef != NULL) {
                    f32 a = SK_FIELD(f32, def, 0x20);
                    f32 b = SK_FIELD(f32, ndef, 0x20);
                    f32 ph;
                    if ((x87)-10000.0 > (x87)a) {
                        ph = 0.0f;      // unreachable: a > -10000 was tested above
                    } else {
                        if (!(0.0f < a)) {
                            a = 0.0f - a;
                            b = 0.0f - b;
                        }
                        x87 t = (x87)SK_FIELD(f32, inst, 0x54) - (x87)a;
                        s32 q = (s32)SK_FIELD(s16, def, 0x2E) / SK_FIELD(s32, def, 0x24);
                        t = t / (x87)q;
                        ph = (f32)FModF((f32)t, 1.0f);
                    }
                    if (0.0f > b) {
                        ph = 1.0f - ph;
                        b = 0.0f - b;
                    }
                    s32 q2 = (s32)SK_FIELD(s16, ndef, 0x2E) / SK_FIELD(s32, ndef, 0x24);
                    f32 f = ((f32)q2 * ph + b) + 0.0001f;
                    SK_FIELD(f32, ni, 0x54) = f;
                    if (f >= (f32)((s32)SK_FIELD(s16, ndef, 0x2E) - 1)) {
                        do
                            SK_FIELD(f32, ni, 0x54) = SK_FIELD(f32, ni, 0x54) - (f32)((s32)SK_FIELD(s16, ndef, 0x2E) - 1);
                        while (SK_FIELD(f32, ni, 0x54) >= (f32)((s32)SK_FIELD(s16, SK_FIELD(u8*, ni, 0x38), 0x2E) - 1));
                    }
                    while (0.0f > SK_FIELD(f32, ni, 0x54))
                        SK_FIELD(f32, ni, 0x54) = (f32)((s32)SK_FIELD(s16, ndef, 0x2E) - 1) + SK_FIELD(f32, ni, 0x54);
                }
                x87 t = (x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)SK_FIELD(f32, ni, 0x40)
                        * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0);
                t = (x87)SK_FIELD(f32, ni, 0x54) - t;
                SK_FIELD(f32, ni, 0x54) = (f32)t;
                SK_FIELD(f32, ni, 0x58) = (f32)(t - (x87)1.0f);
            }
            SkAnimInst_CommitRootMotion(ni, 1);
            Sk_CheckTurnFrame(ni);
            SK_FIELD(u8, ni, 0x47) |= 1;
            SkAI_UpdateAnim(self, ni);
            SK_FIELD(SkAnimInst*, self, 0x6E8) = inst;
            if (g_skAnimUpdateDepth >= 0)
                continue;
            return;
        }
        case 0x1D: {
            // Counter attack: when the attacker (+0x674) targets this AI with
            // a hit (+0x60) in the angle (table +0x50, w & 0xF) and height
            // (table +0x54, (w >> 4) & 0xF) ranges and nothing is in between,
            // makes it the target and starts action `p[0]`.
            if (inst != NULL && 0.0f > SK_FIELD(f32, inst, 0x50))
                goto L_true;
            SkAI* a = SK_FIELD(SkAI*, self, 0x674);
            if (a == NULL)
                goto L_true;
            u8* ai = (u8*)a->anim;
            if (ai == NULL || SK_FIELD(u8*, ai, 0x60) == NULL || SK_FIELD(SkAI*, a, 0x668) != self)
                goto L_true;
            if (self->chainParent != NULL || self->chainNext != NULL)
                goto L_true;
            u8* tbl = (u8*)self->actionTable;
            const f32* rngA = (const f32*)(SK_FIELD(u8*, tbl, 0x50) + (w & 0xF) * 12);
            const f32* rngB = (const f32*)(SK_FIELD(u8*, tbl, 0x54) + (((s32)w >> 4) & 0xF) * 8);
            f32 hx = (f32)Vec3_HeadingXDegrees((Vec3*)self->matrix);
            a = SK_FIELD(SkAI*, self, 0x674);
            ai = (u8*)a->anim;
            u8* hit = SK_FIELD(u8*, ai, 0x60);
            f32 d = (f32)((x87)hx - (Vec3_HeadingXDegrees((Vec3*)a->matrix) + (x87)(s32)SK_FIELD(s16, hit, 0xE)));
            if (d > 180.0f) {
                do
                    d = d - 360.0f;
                while (d > 180.0f);
            }
            while (-180.0f > d)
                d = d + 360.0f;
            if (ai == NULL)
                goto L_true;
            f32 r = SK_FIELD(f32, hit, 0x20) / self->height;
            if (!(r >= rngB[0]) || !(rngB[1] >= r))
                goto L_true;
            if (!Sk_InAngleRange(d, rngA))
                goto L_true;
            if (SkAI_IsLineBlocked(self, a, NULL))
                goto L_true;
            if (SkOpaque(g_skGamePointers_002EEC54) != NULL)
                SK_FIELD(s32, g_skGamePointers_002EEC54, 0x1F4)++;
            SkAI* t = SK_FIELD(SkAI*, self, 0x674);
            SK_FIELD(SkAI*, self, 0x664) = t;
            SK_FIELD(SkAI*, self, 0x660) = t;
            saSpeed = 1.0f;
            saStart = 0.0f;
            saBlend = 1.0f;
            Sk_CheckAlly(self, t);
            saVariant = -1;
            if (SkOpaque(g_skGamePointers_002EEC54) != NULL)
                SK_FIELD(s32, g_skGamePointers_002EEC54, 0x1F0)++;
            goto L_startAction;
        }
        case 0x1F: {
            // Block: when the attacker (+0x674) targets this AI, its kind (bit
            // 0x1000 with w & 0x4000, bit 0x40000 equal to w bit 15), facing
            // (angle table +0x50), hit height (table +0x54, at most 175) and
            // reach (hit distance within 225, 200 for hits above 60) fit,
            // starts action `p[0]`.
            if (inst != NULL && 0.0f > SK_FIELD(f32, inst, 0x50))
                goto L_true;
            SkAI* a = SK_FIELD(SkAI*, self, 0x674);
            if (a == NULL)
                goto L_true;
            u8* ai = (u8*)a->anim;
            if (ai == NULL || SK_FIELD(u8*, ai, 0x60) == NULL || SK_FIELD(SkAI*, a, 0x668) != self)
                goto L_true;
            if (!(*flags & 0x80))
                goto L_true;
            u8* tbl = (u8*)self->actionTable;
            const f32* rngA = (const f32*)(SK_FIELD(u8*, tbl, 0x50) + (w & 0xF) * 12);
            const f32* rngB = (const f32*)(SK_FIELD(u8*, tbl, 0x54) + (((s32)w >> 4) & 0xF) * 8);
            if ((w & 0x4000) && !((a->flags5D4 >> 12) & 1))
                goto L_true;
            a = SK_FIELD(SkAI*, self, 0x674);
            if (((a->flags5D4 >> 18) & 1) != ((w >> 15) & 1))
                goto L_true;
            f32 hx = (f32)Vec3_HeadingXDegrees((Vec3*)self->matrix);
            a = SK_FIELD(SkAI*, self, 0x674);
            u8* hit = SK_FIELD(u8*, (u8*)a->anim, 0x60);
            f32 d = (f32)((x87)180.0f - ((x87)hx - (Vec3_HeadingXDegrees((Vec3*)a->matrix) + (x87)(s32)SK_FIELD(s16, hit, 0xE))));
            if (d > 180.0f) {
                do
                    d = d - 360.0f;
                while (d > 180.0f);
            }
            while (-180.0f > d)
                d = d + 360.0f;
            if (!Sk_InAngleRange(d, rngA))
                goto L_true;
            f32 hy = (SK_FIELD(f32, hit, 0x20) * a->height + SK_FIELD(f32, a, 0x234)) + a->pos.y;
            f32 v = Sk_ModelBase(a) + hy;
            v = v - Sk_ModelBase(self);
            v = v - (SK_FIELD(f32, self, 0x234) + self->pos.y);
            v = v / self->height;
            if (v > 175.0f)
                v = 175.0f;
            if (0.0f > v)
                v = 0.0f;
            if (!(v >= rngB[0]) || !(rngB[1] >= v))
                goto L_true;
            x87 dx = (x87)SK_FIELD(f32, a, 0x214) - (x87)self->pos.x;
            x87 dz = (x87)SK_FIELD(f32, a, 0x21C) - (x87)self->pos.z;
            f32 r1 = (f32)Crt_sqrt_001F91A8((double)(dz * dz + dx * dx));
            hit = SK_FIELD(u8*, (u8*)SK_FIELD(SkAI*, self, 0x674)->anim, 0x60);
            f32 hr2 = SK_FIELD(f32, hit, 0x1C) * SK_FIELD(f32, hit, 0x1C) + SK_FIELD(f32, hit, 0x24) * SK_FIELD(f32, hit, 0x24);
            x87 r2 = Crt_sqrt_001F91A8((double)hr2);
            SkAI* t = SK_FIELD(SkAI*, self, 0x674);
            hit = SK_FIELD(u8*, (u8*)t->anim, 0x60);
            f32 diff = (f32)((x87)r1 - r2);
            f32 lim = 60.0f > SK_FIELD(f32, hit, 0x20) ? 225.0f : 200.0f;
            if (!(lim > diff))
                goto L_true;
            SK_FIELD(SkAI*, self, 0x660) = t;
            saSpeed = 1.0f;
            saStart = 0.0f;
            saBlend = 1.0f;
            Sk_CheckAlly(self, SK_FIELD(SkAI*, self, 0x674));
            saVariant = -1;
            goto L_startAction;
        }
        case 0x06:
        case 0x23:
        case 0x44:
            // Starts action `p[1]` at frame `w & 0xFF`, speed `p[0]`, blend
            // scale ((w >> 11) & 0x1F) / 8; 0x23 picks the variant for the
            // target, 0x44 keeps the chain.
            if (inst != NULL && 0.0f > SK_FIELD(f32, inst, 0x50))
                goto L_skip2;
            saStart = (f32)(s32)(w & 0xFF);
            saSpeed = ((const f32*)ev)[0];
            ev++;
            saBlend = (f32)(((s32)w >> 11) & 0x1F) * 0.125f;
            saVariant = -1;
            goto L_startAction;
        case 0x3E:
        case 0x42:
        case 0x4C: {
            // Type id test of the target (+0x668), +0x664 or the attacker (+0x674).
            u32 op = (w >> 16) & 0x7F;
            SkAI* t = SK_FIELD(SkAI*, self, op == 0x3E ? 0x668 : op == 0x42 ? 0x664 : 0x674);
            u32 v = ((w & 0xFF00) << 8) | (w & 0xFF);
            if (t == NULL)
                goto L_false;
            if (Sk_TypeMatches(v, t->actor))
                goto L_true;
            goto L_false;
        }
        case 0x3D:
            if (Sk_TypeMatches(((w & 0xFF00) << 8) | (w & 0xFF), self->actor))
                goto L_true;
            goto L_false;
        case 0x75:
            if (SK_FIELD(s32, self->actor->typeInfo, 0x2C) == (s32)(w & 0xFFFF))
                goto L_true;
            goto L_false;
        case 0x76:
        case 0x77: {
            // Type test of the actor's vehicle (+0x420) or its +0x41C.
            u8* o = SK_FIELD(u8*, self->actor, ((w >> 16) & 0x7F) == 0x76 ? 0x420 : 0x41C);
            if (o == NULL)
                goto L_false;
            if (SK_FIELD(s32, SK_FIELD(u8*, o, 0x144), 0x2C) == (s32)(w & 0xFFFF))
                goto L_true;
            goto L_false;
        }
        case 0x7E:
            // Takes the pending signal (+0x414) `w & 0xFFFF`.
            if (SK_FIELD(s32, self, 0x414) != (s32)(w & 0xFFFF))
                goto L_false;
            SK_FIELD(s32, self, 0x414) = 0;
            goto L_true;
        case 0x68:
            if (SK_FIELD(s32, self, 0x414) != 0)
                goto L_true;
            goto L_false;
        case 0x24:
        case 0x25:
        case 0x41: {
            // Whether the AI (w & 3: self, +0x664, +0x668, +0x674) plays the
            // action `p[0]` (0x24), does not (0x25), plays it without fading out (0x41).
            u8* act = SkAI_BestVariantOf(self, (u8**)ev[0]);
            ev++;
            u32 op = w & 0x7F0000;
            if (act == NULL) {
                if (op == 0x250000)
                    goto L_true;
                goto L_false;
            }
            SkAI* who;
            switch (w & 3) {
            case 1:
                who = SK_FIELD(SkAI*, self, 0x664);
                break;
            case 2:
                who = SK_FIELD(SkAI*, self, 0x668);
                break;
            case 3:
                who = SK_FIELD(SkAI*, self, 0x674);
                break;
            default:
                who = self;
                break;
            }
            u8* e = NULL;
            if (who != NULL) {
                for (e = (u8*)who->anim; e != NULL; e = SK_FIELD(u8*, e, 0x208)) {
                    u8* a2 = SK_FIELD(u8*, e, 0x34);
                    if (a2 != NULL && SK_FIELD(u16, act, 2) == SK_FIELD(u16, a2, 2))
                        break;
                }
            }
            if (op == 0x250000) {
                if (e == NULL)
                    goto L_true;
                goto L_false;
            }
            if (e == NULL)
                goto L_false;
            if (op != 0x410000)
                goto L_true;
            if (!(0.0f > SK_FIELD(f32, e, 0x50)))
                goto L_true;
            goto L_false;
        }
        case 0x3C: {
            // Target switch by the stick: remembers the target (+0x66C), then
            // looks for an enemy (state 0xC) 115 to the side or behind the
            // direction pushed.
            SkAI* t = SK_FIELD(SkAI*, self, 0x668);
            SK_FIELD(SkAI*, self, 0x66C) = t;
            if (t == NULL)
                SK_FIELD(SkAI*, self, 0x66C) = SK_FIELD(SkAI*, self, 0x660);
            SK_FIELD(SkAI*, self, 0x668) = NULL;
            *flags &= ~0x100u;
            u32 f = SK_FIELD(u32, self, 0x5E0);
            if ((f & 1) || !(f & 0x30000) || !(f & 0xE))
                continue;
            Vec3 v;
            if (f & 4) {
                v.x = -115.0f;
                v.y = 0.0f;
                v.z = 0.0f;
            } else if (f & 8) {
                v.x = 115.0f;
                v.y = 0.0f;
                v.z = 0.0f;
            } else {
                v.x = 0.0f;
                v.y = 0.0f;
                v.z = 115.0f;
            }
            const f32* m = self->matrix;
            Vec3 p;
            p.x = ((m[8] * v.z + m[4] * v.y) + v.x * m[0]) + self->pos.x;
            p.y = ((m[1] * v.x + m[9] * v.z) + m[5] * v.y) + self->pos.y;
            p.z = ((m[2] * v.x + m[10] * v.z) + m[6] * v.y) + self->pos.z;
            SkAI* list[2];
            if (SkAI_FindActorsInRange(self, &p, 150.0f, 0xC, -210.0f, 180.0f, 2, 0, 0, list, NULL) != 0) {
                SkAI* n = list[0];
                SK_FIELD(f32, self, 0x2AC) = 10000.0f;
                SK_FIELD(SkAI*, self, 0x668) = n;
                SK_FIELD(SkAI*, self, 0x660) = n;
                Sk_CheckAlly(self, n);
            }
            if (SK_FIELD(SkAI*, self, 0x668) == NULL)
                continue;
            *flags |= 0x100;
            continue;
        }
        case 0x3B: {
            // Back to the remembered target (+0x66C).
            SkAI* t = SK_FIELD(SkAI*, self, 0x66C);
            if (t == NULL)
                continue;
            SK_FIELD(f32, self, 0x2AC) = 10000.0f;
            SK_FIELD(SkAI*, self, 0x668) = t;
            SK_FIELD(SkAI*, self, 0x660) = t;
            Sk_CheckAlly(self, t);
            SK_FIELD(SkAI*, self, 0x66C) = NULL;
            *flags |= 0x100;
            continue;
        }
        case 0x40:
            if (inst == (SkAnimInst*)self->anim) {
                SK_FIELD(SkAI*, self, 0x668) = NULL;
                SK_FIELD(SkAI*, self, 0x66C) = NULL;
                *flags &= ~0x100u;
            }
            continue;
        case 0x70: {
            SkAI* t = SK_FIELD(SkAI*, self, 0x664);
            SK_FIELD(f32, self, 0x2AC) = 10000.0f;
            SK_FIELD(SkAI*, self, 0x668) = t;
            SK_FIELD(SkAI*, self, 0x660) = t;
            Sk_CheckAlly(self, t);
            continue;
        }
        case 0x19: {
            // Picks the target ahead: enemies (state 0xC) within 170 of a point
            // 130 in front and within 350 of the AI; keeps the current one
            // unless the first found is more than 200 nearer.
            if (inst != (SkAnimInst*)self->anim)
                continue;
            SK_FIELD(SkAI*, self, 0x668) = NULL;
            SK_FIELD(SkAI*, self, 0x66C) = NULL;
            if (!(SK_FIELD(u8, self, 0x5E2) & 3))
                continue;
            const f32* m = self->matrix;
            Vec3 p;
            p.x = ((m[4] + m[0]) * 0.0f - m[8] * 130.0f) + self->pos.x;
            p.y = ((m[5] + m[1]) * 0.0f - m[9] * 130.0f) + self->pos.y;
            p.z = ((m[6] + m[2]) * 0.0f - m[10] * 130.0f) + self->pos.z;
            SkAI* list[6];
            s32 n1 = SkAI_FindActorsInRange(self, &p, 170.0f, 0xC, -210.0f, 180.0f, 3, 0, 0, list, NULL);
            p.x = ((m[8] + m[4]) + m[0]) * 0.0f + self->pos.x;
            p.y = ((m[9] + m[5]) + m[1]) * 0.0f + self->pos.y;
            p.z = ((m[10] + m[6]) + m[2]) * 0.0f + self->pos.z;
            s32 total = n1 + SkAI_FindActorsInRange(self, &p, 350.0f, 0xC, -210.0f, 180.0f, 3, 0, 0, list + n1, NULL);
            if (total != 0) {
                SK_FIELD(SkAI*, self, 0x668) = list[0];
                SkAI* cur = SK_FIELD(SkAI*, self, 0x660);
                SK_FIELD(f32, self, 0x2AC) = 10000.0f;
                if (cur != NULL && total > 0) {
                    s32 i;
                    for (i = 0; i < total; i++)
                        if (list[i] == cur)
                            break;
                    if (i < total) {
                        if (i == 0) {
                            SK_FIELD(SkAI*, self, 0x668) = SK_FIELD(SkAI*, self, 0x660);
                        } else {
                            f32 dc = (f32)SkVec3_Distance_00011030(&cur->pos, &self->pos);
                            if (!((x87)dc > SkVec3_Distance_00011030(&list[0]->pos, &self->pos) + (x87)200.0f))
                                SK_FIELD(SkAI*, self, 0x668) = SK_FIELD(SkAI*, self, 0x660);
                        }
                    }
                }
            }
            if (SK_FIELD(SkAI*, self, 0x668) == NULL) {
                *flags &= ~0x100u;
                SK_FIELD(SkAI*, self, 0x660) = NULL;
                continue;
            }
            *flags |= 0x100;
            SK_FIELD(SkAI*, self, 0x660) = SK_FIELD(SkAI*, self, 0x668);
            Sk_CheckAlly(self, SK_FIELD(SkAI*, self, 0x660));
            if (SK_FIELD(SkAI*, self, 0x660) != NULL)
                SK_FIELD(u8, self, 0x5FA) |= 4;
            continue;
        }
        case 0x16: {
            // Starts action `p[2]` (frame `p[0]`, speed `p[1]`) when the last
            // hit's height (+0x6A4) and angle (+0x69C) fit the table ranges.
            if (inst != NULL && 0.0f > SK_FIELD(f32, inst, 0x50))
                goto L_skip3;
            u8* tbl = (u8*)self->actionTable;
            saStart = ((const f32*)ev)[0];
            ev++;
            saSpeed = ((const f32*)ev)[0];
            saBlend = 1.0f;
            f32 r = SK_FIELD(f32, self, 0x6A4) / self->height;
            const f32* rngB = (const f32*)(SK_FIELD(u8*, tbl, 0x54) + (((s32)w >> 4) & 0xF) * 8);
            const f32* rngA = (const f32*)(SK_FIELD(u8*, tbl, 0x50) + (w & 0xF) * 12);
            ev++;
            if (!(r >= rngB[0]) || !(rngB[1] >= r))
                goto L_true;
            if (!Sk_InAngleRange(SK_FIELD(f32, self, 0x69C), rngA))
                goto L_true;
            if (rngA[2] != 0.0f)
                goto L_true;
            saVariant = -1;
            goto L_startAction;
        }
        case 0x3F: {
            // Camera commands 0x100-0x10B for the player (flags bit 0x4000000).
            if (!(*flags & 0x4000000))
                goto L_skip2;
            u32 c = w & 0xFFF;
            if ((s32)c < 0x100)
                goto L_skip2;
            if ((s32)c <= 0x101 || c == 0x10A) {
                SkCamLink* c9 = (SkCamLink*)SK_FIELD(SkCamBlender*, g_skViewport_002EEC5C, 0x2AC)->FindCamera_00054C97(9, false, 1.0f);
                if (SK_FIELD(SkCamBlender*, g_skViewport_002EEC5C, 0x2AC)->FindCamera_00054C97(2, false, 1.0f) != NULL)
                    goto L_skip2;
                if (c9 == NULL)
                    c9 = (SkCamLink*)SK_FIELD(SkCamBlender*, g_skViewport_002EEC5C, 0x2AC)->FindCamera_00054C97(9, true, 20.0f);
                if (c == 0x100) {
                    if (c9 == NULL)
                        goto L_skip2;
                    SK_FIELD(u8, c9, 0xF1) = 1;
                } else if (c == 0x101) {
                    if (c9 == NULL)
                        goto L_skip2;
                    SK_FIELD(u8, c9, 0xF2) = 1;
                }
                if (c9 != NULL)
                    c9->ClearC5_0004EE1A();
                goto L_skip2;
            }
            if (c == 0x107) {
                u8* cam = (u8*)SK_FIELD(SkCamBlender*, g_skViewport_002EEC5C, 0x2AC)->FindCamera_00054C97(0, false, 1.0f);
                if (cam != NULL)
                    SK_FIELD(u8, cam, 0x8E) = 0;
            } else if (c == 0x108) {
                SkCamLink* lock = (SkCamLink*)SK_FIELD(SkCamBlender*, g_skViewport_002EEC5C, 0x2AC)->FindCamera_00054C97(1, false, 1.0f);
                if (lock != NULL)
                    lock->Release_0004E95F(0x14);
                u8* cam = (u8*)SK_FIELD(SkCamBlender*, g_skViewport_002EEC5C, 0x2AC)->FindCamera_00054C97(0, false, 1.0f);
                if (cam != NULL) {
                    SK_FIELD(u8, cam, 0x8E) = 0;
                    SK_FIELD(u8, SK_FIELD(u8*, g_skViewport_002EEC5C, 0x2AC), 0xCD) = 1;
                    SK_FIELD(u8, SK_FIELD(u8*, g_skViewport_002EEC5C, 0x2AC), 0xCE) = 1;
                }
            } else if (c == 0x109) {
                u8* cam = (u8*)SK_FIELD(SkCamBlender*, g_skViewport_002EEC5C, 0x2AC)->FindCamera_00054C97(0, false, 1.0f);
                if (cam != NULL) {
                    SK_FIELD(u8, cam, 0x8E) = 0;
                    SK_FIELD(u8, SK_FIELD(u8*, g_skViewport_002EEC5C, 0x2AC), 0xCD) = 1;
                    SK_FIELD(u8, SK_FIELD(u8*, g_skViewport_002EEC5C, 0x2AC), 0xD0) = 1;
                }
            } else if (c == 0x10B) {
                u8* cam = (u8*)SK_FIELD(SkCamBlender*, g_skViewport_002EEC5C, 0x2AC)->FindCamera_00054C97(0, false, 0.0f);
                if (cam != NULL)
                    SK_FIELD(u8, cam, 0x90) = 1;
            }
            goto L_skip2;
        }
        case 0x07: {
            // Plays action `p[0]` alongside (blended in), unless its classes
            // (+0x2A & 0x1C) are busy: w & 1 always starts it, w & 4 revives a
            // fading-out instance of it, w & 2 also counts instances sharing
            // tracks (+0x1C -> +8).
            if (0.0f > SK_FIELD(f32, inst, 0x50))
                goto L_true;
            if (!(*flags & 0x80) && !(w & 8))
                goto L_true;
            u8* act = SkAI_BestVariantOf(self, (u8**)ev[0]);
            ev++;
            if (act == NULL)
                continue;
            if ((SK_FIELD(u32, act, 8) & SK_FIELD(u32, self, 0x5E0)) != SK_FIELD(u32, act, 4))
                continue;
            u32 af = SK_FIELD(u16, act, 0x2A);
            if ((af & 0x1C) && ((u8)(af & 0x1C) & (u8)SkAI_ActiveAnimFlags(self)))
                continue;
            u8* e = NULL;
            if (!(w & 1)) {
                e = (u8*)self->anim;
                if (w & 4) {
                    for (; e != NULL; e = SK_FIELD(u8*, e, 0x208))
                        if (SK_FIELD(u8*, e, 0x34) == act)
                            break;
                    if (e != NULL) {
                        if (0.0f > SK_FIELD(f32, e, 0x50)) {
                            SK_FIELD(f32, e, 0x4C) = SK_FIELD(f32, e, 0x4C) - SK_FIELD(f32, e, 0x50);
                            if (SK_FIELD(f32, e, 0x4C) > 1.0f)
                                SK_FIELD(f32, e, 0x4C) = 1.0f;
                            SK_FIELD(f32, e, 0x48) = (3.0f - SK_FIELD(f32, e, 0x4C) * 2.0f) * SK_FIELD(f32, e, 0x4C) * SK_FIELD(f32, e, 0x4C);
                            SK_FIELD(f32, e, 0x50) = 1.0f / (f32)(s32)SK_FIELD(u8, SK_FIELD(u8*, e, 0x34), 0x24);
                            for (u8* c = SK_FIELD(u8*, (u8*)self->anim, 0x208); c != NULL; c = SK_FIELD(u8*, c, 0x208)) {
                                u8* cd = SK_FIELD(u8*, c, 0x38);
                                u8* ed = SK_FIELD(u8*, e, 0x38);
                                if (cd != NULL && ed != NULL
                                    && (SK_FIELD(u16, SK_FIELD(u8*, cd, 0x1C), 8) & SK_FIELD(u16, SK_FIELD(u8*, ed, 0x1C), 8))
                                    && SK_FIELD(f32, c, 0x50) >= 0.0f && c != e)
                                    SK_FIELD(f32, c, 0x50) = -1.0f / (f32)(s32)SK_FIELD(u8, SK_FIELD(u8*, e, 0x34), 0x24);
                            }
                        }
                        continue;
                    }
                } else if (e != NULL) {
                    u32 shared = w & 2;
                    for (; e != NULL; e = SK_FIELD(u8*, e, 0x208)) {
                        u8* ed = SK_FIELD(u8*, e, 0x38);
                        if (shared && ed != NULL && SK_FIELD(u8, act, 0x27) != 0
                            && (SK_FIELD(u16, SK_FIELD(u8*, ed, 0x1C), 8) & SK_FIELD(u16, SK_FIELD(u8*, SK_FIELD(u8*, act, 0x34), 0x1C), 8)))
                            break;
                        if (SK_FIELD(u8*, e, 0x34) == act && SK_FIELD(f32, e, 0x50) >= 0.0f)
                            break;
                    }
                    if (e != NULL)
                        continue;
                }
            }
            SkAnimInst* ni = SkAI_StartAnim(self, act, -1, 0);
            if (ni == NULL)
                continue;
            if (!(*flags & 0x8000000) && SK_FIELD(SkAnimInst*, inst, 0x208) != ni)
                continue;
            SkAI_UpdateAnim(self, ni);
            SK_FIELD(SkAnimInst*, self, 0x6E8) = inst;
            if (g_skAnimUpdateDepth >= 0)
                continue;
            return;
        }
        case 0x08:
        case 0x6E:
        case 0x73: {
            // Calls the events of action `p[0]` (returning here at its end).
            if ((w & 1) && !(*flags & 0x80))
                goto L_true;
            u8* act = SkAI_BestVariantOf(self, (u8**)ev[0]);
            ev++;
            if (act != NULL && (!(SK_FIELD(u8, act, 0x2B) & 1) || (*flags & 0x80))
                && (SK_FIELD(u32, act, 8) & SK_FIELD(u32, self, 0x5E0)) == SK_FIELD(u32, act, 4)) {
                s32 d = depth;
                depth++;
                u32* body = SK_FIELD(u32*, act, 0x30);
                stack[d] = ev;
                if (depth < 15) {
                    skipElse = 0;
                    ev = body;
                    continue;
                }
                goto L_pop;
            }
            if ((w & 0x7F0000) != 0x6E0000)
                continue;
            goto L_false;
        }
        case 0x45:
            // Jump.
            ev = (u32*)*ev;
            if (ev != NULL)
                continue;
            skipElse = 1;
            goto L_endBlock;
        case 0x17:
            skipElse = (u8)(~w & 1);
            goto L_endBlock;
        default:
            AnimEdError("Compiler stored an illegal opcode - WTF is all this, then?\n");
            continue;
        }
        continue;
    L_true:
        ev++;
        continue;
    L_false: {
        // The test failed: skip the block (its offset follows the test) and
        // enter its else part when one follows.
        s32 off = (s32)*ev;
        ev += off;
        if (off >= 0 && *ev == 0x586F0000)
            ev += 2;
        continue;
    }
    L_skip2:
        ev += 2;
        continue;
    L_skip3:
        ev += 3;
        continue;
    L_skip4:
        ev += 4;
        continue;
    L_startAction: {
        // Starts the best variant of action `*ev` (when the stick state
        // +0x5E0 matches its mask/value) with saStart/saSpeed/saBlend.
        if (!(*flags & 0x80))
            goto L_true;
        u8* act = SkAI_BestVariantOf(self, (u8**)ev[0]);
        ev++;
        if (act == NULL)
            continue;
        if ((SK_FIELD(u32, act, 8) & SK_FIELD(u32, self, 0x5E0)) != SK_FIELD(u32, act, 4))
            continue;
        u32 op = w & 0x7F0000;
        if (op == 0x230000) {
            saVariant = SkAI_ChooseAnimForTarget(self, act);
            if (saVariant < 0)
                continue;
        }
        if (op != 0x440000) {
            if (self->chainNext != NULL)
                SkAI_Unchain(self);
            SkAI* par = self->chainParent;
            if (par != NULL && (SK_FIELD(u8, par, 0x5D5) & 2))
                SkAI_Unchain(par);
        }
        if (op != 0x160000) {
            if (self->chainParent == NULL && self->chainNext == NULL)
                self->m_694 = SK_FIELD(s8, act, 0x26);
            f32 h = 1.0f;
            if (self->m_694 < 11 && !(SK_FIELD(u8, self, 0x5F8) & 2) && self->model != NULL)
                h = SK_FIELD(f32, self->model, 0x14);
            self->height = h;
        }
        *flags &= ~0x80u;
        SkAnimInst* ni = SkAI_StartAnim(self, act, saVariant, 1);
        if (ni == NULL)
            continue;
        if (SK_FIELD(SkAI*, self, 0x668) == NULL && op == 0x230000)
            SK_FIELD(SkAI*, self, 0x668) = SK_FIELD(SkAI*, self, 0x660);
        if (SK_FIELD(SkAI*, self, 0x668) != NULL)
            *flags |= 0x100;
        else
            *flags &= ~0x100u;
        if (op == 0x440000) {
            SK_FIELD(f32, self, 0x248) = -0.1f;
            if (self->chainParent != NULL)
                SK_FIELD(f32, self->chainParent, 0x248) = -0.1f;
            if (self->chainNext != NULL)
                SK_FIELD(f32, self->chainNext, 0x248) = -0.1f;
        }
        if (op == 0x160000 && self->stunTime != 0.0f)
            saBlend = saBlend * 3.0f;
        if (inst != NULL) {
            if (SK_FIELD(u8*, inst, 0x38) == NULL) {
                SK_FIELD(f32, inst, 0x50) = -2.0f;
            } else {
                f32 k = 1.0f / ((f32)(s32)SK_FIELD(u8, act, 0x24) * saBlend);
                SK_FIELD(f32, ni, 0x50) = k;
                SK_FIELD(f32, inst, 0x50) = 0.0f - k;
                Sk_CapFadeOuts(ni);
            }
        }
        f32 sp = saSpeed * SK_FIELD(f32, ni, 0x40);
        SK_FIELD(f32, ni, 0x40) = sp;
        x87 t = (x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0) * (x87)sp;
        f32 fr = (f32)((x87)saStart - t + (x87)0.0001f);
        SK_FIELD(f32, ni, 0x54) = fr;
        u8* def = SK_FIELD(u8*, ni, 0x38);
        if (def != NULL && SK_FIELD(s16, def, 0x28) >= 0 && fr >= (f32)SK_FIELD(s16, def, 0x28))
            SK_FIELD(u32, ni, 0x214) = SK_FIELD(u32, def, 8);
        SK_FIELD(f32, ni, 0x58) = SK_FIELD(f32, ni, 0x54) - 1.0f;
        SkAI_UpdateAnim(self, ni);
        SK_FIELD(SkAnimInst*, self, 0x6E8) = inst;
        if (g_skAnimUpdateDepth < 0) {
            if (saStart != 0.0f)
                SkAnimInst_CommitRootMotion(ni, 1);
            return;
        }
        if (saStart != 0.0f)
            SkAnimInst_CommitRootMotion(ni, 1);
        if (op != 0x1F0000)
            continue;
        SkAI* t2 = SK_FIELD(SkAI*, self, 0x660);
        SK_FIELD(SkAI*, self, 0x674) = t2;
        s32 id = 0;
        if (t2 != NULL && t2->anim != NULL)
            id = SK_FIELD(s16, SK_FIELD(u8*, t2->anim, 0x34), 2);
        SK_FIELD(s32, self, 0x1C8) = id;
        continue;
    }
    L_endBlock:
        if (depth <= 0)
            goto L_end;
    L_pop: {
        // Back from a called action's events (0x6E: its else part runs when
        // the call ended with `w & 1` clear, 0x73 the other way round).
        depth--;
        ev = stack[depth];
        u32 k = ev[-2] & 0x7F0000;
        if (k == 0x6E0000 || k == 0x730000) {
            bool skip = k == 0x6E0000 ? skipElse == 0 : skipElse != 0;
            if (skip) {
                s32 off = (s32)*ev;
                ev += off;
                if (off >= 0 && *ev == 0x586F0000)
                    ev += 2;
            } else {
                ev++;
            }
            skipElse = 1;
        }
        continue;
    }
    }
L_end:
    if (!(*flags & 0x80))
        return;
    if (moveX != 0.0f || moveZ != 0.0f) {
        if (SK_FIELD(f32, self, 0x65C) != 0.0f) {
            Vec3 v;
            v.x = moveX;
            v.y = 0.0f;
            v.z = moveZ;
            Vec3_RotateYApprox(&v, Sk_Fld(SK_FIELD(f32, self, 0x65C)));
            SkAI_MoveLocal(self, Sk_Fld(v.x), Sk_Fld(v.z));
        } else {
            SkAI_MoveLocal(self, Sk_Fld(moveX), Sk_Fld(moveZ));
        }
    }
    if (moveY != 0.0f) {
        SK_FIELD(f32, self, 0x218) = SK_FIELD(f32, self, 0x218) + moveY;
        self->pos.y = self->pos.y + moveY;
    }
    if (turn != 0.0f)
        SkAI_TurnDegrees(self, Sk_Fld(turn));
}

// ---------------------------------------------------------------------------
// Starting actions (0x0008000B-0x000803C2).

// The instance an action's events run on when the AI plays nothing (.bss
// 0x002FBB38, an "AP_ActionPlr" sized block).
PON_DATA(0x002FBB38) u8 g_skIdleInst_002FBB38[0x224];

// The empty name (.rdata 0x0027F6FF, a shared "") of actions without names.
extern const char g_skEmptyName_0027F6FF[];
PON_REF(0x0027F6FF, &g_skEmptyName_0027F6FF);

// Prepares the idle instance for action `v` of `self`.
static inline SkAnimInst* Sk_IdleInst(SkAI* self, u8* v) {
    SK_FIELD(f32, g_skIdleInst_002FBB38, 0x48) = 1.0f;
    SK_FIELD(u8*, g_skIdleInst_002FBB38, 0x34) = v;
    SK_FIELD(u32, g_skIdleInst_002FBB38, 0x44) = 0;
    SK_FIELD(SkAI*, g_skIdleInst_002FBB38, 0x30) = self;
    SK_FIELD(u8*, g_skIdleInst_002FBB38, 0x38) = NULL;
    SK_FIELD(void*, g_skIdleInst_002FBB38, 0x208) = NULL;
    SK_FIELD(void*, g_skIdleInst_002FBB38, 0x20C) = NULL;
    SK_FIELD(u32, g_skIdleInst_002FBB38, 0x3C) = 0;
    SK_FIELD(f32, g_skIdleInst_002FBB38, 0x50) = 0.0f;
    return (SkAnimInst*)g_skIdleInst_002FBB38;
}

// Starts action `id` by running its events (on the playing animation, or the
// idle instance): `checked` refuses while busy (state bit 0x20000, chained
// as slave, before the current hit frame + 2), else unchains (and with
// `stopAll` stops every animation); `main` sets flags bit 0x8000000.
// PON_TEST: conv=thiscall args={5|0xFFFFFFFF|7},{0|1},{0|1},{0|1} ret=bool seeds=256 stub=0x0006B2BF:{0|0x4D300000|0x4D300000}
// PON_TEST: stub=0x0006DBA8:{0|0x4D400000|0x4D400000} poke=0x4D400030:0x40100000 poke=0x4F0006D5:{0|0x200|0}
// PON_TEST: poke=0x4F000794:{0|11|5} poke=0x4F0007D4:{0|0x4D000000|0x4D000000} poke=0x4D000060:{0|0x4D100000}
// PON_TEST: poke=0x4D100008:{10|0xFFF0} poke=0x4D000054:{0|0x41A00000|0x42C80000} poke=0x4F000784:{0|0x4B100000}
// PON_TEST: poke=0x4F000780:{0|0x4B200000} poke=0x4F0007D8:{0|0x4D000000} out=0x00071332:ecx@0x6D8:{0}
// PON_TEST: deref=0x0007AF15:4:4 argmask=0x00069505:1:0
PON_FUNC(0x0008000B) u8 __thiscall SkAI_SetAction(SkAI* self, s32 id, u8 checked, u8 main, u8 stopAll) {
    if (id < 0) {
        AnimEdError("tried to start action with ID -1 - catch it in the debugger");
        return 0;
    }
    SK_FIELD(u8, self, 0x5E3) |= 4;
    if (checked) {
        if (SK_FIELD(u8, self, 0x5D6) & 2)
            return 0;
        if (self->m_694 == 11)
            return 0;
        u8* a = (u8*)self->anim;
        if (a != NULL && SK_FIELD(u8*, a, 0x60) != NULL
            && (f32)((s32)SK_FIELD(s16, SK_FIELD(u8*, a, 0x60), 8) + 2) > SK_FIELD(f32, a, 0x54))
            return 0;
    } else {
        if (self->chainParent != NULL)
            SkAI_Unchain(self->chainParent);
        if (self->chainNext != NULL)
            SkAI_Unchain(self);
        if (stopAll) {
            while (SK_FIELD(SkAnimInst*, self, 0x6D8) != NULL)
                SkAI_StopAnim(self, SK_FIELD(SkAnimInst*, self, 0x6D8));
        }
    }
    u8* action = (u8*)SkAI_FindAction(self, id);
    if (action == NULL) {
        AnimEdError("Unused action ID %d\n", id);
        return 0;
    }
    u8* v = SkAI_BestVariant(self, action);
    if (v == NULL)
        return 0;
    u32 fl = SK_FIELD(u32, self, 0x5D8) | 0x80;
    if (main)
        fl |= 0x8000000;
    SkAnimInst* inst = (SkAnimInst*)self->anim;
    if (inst == NULL)
        inst = Sk_IdleInst(self, v);
    SkAI_RunEvents(self, inst, SK_FIELD(u8*, v, 0x30), 0, 0, &fl);
    return 1;
}

// Starts action `id` (variant `variant`) now: its animation, or for an action
// without animations its events; `checked` refuses while busy, else with
// `unchain` the chain partners are released into action 1. Records the
// action's name in the history (+0x524, 16 entries); returns the playing
// animation.
// PON_TEST: conv=thiscall args={5|0xFFFFFFFF|7},{0xFFFFFFFF|2},{0|1},{0|1} ret=ptr seeds=256
// PON_TEST: stub=0x0006B2BF:{0|0x4D300000|0x4D300000} stub=0x0006DBA8:{0|0x4D400000|0x4D400000} poke=0x4D400030:0x40100000
// PON_TEST: poke=0x4D400024:{0|0x03000000} poke=0x4F000350:{0|0xFFFFFFE0|0} poke=0x4F0006D5:{0|0x200|0}
// PON_TEST: poke=0x4F000794:{0|11|5} poke=0x4F0007D4:{0|0x4D000000|0x4D000000} poke=0x4D000060:{0|0x4D100000}
// PON_TEST: poke=0x4D100008:{10|0xFFF0} poke=0x4D000054:{0|0x41A00000|0x42C80000} poke=0x4F000784:{0|0x4B100000}
// PON_TEST: poke=0x4F000780:{0|0x4B200000} poke=0x002FBDB0:{0|0x4CA00000} deref=0x0007AF15:4:4
// PON_TEST: poke=0x4B100684:0 poke=0x4B100680:0 poke=0x4B200684:0 poke=0x4B200680:0
PON_FUNC(0x0008016C) SkAnimInst* __thiscall SkAI_StartAction(SkAI* self, s32 id, s32 variant, u8 unchain, u8 checked) {
    if (id < 0) {
        AnimEdError("tried to start action with ID -1 - catch it in the debugger");
        return NULL;
    }
    if (SK_FIELD(s32, self, 0x250) < -10)
        return NULL;
    if (checked) {
        if (SK_FIELD(u8, self, 0x5D6) & 2)
            return NULL;
        if (self->m_694 == 11)
            return NULL;
        u8* a = (u8*)self->anim;
        if (a != NULL && SK_FIELD(u8*, a, 0x60) != NULL
            && (f32)((s32)SK_FIELD(s16, SK_FIELD(u8*, a, 0x60), 8) + 2) > SK_FIELD(f32, a, 0x54))
            return NULL;
    } else if (unchain) {
        SkAI* p = self->chainParent;
        if (p != NULL) {
            SkAI_Unchain(p);
            SkAI_StartAction(p, 1, -1, 1, 0);
        }
        SkAI* n = self->chainNext;
        if (n != NULL) {
            SkAI_Unchain(self);
            SkAI_StartAction(n, 1, -1, 1, 0);
        }
    }
    u8* action = (u8*)SkAI_FindAction(self, id);
    if (action == NULL)
        return NULL;
    u8* v = SkAI_BestVariant(self, action);
    if (v == NULL)
        return NULL;
    const char** hist = &SK_FIELD(const char*, self, 0x524);
    for (s32 i = 15; i != 0; i--)
        hist[i] = hist[i - 1];
    hist[0] = g_actionNames_002FBDB0 != NULL ? g_actionNames_002FBDB0[id] : g_skEmptyName_0027F6FF;
    if (SK_FIELD(u8, v, 0x27) != 0)
        return SkAI_StartAnim(self, v, variant, unchain);
    u32 fl = SK_FIELD(u32, self, 0x5D8) | 0x80;
    SkAnimInst* inst = (SkAnimInst*)self->anim;
    if (inst == NULL)
        inst = Sk_IdleInst(self, v);
    SkAI_RunEvents(self, inst, SK_FIELD(u8*, v, 0x30), 0, 0, &fl);
    if (self->anim == NULL)
        SkAI_SetAction(self, 1, 0, 0, 0);
    return (SkAnimInst*)self->anim;
}

// A hit reaction: stores the hit's angle (turned round, +0x69C/+0x6A8) and
// height (+0x6A4), sets the actor's +0x3DC to -50 and starts action `id`
// (checked, except for the actions 0xCE5 and 0xC90).
// PON_TEST: conv=thiscall args={0xCE5|0xC90|7},float,{0|0x43480000|0xC3480000|0x43960000|0xC3C80000} ret=bool seeds=128
PON_FUNC(0x00080328) u8 __thiscall SkAI_HitReaction(SkAI* self, s32 id, f32 height, f32 angle) {
    f32 a = angle + 180.0f;
    while (a > 180.0f)
        a = a - 360.0f;
    while (-180.0f > a)
        a = a + 360.0f;
    SkActor* actor = self->actor;
    SK_FIELD(f32, self, 0x69C) = a;
    SK_FIELD(f32, self, 0x6A8) = a;
    SK_FIELD(f32, self, 0x6A4) = height;
    SK_FIELD(f32, self, 0x6A0) = 0.0f;
    SK_FIELD(s32, actor, 0x3DC) = -50;
    if (id == 0xCE5 || id == 0xC90)
        return SkAI_SetAction(self, id, 0, 0, 0);
    return SkAI_SetAction(self, id, 1, 0, 0);
}

// DebugDrawSweep with nine arguments (the empty debug-draw stub another call
// site uses with five).
void Sk_DebugDraw9_00023ECD(s32 colour, s32 a, const Vec3* p, f32 radius, f32 b, f32 c, s32 d, s32 e, f32 size);
PON_REF(0x00023ECD, &Sk_DebugDraw9_00023ECD);

// The vertical gap to `o` less 130 (0 within 130).
static inline f32 Sk_CrowdGapY(f32 dy) {
    if (dy > 130.0f)
        return dy - 130.0f;
    f32 up = dy + 130.0f;
    if (-130.0f > dy)
        return up;
    return 0.0f;
}

// Crowd handling once a frame: an idle AI with a target (state bit 4) turns
// to it; AIs within 70 (state 0x15, any faction) push this one away (twice;
// the push +0x854 builds up to 1); while the animation's +0x47 bit 0x80 is
// set, an AI found 90 around the probe offset (+0x2D0) in reach is knocked
// into hit reaction 0x9DA (its angle from the two headings and +0x2C0).
// PON_FIXTURE crowd: poke=0x002EF594:0x4A400000 poke=0x4A400314:{0|0|0|4} poke=0x4F0007D4:{0|0x4D000000|0x4D000000}
// PON_FIXTURE crowd: poke=0x4D000060:{0|0x4D710000} poke=0x4D710008:{10|0xFFFB} poke=0x4D000054:{0|0x41A00000}
// PON_FIXTURE crowd: poke=0x4D000044:{0|0x10000000|0x80000000|0x90000000|0x80000000} poke=0x4F0006D4:{0|4|0x200|0x400000|0x40000|0x8004|4}
// PON_FIXTURE crowd: poke=0x4F000784:{0|0|0x4B100000} poke=0x4F000780:{0|0|0x4B200000} poke=0x4F000774:{0|0|0x4B100000}
// PON_FIXTURE crowd: poke=0x4F000760:{0|0x4B100000} poke=0x4F0006F8:{0|0x40000} poke=0x4F00051C:0x4C000000
// PON_FIXTURE crowd: poke=0x4C000088:{0|0|0x21|0x20|1} poke=0x4F000954:{0|0x3F000000|0x3F800000} poke=0x4F00078C:{0|0x4B100000}
// PON_FIXTURE crowd: poke=0x002EEC5C:0x4A800000 poke=0x4A8002B0:{0x3D088889|0x3F800000|0x41200000}
// PON_FIXTURE crowd: stub=0x000692AC:{0|1|2|1} out=0x000692AC:8@0:{0x4B100000|0x4B200000} out=0x000692AC:8@4:{0x4B200000|0x4B100000}
// PON_FIXTURE crowd: poke=0x4B1006D4:{0|0x4D700000|0x4D700000} poke=0x4B2006D4:{0|0x4D700000} poke=0x4D700044:{0|0x10000000|0x80000000|0}
// PON_FIXTURE crowd: poke=0x4B10041C:0x4C100000 poke=0x4B20041C:0x4C100000 poke=0x4C100088:{0|0|0x20|1} poke=0x4C100144:0x4C610000
// PON_FIXTURE crowd: poke=0x4C610044:{7|3|6|7} poke=0x4B100854:{0x3F000000|0x3F800000} poke=0x4B200854:{0x3F800000|0}
// PON_FIXTURE crowd: poke=0x4B100070:{0|0x41200000|0x43480000} poke=0x4B100074:{0|0x43200000|0xC3200000|0x42C80000}
// PON_FIXTURE crowd: poke=0x4B100078:{0|0x41F00000} poke=0x4F000170:0 poke=0x4F000174:0 poke=0x4F000178:0
// PON_FIXTURE crowd: stub=0x00056CF8:f{0|100|1000000} stub=0x0002E04A:f{1|0.5|20} stub=0x000680A4:f{0|90|-45}
// PON_FIXTURE crowd: deref=0x000692AC:0:12 deref=0x00023ECD:2:12
// PON_TEST: conv=thiscall ret=void use=crowd seeds=1024
PON_FUNC(0x000803C3) void __thiscall SkAI_UpdateCrowd(SkAI* self) {
    if (SK_FIELD(s32, g_skDebugSettings_002EF594, 0x314) == 4)
        return;
    u8 hitting = 0;
    u8* a = (u8*)self->anim;
    if (a != NULL && SK_FIELD(u8*, a, 0x60) != NULL && (f32)SK_FIELD(s16, SK_FIELD(u8*, a, 0x60), 8) >= SK_FIELD(f32, a, 0x54))
        hitting = 1;
    u32 f = self->flags5D4;
    if (!(f & 0x400200)) {
        SkAI* t = SK_FIELD(SkAI*, self, 0x660);
        if (self->chainParent == NULL && self->chainNext == NULL && SK_FIELD(SkAI*, self, 0x674) == NULL && (f & 4) && !hitting
            && t != NULL && !(f & 0x40C200)) {
            s32 stick = Sk_FloatBits(Sk_Fld(SK_FIELD(f32, self, 0x5E4)));
            SK_FIELD(u8, self, 0x5FA) &= 0xFB;
            SkAI_TurnTowardsLimited(self, &t->pos, 0.0f, (SK_FIELD(u32, self, 0x5F8) & 0x40000) >> 18, 1, stick);
        }
        if (SK_FIELD(u8, self->actor, 0x88) & 0x21) {
            SK_FIELD(f32, self, 0x854) = 0.0f;
        } else {
            if (!hitting) {
                a = (u8*)self->anim;
                if (a == NULL || !(SK_FIELD(u8, a, 0x47) & 0x10)) {
                    for (s32 i = 0; i < 2; i++) {
                        SkAI* list[1];
                        if (SkAI_FindActorsInRange(self, &self->pos, 120.0f, 0x15, -110.0f, 180.0f, 1, 0, 1, list, NULL) == 0)
                            break;
                        SkAI* o = list[0];
                        u8* oa = (u8*)o->anim;
                        if (oa != NULL && (SK_FIELD(u8, oa, 0x47) & 0x10))
                            break;
                        Vec3 d = o->pos;
                        f32 dy = d.y - self->pos.y;
                        d.x = d.x - self->pos.x;
                        d.z = d.z - self->pos.z;
                        d.y = Sk_CrowdGapY(dy);
                        f32 r2 = (d.z * d.z + d.x * d.x) + d.y * d.y;
                        if (r2 >= 4900.0f)
                            break;
                        f32 rr = r2;
                        if (0.0099999998f > r2)
                            rr = 0.0099999998f;
                        if (self->chainParent != NULL || self->chainNext != NULL || oa == NULL || (SK_FIELD(u8, oa, 0x47) & 0x80)
                            || (SK_FIELD(u8, o->actor, 0x88) & 0x20))
                            continue;
                        f32 dist = (f32)Crt_sqrt_001F91A8((double)rr);
                        f32 k = SK_FIELD(f32, self, 0x854) / dist * (70.0f - dist) * SK_FIELD(f32, o, 0x854);
                        f32 mz = d.z * k;
                        f32 mx = d.x * k;
                        f32 my = k * d.y;
                        Vec3* tp = &self->target;
                        tp->x = tp->x - mx;
                        tp->y = tp->y - my;
                        tp->z = tp->z - mz;
                        Vec3* q = &self->m_73C;
                        q->x = q->x - mx;
                        q->y = q->y - my;
                        q->z = q->z - mz;
                        self->pos.x = self->pos.x - mx;
                        self->pos.y = self->pos.y - my;
                        self->pos.z = self->pos.z - mz;
                        if (4.0f > (mz * mz + mx * mx) + my * my)
                            break;
                    }
                }
            }
            x87 t87 = (x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0) * (x87)0.1f
                      + (x87)SK_FIELD(f32, self, 0x854);
            SK_FIELD(f32, self, 0x854) = (f32)t87;
            if (t87 > (x87)1.0f)
                SK_FIELD(f32, self, 0x854) = 1.0f;
        }
    }
    if (SK_FIELD(u8, self->actor, 0x88) & 0x21)
        return;
    a = (u8*)self->anim;
    if (a == NULL || !(SK_FIELD(u8, a, 0x47) & 0x80))
        return;
    for (s32 i = 0; i < 2; i++) {
        // The original tests the probe +0x2C4 in the first pass but uses +0x2D0 in both.
        const Vec3* probe = i == 0 ? &SK_FIELD(Vec3, self, 0x2C4) : &SK_FIELD(Vec3, self, 0x2D0);
        if (SkVec3_LengthSq_00056CF8(probe) > (x87)90000.0f)
            continue;
        Vec3 dir = SK_FIELD(Vec3, self, 0x2D0);
        const f32* m = self->matrix;
        Vec3 p;
        p.x = ((m[8] * dir.z + m[4] * dir.y) + dir.x * m[0]) + self->pos.x;
        p.y = ((m[9] * dir.z + m[5] * dir.y) + m[1] * dir.x) + self->pos.y;
        p.z = ((m[10] * dir.z + m[6] * dir.y) + m[2] * dir.x) + self->pos.z;
        Sk_DebugDraw9_00023ECD(0xA, 0, &p, 90.0f, 0.0f, 0.0f, 0, 0, 5.0f);
        SkAI* list[2];
        s32 n = SkAI_FindActorsInRange(self, &p, 90.0f, 0x15, -110.0f, 180.0f, 2, 0, 1, list, NULL);
        if (n == 0)
            return;
        SkAI* o = list[0];
        if (o == SK_FIELD(SkAI*, self, 0x68C)) {
            if (n == 1)
                return;
            o = list[1];
            list[0] = o;
        }
        u8* oa = (u8*)o->anim;
        if (oa != NULL && (SK_FIELD(u8, oa, 0x47) & 0x10))
            return;
        Vec3 d = o->pos;
        f32 dy = d.y - self->pos.y;
        d.x = d.x - self->pos.x;
        d.z = d.z - self->pos.z;
        d.y = Sk_CrowdGapY(dy);
        f32 r2 = (d.z * d.z + d.x * d.x) + d.y * d.y;
        if (r2 >= 4900.0f)
            return;
        if (0.0099999998f > r2)
            r2 = 0.0099999998f;
        SkActor* oact = o->actor;
        u32 type = SK_FIELD(u32, oact->typeInfo, 0x44) & 0xFF;
        if (type == 3 || type == 6)
            continue;
        if (!(8100.0f > r2))
            continue;
        if (SK_FIELD(u8, oact, 0x88) & 1)
            continue;
        if (SK_FIELD(u8, self->actor, 0x88) & 0x20)
            continue;
        f32 ho = (f32)Vec3_HeadingXDegrees((Vec3*)o->matrix);
        x87 ang = (x87)180.0f - ((x87)ho - Vec3_HeadingXDegrees((Vec3*)self->matrix)) + (x87)SK_FIELD(f32, self, 0x2C0);
        f32 hy = SK_FIELD(f32, self, 0x758) - list[0]->pos.y;
        SkAI_HitReaction(list[0], 0x9DA, hy, (f32)ang);
    }
}

// ---------------------------------------------------------------------------
// The per-frame update (0x00080A50).

// Freeze switches next to the events switch (bytes; set elsewhere): 0x002FBE01
// marks the state changed every frame, 0x002FBE02 skips the AI updates.
PON_DATA(0x002FBE01) u8 g_skStateDirty_002FBE01;
PON_DATA(0x002FBE02) u8 g_skNoUpdate_002FBE02;
// The game pointers' +4 copied while an AI plays nothing (.data, -6 initially).
PON_DATA(0x002D07A0) s32 g_skIdleStamp_002D07A0 = -6;
// The NIM rim script running (another file).
extern void* g_skNimRim_0030F780;
PON_REF(0x0030F780, &g_skNimRim_0030F780);
// Actor_HeldRight / Actor_HeldLeft (another file): the objects in the hands
// (their +0x16C is the hand matrix).
u8* Sk_HeldRight_000B5077(SkActor* actor);
PON_REF(0x000B5077, &Sk_HeldRight_000B5077);
u8* Sk_HeldLeft_000B5059(SkActor* actor);
PON_REF(0x000B5059, &Sk_HeldLeft_000B5059);
struct SkPlayerFlags {
    bool IsFlag98Set_00047D78(s32 bit);
};
PON_REF(0x00047D78, &SkPlayerFlags::IsFlag98Set_00047D78);
struct SkAIHeaderDeath {
    void OnDeath_000917D4(s32 a, s32 b);
};
PON_REF(0x000917D4, &SkAIHeaderDeath::OnDeath_000917D4);

// Counts down a vehicle-like link's +0x490 (bit 0x2 of +0x8B cleared, bit 0x10 at 0).
static inline void Sk_LinkCooldown(SkAI* self, u32 off) {
    if (SK_FIELD(u8*, self->actor, off) == NULL)
        return;
    SK_FIELD(u8, SK_FIELD(u8*, self->actor, off), 0x8B) &= 0xFD;
    f32* p = &SK_FIELD(f32, SK_FIELD(u8*, self->actor, off), 0x490);
    *p = (f32)((x87)*p - (x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0));
    p = &SK_FIELD(f32, SK_FIELD(u8*, self->actor, off), 0x490);
    if (0.0f > *p) {
        *p = 0.0f;
        SK_FIELD(u8, SK_FIELD(u8*, self->actor, off), 0x8B) &= 0xEF;
    }
}

// Raises a blend (+off) by its rate (+off + 4) per frame; at 1 it stops.
static inline void Sk_BlendUp(SkAI* self, u32 off) {
    x87 t = (x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0)
                * (x87)SK_FIELD(f32, self, off + 4)
            + (x87)SK_FIELD(f32, self, off);
    SK_FIELD(f32, self, off) = (f32)t;
    if (t > (x87)1.0f) {
        SK_FIELD(f32, self, off) = 1.0f;
        SK_FIELD(f32, self, off + 4) = 0.0f;
    }
}

// Clears a reference to an AI that is out of play (+0x5D5 bit 2).
static inline void Sk_DropDead(SkAI** p) {
    if (*p != NULL && (SK_FIELD(u8, *p, 0x5D5) & 2))
        *p = NULL;
}

// Moves a stored point (+cur) towards its goal (+goal) as its timer (+timer)
// runs down by `dt`.
static inline void Sk_EasePoint(SkAI* self, u32 timer, u32 goal, u32 cur, f32 dt) {
    f32 t = SK_FIELD(f32, self, timer);
    if (t == 0.0f)
        return;
    t = t - dt;
    SK_FIELD(f32, self, timer) = t;
    if (0.0f > t) {
        SK_FIELD(f32, self, timer) = 0.0f;
        SK_FIELD(u32, self, cur) = SK_FIELD(u32, self, goal);
        SK_FIELD(u32, self, cur + 4) = SK_FIELD(u32, self, goal + 4);
        SK_FIELD(u32, self, cur + 8) = SK_FIELD(u32, self, goal + 8);
        return;
    }
    f32 k = t / (t + dt);
    SK_FIELD(f32, self, cur) = SK_FIELD(f32, self, cur) - SK_FIELD(f32, self, goal);
    SK_FIELD(f32, self, cur + 4) = SK_FIELD(f32, self, cur + 4) - SK_FIELD(f32, self, goal + 4);
    SK_FIELD(f32, self, cur + 8) = SK_FIELD(f32, self, cur + 8) - SK_FIELD(f32, self, goal + 8);
    SK_FIELD(f32, self, cur) = SK_FIELD(f32, self, cur) * k;
    SK_FIELD(f32, self, cur + 4) = k * SK_FIELD(f32, self, cur + 4);
    SK_FIELD(f32, self, cur + 8) = k * SK_FIELD(f32, self, cur + 8);
    SK_FIELD(f32, self, cur) = SK_FIELD(f32, self, goal) + SK_FIELD(f32, self, cur);
    SK_FIELD(f32, self, cur + 4) = SK_FIELD(f32, self, goal + 4) + SK_FIELD(f32, self, cur + 4);
    SK_FIELD(f32, self, cur + 8) = SK_FIELD(f32, self, goal + 8) + SK_FIELD(f32, self, cur + 8);
}

// The AI's update once a frame: hands, sound positions, look target, timers,
// blends, stun and slow motion, dead references, pending action events, the
// animations (at most 16), gravity and velocity, the scripted move (+0x6AC),
// root motion, crowd, focus points, the strafe angle, the old animations
// (at most 10) and the return to action 1 at the end of the animation.
// PON_FIXTURE update: poke=0x4F000770:{0|0x4B100000} poke=0x4B100668:{0x4F000100|0} poke=0x4F00051C:0x4C000000 poke=0x4C000144:0x4C600000
// PON_FIXTURE update: poke=0x4C600048:0x4C620000 poke=0x4C620040:{0x4C800000|0x4C800000|0} poke=0x4F0006B8:0x4C800000 poke=0x4F0006DC:{0|2|6|3}
// PON_FIXTURE update: poke=0x002EA6D8:0x4AB00000 poke=0x4F0004EC:{0xFFFF|0x10005} poke=0x4F0004F0:{0xFFFF|0x20007} poke=0x4F0007D4:{0|0x4D000000|0x4D000000|0x4D000000}
// PON_FIXTURE update: poke=0x4F000350:{0|0|0xFFFFFFEC} poke=0x002EEC54:0x4A000000 poke=0x4A000000:{0|0x10} poke=0x002FBE02:{0|0|0|0|1}
// PON_FIXTURE update: poke=0x4C0003E0:{0|0x4C300000} poke=0x4C300008:{0|0x4C100000} poke=0x4C100178:0x4B100000 poke=0x4B10041C:0x4C100000
// PON_FIXTURE update: poke=0x4C100144:0x4C610000 poke=0x4C610000:0 stub=0x000B5077:{0|0x4C400000} stub=0x000B5059:{0|0x4C400000}
// PON_FIXTURE update: poke=0x4C40016C:0x4C500000 poke=0x4F0006F0:0x00023F1D stub=0x00023F1D:f{0|1|2} deref=0x00023F1D:2:4
// PON_FIXTURE update: poke=0x4C000420:{0|0x4C900000} poke=0x4C00041C:{0|0x4C910000} poke=0x4C900490:{0|0x3F800000} poke=0x4C910490:{0|0x3F800000}
// PON_FIXTURE update: poke=0x4F0002A4:{0|0x3F800000} poke=0x4F0002A0:{0|0x3F000000} poke=0x4F0002BC:{0|0x3F800000} poke=0x4F0002B8:{0|0x3F000000}
// PON_FIXTURE update: poke=0x4F0002C0:{0|0x3F800000|0x40000000} poke=0x4F0002C4:{0|0x3F800000|0x40000000|0xBF800000}
// PON_FIXTURE update: poke=0x4F0006E0:{0|0x40|0xC0|0xC3|0x1|0x80000|0x1010|0x40000} poke=0x4F0006D4:{0|4|0x800000|0x400000|0x80000|0x400000|0x20000|0x100}
// PON_FIXTURE update: poke=0x002EF594:0x4A400000 poke=0x4A400314:{0|3|1} poke=0x002CF220:0x4A600000 stub=0x00047D78:{0|1}
// PON_FIXTURE update: poke=0x4D000034:0x4D100000 poke=0x4D100028:{0|0x00400300|0x00400800|0x00000800} poke=0x4D100014:{0|0xBF800000} poke=0x4D100020:{0|0x43C80000}
// PON_FIXTURE update: poke=0x4C000088:{0|0x10} poke=0x4C00016C:{0|0x4C200000} poke=0x4F0003BC:{0|0x42C80000|0x41A00000}
// PON_FIXTURE update: poke=0x4F000784:{0|0|0x4B100000} poke=0x4F000780:{0|0|0x4B200000} poke=0x4B2005D8:{0|0x40000000} poke=0x4F0006D8:{0|0x40000000|0x04000000|0x10000}
// PON_FIXTURE update: poke=0x4F000340:{0|0x3F000000|0x41200000} poke=0x002EEC5C:0x4A800000 poke=0x4A8002B0:{0x3D088889|0x3F800000|0x3F7D70A4}
// PON_FIXTURE update: poke=0x4C0000A0:{0|0x4000} poke=0x4F0003B4:{0|0x3F800000|0x41200000} poke=0x4F0003B8:{0|0x3D000000|0x41200000}
// PON_FIXTURE update: poke=0x4F000774:{0|0x4B100000} poke=0x4F000768:{0|0x4B100000|0x4B200000} poke=0x4F00076C:{0|0x4B200000} poke=0x4F000764:{0|0x4B100000}
// PON_FIXTURE update: poke=0x4F000760:{0|0x4B200000} poke=0x4B1005D4:{0|0x200} poke=0x4B2005D4:{0|0x200} poke=0x4F000754:{0|0x3F800000|0x3F000000|0xBF800000}
// PON_FIXTURE update: poke=0x4F000790:{0|0|0xFFFFFFFF|0x4D300000} poke=0x4D000050:{0|0xBF800000} poke=0x002FBE01:{0|0|1} poke=0x4F0006C8:{0|4}
// PON_FIXTURE update: poke=0x4D000208:{0|0x4D500000} poke=0x4D500208:{0|0x4D000000} poke=0x4D00020C:0 poke=0x4F0007D8:{0x4D000000|0x4D500000} poke=0x4D50020C:{0x4D000000|0} poke=0x002FBDC0:{0|0|-1}
// PON_FIXTURE update: poke=0x4F000348:{0|0x3F800000|0xBF800000} poke=0x4F000344:{0|0x3F000000} poke=0x4F000480:{0|2|8|1} poke=0x4F000330:{0|0x3F333333}
// PON_FIXTURE update: poke=0x4F0007AC:{0xBF800000|0|0x40A00000|0x3C000000} poke=0x4F0007B0:{0|0x3F800000} poke=0x4F0007B4:{0|0x3F800000} poke=0x4F0007B8:{0|0x3F800000}
// PON_FIXTURE update: poke=0x4F0006F8:{0|2|8|0x80} poke=0x4F000404:{0|0x3F800000|0x41200000} poke=0x4F000420:{0|0x3F800000|0x41200000} poke=0x4F000424:{0|0x3F800000|0x41200000}
// PON_FIXTURE update: poke=0x4D000054:{0|0x3F800000|0x41200000|0x44C80000} poke=0x4D000058:{0|0x447A4000} poke=0x4D000038:{0|0x4D200000} poke=0x4D20002E:{30|0}
// PON_FIXTURE update: poke=0x4F0003CC:{0|0x3F800000} poke=0x4F0003D8:{0|0x3F000000} poke=0x4F000464:{0|0x3F800000|0xBF800000} poke=0x4F00075C:{0|0x43C80000|0xC3C80000|0xBF800000|0x3F800000}
// PON_FIXTURE update: poke=0x4F000514:{0|5} poke=0x4F000518:{0|0x3F800000} poke=0x4F0007DC:{0|0|11} out=0x00071332:ecx@0x6DC:{0} poke=0x0030F780:{0|1}
// PON_FIXTURE update: stub=0x0002E04A:f{1|0.5|2} deref=0x0007AF15:4:4 poke=0x002EECA4:{0x3D088889|0x3F800000}
// PON_FIXTURE update: out=0x000713E4:0@0x54:{0|0x3F800000|0x41200000|0x44C80000}
// PON_TEST: conv=thiscall ret=void use=update seeds=2048
PON_FUNC(0x00080A50) void __thiscall SkAI_Update(SkAI* self) {
    SkAI** pa = &SK_FIELD(SkAI*, self, 0x670);
    if (*pa != NULL && SK_FIELD(SkAI*, *pa, 0x668) != self)
        *pa = NULL;
    if ((void*)self->model != SK_FIELD(void*, SK_FIELD(u8*, self->actor->typeInfo, 0x48), 0x40))
        SkAI_InitSkeleton(self);
    u32 v = SK_FIELD(u32, self, 0x5DC);
    if ((u8)(v & 2) == 2)
        v |= 4;
    else
        v &= 0xFFFFFFFB;
    SK_FIELD(u32, self, 0x5DC) = v;
    SK_FIELD(u32, self, 0x5DC) &= 0xFFFFFFFC;
    SkNP3_Ensure_00022E10();
    SkNP3* np = g_skNP3_002EA6D8;
    u16* slot = &SK_FIELD(u16, self, 0x3EC);
    for (s32 n = 8; n != 0; n--, slot += 2) {
        u16 id = slot[0];
        if (id == 0xFFFF || (u32)id == 0xFFFFFFFF)
            continue;
        SkActor* actor = self->actor;
        np->SetPosition_000CAF7C(id, slot[1], Sk_Fld(SK_FIELD(f32, actor, 0xCC)), Sk_Fld(SK_FIELD(f32, actor, 0xD0)),
                                 Sk_Fld(SK_FIELD(f32, actor, 0xD4)));
    }
    if (self->anim == NULL && SK_FIELD(s32, self, 0x250) >= -10)
        g_skIdleStamp_002D07A0 = SK_FIELD(s32, g_skGamePointers_002EEC54, 4);
    if (g_skNoUpdate_002FBE02 != 0)
        return;
    SK_FIELD(f32, self, 0x1C4) = SK_FIELD(f32, self, 0x1C4) - 0.1f;
    SK_FIELD(f32, self, 0x1C0) = SK_FIELD(f32, self, 0x1C0) - 0.1f;
    SkActor* actor = self->actor;
    u8* grab = SK_FIELD(u8*, actor, 0x3E0);
    if (grab != NULL && SK_FIELD(SkActor*, grab, 8) != NULL && !(self->flags5D4 & 4)) {
        SkAI* o = SK_FIELD(SkActor*, grab, 8)->ai;
        SK_FIELD(SkAI*, self, 0x660) = o;
        if (!(SK_FIELD(u8, g_skGamePointers_002EEC54, 0) & 0x10)) {
            SkActor* oa = o->actor;
            if (oa->typeInfo->m_2C == actor->typeInfo->m_2C)
                oa->brain->faction->Check_0009C298(actor->brain->faction);
        }
    }
    u8* held = Sk_HeldRight_000B5077(self->actor);
    if (held != NULL) {
        Mat4_Assign_00056CDB((Mat4*)((u8*)self + 0x80), SK_FIELD(const Mat4*, held, 0x16C));
        SK_FIELD(f32, self, 0x1C0) = SK_FIELD(f32, self, 0x1C0) + 0.2f;
        held = Sk_HeldLeft_000B5059(self->actor);
        if (held != NULL) {
            Mat4_Assign_00056CDB((Mat4*)((u8*)self + 0xC0), SK_FIELD(const Mat4*, held, 0x16C));
            SK_FIELD(f32, self, 0x1C4) = SK_FIELD(f32, self, 0x1C4) + 0.2f;
        }
    }
    {
        f32 c;
        if (0.0f > SK_FIELD(f32, self, 0x1C4))
            c = 0.0f;
        else
            c = SK_FIELD(f32, self, 0x1C4) > 1.0f ? 1.0f : SK_FIELD(f32, self, 0x1C4);
        u8 neg = 0.0f > SK_FIELD(f32, self, 0x1C0);
        SK_FIELD(f32, self, 0x1C4) = c;
        if (neg)
            c = 0.0f;
        else
            c = SK_FIELD(f32, self, 0x1C0) > 1.0f ? 1.0f : SK_FIELD(f32, self, 0x1C0);
        SK_FIELD(f32, self, 0x1C0) = c;
    }
    {
        // The look target (callback event 0x91 returns a Vec3 pointer in ST0's bits)
        // eased into the AI's frame (+0x1D4).
        s32 tmp = 0;
        f32 r = (f32)self->m_5F0(0x91, self, (s32)&tmp);
        Vec3 look = *(const Vec3*)Sk_FloatBits(r);
        const f32* m = self->matrix;
        f32 dx = look.x - self->pos.x;
        f32 dy = look.y - self->pos.y;
        f32 dz = look.z - self->pos.z;
        f32 lx = ((m[2] * dz + m[1] * dy) + m[0] * dx) - SK_FIELD(f32, self, 0x1D4);
        f32 ly = ((m[6] * dz + m[5] * dy) + m[4] * dx) - SK_FIELD(f32, self, 0x1D8);
        f32 lz = ((m[10] * dz + m[9] * dy) + m[8] * dx) - SK_FIELD(f32, self, 0x1DC);
        SK_FIELD(f32, self, 0x1D4) = lx * 0.30000001f + SK_FIELD(f32, self, 0x1D4);
        SK_FIELD(f32, self, 0x1D8) = ly * 0.30000001f + SK_FIELD(f32, self, 0x1D8);
        SK_FIELD(f32, self, 0x1DC) = lz * 0.30000001f + SK_FIELD(f32, self, 0x1DC);
    }
    static const u16 timers[] = {0x27C, 0x278, 0x280, 0x284, 0x288, 0x28C, 0x294, 0x264, 0x260, 0x268, 0x26C, 0x270, 0x274, 0x290, 0x298, 0x86C};
    for (u32 i = 0; i < sizeof(timers) / sizeof(timers[0]); i++)
        SK_FIELD(f32, self, timers[i]) = SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0) + SK_FIELD(f32, self, timers[i]);
    Sk_LinkCooldown(self, 0x420);
    Sk_LinkCooldown(self, 0x41C);
    SK_FIELD(f32, self, 0x24C) = SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0) + SK_FIELD(f32, self, 0x24C);
    Sk_BlendUp(self, 0x1A0);
    Sk_BlendUp(self, 0x1B8);
    u32 stick = SK_FIELD(u32, self, 0x5E0);
    if (stick & 0x40)
        SK_FIELD(f32, self, 0x1E0) = 0.0f;
    else
        SK_FIELD(f32, self, 0x1E0) = (f32)((x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0)
                                           + (x87)SK_FIELD(f32, self, 0x1E0));
    if (SK_FIELD(u8, self, 0x5D6) & 0x80)
        SK_FIELD(f32, self, 0x1E4) = 0.0f;
    else
        SK_FIELD(f32, self, 0x1E4) = (f32)((x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0)
                                           + (x87)SK_FIELD(f32, self, 0x1E4));
    SK_FIELD(s32, self, 0x64C) = 1;
    SK_FIELD(void*, self, 0x2A4) = NULL;
    SK_FIELD(f32, self, 0x2A8) = 10000.0f;
    SK_FIELD(f32, self, 0x2AC) = 10000.0f;
    SK_FIELD(f32, self, 0x2B0) = 10000.0f;
    if ((u8)(stick & 0xC0) == 0xC0)
        SK_FIELD(u32, self, 0x5E0) = stick & 0xFFFFFF7F;
    u32 g = SK_FIELD(u32, self, 0x5E0);
    if (g & 0xF)
        g |= 0x8000;
    else
        g &= 0xFFFF7FFF;
    SK_FIELD(u32, self, 0x5E0) = g;
    f32 frame0 = 0.0f;
    if (self->anim != NULL)
        frame0 = self->anim->frame;
    if (SK_FIELD(s32, g_skDebugSettings_002EF594, 0x314) == 0)
        SkAI_UpdatePhysicsState(self);
    if (SK_FIELD(u8, self, 0x5E2) & 8) {
        if (((SkPlayerFlags*)g_skPlayer_002CF220)->IsFlag98Set_00047D78(0x1B) && !(SK_FIELD(u8, g_skGamePointers_002EEC54, 0) & 0x10))
            SK_FIELD(u8, self, 0x5D5) |= 1;
    } else {
        u8* a = (u8*)self->anim;
        if (a != NULL && (SK_FIELD(u8, SK_FIELD(u8*, a, 0x34), 0x2A) & 0x40) && (SK_FIELD(u8, self, 0x5D5) & 1))
            SkAI_EndSlowMotion(self);
    }
    if (SK_FIELD(u8, self, 0x5D6) & 0x40) {
        u32* af = &SK_FIELD(u32, self->actor, 0x88);
        if (!(*af & 0x10)) {
            *af |= 0x10;
            SkAIHeaderDeath* brain = SK_FIELD(SkAIHeaderDeath*, self->actor, 0x16C);
            if (brain != NULL)
                brain->OnDeath_000917D4(SK_FIELD(s32, brain, 0x1D8), 0);
        }
        f32 st = SK_FIELD(f32, self, 0x2BC) + g_skFrameTime_002EECA4;
        SK_FIELD(f32, self, 0x2BC) = st;
        if (self->chainParent == NULL && self->chainNext == NULL) {
            if (st >= 90.0f)
                SK_FIELD(u8, self, 0x5D5) |= 2;
        } else if (st >= 20.0f) {
            SK_FIELD(f32, self, 0x2BC) = 20.0f;
        }
    } else {
        SK_FIELD(f32, self, 0x2BC) = 0.0f;
    }
    {
        // Damping of the turn speeds (+0x6C4..+0x6D0) for the frame time.
        x87 cm = (x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0);
        f32 cmf = (f32)cm;
        f32 k;
        if ((x87)1.0f > cm)
            k = 1.0f - cmf * 0.10000002f;
        else
            k = 0.89999998f;
        SK_FIELD(f32, self, 0x6C4) = k * SK_FIELD(f32, self, 0x6C4);
        SK_FIELD(f32, self, 0x6C8) = k * SK_FIELD(f32, self, 0x6C8);
        f32 k2 = 1.0f - (1.0f - k) * 0.2f;
        SK_FIELD(f32, self, 0x6CC) = SK_FIELD(f32, self, 0x6CC) * k2;
        SK_FIELD(f32, self, 0x6D0) = SK_FIELD(f32, self, 0x6D0) * k2;
    }
    {
        // The slow-motion target (+0x238 towards +0x23C over +0x240 frames).
        bool done = false;
        if (SK_FIELD(f32, self, 0x240) > 0.0f) {
            f32* ft = &SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0);
            if (SK_FIELD(f32, self, 0x240) > *ft) {
                SK_FIELD(f32, self, 0x238) = (SK_FIELD(f32, self, 0x23C) - SK_FIELD(f32, self, 0x238)) / SK_FIELD(f32, self, 0x240) * *ft
                                             + SK_FIELD(f32, self, 0x238);
                SK_FIELD(f32, self, 0x240) = SK_FIELD(f32, self, 0x240) - SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0);
                done = true;
            } else {
                SK_FIELD(f32, self, 0x240) = 0.0f;
            }
        }
        if (!done)
            SK_FIELD(u32, self, 0x238) = SK_FIELD(u32, self, 0x23C);
    }
    actor = self->actor;
    if (SK_FIELD(u32, actor, 0xA0) & 0x2004000)
        SK_FIELD(f32, self, 0x2B4) = 0.0f;
    if (SK_FIELD(f32, self, 0x2B4) > 0.0f) {
        x87 t = (x87)SK_FIELD(f32, self, 0x2B4) - (x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0);
        SK_FIELD(f32, self, 0x2B4) = (f32)t;
        if ((x87)0.0f > t)
            SK_FIELD(f32, self, 0x2B4) = 0.0f;
        SK_FIELD(u32, actor, 0xA0) &= 0xFFD8F3F0;
        SK_FIELD(u32, self, 0x5E0) &= 0xFFD8F3F0;
        SK_FIELD(u32, self->actor, 0xB8) &= 0x40F400;
        SK_FIELD(u32, self->actor, 0xC0) &= 0x40F400;
        SK_FIELD(u32, self->actor, 0xBC) = 0;
        SK_FIELD(u32, self->actor, 0xC4) = 0;
    }
    if (self->stunTime != 0.0f) {
        x87 t = (x87)self->stunTime - (x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0);
        self->stunTime = (f32)t;
        if ((x87)0.0f >= t) {
            SK_FIELD(u8, self, 0x5D5) &= 0xFB;
            self->stunTime = 0.0f;
        } else {
            SK_FIELD(u8, self, 0x5D5) |= 4;
        }
        SK_FIELD(u32, self, 0x5E0) &= 0xDA084000;
    }
    Sk_DropDead(&SK_FIELD(SkAI*, self, 0x674));
    {
        SkAI* t = SK_FIELD(SkAI*, self, 0x668);
        if (t != NULL && (SK_FIELD(u8, t, 0x5D5) & 2)) {
            SkAI* r = SK_FIELD(SkAI*, self, 0x66C);
            SK_FIELD(f32, self, 0x2AC) = 10000.0f;
            SK_FIELD(SkAI*, self, 0x668) = r;
            if (r != NULL) {
                SK_FIELD(SkAI*, self, 0x660) = r;
                Sk_CheckAlly(self, r);
                SK_FIELD(SkAI*, self, 0x66C) = NULL;
            } else {
                SK_FIELD(SkAI*, self, 0x66C) = NULL;
            }
        }
    }
    Sk_DropDead(&SK_FIELD(SkAI*, self, 0x66C));
    Sk_DropDead(&SK_FIELD(SkAI*, self, 0x664));
    {
        f32 c = SK_FIELD(f32, self, 0x654);
        if (c >= 0.0f) {
            c = c - 1.0f;
            SK_FIELD(f32, self, 0x654) = c;
            if (0.0f > c) {
                SK_FIELD(f32, self, 0x654) = 0.0f;
                SK_FIELD(s32, self, 0x650) = 0;
            }
        }
    }
    s32 saved738 = SK_FIELD(s32, self, 0x738);
    SK_FIELD(s32, self, 0x738) = -1;
    u8* pend = SK_FIELD(u8*, self, 0x690);
    if (pend != NULL) {
        // A pending action (-1: none) runs its events on the playing animation.
        if (pend != (u8*)-1 && self->anim != NULL) {
            u32 fl = SK_FIELD(u32, self, 0x5D8) | 0x80;
            if (0.0f > SK_FIELD(f32, self->anim, 0x50))
                SK_FIELD(f32, self->anim, 0x50) = 0.0f;
            SkAI_RunEvents(self, (SkAnimInst*)self->anim, SK_FIELD(u8*, SK_FIELD(u8*, self, 0x690), 0x30), 0, 0, &fl);
        }
        SK_FIELD(u8*, self, 0x690) = NULL;
    }
    {
        // State change detection: +0x5E0 bit 0x4000000 while anything changed.
        u32 f5d4 = self->flags5D4;
        SK_FIELD(u32, self, 0x5D0) &= 0xFBFFFFFF;
        SK_FIELD(u32, self, 0x5E0) &= 0xFBFFFFFF;
        u32 d0 = SK_FIELD(u32, self, 0x5D0);
        u32 e0 = SK_FIELD(u32, self, 0x5E0);
        if (SK_FIELD(u32, self, 0x5C8) != f5d4 || SK_FIELD(u32, self, 0x5CC) != SK_FIELD(u32, self, 0x5D8) || d0 != e0
            || g_skStateDirty_002FBE01 != 0 || (e0 & 0x40000))
            SK_FIELD(u32, self, 0x5E0) = e0 | 0x4000000;
        SK_FIELD(u32, self, 0x5CC) = SK_FIELD(u32, self, 0x5D8);
        SK_FIELD(u32, self, 0x5C8) = f5d4;
        SK_FIELD(u32, self, 0x5D0) = SK_FIELD(u32, self, 0x5E0);
    }
    {
        s32 cnt = 0;
        SkAnimInst* e = (SkAnimInst*)self->anim;
        while (e != NULL) {
            cnt++;
            if (cnt > 16)
                break;
            SkAnimInst* nx = SK_FIELD(SkAnimInst*, e, 0x208);
            SK_FIELD(SkAI*, self, 0x664) = NULL;
            SkAI_UpdateAnim(self, e);
            SK_FIELD(SkAnimInst*, self, 0x6E8) = NULL;
            if (g_skAnimUpdateDepth < 0)
                break;
            if (nx != NULL ? SK_FIELD(SkAnimInst*, nx, 0x20C) == e : SK_FIELD(SkAnimInst*, self, 0x6D8) == e)
                SK_FIELD(u8, e, 0x45) &= 0xEF;
            e = nx;
        }
    }
    {
        // Gravity blend (+0x244 by +0x248), clamped to [0, 1].
        x87 t = (x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0)
                    * (x87)SK_FIELD(f32, self, 0x248)
                + (x87)SK_FIELD(f32, self, 0x244);
        f32 tf = (f32)t;
        SK_FIELD(f32, self, 0x244) = tf;
        f32 c;
        if (!(t > (x87)1.0f) && 0.0f > tf)
            c = 0.0f;
        else
            c = tf > 1.0f ? 1.0f : tf;
        SK_FIELD(f32, self, 0x244) = c;
    }
    SkAI_ApplyVelocity(self);
    u8 slaveFree = self->chainParent != NULL && !(SK_FIELD(u32, self, 0x5D8) & 0x40000000);
    u8 masterFree = self->chainNext != NULL && !(SK_FIELD(u32, self->chainNext, 0x5D8) & 0x40000000);
    if (SK_FIELD(u8, self, 0x5F8) & 2)
        SK_FIELD(u32, self->actor, 0x88) |= 1;
    if (!slaveFree && !(SK_FIELD(u8, self, 0x5F8) & 2) && g_skActionKinds_002858D0[SK_FIELD(u32, self, 0x380)].m_01[0] != 0
        && SK_FIELD(f32, self, 0x230) != 0.0f && (masterFree || !(SK_FIELD(f32, self, 0x6AC) >= 0.0f)))
        SK_FIELD(u32, self->actor, 0x88) &= 0xFFFFFFFD;
    else
        SK_FIELD(u32, self->actor, 0x88) |= 2;
    if (SK_FIELD(s32, self, 0x738) != saved738)
        SK_FIELD(u8, self, 0x5F8) |= 0x80;
    if (SK_FIELD(f32, self, 0x6AC) >= 0.0f) {
        // The scripted move (SkAI_SetMotion): +0x6B0 per frame to the target
        // point and +0x73C, turns +0x6BC (placement) and +0x6C0.
        f32 cmf = (f32)((x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0));
        f32 step;
        f32 rest;
        if ((x87)cmf > (x87)SK_FIELD(f32, self, 0x6AC)) {
            step = SK_FIELD(f32, self, 0x6AC);
            rest = -1.0f;
        } else {
            rest = SK_FIELD(f32, self, 0x6AC) - cmf;
            step = cmf;
        }
        SK_FIELD(f32, self, 0x6AC) = rest;
        if (slaveFree || masterFree)
            SK_FIELD(u8, self, 0x5F8) |= 0x80;
        if (SK_FIELD(f32, self, 0x6B0) != 0.0f || SK_FIELD(f32, self, 0x6B4) != 0.0f || SK_FIELD(f32, self, 0x6B8) != 0.0f) {
            SK_FIELD(f32, self, 0x208) = 0.0f;
            SK_FIELD(f32, self, 0x210) = 0.0f;
            if (!(SK_FIELD(u8, self, 0x5F8) & 8))
                SK_FIELD(f32, self, 0x20C) = 0.0f;
            f32 mx = SK_FIELD(f32, self, 0x6B0);
            f32 my = SK_FIELD(f32, self, 0x6B4);
            f32 mz = SK_FIELD(f32, self, 0x6B8);
            self->target.x = mx * step + self->target.x;
            self->target.y = self->target.y + my * step;
            self->target.z = self->target.z + mz * step;
            mx = SK_FIELD(f32, self, 0x6B0);
            my = SK_FIELD(f32, self, 0x6B4);
            mz = SK_FIELD(f32, self, 0x6B8);
            self->m_73C.x = mx * step + self->m_73C.x;
            self->m_73C.y = my * step + self->m_73C.y;
            self->m_73C.z = mz * step + self->m_73C.z;
        }
        Mat4_RotateRowsY((Mat4*)self->matrix, 0.0f - SK_FIELD(f32, self, 0x6BC) * step);
        SkAI_TurnDegrees(self, 0.0f - SK_FIELD(f32, self, 0x6C0) * step);
    }
    SkAI_ApplyRootMotion(self);
    SkAI_UpdateCrowd(self);
    Sk_DropDead(&SK_FIELD(SkAI*, self, 0x660));
    if (self->anim != NULL) {
        // Eases the focus points (+0x2F8 to +0x2EC over +0x304, +0x314 to
        // +0x308 over +0x320) by the frames played, blends the two focus
        // directions.
        f32 dfr = self->anim->frame - frame0;
        if (0.0f >= dfr || dfr > 8.0f) {
            if (!(SK_FIELD(f32, SK_FIELD(u8*, (u8*)self->anim, 0x34), 0x14) >= 0.0f))
                dfr = 0.0f;
            else
                dfr = (f32)((x87)((SkWsAI*)self)->ChainMax238_0002E04A() * (x87)SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0));
        }
        Sk_EasePoint(self, 0x304, 0x2EC, 0x2F8, dfr);
        Sk_EasePoint(self, 0x320, 0x308, 0x314, dfr);
        f32 w324 = 0.0f;
        f32 t324 = SK_FIELD(f32, self, 0x324);
        if (t324 != 0.0f) {
            t324 = t324 - dfr;
            SK_FIELD(f32, self, 0x324) = t324;
            if (0.0f > t324)
                SK_FIELD(f32, self, 0x324) = 0.0f;
            else
                w324 = t324 / (t324 + dfr);
        }
        Vec3* p2c4 = &SK_FIELD(Vec3, self, 0x2C4);
        SK_FIELD(u32, self, 0x2DC) = ((u32*)p2c4)[0];
        SK_FIELD(u32, self, 0x2E0) = ((u32*)p2c4)[1];
        SK_FIELD(u32, self, 0x2E4) = ((u32*)p2c4)[2];
        SkAI_BlendFocus(self, p2c4, g_skActionKinds_002858D0[SK_FIELD(u32, self, 0x380)].a, Sk_Fld(SK_FIELD(f32, self, 0x2E8)), Sk_Fld(w324));
        Vec3* p2d0 = &SK_FIELD(Vec3, self, 0x2D0);
        SkAI_BlendFocus(self, p2d0, g_skActionKinds_002858D0[SK_FIELD(u32, self, 0x380)].b, Sk_Fld(SK_FIELD(f32, self, 0x2E8)), Sk_Fld(w324));
        if (!(SK_FIELD(u8, self, 0x5DB) & 4)) {
            ((u32*)p2d0)[0] = ((u32*)p2c4)[0];
            if (SK_FIELD(f32, self, 0x2CC) > SK_FIELD(f32, self, 0x2D8))
                SK_FIELD(u32, self, 0x2D8) = SK_FIELD(u32, self, 0x2CC);
        }
    }
    if (SK_FIELD(u8, self, 0x5DA) & 1) {
        SK_FIELD(s32, self, 0x384) = 0;
        u8* a = (u8*)self->anim;
        if (a == NULL || g_skActionKinds_002858D0[SK_FIELD(u8, SK_FIELD(u8*, a, 0x34), 0x29)].flag == 0)
            SK_FIELD(u32, self, 0x35C) = ((u32*)&self->pos)[1];
    }
    if (SK_FIELD(s32, g_skDebugSettings_002EF594, 0x314) == 3)
        self->flags5D4 = (self->flags5D4 & 0xFDEFFF7E) | 4;
    {
        f32* p = &SK_FIELD(f32, self, 0x364);
        if (SK_FIELD(u8, self, 0x5E1) & 0x10) {
            if (0.0f > *p)
                *p = 0.0f;
            *p = g_skFrameTime_002EECA4 + *p;
        } else {
            if (*p > 0.0f)
                *p = 0.0f;
            *p = *p - g_skFrameTime_002EECA4;
        }
    }
    {
        u8* a = (u8*)self->anim;
        if (a != NULL && SK_FIELD(f32, SK_FIELD(u8*, a, 0x34), 0x20) >= 360.0f) {
            // Actions without their own direction let the strafe angle decay.
            if (SK_FIELD(f32, self, 0x65C) > 180.0f) {
                f32 s = SK_FIELD(f32, self, 0x65C);
                do
                    s = s - 360.0f;
                while (s > 180.0f);
                SK_FIELD(f32, self, 0x65C) = s;
            }
            if (-180.0f > SK_FIELD(f32, self, 0x65C)) {
                f32 s = SK_FIELD(f32, self, 0x65C);
                do
                    s = s + 360.0f;
                while (-180.0f > s);
                SK_FIELD(f32, self, 0x65C) = s;
            }
            Sk_DecayStrafe(self, g_skFrameTime_002EECA4);
        }
    }
    if (SK_FIELD(s32, self, 0x414) != 0) {
        f32 v4 = SK_FIELD(f32, self, 0x418) - SK_FIELD(f32, g_skViewport_002EEC5C, 0x2B0) * 0.5f;
        SK_FIELD(f32, self, 0x418) = v4;
        if (0.0f > v4)
            SK_FIELD(s32, self, 0x414) = 0;
    }
    if (self->actor != NULL) {
        SK_FIELD(u32, self->actor, 0xC0) = 0;
        SK_FIELD(u32, self->actor, 0xC4) = 0;
    }
    while (SK_FIELD(s32, self, 0x6DC) > 10) {
        // Too many animations: stop the oldest fading one (else the oldest).
        SkAnimInst* last = SK_FIELD(SkAnimInst*, self, 0x6D8);
        SkAnimInst* victim = last;
        for (SkAnimInst* e = last; e != NULL; e = SK_FIELD(SkAnimInst*, e, 0x20C)) {
            if (e != (SkAnimInst*)self->anim && 0.0f > SK_FIELD(f32, e, 0x50)) {
                victim = e;
                break;
            }
        }
        SkAI_StopAnim(self, victim);
    }
    if (g_skNimRim_0030F780 == NULL && !(SK_FIELD(u8, self, 0x5D6) & 0x40)) {
        u8* a = (u8*)self->anim;
        if (a != NULL && SK_FIELD(u8*, a, 0x38) != NULL) {
            f32 n = (f32)SK_FIELD(s16, SK_FIELD(u8*, a, 0x38), 0x2E);
            if (SK_FIELD(f32, a, 0x54) > n + 1000.0f && n + 1003.0f > SK_FIELD(f32, a, 0x58))
                SkAI_StartAction(self, 1, -1, 1, 0);
        }
    }
    if ((SK_FIELD(u8, self, 0x5E0) & 0x10) || (SK_FIELD(u8, self, 0x5D6) & 8)) {
        u8* a = (u8*)self->anim;
        if (a != NULL && SK_FIELD(u8*, a, 0x38) != NULL
            && SK_FIELD(f32, a, 0x54) > (f32)((s32)SK_FIELD(s16, SK_FIELD(u8*, a, 0x38), 0x2E) + 5))
            SkAI_StartAction(self, 1, -1, 1, 0);
    }
}
