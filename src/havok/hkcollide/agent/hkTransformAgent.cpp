// hkTransformAgent.cpp - Havok library (hkcollide): the transform agent and its
// symmetric version (0x00193760-0x0019428C). A transform shape (shape type 21,
// HK_SHAPE_TRANSFORM; child shape +0x0C, transform +0x10) collides through a
// child agent created for its child shape, whose body uses a motion state with
// the combined transform. Registered for (21, any) and (any, 21). vftables
// 0x002B0D9C and 0x002B0DBC (hkSymmetricAgent); slot 5 (0x00198E00) is
// library code of another file. Names are hypotheses (Havok's
// "hkTransformShape").
#include "havok/hkcollide/agent/hkAgentLibB.h"

// A motion state as the agents copy it (0x60 bytes): two vectors, then the
// transform (+0x20).
struct __attribute__((aligned(16))) hkMotionStateB {
    hkMotionStateB& operator=(const hkMotionStateB& other);   // 0x00193760 (out of line)
    hkVector4 m_00;
    hkVector4 m_10;
    hkTransform m_transform;    // 0x20
};
PON_SIZE(hkMotionStateB, 0x60);

// The transform shape: the child (+0x0C) and its transform (+0x10).
static inline const hkShape* hkTransformShapeChildB(const hkShape* shape) {
    return *(const hkShape* const*)((const u8*)shape + 0x0C);
}
static inline const hkTransform& hkTransformShapeTransformB(const hkShape* shape) {
    return *(const hkTransform*)((const u8*)shape + 0x10);
}

// The child body of a transform shape's body: the child shape under the
// body's motion state with the transform combined (only the vectors the
// query needs are copied).
static inline void hkTransformAgent_childBody(const hkCdBody& body, hkMotionStateB& motion, hkCdBody& child) {
    const hkMotionStateB& m = *(const hkMotionStateB*)body.m_motion;
    const hkShape* shape = body.m_shape;
    motion.m_00 = m.m_00;
    motion.m_10 = m.m_10;
    motion.m_transform.setMul_001B6850(m.m_transform, hkTransformShapeTransformB(shape));
    child.m_parent = &body;
    child.m_motion = (const u8*)&motion;
    child.m_shapeKey = body.m_shapeKey;
    child.m_shape = hkTransformShapeChildB(shape);
}

class hkTransformAgent : public hkCollisionAgent {
public:
    hkTransformAgent(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                     hkContactMgr* mgr) {
        m_contactMgr = mgr;
        const hkMotionStateB& m = *(const hkMotionStateB*)bodyA.m_motion;
        const hkShape* shape = bodyA.m_shape;
        const hkShape* childShape = hkTransformShapeChildB(shape);
        hkMotionStateB motion = m;
        motion.m_transform.setMul_001B6850(m.m_transform, hkTransformShapeTransformB(shape));
        hkCdBody child;
        child.m_motion = (const u8*)&motion;
        child.m_parent = &bodyA;
        child.m_shapeKey = bodyA.m_shapeKey;
        child.m_shape = childShape;
        hkCollisionDispatcherB* dispatcher = hkInputDispatcherB(input);
        int typeA = hkShapeTypeB(childShape);
        int typeB = hkShapeTypeB(bodyB.m_shape);
        m_childAgent = dispatcher->m_createFuncs[typeA][typeB](child, bodyB, input, mgr);
    }
    static hkCollisionAgent* createTransformAAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                   const hkCollisionInput& input, hkContactMgr* mgr);
    static hkCollisionAgent* createTransformBAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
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
    // Slot 7: passed on to the child agent (bodyA, bodyB, input).
    void vf07(int bodyA, int bodyB, int input) override;

    hkCollisionAgent* m_childAgent;   // 0x0C
};
PON_SIZE(hkTransformAgent, 0x10);

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "body": body A (0x40000100) has a transform shape (0x4B000000: child
// 0x4B200000, transform +0x10) and a motion state (0x4B100000); body B
// (0x40100100) a shape 0x4B300000. Shape slot 5 (getType) is a real
// argument-free getType (0x0019A0A0), stubbed with types.
// PON_FIXTURE body: poke=0x40000100:0x4B000000 poke=0x40000104:{0|7} poke=0x40000108:0x4B100000
// PON_FIXTURE body: poke=0x4B00000C:0x4B200000 poke=0x4B200000:0x4A600000
// PON_FIXTURE body: poke=0x40100100:0x4B300000 poke=0x4B300000:0x4A600000
// PON_FIXTURE body: poke=0x4A600014:0x0019A0A0 stub=0x0019A0A0:{1|4|5}
// "child": the agent's child agent (0x4C100000) with stub slots.
// PON_FIXTURE child: poke=0x4F00010C:0x4C100000 poke=0x4C100000:0x4A700000
// PON_FIXTURE child: poke=0x4A700004:0x5A720004 poke=0x4A700008:0x5A720008 poke=0x4A70000C:0x5A72000C
// PON_FIXTURE child: poke=0x4A700010:0x5A720010 poke=0x4A70001C:0x5A72001C
// "dispatch": the input's dispatcher (0x4B400000) with functions for every type
// pair the stubs return, in the four tables (creation, penetrations, closest
// points, linear cast).
// PON_FIXTURE dispatch: poke=0x40200100:0x4B400000
// PON_FIXTURE dispatch: poke=0x4B400210:0x5A730000 poke=0x4B40021C:0x5A730004 poke=0x4B400220:0x5A730008
// PON_FIXTURE dispatch: poke=0x4B400390:0x5A73000C poke=0x4B40039C:0x5A730010 poke=0x4B4003A0:0x5A730014
// PON_FIXTURE dispatch: poke=0x4B400410:0x5A730018 poke=0x4B40041C:0x5A73001C poke=0x4B400420:0x5A730020
// PON_FIXTURE dispatch: poke=0x4B401210:0x5A740000 poke=0x4B40121C:0x5A740004 poke=0x4B401220:0x5A740008
// PON_FIXTURE dispatch: poke=0x4B401390:0x5A74000C poke=0x4B40139C:0x5A740010 poke=0x4B4013A0:0x5A740014
// PON_FIXTURE dispatch: poke=0x4B401410:0x5A740018 poke=0x4B40141C:0x5A74001C poke=0x4B401420:0x5A740020
// PON_FIXTURE dispatch: poke=0x4B402210:0x5A750000 poke=0x4B40221C:0x5A750004 poke=0x4B402220:0x5A750008
// PON_FIXTURE dispatch: poke=0x4B402390:0x5A75000C poke=0x4B40239C:0x5A750010 poke=0x4B4023A0:0x5A750014
// PON_FIXTURE dispatch: poke=0x4B402410:0x5A750018 poke=0x4B40241C:0x5A75001C poke=0x4B402420:0x5A750020
// PON_FIXTURE dispatch: poke=0x4B403210:0x5A760000 poke=0x4B40321C:0x5A760004 poke=0x4B403220:0x5A760008
// PON_FIXTURE dispatch: poke=0x4B403390:0x5A76000C poke=0x4B40339C:0x5A760010 poke=0x4B4033A0:0x5A760014
// PON_FIXTURE dispatch: poke=0x4B403410:0x5A760018 poke=0x4B40341C:0x5A76001C poke=0x4B403420:0x5A760020
// The child body at the child call; its motion state's vectors when the
// transform is combined (setMul's `this` is the state's transform, +0x20).
// PON_FIXTURE cbody: deref=0x5A720004:0:0x10 deref=0x5A720008:0:0x10 deref=0x5A72000C:0:0x10
// PON_FIXTURE cbody: deref=0x5A720010:0:0x10 deref=0x5A72001C:0:0x10 deref=0x001B6850:ecx@-0x20:0x20
// PON_FIXTURE sbody: deref=0x001B6850:ecx@-0x20:0x20
// PON_FIXTURE sbodyC: deref=0x5A730000:0:0x10 deref=0x5A730004:0:0x10 deref=0x5A730008:0:0x10
// PON_FIXTURE sbodyC: deref=0x5A73000C:0:0x10 deref=0x5A730010:0:0x10 deref=0x5A730014:0:0x10
// PON_FIXTURE sbodyC: deref=0x5A730018:0:0x10 deref=0x5A73001C:0:0x10 deref=0x5A730020:0:0x10
// PON_FIXTURE sbodyP: deref=0x5A740000:0:0x10 deref=0x5A740004:0:0x10 deref=0x5A740008:0:0x10
// PON_FIXTURE sbodyP: deref=0x5A74000C:0:0x10 deref=0x5A740010:0:0x10 deref=0x5A740014:0:0x10
// PON_FIXTURE sbodyP: deref=0x5A740018:0:0x10 deref=0x5A74001C:0:0x10 deref=0x5A740020:0:0x10
// PON_FIXTURE sbodyQ: deref=0x5A750000:0:0x10 deref=0x5A750004:0:0x10 deref=0x5A750008:0:0x10
// PON_FIXTURE sbodyQ: deref=0x5A75000C:0:0x10 deref=0x5A750010:0:0x10 deref=0x5A750014:0:0x10
// PON_FIXTURE sbodyQ: deref=0x5A750018:0:0x10 deref=0x5A75001C:0:0x10 deref=0x5A750020:0:0x10
// PON_FIXTURE sbodyL: deref=0x5A760000:0:0x10 deref=0x5A760004:0:0x10 deref=0x5A760008:0:0x10
// PON_FIXTURE sbodyL: deref=0x5A76000C:0:0x10 deref=0x5A760010:0:0x10 deref=0x5A760014:0:0x10
// PON_FIXTURE sbodyL: deref=0x5A760018:0:0x10 deref=0x5A76001C:0:0x10 deref=0x5A760020:0:0x10

// The motion state's copy assignment (called by the linear casts of another file).
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00193760) hkMotionStateB& hkMotionStateB::operator=(const hkMotionStateB& other) {
    m_00 = other.m_00;
    m_10 = other.m_10;
    m_transform.m_rotation[0] = other.m_transform.m_rotation[0];
    m_transform.m_rotation[1] = other.m_transform.m_rotation[1];
    m_transform.m_rotation[2] = other.m_transform.m_rotation[2];
    m_transform.m_translation = other.m_transform.m_translation;
    return *this;
}

// Slot 4.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=body use=child use=cbody
PON_FUNC(0x001937A0) void hkTransformAgent::processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                             const hkCollisionInput& input,
                                                             hkProcessCollisionOutput& result) {
    hkMotionStateB motion;
    hkCdBody child;
    hkTransformAgent_childBody(bodyA, motion, child);
    m_childAgent->processCollision(child, bodyB, input, result);
}

// Slot 3.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,ptr ret=void use=body use=child use=cbody
PON_FUNC(0x00193820) void hkTransformAgent::linearCast(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                       const hkCollisionInput& input, hkCdPointCollector& collector,
                                                       hkCdPointCollector* startCollector) {
    hkMotionStateB motion;
    hkCdBody child;
    hkTransformAgent_childBody(bodyA, motion, child);
    m_childAgent->linearCast(child, bodyB, input, collector, startCollector);
}

// Without an agent: the dispatcher's function for the child's and B's types.
// PON_TEST: args=ptr,ptr,ptr,ptr,ptr ret=void use=body use=dispatch use=sbody use=sbodyL
PON_FUNC(0x001938A0) void hkTransformAgent::staticLinearCast(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                             const hkCollisionInput& input,
                                                             hkCdPointCollector& collector,
                                                             hkCdPointCollector* startCollector) {
    hkMotionStateB motion;
    hkCdBody child;
    hkTransformAgent_childBody(bodyA, motion, child);
    int typeA = hkShapeTypeB(child.m_shape);
    int typeB = hkShapeTypeB(bodyB.m_shape);
    hkInputDispatcherB(input)->m_linearCastFuncs[typeA][typeB](child, bodyB, input, collector, startCollector);
}

// Slot 2.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=body use=child use=cbody
PON_FUNC(0x00193930) void hkTransformAgent::getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                             const hkCollisionInput& input,
                                                             hkCdPointCollector& collector) {
    hkMotionStateB motion;
    hkCdBody child;
    hkTransformAgent_childBody(bodyA, motion, child);
    m_childAgent->getClosestPoints(child, bodyB, input, collector);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=body use=dispatch use=sbody use=sbodyQ
PON_FUNC(0x001939B0) void hkTransformAgent::staticGetClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                   const hkCollisionInput& input,
                                                                   hkCdPointCollector& collector) {
    hkMotionStateB motion;
    hkCdBody child;
    hkTransformAgent_childBody(bodyA, motion, child);
    int typeA = hkShapeTypeB(child.m_shape);
    int typeB = hkShapeTypeB(bodyB.m_shape);
    hkInputDispatcherB(input)->m_getClosestPointsFuncs[typeA][typeB](child, bodyB, input, collector);
}

// Slot 1.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=body use=child use=cbody
PON_FUNC(0x00193A40) void hkTransformAgent::getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                            const hkCollisionInput& input,
                                                            hkCdBodyPairCollector& collector) {
    hkMotionStateB motion;
    hkCdBody child;
    hkTransformAgent_childBody(bodyA, motion, child);
    m_childAgent->getPenetrations(child, bodyB, input, collector);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=body use=dispatch use=sbody use=sbodyP
PON_FUNC(0x00193AC0) void hkTransformAgent::staticGetPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                  const hkCollisionInput& input,
                                                                  hkCdBodyPairCollector& collector) {
    hkMotionStateB motion;
    hkCdBody child;
    hkTransformAgent_childBody(bodyA, motion, child);
    int typeA = hkShapeTypeB(child.m_shape);
    int typeB = hkShapeTypeB(bodyB.m_shape);
    hkInputDispatcherB(input)->m_getPenetrationsFuncs[typeA][typeB](child, bodyB, input, collector);
}

// Slot 7.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void use=body use=child use=cbody
PON_FUNC(0x00193B50) void hkTransformAgent::vf07(int bodyAWord, int bodyBWord, int inputWord) {
    const hkCdBody& bodyA = *(const hkCdBody*)bodyAWord;
    hkMotionStateB motion;
    hkCdBody child;
    hkTransformAgent_childBody(bodyA, motion, child);
    m_childAgent->vf07((int)&child, bodyBWord, inputWord);
}

// ---- the symmetric agent (any-transform) -------------------------------------------------------
// PON_TEST: args=ptr,ptr,ptr,ptr ret=void deref=0x00193AC0:3:5 deref=0x00193AC0:3@8:4
template <> PON_FUNC(0x00193BD0) void hkSymmetricAgent<hkTransformAgent>::staticGetPenetrations(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkCdBodyPairCollector& collector) {
    hkSymmetricAgentFlipBodyCollector flip(collector);
    hkTransformAgent::staticGetPenetrations(bodyB, bodyA, input, flip.collector());
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void deref=0x001939B0:3:0x0C
template <> PON_FUNC(0x00193C30) void hkSymmetricAgent<hkTransformAgent>::staticGetClosestPoints(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkCdPointCollector& collector) {
    hkSymmetricAgentFlipCollector flip(collector);
    hkTransformAgent::staticGetClosestPoints(bodyB, bodyA, input, flip.collector());
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem use=body use=dispatch use=sbody use=sbodyC stub=0x00182EE0:{0x4C000000}
PON_FUNC(0x00193C90) hkCollisionAgent* hkTransformAgent::createTransformAAgent(const hkCdBody& bodyA,
                                                                               const hkCdBody& bodyB,
                                                                               const hkCollisionInput& input,
                                                                               hkContactMgr* mgr) {
    return new hkTransformAgent(bodyA, bodyB, input, mgr);
}

// PON_TEST: args=ptr,ptr,ptr,ptr,{0|ptr} ret=void
// PON_TEST: deref=0x001938A0:2:0x28 deref=0x001938A0:3:8 deref=0x001938A0:3@0x10:0x14 deref=0x001938A0:4:8
// PON_TEST: deref=0x001938A0:4@0x10:0x14
template <> PON_FUNC(0x00193DC0) void hkSymmetricAgent<hkTransformAgent>::staticLinearCast(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkCdPointCollector& collector,
    hkCdPointCollector* startCollector) {
    hkSymmetricLinearCastB(hkTransformAgent::staticLinearCast, bodyA, bodyB, input, collector, startCollector);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void deref=0x00193A40:3:5 deref=0x00193A40:3@8:4
template <> PON_FUNC(0x00193EC0) void hkSymmetricAgent<hkTransformAgent>::getPenetrations(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkCdBodyPairCollector& collector) {
    hkSymmetricAgentFlipBodyCollector flip(collector);
    hkTransformAgent::getPenetrations(bodyB, bodyA, input, flip.collector());
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void deref=0x00193930:3:0x0C
template <> PON_FUNC(0x00193F20) void hkSymmetricAgent<hkTransformAgent>::getClosestPoints(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkCdPointCollector& collector) {
    hkSymmetricAgentFlipCollector flip(collector);
    hkTransformAgent::getClosestPoints(bodyB, bodyA, input, flip.collector());
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void seeds=128
// PON_TEST: poke=0x40300100:0x4D000000 poke=0x4D000000:0x4D100000 poke=0x4D000004:{0|1|2}
// PON_TEST: out=0x001937A0:*0x4D000004:{1|2|3|4} poke=0x4D100010:0x3F800000 poke=0x4D100044:0xBF000000
// PON_TEST: poke=0x4D100078:0x7FC00000 poke=0x4D1000A8:0x80000000
template <> PON_FUNC(0x00193F80) void hkSymmetricAgent<hkTransformAgent>::processCollision(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkProcessCollisionOutput& result) {
    int first = result.m_contactPoints->m_size;
    hkTransformAgent::processCollision(bodyB, bodyA, input, result);
    hkFlipNewContactNormalsB(result, first);
}

// Slot 7 with the bodies swapped.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void
template <> PON_FUNC(0x00193FE0) void hkSymmetricAgent<hkTransformAgent>::vf07(int bodyA, int bodyB, int input) {
    hkTransformAgent::vf07(bodyB, bodyA, input);
}

// Slot 3 with the bodies swapped.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,{0|ptr} ret=void
// PON_TEST: deref=0x00193820:2:0x28 deref=0x00193820:3:8 deref=0x00193820:3@0x10:0x14 deref=0x00193820:4:8
// PON_TEST: deref=0x00193820:4@0x10:0x14
template <> PON_FUNC(0x00194000) void hkSymmetricAgent<hkTransformAgent>::linearCast(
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
        hkTransformAgent::linearCast(bodyB, bodyA, (const hkCollisionInput&)flipped, flip.collector(),
                                     &startFlip.collector());
    } else {
        hkTransformAgent::linearCast(bodyB, bodyA, (const hkCollisionInput&)flipped, flip.collector(), NULL);
    }
}

// The child agent for B's child shape against A.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem use=dispatch use=sbody use=sbodyC stub=0x00182EE0:{0x4C000000}
// PON_TEST: poke=0x40100100:0x4B000000 poke=0x40100104:{0|7} poke=0x40100108:0x4B100000
// PON_TEST: poke=0x4B00000C:0x4B200000 poke=0x4B200000:0x4A600000
// PON_TEST: poke=0x40000100:0x4B300000 poke=0x4B300000:0x4A600000
// PON_TEST: poke=0x4A600014:0x0019A0A0 stub=0x0019A0A0:{1|4|5}
PON_FUNC(0x001940F0) hkCollisionAgent* hkTransformAgent::createTransformBAgent(const hkCdBody& bodyA,
                                                                               const hkCdBody& bodyB,
                                                                               const hkCollisionInput& input,
                                                                               hkContactMgr* mgr) {
    return new hkSymmetricAgent<hkTransformAgent>(bodyA, bodyB, input, mgr);
}

// Any shape (-1) against a transform shape (21), and the reverse.
// PON_TEST: args=ptr ret=void deref=0x00197970:0:0x10
PON_FUNC(0x00194220) void hkTransformAgent::registerAgent(hkCollisionDispatcher* dispatcher) {
    hkCollisionAgentFuncs f;
    f.m_createFunc = createTransformBAgent;
    f.m_getPenetrationsFunc = hkSymmetricAgent<hkTransformAgent>::staticGetPenetrations;
    f.m_getClosestPointsFunc = hkSymmetricAgent<hkTransformAgent>::staticGetClosestPoints;
    f.m_linearCastFunc = hkSymmetricAgent<hkTransformAgent>::staticLinearCast;
    hkCollisionDispatcher_registerCollisionAgent_00197970(dispatcher, &f, -1, 21);
    f.m_createFunc = createTransformAAgent;
    f.m_getPenetrationsFunc = staticGetPenetrations;
    f.m_getClosestPointsFunc = staticGetClosestPoints;
    f.m_linearCastFunc = staticLinearCast;
    hkCollisionDispatcher_registerCollisionAgent_00197970(dispatcher, &f, 21, -1);
}
