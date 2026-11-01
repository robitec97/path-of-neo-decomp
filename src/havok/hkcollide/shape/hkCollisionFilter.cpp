// hkCollisionFilter.cpp - Havok library (hkcollide): hkCollisionFilter's
// class description slot (0x001999B0). The object's .rdata is the class name
// "hkCollisionFilter" (0x002B127C); the class description itself (0x0037B220)
// is built by the library's static initializers. RTTI vftable slot 3 of
// hkCollisionFilter (0x0029EFE0 and the game's SX2CollisionFilter, which does
// not override it).
#include "havok/hkcollide/hkShapes.h"

// Slot 3: the class description.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001999B0) const hkClass* __thiscall hkCollisionFilter_getClassType(const void*) {
    return &g_hkCollisionFilterClass_0037B220;
}
