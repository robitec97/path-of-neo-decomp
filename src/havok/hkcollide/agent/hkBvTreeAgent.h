// hkBvTreeAgent.h - the bounding volume tree agent (Havok library, hkcollide;
// src/havok/hkcollide/agent/hkBvTreeAgent.cpp, 0x001950E0-0x001975AC): the
// other body (A) against the children of a bounding volume tree shape (B)
// whose bounding boxes overlap A's. Timer names "LtBvTree" / "StNarrowPhase";
// vftables 0x002B0A5C and 0x002B0E5C (symmetric: the tree is A).
//
// Its destructor (0x00186620), deleting destructors (0x00186690, 0x001880F0)
// and the symmetric destructor (0x001866C0) are template / inline copies the
// linker kept from an earlier object (Havok part 1's range); the agents there
// that build on it (calling 0x00195570, 0x00195640 and 0x00195130) can use
// this declaration. Names are hypotheses following Havok's agent interface.
#pragma once
#include "havok/hkcollide/agent/hkShapeCollectionAgent.h"

// hkBvTreeAgent.cpp defines HK_EMIT_BVTREE_AGENT_COPIES so that the inline
// constructor's out-of-line copy (0x00195570) is emitted there.
#ifdef HK_EMIT_BVTREE_AGENT_COPIES
#define HK_COPY_BVTREE __attribute__((used))
#else
#define HK_COPY_BVTREE
#endif

// A child of the tree and its agent (0x0C bytes; +4 is never written by this
// file, only copied).
struct hkBvTreeAgentPartner {
    u32 m_key;                  // 0x00
    u32 m_04;
    hkCollisionAgent* m_agent;  // 0x08: the null agent (0x0019CD10) while the filter refuses the pair
};
PON_SIZE(hkBvTreeAgentPartner, 0x0C);

// A bounding volume tree shape as the agent calls it: slot 12 collects the
// keys of the children whose boxes overlap an AABB (in the tree's space);
// +0x0C is its shape collection.
class hkBvTreeShapeAgentView {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual s32 getType();                                                 // slot 5
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf0A();
    virtual void vf0B();
    virtual void queryAabb(const hkAabb& aabb, hkArray<u32>& hits);        // slot 12 (+0x30)
    // The collection (+0x0C; inline in the original, out of line in its
    // unoptimised functions: the folded getter 0x00117B81).
    hkShapeCollectionAgentView* getShapeCollectionInline() const { return m_collection; }
    hkShapeCollectionAgentView* getShapeCollection() const;

    u32 m_04;
    u32 m_08;
    hkShapeCollectionAgentView* m_collection;   // 0x0C
};

// The creation function the agent uses for its children by default: the
// dispatcher's for the two shape types (0x00195130, cdecl).
hkCollisionAgent* hkBvTreeAgent_createChildAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                 const hkCollisionInput& input, hkContactMgr* mgr);

class hkBvTreeAgent : public hkCollisionAgent {
public:
    // Inline in the original; out-of-line copy 0x00195570.
    HK_COPY_BVTREE hkBvTreeAgent(hkContactMgr* mgr) {
        m_contactMgr = mgr;
        m_collisionPartners.m_data = 0;
        m_collisionPartners.m_size = 0;
        m_collisionPartners.m_capacityAndFlags = 0x80000000;
        m_cachedAabb.m_max.m_quad = (hkQuadReal){3.40282346638528859812e+38f, 3.40282346638528859812e+38f,
                                                 3.40282346638528859812e+38f, 3.40282346638528859812e+38f};
        m_cachedAabb.m_min.m_quad = m_cachedAabb.m_max.m_quad;
    }
    ~hkBvTreeAgent();   // 0x00186620 (Havok part 1's range)

    static void setUseAabbCaching(bool enable);                                               // 0x001950E0
    static void calcAabbLinearCast(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                   hkAabb& aabbOut);                                          // 0x00195180
    static void calcAabb(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                         hkAabb& aabbOut);                                                    // 0x00195200
    static hkCollisionAgent* createAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                         const hkCollisionInput& input, hkContactMgr* mgr);   // 0x001955C0
    static void staticGetPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                      hkCdBodyPairCollector& collector);                      // 0x00196D30
    static void staticGetClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                       hkCdPointCollector& collector);                        // 0x001968E0
    static void staticLinearCast(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                 hkCdPointCollector& collector, hkCdPointCollector* startCollector);   // 0x001965E0
    static void registerAgent(hkCollisionDispatcher* dispatcher);                             // 0x00197540

    // Brings the children list up to date with the tree's children near A
    // (agents made through createFunc, or the null agent where the filter
    // refuses); the AABB variant may keep the list while A stays inside the
    // cached box (0x00195640), the linear-cast variant always rebuilds it (0x00195D30).
    void prepareCollisionPartnersProcess(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                         const hkCollisionInput& input, hkAgentCreateFunc createFunc);
    void prepareCollisionPartnersLinearCast(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                            const hkCollisionInput& input, hkAgentCreateFunc createFunc);

    void getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                         hkCdBodyPairCollector& collector) override;                          // 0x00196B10
    void getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                          hkCdPointCollector& collector) override;                            // 0x001967D0
    void linearCast(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                    hkCdPointCollector& collector, hkCdPointCollector* startCollector) override;   // 0x001964D0
    void processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                          hkProcessCollisionOutput& result) override;                         // 0x001963B0
    void cleanup() override;                                                                  // 0x001950F0
    void vf07(int bodyA, int bodyB, int input) override;                                     // 0x00195250

    hkArray<hkBvTreeAgentPartner> m_collisionPartners;   // 0x0C: sorted by key (after an update)
    u32 m_18[2];
    hkAabb m_cachedAabb;                                  // 0x20: A's box in B's space at the last update
};
PON_OFFSET(hkBvTreeAgent, m_collisionPartners, 0x0C);
PON_OFFSET(hkBvTreeAgent, m_cachedAabb, 0x20);
PON_SIZE(hkBvTreeAgent, 0x40);

template <>
class hkSymmetricAgent<hkBvTreeAgent> : public hkBvTreeAgent {
public:
    hkSymmetricAgent(hkContactMgr* mgr) : hkBvTreeAgent(mgr) {}
    ~hkSymmetricAgent();   // 0x001866C0 (a jump to the base's; Havok part 1's range)
    static hkCollisionAgent* createAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                         const hkCollisionInput& input, hkContactMgr* mgr);   // 0x001974E0
    static void staticGetPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                      hkCdBodyPairCollector& collector);                      // 0x00197170
    static void staticGetClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                       hkCdPointCollector& collector);                        // 0x00197230
    static void staticLinearCast(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                 hkCdPointCollector& collector, hkCdPointCollector* startCollector);   // 0x00197290
    void getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                         hkCdBodyPairCollector& collector) override;                          // 0x00197110
    void getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                          hkCdPointCollector& collector) override;                            // 0x001971D0
    void linearCast(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                    hkCdPointCollector& collector, hkCdPointCollector* startCollector) override;   // 0x001973F0
    void processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                          hkProcessCollisionOutput& result) override;                         // 0x00197390
    void vf07(int bodyA, int bodyB, int input) override;                                     // 0x00195620
};
