// hkGeomConvexHullPlanes.cpp - Havok library: the plane equations of a convex
// hull and the hull's verification (part of the convex hull builder,
// 0x001B7100-0x001BD83F; see hkGeometryUtility.h). Names are descriptive
// (hypotheses).
//
// Every triangle of the hull (each face found once, from its lowest edge)
// gives a face plane (normal from the normalised edge vectors, w = -n.a) and a
// record of the plane and the face's three edges sorted by vertex. Two faces
// whose planes are opposite and that share edges in the same direction (a flat
// hull, triangulated on both sides) add side planes through those edges. The
// planes are sorted (x, y, z) and welded. The verification checks the input
// points and the hull's points against the planes and that the faces close
// up: every edge of a face is shared by another face (and, for a solid hull,
// Euler's F - E + V = 2).
//
// Scalar code is x87 (53-bit precision; the point/plane distances are summed
// in the original's association order), vector code SSE.
#include "havok/hkutilities/hkGeometryUtility.h"

// ---- the face records -----------------------------------------------------------------------
// A face's plane and its three edges (32 bytes; +0x1C is never written).
struct hkGeomFacePlane {
    hkVector4 m_plane;         // 0x00
    hkGeomEdge* m_edges[3];    // 0x10: sorted by vertex (sortEdges)
    u32 m_1C;                  // 0x1C
    void sortEdges();          // 0x001B8B90
};
PON_SIZE(hkGeomFacePlane, 0x20);

// ---- callees in other files of the builder --------------------------------------------------
PON_REF(0x001B75D0, &hkGeom_lessXyz_001B75D0);
PON_REF(0x001B76D0, &hkGeom_quickSortVectors_001B76D0);
PON_REF(0x001B8BE0, &hkGeom_weldSortedPoints_001B8BE0);
PON_REF(0x001B7BA0, &hkGeom_normalizePoints_001B7BA0);
PON_REF(0x001B7D80, &hkGeom_denormalizePoints_001B7D80);

// ---- inline vector code (hkVector4's methods as the library was compiled) ------------------
// x*x + y*y + z*z as SSE computes it: z + (y + x).
static inline f32 hkGeomP_dot3(hkQuadReal a, hkQuadReal b) {
    hkQuadReal m = a * b;
    return m[2] + (m[1] + m[0]);
}
// 1 / sqrt(x): rsqrtss and one Newton step, (0.5 r) (3 - (x r) r).
static inline f32 hkGeomP_invSqrt(f32 x) {
    f32 r = __builtin_ia32_rsqrtss((hkQuadReal){x, 0.0f, 0.0f, 0.0f})[0];
    return (0.5f * r) * (3.0f - (x * r) * r);
}
// a x b (a.yzx * b.zxy - a.zxy * b.yzx; the w lane is a.w b.w - a.w b.w).
static inline hkQuadReal hkGeomP_cross(hkQuadReal a, hkQuadReal b) {
    hkQuadReal ayzx = __builtin_shufflevector(a, a, 1, 2, 0, 3);
    hkQuadReal azxy = __builtin_shufflevector(a, a, 2, 0, 1, 3);
    hkQuadReal byzx = __builtin_shufflevector(b, b, 1, 2, 0, 3);
    hkQuadReal bzxy = __builtin_shufflevector(b, b, 2, 0, 1, 3);
    return ayzx * bzxy - azxy * byzx;
}
// a - b per lane through the x87 stack (fld / fsub / fstp: the original's
// hkVector4::setSub here).
static inline hkQuadReal hkGeomP_subX87(const hkVector4& a, const hkVector4& b) {
    hkQuadReal r;
    for (int i = 0; i < 4; i++)
        r[i] = (f32)((x87)a.m_quad[i] - (x87)b.m_quad[i]);
    return r;
}

// ---- test fixtures --------------------------------------------------------------
// The memory manager (pool vftable 0x002B045C; its slots are stubbed calls).
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "edges": twelve edges at 0x4C200000 (vertex | twin << 16, next): vertices
// from small sets so that faces share some and not others.
// PON_FIXTURE edges: poke=0x4C200000:{0|1|2} poke=0x4C200008:{1|2|3} poke=0x4C200010:{2|0|3}
// PON_FIXTURE edges: poke=0x4C200018:{0|1|2} poke=0x4C200020:{1|2|0} poke=0x4C200028:{2|3|1}

// The three edges sorted by their vertices (three compare-and-swaps).
// PON_TEST: conv=thiscall ret=void use=edges
// PON_TEST: poke=0x4F000110:{0x4C200000|0x4C200008|0x4C200010} poke=0x4F000114:{0x4C200018|0x4C200008|0x4C200020}
// PON_TEST: poke=0x4F000118:{0x4C200028|0x4C200000|0x4C200010}
PON_FUNC(0x001B8B90) void hkGeomFacePlane::sortEdges() {
    if (m_edges[0]->m_vertex > m_edges[1]->m_vertex) {
        hkGeomEdge* t = m_edges[0];
        m_edges[0] = m_edges[1];
        m_edges[1] = t;
    }
    if (m_edges[1]->m_vertex > m_edges[2]->m_vertex) {
        hkGeomEdge* t = m_edges[1];
        m_edges[1] = m_edges[2];
        m_edges[2] = t;
    }
    if (m_edges[0]->m_vertex > m_edges[1]->m_vertex) {
        hkGeomEdge* t = m_edges[0];
        m_edges[0] = m_edges[1];
        m_edges[1] = t;
    }
}

// Marks which of face a's edges (its sorted vertices 01, 02, 12) face b has
// too; false when an edge is found that was already marked (shared twice).
// "faces": two face records at 0x4C300000 / 0x4C300100 over the edges.
// PON_FIXTURE faces: poke=0x4C300010:0x4C200000 poke=0x4C300014:0x4C200008 poke=0x4C300018:0x4C200010
// PON_FIXTURE faces: poke=0x4C300110:0x4C200018 poke=0x4C300114:0x4C200020 poke=0x4C300118:0x4C200028
// PON_TEST: args=ptr,0x4C300000,0x4C300100,0x4C400000,0x4C400004,0x4C400008 ret=ptr use=edges use=faces
// PON_TEST: poke=0x4C400000:{0|1|0|0} poke=0x4C400004:{0|1|0} poke=0x4C400008:{0|1|0}
PON_FUNC(0x001BD060) hkBool* hkGeom_markSharedEdges_001BD060(hkBool* result, const hkGeomFacePlane* a,
                                                             const hkGeomFacePlane* b, hkBool* shared01,
                                                             hkBool* shared02, hkBool* shared12) {
    int a0 = a->m_edges[0]->m_vertex;
    int a1 = a->m_edges[1]->m_vertex;
    int a2 = a->m_edges[2]->m_vertex;
    int b0 = b->m_edges[0]->m_vertex;
    int b1 = b->m_edges[1]->m_vertex;
    int b2 = b->m_edges[2]->m_vertex;
    bool ok = true;
    if (a0 == b0) {
        if (a1 == b1 || a1 == b2) {
            if (shared01->m_bool)
                ok = false;
            shared01->m_bool = 1;
        }
        if (a2 == b1 || a2 == b2) {
            if (shared02->m_bool)
                ok = false;
            shared02->m_bool = 1;
        }
    }
    if (a0 == b1) {
        if (a1 == b2) {
            if (shared01->m_bool)
                ok = false;
            shared01->m_bool = 1;
        }
        if (a2 == b2) {
            if (shared02->m_bool)
                ok = false;
            shared02->m_bool = 1;
        }
    }
    if ((a1 == b0 && (a2 == b1 || a2 == b2)) || (a1 == b1 && a2 == b2)) {
        if (shared12->m_bool)
            ok = false;
        shared12->m_bool = 1;
    }
    result->m_bool = ok;
    return result;
}

// ---- matching edges of two faces ------------------------------------------------------------
// Edge x runs from x->m_vertex to its twin's vertex. Fork: two different edges
// leaving the same vertex towards different vertices. Same: two different
// edges with the same ends in the same direction. Opposite: x and y run
// between the same vertices in opposite directions and y is not x's own twin.
static inline bool hkGeom_forkEdges(const hkGeomEdge* edges, const hkGeomEdge* x, const hkGeomEdge* y) {
    return x != y && x->m_vertex == y->m_vertex && edges[x->m_twin].m_vertex != edges[y->m_twin].m_vertex;
}
static inline bool hkGeom_sameEdge(const hkGeomEdge* edges, const hkGeomEdge* x, const hkGeomEdge* y) {
    return x != y && x->m_vertex == y->m_vertex && edges[x->m_twin].m_vertex == edges[y->m_twin].m_vertex;
}
static inline bool hkGeom_oppositeEdge(const hkGeomEdge* edges, const hkGeomEdge* x, const hkGeomEdge* y) {
    const hkGeomEdge* xt = &edges[x->m_twin];
    return xt->m_vertex == y->m_vertex && edges[y->m_twin].m_vertex == x->m_vertex && xt != y;
}

// Whether a / b and c / d both fork (two faces' edges leaving a shared vertex)
// and are linked as the original requires (an inlined test, written out as it
// runs). The callers pass two more words (the two planes), which the function
// never reads. Past the first test some branches cannot run: opposite(c, d)
// would need c and d to end at the same vertex (dead=0x001B74E3-0x001B74F2),
// opposite(a, b) likewise (dead=0x001B7569-0x001B7572), so only
// opposite(c, b) decides. "pool": edges at
// 0x4C500000 whose ends vary per seed, degenerate ones (a point hull's edge is
// its own twin) included.
// PON_FIXTURE pool: poke=0x4C500000:0x00010000 poke=0x4C500008:0x00000001 poke=0x4C500010:{0x00030000|0x00030000|0x00020000}
// PON_FIXTURE pool: poke=0x4C500018:0x00020002 poke=0x4C500020:{0x00050001|0x00040001} poke=0x4C500028:{0x00040002|0x00050000}
// PON_FIXTURE pool: poke=0x4C500030:{0x00070000|0x00010001|0x00000000} poke=0x4C500038:0x00000002
// PON_TEST: args=ptr,0x4C500000,{0x4C500000|0x4C500010},{0x4C500010|0x4C500000|0x4C500030},{0x4C500038|0x4C500008|0x4C500020|0x4C500018|0x4C500000|0x4C500010},{0x4C500028|0x4C500020|0x4C500008|0x4C500010|0x4C500030|0x4C500000}
// PON_TEST: ret=ptr use=pool seeds=2048 dead=0x001B74E3-0x001B74F2 dead=0x001B7569-0x001B7572
PON_FUNC(0x001B73B0) hkBool* hkGeom_matchEdgePairs_001B73B0(hkBool* result, const hkGeomEdge* edges,
                                                            const hkGeomEdge* a, const hkGeomEdge* b,
                                                            const hkGeomEdge* c, const hkGeomEdge* d) {
    bool pairs = hkGeom_forkEdges(edges, a, b) && hkGeom_forkEdges(edges, c, d);
    if (!pairs) {
        result->m_bool = 0;
        return result;
    }
    bool p = ((hkGeom_sameEdge(edges, a, d) || !hkGeom_sameEdge(edges, c, d)) && hkGeom_oppositeEdge(edges, a, d)) ||
             !hkGeom_oppositeEdge(edges, c, d);
    bool q = ((hkGeom_sameEdge(edges, a, b) || !hkGeom_sameEdge(edges, c, b)) && hkGeom_oppositeEdge(edges, a, b)) ||
             !hkGeom_oppositeEdge(edges, c, b);
    result->m_bool = p && q;
    return result;
}

// ---- plane equations ---------------------------------------------------------------------
// "vecs": plane normals at 0x4C600000 (N0-N3) and points at 0x4C610000
// (P0-P3; P3 close to P0) for the plane code.
// PON_FIXTURE vecs: poke=0x4C600008:0x3F800000 poke=0x4C600010:0x3F19999A poke=0x4C600014:0x3F4CCCCD
// PON_FIXTURE vecs: poke=0x4C600020:0xBEF5C28F poke=0x4C600024:0x3F19999A poke=0x4C600028:0x3F23D70A poke=0x4C60002C:0x3E800000
// PON_FIXTURE vecs: poke=0x4C600030:0x3F800000 poke=0x4C60003C:0xBF800000
// PON_FIXTURE vecs: poke=0x4C610000:0x3F400000 poke=0x4C610004:0xBE800000 poke=0x4C610008:0x3E000000
// PON_FIXTURE vecs: poke=0x4C610010:0xBF000000 poke=0x4C610014:0x3EC00000 poke=0x4C610018:0x3E99999A
// PON_FIXTURE vecs: poke=0x4C610020:0x3DCCCCCD poke=0x4C610024:0x3E4CCCCD poke=0x4C610028:0xBEE66666
// PON_FIXTURE vecs: poke=0x4C610030:0x3F400000 poke=0x4C610034:0xBE800000 poke=0x4C610038:0x3E051EB8
// "planes": the output array at 0x4C700000 (storage 0x4C710000).
// PON_FIXTURE planes: poke=0x4C700000:0x4C710000 poke=0x4C700004:{0|3} poke=0x4C700008:{0x80000000|0x10|4}

// The plane through edge a-b containing the direction normal (normal x
// (a - b)), turned away from c, appended to planes; dropped again when shorter
// than 1e-2 (squared 1e-4).
// PON_TEST: args={0x4C600000|0x4C600010|0x4C600020|0x4C600030},{0x4C610000|0x4C610010|0x4C610020},{0x4C610020|0x4C610030|0x4C610000},{0x4C610010|0x4C610030|0x4C610000|0x4C610020},0x4C700000
// PON_TEST: ret=void use=vecs use=planes use=mem seeds=256
PON_FUNC(0x001B8D70) void hkGeom_addEdgePlane_001B8D70(const hkVector4* normal, const hkVector4* a, const hkVector4* b,
                                                      const hkVector4* c, hkArray<hkVector4>* planes) {
    int n = planes->m_size;
    hkArray_setSize(*planes, n + 1);
    hkVector4* p = &planes->m_data[n];
    hkQuadReal cr = hkGeomP_cross(normal->m_quad, hkGeomP_subX87(*a, *b));
    p->m_quad = cr;
    f32 side = hkGeomP_dot3(cr, hkGeomP_subX87(*c, *b));
    if (side > 1e-6f)
        p->m_quad = hkQuadNeg(cr);
    hkQuadReal q = p->m_quad;
    f32 len2 = hkGeomP_dot3(q, q);
    if (len2 > 1e-4f) {
        hkQuadReal r = hkQuadSplat(hkGeomP_invSqrt(len2)) * q;
        p->m_quad = r;
        f32 d = hkGeomP_dot3(r, a->m_quad);
        p->m_quad[3] = -d;
    } else {
        hkArray_setSize(*planes, planes->m_size - 1);
    }
}

// ---- verification --------------------------------------------------------------------------
// Whether every point of a and b lies below every plane by less than tol
// (n.p + w < tol). a's distances are x87 sums, unrolled by four in the
// original with two association orders (written out as it computes them), b's
// are SSE: (y + x) + (z + w).
// "inside": point arrays at 0x4C800000 (a: storage 0x4C810000, up to nine
// points) and 0x4C800010 (b: 0x4C820000), planes at 0x4C800020 (0x4C830000):
// the faces x = 0.5, y = 0.5, -x = 0.5 and a tilted one; points on and near a
// box of half extent 0.5, some outside by more or less than the tolerances.
// PON_FIXTURE inside: poke=0x4C800000:0x4C810000 poke=0x4C800004:{9|4|3|0|8} poke=0x4C800010:0x4C820000 poke=0x4C800014:{2|0|1}
// PON_FIXTURE inside: poke=0x4C800020:0x4C830000 poke=0x4C800024:{4|1|0|2}
// PON_FIXTURE inside: poke=0x4C830000:0x3F800000 poke=0x4C83000C:0xBF000000 poke=0x4C830014:0x3F800000 poke=0x4C83001C:0xBF000000
// PON_FIXTURE inside: poke=0x4C830020:0xBF800000 poke=0x4C83002C:0xBF000000
// PON_FIXTURE inside: poke=0x4C830030:0x3E99999A poke=0x4C830034:0x3F333333 poke=0x4C830038:0x3F25E354 poke=0x4C83003C:{0xBF2CCCCD|0xBF800000}
// PON_FIXTURE inside: poke=0x4C810000:0x3F000000 poke=0x4C810004:0x3F000000 poke=0x4C810008:0xBF000000
// PON_FIXTURE inside: poke=0x4C810010:0xBF000000 poke=0x4C810014:0x3EFAE148 poke=0x4C810018:0x3F000000
// PON_FIXTURE inside: poke=0x4C810020:{0x3F000000|0x3F051EB8} poke=0x4C810024:0xBF000000 poke=0x4C810028:0x3DCCCCCD
// PON_FIXTURE inside: poke=0x4C810030:0x3E99999A poke=0x4C810034:{0x3F000000|0x3F028F5C} poke=0x4C810038:0xBE4CCCCD
// PON_FIXTURE inside: poke=0x4C810040:0xBF000000 poke=0x4C810044:0xBF000000 poke=0x4C810048:0xBF000000
// PON_FIXTURE inside: poke=0x4C810050:0x3EFFFFFF poke=0x4C810054:0x3D4CCCCD poke=0x4C810058:0x3F000000
// PON_FIXTURE inside: poke=0x4C810060:0x3F000000 poke=0x4C810064:{0x3F000000|0x3F0147AE} poke=0x4C810068:0x3F000000
// PON_FIXTURE inside: poke=0x4C810070:0xBE000000 poke=0x4C810074:0x3E800000 poke=0x4C810078:0x3EE66666
// PON_FIXTURE inside: poke=0x4C810080:{0x3F000000|0x3F0A3D71} poke=0x4C810084:0xBE99999A poke=0x4C810088:0x3E19999A
// PON_FIXTURE inside: poke=0x4C820000:0x3E800000 poke=0x4C820004:{0x3F000000|0x3F051EB8} poke=0x4C820008:0xBF000000
// PON_FIXTURE inside: poke=0x4C820010:{0x3F000000|0x3F0A3D71} poke=0x4C820014:0xBE800000 poke=0x4C820018:0x3E4CCCCD
// PON_TEST: args=ptr,0x4C800000,0x4C800010,0x4C800020,{0x3D4CCCCD|0x358637BD|0x3F000000|0x3C23D70A} ret=ptr use=inside seeds=256
PON_FUNC(0x001BD130) hkBool* hkGeom_pointsInsidePlanes_001BD130(hkBool* result, const hkArray<hkVector4>* a,
                                                               const hkArray<hkVector4>* b,
                                                               const hkArray<hkVector4>* planes, f32 tol) {
    bool ok = true;
    int numPlanes = planes->m_size;
    if (numPlanes > 0) {
        int na = a->m_size;
        int nb = b->m_size;
        for (int p = 0; p < numPlanes; p++) {
            int i = 0;
            if (na >= 4) {
                int groups = (int)((u32)(na - 4) >> 2) + 1;
                i = groups * 4;
                for (int g = 0; g < groups; g++) {
                    if (ok) {
                        const f32* v = (const f32*)&a->m_data[g * 4];
                        const f32* n = (const f32*)&planes->m_data[p];
                        ok = ((x87)v[1] * n[1] + (x87)v[2] * n[2]) + (x87)n[0] * v[0] + n[3] < tol &&
                             ((x87)v[5] * n[1] + (x87)v[6] * n[2]) + (x87)v[4] * n[0] + n[3] < tol &&
                             ((x87)v[8] * n[0] + (x87)v[9] * n[1]) + (x87)v[10] * n[2] + n[3] < tol &&
                             ((x87)v[12] * n[0] + (x87)v[13] * n[1]) + (x87)v[14] * n[2] + n[3] < tol;
                    } else {
                        ok = false;
                    }
                }
            }
            for (; i < na; i++) {
                if (ok) {
                    const f32* n = (const f32*)&planes->m_data[p];
                    const f32* v = (const f32*)&a->m_data[i];
                    ok = ((x87)v[2] * n[2] + (x87)v[1] * n[1]) + (x87)n[0] * v[0] + n[3] < tol;
                } else {
                    ok = false;
                }
            }
            for (int j = 0; j < nb; j++) {
                if (ok) {
                    hkQuadReal n = planes->m_data[p].m_quad;
                    hkQuadReal m = n * b->m_data[j].m_quad;
                    f32 d = (m[1] + m[0]) + (m[2] + n[3]);
                    ok = d < tol;
                } else {
                    ok = false;
                }
            }
        }
    }
    result->m_bool = ok;
    return result;
}

// "tetra": a hull's verification data. Face records at 0x4C900000 (array
// 0x4C920000): the four faces of the tetrahedron (-0.5,-0.5,-0.5),
// (0.5,-0.5,-0.5), (-0.5,0.5,-0.5), (-0.5,-0.5,0.5) with their planes and
// edges (vertices at 0x4C910000), a fifth record repeating face 0 with its
// plane or the opposite one; per seed face 3 may miss vertex 3 (a hole) and
// face 0 may be degenerate. Planes 0x4C960000 (storage 0x4C970000), the hull's
// points 0x4C940000 (0x4C950000), the input points 0x4C980000 (0x4C990000:
// the corners, the centroid, one point inside or outside), the hull's edge
// count at 0x4C930008.
// PON_FIXTURE tetra: poke=0x4C920000:0x4C900000 poke=0x4C920004:{4|5|2|3|4|0} poke=0x4C930008:{12|12|10|6}
// PON_FIXTURE tetra: poke=0x4C900008:0xBF800000 poke=0x4C90000C:0xBF000000 poke=0x4C900010:0x4C910000 poke=0x4C900014:0x4C910008 poke=0x4C900018:0x4C910010
// PON_FIXTURE tetra: poke=0x4C900024:0xBF800000 poke=0x4C90002C:0xBF000000 poke=0x4C900030:0x4C910018 poke=0x4C900034:0x4C910020 poke=0x4C900038:0x4C910028
// PON_FIXTURE tetra: poke=0x4C900040:0xBF800000 poke=0x4C90004C:0xBF000000 poke=0x4C900050:0x4C910030 poke=0x4C900054:0x4C910038 poke=0x4C900058:0x4C910040
// PON_FIXTURE tetra: poke=0x4C900060:0x3F13CD3A poke=0x4C900064:0x3F13CD3A poke=0x4C900068:0x3F13CD3A poke=0x4C90006C:0x3E93CD3A
// PON_FIXTURE tetra: poke=0x4C900070:0x4C910048 poke=0x4C900074:0x4C910050 poke=0x4C900078:0x4C910058
// PON_FIXTURE tetra: poke=0x4C900088:{0xBF800000|0x3F800000|0xBF7FBE77} poke=0x4C90008C:{0xBF000000|0x3F000000} poke=0x4C900090:0x4C910060 poke=0x4C900094:0x4C910068 poke=0x4C900098:0x4C910070
// PON_FIXTURE tetra: poke=0x4C910000:0 poke=0x4C910008:{1|1|1|0} poke=0x4C910010:2 poke=0x4C910018:0 poke=0x4C910020:1 poke=0x4C910028:3
// PON_FIXTURE tetra: poke=0x4C910030:0 poke=0x4C910038:2 poke=0x4C910040:3 poke=0x4C910048:1 poke=0x4C910050:2 poke=0x4C910058:{3|3|4}
// PON_FIXTURE tetra: poke=0x4C910060:0 poke=0x4C910068:1 poke=0x4C910070:2
// PON_FIXTURE tetra: poke=0x4C960000:0x4C970000 poke=0x4C960004:{4|3}
// PON_FIXTURE tetra: poke=0x4C970008:0xBF800000 poke=0x4C97000C:0xBF000000 poke=0x4C970014:0xBF800000 poke=0x4C97001C:0xBF000000
// PON_FIXTURE tetra: poke=0x4C970020:0xBF800000 poke=0x4C97002C:0xBF000000
// PON_FIXTURE tetra: poke=0x4C970030:0x3F13CD3A poke=0x4C970034:0x3F13CD3A poke=0x4C970038:0x3F13CD3A poke=0x4C97003C:0x3E93CD3A
// PON_FIXTURE tetra: poke=0x4C940000:0x4C950000 poke=0x4C940004:{4|4|3|2}
// PON_FIXTURE tetra: poke=0x4C950000:0xBF000000 poke=0x4C950004:0xBF000000 poke=0x4C950008:0xBF000000
// PON_FIXTURE tetra: poke=0x4C950010:0x3F000000 poke=0x4C950014:0xBF000000 poke=0x4C950018:0xBF000000
// PON_FIXTURE tetra: poke=0x4C950020:0xBF000000 poke=0x4C950024:0x3F000000 poke=0x4C950028:0xBF000000
// PON_FIXTURE tetra: poke=0x4C950030:0xBF000000 poke=0x4C950034:0xBF000000 poke=0x4C950038:0x3F000000
// PON_FIXTURE tetra: poke=0x4C980000:0x4C990000 poke=0x4C980004:{6|5|4}
// PON_FIXTURE tetra: poke=0x4C990000:0xBF000000 poke=0x4C990004:0xBF000000 poke=0x4C990008:0xBF000000
// PON_FIXTURE tetra: poke=0x4C990010:0x3F000000 poke=0x4C990014:0xBF000000 poke=0x4C990018:0xBF000000
// PON_FIXTURE tetra: poke=0x4C990020:0xBF000000 poke=0x4C990024:0x3F000000 poke=0x4C990028:0xBF000000
// PON_FIXTURE tetra: poke=0x4C990030:0xBF000000 poke=0x4C990034:0xBF000000 poke=0x4C990038:0x3F000000
// PON_FIXTURE tetra: poke=0x4C990040:0xBE800000 poke=0x4C990044:0xBE800000 poke=0x4C990048:0xBE800000
// PON_FIXTURE tetra: poke=0x4C990050:{0xBECCCCCD|0x3E99999A} poke=0x4C990054:{0xBE99999A|0x3E99999A} poke=0x4C990058:0xBE4CCCCD

// A flat hull (faces on both sides): the points inside the planes and every
// edge of every face shared with another face.
// PON_TEST: args=ptr,0x4C980000,0x4C930000,0x4C940000,0x4C960000,0x4C920000,{0x3D4CCCCD|0x358637BD}
// PON_TEST: ret=ptr use=tetra execute=0x001BD130 execute=0x001BD060 seeds=256
PON_FUNC(0x001BD340) hkBool* hkGeom_verifyFlatHull_001BD340(hkBool* result, const hkArray<hkVector4>* points,
                                                           const hkGeomHull* hull, const hkArray<hkVector4>* usedPoints,
                                                           const hkArray<hkVector4>* planes,
                                                           const hkArray<hkGeomFacePlane>* faces, f32 tol) {
    hkBool inside;
    bool ok = hkGeom_pointsInsidePlanes_001BD130(&inside, points, usedPoints, planes, tol)->m_bool != 0;
    int n = faces->m_size;
    for (int j = 0; j < n; j++) {
        hkBool shared01, shared02, shared12;
        shared01.m_bool = 0;
        shared02.m_bool = 0;
        shared12.m_bool = 0;
        for (int k = 0; k < n; k++) {
            if (k != j) {
                hkBool once;
                hkGeom_markSharedEdges_001BD060(&once, &faces->m_data[j], &faces->m_data[k], &shared01, &shared02,
                                                &shared12);
            }
        }
        ok = ok && shared01.m_bool && shared02.m_bool && shared12.m_bool;
    }
    result->m_bool = ok;
    return result;
}

// A solid hull: as above, no degenerate face, no face repeated with the same
// plane (within 0.001 per lane), every edge shared exactly once, and, past two
// points, Euler's formula (faces - edges / 2 + points == 2).
// PON_TEST: args=ptr,0x4C980000,0x4C930000,0x4C940000,0x4C960000,0x4C920000,{0x3D4CCCCD|0x358637BD}
// PON_TEST: ret=ptr use=tetra execute=0x001BD130 execute=0x001BD060 seeds=256
PON_FUNC(0x001BD440) hkBool* hkGeom_verifyClosedHull_001BD440(hkBool* result, const hkArray<hkVector4>* points,
                                                             const hkGeomHull* hull, const hkArray<hkVector4>* usedPoints,
                                                             const hkArray<hkVector4>* planes,
                                                             const hkArray<hkGeomFacePlane>* faces, f32 tol) {
    hkBool inside;
    bool ok = hkGeom_pointsInsidePlanes_001BD130(&inside, points, usedPoints, planes, tol)->m_bool != 0;
    int n = faces->m_size;
    for (int j = 0; j < n; j++) {
        const hkGeomFacePlane* fj = &faces->m_data[j];
        bool cur = ok && fj->m_edges[0]->m_vertex != fj->m_edges[1]->m_vertex &&
                   fj->m_edges[1]->m_vertex != fj->m_edges[2]->m_vertex;
        hkBool shared01, shared02, shared12;
        shared01.m_bool = 0;
        shared02.m_bool = 0;
        shared12.m_bool = 0;
        for (int k = 0; k < n; k++) {
            if (k == j)
                continue;
            if (!cur)
                continue;
            const hkGeomFacePlane* a = &faces->m_data[j];
            const hkGeomFacePlane* b = &faces->m_data[k];
            if (a->m_edges[0]->m_vertex == b->m_edges[0]->m_vertex &&
                a->m_edges[1]->m_vertex == b->m_edges[1]->m_vertex &&
                a->m_edges[2]->m_vertex == b->m_edges[2]->m_vertex) {
                hkQuadReal d = hkQuadAbs(a->m_plane.m_quad - b->m_plane.m_quad);
                hkQuadReal t = hkQuadSplat(0.001f);
                if (hkQuadSignMask((hkQuadReal)__builtin_ia32_cmpltps(t, d)) == 0) {
                    cur = false;
                    continue;
                }
            }
            hkBool once;
            cur = hkGeom_markSharedEdges_001BD060(&once, a, b, &shared01, &shared02, &shared12)->m_bool != 0;
        }
        ok = cur && shared01.m_bool && shared02.m_bool && shared12.m_bool;
    }
    int numPoints = usedPoints->m_size;
    if (numPoints > 2) {
        if (ok && n - hull->m_edges.m_size / 2 + numPoints - 2 == 0) {
            result->m_bool = 1;
            return result;
        }
        ok = false;
    }
    result->m_bool = ok;
    return result;
}

// ---- the face planes ----------------------------------------------------------------------
// "hulls": a tetrahedron hull at 0x4CA00000 (twelve edges in place; points at
// 0x4CA80000, the fourth per seed above the base, lower, on vertex 0 so that
// two faces degenerate, or 5e-5 above vertex 0: a nearly flat hull whose top
// face is almost opposite the base) and a flat hull at 0x4CA01000 (the six
// edges hkGeomHull::setTriangle(0, 1, 2) builds: the triangle's two sides;
// points at 0x4CA81000, per seed collinear). Tolerances at 0x4CB00000, the planes array
// at 0x4CC00000 (storage 0x4CC10000), the face records at 0x4CC00010 (storage
// 0x4CC20000), the flat flag at 0x4CC00020.
// PON_FIXTURE hulls: poke=0x4CA00000:0x4CA80000 poke=0x4CA00004:0x4CA00010 poke=0x4CA00008:12 poke=0x4CA0000C:0x80000080
// PON_FIXTURE hulls: poke=0x4CA00010:0x00050000 poke=0x4CA00014:1 poke=0x4CA00018:0x000B0001 poke=0x4CA0001C:2
// PON_FIXTURE hulls: poke=0x4CA00020:0x00060002 poke=0x4CA00024:0 poke=0x4CA00028:0x00080000 poke=0x4CA0002C:4
// PON_FIXTURE hulls: poke=0x4CA00030:0x00090003 poke=0x4CA00034:5 poke=0x4CA00038:0x00000001 poke=0x4CA0003C:3
// PON_FIXTURE hulls: poke=0x4CA00040:0x00020000 poke=0x4CA00044:7 poke=0x4CA00048:0x000A0002 poke=0x4CA0004C:8
// PON_FIXTURE hulls: poke=0x4CA00050:0x00030003 poke=0x4CA00054:6 poke=0x4CA00058:0x00040001 poke=0x4CA0005C:10
// PON_FIXTURE hulls: poke=0x4CA00060:0x00070003 poke=0x4CA00064:11 poke=0x4CA00068:0x00010002 poke=0x4CA0006C:9
// PON_FIXTURE hulls: poke=0x4CA80000:0xBF000000 poke=0x4CA80004:0xBF000000 poke=0x4CA80008:0xBF000000
// PON_FIXTURE hulls: poke=0x4CA80010:0x3F000000 poke=0x4CA80014:0xBF000000 poke=0x4CA80018:0xBF000000
// PON_FIXTURE hulls: poke=0x4CA80020:0xBF000000 poke=0x4CA80024:0x3F000000 poke=0x4CA80028:0xBF000000
// PON_FIXTURE hulls: poke=0x4CA80030:0xBF000000 poke=0x4CA80034:0xBF000000 poke=0x4CA80038:{0x3F000000|0x3E99999A|0xBF000000|0xBEFFF972}
// PON_FIXTURE hulls: poke=0x4CA01000:0x4CA81000 poke=0x4CA01004:0x4CA01010 poke=0x4CA01008:6 poke=0x4CA0100C:0x80000080
// PON_FIXTURE hulls: poke=0x4CA01010:0x00010000 poke=0x4CA01014:2 poke=0x4CA01018:0x00000001 poke=0x4CA0101C:5
// PON_FIXTURE hulls: poke=0x4CA01020:0x00030001 poke=0x4CA01024:4 poke=0x4CA01028:0x00020002 poke=0x4CA0102C:1
// PON_FIXTURE hulls: poke=0x4CA01030:0x00050002 poke=0x4CA01034:0 poke=0x4CA01038:0x00040000 poke=0x4CA0103C:3
// PON_FIXTURE hulls: poke=0x4CA81000:0xBF000000 poke=0x4CA81004:0xBF000000
// PON_FIXTURE hulls: poke=0x4CA81010:0x3F000000 poke=0x4CA81014:0xBE800000 poke=0x4CA81018:0x3DCCCCCD
// PON_FIXTURE hulls: poke=0x4CA81020:{0xBE99999A|0x3FC00000} poke=0x4CA81024:{0x3F000000|0} poke=0x4CA81028:{0xBDCCCCCD|0x3E4CCCCD}
// PON_FIXTURE hulls: poke=0x4CB00008:{0x368637BD|0x3456BF95} poke=0x4CB00010:0x3727C5AC poke=0x4CB00018:{0x358637BD|0x358637BD|0}
// PON_FIXTURE hulls: poke=0x4CC00000:0x4CC10000 poke=0x4CC00004:0 poke=0x4CC00008:{0x80000000|0x20|2}
// PON_FIXTURE hulls: poke=0x4CC00010:0x4CC20000 poke=0x4CC00014:0 poke=0x4CC00018:{0x80000000|0x20|1}

// Each face of the hull (found once, from its lowest edge): plane =
// normalise(normalise(a - b) x normalise(c - b)), w = -n.a, dropped when the
// cross product is shorter than tol->m_08 (squared); kept faces get a record
// (plane and edges, sorted). *isFlat: no plane, or two faces with opposite
// planes (|n1 + n2| < tol->m_18) whose edges fork from a shared vertex (the two
// sides of a flat hull): then planes through the face's edges, perpendicular
// to it, are added. The planes are sorted and welded. Returns true.
// The face records' planes are compared at 0x001B8D70 (its first argument is
// the opposite plane built in the frame).
// PON_TEST: args=ptr,0x4CB00000,{0x4CA00000|0x4CA01000|0x4CA01000},0x40300100,0x4CC00000,0x4CC00010,0x4CC00020
// PON_TEST: ret=ptr use=hulls execute=0x001B8B90 execute=0x001B73B0 deref=0x001B8D70:0:16 seeds=128
PON_FUNC(0x001B9C10) hkBool* hkGeom_buildFacePlanes_001B9C10(hkBool* result, const hkGeomConvexHullTolerances* tol,
                                                            const hkGeomHull* hull, const hkArray<hkVector4>* points,
                                                            hkArray<hkVector4>* planes,
                                                            hkArray<hkGeomFacePlane>* faces, hkBool* isFlat) {
    const hkVector4* vertices = hull->m_vertexBase;
    hkGeomEdge* edges = hull->m_edges.m_data;
    for (int i = 0; i < hull->m_edges.m_size; i++) {
        hkGeomEdge* e0 = &hull->m_edges.m_data[i];
        int i1 = e0->m_next;
        int i2 = edges[i1].m_next;
        if (i < i1 && i < i2) {
            int n = planes->m_size;
            hkArray_setSize(*planes, n + 1);
            hkVector4* plane = &planes->m_data[n];
            const hkVector4& a = vertices[e0->m_vertex];
            const hkVector4& b = vertices[edges[i1].m_vertex];
            const hkVector4& c = vertices[edges[i2].m_vertex];
            hkQuadReal d1 = hkGeomP_subX87(a, b);
            hkQuadReal d2 = hkGeomP_subX87(c, b);
            d1 = hkQuadSplat(hkGeomP_invSqrt(hkGeomP_dot3(d1, d1))) * d1;
            d2 = hkQuadSplat(hkGeomP_invSqrt(hkGeomP_dot3(d2, d2))) * d2;
            hkQuadReal cr = hkGeomP_cross(d1, d2);
            f32 len2 = hkGeomP_dot3(cr, cr);
            plane->m_quad = cr;
            if (len2 < tol->m_08) {
                hkArray_setSize(*planes, planes->m_size - 1);
            } else {
                hkQuadReal p = hkQuadSplat(hkGeomP_invSqrt(len2)) * cr;
                plane->m_quad = p;
                f32 d = hkGeomP_dot3(p, a.m_quad);
                plane->m_quad[3] = -d;
                int r = faces->m_size;
                hkArray_setSize(*faces, r + 1);
                hkGeomFacePlane* face = &faces->m_data[r];
                face->m_plane = *plane;
                face->m_edges[1] = &edges[i1];
                face->m_edges[0] = &hull->m_edges.m_data[i];
                face->m_edges[2] = &edges[i2];
                face->sortEdges();
            }
        }
    }
    isFlat->m_bool = planes->m_size == 0;
    for (int j = 0; j < faces->m_size; j++) {
        for (int k = j + 1; k < faces->m_size; k++) {
            hkGeomFacePlane* recs = faces->m_data;
            hkVector4 side;
            side.m_quad = recs[j].m_plane.m_quad;
            hkGeomEdge* j0 = recs[j].m_edges[0];
            hkGeomEdge* j1 = recs[j].m_edges[1];
            hkGeomEdge* j2 = recs[j].m_edges[2];
            hkQuadReal kp = recs[k].m_plane.m_quad;
            hkGeomEdge* k0 = recs[k].m_edges[0];
            hkGeomEdge* k1 = recs[k].m_edges[1];
            hkGeomEdge* k2 = recs[k].m_edges[2];
            hkQuadReal sum = kp + side.m_quad;
            f32 len2 = hkGeomP_dot3(sum, sum);
            x87 t = tol->m_18;
            if ((x87)len2 < t * t) {
                side.m_quad[0] = -kp[0];
                side.m_quad[1] = -kp[1];
                side.m_quad[2] = -kp[2];
                hkBool m0, m1;
                if (hkGeom_matchEdgePairs_001B73B0(&m0, edges, j0, k0, j1, k1)->m_bool ||
                    hkGeom_matchEdgePairs_001B73B0(&m1, edges, j0, k0, j1, k2)->m_bool) {
                    isFlat->m_bool = 1;
                    hkGeom_addEdgePlane_001B8D70(&side, &vertices[j0->m_vertex], &vertices[j1->m_vertex],
                                                 &vertices[j2->m_vertex], planes);
                }
                hkBool m2, m3;
                if (hkGeom_matchEdgePairs_001B73B0(&m2, edges, j0, k0, j2, k1)->m_bool ||
                    hkGeom_matchEdgePairs_001B73B0(&m3, edges, j0, k0, j2, k2)->m_bool) {
                    isFlat->m_bool = 1;
                    hkGeom_addEdgePlane_001B8D70(&side, &vertices[j0->m_vertex], &vertices[j2->m_vertex],
                                                 &vertices[j1->m_vertex], planes);
                }
                hkBool m4, m5, m6;
                if (hkGeom_matchEdgePairs_001B73B0(&m4, edges, j1, k0, j2, k1)->m_bool ||
                    hkGeom_matchEdgePairs_001B73B0(&m5, edges, j1, k0, j2, k2)->m_bool ||
                    hkGeom_matchEdgePairs_001B73B0(&m6, edges, j1, k1, j2, k2)->m_bool) {
                    isFlat->m_bool = 1;
                    hkGeom_addEdgePlane_001B8D70(&side, &vertices[j1->m_vertex], &vertices[j2->m_vertex],
                                                 &vertices[j0->m_vertex], planes);
                }
            }
        }
    }
    if (planes->m_size > 1)
        hkGeom_quickSortVectors_001B76D0(planes->m_data, 0, planes->m_size - 1, hkGeom_lessXyz_001B75D0);
    int numPlanes;
    hkGeom_weldSortedPoints_001B8BE0(tol->m_planeWeldDistance2, planes, &numPlanes);
    result->m_bool = 1;
    return result;
}

// ---- entry points ----------------------------------------------------------------------------
// The plane equations of the hull's faces (createConvexGeometry's planes);
// *result: the flat flag (no plane, or a two-sided flat hull).
// PON_TEST: args=ptr,0x4CB00000,0x4CA00000,0x40300100,0x4CC00000 ret=ptr use=mem deref=0x001B9C10:5:12
// PON_TEST: out=0x001B9C10:6:{0|1|0x101} out=0x001B9C10:5@0:0x4CD00000 out=0x001B9C10:5@8:{0x80000000|0x10|0}
PON_FUNC(0x001BA870) hkBool* hkGeom_buildPlaneEquations_001BA870(hkBool* result, const hkGeomConvexHullTolerances* tol,
                                                                 const hkGeomHull* hull,
                                                                 const hkArray<hkVector4>* points,
                                                                 hkArray<hkVector4>* planes) {
    hkBool isFlat;
    hkArray<hkGeomFacePlane> faces;
    hkArray_init(faces);
    hkBool done;
    hkGeom_buildFacePlanes_001B9C10(&done, tol, hull, points, planes, &faces, &isFlat);
    result->m_bool = isFlat.m_bool;
    hkArray_free(faces);
    return result;
}

// Whether the hull fits the input points: both point sets moved into the unit
// box, the hull's face planes built, then the flat or the solid hull's test
// with the tolerance at tol->m_verifyTolerance; the points restored.
// "verify": eight input points at 0x4CD10000 (the hull's array at 0x4CD20000),
// the subtests' results at 0x4CD30000 (false) / 0x4CD30004 (true).
// PON_FIXTURE verify: poke=0x4CB00014:0x3D4CCCCD poke=0x4CD20000:0x4CD21000 poke=0x4CD20004:4 poke=0x4CD20008:{0x80000004|4}
// PON_FIXTURE verify: poke=0x4CD30000:0 poke=0x4CD30004:1
// PON_FIXTURE verify: poke=0x4CD10000:0x3F000000 poke=0x4CD10004:0xBF000000 poke=0x4CD10008:0x3E99999A
// PON_FIXTURE verify: poke=0x4CD10010:0xBE800000 poke=0x4CD10014:0x3F000000 poke=0x4CD10018:0xBF000000
// PON_FIXTURE verify: poke=0x4CD10020:0x3DCCCCCD poke=0x4CD10024:0x3E4CCCCD poke=0x4CD10028:0x3F000000
// PON_FIXTURE verify: poke=0x4CD10030:0xBF000000 poke=0x4CD10034:0xBF000000 poke=0x4CD10038:0xBF000000
// PON_TEST: args=ptr,0x4CB00000,0x4CD10000,{0|3|4|8},0x4CA00000,0x4CD20000 ret=ptr use=mem use=verify
// PON_TEST: stub=0x001BD340:{0x4CD30000|0x4CD30004} stub=0x001BD440:{0x4CD30000|0x4CD30004}
// PON_TEST: out=0x001B9C10:6:{0|1|0x100} out=0x00184D90:0@0:0x4CD40000 out=0x00184D90:0@8:{0x40|0x80000040|8}
// PON_TEST: deref=0x001BD340:1:12 deref=0x001BD440:1:12 deref=0x001B9C10:4:12 deref=0x001B9C10:5:12
// PON_TEST: out=0x001B9C10:4@0:0x4CD50000 out=0x001B9C10:4@8:{0x80000000|8|0x10}
// PON_TEST: out=0x001B9C10:5@0:0x4CD60000 out=0x001B9C10:5@8:{4|0x80000000|0}
// PON_TEST: deref=0x001B7BA0:0:12 deref=0x001B7D80:0:12 seeds=128
PON_FUNC(0x001BD610) hkBool* hkGeom_verifyHull_001BD610(hkBool* result, const hkGeomConvexHullTolerances* tol,
                                                       const hkVector4* points, int numPoints, hkGeomHull* hull,
                                                       hkArray<hkVector4>* usedPoints) {
    hkBool isFlat;
    isFlat.m_bool = 0;
    hkArray<hkGeomFacePlane> faces;
    hkArray_init(faces);
    hkArray<hkVector4> planes;
    hkArray_init(planes);
    f32 tolerance = tol->m_verifyTolerance;
    hkArray<hkVector4> input;
    hkArray_init(input);
    for (int i = 0; i < numPoints; i++)
        hkArray_pushBack(input, points[i]);
    hkVector4 usedExtent, usedCenter, inputExtent, inputCenter;
    hkGeom_normalizePoints_001B7BA0(usedPoints, &usedExtent, &usedCenter);
    hkGeom_normalizePoints_001B7BA0(&input, &inputExtent, &inputCenter);
    hkBool done;
    hkGeom_buildFacePlanes_001B9C10(&done, tol, hull, usedPoints, &planes, &faces, &isFlat);
    hkBool valid;
    hkBool* r;
    if (isFlat.m_bool)
        r = hkGeom_verifyFlatHull_001BD340(&valid, &input, hull, usedPoints, &planes, &faces, tolerance);
    else
        r = hkGeom_verifyClosedHull_001BD440(&valid, &input, hull, usedPoints, &planes, &faces, tolerance);
    u8 ok = r->m_bool;
    hkGeom_denormalizePoints_001B7D80(usedPoints, &usedExtent, &usedCenter);
    hkGeom_denormalizePoints_001B7D80(&input, &inputExtent, &inputCenter);
    result->m_bool = ok;
    hkArray_free(input);
    hkArray_free(planes);
    hkArray_free(faces);
    return result;
}
