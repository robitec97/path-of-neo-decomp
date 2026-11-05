// hkGsk.cpp - Havok library (hkcollide): the GJK-type closest point solver
// of convex shapes ("Gsk", after its agent's timers in hkGskAgent.cpp) and
// its simplex cache (0x001A16B0-0x001A3E7F, Havok part 2's range; the jump
// tables 0x001A302C / 0x001A3058 and 0x001A3E30 / 0x001A3E5C belong to
// 0x001A25B0 and 0x001A3080).
//
// The solver is a 0x170-byte stack object (hkGskAgent.cpp and the other
// convex agents build it uninitialised): the simplex as up to four vertices
// of A (A's space) and of B (B's space, and in A's), the search direction
// and scratch results. getClosestFeature (0x001A3080) runs GJK in A's space:
// it reduces the simplex to the feature of the Minkowski difference B - A
// closest to the origin (a switch on the vertex counts, (dimA << 3 | dimB) -
// 9), adds support vertices of A along the direction and of B against it
// while they get closer, and returns the separating normal and distance;
// when the simplex encloses the origin, the penetration query 0x001A5810
// (another file) finds the normal of least penetration (0x001A25B0). The
// cache keeps the vertex ids (w lanes of the shapes' vertices) between
// frames. Names are hypotheses (no strings).
//
// Float code: packed SSE in the original's operation order; the products of
// the comparisons are x87 (53-bit), exact where the original compares them.
#include "havok/hkcollide/hkCollideMathUtil.h"
#include "havok/hkcollide/hkShapes.h"

// The simplex cache (0x0C bytes): the ids of the simplex vertices (A's
// first, then B's), the vertex counts and their maximum per shape (the
// shape's slot 15).
struct hkGskCache {
    void init(const hkShape* shapeA, const hkShape* shapeB, const hkTransform& aTb);            // 0x001A16B0
    void initTriangle(const hkShape* shapeA, const hkShape* triangleB, const hkTransform& aTb);  // 0x001A17A0

    u16 m_vertexIds[4];   // 0x00
    s8 m_dimA;            // 0x08
    s8 m_dimB;            // 0x09
    s8 m_maxDimA;         // 0x0A
    s8 m_maxDimB;         // 0x0B
};
PON_SIZE(hkGskCache, 0x0C);

// The solver (0x170 bytes).
struct __attribute__((aligned(16))) hkGsk {
    int getClosestFeature(const hkShape* shapeA, const hkShape* shapeB, const hkTransform& aTb, hkGskCache* cache,
                          hkVector4& separation);                                            // 0x001A3080
    void getClosestPoints(hkGskCache* cache, const hkVector4& separation, hkGskOutput& output);   // 0x001A1AA0
    // The regions of p against the triangle (three vertices; +0x40 the
    // vertices' copies in the other space): the sign bits of the three edge
    // tests (7: inside); the triangle's normal into m_normal when setNormal
    // (turned against B - A, the vertices swapped then; returns 7).
    int getTriangleRegion(const hkVector4& p, hkVector4* vertices, int setNormal);            // 0x001A1B40
    // An edge against a triangle (the simplex sides of 2 and 3 vertices):
    // 0 (the edge reduced to a vertex), 1 (touching) or 2 (the triangle
    // reduced to an edge).
    int reduceEdgeTriangle(hkVector4* edge, hkVector4* triangle, s32* dimEdge, s32* dimTriangle, u8 normalFromEdge,
                           int side);                                                         // 0x001A1F80
    // Too many vertices for the penetration result: reduce the triangles to
    // the vertex inside the other one, or to their closest edges.
    void reduceSimplex();                                                                     // 0x001A2360
    int getPenetration(const hkShape* shapeA, const hkShape* shapeB, const hkTransform& aTb, hkGskCache* cache);   // 0x001A25B0

    s32 m_dimA;                         // 0x00
    s32 m_dimB;                         // 0x04
    s32 m_normalDimB;                   // 0x08: m_dimB when the direction was set
    u8 m_skipPenetration;               // 0x0C: set by every caller (hkGskAgent.cpp): 1 = touching returns 3
    u8 m_0D[3];
    s32 m_blockedSide;                  // 0x10: 1 / -1: no new vertex of A / B this iteration
    u8 m_14[0x0C];
    hkVector4 m_verticesA[4];           // 0x20: w = the vertex id
    hkVector4 m_verticesA2[4];          // 0x60: moved along with A's (never filled)
    hkVector4 m_verticesB[4];           // 0xA0: in A's space
    hkVector4 m_verticesBinB[4];        // 0xE0: w = the vertex id
    hkVector4 m_normal;                 // 0x120: the direction from A to B
    hkClosestLineSegLineSegResult m_closest;   // 0x130
    hkVector4 m_regions;                // 0x160: getTriangleRegion's edge tests
};
PON_OFFSET(hkGsk, m_verticesA, 0x20);
PON_OFFSET(hkGsk, m_verticesB, 0xA0);
PON_OFFSET(hkGsk, m_normal, 0x120);
PON_OFFSET(hkGsk, m_closest, 0x130);
PON_OFFSET(hkGsk, m_regions, 0x160);
PON_SIZE(hkGsk, 0x170);

// The simplex the penetration query (0x001A5810, another file) starts from
// and returns: vertices of A, of B (B's space) and their count.
struct __attribute__((aligned(16))) hkGskPenetrationSimplex {
    hkVector4 m_verticesA[4];   // 0x00
    hkVector4 m_verticesB[4];   // 0x40
    s32 m_numVertices;          // 0x80
};
// The query's result (0x30 bytes; only the normal is used here): the normal
// of least penetration, the point on A, the distance and a weight.
struct __attribute__((aligned(16))) hkGskPenetrationOutput {
    hkVector4 m_normal;   // 0x00
    hkVector4 m_pointA;   // 0x10
    f32 m_distance;       // 0x20
    f32 m_weight;         // 0x24
};
PON_SIZE(hkGskPenetrationOutput, 0x30);
int hkGsk_calcPenetration_001A5810(const hkShape* shapeA, const hkShape* shapeB, const hkTransform& aTb,
                                   hkGskPenetrationSimplex* simplex, hkVector4* minkowski,
                                   hkGskPenetrationOutput& out);
PON_REF(0x001A5810, &hkGsk_calcPenetration_001A5810);

// /GL static helpers (config/custom_conventions.d/hkGsk.tsv).
int hkGsk_selectTriangleVertex(const hkVector4* vertices, const hkVector4& p, f32* weights);   // 0x001A18F0 (edi)
int hkGsk_getTetrahedronFace(const hkVector4* vertices, const hkVector4* p, f32 sign);        // 0x001A1D20 (eax, ebx)

// .rdata: the face of a tetrahedron region (0x002B17F4, s8[8]; < 0: an edge,
// + 8 its index), the other two vertices of a triangle (0x002B17FC: 2, 0, 1;
// 0x002B17FE: 1, 2, 0), 1e-10 (the first tolerance), FLT_EPSILON (0x002B1908),
// 1e-6 (0x0029F0A8) and 1.1 (0x0027ED08).
extern const s8 g_hkGskTetraRegion_002B17F4[8];
PON_REF(0x002B17F4, &g_hkGskTetraRegion_002B17F4);
extern const s8 g_hkGskOtherB_002B17FC[3];
PON_REF(0x002B17FC, &g_hkGskOtherB_002B17FC);
extern const s8 g_hkGskOtherA_002B17FE[3];
PON_REF(0x002B17FE, &g_hkGskOtherA_002B17FE);
extern const f32 g_hkGskEpsilon_002B1908;
PON_REF(0x002B1908, &g_hkGskEpsilon_002B1908);
extern const f32 g_hkGskMinRatio_0029F0A8;
PON_REF(0x0029F0A8, &g_hkGskMinRatio_0029F0A8);
extern const f32 g_hkGskRatioFactor_0027ED08;
PON_REF(0x0027ED08, &g_hkGskRatioFactor_0027ED08);
// The sign mask (0x80000000 in every lane, 0x0029F950) and |x| (0x0029F440).
extern const hkQuadReal g_hkGskSignMask_0029F950;
PON_REF(0x0029F950, &g_hkGskSignMask_0029F950);
extern const hkQuadReal g_hkGskAbsMask_0029F440;
PON_REF(0x0029F440, &g_hkGskAbsMask_0029F440);

static inline hkQuadReal hkGsk_neg(hkQuadReal v) {
    return (hkQuadReal)((hkQuadInt)v ^ (hkQuadInt)g_hkGskSignMask_0029F950);
}
static inline f32 hkGsk_bits(u32 bits) {
    union {
        u32 u;
        f32 f;
    } x;
    x.u = bits;
    return x.f;
}
// The sign bit of a float (movmskps of the scalar).
static inline bool hkGsk_negative(f32 x) {
    return (hkQuadSignMask((hkQuadReal){x, 0.0f, 0.0f, 0.0f}) & 1) != 0;
}
// The vertex id in the w lane.
static inline u16 hkGsk_id(const hkVector4& v) {
    return *(const u16*)((const u8*)&v + 12);
}
// aTb's rotation transposed applied to v ((rx x + ry y) + rz z).
static inline hkQuadReal hkGsk_rotateInverse(const hkTransform& t, hkQuadReal v) {
    hkQuadReal rx, ry, rz;
    hkTranspose3(t.m_rotation[0].m_quad, t.m_rotation[1].m_quad, t.m_rotation[2].m_quad, rx, ry, rz);
    return hkRotateInverseDir(rx, ry, rz, v);
}

// ---- test fixtures ------------------------------------------------------------------------
// "st": the solver at 0x4F000100 with small vertex counts and vertices of
// A (0x4F000120), B (in A's space 0x4F0001A0, B's 0x4F0001E0) from small
// coordinates (ties, signs), the direction and the regions.
// PON_FIXTURE st: poke=0x4F000100:{1|2|3|4} poke=0x4F000104:{1|2|3|4} poke=0x4F000108:{1|2|3} poke=0x4F00010C:{0|1|0x100} poke=0x4F000110:{0|1|-1}
// PON_FIXTURE st: poke=0x4F000120:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F000124:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F000128:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F00012C:{0x3F000001|0x3F000005|0x3F000007}
// PON_FIXTURE st: poke=0x4F000130:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F000134:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F000138:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F00013C:{0x3F000001|0x3F000005|0x3F000007}
// PON_FIXTURE st: poke=0x4F000140:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F000144:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F000148:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F00014C:{0x3F000001|0x3F000005|0x3F000007}
// PON_FIXTURE st: poke=0x4F000150:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F000154:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F000158:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F00015C:{0x3F000001|0x3F000005|0x3F000007}
// PON_FIXTURE st: poke=0x4F0001A0:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F0001A4:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F0001A8:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F0001AC:{0x3F000001|0x3F000005|0x3F000007}
// PON_FIXTURE st: poke=0x4F0001B0:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F0001B4:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F0001B8:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F0001BC:{0x3F000001|0x3F000005|0x3F000007}
// PON_FIXTURE st: poke=0x4F0001C0:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F0001C4:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F0001C8:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F0001CC:{0x3F000001|0x3F000005|0x3F000007}
// PON_FIXTURE st: poke=0x4F0001D0:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F0001D4:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F0001D8:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F0001DC:{0x3F000001|0x3F000005|0x3F000007}
// PON_FIXTURE st: poke=0x4F0001E0:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F0001E8:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F0001EC:{0x3F000002|0x3F000006}
// PON_FIXTURE st: poke=0x4F0001F0:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F0001F8:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F0001FC:{0x3F000002|0x3F000006}
// PON_FIXTURE st: poke=0x4F000200:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F000208:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F00020C:{0x3F000002|0x3F000006}
// PON_FIXTURE st: poke=0x4F000210:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F000218:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F00021C:{0x3F000002|0x3F000006}
// PON_FIXTURE st: poke=0x4F000220:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F000224:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A} poke=0x4F000228:{0|0x3F800000|0xBF800000|0x3F000000|0x40000000|0xBE99999A}
// PON_FIXTURE st: poke=0x4F000260:{0|0x3F800000|0xBF800000|0x3E800000} poke=0x4F000264:{0|0x3F800000|0xBF000000} poke=0x4F000268:{0x3F800000|0xBF800000|0x3F400000}
// "geo": real shapes and transforms. Shapes: boxes 0x40000100 (1, 0.5, 0.25;
// radius 0.05), 0x40000200 (cube 0.5), 0x40000400 (2, 0.1, 1), the sphere
// 0x40000300 (radius 0.5; one vertex at the centre); a triangle 0x40000500.
// Transforms (B in A's space): 0x40200100 apart along x, 0x40200200 turned
// 45 degrees about z and overlapping, 0x40200300 turned about y above, 0x40200400
// deep inside, 0x40200500 turned about x and touching. The shapes' slots and
// the vector library run for real.
// PON_FIXTURE geo: poke=0x40000100:0x002B1610 poke=0x4000010C:0x3D4CCCCD poke=0x40000110:0x3F800000 poke=0x40000114:0x3F000000 poke=0x40000118:0x3E800000 poke=0x4000011C:0 poke=0x40000200:0x002B1610 poke=0x4000020C:0x00000000
// PON_FIXTURE geo: poke=0x40000210:0x3F000000 poke=0x40000214:0x3F000000 poke=0x40000218:0x3F000000 poke=0x4000021C:0 poke=0x40000300:0x002B14C8 poke=0x4000030C:0x3F000000 poke=0x40000400:0x002B1610 poke=0x4000040C:0x3D4CCCCD
// PON_FIXTURE geo: poke=0x40000410:0x40000000 poke=0x40000414:0x3DCCCCCD poke=0x40000418:0x3F800000 poke=0x4000041C:0 poke=0x40000500:0x0029F124 poke=0x40000510:0x00000000 poke=0x40000514:0x00000000 poke=0x40000518:0x00000000
// PON_FIXTURE geo: poke=0x40000520:0x3F800000 poke=0x40000524:0x00000000 poke=0x40000528:0x00000000 poke=0x40000530:0x00000000 poke=0x40000534:0x3F800000 poke=0x40000538:0x3E99999A poke=0x40200100:0x3F800000 poke=0x40200104:0x00000000
// PON_FIXTURE geo: poke=0x40200108:0x00000000 poke=0x4020010C:0 poke=0x40200110:0x00000000 poke=0x40200114:0x3F800000 poke=0x40200118:0x00000000 poke=0x4020011C:0 poke=0x40200120:0x00000000 poke=0x40200124:0x00000000
// PON_FIXTURE geo: poke=0x40200128:0x3F800000 poke=0x4020012C:0 poke=0x40200130:0x40400000 poke=0x40200134:0x3E4CCCCD poke=0x40200138:0x3DCCCCCD poke=0x4020013C:0 poke=0x40200200:0x3F3504F3 poke=0x40200204:0x3F3504F3
// PON_FIXTURE geo: poke=0x40200208:0x00000000 poke=0x4020020C:0 poke=0x40200210:0xBF3504F3 poke=0x40200214:0x3F3504F3 poke=0x40200218:0x00000000 poke=0x4020021C:0 poke=0x40200220:0x00000000 poke=0x40200224:0x00000000
// PON_FIXTURE geo: poke=0x40200228:0x3F800000 poke=0x4020022C:0 poke=0x40200230:0x3FF33333 poke=0x40200234:0x3ECCCCCD poke=0x40200238:0x3DCCCCCD poke=0x4020023C:0 poke=0x40200300:0x3F4CCCCD poke=0x40200304:0x00000000
// PON_FIXTURE geo: poke=0x40200308:0xBF19999A poke=0x4020030C:0 poke=0x40200310:0x00000000 poke=0x40200314:0x3F800000 poke=0x40200318:0x00000000 poke=0x4020031C:0 poke=0x40200320:0x3F19999A poke=0x40200324:0x00000000
// PON_FIXTURE geo: poke=0x40200328:0x3F4CCCCD poke=0x4020032C:0 poke=0x40200330:0x3E99999A poke=0x40200334:0x3E4CCCCD poke=0x40200338:0x40066666 poke=0x4020033C:0 poke=0x40200400:0x3F800000 poke=0x40200404:0x00000000
// PON_FIXTURE geo: poke=0x40200408:0x00000000 poke=0x4020040C:0 poke=0x40200410:0x00000000 poke=0x40200414:0x3F800000 poke=0x40200418:0x00000000 poke=0x4020041C:0 poke=0x40200420:0x00000000 poke=0x40200424:0x00000000
// PON_FIXTURE geo: poke=0x40200428:0x3F800000 poke=0x4020042C:0 poke=0x40200430:0x3F000000 poke=0x40200434:0x3E800000 poke=0x40200438:0x3DCCCCCD poke=0x4020043C:0 poke=0x40200500:0x3F800000 poke=0x40200504:0x00000000
// PON_FIXTURE geo: poke=0x40200508:0x00000000 poke=0x4020050C:0 poke=0x40200510:0x00000000 poke=0x40200514:0x3F60A940 poke=0x40200518:0x3EF57744 poke=0x4020051C:0 poke=0x40200520:0x00000000 poke=0x40200524:0xBEF57744
// PON_FIXTURE geo: poke=0x40200528:0x3F60A940 poke=0x4020052C:0 poke=0x40200530:0x3DCCCCCD poke=0x40200534:0x3F99999A poke=0x40200538:0x3E99999A poke=0x4020053C:0
// PON_FIXTURE geo: execute=0x0019AE50 execute=0x0019AE90 execute=0x0019A150 execute=0x000FA179 execute=0x0019AA00
// PON_FIXTURE geo: execute=0x0019AA20 execute=0x0019AA50 execute=0x001AC3E0 execute=0x001B69D0 execute=0x001B6AF0

// ---- the cache -----------------------------------------------------------------------------------
// A first simplex: A's support vertex towards B's first vertex, B's support
// vertex towards that one.
// PON_TEST: conv=thiscall this=0x40300100 args={0x40000100|0x40000200|0x40000400},{0x40000100|0x40000200|0x40000300|0x40000400},{0x40200100|0x40200200|0x40200300|0x40200400|0x40200500} ret=void use=geo
PON_FUNC(0x001A16B0) void hkGskCache::init(const hkShape* shapeA, const hkShape* shapeB, const hkTransform& aTb) {
    hkVector4 firstA, firstB;
    hkConvexVt(shapeA)->getFirstVertex(firstA);
    hkConvexVt(shapeB)->getFirstVertex(firstB);
    hkVector4 firstBinA;
    firstBinA.setTransformedPos_001B69D0(aTb, firstB);
    hkVector4 dir;
    dir.m_quad = firstBinA.m_quad - firstA.m_quad;
    hkVector4 vertexA;
    hkConvexVt(shapeA)->getSupportingVertex(dir, vertexA);
    m_vertexIds[0] = hkGsk_id(vertexA);
    dir.m_quad = firstBinA.m_quad - vertexA.m_quad;
    hkVector4 dirB;
    dirB.setRotatedInverseDir(*(const hkMatrix3*)&aTb, dir);
    dirB.m_quad = hkGsk_neg(dirB.m_quad);
    hkVector4 vertexB;
    hkConvexVt(shapeB)->getSupportingVertex(dirB, vertexB);
    m_vertexIds[1] = hkGsk_id(vertexB);
    m_vertexIds[2] = 0xFFFF;
    m_vertexIds[3] = 0xFFFF;
    m_dimA = 1;
    m_dimB = 1;
    m_maxDimA = (s8)hkConvexVt(shapeA)->getNumCollisionSpheres();
    m_maxDimB = (s8)hkConvexVt(shapeB)->getNumCollisionSpheres();
}

// B is a triangle (all three vertices, ids 0, 0x10, 0x20); A's support vertex
// along the triangle's normal turned towards A's first vertex.
// PON_TEST: conv=thiscall this=0x40300100 args={0x40000100|0x40000200|0x40000300|0x40000400},0x40000500,{0x40200100|0x40200200|0x40200300|0x40200400|0x40200500} ret=void use=geo
PON_FUNC(0x001A17A0) void hkGskCache::initTriangle(const hkShape* shapeA, const hkShape* triangleB,
                                                   const hkTransform& aTb) {
    m_vertexIds[1] = 0;
    m_vertexIds[2] = 0x10;
    m_vertexIds[3] = 0x20;
    const hkVector4* tri = (const hkVector4*)((const u8*)triangleB + 0x10);
    hkVector4 v[3];
    for (int i = 0; i < 3; i++)
        v[i].m_quad = hkTransformPosM(aTb, tri[i].m_quad);
    hkVector4 normal;
    normal.m_quad = hkCrossM(v[1].m_quad - v[0].m_quad, v[2].m_quad - v[1].m_quad);
    hkVector4 firstA;
    hkConvexVt(shapeA)->getFirstVertex(firstA);
    if (hkGsk_negative(hkDot3M(firstA.m_quad - v[0].m_quad, normal.m_quad)))
        normal.m_quad = hkGsk_neg(normal.m_quad);
    hkVector4 vertexA;
    hkConvexVt(shapeA)->getSupportingVertex(normal, vertexA);
    m_vertexIds[0] = hkGsk_id(vertexA);
    m_dimA = 1;
    m_dimB = 3;
    m_maxDimA = (s8)hkConvexVt(shapeA)->getNumCollisionSpheres();
    m_maxDimB = 3;
}

// ---- the closest points ------------------------------------------------------------------------
// The output of a separated query: the normal (-separation, A's space), the
// distance and the point on A: A's vertex (weight 1), B's vertex moved back
// along the normal by the distance (weight 0), or the closest point of two
// edges (weight 0.5).
// PON_TEST: conv=thiscall this=0x4F000100 args=ptr,0x40100100,0x40200100 ret=void use=st
// PON_TEST: poke=0x40100100:{0|0x3F800000|0xBF3504F3} poke=0x40100104:{0x3F800000|0|0x3F3504F3} poke=0x40100108:{0|0x3E99999A}
// PON_TEST: poke=0x4010010C:{0x3DCCCCCD|0|0xBD4CCCCD|0x3F800000} poke=0x4F000230:{0x3F000000|0xBF800000} poke=0x4F000234:{0|0x3E800000}
PON_FUNC(0x001A1AA0) void hkGsk::getClosestPoints(hkGskCache*, const hkVector4& separation, hkGskOutput& output) {
    output.m_distance = separation.m_quad[3];
    hkQuadReal normal = hkGsk_neg(separation.m_quad);
    *(hkQuadReal*)output.m_00 = normal;
    if (m_dimA == 1) {
        output.m_weight = 1.0f;
        output.m_pointA = m_verticesA[0];
        return;
    }
    if (m_dimB == 1) {
        f32 d = separation.m_quad[3];
        output.m_weight = 0.0f;
        output.m_pointA.m_quad = m_verticesB[0].m_quad + hkQuadSplat(d) * normal;
        return;
    }
    output.m_weight = 0.5f;
    output.m_pointA = m_closest.m_closestPointA;
}

// ---- simplex helpers -----------------------------------------------------------------------------
// Of a tetrahedron face's triangle (vertices 0..2, the new vertex 3), which
// vertex to keep: for each vertex whose two neighbours still have weight >=
// 0, the neighbour on p's side of the new vertex's projection gets -1; the
// first vertex with weight > 0 (or -1).
// A crafted near tie (0x40300100, p 0x40300200): (1 + 2^-12)^2 against
// 1 + 2^-11, equal once rounded to float.
// PON_TEST: args={0x4F000120|0x4F0001A0|0x40300100},{0x4F0001A0|0x4F000120|0x40200100|0x40300200},0x40100100 ret=int use=st seeds=300
// PON_TEST: poke=0x40300110:0x3F800000 poke=0x40300124:0x3F800000 poke=0x40300130:0x3F800800 poke=0x40300134:0x3F801000
// PON_TEST: poke=0x40300200:0x3F800000 poke=0x40300204:0x3F800800
// PON_TEST: poke=0x40300100:0 poke=0x40300104:0 poke=0x40300108:0 poke=0x40300114:0 poke=0x40300118:0 poke=0x40300120:0
// PON_TEST: poke=0x40300128:0 poke=0x40300138:0 poke=0x40300208:0
// PON_TEST: poke=0x40100100:{0xBF800000|0|0x3F000000|0x3F800000|0x7FC00000|0x80000000} poke=0x40100104:{0xBF800000|0|0x3F000000|0x3F800000|0x7FC00000|0x80000000} poke=0x40100108:{0xBF800000|0|0x3F000000|0x3F800000|0x7FC00000|0x80000000}
// PON_TEST: poke=0x40200100:{0|0x3F800000|0xBE800000} poke=0x40200104:{0|0x3F000000|0xBF800000} poke=0x40200108:{0|0x3F800000}
PON_FUNC(0x001A18F0) int hkGsk_selectTriangleVertex(const hkVector4* vertices, const hkVector4& p, f32* weights) {
    for (int i = 0; i < 3; i++) {
        int c = g_hkGskOtherA_002B17FE[i];
        int d = g_hkGskOtherB_002B17FC[i];
        if (!(weights[c] >= 0.0f))
            continue;
        if (!(weights[d] >= 0.0f))
            continue;
        hkQuadReal v = vertices[i].m_quad;
        hkQuadReal toNew = vertices[3].m_quad - v;
        hkQuadReal toC = vertices[c].m_quad - v;
        hkQuadReal toD = vertices[d].m_quad - v;
        hkQuadReal toP = p.m_quad - v;
        f32 pc = hkDot3M(toP, toC);
        f32 pd = hkDot3M(toP, toD);
        f32 nc = hkDot3M(toNew, toC);
        f32 nd = hkDot3M(toNew, toD);
        if ((x87)nc * pd > (x87)nd * pc)
            weights[d] = -1.0f;
        else
            weights[c] = -1.0f;
    }
    if (weights[0] > 0.0f)
        return 0;
    if (weights[1] > 0.0f)
        return 1;
    if (weights[2] > 0.0f)
        return 2;
    return -1;
}

// p against the triangle's edges: the normal n = (v2 - v1) x (v0 - v2) dotted
// with (p - v1) x (v2 - v1), (p - v2) x (v0 - v2), (p - v0) x (v1 - v0).
// PON_TEST: conv=thiscall this=0x4F000100 args={0x4F0001A0|0x4F000120|0x40200100},{0x4F000120|0x4F0001A0},{0|1|-1} ret=int
// PON_TEST: use=st seeds=400 poke=0x40200100:{0|0x3E800000|0xBF800000} poke=0x40200104:{0|0x3E800000|0x3F800000} poke=0x40200108:{0|0x3F800000}
PON_FUNC(0x001A1B40) int hkGsk::getTriangleRegion(const hkVector4& p, hkVector4* vertices, int setNormal) {
    hkQuadReal e0 = vertices[2].m_quad - vertices[1].m_quad;
    hkQuadReal e1 = vertices[0].m_quad - vertices[2].m_quad;
    hkQuadReal e2 = vertices[1].m_quad - vertices[0].m_quad;
    hkQuadReal n = hkCrossM(e0, e1);
    hkQuadReal k0 = hkCrossM(p.m_quad - vertices[1].m_quad, e0);
    hkQuadReal k1 = hkCrossM(p.m_quad - vertices[2].m_quad, e1);
    hkQuadReal k2 = hkCrossM(p.m_quad - vertices[0].m_quad, e2);
    hkQuadReal rx, ry, rz;
    hkTranspose3(k0, k1, k2, rx, ry, rz);
    hkQuadReal dots = hkRotateInverseDir(rx, ry, rz, n);
    int region = hkQuadSignMask(dots) & 7;
    m_regions.m_quad = dots;
    if (setNormal) {
        m_normal.m_quad = n;
        if (region == 7) {
            if (hkGsk_negative(hkDot3M(n, m_verticesB[0].m_quad - m_verticesA[0].m_quad))) {
                m_normal.m_quad = hkGsk_neg(n);
                hkVector4 t = vertices[0];
                vertices[0] = vertices[1];
                vertices[1] = t;
                t = vertices[4];
                vertices[4] = vertices[5];
                vertices[5] = t;
                f32 r = m_regions.m_quad[0];
                m_regions.m_quad[0] = m_regions.m_quad[1];
                m_regions.m_quad[1] = r;
                return 7;
            }
        }
    }
    return region;
}

// The tetrahedron (vertices 0..3, 3 the newest) against p (sign: A's side
// +1, B's -1): the face whose plane p is most outside of (signed squared
// distance over the normal's square), -1 if p is inside all of them; when two
// are close (within 1.1), the triangle vertex test decides.
// PON_TEST: args={0x4F000120|0x4F0001A0},{0x4F0001A0|0x4F000120|0x40200100},{0x3F800000|0xBF800000} ret=int
// PON_TEST: use=st seeds=400 execute=0x001A18F0 poke=0x40200100:{0|0x3E800000|0xBF800000} poke=0x40200104:{0|0x3E800000|0x3F800000} poke=0x40200108:{0|0x3F800000}
PON_FUNC(0x001A1D20) int hkGsk_getTetrahedronFace(const hkVector4* v, const hkVector4* p, f32 sign) {
    hkQuadReal a = v[1].m_quad - v[0].m_quad;
    hkQuadReal b = v[0].m_quad - v[2].m_quad;
    hkQuadReal c = v[3].m_quad - v[0].m_quad;
    hkQuadReal d = v[3].m_quad - v[1].m_quad;
    hkQuadReal e = v[3].m_quad - v[2].m_quad;
    hkQuadReal f = v[2].m_quad - v[1].m_quad;
    hkVector4 normals[3];
    normals[0].m_quad = hkCrossM(f, d);
    normals[1].m_quad = hkCrossM(b, e);
    normals[2].m_quad = hkCrossM(a, c);
    hkQuadReal q = hkQuadSplat(sign) * (p->m_quad - v[3].m_quad);
    hkQuadReal rx, ry, rz;
    hkTranspose3(normals[0].m_quad, normals[1].m_quad, normals[2].m_quad, rx, ry, rz);
    hkVector4 dots;
    dots.m_quad = hkRotateInverseDir(rx, ry, rz, q);
    hkVector4 squares;
    squares.m_quad = dots.m_quad * (hkQuadReal)((hkQuadInt)dots.m_quad & (hkQuadInt)g_hkGskAbsMask_0029F440);
    f32 ratio[3];
    for (int i = 0; i < 3; i++) {
        f32 nn = hkLengthSq3M(normals[i].m_quad);
        if (nn == 0.0f)
            ratio[i] = 3.40282346638528859812e+38f;
        else
            ratio[i] = (f32)((x87)squares.m_quad[i] / nn);
    }
    int best;
    f32 most, other;
    if (ratio[0] > ratio[1]) {
        best = 0;
        most = ratio[0];
        other = ratio[1];
    } else {
        best = 1;
        most = ratio[1];
        other = ratio[0];
    }
    f32 second;
    if (most > ratio[2]) {
        second = other > ratio[2] ? other : ratio[2];
    } else {
        best = 2;
        second = most;
        most = ratio[2];
    }
    if (most < g_hkGskMinRatio_0029F0A8)
        return -1;
    if ((x87)most > (x87)g_hkGskRatioFactor_0027ED08 * second)
        return best;
    return hkGsk_selectTriangleVertex(v, *p, (f32*)&dots);
}

// The edge (2 vertices) against the triangle (3), A's or B's (side 1 / -1:
// the edge is A's / B's). With normalFromEdge the triangle's plane decides:
// an edge crossing it is tested at the crossing point (1: inside the
// triangle), else its nearer vertex (inside: the edge is reduced to it, 0);
// otherwise the current direction's plane through the triangle's first
// vertex decides, the edge's second vertex inside makes it the only one. In
// the other cases the triangle loses a vertex (2): the one opposite the
// closest edge (closest segments, or the regions' ratios).
// PON_TEST: conv=thiscall this=0x4F000100 args=0x4F000120,0x4F0001A0,0x4F000100,0x4F000104,{0|1|0x100},{1|-1} ret=int
// PON_TEST: use=st seeds=400 execute=0x001A1B40 execute=0x0019D7C0
PON_FUNC(0x001A1F80) int hkGsk::reduceEdgeTriangle(hkVector4* edge, hkVector4* triangle, s32* dimEdge,
                                                   s32* dimTriangle, u8 normalFromEdge, int side) {
    if (normalFromEdge) {
        hkQuadReal t0 = triangle[0].m_quad;
        hkVector4 u, w;
        u.m_quad = triangle[1].m_quad - triangle[2].m_quad;
        w.m_quad = t0 - triangle[2].m_quad;
        hkQuadReal n = hkCrossM(u.m_quad, w.m_quad);
        hkQuadReal e0 = edge[0].m_quad;
        hkQuadReal e1 = edge[1].m_quad;
        f32 d0 = hkDot3M(n, e0 - t0);
        f32 d1 = hkDot3M(n, e1 - t0);
        if (hkGsk_negative(d1) != hkGsk_negative(d0)) {
            f32 t = d0 / (d0 - d1);
            hkVector4 cross;
            cross.m_quad = (g_hkQuadOne_002B09F0.m_quad - hkQuadSplat(t)) * e0 + hkQuadSplat(t) * e1;
            if (getTriangleRegion(cross, triangle, 0) == 7)
                return 1;
        } else {
            if (__builtin_fabsf(d1) < __builtin_fabsf(d0)) {
                edge[0] = edge[1];
                edge[1].m_quad = e0;
                hkVector4 t = edge[4];
                edge[4] = edge[5];
                edge[5] = t;
            }
            if (getTriangleRegion(edge[0], triangle, 1) == 7) {
                (*dimEdge)--;
                return 0;
            }
        }
        hkVector4 dirEdge;
        dirEdge.m_quad = edge[1].m_quad - edge[0].m_quad;
        hkClosestLineSegLineSegResult r1, r2;
        hkLineSegmentUtil_closestLineSegLineSeg(edge[0], dirEdge, triangle[2], u, r1);
        hkLineSegmentUtil_closestLineSegLineSeg(edge[0], dirEdge, triangle[2], w, r2);
        int k = r1.m_distanceSquared > r2.m_distanceSquared ? 1 : 0;
        triangle[k] = triangle[2];
        triangle[k + 4] = triangle[6];
        (*dimTriangle)--;
        return 2;
    }

    hkVector4 regions = m_regions;
    hkQuadReal n = m_normal.m_quad;
    hkQuadReal t0 = triangle[0].m_quad;
    hkQuadReal e1 = edge[1].m_quad;
    f32 d1 = hkDot3M(n, e1 - t0);
    hkQuadReal e0 = edge[0].m_quad;
    f32 d0 = hkDot3M(n, e0 - t0);
    if (hkGsk_negative(d0 * d1)) {
        f32 t = d0 / (d0 - d1);
        hkVector4 cross;
        cross.m_quad = (g_hkQuadOne_002B09F0.m_quad - hkQuadSplat(t)) * e0 + hkQuadSplat(t) * e1;
        if (getTriangleRegion(cross, triangle, 0) == 7)
            return 1;
    }
    int region = getTriangleRegion(edge[1], triangle, 0);
    if (region == 7) {
        (*dimEdge)--;
        edge[0] = edge[1];
        edge[4] = edge[5];
        m_blockedSide = side;
        return 0;
    }
    const f32* now = (const f32*)&m_regions;
    const f32* was = (const f32*)&regions;
    int drop;   // 0: the first vertex, 1: the second, 2: the third (already last)
    if (region == 6) {
        drop = 0;
    } else if (region == 5) {
        drop = 1;
    } else if (region == 3) {
        drop = 2;
    } else if (region == 1) {
        drop = ((x87)now[2] - was[2]) * was[1] < ((x87)now[1] - was[1]) * was[2] ? 2 : 1;
    } else if (region == 2) {
        drop = ((x87)now[0] - was[0]) * was[2] < ((x87)now[2] - was[2]) * was[0] ? 0 : 2;
    } else if (region == 4) {
        drop = ((x87)now[1] - was[1]) * was[0] < ((x87)now[0] - was[0]) * was[1] ? 1 : 0;
    } else {
        drop = 0;
    }
    (*dimTriangle)--;
    if (drop == 1) {
        triangle[1] = triangle[2];
        triangle[5] = triangle[6];
    } else if (drop == 0) {
        triangle[0] = triangle[2];
        triangle[4] = triangle[6];
    }
    return 2;
}

// After the penetration query (both sides up to three vertices): a vertex of
// one side inside the other side's triangle is the whole simplex; otherwise
// the closest pair of edges of the two sides is kept.
// PON_TEST: conv=thiscall this=0x4F000100 ret=void use=st seeds=400 execute=0x001A1B40 execute=0x0019D7C0
PON_FUNC(0x001A2360) void hkGsk::reduceSimplex() {
    if (m_dimB == 3) {
        for (int i = 0; i < m_dimA; i++) {
            if (getTriangleRegion(m_verticesA[i], m_verticesB, 0) == 7) {
                m_verticesA[0] = m_verticesA[i];
                m_dimA = 1;
                return;
            }
        }
    }
    if (m_dimA == 3) {
        for (int i = 0; i < m_dimB; i++) {
            if (getTriangleRegion(m_verticesB[i], m_verticesA, 0) == 7) {
                m_verticesBinB[0] = m_verticesBinB[i];
                m_verticesB[0] = m_verticesB[i];
                m_dimB = 1;
                return;
            }
        }
    }
    int numA = (m_dimA == 3) * 2 + 1;
    int numB = (m_dimB == 3) * 2 + 1;
    f32 best = 3.40282346638528859812e+38f;
    int bestA = 0;
    int bestB = 0;
    for (int i = 0; i < numA; i++) {
        for (int j = 0; j < numB; j++) {
            hkVector4 dirA, dirB;
            dirA.m_quad = m_verticesA[g_hkGskOtherA_002B17FE[i]].m_quad - m_verticesA[i].m_quad;
            dirB.m_quad = m_verticesB[g_hkGskOtherA_002B17FE[j]].m_quad - m_verticesB[j].m_quad;
            hkClosestLineSegLineSegResult r;
            hkLineSegmentUtil_closestLineSegLineSeg(m_verticesA[i], dirA, m_verticesB[j], dirB, r);
            if (r.m_distanceSquared < best) {
                best = r.m_distanceSquared;
                bestA = i;
                bestB = j;
            }
        }
    }
    if (numA == 3) {
        m_dimA--;
        m_verticesA[g_hkGskOtherB_002B17FC[bestA]] = m_verticesA[m_dimA];
    }
    if (numB == 3) {
        m_dimB--;
        int k = g_hkGskOtherB_002B17FC[bestB];
        m_verticesBinB[k] = m_verticesBinB[m_dimB];
        m_verticesB[k] = m_verticesB[m_dimB];
    }
}

// ---- the simplex step (inline in getClosestFeature and getPenetration) -------------------------------
// Reduces the simplex to the feature of B - A closest to the origin and sets
// the direction from it (0; m_normalDimB = m_dimB), or finds that the
// simplex encloses the origin or cannot be reduced (1).
static inline int hkGsk_solveSimplex(hkGsk* g) {
    hkVector4* A = g->m_verticesA;
    hkVector4* B = g->m_verticesB;
    hkVector4* BinB = g->m_verticesBinB;
    for (;;) {
        unsigned key = (unsigned)((g->m_dimA << 3 | g->m_dimB) - 9);
        if (key > 24)
            return 1;
        switch (key + 9) {
        case 0x0C: {   // 1, 4: B's tetrahedron
            int face = hkGsk_getTetrahedronFace(B, &A[0], -1.0f);
            if (face < 0)
                return 1;
            g->m_dimB--;
            B[face] = B[3];
            BinB[face] = BinB[3];
        }
            // fall through
        case 0x0B: {   // 1, 3: B's triangle
            int region = g->getTriangleRegion(A[0], B, 1);
            if (region == 7)
                goto normalSet;
            int v = g_hkGskTetraRegion_002B17F4[region];
            if (v < 0) {
                v += 8;
                if (v > 3)
                    v = 1;
                g->m_dimB--;
                B[v] = B[2];
                BinB[v] = BinB[2];
                goto edgeB;
            }
            int o1 = g_hkGskOtherB_002B17FC[v];
            int o2 = g_hkGskOtherA_002B17FE[v];
            hkQuadReal toP = A[0].m_quad - B[v].m_quad;
            hkQuadReal to1 = B[o1].m_quad - B[v].m_quad;
            hkQuadReal to2 = B[o2].m_quad - B[v].m_quad;
            f32 d1 = hkDot3M(toP, to1);
            hkQuadReal last = B[2].m_quad;
            g->m_dimB = 2;
            if (!hkGsk_negative(d1)) {
                B[o2].m_quad = last;
                BinB[o2] = BinB[2];
                continue;
            }
            B[o1].m_quad = last;
            BinB[o1] = BinB[2];
            if (hkGsk_negative(hkDot3M(toP, to2))) {
                int n = g->m_dimB;
                if (o2 == n)
                    o2 = o1;
                g->m_dimB = n - 1;
                B[o2] = B[n - 1];
                BinB[o2] = BinB[g->m_dimB];
            }
            continue;
        }
        case 0x0A:   // 1, 2: B's edge
        edgeB: {
            hkQuadReal b1 = B[1].m_quad;
            hkQuadReal e = b1 - B[0].m_quad;
            hkQuadReal d0 = B[0].m_quad - A[0].m_quad;
            hkQuadReal d1 = b1 - A[0].m_quad;
            bool n1 = hkGsk_negative(hkDot3M(d1, e));
            bool n0 = hkGsk_negative(hkDot3M(d0, e));
            if (n1 != n0) {
                g->m_normal.m_quad = hkCrossM(hkCrossM(d1, d0), e);
                g->m_normalDimB = g->m_dimB;
                return 0;
            }
            if (n1) {
                B[0].m_quad = b1;
                BinB[0] = BinB[1];
            }
            g->m_dimB--;
            goto point;
        }
        case 0x21: {   // 4, 1: A's tetrahedron
            int face = hkGsk_getTetrahedronFace(A, &B[0], 1.0f);
            if (face < 0)
                return 1;
            g->m_dimA--;
            A[face] = A[3];
        }
            // fall through
        case 0x19: {   // 3, 1: A's triangle
            int region = g->getTriangleRegion(B[0], A, -1);
            if (region == 7)
                goto normalSet;
            int v = g_hkGskTetraRegion_002B17F4[region];
            if (v < 0) {
                v += 8;
                if (v > 3)
                    v = 1;
                g->m_dimA--;
                A[v] = A[2];
                goto edgeA;
            }
            int o1 = g_hkGskOtherB_002B17FC[v];
            int o2 = g_hkGskOtherB_002B17FC[v + 2];
            hkQuadReal toP = B[0].m_quad - A[v].m_quad;
            hkQuadReal to1 = A[o1].m_quad - A[v].m_quad;
            hkQuadReal to2 = A[o2].m_quad - A[v].m_quad;
            f32 d1 = hkDot3M(toP, to1);
            hkQuadReal last = A[2].m_quad;
            g->m_dimA = 2;
            if (!hkGsk_negative(d1)) {
                A[o2].m_quad = last;
                continue;
            }
            f32 d2 = hkDot3M(toP, to2);
            A[o1].m_quad = last;
            if (hkGsk_negative(d2)) {
                int n = g->m_dimA;
                if (o2 == n)
                    o2 = o1;
                g->m_dimA = n - 1;
                A[o2] = A[n - 1];
            }
            continue;
        }
        case 0x11:   // 2, 1: A's edge
        edgeA: {
            hkQuadReal a1 = A[1].m_quad;
            hkQuadReal e = a1 - A[0].m_quad;
            hkQuadReal d0 = A[0].m_quad - B[0].m_quad;
            hkQuadReal d1 = a1 - B[0].m_quad;
            bool n1 = hkGsk_negative(hkDot3M(d1, e));
            bool n0 = hkGsk_negative(hkDot3M(d0, e));
            if (n1 != n0) {
                g->m_normal.m_quad = hkCrossM(e, hkCrossM(d1, d0));
                g->m_normalDimB = g->m_dimB;
                return 0;
            }
            if (n1) {
                A[0].m_quad = a1;
                g->m_verticesA2[0] = g->m_verticesA2[1];
            }
            g->m_dimA--;
            goto point;
        }
        case 0x13:   // 2, 3
        case 0x1A: {   // 3, 2
            int r;
            if (key + 9 == 0x13)
                r = g->reduceEdgeTriangle(A, B, &g->m_dimA, &g->m_dimB, g->m_normalDimB == 2, 1);
            else
                r = g->reduceEdgeTriangle(B, A, &g->m_dimB, &g->m_dimA, g->m_normalDimB == 2, -1);
            if (r == 1)
                return 1;
            if (r != 2)
                goto normalSet;
        }
            // fall through
        case 0x12: {   // 2, 2: two edges
            hkVector4 dirA, dirB;
            dirA.m_quad = A[1].m_quad - A[0].m_quad;
            dirB.m_quad = B[1].m_quad - B[0].m_quad;
            int r = hkLineSegmentUtil_closestLineSegLineSeg(A[0], dirA, B[0], dirB, g->m_closest);
            if (r == 0) {
                hkQuadReal n = hkCrossM(dirA.m_quad, dirB.m_quad);
                f32 d = hkDot3M(n, A[0].m_quad - B[0].m_quad);
                g->m_normal.m_quad = n;
                if (!hkGsk_negative(d))
                    g->m_normal.m_quad = hkGsk_neg(n);
                goto normalSet;
            }
            if (r & 1) {
                A[0] = A[1];
                g->m_dimA = 1;
            } else if (r & 2) {
                g->m_dimA = 1;
            }
            if (r & 4) {
                B[0] = B[1];
                BinB[0] = BinB[1];
                g->m_dimB = 1;
            } else if (r & 8) {
                g->m_dimB = 1;
            }
            continue;
        }
        case 0x09:   // 1, 1
        point:
            g->m_normal.m_quad = B[0].m_quad - A[0].m_quad;
        normalSet:
            g->m_normalDimB = g->m_dimB;
            return 0;
        default:
            return 1;
        }
    }
}

// ---- penetration -----------------------------------------------------------------------------------
// Whether a and b differ in x, y or z (|a - b| > Havok's zero vector).
static inline bool hkGsk_differ(hkQuadReal a, hkQuadReal b) {
    hkQuadReal d = (hkQuadReal)((hkQuadInt)(a - b) & (hkQuadInt)g_hkGskAbsMask_0029F440);
    return (hkQuadSignMask((hkQuadReal)(g_hkVectorZero_0037B7C0.m_quad < d)) & 7) != 0;
}

// The simplex encloses the origin: up to four points of B - A (A's vertex
// paired with B's) go to the penetration query, whose simplex comes back
// (duplicates removed, more than four vertices reduced) and is reduced to its
// closest feature; the direction is the query's normal reversed. Returns the
// query's result.
// PON_TEST: conv=thiscall this=0x4F000100 args=ptr,ptr,{0x40200100|0x40200200|0x40200300|0x40200400|0x40200500|0x40200600|0x40200600},ptr ret=int use=st use=geo seeds=400
// PON_TEST: execute=0x001A2360 execute=0x001A1B40 execute=0x001A1D20 execute=0x001A18F0 execute=0x001A1F80 execute=0x0019D7C0
// The copied-back counts are at most 3 each and reduceSimplex leaves at most
// four vertices (3 + 3 -> 1 + 3, 3 + 1 or 2 + 2; 3 + 2 -> 3 + 1 or 2 + 2;
// 2 + 3 -> 1 + 3 or 2 + 2), and the simplex step only lowers the counts: its
// cases (2, 3), (3, 2), (1, 4) and (4, 1) cannot run here.
// (The counts never leave 1..3, so the re-dispatch's jump out at 0x001A2D51
// cannot be taken either.)
// PON_TEST: dead=0x001A2D51-0x001A2D55 dead=0x001A29AF-0x001A29FE dead=0x001A2AB2-0x001A2AF6 dead=0x001A2C23-0x001A2C53
// PON_TEST: poke=0x40200600:0x3F800000 poke=0x40200614:0x3F800000 poke=0x40200628:0x3F800000
// PON_TEST: deref=0x001A5810:3:0x10 deref=0x001A5810:4:0x10
// PON_TEST: out=0x001A5810:3@0x0:{0x00000000|0x00000000|0x3F800000|0x00000000|0x00000000|0x00000000|0x3F800000|0x00000000|0x3E4CCCCD|0x00000000|0xBF800000|0x40000000|0x3E4CCCCD|0x00000000|0x00000000|0x00000000|0x00000000|0xBE99999A|0x3F800000|0x00000000|0xBF800000|0x00000000|0x00000000|0x00000000|0x3F800000|0x00000000|0x00000000|0x00000000|0x3F800000|0xBF800000|0x00000000|0x3F800000|0xBF800000|0xBF666666|0xBE4CCCCD} out=0x001A5810:3@0x4:{0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0xBECCCCCD|0x00000000|0xBF800000|0xBF000000|0x3E4CCCCD|0x00000000|0x00000000|0x00000000|0x00000000|0x3ECCCCCD|0x00000000|0x00000000|0xBF800000|0x00000000|0x00000000|0x00000000|0x00000000|0x3F800000|0x00000000|0x00000000|0x00000000|0x3F800000|0x00000000|0x00000000|0x3F800000|0xBDCCCCCD|0xBF666666} out=0x001A5810:3@0x8:{0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x3F666666|0x00000000|0x3F000000|0x3E99999A|0x3F800000|0x00000000|0x00000000|0x00000000|0x00000000|0xBF4CCCCD|0x00000000|0x00000000|0x3F000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x3E4CCCCD|0x3DCCCCCD}
// PON_TEST: out=0x001A5810:3@0xC:0x3F000003 out=0x001A5810:3@0x10:{0x00000000|0x3F800000|0x00000000|0x3F800000|0x3F800000|0x3F800000|0x3F800000|0x3F800000|0x00000000|0x3F800000|0xBF800000|0x40000000|0x3E4CCCCD|0x3F800000|0x3F800000|0x3F800000|0x3F800000|0xBE99999A|0x00000000|0x3F800000|0xBF800000|0x3F800000|0x3F800000|0x3F800000|0x00000000|0x00000000|0x3F800000|0x3F800000|0xBF800000|0x00000000|0x3F800000|0xBF800000|0x00000000|0xBF666666|0xBE4CCCCD} out=0x001A5810:3@0x14:{0x00000000|0x00000000|0x3F800000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x3F800000|0xBF800000|0xBF000000|0x3E4CCCCD|0x00000000|0x00000000|0x00000000|0x00000000|0x3ECCCCCD|0x3F800000|0x00000000|0xBF800000|0x00000000|0x00000000|0x00000000|0x3F800000|0x00000000|0x00000000|0x00000000|0x3F800000|0x00000000|0x00000000|0x3F800000|0x00000000|0xBDCCCCCD|0xBF666666}
// PON_TEST: out=0x001A5810:3@0x18:{0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x3F000000|0x3E99999A|0x3F800000|0x00000000|0x00000000|0x00000000|0x00000000|0xBF4CCCCD|0x00000000|0x00000000|0x3F000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x3E4CCCCD|0x3DCCCCCD} out=0x001A5810:3@0x1C:0x3F000003 out=0x001A5810:3@0x20:{0x3F800000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x3F800000|0x00000000|0x00000000|0x00000000|0xBF800000|0x40000000|0x3E4CCCCD|0x00000000|0x00000000|0x00000000|0x00000000|0xBE99999A|0x00000000|0x40000000|0xBF800000|0x00000000|0x00000000|0x00000000|0x00000000|0x3F800000|0x00000000|0xBF800000|0x00000000|0x3F800000|0xBF800000|0x00000000|0x3F800000|0xBF666666|0xBE4CCCCD}
// PON_TEST: out=0x001A5810:3@0x24:{0x00000000|0x3F800000|0x3F800000|0x3F800000|0x3F800000|0x3F800000|0x00000000|0x3F800000|0x00000000|0x00000000|0xBF800000|0xBF000000|0x3E4CCCCD|0x3F800000|0x3F800000|0x3F800000|0x3F800000|0x3ECCCCCD|0x00000000|0x00000000|0xBF800000|0x3F800000|0x3F800000|0x3F800000|0x00000000|0x00000000|0x3F800000|0x3F800000|0x00000000|0x00000000|0x3F800000|0x00000000|0x00000000|0xBDCCCCCD|0xBF666666} out=0x001A5810:3@0x28:{0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x3F800000|0x3F800000|0x3F000000|0x3E99999A|0x3F800000|0x00000000|0x00000000|0x00000000|0x00000000|0xBF4CCCCD|0x3F800000|0x00000000|0x3F000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x3E4CCCCD|0x3DCCCCCD} out=0x001A5810:3@0x2C:0x3F000003
// PON_TEST: out=0x001A5810:3@0x40:{0x3F800000|0x3F800000|0x00000000|0x3F800000|0x00000000|0x3F000000|0x3E4CCCCD|0x00000000|0x3F800000|0x3E4CCCCD|0x00000000|0x00000000|0x00000000|0xBF800000|0x40000000|0xBF000000|0x3F19999A|0x3F800000|0xBE99999A|0xBF800000|0x00000000|0x3FC00000|0xBE4CCCCD|0x3F99999A|0x3FC00000|0x3F99999A|0xBF19999A|0xBF666666|0xBF666666|0xBF666666|0xBE4CCCCD|0xBE4CCCCD|0x3FC00000|0x00000000|0xBF800000} out=0x001A5810:3@0x44:{0x3F800000|0x3F800000|0x00000000|0x3F800000|0x00000000|0x3F000000|0xBECCCCCD|0x00000000|0x00000000|0xBECCCCCD|0x00000000|0x00000000|0x00000000|0xBF800000|0xBF000000|0x40000000|0xBE4CCCCD|0x00000000|0x3ECCCCCD|0xBF800000|0x00000000|0x3F4CCCCD|0x3FC00000|0xBE99999A|0x3F4CCCCD|0xBE99999A|0x3E99999A|0xBDCCCCCD|0xBDCCCCCD|0xBDCCCCCD|0xBF666666|0xBF666666|0xBF19999A|0x00000000|0x3F800000} out=0x001A5810:3@0x48:{0x00000000|0x00000000|0x00000000|0x00000000|0x3F800000|0x3F000000|0x3F666666|0x3F800000|0x00000000|0x3F666666|0x00000000|0x00000000|0x00000000|0x3F000000|0x3E99999A|0xBE99999A|0x3ECCCCCD|0x00000000|0xBF4CCCCD|0x3F000000|0x00000000|0x3E4CCCCD|0x00000000|0xBF000000|0x3E4CCCCD|0xBF000000|0x3E4CCCCD|0x3E4CCCCD|0x3E4CCCCD|0x3E4CCCCD|0x3DCCCCCD|0x3DCCCCCD|0xBE99999A|0x00000000|0x00000000}
// PON_TEST: out=0x001A5810:3@0x4C:0x3F000003 out=0x001A5810:3@0x50:{0x3F000000|0x00000000|0x00000000|0x3F000000|0x3F800000|0x3F000000|0x3F800000|0x3F800000|0x00000000|0x3E4CCCCD|0x3F800000|0x3F800000|0x3F800000|0xBF800000|0x40000000|0xBF000000|0x3F19999A|0x00000000|0xBE99999A|0xBF800000|0x3F800000|0x3FC00000|0xBE4CCCCD|0x3F99999A|0x3FC00000|0x3F99999A|0xBF19999A|0xBF666666|0xBF666666|0xBF666666|0xBE4CCCCD|0xBE4CCCCD|0x3FC00000|0x3F800000|0x00000000} out=0x001A5810:3@0x54:{0x3F000000|0x00000000|0x00000000|0x3F000000|0x3F800000|0x3F000000|0x3F800000|0x3F800000|0x3F800000|0xBECCCCCD|0x00000000|0x00000000|0x00000000|0xBF800000|0xBF000000|0x40000000|0xBE4CCCCD|0x3F800000|0x3ECCCCCD|0xBF800000|0x00000000|0x3F4CCCCD|0x3FC00000|0xBE99999A|0x3F4CCCCD|0xBE99999A|0x3E99999A|0xBDCCCCCD|0xBDCCCCCD|0xBDCCCCCD|0xBF666666|0xBF666666|0xBF19999A|0x00000000|0x00000000}
// PON_TEST: out=0x001A5810:3@0x58:{0x3F000000|0x3F800000|0x3F800000|0x3F000000|0x00000000|0x3F000000|0x00000000|0x00000000|0x00000000|0x3F666666|0x00000000|0x00000000|0x00000000|0x3F000000|0x3E99999A|0xBE99999A|0x3ECCCCCD|0x00000000|0xBF4CCCCD|0x3F000000|0x00000000|0x3E4CCCCD|0x00000000|0xBF000000|0x3E4CCCCD|0xBF000000|0x3E4CCCCD|0x3E4CCCCD|0x3E4CCCCD|0x3E4CCCCD|0x3DCCCCCD|0x3DCCCCCD|0xBE99999A|0x00000000|0x00000000} out=0x001A5810:3@0x5C:0x3F000003 out=0x001A5810:3@0x60:{0x00000000|0x00000000|0x3F800000|0x00000000|0x00000000|0x3F800000|0x00000000|0x3F000000|0x3F800000|0x3E4CCCCD|0x00000000|0x00000000|0x00000000|0xBF800000|0x40000000|0xBF000000|0x3F19999A|0x00000000|0xBE99999A|0xBF800000|0x40000000|0x3FC00000|0xBE4CCCCD|0x3F99999A|0x3FC00000|0x3F99999A|0xBF19999A|0xBF666666|0xBF666666|0xBF666666|0xBE4CCCCD|0xBE4CCCCD|0x3FC00000|0xBF800000|0x3F800000}
// PON_TEST: out=0x001A5810:3@0x64:{0x00000000|0x00000000|0x3F800000|0x00000000|0x00000000|0x3F800000|0x00000000|0x3F000000|0x3F800000|0xBECCCCCD|0x3F800000|0x3F800000|0x3F800000|0xBF800000|0xBF000000|0x40000000|0xBE4CCCCD|0x00000000|0x3ECCCCCD|0xBF800000|0x00000000|0x3F4CCCCD|0x3FC00000|0xBE99999A|0x3F4CCCCD|0xBE99999A|0x3E99999A|0xBDCCCCCD|0xBDCCCCCD|0xBDCCCCCD|0xBF666666|0xBF666666|0xBF19999A|0x3F800000|0x00000000} out=0x001A5810:3@0x68:{0x3F800000|0x3F800000|0x00000000|0x3F800000|0x3F800000|0x00000000|0x00000000|0x3F000000|0x00000000|0x3F666666|0x00000000|0x00000000|0x00000000|0x3F000000|0x3E99999A|0xBE99999A|0x3ECCCCCD|0x3F800000|0xBF4CCCCD|0x3F000000|0x00000000|0x3E4CCCCD|0x00000000|0xBF000000|0x3E4CCCCD|0xBF000000|0x3E4CCCCD|0x3E4CCCCD|0x3E4CCCCD|0x3E4CCCCD|0x3DCCCCCD|0x3DCCCCCD|0xBE99999A|0x00000000|0x00000000} out=0x001A5810:3@0x6C:0x3F000003
// PON_TEST: out=0x001A5810:3@0x80:{4|3|4|1|3|4|3|4|3|4|3|3|3|3|3|3|3|3|3|3|3|3|3|3|3|3|3|3|3|3|3|3|3|3|3} out=0x001A5810:5@0x0:{0x00000000|0x3F800000|0x00000000|0x3F19999A|0x00000000|0x3F800000|0x00000000|0x3F19999A|0x00000000|0x00000000|0x00000000|0x3F800000|0x00000000|0x00000000|0x00000000|0x3F19999A|0x00000000|0x3F800000|0x00000000|0x00000000|0x00000000|0x3F800000|0x00000000|0x00000000|0x00000000|0x3F800000|0x00000000|0x00000000|0x3F800000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x3F800000} out=0x001A5810:5@0x4:{0x00000000|0x00000000|0xBF800000|0x00000000|0x3F4CCCCD|0x00000000|0x00000000|0x3F4CCCCD|0x3F800000|0x00000000|0x00000000|0x00000000|0x00000000|0x3F800000|0x00000000|0x3F4CCCCD|0xBF800000|0x00000000|0x00000000|0x00000000|0x3F800000|0x00000000|0x00000000|0x3F800000|0x00000000|0x00000000|0x00000000|0x00000000|0x00000000|0x3F800000|0x00000000|0x00000000|0x3F800000|0x00000000|0x00000000}
// PON_TEST: out=0x001A5810:5@0x8:{0x3F800000|0x00000000|0x00000000|0x3F4CCCCD|0xBF19999A|0x00000000|0xBF800000|0x00000000|0x00000000|0x3F800000|0x3F800000|0x00000000|0xBF800000|0x00000000|0x3F800000|0x00000000|0x00000000|0x00000000|0x3F800000|0x3F800000|0x00000000|0x00000000|0x3F800000|0x00000000|0x3F800000|0x00000000|0xBF800000|0x3F800000|0x00000000|0x00000000|0x3F800000|0xBF800000|0x00000000|0x3F800000|0x00000000} out=0x001A5810:5@0xC:0
PON_FUNC(0x001A25B0) int hkGsk::getPenetration(const hkShape* shapeA, const hkShape* shapeB, const hkTransform& aTb,
                                               hkGskCache*) {
    hkGskPenetrationSimplex simplex;
    hkVector4 minkowski[4];
    hkGskPenetrationOutput out;
    hkQuadReal a0 = m_verticesA[0].m_quad;
    hkQuadReal b0 = m_verticesB[0].m_quad;
    minkowski[0].m_quad = a0 - b0;
    hkQuadReal b0inB = m_verticesBinB[0].m_quad;
    simplex.m_numVertices = 4;
    simplex.m_verticesA[0].m_quad = a0;
    simplex.m_verticesB[0].m_quad = b0inB;
    if (m_dimB >= 3) {
        minkowski[1].m_quad = a0 - m_verticesB[1].m_quad;
        simplex.m_verticesB[1] = m_verticesBinB[1];
        minkowski[2].m_quad = a0 - m_verticesB[2].m_quad;
        simplex.m_verticesA[1].m_quad = a0;
        simplex.m_verticesA[2].m_quad = a0;
        simplex.m_verticesB[2] = m_verticesBinB[2];
        if (m_dimB > 3) {
            minkowski[3].m_quad = a0 - m_verticesB[3].m_quad;
            simplex.m_verticesA[3].m_quad = a0;
            simplex.m_verticesB[3] = m_verticesBinB[3];
        } else if (m_dimA > 1) {
            hkQuadReal a1 = m_verticesA[1].m_quad;
            minkowski[3].m_quad = a1 - b0;
            simplex.m_verticesA[3].m_quad = a1;
            simplex.m_verticesB[3].m_quad = b0inB;
        } else {
            simplex.m_numVertices = 3;
        }
    } else if (m_dimA < 3) {
        simplex.m_numVertices = 1;
    } else {
        hkQuadReal a1 = m_verticesA[1].m_quad;
        minkowski[1].m_quad = a1 - b0;
        simplex.m_verticesA[1].m_quad = a1;
        hkQuadReal a2 = m_verticesA[2].m_quad;
        minkowski[2].m_quad = a2 - b0;
        simplex.m_verticesB[1].m_quad = b0inB;
        simplex.m_verticesA[2].m_quad = a2;
        simplex.m_verticesB[2].m_quad = b0inB;
        if (m_dimA > 3) {
            hkQuadReal a3 = m_verticesA[3].m_quad;
            minkowski[3].m_quad = a3 - b0;
            simplex.m_verticesA[3].m_quad = a3;
            simplex.m_verticesB[3].m_quad = b0inB;
        } else if (m_dimB > 1) {
            minkowski[3].m_quad = a0 - m_verticesB[1].m_quad;
            simplex.m_verticesA[3].m_quad = a0;
            simplex.m_verticesB[3] = m_verticesBinB[1];
        } else {
            simplex.m_numVertices = 3;
        }
    }
    int result = hkGsk_calcPenetration_001A5810(shapeA, shapeB, aTb, &simplex, minkowski, out);
    m_verticesA[0] = simplex.m_verticesA[0];
    m_verticesA[1] = simplex.m_verticesA[1];
    m_verticesA[2] = simplex.m_verticesA[2];
    m_verticesBinB[0] = simplex.m_verticesB[0];
    m_verticesBinB[1] = simplex.m_verticesB[1];
    m_verticesBinB[2] = simplex.m_verticesB[2];
    if (simplex.m_numVertices == 1) {
        m_normal.m_quad = (hkQuadReal){1.0f, 0.0f, 0.0f, 0.0f};
        m_dimB = 1;
        m_dimA = 1;
        return result;
    }
    hkQuadReal a1 = m_verticesA[1].m_quad;
    hkQuadReal a2 = m_verticesA[2].m_quad;
    m_dimB = 3;
    m_dimA = 3;
    if (!hkGsk_differ(a1, a2) || !hkGsk_differ(m_verticesA[0].m_quad, a2))
        m_dimA = 2;
    if (!hkGsk_differ(m_verticesA[0].m_quad, a1)) {
        m_dimA--;
        m_verticesA[0] = m_verticesA[m_dimA];
    }
    hkQuadReal b1 = m_verticesBinB[1].m_quad;
    hkQuadReal b2 = m_verticesBinB[2].m_quad;
    if (!hkGsk_differ(b1, b2) || !hkGsk_differ(m_verticesBinB[0].m_quad, b2))
        m_dimB--;
    if (m_dimB >= 2 && !hkGsk_differ(m_verticesBinB[0].m_quad, b1)) {
        m_dimB--;
        m_verticesBinB[0] = m_verticesBinB[m_dimB];
    }
    for (int i = 0; i < m_dimB; i++)
        m_verticesB[i].m_quad = hkTransformPosM(aTb, m_verticesBinB[i].m_quad);
    if (m_dimB + m_dimA > 4)
        reduceSimplex();
    m_blockedSide = 0;
    hkGsk_solveSimplex(this);
    m_normal.m_quad = hkGsk_neg(out.m_normal.m_quad);
    return result;
}

// ---- the query ---------------------------------------------------------------------------------------
// One support vertex of A along the direction (B's against it, in B's
// space): added (true) unless the shape has no more vertices, the side is
// blocked this iteration, or it is not farther along the direction than the
// simplex's vertices (|d| d > tolerance from the first; not below it from
// the second and third).
static inline bool hkGsk_addSupportA(hkGsk* g, const hkShape* shapeA, const hkGskCache* cache, f32 tolerance) {
    if (g->m_dimA == cache->m_maxDimA || g->m_blockedSide == 1)
        return false;
    hkConvexVt(shapeA)->getSupportingVertex(g->m_normal, g->m_verticesA[g->m_dimA]);
    int n = g->m_dimA;
    hkQuadReal v = g->m_verticesA[n].m_quad;
    hkQuadReal dir = g->m_normal.m_quad;
    f32 s0 = hkDot3M(v - g->m_verticesA[0].m_quad, dir);
    if (!((x87)__builtin_fabsf(s0) * s0 > (x87)tolerance))
        return false;
    if (n == 3) {
        f32 s2 = hkDot3M(v - g->m_verticesA[2].m_quad, dir);
        if ((x87)__builtin_fabsf(s2) * s2 < (x87)tolerance)
            return false;
    }
    if (n == 2 || n == 3) {
        f32 s1 = hkDot3M(v - g->m_verticesA[1].m_quad, dir);
        if ((x87)__builtin_fabsf(s1) * s1 < (x87)tolerance)
            return false;
    }
    g->m_dimA = n + 1;
    return true;
}
static inline bool hkGsk_addSupportB(hkGsk* g, const hkShape* shapeB, const hkTransform& aTb, const hkGskCache* cache,
                                     f32 tolerance) {
    if (g->m_dimB == cache->m_maxDimB || g->m_blockedSide == -1)
        return false;
    hkVector4 dir;
    dir.m_quad = hkGsk_neg(hkGsk_rotateInverse(aTb, g->m_normal.m_quad));
    hkConvexVt(shapeB)->getSupportingVertex(dir, g->m_verticesBinB[g->m_dimB]);
    int n = g->m_dimB;
    hkQuadReal v = g->m_verticesBinB[n].m_quad;
    f32 s0 = hkDot3M(v - g->m_verticesBinB[0].m_quad, dir.m_quad);
    if (!((x87)__builtin_fabsf(s0) * s0 > (x87)tolerance))
        return false;
    if (n == 3) {
        f32 s2 = hkDot3M(v - g->m_verticesBinB[2].m_quad, dir.m_quad);
        if ((x87)__builtin_fabsf(s2) * s2 < (x87)tolerance)
            return false;
    }
    if (n == 2 || n == 3) {
        f32 s1 = hkDot3M(v - g->m_verticesBinB[1].m_quad, dir.m_quad);
        if ((x87)__builtin_fabsf(s1) * s1 < (x87)tolerance)
            return false;
    }
    g->m_verticesB[n].m_quad = hkTransformPosM(aTb, g->m_verticesBinB[n].m_quad);
    g->m_dimB++;
    return true;
}

// GJK from the cached simplex: 0 when the shapes are apart (separation: the
// unit normal from A to B in A's space, w the distance), 3 (or the
// penetration query's result) when they touch; the simplex goes back into
// the cache. Odd iterations try A's support vertex first, even ones B's; the
// tolerance doubles each iteration (from 1e-10).
// PON_TEST: conv=thiscall this=0x4F000100 args={0x40000100|0x40000200|0x40000400},{0x40000100|0x40000200|0x40000300|0x40000400},{0x40200100|0x40200200|0x40200300|0x40200400|0x40200500},0x40300100,ptr ret=int use=geo seeds=300
// PON_TEST: poke=0x40300100:{0x00030005|0x00070000|0x00010002|0x00060004|0x00020001|0x00050007|0x00000003} poke=0x40300104:{0x00040006|0xFFFFFFFF|0x00020005|0x00070001|0x00030000}
// PON_TEST: poke=0x40300108:{0xFFFF0101|0xFFFF0102|0xFFFF0201|0x01FF0101|0xFFFF0202|0xFFFF0103|0xFFFF0301|0x03030101|0xFFFF0103|0x01FF0103}
// PON_TEST: poke=0x4F00010C:{0|1|0x100} poke=0x4F000108:{1|2|3} stub=0x001A25B0:{0|1|3}
// PON_TEST: execute=0x001A1B40 execute=0x001A1D20 execute=0x001A18F0 execute=0x001A1F80 execute=0x0019D7C0
PON_FUNC(0x001A3080) int hkGsk::getClosestFeature(const hkShape* shapeA, const hkShape* shapeB,
                                                  const hkTransform& aTb, hkGskCache* cache, hkVector4& separation) {
    m_dimA = cache->m_dimA;
    m_dimB = cache->m_dimB;
    hkConvexVt(shapeA)->convertVertexIdsToVertices(cache->m_vertexIds, m_dimA, m_verticesA);
    hkConvexVt(shapeB)->convertVertexIdsToVertices(cache->m_vertexIds + m_dimA, m_dimB, m_verticesBinB);
    for (int i = 0; i < m_dimB; i++)
        m_verticesB[i].m_quad = hkTransformPosM(aTb, m_verticesBinB[i].m_quad);
    f32 epsilon = hkGsk_bits(0x2EDBE6FF);
    int iteration = 0;
    int result = 0;
    for (;;) {
        epsilon = (f32)((x87)epsilon + epsilon);
        iteration++;
        m_blockedSide = 0;
        int touching = hkGsk_solveSimplex(this);
        f32 nn = hkLengthSq3M(m_normal.m_quad);
        f32 d = hkDot3M(m_verticesB[0].m_quad - m_verticesA[0].m_quad, m_normal.m_quad);
        if (touching || ((x87)epsilon * g_hkGskEpsilon_002B1908) * nn >= ((x87)d * d) * d) {
            if (!m_skipPenetration) {
                result = getPenetration(shapeA, shapeB, aTb, cache);
            } else {
                if (m_dimB + m_dimA > 4) {
                    if (m_dimA > m_dimB) {
                        m_dimA = 3;
                        m_dimB = 1;
                    } else {
                        m_dimA = 1;
                        m_dimB = 3;
                    }
                }
                result = 3;
            }
            break;
        }
        f32 tolerance = (f32)((x87)nn * epsilon);
        if (iteration & 1) {
            if (hkGsk_addSupportA(this, shapeA, cache, tolerance))
                continue;
            if (hkGsk_addSupportB(this, shapeB, aTb, cache, tolerance))
                continue;
        } else {
            if (hkGsk_addSupportB(this, shapeB, aTb, cache, tolerance))
                continue;
            if (hkGsk_addSupportA(this, shapeA, cache, tolerance))
                continue;
        }
        break;
    }
    hkQuadReal diff = m_verticesB[0].m_quad - m_verticesA[0].m_quad;
    hkQuadReal n = m_normal.m_quad;
    f32 inv = hkInvSqrtNewtonM(hkLengthSq3M(n));
    separation.m_quad = hkQuadSplat(inv) * n;
    separation.m_quad[3] = hkDot3M(diff, n) * inv;
    cache->m_dimA = (s8)m_dimA;
    cache->m_dimB = (s8)m_dimB;
    int i = 0;
    do {
        cache->m_vertexIds[i] = hkGsk_id(m_verticesA[i]);
        i++;
    } while (i < m_dimA);
    u16* ids = &cache->m_vertexIds[i];
    int j = 0;
    do {
        *ids++ = hkGsk_id(m_verticesBinB[j]);
        j++;
    } while (j < m_dimB);
    return result;
}
