// hkCollideMathUtil.h - the collision math of Havok's hkcollide library in
// 0x0019CD50-0x0019FFFF (Havok part 3, math): the contact point manifold of
// the GSK / box agents, triangle and line segment closest points, the generic
// linear casts and the box-box feature code. Declarations shared by the files
// of that range (and for the agents that call them).
//
// Names are descriptive (hypotheses) unless stated; the evidence is with each
// definition. Edit additively.
#pragma once
#include "havok/hkcollide/hkcollide.h"

// ---- inline vector code ----------------------------------------------------------------------
// x*y summed over x, y, z in the original's order: (y + x) + z.
static inline f32 hkDot3M(hkQuadReal a, hkQuadReal b) {
    hkQuadReal m = a * b;
    return m[2] + (m[1] + m[0]);
}
static inline f32 hkLengthSq3M(hkQuadReal d) {
    return hkDot3M(d, d);
}
// t * v: (c0 * x + c1 * y) + (c2 * z + translation).
static inline hkQuadReal hkTransformPosM(const hkTransform& t, hkQuadReal v) {
    hkQuadReal z = t.m_rotation[2].m_quad * HK_SPLAT(v, 2) + t.m_translation.m_quad;
    hkQuadReal y = t.m_rotation[1].m_quad * HK_SPLAT(v, 1);
    hkQuadReal x = t.m_rotation[0].m_quad * HK_SPLAT(v, 0);
    return (x + y) + z;
}
// a x b (Havok's shuffle order: a.yzx * b.zxy - a.zxy * b.yzx).
static inline hkQuadReal hkCrossM(hkQuadReal a, hkQuadReal b) {
    hkQuadReal a1 = __builtin_shufflevector(a, a, 1, 2, 0, 3);
    hkQuadReal b2 = __builtin_shufflevector(b, b, 2, 0, 1, 3);
    hkQuadReal a2 = __builtin_shufflevector(a, a, 2, 0, 1, 3);
    hkQuadReal b1 = __builtin_shufflevector(b, b, 1, 2, 0, 3);
    return a1 * b2 - a2 * b1;
}

// (1, 1, 1, 1) (.rdata 0x002B09F0).
extern const hkVector4 g_hkQuadOne_002B09F0;
PON_REF(0x002B09F0, &g_hkQuadOne_002B09F0);

// The collision input's tolerances (hkCollisionInput+0x0C points at them):
// +4 the radius within which a new manifold point replaces a cached one, +8
// the lateral drift that drops a cached point (names hypotheses).
struct hkCollisionTolerances {
    u32 m_00;
    f32 m_replaceRadius;      // 0x04
    f32 m_maxDrift;           // 0x08
    u8 m_0C[0x18 - 0x0C];
    f32 m_castEarlyOutDistance;   // 0x18: a linear cast hit this close needs no iteration
    s32 m_castMaxIterations;      // 0x1C
};
static inline const hkCollisionTolerances* hkInputTolerances(const hkCollisionInput& input) {
    return *(const hkCollisionTolerances* const*)((const u8*)&input + 0x0C);
}

// ---- the GSK contact manifold (hkGskManifold.cpp) ------------------------------------------------
// One cached contact point (0x30 bytes): the points on A and B in their bodies'
// spaces and the normal. Lane w of each vector holds a scalar: the weight that
// places the world point between B (0) and A (1), the contact point id
// (| 0x3F000000, as float bits), the distance.
struct __attribute__((aligned(16))) hkGskManifoldPoint {
    hkVector4 m_pointA;   // 0x00; w: the weight
    hkVector4 m_pointB;   // 0x10; w: the id (low 16 bits) | 0x3F000000
    hkVector4 m_normal;   // 0x20; w: the distance
};
PON_SIZE(hkGskManifoldPoint, 0x30);

// The GSK result the agents pass in (a local of theirs): the points on A and B
// (body spaces), the distance, the weight and the normal.
struct __attribute__((aligned(16))) hkGskOutput {
    u8 m_00[0x10];
    hkVector4 m_pointA;   // 0x10
    f32 m_distance;       // 0x20
    f32 m_weight;         // 0x24
    u8 m_28[8];
    hkVector4 m_pointB;   // 0x30
    hkVector4 m_normal;   // 0x40
};
PON_SIZE(hkGskOutput, 0x50);

void hkGskManifold_removeAllPoints(hkGskManifoldPoint* points, int* numPoints, hkContactMgr* mgr);   // 0x0019CD50
int hkGskManifold_reduceToFour(hkGskManifoldPoint** points, const hkCdBody& bodyA, const hkCdBody& bodyB,
                               hkContactMgr* mgr);                                                    // 0x0019CD90
void hkGskManifold_addPoint(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                            const hkGskOutput& output, hkContactMgr* mgr, hkGskManifoldPoint* points,
                            int* numPoints);                                                          // 0x0019CFF0
void hkGskManifold_processPoints(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                                 f32 minDistance, hkGskManifoldPoint* points, int* numPoints,
                                 hkProcessCollisionOutput& result, hkContactMgr* mgr);                // 0x0019D230

// ---- triangle and line segment utilities (hkCollideTriangleUtil.cpp) ---------------------------------
// The barycentric coordinates of p's projection onto triangle (a, b, c)
// (weights of a, b, c; edges and vertices when the triangle is degenerate).
void hkCollideTriangleUtil_calcBarycentricCoordinates(const hkVector4& p, const hkVector4& a, const hkVector4& b,
                                                       const hkVector4& c, f32* out);                // 0x0019D490

// The closest points of two line segments (start, direction): the point on A,
// the vector from the point on B to it and its squared length.
struct __attribute__((aligned(16))) hkClosestLineSegLineSegResult {
    hkVector4 m_closestPointA;     // 0x00
    hkVector4 m_closestAminusB;    // 0x10
    f32 m_distanceSquared;         // 0x20
};
// Returns where the points are clamped: 1 / 2 the end / start of A, 4 / 8 the
// end / start of B (0: inside both).
int hkLineSegmentUtil_closestLineSegLineSeg(const hkVector4& startA, const hkVector4& dirA, const hkVector4& startB,
                                            const hkVector4& dirB, hkClosestLineSegLineSegResult& result);   // 0x0019D7C0
// The point of segment (a, b) closest to p; returns 8 at a, 4 at b, 0 inside.
int hkLineSegmentUtil_closestPointLineSeg(const hkVector4& p, const hkVector4& a, const hkVector4& b,
                                          hkVector4& out);                                                 // 0x0019DA60
// The cache of a triangle (three vectors) for closestPointTriangle: the edge
// lengths squared and dot product over the Gram determinant, 1 / |normal|.
struct hkClosestPointTriangleCache {
    f32 m_data[4];
};
void hkCollideTriangleUtil_setupClosestPointTriangleCache(const hkVector4* vertices,
                                                          hkClosestPointTriangleCache& cache);              // 0x0019DB40

// 1 / sqrt(x) from rsqrtss and one Newton step: (0.5 r) (3 - (x r) r)
// (hkVector4::normalize3's scalar code; the port computes rsqrtss exactly).
static inline f32 hkInvSqrtNewtonM(f32 x) {
    f32 r = __builtin_ia32_rsqrtss((hkQuadReal){x, 0.0f, 0.0f, 0.0f})[0];
    return (0.5f * r) * (3.0f - (x * r) * r);
}

// Havok's zero vector (.bss 0x0037B7C0; zero in use).
extern const hkVector4 g_hkVectorZero_0037B7C0;
PON_REF(0x0037B7C0, &g_hkVectorZero_0037B7C0);

// A triangle's edge data (0x14 bytes): 1 / |v2 - v1|, 1 / |v0 - v2|,
// 1 / |v1 - v0|, 1 / |normal| and |normal| (normal = (v2 - v1) x (v0 - v2)).
struct hkTriangleEdgeCache {
    f32 m_invEdgeLength[3];
    f32 m_invNormalLength;
    f32 m_normalLength;
};
void hkCollideTriangleUtil_setupTriangleEdgeCache(const hkVector4* vertices, hkTriangleEdgeCache& cache);  // 0x0019DC80
// The planes through the triangle's edges, perpendicular to it (scaled by the
// inverse edge lengths) as the rows of a 4x4 matrix (columns: the three edge
// planes and the normal; last row -|normal| / |v2 - v1|), and the unit normal.
void hkCollideTriangleUtil_setupEdgePlanes(const hkVector4* vertices, const hkTriangleEdgeCache& cache,
                                           hkVector4* planes, hkVector4& normal);                         // 0x0019DE50
// The closest point of triangle `vertices` to p (cache from
// setupClosestPointTriangleCache): the unit normal from the triangle towards
// p and the distance. Returns 0 inside the triangle, 1 at an edge or vertex.
struct __attribute__((aligned(16))) hkPointTriangleResult {
    hkVector4 m_normal;    // 0x00
    f32 m_distance;        // 0x10
};
int hkCollideTriangleUtil_closestPointTriangle(const hkVector4& p, const hkVector4* vertices,
                                               const hkClosestPointTriangleCache& cache,
                                               hkPointTriangleResult& result);                            // 0x0019DFC0

// ---- the iterative linear cast (hkIterativeLinearCastAgent.cpp) ------------------------------------
// The input of a linear cast: the collision input (the dispatcher, the
// tolerance and the tolerances block), the path of body A and two slacks.
struct __attribute__((aligned(16))) hkLinearCastInputM {
    hkCollisionDispatcher* m_dispatcher;        // 0x00
    u32 m_04;
    f32 m_tolerance;                            // 0x08
    const hkCollisionTolerances* m_config;      // 0x0C
    hkVector4 m_path;                           // 0x10
    f32 m_maxExtraPenetration;                  // 0x20: casts moving less deep than this report nothing
    f32 m_startPointTolerance;                  // 0x24: added to the tolerance of the first query
};
PON_OFFSET(hkLinearCastInputM, m_path, 0x10);
// hkIterativeLinearCastAgent::staticLinearCast (0x0019E350, cdecl) / ::linearCast
// (0x0019E730, slot 3) cast body A along the input's path against B by
// repeated getClosestPoints (A moved to the estimated time of impact each
// step); they report the start point (if closer than the tolerance) to the
// start collector and the hit (w lane of the position: the fraction of the
// path) to the collector. Other files call 0x0019E350 through hkcollide.h's
// hkAgent_linearCastByClosestPoints_0019E350.
