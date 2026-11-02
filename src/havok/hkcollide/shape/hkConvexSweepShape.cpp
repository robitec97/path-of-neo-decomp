// hkConvexSweepShape.cpp - Havok library (hkcollide): the convex sweep shape
// (0x001BE810-0x001BED85; vftable 0x002B35B8, no RTTI, 0x40 bytes, type 23;
// declarations in hkConvexSweepShape.h). Slots 1/2 are hkSerializable's, 4
// 0x001B60D0, 7 and 9 hkConvexShape's, 15 the folded `return -1` 0x000FA179;
// slot 16 is the shape's own. Every query goes to the convex child; the
// supporting vertex, the vertices and the AABB are moved by the sweep. The
// object's .rdata: the members "childShape", "maxLinearVelocity",
// "linearVelocityClipDiff", the reflection function table 0x002B3630 (create,
// construct the info, destroy the info (the folded empty 0x001D66A0), get the
// info, update from the info) and the name (0x002B3648-0x002B3674); the class
// description is at 0x0037B85C.
//
// The game makes grenades with it (SX2Physics.cpp: hkGrenadeShapeCinfo =
// 0x001BEC70, hkGrenadeShape = 0x001BEBF0, hkGrenadeBody_001BEBD0 =
// 0x001BEBD0, which hands the body to the sweep shapes under its shape).
//
// Float code: vectors SSE; the velocity squares of the constructor and
// setFromCinfo are x87 (53-bit), rounded when stored.
#include "havok/hkcollide/shape/hkConvexSweepShape.h"

extern hkClass g_hkConvexSweepShapeClass_0037B85C;
PON_REF(0x0037B85C, &g_hkConvexSweepShapeClass_0037B85C);
// hkConvexShape::getCinfo (0x00199F60) on the info's convex part.
void __thiscall hkConvexShape_getCinfo_00199F60S(const hkConvexShape* self, hkConvexShapeCinfo& cinfo);
PON_REF(0x00199F60, &hkConvexShape_getCinfo_00199F60S);

// Finds the sweep shapes under `shape` (through collections, bounding volume
// (tree) shapes, the welder and transform shapes) and sets their body.
void hkConvexSweepShape_setRigidBody(const hkShape* shape, hkRigidBody* body);   // 0x001BEAD0
void hkConvexSweepShape_setRigidBodyOfBody(hkRigidBody* body);                   // 0x001BEBD0

// ---- test fixtures --------------------------------------------------------------
// The memory manager (hkMemory's vftable 0x002B045C).
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "sweep": `this` (0x4F000100) sweeps the child 0x4B000000 (a box: vftable
// 0x002B1610, radius 0x4B00000C) by 0x4F000110.
// PON_FIXTURE sweep: poke=0x4F000130:0x4B000000 poke=0x4B000000:0x002B1610 poke=0x4B00000C:{0x3D4CCCCD|0x3F000000}
// PON_FIXTURE sweep: poke=0x4F000110:{0x3F800000|0|0xBF000000|0x41200000} poke=0x4F000114:{0x40000000|0|0x3E800000}
// PON_FIXTURE sweep: poke=0x4F000118:{0|0xC0400000|0x3DCCCCCD} poke=0x4F00011C:{0|0x3F800000}
// "vt": a fake vftable 0x4A600000 for the shapes 0x4B000000-0x4B300000: slot
// 0 a stub address (config/stub_stack_bytes.d/hkShapes.tsv), slots 5 / 11 /
// 12 / 13 real functions (the sweep's getType, the folded `return 0`, the
// list's getNextKey / getChildShape), stubbed by the tests that call them.
// PON_FIXTURE vt: poke=0x4A600014:0x001BE9C0 poke=0x4A60002C:0x001B60E0 poke=0x4A600030:0x0019C170
// PON_FIXTURE vt: poke=0x4A600034:0x0019C190 poke=0x4A600000:0x5B630000

// The destructor: releases the child, then ~hkSerializable (out of line).
// PON_TEST: conv=thiscall ret=void poke=0x4F000130:0x4B000000 poke=0x4B000000:0x4A600000 poke=0x4B000006:{1|2|0x10}
// PON_TEST: use=vt
PON_FUNC(0x001BE810) hkConvexSweepShape::~hkConvexSweepShape() {
    const_cast<hkConvexShape*>(m_childShape)->removeReference();
}

// The info: the convex part, the child and the speeds.
// PON_TEST: conv=thiscall args=ptr ret=void stub=0x00199F60:this
PON_FUNC(0x001BE870) void hkConvexSweepShape::getCinfo(hkConvexSweepShapeCinfo& cinfo) const {
    hkConvexShape_getCinfo_00199F60S(this, cinfo);
    cinfo.m_childShape = m_childShape;
    cinfo.m_maxLinearVelocity = m_maxLinearVelocity;
    cinfo.m_linearVelocityClipDiff = m_linearVelocityClipDiff;
}

// Updates from an info: the user data and the speeds (not the child).
// PON_TEST: conv=thiscall args=ptr ret=void stub=0x001999C0:this
// PON_TEST: poke=0x4000010C:{0x41A00000|0x40B00000|0x3F8CCCCD|0x7FC00000|0x5F000000}
// PON_TEST: poke=0x40000110:{0x40A00000|0x3E4CCCCD|0x41A00000|0|0x7F800000}
PON_FUNC(0x001BE8A0) void hkConvexSweepShape::setFromCinfo(const hkConvexSweepShapeCinfo& cinfo) {
    hkShape_setFromCinfo(this, cinfo);
    m_maxLinearVelocity = cinfo.m_maxLinearVelocity;
    m_maxLinearVelocitySqrd = (f32)((x87)cinfo.m_maxLinearVelocity * cinfo.m_maxLinearVelocity);
    m_linearVelocityClipDiff = cinfo.m_linearVelocityClipDiff;
    x87 d = (x87)m_maxLinearVelocity - cinfo.m_linearVelocityClipDiff;
    m_clipVelocitySqrd = (f32)(d * d);
}

// Slot 14: the child's.
// PON_TEST: conv=thiscall args=ptr ret=void use=sweep
PON_FUNC(0x001BE8E0) void hkConvexSweepShape::getFirstVertex(hkVector4& vertex) const {
    hkConvexVt(m_childShape)->getFirstVertex(vertex);
}

// Slot 12: the child's supporting vertex, moved by the sweep when the
// direction points along it (the w lane, the vertex id, kept).
// PON_TEST: conv=thiscall args=ptr,ptr ret=void use=sweep seeds=100
// PON_TEST: poke=0x40000100:{0x3F800000|0|0xBF800000|0x3F3504F3} poke=0x40000104:{0|0x3F800000|0xBF3504F3}
// PON_TEST: poke=0x40000108:{0|0x3F000000|0xBF800000|0x7FC00000}
// PON_TEST: out=0x0019AE50:1@0:{0x3F800000|0xBF000000|0} out=0x0019AE50:1@4:{0x40000000|0|0x3E800000}
// PON_TEST: out=0x0019AE50:1@8:{0xBF800000|0x41200000} out=0x0019AE50:1@12:{0x3F000010|0x3F000020|0x7FA00000}
PON_FUNC(0x001BE8F0) void hkConvexSweepShape::getSupportingVertex(const hkVector4& direction, hkVector4& vertex) const {
    hkConvexVt(m_childShape)->getSupportingVertex(direction, vertex);
    hkQuadReal sweep = m_sweep.m_quad;
    if (hkDot3S(sweep, direction.m_quad) > 0.0f) {
        x87 id = vertex.m_quad[3];
        vertex.m_quad = vertex.m_quad + sweep;
        vertex.m_quad[3] = (f32)id;
    }
}

// Slot 13: the child's vertices, each moved by the sweep (w lanes kept).
// PON_TEST: conv=thiscall args=ptr,{0|1|2|3|-1},ptr ret=void use=sweep
// PON_TEST: poke=0x40200100:{0x3F800000|0} poke=0x40200104:{0x40000000|0xBF800000} poke=0x40200108:0x3E800000
// PON_TEST: poke=0x4020010C:{0x3F000010|0x7FA00000} poke=0x40200110:{0xC0000000|0x3DCCCCCD} poke=0x40200114:0
// PON_TEST: poke=0x40200118:{0x41200000|0x3F000000} poke=0x4020011C:0x3F000020 poke=0x40200120:0x3F800000
// PON_TEST: poke=0x40200124:{0|0x42C80000} poke=0x40200128:0xBF800000 poke=0x4020012C:{0x3F000030|0}
PON_FUNC(0x001BE960) void hkConvexSweepShape::convertVertexIdsToVertices(const u16* ids, int numIds,
                                                                         hkVector4* vertices) const {
    hkConvexVt(m_childShape)->convertVertexIdsToVertices(ids, numIds, vertices);
    for (int i = 0; i < numIds; i++) {
        x87 id = vertices[i].m_quad[3];
        vertices[i].m_quad = vertices[i].m_quad + m_sweep.m_quad;
        vertices[i].m_quad[3] = (f32)id;
    }
}

// Slot 5.
// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x001BE9C0) s32 hkConvexSweepShape::getType() {
    return HK_SHAPE_UTILITY_CONVEX_SWEEP;
}

// Slot 6: the child's box, grown in the direction the body moves in one step
// (its linear velocity times the world's step).
// PON_TEST: conv=thiscall args=ptr,float,ptr ret=void use=sweep seeds=100
// PON_TEST: poke=0x4F000134:{0|0x40500100|0x40500100} poke=0x40500108:0x40600100 poke=0x40600250:{0x3C888889|0x3F800000|0}
// PON_TEST: poke=0x4050013C:0x40700100 poke=0x40700140:{0x41200000|0xC1A00000|0} poke=0x40700144:{0|0x40A00000|0xBF800000}
// PON_TEST: poke=0x40700148:{0xC2C80000|0x3F800000|0x7FC00000} poke=0x4070014C:{0|0x3F800000}
// PON_TEST: out=0x0019AE20:2@0:{0xBF800000|0x40000000|0x7FC00000|0} out=0x0019AE20:2@4:{0xC0000000|0x3F800000}
// PON_TEST: out=0x0019AE20:2@8:{0|0xC1200000|0x3F000000} out=0x0019AE20:2@12:{0|0x3F800000}
// PON_TEST: out=0x0019AE20:2@16:{0x3F800000|0x40400000|0x7FC00000|0x40000000} out=0x0019AE20:2@20:{0x40000000|0x3F800000}
// PON_TEST: out=0x0019AE20:2@24:{0x3F000000|0x41200000|0x40800000} out=0x0019AE20:2@28:{0|0x3F800000}
PON_FUNC(0x001BE9D0) void hkConvexSweepShape::getAabb(const hkTransform& localToWorld, f32 tolerance, hkAabb& out) {
    hkVt(m_childShape)->getAabb(localToWorld, tolerance, out);
    hkRigidBody* body = m_body;
    hkQuadReal move;
    if (body == NULL) {
        move = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    } else {
        f32 dt = body->m_world->m_stepDeltaTime;
        move = hkQuadSplat(dt) * body->m_motion->m_linearVelocity.m_quad;
    }
    hkQuadReal max = out.m_max.m_quad;
    out.m_max.m_quad = __builtin_ia32_maxps(max + move, max);
    hkQuadReal min = out.m_min.m_quad;
    out.m_min.m_quad = __builtin_ia32_minps(min + move, min);
}

// Slot 8: the child's.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr use=sweep
PON_FUNC(0x001BEA50) hkBool* hkConvexSweepShape::castRay(hkBool* result, const hkShapeRayCastInput& input,
                                                         hkShapeRayCastOutput& output) const {
    hkVt(m_childShape)->castRay(result, input, output);
    return result;
}

// Slot 16: casts against the child with a body for it (the shape's key and
// motion, the given body as its parent).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void use=sweep deref=0x00199FE0:1:16
PON_FUNC(0x001BEA70) void hkConvexSweepShape::castRayWithCollectorOnChild(const hkShapeRayCastInput& input,
                                                                         const hkCdBody& body,
                                                                         hkRayHitCollector& collector) const {
    hkCdBody child;
    child.m_shape = m_childShape;
    child.m_shapeKey = body.m_shapeKey;
    child.m_motion = body.m_motion;
    child.m_parent = &body;
    hkVt(m_childShape)->castRayWithCollector(input, child, collector);
}

// Slot 10: the child's.
// PON_TEST: conv=thiscall args=ptr ret=void use=sweep
PON_FUNC(0x001BEAB0) void hkConvexSweepShape::getCollisionSpheresInfo(hkCollisionSpheresInfo& info) const {
    hkConvexVt(m_childShape)->getCollisionSpheresInfo(info);
}

// Slot 11: the child's.
// PON_TEST: conv=thiscall args=ptr ret=ptr use=sweep
PON_FUNC(0x001BEAC0) hkVector4* hkConvexSweepShape::getCollisionSpheres(hkVector4* spheres) const {
    return hkConvexVt(m_childShape)->getCollisionSpheres(spheres);
}

// The shapes (0x4B000000-0x4B300000) all use the fake vftable; getType's
// stub decides each one's type per call (collections: 2 / 10; the single
// child at +0x0C: 3, 19, 21; at +0x10: 17; at +0x0C's +0x0C: 20; 23 a sweep
// shape; others end).
// PON_TEST: args=ptr,ptr ret=void use=vt seeds=200
// PON_TEST: poke=0x40000100:0x4A600000 poke=0x4000010C:0x4B000000 poke=0x40000110:{0x4B100000|0}
// PON_TEST: poke=0x4B000000:0x4A600000 poke=0x4B00000C:0x4B200000 poke=0x4B000010:0x4B300000
// PON_TEST: poke=0x4B100000:0x4A600000 poke=0x4B10000C:0x4B300000 poke=0x4B100010:0x4B200000
// PON_TEST: poke=0x4B200000:0x4A600000 poke=0x4B20000C:0x4B300000 poke=0x4B200010:0x4B300000
// PON_TEST: poke=0x4B300000:0x4A600000 poke=0x4B30000C:0x4B000000 poke=0x4B300010:{0|0x4B000000}
// PON_TEST: stub=0x001BE9C0:{2|3|10|17|19|20|21|23|1|24|0}/{23|3|17|20|2|1}/{23|21|5}/{23|0}
// PON_TEST: stub=0x001B60E0:{0|1|0xFFFFFFFF} stub=0x0019C170:{2|0xFFFFFFFF}/0xFFFFFFFF stub=0x0019C190:{0x4B100000|0x4B200000}
PON_FUNC(0x001BEAD0) void hkConvexSweepShape_setRigidBody(const hkShape* shape, hkRigidBody* body) {
    while (shape != NULL) {
        switch (hkVt(shape)->getType()) {
        case HK_SHAPE_COLLECTION:
        case HK_SHAPE_LIST: {
            u8 buffer[0x100];
            for (u32 key = hkVt(shape)->getFirstKey(); key != (u32)-1; key = hkVt(shape)->getNextKey(key))
                hkConvexSweepShape_setRigidBody(hkVt(shape)->getChildShape(key, buffer), body);
            return;
        }
        case HK_SHAPE_BV_TREE:
        case HK_SHAPE_MOPP:
        case HK_SHAPE_TRANSFORM:
            shape = *(const hkShape* const*)((const u8*)shape + 0x0C);
            break;
        case HK_SHAPE_BV:
            shape = *(const hkShape* const*)((const u8*)shape + 0x10);
            break;
        case 20:   // the convex welder: its compound shape's child
            shape = *(const hkShape* const*)(*(const u8* const*)((const u8*)shape + 0x0C) + 0x0C);
            break;
        case HK_SHAPE_UTILITY_CONVEX_SWEEP:
            ((hkConvexSweepShape*)shape)->m_body = body;
            return;
        default:
            return;
        }
    }
}

// The game's hkGrenadeBody: the body's own shape (its collidable's).
// PON_TEST: args=ptr ret=void poke=0x4000010C:{0x4B000000|0}
PON_FUNC(0x001BEBD0) void hkConvexSweepShape_setRigidBodyOfBody(hkRigidBody* body) {
    hkConvexSweepShape_setRigidBody(body->m_collidable.m_shape, body);
}

// The deleting destructor 0x001BEBA0 is compiler-generated:
// config/generated_functions.d/hkConvexSweepShape.tsv.

// From an info: the child (referenced; its radius becomes the shape's), no
// sweep and no body yet, the speeds and their squares.
// PON_TEST: conv=thiscall args=ptr ret=ptr
// PON_TEST: poke=0x40000100:{0|7} poke=0x40000104:{0x3D4CCCCD|0} poke=0x40000108:0x4B000000 poke=0x4B000006:{1|5}
// PON_TEST: poke=0x4B00000C:{0x3E99999A|0x3F000000} poke=0x4000010C:{0x40B00000|0x41A00000|0x3F8CCCCD|0x5F000000}
// PON_TEST: poke=0x40000110:{0x40A00000|0x3E4CCCCD|0x41200000|0x7FC00000}
PON_FUNC(0x001BEBF0) hkConvexSweepShape::hkConvexSweepShape(const hkConvexSweepShapeCinfo& cinfo) {
    m_userData = cinfo.m_userData;
    m_radius = cinfo.m_radius;
    m_childShape = cinfo.m_childShape;
    m_sweep.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    const_cast<hkConvexShape*>(m_childShape)->addReference();
    m_body = NULL;
    m_maxLinearVelocitySqrd = (f32)((x87)cinfo.m_maxLinearVelocity * cinfo.m_maxLinearVelocity);
    m_maxLinearVelocity = cinfo.m_maxLinearVelocity;
    m_linearVelocityClipDiff = cinfo.m_linearVelocityClipDiff;
    x87 d = (x87)m_maxLinearVelocity - cinfo.m_linearVelocityClipDiff;
    m_clipVelocitySqrd = (f32)(d * d);
    m_radius = m_childShape->m_radius;
}

// The default info: no child, sweeping above 20, keeping 5 below.
// PON_TEST: conv=thiscall ret=ptr stub=0x0019A070:this
PON_FUNC(0x001BEC70) hkConvexSweepShapeCinfo::hkConvexSweepShapeCinfo() {
    m_childShape = NULL;
    m_maxLinearVelocity = 20.0f;
    m_linearVelocityClipDiff = 5.0f;
}

// ---- reflection (the function table 0x002B3630; cdecl) ---------------------------------------
// Entry 0: a new sweep shape from an info.
// PON_TEST: args=ptr ret=ptr use=mem stub=0x00182EE0:{0x4C000000}
PON_FUNC(0x001BECA0) hkShape* hkConvexSweepShape_create(const hkConvexSweepShapeCinfo* cinfo) {
    return new hkConvexSweepShape(*cinfo);
}

// Entry 3.
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x001BED00) void hkConvexSweepShape_getCinfoFunc(const hkConvexSweepShape* shape,
                                                         hkConvexSweepShapeCinfo* cinfo) {
    shape->getCinfo(*cinfo);
}

// Entry 4.
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x001BED10) void hkConvexSweepShape_setFromCinfoFunc(hkConvexSweepShape* shape,
                                                             const hkConvexSweepShapeCinfo* cinfo) {
    shape->setFromCinfo(*cinfo);
}

// Entry 1: builds a default info in place (the constructor inline).
// PON_TEST: args={0|0x40000100} ret=void stub=0x0019A070:this
PON_FUNC(0x001BED20) void hkConvexSweepShapeCinfo_construct(void* where) {
    if (where) {
        hkConvexSweepShapeCinfo* cinfo = (hkConvexSweepShapeCinfo*)new (where) hkConvexShapeCinfo;
        cinfo->m_childShape = NULL;
        cinfo->m_maxLinearVelocity = 20.0f;
        cinfo->m_linearVelocityClipDiff = 5.0f;
    }
}

// Slot 3: the class description.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001BED80) const hkClass* hkConvexSweepShape::getClassType() {
    return &g_hkConvexSweepShapeClass_0037B85C;
}
