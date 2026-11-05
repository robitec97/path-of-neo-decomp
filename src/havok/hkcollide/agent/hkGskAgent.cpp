// hkGskAgent.cpp - Havok library (hkcollide): the GJK-based convex-convex agent
// ("Gsk" in its timers: "TtGsk" 0x002B0D2C, "StGsk" 0x002B0D34, "StTim"
// 0x002B0D3C, "lt" 0x002B0D44, "LtGsk" 0x002B0D48) (0x00191D70-0x00192CD1).
// vftable 0x002B0D08 (slot 8 0x001920D0 is the agent's own); registered for
// shape types (1, 1) (convex, hypothesis); the box-box agent hands thin boxes
// to it (0x00191E50).
//
// The agent caches the GJK simplex (+0x0C), up to four contact points (the
// manifold of hkGskManifold.cpp, +0x18 / +0x30) and a separating plane
// (+0x20; w = the distance, decreased each step by how far the bodies moved
// towards each other: while it stays positive the bodies cannot touch and
// the GJK query is skipped). The GJK solver (0x001A3080 / 0x001A1AA0) and the
// cache set-up (0x001A16B0 / 0x001A17A0) are library code of other files.
// Names are hypotheses.
//
// Float code: vectors SSE; scalar distances x87 (rounded where stored; some
// functions compare the unrounded distance, others the stored float).
#include "havok/hkcollide/agent/hkAgentLibB.h"
#include "havok/hkcollide/hkCollideMathUtil.h"

extern const char g_hkTimerGsk_002B0D2C[];        // "TtGsk"
extern const char g_hkTimerStGsk_002B0D34[];      // "StGsk"
extern const char g_hkTimerStTim_002B0D3C[];      // "StTim"
extern const char g_hkTimerListEnd_002B0D44[];    // "lt"
extern const char g_hkTimerLtGsk_002B0D48[];      // "LtGsk"
PON_REF(0x002B0D2C, &g_hkTimerGsk_002B0D2C);
PON_REF(0x002B0D34, &g_hkTimerStGsk_002B0D34);
PON_REF(0x002B0D3C, &g_hkTimerStTim_002B0D3C);
PON_REF(0x002B0D44, &g_hkTimerListEnd_002B0D44);
PON_REF(0x002B0D48, &g_hkTimerLtGsk_002B0D48);
// 1.1f (.rdata 0x0027ED08): the separating plane keeps 1.1 times the tolerance.
extern const f32 g_hkGskPlaneToleranceFactor_0027ED08;
PON_REF(0x0027ED08, &g_hkGskPlaneToleranceFactor_0027ED08);
// 0.01f (.data 0x002E4788): subtracted from a new point's distance for the
// manifold's lower distance limit (a tunable global; name hypothesis).
extern f32 g_hkGskMinDistanceOffset_002E4788;
PON_REF(0x002E4788, &g_hkGskMinDistanceOffset_002E4788);

// hkTransform / hkVector4 library methods (hkmath, other files; thiscall).
void __thiscall hkTransform_setMulInverseMul_001B68D0(hkTransform* out, const hkTransform* a, const hkTransform* b);
PON_REF(0x001B68D0, &hkTransform_setMulInverseMul_001B68D0);
void __thiscall hkVector4_setRotatedDir_001B6AA0B(hkVector4* out, const hkTransform* t, const hkVector4* v);
PON_REF(0x001B6AA0, &hkVector4_setRotatedDir_001B6AA0B);

// The GJK simplex cache (0x0C bytes), set up for a shape pair.
struct hkGskCache {
    void init(const hkShape* shapeA, const hkShape* shapeB, const hkTransform& aTb);           // 0x001A16B0
    void initTriangle(const hkShape* shapeA, const hkShape* triangleB, const hkTransform& aTb); // 0x001A17A0
    u32 m_data[3];
};
PON_REF(0x001A16B0, &hkGskCache::init);
PON_REF(0x001A17A0, &hkGskCache::initTriangle);
static inline void hkGskCache_setup(hkGskCache& cache, const hkShape* shapeA, const hkShape* shapeB,
                                    const hkTransform& aTb) {
    if (const_cast<hkShape*>(shapeB)->getType() == 5)
        cache.initTriangle(shapeA, shapeB, aTb);
    else
        cache.init(shapeA, shapeB, aTb);
}

// The GJK solver (a stack object, 0x170 bytes: the room the agents' frames
// leave for it). getClosestFeature returns 0 when the shapes are apart (the
// separating normal and distance in `separation`); getClosestPoints then
// fills the output (normal in A's space at +0x00, the points, the distance).
struct __attribute__((aligned(16))) hkGsk {
    int getClosestFeature(const hkShape* shapeA, const hkShape* shapeB, const hkTransform& aTb, hkGskCache* cache,
                          hkVector4& separation);                                    // 0x001A3080
    void getClosestPoints(hkGskCache* cache, const hkVector4& separation, hkGskOutput& output);   // 0x001A1AA0
    u8 m_00[0x0C];
    // 0x0C: set by every caller right before getClosestFeature: 1 (the overlap
    // queries) makes touching shapes return 3 at once, 0 runs the penetration
    // query (`mov byte [esp+0x90], 1` at 0x00191F32 / 0x00192060; `..., 0` at
    // 0x001921FD, 0x00192427, 0x00192755, 0x00192AE2).
    u8 m_skipPenetration;
    u8 m_0D[0x170 - 0x0D];
};
PON_SIZE(hkGsk, 0x170);
PON_REF(0x001A3080, &hkGsk::getClosestFeature);
PON_REF(0x001A1AA0, &hkGsk::getClosestPoints);

// The motion state fields the separating-plane test reads (+0x00 / +0x10: two
// vectors whose difference is the body's movement; +0x0C an extra radius).
static inline hkQuadReal hkGskMotionDelta(const hkCdBody& body) {
    const hkVector4* m = (const hkVector4*)body.m_motion;
    return m[1].m_quad - m[0].m_quad;
}
static inline f32 hkGskMotionExtra(const hkCdBody& body) {
    return *(const f32*)(body.m_motion + 0x0C);
}

class hkGskAgent : public hkCollisionAgent {
public:
    hkGskAgent(const hkCdBody& bodyA, const hkCdBody& bodyB, hkContactMgr* mgr);
    static hkCollisionAgent* createGskAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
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
    // Slot 8: the closest points (in the bodies' spaces) when within the tolerance.
    virtual hkBool getClosestPoint(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                   hkGskOutput& output);

    // Updates the separating plane by the bodies' movement; true while it
    // still separates them.
    bool separatingPlaneHolds(const hkCdBody& bodyA, const hkCdBody& bodyB);

    hkGskCache m_cache;                   // 0x0C
    int m_numPoints;                      // 0x18
    u32 m_1C;
    hkVector4 m_separatingNormal;         // 0x20; w = the separating distance (-1: none)
    hkGskManifoldPoint m_points[4];       // 0x30
};
PON_OFFSET(hkGskAgent, m_numPoints, 0x18);
PON_OFFSET(hkGskAgent, m_points, 0x30);
PON_SIZE(hkGskAgent, 0xF0);

// The inline part of the queries: w of the separating plane minus how far the
// bodies moved towards each other along its normal (stored as a float);
// whether the unrounded result is still positive.
inline bool hkGskAgent::separatingPlaneHolds(const hkCdBody& bodyA, const hkCdBody& bodyB) {
    hkMonitorTimer(g_hkTimerStTim_002B0D3C);
    f32 approach = hkDot3M(hkGskMotionDelta(bodyB) - hkGskMotionDelta(bodyA), m_separatingNormal.m_quad);
    x87 w = (x87)m_separatingNormal.m_quad[3] - (((x87)hkGskMotionExtra(bodyB) + hkGskMotionExtra(bodyA)) + approach);
    m_separatingNormal.m_quad[3] = (f32)w;
    return w > 0.0f;
}

// The closest points the GJK output describes, moved onto the shapes'
// surfaces: point A by -radiusA along the normal (in A's space), point B
// (in B's space) from A's point by -distance along the normal.
static inline void hkGsk_surfacePoints(hkGskOutput& out, const hkTransform& aTb, f32 negRadiusA, f32 negDistance) {
    hkQuadReal n = *(const hkQuadReal*)out.m_00;
    out.m_pointA.m_quad = out.m_pointA.m_quad + hkQuadSplat(negRadiusA) * n;
    hkQuadReal pb = (out.m_pointA.m_quad + hkQuadSplat(negDistance) * n) - aTb.m_translation.m_quad;
    hkQuadReal rx, ry, rz;
    hkTranspose3(aTb.m_rotation[0].m_quad, aTb.m_rotation[1].m_quad, aTb.m_rotation[2].m_quad, rx, ry, rz);
    out.m_pointB.m_quad = hkRotateInverseDir(rx, ry, rz, pb);
}

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_FIXTURE timer: poke=0x003969DC:0x4C000000 poke=0x003969E0:{0x4C000100|0x4C000000|0x4C00000C}
// "bodies": A (0x40000100) and B (0x40100100) with convex shapes (radius +0x0C)
// and motion states: the movement vectors (+0x00, +0x10, extra +0x0C) and the
// transform (+0x20).
// PON_FIXTURE bodies: poke=0x40000100:0x4B000000 poke=0x40000108:0x4B100000
// PON_FIXTURE bodies: poke=0x40100100:0x4B200000 poke=0x40100108:0x4B300000
// PON_FIXTURE bodies: poke=0x4B00000C:{0x3D4CCCCD|0x3E000000|0} poke=0x4B20000C:{0x3E99999A|0x3D4CCCCD|0|0x3DCCCCCD}
// PON_FIXTURE bodies: poke=0x4B100000:{0|0x3F800000} poke=0x4B100004:{0|0x3E800000} poke=0x4B10000C:{0|0x3C23D70A}
// PON_FIXTURE bodies: poke=0x4B100010:{0x3F800000|0} poke=0x4B100014:{0|0x3F000000} poke=0x4B100018:0
// PON_FIXTURE bodies: poke=0x4B300000:{0|0xBF800000} poke=0x4B300008:{0|0x3F000000} poke=0x4B30000C:{0|0x3D4CCCCD}
// PON_FIXTURE bodies: poke=0x4B300010:{0|0x3F800000} poke=0x4B300014:0 poke=0x4B300018:{0|0x3E000000}
// PON_FIXTURE bodies: poke=0x4B300020:{0x3F800000|0x3F3504F3} poke=0x4B300024:{0|0x3F3504F3}
// PON_FIXTURE bodies: poke=0x4B300030:{0|0xBF3504F3} poke=0x4B300034:{0x3F800000|0x3F3504F3}
// PON_FIXTURE bodies: poke=0x4B300048:0x3F800000 poke=0x4B300050:{0|0x3F000000} poke=0x4B300054:{0|0x3DCCCCCD}
// "input": the tolerance and the tolerances block (+0x0C; its first byte
// enables the separating plane).
// PON_FIXTURE input: poke=0x40200108:{0x3DCCCCCD|0x3F800000|0|0x7FC00000|0x3F59999A} poke=0x4020010C:0x4B400000
// PON_FIXTURE input: poke=0x4B400000:{0|1|0x100}
// "plane": the agent's separating plane and point count.
// PON_FIXTURE plane: poke=0x4F000120:{0x3F800000|0} poke=0x4F000124:{0|0x3F800000} poke=0x4F000128:{0|0x3F000000}
// PON_FIXTURE plane: poke=0x4F00012C:{0xBF800000|0x3E800000|0x40000000|0|0x7FC00000|0x3C23D70A}
// PON_FIXTURE plane: poke=0x4F000118:{0|0|2}
// "gskout": the stubbed GJK solver: result and output (+0x00 the normal in A's
// space, +0x10 point A, +0x20 the distance, +0x24 the weight).
// PON_FIXTURE gskout: stub=0x001A3080:{0|0|1} out=0x001A1AA0:2@0:{0x3F800000|0|0x3F3504F3}
// PON_FIXTURE gskout: out=0x001A1AA0:2@4:{0|0x3F800000|0x3F3504F3} out=0x001A1AA0:2@8:{0|0x3F800000}
// PON_FIXTURE gskout: out=0x001A1AA0:2@0xC:0 out=0x001A1AA0:2@0x10:{0x3F800000|0x3F000000|0}
// PON_FIXTURE gskout: out=0x001A1AA0:2@0x14:{0|0x3E800000} out=0x001A1AA0:2@0x18:{0|0x3DCCCCCD} out=0x001A1AA0:2@0x1C:0
// PON_FIXTURE gskout: out=0x001A1AA0:2@0x20:{0x3F800000|0x3E99999A|0x3DCCCCCD|0|0xBDCCCCCD|0x7FC00000}
// PON_FIXTURE gskout: out=0x001A1AA0:2@0x24:{0x3F000000|0}
// PON_FIXTURE gskout: out=0x001B6AA0:ecx@0:{0x3F800000|0} out=0x001B6AA0:ecx@4:{0|0x3F800000}
// PON_FIXTURE gskout: out=0x001B6AA0:ecx@8:{0|0x3F800000} out=0x001B6AA0:ecx@0xC:0
// "sep": the stubbed solver's separation (w = the distance).
// PON_FIXTURE sep: out=0x001A3080:4@0xC:{0x3F800000|0x3E99999A|0x3DCCCCCD|0|0xBDCCCCCD|0x7FC00000|0x3E800000}
// PON_FIXTURE collector: poke=0x40300100:0x4A510000 poke=0x4A510004:0x5A510004
// PON_FIXTURE pairs: poke=0x40300100:0x4A520000 poke=0x4A520004:0x5A520004

// Slot 5: removes the manifold's points and deletes the agent.
// PON_TEST: conv=thiscall ret=void poke=0x4F000100:0x4A540000 poke=0x4A540000:0x5A540000
PON_FUNC(0x00191D70) void hkGskAgent::cleanup() {
    hkGskManifold_removeAllPoints(m_points, &m_numPoints, m_contactMgr);
    delete this;
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr use=bodies
// PON_TEST: poke=0x4B200000:0x4A600000 poke=0x4A600014:0x5A710014 stub=0x5A710014:{5|1|5|4}
PON_FUNC(0x00191DA0) hkGskAgent::hkGskAgent(const hkCdBody& bodyA, const hkCdBody& bodyB, hkContactMgr* mgr) {
    m_contactMgr = mgr;
    const hkShape* shapeA = bodyA.m_shape;
    const hkShape* shapeB = bodyB.m_shape;
    hkTransform aTb;
    hkTransform_setMulInverseMul_001B68D0(&aTb, &bodyA.getTransform(), &bodyB.getTransform());
    hkGskCache_setup(m_cache, shapeA, shapeB, aTb);
    m_numPoints = 0;
    m_separatingNormal.m_quad[3] = -1.0f;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem stub=0x00182EE0:{0x4C000000}
PON_FUNC(0x00191E50) hkCollisionAgent* hkGskAgent::createGskAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                  const hkCollisionInput&, hkContactMgr* mgr) {
    return new hkGskAgent(bodyA, bodyB, mgr);
}

// The pair when the shapes overlap: the solver finds them penetrating, or
// their distance is below the radii.
static inline void hkGsk_getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, hkGskCache* cache,
                                         hkCdBodyPairCollector& collector) {
    hkMonitorTimer(g_hkTimerGsk_002B0D2C);
    const hkShape* shapeA = bodyA.m_shape;
    const hkShape* shapeB = bodyB.m_shape;
    hkTransform aTb;
    hkTransform_setMulInverseMul_001B68D0(&aTb, &bodyA.getTransform(), &bodyB.getTransform());
    hkVector4 separation;
    hkGsk gsk;
    gsk.m_skipPenetration = 1;
    int r = gsk.getClosestFeature(shapeA, shapeB, aTb, cache, separation);
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
    if (r == 0) {
        if (!((x87)separation.m_quad[3] - hkConvexRadius(shapeA) - hkConvexRadius(shapeB) < g_hkZeroF_0027ECCC))
            return;
    }
    collector.addCdBodyPair(bodyA, bodyB);
}

// Slot 1.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=pairs use=sep seeds=128
// PON_TEST: stub=0x001A3080:{0|0|1} deref=0x001A3080:2:0x40
// PON_TEST: deref=0x001A3080:ecx@0xC:1 stackfill=0xA7
PON_FUNC(0x00191EB0) void hkGskAgent::getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                      const hkCollisionInput&, hkCdBodyPairCollector& collector) {
    hkGsk_getPenetrations(bodyA, bodyB, &m_cache, collector);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=pairs use=sep seeds=128
// PON_TEST: stub=0x001A3080:{0|0|1} deref=0x001A3080:2:0x40
// PON_TEST: poke=0x4B200000:0x4A600000 poke=0x4A600014:0x5A710014 stub=0x5A710014:{5|1}
// PON_TEST: deref=0x001A3080:ecx@0xC:1 stackfill=0xA7
PON_FUNC(0x00191FC0) void hkGskAgent::staticGetPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                            const hkCollisionInput&,
                                                            hkCdBodyPairCollector& collector) {
    hkMonitorTimer(g_hkTimerGsk_002B0D2C);
    const hkShape* shapeA = bodyA.m_shape;
    const hkShape* shapeB = bodyB.m_shape;
    hkTransform aTb;
    hkTransform_setMulInverseMul_001B68D0(&aTb, &bodyA.getTransform(), &bodyB.getTransform());
    hkGskCache cache;
    hkGskCache_setup(cache, shapeA, shapeB, aTb);
    hkVector4 separation;
    hkGsk gsk;
    gsk.m_skipPenetration = 1;
    int r = gsk.getClosestFeature(shapeA, shapeB, aTb, &cache, separation);
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
    if (r == 0) {
        if (!((x87)separation.m_quad[3] - hkConvexRadius(shapeA) - hkConvexRadius(shapeB) < g_hkZeroF_0027ECCC))
            return;
    }
    collector.addCdBodyPair(bodyA, bodyB);
}

// Slot 8: the closest points in the bodies' spaces (output +0x10 / +0x30) when
// the shapes are closer than the tolerance; otherwise, without cached points,
// the separating plane is remembered (when the input enables it).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,ptr ret=ptr use=timer use=bodies use=input use=plane use=gskout seeds=256
// PON_TEST: deref=0x001A3080:2:0x40 deref=0x001A1AA0:1:0x10
// PON_TEST: deref=0x001A3080:ecx@0xC:1 stackfill=0xA7
PON_FUNC(0x001920D0) hkBool hkGskAgent::getClosestPoint(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                        const hkCollisionInput& input, hkGskOutput& output) {
    const hkShape* shapeA = bodyA.m_shape;
    const hkShape* shapeB = bodyB.m_shape;
    if (m_separatingNormal.m_quad[3] > g_hkZeroF_0027ECCC) {
        if (separatingPlaneHolds(bodyA, bodyB))
            return false;
    }
    hkMonitorTimer(g_hkTimerStGsk_002B0D34);
    hkTransform aTb;
    hkTransform_setMulInverseMul_001B68D0(&aTb, &bodyA.getTransform(), &bodyB.getTransform());
    hkVector4 separation;
    hkGsk gsk;
    gsk.m_skipPenetration = 0;
    if (gsk.getClosestFeature(shapeA, shapeB, aTb, &m_cache, separation) != 0)
        return false;
    gsk.getClosestPoints(&m_cache, separation, output);
    hkVector4_setRotatedDir_001B6AA0B(&output.m_normal, &bodyA.getTransform(), (const hkVector4*)output.m_00);
    f32 dist = (f32)((x87)output.m_distance - hkConvexRadius(shapeA) - hkConvexRadius(shapeB));
    output.m_distance = dist;
    if (dist < input.m_tolerance) {
        f32 negRadiusA = -hkConvexRadius(shapeA);
        f32 negDistance = -dist;
        hkGsk_surfacePoints(output, aTb, negRadiusA, negDistance);
        return true;
    }
    if (m_numPoints == 0 && *(const u8*)hkInputTolerances(input) != 0) {
        m_separatingNormal = output.m_normal;
        m_separatingNormal.m_quad[3] = (f32)(dist - (x87)input.m_tolerance * g_hkGskPlaneToleranceFactor_0027ED08);
    }
    return false;
}

// The world-space contact point of B's surface point (output +0x30): position
// with the distance in w, the world normal.
static inline void hkGsk_reportPoint(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkGskOutput& out, f32 dist,
                                     hkCdPointCollector& collector) {
    hkCdPoint point;
    point.m_cdBodyA = &bodyA;
    point.m_cdBodyB = &bodyB;
    hkQuadReal position = hkTransformPosB(bodyB.getTransform(), out.m_pointB.m_quad);
    position[3] = dist;
    point.m_contact.m_position.m_quad = position;
    point.m_contact.m_separatingNormal = out.m_normal;
    collector.addCdPoint(point);
}

// Without an agent: the cache is set up on the stack, no separating plane.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=input use=gskout use=collector seeds=1024
// PON_TEST: deref=0x001A3080:2:0x40 deref=0x001A1AA0:1:0x10 deref=0x5A510004:0:0x28
// PON_TEST: poke=0x4B200000:0x4A600000 poke=0x4A600014:0x5A710014 stub=0x5A710014:{5|1}
// PON_TEST: deref=0x001A3080:ecx@0xC:1 stackfill=0xA7
PON_FUNC(0x00192370) void hkGskAgent::staticGetClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                             const hkCollisionInput& input,
                                                             hkCdPointCollector& collector) {
    hkMonitorTimer(g_hkTimerLtGsk_002B0D48);
    const hkShape* shapeA = bodyA.m_shape;
    const hkShape* shapeB = bodyB.m_shape;
    hkTransform aTb;
    hkTransform_setMulInverseMul_001B68D0(&aTb, &bodyA.getTransform(), &bodyB.getTransform());
    hkGskCache cache;
    hkGskCache_setup(cache, shapeA, shapeB, aTb);
    hkVector4 separation;
    hkGsk gsk;
    gsk.m_skipPenetration = 0;
    if (gsk.getClosestFeature(shapeA, shapeB, aTb, &cache, separation) == 0) {
        hkGskOutput out;
        gsk.getClosestPoints(&cache, separation, out);
        hkVector4_setRotatedDir_001B6AA0B(&out.m_normal, &bodyA.getTransform(), (const hkVector4*)out.m_00);
        x87 dist = (x87)out.m_distance - hkConvexRadius(shapeA) - hkConvexRadius(shapeB);
        out.m_distance = (f32)dist;
        if (dist < input.m_tolerance) {
            f32 negRadiusA = -hkConvexRadius(shapeA);
            f32 negDistance = (f32)-dist;
            hkGsk_surfacePoints(out, aTb, negRadiusA, negDistance);
            hkGsk_reportPoint(bodyA, bodyB, out, (f32)dist, collector);
        }
    }
    hkMonitorTimer(g_hkTimerListEnd_002B0D44);
}

// Slot 4: the closest points go into the manifold, which reports its points
// to the result; apart, the manifold is emptied (and the separating plane
// may be remembered).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=input use=plane use=gskout seeds=256
// PON_TEST: poke=0x4F000108:0x4C800000 deref=0x001A3080:2:0x40 deref=0x001A1AA0:1:0x10
// PON_TEST: deref=0x0019CFF0:3@0x10:0x14 deref=0x0019CFF0:3@0x30:0x10
// PON_TEST: deref=0x001A3080:ecx@0xC:1 stackfill=0xA7
PON_FUNC(0x00192600) void hkGskAgent::processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                       const hkCollisionInput& input,
                                                       hkProcessCollisionOutput& result) {
    hkMonitorTimer(g_hkTimerLtGsk_002B0D48);
    const hkShape* shapeB = bodyB.m_shape;
    const hkShape* shapeA = bodyA.m_shape;
    if (!(m_separatingNormal.m_quad[3] > g_hkZeroF_0027ECCC) || !separatingPlaneHolds(bodyA, bodyB)) {
        hkMonitorTimer(g_hkTimerStGsk_002B0D34);
        hkTransform aTb;
        hkTransform_setMulInverseMul_001B68D0(&aTb, &bodyA.getTransform(), &bodyB.getTransform());
        hkVector4 separation;
        hkGsk gsk;
        gsk.m_skipPenetration = 0;
        if (gsk.getClosestFeature(shapeA, shapeB, aTb, &m_cache, separation) == 0) {
            hkGskOutput out;
            gsk.getClosestPoints(&m_cache, separation, out);
            hkVector4_setRotatedDir_001B6AA0B(&out.m_normal, &bodyA.getTransform(), (const hkVector4*)out.m_00);
            f32 dist = (f32)((x87)out.m_distance - hkConvexRadius(shapeA) - hkConvexRadius(shapeB));
            out.m_distance = dist;
            if (dist < input.m_tolerance) {
                f32 negRadiusA = -hkConvexRadius(shapeA);
                f32 negDistance = -dist;
                hkGsk_surfacePoints(out, aTb, negRadiusA, negDistance);
                hkGskManifold_addPoint(bodyA, bodyB, input, out, m_contactMgr, m_points, &m_numPoints);
                hkGskManifold_processPoints(bodyA, bodyB, input,
                                            (f32)((x87)out.m_distance - g_hkGskMinDistanceOffset_002E4788), m_points,
                                            &m_numPoints, result, m_contactMgr);
                hkMonitorTimer(g_hkTimerListEnd_002B0D44);
                return;
            }
            if (m_numPoints == 0 && *(const u8*)hkInputTolerances(input) != 0) {
                m_separatingNormal = out.m_normal;
                m_separatingNormal.m_quad[3] =
                    (f32)(dist - (x87)input.m_tolerance * g_hkGskPlaneToleranceFactor_0027ED08);
            }
        }
    }
    hkGskManifold_removeAllPoints(m_points, &m_numPoints, m_contactMgr);
    hkMonitorTimer(g_hkTimerListEnd_002B0D44);
}

// Convex (1) against convex.
// PON_TEST: args=ptr ret=void deref=0x00197970:0:0x10
PON_FUNC(0x00192950) void hkGskAgent::registerAgent(hkCollisionDispatcher* dispatcher) {
    hkCollisionAgentFuncs f;
    f.m_createFunc = createGskAgent;
    f.m_getPenetrationsFunc = staticGetPenetrations;
    f.m_getClosestPointsFunc = staticGetClosestPoints;
    f.m_linearCastFunc = hkAgent_linearCastByClosestPoints_0019E350;
    hkCollisionDispatcher_registerCollisionAgent_00197970(dispatcher, &f, 1, 1);
}

// Slot 2: with the agent's cache and separating plane.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void use=timer use=bodies use=input use=plane use=gskout
// PON_TEST: use=collector seeds=1024 deref=0x001A3080:2:0x40 deref=0x001A1AA0:1:0x10 deref=0x5A510004:0:0x28
// PON_TEST: deref=0x001A3080:ecx@0xC:1 stackfill=0xA7
PON_FUNC(0x00192990) void hkGskAgent::getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                       const hkCollisionInput& input,
                                                       hkCdPointCollector& collector) {
    hkMonitorTimer(g_hkTimerLtGsk_002B0D48);
    const hkShape* shapeB = bodyB.m_shape;
    const hkShape* shapeA = bodyA.m_shape;
    if (!(m_separatingNormal.m_quad[3] > g_hkZeroF_0027ECCC) || !separatingPlaneHolds(bodyA, bodyB)) {
        hkMonitorTimer(g_hkTimerStGsk_002B0D34);
        hkTransform aTb;
        hkTransform_setMulInverseMul_001B68D0(&aTb, &bodyA.getTransform(), &bodyB.getTransform());
        hkVector4 separation;
        hkGsk gsk;
        gsk.m_skipPenetration = 0;
        if (gsk.getClosestFeature(shapeA, shapeB, aTb, &m_cache, separation) == 0) {
            hkGskOutput out;
            gsk.getClosestPoints(&m_cache, separation, out);
            hkVector4_setRotatedDir_001B6AA0B(&out.m_normal, &bodyA.getTransform(), (const hkVector4*)out.m_00);
            x87 dist = (x87)out.m_distance - hkConvexRadius(shapeA) - hkConvexRadius(shapeB);
            bool close = dist < input.m_tolerance;
            out.m_distance = (f32)dist;
            if (close) {
                f32 negRadiusA = -hkConvexRadius(shapeA);
                f32 negDistance = (f32)-dist;
                hkGsk_surfacePoints(out, aTb, negRadiusA, negDistance);
                hkGsk_reportPoint(bodyA, bodyB, out, (f32)dist, collector);
            } else if (m_numPoints == 0 && *(const u8*)hkInputTolerances(input) != 0) {
                m_separatingNormal = out.m_normal;
                m_separatingNormal.m_quad[3] = (f32)(dist - (x87)input.m_tolerance * g_hkGskPlaneToleranceFactor_0027ED08);
            }
        }
    }
    hkMonitorTimer(g_hkTimerListEnd_002B0D44);
}
