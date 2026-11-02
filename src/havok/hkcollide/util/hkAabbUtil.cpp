// hkAabbUtil.cpp - Havok library (hkcollide): the AABB of a set of strided
// points (0x001A4070, cdecl). Caller: hkConvexVerticesShape's vertex set-up
// (copyVertexData 0x0019BB10 in shape/hkConvexVerticesShape.cpp: the shape's AABB
// centre and half extents). Name descriptive (Havok's hkAabbUtil family;
// hkAabbUtil_calcAabbWithCenter is 0x0019B6C0).
//
// Float code: x87 loads / compares / stores of floats (no arithmetic): the
// selects keep the stored float when it compares greater (max) / smaller (min),
// else take the point's (ties and NaN take the point's).
#include "havok/hkcollide/hkcollide.h"

// min = max = the first point (w 0); then every point (the first again) grows
// max (x, y, z), then min.
// PON_FIXTURE pts: poke=0x40000100:{0x3F800000|0xBF800000|0|0x7FC00000} poke=0x40000104:{0x40000000|0xC1200000|0x80000000}
// PON_FIXTURE pts: poke=0x40000108:{0x3DCCCCCD|0xBF000000|0x7FC00000|0} poke=0x4000010C:{0x12345678|0}
// PON_FIXTURE pts: poke=0x40000110:{0xBF800000|0x3F800000|0x7FC00000|0} poke=0x40000114:{0x40400000|0xC0000000|0x40000000}
// PON_FIXTURE pts: poke=0x40000118:{0x3E800000|0xC2C80000|0x3DCCCCCD} poke=0x4000011C:{0x40800000|0x3F000000|0x80000000}
// PON_FIXTURE pts: poke=0x40000120:{0x3F800000|0xBF000000|0x80000000} poke=0x40000124:{0xC1200000|0x41200000|0x7FC00000}
// PON_FIXTURE pts: poke=0x40000128:{0x41200000|0x3F800000|0xBDCCCCCD} poke=0x4000012C:{0|0x3F800000}
// PON_FIXTURE pts: poke=0x40000130:{0x3F000000|0xC0400000|0x7FC00000} poke=0x40000134:{0x3F800000|0|0x40A00000}
// PON_FIXTURE pts: poke=0x40000138:{0xBF800000|0x3F800000|0x3F000000} poke=0x4000013C:{0x3F800000|0}
// PON_TEST: args=0x40000100,{0|1|2|3|4|-1},{16|12|8|32},0x40100100 ret=void use=pts seeds=200
PON_FUNC(0x001A4070) void hkAabbUtil_calcAabbOfPoints_001A4070(const f32* points, int numPoints, int striding,
                                                               hkAabb& out) {
    out.m_min.m_quad[0] = points[0];
    out.m_min.m_quad[1] = points[1];
    out.m_min.m_quad[2] = points[2];
    out.m_min.m_quad[3] = 0.0f;
    out.m_max = out.m_min;
    const u8* p = (const u8*)points;
    for (int i = numPoints; i > 0; i--) {
        const f32* v = (const f32*)p;
        f32 m;
        m = out.m_max.m_quad[0];
        out.m_max.m_quad[0] = m > v[0] ? m : v[0];
        m = out.m_max.m_quad[1];
        out.m_max.m_quad[1] = m > v[1] ? m : v[1];
        m = out.m_max.m_quad[2];
        out.m_max.m_quad[2] = m > v[2] ? m : v[2];
        m = out.m_min.m_quad[0];
        out.m_min.m_quad[0] = m < v[0] ? m : v[0];
        m = out.m_min.m_quad[1];
        out.m_min.m_quad[1] = m < v[1] ? m : v[1];
        m = out.m_min.m_quad[2];
        out.m_min.m_quad[2] = m < v[2] ? m : v[2];
        p += striding;
    }
}
