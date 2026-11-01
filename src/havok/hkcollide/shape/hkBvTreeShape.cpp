// hkBvTreeShape.cpp - Havok library (hkcollide): hkBvTreeShape's class
// description slot (0x00199AB0). The object's .rdata is the member
// "shapeCollection" (a pointer to hkShapeCollection's description) and the name
// "hkBvTreeShape" (0x002B12A0-0x002B12C0). The rest of the class is in the
// game's SX2CollisionMesh.cpp (header code) and the bounding-volume tree code
// of other library objects. Its getType (slot 5) is the folded `return 3`
// 0x0019A0B0 (hkTriangleShape.cpp).
#include "havok/hkcollide/hkShapes.h"

// Slot 3 of hkBvTreeShape (RTTI vftable 0x0029EFF8) and SX2BvTreeShape.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00199AB0) const hkClass* __thiscall hkBvTreeShape_getClassType(const hkShape*) {
    return &g_hkBvTreeShapeClass_0037B248;
}
