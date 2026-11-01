// hkWeldingAgents.h - declarations of the welding bv-tree agents
// (src/havok/hkcollide/agent/hk{Capsule,Sphere,Convex}WelderAgent.cpp,
// 0x00186230-0x0018968C): agents for a capsule (7), sphere (4) or convex (1)
// shape against a convex welder shape (type 20, hkConvexWelderShape, whose
// +0x0C is the welded shape: a bv-tree shape over a triangle collection),
// both orders. They derive from the bv-tree agent (constructor 0x00195570,
// vftable 0x002B0A5C; its destructor 0x00186620 lies in the capsule file) and
// pass the queries to it with the welded shape's body; processCollision
// first collects the triangles' manifolds and drops contact points that a
// neighbouring triangle's deeper point already covers ("welding").
//
// Names are hypotheses (the timer "TtConvexWelder", the welder shape's class
// description 0x002B1470 "compoundShapeToBeWelded", RTTI hkConvexWelderShape);
// field names describe their use. Helpers are static inline with a W suffix.
#pragma once
#include "havok/hkcollide/agent/hkAgentLibA.h"
#include "havok/hkcollide/agent/hkBvTreeAgent.h"

enum { HK_SHAPE_TYPE_CONVEX_WELDER = 20 };

// ---- the bv-tree agent (Havok part 3's class, hkBvTreeAgent.h) ------------------------------
// Its destructor 0x00186620 is defined in hkCapsuleWelderAgent.cpp. Two
// declarations stay here: the out-of-line copy of its inline constructor
// (0x00195570, which the original calls; the inline one would be expanded
// here) and the null agent (hkShapes.h declares hkNullAgent, but that header
// cannot be included together with hkAgentLibA.h: both declare the capsule's
// and the collision spheres' structures).
typedef hkBvTreeAgent hkBvTreeAgentW;
typedef hkBvTreeAgentPartner hkBvTreeAgentChildW;
void __thiscall hkBvTreeAgent_ctor_00195570(hkBvTreeAgent* self, hkContactMgr* mgr);
PON_REF(0x00195570, &hkBvTreeAgent_ctor_00195570);
hkCollisionAgent* hkNullAgent_getNullAgent_0019CD10();
PON_REF(0x0019CD10, &hkNullAgent_getNullAgent_0019CD10);

// ---- the welder's shapes and inputs -----------------------------------------------------------------
// The body of the welded shape (the welder's +0x0C) inside the welder's body.
static inline void hkWelderChildBodyW(hkCdBody& body, const hkCdBody& welderBody) {
    body.m_shape = *(const hkShape* const*)((const u8*)welderBody.m_shape + 0x0C);
    body.m_shapeKey = welderBody.m_shapeKey;
    body.m_motion = welderBody.m_motion;
    body.m_parent = &welderBody;
}
// The collection of a bv-tree shape (+0x0C).
static inline hkShapeCollection* hkBvTreeCollectionW(const hkShape* bvTree) {
    return *(hkShapeCollection* const*)((const u8*)bvTree + 0x0C);
}
// The collision input's dispatcher (+0) and its creation-function table
// (+0x18C, 32 x 32 shape types).
static inline void* hkDispatcherCreateFuncW(const hkCollisionInput& input, int typeA, int typeB) {
    const u8* dispatcher = *(const u8* const*)&input;
    return *(void* const*)(dispatcher + 0x18C + (typeA * 32 + typeB) * 4);
}
static inline int hkShapeTypeW(const hkShape* shape) {
    return const_cast<hkShape*>(shape)->getType();
}
// The welding thresholds (the collision input's +0x0C points at them):
// +0x04 / +0x0C the plane distances below which a point counts as covered,
// +0x10 the cosine between the normals below which it may be.
struct hkWeldingParamsW {
    u32 m_00;
    f32 m_planeTolerance;        // 0x04 (capsule and convex welding)
    u32 m_08;
    f32 m_pointPlaneTolerance;   // 0x0C (sphere welding)
    f32 m_cosAngle;              // 0x10
};
static inline const hkWeldingParamsW* hkWeldingParamsOfW(const hkCollisionInput& input) {
    return *(const hkWeldingParamsW* const*)((const u8*)&input + 0x0C);
}
static inline bool hkIsUnusedPointW(f32 distance) {
    return *(const u32*)&distance == 0x7F7FFFFF;   // FLT_MAX marks an unused point
}

// The push of one element onto a result array as the welders inline it
// (growing to twice the capacity, at least one more).
static inline hkProcessCdPoint* hkResultPushW(hkArray<hkProcessCdPoint>* points) {
    int size = points->m_size;
    int capacity = points->m_capacityAndFlags & 0x7FFFFFFF;
    int newSize = size + 1;
    if (capacity < newSize) {
        capacity += capacity;
        if (newSize >= capacity)
            capacity = newSize;
        hkArrayUtil::reserve(points, capacity, sizeof(hkProcessCdPoint));
    }
    points->m_size = newSize;
    return &points->m_data[size];
}

// The inline hkMemory stack allocation of a local array's initial storage.
static inline void* hkStackAllocW(int bytes) {
    hkMemory* memory = g_hkMemory_0037B1A0;
    if (bytes > memory->m_stackFree)
        return memory->allocateStack(bytes);
    u8* p = memory->m_stackCurrent;
    memory->m_stackCurrent = p + bytes;
    memory->m_stackFree -= bytes;
    return p;
}
static inline void hkStackFreeW(void* p, int bytes) {
    hkMemory* memory = g_hkMemory_0037B1A0;
    if (bytes && (p == memory->m_stackData || memory->m_stackData == NULL)) {
        memory->deallocateStack(p, bytes);
        return;
    }
    memory->m_stackCurrent -= bytes;
    memory->m_stackFree += bytes;
}

// The shared slots of all six welding agents (their vftables 0x002B0A7C,
// 0x002B0A9C, 0x002B0AC0, 0x002B0AE0, 0x002B0B04, 0x002B0B24 point at the
// same functions where the code is the same).
void __thiscall hkWelderAgent_destructor_001866C0(hkBvTreeAgentW* self);
void* __thiscall hkWelderAgent_deletingDestructor_001880F0(hkBvTreeAgentW* self, u32 flags);

// The local array of one processCollision call, on the memory manager's stack
// (an hkLocalArray<T>; its constructor and destructor are out of line per
// element type, the capsule file has its own copy).
template <class T>
struct hkWeldArrayW {
    hkWeldArrayW(int capacity);
    ~hkWeldArrayW();
    T* m_data;              // 0x00
    int m_size;             // 0x04
    int m_capacityAndFlags; // 0x08
    T* m_localMemory;       // 0x0C
    int m_initialCapacity;  // 0x10
};
template <class T>
static inline __attribute__((always_inline)) void hkWeldArrayW_init(hkWeldArrayW<T>* a, int capacity) {
    a->m_data = NULL;
    a->m_size = 0;
    a->m_capacityAndFlags = (int)0x80000000;
    T* p = (T*)hkStackAllocW((capacity * sizeof(T) + 0xF) & ~0xF);
    a->m_capacityAndFlags = capacity | 0x80000000;
    a->m_initialCapacity = capacity;
    a->m_data = p;
    a->m_localMemory = p;
}
template <class T>
static inline __attribute__((always_inline)) void hkWeldArrayW_destroy(hkWeldArrayW<T>* a) {
    hkStackFreeW(a->m_localMemory, (a->m_initialCapacity * sizeof(T) + 0xF) & ~0xF);
    if (a->m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(a->m_data, (a->m_capacityAndFlags & 0x7FFFFFFF) * sizeof(T),
                                             HK_MEMCLASS_ARRAY);
}

// The bodies-swapped queries of the welding agents (the same code in each of
// the three files; `self` NULL for the static versions).
static inline __attribute__((always_inline)) void hkWelderSymW_getPenetrations(hkBvTreeAgentW* self,
                                                                               const hkCdBody& bodyA,
                                                                               const hkCdBody& bodyB,
                                                                               const hkCollisionInput& input,
                                                                               hkCdBodyPairCollector& collector) {
    hkFlippedPairCollectorA flipped(&collector);
    hkCdBody child;
    hkWelderChildBodyW(child, bodyA);
    if (self)
        self->hkBvTreeAgent::getPenetrations(bodyB, child, input, *(hkCdBodyPairCollector*)&flipped);
    else
        hkBvTreeAgent::staticGetPenetrations(bodyB, child, input, *(hkCdBodyPairCollector*)&flipped);
}
static inline __attribute__((always_inline)) void hkWelderSymW_getClosestPoints(hkBvTreeAgentW* self,
                                                                                const hkCdBody& bodyA,
                                                                                const hkCdBody& bodyB,
                                                                                const hkCollisionInput& input,
                                                                                hkCdPointCollector& collector) {
    hkFlippedPointCollectorA flipped(&collector);
    hkCdBody child;
    hkWelderChildBodyW(child, bodyA);
    if (self)
        self->hkBvTreeAgent::getClosestPoints(bodyB, child, input, *(hkCdPointCollector*)&flipped);
    else
        hkBvTreeAgent::staticGetClosestPoints(bodyB, child, input, *(hkCdPointCollector*)&flipped);
}
static inline __attribute__((always_inline)) void hkWelderSymW_linearCast(hkBvTreeAgentW* self, const hkCdBody& bodyA,
                                                                          const hkCdBody& bodyB,
                                                                          const hkCollisionInput& input,
                                                                          hkCdPointCollector& collector,
                                                                          hkCdPointCollector* startCollector) {
    const hkLinearCastInputA& in = (const hkLinearCastInputA&)input;
    hkLinearCastInputA flippedInput;
    flippedInput.m_00[0] = in.m_00[0];
    flippedInput.m_00[1] = in.m_00[1];
    flippedInput.m_00[2] = in.m_00[2];
    flippedInput.m_00[3] = in.m_00[3];
    flippedInput.m_path.m_quad = hkNegA(in.m_path.m_quad);
    flippedInput.m_20 = in.m_20;
    flippedInput.m_24 = in.m_24;
    hkFlippedCastCollectorA castCollector(&collector, in.m_path);
    hkCdBody child;
    if (startCollector) {
        hkFlippedCastCollectorA startFlipped(startCollector, in.m_path);
        hkWelderChildBodyW(child, bodyA);
        if (self)
            self->hkBvTreeAgent::linearCast(bodyB, child, (const hkCollisionInput&)flippedInput,
                                              *(hkCdPointCollector*)&castCollector,
                                              (hkCdPointCollector*)&startFlipped);
        else
            hkBvTreeAgent::staticLinearCast(bodyB, child, (const hkCollisionInput&)flippedInput,
                                            *(hkCdPointCollector*)&castCollector, (hkCdPointCollector*)&startFlipped);
    } else {
        hkWelderChildBodyW(child, bodyA);
        if (self)
            self->hkBvTreeAgent::linearCast(bodyB, child, (const hkCollisionInput&)flippedInput,
                                              *(hkCdPointCollector*)&castCollector, NULL);
        else
            hkBvTreeAgent::staticLinearCast(bodyB, child, (const hkCollisionInput&)flippedInput,
                                            *(hkCdPointCollector*)&castCollector, NULL);
    }
}
// A bv-tree agent (0x40 bytes, memory class 0x1A) with a welder's vftable.
static inline __attribute__((always_inline)) hkCollisionAgent* hkWelderAgentW_create(hkContactMgr* mgr,
                                                                                     const void* const* vftable) {
    hkBvTreeAgentW* agent = (hkBvTreeAgentW*)g_hkMemory_0037B1A0->allocateChunk(0x40, HK_MEMCLASS_AGENT);
    agent->m_memSizeAndFlags = 0x40;
    hkBvTreeAgent_ctor_00195570(agent, mgr);
    *(const void* const**)agent = vftable;
    return agent;
}
// The bodies-swapped processCollision: the forward one, then the new points'
// normals negated.
static inline __attribute__((always_inline)) void hkWelderSymW_processCollision(
    hkBvTreeAgentW* self, const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
    hkProcessCollisionOutput& result,
    void(__thiscall* forward)(hkBvTreeAgentW*, const hkCdBody&, const hkCdBody&, const hkCollisionInput&,
                              hkProcessCollisionOutput&)) {
    int first = result.m_contactPoints->m_size;
    forward(self, bodyB, bodyA, input, result);
    for (int i = first; i < result.m_contactPoints->m_size; i++) {
        hkVector4& normal = result.m_contactPoints->m_data[i].m_contact.m_separatingNormal;
        normal.m_quad = hkNegA(normal.m_quad);
    }
}

// The welder-as-B pairs' shared static functions (in different files).
void hkWelderAgent_staticGetPenetrations_00188250(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                  const hkCollisionInput& input, hkCdBodyPairCollector& collector);
void hkWelderAgent_staticGetClosestPoints_00187440(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                   const hkCollisionInput& input, hkCdPointCollector& collector);
void hkWelderAgent_staticLinearCast_00186330(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                             const hkCollisionInput& input, hkCdPointCollector& collector,
                                             hkCdPointCollector* startCollector);
