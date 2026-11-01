// hkQuaternion.cpp - Havok math library: quaternion from an axis and angle,
// and from a rotation matrix (0x001B6B60-0x001B6CBA).
//
// Follows hkVector4.cpp, precedes hkMatrix3.cpp (0x001B6CC0). No __FILE__
// string; the file name follows the class (hypothesis). Both functions are x87
// code in the original (fsin / fcos / fsqrt intrinsics; values stay on the x87
// stack until stored).
#include "havok/hkmath/hkmath.h"

// The angle and the trace values.
// PON_FIXTURE ang: poke=0x40000100:{0|0x3F800000|0xBF3504F3|0x3F8CCCCD} poke=0x40000104:{0|0x3F800000|0x3F000000|0xC0200000}
// PON_FIXTURE ang: poke=0x40000108:{0|0x3F3504F3|0xBF800000|0x7FC00000} poke=0x4000010C:{0|0x3F800000|0x51000000}

// this = (axis * sin(angle / 2), cos(angle / 2)); all four lanes of the axis
// are scaled, then w is replaced.
// PON_TEST: conv=thiscall args=ptr,{0|0x3F800000|0xBFC90FDB|0x40490FDB|0x3F000000|0x7FC00000|0xC1200000} ret=void use=ang
PON_FUNC(0x001B6B60) void hkQuaternion::setAxisAngle(const hkVector4& axis, f32 angle) {
    x87 half = (x87)angle * 0.5f;
    f32 s = (f32)hkFsin(half);
    m_vec.m_quad = hkQuadSplat(s) * axis.m_quad;
    m_vec.m_quad[3] = (f32)hkFcos(half);
}

// Rotation matrices: diagonals with positive, negative and zero traces (each
// branch of the largest-diagonal search) and sums that round in float but not
// on the x87 stack (1.1, 0.7071, -0.2, 6e-8); random off-diagonals.
// PON_FIXTURE rot: poke=0x40000100:{0x3F800000|0xBF800000|0|0x3F000000|0x40400000|0xC0200000|0x3F8CCCCD|0x3F3504F3|0xBE4CCCCD|0x33800000|0x7FC00000}
// PON_FIXTURE rot: poke=0x40000114:{0x3F800000|0xBF800000|0|0x3F000000|0x40400000|0xC0200000|0x3F8CCCCD|0x3F3504F3|0xBE4CCCCD|0x33800000}
// PON_FIXTURE rot: poke=0x40000128:{0x3F800000|0xBF800000|0|0x3F000000|0x40400000|0xC0200000|0x3F8CCCCD|0x3F3504F3|0xBE4CCCCD|0x33800000}
// PON_FIXTURE rot: poke=0x40000104:{0|0x3F3504F3|0xBF3504F3|0x3F8CCCCD} poke=0x40000108:{0|0x3F3504F3|0x3E4CCCCD}
// PON_FIXTURE rot: poke=0x40000110:{0|0xBF3504F3|0x3F3504F3|0x3DCCCCCD} poke=0x40000118:{0|0x3F000000|0xBF8CCCCD}
// PON_FIXTURE rot: poke=0x40000120:{0|0x3F3504F3|0x3E4CCCCD} poke=0x40000124:{0|0xBF000000|0x3F8CCCCD}

// From a rotation matrix: with a positive trace directly, otherwise from the
// largest diagonal element (NaN takes that path).
// PON_TEST: conv=thiscall args=ptr ret=void use=rot
PON_FUNC(0x001B6BA0) void hkQuaternion::setFromRotation(const hkRotation& r) {
    f32* q = (f32*)&m_vec;
    x87 trace = ((x87)r(1, 1) + r(0, 0)) + r(2, 2);
    if (trace > 0.0f) {
        x87 s = hkFsqrt(trace + 1.0f);
        x87 t = 0.5f / s;
        q[0] = (f32)(((x87)r(2, 1) - r(1, 2)) * t);
        q[1] = (f32)(((x87)r(0, 2) - r(2, 0)) * t);
        q[2] = (f32)(((x87)r(1, 0) - r(0, 1)) * t);
        q[3] = (f32)(s * 0.5f);
        return;
    }
    int next[3] = {1, 2, 0};
    int i = 0;
    if (r(1, 1) > r(0, 0))
        i = 1;
    if (r(2, 2) > r(i, i))
        i = 2;
    int j = next[i];
    int k = next[j];
    x87 s = hkFsqrt(((x87)r(i, i) - ((x87)r(k, k) + r(j, j))) + 1.0f);
    x87 t = 0.5f / s;
    q[i] = (f32)(s * 0.5f);
    q[3] = (f32)(((x87)r(k, j) - r(j, k)) * t);
    q[j] = (f32)(((x87)r(i, j) + r(j, i)) * t);
    q[k] = (f32)(((x87)r(i, k) + r(k, i)) * t);
}
