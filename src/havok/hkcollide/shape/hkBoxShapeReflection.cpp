// hkBoxShapeReflection.cpp - Havok library (hkcollide): the box shape's class
// description slot and reflection helpers (0x001A3F90-0x001A4066). The
// function table 0x002B194C (create, construct the info, destroy the info (the
// folded empty function 0x001D66A0), get the info, set from the info
// (0x0019A660, shape/hkTriangleShape.cpp)), the member "halfExtents"
// (0x002B1964) and the name "hkBoxShape" (0x002B1970). The box's own code is
// shape/hkBoxShape.cpp.
#include "havok/hkcollide/hkShapes.h"

// The box's class description ("hkBoxShape", .bss).
extern hkClass g_hkBoxShapeClass_0037B40C;
PON_REF(0x0037B40C, &g_hkBoxShapeClass_0037B40C);

// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C

// Reflection table entry 3: the info of a box (cdecl).
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x001A3F90) void hkBoxShape_getCinfoFunc(const hkBoxShape* shape, hkBoxShapeCinfo* info) {
    shape->getCinfo(*info);
}

// Slot 3 of the box's vftable (0x002B161C): the class description.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001A3FA0) const hkClass* __thiscall hkBoxShape_getClassType(const hkBoxShape* self) {
    return &g_hkBoxShapeClass_0037B40C;
}

// Entry 0: a new box from an info.
// PON_TEST: args=ptr ret=ptr use=mem stub=0x00182EE0:{0x4C000000}
PON_FUNC(0x001A3FB0) hkShape* hkBoxShape_create(const hkBoxShapeCinfo* info) {
    return new hkBoxShape(*info);
}

// Entry 1: builds a default info in place: the convex info, half extents
// (1, 1, 1, 0).
// PON_TEST: args={0|0x40000100} ret=void stub=0x0019A070:this
PON_FUNC(0x001A4010) void hkBoxShapeCinfo_construct(void* where) {
    if (where) {
        hkBoxShapeCinfo* info = (hkBoxShapeCinfo*)new (where) hkConvexShapeCinfo;
        info->m_halfExtents.m_quad = (hkQuadReal){1.0f, 1.0f, 1.0f, 0.0f};
    }
}
