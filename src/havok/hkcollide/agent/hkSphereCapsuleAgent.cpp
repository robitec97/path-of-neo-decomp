// hkSphereCapsuleAgent.cpp - Havok library (hkcollide): the sphere-capsule
// collision agent and its symmetric (capsule-sphere) version
// (0x00190150-0x00190F1C). Timer name "TtSphereCapsule" (0x002B0C98);
// vftables 0x002B0C58 and 0x002B0C78 (hkSymmetricAgent). Registered for shape
// types (4, 7) and (7, 4) (capsule = 7, hypothesis). Slot 5 (cleanup) is the
// sphere-triangle agent's folded 0x0018F470. Names are hypotheses.
//
// Float code: vectors SSE; scalar distances x87; the normal is normalized with
// rsqrtss and one Newton step (hkVector4::normalize3).
#include "havok/hkcollide/agent/hkAgentLibB.h"

extern const char g_hkTimerSphereCapsule_002B0C98[];   // "TtSphereCapsule"
PON_REF(0x002B0C98, &g_hkTimerSphereCapsule_002B0C98);

// A capsule shape's segment (+0x10, +0x20) and radius (+0x0C).
static inline const hkVector4* hkCapsuleVerticesB(const hkShape* capsule) {
    return (const hkVector4*)((const u8*)capsule + 0x10);
}

class hkSphereCapsuleAgent : public hkCollisionAgent {
public:
    hkSphereCapsuleAgent(const hkCdBody&, const hkCdBody&, const hkCollisionInput&, hkContactMgr* mgr) {
        m_contactMgr = mgr;
        m_contactPointId = HK_INVALID_CONTACT_POINT;
    }
    static hkCollisionAgent* createSphereCapsuleAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                      const hkCollisionInput& input, hkContactMgr* mgr);
    static hkCollisionAgent* createCapsuleSphereAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                      const hkCollisionInput& input, hkContactMgr* mgr);
    static void staticGetClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                       hkCdPointCollector& collector);
    static void staticGetPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                      hkCdBodyPairCollector& collector);
    static void registerAgent(hkCollisionDispatcher* dispatcher);

    void getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                         hkCdBodyPairCollector& collector) override;
    void getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                          hkCdPointCollector& collector) override;
    void processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                          hkProcessCollisionOutput& result) override;

    u16 m_contactPointId;   // 0x0C
};
PON_SIZE(hkSphereCapsuleAgent, 0x10);

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_FIXTURE timer: poke=0x003969DC:0x4C000000 poke=0x003969E0:{0x4C000100|0x4C000000|0x4C00000C}
// "bodies": A (0x40000100) a sphere, B (0x40100100) a capsule whose transform is
// a rotation about z (or the identity) plus a translation.
// PON_FIXTURE bodies: poke=0x40000100:0x4B000000 poke=0x40000108:0x4B100000
// PON_FIXTURE bodies: poke=0x40100100:0x4B200000 poke=0x40100108:0x4B300000
// PON_FIXTURE bodies: poke=0x4B00000C:{0x3F000000|0x3E99999A|0|0x3E000000} poke=0x4B20000C:{0|0x3D4CCCCD|0x3E000000}
// PON_FIXTURE bodies: poke=0x4B100050:{0x3F800000|0x40000000|0} poke=0x4B100054:{0x3F19999A|0|0xBF800000}
// PON_FIXTURE bodies: poke=0x4B100058:{0|0x3DCCCCCD|0x40400000}
// PON_FIXTURE bodies: poke=0x4B300020:{0x3F800000|0x3F3504F3} poke=0x4B300024:{0|0x3F3504F3}
// PON_FIXTURE bodies: poke=0x4B300030:{0|0xBF3504F3} poke=0x4B300034:{0x3F800000|0x3F3504F3}
// PON_FIXTURE bodies: poke=0x4B300048:0x3F800000 poke=0x4B300050:{0|0x3F000000} poke=0x4B300054:{0|0x3DCCCCCD}
// PON_FIXTURE bodies: poke=0x4B300058:{0|0xBF800000}
// PON_FIXTURE bodies: poke=0x4B200010:{0|0x3F800000} poke=0x4B200014:{0|0xBF000000} poke=0x4B200018:{0|0x3E800000}
// PON_FIXTURE bodies: poke=0x4B200020:{0x3F800000|0x40000000|0} poke=0x4B200024:{0|0x3F000000|0x3F800000}
// PON_FIXTURE bodies: poke=0x4B200028:{0|0x3E800000|0xC0000000}
// PON_FIXTURE bodies: poke=0x40200108:{0|0x3DCCCCCD|0x3F800000|0x7FC00000}
// "closest": the segment's closest point (stubbed), near the sphere's centre
// or on it.
// PON_FIXTURE closest: out=0x0019DA60:3@0:{0x3F800000|0x40000000|0} out=0x0019DA60:3@4:{0x3F19999A|0|0x3F000000}
// PON_FIXTURE closest: out=0x0019DA60:3@8:{0|0x3DCCCCCD|0x40400000} out=0x0019DA60:3@0xC:{0|0x3F800000}
// PON_FIXTURE closest: deref=0x0019DA60:1:0x10 deref=0x0019DA60:2:0x10 stub=0x0019DA60:{0|4|8}
// PON_FIXTURE collector: poke=0x40300100:0x4A510000 poke=0x4A510004:0x5A510004
// PON_FIXTURE pairs: poke=0x40300100:0x4A520000 poke=0x4A520004:0x5A520004
// PON_FIXTURE result: poke=0x40300100:0x4D000000 poke=0x4D000000:0x4D100000 poke=0x4D000004:{0|1|2}
// PON_FIXTURE result: poke=0x4D000008:{2|3|0x80000003}
// PON_FIXTURE mgr: poke=0x4F000108:0x4C800000 poke=0x4C800000:0x4A530000
// PON_FIXTURE mgr: poke=0x4A530004:0x5A530004 poke=0x4A530008:0x5A530008
// PON_FIXTURE mgr: poke=0x4F00010C:{0xFFFF|0x0003|0x12FFFF}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem stub=0x00182EE0:{0x4C000000}
PON_FUNC(0x00190150) hkCollisionAgent* hkSphereCapsuleAgent::createSphereCapsuleAgent(const hkCdBody& bodyA,
                                                                                      const hkCdBody& bodyB,
                                                                                      const hkCollisionInput& input,
                                                                                      hkContactMgr* mgr) {
    return new hkSphereCapsuleAgent(bodyA, bodyB, input, mgr);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem stub=0x00182EE0:{0x4C000000}
PON_FUNC(0x00190180) hkCollisionAgent* hkSphereCapsuleAgent::createCapsuleSphereAgent(const hkCdBody& bodyA,
                                                                                      const hkCdBody& bodyB,
                                                                                      const hkCollisionInput& input,
                                                                                      hkContactMgr* mgr) {
    return new hkSymmetricAgent<hkSphereCapsuleAgent>(bodyA, bodyB, input, mgr);
}

// The capsule's segment in world space.
static inline void hkSphereCapsule_worldSegment(const hkCdBody& capsuleBody, hkVector4* out) {
    const hkVector4* v = hkCapsuleVerticesB(capsuleBody.m_shape);
    const hkTransform& t = capsuleBody.getTransform();
    for (int i = 0; i < 2; i++)
        out[i].m_quad = hkTransformPosB(t, v[i].m_quad);
}

// Slot 4: one contact point while within the tolerance. When the centre lies on
// the segment, the normal is any perpendicular of the segment.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=closest use=result use=mgr
// PON_TEST: seeds=256 stub=0x5A530004:{0|5|0xFFFF|0x1FFFF} deref=0x5A530004:3:0x20
PON_FUNC(0x001901B0) void hkSphereCapsuleAgent::processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                 const hkCollisionInput& input,
                                                                 hkProcessCollisionOutput& result) {
    hkMonitorTimer(g_hkTimerSphereCapsule_002B0C98);
    hkArray<hkProcessCdPoint>* points = result.m_contactPoints;
    if (points->m_size == (points->m_capacityAndFlags & 0x7FFFFFFF))
        hkArrayUtil::reserveMore(points, sizeof(hkProcessCdPoint));
    hkProcessCdPoint* point = &points->m_data[points->m_size];
    points->m_size++;
    const hkShape* sphere = bodyA.m_shape;
    const hkShape* capsule = bodyB.m_shape;
    const hkVector4& center = *(const hkVector4*)&bodyA.getTransform().m_translation;
    hkVector4 segment[2];
    hkSphereCapsule_worldSegment(bodyB, segment);
    hkVector4 closest;
    hkLineSegmentUtil_closestPointLineSeg_0019DA60(center, segment[0], segment[1], closest);
    x87 radiusSum = (x87)hkConvexRadius(sphere) + hkConvexRadius(capsule);
    hkQuadReal diff = center.m_quad - closest.m_quad;
    x87 maxDist = radiusSum + input.m_tolerance;
    f32 distSq = hkLengthSquared3B(diff);
    if (!(distSq >= maxDist * maxDist)) {
        x87 dist;
        if (distSq > g_hkZeroF_0027ECCC) {
            point->m_contact.m_separatingNormal.m_quad = diff;
            dist = hkFsqrt(distSq);
        } else {
            dist = g_hkZeroF_0027ECCC;
            hkVector4 dir;
            dir.m_quad = segment[1].m_quad - segment[0].m_quad;
            hkCalcPerpendicularB(dir, point->m_contact.m_separatingNormal);
        }
        hkQuadReal normal = hkNormalize3B(point->m_contact.m_separatingNormal.m_quad);
        point->m_contact.m_separatingNormal.m_quad = normal;
        f32 k = (f32)((x87)hkConvexRadius(capsule) - dist);
        point->m_contact.m_position.m_quad = center.m_quad + hkQuadSplat(k) * normal;
        point->m_contact.m_position.m_quad[3] = (f32)(dist - radiusSum);
        if (m_contactPointId == HK_INVALID_CONTACT_POINT)
            m_contactPointId = m_contactMgr->addContactPoint(bodyA, bodyB, input, *point);
        u16 id = m_contactPointId;
        if (id != HK_INVALID_CONTACT_POINT)
            point->m_contactPointId = id;
        else
            result.m_contactPoints->m_size--;
    } else {
        result.m_contactPoints->m_size--;
        if (m_contactPointId != HK_INVALID_CONTACT_POINT) {
            m_contactMgr->removeContactPoint(m_contactPointId);
            m_contactPointId = HK_INVALID_CONTACT_POINT;
        }
    }
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// The closest point (on the capsule's surface) within the tolerance.
static inline void hkSphereCapsule_getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                    const hkCollisionInput& input, hkCdPointCollector& collector) {
    hkMonitorTimer(g_hkTimerSphereCapsule_002B0C98);
    const hkShape* sphere = bodyA.m_shape;
    const hkShape* capsule = bodyB.m_shape;
    hkCdPoint point;
    point.m_cdBodyA = &bodyA;
    point.m_cdBodyB = &bodyB;
    const hkVector4& center = *(const hkVector4*)&bodyA.getTransform().m_translation;
    hkVector4 segment[2];
    hkSphereCapsule_worldSegment(bodyB, segment);
    hkVector4 closest;
    hkLineSegmentUtil_closestPointLineSeg_0019DA60(center, segment[0], segment[1], closest);
    x87 radiusSum = (x87)hkConvexRadius(sphere) + hkConvexRadius(capsule);
    hkQuadReal diff = center.m_quad - closest.m_quad;
    x87 maxDist = radiusSum + input.m_tolerance;
    f32 distSq = hkLengthSquared3B(diff);
    if (!(distSq >= maxDist * maxDist)) {
        x87 dist;
        hkQuadReal normal;
        if (distSq > g_hkZeroF_0027ECCC) {
            dist = hkFsqrt(distSq);
            normal = diff;
        } else {
            dist = g_hkZeroF_0027ECCC;
            hkVector4 dir;
            dir.m_quad = segment[1].m_quad - segment[0].m_quad;
            hkCalcPerpendicularB(dir, point.m_contact.m_separatingNormal);
            normal = point.m_contact.m_separatingNormal.m_quad;
        }
        normal = hkNormalize3B(normal);
        point.m_contact.m_separatingNormal.m_quad = normal;
        f32 k = (f32)((x87)hkConvexRadius(capsule) - dist);
        hkQuadReal position = center.m_quad + hkQuadSplat(k) * normal;
        position[3] = (f32)(dist - radiusSum);
        point.m_contact.m_position.m_quad = position;
        collector.addCdPoint(point);
    }
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// Slot 2. (The perpendicular normal's w lane is the stack's: not compared.)
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=closest use=collector seeds=256
// PON_TEST: deref=0x5A510004:0:0x1C deref=0x5A510004:0@0x20:8
PON_FUNC(0x00190500) void hkSphereCapsuleAgent::getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                 const hkCollisionInput& input,
                                                                 hkCdPointCollector& collector) {
    hkSphereCapsule_getClosestPoints(bodyA, bodyB, input, collector);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=closest use=collector seeds=256
// PON_TEST: deref=0x5A510004:0:0x1C deref=0x5A510004:0@0x20:8
PON_FUNC(0x001907B0) void hkSphereCapsuleAgent::staticGetClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                       const hkCollisionInput& input,
                                                                       hkCdPointCollector& collector) {
    hkSphereCapsule_getClosestPoints(bodyA, bodyB, input, collector);
}

// The pair when the sphere touches the capsule (the tolerance is not used).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=closest use=pairs seeds=128
PON_FUNC(0x00190A60) void hkSphereCapsuleAgent::staticGetPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                      const hkCollisionInput&,
                                                                      hkCdBodyPairCollector& collector) {
    hkMonitorTimer(g_hkTimerSphereCapsule_002B0C98);
    const hkShape* sphere = bodyA.m_shape;
    const hkShape* capsule = bodyB.m_shape;
    const hkVector4& center = *(const hkVector4*)&bodyA.getTransform().m_translation;
    hkVector4 segment[2];
    hkSphereCapsule_worldSegment(bodyB, segment);
    hkVector4 closest;
    hkLineSegmentUtil_closestPointLineSeg_0019DA60(center, segment[0], segment[1], closest);
    x87 radiusSum = (x87)hkConvexRadius(capsule) + hkConvexRadius(sphere);
    f32 distSq = hkLengthSquared3B(closest.m_quad - center.m_quad);
    if (distSq < radiusSum * radiusSum)
        collector.addCdBodyPair(bodyA, bodyB);
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// Slot 1: the static version (inline in the class; this is its vftable copy).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void
PON_FUNC(0x00190BB0) void hkSphereCapsuleAgent::getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                const hkCollisionInput& input,
                                                                hkCdBodyPairCollector& collector) {
    staticGetPenetrations(bodyA, bodyB, input, collector);
}

// ---- the symmetric agent (capsule-sphere) ------------------------------------------------------
// The base's slot 1 is inline: the symmetric versions call its static function.
// PON_FIXTURE flipPairs: deref=0x00190A60:3:5 deref=0x00190A60:3@8:4
// PON_FIXTURE flipPoints: deref=0x00190500:3:0x0C deref=0x001907B0:3:0x0C

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=flipPairs
template <> PON_FUNC(0x00190BD0) void hkSymmetricAgent<hkSphereCapsuleAgent>::getPenetrations(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkCdBodyPairCollector& collector) {
    hkSymmetricAgentFlipBodyCollector flip(collector);
    hkSphereCapsuleAgent::staticGetPenetrations(bodyB, bodyA, input, flip.collector());
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=flipPairs
template <> PON_FUNC(0x00190C30) void hkSymmetricAgent<hkSphereCapsuleAgent>::staticGetPenetrations(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkCdBodyPairCollector& collector) {
    hkSymmetricAgentFlipBodyCollector flip(collector);
    hkSphereCapsuleAgent::staticGetPenetrations(bodyB, bodyA, input, flip.collector());
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=flipPoints
template <> PON_FUNC(0x00190C90) void hkSymmetricAgent<hkSphereCapsuleAgent>::getClosestPoints(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkCdPointCollector& collector) {
    hkSymmetricAgentFlipCollector flip(collector);
    hkSphereCapsuleAgent::getClosestPoints(bodyB, bodyA, input, flip.collector());
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=flipPoints
template <> PON_FUNC(0x00190CF0) void hkSymmetricAgent<hkSphereCapsuleAgent>::staticGetClosestPoints(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkCdPointCollector& collector) {
    hkSymmetricAgentFlipCollector flip(collector);
    hkSphereCapsuleAgent::staticGetClosestPoints(bodyB, bodyA, input, flip.collector());
}

// PON_TEST: args=ptr,ptr,ptr,ptr,{0|ptr} ret=void
// PON_TEST: deref=0x0019E350:2:0x28 deref=0x0019E350:3:8 deref=0x0019E350:3@0x10:0x14 deref=0x0019E350:4:8
// PON_TEST: deref=0x0019E350:4@0x10:0x14
template <> PON_FUNC(0x00190D50) void hkSymmetricAgent<hkSphereCapsuleAgent>::staticLinearCast(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkCdPointCollector& collector,
    hkCdPointCollector* startCollector) {
    hkSymmetricLinearCastB(hkAgent_linearCastByClosestPoints_0019E350, bodyA, bodyB, input, collector,
                           startCollector);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=result seeds=128
// PON_TEST: out=0x001901B0:*0x4D000004:{1|2|3|4} poke=0x4D100010:0x3F800000 poke=0x4D100044:0xBF000000
// PON_TEST: poke=0x4D100078:0x7FC00000 poke=0x4D1000A8:0x80000000
template <> PON_FUNC(0x00190E50) void hkSymmetricAgent<hkSphereCapsuleAgent>::processCollision(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkProcessCollisionOutput& result) {
    int first = result.m_contactPoints->m_size;
    hkSphereCapsuleAgent::processCollision(bodyB, bodyA, input, result);
    hkFlipNewContactNormalsB(result, first);
}

// Capsule (7) against sphere (4), and the reverse.
// PON_TEST: args=ptr ret=void deref=0x00197970:0:0x10
PON_FUNC(0x00190EB0) void hkSphereCapsuleAgent::registerAgent(hkCollisionDispatcher* dispatcher) {
    hkCollisionAgentFuncs f;
    f.m_createFunc = createCapsuleSphereAgent;
    f.m_getPenetrationsFunc = hkSymmetricAgent<hkSphereCapsuleAgent>::staticGetPenetrations;
    f.m_getClosestPointsFunc = hkSymmetricAgent<hkSphereCapsuleAgent>::staticGetClosestPoints;
    f.m_linearCastFunc = hkSymmetricAgent<hkSphereCapsuleAgent>::staticLinearCast;
    hkCollisionDispatcher_registerCollisionAgent_00197970(dispatcher, &f, 7, 4);
    f.m_createFunc = createSphereCapsuleAgent;
    f.m_getPenetrationsFunc = staticGetPenetrations;
    f.m_getClosestPointsFunc = staticGetClosestPoints;
    f.m_linearCastFunc = hkAgent_linearCastByClosestPoints_0019E350;
    hkCollisionDispatcher_registerCollisionAgent_00197970(dispatcher, &f, 4, 7);
}
