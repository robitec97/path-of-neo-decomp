// VectorMath.h - the non-Vec3 types of the math translation units: 4x4 matrix
// (Matrix.cpp, 0x001100F5-0x00112720), quaternion (Quaternion.cpp,
// 0x0011283D-0x00112C56), plane and a matrix + rotation "transform"
// (VectorMath.cpp, 0x00112C57-0x00114856). Layouts come from the code that uses
// them; names are descriptive (the original file and class names are unknown).
#pragma once
#include <pon/pon.h>

#include "Vec3.h"

struct Mat4;

struct Vec4 {
    f32 x, y, z, w;

    // Out-of-line 16-byte copy returning this (another file; used by the Mat4
    // row constructor 0x001100F5, presumably Vec4's copy constructor).
    Vec4* Copy_00038C0C(const Vec4* src);
};
PON_SIZE(Vec4, 16);
PON_REF(0x00038C0C, &Vec4::Copy_00038C0C);

// Quaternion (x, y, z, w): 0x00110961 and 0x00113ECA read w at +0xC.
// Methods are in Quaternion.cpp.
struct Quat {
    f32 x, y, z, w;

    Quat() {}
    Quat(const Vec3* axis, f32 angle);                  // 0x00112C3D: SetAxisAngle(angle, axis)
    explicit Quat(const s16* packed);                   // 0x00112BEA: 4 shorts / 32767 (hypothesis: a constructor)
    void SetAxisAngle(f32 angle, const Vec3* axis);     // 0x0011283D: angle in radians
    void ToMatrix(Mat4* out) const;                     // 0x00112885: writes the 3x3 part only
    void Multiply(const Quat* q);                       // 0x001129D7: this = this * q
    Vec3 Rotate(const Vec3* v) const;                   // 0x00112AB9: q v q* (by value)
};
PON_SIZE(Quat, 16);

// Plane n . p + d = 0.
struct Plane {
    Vec3 n;
    f32 d;
};
PON_SIZE(Plane, 16);

// A matrix packed into 0x20 bytes: the 3x3 part as shorts (1/4096 units) and
// the translation (0x001123B0 / 0x00112487).
struct Mat4Packed {
    s16 r[9];      // 0x00: m[0..2], m[4..6], m[8..10] * 4096
    s16 m_12;      // 0x12: not written by 0x00112487
    Vec3 t;        // 0x14: m[12..14]

    void Set(const Mat4* m);                            // 0x00112487
};
PON_SIZE(Mat4Packed, 0x20);

// Row-major 4x4 matrix: rows 0-2 are the axes, row 3 the translation
// (0x00110EFC subtracts m[12..14] before rotating). Methods are in Matrix.cpp
// unless noted; names are descriptive.
struct Mat4 {
    f32 m[16];

    Mat4() {}
    Mat4(const Vec4& r0, const Vec4& r1, const Vec4& r2, const Vec4& r3);  // 0x001100F5
    Mat4(const Mat4& other);                            // 0x0011012B
    Mat4(u8 axis, f32 degrees);                         // 0x00112698: SetRotationDegrees
    void operator=(const Mat4& other);                  // 0x001101ED: returns nothing (EAX is not this)

    void SetIdentity();                                 // 0x00110192
    void SetProduct(const Mat4* a, const Mat4* b);      // 0x00110252: this = a * b
    void Multiply(const Mat4* b);                       // 0x001105E4: this = this * b
    void SetTranspose(const Mat4* src);                 // 0x00110609
    void Transpose();                                   // 0x0011066E
    void SetRigidInverse(const Mat4* src);              // 0x0011068E: rotation transposed, t = -(R t)
    bool SetInverse(const Mat4* src);                   // 0x00110783: Gauss-Jordan; false if singular
    bool Invert();                                      // 0x00110941
    void SetRotation(const Quat* q);                    // 0x00110961: writes the 3x3 part from q
    void SetTranslation(const Vec3* t);                 // 0x00110A64: also m[15] = 0
    x87 YawDegrees() const;                             // 0x00110A90: atan2(m[8], m[10]) in degrees
    Vec3 GetTranslation() const;                        // 0x00110AB3
    void SetAxisRotation(u8 axis, f32 s, f32 c);        // 0x00110AD3: axis 'x'/'y'/'z' (any case)
    void TransformPoint(const Vec3* in, Vec3* out) const;   // 0x00110BEC
    void Transform(const Vec4* in, Vec4* out) const;    // 0x00110D22
    void InvTransform(const Vec3* v, Vec3* out) const;  // 0x00110EFC: out = R^T (v - t)
    void RotateVector(const Vec3* in, Vec3* out) const;     // 0x00111D73
    void InvRotateVector(const Vec3* in, Vec3* out) const;  // 0x00111E88
    void LookAt(const Vec3* eye, const Vec3* target, const Vec3* up);  // 0x00111F9D
    void Concatenate(const Mat4* b);                    // 0x0011209F: this = this * b (free function)
    Vec3 NormalizedColumn2() const;                     // 0x001120C6
    void ScaleColumns(const Vec3* s);                   // 0x00112118
    void NormalizeColumns();                            // 0x001121A1
    void Orthonormalize();                              // 0x00112280: rows 0-2 from rows 0 and 1
    void SetPacked(const Mat4Packed* p);                // 0x001123B0
    void SetRotationDegrees(u8 axis, f32 degrees);      // 0x0011253F
    void MirrorZ();                                     // 0x00112589: F * this * F, F = diag(1, 1, -1, 1)
    void SetEulerDegrees(f32 x, f32 y, f32 z);          // 0x001126B2: Rx * (Ry * Rz)

    // Out-of-line `Vec3 operator*`-style copies elsewhere: they return a Vec3 by
    // value, i.e. take the result pointer first and return it in EAX. They are
    // declared with that pointer explicit because their callers here read the
    // result through the returned EAX.
    Vec3* Transform_0004CA81(Vec3* result, const Vec3* v) const;
    Vec3* InvTransform_0002DFFA(Vec3* result, const Vec3* v) const;

    // VectorMath.cpp
    Vec3 InvTransformed(const Vec3* v) const;           // 0x001134DC
};
PON_SIZE(Mat4, 0x40);
PON_REF(0x0004CA81, &Mat4::Transform_0004CA81);
PON_REF(0x0002DFFA, &Mat4::InvTransform_0002DFFA);

// Matrix.cpp free functions (cdecl).
void Mat4_Multiply(const Mat4* a, const Mat4* b, Mat4* out);              // 0x00110F9A: out = a * b
void Mat4_Multiply3x3(const Mat4* a, const Mat4* b, Mat4* out);           // 0x0011132E: 3x3 parts only
void Mat4_TransformVec4(const Vec4* in, Vec4* out, const Mat4* m);        // 0x001114B7: out = in * m
void Mat4_TransformPoint(const Vec3* in, Vec3* out, const Mat4* m);       // 0x001115A2
void Mat4_InvTransformPoint(const Vec3* in, Vec3* out, const Mat4* m);    // 0x0011163A
void Mat4_RotateVector(const Vec3* in, Vec3* out, const Mat4* m);         // 0x001116DA
void Mat4_InvRotateVector(const Vec3* in, Vec3* out, const Mat4* m);      // 0x00111763
void Mat4_RotationX(f32 radians, Mat4* out);                              // 0x001117EC
void Mat4_RotationY(f32 radians, Mat4* out);                              // 0x0011187B
void Mat4_RotationZ(f32 radians, Mat4* out);                              // 0x00111909
void Mat4_FromEuler(Mat4* out, f32 x, f32 y, f32 z);                      // 0x0011198B: Rx * (Ry * Rz), radians
void Mat4_FromEuler4096(Mat4* out, f32 x, f32 y, f32 z);                  // 0x00111B6F: angles in 1/4096 turns

extern Mat4 g_mat4Identity;    // 0x0030BF80 (Matrix.cpp; dynamic initializer 0x00219217)

// A matrix kept in sync with a rotation. The scale lives in m[7] (row 1,
// column 3, unused by the affine part). Constructor and update are in
// VectorMath.cpp; a global one at 0x0030BFD0 is constructed by the dynamic
// initializer at 0x00219294.
struct MatrixTransform {
    Mat4 matrix;   // 0x00
    Quat rot;      // 0x40
    u8 valid;      // 0x50: matrix matches rot/scale (0x0016FBA1 calls Update when 0)
    u8 m_51[3];

    MatrixTransform();                                  // 0x00113512
    void Update();                                      // 0x001135B8
};
PON_OFFSET(MatrixTransform, rot, 0x40);
PON_OFFSET(MatrixTransform, valid, 0x50);

bool Plane_IntersectSegment(const Vec3* a, const Vec3* b, const Plane* plane, Vec3* out);  // 0x00113712
void Mat4_FromDirection(const Vec3* forward, Mat4* out);            // 0x001138EA: rows right, up, forward
void Mat4_FromDirectionTransposed(const Vec3* forward, Mat4* out);  // 0x00113B87: same, as columns
void Mat4_FromQuat(const Quat* q, Mat4* out);                       // 0x00113ECA

extern f32 g_sinTable[0x500];  // 0x0030C028: sin of 0..360 degrees in 1024 steps, plus 256 more (cosine)
