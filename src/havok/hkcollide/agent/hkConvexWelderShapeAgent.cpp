// hkConvexWelderShapeAgent.cpp - Havok library (hkcollide): the agent of a
// convex welder shape against any shape (0x00198E00-0x001997BC): it collides
// the welded shape (the welder's +0x0C, "compoundShapeToBeWelded" in its class
// description 0x002B1470) through a child agent made by the dispatcher.
// Registered for (all, 20) and (20, all) by 0x00199750; 20 is the type
// hkConvexWelderShape's getType (0x0019A880) returns (the type-name function
// has no name for it). The more specific convex-welder agent of
// 0x001896B0-0x00189690 ("TtConvexWelder") is registered later for
// (convex, 20). vftables 0x002B0FD0 and 0x002B0FF0 (symmetric); no strings.
// The class name is a hypothesis.
//
// The agent's own query slots are inline: the symmetric versions repeat them
// with the bodies swapped instead of calling them.
#include "havok/hkcollide/hkCollisionDispatcher.h"
#include "havok/hkcollide/agent/hkAgentLibB.h"

enum { HK_SHAPE_CONVEX_WELDER = 20 };

static inline hkCollisionDispatcher* hkWelder_dispatcher(const hkCollisionInput& input) {
    return *(hkCollisionDispatcher* const*)&input;
}
static inline int hkWelder_type(const hkShape* shape) {
    return const_cast<hkShape*>(shape)->getType();
}
// The body of the welded shape inside `welderBody`.
static inline void hkWelder_childBody(hkCdBody& body, const hkCdBody& welderBody) {
    body.m_motion = welderBody.m_motion;
    body.m_parent = &welderBody;
    body.m_shapeKey = welderBody.m_shapeKey;
    body.m_shape = *(const hkShape* const*)((const u8*)welderBody.m_shape + 0x0C);
}

class hkConvexWelderShapeAgent : public hkCollisionAgent {
public:
    hkConvexWelderShapeAgent(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                             hkContactMgr* mgr);
    ~hkConvexWelderShapeAgent();   // the base's, out of line and folded at 0x001835D0

    static hkCollisionAgent* createAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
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
    void vf07(int bodyA, int bodyB, int input) override;

    hkCollisionAgent* m_childAgent;   // 0x0C: the welded shape against B
};
PON_OFFSET(hkConvexWelderShapeAgent, m_childAgent, 0x0C);
PON_SIZE(hkConvexWelderShapeAgent, 0x10);

template <>
class hkSymmetricAgent<hkConvexWelderShapeAgent> : public hkConvexWelderShapeAgent {
public:
    hkSymmetricAgent(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                     hkContactMgr* mgr)
        : hkConvexWelderShapeAgent(bodyB, bodyA, input, mgr) {}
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

// ---- test fixtures --------------------------------------------------------------
// "mem": the memory manager is the pool allocator (real vftable).
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "bodies": both bodies (0x40000100, 0x40100100) hold a welder shape whose
// welded shape (+0x0C) has a vftable with a stubbed real getType (1 or 2;
// per call). The input (0x40200100) leads to the dispatcher 0x4E800000 whose
// tables hold distinct stub functions for the type pairs 1/2
// (config/stub_stack_bytes.d/hkcollide_agents3.tsv).
// PON_FIXTURE bodies: poke=0x40000100:0x4B000000 poke=0x40000104:{0x10002|7} poke=0x40000108:0x4B900000
// PON_FIXTURE bodies: poke=0x40100100:0x4B300000 poke=0x40100104:{3|0x20001} poke=0x40100108:0x4BA00000
// PON_FIXTURE bodies: poke=0x4B000000:0x4A630000 poke=0x4B00000C:0x4B100000 poke=0x4B100000:0x4A630000
// PON_FIXTURE bodies: poke=0x4B300000:0x4A630000 poke=0x4B30000C:0x4B200000 poke=0x4B200000:0x4A630000
// PON_FIXTURE bodies: poke=0x4A630014:0x0019A0A0 stub=0x0019A0A0:{1|2}/{2|1|2}
// PON_FIXTURE bodies: poke=0x40200100:0x4E800000
// PON_FIXTURE bodies: poke=0x4E800210:0x5A640000 poke=0x4E800214:0x5A640010 poke=0x4E800290:0x5A640020 poke=0x4E800294:0x5A640030
// PON_FIXTURE bodies: poke=0x4E801210:0x5A640004 poke=0x4E801214:0x5A640014 poke=0x4E801290:0x5A640024 poke=0x4E801294:0x5A640034
// PON_FIXTURE bodies: poke=0x4E802210:0x5A640008 poke=0x4E802214:0x5A640018 poke=0x4E802290:0x5A640028 poke=0x4E802294:0x5A640038
// PON_FIXTURE bodies: poke=0x4E803210:0x5A64000C poke=0x4E803214:0x5A64001C poke=0x4E803290:0x5A64002C poke=0x4E803294:0x5A64003C
// PON_FIXTURE bodies: stub=0x5A640000:0x4C200000 stub=0x5A640010:0x4C200000 stub=0x5A640020:0x4C200000 stub=0x5A640030:0x4C200000
// "agents": the agent under test (0x4F000100) and its child agent
// 0x4C200000 with stub vftables.
// PON_FIXTURE agents: poke=0x4F000100:0x4A650000 poke=0x4A650000:0x5A650000 poke=0x4F000108:0x4C800000
// PON_FIXTURE agents: poke=0x4F00010C:0x4C200000 poke=0x4C200000:0x4A620000
// PON_FIXTURE agents: poke=0x4A620004:0x5A620004 poke=0x4A620008:0x5A620008 poke=0x4A62000C:0x5A62000C
// PON_FIXTURE agents: poke=0x4A620010:0x5A620010 poke=0x4A620014:0x5A620014 poke=0x4A62001C:0x5A62001C
// "bodyArgs": the body built on the stack and passed on.
// PON_FIXTURE bodyArgs: deref=0x5A620004:0:16 deref=0x5A620008:0:16 deref=0x5A62000C:0:16 deref=0x5A620010:0:16 deref=0x5A62001C:0:16
// PON_FIXTURE bodyArgs: deref=0x5A640000:0:16 deref=0x5A640004:0:16 deref=0x5A640008:0:16 deref=0x5A64000C:0:16 deref=0x5A640010:0:16
// PON_FIXTURE bodyArgs: deref=0x5A640014:0:16 deref=0x5A640018:0:16 deref=0x5A64001C:0:16 deref=0x5A640020:0:16 deref=0x5A640024:0:16
// PON_FIXTURE bodyArgs: deref=0x5A640028:0:16 deref=0x5A64002C:0:16 deref=0x5A640030:0:16 deref=0x5A640034:0:16 deref=0x5A640038:0:16
// PON_FIXTURE bodyArgs: deref=0x5A64003C:0:16
// "flip": the flipping collectors and inputs built on the stack, compared at
// the call (the pair collector's bytes 5-7 are never written).
// PON_FIXTURE flip: deref=0x5A620004:3:5 deref=0x5A620004:3@8:4 deref=0x5A620008:3:0x0C
// PON_FIXTURE flip: deref=0x5A62000C:2:0x28 deref=0x5A62000C:3:8 deref=0x5A62000C:3@0x10:0x14
// PON_FIXTURE flip: deref=0x5A62000C:4:8 deref=0x5A62000C:4@0x10:0x14
// PON_FIXTURE flip: deref=0x00198F20:3:5 deref=0x00198F20:3@8:4 deref=0x00198FE0:3:0x0C
// PON_FIXTURE flip: deref=0x001990A0:2:0x28 deref=0x001990A0:3:8 deref=0x001990A0:3@0x10:0x14
// PON_FIXTURE flip: deref=0x001990A0:4:8 deref=0x001990A0:4@0x10:0x14

// ---- the agent ---------------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=void use=agents
PON_FUNC(0x00198E00) void hkConvexWelderShapeAgent::cleanup() {
    m_childAgent->cleanup();
    delete this;
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=ptr use=bodies use=bodyArgs
PON_FUNC(0x00198E20) hkConvexWelderShapeAgent::hkConvexWelderShapeAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                        const hkCollisionInput& input,
                                                                        hkContactMgr* mgr) {
    m_contactMgr = mgr;
    hkCdBody body;
    hkWelder_childBody(body, bodyA);
    hkCollisionDispatcher* dispatcher = hkWelder_dispatcher(input);
    int typeA = hkWelder_type(body.m_shape);
    int typeB = hkWelder_type(bodyB.m_shape);
    m_childAgent = dispatcher->m_createFuncs[typeA][typeB](body, bodyB, input, mgr);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=bodies use=agents use=bodyArgs
PON_FUNC(0x00198ED0) void hkConvexWelderShapeAgent::getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                    const hkCollisionInput& input,
                                                                    hkCdBodyPairCollector& collector) {
    hkCdBody body;
    hkWelder_childBody(body, bodyA);
    m_childAgent->getPenetrations(body, bodyB, input, collector);
}

// (B's type is asked first.)
// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=bodies use=bodyArgs
PON_FUNC(0x00198F20) void hkConvexWelderShapeAgent::staticGetPenetrations(const hkCdBody& bodyA,
                                                                          const hkCdBody& bodyB,
                                                                          const hkCollisionInput& input,
                                                                          hkCdBodyPairCollector& collector) {
    hkCdBody body;
    hkWelder_childBody(body, bodyA);
    int typeB = hkWelder_type(bodyB.m_shape);
    int typeA = hkWelder_type(body.m_shape);
    hkWelder_dispatcher(input)->m_getPenetrationsFuncs[typeA][typeB](body, bodyB, input, collector);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=bodies use=agents use=bodyArgs
PON_FUNC(0x00198F90) void hkConvexWelderShapeAgent::getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                     const hkCollisionInput& input,
                                                                     hkCdPointCollector& collector) {
    hkCdBody body;
    hkWelder_childBody(body, bodyA);
    m_childAgent->getClosestPoints(body, bodyB, input, collector);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=bodies use=bodyArgs
PON_FUNC(0x00198FE0) void hkConvexWelderShapeAgent::staticGetClosestPoints(const hkCdBody& bodyA,
                                                                           const hkCdBody& bodyB,
                                                                           const hkCollisionInput& input,
                                                                           hkCdPointCollector& collector) {
    hkCdBody body;
    hkWelder_childBody(body, bodyA);
    int typeB = hkWelder_type(bodyB.m_shape);
    int typeA = hkWelder_type(body.m_shape);
    hkWelder_dispatcher(input)->m_getClosestPointsFuncs[typeA][typeB](body, bodyB, input, collector);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,{0|ptr} ret=void use=bodies use=agents use=bodyArgs
PON_FUNC(0x00199050) void hkConvexWelderShapeAgent::linearCast(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                               const hkCollisionInput& input,
                                                               hkCdPointCollector& collector,
                                                               hkCdPointCollector* startCollector) {
    hkCdBody body;
    hkWelder_childBody(body, bodyA);
    m_childAgent->linearCast(body, bodyB, input, collector, startCollector);
}

// PON_TEST: args=ptr,ptr,ptr,ptr,{0|ptr} ret=void use=bodies use=bodyArgs
PON_FUNC(0x001990A0) void hkConvexWelderShapeAgent::staticLinearCast(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                     const hkCollisionInput& input,
                                                                     hkCdPointCollector& collector,
                                                                     hkCdPointCollector* startCollector) {
    hkCdBody body;
    hkWelder_childBody(body, bodyA);
    int typeB = hkWelder_type(bodyB.m_shape);
    int typeA = hkWelder_type(body.m_shape);
    hkWelder_dispatcher(input)->m_linearCastFuncs[typeA][typeB](body, bodyB, input, collector, startCollector);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=bodies use=agents use=bodyArgs
PON_FUNC(0x00199110) void hkConvexWelderShapeAgent::processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                     const hkCollisionInput& input,
                                                                     hkProcessCollisionOutput& result) {
    hkCdBody body;
    hkWelder_childBody(body, bodyA);
    m_childAgent->processCollision(body, bodyB, input, result);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem
PON_FUNC(0x00199160) hkCollisionAgent* hkConvexWelderShapeAgent::createAgent(const hkCdBody& bodyA,
                                                                             const hkCdBody& bodyB,
                                                                             const hkCollisionInput& input,
                                                                             hkContactMgr* mgr) {
    return new hkConvexWelderShapeAgent(bodyA, bodyB, input, mgr);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void use=bodies use=agents use=bodyArgs
PON_FUNC(0x001991C0) void hkConvexWelderShapeAgent::vf07(int bodyA, int bodyB, int input) {
    hkCdBody body;
    hkWelder_childBody(body, *(const hkCdBody*)bodyA);
    m_childAgent->vf07((int)&body, bodyB, input);
}

// ---- the symmetric agent ------------------------------------------------------------------------
// (The callee is cdecl and its argument reads are not followed by the harness:
// the words above the four arguments are masked except the collector's.)
// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=flip argmask=0x00198F20:5:0xFF
// PON_TEST: argmask=0x00198F20:7:0 argmask=0x00198F20:8:0 argmask=0x00198F20:9:0
PON_FUNC(0x00199200) void hkSymmetricAgent<hkConvexWelderShapeAgent>::staticGetPenetrations(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkCdBodyPairCollector& collector) {
    hkSymmetricAgentFlipBodyCollector flip(collector);
    hkConvexWelderShapeAgent::staticGetPenetrations(bodyB, bodyA, input, flip.collector());
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=flip
// PON_TEST: argmask=0x00198FE0:7:0 argmask=0x00198FE0:8:0 argmask=0x00198FE0:9:0
PON_FUNC(0x00199260) void hkSymmetricAgent<hkConvexWelderShapeAgent>::staticGetClosestPoints(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkCdPointCollector& collector) {
    hkSymmetricAgentFlipCollector flip(collector);
    hkConvexWelderShapeAgent::staticGetClosestPoints(bodyB, bodyA, input, flip.collector());
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=bodies use=agents use=bodyArgs use=flip
PON_FUNC(0x001992C0) void hkSymmetricAgent<hkConvexWelderShapeAgent>::getPenetrations(const hkCdBody& bodyA,
                                                                                      const hkCdBody& bodyB,
                                                                                      const hkCollisionInput& input,
                                                                                      hkCdBodyPairCollector& collector) {
    hkSymmetricAgentFlipBodyCollector flip(collector);
    hkCdBody body;
    hkWelder_childBody(body, bodyB);
    m_childAgent->getPenetrations(body, bodyA, input, flip.collector());
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=bodies use=agents use=bodyArgs use=flip
PON_FUNC(0x00199340) void hkSymmetricAgent<hkConvexWelderShapeAgent>::getClosestPoints(const hkCdBody& bodyA,
                                                                                       const hkCdBody& bodyB,
                                                                                       const hkCollisionInput& input,
                                                                                       hkCdPointCollector& collector) {
    hkSymmetricAgentFlipCollector flip(collector);
    hkCdBody body;
    hkWelder_childBody(body, bodyB);
    m_childAgent->getClosestPoints(body, bodyA, input, flip.collector());
}

// The child agent's points with their normals negated.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=bodies use=agents use=bodyArgs seeds=128
// PON_TEST: poke=0x40300100:0x4D000000 poke=0x4D000000:0x4D100000 poke=0x4D000004:{0|1|2}
// PON_TEST: out=0x5A620010:*0x4D000004:{1|2|3|4} poke=0x4D100010:0x3F800000 poke=0x4D100044:0xBF000000
// PON_TEST: poke=0x4D100078:0x7FC00000 poke=0x4D1000A8:0x80000000
PON_FUNC(0x001993D0) void hkSymmetricAgent<hkConvexWelderShapeAgent>::processCollision(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkProcessCollisionOutput& result) {
    int first = result.m_contactPoints->m_size;
    hkCdBody body;
    hkWelder_childBody(body, bodyB);
    m_childAgent->processCollision(body, bodyA, input, result);
    hkFlipNewContactNormalsB(result, first);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void use=bodies use=agents use=bodyArgs
PON_FUNC(0x00199460) void hkSymmetricAgent<hkConvexWelderShapeAgent>::vf07(int bodyA, int bodyB, int input) {
    hkCdBody body;
    hkWelder_childBody(body, *(const hkCdBody*)bodyB);
    m_childAgent->vf07((int)&body, bodyA, input);
}

// B moves along the negated path; the collectors flip the points back.
// PON_TEST: args=ptr,ptr,ptr,ptr,{0|ptr} ret=void use=flip
PON_FUNC(0x001994A0) void hkSymmetricAgent<hkConvexWelderShapeAgent>::staticLinearCast(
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
        hkConvexWelderShapeAgent::staticLinearCast(bodyB, bodyA, (const hkCollisionInput&)flipped, flip.collector(),
                                                   &startFlip.collector());
    } else {
        hkConvexWelderShapeAgent::staticLinearCast(bodyB, bodyA, (const hkCollisionInput&)flipped, flip.collector(),
                                                   NULL);
    }
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,{0|ptr} ret=void use=bodies use=agents use=bodyArgs use=flip
PON_FUNC(0x001995A0) void hkSymmetricAgent<hkConvexWelderShapeAgent>::linearCast(const hkCdBody& bodyA,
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
        hkCdBody body;
        hkWelder_childBody(body, bodyB);
        m_childAgent->linearCast(body, bodyA, (const hkCollisionInput&)flipped, flip.collector(),
                                 &startFlip.collector());
    } else {
        hkCdBody body;
        hkWelder_childBody(body, bodyB);
        m_childAgent->linearCast(body, bodyA, (const hkCollisionInput&)flipped, flip.collector(), NULL);
    }
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem
PON_FUNC(0x001996E0) hkCollisionAgent* hkSymmetricAgent<hkConvexWelderShapeAgent>::createAgent(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkContactMgr* mgr) {
    return new hkSymmetricAgent<hkConvexWelderShapeAgent>(bodyA, bodyB, input, mgr);
}

// Any shape type against a convex welder shape, and the reverse.
// PON_TEST: args=ptr ret=void deref=0x00197970:0:0x10
PON_FUNC(0x00199750) void hkConvexWelderShapeAgent::registerAgent(hkCollisionDispatcher* dispatcher) {
    hkCollisionAgentFuncs f;
    f.m_createFunc = hkSymmetricAgent<hkConvexWelderShapeAgent>::createAgent;
    f.m_getPenetrationsFunc = hkSymmetricAgent<hkConvexWelderShapeAgent>::staticGetPenetrations;
    f.m_getClosestPointsFunc = hkSymmetricAgent<hkConvexWelderShapeAgent>::staticGetClosestPoints;
    f.m_linearCastFunc = hkSymmetricAgent<hkConvexWelderShapeAgent>::staticLinearCast;
    dispatcher->registerCollisionAgent(&f, HK_SHAPE_ALL, HK_SHAPE_CONVEX_WELDER);
    f.m_createFunc = createAgent;
    f.m_getPenetrationsFunc = staticGetPenetrations;
    f.m_getClosestPointsFunc = staticGetClosestPoints;
    f.m_linearCastFunc = staticLinearCast;
    dispatcher->registerCollisionAgent(&f, HK_SHAPE_CONVEX_WELDER, HK_SHAPE_ALL);
}
