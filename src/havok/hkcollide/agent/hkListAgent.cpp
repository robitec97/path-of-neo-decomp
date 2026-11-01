// hkListAgent.cpp - Havok library (hkcollide): the list agent and its
// symmetric version (0x00192CE0-0x0019375C): one child agent per child shape
// of a list shape (shape type 10, HK_SHAPE_LIST; the children are read from
// the list's array at +0x0C, 8 bytes each), registered for (10, any) and
// (any, 10). The static functions it registers are the shape-collection
// agent's (0x00194840 / 0x00194480 / 0x00194660, another file). vftables
// 0x002B0D58 and 0x002B0D78 (hkSymmetricAgent). Child agents come from the
// dispatcher's creation table when the input's shape-collection filter lets a
// child collide; the others get the null agent (0x0019CD10). Names are
// hypotheses (the class after Havok's "hkListShape").
#include "havok/hkcollide/agent/hkAgentLibB.h"

// The out-of-line hkCdBodyPairCollector::getEarlyOut (the byte at +4; called by
// the bounding-volume agent, 0x00196C99 / 0x00196FFE).
class hkCdBodyPairCollectorB {
public:
    hkBool getEarlyOut() const;
    void* m_vtable;
    hkBool m_earlyOut;   // 0x04
};

// The null agent (0x0019CD10, another file): a static agent that does nothing.
hkCollisionAgent* hkNullAgent_getNullAgent_0019CD10();
PON_REF(0x0019CD10, &hkNullAgent_getNullAgent_0019CD10);

// The shape-collection agent's static functions (another file, cdecl).
void hkShapeCollectionAgent_staticGetPenetrations_00194840(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                           const hkCollisionInput& input,
                                                           hkCdBodyPairCollector& collector);
void hkShapeCollectionAgent_staticGetClosestPoints_00194480(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                            const hkCollisionInput& input,
                                                            hkCdPointCollector& collector);
void hkShapeCollectionAgent_staticLinearCast_00194660(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                      const hkCollisionInput& input, hkCdPointCollector& collector,
                                                      hkCdPointCollector* startCollector);
PON_REF(0x00194840, &hkShapeCollectionAgent_staticGetPenetrations_00194840);
PON_REF(0x00194480, &hkShapeCollectionAgent_staticGetClosestPoints_00194480);
PON_REF(0x00194660, &hkShapeCollectionAgent_staticLinearCast_00194660);

// The list shape as the agent reads it: slot 10 the number of children, +0x0C
// the children (shape, filter info).
struct hkListShapeChildB {
    const hkShape* m_shape;
    u32 m_04;
};
class hkListShapeB {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual int getType();                 // slot 5
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual int getNumChildShapes();       // slot 10 (+0x28)
    u8 m_04[0x0C - 0x04];
    hkListShapeChildB* m_children;         // 0x0C
};

// The shape-collection filter (hkCollisionInput+4): slot 0 decides whether a
// child of a collection collides (hkBool through the hidden pointer).
class hkShapeCollectionFilterB {
public:
    virtual hkBool* isCollisionEnabled(hkBool* result, const hkCollisionInput& input, const hkCdBody& bodyB,
                                       const hkCdBody& collectionBody, const hkListShapeB& collection, u32 key);
};
// A child agent for `child` against bodyB from the dispatcher's table.
static inline hkCollisionAgent* hkList_createChildAgent(const hkCdBody& child, const hkCdBody& bodyB,
                                                        const hkCollisionInput& input, hkContactMgr* mgr) {
    hkCollisionDispatcherB* dispatcher = ((const hkCollisionInputB&)input).m_dispatcher;
    int typeA = const_cast<hkShape*>(child.m_shape)->getType();
    int typeB = const_cast<hkShape*>(bodyB.m_shape)->getType();
    return dispatcher->m_createFuncs[typeA][typeB](child, bodyB, input, mgr);
}

class hkListAgent : public hkCollisionAgent {
public:
    hkListAgent(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkContactMgr* mgr);
    ~hkListAgent();
    static hkCollisionAgent* createListAAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                              const hkCollisionInput& input, hkContactMgr* mgr);
    static hkCollisionAgent* createListBAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                              const hkCollisionInput& input, hkContactMgr* mgr);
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
    // Slot 7: re-applies the shape-collection filter; the arguments are
    // (const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput&)
    // (hkcollide.h declares the slot with words).
    void vf07(int bodyA, int bodyB, int input) override;

    // hkInplaceArray<hkCollisionAgent*, 4>: storage not owned (bit 31) while
    // it is the inline buffer.
    hkCollisionAgent** m_agents;           // 0x0C
    int m_numAgents;                       // 0x10
    int m_capacityAndFlags;                // 0x14
    hkCollisionAgent* m_storage[4];        // 0x18
};
PON_OFFSET(hkListAgent, m_agents, 0x0C);
PON_SIZE(hkListAgent, 0x28);

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "agents": three child agents at 0x4C100000.. with stub vftables (slots 1-5, 7).
// PON_FIXTURE agents: poke=0x4F00010C:0x4C000000 poke=0x4F000110:{0|1|3}
// PON_FIXTURE agents: poke=0x4C000000:0x4C100000 poke=0x4C000004:0x4C200000 poke=0x4C000008:0x4C300000
// PON_FIXTURE agents: poke=0x4C100000:0x4A700000 poke=0x4C200000:0x4A700000 poke=0x4C300000:0x4A700000
// PON_FIXTURE agents: poke=0x4A700004:0x5A720004 poke=0x4A700008:0x5A720008 poke=0x4A70000C:0x5A72000C
// PON_FIXTURE agents: poke=0x4A700010:0x5A720010 poke=0x4A700014:0x5A720014 poke=0x4A70001C:0x5A72001C
// "list": body A's shape is a list (0x4B000000) with children at 0x4B100000
// (shapes 0x4B200000..); body A's motion. The shapes' slots are real
// argument-free functions (0x001828B0 for the list's slot 10, 0x0019A0A0, a
// getType, for slot 5), stubbed with the counts and types.
// PON_FIXTURE list: poke=0x40000100:0x4B000000 poke=0x40000108:0x4B800000 poke=0x4B00000C:0x4B100000
// PON_FIXTURE list: poke=0x4B100000:0x4B200000 poke=0x4B100008:0x4B210000 poke=0x4B100010:0x4B220000
// PON_FIXTURE list: poke=0x4B100018:0x4B230000 poke=0x4B100020:0x4B240000 poke=0x4B100028:0x4B250000
// PON_FIXTURE list: poke=0x4B100030:0x4B260000 poke=0x4B100038:0x4B270000 poke=0x4B100040:0x4B280000
// PON_FIXTURE list: poke=0x4B200000:0x4A600000 poke=0x4B210000:0x4A600000 poke=0x4B220000:0x4A600000
// PON_FIXTURE list: poke=0x4B230000:0x4A600000 poke=0x4B240000:0x4A600000 poke=0x4B250000:0x4A600000
// PON_FIXTURE list: poke=0x4B260000:0x4A600000 poke=0x4B270000:0x4A600000 poke=0x4B280000:0x4A600000
// PON_FIXTURE list: poke=0x4B000000:0x4A710000 poke=0x4A710028:0x001828B0 stub=0x001828B0:{0|1|3|5|9}
// PON_FIXTURE list: poke=0x40100100:0x4B300000 poke=0x4B300000:0x4A600000
// PON_FIXTURE list: poke=0x4A600014:0x0019A0A0 stub=0x0019A0A0:{1|4|5}
// The null agent is the real one (0x0037B3D8), so that the agents the
// fixtures set to it compare equal.
// PON_FIXTURE list: execute=0x0019CD10
// "filter": the input's dispatcher (0x4B400000) with creation functions for
// the type pairs the stubs return ([a][b] at +0x18C), and the filter (its stub
// returns pointers to a 0 and a 1 byte).
// PON_FIXTURE filter: poke=0x40200100:0x4B400000 poke=0x40200104:0x4B600000 poke=0x4B600000:0x4A720000
// PON_FIXTURE filter: poke=0x4A720000:0x5A720000 stub=0x5A720000:{0x4B500000|0x4B500004}
// PON_FIXTURE filter: poke=0x4B500000:0 poke=0x4B500004:1
// PON_FIXTURE filter: poke=0x4B400210:0x5A730000 poke=0x4B40021C:0x5A730004 poke=0x4B400220:0x5A730008
// PON_FIXTURE filter: poke=0x4B400390:0x5A73000C poke=0x4B40039C:0x5A730010 poke=0x4B4003A0:0x5A730000
// PON_FIXTURE filter: poke=0x4B400410:0x5A730004 poke=0x4B40041C:0x5A730008 poke=0x4B400420:0x5A73000C
// PON_FIXTURE collector: poke=0x40300100:0x4A510000 poke=0x4A510004:0x5A510004
// PON_FIXTURE pairs: poke=0x40300100:0x4A520000 poke=0x4A520004:0x5A520004 poke=0x40300104:{0|1|0x100}

// The child body (shape and key of child i, A's motion, A as the parent) at
// each child call.
// PON_FIXTURE child: deref=0x5A720004:0:0x10 deref=0x5A720008:0:0x10 deref=0x5A72000C:0:0x10
// PON_FIXTURE child: deref=0x5A720010:0:0x10 deref=0x5A72001C:0:0x10

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000104:{0|1|0x28|0x100}
PON_FUNC(0x00192CE0) hkBool hkCdBodyPairCollectorB::getEarlyOut() const {
    return m_earlyOut;
}

// Slot 5: every child agent's cleanup, then the agent is deleted.
// PON_TEST: conv=thiscall ret=void use=agents poke=0x4F000100:0x4A540000 poke=0x4A540000:0x5A540000
PON_FUNC(0x00192CF0) void hkListAgent::cleanup() {
    for (int i = 0; i < m_numAgents; i++)
        m_agents[i]->cleanup();
    delete this;
}

// Slot 4: each child against B.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=agents use=list use=child
PON_FUNC(0x00192D20) void hkListAgent::processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                        const hkCollisionInput& input,
                                                        hkProcessCollisionOutput& result) {
    const hkListShapeB* list = (const hkListShapeB*)bodyA.m_shape;
    hkCdBody child;
    child.m_motion = bodyA.m_motion;
    child.m_parent = &bodyA;
    hkCollisionAgent** agent = m_agents;
    int n = m_numAgents;
    for (int i = 0; i < n; i++) {
        child.m_shape = list->m_children[i].m_shape;
        child.m_shapeKey = i;
        agent[i]->processCollision(child, bodyB, input, result);
    }
}

// Slot 2.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=agents use=list use=child
PON_FUNC(0x00192D80) void hkListAgent::getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                        const hkCollisionInput& input,
                                                        hkCdPointCollector& collector) {
    const hkListShapeB* list = (const hkListShapeB*)bodyA.m_shape;
    hkCdBody child;
    child.m_motion = bodyA.m_motion;
    child.m_parent = &bodyA;
    hkCollisionAgent** agent = m_agents;
    int n = m_numAgents;
    for (int i = 0; i < n; i++) {
        child.m_shape = list->m_children[i].m_shape;
        child.m_shapeKey = i;
        agent[i]->getClosestPoints(child, bodyB, input, collector);
    }
}

// Slot 3.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,ptr ret=void use=agents use=list use=child
PON_FUNC(0x00192DE0) void hkListAgent::linearCast(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                  const hkCollisionInput& input, hkCdPointCollector& collector,
                                                  hkCdPointCollector* startCollector) {
    const hkListShapeB* list = (const hkListShapeB*)bodyA.m_shape;
    hkCdBody child;
    child.m_motion = bodyA.m_motion;
    child.m_parent = &bodyA;
    hkCollisionAgent** agent = m_agents;
    int n = m_numAgents;
    for (int i = 0; i < n; i++) {
        child.m_shape = list->m_children[i].m_shape;
        child.m_shapeKey = i;
        agent[i]->linearCast(child, bodyB, input, collector, startCollector);
    }
}

// Slot 1: stops when the collector asks for an early out.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=agents use=list use=child use=pairs
PON_FUNC(0x00192E50) void hkListAgent::getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                       const hkCollisionInput& input,
                                                       hkCdBodyPairCollector& collector) {
    const hkListShapeB* list = (const hkListShapeB*)bodyA.m_shape;
    hkCdBody child;
    child.m_motion = bodyA.m_motion;
    child.m_parent = &bodyA;
    for (int i = 0; i < m_numAgents; i++) {
        child.m_shape = list->m_children[i].m_shape;
        child.m_shapeKey = i;
        m_agents[i]->getPenetrations(child, bodyB, input, collector);
        if (collector.m_earlyOut.m_bool)
            break;
    }
}

// Slot 7: children the filter now rejects lose their agents (cleanup, null
// agent); accepted children without one get a new agent, the others pass
// the update on.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void use=agents use=list use=filter
// PON_TEST: poke=0x4C000004:{0x4C200000|0x0037B3D8} poke=0x4C000000:{0x4C100000|0x0037B3D8}
// PON_TEST: deref=0x5A730000:0:0x10 deref=0x5A730004:0:0x10 deref=0x5A730008:0:0x10 deref=0x5A72001C:0:0x10
PON_FUNC(0x00192EC0) void hkListAgent::vf07(int bodyAWord, int bodyBWord, int inputWord) {
    const hkCdBody& bodyA = *(const hkCdBody*)bodyAWord;
    const hkCdBody& bodyB = *(const hkCdBody*)bodyBWord;
    const hkCollisionInput& input = *(const hkCollisionInput*)inputWord;
    const hkListShapeB* list = (const hkListShapeB*)bodyA.m_shape;
    hkCdBody child;
    child.m_motion = bodyA.m_motion;
    child.m_parent = &bodyA;
    hkContactMgr* mgr = m_contactMgr;
    for (int i = 0; i < m_numAgents; i++) {
        child.m_shape = list->m_children[i].m_shape;
        child.m_shapeKey = i;
        hkBool enabled;
        if (((const hkCollisionInputB&)input).m_filter->isCollisionEnabled(&enabled, input, bodyB, bodyA, *list, i)->m_bool) {
            hkCollisionAgent* agent = m_agents[i];
            if (agent == hkNullAgent_getNullAgent_0019CD10())
                m_agents[i] = hkList_createChildAgent(child, bodyB, input, mgr);
            else
                agent->vf07((int)&child, (int)&bodyB, (int)&input);
        } else {
            hkCollisionAgent* agent = m_agents[i];
            if (agent != hkNullAgent_getNullAgent_0019CD10()) {
                agent->cleanup();
                m_agents[i] = hkNullAgent_getNullAgent_0019CD10();
            }
        }
    }
}

// The children's agents, created as in slot 7 (an accepted child gets an
// agent from the dispatcher's table, the others the null agent).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=ptr use=list use=filter use=mem
// PON_TEST: deref=0x5A730000:0:0x10 deref=0x5A730004:0:0x10 deref=0x5A730008:0:0x10
PON_FUNC(0x001931B0) hkListAgent::hkListAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                              const hkCollisionInput& input, hkContactMgr* mgr) {
    m_contactMgr = mgr;
    m_agents = m_storage;
    m_numAgents = 0;
    m_capacityAndFlags = 0x80000004;
    const hkListShapeB* list = (const hkListShapeB*)bodyA.m_shape;
    hkCdBody child;
    child.m_motion = bodyA.m_motion;
    child.m_parent = &bodyA;
    int n = const_cast<hkListShapeB*>(list)->getNumChildShapes();
    int capacity = m_capacityAndFlags & 0x7FFFFFFF;
    if (capacity < n) {
        capacity *= 2;
        hkArrayUtil::reserve(&m_agents, n < capacity ? capacity : n, sizeof(hkCollisionAgent*));
    }
    m_numAgents = n;
    for (int i = 0; i < m_numAgents; i++) {
        child.m_shape = list->m_children[i].m_shape;
        child.m_shapeKey = i;
        hkBool enabled;
        if (((const hkCollisionInputB&)input).m_filter->isCollisionEnabled(&enabled, input, bodyB, bodyA, *list, i)->m_bool)
            m_agents[i] = hkList_createChildAgent(child, bodyB, input, mgr);
        else
            m_agents[i] = hkNullAgent_getNullAgent_0019CD10();
    }
}

// Frees a heap buffer (the inline one is not owned).
// PON_TEST: conv=thiscall ret=void use=mem poke=0x4F00010C:0x4C000000 poke=0x4F000114:{0x80000004|8|0x10|0}
PON_FUNC(0x00193320) hkListAgent::~hkListAgent() {
    if (m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(m_agents, (m_capacityAndFlags & 0x7FFFFFFF) * sizeof(hkCollisionAgent*),
                                             HK_MEMCLASS_ARRAY);
}

// ---- the symmetric agent (any-list) ----------------------------------------------------------
// PON_FIXTURE flipPairs: deref=0x00192E50:3:5 deref=0x00192E50:3@8:4
// PON_FIXTURE flipPoints: deref=0x00192D80:3:0x0C

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=flipPairs
template <> PON_FUNC(0x00193380) void hkSymmetricAgent<hkListAgent>::getPenetrations(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkCdBodyPairCollector& collector) {
    hkSymmetricAgentFlipBodyCollector flip(collector);
    hkListAgent::getPenetrations(bodyB, bodyA, input, flip.collector());
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=flipPoints
template <> PON_FUNC(0x001933E0) void hkSymmetricAgent<hkListAgent>::getClosestPoints(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkCdPointCollector& collector) {
    hkSymmetricAgentFlipCollector flip(collector);
    hkListAgent::getClosestPoints(bodyB, bodyA, input, flip.collector());
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void seeds=128
// PON_TEST: poke=0x40300100:0x4D000000 poke=0x4D000000:0x4D100000 poke=0x4D000004:{0|1|2}
// PON_TEST: out=0x00192D20:*0x4D000004:{1|2|3|4} poke=0x4D100010:0x3F800000 poke=0x4D100044:0xBF000000
// PON_TEST: poke=0x4D100078:0x7FC00000 poke=0x4D1000A8:0x80000000
template <> PON_FUNC(0x00193440) void hkSymmetricAgent<hkListAgent>::processCollision(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkProcessCollisionOutput& result) {
    int first = result.m_contactPoints->m_size;
    hkListAgent::processCollision(bodyB, bodyA, input, result);
    hkFlipNewContactNormalsB(result, first);
}

// Slot 7 with the bodies swapped.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void
template <> PON_FUNC(0x001934A0) void hkSymmetricAgent<hkListAgent>::vf07(int bodyA, int bodyB, int input) {
    hkListAgent::vf07(bodyB, bodyA, input);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem stub=0x00182EE0:{0x4C000000}
PON_FUNC(0x001934C0) hkCollisionAgent* hkListAgent::createListAAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                     const hkCollisionInput& input,
                                                                     hkContactMgr* mgr) {
    return new hkListAgent(bodyA, bodyB, input, mgr);
}
// 0x00193520 is hkListAgent's deleting destructor (memory class 0x1A),
// 0x00193640 the symmetric agent's: config/generated_functions.d/hkListAgent.tsv.

// Slot 3 with the bodies swapped (the virtual version of the symmetric cast).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,{0|ptr} ret=void
// PON_TEST: deref=0x00192DE0:2:0x28 deref=0x00192DE0:3:8 deref=0x00192DE0:3@0x10:0x14 deref=0x00192DE0:4:8
// PON_TEST: deref=0x00192DE0:4@0x10:0x14
template <> PON_FUNC(0x00193550) void hkSymmetricAgent<hkListAgent>::linearCast(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkCdPointCollector& collector,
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
        hkListAgent::linearCast(bodyB, bodyA, (const hkCollisionInput&)flipped, flip.collector(),
                                &startFlip.collector());
    } else {
        hkListAgent::linearCast(bodyB, bodyA, (const hkCollisionInput&)flipped, flip.collector(), NULL);
    }
}

// The symmetric agent's destructor: the list agent's (a jump).
// PON_TEST: conv=thiscall ret=void
template <> PON_FUNC(0x00193670) hkSymmetricAgent<hkListAgent>::~hkSymmetricAgent() {}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem stub=0x00182EE0:{0x4C000000}
PON_FUNC(0x00193680) hkCollisionAgent* hkListAgent::createListBAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                     const hkCollisionInput& input,
                                                                     hkContactMgr* mgr) {
    return new hkSymmetricAgent<hkListAgent>(bodyA, bodyB, input, mgr);
}

// The symmetric agents' static functions: the shape-collection agent's with
// the bodies swapped.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=void deref=0x00194840:3:5 deref=0x00194840:3@8:4
template <> PON_FUNC(0x00192FF0) void hkSymmetricAgent<hkListAgent>::staticGetPenetrations(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkCdBodyPairCollector& collector) {
    hkSymmetricAgentFlipBodyCollector flip(collector);
    hkShapeCollectionAgent_staticGetPenetrations_00194840(bodyB, bodyA, input, flip.collector());
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void deref=0x00194480:3:0x0C
template <> PON_FUNC(0x00193050) void hkSymmetricAgent<hkListAgent>::staticGetClosestPoints(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkCdPointCollector& collector) {
    hkSymmetricAgentFlipCollector flip(collector);
    hkShapeCollectionAgent_staticGetClosestPoints_00194480(bodyB, bodyA, input, flip.collector());
}

// PON_TEST: args=ptr,ptr,ptr,ptr,{0|ptr} ret=void
// PON_TEST: deref=0x00194660:2:0x28 deref=0x00194660:3:8 deref=0x00194660:3@0x10:0x14 deref=0x00194660:4:8
// PON_TEST: deref=0x00194660:4@0x10:0x14
template <> PON_FUNC(0x001930B0) void hkSymmetricAgent<hkListAgent>::staticLinearCast(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkCdPointCollector& collector,
    hkCdPointCollector* startCollector) {
    hkSymmetricLinearCastB(hkShapeCollectionAgent_staticLinearCast_00194660, bodyA, bodyB, input, collector,
                           startCollector);
}

// List (10) against any shape (-1), and the reverse.
// PON_TEST: args=ptr ret=void deref=0x00197970:0:0x10
PON_FUNC(0x001936F0) void hkListAgent::registerAgent(hkCollisionDispatcher* dispatcher) {
    hkCollisionAgentFuncs f;
    f.m_createFunc = createListAAgent;
    f.m_getPenetrationsFunc = hkShapeCollectionAgent_staticGetPenetrations_00194840;
    f.m_getClosestPointsFunc = hkShapeCollectionAgent_staticGetClosestPoints_00194480;
    f.m_linearCastFunc = hkShapeCollectionAgent_staticLinearCast_00194660;
    hkCollisionDispatcher_registerCollisionAgent_00197970(dispatcher, &f, 10, -1);
    f.m_createFunc = createListBAgent;
    f.m_getPenetrationsFunc = hkSymmetricAgent<hkListAgent>::staticGetPenetrations;
    f.m_getClosestPointsFunc = hkSymmetricAgent<hkListAgent>::staticGetClosestPoints;
    f.m_linearCastFunc = hkSymmetricAgent<hkListAgent>::staticLinearCast;
    hkCollisionDispatcher_registerCollisionAgent_00197970(dispatcher, &f, -1, 10);
}
