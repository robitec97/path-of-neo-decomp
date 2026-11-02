// hkConvexSweepAgent.cpp - Havok library (hkcollide): the agent of the convex
// sweep shape (0x001BED90-0x001BF4F8; vftable 0x002B3694, no RTTI, 0x100
// bytes, memory class 0x1A; timer "TtConvexSweep" 0x002B36B8). A GSK agent
// (hkGskAgent.cpp: its constructor, cache and slots 0-3, 5-7) whose slots 4
// (processCollision) and 8 (getClosestPoint) first update the sweep of each
// sweep shape (type 23) of the pair: a body faster than the shape's
// maxLinearVelocity sweeps its child by its velocity, rotated into the body's
// space and scaled by the input's +0x10 (a time step; hypothesis); otherwise
// the sweep is zero. When the swept bodies change (or one is swept), the GSK
// cache is set up again, the separating plane dropped and, for that query, the
// input's separating-plane flag (the first byte its +0x0C points at) cleared.
//
// Registered for (23, 1), (1, 23), (23, 23) with the GSK agent's static
// functions (0x001BEE50, called by the game's SX2Physics.cpp as
// hkAgentRegisterUtil_001BEE50), which also points the welder's "is it a GSK
// agent" hook (0x002E477C) at 0x001BEE10. Names are descriptive (hypotheses).
#include "havok/hkcollide/shape/hkConvexSweepShape.h"
#include "havok/hkcollide/hkCollideMathUtil.h"

extern const char g_hkTimerConvexSweep_002B36B8[];   // "TtConvexSweep"
PON_REF(0x002B36B8, &g_hkTimerConvexSweep_002B36B8);
extern const void* const g_hkConvexSweepAgentVftable_002B3694[];
PON_REF(0x002B3694, &g_hkConvexSweepAgentVftable_002B3694);

// ---- the GSK agent (hkGskAgent.cpp) and its cache (other files) --------------------------------
void* __thiscall hkGskAgent_ctor_00191DA0S(void* self, const hkCdBody& bodyA, const hkCdBody& bodyB,
                                           hkContactMgr* mgr);
PON_REF(0x00191DA0, &hkGskAgent_ctor_00191DA0S);
void hkGskAgent_staticGetPenetrations_00191FC0S(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                const hkCollisionInput& input, hkCdBodyPairCollector& collector);
PON_REF(0x00191FC0, &hkGskAgent_staticGetPenetrations_00191FC0S);
void hkGskAgent_staticGetClosestPoints_00192370S(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                 const hkCollisionInput& input, hkCdPointCollector& collector);
PON_REF(0x00192370, &hkGskAgent_staticGetClosestPoints_00192370S);
// Slot 8 (hkBool returned through the hidden pointer; callers here read their
// own variable).
hkBool* __thiscall hkGskAgent_getClosestPoint_001920D0S(void* self, hkBool* result, const hkCdBody& bodyA,
                                                       const hkCdBody& bodyB, const hkCollisionInput& input,
                                                       hkGskOutput& output);
PON_REF(0x001920D0, &hkGskAgent_getClosestPoint_001920D0S);
// Slot 4.
void __thiscall hkGskAgent_processCollision_00192600S(void* self, const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                     const hkCollisionInput& input,
                                                     hkProcessCollisionOutput& result);
PON_REF(0x00192600, &hkGskAgent_processCollision_00192600S);
void __thiscall hkGskCache_init_001A16B0S(void* cache, const hkShape* shapeA, const hkShape* shapeB,
                                          const hkTransform& aTb);
void __thiscall hkGskCache_initTriangle_001A17A0S(void* cache, const hkShape* shapeA, const hkShape* triangleB,
                                                  const hkTransform& aTb);
PON_REF(0x001A16B0, &hkGskCache_init_001A16B0S);
PON_REF(0x001A17A0, &hkGskCache_initTriangle_001A17A0S);
// The default of the "is it a GSK agent" hook (hkConvexWelderAgent.cpp) and
// the hook itself (.data).
hkBool* hkGskAgentHook_default_001883A0S(hkBool* result, const void* dispatcher, int typeA, int typeB);
PON_REF(0x001883A0, &hkGskAgentHook_default_001883A0S);
extern hkBool* (*g_hkGskAgentHook_002E477C)(hkBool* result, const void* dispatcher, int typeA, int typeB);
PON_REF(0x002E477C, &g_hkGskAgentHook_002E477C);

class hkConvexSweepAgent : public hkCollisionAgent {
public:
    static hkCollisionAgent* createConvexSweepAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                    const hkCollisionInput& input, hkContactMgr* mgr);   // 0x001BED90
    static hkBool* isGskAgent(hkBool* result, const void* dispatcher, int typeA, int typeB);             // 0x001BEE10
    static void registerAgent(hkCollisionDispatcher* dispatcher);                                        // 0x001BEE50
    // Slot 8 (the GSK agent's, hkBool through the hidden pointer).
    hkBool* getClosestPoint(hkBool* result, const hkCdBody& bodyA, const hkCdBody& bodyB,
                            const hkCollisionInput& input, hkGskOutput& output);                     // 0x001BEEC0
    void processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                          hkProcessCollisionOutput& result) override;                                // 0x001BF1C0 (4)

    // Inline parts of slots 4 and 8.
    int updateSweeps(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, u8& changed);
    void resetCache(const hkCdBody& bodyA, const hkCdBody& bodyB);

    u8 m_0C[0x2C - 0x0C];        // hkGskAgent: the cache (+0x0C), the point count (+0x18), the plane
    f32 m_separatingDistance;    // 0x2C: the GSK agent's separating plane w (-1: none)
    u8 m_30[0xF0 - 0x30];        // hkGskAgent: the manifold
    s32 m_sweptBodies;           // 0xF0: bit 0 A swept, bit 1 B swept in the last query
    u8 m_F4[0x100 - 0xF4];
};
PON_OFFSET(hkConvexSweepAgent, m_separatingDistance, 0x2C);
PON_OFFSET(hkConvexSweepAgent, m_sweptBodies, 0xF0);
PON_SIZE(hkConvexSweepAgent, 0x100);

// The input's step (+0x10; hypothesis: the time step).
static inline f32 hkInputStep(const hkCollisionInput& input) {
    return *(const f32*)((const u8*)&input + 0x10);
}
// The separating-plane flag the input's +0x0C points at.
static inline u8* hkInputPlaneFlag(const hkCollisionInput& input) {
    return *(u8* const*)((const u8*)&input + 0x0C);
}

// One body's sweep: the root body's entity velocity, when faster than the
// shape allows, rotated into the body's space and scaled by the step; else 0.
// True when swept.
static inline bool hkConvexSweep_updateBody(const hkCdBody& body, const hkCollisionInput& input) {
    hkConvexSweepShape* shape = (hkConvexSweepShape*)body.m_shape;
    const hkCdBody* root = &body;
    while (root->m_parent != NULL)
        root = root->m_parent;
    const hkEntity* entity = (const hkEntity*)((const hkCollidable*)root)->m_owner;
    const hkMotion* motion = entity->m_motion;
    hkQuadReal v = motion->m_linearVelocity.m_quad;
    hkQuadReal sq = v * v;
    f32 speed2 = sq[2] + (sq[1] + sq[0]);
    if (speed2 > shape->m_maxLinearVelocitySqrd) {
        hkQuadReal rx, ry, rz;
        const hkTransform& t = body.getTransform();
        hkTranspose3(t.m_rotation[0].m_quad, t.m_rotation[1].m_quad, t.m_rotation[2].m_quad, rx, ry, rz);
        shape->m_sweep.m_quad = hkRotateInverseDir(rx, ry, rz, motion->m_linearVelocity.m_quad);
        shape->m_sweep.m_quad = hkQuadSplat(hkInputStep(input)) * shape->m_sweep.m_quad;
        return true;
    }
    shape->m_sweep.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    return false;
}

inline int hkConvexSweepAgent::updateSweeps(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                            const hkCollisionInput& input, u8& changed) {
    int swept = 0;
    if (const_cast<hkShape*>(bodyA.m_shape)->getType() == HK_SHAPE_UTILITY_CONVEX_SWEEP) {
        if (hkConvexSweep_updateBody(bodyA, input)) {
            swept = 1;
            changed = 1;
        }
    }
    if (const_cast<hkShape*>(bodyB.m_shape)->getType() == HK_SHAPE_UTILITY_CONVEX_SWEEP) {
        if (hkConvexSweep_updateBody(bodyB, input)) {
            swept += 2;
            changed = 1;
        }
    }
    return swept;
}

// The GSK cache for the (changed) shapes; no separating plane.
inline void hkConvexSweepAgent::resetCache(const hkCdBody& bodyA, const hkCdBody& bodyB) {
    const hkShape* shapeA = bodyA.m_shape;
    const hkShape* shapeB = bodyB.m_shape;
    hkTransform aTb;
    aTb.setMulInverseMul(bodyA.getTransform(), bodyB.getTransform());
    if (const_cast<hkShape*>(shapeB)->getType() == HK_SHAPE_TRIANGLE)
        hkGskCache_initTriangle_001A17A0S(m_0C, shapeA, shapeB, aTb);
    else
        hkGskCache_init_001A16B0S(m_0C, shapeA, shapeB, aTb);
    m_separatingDistance = -1.0f;
}

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_FIXTURE timer: poke=0x003969DC:0x4C000000 poke=0x003969E0:{0x4C000100|0x4C000000|0x4C00000C}
// "bodies": A (0x40000100) and B (0x40100100) (slot 8's arguments are
// explicit: its first is the result pointer); shapes 0x4B000000 / 0x4B100000
// with the sweep shape's vftable (getType 0x001BE9C0 stubbed: 23 or other) and
// max speed^2 at +0x20; parents (roots) 0x4A000000 / 0x4A500000 or none;
// the roots' owners 0x4A100000 / 0x4A200000 with motions 0x4A300000 /
// 0x4A400000 (velocity +0x40); motion states 0x4B200000 / 0x4B300000
// (transform +0x20).
// PON_FIXTURE bodies: poke=0x40000100:0x4B000000 poke=0x40000108:0x4B200000 poke=0x4000010C:{0|0x4A000000}
// PON_FIXTURE bodies: poke=0x4A00000C:0 poke=0x4A000020:0x4A100000 poke=0x40000120:0x4A100000
// PON_FIXTURE bodies: poke=0x40100100:0x4B100000 poke=0x40100108:0x4B300000 poke=0x4010010C:{0|0x4A500000} poke=0x40100120:0x4A200000
// PON_FIXTURE bodies: poke=0x4A50000C:0 poke=0x4A500020:0x4A200000
// PON_FIXTURE bodies: poke=0x4B000000:0x002B35B8 poke=0x4B100000:0x002B35B8
// PON_FIXTURE bodies: poke=0x4B000020:{0x42C80000|0x3F800000|0} poke=0x4B100020:{0x41200000|0x43480000}
// PON_FIXTURE bodies: poke=0x4A10003C:0x4A300000 poke=0x4A20003C:0x4A400000
// PON_FIXTURE bodies: poke=0x4A300040:{0x41200000|0|0x3F800000} poke=0x4A300044:{0xC1200000|0x3F000000}
// PON_FIXTURE bodies: poke=0x4A300048:{0x40A00000|0|0x7FC00000} poke=0x4A30004C:{0|0x3F800000}
// PON_FIXTURE bodies: poke=0x4A400040:{0x41A00000|0x3F800000} poke=0x4A400044:{0|0x40400000} poke=0x4A400048:{0xC0000000|0}
// PON_FIXTURE bodies: poke=0x4B200020:{0x3F800000|0x3F3504F3} poke=0x4B200024:{0|0x3F3504F3} poke=0x4B200028:0
// PON_FIXTURE bodies: poke=0x4B200030:{0|0xBF3504F3} poke=0x4B200034:{0x3F800000|0x3F3504F3} poke=0x4B200038:0
// PON_FIXTURE bodies: poke=0x4B200040:0 poke=0x4B200044:0 poke=0x4B200048:0x3F800000
// PON_FIXTURE bodies: poke=0x4B300020:{0|0x3F800000} poke=0x4B300024:{0x3F800000|0} poke=0x4B300028:{0|0x3E800000}
// PON_FIXTURE bodies: poke=0x4B300030:{0xBF800000|0} poke=0x4B300034:{0|0x3F800000} poke=0x4B300038:0x3DCCCCCD
// PON_FIXTURE bodies: poke=0x4B300040:{0|0x3E000000} poke=0x4B300044:0 poke=0x4B300048:0x3F800000
// PON_FIXTURE bodies: stub=0x001BE9C0:{23|23|23|1}/{23|23|5|1}/{5|1|23}
// "input": the step (+0x10) and the flag block (+0x0C).
// PON_FIXTURE input: poke=0x40200110:{0x3C888889|0x3F800000|0x3D088889} poke=0x4020010C:0x4B400000
// PON_FIXTURE input: poke=0x4B400000:{0|1|0x100}
// PON_FIXTURE agent: poke=0x4F0001F0:{0|1|2|3} poke=0x4F00012C:{0xBF800000|0x3F800000|0} poke=0x4F000118:{0|2}

// A new agent (0x100 bytes; the allocation is not NULL-tested): a GSK agent
// with its own vftable, no body swept yet.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem stub=0x00182EE0:{0x4C000000}
PON_FUNC(0x001BED90) hkCollisionAgent* hkConvexSweepAgent::createConvexSweepAgent(const hkCdBody& bodyA,
                                                                                const hkCdBody& bodyB,
                                                                                const hkCollisionInput&,
                                                                                hkContactMgr* mgr) {
    hkConvexSweepAgent* agent = (hkConvexSweepAgent*)g_hkMemory_0037B1A0->allocateChunk(0x100, HK_MEMCLASS_AGENT);
    agent->m_memSizeAndFlags = 0x100;
    hkGskAgent_ctor_00191DA0S(agent, bodyA, bodyB, mgr);
    hkSetVftable(agent, g_hkConvexSweepAgentVftable_002B3694);
    agent->m_sweptBodies = 0;
    return agent;
}

// The "is it a GSK agent" hook while this agent is registered: this agent's
// pairs answer yes, others go to the default.
// PON_TEST: args=ptr,ptr,{0|1|23|31},{1|23|5} ret=ptr
// PON_TEST: poke=0x40100290:{0x001BED90|0x00191E50|0} poke=0x401002E8:{0x001BED90|0x00191E50|0} poke=0x401002A0:{0x001BED90|0x00191E50|0}
// PON_TEST: poke=0x40100310:{0x001BED90|0x00191E50|0} poke=0x40100368:{0x001BED90|0x00191E50|0} poke=0x40100320:{0x001BED90|0x00191E50|0}
// PON_TEST: poke=0x40100E10:{0x001BED90|0x00191E50|0} poke=0x40100E68:{0x001BED90|0x00191E50|0} poke=0x40100E20:{0x001BED90|0x00191E50|0}
// PON_TEST: poke=0x40101210:{0x001BED90|0x00191E50|0} poke=0x40101268:{0x001BED90|0x00191E50|0} poke=0x40101220:{0x001BED90|0x00191E50|0}
PON_FUNC(0x001BEE10) hkBool* hkConvexSweepAgent::isGskAgent(hkBool* result, const void* dispatcher, int typeA,
                                                            int typeB) {
    if (((const hkCollisionDispatcher*)dispatcher)->m_createFuncs[typeA][typeB] == createConvexSweepAgent) {
        result->m_bool = 1;
        return result;
    }
    hkGskAgentHook_default_001883A0S(result, dispatcher, typeA, typeB);
    return result;
}

// Sweep (23) against convex (1), both orders, and sweep against sweep, with
// the GSK agent's static queries.
// PON_TEST: args=ptr ret=void deref=0x00197970:0:0x10
PON_FUNC(0x001BEE50) void hkConvexSweepAgent::registerAgent(hkCollisionDispatcher* dispatcher) {
    hkCollisionAgentFuncs f;
    f.m_createFunc = createConvexSweepAgent;
    f.m_getPenetrationsFunc = hkGskAgent_staticGetPenetrations_00191FC0S;
    f.m_getClosestPointsFunc = hkGskAgent_staticGetClosestPoints_00192370S;
    f.m_linearCastFunc = hkAgent_linearCastByClosestPoints_0019E350;
    hkCollisionDispatcher_registerCollisionAgent_00197970(dispatcher, &f, HK_SHAPE_UTILITY_CONVEX_SWEEP,
                                                          HK_SHAPE_CONVEX);
    hkCollisionDispatcher_registerCollisionAgent_00197970(dispatcher, &f, HK_SHAPE_CONVEX,
                                                          HK_SHAPE_UTILITY_CONVEX_SWEEP);
    hkCollisionDispatcher_registerCollisionAgent_00197970(dispatcher, &f, HK_SHAPE_UTILITY_CONVEX_SWEEP,
                                                          HK_SHAPE_UTILITY_CONVEX_SWEEP);
    g_hkGskAgentHook_002E477C = isGskAgent;
}

// Slot 8: the GSK agent's slot 8 with the sweeps updated (see the file comment).
// PON_TEST: conv=thiscall args=0x4C100000,0x40000100,0x40100100,0x40200100,0x40300100 ret=ptr use=bodies use=input
// PON_TEST: use=agent seeds=200
// PON_TEST: use=timer shallow=0x001920D0 deref=0x001920D0:*0x4B400000:1
PON_FUNC(0x001BEEC0) hkBool* hkConvexSweepAgent::getClosestPoint(hkBool* result, const hkCdBody& bodyA,
                                                                 const hkCdBody& bodyB, const hkCollisionInput& input,
                                                                 hkGskOutput& output) {
    u8 planeFlag = *hkInputPlaneFlag(input);
    u8 changed = 0;
    int swept = updateSweeps(bodyA, bodyB, input, changed);
    if (swept != m_sweptBodies) {
        *hkInputPlaneFlag(input) = 0;
        resetCache(bodyA, bodyB);
    } else if (changed) {
        resetCache(bodyA, bodyB);
    }
    hkBool closest;
    hkGskAgent_getClosestPoint_001920D0S(this, &closest, bodyA, bodyB, input, output);
    m_sweptBodies = swept;
    *hkInputPlaneFlag(input) = planeFlag;
    result->m_bool = closest.m_bool;
    return result;
}

// Slot 4: the GSK agent's processCollision with the sweeps updated, timed.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=bodies use=input use=agent use=timer seeds=200
// PON_TEST: deref=0x00192600:*0x4B400000:1
PON_FUNC(0x001BF1C0) void hkConvexSweepAgent::processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                               const hkCollisionInput& input,
                                                               hkProcessCollisionOutput& result) {
    hkMonitorTimer(g_hkTimerConvexSweep_002B36B8);
    u8 planeFlag = *hkInputPlaneFlag(input);
    u8 changed = 0;
    int swept = updateSweeps(bodyA, bodyB, input, changed);
    if (swept != m_sweptBodies) {
        *hkInputPlaneFlag(input) = 0;
        resetCache(bodyA, bodyB);
    } else if (changed) {
        resetCache(bodyA, bodyB);
    }
    hkGskAgent_processCollision_00192600S(this, bodyA, bodyB, input, result);
    m_sweptBodies = swept;
    *hkInputPlaneFlag(input) = planeFlag;
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}
