// hkCapsuleShapeReflection.cpp - Havok library (hkcollide): the capsule
// shape's class description slot, construction info and reflection helpers
// (0x0019A750-0x0019A86D). The object's .rdata: the members "vertexA",
// "vertexB", the function table 0x002B1448 (create, construct the info,
// destroy the info (the folded empty function 0x001D66A0), get the info,
// update from the info) and the name "hkCapsuleShape" (0x002B1428-0x002B1460).
// The capsule's own code is earlier in the library (Havok part 1's
// shape/hkCapsuleShape.cpp, 0x00185730-0x00186225).
#include "havok/hkcollide/hkShapes.h"

// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C

// Reflection table entry 3: the info of a capsule (cdecl).
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x0019A750) void hkCapsuleShape_getCinfoFunc(const hkCapsuleShape* shape, hkCapsuleShapeCinfo* info) {
    shape->getCinfo(*info);
}

// Entry 4: updates a capsule from an info (cdecl).
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x0019A760) void hkCapsuleShape_updateFromCinfoFunc(hkCapsuleShape* shape, const hkCapsuleShapeCinfo* info) {
    shape->updateFromCinfo(*info);
}

// Slot 3: the class description (also the slot of the capsule's vftable
// 0x002B0A00).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0019A770) const hkClass* hkCapsuleShape::getClassType() {
    return &g_hkCapsuleShapeClass_0037B338;
}

// Entry 0: a new capsule from an info.
// PON_TEST: args=ptr ret=ptr use=mem stub=0x00182EE0:{0x4C000000}
PON_FUNC(0x0019A780) hkShape* hkCapsuleShape_create(const hkCapsuleShapeCinfo* info) {
    return new hkCapsuleShape(*info);
}

// The default info: the default radius, the segment from the origin to (1, 0, 0).
// (The game's SX2LevitateSystemController.cpp calls it hkShellShapeCinfo.)
// PON_TEST: conv=thiscall ret=ptr stub=0x0019A070:this
PON_FUNC(0x0019A7E0) hkCapsuleShapeCinfo::hkCapsuleShapeCinfo() {
    m_vertices[0].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    m_vertices[1].m_quad = (hkQuadReal){1.0f, 0.0f, 0.0f, 0.0f};
}

// Entry 1: builds a default info in place (the constructor above inline).
// PON_TEST: args={0|0x40000100} ret=void stub=0x0019A070:this
PON_FUNC(0x0019A810) void hkCapsuleShapeCinfo_construct(void* where) {
    if (where) {
        hkCapsuleShapeCinfo* info = (hkCapsuleShapeCinfo*)new (where) hkConvexShapeCinfo;
        info->m_vertices[0].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
        info->m_vertices[1].m_quad = (hkQuadReal){1.0f, 0.0f, 0.0f, 0.0f};
    }
}
