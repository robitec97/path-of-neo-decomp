// hkShape.cpp - Havok library (hkcollide): hkShape's own code (0x001999C0-
// 0x001999E0, 0x00199F30-0x00199F40).
//
// Two groups in .text: the user-data helpers and the default maximum
// projection (with the sign mask 0x002B1290, the first .rdata after
// "hkCollisionFilter"), then, after hkBvTreeShape and hkShapeCollection, the
// construction info's constructor and the class description slot (with the
// member "userData" and the name "hkShape", 0x002B1354-0x002B1370). Both are
// kept in one file here; the original may have had them in two objects
// (hypothesis).
#include "havok/hkcollide/hkShapes.h"

// ---- test fixtures --------------------------------------------------------------
// "vt": `this` has a fake vftable (0x4A600000) whose slots are stub addresses
// (config/stub_stack_bytes.d/hkShapes.tsv).
// PON_FIXTURE vt: poke=0x4F000100:0x4A600000 poke=0x4A600014:0x5B600014 poke=0x4A600018:0x5B600018
// PON_FIXTURE vt: poke=0x4A60001C:0x5B60001C poke=0x4A600020:0x5B600020 poke=0x4A600024:0x5B600024
// PON_FIXTURE vt: poke=0x4A600028:0x5B600028 poke=0x4A60002C:0x5B60002C poke=0x4A600030:0x5B600030
// PON_FIXTURE vt: poke=0x4A600034:0x5B600034

// Copies the user data from a construction info (the shapes' reflection
// helpers call it).
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001999C0) void __thiscall hkShape_setFromCinfo(hkShape* self, const hkShapeCinfo& cinfo) {
    hkShapeUserData(self) = cinfo.m_userData;
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x001999D0) void __thiscall hkShape_getCinfo(const hkShape* self, hkShapeCinfo& cinfo) {
    cinfo.m_userData = hkShapeUserData(self);
}

// Slot 7: the largest projection of the shape onto `direction`, from its AABB
// under the identity transform: the AABB corner that points along the
// direction, dotted with it.
// PON_TEST: conv=thiscall args=ptr ret=float use=vt deref=0x5B600018:0:64 seeds=200
// PON_TEST: out=0x5B600018:2@0:{0xBF800000|0xC0000000|0|0x3F800000} out=0x5B600018:2@4:{0xBF000000|0x40400000|0x80000000}
// PON_TEST: out=0x5B600018:2@8:{0xC1200000|0x3DCCCCCD|0} out=0x5B600018:2@12:{0|0x3F800000|0x7FC00000}
// PON_TEST: out=0x5B600018:2@16:{0x3F800000|0x40000000|0x3F800000|0x40400000} out=0x5B600018:2@20:{0x3F000000|0x40800000|0x7FC00000}
// PON_TEST: out=0x5B600018:2@24:{0x41200000|0x3E4CCCCD|0} out=0x5B600018:2@28:{0|0x3F800000}
// PON_TEST: poke=0x40000100:{0x3F800000|0xBF800000|0|0x80000000|0x3F13CD3A} poke=0x40000104:{0|0xBF13CD3A|0x3F800000|0x80000000}
// PON_TEST: poke=0x40000108:{0x3F13CD3A|0xBF800000|0|0x7FC00000} poke=0x4000010C:{0|0x3F800000}
PON_FUNC(0x001999E0) f32 __thiscall hkShape_getMaximumProjection(const hkShape* self, const hkVector4& direction) {
    hkTransform identity;
    identity.m_rotation[0].m_quad = (hkQuadReal){1.0f, 0.0f, 0.0f, 0.0f};
    identity.m_rotation[1].m_quad = (hkQuadReal){0.0f, 1.0f, 0.0f, 0.0f};
    identity.m_rotation[2].m_quad = (hkQuadReal){0.0f, 0.0f, 1.0f, 0.0f};
    identity.m_translation.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    hkAabb aabb;
    hkVt(self)->getAabb(identity, 0.0f, aabb);
    hkQuadReal dir = direction.m_quad;
    hkQuadReal half = hkQuadSplat(0.5f);
    hkQuadReal center = half * (aabb.m_max.m_quad + aabb.m_min.m_quad);
    hkQuadReal extent = half * (aabb.m_max.m_quad - aabb.m_min.m_quad);
    hkQuadReal corner = hkQuadXor(extent, hkQuadAnd(dir, g_hkShapeSignMask_002B1290)) + center;
    return hkDot3S(corner, dir);
}

// ---- hkShapeCinfo ------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00199F30) hkShapeCinfo::hkShapeCinfo() : m_userData(0) {}

// Slot 3: the class description.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00199F40) const hkClass* __thiscall hkShape_getClassType(const hkShape*) {
    return &g_hkShapeClass_0037B298;
}
