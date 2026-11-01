// hkSphereSphereAgent.cpp - Havok library (hkcollide): the sphere-sphere
// collision agent (0x00190F20-0x00191649). Timer name "TtSphereSphere"
// (0x002B0CC8); vftable 0x002B0CA8 (slot 0 the agents' shared deleting
// destructor 0x00198CF0, slot 3 the generic linear cast 0x0019E730). The
// class and method names are hypotheses following the timer and Havok's agent
// interface (hkcollide.h).
//
// Float code: the vectors are SSE; the scalar distance arithmetic is x87 (53-bit
// precision under the game's control word), rounded where the original stores
// a float.
#define HK_SPHERE_SPHERE_FILE
#include "havok/hkcollide/hkcollide.h"

extern const char g_hkTimerSphereSphere_002B0CC8[];   // "TtSphereSphere"
PON_REF(0x002B0CC8, &g_hkTimerSphereSphere_002B0CC8);

class hkSphereSphereAgent : public hkCollisionAgent {
public:
    static hkCollisionAgent* createSphereSphereAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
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
    void cleanup() override;

    u16 m_contactPointId;   // 0x0C: HK_INVALID_CONTACT_POINT while the spheres are apart
};
PON_SIZE(hkSphereSphereAgent, 0x10);

// ---- test fixtures --------------------------------------------------------------
// "mem": the memory manager is the pool allocator (real vftable).
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "timer": a monitor stream with room for the begin / end entries (or none).
// PON_FIXTURE timer: poke=0x003969DC:0x4C000000 poke=0x003969E0:{0x4C000100|0x4C000000|0x4C00000C}
// "bodies": body A (0x40000100) and B (0x40100100) are spheres with motion states
// whose positions (+0x50) are near each other (identical in some seeds);
// the input (0x40200100) has a tolerance.
// PON_FIXTURE bodies: poke=0x40000100:0x4B000000 poke=0x40000108:0x4B100000
// PON_FIXTURE bodies: poke=0x40100100:0x4B200000 poke=0x40100108:0x4B300000
// PON_FIXTURE bodies: poke=0x4B00000C:{0x3F000000|0x3F800000|0x3E99999A} poke=0x4B20000C:{0x3F000000|0x3FC00000|0x3C23D70A}
// PON_FIXTURE bodies: poke=0x4B100050:{0x3F800000|0x40000000|0} poke=0x4B100054:{0x3F19999A|0|0xBF800000}
// PON_FIXTURE bodies: poke=0x4B100058:{0|0x3DCCCCCD|0x40400000} poke=0x4B10005C:{0|0x3F800000}
// PON_FIXTURE bodies: poke=0x4B300050:{0x3F800000|0x3FC00000|0} poke=0x4B300054:{0x3F19999A|0x3E800000|0}
// PON_FIXTURE bodies: poke=0x4B300058:{0|0x3DCCCCCD|0x3F800000} poke=0x4B30005C:{0|0x40000000}
// PON_FIXTURE bodies: poke=0x40200108:{0|0x3DCCCCCD|0x3F800000|0x7FC00000}
// "collector" / "pairs": the collector's stub vftable (fake slot addresses with
// their stack bytes in config/stub_stack_bytes.d/hkcollide_agents1.tsv).
// PON_FIXTURE collector: poke=0x40300100:0x4A510000 poke=0x4A510004:0x5A510004
// PON_FIXTURE pairs: poke=0x40300100:0x4A520000 poke=0x4A520004:0x5A520004
// "result": the result's array (0x4D000000) with data at 0x4D100000.
// PON_FIXTURE result: poke=0x40300100:0x4D000000 poke=0x4D000000:0x4D100000 poke=0x4D000004:{0|1|2}
// PON_FIXTURE result: poke=0x4D000008:{2|3|0x80000003}
// "mgr": the agent's contact manager (0x4C800000) with a stub vftable.
// PON_FIXTURE mgr: poke=0x4F000108:0x4C800000 poke=0x4C800000:0x4A530000
// PON_FIXTURE mgr: poke=0x4A530004:0x5A530004 poke=0x4A530008:0x5A530008
// PON_FIXTURE mgr: poke=0x4F00010C:{0xFFFF|0x0003|0x12FFFF}

// Slot 5: gives the contact point back and deletes the agent.
// PON_TEST: conv=thiscall ret=void use=mgr poke=0x4F000100:0x4A540000 poke=0x4A540000:0x5A540000
PON_FUNC(0x00190F20) void hkSphereSphereAgent::cleanup() {
    if (m_contactPointId != HK_INVALID_CONTACT_POINT) {
        m_contactMgr->removeContactPoint(m_contactPointId);
        m_contactPointId = HK_INVALID_CONTACT_POINT;
    }
    delete this;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem stub=0x00182EE0:{0x4C000000}
PON_FUNC(0x00190F50) hkCollisionAgent* hkSphereSphereAgent::createSphereSphereAgent(const hkCdBody&, const hkCdBody&,
                                                                                    const hkCollisionInput&,
                                                                                    hkContactMgr* mgr) {
    hkSphereSphereAgent* agent = new hkSphereSphereAgent;
    agent->m_contactMgr = mgr;
    agent->m_contactPointId = HK_INVALID_CONTACT_POINT;
    return agent;
}

static inline hkQuadReal hkSphereSphere_position(const hkCdBody& body) {
    return ((const hkVector4*)(body.m_motion + 0x50))->m_quad;
}
// x*x + y*y + z*z in the original's order: (y + x) + z.
static inline f32 hkSphereSphere_lengthSquared3(hkQuadReal d) {
    hkQuadReal sq = d * d;
    return sq[2] + (sq[1] + sq[0]);
}

// The closest points of two spheres within the tolerance: the point on B's
// surface, the normal from B to A, the distance between the surfaces.
static inline void hkSphereSphere_getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                   const hkCollisionInput& input, hkCdPointCollector& collector) {
    hkMonitorTimer(g_hkTimerSphereSphere_002B0CC8);
    const hkShape* sphereA = bodyA.m_shape;
    const hkShape* sphereB = bodyB.m_shape;
    hkQuadReal diff = hkSphereSphere_position(bodyA) - hkSphereSphere_position(bodyB);
    f32 distSq = hkSphereSphere_lengthSquared3(diff);
    x87 maxDist = (x87)input.m_tolerance + hkConvexRadius(sphereB) + hkConvexRadius(sphereA);
    if (distSq < maxDist * maxDist) {
        hkCdPoint point;
        x87 dist;
        hkQuadReal normal;
        if (distSq > g_hkZeroF_0027ECCC) {
            x87 invLen = g_hkOneF_0027ECD0 / hkFsqrt(distSq);
            f32 invLenF = (f32)invLen;
            dist = invLen * distSq;
            normal = hkQuadSplat(invLenF) * diff;
        } else {
            dist = g_hkZeroF_0027ECCC;
            normal = g_hkAxisX_002E47C0.m_quad;
        }
        point.m_contact.m_separatingNormal.m_quad = normal;
        x87 radiusA = hkConvexRadius(sphereA);
        x87 radiusB = hkConvexRadius(sphereB);
        hkQuadReal position = hkSphereSphere_position(bodyB) + hkQuadSplat(hkConvexRadius(sphereB)) * normal;
        position[3] = (f32)(dist - (radiusB + radiusA));
        point.m_contact.m_position.m_quad = position;
        point.m_cdBodyA = &bodyA;
        point.m_cdBodyB = &bodyB;
        collector.addCdPoint(point);
    }
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// Slot 2.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=collector seeds=128
// PON_TEST: deref=0x5A510004:0:0x28
PON_FUNC(0x00190F80) void hkSphereSphereAgent::getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                const hkCollisionInput& input,
                                                                hkCdPointCollector& collector) {
    hkSphereSphere_getClosestPoints(bodyA, bodyB, input, collector);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=collector seeds=128
// PON_TEST: deref=0x5A510004:0:0x28
PON_FUNC(0x001910F0) void hkSphereSphereAgent::staticGetClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                      const hkCollisionInput& input,
                                                                      hkCdPointCollector& collector) {
    hkSphereSphere_getClosestPoints(bodyA, bodyB, input, collector);
}

// The pair when the spheres overlap (the tolerance is not used).
static inline void hkSphereSphere_getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                  hkCdBodyPairCollector& collector) {
    hkMonitorTimer(g_hkTimerSphereSphere_002B0CC8);
    hkQuadReal diff = hkSphereSphere_position(bodyB) - hkSphereSphere_position(bodyA);
    f32 distSq = hkSphereSphere_lengthSquared3(diff);
    x87 radiusSum = (x87)hkConvexRadius(bodyA.m_shape) + hkConvexRadius(bodyB.m_shape);
    if (distSq < radiusSum * radiusSum)
        collector.addCdBodyPair(bodyA, bodyB);
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// Slot 1.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=pairs seeds=128
PON_FUNC(0x00191260) void hkSphereSphereAgent::getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                               const hkCollisionInput&,
                                                               hkCdBodyPairCollector& collector) {
    hkSphereSphere_getPenetrations(bodyA, bodyB, collector);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=pairs seeds=128
PON_FUNC(0x00191330) void hkSphereSphereAgent::staticGetPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                     const hkCollisionInput&,
                                                                     hkCdBodyPairCollector& collector) {
    hkSphereSphere_getPenetrations(bodyA, bodyB, collector);
}

// Sphere (shape type 4) against sphere.
// PON_TEST: args=ptr ret=void deref=0x00197970:0:0x10
PON_FUNC(0x00191400) void hkSphereSphereAgent::registerAgent(hkCollisionDispatcher* dispatcher) {
    hkCollisionAgentFuncs f;
    f.m_createFunc = createSphereSphereAgent;
    f.m_getPenetrationsFunc = staticGetPenetrations;
    f.m_getClosestPointsFunc = staticGetClosestPoints;
    f.m_linearCastFunc = hkAgent_linearCastByClosestPoints_0019E350;
    hkCollisionDispatcher_registerCollisionAgent_00197970(dispatcher, &f, 4, 4);
}

// Slot 4: one contact point while the spheres are within the tolerance (on
// the line between the centres, halfway into the overlap), given to the
// contact manager the first time; the manager's id is kept until they part.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=result use=mgr seeds=192
// PON_TEST: stub=0x5A530004:{0|5|0xFFFF|0x1FFFF} deref=0x5A530004:3:0x20
PON_FUNC(0x00191440) void hkSphereSphereAgent::processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                const hkCollisionInput& input,
                                                                hkProcessCollisionOutput& result) {
    hkMonitorTimer(g_hkTimerSphereSphere_002B0CC8);
    const hkShape* sphereA = bodyA.m_shape;
    const hkShape* sphereB = bodyB.m_shape;
    hkQuadReal positionB = hkSphereSphere_position(bodyB);
    hkQuadReal diff = hkSphereSphere_position(bodyA) - positionB;
    x87 maxDist = (x87)input.m_tolerance + hkConvexRadius(sphereB) + hkConvexRadius(sphereA);
    f32 distSq = hkSphereSphere_lengthSquared3(diff);
    if (distSq < maxDist * maxDist) {
        hkArray<hkProcessCdPoint>* points = result.m_contactPoints;
        if (points->m_size == (points->m_capacityAndFlags & 0x7FFFFFFF))
            hkArrayUtil::reserveMore(points, sizeof(hkProcessCdPoint));
        hkProcessCdPoint* point = &points->m_data[points->m_size];
        points->m_size++;
        x87 dist;
        if (distSq > g_hkZeroF_0027ECCC) {
            x87 invLen = g_hkOneF_0027ECD0 / hkFsqrt(distSq);
            f32 invLenF = (f32)invLen;
            x87 len = invLen * distSq;
            point->m_contact.m_separatingNormal.m_quad = hkQuadSplat(invLenF) * diff;
            dist = len - ((x87)hkConvexRadius(sphereB) + hkConvexRadius(sphereA));
        } else {
            point->m_contact.m_separatingNormal.m_quad = g_hkAxisX_002E47C0.m_quad;
            dist = -((x87)hkConvexRadius(sphereB) + hkConvexRadius(sphereA));
        }
        f32 offset = (f32)(g_hkHalfF_0027EADC * dist + hkConvexRadius(sphereB));
        point->m_contact.m_position.m_quad = positionB + hkQuadSplat(offset) * point->m_contact.m_separatingNormal.m_quad;
        point->m_contact.m_position.m_quad[3] = (f32)dist;
        if (m_contactPointId == HK_INVALID_CONTACT_POINT)
            m_contactPointId = m_contactMgr->addContactPoint(bodyA, bodyB, input, *point);
        u16 id = m_contactPointId;
        if (id != HK_INVALID_CONTACT_POINT)
            point->m_contactPointId = id;
        else
            result.m_contactPoints->m_size--;
    } else if (m_contactPointId != HK_INVALID_CONTACT_POINT) {
        m_contactMgr->removeContactPoint(m_contactPointId);
        m_contactPointId = HK_INVALID_CONTACT_POINT;
    }
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}
