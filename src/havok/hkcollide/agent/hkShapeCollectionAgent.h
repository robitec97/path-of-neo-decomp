// hkShapeCollectionAgent.h - the shape collection agent (Havok library,
// hkcollide; src/havok/hkcollide/agent/hkShapeCollectionAgent.cpp,
// 0x00194290-0x001950DC) and the views of shape collections and their filter
// that the composite agents use. Include after hkcollide.h / hkAgentLibB.h.
//
// The symmetric version's static functions lie in another object
// (0x00192FF0, 0x00193050, 0x001930B0: template copies the linker kept from an
// earlier file); they are declared here so that both files use one class.
// Names are hypotheses following Havok's agent interface, except the timer
// name "TtShapeCollection".
#pragma once
#include "havok/hkcollide/hkCollisionDispatcher.h"
#include "havok/hkcollide/agent/hkAgentLibB.h"

// A shape collection as the agents call it (vftable slots 10-13; HavokLib.h's
// hkShapeCollection names slots 11-15 differently).
class hkShapeCollectionAgentView {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual s32 getType();                                       // slot 5 (+0x14)
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual int getNumChildShapes();                             // slot 10 (+0x28)
    virtual u32 getFirstKey();                                   // slot 11 (+0x2C): -1 when empty
    virtual u32 getNextKey(u32 key);                             // slot 12 (+0x30): -1 at the end
    virtual const hkShape* getChildShape(u32 key, void* buffer); // slot 13 (+0x34): may build it in buffer
};
static inline hkShapeCollectionAgentView* hkCollectionOf(const hkShape* shape) {
    return (hkShapeCollectionAgentView*)shape;
}

// The collision input's shape collection filter (input +4): slot 0 decides
// whether child `key` of `collection` (in collectionBody) may collide with
// otherBody; the hkBool result comes back through the hidden pointer.
class hkShapeCollectionFilterView {
public:
    virtual hkBool* isCollisionEnabled(hkBool* result, const hkCollisionInput& input, const hkCdBody& otherBody,
                                       const hkCdBody& collectionBody, const hkShapeCollectionAgentView* collection,
                                       u32 key);
};
static inline hkCollisionDispatcher* hkInputDispatcher(const hkCollisionInput& input) {
    return *(hkCollisionDispatcher* const*)&input;
}
static inline hkShapeCollectionFilterView* hkInputFilter(const hkCollisionInput& input) {
    return *(hkShapeCollectionFilterView* const*)((const u8*)&input + 4);
}
static inline int hkShapeTypeOf(const hkShape* shape) {
    return const_cast<hkShape*>(shape)->getType();
}

// A child shape's key and the agent colliding it.
struct hkShapeKeyAgentPair {
    u32 m_key;                     // 0x00
    hkCollisionAgent* m_agent;     // 0x04
};
PON_SIZE(hkShapeKeyAgentPair, 8);

// vftables 0x002B0DF4 and 0x002B0E14 (symmetric); 0x38 bytes: an array of
// key / agent pairs with room for four in the object.
class hkShapeCollectionAgent : public hkCollisionAgent {
public:
    hkShapeCollectionAgent(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                           hkContactMgr* mgr);                                              // 0x00194B00
    ~hkShapeCollectionAgent();                                                              // 0x00194CA0

    static hkCollisionAgent* createAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                         const hkCollisionInput& input, hkContactMgr* mgr);   // 0x00194E40
    static void staticGetPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                      hkCdBodyPairCollector& collector);                      // 0x00194840
    static void staticGetClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                       hkCdPointCollector& collector);                        // 0x00194480
    static void staticLinearCast(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                 hkCdPointCollector& collector, hkCdPointCollector* startCollector);   // 0x00194660
    static void registerAgent(hkCollisionDispatcher* dispatcher);                             // 0x00195070

    void getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                         hkCdBodyPairCollector& collector) override;                          // 0x00194770
    void getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                          hkCdPointCollector& collector) override;                            // 0x001943A0
    void linearCast(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                    hkCdPointCollector& collector, hkCdPointCollector* startCollector) override;   // 0x00194590
    void processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                          hkProcessCollisionOutput& result) override;                         // 0x001942C0
    void cleanup() override;                                                                  // 0x00194290
    // Slot 7 (bodyA, bodyB, input): the filter is asked again for every child;
    // agents are made or removed accordingly (0x00194950).
    void vf07(int bodyA, int bodyB, int input) override;

    hkArray<hkShapeKeyAgentPair> m_agents;      // 0x0C: storage starts as m_storage (capacity 4, not owned)
    hkShapeKeyAgentPair m_storage[4];           // 0x18
};
PON_OFFSET(hkShapeCollectionAgent, m_agents, 0x0C);
PON_SIZE(hkShapeCollectionAgent, 0x38);

template <>
class hkSymmetricAgent<hkShapeCollectionAgent> : public hkShapeCollectionAgent {
public:
    hkSymmetricAgent(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                     hkContactMgr* mgr)
        : hkShapeCollectionAgent(bodyB, bodyA, input, mgr) {}
    ~hkSymmetricAgent();                                                                      // 0x00194FF0
    static hkCollisionAgent* createAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                         const hkCollisionInput& input, hkContactMgr* mgr);   // 0x00195000
    // In another object (see above).
    static void staticGetPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                      hkCdBodyPairCollector& collector);                      // 0x00192FF0
    static void staticGetClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                       hkCdPointCollector& collector);                        // 0x00193050
    static void staticLinearCast(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                 hkCdPointCollector& collector, hkCdPointCollector* startCollector);   // 0x001930B0
    void getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                         hkCdBodyPairCollector& collector) override;                          // 0x00194D00
    void getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                          hkCdPointCollector& collector) override;                            // 0x00194D60
    void linearCast(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                    hkCdPointCollector& collector, hkCdPointCollector* startCollector) override;   // 0x00194ED0
    void processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                          hkProcessCollisionOutput& result) override;                         // 0x00194DC0
    void vf07(int bodyA, int bodyB, int input) override;                                     // 0x00194E20
};
