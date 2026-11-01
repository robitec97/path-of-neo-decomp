// hkCapsuleWelderAgent.cpp - Havok library (hkcollide): the welding agent of a
// capsule (shape type 7) against a convex welder shape (type 20), both
// orders (0x00186230-0x001873FC; registered by 0x00187390). See
// hkWeldingAgents.h. The capsule's triangles are collided through the
// capsule-triangle agents the bv-tree agent made (their manifolds computed
// with welding on, 0x00189820); a point is dropped when the deepest point of
// the set lies on a nearby triangle plane that covers it.
//
// The object also holds the library's out-of-line collector destructors
// (0x00186230 / 0x00186240), the flipped pair collector's deleting destructor
// (0x00186480), the bv-tree agent's destructor (0x00186620, 0x00186690) and
// the welding agents' shared destructor (0x001866C0). The slots shared by the
// three welding files are where the linker put them (getClosestPoints here,
// getPenetrations in the sphere file, the rest in the convex file).
#include "havok/hkcollide/agent/hkWeldingAgents.h"

extern const void* const g_hkCdPointCollectorVftable_0029EDE4[];      // RTTI hkCdPointCollector
extern const void* const g_hkCdBodyPairCollectorVftable_0029FDEC[];   // RTTI hkCdBodyPairCollector
extern const void* const g_hkCapsuleWelderAgentVftable_002B0A7C[];
extern const void* const g_hkWelderCapsuleAgentVftable_002B0A9C[];
PON_REF(0x0029EDE4, &g_hkCdPointCollectorVftable_0029EDE4);
PON_REF(0x0029FDEC, &g_hkCdBodyPairCollectorVftable_0029FDEC);
PON_REF(0x002B0A7C, &g_hkCapsuleWelderAgentVftable_002B0A7C);
PON_REF(0x002B0A9C, &g_hkWelderCapsuleAgentVftable_002B0A9C);
// The constant below which a point's distance needs no welding (-0.1f).
extern const f32 g_hkWeldMinDistance_00285B3C;
PON_REF(0x00285B3C, &g_hkWeldMinDistance_00285B3C);
// The capsule-triangle agent's creation function (another file): a child
// agent made by it is welded.
hkCollisionAgent* hkCapsuleTriangleAgent_create_00189700(const hkCdBody&, const hkCdBody&, const hkCollisionInput&,
                                                         hkContactMgr*);
PON_REF(0x00189700, &hkCapsuleTriangleAgent_create_00189700);

// ---- the welded manifolds --------------------------------------------------------------------------
// One triangle's capsule manifold (0xA0 bytes): three points (unused ones
// have distance FLT_MAX), the child agent (whose contact ids at +0x0C and
// cache at +0x14 belong to it), per point a "covered" and a "done" flag, the
// triangle's key.
struct __attribute__((aligned(16))) hkCapsuleWeldEntryW {
    hkCapsuleManifoldPointA m_points[3];   // 0x00
    hkCollisionAgent* m_agent;              // 0x90
    u8 m_covered[3];                        // 0x94
    u8 m_done[3];                           // 0x97
    u8 m_9A[2];
    u32 m_key;                              // 0x9C
};
PON_SIZE(hkCapsuleWeldEntryW, 0xA0);
static inline u16* hkWeldAgentIdsW(hkCollisionAgent* agent) {
    return (u16*)((u8*)agent + 0x0C);
}

// The manifolds of one call, on the memory manager's stack (an hkLocalArray).
struct hkCapsuleWeldArrayW {
    hkCapsuleWeldArrayW(int capacity);   // 0x001866D0
    ~hkCapsuleWeldArrayW();              // 0x00186770
    hkCapsuleWeldEntryW* m_data;         // 0x00
    int m_size;                          // 0x04
    int m_capacityAndFlags;              // 0x08
    hkCapsuleWeldEntryW* m_localMemory;  // 0x0C
    int m_initialCapacity;               // 0x10
};

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "welder": body B (0x40100100) is a welder (shape 0x4B000000, its welded shape at +0x0C).
// PON_FIXTURE welder: poke=0x40100100:0x4B000000 poke=0x4B00000C:0x4B100000 poke=0x40100104:{7|0x12}
// PON_FIXTURE welder: poke=0x40100108:0x4B200000
// "welderA": body A (0x40000100) is the welder.
// PON_FIXTURE welderA: poke=0x40000100:0x4B000000 poke=0x4B00000C:0x4B100000 poke=0x40000104:{7|0x12}
// PON_FIXTURE welderA: poke=0x40000108:0x4B200000
// "cast": a linear cast input (0x40200100: path at +0x10, words at +0x20 / +0x24).
// PON_FIXTURE cast: poke=0x40200110:0x3F800000 poke=0x40200114:0xC0000000 poke=0x40200118:0x3E800000
// PON_FIXTURE cast: poke=0x4020011C:0x80000000 poke=0x40200120:{0|7} poke=0x40200124:{1|0}

// ---- out-of-line destructors ---------------------------------------------------------------------
// The collector interfaces' destructors (vptr = the RTTI vftable).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00186230) void __thiscall hkCdPointCollector_destructor_00186230(void* collector) {
    *(const void* const**)collector = g_hkCdPointCollectorVftable_0029EDE4;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00186240) void __thiscall hkCdBodyPairCollector_destructor_00186240(void* collector) {
    *(const void* const**)collector = g_hkCdBodyPairCollectorVftable_0029FDEC;
}

// The flipped pair collector's deleting destructor (8 bytes, memory class 0x1A).
// PON_TEST: conv=thiscall args={0|1} ret=ptr use=mem
PON_FUNC(0x00186480) void* __thiscall hkFlippedPairCollector_deletingDestructor_00186480(void* collector, u32 flags) {
    hkCdBodyPairCollector_destructor_00186240(collector);
    if (flags & 1)
        g_hkMemory_0037B1A0->deallocateChunk(collector, 8, HK_MEMCLASS_AGENT);
    return collector;
}

// The bv-tree agent's destructor (Havok part 3's class): its partners'
// storage goes.
// PON_TEST: conv=thiscall ret=void use=mem poke=0x4F00010C:0x4D000000 poke=0x4F000114:{4|0x80000004|0}
PON_FUNC(0x00186620) hkBvTreeAgent::~hkBvTreeAgent() {
    if (m_collisionPartners.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(m_collisionPartners.m_data,
                                             (m_collisionPartners.m_capacityAndFlags & 0x7FFFFFFF) * 0xC,
                                             HK_MEMCLASS_ARRAY);
}

// Its deleting destructor (memory class 0x1A, size from +4).
// PON_TEST: conv=thiscall args={0|1} ret=ptr use=mem poke=0x4F000104:{0x40|0x10040}
PON_FUNC(0x00186690) void* __thiscall hkBvTreeAgent_deletingDestructor_00186690(hkBvTreeAgent* self, u32 flags) {
    self->hkBvTreeAgent::~hkBvTreeAgent();
    if (flags & 1)
        g_hkMemory_0037B1A0->deallocateChunk(self, self->m_memSizeAndFlags, HK_MEMCLASS_AGENT);
    return self;
}

// The welding agents' (and the symmetric bv-tree agent's) destructor:
// nothing of their own, a jmp to the bv-tree agent's. A free function rather
// than hkSymmetricAgent<hkBvTreeAgent>'s destructor (hkBvTreeAgent.h; part 3
// binds that name to this address): a C++ destructor would store the
// symmetric vftable first, which the original leaves out.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001866C0) void __thiscall hkWelderAgent_destructor_001866C0(hkBvTreeAgent* self) {
    self->hkBvTreeAgent::~hkBvTreeAgent();
}

// ---- the welding check -------------------------------------------------------------------------------
// Whether `point` stays: shallow points (distance below -0.1) stay; a point
// whose normal deviates from the deepest point's by less than the threshold
// and that lies within the plane tolerance of the deepest point's plane is
// covered. /GL convention: result pointer in EDI, the point in ECX, the
// deepest point in ESI, the thresholds in EDX
// (config/custom_conventions.d/hkCapsuleWelderAgent.tsv).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr seeds=192
// PON_TEST: poke=0x4010010C:{0xBF800000|0xBDCCCCCD|0|0x3F000000|0x7FC00000}
// PON_TEST: poke=0x40100110:{0x3F800000|0|0x3F3504F3} poke=0x40100114:{0|0x3F800000|0x3F3504F3} poke=0x40100118:0
// PON_TEST: poke=0x40200110:{0x3F800000|0x3F3504F3} poke=0x40200114:{0|0x3F3504F3} poke=0x40200118:0
// PON_TEST: poke=0x40100100:{0|0x3F800000|0x3E800000} poke=0x40100104:{0|0x3DCCCCCD} poke=0x40100108:0
// PON_TEST: poke=0x40200100:0 poke=0x40200104:0 poke=0x40200108:0
// PON_TEST: poke=0x40300104:{0x3E4CCCCD|0x3F800000} poke=0x40300110:{0x3F7AE148|0x3F000000|0x7FC00000}
PON_FUNC(0x00186250) hkBool* hkWelder_isNotCovered_00186250(hkBool* result, const hkCapsuleManifoldPointA* point,
                                                            const hkCapsuleManifoldPointA* deepest,
                                                            const hkWeldingParamsW* params) {
    if (point->m_contact.m_position.m_quad[3] < g_hkWeldMinDistance_00285B3C) {
        result->m_bool = 1;
        return result;
    }
    hkQuadReal deepestNormal = deepest->m_contact.m_separatingNormal.m_quad;
    if (!(hkDot3A(deepestNormal, point->m_contact.m_separatingNormal.m_quad) < params->m_cosAngle)) {
        result->m_bool = 1;
        return result;
    }
    hkQuadReal d = point->m_contact.m_position.m_quad - deepest->m_contact.m_position.m_quad;
    f32 planeDistance = hkDot3A(d, deepestNormal);
    if (!(planeDistance <= params->m_planeTolerance)) {
        result->m_bool = 1;
        return result;
    }
    result->m_bool = 0;
    return result;
}

// ---- capsule against welder: queries through the bv-tree agent ------------------------------------
// Slot 2 (shared by the three welder-as-B agents).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=welder deref=0x001967D0:1:0x10
PON_FUNC(0x001862F0) void __thiscall hkWelderAgent_getClosestPoints_001862F0(hkBvTreeAgentW* self, const hkCdBody& bodyA,
                                                                            const hkCdBody& bodyB,
                                                                            const hkCollisionInput& input,
                                                                            hkCdPointCollector& collector) {
    hkCdBody child;
    hkWelderChildBodyW(child, bodyB);
    self->hkBvTreeAgent::getClosestPoints(bodyA, child, input, collector);
}

// The static linear cast (registered for all three welder-as-B pairs).
// PON_TEST: args=ptr,ptr,ptr,ptr,ptr ret=void use=welder deref=0x001965E0:1:0x10
PON_FUNC(0x00186330) void hkWelderAgent_staticLinearCast_00186330(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                  const hkCollisionInput& input,
                                                                  hkCdPointCollector& collector,
                                                                  hkCdPointCollector* startCollector) {
    hkCdBody child;
    hkWelderChildBodyW(child, bodyB);
    hkBvTreeAgent::staticLinearCast(bodyA, child, input, collector, startCollector);
}

// ---- welder against capsule: the same with the bodies swapped -----------------------------------------
// The flipped collectors' vftables are bound by name (fork A's
// config/symbols.d/hkCapsuleTriangleAgent.tsv).
static inline __attribute__((always_inline)) void hkWelderSym_getPenetrations(hkBvTreeAgentW* self, const hkCdBody& bodyA, const hkCdBody& bodyB,
                                               const hkCollisionInput& input, hkCdBodyPairCollector& collector) {
    hkFlippedPairCollectorA flipped(&collector);
    hkCdBody child;
    hkWelderChildBodyW(child, bodyA);
    if (self)
        self->hkBvTreeAgent::getPenetrations(bodyB, child, input, *(hkCdBodyPairCollector*)&flipped);
    else
        hkBvTreeAgent::staticGetPenetrations(bodyB, child, input, *(hkCdBodyPairCollector*)&flipped);
}
static inline __attribute__((always_inline)) void hkWelderSym_getClosestPoints(hkBvTreeAgentW* self, const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                const hkCollisionInput& input, hkCdPointCollector& collector) {
    hkFlippedPointCollectorA flipped(&collector);
    hkCdBody child;
    hkWelderChildBodyW(child, bodyA);
    if (self)
        self->hkBvTreeAgent::getClosestPoints(bodyB, child, input, *(hkCdPointCollector*)&flipped);
    else
        hkBvTreeAgent::staticGetClosestPoints(bodyB, child, input, *(hkCdPointCollector*)&flipped);
}
// The cast input with the path reversed; the hits come back through flipped
// cast collectors (the path not reversed there).
static inline __attribute__((always_inline)) void hkWelderSym_linearCast(hkBvTreeAgentW* self, const hkCdBody& bodyA, const hkCdBody& bodyB,
                                          const hkCollisionInput& input, hkCdPointCollector& collector,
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

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=welderA deref=0x00196D30:1:0x10 deref=0x00196D30:3:5
// PON_TEST: deref=0x00196D30:3@8:4
PON_FUNC(0x00186380) void hkCapsuleWelderSym_staticGetPenetrations_00186380(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                            const hkCollisionInput& input,
                                                                            hkCdBodyPairCollector& collector) {
    hkWelderSym_getPenetrations(NULL, bodyA, bodyB, input, collector);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=welderA deref=0x001968E0:1:0x10 deref=0x001968E0:3:0xC
PON_FUNC(0x00186400) void hkCapsuleWelderSym_staticGetClosestPoints_00186400(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                             const hkCollisionInput& input,
                                                                             hkCdPointCollector& collector) {
    hkWelderSym_getClosestPoints(NULL, bodyA, bodyB, input, collector);
}

// PON_TEST: args=ptr,ptr,ptr,ptr,{0|0x40400100} ret=void use=welderA use=cast deref=0x001965E0:1:0x10
// PON_TEST: deref=0x001965E0:2:0x28 deref=0x001965E0:3:8 deref=0x001965E0:3@0x10:0x14
PON_FUNC(0x001864B0) void hkCapsuleWelderSym_staticLinearCast_001864B0(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                       const hkCollisionInput& input,
                                                                       hkCdPointCollector& collector,
                                                                       hkCdPointCollector* startCollector) {
    hkWelderSym_linearCast(NULL, bodyA, bodyB, input, collector, startCollector);
}

// ---- the local array of manifolds ---------------------------------------------------------------------
// PON_TEST: conv=thiscall args={0|1|3|0x40} ret=ptr use=mem poke=0x4E000008:0x4C000000
// PON_TEST: poke=0x4E00000C:{0|0x100|0x4000} stub=0x00182C40:0x4C800000
PON_FUNC(0x001866D0) hkCapsuleWeldArrayW::hkCapsuleWeldArrayW(int capacity) {
    m_data = NULL;
    m_size = 0;
    m_capacityAndFlags = (int)0x80000000;
    hkCapsuleWeldEntryW* p = (hkCapsuleWeldEntryW*)hkStackAllocW((capacity * sizeof(hkCapsuleWeldEntryW) + 0xF) & ~0xF);
    m_capacityAndFlags = capacity | 0x80000000;
    m_initialCapacity = capacity;
    m_data = p;
    m_localMemory = p;
}

// PON_TEST: conv=thiscall ret=void use=mem poke=0x4E000008:0x4C000400 poke=0x4E00000C:0x100
// PON_TEST: poke=0x4E000014:{0x4C000000|0|0x4C100000} poke=0x4F00010C:0x4C000000 poke=0x4F000110:{0|1|3}
// PON_TEST: poke=0x4F000100:0x4D000000 poke=0x4F000108:{0x80000003|3}
PON_FUNC(0x00186770) hkCapsuleWeldArrayW::~hkCapsuleWeldArrayW() {
    hkStackFreeW(m_localMemory, (m_initialCapacity * sizeof(hkCapsuleWeldEntryW) + 0xF) & ~0xF);
    if (m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(m_data, (m_capacityAndFlags & 0x7FFFFFFF) * sizeof(hkCapsuleWeldEntryW),
                                             HK_MEMCLASS_ARRAY);
}

// ---- welder against capsule: virtual slots ------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=welderA deref=0x00196B10:1:0x10
// PON_TEST: deref=0x00196B10:3:5 deref=0x00196B10:3@8:4
PON_FUNC(0x00186810) void __thiscall hkCapsuleWelderSym_getPenetrations_00186810(hkBvTreeAgentW* self,
                                                                                const hkCdBody& bodyA,
                                                                                const hkCdBody& bodyB,
                                                                                const hkCollisionInput& input,
                                                                                hkCdBodyPairCollector& collector) {
    hkWelderSym_getPenetrations(self, bodyA, bodyB, input, collector);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=welderA deref=0x001967D0:1:0x10
// PON_TEST: deref=0x001967D0:3:0xC
PON_FUNC(0x00186890) void __thiscall hkCapsuleWelderSym_getClosestPoints_00186890(hkBvTreeAgentW* self,
                                                                                 const hkCdBody& bodyA,
                                                                                 const hkCdBody& bodyB,
                                                                                 const hkCollisionInput& input,
                                                                                 hkCdPointCollector& collector) {
    hkWelderSym_getClosestPoints(self, bodyA, bodyB, input, collector);
}

// ---- creation -------------------------------------------------------------------------------------------
// A bv-tree agent (0x40 bytes, memory class 0x1A) with the welder's vftable.
static inline __attribute__((always_inline)) hkCollisionAgent* hkWelderAgent_create(hkContactMgr* mgr, const void* const* vftable) {
    hkBvTreeAgentW* agent = (hkBvTreeAgentW*)g_hkMemory_0037B1A0->allocateChunk(0x40, HK_MEMCLASS_AGENT);
    agent->m_memSizeAndFlags = 0x40;
    hkBvTreeAgent_ctor_00195570(agent, mgr);
    *(const void* const**)agent = vftable;
    return agent;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem stub=0x00182EE0:0x4C000000 stub=0x00195570:this
PON_FUNC(0x00186910) hkCollisionAgent* hkCapsuleWelderAgent_create_00186910(const hkCdBody&, const hkCdBody&,
                                                                            const hkCollisionInput&,
                                                                            hkContactMgr* mgr) {
    return hkWelderAgent_create(mgr, g_hkCapsuleWelderAgentVftable_002B0A7C);
}

// ---- capsule against welder: processCollision ----------------------------------------------------------
// The bv-tree agent updates its child agents first. Capsule-triangle
// children get their manifolds computed here (welding on); a point facing
// against its triangle's normal is pressed to -tolerance with that normal.
// Then, repeatedly, the deepest point not yet handled covers the points of
// other triangles that lie behind its plane; the remaining points within the
// tolerance go to the contact manager (one id per child agent point) and into
// the result; covered or distant points give their ids back. Other children
// process themselves.
// "pc": a child collection with two children at 0x4D000000: a capsule-triangle
// agent 0x4C000000 and another agent 0x4C100000 (stub vftables); the shapes'
// types decide; the manifold helper fills points (out=).
// PON_FIXTURE pc: poke=0x4F00010C:0x4D000000 poke=0x4F000110:{0|1|2} poke=0x4D000000:5 poke=0x4D000008:0x4C000000
// PON_FIXTURE pc: poke=0x4D00000C:6 poke=0x4D000014:{0x4C100000|0x4C000000}
// PON_FIXTURE pc: poke=0x4C000000:0x4A5F0000 poke=0x4C100000:0x4A5F0000 poke=0x4A5F0010:0x5A5F0010
// PON_FIXTURE pc: poke=0x4C00000C:{0xFFFF|3} poke=0x4C00000E:{0xFFFF|4} poke=0x4C000010:{0xFFFF|5}
// PON_FIXTURE pc: poke=0x4B10000C:0x4B300000 poke=0x4B300000:0x4A600000 poke=0x4A600034:0x5A600034
// PON_FIXTURE pc: stub=0x5A600034:0x4B400000 poke=0x4B400000:0x4A610000 poke=0x4A610014:0x5A610014
// PON_FIXTURE pc: stub=0x5A610014:{2|3} poke=0x40000100:0x4B500000 poke=0x4B500000:0x4A620000
// PON_FIXTURE pc: poke=0x4A620014:0x5A620014 stub=0x5A620014:7
// PON_FIXTURE pc: poke=0x40200100:0x4B600000
// PON_FIXTURE pc: poke=0x4B600514:0x00189700 poke=0x4B600518:0x00191E50
// PON_FIXTURE pc: poke=0x40200108:{0x3E4CCCCD|0x3F800000} poke=0x4020010C:0x4B800000
// PON_FIXTURE pc: poke=0x4B800004:{0x3E4CCCCD|0x3F800000} poke=0x4B800010:{0x3F7AE148|0x3F000000}
// PON_FIXTURE pc: poke=0x4B400010:0 poke=0x4B400014:0 poke=0x4B400018:0 poke=0x4B400020:0x3F800000
// PON_FIXTURE pc: poke=0x4B400024:0 poke=0x4B400028:0 poke=0x4B400030:0 poke=0x4B400034:0x3F800000 poke=0x4B400038:0
// PON_FIXTURE pc: poke=0x4B200020:0x3F800000 poke=0x4B200034:0x3F800000 poke=0x4B200048:0x3F800000
// PON_FIXTURE pc: poke=0x4B200024:0 poke=0x4B200028:0 poke=0x4B200030:0 poke=0x4B200038:0 poke=0x4B200040:0
// PON_FIXTURE pc: poke=0x4B200044:0 poke=0x4B200050:{0|0x3F800000} poke=0x4B200054:0 poke=0x4B200058:0
// PON_FIXTURE pc: poke=0x4F000108:0x4C200000 poke=0x4C200000:0x4A630000 poke=0x4A630004:0x5A630004
// PON_FIXTURE pc: poke=0x4A630008:0x5A630008 stub=0x5A630004:{0xFFFF|7|8}
// PON_FIXTURE pc: poke=0x40300100:0x4D100000 poke=0x4D100000:0x4D200000 poke=0x4D100004:{0|1}
// PON_FIXTURE pc: poke=0x4D100008:{1|4|0x80000002}
// PON_FIXTURE pc: out=0x00189820:5@0xC:{0xBE4CCCCD|0x3D4CCCCD|0x7F7FFFFF|0x3F800000}
// PON_FIXTURE pc: out=0x00189820:5@0x3C:{0xBD4CCCCD|0x7F7FFFFF|0x3E99999A|0xBF000000}
// PON_FIXTURE pc: out=0x00189820:5@0x6C:{0x7F7FFFFF|0xBE4CCCCD|0x3D4CCCCD|0xBDCCCCCD}
// PON_FIXTURE pc: out=0x00189820:5@0x10:{0x3F800000|0|0xBF800000} out=0x00189820:5@0x18:{0xBF800000|0x3F800000|0xBF3504F3}
// PON_FIXTURE pc: out=0x00189820:5@0x40:{0|0x3F800000|0xBF800000} out=0x00189820:5@0x48:{0x3F800000|0xBF800000}
// PON_FIXTURE pc: out=0x00189820:5@0x70:{0x3F3504F3|0|0xBF800000} out=0x00189820:5@0x78:{0xBF3504F3|0}
// PON_FIXTURE pc: out=0x00189820:5@0x00:{0|0x3DCCCCCD} out=0x00189820:5@0x30:{0x3DCCCCCD|0}
// PON_FIXTURE pc: out=0x00189820:5@0x60:{0|0x3E4CCCCD}
// (The bv-tree update and the array helpers run as calls; the local array is
// given a stack buffer by the inline allocation, poked free memory.)
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=welder use=pc use=mem seeds=256
// PON_TEST: poke=0x4E000008:0x4A000000 poke=0x4E00000C:0x10000 stub=0x0019CD10:0x4C900000
// PON_TEST: stub=0x00186250:{0x4B900000|0x4B900010} poke=0x4B900000:0 poke=0x4B900010:1
// PON_TEST: out=0x00184D90:0@0:0x4A100000 out=0x00184D90:0@8:8 out=0x00184D20:0@0:0x4D300000
// PON_TEST: deref=0x5A630004:3:0x20 deref=0x00189820:1:0x10
PON_FUNC(0x00186970) void __thiscall hkCapsuleWelderAgent_processCollision_00186970(hkBvTreeAgentW* self,
                                                                                   const hkCdBody& bodyA,
                                                                                   const hkCdBody& bodyB,
                                                                                   const hkCollisionInput& input,
                                                                                   hkProcessCollisionOutput& result) {
    hkCdBody child;
    hkWelderChildBodyW(child, bodyB);
    self->prepareCollisionPartnersProcess(bodyA, child, input, hkBvTreeAgent_createChildAgent);
    hkCapsuleWeldArrayW sets(self->m_collisionPartners.m_size);
    const hkShape* bvTree = child.m_shape;
    hkCdBody triangle;
    triangle.m_motion = bodyB.m_motion;
    triangle.m_parent = &bodyB;
    __attribute__((aligned(16))) u8 buffer[0xF0];

    for (int i = 0; i < self->m_collisionPartners.m_size; i++) {
        hkBvTreeAgentChildW* c = &self->m_collisionPartners.m_data[i];
        if (c->m_agent == hkNullAgent_getNullAgent_0019CD10())
            continue;
        const hkShape* triShape = hkBvTreeCollectionW(bvTree)->getChildShapeInBuffer(c->m_key, buffer);
        triangle.m_shape = triShape;
        triangle.m_shapeKey = c->m_key;
        int typeB = hkShapeTypeW(triShape);
        int typeA = hkShapeTypeW(bodyA.m_shape);
        if (hkDispatcherCreateFuncW(input, typeA, typeB) != (void*)hkCapsuleTriangleAgent_create_00189700) {
            c->m_agent->processCollision(bodyA, triangle, input, result);
            continue;
        }
        if (sets.m_size == (sets.m_capacityAndFlags & 0x7FFFFFFF))
            hkArrayUtil::reserveMore(&sets, sizeof(hkCapsuleWeldEntryW));
        sets.m_size++;
        hkCapsuleWeldEntryW* e = &sets.m_data[sets.m_size - 1];
        e->m_agent = c->m_agent;
        e->m_covered[0] = 0;
        e->m_covered[1] = 0;
        e->m_covered[2] = 0;
        e->m_done[0] = 0;
        e->m_done[1] = 0;
        e->m_done[2] = 0;
        e->m_key = c->m_key;
        hkCapsuleTriangle_calcManifold(bodyA, triangle, input, (const hkTriangleCacheA*)((u8*)c->m_agent + 0x14), 1,
                                       e->m_points);
        // The triangle's normal in world space.
        const hkTransform& t = *(const hkTransform*)(triangle.m_motion + 0x20);
        const hkVector4* v = hkTriangleVerticesA(triShape);
        hkQuadReal w0 = hkTransformPosA(t, v[0].m_quad);
        hkQuadReal w1 = hkTransformPosA(t, v[1].m_quad);
        hkQuadReal w2 = hkTransformPosA(t, v[2].m_quad);
        hkQuadReal normal = hkCrossA(w1 - w0, w2 - w1);
        bool normalized = false;
        for (int k = 0; k < 3; k++) {
            hkCapsuleManifoldPointA& p = e->m_points[k];
            if (!(p.m_contact.m_position.m_quad[3] < input.m_tolerance))
                continue;
            if (!(hkDot3A(normal, p.m_contact.m_separatingNormal.m_quad) < g_hkZeroF_0027ECCC))
                continue;
            p.m_contact.m_position.m_quad[3] = -input.m_tolerance;
            if (!normalized) {
                normal = hkQuadSplat(hkInvLenA(hkDot3A(normal, normal))) * normal;
                normalized = true;
            }
            p.m_contact.m_separatingNormal.m_quad = normal;
        }
    }

    // Welding: the deepest unhandled point covers the points behind its plane.
    int n = sets.m_size;
    for (int i = 0; i < n; i++) {
        for (int k = 0; k < 3; k++) {
            if (hkIsUnusedPointW(sets.m_data[i].m_points[k].m_contact.m_position.m_quad[3]))
                continue;
            if (sets.m_data[i].m_covered[k] == 1)
                continue;
            f32 best = __builtin_fabsf(sets.m_data[i].m_points[k].m_contact.m_position.m_quad[3]);
            int bi = i;
            int bk = k;
            for (int j = 0; j < n; j++) {
                hkCapsuleWeldEntryW* e = &sets.m_data[j];
                for (int m = 0; m < 3; m++) {
                    f32 d = e->m_points[m].m_contact.m_position.m_quad[3];
                    if (hkIsUnusedPointW(d) || e->m_done[m] == 1)
                        continue;
                    if (__builtin_fabsf(d) < best) {
                        best = __builtin_fabsf(d);
                        bi = j;
                        bk = m;
                    }
                }
            }
            sets.m_data[bi].m_done[bk] = 1;
            const hkCapsuleManifoldPointA* deepest = &sets.m_data[bi].m_points[bk];
            for (int j = 0; j < n; j++) {
                for (int m = 0; m < 3; m++) {
                    const hkCapsuleManifoldPointA* q = &sets.m_data[j].m_points[m];
                    if (hkIsUnusedPointW(q->m_contact.m_position.m_quad[3]))
                        continue;
                    if (sets.m_data[j].m_done[m] == 1)
                        continue;
                    hkBool keep;
                    if (hkWelder_isNotCovered_00186250(&keep, q, deepest, hkWeldingParamsOfW(input))->m_bool == 0)
                        sets.m_data[j].m_covered[m] = 1;
                }
            }
        }
    }

    // The contact points.
    for (int i = 0; i < sets.m_size; i++) {
        for (int m = 0; m < 3; m++) {
            hkCapsuleWeldEntryW* e = &sets.m_data[i];
            hkCapsuleManifoldPointA* p = &e->m_points[m];
            if (!hkIsUnusedPointW(p->m_contact.m_position.m_quad[3]) && e->m_covered[m] == 0 &&
                p->m_contact.m_position.m_quad[3] < input.m_tolerance) {
                if (hkWeldAgentIdsW(e->m_agent)[m] == HK_INVALID_CONTACT_POINT) {
                    triangle.m_parent = &bodyB;
                    triangle.m_motion = bodyB.m_motion;
                    const hkShape* triShape = hkBvTreeCollectionW(bvTree)->getChildShapeInBuffer(e->m_key, buffer);
                    triangle.m_shapeKey = e->m_key;
                    triangle.m_shape = triShape;
                    hkWeldAgentIdsW(e->m_agent)[m] =
                        self->m_contactMgr->addContactPoint(bodyA, triangle, input, *(hkProcessCdPoint*)p);
                }
                if (hkWeldAgentIdsW(e->m_agent)[m] != HK_INVALID_CONTACT_POINT) {
                    hkProcessCdPoint* out = hkResultPushW(result.m_contactPoints);
                    out->m_contact.m_position.m_quad = p->m_contact.m_position.m_quad;
                    out->m_contact.m_separatingNormal.m_quad = p->m_contact.m_separatingNormal.m_quad;
                    out->m_contactPointId = hkWeldAgentIdsW(e->m_agent)[m];
                }
            } else {
                u16 id = hkWeldAgentIdsW(e->m_agent)[m];
                if (id != HK_INVALID_CONTACT_POINT) {
                    self->m_contactMgr->removeContactPoint(id);
                    hkWeldAgentIdsW(e->m_agent)[m] = HK_INVALID_CONTACT_POINT;
                }
            }
        }
    }
}

// Slot 3 of the welder-against-capsule agent.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,{0|0x40400100} ret=void use=welderA use=cast
// PON_TEST: deref=0x001964D0:1:0x10 deref=0x001964D0:2:0x28 deref=0x001964D0:3:8 deref=0x001964D0:3@0x10:0x14
PON_FUNC(0x00187180) void __thiscall hkCapsuleWelderSym_linearCast_00187180(hkBvTreeAgentW* self, const hkCdBody& bodyA,
                                                                           const hkCdBody& bodyB,
                                                                           const hkCollisionInput& input,
                                                                           hkCdPointCollector& collector,
                                                                           hkCdPointCollector* startCollector) {
    hkWelderSym_linearCast(self, bodyA, bodyB, input, collector, startCollector);
}

// Slot 4: the forward processCollision with the bodies swapped, then the new
// points' normals negated.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void poke=0x40300100:0x4D000000 poke=0x4D000000:0x4D100000
// PON_TEST: poke=0x4D000004:{0|1|3} out=0x00186970:3@0:{0x4D000010} poke=0x4D000014:{1|2|4}
PON_FUNC(0x001872D0) void __thiscall hkCapsuleWelderSym_processCollision_001872D0(hkBvTreeAgentW* self,
                                                                                 const hkCdBody& bodyA,
                                                                                 const hkCdBody& bodyB,
                                                                                 const hkCollisionInput& input,
                                                                                 hkProcessCollisionOutput& result) {
    int first = result.m_contactPoints->m_size;
    hkCapsuleWelderAgent_processCollision_00186970(self, bodyB, bodyA, input, result);
    for (int i = first; i < result.m_contactPoints->m_size; i++) {
        hkVector4& normal = result.m_contactPoints->m_data[i].m_contact.m_separatingNormal;
        normal.m_quad = hkNegA(normal.m_quad);
    }
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem stub=0x00182EE0:0x4C000000 stub=0x00195570:this
PON_FUNC(0x00187330) hkCollisionAgent* hkCapsuleWelderSym_create_00187330(const hkCdBody&, const hkCdBody&,
                                                                          const hkCollisionInput&,
                                                                          hkContactMgr* mgr) {
    return hkWelderAgent_create(mgr, g_hkWelderCapsuleAgentVftable_002B0A9C);
}

// The static functions of the welder-as-B pairs are shared by the three files.
void hkWelderAgent_staticGetPenetrations_00188250(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                  const hkCollisionInput& input, hkCdBodyPairCollector& collector);
void hkWelderAgent_staticGetClosestPoints_00187440(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                   const hkCollisionInput& input, hkCdPointCollector& collector);

// Capsule (7) against welder (20), and the reverse.
// PON_TEST: args=ptr ret=void deref=0x00197970:0:0x10
PON_FUNC(0x00187390) void hkCapsuleWelderAgent_registerAgent_00187390(hkCollisionDispatcher* dispatcher) {
    hkCollisionAgentFuncs f;
    f.m_createFunc = hkCapsuleWelderAgent_create_00186910;
    f.m_getPenetrationsFunc = hkWelderAgent_staticGetPenetrations_00188250;
    f.m_getClosestPointsFunc = hkWelderAgent_staticGetClosestPoints_00187440;
    f.m_linearCastFunc = hkWelderAgent_staticLinearCast_00186330;
    hkCollisionDispatcher_registerCollisionAgent_00197970(dispatcher, &f, 7, HK_SHAPE_TYPE_CONVEX_WELDER);
    f.m_createFunc = hkCapsuleWelderSym_create_00187330;
    f.m_getPenetrationsFunc = hkCapsuleWelderSym_staticGetPenetrations_00186380;
    f.m_getClosestPointsFunc = hkCapsuleWelderSym_staticGetClosestPoints_00186400;
    f.m_linearCastFunc = hkCapsuleWelderSym_staticLinearCast_001864B0;
    hkCollisionDispatcher_registerCollisionAgent_00197970(dispatcher, &f, HK_SHAPE_TYPE_CONVEX_WELDER, 7);
}
