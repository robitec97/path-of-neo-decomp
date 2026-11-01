// hkShapeCollectionAgent.cpp - Havok library (hkcollide): the shape collection
// agent (0x00194290-0x001950DC): one child agent per child shape of a
// collection (HK_SHAPE_COLLECTION) that the input's filter lets collide with
// the other body. Timer "TtShapeCollection" (0x002B0DE0); vftables 0x002B0DF4
// and 0x002B0E14 (symmetric). See hkShapeCollectionAgent.h.
#include "havok/hkcollide/agent/hkShapeCollectionAgent.h"

extern const char g_hkTimerShapeCollection_002B0DE0[];   // "TtShapeCollection"
PON_REF(0x002B0DE0, &g_hkTimerShapeCollection_002B0DE0);

// The symmetric version's statics (another object; see the header).
PON_REF(0x00192FF0, &hkSymmetricAgent<hkShapeCollectionAgent>::staticGetPenetrations);
PON_REF(0x00193050, &hkSymmetricAgent<hkShapeCollectionAgent>::staticGetClosestPoints);
PON_REF(0x001930B0, &hkSymmetricAgent<hkShapeCollectionAgent>::staticLinearCast);

// A buffer a collection may build a child shape in.
struct __attribute__((aligned(16))) hkShapeBuffer {
    u8 m_data[256];
};

// ---- test fixtures --------------------------------------------------------------
// "mem": the memory manager is the pool allocator (real vftable).
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "timer": a monitor stream with room for the entries (or none).
// PON_FIXTURE timer: poke=0x003969DC:0x4C000000 poke=0x003969E0:{0x4C000100|0x4C000000|0x4C00000C}
// "coll": body A (0x40000100) holds the collection 0x4B000000 (stub vftable:
// child count, first / next key, child shape; real one-word functions where
// the slot takes no argument, so that the harness knows), body B (0x40100100)
// a shape 0x4B300000; children 0x4B100000 / 0x4B200000. Types per call 1 or 2.
// PON_FIXTURE coll: poke=0x40000100:0x4B000000 poke=0x40000104:{0x10002|7} poke=0x40000108:0x4B900000
// PON_FIXTURE coll: poke=0x40100100:0x4B300000 poke=0x4B300000:0x4A630000 poke=0x4A630014:0x0019A0A0
// PON_FIXTURE coll: poke=0x4B100000:0x4A630000 poke=0x4B200000:0x4A630000 poke=0x4B000000:0x4A670000
// PON_FIXTURE coll: poke=0x4A670014:0x0019A0A0 poke=0x4A670028:0x00199F40 poke=0x4A67002C:0x00199F20
// PON_FIXTURE coll: poke=0x4A670030:0x5A630030 poke=0x4A670034:0x5A630034
// PON_FIXTURE coll: stub=0x0019A0A0:{1|2}/{2|1|2}/{1|2} stub=0x00199F40:{0|1|3|2|5|9}
// PON_FIXTURE coll: stub=0x00199F20:{0x10|0xFFFFFFFF|0x20|0x10} stub=0x5A630030:{0x11|0x21}/{0xFFFFFFFF|0x22}/0xFFFFFFFF
// PON_FIXTURE coll: stub=0x5A630034:{0x4B100000|0x4B200000}
// The input (0x40200100): the dispatcher 0x4E800000 (distinct stub functions
// for the type pairs 1/2) and the filter 0x4C900000 whose slot 0 returns a
// pointer to false or true.
// PON_FIXTURE coll: poke=0x40200100:0x4E800000 poke=0x40200104:0x4C900000 poke=0x4C900000:0x4A660000
// PON_FIXTURE coll: poke=0x4A660000:0x5A660000 stub=0x5A660000:{0x4CA00004|0x4CA00000}/{0x4CA00000|0x4CA00004}/{0x4CA00004|0x4CA00004|0x4CA00000}
// PON_FIXTURE coll: poke=0x4CA00000:0 poke=0x4CA00004:1
// PON_FIXTURE coll: poke=0x4E800210:0x5A640000 poke=0x4E800214:0x5A640010 poke=0x4E800290:0x5A640020 poke=0x4E800294:0x5A640030
// PON_FIXTURE coll: poke=0x4E801210:0x5A640004 poke=0x4E801214:0x5A640014 poke=0x4E801290:0x5A640024 poke=0x4E801294:0x5A640034
// PON_FIXTURE coll: poke=0x4E802210:0x5A640008 poke=0x4E802214:0x5A640018 poke=0x4E802290:0x5A640028 poke=0x4E802294:0x5A640038
// PON_FIXTURE coll: poke=0x4E803210:0x5A64000C poke=0x4E803214:0x5A64001C poke=0x4E803290:0x5A64002C poke=0x4E803294:0x5A64003C
// "creates": the dispatcher's creation stubs (some fail); "createsOk": none fails
// (slot 7 stores the result unchecked, as the agents never fail).
// PON_FIXTURE creates: stub=0x5A640000:{0x4C200000|0}/0x4C100000 stub=0x5A640010:0x4C200000 stub=0x5A640020:{0x4C100000|0}
// PON_FIXTURE creates: stub=0x5A640030:0x4C200000
// PON_FIXTURE createsOk: stub=0x5A640000:0x4C200000 stub=0x5A640010:0x4C200000 stub=0x5A640020:0x4C100000
// PON_FIXTURE createsOk: stub=0x5A640030:0x4C200000
// "pairs": the agent under test (0x4F000100) holds 0-3 key / agent pairs at
// 0x4D200000 (or not owned), its child agents have stub vftables.
// PON_FIXTURE pairs: poke=0x4F000100:0x4A650000 poke=0x4A650000:0x5A650000 poke=0x4F000108:0x4C800000
// PON_FIXTURE pairs: poke=0x4F00010C:0x4D200000 poke=0x4F000110:{0|1|3|2} poke=0x4F000114:{4|0x80000004|3|2}
// PON_FIXTURE pairs: poke=0x4D200000:0x10 poke=0x4D200004:0x4C100000 poke=0x4D200008:0x21 poke=0x4D20000C:0x4C200000
// PON_FIXTURE pairs: poke=0x4D200010:0x22 poke=0x4D200014:0x4C100000
// PON_FIXTURE pairs: poke=0x4C100000:0x4A620000 poke=0x4C200000:0x4A620000
// PON_FIXTURE pairs: poke=0x4A620004:0x5A620004 poke=0x4A620008:0x5A620008 poke=0x4A62000C:0x5A62000C
// PON_FIXTURE pairs: poke=0x4A620010:0x5A620010 poke=0x4A620014:0x5A620014 poke=0x4A62001C:0x5A62001C
// "bodyArgs": the body built on the stack and passed on.
// PON_FIXTURE bodyArgs: deref=0x5A620004:0:16 deref=0x5A620008:0:16 deref=0x5A62000C:0:16 deref=0x5A620010:0:16 deref=0x5A62001C:0:16
// PON_FIXTURE bodyArgs: deref=0x5A640000:0:16 deref=0x5A640004:0:16 deref=0x5A640008:0:16 deref=0x5A64000C:0:16 deref=0x5A640010:0:16
// PON_FIXTURE bodyArgs: deref=0x5A640014:0:16 deref=0x5A640018:0:16 deref=0x5A64001C:0:16 deref=0x5A640020:0:16 deref=0x5A640024:0:16
// PON_FIXTURE bodyArgs: deref=0x5A640028:0:16 deref=0x5A64002C:0:16 deref=0x5A640030:0:16 deref=0x5A640034:0:16 deref=0x5A640038:0:16
// PON_FIXTURE bodyArgs: deref=0x5A64003C:0:16
// "earlyOut": the pair collector (0x40300100) asks to stop after some pairs.
// PON_FIXTURE earlyOut: poke=0x40300104:0 out=0x5A620004:3@4:{0|0|1} out=0x5A640004:3@4:{0|0|1}
// PON_FIXTURE earlyOut: out=0x5A640014:3@4:{0|1} out=0x5A640024:3@4:{1|0} out=0x5A640034:3@4:0

// ---- the agent ---------------------------------------------------------------------------------
// Slot 5: cleans up the child agents and deletes this one.
// PON_TEST: conv=thiscall ret=void use=pairs
PON_FUNC(0x00194290) void hkShapeCollectionAgent::cleanup() {
    for (int i = 0; i < m_agents.m_size; i++)
        m_agents.m_data[i].m_agent->cleanup();
    delete this;
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=timer use=coll use=pairs use=bodyArgs seeds=96
PON_FUNC(0x001942C0) void hkShapeCollectionAgent::processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                   const hkCollisionInput& input,
                                                                   hkProcessCollisionOutput& result) {
    hkMonitorTimer(g_hkTimerShapeCollection_002B0DE0);
    hkShapeCollectionAgentView* collection = hkCollectionOf(bodyA.m_shape);
    hkShapeKeyAgentPair* pair = m_agents.m_data;
    hkShapeBuffer buffer;
    hkCdBody body;
    body.m_parent = &bodyA;
    body.m_motion = bodyA.m_motion;
    for (int i = m_agents.m_size - 1; i >= 0; i--, pair++) {
        u32 key = pair->m_key;
        body.m_shape = collection->getChildShape(key, &buffer);
        body.m_shapeKey = key;
        pair->m_agent->processCollision(body, bodyB, input, result);
    }
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=timer use=coll use=pairs use=bodyArgs seeds=96
PON_FUNC(0x001943A0) void hkShapeCollectionAgent::getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                   const hkCollisionInput& input,
                                                                   hkCdPointCollector& collector) {
    hkMonitorTimer(g_hkTimerShapeCollection_002B0DE0);
    hkShapeCollectionAgentView* collection = hkCollectionOf(bodyA.m_shape);
    hkShapeKeyAgentPair* pair = m_agents.m_data;
    hkShapeBuffer buffer;
    hkCdBody body;
    body.m_parent = &bodyA;
    body.m_motion = bodyA.m_motion;
    for (int i = m_agents.m_size - 1; i >= 0; i--, pair++) {
        u32 key = pair->m_key;
        body.m_shape = collection->getChildShape(key, &buffer);
        body.m_shapeKey = key;
        pair->m_agent->getClosestPoints(body, bodyB, input, collector);
    }
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// Every child the filter accepts, through the dispatcher's tables (B's type
// is asked once, first).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=timer use=coll use=bodyArgs seeds=96
PON_FUNC(0x00194480) void hkShapeCollectionAgent::staticGetClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                         const hkCollisionInput& input,
                                                                         hkCdPointCollector& collector) {
    hkMonitorTimer(g_hkTimerShapeCollection_002B0DE0);
    hkCdBody body;
    body.m_motion = bodyA.m_motion;
    body.m_parent = &bodyA;
    hkShapeCollectionAgentView* collection = hkCollectionOf(bodyA.m_shape);
    int typeB = hkShapeTypeOf(bodyB.m_shape);
    hkShapeBuffer buffer;
    for (u32 key = collection->getFirstKey(); key != 0xFFFFFFFF; key = collection->getNextKey(key)) {
        hkBool enabled;
        if (hkInputFilter(input)->isCollisionEnabled(&enabled, input, bodyB, bodyA, collection, key)->m_bool) {
            const hkShape* child = collection->getChildShape(key, &buffer);
            body.m_shape = child;
            body.m_shapeKey = key;
            int typeA = hkShapeTypeOf(child);
            hkInputDispatcher(input)->m_getClosestPointsFuncs[typeA][typeB](body, bodyB, input, collector);
        }
    }
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,{0|ptr} ret=void use=timer use=coll use=pairs use=bodyArgs seeds=96
PON_FUNC(0x00194590) void hkShapeCollectionAgent::linearCast(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                             const hkCollisionInput& input,
                                                             hkCdPointCollector& collector,
                                                             hkCdPointCollector* startCollector) {
    hkMonitorTimer(g_hkTimerShapeCollection_002B0DE0);
    hkShapeCollectionAgentView* collection = hkCollectionOf(bodyA.m_shape);
    hkShapeKeyAgentPair* pair = m_agents.m_data;
    hkShapeBuffer buffer;
    hkCdBody body;
    body.m_parent = &bodyA;
    body.m_motion = bodyA.m_motion;
    // (The original never advances to the next pair: the first pair's agent
    // casts once per pair.)
    for (int i = m_agents.m_size - 1; i >= 0; i--) {
        u32 key = pair->m_key;
        body.m_shape = collection->getChildShape(key, &buffer);
        body.m_shapeKey = key;
        pair->m_agent->linearCast(body, bodyB, input, collector, startCollector);
    }
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// PON_TEST: args=ptr,ptr,ptr,ptr,{0|ptr} ret=void use=timer use=coll use=bodyArgs seeds=96
PON_FUNC(0x00194660) void hkShapeCollectionAgent::staticLinearCast(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                   const hkCollisionInput& input,
                                                                   hkCdPointCollector& collector,
                                                                   hkCdPointCollector* startCollector) {
    hkMonitorTimer(g_hkTimerShapeCollection_002B0DE0);
    hkCdBody body;
    body.m_motion = bodyA.m_motion;
    body.m_parent = &bodyA;
    hkShapeCollectionAgentView* collection = hkCollectionOf(bodyA.m_shape);
    int typeB = hkShapeTypeOf(bodyB.m_shape);
    hkShapeBuffer buffer;
    for (u32 key = collection->getFirstKey(); key != 0xFFFFFFFF; key = collection->getNextKey(key)) {
        hkBool enabled;
        if (hkInputFilter(input)->isCollisionEnabled(&enabled, input, bodyB, bodyA, collection, key)->m_bool) {
            const hkShape* child = collection->getChildShape(key, &buffer);
            body.m_shape = child;
            body.m_shapeKey = key;
            int typeA = hkShapeTypeOf(child);
            hkInputDispatcher(input)->m_linearCastFuncs[typeA][typeB](body, bodyB, input, collector, startCollector);
        }
    }
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// Stops once the collector asks for an early out.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=timer use=coll use=pairs use=bodyArgs use=earlyOut seeds=96
PON_FUNC(0x00194770) void hkShapeCollectionAgent::getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                  const hkCollisionInput& input,
                                                                  hkCdBodyPairCollector& collector) {
    hkMonitorTimer(g_hkTimerShapeCollection_002B0DE0);
    hkShapeCollectionAgentView* collection = hkCollectionOf(bodyA.m_shape);
    hkShapeKeyAgentPair* pair = m_agents.m_data;
    hkShapeBuffer buffer;
    hkCdBody body;
    body.m_parent = &bodyA;
    body.m_motion = bodyA.m_motion;
    for (int i = m_agents.m_size - 1; i >= 0; i--, pair++) {
        u32 key = pair->m_key;
        body.m_shape = collection->getChildShape(key, &buffer);
        body.m_shapeKey = key;
        pair->m_agent->getPenetrations(body, bodyB, input, collector);
        if (collector.m_earlyOut.m_bool)
            break;
    }
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=timer use=coll use=bodyArgs use=earlyOut seeds=96
PON_FUNC(0x00194840) void hkShapeCollectionAgent::staticGetPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                        const hkCollisionInput& input,
                                                                        hkCdBodyPairCollector& collector) {
    hkMonitorTimer(g_hkTimerShapeCollection_002B0DE0);
    hkCdBody body;
    body.m_motion = bodyA.m_motion;
    body.m_parent = &bodyA;
    hkShapeCollectionAgentView* collection = hkCollectionOf(bodyA.m_shape);
    int typeB = hkShapeTypeOf(bodyB.m_shape);
    hkShapeBuffer buffer;
    for (u32 key = collection->getFirstKey(); key != 0xFFFFFFFF; key = collection->getNextKey(key)) {
        hkBool enabled;
        if (hkInputFilter(input)->isCollisionEnabled(&enabled, input, bodyB, bodyA, collection, key)->m_bool) {
            const hkShape* child = collection->getChildShape(key, &buffer);
            body.m_shape = child;
            body.m_shapeKey = key;
            int typeA = hkShapeTypeOf(child);
            hkInputDispatcher(input)->m_getPenetrationsFuncs[typeA][typeB](body, bodyB, input, collector);
            if (collector.m_earlyOut.m_bool)
                break;
        }
    }
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// Slot 7: the filter is asked again for every child; an agent is made for a
// newly accepted child, told about the change otherwise, and removed (cleaned
// up, the last pair moved into its place) for a refused one.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void use=coll use=createsOk use=pairs use=bodyArgs seeds=128
PON_FUNC(0x00194950) void hkShapeCollectionAgent::vf07(int bodyA_, int bodyB_, int input_) {
    const hkCdBody& bodyA = *(const hkCdBody*)bodyA_;
    const hkCdBody& bodyB = *(const hkCdBody*)bodyB_;
    const hkCollisionInput& input = *(const hkCollisionInput*)input_;
    hkCdBody body;
    body.m_motion = bodyA.m_motion;
    body.m_parent = &bodyA;
    hkShapeCollectionAgentView* collection = hkCollectionOf(bodyA.m_shape);
    int n = collection->getNumChildShapes();
    u32 key = collection->getFirstKey();
    hkShapeBuffer buffer;
    for (int count = n; count > 0; count--) {
        body.m_shape = collection->getChildShape(key, &buffer);
        body.m_shapeKey = key;
        int index;
        for (index = 0; index < m_agents.m_size; index++) {
            if (m_agents.m_data[index].m_key == key)
                break;
        }
        if (index == m_agents.m_size)
            index = -1;
        hkBool enabled;
        if (hkInputFilter(input)->isCollisionEnabled(&enabled, input, bodyB, bodyA, collection, key)->m_bool) {
            if (index == -1) {
                if (m_agents.m_size == (m_agents.m_capacityAndFlags & 0x7FFFFFFF))
                    hkArrayUtil::reserveMore(&m_agents, sizeof(hkShapeKeyAgentPair));
                m_agents.m_data[m_agents.m_size++].m_key = key;
                hkContactMgr* mgr = m_contactMgr;
                hkCollisionDispatcher* dispatcher = hkInputDispatcher(input);
                int typeA = hkShapeTypeOf(body.m_shape);
                int typeB = hkShapeTypeOf(bodyB.m_shape);
                hkShapeKeyAgentPair& pair = m_agents.m_data[m_agents.m_size - 1];
                pair.m_agent = dispatcher->m_createFuncs[typeA][typeB](body, bodyB, input, mgr);
            } else {
                m_agents.m_data[index].m_agent->vf07((int)&body, bodyB_, input_);
            }
        } else if (index != -1) {
            m_agents.m_data[index].m_agent->cleanup();
            int last = --m_agents.m_size;
            m_agents.m_data[index] = m_agents.m_data[last];
        }
        key = collection->getNextKey(key);
    }
}

// An agent for every child the filter accepts (the agent array grows to
// the child count first).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=ptr use=coll use=creates use=bodyArgs seeds=128
PON_FUNC(0x00194B00) hkShapeCollectionAgent::hkShapeCollectionAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                    const hkCollisionInput& input,
                                                                    hkContactMgr* mgr) {
    m_contactMgr = mgr;
    m_agents.m_data = m_storage;
    m_agents.m_size = 0;
    m_agents.m_capacityAndFlags = 0x80000004;
    hkCdBody body;
    body.m_motion = bodyA.m_motion;
    body.m_parent = &bodyA;
    hkShapeCollectionAgentView* collection = hkCollectionOf(bodyA.m_shape);
    int n = collection->getNumChildShapes();
    int capacity = m_agents.m_capacityAndFlags & 0x7FFFFFFF;
    if (capacity < n) {
        int doubled = capacity + capacity;
        hkArrayUtil::reserve(&m_agents, n < doubled ? doubled : n, sizeof(hkShapeKeyAgentPair));
    }
    u32 key = collection->getFirstKey();
    hkShapeBuffer buffer;
    for (int count = n; count > 0; count--) {
        body.m_shape = collection->getChildShape(key, &buffer);
        body.m_shapeKey = key;
        hkBool enabled;
        if (hkInputFilter(input)->isCollisionEnabled(&enabled, input, bodyB, bodyA, collection, key)->m_bool) {
            hkCollisionDispatcher* dispatcher = hkInputDispatcher(input);
            int typeA = hkShapeTypeOf(body.m_shape);
            int typeB = hkShapeTypeOf(bodyB.m_shape);
            hkCollisionAgent* agent = dispatcher->m_createFuncs[typeA][typeB](body, bodyB, input, mgr);
            if (agent) {
                if (m_agents.m_size == (m_agents.m_capacityAndFlags & 0x7FFFFFFF))
                    hkArrayUtil::reserveMore(&m_agents, sizeof(hkShapeKeyAgentPair));
                hkShapeKeyAgentPair& pair = m_agents.m_data[m_agents.m_size++];
                pair.m_agent = agent;
                pair.m_key = key;
            }
        }
        key = collection->getNextKey(key);
    }
}

// Frees the pairs' storage when owned.
// PON_TEST: conv=thiscall ret=void use=mem use=pairs
PON_FUNC(0x00194CA0) hkShapeCollectionAgent::~hkShapeCollectionAgent() {
    if ((s32)m_agents.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(m_agents.m_data,
                                             (m_agents.m_capacityAndFlags & 0x7FFFFFFF) * sizeof(hkShapeKeyAgentPair),
                                             HK_MEMCLASS_ARRAY);
}

// ---- the symmetric agent ------------------------------------------------------------------------
// The flipping collectors and inputs are built on the stack: compared where the
// call is made (the pair collector's bytes 5-7 are never written).
// PON_FIXTURE flip: deref=0x00194770:3:5 deref=0x00194770:3@8:4 deref=0x001943A0:3:0x0C
// PON_FIXTURE flip: deref=0x00194590:2:0x28 deref=0x00194590:3:8 deref=0x00194590:3@0x10:0x14
// PON_FIXTURE flip: deref=0x00194590:4:8 deref=0x00194590:4@0x10:0x14

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=flip
PON_FUNC(0x00194D00) void hkSymmetricAgent<hkShapeCollectionAgent>::getPenetrations(const hkCdBody& bodyA,
                                                                                    const hkCdBody& bodyB,
                                                                                    const hkCollisionInput& input,
                                                                                    hkCdBodyPairCollector& collector) {
    hkSymmetricAgentFlipBodyCollector flip(collector);
    hkShapeCollectionAgent::getPenetrations(bodyB, bodyA, input, flip.collector());
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=flip
PON_FUNC(0x00194D60) void hkSymmetricAgent<hkShapeCollectionAgent>::getClosestPoints(const hkCdBody& bodyA,
                                                                                     const hkCdBody& bodyB,
                                                                                     const hkCollisionInput& input,
                                                                                     hkCdPointCollector& collector) {
    hkSymmetricAgentFlipCollector flip(collector);
    hkShapeCollectionAgent::getClosestPoints(bodyB, bodyA, input, flip.collector());
}

// The base agent's points with their normals negated.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void seeds=128
// PON_TEST: poke=0x40300100:0x4D000000 poke=0x4D000000:0x4D100000 poke=0x4D000004:{0|1|2}
// PON_TEST: out=0x001942C0:*0x4D000004:{1|2|3|4} poke=0x4D100010:0x3F800000 poke=0x4D100044:0xBF000000
// PON_TEST: poke=0x4D100078:0x7FC00000 poke=0x4D1000A8:0x80000000
PON_FUNC(0x00194DC0) void hkSymmetricAgent<hkShapeCollectionAgent>::processCollision(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkProcessCollisionOutput& result) {
    int first = result.m_contactPoints->m_size;
    hkShapeCollectionAgent::processCollision(bodyB, bodyA, input, result);
    hkFlipNewContactNormalsB(result, first);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void
PON_FUNC(0x00194E20) void hkSymmetricAgent<hkShapeCollectionAgent>::vf07(int bodyA, int bodyB, int input) {
    hkShapeCollectionAgent::vf07(bodyB, bodyA, input);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem
PON_FUNC(0x00194E40) hkCollisionAgent* hkShapeCollectionAgent::createAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                           const hkCollisionInput& input,
                                                                           hkContactMgr* mgr) {
    return new hkShapeCollectionAgent(bodyA, bodyB, input, mgr);
}
// 0x00194EA0 is the deleting destructor (memory class 0x1A, size from +4):
// config/generated_functions.d/hkShapeCollectionAgent.tsv.

// B moves along the negated path; the collectors flip the points back.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,{0|ptr} ret=void use=flip
PON_FUNC(0x00194ED0) void hkSymmetricAgent<hkShapeCollectionAgent>::linearCast(const hkCdBody& bodyA,
                                                                               const hkCdBody& bodyB,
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
        hkShapeCollectionAgent::linearCast(bodyB, bodyA, (const hkCollisionInput&)flipped, flip.collector(),
                                           &startFlip.collector());
    } else {
        hkShapeCollectionAgent::linearCast(bodyB, bodyA, (const hkCollisionInput&)flipped, flip.collector(), NULL);
    }
}
// 0x00194FC0 is the symmetric agent's deleting destructor:
// config/generated_functions.d/hkShapeCollectionAgent.tsv.

// The symmetric agent's destructor: the base's (a jump in the original).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00194FF0) hkSymmetricAgent<hkShapeCollectionAgent>::~hkSymmetricAgent() {}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem
PON_FUNC(0x00195000) hkCollisionAgent* hkSymmetricAgent<hkShapeCollectionAgent>::createAgent(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkContactMgr* mgr) {
    return new hkSymmetricAgent<hkShapeCollectionAgent>(bodyA, bodyB, input, mgr);
}

// Any shape against a shape collection, and the reverse.
// PON_TEST: args=ptr ret=void deref=0x00197970:0:0x10
PON_FUNC(0x00195070) void hkShapeCollectionAgent::registerAgent(hkCollisionDispatcher* dispatcher) {
    hkCollisionAgentFuncs f;
    f.m_createFunc = hkSymmetricAgent<hkShapeCollectionAgent>::createAgent;
    f.m_getPenetrationsFunc = hkSymmetricAgent<hkShapeCollectionAgent>::staticGetPenetrations;
    f.m_getClosestPointsFunc = hkSymmetricAgent<hkShapeCollectionAgent>::staticGetClosestPoints;
    f.m_linearCastFunc = hkSymmetricAgent<hkShapeCollectionAgent>::staticLinearCast;
    dispatcher->registerCollisionAgent(&f, HK_SHAPE_ALL, HK_SHAPE_COLLECTION);
    f.m_createFunc = createAgent;
    f.m_getPenetrationsFunc = staticGetPenetrations;
    f.m_getClosestPointsFunc = staticGetClosestPoints;
    f.m_linearCastFunc = staticLinearCast;
    dispatcher->registerCollisionAgent(&f, HK_SHAPE_COLLECTION, HK_SHAPE_ALL);
}
