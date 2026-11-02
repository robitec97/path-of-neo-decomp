// hkSphereShapeReflection.cpp - Havok library (hkcollide): the sphere shape's
// class description slot and reflection helpers (0x001A3ED0-0x001A3F8C). The
// function table 0x002B1914 (create, construct the info, destroy the info (the
// folded empty function 0x001D66A0), get the info, set from the info
// (0x0019A660, shape/hkTriangleShape.cpp)) and the name "hkSphereShape"
// (0x002B192C); the description is built by the static initializers
// (src/unknown/HavokStaticInitializers.cpp). The sphere's info is the convex
// info (its radius). The sphere's own code is shape/hkSphereShape.cpp.
#include "havok/hkcollide/hkShapes.h"

// The sphere's class description ("hkSphereShape", .bss).
extern hkClass g_hkSphereShapeClass_0037B3E4;
PON_REF(0x0037B3E4, &g_hkSphereShapeClass_0037B3E4);

// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C

// Reflection table entry 3: the info of a sphere (cdecl).
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x001A3ED0) void hkSphereShape_getCinfoFunc(const hkSphereShape* shape, hkConvexShapeCinfo* info) {
    shape->getCinfo(*info);
}

// Slot 3 of the sphere's vftable (0x002B14D4): the class description.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001A3EE0) const hkClass* __thiscall hkSphereShape_getClassType(const hkSphereShape* self) {
    return &g_hkSphereShapeClass_0037B3E4;
}

// Entry 0: a new sphere from an info.
// PON_TEST: args=ptr ret=ptr use=mem stub=0x00182EE0:{0x4C000000}
PON_FUNC(0x001A3EF0) hkShape* hkSphereShape_create(const hkConvexShapeCinfo* info) {
    return new hkSphereShape(*info);
}

// Entry 1: builds a default info in place (the convex info).
// PON_TEST: args={0|0x40000100} ret=void stub=0x0019A070:this
PON_FUNC(0x001A3F50) void hkSphereShapeCinfo_construct(void* where) {
    if (where)
        new (where) hkConvexShapeCinfo;
}
