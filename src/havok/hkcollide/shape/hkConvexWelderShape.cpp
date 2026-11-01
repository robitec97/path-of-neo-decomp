// hkConvexWelderShape.cpp - Havok library (hkcollide): the convex welder shape
// (0x0019A870-0x0019A9BA; RTTI vftable 0x0029F510), which forwards its queries
// to the compound shape it welds. The object's .rdata: the member
// "compoundShapeToBeWelded" (a pointer to hkBvTreeShape's description), the
// reflection function table 0x002B1480 (create, construct the info, destroy
// the info (0x001D66A0), get the info, set from the info (0x0019A660)) and the
// name "hkConvexWelderShape" (0x002B1470-0x002B14B0). The game builds one in
// SX2Physics.cpp (with the info constructor 0x0019A8F0).
#include "havok/hkcollide/hkShapes.h"

// ---- test fixtures --------------------------------------------------------------
// "child": the welded shape (0x4B000000) has a fake vftable whose slots are
// real slot functions of other shapes (stubbed): 6 the list's getAabb
// 0x0019C0E0, 8 the triangle's castRay 0x0019A240, 9 the convex castRay with a
// collector 0x00199FE0.
// PON_FIXTURE child: poke=0x4F00010C:0x4B000000 poke=0x4B000000:0x4A600000 poke=0x4A600018:0x0019C0E0
// PON_FIXTURE child: poke=0x4A600020:0x0019A240 poke=0x4A600024:0x00199FE0
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C

// Slot 6: the welded shape's AABB.
// PON_TEST: conv=thiscall args=ptr,float,ptr ret=void use=child
PON_FUNC(0x0019A870) void hkConvexWelderShape::getAabb(const hkTransform& localToWorld, f32 tolerance, hkAabb& out) {
    m_compoundShape->getAabb(localToWorld, tolerance, out);
}

// Slot 5: type 20 (no name in the type-name function 0x00199850).
// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x0019A880) s32 hkConvexWelderShape::getType() {
    return 20;
}

// Slot 8: the welded shape's ray cast (its result pointer is not used).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr use=child stub=0x0019A240:{0x4C000000|0}
PON_FUNC(0x0019A890) hkBool* hkConvexWelderShape::castRay(hkBool* result, const hkShapeRayCastInput& input,
                                                          hkShapeRayCastOutput& output) const {
    m_compoundShape->castRay(result, input, output);
    return result;
}

// Slot 9: the welded shape as a child body of `body`.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void use=child deref=0x00199FE0:1:16
// PON_TEST: poke=0x40100104:{0|0x10002} poke=0x40100108:{0x4D000000|0x4D100000}
PON_FUNC(0x0019A8B0) void hkConvexWelderShape::castRayWithCollector(const hkShapeRayCastInput& input,
                                                                    const hkCdBody& body,
                                                                    hkRayHitCollector& collector) const {
    hkCdBody childBody;
    childBody.m_shape = m_compoundShape;
    childBody.m_shapeKey = body.m_shapeKey;
    childBody.m_motion = body.m_motion;
    childBody.m_parent = &body;
    hkVt(m_compoundShape)->castRayWithCollector(input, childBody, collector);
}

// The default info: no compound shape.
// PON_TEST: conv=thiscall ret=ptr stub=0x00199F30:this
PON_FUNC(0x0019A8F0) hkConvexWelderShapeCinfo::hkConvexWelderShapeCinfo() : m_compoundShapeToBeWelded(NULL) {}

// Reflection table entry 3: the info (the convex shape's code: +0x0C to +4).
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x0019A910) void hkConvexWelderShape_getCinfoFunc(const hkConvexWelderShape* shape,
                                                           hkConvexWelderShapeCinfo* info) {
    ((const hkConvexShape*)(const hkShape*)shape)->getCinfo(*(hkConvexShapeCinfo*)(hkShapeCinfo*)info);
}

// Slot 3: the class description.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0019A920) const hkClass* hkConvexWelderShape::getClassType() {
    return &g_hkConvexWelderShapeClass_0037B360;
}

// Entry 1: builds a default info in place (the constructor inline).
// PON_TEST: args={0|0x40000100} ret=void stub=0x00199F30:this
PON_FUNC(0x0019A930) void hkConvexWelderShapeCinfo_construct(void* where) {
    if (where) {
        hkConvexWelderShapeCinfo* info = (hkConvexWelderShapeCinfo*)new (where) hkShapeCinfo;
        info->m_compoundShapeToBeWelded = NULL;
    }
}

// Entry 0: a new welder from an info (references the compound shape).
// PON_TEST: args=ptr ret=ptr use=mem stub=0x00182EE0:{0x4C000000}
// PON_TEST: poke=0x40000100:{0|9} poke=0x40000104:0x4B000000 poke=0x4B000006:{1|0x7FFF|0xFFFF}
PON_FUNC(0x0019A980) hkShape* hkConvexWelderShape_create(const hkConvexWelderShapeCinfo* info) {
    return new hkConvexWelderShape(*info);
}
