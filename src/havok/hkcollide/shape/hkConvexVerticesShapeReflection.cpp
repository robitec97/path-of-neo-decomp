// hkConvexVerticesShapeReflection.cpp - Havok library (hkcollide): the convex
// vertices shape's class description slot, its info's destructor and the
// reflection helpers (0x001A4160-0x001A42D8). The function table 0x002B199C
// (create, construct the info, destroy the info (0x001A42D0 -> the info's
// destructor 0x001A4240), get the info, set from the info (0x0019A660,
// shape/hkTriangleShape.cpp)), the members "planeEquations" (0x002B19B4) and
// the name "hkConvexVerticesShape". The shape's own code is
// shape/hkConvexVerticesShape.cpp.
#include "havok/hkcollide/hkShapes.h"

// The shape's class description ("hkConvexVerticesShape", .bss).
extern hkClass g_hkConvexVerticesShapeClass_0037B434;
PON_REF(0x0037B434, &g_hkConvexVerticesShapeClass_0037B434);

// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C

// Reflection table entry 3: the info of the shape (cdecl).
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x001A4160) void hkConvexVerticesShape_getCinfoFunc(const hkConvexVerticesShape* shape,
                                                             hkConvexVerticesShapeCinfo* info) {
    shape->getCinfo(*info);
}

// Slot 3 of the shape's vftable (0x002B1664): the class description.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001A4170) const hkClass* __thiscall hkConvexVerticesShape_getClassType(const hkConvexVerticesShape* self) {
    return &g_hkConvexVerticesShapeClass_0037B434;
}

// Entry 0: a new shape from an info.
// PON_TEST: args=ptr ret=ptr use=mem stub=0x00182EE0:{0x4C000000}
PON_FUNC(0x001A4180) hkShape* hkConvexVerticesShape_create(const hkConvexVerticesShapeCinfo* info) {
    return new hkConvexVerticesShape(*info);
}

// An empty array (no storage, not owned).
static inline void hkCvsInfo_initArray(hkArray<hkVector4>& a) {
    a.m_data = 0;
    a.m_size = 0;
    a.m_capacityAndFlags = (s32)0x80000000;
}

// Entry 1: builds a default info in place: the convex info, no vertices, no
// planes.
// PON_TEST: args={0|0x40000100} ret=void stub=0x0019A070:this
PON_FUNC(0x001A41E0) void hkConvexVerticesShapeCinfo_construct(void* where) {
    if (where) {
        hkConvexVerticesShapeCinfo* info = (hkConvexVerticesShapeCinfo*)new (where) hkConvexShapeCinfo;
        hkCvsInfo_initArray(info->m_vertices);
        hkCvsInfo_initArray(info->m_planeEquations);
    }
}

// The info's destructor (thiscall; the implicit one, out of line): frees the
// planes' then the vertices' owned storage.
// PON_TEST: conv=thiscall this=0x4F000100 ret=void use=mem
// PON_TEST: poke=0x4F000108:0x4D000000 poke=0x4F000110:{4|0x80000004|0} poke=0x4F000114:0x4D100000 poke=0x4F00011C:{2|0x80000003|5}
PON_FUNC(0x001A4240) void __thiscall hkConvexVerticesShapeCinfo_destructor(hkConvexVerticesShapeCinfo* self) {
    if (self->m_planeEquations.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(self->m_planeEquations.m_data,
                                             (self->m_planeEquations.m_capacityAndFlags & 0x7FFFFFFF) << 4,
                                             HK_MEMCLASS_ARRAY);
    if (self->m_vertices.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(self->m_vertices.m_data,
                                             (self->m_vertices.m_capacityAndFlags & 0x7FFFFFFF) << 4,
                                             HK_MEMCLASS_ARRAY);
}

// Entry 2: destroys an info in place (cdecl; a jump to the destructor).
// PON_TEST: args=0x40000100 ret=void
PON_FUNC(0x001A42D0) void hkConvexVerticesShapeCinfo_destroy(void* info) {
    hkConvexVerticesShapeCinfo_destructor((hkConvexVerticesShapeCinfo*)info);
}
