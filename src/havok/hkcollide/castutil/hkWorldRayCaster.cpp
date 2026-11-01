// hkWorldRayCaster.cpp - Havok library: the world's ray caster
// (0x00206C80-0x00206ECF).
//
// Library code reconstructed from the binary (no RTTI, no strings).
// hkWorld::castRay (0x001A6C20, Havok part 2) builds the caster on its stack
// (vftable 0x002B1E7C) and calls castRay (0x00206C80), which hands one ray to
// the broad phase's slot 12; the broad phase calls the caster's slot 1
// (0x00206D10, not reconstructed yet) for every handle the ray reaches.
// hkdynamics.h declares the class with a partial layout; the full one is the
// view below. Names are hypotheses (Havok's names for these classes).
#include "havok/hkdynamics/hkdynamics.h"
#include "Matrix/Shared/havok/SX2CollisionMesh.h"

// The caster's layout: the world input and output, the two filter
// interfaces of the world's collision filter, and the shape ray input it
// builds per object.
struct hkWorldRayCasterView {
    const void* m_vftable;
    const hkWorldRayCastInput* m_input;     // 0x04
    const void* m_rayCollidableFilter;      // 0x08: the filter's +0x14 interface
    hkWorldRayCastOutput* m_result;         // 0x0C
    hkVector4 m_from;                       // 0x10: the shape ray, in the object's space
    hkVector4 m_to;                         // 0x20
    u32 m_filterInfo;                       // 0x30
    const void* m_rayShapeCollectionFilter; // 0x34: the filter's +0x10 interface, if enabled
};
PON_OFFSET(hkWorldRayCasterView, m_rayShapeCollectionFilter, 0x34);

// What the broad phase casts (0x20 bytes, built on the stack).
struct hkBroadPhaseCastRayInput {
    hkVector4 m_from;              // 0x00
    s32 m_numCasts;                // 0x10
    const hkVector4* m_toBase;     // 0x14
    s32 m_toStriding;              // 0x18
    const void* m_aabbCacheInfo;   // 0x1C
};
PON_SIZE(hkBroadPhaseCastRayInput, 0x20);

// The broad phase's ray cast (slot 12 of the 3-axis sweep, 0x0020AFD0).
class hkBroadPhaseRayCastInterface {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf10();
    virtual void vf11();
    virtual void castRay(const hkBroadPhaseCastRayInput& input, void* collector, int collectorStriding) const;   // slot 12
};

// The interfaces of the world's collision filter (an hkCollisionFilter: its
// +0x10 / +0x14 bases), NULL kept.
static inline const void* hkFilterInterface(const void* filter, int offset) {
    return filter != NULL ? (const u8*)filter + offset : NULL;
}

// Casts one ray: the caster keeps the input, output and filter interfaces;
// the broad phase gets the ray (from, one destination, stride 16, the AABB
// cache) with the caster as collector.
// "bp": a broad phase whose fake slot 12 is stubbed (its input compared).
// PON_TEST: conv=thiscall args=0x40000100,0x40100100,{0x40200100|0},int,0x40300100 ret=void
// PON_TEST: poke=0x40000100:0x4A420000 poke=0x4A420030:0x5C420030 poke=0x40100120:{0|1|0x101}
// PON_TEST: deref=0x5C420030:0:0x20
PON_FUNC(0x00206C80) void hkWorldRayCaster::castRay(const hkBroadPhase* broadPhase, const hkWorldRayCastInput& input,
                                                     const void* filter, int aabbCache, hkWorldRayCastOutput& output) {
    hkWorldRayCasterView* self = (hkWorldRayCasterView*)this;
    self->m_input = &input;
    self->m_result = &output;
    self->m_rayCollidableFilter = hkFilterInterface(filter, 0x14);
    if (input.m_enableShapeCollectionFilter)
        self->m_rayShapeCollectionFilter = hkFilterInterface(filter, 0x10);
    else
        self->m_rayShapeCollectionFilter = NULL;
    hkBroadPhaseCastRayInput ray;
    ray.m_from = input.m_from;
    ray.m_toBase = &input.m_to;
    ray.m_numCasts = 1;
    ray.m_toStriding = sizeof(hkVector4);
    ray.m_aabbCacheInfo = (const void*)aabbCache;
    ((const hkBroadPhaseRayCastInterface*)broadPhase)->castRay(ray, this, 0);
}
