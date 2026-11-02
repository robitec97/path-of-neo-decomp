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

// Part 2's constants: 0, 1, 2 three times (0x002B1820: an edge separation's
// axis of A, and from index axis + 1 / axis + 2 an axis's two others), 0, 0,
// 0, 1, 1, 1, 2, 2, 2 (0x002B1844: its axis of B), 0.95 (0x002B1818), -2, 4,
// 0.999 (0x00283F90, 0x00282888, 0x0029EF08) and the .data epsilon 0x002E478C
// (FLT_EPSILON).
extern const s32 g_hkBoxMod3_002B1820[9];
PON_REF(0x002B1820, &g_hkBoxMod3_002B1820);
extern const s32 g_hkBoxEdgeAxisB_002B1844[9];
PON_REF(0x002B1844, &g_hkBoxEdgeAxisB_002B1844);
extern const f32 g_hkBoxNormalKeep_002B1818;
PON_REF(0x002B1818, &g_hkBoxNormalKeep_002B1818);
extern const f32 g_hkMinusTwoF_00283F90;
PON_REF(0x00283F90, &g_hkMinusTwoF_00283F90);
extern const f32 g_hkFourF_00282888;
PON_REF(0x00282888, &g_hkFourF_00282888);
extern const f32 g_hkBoxEdgeDepthFactor_0029EF08;
PON_REF(0x0029EF08, &g_hkBoxEdgeDepthFactor_0029EF08);
extern f32 g_hkBoxBoxEpsilon_002E478C;
PON_REF(0x002E478C, &g_hkBoxBoxEpsilon_002E478C);
// A .bss flag only read here (never written in the image): completeManifold
// also tries the edge pairs of the two faces (name hypothesis).
extern u8 g_hkBoxBoxUseEdgeNeighbours_0037B21C;
PON_REF(0x0037B21C, &g_hkBoxBoxUseEdgeNeighbours_0037B21C);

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

// ---- the query's other methods (Havok part 2's range, 0x001A0150-0x001A16AF) ----------------------
// The vertex bits of a support vertex: the sign bits of its x, y, z in bits
// 4..6, the sign of the vertex's sign float in bit 11.
static inline u16 hkBB_vertexBits(hkQuadReal point, const f32& sign) {
    return (u16)(((hkQuadSignMask(point) & 7) << 4) | ((*(const u32*)&sign >> 20) & 0x800));
}
// Whether the pair is among the manifold's points (searched from the last).
static inline bool hkBB_inManifold(const hkBoxBoxManifold& manifold, const hkFeaturePointCache& fpp) {
    for (int i = manifold.m_numPoints - 1; i >= 0; i--) {
        if (manifold.m_points[i].m_featureIndex == fpp.m_featureIndex &&
            manifold.m_points[i].m_vertices == fpp.m_vertices)
            return true;
    }
    return false;
}
// x, y, z of |p| inside the boundary.
static inline bool hkBB_inside(hkQuadReal p, const hkVector4& boundary) {
    return (u8)(hkQuadSignMask((hkQuadReal)(hkQuadAbs(p) < boundary.m_quad)) & 7) == 7;
}
// A new contact point at the end of the result's array.
static inline hkProcessCdPoint* hkBB_appendPoint(hkProcessCollisionOutput* result) {
    hkArray<hkProcessCdPoint>* points = result->m_contactPoints;
    if (points->m_size == (points->m_capacityAndFlags & 0x7FFFFFFF))
        hkArrayUtil::reserveMore(points, 0x30);
    hkProcessCdPoint* point = &points->m_data[points->m_size];
    points->m_size++;
    return point;
}
// A point of A's space in B's: aTb's transposed rotation applied to p - t.
static inline hkQuadReal hkBB_aToB(const hkBoxBoxCollisionDetection* d, hkQuadReal p) {
    hkQuadReal rx, ry, rz;
    hkTranspose3(d->m_aTb[0].m_quad, d->m_aTb[1].m_quad, d->m_aTb[2].m_quad, rx, ry, rz);
    return hkRotateInverseDir(rx, ry, rz, p);
}

// "pts": a manifold at 0x40000100 with real features (faces of A 0..2, of B
// 3..5, edge pairs 0x4000 | vertex | axis with B's edge in the vertices) and
// its normal; "cps": normals and distances of the result's first four contact
// points (0x4E200000).
// PON_FIXTURE pts: poke=0x40000120:{0x00700000|0x08300001|0x00500002|0x00100003|0x08600004|0x00000005|0x00614012|0x00304070|0x00524021|0x00004002} poke=0x40000126:{0x00700000|0x08300001|0x00500002|0x00100003|0x08600004|0x00000005|0x00614012|0x00304070|0x00524021|0x00004002} poke=0x4000012C:{0x00700000|0x08300001|0x00500002|0x00100003|0x08600004|0x00000005|0x00614012|0x00304070|0x00524021|0x00004002} poke=0x40000132:{0x00700000|0x08300001|0x00500002|0x00100003|0x08600004|0x00000005|0x00614012|0x00304070|0x00524021|0x00004002}
// PON_FIXTURE pts: poke=0x40000138:{0x00700000|0x08300001|0x00500002|0x00100003|0x08600004|0x00000005|0x00614012|0x00304070|0x00524021|0x00004002} poke=0x4000013E:{0x00700000|0x08300001|0x00500002|0x00100003|0x08600004|0x00000005|0x00614012|0x00304070|0x00524021|0x00004002} poke=0x40000144:{0x00700000|0x08300001|0x00500002|0x00100003|0x08600004|0x00000005|0x00614012|0x00304070|0x00524021|0x00004002} poke=0x4000014A:{0x00700000|0x08300001|0x00500002|0x00100003|0x08600004|0x00000005|0x00614012|0x00304070|0x00524021|0x00004002}
// PON_FIXTURE pts: poke=0x40000150:{0|1|3|4} poke=0x40000154:{0|1|2|3|5|8} poke=0x40000158:{0|1|0x100|0x101}
// PON_FIXTURE pts: poke=0x40000100:{0|0|0x3F19999A|0xBF800000} poke=0x40000104:{0|0x3F800000|0} poke=0x40000108:{0x3F800000|0|0x3F4CCCCD} poke=0x4000010C:0
// PON_FIXTURE cps: poke=0x4E200010:{0|0x3E9EB852|0x3F800000|0xBF800000} poke=0x4E200014:{0|0x3F800000|0x3E99999A} poke=0x4E200018:{0x3F800000|0x3F733333|0|0x3F7FFFFF} poke=0x4E20000C:{0xBD4CCCCD|0x3C23D70A|0x3F800000|0xBF000000}
// PON_FIXTURE cps: poke=0x4E200040:{0|0x3E9EB852|0x3F800000|0xBF800000} poke=0x4E200044:{0|0x3F800000|0x3E99999A} poke=0x4E200048:{0x3F800000|0x3F733333|0|0x3F7FFFFF} poke=0x4E20003C:{0xBD4CCCCD|0x3C23D70A|0x3F800000|0xBF000000}
// PON_FIXTURE cps: poke=0x4E200070:{0|0x3E9EB852|0x3F800000|0xBF800000} poke=0x4E200074:{0|0x3F800000|0x3E99999A} poke=0x4E200078:{0x3F800000|0x3F733333|0|0x3F7FFFFF} poke=0x4E20006C:{0xBD4CCCCD|0x3C23D70A|0x3F800000|0xBF000000}
// PON_FIXTURE cps: poke=0x4E2000A0:{0|0x3E9EB852|0x3F800000|0xBF800000} poke=0x4E2000A4:{0|0x3F800000|0x3E99999A} poke=0x4E2000A8:{0x3F800000|0x3F733333|0|0x3F7FFFFF} poke=0x4E20009C:{0xBD4CCCCD|0x3C23D70A|0x3F800000|0xBF000000}

// A's vertex deepest along B's axis `axis` (the side by the sign of A's centre
// in B's space; ties broken by a tiny offset against B's centre in A's).
// PON_TEST: conv=thiscall this=0x4F000100 args=ptr,{0|1|2} ret=void use=det
PON_FUNC(0x001A0150) void hkBoxBoxCollisionDetection::getSupportVertexOfA(hkBoxBoxVertexInfo& info, int axis) {
    info.m_featureIndex = (u16)(axis + 3);
    hkQuadReal column = m_aTb[axis].m_quad;
    if (m_translationInB.m_quad[axis] < 0) {
        *(u32*)&info.m_sign = 0xBF800000;
        info.m_pointInA.m_quad = hkBB_xor(m_radiusA.m_quad, g_hkSignMaskB_0029F950);
    } else {
        *(u32*)&info.m_sign = 0x3F800000;
        info.m_pointInA = m_radiusA;
    }
    f32 sign = -info.m_sign;
    hkQuadReal positive = (hkQuadReal)(hkQuadSplat(0.0f) < m_translation.m_quad);
    hkQuadReal eps = {hkBB_bits(0x3727C5AC), hkBB_bits(0x3727C5AC), hkBB_bits(0x3727C5AC), 0.0f};
    hkQuadReal offset = (hkQuadReal)((hkQuadInt)hkBB_and(positive, hkQuadSplat(hkBB_bits(0xB727C5AC))) |
                                     (~(hkQuadInt)positive & (hkQuadInt)eps));
    hkQuadReal flip = hkBB_and(column + hkQuadSplat(sign) * offset, g_hkSignMask_002B1290);
    info.m_pointInA.m_quad = hkBB_xor(info.m_pointInA.m_quad, flip);
    info.m_pointInB.m_quad = hkBB_aToB(this, info.m_pointInA.m_quad - m_aTb[3].m_quad);
}

// The edge pair's normal: A's axis x B's axis (in A's space), turned towards
// B's centre.
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40200100 ret=void use=det
// PON_TEST: poke=0x40200138:{0|1|2|0x00010000|0x00020001|0x00020002|0x00010002|0x00020000}
PON_FUNC(0x001A02C0) void hkBoxBoxCollisionDetection::calcEdgeNormal(hkBoxBoxVertexInfo& info) {
    hkVector4 axis;
    axis.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    axis.m_quad[info.m_featureIndex] = 1.0f;
    hkQuadReal n = hkCrossM(axis.m_quad, m_aTb[info.m_featureIndexB].m_quad);
    if (hkDot3M(n, m_translation.m_quad) < 0)
        n = hkBB_xor(n, g_hkSignMaskB_0029F950);
    info.m_pointInA.m_quad = n;
    info.m_pointInB.m_quad = hkBB_aToB(this, n);
}

// The closest points of A's edge (axis i, vertex bits of m_featureIndex) and
// B's (axis j, m_featureIndexB): parameters along both edges from the 2x2
// system (x87, 53-bit), each strictly inside (epsilon) its edge; the unit
// normal (edge A x edge B, against A's vertex); the distance along it.
// PON_TEST: conv=thiscall this=0x4F000100 args=ptr,0x40200100 ret=ptr use=det
// PON_TEST: poke=0x40200138:{0x4000|0x4071|0x4012|0x4060|0x4021|0x4052} poke=0x4020013A:{0x0000|0x0011|0x0072|0x0040|0x0031|0x0062}
// PON_TEST: poke=0x002E478C:{0x34000000|0x34000000|0x3E800000} seeds=1000
// PON_TEST: poke=0x4F000120:{0x3F800000|0x3F333333|0x3E99999A} poke=0x4F000124:{0x3F8CCCCD|0x3E800000|0x3F19999A}
// PON_TEST: poke=0x4F000128:{0x3F000000|0x3F4CCCCD|0x3EE66666} poke=0x4F000130:{0x3F800000|0x3E99999A|0x3F2AAAAB}
// PON_TEST: poke=0x4F000134:{0x3F000000|0x3FB33333|0x3E4CCCCD} poke=0x4F000138:{0x3F800000|0x3E800000|0x3F5D2F1B}
PON_FUNC(0x001A03D0) hkBool* hkBoxBoxCollisionDetection::calcEdgeContact(hkBool* result, hkBoxBoxVertexInfo& info) {
    int i = info.m_featureIndex & 0xF;
    int j = info.m_featureIndexB & 0xF;
    const hkVector4& cornerA = *(const hkVector4*)((const u8*)g_hkBoxCorners_002B1870 + (info.m_featureIndex & 0xF0));
    const hkVector4& cornerB = *(const hkVector4*)((const u8*)g_hkBoxCorners_002B1870 + (info.m_featureIndexB & 0xF0));
    f32 twoRadiusB = (f32)((x87)m_radiusB.m_quad[j] + m_radiusB.m_quad[j]);
    hkVector4 pointA;
    pointA.m_quad = cornerA.m_quad * m_radiusA.m_quad;
    f32 edgeA = (f32)((x87)m_radiusA.m_quad[i] * g_hkMinusTwoF_00283F90);
    hkQuadReal vertexB = cornerB.m_quad * m_radiusB.m_quad;
    hkVector4 edgeB;
    edgeB.m_quad = hkQuadSplat(twoRadiusB) * m_aTb[j].m_quad;
    f32 cross = (f32)((x87)edgeA * edgeB.m_quad[i]);
    f32 lenB2 = (f32)(((x87)m_radiusB.m_quad[j] * m_radiusB.m_quad[j]) * g_hkFourF_00282888);
    hkVector4 d;
    d.m_quad = hkBB_bToA(this, vertexB) - pointA.m_quad;
    f32 det = (f32)__builtin_fabsl(((x87)edgeA * edgeA) * lenB2 - (x87)cross * cross);
    f32 dB = hkDot3M(edgeB.m_quad, d.m_quad);
    f32 num = (f32)(((x87)edgeA * d.m_quad[i]) * lenB2 - (x87)dB * cross);
    f32 eps = g_hkBoxBoxEpsilon_002E478C;
    if ((x87)eps * det >= (x87)num) {
        result->m_bool = 0;
        return result;
    }
    x87 oneMinusEps = (x87)g_hkOneF_0027ECD0 - g_hkBoxBoxEpsilon_002E478C;
    f32 oneMinusEpsF = (f32)oneMinusEps;
    if (oneMinusEps * det <= (x87)num) {
        result->m_bool = 0;
        return result;
    }
    x87 t = (x87)num / det;
    f32 tF = (f32)t;
    x87 s = t * cross - dB;
    if (s <= (x87)g_hkBoxBoxEpsilon_002E478C * lenB2) {
        result->m_bool = 0;
        return result;
    }
    if (s >= (x87)oneMinusEpsF * lenB2) {
        result->m_bool = 0;
        return result;
    }
    pointA.m_quad[i] = (f32)((x87)tF * edgeA + pointA.m_quad[i]);
    hkVector4 dirA;
    dirA.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    dirA.m_quad[i] = (f32)((x87)edgeA * g_hkHalfF_0027EADC);
    hkQuadReal n = hkCrossM(dirA.m_quad, edgeB.m_quad);
    f32 lenSq = hkLengthSq3M(n);
    f32 inv = hkInvSqrtNewtonM(lenSq);
    f32 len = lenSq * inv;
    n = hkQuadSplat(inv) * n;
    if (len < m_keepRadius) {
        result->m_bool = 0;
        return result;
    }
    if (hkDot3M(n, cornerA.m_quad) < 0)
        n = hkBB_xor(n, g_hkSignMaskB_0029F950);
    f32 dist = hkDot3M(n, d.m_quad);
    if (dist > m_tolerance) {
        result->m_bool = 0;
        return result;
    }
    info.m_pointInA = pointA;
    info.m_normal.m_quad = hkBB_xor(n, g_hkSignMaskB_0029F950);
    info.m_distance = dist;
    result->m_bool = 1;
    return result;
}

// The manifold's points again: a vertex still inside the other box's boundary
// (face points) or an edge pair still in contact gets a new contact point;
// the others are removed (with their contact points).
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40000100 ret=void use=det use=pts seeds=300
// PON_TEST: poke=0x4C000108:0x5B630008 execute=0x001A15D0 shallow=0x0019F040 shallow=0x0019F190 shallow=0x001A03D0
// PON_TEST: poke=0x4E100008:{0|1|2|4|8} poke=0x4E100004:{0|1|2|4|9} shallow=0x0019F0F0 shallow=0x0019F260 shallow=0x0019F300
PON_FUNC(0x001A0740) void hkBoxBoxCollisionDetection::updateManifoldPoints(hkBoxBoxManifold& manifold) {
    int i = 0;
    if (manifold.m_numPoints <= 0)
        return;
    do {
        hkFeaturePointCache& fpp = manifold.m_points[i];
        u16 type = fpp.m_featureIndex;
        if (type <= 2) {
            hkBoxBoxVertexInfo info;
            getVertexOfB(info, fpp);
            if (hkBB_inside(info.m_pointInA.m_quad, m_boundaryA)) {
                int k = info.m_featureIndex;
                info.m_distance = (f32)((x87)info.m_sign * info.m_pointInA.m_quad[k] - m_radiusA.m_quad[k]);
                hkProcessCdPoint* point = hkBB_appendPoint(m_result);
                setPointFromVertexOfB(*point, fpp, info);
                i++;
                continue;
            }
        } else if (type <= 5) {
            hkBoxBoxVertexInfo info;
            getVertexOfA(info, fpp);
            if (hkBB_inside(info.m_pointInB.m_quad, m_boundaryB)) {
                int k = info.m_featureIndex;
                info.m_distance =
                    (f32)(-((x87)info.m_sign * info.m_pointInB.m_quad[k - 3]) - m_radiusB.m_quad[k - 3]);
                hkProcessCdPoint* point = hkBB_appendPoint(m_result);
                setPointFromVertexOfA(*point, fpp, info);
                i++;
                continue;
            }
        } else {
            hkBoxBoxVertexInfo info;
            info.m_featureIndex = type;
            info.m_featureIndexB = fpp.m_vertices;
            hkBool ok;
            if (calcEdgeContact(&ok, info)->m_bool) {
                hkProcessCdPoint* point = hkBB_appendPoint(m_result);
                setPointFromEdges(*point, fpp, info);
                i++;
                continue;
            }
        }
        if (fpp.m_featureIndex <= 5)
            manifold.m_faceVertexPoints--;
        m_contactMgr->removeContactPoint(fpp.m_contactPointId);
        manifold.removePoint(i, *m_bodyA, *m_bodyB);
    } while (i < manifold.m_numPoints);
}

// The manifold's contact points (the last m_numPoints of the result) whose
// normal is not within 0.95 of the manifold's normal (in world space) are
// removed; then the normal in B's space is cached (two or more points).
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40000100 ret=void use=det use=pts use=cps seeds=300
// PON_TEST: poke=0x4C000108:0x5B630008 execute=0x001A15D0 execute=0x001B6AA0 execute=0x001B6AF0
PON_FUNC(0x001A0980) void hkBoxBoxCollisionDetection::removeDivergentPoints(hkBoxBoxManifold& manifold) {
    hkVector4 normal;
    normal.setRotatedDir(*(const hkMatrix3*)m_wTa, manifold.m_normal);
    int offset = m_result->m_contactPoints->m_size - manifold.m_numPoints;
    int i = 0;
    if (manifold.m_numPoints > 0) {
        do {
            hkProcessCdPoint* point = &m_result->m_contactPoints->m_data[offset];
            if (hkDot3M(point->m_contact.m_separatingNormal.m_quad, normal.m_quad) < g_hkBoxNormalKeep_002B1818) {
                hkArray<hkProcessCdPoint>* points = m_result->m_contactPoints;
                points->m_data[offset] = points->m_data[points->m_size - 1];
                if (manifold.m_points[i].m_featureIndex <= 5)
                    manifold.m_faceVertexPoints--;
                m_contactMgr->removeContactPoint(manifold.m_points[i].m_contactPointId);
                manifold.removePoint(i, *m_bodyA, *m_bodyB);
                m_result->m_contactPoints->m_size--;
            } else {
                i++;
                offset++;
            }
        } while (i < manifold.m_numPoints);
    }
    if (manifold.m_numPoints < 2) {
        manifold.m_normalInBValid = 0;
        return;
    }
    manifold.m_normalInB.setRotatedInverseDir(*(const hkMatrix3*)&m_aTb[0], manifold.m_normal);
    manifold.m_normalInBValid = 1;
}

// An edge pair: added unless already in the manifold, not in contact, or
// deeper than 0.999 times minDistance.
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40000100,0x40100100,{0xBF800000|0xBD4CCCCD|0x3F800000|0|0xBE800000} ret=void
// PON_TEST: use=det use=pts seeds=300 poke=0x40100100:{0x00614012|0x00304070|0x00524021|0x00004002|0x00700000} poke=0x40100104:{7|0}
// PON_TEST: execute=0x0019ED00 shallow=0x001A03D0 deref=0x0019F3B0:1:0x10 deref=0x0019F3B0:1@0x20:0x10 deref=0x0019F3B0:1@0x34:8
PON_FUNC(0x001A0AF0) void hkBoxBoxCollisionDetection::tryEdgePair(hkBoxBoxManifold& manifold,
                                                                  hkFeaturePointCache& fpp, f32 minDistance) {
    hkBool found;
    if (manifold.findInManifold(&found, fpp)->m_bool)
        return;
    hkBoxBoxVertexInfo info;
    info.m_featureIndex = fpp.m_featureIndex;
    info.m_featureIndexB = fpp.m_vertices;
    if (!calcEdgeContact(&found, info)->m_bool)
        return;
    if ((x87)minDistance * g_hkBoxEdgeDepthFactor_0029EF08 <= (x87)info.m_distance)
        addManifoldPoint(manifold, info, fpp);
}

// The edge pair along A's axis axisA and B's axisB with the vertices on the
// sides of normalA / normalB (that edge's own lane set to 1), then its
// neighbours across flipAxisA, both, and flipAxisB.
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40000100,{0|1|2},{0|1|2},{0|1|2|5},{0|1|2|-1},0x40100100,0x40200100,float
// PON_TEST: ret=void deref=0x001A0AF0:1:6
// PON_TEST: poke=0x40100100:{0|0x3F800000|0xBF000000} poke=0x40100104:{0|0xBF800000|0x3F000000} poke=0x40100108:{0x80000000|0x3F800000|0xBF800000}
// PON_TEST: poke=0x40200100:{0|0xBF800000|0x3F000000} poke=0x40200104:{0x3F800000|0x80000000|0xBF000000} poke=0x40200108:{0|0x3F800000|0xBF800000}
PON_FUNC(0x001A0B70) void hkBoxBoxCollisionDetection::tryEdgeNeighbours(hkBoxBoxManifold& manifold, int axisA,
                                                                        int axisB, int flipAxisA, int flipAxisB,
                                                                        const hkVector4& normalA,
                                                                        const hkVector4& normalB, f32 minDistance) {
    hkVector4 a = normalA;
    a.m_quad[axisA] = 1.0f;
    hkVector4 b = normalB;
    b.m_quad[axisB] = 1.0f;
    hkFeaturePointCache fpp;
    fpp.m_featureIndex = (u16)((((hkQuadSignMask(a.m_quad) & 7) + 0x400) << 4) + axisA);
    fpp.m_vertices = (u16)(((~hkQuadSignMask(b.m_quad) & 7) << 4) + axisB);
    fpp.m_contactPointId = 0;
    tryEdgePair(manifold, fpp, minDistance);
    int flipA = flipAxisA == 0 ? 0 : (flipAxisA != 1) + 1;
    u32 bitA = 1u << (flipA + 4);
    int flipB = flipAxisB == 0 ? 0 : (flipAxisB != 1) + 1;
    fpp.m_featureIndex ^= (u16)bitA;
    tryEdgePair(manifold, fpp, minDistance);
    fpp.m_vertices ^= (u16)(1u << (flipB + 4));
    tryEdgePair(manifold, fpp, minDistance);
    fpp.m_featureIndex ^= (u16)bitA;
    tryEdgePair(manifold, fpp, minDistance);
}

// From the first contact point's normal: the faces of A and B most aligned
// with it (if within 0.98): the neighbours of B's vertex on A's face and of
// A's vertex on B's face (not deeper than the manifold's least distance,
// capped at 1), optionally the edge pairs, then the completeness check.
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40000100,{0x00100000|0x00300002},{0x1234|0} ret=void
// PON_TEST: use=det use=pts use=cps seeds=400 poke=0x0037B21C:{0|1|0x100} deref=0x001A0B70:5:16 deref=0x001A0B70:6:16
PON_FUNC(0x001A0C90) void hkBoxBoxCollisionDetection::completeManifold(hkBoxBoxManifold& manifold,
                                                                       hkFeaturePointCache fpp) {
    int n = manifold.m_numPoints;
    if (n < 1)
        return;
    hkArray<hkProcessCdPoint>* points = m_result->m_contactPoints;
    const hkProcessCdPoint* first = &points->m_data[points->m_size - n];
    hkQuadReal normal = first->m_contact.m_separatingNormal.m_quad;
    hkQuadReal rx, ry, rz;
    const hkTransform& wTb = *m_wTb;
    hkTranspose3(wTb.m_rotation[0].m_quad, wTb.m_rotation[1].m_quad, wTb.m_rotation[2].m_quad, rx, ry, rz);
    hkVector4 normalB;
    normalB.m_quad = hkRotateInverseDir(rx, ry, rz, normal);
    const hkTransform& wTa = *m_wTa;
    hkTranspose3(wTa.m_rotation[0].m_quad, wTa.m_rotation[1].m_quad, wTa.m_rotation[2].m_quad, rx, ry, rz);
    hkVector4 normalA;
    normalA.m_quad = hkBB_xor(hkRotateInverseDir(rx, ry, rz, normal), g_hkSignMaskB_0029F950);
    hkVector4 absA, absB;
    absA.m_quad = hkQuadAbs(normalA.m_quad);
    absB.m_quad = hkQuadAbs(normalB.m_quad);

    int faceA, maskA;
    if (absA.m_quad[0] > absA.m_quad[1]) {
        faceA = 0;
        maskA = 0x10;
    } else {
        faceA = 1;
        maskA = 0x20;
    }
    if (absA.m_quad[2] > absA.m_quad[faceA]) {
        faceA = 2;
        maskA = 0x40;
    }
    int faceB, maskB;
    if (absB.m_quad[0] > absB.m_quad[1]) {
        faceB = 0;
        maskB = 0x10;
    } else {
        faceB = 1;
        maskB = 0x20;
    }
    if (absB.m_quad[2] > absB.m_quad[faceB]) {
        faceB = 2;
        maskB = 0x40;
    }
    if (absA.m_quad[faceA] < g_hkBoxNormalTolerance_002B1810)
        return;
    if (absB.m_quad[faceB] < g_hkBoxNormalTolerance_002B1810)
        return;

    fpp.m_vertices = hkBB_vertexBits(normalB.m_quad, m_translation.m_quad[faceA]);
    hkFeaturePointCache fppA;
    fppA.m_vertices = hkBB_vertexBits(normalA.m_quad, m_translationInB.m_quad[faceB]);
    fpp.m_featureIndex = (u16)faceA;
    fppA.m_featureIndex = (u16)(faceB + 3);
    f32 minDistance = 1.0f;
    const hkProcessCdPoint* p = first;
    for (int k = manifold.m_numPoints; k != 0; k--, p++) {
        if (p->m_contact.m_position.m_quad[3] < minDistance)
            minDistance = p->m_contact.m_position.m_quad[3];
    }
    tryVertexOfBNeighbours(manifold, fpp, (u16)maskB, minDistance);
    fppA.m_contactPointId = 0;
    tryVertexOfANeighbours(manifold, fppA, (u16)maskA, minDistance);
    if (manifold.m_faceVertexPoints >= 4) {
        manifold.m_isComplete = 1;
        return;
    }
    if (g_hkBoxBoxUseEdgeNeighbours_0037B21C) {
        int a1 = g_hkBoxMod3_002B1820[faceA + 1];
        int a2 = g_hkBoxMod3_002B1820[faceA + 2];
        int b1 = g_hkBoxMod3_002B1820[faceB + 1];
        int b2 = g_hkBoxMod3_002B1820[faceB + 2];
        normalB.m_quad = hkBB_xor(normalB.m_quad, g_hkSignMaskB_0029F950);
        tryEdgeNeighbours(manifold, a1, b1, a2, b2, normalA, normalB, minDistance);
        tryEdgeNeighbours(manifold, a1, b2, a2, b1, normalA, normalB, minDistance);
        tryEdgeNeighbours(manifold, a2, b1, a1, b2, normalA, normalB, minDistance);
        tryEdgeNeighbours(manifold, a2, b2, a1, b1, normalA, normalB, minDistance);
    }
    checkManifoldComplete(manifold, maskA, maskB);
}

// The axis of least penetration (largest separation; up to eight tries, a
// failed axis' separation set to -FLT_MAX): a face of A with B's support
// vertex, a face of B with A's, or an edge pair. 1 if that feature is in the
// manifold already, 2 if it is a contact (the vertex inside the other box's
// boundary, the edges' closest points inside both edges), 0 after eight
// failures.
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40000100,0x40100100,0x40200100 ret=int use=det use=pts seeds=400
// PON_TEST: execute=0x0019FFE0 execute=0x001A0150 execute=0x001A02C0 execute=0x001A03D0
// PON_TEST: poke=0x4F0001D0:{0xBF000000|0xBE800000|0xBD4CCCCD|0xC0000000|0x3C23D70A|0xBF800000} poke=0x4F0001D4:{0xBF000000|0xBE800000|0xBD4CCCCD|0xC0000000|0x3C23D70A|0xBF800000} poke=0x4F0001D8:{0xBF000000|0xBE800000|0xBD4CCCCD|0xC0000000|0x3C23D70A|0xBF800000} poke=0x4F0001DC:{0xBF000000|0xBE800000|0xBD4CCCCD|0xC0000000|0x3C23D70A|0xBF800000} poke=0x4F0001E0:{0xBF000000|0xBE800000|0xBD4CCCCD|0xC0000000|0x3C23D70A|0xBF800000} poke=0x4F0001E4:{0xBF000000|0xBE800000|0xBD4CCCCD|0xC0000000|0x3C23D70A|0xBF800000} poke=0x4F0001E8:{0xBF000000|0xBE800000|0xBD4CCCCD|0xC0000000|0x3C23D70A|0xBF800000} poke=0x4F0001EC:{0xBF000000|0xBE800000|0xBD4CCCCD|0xC0000000|0x3C23D70A|0xBF800000}
// PON_TEST: poke=0x4F0001F0:{0xBF000000|0xBE800000|0xBD4CCCCD|0xC0000000|0x3C23D70A|0xBF800000} poke=0x4F0001F4:{0xBF000000|0xBE800000|0xBD4CCCCD|0xC0000000|0x3C23D70A|0xBF800000} poke=0x4F0001F8:{0xBF000000|0xBE800000|0xBD4CCCCD|0xC0000000|0x3C23D70A|0xBF800000} poke=0x4F0001FC:{0xBF000000|0xBE800000|0xBD4CCCCD|0xC0000000|0x3C23D70A|0xBF800000} poke=0x4F000200:{0xBF000000|0xBE800000|0xBD4CCCCD|0xC0000000|0x3C23D70A|0xBF800000} poke=0x4F000204:{0xBF000000|0xBE800000|0xBD4CCCCD|0xC0000000|0x3C23D70A|0xBF800000} poke=0x4F000208:{0xBF000000|0xBE800000|0xBD4CCCCD|0xC0000000|0x3C23D70A|0xBF800000}
PON_FUNC(0x001A1090) int hkBoxBoxCollisionDetection::findNextFeature(hkBoxBoxManifold& manifold,
                                                                     hkFeaturePointCache& fpp,
                                                                     hkBoxBoxVertexInfo& info) {
    f32* separations = (f32*)((u8*)this + 0xD0);
    int tries = 8;
    for (;;) {
        f32 best = separations[0];
        int k = 0;
        for (int i = 1; i < 15; i++) {
            if (best < separations[i]) {
                k = i;
                best = separations[i];
            }
        }
        if (k <= 2) {
            fpp.m_featureIndex = (u16)k;
            getSupportVertexOfB(info, k);
            fpp.m_vertices = hkBB_vertexBits(info.m_pointInB.m_quad, info.m_sign);
            if (hkBB_inManifold(manifold, fpp))
                return 1;
            if (hkBB_inside(info.m_pointInA.m_quad, m_boundaryA)) {
                int f = info.m_featureIndex;
                info.m_distance = (f32)((x87)info.m_pointInA.m_quad[f] * info.m_sign - m_radiusA.m_quad[f]);
                return 2;
            }
        } else if (k <= 5) {
            fpp.m_featureIndex = (u16)k;
            getSupportVertexOfA(info, k - 3);
            fpp.m_vertices = hkBB_vertexBits(info.m_pointInA.m_quad, info.m_sign);
            if (hkBB_inManifold(manifold, fpp))
                return 1;
            if (hkBB_inside(info.m_pointInB.m_quad, m_boundaryB)) {
                int f = info.m_featureIndex;
                info.m_distance =
                    (f32)(-((x87)info.m_pointInB.m_quad[f - 3] * info.m_sign) - m_radiusB.m_quad[f - 3]);
                return 2;
            }
        } else {
            info.m_featureIndex = (u16)g_hkBoxMod3_002B1820[k - 6];
            info.m_featureIndexB = (u16)g_hkBoxEdgeAxisB_002B1844[k - 6];
            calcEdgeNormal(info);
            int axisB = info.m_featureIndexB;
            int axisA = info.m_featureIndex;
            hkVector4 a = info.m_pointInA;
            a.m_quad[axisA] = 1.0f;
            hkVector4 b = info.m_pointInB;
            b.m_quad[axisB] = 1.0f;
            u16 featureA = (u16)(axisA + (((hkQuadSignMask(a.m_quad) & 7) + 0x400) << 4));
            fpp.m_featureIndex = featureA;
            fpp.m_vertices = (u16)(((~hkQuadSignMask(b.m_quad) & 7) << 4) + axisB);
            info.m_featureIndex = featureA;
            info.m_featureIndexB = fpp.m_vertices;
            if (hkBB_inManifold(manifold, fpp))
                return 1;
            hkBool ok;
            calcEdgeContact(&ok, info);
            if (ok.m_bool)
                return 2;
        }
        separations[k] = hkBB_bits(0xFF7FFFFF);
        if (--tries <= 0)
            return 0;
    }
}

// The closest point of the boxes (a face or edge contact), moved onto B for
// features other than A's faces; false if the boxes are apart.
// PON_TEST: conv=thiscall this=0x4F000100 args=ptr,0x40300100 ret=ptr use=det seeds=400
// PON_TEST: execute=0x001A1600 execute=0x0019F850 execute=0x0019F9D0 execute=0x001A1090 execute=0x0019F0F0 execute=0x0019F260 execute=0x0019F300
PON_FUNC(0x001A13E0) hkBool* hkBoxBoxCollisionDetection::calcClosestPoints(hkBool* result, hkCdPoint& point) {
    hkBoxBoxManifold manifold;
    u8 hit = 0;
    hkFeaturePointCache fpp;
    fpp.m_contactPointId = 0;
    setupTransforms();
    hkBool ok;
    if (checkIntersection(&ok)->m_bool) {
        hkBoxBoxVertexInfo info;
        if (findNextFeature(manifold, fpp, info) != 2) {
            result->m_bool = 0;
            return result;
        }
        hit = 1;
        hkProcessCdPoint contact;
        u16 type = info.m_featureIndex;
        if (type <= 2)
            setPointFromVertexOfB(contact, fpp, info);
        else if (type <= 5)
            setPointFromVertexOfA(contact, fpp, info);
        else
            setPointFromEdges(contact, fpp, info);
        hkQuadReal normal = contact.m_contact.m_separatingNormal.m_quad;
        if (fpp.m_featureIndex > 2) {
            f32 s = -contact.m_contact.m_position.m_quad[3];
            contact.m_contact.m_position.m_quad = contact.m_contact.m_position.m_quad + hkQuadSplat(s) * normal;
        }
        // (The distance stored again is the moved position's w.)
        point.m_contact.m_separatingNormal.m_quad = normal;
        point.m_contact.m_position = contact.m_contact.m_position;
        point.m_contact.m_position.m_quad[3] = contact.m_contact.m_position.m_quad[3];
    }
    result->m_bool = hit;
    return result;
}

// The manifold of the boxes: the cached points are updated; unless the
// manifold is complete and its normal has not moved, a new feature is looked
// for (a new normal drops the points that no longer agree) and added with its
// neighbours.
// PON_TEST: conv=thiscall this=0x4F000100 args=0x40000100 ret=void use=det use=pts seeds=300
// PON_TEST: out=0x0019EEB0:0:{0|1|0x100} stub=0x0019F9D0:{0x40400100} poke=0x40400100:{0|1|0x100}
// PON_TEST: stub=0x001A1090:{0|1|2|2} out=0x001A1090:1@0:{0x00100000|0x00304070|0x08300004} deref=0x0019EE30:1:6 deref=0x0019F3B0:2:6
PON_FUNC(0x001A14F0) void hkBoxBoxCollisionDetection::calcManifold(hkBoxBoxManifold& manifold) {
    setupTransforms();
    updateManifoldPoints(manifold);
    hkBool changed;
    manifoldNormalChanged(&changed, manifold);
    if (manifold.m_isComplete && !changed.m_bool)
        return;
    hkBool ok;
    if (!checkIntersection(&ok)->m_bool)
        return;
    hkFeaturePointCache fpp;
    fpp.m_contactPointId = 0;
    hkBoxBoxVertexInfo info;
    int r = findNextFeature(manifold, fpp, info);
    if (changed.m_bool && r != 0) {
        calcSeparatingNormal(manifold.m_normal, fpp, info, r == 2);
        if (manifold.m_normalInBValid)
            removeDivergentPoints(manifold);
    }
    if (r == 2) {
        addManifoldPoint(manifold, info, fpp);
        completeManifold(manifold, fpp);
    }
}

// ---- the manifold (0x001A15D0-0x001A16A6) -------------------------------------------------------
// Removes point `index`: the last point takes its place.
// PON_TEST: conv=thiscall this=0x4F000100 args={0|1|2|7},ptr,ptr ret=void
// PON_TEST: poke=0x4F000154:{1|2|3|8} poke=0x4F000120:{0x00100000|0x00200001} poke=0x4F000124:{0x12345|7}
// PON_TEST: poke=0x4F000126:{0x00500003|0x00000006} poke=0x4F00012A:{0x4321|9} poke=0x4F00014A:0x00700004 poke=0x4F00014E:0x1111
PON_FUNC(0x001A15D0) void hkBoxBoxManifold::removePoint(int index, const hkCdBody&, const hkCdBody&) {
    const hkFeaturePointCache& last = m_points[m_numPoints - 1];
    m_isComplete = 0;
    m_points[index] = last;
    m_numPoints--;
}

// PON_TEST: conv=thiscall this=0x4F000100 ret=ptr
PON_FUNC(0x001A1600) hkBoxBoxManifold::hkBoxBoxManifold() {
    for (int i = 0; i < 8; i++)
        m_points[i].m_contactPointId = 0;
    m_numPoints = 0;
    m_faceVertexPoints = 0;
    m_isComplete = 0;
}

// Adds the pair at the end unless it is present or the manifold is full.
// PON_TEST: conv=thiscall this=0x4F000100 args=ptr,ptr,0x40100100 ret=int execute=0x0019ED00
// PON_TEST: poke=0x4F000154:{0|1|3|7|8|9|-1} poke=0x4F000120:{0x00100000|0x00200001} poke=0x4F000126:{0x00200001|0x00100000}
// PON_TEST: poke=0x4F00012C:{0x00100000|0x00300002} poke=0x40100100:{0x00100000|0x00200001|0x00300002|0x00100001}
// PON_TEST: poke=0x40100104:{0x1234|0}
PON_FUNC(0x001A1650) int hkBoxBoxManifold::addPoint(const hkCdBody&, const hkCdBody&, hkFeaturePointCache& fpp) {
    int n = m_numPoints;
    if (n > 8)
        return -1;
    hkBool found;
    if (findInManifold(&found, fpp)->m_bool || n >= 8)
        return -1;
    m_points[n] = fpp;
    m_numPoints++;
    return n;
}
