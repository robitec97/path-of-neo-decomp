// hkVector4.cpp - Havok math library: hkVector4's out-of-line methods
// (0x001B69D0-0x001B6B5E): transforms and rotations of a point / direction.
//
// Follows hkTransform.cpp, precedes the quaternion code (0x001B6B60). No
// __FILE__ string; the file name follows the class (hypothesis). The vector v
// is read before `this` is written (this may be v).
#include "havok/hkmath/hkmath.h"

// ---- test fixtures ----------------------------------------------------------------
// Float values with cancellation (+-2^35 against 1, 1.1, -0.7071, 3, 0.5), zero and
// NaN, so that the association order of every sum is visible.
// PON_FIXTURE t0: poke=0x40000100:{0|0x3F800000|0xBF800000|0x3F8CCCCD|0xBF3504F3|0x40400000|0x51000000|0xD1000000|0x3F000000|0x7FC00000} poke=0x40000104:{0|0x3F800000|0xBF800000|0x3F8CCCCD|0xBF3504F3|0x40400000|0x51000000|0xD1000000|0x3F000000|0x7FC00000}
// PON_FIXTURE t0: poke=0x40000108:{0|0x3F800000|0xBF800000|0x3F8CCCCD|0xBF3504F3|0x40400000|0x51000000|0xD1000000|0x3F000000|0x7FC00000} poke=0x4000010C:{0|0x3F800000|0xBF800000|0x3F8CCCCD|0xBF3504F3|0x40400000|0x51000000|0xD1000000|0x3F000000|0x7FC00000}
// PON_FIXTURE t0: poke=0x40000110:{0|0x3F800000|0xBF800000|0x3F8CCCCD|0xBF3504F3|0x40400000|0x51000000|0xD1000000|0x3F000000|0x7FC00000} poke=0x40000114:{0|0x3F800000|0xBF800000|0x3F8CCCCD|0xBF3504F3|0x40400000|0x51000000|0xD1000000|0x3F000000|0x7FC00000}
// PON_FIXTURE t0: poke=0x40000118:{0|0x3F800000|0xBF800000|0x3F8CCCCD|0xBF3504F3|0x40400000|0x51000000|0xD1000000|0x3F000000|0x7FC00000} poke=0x4000011C:{0|0x3F800000|0xBF800000|0x3F8CCCCD|0xBF3504F3|0x40400000|0x51000000|0xD1000000|0x3F000000|0x7FC00000}
// PON_FIXTURE t0: poke=0x40000120:{0|0x3F800000|0xBF800000|0x3F8CCCCD|0xBF3504F3|0x40400000|0x51000000|0xD1000000|0x3F000000|0x7FC00000} poke=0x40000124:{0|0x3F800000|0xBF800000|0x3F8CCCCD|0xBF3504F3|0x40400000|0x51000000|0xD1000000|0x3F000000|0x7FC00000}
// PON_FIXTURE t0: poke=0x40000128:{0|0x3F800000|0xBF800000|0x3F8CCCCD|0xBF3504F3|0x40400000|0x51000000|0xD1000000|0x3F000000|0x7FC00000} poke=0x4000012C:{0|0x3F800000|0xBF800000|0x3F8CCCCD|0xBF3504F3|0x40400000|0x51000000|0xD1000000|0x3F000000|0x7FC00000}
// PON_FIXTURE t0: poke=0x40000130:{0|0x3F800000|0xBF800000|0x3F8CCCCD|0xBF3504F3|0x40400000|0x51000000|0xD1000000|0x3F000000|0x7FC00000} poke=0x40000134:{0|0x3F800000|0xBF800000|0x3F8CCCCD|0xBF3504F3|0x40400000|0x51000000|0xD1000000|0x3F000000|0x7FC00000}
// PON_FIXTURE t0: poke=0x40000138:{0|0x3F800000|0xBF800000|0x3F8CCCCD|0xBF3504F3|0x40400000|0x51000000|0xD1000000|0x3F000000|0x7FC00000} poke=0x4000013C:{0|0x3F800000|0xBF800000|0x3F8CCCCD|0xBF3504F3|0x40400000|0x51000000|0xD1000000|0x3F000000|0x7FC00000}
// PON_FIXTURE v1: poke=0x40100100:{0|0x3F800000|0xBF800000|0x3F8CCCCD|0xBF3504F3|0x40400000|0x51000000|0xD1000000|0x3F000000|0x7FC00000} poke=0x40100104:{0|0x3F800000|0xBF800000|0x3F8CCCCD|0xBF3504F3|0x40400000|0x51000000|0xD1000000|0x3F000000|0x7FC00000}
// PON_FIXTURE v1: poke=0x40100108:{0|0x3F800000|0xBF800000|0x3F8CCCCD|0xBF3504F3|0x40400000|0x51000000|0xD1000000|0x3F000000|0x7FC00000} poke=0x4010010C:{0|0x3F800000|0xBF800000|0x3F8CCCCD|0xBF3504F3|0x40400000|0x51000000|0xD1000000|0x3F000000|0x7FC00000}

// this = t * v: the rotation applied to v, plus the translation, added as
// (c0 x + c1 y) + (c2 z + translation).
// PON_TEST: conv=thiscall args=ptr,ptr ret=void use=t0 use=v1
PON_FUNC(0x001B69D0) void hkVector4::setTransformedPos_001B69D0(const hkTransform& t, const hkVector4& v) {
    hkQuadReal p = v.m_quad;
    m_quad = (t.m_rotation[0].m_quad * HK_SPLAT(p, 0) + t.m_rotation[1].m_quad * HK_SPLAT(p, 1)) +
             (t.m_rotation[2].m_quad * HK_SPLAT(p, 2) + t.m_translation.m_quad);
}

// this = t^-1 * v: (v - translation) rotated by the transposed rotation.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void use=t0 use=v1
PON_FUNC(0x001B6A20) void hkVector4::setTransformedInversePos(const hkTransform& t, const hkVector4& v) {
    hkQuadReal rx, ry, rz;
    hkTranspose3(t.m_rotation[0].m_quad, t.m_rotation[1].m_quad, t.m_rotation[2].m_quad, rx, ry, rz);
    hkQuadReal d = v.m_quad - t.m_translation.m_quad;
    m_quad = hkRotateInverseDir(rx, ry, rz, d);
}

// this = r * v.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void use=t0 use=v1
PON_FUNC(0x001B6AA0) void hkVector4::setRotatedDir(const hkMatrix3& r, const hkVector4& v) {
    m_quad = hkRotateDir(r, v.m_quad);
}

// this = r^T * v (the inverse rotation); the w lane repeats z.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void use=t0 use=v1
PON_FUNC(0x001B6AF0) void hkVector4::setRotatedInverseDir(const hkMatrix3& r, const hkVector4& v) {
    hkQuadReal rx, ry, rz;
    hkTranspose3(r.m_col[0].m_quad, r.m_col[1].m_quad, r.m_col[2].m_quad, rx, ry, rz);
    m_quad = hkRotateInverseDir(rx, ry, rz, v.m_quad);
}
