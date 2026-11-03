// VectorMath.cpp - vector helpers: angles, lerps, normalization, look-at and
// quaternion matrices, segment/sphere/triangle/plane tests and a sine table
// (0x00112C57-0x00114856).
//
// Translation unit bounds (see docs/findings/VectorMath.md):
//   * it starts after the quaternion methods (thiscall on a 16-byte (x,y,z,w),
//     0x0011283D-0x00112C3D), which follow Perlin-noise code (0x00112721,
//     0x001127C4) and the matrix methods;
//   * it ends where SU_DataSet code starts (0x00114857, string compare for the
//     data-set map; 0x00114872 suDataSet::vf00; SU_DataSet_Registration.h).
//   * its globals sit together in .bss: the MatrixTransform at 0x0030BFD0
//     (constructed by 0x00113512 from the dynamic initializer 0x00219294) and the
//     sine table at 0x0030C028 (filled by 0x001136A0), right before SU_DataSet's.
// The file name is not known; the directory is probably Z:\M3\Code\SU\sumath
// (hypothesis: other files refer to z:\m3\code\su\sumath\..\SU_CommonFunctions.h).
//
// Float code: scalar SSE, except where MSVC kept a value on the x87 stack (a
// float returned in ST0, CRT double results, and a few functions computed on
// the x87 stack); those are written with the x87 type so they round where the
// original rounds. Comparisons are written so that NaN takes the same branch
// as in the original (e.g. `!(r > 0)` where MSVC used `ja` to skip).
#include "VectorMath.h"

extern "C" {
double sqrt(double x);
double sin(double x);
double cos(double x);
}

// acos(x) with x clamped to [-1, 1] (other file); returns the CRT's ST0 result.
x87 Acos_00023F1D(f32 x);
PON_REF(0x00023F1D, &Acos_00023F1D);
// 1 if a.z * b.x - a.x * b.z > 0, else -1 (the XZ twin of Vec2_CrossSign; other file).
x87 Vec3_CrossSignXZ_000832F9(const Vec3* a, const Vec3* b);
PON_REF(0x000832F9, &Vec3_CrossSignXZ_000832F9);
// Same body as Vec3_DistanceSq, another copy (other file).
x87 Vec3_DistanceSq_00017DC0(const Vec3* a, const Vec3* b);
PON_REF(0x00017DC0, &Vec3_DistanceSq_00017DC0);
// |a - b| < 1e-6 (other file).
bool FloatNearlyEqual_00022D7B(f32 a, f32 b);
PON_REF(0x00022D7B, &FloatNearlyEqual_00022D7B);

static const f32 kRadToDeg = 0x1.ca5dcp+5f;   // 57.2957763671875f
static const f32 kDegToRad = 0x1.1df46ap-6f;  // 0.0174532924f

PON_DATA(0x0030C028) f32 g_sinTable[0x500];

// ---- test fixtures ----------------------------------------------------------------
// Pointer arguments are 0x40000100 + i * 0x100000; `this` is 0x4F000100.
// Component values: 0, +-1, +-0.5, +-0.7071, +-3, +-1.1 (inexact products), 2, +-8192 and +-2^35
// (sums that round in float and on the x87 stack), NaN, a denormal, -0.
// PON_FIXTURE a: poke=0x40000100:{0|0x3F800000|0xBF800000|0x3F000000|0xBF3504F3|0x40400000|0x3F8CCCCD|0x40000000|0x46000000|0xD1000000|0x51000000|0x7FC00000|1|0x80000000}
// PON_FIXTURE a: poke=0x40000104:{0|0x3F800000|0xBF800000|0x3F000000|0xBF3504F3|0x40400000|0x3F8CCCCD|0x40000000|0x46000000|0xD1000000|0x51000000|0x7FC00000|1|0x80000000}
// PON_FIXTURE a: poke=0x40000108:{0|0x3F800000|0xBF800000|0x3F000000|0xBF3504F3|0x40400000|0x3F8CCCCD|0x40000000|0x46000000|0xD1000000|0x51000000|0x7FC00000|1|0x80000000}
// PON_FIXTURE b: poke=0x40100100:{0|0x3F800000|0xBF800000|0x3F000000|0x3F3504F3|0xC0400000|0xBF8CCCCD|0x40000000|0xC6000000|0x51000000|0xD1000000|0x7FC00000|1|0x80000000}
// PON_FIXTURE b: poke=0x40100104:{0|0x3F800000|0xBF800000|0x3F000000|0x3F3504F3|0xC0400000|0xBF8CCCCD|0x40000000|0xC6000000|0x51000000|0xD1000000|0x7FC00000|1|0x80000000}
// PON_FIXTURE b: poke=0x40100108:{0|0x3F800000|0xBF800000|0x3F000000|0x3F3504F3|0xC0400000|0xBF8CCCCD|0x40000000|0xC6000000|0x51000000|0xD1000000|0x7FC00000|1|0x80000000}
// PON_FIXTURE c: poke=0x40200100:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBF3504F3|0x40400000|0x3F8CCCCD|0x46000000|0x51000000|0x7FC00000|1}
// PON_FIXTURE c: poke=0x40200104:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBF3504F3|0x40400000|0x3F8CCCCD|0x46000000|0x51000000|0x7FC00000|1}
// PON_FIXTURE c: poke=0x40200108:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBF3504F3|0x40400000|0x3F8CCCCD|0x46000000|0x51000000|0x7FC00000|1}
// PON_FIXTURE d: poke=0x40300100:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0x3F3504F3|0xC0400000|0xBF8CCCCD|0xC6000000|0xD1000000|0x7FC00000|1}
// PON_FIXTURE d: poke=0x40300104:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0x3F3504F3|0xC0400000|0xBF8CCCCD|0xC6000000|0xD1000000|0x7FC00000|1}
// PON_FIXTURE d: poke=0x40300108:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0x3F3504F3|0xC0400000|0xBF8CCCCD|0xC6000000|0xD1000000|0x7FC00000|1}
// PON_FIXTURE e: poke=0x40400100:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0x3F3504F3|0xC0400000|0x3F8CCCCD|0x46000000|0x7FC00000}
// PON_FIXTURE e: poke=0x40400104:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0x3F3504F3|0xC0400000|0x3F8CCCCD|0x46000000|0x7FC00000}
// PON_FIXTURE e: poke=0x40400108:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0x3F3504F3|0xC0400000|0x3F8CCCCD|0x46000000|0x7FC00000}
// Sums that cancel (+-2^70 products against 1 or 1.21), for association order.
// PON_FIXTURE big: poke=0x40000100:{0x51000000|0xD1000000|0x51000000|0xD1000000|0x3F800000|0x3F8CCCCD|0x46000000|0x40000000|0|0x7FC00000}
// PON_FIXTURE big: poke=0x40000104:{0x51000000|0xD1000000|0x51000000|0xD1000000|0x3F800000|0x3F8CCCCD|0x46000000|0x40000000|0|0x7FC00000}
// PON_FIXTURE big: poke=0x40000108:{0x51000000|0xD1000000|0x51000000|0xD1000000|0x3F800000|0x3F8CCCCD|0x46000000|0x40000000|0|0x7FC00000}
// PON_FIXTURE big: poke=0x40100100:{0x51000000|0xD1000000|0x51000000|0xD1000000|0x3F800000|0x3F8CCCCD|0x46000000|0x40000000|0|0x7FC00000}
// PON_FIXTURE big: poke=0x40100104:{0x51000000|0xD1000000|0x51000000|0xD1000000|0x3F800000|0x3F8CCCCD|0x46000000|0x40000000|0|0x7FC00000}
// PON_FIXTURE big: poke=0x40100108:{0x51000000|0xD1000000|0x51000000|0xD1000000|0x3F800000|0x3F8CCCCD|0x46000000|0x40000000|0|0x7FC00000}
// Squares that only round together (8192^2 + 2^2 + 2^2), and zero vectors.
// PON_FIXTURE len: poke=0x40000100:{0|0|0x46000000|0x40000000|0x40000000|0x3F8CCCCD|0x7FC00000}
// PON_FIXTURE len: poke=0x40000104:{0|0|0x46000000|0x40000000|0x40000000|0x3F8CCCCD|0x7FC00000}
// PON_FIXTURE len: poke=0x40000108:{0|0|0x46000000|0x40000000|0x40000000|0x3F8CCCCD|0x7FC00000}
// Differences 2^35 and 7: 2^70 + 49 + 49 rounds differently by association.
// PON_FIXTURE dist: poke=0x40000100:{0x51000000|0x41000000|0x41000000|0x3F8CCCCD|0|0x7FC00000}
// PON_FIXTURE dist: poke=0x40000104:{0x51000000|0x41000000|0x41000000|0x3F8CCCCD|0|0x7FC00000}
// PON_FIXTURE dist: poke=0x40000108:{0x51000000|0x41000000|0x41000000|0x3F8CCCCD|0|0x7FC00000}
// PON_FIXTURE dist: poke=0x40100100:{0x3F800000|0x3F800000|0|0xD1000000}
// PON_FIXTURE dist: poke=0x40100104:{0x3F800000|0x3F800000|0|0xD1000000}
// PON_FIXTURE dist: poke=0x40100108:{0x3F800000|0x3F800000|0|0xD1000000}
// `this` as a vector.
// PON_FIXTURE self: poke=0x4F000100:{0|0x3F800000|0xBF800000|0x3F000000|0xBF000000|0xBF3504F3|0x40400000|0x3F8CCCCD|0x7FC00000|1}
// PON_FIXTURE self: poke=0x4F000104:{0|0x3F800000|0xBF800000|0x3F000000|0xBF000000|0xBF3504F3|0x40400000|0x3F8CCCCD|0x7FC00000|1}
// PON_FIXTURE self: poke=0x4F000108:{0|0x3F800000|0xBF800000|0x3F000000|0xBF000000|0xBF3504F3|0x40400000|0x3F8CCCCD|0x7FC00000|1}

// ---- angles -------------------------------------------------------------------------
// PON_TEST: args=ptr,ptr ret=double use=a use=b
PON_FUNC(0x00112C57) x87 Vec2_CrossSign(const Vec2* a, const Vec2* b) {
    f32 sign = a->x * b->y - a->y * b->x > 0.0f ? 1.0f : -1.0f;
    return sign;
}

// PON_TEST: conv=thiscall ret=double use=self
PON_FUNC(0x00112C99) x87 Vec2::HeadingDegrees() const {
    Vec2 n = *this;
    n.Normalize_00022716();
    if (y > 0.0f)
        return Acos_00023F1D(n.x) * kRadToDeg;
    return Acos_00023F1D(n.x) * -kRadToDeg;
}

// PON_TEST: conv=thiscall ret=double use=self
PON_FUNC(0x00112CEF) x87 Vec2::HeadingDegreesUnit() const {
    if (y > 0.0f)
        return Acos_00023F1D(x) * kRadToDeg;
    return Acos_00023F1D(x) * -kRadToDeg;
}

// PON_TEST: args=ptr,ptr ret=double use=a use=b
PON_FUNC(0x00112D1D) x87 Vec2_SignedAngleDegrees(const Vec2* a, const Vec2* b) {
    f32 dot = a->y * b->y + a->x * b->x;
    if (dot > 1.0f)
        return 0.0f;
    if (dot < -1.0f)
        return -180.0f;
    f32 angle = (f32)Acos_00023F1D(dot);
    return Vec2_CrossSign(a, b) * angle * kRadToDeg;
}

// PON_TEST: args=ptr,ptr ret=double use=a use=b
PON_FUNC(0x00112D8F) x87 Vec3_SignedAngleDegrees(const Vec3* a, const Vec3* b) {
    f32 dot = a->z * b->z + a->y * b->y + a->x * b->x;
    if (dot > 1.0f)
        return 0.0f;
    if (dot < -1.0f)
        return -180.0f;
    f32 angle = (f32)Acos_00023F1D(dot);
    return Vec3_CrossSignXZ_000832F9(a, b) * angle * kRadToDeg;
}

// PON_TEST: args=ptr,ptr ret=double use=a use=b
PON_FUNC(0x00112E0F) x87 Vec3_AngleDegrees(const Vec3* a, const Vec3* b) {
    f32 dot = a->z * b->z + a->y * b->y + a->x * b->x;
    if (dot > 1.0f)
        return 0.0f;
    if (dot < -1.0f)
        return -180.0f;
    return Acos_00023F1D(dot) * kRadToDeg;
}

// Rotates this around `axis` (through the origin): into the frame of a look-at
// matrix along the axis, a rotation in that frame's XY plane, and back. The
// sine gets the unrounded radians, the cosine the float-rounded value (MSVC
// kept the product on the x87 stack for the first call only).
// PON_TEST: conv=thiscall args=ptr,float ret=void seeds=128 use=self
// PON_TEST: stub=0x0004CA81:0x40500100 stub=0x0002DFFA:0x40600100
// PON_TEST: poke=0x40500100:float poke=0x40500104:float poke=0x40500108:float
PON_FUNC(0x00112E7C) void Vec3::RotateAboutAxis(const Vec3* axis, f32 degrees) {
    Mat4 basis;
    Vec3 result;
    Vec3 origin = {0.0f, 0.0f, 0.0f};
    Vec3 up = {0.0f, 1.0f, 0.0f};
    basis.LookAt(&origin, axis, &up);
    *this = *basis.Transform_0004CA81(&result, this);
    x87 radians = (x87)degrees * kDegToRad;
    f32 s = (f32)sin((double)radians);
    f32 c = (f32)cos((double)(f32)radians);
    f32 x0 = x;
    x = x0 * c - s * y;
    y = x0 * s + c * y;
    *this = *basis.InvTransform_0002DFFA(&result, this);
}

// ---- Vec3 basics ----------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,ptr ret=float use=a use=b seeds=256
PON_FUNC(0x00112F5E) f32 Vec3::SetDirection(const Vec3* from, const Vec3* to) {
    x = to->x - from->x;
    y = to->y - from->y;
    z = to->z - from->z;
    f32 length = x * x + y * y + z * z;
    if (length != 0.0f) {
        length = (f32)sqrt(length);
        f32 inv = 1.0f / length;
        x *= inv;
        y *= inv;
        z *= inv;
    }
    return length;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00113018) Vec2 Vec3::XZ() const {
    Vec2 r;
    r.x = x;
    r.y = z;
    return r;
}

// PON_TEST: args=ptr,float,ptr,ptr ret=ptr use=b use=c seeds=256
PON_FUNC(0x0011302D) Vec3 Vec3_Lerp(f32 t, const Vec3* a, const Vec3* b) {
    Vec3 r;
    r.x = (b->x - a->x) * t + a->x;
    r.y = (b->y - a->y) * t + a->y;
    r.z = (b->z - a->z) * t + a->z;
    return r;
}

// Interpolates the height and the horizontal direction separately and keeps
// the result a unit vector: (dir_xz * sqrt(1 - y^2), y).
// PON_TEST: args=ptr,float,ptr,ptr ret=ptr use=c use=d seeds=256
PON_FUNC(0x0011308C) Vec3 Vec3_LerpDirection(f32 t, const Vec3* a, const Vec3* b) {
    Vec3 flat;
    flat.x = (b->x - a->x) * t + a->x;
    flat.y = 0.0f;
    flat.z = (b->z - a->z) * t + a->z;
    f32 y = (b->y - a->y) * t + a->y;
    flat.Normalize_00023E46();
    f32 rest = 1.0f - y * y;
    if (!(rest > 0.0f))  // MSVC's `ja` skip: NaN also takes 0.5
        rest = 0.5f;
    f32 s = (f32)sqrt(rest);
    Vec3 r;
    r.x = flat.x * s;
    r.y = y;
    r.z = flat.z * s;
    return r;
}

// PON_TEST: args=ptr,ptr ret=void use=a use=b seeds=256
PON_FUNC(0x0011316A) void Vec3_Add(Vec3* a, const Vec3* b) {
    a->x += b->x;
    a->y += b->y;
    a->z += b->z;
}

// PON_TEST: args=ptr,ptr,ptr ret=void use=b use=c seeds=256
PON_FUNC(0x0011319D) void Vec3_SubTo(Vec3* out, const Vec3* a, const Vec3* b) {
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

// PON_TEST: args=ptr,ptr ret=void use=a use=b seeds=256
PON_FUNC(0x001131D4) void Vec3_Sub(Vec3* a, const Vec3* b) {
    a->x -= b->x;
    a->y -= b->y;
    a->z -= b->z;
}

// PON_TEST: args=ptr,float ret=void use=a seeds=256
PON_FUNC(0x00113207) void Vec3_Scale(Vec3* a, f32 s) {
    a->x *= s;
    a->y *= s;
    a->z *= s;
}

// PON_TEST: args=ptr,ptr,ptr,float ret=void use=b use=c seeds=256
PON_FUNC(0x0011323A) void Vec3_MulAdd(Vec3* out, const Vec3* a, const Vec3* b, f32 s) {
    out->x = a->x + b->x * s;
    out->y = a->y + b->y * s;
    out->z = a->z + b->z * s;
}

// PON_TEST: args=ptr,ptr,float ret=void use=a use=b seeds=256
PON_FUNC(0x00113281) void Vec3_AddScaled(Vec3* a, const Vec3* b, f32 s) {
    a->x += b->x * s;
    a->y += b->y * s;
    a->z += b->z * s;
}

// x87 (fld/fmul/faddp), returned unrounded.
// PON_TEST: args=ptr ret=double use=big seeds=512
PON_FUNC(0x001132C5) x87 Vec3_LengthSq(const Vec3* a) {
    return (x87)a->x * a->x + (x87)a->y * a->y + (x87)a->z * a->z;
}

// PON_TEST: args=ptr,ptr ret=double use=dist seeds=512
PON_FUNC(0x001132E8) x87 Vec3_DistanceSq(const Vec3* a, const Vec3* b) {
    x87 dx = (x87)a->x - b->x;
    x87 dy = (x87)a->y - b->y;
    x87 dz = (x87)a->z - b->z;
    return dz * dz + dy * dy + dx * dx;
}

// PON_TEST: args=ptr,ptr,ptr ret=void use=a use=b seeds=256
PON_FUNC(0x00113317) void Vec3_Cross(const Vec3* a, const Vec3* b, Vec3* out) {
    out->x = a->y * b->z - a->z * b->y;
    out->y = a->z * b->x - a->x * b->z;
    out->z = a->x * b->y - a->y * b->x;
}

// PON_TEST: args=ptr,ptr ret=double use=dist seeds=512
PON_FUNC(0x00113376) x87 Vec3_DistanceSqXZ(const Vec3* a, const Vec3* b) {
    x87 dx = (x87)a->x - b->x;
    x87 dz = (x87)a->z - b->z;
    return dz * dz + dx * dx;
}

// Squared distance from p to segment ab; 1e6 when p projects outside it.
// PON_TEST: args=ptr,ptr,ptr ret=double seeds=128 use=a use=b use=c
PON_FUNC(0x00113397) x87 Vec3_SegmentDistanceSq(const Vec3* p, const Vec3* a, const Vec3* b) {
    f32 dx = b->x - a->x;
    f32 dy = b->y - a->y;
    f32 dz = b->z - a->z;
    f32 t = ((p->z - a->z) * dz + (p->y - a->y) * dy + (p->x - a->x) * dx) / (dz * dz + dx * dx + dy * dy);
    if (t < 0.0f || t > 1.0f)
        return 1000000.0f;
    f32 ez = a->z + dz * t - p->z;
    f32 ex = a->x + dx * t - p->x;
    f32 ey = a->y + dy * t - p->y;
    return (x87)ez * ez + (x87)ex * ex + (x87)ey * ey;
}

// PON_TEST: conv=thiscall ret=double use=self
PON_FUNC(0x00113490) x87 Vec3::HeadingDegrees() const {
    if (z > 0.0f)
        return Acos_00023F1D(x) * kRadToDeg;
    return Acos_00023F1D(x) * -kRadToDeg;
}

// PON_TEST: args=ptr ret=double use=a
PON_FUNC(0x001134BE) x87 Vec3_PitchDegrees(const Vec3* v) {
    return 90.0f - Acos_00023F1D(v->y) * kRadToDeg;
}

// ---- matrices -------------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr
// PON_TEST: out=0x00110EFC:1@0:float out=0x00110EFC:1@4:float out=0x00110EFC:1@8:float
PON_FUNC(0x001134DC) Vec3 Mat4::InvTransformed(const Vec3* v) const {
    Vec3 tmp;
    InvTransform(v, &tmp);
    Vec3 r;
    r.x = tmp.x;
    r.y = tmp.y;
    r.z = tmp.z;
    return r;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00113512) MatrixTransform::MatrixTransform()
    : matrix(Vec4{1.0f, 0.0f, 0.0f, 0.0f}, Vec4{0.0f, 1.0f, 0.0f, 0.0f}, Vec4{0.0f, 0.0f, 1.0f, 0.0f},
             Vec4{0.0f, 0.0f, 0.0f, 1.0f}) {
    rot.x = 1.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    rot.w = 0.0f;
    matrix.m[7] = 1.0f;
    valid = 1;
}

// Rebuilds the rotation part from `rot` and applies the scale kept in m[7]
// to rows 0-2. The scale is re-read as it changes: m[7] itself becomes s^2 and
// row 2 is scaled by s^2 (as in the original).
// PON_TEST: conv=thiscall ret=void poke=0x4F00011C:{0x3F800000|0x40000000|0x3F000000|0|0x7FC00000|0xBF800000}
PON_FUNC(0x001135B8) void MatrixTransform::Update() {
    matrix.SetRotation(&rot);
    if (matrix.m[7] != 1.0f) {
        for (int i = 0; i < 12; i++)
            matrix.m[i] *= matrix.m[7];
    }
    valid = 1;
}

// ---- misc -----------------------------------------------------------------------
// PON_TEST: args=float ret=double
PON_FUNC(0x00113689) x87 InvSqrt(f32 x) {
    return 1.0f / (x87)sqrt(x);
}

// 1024 steps over 360 degrees (360 / 1024 = 0.3515625), then 256 more so that
// g_sinTable + 256 is a cosine table. The radians factor is the double
// 3.1415927f / 180.0.
// PON_TEST: ret=void seeds=8
PON_FUNC(0x001136A0) void SinTable_Init() {
    int i;
    for (i = 0; i < 0x400; i++)
        g_sinTable[i] = (f32)sin(i * 0.3515625 * 0x1.1df46aaaaaaabp-6);
    for (int j = 0; j < 0x100; j++)
        g_sinTable[i + j] = (f32)sin(j * 0.3515625 * 0x1.1df46aaaaaaabp-6);
}

// Where segment ab crosses the plane; false when both ends are strictly on
// one side.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=a use=b use=c
// PON_TEST: poke=0x4020010C:{0|0x3F800000|0xBF800000|0x7FC00000}
PON_FUNC(0x00113712) bool Plane_IntersectSegment(const Vec3* a, const Vec3* b, const Plane* plane, Vec3* out) {
    f32 da = a->y * plane->n.y + plane->n.z * a->z + a->x * plane->n.x + plane->d;
    f32 db = b->x * plane->n.x + b->z * plane->n.z + b->y * plane->n.y + plane->d;
    if (da < 0.0f && db < 0.0f)
        return false;
    if (da > 0.0f && db > 0.0f)
        return false;
    f32 t = 1.0f - -1.0f / (db - da) * da;
    out->x = (a->x - b->x) * t + b->x;
    out->y = (a->y - b->y) * t + b->y;
    out->z = (a->z - b->z) * t + b->z;
    return true;
}

// PON_TEST: args=ptr ret=float use=a seeds=256
PON_FUNC(0x001137F5) f32 Vec3_Normalize(Vec3* a) {
    f32 length = a->x * a->x + a->y * a->y + a->z * a->z;
    if (length != 0.0f) {
        length = (f32)sqrt(length);
        f32 inv = 1.0f / length;
        a->x *= inv;
        a->y *= inv;
        a->z *= inv;
    }
    return length;
}

// PON_TEST: args=ptr ret=float use=a seeds=256
PON_FUNC(0x0011387E) f32 Vec2_Normalize(Vec2* a) {
    f32 length = a->x * a->x + a->y * a->y;
    if (length != 0.0f) {
        length = (f32)sqrt(length);
        f32 inv = 1.0f / length;
        a->x *= inv;
        a->y *= inv;
    }
    return length;
}

// Orthonormal basis looking along `forward`: up is world Y made orthogonal to
// forward (or, when forward.y is exactly +-1, (0, 0, -forward.y)), right =
// up x forward. Shared by the two matrix builders below.
static __forceinline void BuildBasis(const Vec3* forward, Vec3* right, Vec3* up, Vec3* fwd) {
    f32 fx = forward->x;
    f32 fy = forward->y;
    f32 fz = forward->z;
    f32 inv = (f32)InvSqrt(fz * fz + fy * fy + fx * fx);
    fx = inv * fx;
    fy = inv * fy;
    fz = inv * fz;
    Vec3 u;
    if (forward->y == 1.0f || forward->y == -1.0f) {
        u.x = 0.0f;
        u.y = 0.0f;
        u.z = 0.0f - forward->y;
        Vec3_Normalize(&u);
    } else {
        u.x = 0.0f;
        u.y = 1.0f;
        u.z = 0.0f;
    }
    f32 d = u.z * fz + u.y * fy + u.x * fx;
    f32 uz = u.z - d * fz;
    f32 uy = u.y - d * fy;
    f32 ux = u.x - d * fx;
    inv = (f32)InvSqrt(uz * uz + uy * uy + ux * ux);
    ux = ux * inv;
    uy = uy * inv;
    uz = uz * inv;
    f32 rx = uy * fz - uz * fy;
    f32 ry = uz * fx - ux * fz;
    f32 rz = ux * fy - uy * fx;
    inv = (f32)InvSqrt(rz * rz + ry * ry + rx * rx);
    right->x = rx * inv;
    right->y = ry * inv;
    right->z = rz * inv;
    up->x = ux;
    up->y = uy;
    up->z = uz;
    fwd->x = fx;
    fwd->y = fy;
    fwd->z = fz;
}

// PON_TEST: args=ptr,ptr ret=void seeds=128 use=a
// PON_TEST: poke=0x40000104:{0x3F800000|0xBF800000|0x3F800000|0xBF800000|0|0x3F000000|0x7FC00000}
PON_FUNC(0x001138EA) void Mat4_FromDirection(const Vec3* forward, Mat4* out) {
    Vec3 r, u, f;
    BuildBasis(forward, &r, &u, &f);
    out->m[0] = r.x;
    out->m[1] = r.y;
    out->m[2] = r.z;
    out->m[4] = u.x;
    out->m[5] = u.y;
    out->m[6] = u.z;
    out->m[8] = f.x;
    out->m[9] = f.y;
    out->m[10] = f.z;
    out->m[14] = 0.0f;
    out->m[13] = 0.0f;
    out->m[12] = 0.0f;
    out->m[11] = 0.0f;
    out->m[7] = 0.0f;
    out->m[3] = 0.0f;
    out->m[15] = 1.0f;
}

// PON_TEST: args=ptr,ptr ret=void seeds=128 use=a
// PON_TEST: poke=0x40000104:{0x3F800000|0xBF800000|0x3F800000|0xBF800000|0|0x3F000000|0x7FC00000}
PON_FUNC(0x00113B87) void Mat4_FromDirectionTransposed(const Vec3* forward, Mat4* out) {
    Vec3 r, u, f;
    BuildBasis(forward, &r, &u, &f);
    out->m[0] = r.x;
    out->m[4] = r.y;
    out->m[8] = r.z;
    out->m[1] = u.x;
    out->m[5] = u.y;
    out->m[9] = u.z;
    out->m[2] = f.x;
    out->m[6] = f.y;
    out->m[10] = f.z;
    out->m[14] = 0.0f;
    out->m[13] = 0.0f;
    out->m[12] = 0.0f;
    out->m[11] = 0.0f;
    out->m[7] = 0.0f;
    out->m[3] = 0.0f;
    out->m[15] = 1.0f;
}

// x87, returned unrounded.
// PON_TEST: args=ptr,ptr ret=double use=big seeds=512
PON_FUNC(0x00113E24) x87 Vec3_Dot(const Vec3* a, const Vec3* b) {
    return (x87)a->z * b->z + (x87)a->y * b->y + (x87)a->x * b->x;
}

// The dot product is rounded to double for sqrt; the epsilon is added on the
// x87 stack and only the reciprocal uses the float-rounded length.
// PON_TEST: args=ptr,ptr,ptr ret=double use=a use=b seeds=256
PON_FUNC(0x00113E41) x87 Vec3_DirLength(const Vec3* a, const Vec3* b, Vec3* out) {
    out->x = b->x - a->x;
    out->y = b->y - a->y;
    out->z = b->z - a->z;
    x87 length = (x87)sqrt((double)Vec3_Dot(out, out)) + 1e-8f;
    f32 inv = 1.0f / (f32)length;
    out->x *= inv;
    out->y *= inv;
    out->z *= inv;
    return length;
}

// PON_TEST: args=ptr,ptr ret=void use=a poke=0x4000010C:{0|0x3F800000|0xBF800000|0x3F000000|0x7FC00000} seeds=256
PON_FUNC(0x00113ECA) void Mat4_FromQuat(const Quat* q, Mat4* out) {
    f32 s = 2.0f / (q->x * q->x + q->y * q->y + q->z * q->z + q->w * q->w);
    f32 xs = q->x * s;
    f32 ys = q->y * s;
    f32 zs = s * q->z;
    f32 wy = q->w * ys;
    f32 wz = q->w * zs;
    f32 xx = q->x * xs;
    f32 xy = q->x * ys;
    f32 wx = q->w * xs;
    f32 yy = q->y * ys;
    f32 xz = q->x * zs;
    f32 yz = q->y * zs;
    f32 zz = zs * q->z;
    out->m[1] = xy - wz;
    out->m[4] = xy + wz;
    out->m[8] = xz - wy;
    out->m[9] = yz + wx;
    out->m[10] = 1.0f - (yy + xx);
    out->m[0] = 1.0f - (zz + yy);
    out->m[5] = 1.0f - (zz + xx);
    out->m[2] = xz + wy;
    out->m[6] = yz - wx;
    out->m[12] = 0.0f;
    out->m[13] = 0.0f;
    out->m[14] = 0.0f;
    out->m[11] = 0.0f;
    out->m[7] = 0.0f;
    out->m[3] = 0.0f;
    out->m[15] = 1.0f;
}

// ---- distances and tests --------------------------------------------------------
// PON_TEST: args=ptr ret=double use=len seeds=512
PON_FUNC(0x00114040) x87 Vec3_Length(const Vec3* a) {
    f32 lengthSq = a->x * a->x + a->y * a->y + a->z * a->z;
    if (lengthSq != 0.0f)
        return sqrt(lengthSq);
    return lengthSq;
}

// Compared on the x87 stack; NaN counts as within.
// PON_TEST: args=float,float,float,float,float,float,{0|0x3F800000|0x40000000|0x447A0000|0x7FC00000} ret=bool seeds=128
PON_FUNC(0x00114096) bool Vec3_WithinDistance(Vec3 a, Vec3 b, f32 distance) {
    return !(Vec3_DistanceSq_00017DC0(&a, &b) > (x87)distance * distance);
}

// point within maxDistance (if > 0) of apex and within maxDegrees of axis.
// PON_TEST: args=ptr,ptr,ptr,float,{0|0x3F800000|0x40000000|0xBF800000|0x7FC00000} ret=bool seeds=128 use=a use=b
PON_FUNC(0x001140BD) bool Vec3_InCone(const Vec3* point, const Vec3* apex, const Vec3* axis, f32 maxDegrees,
                                      f32 maxDistance) {
    Vec3 d;
    d.x = point->x - apex->x;
    d.y = point->y - apex->y;
    d.z = point->z - apex->z;
    f32 distance = (f32)d.Normalize_00023E46();
    if (maxDistance > 0.0f && distance > maxDistance)
        return false;
    return !(Vec3_AngleDegrees(axis, &d) > maxDegrees);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=b use=c use=d
PON_FUNC(0x00114138) bool Vec3_ClosestOnSegment(Vec3* out, const Vec3* p, const Vec3* a, const Vec3* b) {
    f32 dx = b->x - a->x;
    f32 dz = b->z - a->z;
    f32 dy = b->y - a->y;
    f32 t = (p->x - a->x) * dx + (p->z - a->z) * dz + (p->y - a->y) * dy;
    if (t <= 0.0f) {
        *out = *a;
        return false;
    }
    f32 lengthSq = dx * dx + dz * dz + dy * dy;
    if (t >= lengthSq) {
        *out = *b;
        return false;
    }
    t = t / lengthSq;
    f32 ox = a->x + dx * t;
    f32 oy = dy * t + a->y;
    f32 oz = a->z + dz * t;
    out->x = ox;
    out->y = oy;
    out->z = oz;
    return true;
}

// Moves p onto the sphere if it is outside (p itself if inside or at the centre).
// PON_TEST: args=ptr,ptr,ptr,{0|0x3F800000|0x3F000000|0x40000000|0xBF800000|0x7FC00000|0x447A0000} ret=ptr seeds=128 use=b use=c
PON_FUNC(0x00114221) Vec3* Vec3_ClampToSphere(Vec3* out, const Vec3* p, const Vec3* center, f32 radius) {
    Vec3 inside = *p;
    Vec3 d;
    Vec3_SubTo(&d, p, center);
    f32 distanceSq = d.z * d.z + d.y * d.y + d.x * d.x;
    if (radius * radius > distanceSq) {
        *out = inside;
        return out;
    }
    x87 distance = sqrt(distanceSq);
    f32 distanceF = (f32)distance;
    if (distance <= 0) {
        *out = *p;
        return out;
    }
    f32 s = radius / distanceF;
    f32 ox = center->x + s * d.x;
    f32 oy = center->y + s * d.y;
    f32 oz = center->z + s * d.z;
    out->x = ox;
    out->y = oy;
    out->z = oz;
    return out;
}

// Pushes p inside the prism over triangle abc: for each edge, the in-plane
// edge normal m = edge x n; if p is beyond the edge, it moves back by the
// distance along m.
static __forceinline void EdgeNormal(Vec3* m, const Vec3* e, const Vec3* n) {
    m->x = n->z * e->y - n->y * e->z;
    m->y = e->z * n->x - n->z * e->x;
    m->z = n->y * e->x - e->y * n->x;
}

static __forceinline void PushBack(Vec3* q, const Vec3* m, f32 distance) {
    if (distance > 0.0f) {
        f32 mx = m->x * distance;
        f32 my = m->y * distance;
        f32 mz = m->z * distance;
        q->x = q->x - mx;
        q->y = q->y - my;
        q->z = q->z - mz;
    }
}

// PON_TEST: args=ptr,ptr,ptr,ptr,ptr ret=void seeds=128 use=b use=c use=d use=e
PON_FUNC(0x0011432F) void Vec3_ClampToTriangle(Vec3* out, const Vec3* p, const Vec3* a, const Vec3* b,
                                               const Vec3* c) {
    Vec3 q = *p;
    Vec3 e1, e2, e3, n, m;
    e1.x = b->x - a->x;
    e1.y = b->y - a->y;
    e1.z = b->z - a->z;
    e2.x = c->x - b->x;
    e2.y = c->y - b->y;
    e2.z = c->z - b->z;
    n.x = e2.z * e1.y - e2.y * e1.z;
    n.y = e1.z * e2.x - e2.z * e1.x;
    n.z = e2.y * e1.x - e1.y * e2.x;
    n.Normalize_00023E46();

    EdgeNormal(&m, &e1, &n);
    m.Normalize_00023E46();
    PushBack(&q, &m, m.z * q.z + m.y * q.y + m.x * q.x - (a->x * m.x + a->y * m.y + a->z * m.z));

    EdgeNormal(&m, &e2, &n);
    m.Normalize_00023E46();
    PushBack(&q, &m, m.z * q.z + m.y * q.y + m.x * q.x - (b->y * m.y + b->x * m.x + b->z * m.z));

    e3.x = a->x - c->x;
    e3.y = a->y - c->y;
    e3.z = a->z - c->z;
    EdgeNormal(&m, &e3, &n);
    m.Normalize_00023E46();
    PushBack(&q, &m, m.z * q.z + m.y * q.y + m.x * q.x - (c->z * m.z + c->y * m.y + c->x * m.x));

    *out = q;
}

// PON_TEST: args=ptr,ptr,ptr,{0|0x3F800000|0x40000000|0x447A0000|0x7FC00000} ret=bool seeds=128 use=a use=b use=c
PON_FUNC(0x00114702) bool Vec3_SegmentWithinDistance(const Vec3* p, const Vec3* a, const Vec3* b, f32 distance) {
    Vec3 closest;
    Vec3_ClosestOnSegment(&closest, p, a, b);
    return !(Vec3_DistanceSq_00017DC0(p, &closest) > (x87)distance * distance);
}

// Intersection of the lines through a, b and through c, d (slope form; a
// vertical line is handled by its x); false when the slopes are (nearly) equal.
// PON_TEST: args=ptr,{0|0x3F800000|0x40000000|0x7FC00000},{0|0x3F800000|0xBF800000},{0|0x3F800000|0x40000000},{0|0x40400000|0xBF800000},{0|0x3F800000|0x40000000},{0|0x3F800000|0xC0000000},{0|0x3F800000|0x40000000},{0|0x40000000|0x3F000000}
// PON_TEST: ret=bool seeds=256
// PON_TEST: stub=0x00022D7B:{0|0|0|1}
PON_FUNC(0x0011473F) bool Vec2_LineIntersection(Vec2* out, Vec2 a, Vec2 b, Vec2 c, Vec2 d) {
    bool verticalAB = false;
    bool verticalCD = false;
    f32 slopeAB, slopeCD;
    f32 dx = a.x - b.x;
    if (dx == 0.0f) {
        slopeAB = 0.0f;
        verticalAB = true;
    } else {
        slopeAB = (a.y - b.y) / dx;
    }
    dx = c.x - d.x;
    if (dx == 0.0f) {
        slopeCD = 0.0f;
        verticalCD = true;
    } else {
        slopeCD = (c.y - d.y) / dx;
    }
    if (FloatNearlyEqual_00022D7B(slopeAB, slopeCD))
        return false;
    f32 interceptAB = a.y - slopeAB * a.x;
    f32 interceptCD = c.y - slopeCD * c.x;
    if (verticalAB) {
        out->x = a.x;
        out->y = slopeCD * a.x + interceptCD;
    } else if (verticalCD) {
        out->x = c.x;
        out->y = c.x * slopeAB + interceptAB;
    } else {
        f32 x = (interceptCD - interceptAB) / (slopeAB - slopeCD);
        out->x = x;
        out->y = x * slopeAB + interceptAB;
    }
    return true;
}
