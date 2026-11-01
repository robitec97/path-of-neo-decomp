// hkRotation.cpp - Havok math library: the rotation matrix of a quaternion
// (0x001B7020-0x001B70FC).
//
// Follows the atan2 approximation; hkGeometryUtility's code follows
// (0x001B7100). No __FILE__ string; the file name follows the class
// (hypothesis). x87 code: the products are stored to float temporaries except
// y2 * w and z2 * w, which stay on the x87 stack (unrounded).
#include "havok/hkmath/hkmath.h"

// PON_FIXTURE quat: poke=0x40000100:{0|0x3F800000|0x3F3504F3|0xBF000000|0x3F8CCCCD|0x7F7FFFFF|0x7FC00000}
// PON_FIXTURE quat: poke=0x40000104:{0|0x3F3504F3|0x3F000000|0xBF8CCCCD|0x7F7FFFFF}
// PON_FIXTURE quat: poke=0x40000108:{0|0xBF3504F3|0x3F000000|0x3E4CCCCD|0xFF7FFFFF}
// PON_FIXTURE quat: poke=0x4000010C:{0x3F800000|0x3F3504F3|0x3F000000|0xBF8CCCCD|0x7F7FFFFF}

// PON_TEST: conv=thiscall args=ptr ret=void use=quat
PON_FUNC(0x001B7020) void hkRotation::setFromQuaternion(const hkQuaternion& q) {
    const f32* v = (const f32*)&q.m_vec;
    x87 x2 = (x87)v[0] + v[0];
    x87 y2 = (x87)v[1] + v[1];
    f32 z2 = (f32)((x87)v[2] + v[2]);
    f32 xx = (f32)(x2 * v[0]);
    f32 xy = (f32)(y2 * v[0]);
    f32 xz = (f32)(z2 * v[0]);
    f32 yy = (f32)(y2 * v[1]);
    f32 yz = (f32)(z2 * v[1]);
    f32 zz = (f32)(z2 * v[2]);
    f32 xw = (f32)(x2 * v[3]);
    x87 yw = y2 * v[3];
    x87 zw = (x87)z2 * v[3];
    hkMatrix3& m = *this;
    m(0, 0) = (f32)(1.0f - ((x87)zz + yy));
    m(1, 0) = (f32)(xy + zw);
    m(2, 0) = (f32)(xz - yw);
    m(3, 0) = 0.0f;
    m(0, 1) = (f32)(xy - zw);
    m(1, 1) = (f32)(1.0f - ((x87)zz + xx));
    m(2, 1) = (f32)((x87)xw + yz);
    m(3, 1) = 0.0f;
    m(0, 2) = (f32)(yw + xz);
    m(1, 2) = (f32)((x87)yz - xw);
    m(2, 2) = (f32)(1.0f - ((x87)yy + xx));
    m(3, 2) = 0.0f;
}
