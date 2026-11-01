// hkBoxBoxCollisionDetection.cpp - Havok library (hkcollide): the box-box
// collision query (0x0019EAF0-0x0019FFFF; the object continues with part 2's
// 0x001A0150-0x001A16AF): the separating axis tests, the vertex / edge
// features and the contact manifold of two boxes.
//
// Callers: the box-box agent (0x00191B10 / 0x00191C20, timer "TtBoxBox") and
// the query's other methods (0x001A0740-0x001A14F0). No strings; class and
// method names are hypotheses (the query's name follows hkBoxBoxAgent.cpp).
// .rdata: the box corner signs (0x002B1870, eight vectors), the neighbour
// flips of a vertex (0x002B18F0), FLT_EPSILON (0x002B1900) and the 0.98 normal
// tolerance (0x002B1810).
//
// Float code: packed SSE in the original's operation order; the edge axis
// terms and square roots are x87 (53-bit precision), rounded where the
// original stores a float.
#include "havok/hkcollide/hkBoxBoxCollisionDetection.h"
#include "havok/hkcollide/hkCollideMathUtil.h"

// The corner signs of a box (vertex bits 4..6 = x, y, z negative).
extern const hkVector4 g_hkBoxCorners_002B1870[8];
PON_REF(0x002B1870, &g_hkBoxCorners_002B1870);
// The sign flips to a vertex's neighbours (bits 4..6), then 0 (the vertex).
extern const u16 g_hkBoxNeighbourFlips_002B18F0[7];
PON_REF(0x002B18F0, &g_hkBoxNeighbourFlips_002B18F0);
extern const f32 g_hkFltEpsilon_002B1900;
PON_REF(0x002B1900, &g_hkFltEpsilon_002B1900);
extern const f32 g_hkBoxNormalTolerance_002B1810;   // 0.98f
PON_REF(0x002B1810, &g_hkBoxNormalTolerance_002B1810);
// |x| mask (0x7FFFFFFF in every lane; .rdata 0x0029F440) and the sign mask
// (0x80000000; 0x002B1290, 0x0029F950).
extern const hkQuadReal g_hkAbsMask_0029F440;
PON_REF(0x0029F440, &g_hkAbsMask_0029F440);
extern const hkQuadReal g_hkSignMask_002B1290;
PON_REF(0x002B1290, &g_hkSignMask_002B1290);
extern const hkQuadReal g_hkSignMaskB_0029F950;
PON_REF(0x0029F950, &g_hkSignMaskB_0029F950);

// The manifold's library methods (part 2's code).
PON_REF(0x001A1650, &hkBoxBoxManifold::addPoint);
PON_REF(0x001A15D0, &hkBoxBoxManifold::removePoint);

static inline hkQuadReal hkBB_and(hkQuadReal a, hkQuadReal b) {
    return (hkQuadReal)((hkQuadInt)a & (hkQuadInt)b);
}
static inline hkQuadReal hkBB_xor(hkQuadReal a, hkQuadReal b) {
    return (hkQuadReal)((hkQuadInt)a ^ (hkQuadInt)b);
}
static inline f32 hkBB_bits(u32 bits) {
    union {
        u32 u;
        f32 f;
    } x;
    x.u = bits;
    return x.f;
}
// t * v without the translation: (c0 x + c1 y) + c2 z.
static inline hkQuadReal hkBB_rotate(const hkTransform& t, hkQuadReal v) {
    return (t.m_rotation[0].m_quad * HK_SPLAT(v, 0) + t.m_rotation[1].m_quad * HK_SPLAT(v, 1)) +
           t.m_rotation[2].m_quad * HK_SPLAT(v, 2);
}
// B's point in A's space: the aTb columns, (c0 x + c1 y) + (c2 z + t).
static inline hkQuadReal hkBB_bToA(const hkBoxBoxCollisionDetection* d, hkQuadReal v) {
    hkQuadReal z = d->m_aTb[2].m_quad * HK_SPLAT(v, 2) + d->m_aTb[3].m_quad;
    hkQuadReal y = d->m_aTb[1].m_quad * HK_SPLAT(v, 1);
    hkQuadReal x = d->m_aTb[0].m_quad * HK_SPLAT(v, 0);
    return (x + y) + z;
}

// ---- edge counting (the manifold's completeness) ---------------------------------------------
// Two-bit counters per box edge (x edges 0-3, y 4-7, z 8-11): a counter is
// incremented unless its high bit is set.
static inline void hkBB_countBit(u32* counts, int index) {
    u32 bit = 1u << (index * 2);
    u32 c = *counts;
    if (!(c & (bit + bit)))
        *counts = c + bit;
}

// The three edges at the vertex (bits 4..6 of `vertices`), except those along
// the face's axis `face`.
// PON_TEST: args=int,ptr,{0|1|2|3} ret=void poke=0x40100100:{0|0x55|0xAAAAAA|0x400004}
PON_FUNC(0x0019EAF0) void hkBoxBox_countFaceVertexEdges(int vertices, u32* edgeCounts, int face) {
    int v = vertices >> 4;
    u32 x = ~v & 1;
    u32 y = ~((u32)v >> 1) & 1;
    u32 z = ~((u32)v >> 2) & 1;
    if (face != 0)
        hkBB_countBit(edgeCounts, y + z * 2);
    if (face != 1)
        hkBB_countBit(edgeCounts, x + z * 2 + 4);
    if (face != 2)
        hkBB_countBit(edgeCounts, x + y * 2 + 8);
}

// The edge `feature` (axis in bits 0..3, vertex in bits 4..6).
// PON_TEST: args=int,ptr ret=void poke=0x40100100:{0|0x55|0xAAAAAA|0x400004}
PON_FUNC(0x0019EB80) void hkBoxBox_countEdge(int feature, u32* edgeCounts) {
    int v = feature >> 4;
    u32 x = ~v & 1;
    u32 y = ~((u32)v >> 1) & 1;
    u32 z = ~((u32)v >> 2) & 1;
    int axis = feature & 0xF;
    int index;
    if (axis == 0)
        index = y + z * 2;
    else if (axis == 1)
        index = x + z * 2 + 4;
    else
        index = x + y * 2 + 8;
    hkBB_countBit(edgeCounts, index);
}

// The face (0..2) a vertex's sign bits name: x set -> 0, else y set -> 1, else 2.
static inline int hkBB_faceOf(int vertices) {
    int v = vertices >> 4;
    if (v & 1)
        return 0;
    return (v & 2) ? 1 : 2;
}

// "mfold": a manifold (0x40000100) with points (feature index, vertices) of
// all three kinds.
// PON_FIXTURE mfold: poke=0x40000154:{0|2|3|3|4|5|8} poke=0x40000150:{0|1|3|4}
// PON_FIXTURE mfold: poke=0x40000120:{0x00100000|0x00500003|0x00000006|0x00700004|0x00100006|0x00300001|0x00600007|0x00200002} poke=0x40000126:{0x00100000|0x00500003|0x00000006|0x00700004|0x00100006|0x00300001|0x00600007|0x00200002}
// PON_FIXTURE mfold: poke=0x4000012C:{0x00100000|0x00500003|0x00000006|0x00700004|0x00100006|0x00300001|0x00600007|0x00200002} poke=0x40000132:{0x00100000|0x00500003|0x00000006|0x00700004|0x00100006|0x00300001|0x00600007|0x00200002}
// PON_FIXTURE mfold: poke=0x40000138:{0x00100000|0x00500003|0x00000006|0x00700004|0x00100006|0x00300001|0x00600007|0x00200002} poke=0x4000013E:{0x00100000|0x00500003|0x00000006|0x00700004|0x00100006|0x00300001|0x00600007|0x00200002}
// PON_FIXTURE mfold: poke=0x40000144:{0x00100000|0x00500003|0x00000006|0x00700004|0x00100006|0x00300001|0x00600007|0x00200002} poke=0x4000014A:{0x00100000|0x00500003|0x00000006|0x00700004|0x00100006|0x00300001|0x00600007|0x00200002}

// manifold.m_isComplete: set at four face-vertex points; with three or more
// points otherwise when no box edge was counted exactly once (`this` is not
// used).
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40000100,{0x10|0x20|0x40|0x70|0},{0x30|0x00|0x20|0x50} ret=void
// PON_TEST: use=mfold execute=0x0019EAF0 execute=0x0019EB80 seeds=400
PON_FUNC(0x0019EBE0) void hkBoxBoxCollisionDetection::checkManifoldComplete(hkBoxBoxManifold& manifold,
                                                                           int verticesA, int verticesB) {
    if (manifold.m_numPoints < 3)
        return;
    if (manifold.m_faceVertexPoints >= 4) {
        manifold.m_isComplete = 1;
        return;
    }
    int faceA = hkBB_faceOf(verticesA);
    int faceB = hkBB_faceOf(verticesB);
    u32 countsA = 0;
    u32 countsB = 0;
    int n = manifold.m_numPoints;
    if (n > 0) {
        const hkFeaturePointCache* p = manifold.m_points;
        do {
            u16 f = p->m_featureIndex;
            if (f <= 2) {
                hkBoxBox_countFaceVertexEdges(p->m_vertices, &countsB, faceB);
            } else if (f <= 5) {
                hkBoxBox_countFaceVertexEdges(p->m_vertices, &countsA, faceA);
            } else {
                hkBoxBox_countEdge(f, &countsA);
                hkBoxBox_countEdge(p->m_vertices, &countsB);
            }
            p++;
        } while (--n);
    }
    manifold.m_isComplete = !((int)(countsA & 0x555555) > 0 || (int)(countsB & 0x555555) > 0);
}

// Whether the pair is among the manifold's points (searched from the last).
// PON_TEST: conv=thiscall this=0x4F000100 args=ptr,ptr ret=ptr
// PON_TEST: poke=0x4F000154:{0|1|3|8|-1} poke=0x4F000120:{0x00100000|0x00200001} poke=0x4F000126:{0x00200001|0x00100000}
// PON_TEST: poke=0x4F00012C:{0x00100000|0x00300002} poke=0x40100100:{0x00100000|0x00200001|0x00300002|0x00100001}
PON_FUNC(0x0019ED00) hkBool* hkBoxBoxManifold::findInManifold(hkBool* result, const hkFeaturePointCache& fpp) const {
    for (int i = m_numPoints - 1; i >= 0; i--) {
        if (m_points[i].m_featureIndex == fpp.m_featureIndex && m_points[i].m_vertices == fpp.m_vertices) {
            result->m_bool = 1;
            return result;
        }
    }
    result->m_bool = 0;
    return result;
}

// ---- small vector helpers ------------------------------------------------------------------------
// "vec": four lanes with ties, negatives and NaN at 0x40000100; scalars at
// 0x40100100 / 0x40200100.
// PON_FIXTURE vec: poke=0x40000100:{0|0x3F800000|0xBF800000|0x7FC00000|0x3F000000} poke=0x40000104:{0|0x3F800000|0x40000000|0x7FC00000}
// PON_FIXTURE vec: poke=0x40000108:{0|0x3F800000|0xBF000000|0x447A0000} poke=0x4000010C:{0|0x3F800000|0x7FC00000}
// PON_FIXTURE vec: poke=0x40100100:{0|0x3F800000|0x7FC00000|0xBF800000} poke=0x40200100:{0|0x3F800000|0x447A0000|0x7FC00000}
// PON_FIXTURE vec: poke=0x40300100:{0|0x3F000000|0x4479FFFF|0x447A0000|0x7FC00000}
// PON_FIXTURE vec: poke=0x40200104:{0|0x3F800000|0x447A0000} poke=0x40200108:{0|0x447A0000|0xBF800000}

// The x, y, z lanes of v greater than s, as bits.
// PON_TEST: args=ptr,ptr,ptr ret=void use=vec
PON_FUNC(0x0019ED50) void hkBoxBox_maskGreater(const hkVector4& v, const f32& s, int& mask) {
    mask = hkQuadSignMask((hkQuadReal)(hkQuadSplat(s) < v.m_quad)) & 7;
}

// v = 1 / sqrt(v + FLT_EPSILON) for x, y, z (x87); w = 0.
// PON_TEST: args=ptr ret=void use=vec
PON_FUNC(0x0019ED90) void hkBoxBox_invSqrt3(hkVector4& v) {
    v.m_quad[0] = (f32)((x87)1.0f / hkFsqrt((x87)v.m_quad[0] + g_hkFltEpsilon_002B1900));
    v.m_quad[1] = (f32)((x87)1.0f / hkFsqrt((x87)v.m_quad[1] + g_hkFltEpsilon_002B1900));
    v.m_quad[2] = (f32)((x87)1.0f / hkFsqrt((x87)v.m_quad[2] + g_hkFltEpsilon_002B1900));
    v.m_quad[3] = 0.0f;
}

// a = c > d.x ? b.x : a, lane by lane.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=void use=vec
PON_FUNC(0x0019EDE0) void hkBoxBox_selectIfGreater(hkVector4& a, const hkVector4& b, const hkVector4& c,
                                                   const hkVector4& d) {
    hkQuadReal mask = (hkQuadReal)(HK_SPLAT(d.m_quad, 0) < c.m_quad);
    hkQuadReal keep = (hkQuadReal)(~(hkQuadInt)mask & (hkQuadInt)a.m_quad);
    a.m_quad = (hkQuadReal)((hkQuadInt)hkBB_and(mask, HK_SPLAT(b.m_quad, 0)) | (hkQuadInt)keep);
}

// ---- the query's features --------------------------------------------------------------------------
// "det": the query at 0x4F000100: transforms of A / B (0x4B000000 /
// 0x4B100000: rotations with rounding entries, translations), the extents,
// boundaries (+ tolerance 0.05), aTb (columns of a rotation about z and a
// translation) and its translations; the result's contact point array and the
// contact manager's stub vftable (0x5B630004 addContactPoint, ret 0x10).
// PON_FIXTURE det: poke=0x4F000100:0x40000100 poke=0x4F000104:0x40100100 poke=0x4F000108:0x40200100
// PON_FIXTURE det: poke=0x4F00010C:0x4C000000 poke=0x4C000000:0x4C000100 poke=0x4C000104:0x5B630004
// PON_FIXTURE det: poke=0x4F000110:0x4C200000 poke=0x4C200000:0x4E100000 poke=0x4E100000:0x4E200000
// PON_FIXTURE det: poke=0x4E100004:{0|1|2|4} poke=0x4E100008:{8|4|0x80000004}
// PON_FIXTURE det: poke=0x4F000114:0x4B000000 poke=0x4F000118:0x4B100000
// PON_FIXTURE det: poke=0x4B000000:{0x3F800000|0x3F3504F3} poke=0x4B000004:{0|0x3F3504F3} poke=0x4B000008:0 poke=0x4B00000C:0
// PON_FIXTURE det: poke=0x4B000010:{0|0xBF3504F3} poke=0x4B000014:{0x3F800000|0x3F3504F3} poke=0x4B000018:0 poke=0x4B00001C:0
// PON_FIXTURE det: poke=0x4B000020:0 poke=0x4B000024:0 poke=0x4B000028:{0x3F800000|0x3F7FFFFF} poke=0x4B00002C:0
// PON_FIXTURE det: poke=0x4B000030:{0|0x3FC00000} poke=0x4B000034:{0|0x3DCCCCCD} poke=0x4B000038:{0|0x40000000} poke=0x4B00003C:0
// PON_FIXTURE det: poke=0x4B100000:{0x3F800000|0x3F7FFFFF} poke=0x4B100004:0 poke=0x4B100008:{0|0x3E000000} poke=0x4B10000C:0
// PON_FIXTURE det: poke=0x4B100010:0 poke=0x4B100014:{0x3F800000|0xBF800000} poke=0x4B100018:0 poke=0x4B10001C:0
// PON_FIXTURE det: poke=0x4B100020:{0|0x3E000000} poke=0x4B100024:0 poke=0x4B100028:0x3F800000 poke=0x4B10002C:0
// PON_FIXTURE det: poke=0x4B100030:{0|0x3F800000|0x40400000} poke=0x4B100034:{0x3F800000|0xBF000000} poke=0x4B100038:{0|0x3DCCCCCD} poke=0x4B10003C:0
// PON_FIXTURE det: poke=0x4F000120:{0x3F800000|0x3F000000} poke=0x4F000124:{0x3F800000|0x3E800000} poke=0x4F000128:{0x3F000000|0x3F800000} poke=0x4F00012C:0
// PON_FIXTURE det: poke=0x4F000130:{0x3F800000|0x3E99999A} poke=0x4F000134:{0x3F000000|0x40400000} poke=0x4F000138:{0x3F800000|0x3E800000} poke=0x4F00013C:0
// PON_FIXTURE det: poke=0x4F000140:{0x3F866666|0x3F0CCCCD} poke=0x4F000144:{0x3F866666|0x3E99999A} poke=0x4F000148:{0x3F0CCCCD|0x3F866666} poke=0x4F00014C:0x3D4CCCCD
// PON_FIXTURE det: poke=0x4F000150:{0x3F866666|0x3EB33333} poke=0x4F000154:{0x3F0CCCCD|0x404CCCCD} poke=0x4F000158:{0x3F866666|0x3E99999A} poke=0x4F00015C:0x3D4CCCCD
// PON_FIXTURE det: poke=0x4F000160:{0x3D4CCCCD|0x3C23D70A|0} poke=0x4F000164:0x3C23D70A
// PON_FIXTURE det: poke=0x4F000170:{0x3F800000|0x3F3504F3|0x3F7FFFFF} poke=0x4F000174:{0|0x3F3504F3|0x3C23D70A} poke=0x4F000178:0 poke=0x4F00017C:0
// PON_FIXTURE det: poke=0x4F000180:{0|0xBF3504F3|0xBC23D70A} poke=0x4F000184:{0x3F800000|0x3F3504F3|0x3F7FFFFF} poke=0x4F000188:0 poke=0x4F00018C:0
// PON_FIXTURE det: poke=0x4F000190:0 poke=0x4F000194:0 poke=0x4F000198:0x3F800000 poke=0x4F00019C:0
// PON_FIXTURE det: poke=0x4F0001A0:{0|0x3FC00000|0xBF800000|0x40000000} poke=0x4F0001A4:{0|0x3F000000|0xBF000000} poke=0x4F0001A8:{0|0x3DCCCCCD|0x3F800000} poke=0x4F0001AC:0
// PON_FIXTURE det: poke=0x4F0001B0:{0|0x3FC00000|0xBF800000|0x40400000} poke=0x4F0001B4:{0|0x3F000000|0xBF000000|0x3F800000} poke=0x4F0001B8:{0|0x3DCCCCCD|0x40000000} poke=0x4F0001BC:0
// PON_FIXTURE det: poke=0x4F0001C0:{0|0x3FC00000|0xBF800000} poke=0x4F0001C4:{0|0x3F000000|0xBFC00000} poke=0x4F0001C8:{0|0x3DCCCCCD|0x40000000} poke=0x4F0001CC:0
// "vinfo": a vertex info at 0x40200100 (points, normal, sign, distance, feature index)
// and a feature pair at 0x40100100.
// PON_FIXTURE vinfo: poke=0x40200100:{0x3F800000|0xBF000000} poke=0x40200104:{0|0x3F000000} poke=0x40200108:{0x3E800000|0xBF800000} poke=0x4020010C:0
// PON_FIXTURE vinfo: poke=0x40200110:{0x3F000000|0xBF800000} poke=0x40200114:{0x3F800000|0} poke=0x40200118:{0|0x3E000000} poke=0x4020011C:0
// PON_FIXTURE vinfo: poke=0x40200120:{0|0x3F3504F3} poke=0x40200124:{0x3F800000|0x3F3504F3} poke=0x40200128:0 poke=0x4020012C:0
// PON_FIXTURE vinfo: poke=0x40200130:{0x3F800000|0xBF800000} poke=0x40200134:{0xBC23D70A|0x3D4CCCCD|0} poke=0x40200138:{0|1|2|3|4|5|6|7|6}
// PON_FIXTURE vinfo: poke=0x40100100:{0|1|2|3|4|5|6|0x10} poke=0x40100102:{0x0010|0x0070|0x0800|0x0850} poke=0x40100104:{7|0x1234}

// The separating normal of a feature: -sign along A's axis (faces of A), along
// B's axis in A's space (faces of B), or the edge pair's normal.
// PON_TEST: conv=thiscall this=0x4F000100 args=ptr,0x40100100,0x40200100,int ret=void use=det use=vinfo
// PON_TEST: poke=0x40100100:{0|1|2|3|4|5}
PON_FUNC(0x0019EE30) void hkBoxBoxCollisionDetection::calcSeparatingNormal(hkVector4& normal,
                                                                          const hkFeaturePointCache& fpp,
                                                                          const hkBoxBoxVertexInfo& info, int) {
    u16 type = info.m_featureIndex;
    if (type <= 2) {
        int k = fpp.m_featureIndex;
        normal.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
        ((f32*)&normal)[k] = -info.m_sign;
        return;
    }
    if (type <= 5) {
        f32 s = -info.m_sign;
        normal.m_quad = hkQuadSplat(s) * ((const hkVector4*)((const u8*)this + 0x40))[fpp.m_featureIndex].m_quad;
        return;
    }
    normal = info.m_normal;
}

// Whether the manifold's normal is no longer within 0.98 of the cached one
// (B's space; computed from the A-space normal on first use), or the
// manifold has fewer than two points.
// PON_TEST: conv=thiscall this=0x4F000100 args=ptr,0x40200100 ret=ptr use=det
// PON_TEST: poke=0x40200154:{0|1|2|5} poke=0x40200159:{0|1}
// PON_TEST: poke=0x40200100:{0|0x3F800000|0x3F7D70A4} poke=0x40200104:{0x3F800000|0|0x3E4CCCCD} poke=0x40200108:{0|0x3DCCCCCD}
// PON_TEST: poke=0x40200110:{0|0x3F800000} poke=0x40200114:{0x3F800000|0} poke=0x40200118:{0|0x3DCCCCCD}
// PON_TEST: execute=0x001B6AF0
PON_FUNC(0x0019EEB0) hkBool* hkBoxBoxCollisionDetection::manifoldNormalChanged(hkBool* result,
                                                                              hkBoxBoxManifold& manifold) {
    if (manifold.m_numPoints < 2) {
        manifold.m_normalInBValid = 0;
        result->m_bool = 1;
        return result;
    }
    if (!manifold.m_normalInBValid) {
        manifold.m_normalInB.setRotatedInverseDir(*(const hkMatrix3*)&m_aTb[0], manifold.m_normal);
        manifold.m_normalInBValid = 1;
    }
    hkQuadReal n = manifold.m_normalInB.m_quad;
    hkQuadReal z = m_aTb[2].m_quad * HK_SPLAT(n, 2);
    hkQuadReal y = m_aTb[1].m_quad * HK_SPLAT(n, 1);
    hkQuadReal inA = (m_aTb[0].m_quad * HK_SPLAT(n, 0) + y) + z;
    f32 d = hkDot3M(manifold.m_normal.m_quad, inA);
    result->m_bool = d < g_hkBoxNormalTolerance_002B1810;
    return result;
}

// |t[j] row_i - t[i] row_j| with row_k = (aTb's x, y, z of lane k, 0) and t =
// B's centre in A's space.
// PON_TEST: conv=thiscall this=0x4F000100 args=ptr,{0|1|2},{0|1|2} ret=void use=det
PON_FUNC(0x0019EF80) void hkBoxBoxCollisionDetection::calcEdgeTerms(hkVector4& out, int i, int j) {
    hkQuadReal rowI = {m_aTb[0].m_quad[i], m_aTb[1].m_quad[i], m_aTb[2].m_quad[i], 0.0f};
    hkQuadReal rowJ = {m_aTb[0].m_quad[j], m_aTb[1].m_quad[j], m_aTb[2].m_quad[j], 0.0f};
    hkQuadReal d = hkQuadSplat(m_translation.m_quad[j]) * rowI - hkQuadSplat(m_translation.m_quad[i]) * rowJ;
    out.m_quad = d;
    out.m_quad = hkBB_and(d, g_hkAbsMask_0029F440);
}

// The sign float of a vertex (1.0 with bits 8..11 of the vertices in bits 28..31).
static inline u32 hkBB_signBits(u16 vertices) {
    return 0x3F800000u | (((u32)vertices & 0xFFFFFF00u) << 20);
}

// Vertex `fpp.m_vertices` of B: in B's space, then in A's.
// PON_TEST: conv=thiscall this=0x4F000100 args=ptr,0x40100100 ret=void use=det use=vinfo
PON_FUNC(0x0019F040) void hkBoxBoxCollisionDetection::getVertexOfB(hkBoxBoxVertexInfo& info,
                                                                  const hkFeaturePointCache& fpp) {
    info.m_featureIndex = fpp.m_featureIndex;
    *(u32*)&info.m_sign = hkBB_signBits(fpp.m_vertices);
    const hkVector4& corner = *(const hkVector4*)((const u8*)g_hkBoxCorners_002B1870 + (fpp.m_vertices & 0xF0));
    info.m_pointInB.m_quad = m_radiusB.m_quad * corner.m_quad;
    info.m_pointInA.m_quad = hkBB_bToA(this, info.m_pointInB.m_quad);
}

// Vertex `fpp.m_vertices` of A: in A's space, then in B's.
// PON_TEST: conv=thiscall this=0x4F000100 args=ptr,0x40100100 ret=void use=det use=vinfo
PON_FUNC(0x0019F190) void hkBoxBoxCollisionDetection::getVertexOfA(hkBoxBoxVertexInfo& info,
                                                                  const hkFeaturePointCache& fpp) {
    info.m_featureIndex = fpp.m_featureIndex;
    *(u32*)&info.m_sign = hkBB_signBits(fpp.m_vertices);
    const hkVector4& corner = *(const hkVector4*)((const u8*)g_hkBoxCorners_002B1870 + (fpp.m_vertices & 0xF0));
    hkQuadReal p = m_radiusA.m_quad * corner.m_quad;
    info.m_pointInA.m_quad = p;
    hkQuadReal rx, ry, rz;
    hkTranspose3(m_aTb[0].m_quad, m_aTb[1].m_quad, m_aTb[2].m_quad, rx, ry, rz);
    info.m_pointInB.m_quad = hkRotateInverseDir(rx, ry, rz, p - m_aTb[3].m_quad);
}

// The contact point of a vertex of B on face fpp.m_featureIndex of A.
// PON_TEST: conv=thiscall this=0x4F000100 args=ptr,0x40100100,0x40200100 ret=void use=det use=vinfo
// PON_TEST: poke=0x40100100:{0|1|2}
PON_FUNC(0x0019F0F0) void hkBoxBoxCollisionDetection::setPointFromVertexOfB(hkProcessCdPoint& point,
                                                                           const hkFeaturePointCache& fpp,
                                                                           const hkBoxBoxVertexInfo& info) {
    int k = fpp.m_featureIndex;
    point.m_contactPointId = fpp.m_contactPointId;
    point.m_contact.m_position.m_quad = hkTransformPosM(*m_wTb, info.m_pointInB.m_quad);
    f32 s = -info.m_sign;
    point.m_contact.m_separatingNormal.m_quad = hkQuadSplat(s) * m_wTa->m_rotation[k].m_quad;
    point.m_contact.m_position.m_quad[3] = info.m_distance;
}

// The contact point of a vertex of A on face fpp.m_featureIndex (3..5) of B.
// PON_TEST: conv=thiscall this=0x4F000100 args=ptr,0x40100100,0x40200100 ret=void use=det use=vinfo
// PON_TEST: poke=0x40100100:{3|4|5}
PON_FUNC(0x0019F260) void hkBoxBoxCollisionDetection::setPointFromVertexOfA(hkProcessCdPoint& point,
                                                                           const hkFeaturePointCache& fpp,
                                                                           const hkBoxBoxVertexInfo& info) {
    int k = fpp.m_featureIndex;
    point.m_contactPointId = fpp.m_contactPointId;
    point.m_contact.m_position.m_quad = hkTransformPosM(*m_wTa, info.m_pointInA.m_quad);
    f32 s = -info.m_sign;
    point.m_contact.m_separatingNormal.m_quad = hkQuadSplat(s) * m_wTb->m_rotation[k - 3].m_quad;
    point.m_contact.m_position.m_quad[3] = info.m_distance;
}

// The contact point of an edge pair (the point and normal in A's space).
// PON_TEST: conv=thiscall this=0x4F000100 args=ptr,0x40100100,0x40200100 ret=void use=det use=vinfo
PON_FUNC(0x0019F300) void hkBoxBoxCollisionDetection::setPointFromEdges(hkProcessCdPoint& point,
                                                                       const hkFeaturePointCache& fpp,
                                                                       const hkBoxBoxVertexInfo& info) {
    point.m_contactPointId = fpp.m_contactPointId;
    point.m_contact.m_position.m_quad = hkTransformPosM(*m_wTa, info.m_pointInA.m_quad);
    point.m_contact.m_separatingNormal.m_quad = hkBB_rotate(*m_wTa, info.m_normal.m_quad);
    point.m_contact.m_position.m_quad[3] = info.m_distance;
}

// Adds the feature as a manifold point and a contact point, unless a face
// point lies within the tolerance of it already, the manifold is full, the
// new normal opposes the previous point's or the manager refuses the point.
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40000100,0x40200100,0x40100100 ret=void use=det use=vinfo use=mfold
// PON_TEST: poke=0x40100100:{0|1|2|3|4|5|6|7} stub=0x001A1650:{0|1|2|-1} stub=0x5B630004:{0|5|0xFFFF|0x10001}
// PON_TEST: poke=0x4E200000:{0x3F800000|0|0x3FC00000} poke=0x4E200004:{0|0x3F800000} poke=0x4E200008:{0|0x3DCCCCCD}
// PON_TEST: poke=0x4E200010:{0|0xBF800000|0x3F800000} poke=0x4E200014:{0x3F800000|0} poke=0x4E200018:0
// PON_TEST: poke=0x4E200030:{0x3F800000|0x40000000} poke=0x4E200034:{0|0x3F800000} poke=0x4E200038:{0|0x3DCCCCCD}
// PON_TEST: poke=0x4E200040:{0|0x3F800000} poke=0x4E200044:{0x3F800000|0xBF800000} poke=0x4E200048:0
// PON_TEST: shallow=0x0019F0F0 shallow=0x0019F260 shallow=0x0019F300 deref=0x5B630004:3:32 seeds=300
PON_FUNC(0x0019F3B0) void hkBoxBoxCollisionDetection::addManifoldPoint(hkBoxBoxManifold& manifold,
                                                                      hkBoxBoxVertexInfo& info,
                                                                      hkFeaturePointCache& fpp) {
    u16 key = fpp.m_featureIndex;
    if (key <= 5) {
        hkQuadReal w;
        if (key <= 2)
            w = hkTransformPosM(*m_wTb, info.m_pointInB.m_quad);
        else
            w = hkTransformPosM(*m_wTa, info.m_pointInA.m_quad);
        const hkFeaturePointCache* p = manifold.m_points;
        for (int i = 0; i < manifold.m_numPoints; i++, p++) {
            if (p->m_featureIndex <= 5) {
                x87 limit = (x87)m_tolerance * m_tolerance + g_hkFltEpsilon_002B1900;
                const hkProcessCdPoint& c = m_result->m_contactPoints->m_data[i];
                f32 d2 = hkLengthSq3M(w - c.m_contact.m_position.m_quad);
                if ((x87)d2 <= limit)
                    return;
            }
        }
    }
    if (manifold.m_numPoints >= 8)
        return;
    int index = manifold.addPoint(*m_bodyA, *m_bodyB, fpp);
    if (index < 0)
        return;
    hkArray<hkProcessCdPoint>* points = m_result->m_contactPoints;
    if (points->m_size == (points->m_capacityAndFlags & 0x7FFFFFFF))
        hkArrayUtil::reserveMore(points, 0x30);
    hkProcessCdPoint* point = &points->m_data[points->m_size];
    points->m_size++;
    u16 type = info.m_featureIndex;
    if (type <= 2)
        setPointFromVertexOfB(*point, fpp, info);
    else if (type <= 5)
        setPointFromVertexOfA(*point, fpp, info);
    else
        setPointFromEdges(*point, fpp, info);
    if (manifold.m_numPoints > 1) {
        hkArray<hkProcessCdPoint>* all = m_result->m_contactPoints;
        const hkProcessCdPoint& previous = all->m_data[all->m_size - 2];
        f32 d = hkDot3M(previous.m_contact.m_separatingNormal.m_quad, point->m_contact.m_separatingNormal.m_quad);
        if (d <= 0) {
            m_result->m_contactPoints->m_size--;
            manifold.removePoint(index, *m_bodyA, *m_bodyB);
            return;
        }
    }
    u16 id = m_contactMgr->addContactPoint(*m_bodyA, *m_bodyB, *m_input, *point);
    manifold.m_points[index].m_contactPointId = id;
    if (id == HK_INVALID_CONTACT_POINT) {
        m_result->m_contactPoints->m_size--;
        manifold.removePoint(index, *m_bodyA, *m_bodyB);
        return;
    }
    fpp.m_contactPointId = id;
    point->m_contactPointId = manifold.m_points[index].m_contactPointId;
    if (fpp.m_featureIndex <= 5)
        manifold.m_faceVertexPoints++;
}

// The neighbours of a vertex of B (the vertex itself last), skipping flips in
// excludeMask and pairs already in the manifold: added if inside A's
// boundary and not deeper than minDistance.
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40000100,{0x00100000|0x00500001|0x00000002},{7|0x1234},{0|0x10|0x30|0x70},{0xBF800000|0xBD4CCCCD|0x3F800000}
// PON_TEST: ret=void use=det use=mfold seeds=200 shallow=0x0019F040
PON_FUNC(0x0019F610) void hkBoxBoxCollisionDetection::tryVertexOfBNeighbours(hkBoxBoxManifold& manifold,
                                                                            hkFeaturePointCache fpp,
                                                                            u16 excludeMask, f32 minDistance) {
    for (const u16* flip = g_hkBoxNeighbourFlips_002B18F0; flip < g_hkBoxNeighbourFlips_002B18F0 + 7; flip++) {
        if (*flip & excludeMask)
            continue;
        hkFeaturePointCache pair;
        pair.m_featureIndex = fpp.m_featureIndex;
        pair.m_vertices = (u16)((fpp.m_vertices ^ *flip) | (fpp.m_vertices & 0xFF0F));
        pair.m_contactPointId = fpp.m_contactPointId;
        bool found = false;
        for (int i = manifold.m_numPoints - 1; i >= 0; i--) {
            if (manifold.m_points[i].m_featureIndex == pair.m_featureIndex &&
                manifold.m_points[i].m_vertices == pair.m_vertices) {
                found = true;
                break;
            }
        }
        if (found)
            continue;
        hkBoxBoxVertexInfo info;
        getVertexOfB(info, pair);
        if ((u8)(hkQuadSignMask((hkQuadReal)(hkQuadAbs(info.m_pointInA.m_quad) < m_boundaryA.m_quad)) & 7) != 7)
            continue;
        int k = info.m_featureIndex;
        x87 dist = (x87)info.m_sign * info.m_pointInA.m_quad[k] - m_radiusA.m_quad[k];
        info.m_distance = (f32)dist;
        if (!(dist >= (x87)minDistance - g_hkFltEpsilon_002B1900))
            continue;
        addManifoldPoint(manifold, info, pair);
    }
}

// The neighbours of a vertex of A, tested against B's boundary.
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40000100,{0x00100003|0x00500004|0x00000005},{7|0x1234},{0|0x10|0x30|0x70},{0xBF800000|0xBD4CCCCD|0x3F800000}
// PON_TEST: ret=void use=det use=mfold seeds=200 shallow=0x0019F190
PON_FUNC(0x0019F730) void hkBoxBoxCollisionDetection::tryVertexOfANeighbours(hkBoxBoxManifold& manifold,
                                                                            hkFeaturePointCache fpp,
                                                                            u16 excludeMask, f32 minDistance) {
    for (const u16* flip = g_hkBoxNeighbourFlips_002B18F0; flip < g_hkBoxNeighbourFlips_002B18F0 + 7; flip++) {
        if (*flip & excludeMask)
            continue;
        hkFeaturePointCache pair;
        pair.m_featureIndex = fpp.m_featureIndex;
        pair.m_vertices = (u16)((fpp.m_vertices ^ *flip) | (fpp.m_vertices & 0xFF0F));
        pair.m_contactPointId = fpp.m_contactPointId;
        bool found = false;
        for (int i = manifold.m_numPoints - 1; i >= 0; i--) {
            if (manifold.m_points[i].m_featureIndex == pair.m_featureIndex &&
                manifold.m_points[i].m_vertices == pair.m_vertices) {
                found = true;
                break;
            }
        }
        if (found)
            continue;
        hkBoxBoxVertexInfo info;
        getVertexOfA(info, pair);
        if ((u8)(hkQuadSignMask((hkQuadReal)(hkQuadAbs(info.m_pointInB.m_quad) < m_boundaryB.m_quad)) & 7) != 7)
            continue;
        int k = info.m_featureIndex;
        x87 dist = -((x87)info.m_sign * info.m_pointInB.m_quad[k - 3]) - m_radiusB.m_quad[k - 3];
        info.m_distance = (f32)dist;
        if (!(dist >= (x87)minDistance - g_hkFltEpsilon_002B1900))
            continue;
        addManifoldPoint(manifold, info, pair);
    }
}

// ---- transforms and the separating axis tests ------------------------------------------------
// aTb = wTa^-1 wTb (columns and translation), the translation B - A in A's
// space and in B's.
// PON_TEST: conv=thiscall this=0x4F000100 ret=void use=det
PON_FUNC(0x0019F850) void hkBoxBoxCollisionDetection::setupTransforms() {
    hkQuadReal rx, ry, rz;
    {
        const hkTransform& a = *m_wTa;
        hkTranspose3(a.m_rotation[0].m_quad, a.m_rotation[1].m_quad, a.m_rotation[2].m_quad, rx, ry, rz);
    }
    const hkVector4* b = &m_wTb->m_rotation[0];
    hkVector4* out = m_aTb;
    for (int i = 4; i != 0; i--) {
        out->m_quad = hkRotateInverseDir(rx, ry, rz, b->m_quad);
        out++;
        b++;
    }
    {
        const hkTransform& a = *m_wTa;
        hkTranspose3(a.m_rotation[0].m_quad, a.m_rotation[1].m_quad, a.m_rotation[2].m_quad, rx, ry, rz);
        hkQuadReal ta = hkRotateInverseDir(rx, ry, rz, a.m_translation.m_quad);
        m_translation = m_aTb[3];
        m_translation.m_quad = m_translation.m_quad - ta;
        m_aTb[3] = m_translation;
    }
    hkTranspose3(m_aTb[0].m_quad, m_aTb[1].m_quad, m_aTb[2].m_quad, rx, ry, rz);
    m_translationInB.m_quad = hkRotateInverseDir(rx, ry, rz, m_translation.m_quad);
}

// The 15 axes: A's faces, B's faces, then the nine edge pairs (scaled by the
// inverse lengths of the edge cross products; degenerate axes never
// separate). Each separation is stored; a separation above the tolerance
// ends the test (false).
// PON_TEST: conv=thiscall this=0x4F000100 args=ptr ret=ptr use=det seeds=400
// PON_TEST: execute=0x0019EF80 execute=0x0019ED90 execute=0x0019EDE0 execute=0x0019ED50
PON_FUNC(0x0019F9D0) hkBool* hkBoxBoxCollisionDetection::checkIntersection(hkBool* result) {
    hkVector4 big;
    big.m_quad = (hkQuadReal){hkBB_bits(0x4479FFFF), 0.0f, 0.0f, 0.0f};
    hkVector4 never;
    never.m_quad = (hkQuadReal){hkBB_bits(0xDBB1A2BC), 0.0f, 0.0f, 0.0f};
    hkQuadReal a1 = hkQuadAbs(m_aTb[1].m_quad);
    hkQuadReal a2 = hkQuadAbs(m_aTb[2].m_quad);
    hkQuadReal a0 = hkQuadAbs(m_aTb[0].m_quad);

    // A's faces.
    hkQuadReal rB = m_radiusB.m_quad;
    hkQuadReal proj = ((a0 * HK_SPLAT(rB, 0) + a1 * HK_SPLAT(rB, 1)) + a2 * HK_SPLAT(rB, 2)) + m_radiusA.m_quad;
    hkQuadReal sep = hkQuadAbs(m_translation.m_quad) - proj;
    f32 tol = m_tolerance;
    if (hkQuadSignMask((hkQuadReal)(hkQuadSplat(tol) < sep)) & 7) {
        result->m_bool = 0;
        return result;
    }
    m_faceSepA[0] = sep[0];
    m_faceSepA[1] = sep[1];
    m_faceSepA[2] = sep[2];

    // B's faces.
    {
        hkQuadReal r0, r1, r2;
        hkTranspose3(a0, a1, a2, r0, r1, r2);
        hkQuadReal rA = m_radiusA.m_quad;
        hkQuadReal p = ((r0 * HK_SPLAT(rA, 0) + r1 * HK_SPLAT(rA, 1)) + r2 * HK_SPLAT(rA, 2)) + rB;
        sep = hkQuadAbs(m_translationInB.m_quad) - p;
        if (hkQuadSignMask((hkQuadReal)(hkQuadSplat(tol) < sep)) & 7) {
            result->m_bool = 0;
            return result;
        }
        m_faceSepB[0] = sep[0];
        m_faceSepB[1] = sep[1];
        m_faceSepB[2] = sep[2];
    }

    // The edge pairs.
    hkQuadReal sq0 = (hkQuadReal){m_aTb[0].m_quad[0], m_aTb[1].m_quad[0], m_aTb[2].m_quad[0], 0.0f};
    sq0 = sq0 * sq0;
    hkQuadReal sq1 = (hkQuadReal){m_aTb[0].m_quad[1], m_aTb[1].m_quad[1], m_aTb[2].m_quad[1], 0.0f};
    sq1 = sq1 * sq1;
    hkQuadReal sq2 = (hkQuadReal){m_aTb[0].m_quad[2], m_aTb[1].m_quad[2], m_aTb[2].m_quad[2], 0.0f};
    sq2 = sq2 * sq2;
    const f32* ra = (const f32*)&m_radiusA;
    const f32* rb = (const f32*)&m_radiusB;
    hkVector4 terms, extent, invLen;

    // A's x edge.
    calcEdgeTerms(terms, 1, 2);
    extent.m_quad[0] = (f32)((((x87)a0[2] * ra[1] + (x87)a0[1] * ra[2]) + (x87)a1[0] * rb[2]) + (x87)a2[0] * rb[1]);
    extent.m_quad[1] = (f32)((((x87)a1[2] * ra[1] + (x87)a1[1] * ra[2]) + (x87)a2[0] * rb[0]) + (x87)a0[0] * rb[2]);
    extent.m_quad[2] = (f32)((((x87)a2[2] * ra[1] + (x87)a2[1] * ra[2]) + (x87)a1[0] * rb[0]) + (x87)a0[0] * rb[1]);
    extent.m_quad[3] = 0.0f;
    invLen.m_quad = sq2 + sq1;
    hkBoxBox_invSqrt3(invLen);
    terms.m_quad = invLen.m_quad * (terms.m_quad - extent.m_quad);
    if (hkQuadSignMask((hkQuadReal)(hkQuadSplat(m_tolerance) < terms.m_quad)) & 7) {
        result->m_bool = 0;
        return result;
    }
    hkBoxBox_selectIfGreater(terms, never, invLen, big);
    m_edgeSep[0] = terms.m_quad[0];
    m_edgeSep[6] = terms.m_quad[2];
    m_edgeSep[3] = terms.m_quad[1];

    // A's y edge.
    calcEdgeTerms(terms, 2, 0);
    extent.m_quad[0] = (f32)((((x87)a1[1] * rb[2] + (x87)a0[0] * ra[2]) + (x87)a0[2] * ra[0]) + (x87)a2[1] * rb[1]);
    extent.m_quad[1] = (f32)((((x87)a0[1] * rb[2] + (x87)a2[1] * rb[0]) + (x87)a1[0] * ra[2]) + (x87)a1[2] * ra[0]);
    extent.m_quad[2] = (f32)((((x87)a1[1] * rb[0] + (x87)a2[0] * ra[2]) + (x87)a0[1] * rb[1]) + (x87)a2[2] * ra[0]);
    extent.m_quad[3] = 0.0f;
    invLen.m_quad = sq2 + sq0;
    hkBoxBox_invSqrt3(invLen);
    terms.m_quad = invLen.m_quad * (terms.m_quad - extent.m_quad);
    if (hkQuadSignMask((hkQuadReal)(hkQuadSplat(m_tolerance) < terms.m_quad)) & 7) {
        result->m_bool = 0;
        return result;
    }
    hkBoxBox_selectIfGreater(terms, never, invLen, big);
    m_edgeSep[1] = terms.m_quad[0];
    m_edgeSep[4] = terms.m_quad[1];
    m_edgeSep[7] = terms.m_quad[2];

    // A's z edge.
    hkVector4 terms3;
    calcEdgeTerms(terms3, 0, 1);
    extent.m_quad[0] = (f32)((((x87)a1[2] * rb[2] + (x87)a0[0] * ra[1]) + (x87)a0[1] * ra[0]) + (x87)a2[2] * rb[1]);
    extent.m_quad[1] = (f32)((((x87)a0[2] * rb[2] + (x87)a2[2] * rb[0]) + (x87)a1[0] * ra[1]) + (x87)a1[1] * ra[0]);
    extent.m_quad[2] = (f32)((((x87)a1[2] * rb[0] + (x87)a2[0] * ra[1]) + (x87)a0[2] * rb[1]) + (x87)a2[1] * ra[0]);
    extent.m_quad[3] = 0.0f;
    invLen.m_quad = sq1 + sq0;
    hkBoxBox_invSqrt3(invLen);
    terms3.m_quad = invLen.m_quad * (terms3.m_quad - extent.m_quad);
    int mask;
    hkBoxBox_maskGreater(terms3, m_tolerance, mask);
    if (mask) {
        result->m_bool = 0;
        return result;
    }
    hkBoxBox_selectIfGreater(terms3, never, invLen, big);
    m_edgeSep[2] = terms3.m_quad[0];
    m_edgeSep[5] = terms3.m_quad[1];
    m_edgeSep[8] = terms3.m_quad[2];
    result->m_bool = 1;
    return result;
}

// B's vertex deepest along A's axis `axis` (the side by the sign of B's
// centre; ties broken towards B's own axes' signs by a tiny offset).
// PON_TEST: conv=thiscall this=0x4F000100 args=ptr,{0|1|2} ret=void use=det
PON_FUNC(0x0019FFE0) void hkBoxBoxCollisionDetection::getSupportVertexOfB(hkBoxBoxVertexInfo& info, int axis) {
    info.m_featureIndex = (u16)axis;
    hkQuadReal row = {m_aTb[0].m_quad[axis], m_aTb[1].m_quad[axis], m_aTb[2].m_quad[axis], 0.0f};
    if (m_translation.m_quad[axis] < 0) {
        *(u32*)&info.m_sign = 0xBF800000;
        info.m_pointInB = m_radiusB;
    } else {
        *(u32*)&info.m_sign = 0x3F800000;
        info.m_pointInB.m_quad = hkBB_xor(m_radiusB.m_quad, g_hkSignMaskB_0029F950);
    }
    f32 sign = info.m_sign;
    hkQuadReal positive = (hkQuadReal)(hkQuadSplat(0.0f) < m_translationInB.m_quad);
    hkQuadReal negEps = {hkBB_bits(0xB727C5AC), hkBB_bits(0xB727C5AC), hkBB_bits(0xB727C5AC), 0.0f};
    hkQuadReal offset = (hkQuadReal)((hkQuadInt)hkBB_and(positive, hkQuadSplat(hkBB_bits(0x3727C5AC))) |
                                     (~(hkQuadInt)positive & (hkQuadInt)negEps));
    hkQuadReal flip = hkBB_and(row + hkQuadSplat(sign) * offset, g_hkSignMask_002B1290);
    info.m_pointInB.m_quad = hkBB_xor(info.m_pointInB.m_quad, flip);
    info.m_pointInA.m_quad = hkBB_bToA(this, info.m_pointInB.m_quad);
}
