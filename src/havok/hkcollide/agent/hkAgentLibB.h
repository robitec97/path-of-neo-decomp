// hkAgentLibB.h - declarations shared by the Havok agent files of
// 0x0018F470-0x00194289 (sphere-triangle, sphere-capsule, box-box, GSK, the
// shape-collection agents, the transform agent) beyond hkcollide.h: the
// symmetric-agent wrapper, the flipping collectors, the linear-cast input and
// the library helpers these agents call. Include after hkcollide.h.
//
// Names are descriptive (hypotheses) unless stated; helpers are static inline
// (other agent files declare their own views).
#pragma once
#include "havok/hkcollide/hkcollide.h"

// ---- inline vector code ---------------------------------------------------------------------
// t * v (rotation and translation), in the original's order:
// (c0 * x + c1 * y) + (c2 * z + translation).
static inline hkQuadReal hkTransformPosB(const hkTransform& t, hkQuadReal v) {
    hkQuadReal z = t.m_rotation[2].m_quad * HK_SPLAT(v, 2) + t.m_translation.m_quad;
    hkQuadReal y = t.m_rotation[1].m_quad * HK_SPLAT(v, 1);
    hkQuadReal x = t.m_rotation[0].m_quad * HK_SPLAT(v, 0);
    return (x + y) + z;
}
// t^-1 * v for a rigid transform: the rows of the rotation (w lane = z lane)
// times (v - translation).
static inline hkQuadReal hkTransformInversePosB(const hkTransform& t, hkQuadReal v) {
    hkQuadReal d = v - t.m_translation.m_quad;
    hkQuadReal rx, ry, rz;
    hkTranspose3(t.m_rotation[0].m_quad, t.m_rotation[1].m_quad, t.m_rotation[2].m_quad, rx, ry, rz);
    return hkRotateInverseDir(rx, ry, rz, d);
}
// x*x + y*y + z*z in the original's order: (y + x) + z.
static inline f32 hkLengthSquared3B(hkQuadReal d) {
    hkQuadReal sq = d * d;
    return sq[2] + (sq[1] + sq[0]);
}
static inline hkQuadReal hkBodyPositionB(const hkCdBody& body) {
    return body.getTransform().m_translation.m_quad;
}

// The sign mask (0x80000000 in every lane) Havok negates vectors with
// (0x0029F950).
extern const hkQuadReal g_hkSignMask_0029F950;
PON_REF(0x0029F950, &g_hkSignMask_0029F950);
static inline hkQuadReal hkNegateB(hkQuadReal v) {
    return hkQuadNeg(v);
}

// ---- linear casts ---------------------------------------------------------------------------
// The input of a linear cast: the collision input (16 bytes), the path of body A
// (+0x10) and two more words (+0x20, +0x24) that the flipped copy keeps.
struct __attribute__((aligned(16))) hkLinearCastCollisionInput {
    u32 m_00[4];               // 0x00: the hkCollisionInput part (+8 the tolerance)
    hkVector4 m_path;          // 0x10
    u32 m_20;                  // 0x20
    u32 m_24;                  // 0x24
    u32 m_28[2];
};
PON_SIZE(hkLinearCastCollisionInput, 0x30);

// ---- flipping collectors (the symmetric agents' wrappers) ---------------------------------------
// They swap bodies A and B of what they forward (and negate the normal);
// their slot 1 is library code of another file. Standalone classes with the
// collectors' layout, so that their inline destructors stay inline.
// Point collector for getClosestPoints (vftable 0x002B0A44).
class hkSymmetricAgentFlipCollector {
public:
    hkSymmetricAgentFlipCollector(hkCdPointCollector& child) : m_earlyOutDistance(3.40282346638528859812e+38f), m_child(&child) {}
    virtual ~hkSymmetricAgentFlipCollector() {
        ;
    }
    virtual void addCdPoint(const hkCdPoint& point);
    f32 m_earlyOutDistance;       // 0x04
    hkCdPointCollector* m_child;  // 0x08
    hkCdPointCollector& collector() { return *(hkCdPointCollector*)this; }
};
// Pair collector for getPenetrations (vftable 0x002B0A54).
class hkSymmetricAgentFlipBodyCollector {
public:
    hkSymmetricAgentFlipBodyCollector(hkCdBodyPairCollector& child) : m_child(&child) { m_earlyOut.m_bool = 0; }
    virtual ~hkSymmetricAgentFlipBodyCollector() {
        ;
    }
    virtual void addCdBodyPair(const hkCdBody& bodyA, const hkCdBody& bodyB);
    hkBool m_earlyOut;               // 0x04
    hkCdBodyPairCollector* m_child;  // 0x08
    hkCdBodyPairCollector& collector() { return *(hkCdBodyPairCollector*)this; }
};
// Point collector for linear casts: also moves the points by the path
// (vftable 0x002B0A4C). Its vector is declared as four floats: a 16-byte
// aligned class would get its vftable pointer padded to 16 bytes in the MSVC
// ABI (the original object is 16-byte aligned on the stack only).
class hkSymmetricAgentFlipCastCollector {
public:
    hkSymmetricAgentFlipCastCollector(const hkVector4& path, hkCdPointCollector& child)
        : m_earlyOutDistance(3.40282346638528859812e+38f), m_child(&child) {
        *(hkVector4*)m_path = path;
    }
    virtual ~hkSymmetricAgentFlipCastCollector() {
        ;
    }
    virtual void addCdPoint(const hkCdPoint& point);
    f32 m_earlyOutDistance;       // 0x04
    u32 m_08[2];
    f32 m_path[4];                // 0x10
    hkCdPointCollector* m_child;  // 0x20
    hkCdPointCollector& collector() { return *(hkCdPointCollector*)this; }
};
PON_OFFSET(hkSymmetricAgentFlipCastCollector, m_child, 0x20);

// ---- library helpers (other files) ---------------------------------------------------------------
// Point-triangle distance (0x0019DFC0, cdecl): the closest point of the
// triangle `vertices` (three vectors) to `point`, with the precomputed `cache`
// (0x0019DB40); writes the normal (towards the point) and the distance.
struct hkTriangleCacheB {
    f32 m_data[4];
};
struct __attribute__((aligned(16))) hkPointTriangleResultB {
    hkVector4 m_normal;   // 0x00
    f32 m_distance;       // 0x10
};
int hkCollideTriangleUtil_closestPointTriangle_0019DFC0(const hkVector4& point, const hkVector4* vertices,
                                                        const hkTriangleCacheB& cache,
                                                        hkPointTriangleResultB& result);
PON_REF(0x0019DFC0, &hkCollideTriangleUtil_closestPointTriangle_0019DFC0);
void hkCollideTriangleUtil_setupClosestPointTriangleCache_0019DB40(const hkVector4* vertices,
                                                                   hkTriangleCacheB& cache);
PON_REF(0x0019DB40, &hkCollideTriangleUtil_setupClosestPointTriangleCache_0019DB40);

// ---- symmetric agents ---------------------------------------------------------------------------
// hkSymmetricAgent<T>: agent T with the bodies swapped (registered for the
// reversed pair of shape types). Its slots call T's with B and A and flip what
// they report; slot 3 (the linear cast) and slot 5 (cleanup) are T's.
template <class T>
class hkSymmetricAgent : public T {
public:
    hkSymmetricAgent(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                     hkContactMgr* mgr)
        : T(bodyB, bodyA, input, mgr) {}
    void getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                         hkCdBodyPairCollector& collector) override;
    void getClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                          hkCdPointCollector& collector) override;
    void processCollision(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                          hkProcessCollisionOutput& result) override;
    // Specialised (out of line) only by the instances whose vftables have
    // their own slots 3 / 7 or destructor (hkListAgent.cpp); the inline
    // defaults are never emitted (the other vftables are the original ones).
    void linearCast(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                    hkCdPointCollector& collector, hkCdPointCollector* startCollector) override {
        T::linearCast(bodyB, bodyA, input, collector, startCollector);
    }
    void vf07(int bodyA, int bodyB, int input) override { T::vf07(bodyB, bodyA, input); }
    ~hkSymmetricAgent() {}
    static void staticGetPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                      hkCdBodyPairCollector& collector);
    static void staticGetClosestPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                       hkCdPointCollector& collector);
    static void staticLinearCast(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                 hkCdPointCollector& collector, hkCdPointCollector* startCollector);
};

// processCollision's new points (from `first` on) get their normals negated.
static inline void hkFlipNewContactNormalsB(hkProcessCollisionOutput& result, int first) {
    for (int i = first; i < result.m_contactPoints->m_size; i++) {
        hkVector4& n = result.m_contactPoints->m_data[i].m_contact.m_separatingNormal;
        n.m_quad = hkQuadNeg(n.m_quad);
    }
}

// The symmetric agents' static linear cast: the cast of B against A along the
// negated path, its points flipped back by the collectors.
static inline void hkSymmetricLinearCastB(hkAgentLinearCastFunc cast, const hkCdBody& bodyA, const hkCdBody& bodyB,
                                          const hkCollisionInput& input, hkCdPointCollector& collector,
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
        cast(bodyB, bodyA, (const hkCollisionInput&)flipped, flip.collector(), &startFlip.collector());
    } else {
        cast(bodyB, bodyA, (const hkCollisionInput&)flipped, flip.collector(), NULL);
    }
}

// hkVector4::normalize3: rsqrtss with one Newton step; all four lanes scaled.
static inline hkQuadReal hkNormalize3B(hkQuadReal v) {
    f32 len2 = hkLengthSquared3B(v);
    f32 r = __builtin_ia32_rsqrtss((hkQuadReal){len2, 0.0f, 0.0f, 0.0f})[0];
    f32 s = (0.5f * r) * (3.0f - len2 * r * r);
    return hkQuadSplat(s) * v;
}

// A vector perpendicular to `dir` written into the x, y, z lanes of `out` (its
// w lane is kept): the smallest component's lane (the first of equals) gets 0,
// the other two get (dir[k], -dir[j]) swapped.
static inline void hkCalcPerpendicularB(const hkVector4& dir, hkVector4& out) {
    const f32* d = (const f32*)&dir;
    f32* o = (f32*)&out;
    f32 ax = __builtin_fabsf(d[0]);
    f32 ay = __builtin_fabsf(d[1]);
    f32 az = __builtin_fabsf(d[2]);
    int i0 = 0, j = 1, k = 2;
    f32 m = ax;
    if (ay < ax) {
        j = 0;
        m = ay;
        i0 = 1;
    }
    if (az < m) {
        k = i0;
        i0 = 2;
    }
    o[i0] = 0.0f;
    o[j] = d[k];
    o[k] = -d[j];
}

// The closest point of segment (a, b) to `point` (0x0019DA60, cdecl): 8 = a,
// 4 = b, 0 = between.
int hkLineSegmentUtil_closestPointLineSeg_0019DA60(const hkVector4& point, const hkVector4& a, const hkVector4& b,
                                                    hkVector4& closest);
PON_REF(0x0019DA60, &hkLineSegmentUtil_closestPointLineSeg_0019DA60);

// ---- the dispatcher's tables (through the collision input) --------------------------------------
// The collision input's dispatcher (+0) and shape-collection filter (+4).
struct hkCollisionInputB {
    struct hkCollisionDispatcherB* m_dispatcher;      // 0x00
    class hkShapeCollectionFilterB* m_filter;         // 0x04
};
// The dispatcher's per type pair tables ([type A][type B], 32 x 32): the
// creation functions (+0x18C) and the static functions (+0x118C, +0x218C,
// +0x318C).
struct hkCollisionDispatcherB {
    u8 m_00[0x18C];
    hkAgentCreateFunc m_createFuncs[32][32];                       // 0x018C
    hkAgentGetPenetrationsFunc m_getPenetrationsFuncs[32][32];     // 0x118C
    hkAgentGetClosestPointsFunc m_getClosestPointsFuncs[32][32];   // 0x218C
    hkAgentLinearCastFunc m_linearCastFuncs[32][32];               // 0x318C
};
PON_OFFSET(hkCollisionDispatcherB, m_linearCastFuncs, 0x318C);
static inline hkCollisionDispatcherB* hkInputDispatcherB(const hkCollisionInput& input) {
    return ((const hkCollisionInputB&)input).m_dispatcher;
}
static inline int hkShapeTypeB(const hkShape* shape) {
    return const_cast<hkShape*>(shape)->getType();
}
