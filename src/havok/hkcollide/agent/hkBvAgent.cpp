// hkBvAgent.cpp - Havok library (hkcollide): the bounding volume agent
// (0x00197DB0-0x00198DFC), Havok's own name ("LthkBvAgent", "TthkBvAgent",
// "Stchild", "checkBvShape" at 0x002B0F7C-0x002B0FAB): a shape of type
// HK_SHAPE_BV holds a bounding volume shape (+0x0C) and a child shape
// (+0x10); the child is only collided while the bounding volume touches the
// other body. vftables 0x002B0F5C (the agent) and 0x002B0FAC (its symmetric
// version); the agents' shared deleting destructor 0x00198CF0 and the point
// collectors' 0x00198AC0 lie here too. Method names follow Havok's agent
// interface (hkcollide.h); the rest are hypotheses.
#include "havok/hkcollide/hkCollisionDispatcher.h"
#include "havok/hkcollide/agent/hkAgentLibB.h"

extern const char g_hkTimerBvAgentList_002B0F84[];   // "LthkBvAgent"
extern const char g_hkTimerBvAgent_002B0FA0[];       // "TthkBvAgent"
extern const char g_hkTimerChild_002B0F7C[];         // "Stchild"
extern const char g_hkTimerListEnd_002B0D44[];       // "lt": the end of a timer list
PON_REF(0x002B0F84, &g_hkTimerBvAgentList_002B0F84);
PON_REF(0x002B0FA0, &g_hkTimerBvAgent_002B0FA0);
PON_REF(0x002B0F7C, &g_hkTimerChild_002B0F7C);
PON_REF(0x002B0D44, &g_hkTimerListEnd_002B0D44);

// The dispatcher of a collision input (its first word).
static inline hkCollisionDispatcher* hkBv_dispatcher(const hkCollisionInput& input) {
    return *(hkCollisionDispatcher* const*)&input;
}
static inline int hkBv_type(const hkShape* shape) {
    return const_cast<hkShape*>(shape)->getType();
}
// The bounding volume shape's parts.
static inline const hkShape* hkBv_volume(const hkShape* bvShape) {
    return *(const hkShape* const*)((const u8*)bvShape + 0x0C);
}
static inline const hkShape* hkBv_child(const hkShape* bvShape) {
    return *(const hkShape* const*)((const u8*)bvShape + 0x10);
}

// ---- the collectors that only record whether something was reported --------------------
// Built on the stack (standalone classes with the collectors' layout, so that
// their destructors stay inline); slot 1 is library code of another file.
// Pair collector (vftable 0x002B0F4C: 0x00186480, 0x001A3E80): +4 set when a
// pair is reported.
class hkFlagCdBodyPairCollector {
public:
    hkFlagCdBodyPairCollector() { m_hit.m_bool = 0; }
    virtual ~hkFlagCdBodyPairCollector() {
        ;
    }
    virtual void addCdBodyPair(const hkCdBody& bodyA, const hkCdBody& bodyB);
    hkBool m_hit;   // 0x04
    hkCdBodyPairCollector& collector() { return *(hkCdBodyPairCollector*)this; }
};
// Point collector for linear casts (vftable 0x002B0F54: 0x00198AC0,
// 0x001A3E90): no early out, +8 set when a point is reported, the closest
// point's distance (+0x1C) starts at FLT_MAX.
class hkFlagCdPointCollector {
public:
    hkFlagCdPointCollector() {
        m_hit.m_bool = 0;
        m_hitDistance = 3.40282346638528859812e+38f;
        m_earlyOutDistance = 3.40282346638528859812e+38f;
    }
    virtual ~hkFlagCdPointCollector() {
        ;
    }
    virtual void addCdPoint(const hkCdPoint& point);
    f32 m_earlyOutDistance;   // 0x04
    hkBool m_hit;             // 0x08
    u8 m_09[0x1C - 0x09];
    f32 m_hitDistance;        // 0x1C: the w lane of the closest point's position
    u8 m_20[0x30 - 0x20];
    hkCdPointCollector& collector() { return *(hkCdPointCollector*)this; }
};

// ---- the agent ---------------------------------------------------------------------------------
class hkBvAgent : public hkCollisionAgent {
public:
    hkBvAgent(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkContactMgr* mgr);
    // No destructor of its own: the base's (hkBaseObject's vftable store),
    // out of line and folded at 0x001835D0.
    ~hkBvAgent();

    static hkCollisionAgent* createBvAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                           const hkCollisionInput& input, hkContactMgr* mgr);
    static void staticGetPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                      hkCdBodyPairCollector& collector);
    static void staticGetClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                       hkCdPointCollector& collector);
    static void staticLinearCast(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                 hkCdPointCollector& collector, hkCdPointCollector* startCollector);
    static void registerAgent(hkCollisionDispatcher* dispatcher);

    void getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                         hkCdBodyPairCollector& collector) override;
    void getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                          hkCdPointCollector& collector) override;
    void linearCast(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                    hkCdPointCollector& collector, hkCdPointCollector* startCollector) override;
    void processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                          hkProcessCollisionOutput& result) override;
    void cleanup() override;
    // Slot 7 (bodyA, bodyB, input): forwarded to both agents.
    void vf07(int bodyA, int bodyB, int input) override;

    hkCollisionAgent* m_boundingVolumeAgent;   // 0x0C
    hkCollisionAgent* m_childAgent;            // 0x10: only while the volumes touch
};
PON_OFFSET(hkBvAgent, m_boundingVolumeAgent, 0x0C);
PON_SIZE(hkBvAgent, 0x14);

// The symmetric version (vftable 0x002B0FAC): B is the bounding volume shape.
template <>
class hkSymmetricAgent<hkBvAgent> : public hkBvAgent {
public:
    hkSymmetricAgent(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                     hkContactMgr* mgr)
        : hkBvAgent(bodyB, bodyA, input, mgr) {}
    static hkCollisionAgent* createAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                         const hkCollisionInput& input, hkContactMgr* mgr);
    static void staticGetPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                      hkCdBodyPairCollector& collector);
    static void staticGetClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                       hkCdPointCollector& collector);
    static void staticLinearCast(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                 hkCdPointCollector& collector, hkCdPointCollector* startCollector);
    void getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                         hkCdBodyPairCollector& collector) override;
    void getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                          hkCdPointCollector& collector) override;
    void linearCast(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                    hkCdPointCollector& collector, hkCdPointCollector* startCollector) override;
    void processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                          hkProcessCollisionOutput& result) override;
    void vf07(int bodyA, int bodyB, int input) override;
};

// The collectors' out-of-line destructor (hkCdPointCollector's vftable store, 0x00186230).
void __thiscall hkCdPointCollector_destructor_00186230(void* collector);
PON_REF(0x00186230, &hkCdPointCollector_destructor_00186230);

// ---- test fixtures --------------------------------------------------------------
// "mem": the memory manager is the pool allocator (real vftable).
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "timer": a monitor stream with room for the entries (or none).
// PON_FIXTURE timer: poke=0x003969DC:0x4C000000 poke=0x003969E0:{0x4C000100|0x4C000000|0x4C000018}
// "bodies": body A (0x40000100) holds the bounding volume shape 0x4B000000
// (volume 0x4B100000, child 0x4B200000), body B (0x40100100) the shape
// 0x4B300000; shapes have a vftable whose getType is a stubbed real one (1 or 2). The
// input (0x40200100) leads to the dispatcher 0x4E800000 whose tables hold
// stub functions for the type pairs 1/2 (config/stub_stack_bytes.d/hkcollide_agents3.tsv).
// PON_FIXTURE bodies: poke=0x40000100:0x4B000000 poke=0x40000104:{0x10002|7} poke=0x40000108:0x4B900000
// PON_FIXTURE bodies: poke=0x4B000000:0x4A630000 poke=0x4B00000C:0x4B100000 poke=0x4B000010:0x4B200000
// PON_FIXTURE bodies: poke=0x4B100000:0x4A630000 poke=0x4B200000:0x4A630000 poke=0x4B300000:0x4A630000
// PON_FIXTURE bodies: poke=0x40100100:0x4B300000 poke=0x4A630014:0x0019A0A0 stub=0x0019A0A0:{1|2}/{2|1|2}/{2|1}
// PON_FIXTURE bodies: poke=0x40200100:0x4E800000
// PON_FIXTURE bodies: poke=0x4E800210:0x5A640000 poke=0x4E800214:0x5A640010 poke=0x4E800290:0x5A640020 poke=0x4E800294:0x5A640030
// PON_FIXTURE bodies: poke=0x4E801210:0x5A640004 poke=0x4E801214:0x5A640014 poke=0x4E801290:0x5A640024 poke=0x4E801294:0x5A640034
// PON_FIXTURE bodies: poke=0x4E802210:0x5A640008 poke=0x4E802214:0x5A640018 poke=0x4E802290:0x5A640028 poke=0x4E802294:0x5A640038
// PON_FIXTURE bodies: poke=0x4E803210:0x5A64000C poke=0x4E803214:0x5A64001C poke=0x4E803290:0x5A64002C poke=0x4E803294:0x5A64003C
// PON_FIXTURE bodies: stub=0x5A640000:0x4C200000 stub=0x5A640010:0x4C200000 stub=0x5A640020:0x4C200000 stub=0x5A640030:0x4C200000
// "agents": the agent under test (0x4F000100) with its volume agent
// 0x4C100000 and (or no) child agent 0x4C200000, both with stub vftables.
// PON_FIXTURE agents: poke=0x4F000100:0x4A650000 poke=0x4A650000:0x5A650000 poke=0x4F000108:0x4C800000
// PON_FIXTURE agents: poke=0x4F00010C:0x4C100000 poke=0x4F000110:{0|0x4C200000|0}
// PON_FIXTURE agents: poke=0x4C100000:0x4A620000 poke=0x4C200000:0x4A620000
// PON_FIXTURE agents: poke=0x4A620004:0x5A620004 poke=0x4A620008:0x5A620008 poke=0x4A62000C:0x5A62000C
// PON_FIXTURE agents: poke=0x4A620010:0x5A620010 poke=0x4A620014:0x5A620014 poke=0x4A62001C:0x5A62001C
// "bodyArgs": the body built on the stack and passed on.
// PON_FIXTURE bodyArgs: deref=0x5A620004:0:16 deref=0x5A620008:0:16 deref=0x5A62000C:0:16 deref=0x5A620010:0:16 deref=0x5A62001C:0:16
// PON_FIXTURE bodyArgs: deref=0x5A640000:0:16 deref=0x5A640004:0:16 deref=0x5A640008:0:16 deref=0x5A64000C:0:16 deref=0x5A640010:0:16
// PON_FIXTURE bodyArgs: deref=0x5A640014:0:16 deref=0x5A640018:0:16 deref=0x5A64001C:0:16 deref=0x5A640020:0:16 deref=0x5A640024:0:16
// PON_FIXTURE bodyArgs: deref=0x5A640028:0:16 deref=0x5A64002C:0:16 deref=0x5A640030:0:16 deref=0x5A640034:0:16 deref=0x5A640038:0:16
// PON_FIXTURE bodyArgs: deref=0x5A64003C:0:16

// ---- the agent ---------------------------------------------------------------------------------
// Slot 5: cleans up both agents and deletes this one.
// PON_TEST: conv=thiscall ret=void use=agents
PON_FUNC(0x00197DB0) void hkBvAgent::cleanup() {
    m_boundingVolumeAgent->cleanup();
    if (m_childAgent) {
        m_childAgent->cleanup();
        m_childAgent = 0;
    }
    delete this;
}

// The agent for the bounding volume against B; the child's agent is made later.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=ptr use=bodies use=bodyArgs
PON_FUNC(0x00197DE0) hkBvAgent::hkBvAgent(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                          hkContactMgr* mgr) {
    m_contactMgr = mgr;
    hkCdBody body;
    body.m_shape = hkBv_volume(bodyA.m_shape);
    body.m_shapeKey = bodyA.m_shapeKey;
    body.m_motion = bodyA.m_motion;
    body.m_parent = &bodyA;
    hkCollisionDispatcher* dispatcher = hkBv_dispatcher(input);
    int typeA = hkBv_type(body.m_shape);
    int typeB = hkBv_type(bodyB.m_shape);
    m_boundingVolumeAgent = dispatcher->m_createFuncs[typeA][typeB](body, bodyB, input, mgr);
    m_childAgent = 0;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem
PON_FUNC(0x00197EA0) hkCollisionAgent* hkBvAgent::createBvAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                const hkCollisionInput& input, hkContactMgr* mgr) {
    return new hkBvAgent(bodyA, bodyB, input, mgr);
}

// The child's agent while the volume touches B (made on demand), else none.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=agents use=bodyArgs seeds=96
// PON_TEST: out=0x5A620004:3@4:{0|1|0x100|1} deref=0x5A620004:3:5
PON_FUNC(0x00197F00) void hkBvAgent::processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                      const hkCollisionInput& input,
                                                      hkProcessCollisionOutput& result) {
    hkMonitorTimer(g_hkTimerBvAgentList_002B0F84);
    const hkShape* bvShape = bodyA.m_shape;
    hkCdBody body;
    body.m_shape = hkBv_volume(bvShape);
    body.m_shapeKey = bodyA.m_shapeKey;
    body.m_motion = bodyA.m_motion;
    body.m_parent = &bodyA;
    hkFlagCdBodyPairCollector checker;
    m_boundingVolumeAgent->getPenetrations(body, bodyB, input, checker.collector());
    if (checker.m_hit.m_bool) {
        hkMonitorTimer(g_hkTimerChild_002B0F7C);
        body.m_shapeKey = bodyA.m_shapeKey;
        body.m_shape = hkBv_child(bvShape);
        if (!m_childAgent) {
            hkContactMgr* mgr = m_contactMgr;
            hkCollisionDispatcher* dispatcher = hkBv_dispatcher(input);
            int typeA = hkBv_type(body.m_shape);
            int typeB = hkBv_type(bodyB.m_shape);
            m_childAgent = dispatcher->m_createFuncs[typeA][typeB](body, bodyB, input, mgr);
        }
        m_childAgent->processCollision(body, bodyB, input, result);
    } else if (m_childAgent) {
        m_childAgent->cleanup();
        m_childAgent = 0;
    }
    hkMonitorTimer(g_hkTimerListEnd_002B0D44);
}

// The child's cast while the volume's cast reports a point.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,{0|ptr} ret=void use=timer use=bodies use=agents use=bodyArgs seeds=96
// PON_TEST: out=0x5A62000C:3@8:{0|1|0x100|1} deref=0x5A62000C:3:9 deref=0x5A62000C:3@0x1C:4
PON_FUNC(0x001980A0) void hkBvAgent::linearCast(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                const hkCollisionInput& input, hkCdPointCollector& collector,
                                                hkCdPointCollector* startCollector) {
    hkMonitorTimer(g_hkTimerBvAgentList_002B0F84);
    const hkShape* bvShape = bodyA.m_shape;
    hkCdBody body;
    body.m_shape = hkBv_volume(bvShape);
    body.m_shapeKey = bodyA.m_shapeKey;
    body.m_motion = bodyA.m_motion;
    body.m_parent = &bodyA;
    hkFlagCdPointCollector checker;
    m_boundingVolumeAgent->linearCast(body, bodyB, input, checker.collector(), &checker.collector());
    if (checker.m_hit.m_bool) {
        hkMonitorTimer(g_hkTimerChild_002B0F7C);
        body.m_shapeKey = bodyA.m_shapeKey;
        body.m_shape = hkBv_child(bvShape);
        if (!m_childAgent) {
            hkContactMgr* mgr = m_contactMgr;
            hkCollisionDispatcher* dispatcher = hkBv_dispatcher(input);
            int typeA = hkBv_type(body.m_shape);
            int typeB = hkBv_type(bodyB.m_shape);
            m_childAgent = dispatcher->m_createFuncs[typeA][typeB](body, bodyB, input, mgr);
        }
        m_childAgent->linearCast(body, bodyB, input, collector, startCollector);
    } else if (m_childAgent) {
        m_childAgent->cleanup();
        m_childAgent = 0;
    }
    hkMonitorTimer(g_hkTimerListEnd_002B0D44);
}

// PON_TEST: args=ptr,ptr,ptr,ptr,{0|ptr} ret=void use=timer use=bodies use=bodyArgs seeds=96
// PON_TEST: out=0x5A64000C:3@8:{0|1|0x100|1} out=0x5A64001C:3@8:{0|1|0x100|1} out=0x5A64002C:3@8:{0|1|0x100|1} out=0x5A64003C:3@8:{0|1|0x100|1} deref=0x5A64000C:3:9 deref=0x5A64000C:3@0x1C:4
// PON_TEST: deref=0x5A64001C:3:9 deref=0x5A64001C:3@0x1C:4 deref=0x5A64002C:3:9 deref=0x5A64002C:3@0x1C:4
// PON_TEST: deref=0x5A64003C:3:9 deref=0x5A64003C:3@0x1C:4
PON_FUNC(0x00198260) void hkBvAgent::staticLinearCast(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                      const hkCollisionInput& input, hkCdPointCollector& collector,
                                                      hkCdPointCollector* startCollector) {
    hkMonitorTimer(g_hkTimerBvAgentList_002B0F84);
    const hkShape* bvShape = bodyA.m_shape;
    hkCdBody body;
    body.m_shape = hkBv_volume(bvShape);
    body.m_shapeKey = bodyA.m_shapeKey;
    body.m_motion = bodyA.m_motion;
    body.m_parent = &bodyA;
    int typeA = hkBv_type(body.m_shape);
    int typeB = hkBv_type(bodyB.m_shape);
    hkAgentLinearCastFunc cast = hkBv_dispatcher(input)->m_linearCastFuncs[typeA][typeB];
    hkFlagCdPointCollector checker;
    cast(body, bodyB, input, checker.collector(), &checker.collector());
    if (checker.m_hit.m_bool) {
        hkMonitorTimer(g_hkTimerChild_002B0F7C);
        body.m_shape = hkBv_child(bvShape);
        body.m_shapeKey = bodyA.m_shapeKey;
        int childType = hkBv_type(body.m_shape);
        hkBv_dispatcher(input)->m_linearCastFuncs[childType][typeB](body, bodyB, input, collector, startCollector);
    }
    hkMonitorTimer(g_hkTimerListEnd_002B0D44);
}

// The child's closest points while the volume touches B.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=agents use=bodyArgs seeds=96
// PON_TEST: out=0x5A620004:3@4:{0|1|0x100|1} deref=0x5A620004:3:5
PON_FUNC(0x001983E0) void hkBvAgent::getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                      const hkCollisionInput& input,
                                                      hkCdPointCollector& collector) {
    hkMonitorTimer(g_hkTimerBvAgentList_002B0F84);
    const hkShape* bvShape = bodyA.m_shape;
    hkCdBody body;
    body.m_shape = hkBv_volume(bvShape);
    body.m_shapeKey = bodyA.m_shapeKey;
    body.m_motion = bodyA.m_motion;
    body.m_parent = &bodyA;
    hkFlagCdBodyPairCollector checker;
    m_boundingVolumeAgent->getPenetrations(body, bodyB, input, checker.collector());
    if (checker.m_hit.m_bool) {
        hkMonitorTimer(g_hkTimerChild_002B0F7C);
        body.m_shapeKey = bodyA.m_shapeKey;
        body.m_shape = hkBv_child(bvShape);
        if (!m_childAgent) {
            hkContactMgr* mgr = m_contactMgr;
            hkCollisionDispatcher* dispatcher = hkBv_dispatcher(input);
            int typeA = hkBv_type(body.m_shape);
            int typeB = hkBv_type(bodyB.m_shape);
            m_childAgent = dispatcher->m_createFuncs[typeA][typeB](body, bodyB, input, mgr);
        }
        m_childAgent->getClosestPoints(body, bodyB, input, collector);
    } else if (m_childAgent) {
        m_childAgent->cleanup();
        m_childAgent = 0;
    }
    hkMonitorTimer(g_hkTimerListEnd_002B0D44);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=bodyArgs seeds=96
// PON_TEST: out=0x5A640004:3@4:{0|1|0x100|1} out=0x5A640014:3@4:{0|1|0x100|1} out=0x5A640024:3@4:{0|1|0x100|1} out=0x5A640034:3@4:{0|1|0x100|1} deref=0x5A640004:3:5
// PON_TEST: deref=0x5A640014:3:5 deref=0x5A640024:3:5 deref=0x5A640034:3:5
PON_FUNC(0x00198580) void hkBvAgent::staticGetClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                            const hkCollisionInput& input,
                                                            hkCdPointCollector& collector) {
    hkMonitorTimer(g_hkTimerBvAgentList_002B0F84);
    const hkShape* bvShape = bodyA.m_shape;
    hkCdBody body;
    body.m_shape = hkBv_volume(bvShape);
    body.m_shapeKey = bodyA.m_shapeKey;
    body.m_motion = bodyA.m_motion;
    body.m_parent = &bodyA;
    int typeA = hkBv_type(body.m_shape);
    int typeB = hkBv_type(bodyB.m_shape);
    hkAgentGetPenetrationsFunc check = hkBv_dispatcher(input)->m_getPenetrationsFuncs[typeA][typeB];
    hkFlagCdBodyPairCollector checker;
    check(body, bodyB, input, checker.collector());
    if (checker.m_hit.m_bool) {
        hkMonitorTimer(g_hkTimerChild_002B0F7C);
        body.m_shapeKey = bodyA.m_shapeKey;
        body.m_shape = hkBv_child(bvShape);
        int childType = hkBv_type(body.m_shape);
        hkBv_dispatcher(input)->m_getClosestPointsFuncs[childType][typeB](body, bodyB, input, collector);
    }
    hkMonitorTimer(g_hkTimerListEnd_002B0D44);
}

// Only the bounding volume is tested.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=agents use=bodyArgs
PON_FUNC(0x001986E0) void hkBvAgent::getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                     const hkCollisionInput& input,
                                                     hkCdBodyPairCollector& collector) {
    hkMonitorTimer(g_hkTimerBvAgent_002B0FA0);
    hkCdBody body;
    body.m_shape = hkBv_volume(bodyA.m_shape);
    body.m_shapeKey = bodyA.m_shapeKey;
    body.m_motion = bodyA.m_motion;
    body.m_parent = &bodyA;
    m_boundingVolumeAgent->getPenetrations(body, bodyB, input, collector);
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=bodyArgs
PON_FUNC(0x00198780) void hkBvAgent::staticGetPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                           const hkCollisionInput& input,
                                                           hkCdBodyPairCollector& collector) {
    hkMonitorTimer(g_hkTimerBvAgent_002B0FA0);
    hkCdBody body;
    body.m_shape = hkBv_volume(bodyA.m_shape);
    body.m_shapeKey = bodyA.m_shapeKey;
    body.m_motion = bodyA.m_motion;
    body.m_parent = &bodyA;
    int typeA = hkBv_type(body.m_shape);
    int typeB = hkBv_type(bodyB.m_shape);
    hkBv_dispatcher(input)->m_getPenetrationsFuncs[typeA][typeB](body, bodyB, input, collector);
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void use=bodies use=agents use=bodyArgs
PON_FUNC(0x00198840) void hkBvAgent::vf07(int bodyA_, int bodyB_, int input_) {
    const hkCdBody& bodyA = *(const hkCdBody*)bodyA_;
    const hkShape* bvShape = bodyA.m_shape;
    hkCdBody body;
    body.m_motion = bodyA.m_motion;
    body.m_parent = &bodyA;
    body.m_shapeKey = bodyA.m_shapeKey;
    body.m_shape = hkBv_volume(bvShape);
    m_boundingVolumeAgent->vf07((int)&body, bodyB_, input_);
    if (m_childAgent) {
        body.m_shapeKey = bodyA.m_shapeKey;
        body.m_shape = hkBv_child(bvShape);
        m_childAgent->vf07((int)&body, bodyB_, input_);
    }
}

// ---- the symmetric agent ------------------------------------------------------------------------
// The flipping collectors are built on the stack: compared where the call is
// made (the pair collector's bytes 5-7 are never written).
// PON_FIXTURE flip: deref=0x001986E0:3:5 deref=0x001986E0:3@8:4 deref=0x00198780:3:5 deref=0x00198780:3@8:4
// PON_FIXTURE flip: deref=0x001983E0:3:0x0C deref=0x00198580:3:0x0C
// The linear casts' flipped input and collectors.
// PON_FIXTURE flipCast: deref=0x001980A0:2:0x28 deref=0x001980A0:3:8 deref=0x001980A0:3@0x10:0x14
// PON_FIXTURE flipCast: deref=0x001980A0:4:8 deref=0x001980A0:4@0x10:0x14
// PON_FIXTURE flipCast: deref=0x00198260:2:0x28 deref=0x00198260:3:8 deref=0x00198260:3@0x10:0x14
// PON_FIXTURE flipCast: deref=0x00198260:4:8 deref=0x00198260:4@0x10:0x14

// The callee is cdecl and its argument reads are not followed by the harness, so
// the words above the four arguments (the collector on the stack, then other
// frame words) are compared too: the collector's words are kept (its byte 5-7
// unwritten), the rest masked.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=flip argmask=0x00198780:5:0xFF
// PON_TEST: argmask=0x00198780:7:0 argmask=0x00198780:8:0 argmask=0x00198780:9:0
PON_FUNC(0x001988C0) void hkSymmetricAgent<hkBvAgent>::staticGetPenetrations(const hkCdBody& bodyA,
                                                                             const hkCdBody& bodyB,
                                                                             const hkCollisionInput& input,
                                                                             hkCdBodyPairCollector& collector) {
    hkSymmetricAgentFlipBodyCollector flip(collector);
    hkBvAgent::staticGetPenetrations(bodyB, bodyA, input, flip.collector());
}

// (Masks as for 0x001988C0.)
// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=flip
// PON_TEST: argmask=0x00198580:7:0 argmask=0x00198580:8:0 argmask=0x00198580:9:0
PON_FUNC(0x00198920) void hkSymmetricAgent<hkBvAgent>::staticGetClosestPoints(const hkCdBody& bodyA,
                                                                              const hkCdBody& bodyB,
                                                                              const hkCollisionInput& input,
                                                                              hkCdPointCollector& collector) {
    hkSymmetricAgentFlipCollector flip(collector);
    hkBvAgent::staticGetClosestPoints(bodyB, bodyA, input, flip.collector());
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=flip
PON_FUNC(0x00198980) void hkSymmetricAgent<hkBvAgent>::getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                       const hkCollisionInput& input,
                                                                       hkCdBodyPairCollector& collector) {
    hkSymmetricAgentFlipBodyCollector flip(collector);
    hkBvAgent::getPenetrations(bodyB, bodyA, input, flip.collector());
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=flip
PON_FUNC(0x001989E0) void hkSymmetricAgent<hkBvAgent>::getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                        const hkCollisionInput& input,
                                                                        hkCdPointCollector& collector) {
    hkSymmetricAgentFlipCollector flip(collector);
    hkBvAgent::getClosestPoints(bodyB, bodyA, input, flip.collector());
}

// The base agent's points with their normals negated.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void seeds=128
// PON_TEST: poke=0x40300100:0x4D000000 poke=0x4D000000:0x4D100000 poke=0x4D000004:{0|1|2}
// PON_TEST: out=0x00197F00:*0x4D000004:{1|2|3|4} poke=0x4D100010:0x3F800000 poke=0x4D100044:0xBF000000
// PON_TEST: poke=0x4D100078:0x7FC00000 poke=0x4D1000A8:0x80000000
PON_FUNC(0x00198A40) void hkSymmetricAgent<hkBvAgent>::processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                        const hkCollisionInput& input,
                                                                        hkProcessCollisionOutput& result) {
    int first = result.m_contactPoints->m_size;
    hkBvAgent::processCollision(bodyB, bodyA, input, result);
    hkFlipNewContactNormalsB(result, first);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void
PON_FUNC(0x00198AA0) void hkSymmetricAgent<hkBvAgent>::vf07(int bodyA, int bodyB, int input) {
    hkBvAgent::vf07(bodyB, bodyA, input);
}

// The point collectors' deleting destructor (slot 0 of the vftables 0x002B0A44,
// 0x002B0A4C and 0x002B0F54; linker-folded): hkCdPointCollector's destructor,
// then the class operator delete of sizeof(hkCdPointCollector) in memory class
// 0x1A. Written out: the collector classes keep their destructors inline for
// their stack objects.
// PON_TEST: conv=thiscall args={0|1|0x101} ret=ptr use=mem
PON_FUNC(0x00198AC0) void* __thiscall hkCdPointCollector_deletingDestructor_00198AC0(void* collector, unsigned flags) {
    hkCdPointCollector_destructor_00186230(collector);
    if (flags & 1)
        g_hkMemory_0037B1A0->deallocateChunk(collector, 8, HK_MEMCLASS_AGENT);
    return collector;
}

// B moves along the negated path; the collectors flip the points back.
// PON_TEST: args=ptr,ptr,ptr,ptr,{0|ptr} ret=void use=flipCast
PON_FUNC(0x00198AF0) void hkSymmetricAgent<hkBvAgent>::staticLinearCast(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                        const hkCollisionInput& input,
                                                                        hkCdPointCollector& collector,
                                                                        hkCdPointCollector* startCollector) {
    const hkLinearCastCollisionInput& in = (const hkLinearCastCollisionInput&)input;
    hkLinearCastCollisionInput flipped;
    flipped.m_00[0] = in.m_00[0];
    flipped.m_00[1] = in.m_00[1];
    flipped.m_00[2] = in.m_00[2];
    flipped.m_00[3] = in.m_00[3];
    flipped.m_20 = in.m_20;
    flipped.m_24 = in.m_24;
    flipped.m_path.m_quad = hkQuadNeg(in.m_path.m_quad);
    hkSymmetricAgentFlipCastCollector flip(in.m_path, collector);
    if (startCollector) {
        hkSymmetricAgentFlipCastCollector startFlip(in.m_path, *startCollector);
        hkBvAgent::staticLinearCast(bodyB, bodyA, (const hkCollisionInput&)flipped, flip.collector(),
                                    &startFlip.collector());
    } else {
        hkBvAgent::staticLinearCast(bodyB, bodyA, (const hkCollisionInput&)flipped, flip.collector(), NULL);
    }
}

// Slot 6 of the symmetric agents of this part of the library (0x002B0DD4,
// 0x002B0E2C, 0x002B0E74, 0x002B0FC4, 0x002B1008) and of the game's
// SX2BlendAnimationJoint vftable (0x0029FA08): true through the hidden result
// (linker-folded; the base agents' slot 6 is 0x0019CD00, false).
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00198BF0) hkBool* __thiscall hkTrue_00198BF0(const void* self, hkBool* result) {
    result->m_bool = 1;
    return result;
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,{0|ptr} ret=void use=flipCast
PON_FUNC(0x00198C00) void hkSymmetricAgent<hkBvAgent>::linearCast(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                  const hkCollisionInput& input,
                                                                  hkCdPointCollector& collector,
                                                                  hkCdPointCollector* startCollector) {
    const hkLinearCastCollisionInput& in = (const hkLinearCastCollisionInput&)input;
    hkLinearCastCollisionInput flipped;
    flipped.m_00[0] = in.m_00[0];
    flipped.m_00[1] = in.m_00[1];
    flipped.m_00[2] = in.m_00[2];
    flipped.m_00[3] = in.m_00[3];
    flipped.m_20 = in.m_20;
    flipped.m_24 = in.m_24;
    flipped.m_path.m_quad = hkQuadNeg(in.m_path.m_quad);
    hkSymmetricAgentFlipCastCollector flip(in.m_path, collector);
    if (startCollector) {
        hkSymmetricAgentFlipCastCollector startFlip(in.m_path, *startCollector);
        hkBvAgent::linearCast(bodyB, bodyA, (const hkCollisionInput&)flipped, flip.collector(),
                              &startFlip.collector());
    } else {
        hkBvAgent::linearCast(bodyB, bodyA, (const hkCollisionInput&)flipped, flip.collector(), NULL);
    }
}
// 0x00198CF0 is the agents' shared deleting destructor (hkBvAgent's, linker-folded;
// memory class 0x1A, size from +4): config/generated_functions.d/hkBvAgent.tsv.

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem
PON_FUNC(0x00198D20) hkCollisionAgent* hkSymmetricAgent<hkBvAgent>::createAgent(const hkCdBody& bodyA,
                                                                                const hkCdBody& bodyB,
                                                                                const hkCollisionInput& input,
                                                                                hkContactMgr* mgr) {
    return new hkSymmetricAgent<hkBvAgent>(bodyA, bodyB, input, mgr);
}

// Any shape type against a bounding volume shape, and the reverse.
// PON_TEST: args=ptr ret=void deref=0x00197970:0:0x10
PON_FUNC(0x00198D90) void hkBvAgent::registerAgent(hkCollisionDispatcher* dispatcher) {
    hkCollisionAgentFuncs f;
    f.m_createFunc = hkSymmetricAgent<hkBvAgent>::createAgent;
    f.m_getPenetrationsFunc = hkSymmetricAgent<hkBvAgent>::staticGetPenetrations;
    f.m_getClosestPointsFunc = hkSymmetricAgent<hkBvAgent>::staticGetClosestPoints;
    f.m_linearCastFunc = hkSymmetricAgent<hkBvAgent>::staticLinearCast;
    dispatcher->registerCollisionAgent(&f, HK_SHAPE_ALL, HK_SHAPE_BV);
    f.m_createFunc = createBvAgent;
    f.m_getPenetrationsFunc = staticGetPenetrations;
    f.m_getClosestPointsFunc = staticGetClosestPoints;
    f.m_linearCastFunc = staticLinearCast;
    dispatcher->registerCollisionAgent(&f, HK_SHAPE_BV, HK_SHAPE_ALL);
}
