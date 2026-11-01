// hkCapsuleTriangleAgent.cpp - Havok library (hkcollide): the capsule-triangle
// collision agent (0x00189690-0x0018DA2C). Timer names "TtCapsuleTri"
// (processCollision, 0x002B0BA8) and "TtCapsuleTriangle" (0x002B0BB8); vftables
// 0x002B0B60 (capsule A, triangle B) and 0x002B0B80 (the swapped agent,
// derived from it). Registered for (capsule 7, triangle 5) and (5, 7) by
// 0x0018D9C0. Names are hypotheses following the timers and Havok's agent
// interface.
//
// Float code: SSE vectors; scalar steps on the x87 stack (53-bit precision)
// written with x87 and rounded where the original stores a float.
#include "havok/hkcollide/agent/hkAgentLibA.h"
#include "havok/hkcollide/hkCollideMathUtil.h"

// FLT_MAX / -FLT_MAX as the original stores them (integer moves).
static const u32 kFltMaxBits = 0x7F7FFFFF;
static const u32 kNegFltMaxBits = 0xFF7FFFFF;

// The edge parameter window of the crossing case (-1e-4, 1.0001) and the
// squared length below which a direction counts as zero (.rdata).
extern const f32 g_hkCapsTriMinU_00283BC4;
extern const f32 g_hkCapsTriMaxU_002B0BA4;
extern const f32 g_hkCapsTriEps_002B0BA0;
PON_REF(0x00283BC4, &g_hkCapsTriMinU_00283BC4);
PON_REF(0x002B0BA4, &g_hkCapsTriMaxU_002B0BA4);
PON_REF(0x002B0BA0, &g_hkCapsTriEps_002B0BA0);

class hkCapsuleTriangleAgent : public hkCollisionAgent {
public:
    static hkCollisionAgent* createCapsuleTriangleAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                        const hkCollisionInput& input, hkContactMgr* mgr);
    static hkCollisionAgent* createTriangleCapsuleAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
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
    void vf07(int a, int b, int c) override;

    u16 m_contactPointId[3];        // 0x0C
    u16 m_12;
    hkTriangleCacheA m_cache;       // 0x14
};
PON_OFFSET(hkCapsuleTriangleAgent, m_cache, 0x14);
PON_SIZE(hkCapsuleTriangleAgent, 0x28);

// The swapped agent (triangle A, capsule B): the capsule-triangle agent's
// queries with the bodies exchanged, the results flipped back.
class hkTriangleCapsuleAgent : public hkCapsuleTriangleAgent {
public:
    static void staticGetClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                       hkCdPointCollector& collector);
    static void staticGetPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                      hkCdBodyPairCollector& collector);
    static void staticLinearCast(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                 hkCdPointCollector& collector, hkCdPointCollector* startCollector);

    void getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                         hkCdBodyPairCollector& collector) override;
    void getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                          hkCdPointCollector& collector) override;
    void processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                          hkProcessCollisionOutput& result) override;
};

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "ctbodies": a capsule body (0x40000100: shape 0x4B000000, motion 0x4B100000)
// and a triangle body (0x40100100: the unit right triangle (0,0,0) (1,0,0)
// (0,1,0), shape 0x4B200000, motion 0x4B300000), both with identity rotations;
// the input's tolerance (0x40200100) and the triangle's cache (0x40300100, as
// 0x0019DC80 computes it for that triangle). The capsule's end points are
// chosen to cross the triangle, lie over it, beside it or far away.
// PON_FIXTURE ctbodies: poke=0x40000100:0x4B000000 poke=0x40000108:0x4B100000
// PON_FIXTURE ctbodies: poke=0x40100100:0x4B200000 poke=0x40100108:0x4B300000
// PON_FIXTURE ctbodies: poke=0x4B00000C:{0x3DCCCCCD|0x3E800000|0x3F000000}
// PON_FIXTURE ctbodies: poke=0x4B000010:{0x3E800000|0x3E4CCCCD|0xBF000000|0x40000000|0x3F000000} poke=0x4B000014:{0x3E800000|0x3E4CCCCD|0x3F000000|0x40000000|0xBE99999A}
// PON_FIXTURE ctbodies: poke=0x4B000018:{0x3F000000|0x3E99999A|0x3DCCCCCD|0xBE4CCCCD|0} poke=0x4B00001C:0
// PON_FIXTURE ctbodies: poke=0x4B000020:{0x3E800000|0x3F19999A|0x3F000000|0x40400000} poke=0x4B000024:{0x3E800000|0x3E4CCCCD|0xBF000000|0x40400000|0xBFA66666|0}
// PON_FIXTURE ctbodies: poke=0x4B000028:{0xBF000000|0x3E99999A|0x3DCCCCCD|0x3D4CCCCD|0} poke=0x4B00002C:0
// PON_FIXTURE ctbodies: poke=0x4B100020:0x3F800000 poke=0x4B100024:0 poke=0x4B100028:0 poke=0x4B10002C:0
// PON_FIXTURE ctbodies: poke=0x4B100030:0 poke=0x4B100034:0x3F800000 poke=0x4B100038:0 poke=0x4B10003C:0
// PON_FIXTURE ctbodies: poke=0x4B100040:0 poke=0x4B100044:0 poke=0x4B100048:0x3F800000 poke=0x4B10004C:0
// PON_FIXTURE ctbodies: poke=0x4B100050:0 poke=0x4B100054:0 poke=0x4B100058:{0|0x3DCCCCCD} poke=0x4B10005C:0
// PON_FIXTURE ctbodies: poke=0x4B20000C:{0|0x3D4CCCCD}
// PON_FIXTURE ctbodies: poke=0x4B200010:0 poke=0x4B200014:0 poke=0x4B200018:0 poke=0x4B20001C:0
// PON_FIXTURE ctbodies: poke=0x4B200020:0x3F800000 poke=0x4B200024:0 poke=0x4B200028:0 poke=0x4B20002C:0
// PON_FIXTURE ctbodies: poke=0x4B200030:0 poke=0x4B200034:0x3F800000 poke=0x4B200038:0 poke=0x4B20003C:0
// PON_FIXTURE ctbodies: poke=0x4B300020:0x3F800000 poke=0x4B300024:0 poke=0x4B300028:0 poke=0x4B30002C:0
// PON_FIXTURE ctbodies: poke=0x4B300030:0 poke=0x4B300034:0x3F800000 poke=0x4B300038:0 poke=0x4B30003C:0
// PON_FIXTURE ctbodies: poke=0x4B300040:0 poke=0x4B300044:0 poke=0x4B300048:0x3F800000 poke=0x4B30004C:0
// PON_FIXTURE ctbodies: poke=0x4B300050:0 poke=0x4B300054:0 poke=0x4B300058:0 poke=0x4B30005C:0
// PON_FIXTURE ctbodies: poke=0x40200108:{0x3DCCCCCD|0x3F000000|0}
// "ctcache": the cache as the fourth argument (the manifold function).
// PON_FIXTURE ctcache: poke=0x40300100:0x3F3504F3 poke=0x40300104:0x3F800000 poke=0x40300108:0x3F800000
// PON_FIXTURE ctcache: poke=0x4030010C:0x3F800000 poke=0x40300110:0x3F800000
// "timer": a monitor stream with room for the begin / end entries (or none).
// PON_FIXTURE timer: poke=0x003969DC:0x4C000000 poke=0x003969E0:{0x4C000100|0x4C000000|0x4C00000C}
// "collector" / "pairs": stub vftables of the collector argument (0x40300100;
// fake slots, config/stub_stack_bytes.d/hkcollide_agents1.tsv).
// PON_FIXTURE collector: poke=0x40300100:0x4A510000 poke=0x4A510004:0x5A510004
// PON_FIXTURE pairs: poke=0x40300100:0x4A520000 poke=0x4A520004:0x5A520004
// "result": the result's array (0x4D000000) with data at 0x4D100000.
// PON_FIXTURE result: poke=0x40300100:0x4D000000 poke=0x4D000000:0x4D100000 poke=0x4D000004:{0|1|2}
// PON_FIXTURE result: poke=0x4D000008:{2|3|8|0x80000003}
// "mgr": the agent's contact manager (0x4C800000) with a stub vftable.
// PON_FIXTURE mgr: poke=0x4F000108:0x4C800000 poke=0x4C800000:0x4A530000
// PON_FIXTURE mgr: poke=0x4A530004:0x5A530004 poke=0x4A530008:0x5A530008

// The class operator delete (memory class 0x1A, the size from +4), out of line
// for the agents' exception handlers.
// PON_TEST: args=ptr ret=void use=mem poke=0x40000104:{0x28|0x14}
PON_FUNC(0x00189690) void hkCollisionAgent_operatorDelete(void* p) {
    g_hkMemory_0037B1A0->deallocateChunk(p, ((hkCollisionAgent*)p)->m_memSizeAndFlags, HK_MEMCLASS_AGENT);
}

// Slot 5 (also of the capsule-capsule agent): gives back the three contact
// points and deletes the agent.
// PON_TEST: conv=thiscall ret=void use=mgr poke=0x4F00010C:{0xFFFF|0x00030000|0xFFFF0005|0x12345678}
// PON_TEST: poke=0x4F000110:{0xFFFF|7} poke=0x4F000100:0x4A540000 poke=0x4A540000:0x5A540000
PON_FUNC(0x001896B0) void hkCapsuleTriangleAgent::cleanup() {
    for (int i = 0; i < 3; i++) {
        if (m_contactPointId[i] != HK_INVALID_CONTACT_POINT)
            m_contactMgr->removeContactPoint(m_contactPointId[i]);
    }
    delete this;
}

// Slot 7 of most agents: nothing to do.
// PON_TEST: conv=thiscall args=int,int,int ret=void
PON_FUNC(0x001896F0) void hkCapsuleTriangleAgent::vf07(int, int, int) {}

// Capsule A, triangle B: the triangle's cache is set up once.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem stub=0x00182EE0:{0x4C000000}
// PON_TEST: poke=0x40100100:0x4B000000 deref=0x0019DC80:0:4
PON_FUNC(0x00189700) hkCollisionAgent* hkCapsuleTriangleAgent::createCapsuleTriangleAgent(const hkCdBody&,
                                                                                         const hkCdBody& bodyB,
                                                                                         const hkCollisionInput&,
                                                                                         hkContactMgr* mgr) {
    hkCapsuleTriangleAgent* agent = new hkCapsuleTriangleAgent;
    agent->m_contactMgr = mgr;
    agent->m_contactPointId[0] = HK_INVALID_CONTACT_POINT;
    agent->m_contactPointId[1] = HK_INVALID_CONTACT_POINT;
    agent->m_contactPointId[2] = HK_INVALID_CONTACT_POINT;
    hkCollideTriangleUtil_setupCache_0019DC80(hkTriangleVerticesA(bodyB.m_shape), &agent->m_cache);
    return agent;
}

// Triangle A, capsule B.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem stub=0x00182EE0:{0x4C000000}
// PON_TEST: poke=0x40000100:0x4B000000 deref=0x0019DC80:0:4
PON_FUNC(0x00189790) hkCollisionAgent* hkCapsuleTriangleAgent::createTriangleCapsuleAgent(const hkCdBody& bodyA,
                                                                                         const hkCdBody&,
                                                                                         const hkCollisionInput&,
                                                                                         hkContactMgr* mgr) {
    hkTriangleCapsuleAgent* agent = new hkTriangleCapsuleAgent;
    agent->m_contactMgr = mgr;
    agent->m_contactPointId[0] = HK_INVALID_CONTACT_POINT;
    agent->m_contactPointId[1] = HK_INVALID_CONTACT_POINT;
    agent->m_contactPointId[2] = HK_INVALID_CONTACT_POINT;
    hkCollideTriangleUtil_setupCache_0019DC80(hkTriangleVerticesA(bodyA.m_shape), &agent->m_cache);
    return agent;
}

// ---- the manifold ------------------------------------------------------------------------------
// One point from the closest points of the capsule's axis and a triangle edge
// (the edge loop of the manifold): the point on the edge pushed out by the
// triangle's radius along the normal facing the capsule.
static inline __attribute__((always_inline)) void
hkCapsTri_edgePoint(const hkVector4* planes, int edge, f32 triRadius, f32 radiusSum, hkQuadReal edgeVec,
                    hkQuadReal axis, int flags, hkClosestLineSegLineSegResult& seg, hkCapsuleManifoldPointA* out) {
    hkQuadReal dir;
    if (flags == 0) {
        dir = hkCrossA(axis, edgeVec);
    } else if (!(seg.m_distanceSquared <= g_hkCapsTriEps_002B0BA0)) {
        dir = seg.m_closestAminusB.m_quad;
    } else {
        ((f32*)&seg.m_closestAminusB)[0] = ((const f32*)&planes[0])[edge];
        ((f32*)&seg.m_closestAminusB)[1] = ((const f32*)&planes[1])[edge];
        ((f32*)&seg.m_closestAminusB)[2] = ((const f32*)&planes[2])[edge];
        dir = hkCrossA(axis, edgeVec);
        f32 len2 = hkDot3A(dir, dir);
        ((f32*)&seg.m_closestAminusB)[3] = 0.0f;
        if (len2 <= g_hkCapsTriEps_002B0BA0)
            dir = seg.m_closestAminusB.m_quad;
    }
    hkQuadReal n = hkQuadSplat(hkInvLenA(hkDot3A(dir, dir))) * dir;
    f32 d = hkDot3A(n, seg.m_closestAminusB.m_quad);
    x87 dd = d;
    if (d < g_hkZeroF_0027ECCC) {
        n = hkNegA(n);
        dd = -(x87)d;
    }
    f32 x = (f32)((x87)triRadius - dd);
    hkQuadReal p = seg.m_closestPointA.m_quad + hkQuadSplat(x) * n;
    p[3] = (f32)(dd - radiusSum);
    out->m_contact.m_position.m_quad = p;
    out->m_contact.m_separatingNormal.m_quad = n;
}

static inline __attribute__((always_inline)) void
hkCapsTri_manifold(const hkCdBody& capsuleBody, const hkCdBody& triBody, const hkCollisionInput& input,
                   const hkTriangleCacheA* cache, int welding, hkCapsuleManifoldPointA* out) {
    const hkCapsuleShape* capsule = (const hkCapsuleShape*)capsuleBody.m_shape;
    const hkShape* tri = triBody.m_shape;

    hkVector4 capsuleWorld[2];
    const hkVector4* cv = &capsule->m_vertexA;
    for (int i = 0; i < 2; i++)
        capsuleWorld[i].m_quad = hkTransformPosA(capsuleBody.getTransform(), cv[i].m_quad);
    hkVector4 triWorld[3];
    const hkVector4* tv = hkTriangleVerticesA(tri);
    for (int i = 0; i < 3; i++)
        triWorld[i].m_quad = hkTransformPosA(triBody.getTransform(), tv[i].m_quad);

    hkVector4 normal;
    hkVector4 planes[4];
    hkCollideTriangleUtil_calcPlanes_0019DE50(triWorld, cache, planes, &normal);

    // The end points' edge-plane values (x, y, z) and heights above the plane (w).
    hkQuadReal a = capsuleWorld[0].m_quad;
    hkQuadReal b = capsuleWorld[1].m_quad;
    hkVector4 d[2];
    d[0].m_quad = a - triWorld[0].m_quad;
    d[1].m_quad = b - triWorld[0].m_quad;
    for (int i = 0; i < 2; i++) {
        hkQuadReal v = d[i].m_quad;
        hkQuadReal z = planes[2].m_quad * HK_SPLAT(v, 2) + planes[3].m_quad;
        hkQuadReal y = planes[1].m_quad * HK_SPLAT(v, 1);
        hkQuadReal x = planes[0].m_quad * HK_SPLAT(v, 0);
        d[i].m_quad = (x + y) + z;
    }
    hkQuadReal dA = d[0].m_quad;
    hkQuadReal dB = d[1].m_quad;

    f32 radiusSum = (f32)((x87)hkConvexRadius(capsule) + hkTriangleRadiusA(tri));
    x87 maxDist = (x87)radiusSum + input.m_tolerance;
    ((u32*)&out[0].m_contact.m_position)[3] = kFltMaxBits;
    ((u32*)&out[1].m_contact.m_position)[3] = kFltMaxBits;
    ((u32*)&out[2].m_contact.m_position)[3] = kFltMaxBits;
    hkQuadReal md = hkQuadSplat((f32)maxDist);
    int outB = hkSignMaskA((hkQuadReal)(md < dB));
    int outA = hkSignMaskA((hkQuadReal)(md < dA));
    if (outA & outB)
        return;
    x87 negMaxDist = -maxDist;
    if (dA[3] < negMaxDist && dB[3] < negMaxDist)
        return;

    int signs[2];
    signs[0] = hkSignMaskA(dA);
    signs[1] = hkSignMaskA(dB);
    hkQuadReal ones = g_hkQuadOne_002B09F0.m_quad;
    if ((signs[0] ^ signs[1]) & 8) {
        // The axis crosses the triangle's plane: inside the triangle?
        f32 t = (f32)((x87)dA[3] / ((x87)dA[3] - dB[3]));
        hkQuadReal at = (ones - hkQuadSplat(t)) * dA + hkQuadSplat(t) * dB;
        if ((hkSignMaskA(at) & 7) == 7) {
            hkQuadReal n = normal.m_quad;
            hkCapsuleManifoldPointA* p = &out[1];
            ((u32*)&p->m_contact.m_position)[3] = kNegFltMaxBits;
            for (int k = 0; k < 2; k++) {
                if ((signs[k] & 7) != 7)
                    continue;
                x87 dist = -__builtin_fabsl((x87)d[k].m_quad[3]) - radiusSum;
                if (!(dist > ((f32*)&p->m_contact.m_position)[3]))
                    continue;
                f32 x;
                if (signs[k] & 8) {
                    p->m_contact.m_separatingNormal.m_quad = n;
                    x = (f32)((x87)hkTriangleRadiusA(tri) - d[k].m_quad[3]);
                } else {
                    p->m_contact.m_separatingNormal.m_quad = hkNegA(n);
                    x = (f32)(-(x87)hkTriangleRadiusA(tri) - d[k].m_quad[3]);
                }
                hkQuadReal pos = capsuleWorld[k].m_quad + hkQuadSplat(x) * n;
                pos[3] = (f32)dist;
                p->m_contact.m_position.m_quad = pos;
            }
            // The axis against the triangle's edge lines.
            hkVector4 delta;
            delta.m_quad = dB - dA;
            x87 dw2 = (x87)delta.m_quad[3] * delta.m_quad[3];
            for (int j = 0; j < 3; j++) {
                f32 dj = delta.m_quad[j];
                x87 inv = g_hkOneF_0027ECD0 / ((x87)dj * dj + dw2);
                x87 c = (x87)dA[3] * dj - (x87)delta.m_quad[3] * dA[j];
                f32 e = (f32)(c * c * inv);
                x87 s = (x87)radiusSum + ((f32*)&p->m_contact.m_position)[3];
                if (!(e < s * s))
                    continue;
                f32 u = (f32)-(((x87)delta.m_quad[3] * dA[3] + (x87)dj * dA[j]) * inv);
                if (!(u > g_hkCapsTriMinU_00283BC4))
                    continue;
                if (!(u < g_hkCapsTriMaxU_002B0BA4))
                    continue;
                hkVector4 edgeNormal;
                ((f32*)&edgeNormal)[0] = ((const f32*)&planes[0])[j];
                ((f32*)&edgeNormal)[1] = ((const f32*)&planes[1])[j];
                ((f32*)&edgeNormal)[2] = ((const f32*)&planes[2])[j];
                ((f32*)&edgeNormal)[3] = 0.0f;
                f32 dwS = delta.m_quad[3];
                f32 djS = dj;
                if (delta.m_quad[3] < g_hkZeroF_0027ECCC) {
                    dwS = -delta.m_quad[3];
                    djS = -dj;
                }
                f32 negDj = -djS;
                x87 sq = hkFsqrt(e);
                hkQuadReal dir = hkQuadSplat(dwS) * edgeNormal.m_quad + hkQuadSplat(negDj) * n;
                hkQuadReal nn = hkQuadSplat(hkInvLenA(hkDot3A(dir, dir))) * dir;
                p->m_contact.m_separatingNormal.m_quad = nn;
                x87 negSq = -sq;
                f32 x = (f32)((x87)hkTriangleRadiusA(tri) - negSq);
                x87 dist = negSq - radiusSum;
                hkQuadReal pos = ((ones - hkQuadSplat(u)) * a + hkQuadSplat(u) * b) + hkQuadSplat(x) * nn;
                pos[3] = (f32)dist;
                p->m_contact.m_position.m_quad = pos;
            }
            return;
        }
    }

    int combined = signs[0] | signs[1];
    hkQuadReal axis = b - a;
    int k = 0;
    bool single = false;
    if ((combined & 7) != 7) {
        if (welding) {
            // Every triangle edge the capsule is not inside of, as a capsule.
            f32 tol = input.m_tolerance;
            ((f32*)&out[0].m_contact.m_position)[3] = tol;
            ((f32*)&out[1].m_contact.m_position)[3] = tol;
            ((f32*)&out[2].m_contact.m_position)[3] = tol;
            hkVector4 seg[2];
            VectorConstructorIterator_00011087(seg, sizeof(hkVector4), 2, (void*)&hkVector4_ctor_000FA33B);
            for (int j = 0, bit = 1; j < 3; j++, bit <<= 1) {
                if (combined & bit)
                    continue;
                seg[0] = triWorld[g_hkTriangleEdgeVertex_002B17FC[j + 2]];
                seg[1] = triWorld[g_hkTriangleEdgeVertex_002B17FC[j]];
                hkCapsuleCapsule_calcManifold(capsuleBody, seg, hkTriangleRadiusA(tri), out);
            }
            return;
        }
        single = true;
        goto edges;
    }
    for (;;) {
        // The end points over the triangle.
        if (k >= 2)
            return;
        if ((signs[k] & 7) != 7)
            goto edges;
        {
            x87 triR = hkTriangleRadiusA(tri);
            hkQuadReal pos;
            if (signs[k] & 8) {
                f32 x = (f32)(-triR - d[k].m_quad[3]);
                pos = capsuleWorld[k].m_quad + hkQuadSplat(x) * normal.m_quad;
                pos[3] = (f32)(-(x87)d[k].m_quad[3] - radiusSum);
                out->m_contact.m_position.m_quad = pos;
                out->m_contact.m_separatingNormal.m_quad = hkNegA(normal.m_quad);
            } else {
                f32 x = (f32)(triR - d[k].m_quad[3]);
                pos = capsuleWorld[k].m_quad + hkQuadSplat(x) * normal.m_quad;
                pos[3] = (f32)((x87)d[k].m_quad[3] - radiusSum);
                out->m_contact.m_position.m_quad = pos;
                out->m_contact.m_separatingNormal.m_quad = normal.m_quad;
            }
            out++;
            k++;
            continue;
        }
    edges:
        // The axis against the edges outside of which the end point (or the
        // whole capsule) lies.
        for (int j = 0, bit = 1; j < 3; j++, bit <<= 1) {
            if (single) {
                if (signs[0] & signs[1] & bit)
                    continue;
            } else if (signs[k] & bit) {
                continue;
            }
            const hkVector4& v2 = triWorld[g_hkTriangleEdgeVertex_002B17FC[j + 2]];
            hkVector4 edgeVec;
            edgeVec.m_quad = triWorld[g_hkTriangleEdgeVertex_002B17FC[j]].m_quad - v2.m_quad;
            hkVector4 axisV;
            axisV.m_quad = axis;
            hkClosestLineSegLineSegResult seg;
            int flags = hkLineSegmentUtil_closestLineSegLineSeg(capsuleWorld[0], axisV, v2, edgeVec, seg);
            x87 s = (x87)radiusSum + ((f32*)&out->m_contact.m_position)[3];
            if (!(seg.m_distanceSquared < s * s))
                continue;
            if (flags & (1 << k)) {
                if (!single)
                    continue;
                k = 1;
            }
            hkCapsTri_edgePoint(planes, j, hkTriangleRadiusA(tri), radiusSum, edgeVec.m_quad, axis, flags, seg, out);
        }
        if (single)
            return;
        out++;
        k++;
    }
}

// The manifold of a capsule body and a triangle body for the welding agents
// (0x00186970 / 0x00187960 / 0x00188E30 pass `welding` = 1): up to three points
// in out[0..2] (w = distance, FLT_MAX for none).
// PON_TEST: args=ptr,ptr,ptr,ptr,{0|1},ptr ret=void seeds=768 use=ctbodies use=ctcache
// PON_TEST: execute=0x0019DE50 execute=0x0019D7C0 execute=0x00011087
// PON_TEST: deref=0x0018DA70:1:0x20
PON_FUNC(0x00189820) void hkCapsuleTriangle_calcManifold(const hkCdBody& capsuleBody, const hkCdBody& triangleBody,
                                                         const hkCollisionInput& input, const hkTriangleCacheA* cache,
                                                         int welding, hkCapsuleManifoldPointA* out) {
    hkCapsTri_manifold(capsuleBody, triangleBody, input, cache, welding, out);
}

// ---- the agent's queries -------------------------------------------------------------------------
extern const char g_hkTimerCapsuleTri_002B0BA8[];        // "TtCapsuleTri"
extern const char g_hkTimerCapsuleTriangle_002B0BB8[];   // "TtCapsuleTriangle"
PON_REF(0x002B0BA8, &g_hkTimerCapsuleTri_002B0BA8);
PON_REF(0x002B0BB8, &g_hkTimerCapsuleTriangle_002B0BB8);
// The distance a point behind the triangle is given (-0.2).
static const u32 kBehindDistanceBits = 0xBE4CCCCD;

static inline f32& hkPointDistA(hkCapsuleManifoldPointA& p) {
    return ((f32*)&p.m_contact.m_position)[3];
}

// The closest of the first two manifold points, if within the tolerance.
static inline __attribute__((always_inline)) void
hkCapsTri_getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                           const hkTriangleCacheA* cache, hkCdPointCollector& collector) {
    hkCdPoint cp;
    cp.m_cdBodyA = &bodyA;
    cp.m_cdBodyB = &bodyB;
    hkCapsuleManifoldPointA points[3];
    hkCapsTri_manifold(bodyA, bodyB, input, cache, 0, points);
    if (hkPointDistA(points[0]) < hkPointDistA(points[1])) {
        if (!(hkPointDistA(points[0]) < input.m_tolerance))
            return;
        cp.m_contact = points[0].m_contact;
    } else {
        if (!(hkPointDistA(points[1]) < input.m_tolerance))
            return;
        cp.m_contact = points[1].m_contact;
    }
    collector.addCdPoint(cp);
}

// The pair when one of the first two manifold points penetrates.
static inline __attribute__((always_inline)) void
hkCapsTri_getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                          const hkTriangleCacheA* cache, hkCdBodyPairCollector& collector) {
    hkCapsuleManifoldPointA points[3];
    hkCapsTri_manifold(bodyA, bodyB, input, cache, 0, points);
    if (hkPointDistA(points[0]) < g_hkZeroF_0027ECCC || hkPointDistA(points[1]) < g_hkZeroF_0027ECCC)
        collector.addCdBodyPair(bodyA, bodyB);
}

// Slot 4: the manifold (welding the edges), each point within the tolerance
// kept with a contact point id. A point whose normal faces away from the
// triangle's front is moved to the front at distance -0.2.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void seeds=768 use=ctbodies use=mgr use=result use=timer
// PON_TEST: poke=0x4F000114:0x3F3504F3 poke=0x4F000118:0x3F800000 poke=0x4F00011C:0x3F800000
// PON_TEST: poke=0x4F000120:0x3F800000 poke=0x4F000124:0x3F800000
// PON_TEST: poke=0x4F00010C:{0xFFFFFFFF|0x00020001|0xFFFF0003} poke=0x4F000110:{0xFFFF|4}
// PON_TEST: stub=0x5A530004:{0|5|0xFFFF|7} deref=0x5A530004:3:0x20
// PON_TEST: execute=0x0019DE50 execute=0x0019D7C0 execute=0x00011087 deref=0x0018DA70:1:0x20
PON_FUNC(0x0018A1F0) void hkCapsuleTriangleAgent::processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                   const hkCollisionInput& input,
                                                                   hkProcessCollisionOutput& result) {
    hkMonitorTimer(g_hkTimerCapsuleTri_002B0BA8);
    hkCapsuleManifoldPointA points[3];
    hkCapsTri_manifold(bodyA, bodyB, input, &m_cache, 1, points);

    hkVector4 tv[3];
    const hkVector4* v = hkTriangleVerticesA(bodyB.m_shape);
    for (int i = 0; i < 3; i++)
        tv[i].m_quad = hkTransformPosA(bodyB.getTransform(), v[i].m_quad);
    hkQuadReal front = hkCrossA(tv[1].m_quad - tv[0].m_quad, tv[2].m_quad - tv[1].m_quad);
    bool normalized = false;
    for (int i = 0; i < 3; i++) {
        hkCapsuleManifoldPointA& p = points[i];
        u16& id = m_contactPointId[i];
        if (hkPointDistA(p) < input.m_tolerance) {
            if (hkDot3A(front, p.m_contact.m_separatingNormal.m_quad) < g_hkZeroF_0027ECCC) {
                *(u32*)&hkPointDistA(p) = kBehindDistanceBits;
                if (!normalized) {
                    front = hkQuadSplat(hkInvLenA(hkDot3A(front, front))) * front;
                    normalized = true;
                }
                p.m_contact.m_separatingNormal.m_quad = front;
            }
            if (id == HK_INVALID_CONTACT_POINT) {
                id = m_contactMgr->addContactPoint(bodyA, bodyB, input, *(hkProcessCdPoint*)&p);
                if (id == HK_INVALID_CONTACT_POINT)
                    continue;
            }
            hkArray<hkProcessCdPoint>* out = result.m_contactPoints;
            if (out->m_size == (out->m_capacityAndFlags & 0x7FFFFFFF))
                hkArrayUtil::reserveMore(out, sizeof(hkProcessCdPoint));
            hkProcessCdPoint* q = &out->m_data[out->m_size];
            out->m_size++;
            q->m_contact = p.m_contact;
            q->m_contactPointId = id;
        } else if (id != HK_INVALID_CONTACT_POINT) {
            m_contactMgr->removeContactPoint(id);
            id = HK_INVALID_CONTACT_POINT;
        }
    }
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// Slot 2.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void seeds=768 use=ctbodies use=collector use=timer
// PON_TEST: poke=0x4F000114:0x3F3504F3 poke=0x4F000118:0x3F800000 poke=0x4F00011C:0x3F800000
// PON_TEST: poke=0x4F000120:0x3F800000 poke=0x4F000124:0x3F800000
// PON_TEST: execute=0x0019DE50 execute=0x0019D7C0 deref=0x5A510004:0:0x28
PON_FUNC(0x0018AE50) void hkCapsuleTriangleAgent::getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                   const hkCollisionInput& input,
                                                                   hkCdPointCollector& collector) {
    hkMonitorTimer(g_hkTimerCapsuleTriangle_002B0BB8);
    hkCapsTri_getClosestPoints(bodyA, bodyB, input, &m_cache, collector);
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// The registered function: the triangle's cache is computed on the stack.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=void seeds=768 use=ctbodies use=collector use=timer
// PON_TEST: execute=0x0019DC80 execute=0x0019DE50 execute=0x0019D7C0 deref=0x5A510004:0:0x28
PON_FUNC(0x0018B8B0) void hkCapsuleTriangleAgent::staticGetClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                        const hkCollisionInput& input,
                                                                        hkCdPointCollector& collector) {
    hkMonitorTimer(g_hkTimerCapsuleTriangle_002B0BB8);
    hkTriangleCacheA cache;
    hkCollideTriangleUtil_setupCache_0019DC80(hkTriangleVerticesA(bodyB.m_shape), &cache);
    hkCapsTri_getClosestPoints(bodyA, bodyB, input, &cache, collector);
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// Slot 1.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void seeds=768 use=ctbodies use=pairs use=timer
// PON_TEST: poke=0x4F000114:0x3F3504F3 poke=0x4F000118:0x3F800000 poke=0x4F00011C:0x3F800000
// PON_TEST: poke=0x4F000120:0x3F800000 poke=0x4F000124:0x3F800000
// PON_TEST: execute=0x0019DE50 execute=0x0019D7C0
PON_FUNC(0x0018C320) void hkCapsuleTriangleAgent::getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                  const hkCollisionInput& input,
                                                                  hkCdBodyPairCollector& collector) {
    hkMonitorTimer(g_hkTimerCapsuleTriangle_002B0BB8);
    hkCapsTri_getPenetrations(bodyA, bodyB, input, &m_cache, collector);
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void seeds=768 use=ctbodies use=pairs use=timer
// PON_TEST: execute=0x0019DC80 execute=0x0019DE50 execute=0x0019D7C0
PON_FUNC(0x0018CD00) void hkCapsuleTriangleAgent::staticGetPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                       const hkCollisionInput& input,
                                                                       hkCdBodyPairCollector& collector) {
    hkMonitorTimer(g_hkTimerCapsuleTriangle_002B0BB8);
    hkTriangleCacheA cache;
    hkCollideTriangleUtil_setupCache_0019DC80(hkTriangleVerticesA(bodyB.m_shape), &cache);
    hkCapsTri_getPenetrations(bodyA, bodyB, input, &cache, collector);
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// ---- the swapped agent ------------------------------------------------------------------------
// Slot 1: the capsule-triangle query with the bodies exchanged.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void deref=0x0018C320:3:5 deref=0x0018C320:3@8:4
PON_FUNC(0x0018D6E0) void hkTriangleCapsuleAgent::getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                  const hkCollisionInput& input,
                                                                  hkCdBodyPairCollector& collector) {
    hkFlippedPairCollectorA flip(&collector);
    hkCapsuleTriangleAgent::getPenetrations(bodyB, bodyA, input, (hkCdBodyPairCollector&)flip);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void deref=0x0018CD00:3:5 deref=0x0018CD00:3@8:4
PON_FUNC(0x0018D740) void hkTriangleCapsuleAgent::staticGetPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                        const hkCollisionInput& input,
                                                                        hkCdBodyPairCollector& collector) {
    hkFlippedPairCollectorA flip(&collector);
    hkCapsuleTriangleAgent::staticGetPenetrations(bodyB, bodyA, input, (hkCdBodyPairCollector&)flip);
}

// Slot 2.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void deref=0x0018AE50:3:0xC
PON_FUNC(0x0018D7A0) void hkTriangleCapsuleAgent::getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                   const hkCollisionInput& input,
                                                                   hkCdPointCollector& collector) {
    hkFlippedPointCollectorA flip(&collector);
    hkCapsuleTriangleAgent::getClosestPoints(bodyB, bodyA, input, (hkCdPointCollector&)flip);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void deref=0x0018B8B0:3:0xC
PON_FUNC(0x0018D800) void hkTriangleCapsuleAgent::staticGetClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                         const hkCollisionInput& input,
                                                                         hkCdPointCollector& collector) {
    hkFlippedPointCollectorA flip(&collector);
    hkCapsuleTriangleAgent::staticGetClosestPoints(bodyB, bodyA, input, (hkCdPointCollector&)flip);
}

// The registered linear cast: the generic cast with the bodies exchanged and the
// path reversed; the hits are moved back along the path.
// PON_TEST: args=ptr,ptr,ptr,ptr,{0|ptr} ret=void
// PON_TEST: deref=0x0019E350:2:0x28 deref=0x0019E350:3:8 deref=0x0019E350:3@0x10:0x14
// PON_TEST: deref=0x0019E350:4@0x10:0x14
PON_FUNC(0x0018D860) void hkTriangleCapsuleAgent::staticLinearCast(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                   const hkCollisionInput& input,
                                                                   hkCdPointCollector& collector,
                                                                   hkCdPointCollector* startCollector) {
    const hkLinearCastInputA& in = (const hkLinearCastInputA&)input;
    hkLinearCastInputA flipped;
    flipped.m_00[0] = in.m_00[0];
    flipped.m_00[1] = in.m_00[1];
    flipped.m_00[2] = in.m_00[2];
    flipped.m_00[3] = in.m_00[3];
    flipped.m_20 = in.m_20;
    flipped.m_24 = in.m_24;
    flipped.m_path.m_quad = hkNegA(in.m_path.m_quad);
    hkFlippedCastCollectorA castCollector(&collector, in.m_path);
    if (startCollector) {
        hkFlippedCastCollectorA startFlip(startCollector, in.m_path);
        hkAgent_linearCastByClosestPoints_0019E350(bodyB, bodyA, (const hkCollisionInput&)flipped,
                                                   (hkCdPointCollector&)castCollector, (hkCdPointCollector*)&startFlip);
    } else {
        hkAgent_linearCastByClosestPoints_0019E350(bodyB, bodyA, (const hkCollisionInput&)flipped,
                                                   (hkCdPointCollector&)castCollector, NULL);
    }
}

// Slot 4: the capsule-triangle processCollision with the bodies exchanged;
// the normals of the points it added are negated.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void seeds=128 use=result
// PON_TEST: out=0x0018A1F0:*0x4D000004:{1|2|3|4} poke=0x4D100010:{0x3F800000|0} poke=0x4D100044:{0xBF800000|0x80000000}
// PON_TEST: poke=0x4D100078:{0x3F000000|0} poke=0x4D1000A0:0x3F800000
PON_FUNC(0x0018D960) void hkTriangleCapsuleAgent::processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                   const hkCollisionInput& input,
                                                                   hkProcessCollisionOutput& result) {
    int first = result.m_contactPoints->m_size;
    hkCapsuleTriangleAgent::processCollision(bodyB, bodyA, input, result);
    for (int i = first; i < result.m_contactPoints->m_size; i++) {
        hkVector4& n = result.m_contactPoints->m_data[i].m_contact.m_separatingNormal;
        n.m_quad = hkNegA(n.m_quad);
    }
}

// Capsule (7) against triangle (5) and the reverse.
// PON_TEST: args=ptr ret=void deref=0x00197970:0:0x10
PON_FUNC(0x0018D9C0) void hkCapsuleTriangleAgent::registerAgent(hkCollisionDispatcher* dispatcher) {
    hkCollisionAgentFuncs f;
    f.m_createFunc = createTriangleCapsuleAgent;
    f.m_getPenetrationsFunc = hkTriangleCapsuleAgent::staticGetPenetrations;
    f.m_getClosestPointsFunc = hkTriangleCapsuleAgent::staticGetClosestPoints;
    f.m_linearCastFunc = hkTriangleCapsuleAgent::staticLinearCast;
    hkCollisionDispatcher_registerCollisionAgent_00197970(dispatcher, &f, 5, 7);
    f.m_createFunc = createCapsuleTriangleAgent;
    f.m_getPenetrationsFunc = staticGetPenetrations;
    f.m_getClosestPointsFunc = staticGetClosestPoints;
    f.m_linearCastFunc = hkAgent_linearCastByClosestPoints_0019E350;
    hkCollisionDispatcher_registerCollisionAgent_00197970(dispatcher, &f, 7, 5);
}
