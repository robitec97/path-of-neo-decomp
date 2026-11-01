// hkSphereTriangleAgent.cpp - Havok library (hkcollide): the sphere-triangle
// collision agent and its symmetric (triangle-sphere) version
// (0x0018F470-0x0019014C). Timer name "TtSphereTriangle" (0x002B0C40);
// vftables 0x002B0C00 (sphere-triangle) and 0x002B0C20 (hkSymmetricAgent).
// Registered for shape types (4, 5) and (5, 4) (sphere = 4, triangle = 5,
// hypothesis from the sphere-sphere agent's (4, 4)). Names are hypotheses
// following the timer and Havok's agent interface.
//
// The cleanup (slot 5, 0x0018F470) is also the sphere-capsule agents' slot 5
// (identical code folded by the linker).
//
// Float code: vectors SSE; scalar distances x87 (rounded where stored).
#include "havok/hkcollide/agent/hkAgentLibB.h"

extern const char g_hkTimerSphereTriangle_002B0C40[];   // "TtSphereTriangle"
PON_REF(0x002B0C40, &g_hkTimerSphereTriangle_002B0C40);

// A triangle shape's vertices (+0x10, three vectors) and radius (+0x0C).
static inline const hkVector4* hkTriangleVerticesB(const hkShape* triangle) {
    return (const hkVector4*)((const u8*)triangle + 0x10);
}

class hkSphereTriangleAgent : public hkCollisionAgent {
public:
    hkSphereTriangleAgent(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                          hkContactMgr* mgr) {
        m_contactMgr = mgr;
        m_contactPointId = HK_INVALID_CONTACT_POINT;
        hkCollideTriangleUtil_setupClosestPointTriangleCache_0019DB40(hkTriangleVerticesB(bodyB.m_shape), m_cache);
    }
    static hkCollisionAgent* createSphereTriangleAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                       const hkCollisionInput& input, hkContactMgr* mgr);
    static hkCollisionAgent* createTriangleSphereAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                       const hkCollisionInput& input, hkContactMgr* mgr);
    static int getClosestPoint(const hkCdBody& sphereBody, const hkCdBody& triangleBody,
                               const hkCollisionInput& input, const hkTriangleCacheB& cache, hkContactPoint& point);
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
    void cleanup() override;

    u16 m_contactPointId;       // 0x0C
    hkTriangleCacheB m_cache;   // 0x10: the triangle's distance cache (0x0019DB40)
};
PON_OFFSET(hkSphereTriangleAgent, m_cache, 0x10);
PON_SIZE(hkSphereTriangleAgent, 0x20);

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_FIXTURE timer: poke=0x003969DC:0x4C000000 poke=0x003969E0:{0x4C000100|0x4C000000|0x4C00000C}
// "bodies": A (0x40000100) a sphere with a motion state, B (0x40100100) a
// triangle whose transform is a rotation about z (or the identity) plus a
// translation; its vertices are three points.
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
// PON_FIXTURE bodies: poke=0x4B200020:{0x3F800000|0x40000000} poke=0x4B200024:{0|0x3F000000}
// PON_FIXTURE bodies: poke=0x4B200030:{0|0x3F000000} poke=0x4B200034:{0x3F800000|0x3FC00000} poke=0x4B200038:{0|0x3F000000}
// PON_FIXTURE bodies: poke=0x40200108:{0|0x3DCCCCCD|0x3F800000|0x7FC00000}
// "dist": the distance query's normal and distance (stubbed).
// PON_FIXTURE dist: out=0x0019DFC0:3@0:{0x3F800000|0|0x3F3504F3|0x7FC00000} out=0x0019DFC0:3@4:{0|0x3F800000|0x3F3504F3|0}
// PON_FIXTURE dist: out=0x0019DFC0:3@8:{0|0xBF800000|0|0} out=0x0019DFC0:3@0x10:{0x3F000000|0x3F800000|0|0x40400000|0x3DCCCCCD|0x7FC00000|0x3E333333}
// PON_FIXTURE dist: deref=0x0019DFC0:1:0x30
// PON_FIXTURE collector: poke=0x40300100:0x4A510000 poke=0x4A510004:0x5A510004
// PON_FIXTURE pairs: poke=0x40300100:0x4A520000 poke=0x4A520004:0x5A520004
// PON_FIXTURE result: poke=0x40300100:0x4D000000 poke=0x4D000000:0x4D100000 poke=0x4D000004:{0|1|2}
// PON_FIXTURE result: poke=0x4D000008:{2|3|0x80000003}
// PON_FIXTURE mgr: poke=0x4F000108:0x4C800000 poke=0x4C800000:0x4A530000
// PON_FIXTURE mgr: poke=0x4A530004:0x5A530004 poke=0x4A530008:0x5A530008
// PON_FIXTURE mgr: poke=0x4F00010C:{0xFFFF|0x0003|0x12FFFF}

// Slot 5: gives the contact point back and deletes the agent.
// PON_TEST: conv=thiscall ret=void use=mgr poke=0x4F000100:0x4A540000 poke=0x4A540000:0x5A540000
PON_FUNC(0x0018F470) void hkSphereTriangleAgent::cleanup() {
    if (m_contactPointId != HK_INVALID_CONTACT_POINT)
        m_contactMgr->removeContactPoint(m_contactPointId);
    delete this;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem stub=0x00182EE0:{0x4C000000} poke=0x40100100:0x4B200000
PON_FUNC(0x0018F4A0) hkCollisionAgent* hkSphereTriangleAgent::createSphereTriangleAgent(const hkCdBody& bodyA,
                                                                                        const hkCdBody& bodyB,
                                                                                        const hkCollisionInput& input,
                                                                                        hkContactMgr* mgr) {
    return new hkSphereTriangleAgent(bodyA, bodyB, input, mgr);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem stub=0x00182EE0:{0x4C000000} poke=0x40000100:0x4B200000
PON_FUNC(0x0018F520) hkCollisionAgent* hkSphereTriangleAgent::createTriangleSphereAgent(const hkCdBody& bodyA,
                                                                                        const hkCdBody& bodyB,
                                                                                        const hkCollisionInput& input,
                                                                                        hkContactMgr* mgr) {
    return new hkSymmetricAgent<hkSphereTriangleAgent>(bodyA, bodyB, input, mgr);
}

// The triangle's vertices in world space.
static inline void hkSphereTriangle_worldVertices(const hkCdBody& triangleBody, hkVector4* out) {
    const hkVector4* v = hkTriangleVerticesB(triangleBody.m_shape);
    const hkTransform& t = triangleBody.getTransform();
    for (int i = 0; i < 3; i++)
        out[i].m_quad = hkTransformPosB(t, v[i].m_quad);
}

// The contact point of a sphere and a triangle when they are within the
// tolerance: 0 if not, else 1 + (the distance query's result != 0).
// PON_TEST: args=ptr,ptr,ptr,ptr,ptr ret=int use=bodies use=dist seeds=128 stub=0x0019DFC0:{0|1|2}
PON_FUNC(0x0018F5A0) int hkSphereTriangleAgent::getClosestPoint(const hkCdBody& sphereBody,
                                                                const hkCdBody& triangleBody,
                                                                const hkCollisionInput& input,
                                                                const hkTriangleCacheB& cache, hkContactPoint& point) {
    const hkShape* sphere = sphereBody.m_shape;
    const hkShape* triangle = triangleBody.m_shape;
    const hkVector4& center = *(const hkVector4*)&sphereBody.getTransform().m_translation;
    hkVector4 vertices[3];
    hkSphereTriangle_worldVertices(triangleBody, vertices);
    hkPointTriangleResultB res;
    int r = hkCollideTriangleUtil_closestPointTriangle_0019DFC0(center, vertices, cache, res);
    x87 radiusSum = (x87)hkConvexRadius(sphere) + hkConvexRadius(triangle);
    if (!(radiusSum + input.m_tolerance > res.m_distance))
        return 0;
    f32 k = (f32)((x87)hkConvexRadius(triangle) - res.m_distance);
    hkQuadReal normal = res.m_normal.m_quad;
    point.m_separatingNormal.m_quad = normal;
    point.m_position.m_quad = center.m_quad + hkQuadSplat(k) * normal;
    point.m_position.m_quad[3] = (f32)(res.m_distance - radiusSum);
    return (r != 0) + 1;
}

// Slot 4: one contact point while within the tolerance, kept by the contact
// manager's id.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=dist use=result use=mgr seeds=192
// PON_TEST: stub=0x5A530004:{0|5|0xFFFF|0x1FFFF} deref=0x5A530004:3:0x20
PON_FUNC(0x0018F6B0) void hkSphereTriangleAgent::processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                  const hkCollisionInput& input,
                                                                  hkProcessCollisionOutput& result) {
    hkMonitorTimer(g_hkTimerSphereTriangle_002B0C40);
    hkArray<hkProcessCdPoint>* points = result.m_contactPoints;
    if (points->m_size == (points->m_capacityAndFlags & 0x7FFFFFFF))
        hkArrayUtil::reserveMore(points, sizeof(hkProcessCdPoint));
    hkProcessCdPoint* point = &points->m_data[points->m_size];
    points->m_size++;
    const hkShape* sphere = bodyA.m_shape;
    const hkShape* triangle = bodyB.m_shape;
    const hkVector4& center = *(const hkVector4*)&bodyA.getTransform().m_translation;
    hkVector4 vertices[3];
    hkSphereTriangle_worldVertices(bodyB, vertices);
    hkPointTriangleResultB res;
    hkCollideTriangleUtil_closestPointTriangle_0019DFC0(center, vertices, m_cache, res);
    x87 radiusSum = (x87)hkConvexRadius(sphere) + hkConvexRadius(triangle);
    if (radiusSum + input.m_tolerance > res.m_distance) {
        f32 k = (f32)((x87)hkConvexRadius(triangle) - res.m_distance);
        hkQuadReal normal = res.m_normal.m_quad;
        hkQuadReal position = center.m_quad + hkQuadSplat(k) * normal;
        point->m_contact.m_position.m_quad = position;
        point->m_contact.m_separatingNormal.m_quad = normal;
        point->m_contact.m_position.m_quad[3] = (f32)(res.m_distance - radiusSum);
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

// The closest point (on the sphere's side) within the tolerance.
static inline void hkSphereTriangle_getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                     const hkCollisionInput& input, const hkTriangleCacheB& cache,
                                                     hkCdPointCollector& collector) {
    const hkShape* sphere = bodyA.m_shape;
    const hkShape* triangle = bodyB.m_shape;
    hkCdPoint point;
    point.m_cdBodyA = &bodyA;
    point.m_cdBodyB = &bodyB;
    const hkVector4& center = *(const hkVector4*)&bodyA.getTransform().m_translation;
    hkVector4 vertices[3];
    hkSphereTriangle_worldVertices(bodyB, vertices);
    hkPointTriangleResultB res;
    hkCollideTriangleUtil_closestPointTriangle_0019DFC0(center, vertices, cache, res);
    x87 radiusSum = (x87)hkConvexRadius(sphere) + hkConvexRadius(triangle);
    if (radiusSum + input.m_tolerance > res.m_distance) {
        f32 k = (f32)((x87)hkConvexRadius(triangle) - res.m_distance);
        hkQuadReal normal = res.m_normal.m_quad;
        hkQuadReal position = center.m_quad + hkQuadSplat(k) * normal;
        position[3] = (f32)(res.m_distance - radiusSum);
        point.m_contact.m_position.m_quad = position;
        point.m_contact.m_separatingNormal.m_quad = normal;
        collector.addCdPoint(point);
    }
}

// Slot 2.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=dist use=collector seeds=128
// PON_TEST: deref=0x5A510004:0:0x28
PON_FUNC(0x0018F8A0) void hkSphereTriangleAgent::getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                  const hkCollisionInput& input,
                                                                  hkCdPointCollector& collector) {
    hkMonitorTimer(g_hkTimerSphereTriangle_002B0C40);
    hkSphereTriangle_getClosestPoints(bodyA, bodyB, input, m_cache, collector);
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// Without an agent: the cache is built on the stack.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=dist use=collector seeds=128
// PON_TEST: deref=0x5A510004:0:0x28
PON_FUNC(0x0018FA10) void hkSphereTriangleAgent::staticGetClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                        const hkCollisionInput& input,
                                                                        hkCdPointCollector& collector) {
    hkMonitorTimer(g_hkTimerSphereTriangle_002B0C40);
    hkTriangleCacheB cache;
    hkCollideTriangleUtil_setupClosestPointTriangleCache_0019DB40(hkTriangleVerticesB(bodyB.m_shape), cache);
    hkSphereTriangle_getClosestPoints(bodyA, bodyB, input, cache, collector);
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// The pair when the sphere touches the triangle (in the triangle's space; the
// tolerance is not used).
static inline void hkSphereTriangle_getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                    const hkTriangleCacheB& cache,
                                                    hkCdBodyPairCollector& collector) {
    const hkShape* sphere = bodyA.m_shape;
    const hkShape* triangle = bodyB.m_shape;
    hkVector4 center;
    center.m_quad = hkTransformInversePosB(bodyB.getTransform(), hkBodyPositionB(bodyA));
    hkPointTriangleResultB res;
    hkCollideTriangleUtil_closestPointTriangle_0019DFC0(center, hkTriangleVerticesB(triangle), cache, res);
    if ((x87)hkConvexRadius(triangle) + hkConvexRadius(sphere) > res.m_distance)
        collector.addCdBodyPair(bodyA, bodyB);
}

// Slot 1.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=dist use=pairs seeds=128
// PON_TEST: deref=0x0019DFC0:0:0x10
PON_FUNC(0x0018FB90) void hkSphereTriangleAgent::getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                 const hkCollisionInput&,
                                                                 hkCdBodyPairCollector& collector) {
    hkMonitorTimer(g_hkTimerSphereTriangle_002B0C40);
    hkSphereTriangle_getPenetrations(bodyA, bodyB, m_cache, collector);
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=dist use=pairs seeds=128
// PON_TEST: deref=0x0019DFC0:0:0x10
PON_FUNC(0x0018FCC0) void hkSphereTriangleAgent::staticGetPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                       const hkCollisionInput&,
                                                                       hkCdBodyPairCollector& collector) {
    hkMonitorTimer(g_hkTimerSphereTriangle_002B0C40);
    hkTriangleCacheB cache;
    hkCollideTriangleUtil_setupClosestPointTriangleCache_0019DB40(hkTriangleVerticesB(bodyB.m_shape), cache);
    hkSphereTriangle_getPenetrations(bodyA, bodyB, cache, collector);
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// ---- the symmetric agent (triangle-sphere) -----------------------------------------------------
// The flipping collectors are built on the stack: compared where the call is
// made (the pair collector's bytes 5-7 are never written).
// PON_FIXTURE flipPairs: deref=0x0018FB90:3:5 deref=0x0018FB90:3@8:4 deref=0x0018FCC0:3:5 deref=0x0018FCC0:3@8:4
// PON_FIXTURE flipPoints: deref=0x0018F8A0:3:0x0C deref=0x0018FA10:3:0x0C

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=flipPairs
template <> PON_FUNC(0x0018FE00) void hkSymmetricAgent<hkSphereTriangleAgent>::getPenetrations(const hkCdBody& bodyA,
                                                                                   const hkCdBody& bodyB,
                                                                                   const hkCollisionInput& input,
                                                                                   hkCdBodyPairCollector& collector) {
    hkSymmetricAgentFlipBodyCollector flip(collector);
    hkSphereTriangleAgent::getPenetrations(bodyB, bodyA, input, flip.collector());
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=flipPairs
template <> PON_FUNC(0x0018FE60) void hkSymmetricAgent<hkSphereTriangleAgent>::staticGetPenetrations(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkCdBodyPairCollector& collector) {
    hkSymmetricAgentFlipBodyCollector flip(collector);
    hkSphereTriangleAgent::staticGetPenetrations(bodyB, bodyA, input, flip.collector());
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=flipPoints
template <> PON_FUNC(0x0018FEC0) void hkSymmetricAgent<hkSphereTriangleAgent>::getClosestPoints(const hkCdBody& bodyA,
                                                                                    const hkCdBody& bodyB,
                                                                                    const hkCollisionInput& input,
                                                                                    hkCdPointCollector& collector) {
    hkSymmetricAgentFlipCollector flip(collector);
    hkSphereTriangleAgent::getClosestPoints(bodyB, bodyA, input, flip.collector());
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=flipPoints
template <> PON_FUNC(0x0018FF20) void hkSymmetricAgent<hkSphereTriangleAgent>::staticGetClosestPoints(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkCdPointCollector& collector) {
    hkSymmetricAgentFlipCollector flip(collector);
    hkSphereTriangleAgent::staticGetClosestPoints(bodyB, bodyA, input, flip.collector());
}

// The linear cast with the bodies swapped: B moves along the negated path;
// the points are flipped back by the collectors.
// PON_TEST: args=ptr,ptr,ptr,ptr,{0|ptr} ret=void
// PON_TEST: deref=0x0019E350:2:0x28 deref=0x0019E350:3:8 deref=0x0019E350:3@0x10:0x14 deref=0x0019E350:4:8
// PON_TEST: deref=0x0019E350:4@0x10:0x14
template <> PON_FUNC(0x0018FF80) void hkSymmetricAgent<hkSphereTriangleAgent>::staticLinearCast(
    const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input, hkCdPointCollector& collector,
    hkCdPointCollector* startCollector) {
    hkSymmetricLinearCastB(hkAgent_linearCastByClosestPoints_0019E350, bodyA, bodyB, input, collector,
                           startCollector);
}

// The base agent's points with their normals negated.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=result seeds=128
// PON_TEST: out=0x0018F6B0:*0x4D000004:{1|2|3|4} poke=0x4D100010:0x3F800000 poke=0x4D100044:0xBF000000
// PON_TEST: poke=0x4D100078:0x7FC00000 poke=0x4D1000A8:0x80000000
template <> PON_FUNC(0x00190080) void hkSymmetricAgent<hkSphereTriangleAgent>::processCollision(const hkCdBody& bodyA,
                                                                                    const hkCdBody& bodyB,
                                                                                    const hkCollisionInput& input,
                                                                                    hkProcessCollisionOutput& result) {
    int first = result.m_contactPoints->m_size;
    hkSphereTriangleAgent::processCollision(bodyB, bodyA, input, result);
    hkFlipNewContactNormalsB(result, first);
}

// Sphere (4) against triangle (5), and the reverse.
// PON_TEST: args=ptr ret=void deref=0x00197970:0:0x10
PON_FUNC(0x001900E0) void hkSphereTriangleAgent::registerAgent(hkCollisionDispatcher* dispatcher) {
    hkCollisionAgentFuncs f;
    f.m_createFunc = createTriangleSphereAgent;
    f.m_getPenetrationsFunc = hkSymmetricAgent<hkSphereTriangleAgent>::staticGetPenetrations;
    f.m_getClosestPointsFunc = hkSymmetricAgent<hkSphereTriangleAgent>::staticGetClosestPoints;
    f.m_linearCastFunc = hkSymmetricAgent<hkSphereTriangleAgent>::staticLinearCast;
    hkCollisionDispatcher_registerCollisionAgent_00197970(dispatcher, &f, 5, 4);
    f.m_createFunc = createSphereTriangleAgent;
    f.m_getPenetrationsFunc = staticGetPenetrations;
    f.m_getClosestPointsFunc = staticGetClosestPoints;
    f.m_linearCastFunc = hkAgent_linearCastByClosestPoints_0019E350;
    hkCollisionDispatcher_registerCollisionAgent_00197970(dispatcher, &f, 4, 5);
}
