// hkmath.h - Havok's math library as reconstructed from the binary: 3x3
// matrices, rotations, quaternions and the scalar helpers
// (src/havok/hkmath/*.cpp, 0x001B6710-0x001B70FC), plus the inline vector code
// the rest of the library's objects were compiled with.
//
// hkVector4 and hkTransform are declared in Matrix/Shared/havok/HavokLib.h (the
// game uses them); their library methods are defined in hkVector4.cpp and
// hkTransform.cpp. Type names hkMatrix3 / hkRotation / hkQuaternion come from
// Havok's reflection strings ("hkMatrix3", "hkRotation", "hkQuaternion" at
// 0x002B0948-0x002B0960, the member types of the class descriptions); method
// names are descriptive (hypotheses).
//
// Float code: the vector methods are packed SSE (one rounding per lane and
// operation, written with hkQuadReal vector arithmetic in the original's
// association order). Some functions were compiled to x87 code (the quaternion
// <-> rotation conversions, atan2): those are written with the x87 type and
// round where the original stores to memory.
#pragma once
#include "Matrix/Shared/havok/HavokLib.h"

typedef s32 hkQuadInt __attribute__((vector_size(16)));

// Lane i of v in all four lanes (shufps v, v, i*0x55).
#define HK_SPLAT(v, i) __builtin_shufflevector((v), (v), i, i, i, i)

static inline hkQuadReal hkQuadSplat(f32 x) {
    return (hkQuadReal){x, x, x, x};
}
// |v| per lane (andps with 0x7FFFFFFF).
static inline hkQuadReal hkQuadAbs(hkQuadReal v) {
    return (hkQuadReal)((hkQuadInt)v & (hkQuadInt){0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF});
}
// -v as the original computes it (xorps with the sign mask). The barrier keeps
// LLVM from folding the negation into a following multiply, which would flip
// the sign of a NaN result (the port drops the empty asm).
static inline hkQuadReal hkQuadNeg(hkQuadReal v) {
    v = (hkQuadReal)((hkQuadInt)v ^ (hkQuadInt){(s32)0x80000000, (s32)0x80000000, (s32)0x80000000, (s32)0x80000000});
    __asm__("" : "+x"(v));
    return v;
}
// movmskps: the sign bits of the four lanes.
static inline int hkQuadSignMask(hkQuadReal v) {
    return __builtin_ia32_movmskps(v);
}

// The rows of the 3x3 part of columns c0, c1, c2 (Havok's transpose macro,
// shufps based): each row's w lane repeats its z lane.
static inline void hkTranspose3(hkQuadReal c0, hkQuadReal c1, hkQuadReal c2, hkQuadReal& rx, hkQuadReal& ry,
                                hkQuadReal& rz) {
    rx = (hkQuadReal){c0[0], c1[0], c2[0], c2[0]};
    ry = (hkQuadReal){c0[1], c1[1], c2[1], c2[1]};
    rz = (hkQuadReal){c0[2], c1[2], c2[2], c2[2]};
}

// The x87 square root, sine and cosine instructions (the original's intrinsics;
// the port computes them in double).
extern "C" {
double sqrt(double x);
double sin(double x);
double cos(double x);
}
static inline x87 hkFsqrt(x87 x) {
#ifdef PON_PORT
    return sqrt((double)x);
#else
    __asm__("fsqrt" : "+t"(x));
    return x;
#endif
}
static inline x87 hkFsin(x87 x) {
#ifdef PON_PORT
    return sin((double)x);
#else
    __asm__("fsin" : "+t"(x));
    return x;
#endif
}
static inline x87 hkFcos(x87 x) {
#ifdef PON_PORT
    return cos((double)x);
#else
    __asm__("fcos" : "+t"(x));
    return x;
#endif
}

struct hkQuaternion;

// A 3x3 matrix: three columns, w lanes unused (zero where the library writes them).
struct hkMatrix3 {
    hkVector4 m_col[3];

    // Element (row, column).
    f32& operator()(int row, int col) { return ((f32*)&m_col[col])[row]; }
    f32 operator()(int row, int col) const { return ((const f32*)&m_col[col])[row]; }

    void setTranspose(const hkMatrix3& m);                                         // 0x001B6CC0
    hkBool* isApproximatelyEqual(hkBool* result, const hkMatrix3& m, f32 epsilon) const;   // 0x001B6D10
    void add(const hkMatrix3& m);                                                  // 0x001B6DA0
    void mul(const hkSimdReal& s);                                                 // 0x001B6DE0
    void setMul(const hkMatrix3& a, const hkMatrix3& b);                           // 0x001B6E30
    void setMulInverse(const hkMatrix3& a, const hkMatrix3& b);                    // 0x001B6EA0
    void mul(const hkMatrix3& m);                                                  // 0x001B6F10
    void changeBasis(const hkMatrix3& r);                                          // 0x001B6F50

    // In-place transpose of the 3x3 part (inline: element swaps, w lanes kept).
    void transpose() {
        f32 t = (*this)(0, 1);
        (*this)(0, 1) = (*this)(1, 0);
        (*this)(1, 0) = t;
        t = (*this)(0, 2);
        (*this)(0, 2) = (*this)(2, 0);
        (*this)(2, 0) = t;
        t = (*this)(1, 2);
        (*this)(1, 2) = (*this)(2, 1);
        (*this)(2, 1) = t;
    }
};
PON_SIZE(hkMatrix3, 0x30);

// A rotation matrix.
struct hkRotation : public hkMatrix3 {
    void setFromQuaternion(const hkQuaternion& q);   // 0x001B7020
};
PON_SIZE(hkRotation, 0x30);

// A unit quaternion (x, y, z, w).
struct hkQuaternion {
    hkVector4 m_vec;

    void setAxisAngle(const hkVector4& axis, f32 angle);   // 0x001B6B60
    void setFromRotation(const hkRotation& r);              // 0x001B6BA0
};
PON_SIZE(hkQuaternion, 0x10);

// The rotation part of a transform.
static inline const hkRotation& hkGetRotation(const hkTransform& t) {
    return *(const hkRotation*)&t.m_rotation[0];
}
static inline hkRotation& hkGetRotation(hkTransform& t) {
    return *(hkRotation*)&t.m_rotation[0];
}

// ---- inline vector code (the library's headers; inlined wherever it is used) ----------------
// r * v (the 3x3 part; the w lane is a combination of the columns' w lanes).
static inline hkQuadReal hkRotateDir(const hkMatrix3& r, hkQuadReal v) {
    return (r.m_col[0].m_quad * HK_SPLAT(v, 0) + r.m_col[1].m_quad * HK_SPLAT(v, 1)) +
           r.m_col[2].m_quad * HK_SPLAT(v, 2);
}
// r^T * v from the transposed rows (w lane = z lane).
static inline hkQuadReal hkRotateInverseDir(hkQuadReal rx, hkQuadReal ry, hkQuadReal rz, hkQuadReal v) {
    return (rx * HK_SPLAT(v, 0) + ry * HK_SPLAT(v, 1)) + rz * HK_SPLAT(v, 2);
}

// ---- scalar helpers -----------------------------------------------------------------------------
struct hkMath {
    // atan2(y, x), approximated by a cubic (x87; result unrounded in ST0).
    static x87 atan2fApproximation(f32 y, f32 x);   // 0x001B6F80
};
