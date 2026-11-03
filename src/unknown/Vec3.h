// Vec3.h - 3-component float vector and the C-style vector helpers the game
// calls out of line (0x0011316A-0x00113EC9). Their source file is not
// identified; names are descriptive.
//
// The helpers are reconstructed in VectorMath.cpp (the translation unit
// 0x00112C57-0x00114856, see there); matrix, quaternion and transform types of
// the same file are in VectorMath.h.
#pragma once
#include <pon/pon.h>

struct Vec2;

struct Vec3 {
    f32 x, y, z;

    // Methods (thiscall). Unless noted they are reconstructed in VectorMath.cpp.
    void RotateAboutAxis(const Vec3* axis, f32 degrees);                 // 0x00112E7C
    f32 SetDirection(const Vec3* from, const Vec3* to);                   // 0x00112F5E: this = unit(to - from), returns the length
    Vec2 XZ() const;                                                      // 0x00113018: (x, z)
    x87 HeadingDegrees() const;                                           // 0x00113490: +-acos(x) by the sign of z
    // Out-of-line copy (another file): normalizes in place, (0, 0, 1) if the
    // length is 0; returns the length unrounded.
    x87 Normalize_00023E46();
};
PON_SIZE(Vec3, 12);

struct Vec2 {
    f32 x, y;

    x87 HeadingDegrees() const;                                           // 0x00112C99: angle of the normalized vector, sign of y
    x87 HeadingDegreesUnit() const;                                       // 0x00112CEF: same without normalizing
    // Out-of-line copy (another file): normalizes in place, (0, 0) if the
    // length is 0; returns the length unrounded.
    x87 Normalize_00022716();
};
PON_SIZE(Vec2, 8);
PON_REF(0x00023E46, &Vec3::Normalize_00023E46);
PON_REF(0x00022716, &Vec2::Normalize_00022716);

void Vec3_Add(Vec3* a, const Vec3* b);                                   // 0x0011316A: a += b
void Vec3_Sub(Vec3* a, const Vec3* b);                                   // 0x001131D4: a -= b
void Vec3_Scale(Vec3* a, f32 s);                                         // 0x00113207: a *= s
void Vec3_MulAdd(Vec3* out, const Vec3* a, const Vec3* b, f32 s);        // 0x0011323A: out = a + b * s
void Vec3_AddScaled(Vec3* a, const Vec3* b, f32 s);                      // 0x00113281: a += b * s
f32 Vec3_Normalize(Vec3* a);                                             // 0x001137F5: returns the length
// Computed on the x87 stack and returned unrounded.
x87 Vec3_Dot(const Vec3* a, const Vec3* b);                              // 0x00113E24
// out = (b - a) / |b - a|; returns |b - a| + epsilon, unrounded.
x87 Vec3_DirLength(const Vec3* a, const Vec3* b, Vec3* out);             // 0x00113E41
PON_REF(0x0011316A, &Vec3_Add);
PON_REF(0x001131D4, &Vec3_Sub);
PON_REF(0x00113207, &Vec3_Scale);
PON_REF(0x0011323A, &Vec3_MulAdd);
PON_REF(0x00113281, &Vec3_AddScaled);
PON_REF(0x001137F5, &Vec3_Normalize);
PON_REF(0x00113E24, &Vec3_Dot);
PON_REF(0x00113E41, &Vec3_DirLength);

// More helpers of the same file (VectorMath.cpp). Angles are in degrees;
// x87 results are returned unrounded in ST0.
x87 Vec2_CrossSign(const Vec2* a, const Vec2* b);                        // 0x00112C57: 1 if a x b > 0, else -1
x87 Vec2_SignedAngleDegrees(const Vec2* a, const Vec2* b);               // 0x00112D1D
x87 Vec3_SignedAngleDegrees(const Vec3* a, const Vec3* b);               // 0x00112D8F: sign from the XZ cross product
x87 Vec3_AngleDegrees(const Vec3* a, const Vec3* b);                     // 0x00112E0F: 0..180 (-180 if dot < -1)
Vec3 Vec3_Lerp(f32 t, const Vec3* a, const Vec3* b);                     // 0x0011302D: a + (b - a) * t
Vec3 Vec3_LerpDirection(f32 t, const Vec3* a, const Vec3* b);            // 0x0011308C: lerp keeping unit length
void Vec3_SubTo(Vec3* out, const Vec3* a, const Vec3* b);                // 0x0011319D: out = a - b
x87 Vec3_LengthSq(const Vec3* a);                                        // 0x001132C5
x87 Vec3_DistanceSq(const Vec3* a, const Vec3* b);                       // 0x001132E8
void Vec3_Cross(const Vec3* a, const Vec3* b, Vec3* out);                // 0x00113317: out = a x b
x87 Vec3_DistanceSqXZ(const Vec3* a, const Vec3* b);                     // 0x00113376
x87 Vec3_SegmentDistanceSq(const Vec3* p, const Vec3* a, const Vec3* b); // 0x00113397: 1e6 if p projects outside
x87 Vec3_PitchDegrees(const Vec3* v);                                    // 0x001134BE: 90 - acos(y)
x87 InvSqrt(f32 x);                                                      // 0x00113689: 1 / sqrt(x)
void SinTable_Init();                                                    // 0x001136A0
f32 Vec2_Normalize(Vec2* a);                                             // 0x0011387E: returns the length
x87 Vec3_Length(const Vec3* a);                                          // 0x00114040
bool Vec3_WithinDistance(Vec3 a, Vec3 b, f32 distance);                  // 0x00114096
bool Vec3_InCone(const Vec3* point, const Vec3* apex, const Vec3* axis,
                 f32 maxDegrees, f32 maxDistance);                       // 0x001140BD
bool Vec3_ClosestOnSegment(Vec3* out, const Vec3* p, const Vec3* a,
                           const Vec3* b);                               // 0x00114138: false if clamped to an end
Vec3* Vec3_ClampToSphere(Vec3* out, const Vec3* p, const Vec3* center, f32 radius);  // 0x00114221: returns out (EAX)
void Vec3_ClampToTriangle(Vec3* out, const Vec3* p, const Vec3* a, const Vec3* b,
                          const Vec3* c);                                // 0x0011432F
bool Vec3_SegmentWithinDistance(const Vec3* p, const Vec3* a, const Vec3* b,
                                f32 distance);                           // 0x00114702
bool Vec2_LineIntersection(Vec2* out, Vec2 a, Vec2 b, Vec2 c, Vec2 d);   // 0x0011473F: lines ab and cd
