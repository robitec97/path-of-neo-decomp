// hkCapsuleCapsuleAgent.cpp - Havok library (hkcollide): the capsule-capsule
// collision agent (0x0018DA30-0x0018F468). Timer name "TtCapsCaps"
// (0x002B0BF0); vftable 0x002B0BD0 (slot 5 the capsule-triangle agent's
// cleanup 0x001896B0, which releases three contact points). Registered for
// (capsule 7, capsule 7) by 0x0018F430. The manifold of a capsule against a
// segment (0x0018DA70) also serves the capsule-triangle agent's welded edges.
// Names are hypotheses following the timer and Havok's agent interface.
//
// Float code: SSE vectors; scalar steps on the x87 stack (53-bit precision)
// written with x87 and rounded where the original stores a float. The
// parallel case keeps its parameters on the x87 stack across both ends.
#include "havok/hkcollide/agent/hkAgentLibA.h"
#include "havok/hkcollide/hkCollideMathUtil.h"

extern const char g_hkTimerCapsCaps_002B0BF0[];   // "TtCapsCaps"
PON_REF(0x002B0BF0, &g_hkTimerCapsCaps_002B0BF0);
// The squared length below which a direction counts as zero (FLT_EPSILON), the
// parallel threshold factor (0.2) and 2^-20 (.rdata).
extern const f32 g_hkCapsCapsEps_002B0BCC;
extern const f32 g_hkCapsCapsParallel_002828DC;
extern const f32 g_hkCapsCapsDenomEps_002AC464;
PON_REF(0x002B0BCC, &g_hkCapsCapsEps_002B0BCC);
PON_REF(0x002828DC, &g_hkCapsCapsParallel_002828DC);
PON_REF(0x002AC464, &g_hkCapsCapsDenomEps_002AC464);

class hkCapsuleCapsuleAgent : public hkCollisionAgent {
public:
    static hkCollisionAgent* createCapsuleCapsuleAgent(const hkCdBody& bodyA, const hkCdBody& bodyB,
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

    u16 m_contactPointId[3];   // 0x0C
};
PON_SIZE(hkCapsuleCapsuleAgent, 0x14);

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// PON_FIXTURE timer: poke=0x003969DC:0x4C000000 poke=0x003969E0:{0x4C000100|0x4C000000|0x4C00000C}
// PON_FIXTURE collector: poke=0x40300100:0x4A510000 poke=0x4A510004:0x5A510004
// PON_FIXTURE pairs: poke=0x40300100:0x4A520000 poke=0x4A520004:0x5A520004
// PON_FIXTURE result: poke=0x40300100:0x4D000000 poke=0x4D000000:0x4D100000 poke=0x4D000004:{0|1|2}
// PON_FIXTURE result: poke=0x4D000008:{2|3|8|0x80000003}
// PON_FIXTURE mgr: poke=0x4F000108:0x4C800000 poke=0x4C800000:0x4A530000
// PON_FIXTURE mgr: poke=0x4A530004:0x5A530004 poke=0x4A530008:0x5A530008
// "capA": body A (0x40000100) is a capsule (shape 0x4B000000, identity motion
// 0x4B100000 with a translation).
// PON_FIXTURE capA: poke=0x40000100:0x4B000000 poke=0x40000108:0x4B100000
// PON_FIXTURE capA: poke=0x4B00000C:{0x3DCCCCCD|0x3E800000|0x3F000000}
// PON_FIXTURE capA: poke=0x4B000010:{0|0x3F800000|0xBF000000} poke=0x4B000014:{0|0x3E4CCCCD|0x3F000000}
// PON_FIXTURE capA: poke=0x4B000018:{0|0x3E99999A} poke=0x4B00001C:0
// PON_FIXTURE capA: poke=0x4B000020:{0x3F800000|0|0x40000000|0xBF000000} poke=0x4B000024:{0|0x3F000000|0x3E4CCCCD}
// PON_FIXTURE capA: poke=0x4B000028:{0|0x3E99999A|0x3F800000} poke=0x4B00002C:0
// PON_FIXTURE capA: poke=0x4B100020:0x3F800000 poke=0x4B100024:0 poke=0x4B100028:0 poke=0x4B10002C:0
// PON_FIXTURE capA: poke=0x4B100030:0 poke=0x4B100034:0x3F800000 poke=0x4B100038:0 poke=0x4B10003C:0
// PON_FIXTURE capA: poke=0x4B100040:0 poke=0x4B100044:0 poke=0x4B100048:0x3F800000 poke=0x4B10004C:0
// PON_FIXTURE capA: poke=0x4B100050:0 poke=0x4B100054:{0|0x3DCCCCCD|0x3F000000} poke=0x4B100058:0 poke=0x4B10005C:0
// "capB": body B (0x40100100) likewise (shape 0x4B200000, motion 0x4B300000).
// PON_FIXTURE capB: poke=0x40100100:0x4B200000 poke=0x40100108:0x4B300000
// PON_FIXTURE capB: poke=0x4B20000C:{0x3DCCCCCD|0x3E800000|0}
// PON_FIXTURE capB: poke=0x4B200010:{0|0x3F800000|0xBF800000} poke=0x4B200014:{0x3E99999A|0x3F000000|0}
// PON_FIXTURE capB: poke=0x4B200018:{0|0x3E4CCCCD} poke=0x4B20001C:0
// PON_FIXTURE capB: poke=0x4B200020:{0x3F800000|0x40000000|0} poke=0x4B200024:{0x3E99999A|0x3F000000|0x3F800000}
// PON_FIXTURE capB: poke=0x4B200028:{0|0x3E4CCCCD|0x3E99999A} poke=0x4B20002C:0
// PON_FIXTURE capB: poke=0x4B300020:0x3F800000 poke=0x4B300024:0 poke=0x4B300028:0 poke=0x4B30002C:0
// PON_FIXTURE capB: poke=0x4B300030:0 poke=0x4B300034:0x3F800000 poke=0x4B300038:0 poke=0x4B30003C:0
// PON_FIXTURE capB: poke=0x4B300040:0 poke=0x4B300044:0 poke=0x4B300048:0x3F800000 poke=0x4B30004C:0
// PON_FIXTURE capB: poke=0x4B300050:0 poke=0x4B300054:0 poke=0x4B300058:0 poke=0x4B30005C:0
// PON_FIXTURE capB: poke=0x40200108:{0x3DCCCCCD|0x3F000000|0}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=ptr use=mem stub=0x00182EE0:{0x4C000000}
PON_FUNC(0x0018DA30) hkCollisionAgent* hkCapsuleCapsuleAgent::createCapsuleCapsuleAgent(const hkCdBody&,
                                                                                       const hkCdBody&,
                                                                                       const hkCollisionInput&,
                                                                                       hkContactMgr* mgr) {
    hkCapsuleCapsuleAgent* agent = new hkCapsuleCapsuleAgent;
    agent->m_contactMgr = mgr;
    agent->m_contactPointId[0] = HK_INVALID_CONTACT_POINT;
    agent->m_contactPointId[1] = HK_INVALID_CONTACT_POINT;
    agent->m_contactPointId[2] = HK_INVALID_CONTACT_POINT;
    return agent;
}

// A unit-free vector perpendicular to `dir` (the smallest component zeroed,
// the other two swapped with one negated).
static inline __attribute__((always_inline)) void hkCapsCaps_perpendicular(const hkVector4& dir, hkVector4& out) {
    const f32* d = (const f32*)&dir;
    f32* n = (f32*)&out;
    x87 ax = __builtin_fabsl((x87)d[0]);
    f32 ay = (f32)__builtin_fabsl((x87)d[1]);
    f32 az = (f32)__builtin_fabsl((x87)d[2]);
    int i = 0, j = 1, k = 2;
    x87 m = ax;
    if (ay < ax) {
        j = 0;
        m = ay;
        i = 1;
    }
    if (az < m) {
        k = i;
        i = 2;
    }
    n[i] = 0.0f;
    *(u32*)&n[j] = *(const u32*)&d[k];
    n[k] = (f32)-(x87)d[j];
}

static inline f32& hkPointDistCC(hkCapsuleManifoldPointA& p) {
    return ((f32*)&p.m_contact.m_position)[3];
}

// The manifold of a capsule body against a segment with a radius: the closest
// points (out[0]) and, for nearly parallel axes, the two ends' points (out[1],
// out[2]). A point is written only when it is closer than out[i]'s distance.
static inline __attribute__((always_inline)) void
hkCapsCaps_manifold(const hkCdBody& capsuleBody, const hkVector4* segment, f32 radius,
                    hkCapsuleManifoldPointA* out) {
    const hkCapsuleShape* capsule = (const hkCapsuleShape*)capsuleBody.m_shape;
    hkVector4 capW[2];
    const hkVector4* cv = &capsule->m_vertexA;
    for (int i = 0; i < 2; i++)
        capW[i].m_quad = hkTransformPosA(capsuleBody.getTransform(), cv[i].m_quad);

    hkQuadReal capStart = capW[0].m_quad;
    hkQuadReal segStart = segment[0].m_quad;
    hkQuadReal segDir = segment[1].m_quad - segStart;
    hkVector4 capDirV;
    capDirV.m_quad = capW[1].m_quad - capStart;
    f32 b = hkDot3A(capDirV.m_quad, segDir);
    f32 bS = b;
    if (b < g_hkZeroF_0027ECCC) {
        capDirV.m_quad = hkNegA(capDirV.m_quad);
        bS = (f32)-(x87)b;
        hkQuadReal t = capW[1].m_quad;
        capW[1].m_quad = capStart;
        capStart = t;
    }
    hkQuadReal capDir = capDirV.m_quad;
    hkQuadReal r = segStart - capStart;
    f32 e1 = hkDot3A(capDir, r);
    f32 e2 = hkDot3A(segDir, r);
    f32 a = hkDot3A(capDir, capDir);
    f32 c = hkDot3A(segDir, segDir);

    f32 acF = (f32)((x87)c * a);
    f32 bbF = (f32)((x87)bS * bS);
    x87 D = __builtin_fabsl((x87)acF - bbF);
    x87 num = (x87)c * e1 - (x87)e2 * bS;
    f32 numF = (f32)num;
    x87 t;
    int flags;
    if (D * D <= num * D) {
        t = g_hkOneF_0027ECD0;
        flags = 1;
    } else if (numF <= g_hkZeroF_0027ECCC) {
        t = g_hkZeroF_0027ECCC;
        flags = 2;
    } else if (!(D > ((x87)__builtin_fabsl((x87)acF) + bbF) * g_hkCapsCapsDenomEps_002AC464)) {
        t = g_hkOneF_0027ECD0;
        flags = 1;
    } else {
        t = (x87)numF / D;
        flags = 0;
    }
    x87 uRaw = (x87)bS * t - e2;
    f32 u = (f32)uRaw;
    bool clampedU = true;
    if (uRaw >= c) {
        u = 1.0f;
        flags = 4;
    } else if (u <= g_hkZeroF_0027ECCC) {
        u = 0.0f;
        flags = 8;
    } else {
        u = (f32)((x87)u / c);
        clampedU = false;
    }
    if (clampedU) {
        x87 tRaw = (x87)u * bS + e1;
        f32 tF = (f32)tRaw;
        if (tRaw <= g_hkZeroF_0027ECCC) {
            flags |= 2;
            t = g_hkZeroF_0027ECCC;
        } else if (tF >= a) {
            flags |= 1;
            t = g_hkOneF_0027ECD0;
        } else {
            t = (x87)tF / a;
        }
    }
    f32 tFinal = (f32)t;

    // The closest points.
    x87 rr = (x87)radius + capsule->m_radius;
    hkQuadReal onCap = capStart + hkQuadSplat(tFinal) * capDir;
    x87 s0 = rr + hkPointDistCC(out[0]);
    hkQuadReal onSeg = segStart + hkQuadSplat(u) * segDir;
    hkQuadReal diff = onCap - onSeg;
    f32 dsq = hkDot3A(diff, diff);
    if (!(dsq < s0 * s0))
        return;
    out[0].m_contact.m_separatingNormal.m_quad = diff;
    x87 dist = hkFsqrt(dsq);
    if (dsq < g_hkCapsCapsEps_002B0BCC)
        hkCapsCaps_perpendicular(capDirV, out[0].m_contact.m_separatingNormal);
    hkQuadReal n = out[0].m_contact.m_separatingNormal.m_quad;
    f32 x = (f32)((x87)radius - dist);
    n = hkQuadSplat(hkInvLenA(hkDot3A(n, n))) * n;
    out[0].m_contact.m_separatingNormal.m_quad = n;
    hkQuadReal pos = onCap + hkQuadSplat(x) * n;
    pos[3] = (f32)(dist - rr);
    out[0].m_contact.m_position.m_quad = pos;

    // Nearly parallel axes: a point at each end.
    if (D > (x87)acF * g_hkCapsCapsParallel_002828DC)
        return;
    x87 inv = (x87)g_hkOneF_0027ECD0 / acF;
    f32 invA = (f32)((x87)c * inv);
    x87 invC = inv * a;
    x87 P = e1;
    x87 Q = -(x87)e2;
    hkQuadReal pc0 = capStart;
    hkQuadReal ps0 = segStart;
    int mask = 0xA;
    hkCapsuleManifoldPointA* q = &out[1];
    for (int end = 0;; end++) {
        if (!(flags & mask)) {
            hkQuadReal pc = pc0;
            hkQuadReal ps = ps0;
            bool ok = true;
            if (Q > g_hkZeroF_0027ECCC) {
                if (Q > c) {
                    ok = false;
                } else if (P > g_hkZeroF_0027ECCC) {
                    if (P > a) {
                        ok = false;
                    } else if (P * P * invA < Q * Q * invC) {
                        f32 s = (f32)(invA * P);
                        pc = pc0 + hkQuadSplat(s) * capDir;
                    } else {
                        f32 s = (f32)(Q * invC);
                        ps = ps0 + hkQuadSplat(s) * segDir;
                    }
                } else {
                    f32 s = (f32)(Q * invC);
                    ps = ps0 + hkQuadSplat(s) * segDir;
                }
            } else if (P > g_hkZeroF_0027ECCC) {
                if (P > a) {
                    ok = false;
                } else {
                    f32 s = (f32)(invA * P);
                    pc = pc0 + hkQuadSplat(s) * capDir;
                }
            }
            if (ok) {
                x87 rr2 = (x87)radius + capsule->m_radius;
                hkQuadReal d = pc - ps;
                x87 s1 = rr2 + hkPointDistCC(*q);
                f32 dsq1 = hkDot3A(d, d);
                if (dsq1 < s1 * s1) {
                    q->m_contact.m_separatingNormal.m_quad = d;
                    x87 dist1 = hkFsqrt(dsq1);
                    hkQuadReal n1;
                    if (!(dsq1 > g_hkCapsCapsEps_002B0BCC)) {
                        n1 = out[0].m_contact.m_separatingNormal.m_quad;
                    } else {
                        n1 = hkQuadSplat(hkInvLenA(hkDot3A(d, d))) * d;
                    }
                    q->m_contact.m_separatingNormal.m_quad = n1;
                    f32 x1 = (f32)((x87)radius - dist1);
                    hkQuadReal p1 = pc + hkQuadSplat(x1) * n1;
                    p1[3] = (f32)(dist1 - rr2);
                    q->m_contact.m_position.m_quad = p1;
                }
            }
        }
        if (end == 1)
            return;
        Q = ((x87)c - Q) - bS;
        P = ((x87)a - P) - bS;
        pc0 = capW[1].m_quad;
        ps0 = segment[1].m_quad;
        capDir = hkNegA(capDir);
        segDir = hkNegA(segDir);
        q++;
        mask = 5;
    }
}

// PON_TEST: args=ptr,ptr,float,ptr ret=void seeds=768 use=capA
// PON_TEST: poke=0x40100100:{0|0x3F800000|0x3E99999A} poke=0x40100104:{0x3E99999A|0|0x3F000000} poke=0x40100108:{0|0x3E4CCCCD}
// PON_TEST: poke=0x40100110:{0x3F800000|0x40000000|0} poke=0x40100114:{0x3E99999A|0|0x3F000000} poke=0x40100118:{0|0x3E4CCCCD}
// PON_TEST: poke=0x4030010C:{0x7F7FFFFF|0x3DCCCCCD} poke=0x4030013C:{0x7F7FFFFF|0x3DCCCCCD} poke=0x4030016C:{0x7F7FFFFF|0}
PON_FUNC(0x0018DA70) void hkCapsuleCapsule_calcManifold(const hkCdBody& capsuleBody, const hkVector4* segment,
                                                        f32 radius, hkCapsuleManifoldPointA* out) {
    hkCapsCaps_manifold(capsuleBody, segment, radius, out);
}

// ---- the agent's queries -------------------------------------------------------------------------
// Slot 4: body B's capsule as a segment with its radius against body A's
// capsule; each of the three points within the tolerance kept with a contact
// point id.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void seeds=768 use=capA use=capB use=mgr use=result use=timer
// PON_TEST: poke=0x4F00010C:{0xFFFFFFFF|0x00020001|0xFFFF0003} poke=0x4F000110:{0xFFFF|4}
// PON_TEST: stub=0x5A530004:{0|5|0xFFFF|7} deref=0x5A530004:3:0x20 execute=0x00011087
// Body B is body A in some seeds (coincident parallel axes: zero-distance end points).
// PON_TEST: poke=0x40100100:{0x4B200000|0x4B000000} poke=0x40100108:{0x4B300000|0x4B100000}
PON_FUNC(0x0018E1B0) void hkCapsuleCapsuleAgent::processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                  const hkCollisionInput& input,
                                                                  hkProcessCollisionOutput& result) {
    hkMonitorTimer(g_hkTimerCapsCaps_002B0BF0);
    hkCapsuleManifoldPointA points[3];
    f32 tol = input.m_tolerance;
    hkPointDistCC(points[0]) = tol;
    hkPointDistCC(points[1]) = tol;
    hkPointDistCC(points[2]) = tol;
    hkVector4 seg[2];
    VectorConstructorIterator_00011087(seg, sizeof(hkVector4), 2, (void*)&hkVector4_ctor_000FA33B);
    const hkCapsuleShape* capsuleB = (const hkCapsuleShape*)bodyB.m_shape;
    const hkVector4* v = &capsuleB->m_vertexA;
    for (int i = 0; i < 2; i++)
        seg[i].m_quad = hkTransformPosA(bodyB.getTransform(), v[i].m_quad);
    hkCapsCaps_manifold(bodyA, seg, capsuleB->m_radius, points);

    for (int i = 0; i < 3; i++) {
        hkCapsuleManifoldPointA& p = points[i];
        u16& id = m_contactPointId[i];
        if (hkPointDistCC(p) < input.m_tolerance) {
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

// The closest points of the two axes, pushed out to B's surface, if within
// the tolerance.
static inline __attribute__((always_inline)) void
hkCapsCaps_getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                            hkCdPointCollector& collector) {
    hkMonitorTimer(g_hkTimerCapsCaps_002B0BF0);
    hkCdPoint cp;
    cp.m_cdBodyA = &bodyA;
    cp.m_cdBodyB = &bodyB;
    const hkCapsuleShape* capsuleA = (const hkCapsuleShape*)bodyA.m_shape;
    const hkCapsuleShape* capsuleB = (const hkCapsuleShape*)bodyB.m_shape;
    hkVector4 aw[2], bw[2];
    for (int i = 0; i < 2; i++)
        aw[i].m_quad = hkTransformPosA(bodyA.getTransform(), (&capsuleA->m_vertexA)[i].m_quad);
    for (int i = 0; i < 2; i++)
        bw[i].m_quad = hkTransformPosA(bodyB.getTransform(), (&capsuleB->m_vertexA)[i].m_quad);
    hkVector4 dirA, dirB;
    dirA.m_quad = aw[1].m_quad - aw[0].m_quad;
    dirB.m_quad = bw[1].m_quad - bw[0].m_quad;
    hkClosestLineSegLineSegResult res;
    int flags = hkLineSegmentUtil_closestLineSegLineSeg(aw[0], dirA, bw[0], dirB, res);
    x87 r = (x87)capsuleA->m_radius + capsuleB->m_radius;
    x87 rt = r + input.m_tolerance;
    if (!(res.m_distanceSquared > rt * rt)) {
        x87 dist = hkFsqrt(res.m_distanceSquared);
        hkQuadReal n;
        bool perpendicular = false;
        if (flags) {
            if (!(res.m_distanceSquared > g_hkZeroF_0027ECCC))
                perpendicular = true;
            else
                n = res.m_closestAminusB.m_quad;
        } else {
            hkQuadReal c = hkCrossA(dirA.m_quad, dirB.m_quad);
            f32 len2 = hkDot3A(c, c);
            if (!(len2 > g_hkCapsCapsEps_002B0BCC)) {
                perpendicular = true;
            } else {
                if (hkDot3A(c, res.m_closestAminusB.m_quad) < g_hkZeroF_0027ECCC)
                    c = hkNegA(c);
                n = c;
            }
        }
        if (perpendicular) {
            hkCapsCaps_perpendicular(dirA, cp.m_contact.m_separatingNormal);
            n = cp.m_contact.m_separatingNormal.m_quad;
        }
        n = hkQuadSplat(hkInvLenA(hkDot3A(n, n))) * n;
        cp.m_contact.m_separatingNormal.m_quad = n;
        f32 x = (f32)((x87)capsuleB->m_radius - dist);
        hkQuadReal pos = res.m_closestPointA.m_quad + hkQuadSplat(x) * n;
        pos[3] = (f32)(dist - r);
        cp.m_contact.m_position.m_quad = pos;
        collector.addCdPoint(cp);
    }
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// Slot 2. (The normal's w lane is not compared: a perpendicular normal leaves
// it as the stack held it.)
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void seeds=768 use=capA use=capB use=collector use=timer
// PON_TEST: execute=0x0019D7C0 deref=0x5A510004:0:0x1C deref=0x5A510004:0@0x20:8
PON_FUNC(0x0018EAA0) void hkCapsuleCapsuleAgent::getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                  const hkCollisionInput& input,
                                                                  hkCdPointCollector& collector) {
    hkCapsCaps_getClosestPoints(bodyA, bodyB, input, collector);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=void seeds=768 use=capA use=capB use=collector use=timer
// PON_TEST: execute=0x0019D7C0 deref=0x5A510004:0:0x1C deref=0x5A510004:0@0x20:8
PON_FUNC(0x0018EE80) void hkCapsuleCapsuleAgent::staticGetClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                        const hkCollisionInput& input,
                                                                        hkCdPointCollector& collector) {
    hkCapsCaps_getClosestPoints(bodyA, bodyB, input, collector);
}

// The pair when the axes are closer than the radii (the tolerance is not used).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=void seeds=512 use=capA use=capB use=pairs use=timer execute=0x0019D7C0
PON_FUNC(0x0018F260) void hkCapsuleCapsuleAgent::staticGetPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                       const hkCollisionInput&,
                                                                       hkCdBodyPairCollector& collector) {
    hkMonitorTimer(g_hkTimerCapsCaps_002B0BF0);
    const hkCapsuleShape* capsuleA = (const hkCapsuleShape*)bodyA.m_shape;
    const hkCapsuleShape* capsuleB = (const hkCapsuleShape*)bodyB.m_shape;
    hkVector4 aw[2], bw[2];
    for (int i = 0; i < 2; i++)
        aw[i].m_quad = hkTransformPosA(bodyA.getTransform(), (&capsuleA->m_vertexA)[i].m_quad);
    for (int i = 0; i < 2; i++)
        bw[i].m_quad = hkTransformPosA(bodyB.getTransform(), (&capsuleB->m_vertexA)[i].m_quad);
    hkVector4 dirA, dirB;
    dirA.m_quad = aw[1].m_quad - aw[0].m_quad;
    dirB.m_quad = bw[1].m_quad - bw[0].m_quad;
    hkClosestLineSegLineSegResult res;
    hkLineSegmentUtil_closestLineSegLineSeg(aw[0], dirA, bw[0], dirB, res);
    x87 r = (x87)capsuleB->m_radius + capsuleA->m_radius;
    if (res.m_distanceSquared < r * r)
        collector.addCdBodyPair(bodyA, bodyB);
    hkMonitorTimer(g_hkTimerEnd_002B0B44);
}

// Slot 1: the registered function.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void
PON_FUNC(0x0018F410) void hkCapsuleCapsuleAgent::getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB,
                                                                 const hkCollisionInput& input,
                                                                 hkCdBodyPairCollector& collector) {
    staticGetPenetrations(bodyA, bodyB, input, collector);
}

// Capsule (7) against capsule.
// PON_TEST: args=ptr ret=void deref=0x00197970:0:0x10
PON_FUNC(0x0018F430) void hkCapsuleCapsuleAgent::registerAgent(hkCollisionDispatcher* dispatcher) {
    hkCollisionAgentFuncs f;
    f.m_createFunc = createCapsuleCapsuleAgent;
    f.m_getPenetrationsFunc = staticGetPenetrations;
    f.m_getClosestPointsFunc = staticGetClosestPoints;
    f.m_linearCastFunc = hkAgent_linearCastByClosestPoints_0019E350;
    hkCollisionDispatcher_registerCollisionAgent_00197970(dispatcher, &f, 7, 7);
}
