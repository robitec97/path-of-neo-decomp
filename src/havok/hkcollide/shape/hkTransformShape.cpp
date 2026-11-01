// hkTransformShape.cpp - Havok library (hkcollide): the transform shape
// (0x0019C460-0x0019CAA1; vftable 0x002B16DC, no RTTI, 0x50 bytes; type 21
// "HK_SHAPE_TRANSFORM"): a child shape under a transform. The object's .rdata:
// the members "childShape", "transform", the reflection function table
// 0x002B1724 and the name "hkTransformShape" (0x002B1704-0x002B1754). The game
// builds transform shapes (SX2Physics.cpp).
#include "havok/hkcollide/hkShapes.h"

// ---- test fixtures --------------------------------------------------------------
// "ts": `this` holds a child (0x4B000000, fake vftable 0x4A600000 whose slots are
// real slot functions of other shapes, stubbed: 6 the list's getAabb 0x0019C0E0,
// 7 the convex getMaximumProjection 0x00199F80 (unrounded ST0), 8 the
// triangle's castRay 0x0019A240, 9 the convex castRay with a collector
// 0x00199FE0) under a transform (rotation columns 0x4F000110-0x4F00013C,
// translation 0x4F000140).
// PON_FIXTURE ts: poke=0x4F00010C:0x4B000000 poke=0x4B000000:0x4A600000 poke=0x4A600018:0x0019C0E0
// PON_FIXTURE ts: poke=0x4A60001C:0x00199F80 poke=0x4A600020:0x0019A240 poke=0x4A600024:0x00199FE0
// PON_FIXTURE ts: poke=0x4F000110:{0x3F800000|0x3F3504F3|0|0x4CBEBC20} poke=0x4F000114:{0|0x3F3504F3|0x3F800000}
// PON_FIXTURE ts: poke=0x4F000118:{0|0x3DCCCCCD} poke=0x4F00011C:0
// PON_FIXTURE ts: poke=0x4F000120:{0|0xBF3504F3|0xBF800000|0xCCBEBC20} poke=0x4F000124:{0x3F800000|0x3F3504F3|0}
// PON_FIXTURE ts: poke=0x4F000128:{0|0x3E4CCCCD} poke=0x4F00012C:0
// PON_FIXTURE ts: poke=0x4F000130:{0|0x3F800000} poke=0x4F000134:{0|0xBF000000} poke=0x4F000138:{0x3F800000|0x3F3504F3}
// PON_FIXTURE ts: poke=0x4F00013C:0 poke=0x4F000140:{0|0x41200000|0xC0000000} poke=0x4F000144:{0|0x3F800000}
// PON_FIXTURE ts: poke=0x4F000148:{0x42C80000|0|0x3F000000} poke=0x4F00014C:{0|0x3F800000}
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C

// Slot 5.
// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x0019C460) s32 hkTransformShape::getType() {
    return HK_SHAPE_TRANSFORM;
}

// Releases the child, then ~hkSerializable (out of line). The deleting
// destructor 0x0019C550 is compiler-generated (fixed size 0x50:
// config/generated_functions.d/hkTransformShape.tsv).
// PON_TEST: conv=thiscall ret=void poke=0x4F00010C:0x4B000000 poke=0x4B000006:{1|2|0x100}
// PON_TEST: poke=0x4B000000:0x4A630000 poke=0x4A630000:0x5B630000
PON_FUNC(0x0019C470) hkTransformShape::~hkTransformShape() {
    m_childShape->removeReference();
}

// The info: the user data, the child, the transform. (Reflection entry 3,
// 0x0019C960.)
// PON_TEST: conv=thiscall args=ptr ret=void use=ts stub=0x001999D0:this
PON_FUNC(0x0019C4D0) void hkTransformShape::getCinfo(hkTransformShapeCinfo& info) const {
    hkShape_getCinfo(this, info);
    info.m_childShape = m_childShape;
    info.m_transform = m_transform;
}

// Slot 6: the child's box under localToWorld * transform.
// PON_TEST: conv=thiscall args=ptr,float,ptr ret=void use=ts deref=0x001B6850:1:64
PON_FUNC(0x0019C510) void hkTransformShape::getAabb(const hkTransform& localToWorld, f32 tolerance, hkAabb& out) {
    hkTransform t;
    t.setMul_001B6850(localToWorld, m_transform);
    m_childShape->getAabb(t, tolerance, out);
}

// Slot 7: the child's projection onto the direction in its space, as a point
// along that direction moved back by the transform, dotted with the direction.
// PON_TEST: conv=thiscall args=ptr ret=float use=ts seeds=150 deref=0x00199F80:0:16
// PON_TEST: stub=0x00199F80:f{0.5|1.0000000000000002|-0.25|2.75|0}
// PON_TEST: poke=0x40000100:{0x3F800000|0x3F13CD3A|0|0xBF800000} poke=0x40000104:{0|0x3F13CD3A|0x3F800000}
// PON_TEST: poke=0x40000108:{0x3DCCCCCD|0xBF13CD3A|0} poke=0x4000010C:0
PON_FUNC(0x0019C580) f32 hkTransformShape::getMaximumProjection(const hkVector4& direction) const {
    hkQuadReal rx, ry, rz;
    hkTranspose3(m_transform.m_rotation[0].m_quad, m_transform.m_rotation[1].m_quad, m_transform.m_rotation[2].m_quad,
                 rx, ry, rz);
    hkVector4 localDir;
    localDir.m_quad = hkRotateInverseDir(rx, ry, rz, direction.m_quad);
    f32 p = (f32)hkVt(m_childShape)->getMaximumProjection(localDir);
    hkQuadReal point = hkQuadSplat(p) * localDir.m_quad;
    hkQuadReal z = m_transform.m_rotation[2].m_quad * HK_SPLAT(point, 2) + m_transform.m_translation.m_quad;
    hkQuadReal y = m_transform.m_rotation[1].m_quad * HK_SPLAT(point, 1);
    hkQuadReal x = m_transform.m_rotation[0].m_quad * HK_SPLAT(point, 0);
    hkQuadReal world = (x + y) + z;
    return hkDot3S(world, direction.m_quad);
}

// The ray in the child's space (t^-1 applied to both ends; the filter fields
// copied).
static inline void hkTransformShape_toLocal(const hkTransform& t, const hkShapeRayCastInput& input,
                                            hkShapeRayCastInput& local) {
    hkQuadReal rx, ry, rz;
    hkTranspose3(t.m_rotation[0].m_quad, t.m_rotation[1].m_quad, t.m_rotation[2].m_quad, rx, ry, rz);
    local.m_from.m_quad = hkRotateInverseDir(rx, ry, rz, input.m_from.m_quad - t.m_translation.m_quad);
    local.m_to.m_quad = hkRotateInverseDir(rx, ry, rz, input.m_to.m_quad - t.m_translation.m_quad);
    local.m_filterInfo = input.m_filterInfo;
    local.m_rayShapeCollectionFilter = input.m_rayShapeCollectionFilter;
}

// Slot 8: the child's ray cast in its space; the normal of a hit is rotated
// back.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr use=ts seeds=100 deref=0x0019A240:1:40
// PON_TEST: stub=0x0019A240:{0x4C000000} out=0x0019A240:0@0:{0|1|1} deref=0x001B6AA0:1:16
// PON_TEST: poke=0x40100100:{0x3F800000|0xC0000000} poke=0x40100104:{0|0x40400000} poke=0x40100108:{0x3F000000|0}
// PON_TEST: poke=0x40100110:{0xBF800000|0x40000000} poke=0x40100114:{0|0x3E800000} poke=0x40100118:{0|0xC1200000}
// PON_TEST: poke=0x40100120:{0|7} poke=0x40100124:{0|0x4B100000}
PON_FUNC(0x0019C680) hkBool* hkTransformShape::castRay(hkBool* result, const hkShapeRayCastInput& input,
                                                       hkShapeRayCastOutput& output) const {
    hkShapeRayCastInput local;
    hkTransformShape_toLocal(m_transform, input, local);
    hkBool hit;
    m_childShape->castRay(&hit, local, output);
    if (hit.m_bool) {
        hkVector4 normal = output.m_normal;
        output.m_normal.setRotatedDir(*(const hkMatrix3*)&m_transform, normal);
    }
    result->m_bool = hit.m_bool;
    return result;
}

// What a child body's motion holds: the parent's first 0x20 bytes, then the
// child's transform (+0x20).
struct __attribute__((aligned(16))) hkTransformShapeMotion {
    hkVector4 m_head[2];      // 0x00
    hkTransform m_transform;  // 0x20
};

// Slot 9: the child's ray cast in its space, as a child body whose motion
// carries body's transform * transform (the collector gets world normals from
// it). (The copied first 0x20 bytes of the motion are not compared by the test:
// nothing the harness can see reads them.)
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void use=ts deref=0x00199FE0:0:40 deref=0x00199FE0:1@0:8
// PON_TEST: deref=0x001B6850:0:64 deref=0x001B6850:1:64 poke=0x40100104:{0|0x10002} poke=0x40100108:0x4D000000
// PON_TEST: poke=0x40000100:{0x3F800000|0xC0000000} poke=0x40000104:{0|0x40400000} poke=0x40000108:{0x3F000000|0}
// PON_TEST: poke=0x40000110:{0xBF800000|0x40000000} poke=0x40000114:{0|0x3E800000} poke=0x40000118:{0|0xC1200000}
// PON_TEST: poke=0x40000120:{0|7} poke=0x40000124:{0|0x4B100000}
PON_FUNC(0x0019C7C0) void hkTransformShape::castRayWithCollector(const hkShapeRayCastInput& input, const hkCdBody& body,
                                                                 hkRayHitCollector& collector) const {
    hkShapeRayCastInput local;
    hkTransformShape_toLocal(m_transform, input, local);
    hkTransformShapeMotion motion;
    const hkVector4* head = (const hkVector4*)body.m_motion;
    motion.m_head[0] = head[0];
    motion.m_head[1] = head[1];
    motion.m_transform.setMul_001B6850(body.getTransform(), m_transform);
    hkCdBody childBody;
    childBody.m_parent = &body;
    childBody.m_motion = (const u8*)&motion;
    childBody.m_shape = m_childShape;
    childBody.m_shapeKey = body.m_shapeKey;
    hkVt(m_childShape)->castRayWithCollector(local, childBody, collector);
}

// From an info (references the child; the size word is not set: the class
// allocator frees 0x50 bytes).
// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x40000100:{0|5} poke=0x40000104:0x4B000000 poke=0x4B000006:{1|0x7FFF}
// PON_TEST: poke=0x40000110:{0x3F800000|0} poke=0x40000124:{0x3F800000|0x3F000000} poke=0x40000140:{0|0x41200000}
PON_FUNC(0x0019C910) hkTransformShape::hkTransformShape(const hkTransformShapeCinfo* info) {
    m_userData = info->m_userData;
    m_transform = info->m_transform;
    m_childShape = info->m_childShape;
    m_childShape->addReference();
}

// ---- reflection (the function table 0x002B1724; cdecl) ---------------------------------------
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x0019C960) void hkTransformShape_getCinfoFunc(const hkTransformShape* shape, hkTransformShapeCinfo* info) {
    shape->getCinfo(*info);
}

// Slot 3: the class description.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0019C970) const hkClass* hkTransformShape::getClassType() {
    return &g_hkTransformShapeClass_0037B388;
}

// The default info: no child, the identity transform.
// PON_TEST: conv=thiscall ret=ptr stub=0x00199F30:this
PON_FUNC(0x0019C980) hkTransformShapeCinfo::hkTransformShapeCinfo() : m_childShape(NULL) {
    m_transform.m_rotation[0].m_quad = (hkQuadReal){1.0f, 0.0f, 0.0f, 0.0f};
    m_transform.m_rotation[1].m_quad = (hkQuadReal){0.0f, 1.0f, 0.0f, 0.0f};
    m_transform.m_rotation[2].m_quad = (hkQuadReal){0.0f, 0.0f, 1.0f, 0.0f};
    m_transform.m_translation.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
}

// Entry 0: a new transform shape from an info (NULL when the allocation fails).
// PON_TEST: args=ptr ret=ptr use=mem stub=0x00182EE0:{0x4C000000|0}
PON_FUNC(0x0019C9C0) hkShape* hkTransformShape_create(const hkTransformShapeCinfo* info) {
    return new hkTransformShape(info);
}

// Entry 1: builds a default info in place (the constructor inline).
// PON_TEST: args={0|0x40000100} ret=void stub=0x00199F30:this
PON_FUNC(0x0019CA20) void hkTransformShapeCinfo_construct(void* where) {
    if (where) {
        hkTransformShapeCinfo* info = (hkTransformShapeCinfo*)new (where) hkShapeCinfo;
        info->m_childShape = NULL;
        info->m_transform.m_rotation[0].m_quad = (hkQuadReal){1.0f, 0.0f, 0.0f, 0.0f};
        info->m_transform.m_rotation[1].m_quad = (hkQuadReal){0.0f, 1.0f, 0.0f, 0.0f};
        info->m_transform.m_rotation[2].m_quad = (hkQuadReal){0.0f, 0.0f, 1.0f, 0.0f};
        info->m_transform.m_translation.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    }
}
