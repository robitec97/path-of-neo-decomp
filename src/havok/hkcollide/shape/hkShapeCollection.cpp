// hkShapeCollection.cpp - Havok library (hkcollide): the slots hkShapeCollection
// implements by iterating its children (0x00199AC0-0x00199F25). The object's
// .rdata: the timer names "TthkShapeCollection::castRay", "::getAabb",
// "::getMaximumProjection" and the class name "hkShapeCollection"
// (0x002B12D4-0x002B1340). The game's SX2CollisionMesh (RTTI vftable 0x0029F034)
// and the list shape (0x002B1698) use these slots.
//
// A child is fetched with slot 13 into a 256-byte buffer on the stack (the
// collection may build it there, as the game's mesh builds a triangle).
#include "havok/hkcollide/hkShapes.h"

extern const char g_hkTimerCollectionCastRay_002B12D4[];   // "TthkShapeCollection::castRay"
extern const char g_hkTimerCollectionGetAabb_002B12F4[];   // "TthkShapeCollection::getAabb"
extern const char g_hkTimerCollectionMaxProj_002B1314[];   // "TthkShapeCollection::getMaximumProjection"
PON_REF(0x002B12D4, &g_hkTimerCollectionCastRay_002B12D4);
PON_REF(0x002B12F4, &g_hkTimerCollectionGetAabb_002B12F4);
PON_REF(0x002B1314, &g_hkTimerCollectionMaxProj_002B1314);

// The buffer a child shape is built in.
struct hkShapeBuffer {
    u8 m_data[0x100];
};

// ---- test fixtures --------------------------------------------------------------
// "timer": a monitor stream with room for the entries (or none).
// PON_FIXTURE timer: poke=0x003969DC:0x4C800000 poke=0x003969E0:{0x4C800100|0x4C800000|0x4C80000C}
// "vt": `this` and every child (0x4B000000, returned by slot 13) have a fake
// vftable (0x4A600000) whose slots are real slot functions of other shapes (so
// that the harness knows their stack arguments; they are stubbed): slot 6 the
// list's getAabb 0x0019C0E0, 7 the convex getMaximumProjection 0x00199F80
// (unrounded ST0, config/callee_types.d/hkShapes.tsv), 8 the triangle's castRay
// 0x0019A240, 9 the convex castRay with a collector 0x00199FE0, 11 the folded
// `return 0` 0x001B60E0 (getFirstKey), 12 the list's getNextKey 0x0019C170, 13
// the list's getChildShape 0x0019C190.
// PON_FIXTURE vt: poke=0x4F000100:0x4A600000 poke=0x4B000000:0x4A600000 poke=0x4A600018:0x0019C0E0
// PON_FIXTURE vt: poke=0x4A60001C:0x00199F80 poke=0x4A600020:0x0019A240 poke=0x4A600024:0x00199FE0
// PON_FIXTURE vt: poke=0x4A60002C:0x001B60E0 poke=0x4A600030:0x0019C170 poke=0x4A600034:0x0019C190
// PON_FIXTURE vt: stub=0x0019C190:0x4B000000
// "keys": zero to three children (keys 5/7/0x10002, -1 ends).
// PON_FIXTURE keys: stub=0x001B60E0:{5|-1|0x10002|7} stub=0x0019C170:{7|-1|2}/{0x10002|7}/-1
// "filter": the input's filter (+0x24, poked per test) is a stub object.
// PON_FIXTURE filter: poke=0x4B100000:0x4A610000 poke=0x4A610000:0x5B610000
// PON_FIXTURE filter: stub=0x5B610000:{0x4C000004|0x4C000000|0x4C000004} poke=0x4C000000:0 poke=0x4C000004:1

// Slot 8: casts the ray against every child (the filter, when there is one,
// skips some); the key of a child hit goes to the output (each child's
// castRay only reports hits closer than the output's fraction).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr use=timer use=vt use=keys use=filter seeds=150
// PON_TEST: stub=0x0019A240:{0x4C000004|0x4C000000|0x4C000004}/{0x4C000000|0x4C000004} poke=0x40100124:{0|0x4B100000|0x4B100000}
PON_FUNC(0x00199AC0) hkBool* __thiscall hkShapeCollection_castRay(const hkShapeCollection* self, hkBool* result,
                                                                  const hkShapeRayCastInput& input,
                                                                  hkShapeRayCastOutput& output) {
    hkMonitorTimer(g_hkTimerCollectionCastRay_002B12D4);
    u8 hit = 0;
    hkShapeBuffer buffer;
    if (!input.m_rayShapeCollectionFilter) {
        for (u32 key = hkVt(self)->getFirstKey(); key != (u32)-1; key = hkVt(self)->getNextKey(key)) {
            const hkShape* child = hkVt(self)->getChildShape(key, &buffer);
            hkBool childHit;
            if (hkVt(child)->castRay(&childHit, input, output)->m_bool) {
                hit = 1;
                output.m_shapeKey = key;
            }
        }
    } else {
        for (u32 key = hkVt(self)->getFirstKey(); key != (u32)-1; key = hkVt(self)->getNextKey(key)) {
            hkBool enabled;
            if (input.m_rayShapeCollectionFilter->isCollisionEnabled(&enabled, input, *self, key)->m_bool) {
                const hkShape* child = hkVt(self)->getChildShape(key, &buffer);
                hkBool childHit;
                if (hkVt(child)->castRay(&childHit, input, output)->m_bool) {
                    hit = 1;
                    output.m_shapeKey = key;
                }
            }
        }
    }
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
    result->m_bool = hit;
    return result;
}

// Slot 6: the union of the children's AABBs (the first child's is fetched
// twice; an empty collection gives the zero box).
// PON_TEST: conv=thiscall args=ptr,float,ptr ret=void use=timer use=vt use=keys seeds=150
// PON_TEST: deref=0x0019C0E0:2:32
// PON_TEST: out=0x0019C0E0:2@0:{0xBF800000|0x40000000|0x7FC00000|0} out=0x0019C0E0:2@4:{0xC0000000|0x3F800000|0x80000000}
// PON_TEST: out=0x0019C0E0:2@8:{0|0xC1200000|0x3F000000} out=0x0019C0E0:2@12:{0|0x3F800000}
// PON_TEST: out=0x0019C0E0:2@16:{0x3F800000|0x40400000|0x7FC00000|0x40000000} out=0x0019C0E0:2@20:{0x40000000|0x3F800000|0}
// PON_TEST: out=0x0019C0E0:2@24:{0x3F000000|0x41200000|0x40800000} out=0x0019C0E0:2@28:{0|0x3F800000}
PON_FUNC(0x00199C10) void __thiscall hkShapeCollection_getAabb(const hkShapeCollection* self,
                                                               const hkTransform& localToWorld, f32 tolerance,
                                                               hkAabb& out) {
    hkMonitorTimer(g_hkTimerCollectionGetAabb_002B12F4);
    out.m_min.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    out.m_max.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    hkShapeBuffer buffer;
    u32 key = hkVt(self)->getFirstKey();
    if (key != (u32)-1) {
        hkVt(hkVt(self)->getChildShape(key, &buffer))->getAabb(localToWorld, tolerance, out);
        do {
            hkAabb childAabb;
            hkVt(hkVt(self)->getChildShape(key, &buffer))->getAabb(localToWorld, tolerance, childAabb);
            out.m_min.m_quad = __builtin_ia32_minps(out.m_min.m_quad, childAabb.m_min.m_quad);
            out.m_max.m_quad = __builtin_ia32_maxps(out.m_max.m_quad, childAabb.m_max.m_quad);
            key = hkVt(self)->getNextKey(key);
        } while (key != (u32)-1);
    }
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// Slot 7: the largest of the children's projections (-FLT_MAX for none). A
// child's x87 result is compared unrounded and stored as a float.
// PON_TEST: conv=thiscall args=ptr ret=float use=timer use=vt use=keys seeds=150
// PON_TEST: stub=0x00199F80:f{-3.4028234663852886e+38|1.5|-0.25|0.1000000000000001|nan|1.5000000000000002|-1|0.3|-1e30}
PON_FUNC(0x00199D10) f32 __thiscall hkShapeCollection_getMaximumProjection(const hkShapeCollection* self,
                                                                           const hkVector4& direction) {
    hkMonitorTimer(g_hkTimerCollectionMaxProj_002B1314);
    f32 maxProjection = -3.40282346638528859812e+38f;
    hkShapeBuffer buffer;
    for (u32 key = hkVt(self)->getFirstKey(); key != (u32)-1; key = hkVt(self)->getNextKey(key)) {
        x87 projection = hkVt(hkVt(self)->getChildShape(key, &buffer))->getMaximumProjection(direction);
        if (!(maxProjection > projection))
            maxProjection = (f32)projection;
    }
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
    return maxProjection;
}

// Slot 9: casts the ray against every (enabled) child as a body whose parent is
// `body`, handing the collector on.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void use=timer use=vt use=keys use=filter seeds=150
// PON_TEST: deref=0x00199FE0:1:16 poke=0x40100108:{0x4D000000|0x4D100000}
// PON_TEST: poke=0x40000124:{0|0x4B100000|0x4B100000}
PON_FUNC(0x00199DE0) void __thiscall hkShapeCollection_castRayWithCollector(const hkShapeCollection* self,
                                                                            const hkShapeRayCastInput& input,
                                                                            const hkCdBody& body,
                                                                            hkRayHitCollector& collector) {
    hkMonitorTimer(g_hkTimerCollectionCastRay_002B12D4);
    hkShapeBuffer buffer;
    if (!input.m_rayShapeCollectionFilter) {
        for (u32 key = hkVt(self)->getFirstKey(); key != (u32)-1; key = hkVt(self)->getNextKey(key)) {
            const hkShape* child = hkVt(self)->getChildShape(key, &buffer);
            hkCdBody childBody;
            childBody.m_shape = child;
            childBody.m_shapeKey = key;
            childBody.m_motion = body.m_motion;
            childBody.m_parent = &body;
            hkVt(child)->castRayWithCollector(input, childBody, collector);
        }
    } else {
        for (u32 key = hkVt(self)->getFirstKey(); key != (u32)-1; key = hkVt(self)->getNextKey(key)) {
            hkBool enabled;
            if (input.m_rayShapeCollectionFilter->isCollisionEnabled(&enabled, input, *self, key)->m_bool) {
                const hkShape* child = hkVt(self)->getChildShape(key, &buffer);
                hkCdBody childBody;
                childBody.m_shape = child;
                childBody.m_shapeKey = key;
                childBody.m_motion = body.m_motion;
                childBody.m_parent = &body;
                hkVt(child)->castRayWithCollector(input, childBody, collector);
            }
        }
    }
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// Slot 3: the class description.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00199F20) const hkClass* __thiscall hkShapeCollection_getClassType(const hkShapeCollection*) {
    return &g_hkShapeCollectionClass_0037B270;
}
