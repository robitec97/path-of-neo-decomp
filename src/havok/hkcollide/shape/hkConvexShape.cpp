// hkConvexShape.cpp - Havok library (hkcollide): hkConvexShape's own slots and
// the construction info bases (0x00199F50-0x0019A095). The object's .rdata is
// the member "radius" and the name "hkConvexShape" (0x002B138C-0x002B13A4); the
// name "hkSphereRepShape" (0x002B1378, the class between hkShape and
// hkConvexShape) precedes it. 0x00199F50 (the derived info constructor that
// adds nothing) is shared with the list shape's info (0x0019CB40).
#include "havok/hkcollide/hkShapes.h"

// ---- test fixtures --------------------------------------------------------------
// "vt": `this` has a fake vftable (0x4A600000) whose slots are real slot
// functions of other shapes (stubbed): slot 8 the triangle's castRay 0x0019A240,
// 12 the triangle's getSupportingVertex 0x0019A590.
// PON_FIXTURE vt: poke=0x4F000100:0x4A600000 poke=0x4A600020:0x0019A240 poke=0x4A600030:0x0019A590

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00199F50) hkShapeCinfo2::hkShapeCinfo2() {}

// The construction info of this shape: the user data and the radius (the
// welder's info is read with the same code: its child at +0x0C).
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x00199F60) void hkConvexShape::getCinfo(hkConvexShapeCinfo& cinfo) const {
    hkShape_getCinfo(this, cinfo);
    cinfo.m_radius = m_radius;
}

// Slot 7: the supporting vertex's projection plus the radius (x87, returned
// unrounded).
// PON_TEST: conv=thiscall args=ptr ret=double use=vt seeds=200
// PON_TEST: out=0x0019A590:1@0:{0x3F800000|0xBF800000|0x3DCCCCCD|0x7FC00000} out=0x0019A590:1@4:{0x40000000|0|0x3EAAAAAB}
// PON_TEST: out=0x0019A590:1@8:{0xC0400000|0x3F000000|0x80000000} out=0x0019A590:1@12:{0|0x3F800000}
// PON_TEST: poke=0x40000100:{0x3F800000|0x3F13CD3A|0|0xBF800000} poke=0x40000104:{0|0x3F13CD3A|0x3F800000}
// PON_TEST: poke=0x40000108:{0x3DCCCCCD|0xBF13CD3A|0} poke=0x4F00010C:{0x3D4CCCCD|0|0x3F800000|0x3C23D70A}
PON_FUNC(0x00199F80) x87 hkConvexShape::getMaximumProjection(const hkVector4& direction) const {
    hkVector4 support;
    hkConvexVt(this)->getSupportingVertex(direction, support);
    f32 projection = hkDot3S(support.m_quad, direction.m_quad);
    return (x87)projection + m_radius;
}

// Slot 9: casts the ray (slot 8) with the collector's early-out fraction; a hit
// is reported with the normal rotated by the body's transform and the body's
// key.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void use=vt seeds=150
// PON_TEST: poke=0x40100104:{0|0x10002|0xFFFFFFFF} poke=0x40100108:0x4D000000
// PON_TEST: poke=0x4D000020:{0x3F800000|0|0x3F3504F3|0x4CBEBC20} poke=0x4D000024:{0|0x3F800000|0xBF3504F3} poke=0x4D000028:{0|0x3DCCCCCD}
// PON_TEST: poke=0x4D000030:{0|0xBF800000|0x3F3504F3|0xCCBEBC20} poke=0x4D000034:{0x3F800000|0|0x3F3504F3} poke=0x4D000038:{0|0x3E4CCCCD}
// PON_TEST: poke=0x4D000040:{0|0x3F800000|0x40000000|0x3F800000} poke=0x4D000044:{0|0x3F000000} poke=0x4D000048:{0x3F800000|0xBF800000}
// PON_TEST: poke=0x4D00002C:0 poke=0x4D00003C:0 poke=0x4D00004C:{0|0x3F800000}
// PON_TEST: poke=0x40200100:0x4A620000 poke=0x4A620000:0x5B620000 poke=0x40200104:{0x3F800000|0x3F000000|0}
// PON_TEST: stub=0x0019A240:{0x4C000004|0x4C000000} poke=0x4C000000:0 poke=0x4C000004:1
// PON_TEST: out=0x0019A240:2@0:{0x3F800000|0|0x3F13CD3A|0x3F800000} out=0x0019A240:2@4:{0|0xBF800000|0x3F13CD3A|0x3F800000}
// PON_TEST: out=0x0019A240:2@8:{0|0x3F13CD3A|0x7FC00000|0x3F800000} out=0x0019A240:2@12:{0|0x3F800000}
// PON_TEST: out=0x0019A240:2@20:{0x3E800000|0x3F7FFFFF} deref=0x0019A240:2:24 deref=0x5B620000:1:24
PON_FUNC(0x00199FE0) void hkConvexShape::castRayWithCollector(const hkShapeRayCastInput& input, const hkCdBody& body,
                                                              hkRayHitCollector& collector) const {
    hkShapeRayCastOutput output;
    output.m_hitFraction = collector.m_earlyOutHitFraction;
    hkBool hit;
    if (hkVt(this)->castRay(&hit, input, output)->m_bool) {
        output.m_normal.m_quad = hkRotateDir(hkGetRotation(body.getTransform()), output.m_normal.m_quad);
        output.m_shapeKey = body.m_shapeKey;
        collector.addRayHit(body, output);
    }
}

// The default radius (the library's global 0x002E4784).
// PON_TEST: conv=thiscall ret=ptr poke=0x002E4784:{0x3D4CCCCD|0x3C23D70A}
PON_FUNC(0x0019A070) hkConvexShapeCinfo::hkConvexShapeCinfo() {
    m_radius = g_hkConvexShapeDefaultRadius_002E4784;
}

// Slot 3: the class description.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0019A090) const hkClass* hkConvexShape::getClassType() {
    return &g_hkConvexShapeClass_0037B2E8;
}
