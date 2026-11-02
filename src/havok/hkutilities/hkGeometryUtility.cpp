// hkGeometryUtility.cpp - Havok library: createConvexGeometry and the convex hull
// builder's driver, sorts and point helpers (0x001B7100-0x001BD83F, except the
// merge in hkGeomConvexHullMerge.cpp and the plane equations / verification in
// hkGeomConvexHullPlanes.cpp). See hkGeometryUtility.h.
#include "havok/hkutilities/hkGeometryUtility.h"

// ---- test fixtures --------------------------------------------------------------
// The memory manager (pool vftable 0x002B045C; its slots are stubbed calls).
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "hull": a hull at 0x4F000100 (edges in place at 0x4F000110, or at 0x4D800000
// when not in place); the tests poke its point array (+0).
// PON_FIXTURE hull: poke=0x4F000104:{0x4F000110|0x4F000110|0x4D800000}
// PON_FIXTURE hull: poke=0x4F000108:{0|1|5} poke=0x4F00010C:{0x80000080|0x80000000|1|0x80000002|0x80000003|4|5}

// ---- the hull's constructors ------------------------------------------------------
// hkArray<hkGeomEdge>::pushBack of a local edge. MSVC copies all 8 bytes of the
// local, m_info included, which the constructors never assign: the barrier
// makes clang copy the local's memory too (instead of skipping the unassigned
// half word), so both builds store what the stack slot holds.
static inline void hkGeomEdgeArray_pushBack(hkArray<hkGeomEdge>& a, hkGeomEdge& e) {
    __asm__("" : "+m"(e));
    if (a.m_size == (a.m_capacityAndFlags & 0x7FFFFFFF))
        hkArrayUtil::reserveMore(&a, sizeof(hkGeomEdge));
    a.m_data[a.m_size] = e;
    a.m_size++;
}

// The edges in place, then hkArray::setSize(0) (its reallocation test cannot
// pass: the capacity is masked first): dead=0x001BD023-0x001BD038.
// PON_TEST: conv=thiscall ret=ptr dead=0x001BD023-0x001BD038
PON_FUNC(0x001BCFE0) hkGeomHull::hkGeomHull() {
    m_vertexBase = 0;
    m_edges.m_data = m_edges.m_storage;
    m_edges.m_size = 0;
    m_edges.m_capacityAndFlags = (s32)0x80000080;
    hkArray_setSizeZero(m_edges);
}

// The edges' m_info words are stale stack in the original (a local edge copied
// as 8 bytes); the tests leave those stack words zero in both builds.
// PON_TEST: conv=thiscall args={0|3|0x1234|0xFFFF} ret=void use=hull use=mem
PON_FUNC(0x001BCAE0) void hkGeomHull::setPoint(int a) {
    m_edges.m_size = 0;
    hkGeomEdge e;
    e.m_vertex = (u16)a;
    e.m_twin = 0;
    e.m_next = 0;
    hkGeomEdgeArray_pushBack(m_edges, e);
}

// PON_TEST: conv=thiscall args={0|3|0x1234},{1|7|0xFFFF} ret=void use=hull use=mem
PON_FUNC(0x001BCB40) void hkGeomHull::setSegment(int a, int b) {
    m_edges.m_size = 0;
    hkGeomEdge e0;
    e0.m_vertex = (u16)a;
    e0.m_twin = 1;
    e0.m_next = 1;
    hkGeomEdge e1;
    e1.m_vertex = (u16)b;
    e1.m_twin = 0;
    e1.m_next = 0;
    hkGeomEdgeArray_pushBack(m_edges, e0);
    hkGeomEdgeArray_pushBack(m_edges, e1);
}

// |v|^2 over four lanes as hkVector4::lengthSquared4 adds the squares
// ((z + x) + (w + y)); over three lanes as dot3 (z + (y + x)).
static inline f32 hkGeomLength4Sq(hkQuadReal m) {
    hkQuadReal t = __builtin_shufflevector(m, m, 2, 3, 0, 1) + m;
    hkQuadReal u = t + __builtin_shufflevector(t, t, 1, 0, 3, 2);
    return u[0];
}
static inline f32 hkGeomLength3Sq(hkQuadReal m) {
    return m[2] + (m[1] + m[0]);
}
// a x b as Havok's cross product computes it (a.yzx * b.zxy - a.zxy * b.yzx,
// the w lane included).
static inline hkQuadReal hkGeomCross(hkQuadReal a, hkQuadReal b) {
    hkQuadReal ayzx = __builtin_shufflevector(a, a, 1, 2, 0, 3);
    hkQuadReal azxy = __builtin_shufflevector(a, a, 2, 0, 1, 3);
    hkQuadReal byzx = __builtin_shufflevector(b, b, 1, 2, 0, 3);
    hkQuadReal bzxy = __builtin_shufflevector(b, b, 2, 0, 1, 3);
    return ayzx * bzxy - azxy * byzx;
}
// 1 / sqrt(x): rsqrtss and one Newton step, (0.5 r) (3 - (x r) r).
static inline f32 hkGeomInvSqrt(f32 x) {
    f32 r = __builtin_ia32_rsqrtss((hkQuadReal){x, 0.0f, 0.0f, 0.0f})[0];
    return (0.5f * r) * (3.0f - (x * r) * r);
}

// The hull of a triangle: six half edges (two faces), unless the unit
// directions of a->b and b->c are within 1e-6 (squared) of each other; then
// the segment of the longest side (four-lane lengths; none when one is NaN).
// "tri": six sets of a, b, c (the hull's points: 0x4D000000 + 0x40 k), all at
// z = 0.5: a triangle; collinear points whose w lanes make side ab, bc or ca the
// longest (four-lane lengths); NaN w lanes (no longest side); a triangle with
// w. The common z keeps e5's stale m_info equal: the original's stack slot
// holds lane 1 of a temporary, (c.z - b.z)^2, zero here as the
// reconstruction's untouched slot.
// PON_FIXTURE tri: poke=0x4F000100:{0x4D000000|0x4D000040|0x4D000080|0x4D0000C0|0x4D000100|0x4D000140}
// PON_FIXTURE tri: poke=0x4D000008:0x3F000000 poke=0x4D000010:0x3F800000 poke=0x4D000018:0x3F000000
// PON_FIXTURE tri: poke=0x4D000024:0x3F800000 poke=0x4D000028:0x3F000000 poke=0x4D000048:0x3F000000
// PON_FIXTURE tri: poke=0x4D000050:0x40000000 poke=0x4D000058:0x3F000000 poke=0x4D00005C:0x40400000
// PON_FIXTURE tri: poke=0x4D000060:0x40400000 poke=0x4D000068:0x3F000000 poke=0x4D000088:0x3F000000
// PON_FIXTURE tri: poke=0x4D000090:0x3F800000 poke=0x4D000098:0x3F000000 poke=0x4D00009C:0x40400000
// PON_FIXTURE tri: poke=0x4D0000A0:0x40400000 poke=0x4D0000A8:0x3F000000 poke=0x4D0000C8:0x3F000000
// PON_FIXTURE tri: poke=0x4D0000D0:0x3F800000 poke=0x4D0000D8:0x3F000000 poke=0x4D0000E0:0x40000000
// PON_FIXTURE tri: poke=0x4D0000E8:0x3F000000 poke=0x4D000108:0x3F000000 poke=0x4D00010C:0x7FC00000
// PON_FIXTURE tri: poke=0x4D000110:0x3F800000 poke=0x4D000118:0x3F000000 poke=0x4D00011C:0x7FC00000
// PON_FIXTURE tri: poke=0x4D000120:0x40000000 poke=0x4D000128:0x3F000000 poke=0x4D000140:0x3F800000
// PON_FIXTURE tri: poke=0x4D000144:0x3F800000 poke=0x4D000148:0x3F000000 poke=0x4D000150:0xBF800000
// PON_FIXTURE tri: poke=0x4D000154:0x40000000 poke=0x4D000158:0x3F000000 poke=0x4D00015C:0x3F800000
// PON_FIXTURE tri: poke=0x4D000160:0x3F000000 poke=0x4D000164:0xBF800000 poke=0x4D000168:0x3F000000
// PON_TEST: conv=thiscall args=0,1,2 ret=void use=hull use=mem use=tri seeds=96
PON_FUNC(0x001BCBF0) void hkGeomHull::setTriangle(int a, int b, int c) {
    hkVector4* v = m_vertexBase;
    m_edges.m_size = 0;
    hkQuadReal pa = v[a].m_quad;
    hkQuadReal pb = v[b].m_quad;
    hkQuadReal d0 = pb - pa;
    hkQuadReal d0sq = d0 * d0;
    f32 len0 = hkGeomLength4Sq(d0sq);
    hkQuadReal pc = v[c].m_quad;
    hkQuadReal d1 = pc - pb;
    hkQuadReal d2 = pa - pc;
    hkQuadReal d1sq = d1 * d1;
    f32 len1 = hkGeomLength4Sq(d1sq);
    f32 len2 = hkGeomLength4Sq(d2 * d2);
    f32 s0 = hkGeomInvSqrt(hkGeomLength3Sq(d0sq));
    f32 s1 = hkGeomInvSqrt(hkGeomLength3Sq(d1sq));
    hkQuadReal n = hkQuadSplat(s1) * d1 - hkQuadSplat(s0) * d0;
    f32 diff = hkGeomLength3Sq(n * n);
    if (diff < 1e-6f) {
        f32 longest = len1 > len2 ? len1 : len2;
        if (len0 > longest)
            longest = len0;
        if (len0 == longest)
            setSegment(a, b);
        else if (len1 == longest)
            setSegment(b, c);
        else if (len2 == longest)
            setSegment(c, a);
        return;
    }
    hkGeomEdge e0;
    e0.m_vertex = (u16)a;
    e0.m_twin = 1;
    e0.m_next = 2;
    hkGeomEdge e1;
    e1.m_vertex = (u16)b;
    e1.m_twin = 0;
    e1.m_next = 5;
    hkGeomEdge e2;
    e2.m_vertex = (u16)b;
    e2.m_twin = 3;
    e2.m_next = 4;
    hkGeomEdge e3;
    e3.m_vertex = (u16)c;
    e3.m_twin = 2;
    e3.m_next = 1;
    hkGeomEdge e4;
    e4.m_vertex = (u16)c;
    e4.m_twin = 5;
    e4.m_next = 0;
    hkGeomEdge e5;
    e5.m_vertex = (u16)a;
    e5.m_twin = 4;
    e5.m_next = 3;
    hkGeomEdgeArray_pushBack(m_edges, e0);
    hkGeomEdgeArray_pushBack(m_edges, e1);
    hkGeomEdgeArray_pushBack(m_edges, e2);
    hkGeomEdgeArray_pushBack(m_edges, e3);
    hkGeomEdgeArray_pushBack(m_edges, e4);
    hkGeomEdgeArray_pushBack(m_edges, e5);
}

// hkInplaceArray's copy assignment: hkArray::operator= (reallocates exactly the
// other's size when the capacity is short, freeing owned storage), the
// elements, then the in-place storage. "edges2": the other array at 0x40000100
// (its elements at 0x4D900000).
// PON_FIXTURE edges2: poke=0x40000100:0x4D900000 poke=0x40000104:{0|3|0x81|2}
// PON_FIXTURE edges2: poke=0x4D900000:0x00010002 poke=0x4D900004:0x00010001 poke=0x4D900008:0x00000003
// PON_FIXTURE edges2: poke=0x4D90000C:0x00000000 poke=0x4D900010:0x00050004 poke=0x4D900014:0x00030002
// PON_TEST: conv=thiscall args=0x40000100 ret=ptr use=mem use=edges2
// PON_TEST: poke=0x4F000100:0x4D800000 poke=0x4F000104:{1|2|0} poke=0x4F000108:{0x80000080|2|0x80000001|0}
PON_FUNC(0x001BA4B0) hkGeomEdgeArray& hkGeomEdgeArray::operator=(const hkGeomEdgeArray& other) {
    int capacity = m_capacityAndFlags & 0x7FFFFFFF;
    if (capacity < other.m_size) {
        if (m_capacityAndFlags >= 0)
            g_hkMemory_0037B1A0->deallocateChunk(m_data, capacity * sizeof(hkGeomEdge), HK_MEMCLASS_ARRAY);
        m_data = (hkGeomEdge*)g_hkMemory_0037B1A0->allocateChunk(other.m_size * sizeof(hkGeomEdge), HK_MEMCLASS_ARRAY);
        m_capacityAndFlags = other.m_size;
    }
    m_size = other.m_size;
    hkGeomEdge* d = m_data;
    const hkGeomEdge* s = other.m_data;
    for (int n = other.m_size; n > 0; n--)
        *d++ = *s++;
    for (int i = 0; i < 128; i++)
        m_storage[i] = other.m_storage[i];
    return *this;
}

// ---- comparisons and sorts --------------------------------------------------------------
// x, y, z lexicographically (NaN compares false).
// PON_TEST: args=ptr,ptr,ptr ret=ptr
// PON_TEST: poke=0x40100100:{0x3F800000|0x40000000|0x7FC00000|0x3F800000} poke=0x40200100:{0x3F800000|0x3F800000|0x3F800000}
// PON_TEST: poke=0x40100104:{0|0x3F800000|0x7FC00000|0} poke=0x40200104:{0|0x3F800000}
// PON_TEST: poke=0x40100108:{0x3F000000|0|0x7FC00000|0x3F800000} poke=0x40200108:{0x3F800000|0x3F000000|0}
PON_FUNC(0x001B75D0) hkBool* hkGeom_lessXyz_001B75D0(hkBool* result, const hkVector4* a, const hkVector4* b) {
    const f32* p = (const f32*)a;
    const f32* q = (const f32*)b;
    if (p[0] < q[0] || (p[0] == q[0] && p[1] < q[1]) || (p[0] == q[0] && p[1] == q[1] && p[2] < q[2]))
        result->m_bool = 1;
    else
        result->m_bool = 0;
    return result;
}

// PON_TEST: args=ptr,ptr,ptr ret=ptr
// PON_TEST: poke=0x40100104:{0x3F800000|0x40000000|0x7FC00000|0xBF800000} poke=0x40200104:{0x40000000|0x3F800000|0}
PON_FUNC(0x001B7670) hkBool* hkGeom_lessAngle_001B7670(hkBool* result, const hkGeomEdgeAngle* a,
                                                       const hkGeomEdgeAngle* b) {
    result->m_bool = a->m_angle < b->m_angle;
    return result;
}

// PON_TEST: args=ptr,ptr,ptr ret=ptr
// PON_TEST: poke=0x40100110:{0x3F800000|0x40000000|0x7FC00000|0xBF800000} poke=0x40200110:{0x40000000|0x3F800000|0}
PON_FUNC(0x001B76A0) hkBool* hkGeom_lessKey_001B76A0(hkBool* result, const hkGeomWrapCandidate* a,
                                                     const hkGeomWrapCandidate* b) {
    result->m_bool = a->m_key < b->m_key;
    return result;
}

// The sorts run their comparison for real. "vec8": eight points at 0x40000100
// with repeated coordinates (some orders vary per seed).
// PON_FIXTURE vec8: poke=0x40000100:{0x3F800000|0x40000000} poke=0x40000104:0 poke=0x40000108:0x3F800000 poke=0x4000010C:0
// PON_FIXTURE vec8: poke=0x40000110:0 poke=0x40000114:{0x3F800000|0} poke=0x40000118:0 poke=0x4000011C:0x3F800000
// PON_FIXTURE vec8: poke=0x40000120:0x3F800000 poke=0x40000124:0 poke=0x40000128:{0|0x3F800000} poke=0x4000012C:0
// PON_FIXTURE vec8: poke=0x40000130:{0xBF800000|0x40400000} poke=0x40000134:0x40000000 poke=0x40000138:0 poke=0x4000013C:0
// PON_FIXTURE vec8: poke=0x40000140:0 poke=0x40000144:0 poke=0x40000148:{0|0xBF000000} poke=0x4000014C:0x40000000
// PON_FIXTURE vec8: poke=0x40000150:{0x3F800000|0} poke=0x40000154:0x3F800000 poke=0x40000158:0x3F800000 poke=0x4000015C:0
// PON_FIXTURE vec8: poke=0x40000160:0x40000000 poke=0x40000164:{0|0x3F800000} poke=0x40000168:0 poke=0x4000016C:0
// PON_FIXTURE vec8: poke=0x40000170:0x3F000000 poke=0x40000174:0x3F000000 poke=0x40000178:0x3F000000 poke=0x4000017C:0
// PON_TEST: args=0x40000100,{0|0|1|2},{7|7|5|6|3},0x001B75D0 ret=void use=vec8 execute=0x001B75D0
PON_FUNC(0x001B76D0) void hkGeom_quickSortVectors_001B76D0(hkVector4* p, int lo, int hi, hkGeomVectorLess less) {
    for (;;) {
        int i = lo;
        int j = hi;
        hkVector4 pivot = p[(lo + hi) >> 1];
        do {
            hkBool r;
            while (*less(&r, &p[i], &pivot))
                i++;
            hkBool r2;
            while (*less(&r2, &pivot, &p[j]))
                j--;
            if (i > j)
                break;
            if (i != j) {
                hkVector4 t = p[j];
                p[j] = p[i];
                p[i] = t;
            }
            j--;
            i++;
        } while (i <= j);
        if (lo < j)
            hkGeom_quickSortVectors_001B76D0(p, lo, j, less);
        if (i >= hi)
            return;
        lo = i;
    }
}

// "cand8": eight candidates of 20 bytes at 0x40000100, keys at +0x10.
// PON_FIXTURE cand8: poke=0x40000100:0x4D000000 poke=0x40000110:{0x3F800000|0x40000000}
// PON_FIXTURE cand8: poke=0x40000114:0x4D000008 poke=0x40000124:{0|0x3F800000}
// PON_FIXTURE cand8: poke=0x40000128:0x4D000010 poke=0x40000138:0x3F800000 poke=0x4000012C:{1|2}
// PON_FIXTURE cand8: poke=0x4000013C:0x4D000018 poke=0x4000014C:{0xBF800000|0x40400000}
// PON_FIXTURE cand8: poke=0x40000150:0x4D000020 poke=0x40000160:0x3F800000 poke=0x40000158:{3|4}
// PON_FIXTURE cand8: poke=0x40000164:0x4D000028 poke=0x40000174:{0|0xBF000000}
// PON_FIXTURE cand8: poke=0x40000178:0x4D000030 poke=0x40000188:{0x40000000|0x3F800000}
// PON_FIXTURE cand8: poke=0x4000018C:0x4D000038 poke=0x4000019C:0x3F000000
// PON_TEST: args=0x40000100,{0|0|1|2},{7|7|5|6|3},0x001B76A0 ret=void use=cand8 execute=0x001B76A0
PON_FUNC(0x001B77F0) void hkGeom_quickSortWrapCandidates_001B77F0(hkGeomWrapCandidate* p, int lo, int hi,
                                                                  hkGeomWrapCandidateLess less) {
    for (;;) {
        int i = lo;
        int j = hi;
        hkGeomWrapCandidate pivot = p[(lo + hi) >> 1];
        do {
            hkBool r;
            while (*less(&r, &p[i], &pivot))
                i++;
            hkBool r2;
            while (*less(&r2, &pivot, &p[j]))
                j--;
            if (i > j)
                break;
            if (i != j) {
                hkGeomWrapCandidate t = p[j];
                p[j] = p[i];
                p[i] = t;
            }
            j--;
            i++;
        } while (i <= j);
        if (lo < j)
            hkGeom_quickSortWrapCandidates_001B77F0(p, lo, j, less);
        if (i >= hi)
            return;
        lo = i;
    }
}

// "ang8": eight edge / angle pairs at 0x40000100.
// PON_FIXTURE ang8: poke=0x40000100:0x4D000000 poke=0x40000104:{0x3F800000|0x40000000}
// PON_FIXTURE ang8: poke=0x40000108:0x4D000008 poke=0x4000010C:{0|0x3F800000}
// PON_FIXTURE ang8: poke=0x40000110:0x4D000010 poke=0x40000114:0x3F800000
// PON_FIXTURE ang8: poke=0x40000118:0x4D000018 poke=0x4000011C:{0xBF800000|0x40400000}
// PON_FIXTURE ang8: poke=0x40000120:0x4D000020 poke=0x40000124:0x3F800000
// PON_FIXTURE ang8: poke=0x40000128:0x4D000028 poke=0x4000012C:{0|0xBF000000}
// PON_FIXTURE ang8: poke=0x40000130:0x4D000030 poke=0x40000134:{0x40000000|0x3F800000}
// PON_FIXTURE ang8: poke=0x40000138:0x4D000038 poke=0x4000013C:0x3F000000
// PON_TEST: args=0x40000100,{0|0|1|2},{7|7|5|6|3},0x001B7670 ret=void use=ang8 execute=0x001B7670
PON_FUNC(0x001B7990) void hkGeom_quickSortEdgeAngles_001B7990(hkGeomEdgeAngle* p, int lo, int hi,
                                                              hkGeomEdgeAngleLess less) {
    for (;;) {
        int i = lo;
        int j = hi;
        hkGeomEdgeAngle pivot = p[(lo + hi) >> 1];
        do {
            hkBool r;
            while (*less(&r, &p[i], &pivot))
                i++;
            hkBool r2;
            while (*less(&r2, &pivot, &p[j]))
                j--;
            if (i > j)
                break;
            if (i != j) {
                hkGeomEdgeAngle t = p[j];
                p[j] = p[i];
                p[i] = t;
            }
            j--;
            i++;
        } while (i <= j);
        if (lo < j)
            hkGeom_quickSortEdgeAngles_001B7990(p, lo, j, less);
        if (i >= hi)
            return;
        lo = i;
    }
}

// ---- point helpers --------------------------------------------------------------------
// Havok's zero vector (.bss; zero in use).
extern const hkVector4 g_hkVectorZero_0037B7C0;
PON_REF(0x0037B7C0, &g_hkVectorZero_0037B7C0);

// out = a - b per lane (x87: rounded once to 53 bits, then to a float).
// PON_TEST: args=ptr,ptr,ptr ret=void
// PON_TEST: poke=0x40200100:{0x3F800000|0x7149F2CA|0xC0200000} poke=0x40100100:{0x0DA24260|0x40400000|0x3F000000}
// PON_TEST: poke=0x40200104:{0x3F800001|0x7FC00000|0} poke=0x40100104:{0x33800001|0x3F800000|0x80000000}
// PON_TEST: poke=0x40200108:{0x4B800001|0xBF800000} poke=0x40100108:{0x3F000001|0x7FC00000|0x3F800000}
// PON_TEST: poke=0x4020010C:{0|0x3F800000} poke=0x4010010C:{0x00400000|0}
PON_FUNC(0x001B7640) void hkGeom_sub4_001B7640(hkVector4* out, const hkVector4* b, const hkVector4* a) {
    const f32* p = (const f32*)a;
    const f32* q = (const f32*)b;
    f32* r = (f32*)out;
    r[0] = (f32)((x87)p[0] - (x87)q[0]);
    r[1] = (f32)((x87)p[1] - (x87)q[1]);
    r[2] = (f32)((x87)p[2] - (x87)q[2]);
    r[3] = (f32)((x87)p[3] - (x87)q[3]);
}

// "pts5": an array at 0x40000100 of up to five points at 0x4D000000 (equal
// coordinates, a NaN in some seeds, a box when all five are used).
// PON_FIXTURE pts5: poke=0x40000100:0x4D000000 poke=0x40000104:{0|1|3|5|5}
// PON_FIXTURE pts5: poke=0x4D000000:{0x3F800000|0xBF800000} poke=0x4D000004:{0|0x40000000} poke=0x4D000008:0x3F800000 poke=0x4D00000C:{0|0x3F800000}
// PON_FIXTURE pts5: poke=0x4D000010:{0xBF800000|0x3F800000} poke=0x4D000014:0x40000000 poke=0x4D000018:{0|0x7FC00000|0xC0000000} poke=0x4D00001C:0
// PON_FIXTURE pts5: poke=0x4D000020:{0x3F000000|0x40400000} poke=0x4D000024:{0xBF000000|0} poke=0x4D000028:{0x3F800000|0x3E800000} poke=0x4D00002C:{0|0xBF800000}
// PON_FIXTURE pts5: poke=0x4D000030:{0x7FC00000|0x3F800000|0} poke=0x4D000034:{0x40000000|0xC0400000} poke=0x4D000038:0x3F800000 poke=0x4D00003C:0
// PON_FIXTURE pts5: poke=0x4D000040:{0x40800000|0xBF800000} poke=0x4D000044:{0|0x3F800000} poke=0x4D000048:{0xC0000000|0x3F800000} poke=0x4D00004C:{0x3F800000|0}

// The box of the points (x87 min / max: a NaN point coordinate replaces the
// bound, a NaN bound is replaced).
// PON_TEST: args=0x40000100,ptr ret=void use=pts5
PON_FUNC(0x001B7AA0) void hkGeom_calcAabb_001B7AA0(const hkArray<hkVector4>* points, hkAabb* aabb) {
    if (points->m_size <= 0)
        return;
    aabb->m_min = points->m_data[0];
    aabb->m_max = points->m_data[0];
    for (int i = 0; i < points->m_size; i++) {
        f32* mn = (f32*)&aabb->m_min;
        f32* mx = (f32*)&aabb->m_max;
        f32 v = ((const f32*)&points->m_data[i])[0];
        mn[0] = mn[0] < v ? mn[0] : v;
        v = ((const f32*)&points->m_data[i])[0];
        mx[0] = mx[0] > v ? mx[0] : v;
        v = ((const f32*)&points->m_data[i])[1];
        mn[1] = mn[1] < v ? mn[1] : v;
        v = ((const f32*)&points->m_data[i])[1];
        mx[1] = mx[1] > v ? mx[1] : v;
        v = ((const f32*)&points->m_data[i])[2];
        mn[2] = mn[2] < v ? mn[2] : v;
        v = ((const f32*)&points->m_data[i])[2];
        mx[2] = mx[2] > v ? mx[2] : v;
    }
}

// center = (min + max) * 0.5 and extent = max - min (four lanes, x87 sums);
// each point: (p - center) scaled per axis by 1 / extent (1 where the extent
// is not above FLT_EPSILON), through a matrix whose first row is the point
// (the other rows from the zero vector) times the scale matrix; w = 0.
// PON_TEST: args=0x40000100,ptr,ptr ret=void use=pts5 execute=0x001B7AA0 execute=0x001B6F10
// PON_TEST: deref=0x001B6F10:ecx:0x30 deref=0x001B6F10:0:0x30
PON_FUNC(0x001B7BA0) void hkGeom_normalizePoints_001B7BA0(hkArray<hkVector4>* points, hkVector4* extent,
                                                         hkVector4* center) {
    hkAabb box;
    hkGeom_calcAabb_001B7AA0(points, &box);
    const f32* mn = (const f32*)&box.m_min;
    const f32* mx = (const f32*)&box.m_max;
    f32* c = (f32*)center;
    f32* e = (f32*)extent;
    c[0] = (f32)((x87)mn[0] + (x87)mx[0]);
    c[1] = (f32)((x87)mn[1] + (x87)mx[1]);
    c[2] = (f32)((x87)mn[2] + (x87)mx[2]);
    c[3] = (f32)((x87)mn[3] + (x87)mx[3]);
    center->m_quad = hkQuadSplat(0.5f) * center->m_quad;
    e[0] = (f32)((x87)mx[0] - (x87)mn[0]);
    e[1] = (f32)((x87)mx[1] - (x87)mn[1]);
    e[2] = (f32)((x87)mx[2] - (x87)mn[2]);
    e[3] = (f32)((x87)mx[3] - (x87)mn[3]);
    x87 iz = 1.0f;
    if (e[2] > 1.1920929e-07f)
        iz = (x87)1.0f / (x87)e[2];
    x87 iy = 1.0f;
    if (e[1] > 1.1920929e-07f)
        iy = (x87)1.0f / (x87)e[1];
    x87 ix = 1.0f;
    if (e[0] > 1.1920929e-07f)
        ix = (x87)1.0f / (x87)e[0];
    hkMatrix3 scale;
    scale.m_col[0].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    scale(0, 0) = (f32)ix;
    scale.m_col[1].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    scale(1, 1) = (f32)iy;
    scale.m_col[2].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    scale(2, 2) = (f32)iz;
    for (int i = 0; i < points->m_size; i++) {
        const f32* p = (const f32*)&points->m_data[i];
        f32 dx = (f32)((x87)p[0] - (x87)c[0]);
        f32 dy = (f32)((x87)p[1] - (x87)c[1]);
        f32 dz = (f32)((x87)p[2] - (x87)c[2]);
        const f32* z = (const f32*)&g_hkVectorZero_0037B7C0;
        hkMatrix3 m;
        m.m_col[0].m_quad = (hkQuadReal){dx, z[0], z[0], 0.0f};
        m.m_col[1].m_quad = (hkQuadReal){dy, z[1], z[1], 0.0f};
        m.m_col[2].m_quad = (hkQuadReal){dz, z[2], z[2], 0.0f};
        m.mul(scale);
        f32* q = (f32*)&points->m_data[i];
        q[0] = m(0, 0);
        q[1] = m(0, 1);
        q[2] = m(0, 2);
        q[3] = 0.0f;
    }
}

// The inverse: each point times diag(extent) (the same row matrix), w = 0,
// plus center (four lanes, SSE).
// PON_TEST: args=0x40000100,0x40100100,0x40200100 ret=void use=pts5 execute=0x001B6F10
// PON_TEST: deref=0x001B6F10:ecx:0x30 deref=0x001B6F10:0:0x30
// PON_TEST: poke=0x40100100:{0x40000000|0x3F800000|0x3E800000} poke=0x40100104:{0x3F800000|0x40400000}
// PON_TEST: poke=0x40100108:{0x3F000000|0x7FC00000|0x41200000} poke=0x4010010C:{0|0x3F800000}
// PON_TEST: poke=0x40200100:{0|0x3F800000|0xBF000000} poke=0x40200104:{0x3E800000|0}
// PON_TEST: poke=0x40200108:{0x40000000|0} poke=0x4020010C:{0|0x3F800000}
PON_FUNC(0x001B7D80) void hkGeom_denormalizePoints_001B7D80(hkArray<hkVector4>* points, const hkVector4* extent,
                                                           const hkVector4* center) {
    const u32* e = (const u32*)extent;
    hkMatrix3 scale;
    scale.m_col[0].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    scale.m_col[1].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    scale.m_col[2].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    ((u32*)&scale.m_col[0])[0] = e[0];
    ((u32*)&scale.m_col[1])[1] = e[1];
    ((u32*)&scale.m_col[2])[2] = e[2];
    for (int i = 0; i < points->m_size; i++) {
        const f32* p = (const f32*)&points->m_data[i];
        const f32* z = (const f32*)&g_hkVectorZero_0037B7C0;
        hkMatrix3 m;
        m.m_col[0].m_quad = (hkQuadReal){p[0], z[0], z[0], 0.0f};
        m.m_col[1].m_quad = (hkQuadReal){p[1], z[1], z[1], 0.0f};
        m.m_col[2].m_quad = (hkQuadReal){p[2], z[2], z[2], 0.0f};
        m.mul(scale);
        f32* q = (f32*)&points->m_data[i];
        q[0] = m(0, 0);
        q[1] = m(0, 1);
        q[2] = m(0, 2);
        q[3] = 0.0f;
        points->m_data[i].m_quad = points->m_data[i].m_quad + center->m_quad;
    }
}

// ---- welding and removing points -------------------------------------------------------------
// "weld": eight points sorted by x at 0x4D000000 (an array at 0x40100100): a
// cluster at the origin (a NaN x in some seeds), points 0.005 apart in x
// (welded only with the larger tolerances), an exact duplicate.
// PON_FIXTURE weld: poke=0x40100100:0x4D000000 poke=0x40100104:{0|1|3|5|6|8|8}
// PON_FIXTURE weld: poke=0x40100108:{8|0x80000008|2|0x80000003|0x80000000}
// PON_FIXTURE weld: poke=0x4D000000:0x00000000 poke=0x4D000004:0x00000000 poke=0x4D000008:0x00000000 poke=0x4D00000C:0x00000000
// PON_FIXTURE weld: poke=0x4D000010:0x3A83126F poke=0x4D000014:0x00000000 poke=0x4D000018:0x00000000 poke=0x4D00001C:0x00000000
// PON_FIXTURE weld: poke=0x4D000020:{0x3B03126F|0x7FC00000} poke=0x4D000024:0x00000000 poke=0x4D000028:0x3A83126F poke=0x4D00002C:0x00000000
// PON_FIXTURE weld: poke=0x4D000030:0x3F000000 poke=0x4D000034:0x00000000 poke=0x4D000038:0x00000000 poke=0x4D00003C:0x00000000
// PON_FIXTURE weld: poke=0x4D000040:0x3F000000 poke=0x4D000044:0x3F800000 poke=0x4D000048:0x00000000 poke=0x4D00004C:{0|0x3F800000}
// PON_FIXTURE weld: poke=0x4D000050:0x3F0147AE poke=0x4D000054:{0|0x3C23D70A} poke=0x4D000058:0x00000000 poke=0x4D00005C:0x00000000
// PON_FIXTURE weld: poke=0x4D000060:0x3F800000 poke=0x4D000064:0x3F800000 poke=0x4D000068:0x3F800000 poke=0x4D00006C:0x00000000
// PON_FIXTURE weld: poke=0x4D000070:0x3F800000 poke=0x4D000074:0x3F800000 poke=0x4D000078:{0x3F800000|0x3F800347} poke=0x4D00007C:0x00000000

// Each point is compared with the kept points before it whose x is not below
// its x - 0.01 (x87); within sqrt(distance2) (three lanes, x87 differences) it
// is dropped together with the points after it that are within the same
// distance of that kept point. *numOut and the size: the points kept.
// PON_TEST: args={0x37A7C5AC|0x3C23D70A|0x3E800000|0x37A7C5AC},0x40100100,ptr ret=void use=weld use=mem
PON_FUNC(0x001B8BE0) void hkGeom_weldSortedPoints_001B8BE0(f32 distance2, hkArray<hkVector4>* points, int* numOut) {
    hkVector4* cur = points->m_data;
    hkVector4* dst = cur;
    hkVector4* scanStart = cur - 1;
    for (int n = points->m_size - 1; n >= 0; n--, cur++) {
        hkVector4* k = scanStart;
        if (k >= points->m_data) {
            const f32* c = (const f32*)cur;
            f32 limit = (f32)((x87)c[0] - (x87)0.01f);
            do {
                const f32* q = (const f32*)k;
                if (q[0] < limit)
                    break;
                hkVector4 d;
                f32* dd = (f32*)&d;
                dd[0] = (f32)((x87)q[0] - (x87)c[0]);
                dd[1] = (f32)((x87)q[1] - (x87)c[1]);
                dd[2] = (f32)((x87)q[2] - (x87)c[2]);
                dd[3] = (f32)((x87)q[3] - (x87)c[3]);
                if (hkGeomLength3Sq(d.m_quad * d.m_quad) < distance2) {
                    // Drop cur and the points after it close to k.
                    for (int j = n - 1; j >= 0; j--) {
                        const f32* nx = (const f32*)(cur + 1);
                        dd[0] = (f32)((x87)q[0] - (x87)nx[0]);
                        dd[1] = (f32)((x87)q[1] - (x87)nx[1]);
                        dd[2] = (f32)((x87)q[2] - (x87)nx[2]);
                        dd[3] = (f32)((x87)q[3] - (x87)nx[3]);
                        if (!(hkGeomLength3Sq(d.m_quad * d.m_quad) < distance2))
                            break;
                        cur++;
                        n--;
                    }
                    goto next;
                }
                k--;
            } while (k >= points->m_data);
        }
        *dst++ = *cur;
        scanStart++;
    next:;
    }
    int count = (int)(dst - points->m_data);
    *numOut = count;
    hkArray_setSize(*points, count);
}

// Keeps the points whose w is 0 (in order).
// PON_TEST: args=0x40000100 ret=void use=mem
// PON_TEST: poke=0x40000100:0x4D000000 poke=0x40000104:{0|1|3|4|5|7|9} poke=0x40000108:{9|0x80000009|2|0x80000000}
// PON_TEST: poke=0x4D00000C:{0|0x3F800000} poke=0x4D00001C:{0x3F800000|0} poke=0x4D00002C:{0|0x80000000|0x7FC00000}
// PON_TEST: poke=0x4D00003C:{0x40000000|0} poke=0x4D00004C:0 poke=0x4D00005C:{0|0x3F800000}
// PON_TEST: poke=0x4D00006C:{0x7FC00000|0} poke=0x4D00007C:{0|0x3F800000} poke=0x4D00008C:{0x3F800000|0}
PON_FUNC(0x001B8F90) void hkGeom_removeMarkedPoints_001B8F90(hkArray<hkVector4>* points) {
    hkVector4* src = points->m_data;
    hkVector4* dst = src;
    for (int i = points->m_size - 1; i >= 0; i--, src++) {
        if (((const f32*)src)[3] == 0.0f)
            *dst++ = *src;
    }
    int count = (int)(dst - points->m_data);
    hkArray_setSize(*points, count);
}

// ---- the hull's results ---------------------------------------------------------------
// "tri6": a hull at 0x40000100 with the six edges setTriangle(1, 3, 4) builds
// (at 0x4D800000; fewer in some seeds), its points at 0x4D000000.
// PON_FIXTURE tri6: poke=0x40000100:0x4D000000 poke=0x40000104:0x4D800000 poke=0x40000108:{6|6|2|0|5}
// PON_FIXTURE tri6: poke=0x4000010C:0x80000080
// PON_FIXTURE tri6: poke=0x4D800000:0x00010001 poke=0x4D800004:0x00000002 poke=0x4D800008:0x00000003 poke=0x4D80000C:0x00000005
// PON_FIXTURE tri6: poke=0x4D800010:0x00030003 poke=0x4D800014:0x00000004 poke=0x4D800018:0x00020004 poke=0x4D80001C:0x00000001
// PON_FIXTURE tri6: poke=0x4D800020:0x00050004 poke=0x4D800024:0x00000000 poke=0x4D800028:0x00040001 poke=0x4D80002C:0x00000003

// One triangle per face, from the face's edge with the smallest index (an
// edge whose next two edges have larger indices): its vertex, then the
// vertices of the next-but-one and next edges.
// PON_TEST: args=0x40000100,0x40100100 ret=void use=tri6 use=mem
// PON_TEST: poke=0x4010010C:0x4D900000 poke=0x40100110:{0|3|1} poke=0x40100114:{0x80000000|8|2|0x80000004|1}
PON_FUNC(0x001BA7B0) void hkGeom_hullToGeometry_001BA7B0(const hkGeomHull* hull, hkGeometry* geometry) {
    const hkGeomEdge* edges = hull->m_edges.m_data;
    for (int i = 0; i < hull->m_edges.m_size; i++) {
        const hkGeomEdge& e = hull->m_edges.m_data[i];
        int n1 = e.m_next;
        if (i < n1) {
            int n2 = edges[n1].m_next;
            if (i < n2) {
                int v1 = edges[n1].m_vertex;
                int v2 = edges[n2].m_vertex;
                hkArray<hkGeometryTriangle>& tris = geometry->m_triangles;
                int n = tris.m_size;
                hkArray_setSize(tris, n + 1);
                hkGeometryTriangle* t = &tris.m_data[n];
                t->m_a = e.m_vertex;
                t->m_b = v2;
                t->m_c = v1;
            }
        }
    }
}

// Keeps the points the hull's edges use (marked w = 2.0 meanwhile), in order,
// renumbers the edges' vertices, then clears w of the used points. The map
// lives in a stack array (hkLocalArray<int>, stubbed: its storage 0x40500100).
// PON_TEST: args=0x40000100,0x40100100 ret=void use=tri6 use=mem out=0x001A8060:ecx@0:0x40500100
// PON_TEST: poke=0x40100100:0x4D000000 poke=0x40100104:{5|8|0|2} poke=0x40100108:{8|0x80000008|0x80000002}
// PON_TEST: poke=0x4D00000C:{0|0x3F800000} poke=0x4D00001C:{0x40000000|0} poke=0x4D00002C:{0|0x3F800000|0x40000000}
// PON_TEST: poke=0x4D00003C:{0x3F800000|0} poke=0x4D00004C:{0|0x40000000} poke=0x4D00005C:{0x40000000|0x3F800000}
// PON_TEST: poke=0x4D00006C:0 poke=0x4D00007C:{0x40000000|0}
PON_FUNC(0x001BA920) void hkGeom_compactVertices_001BA920(hkGeomHull* hull, hkArray<hkVector4>* points) {
    for (int i = 0; i < hull->m_edges.m_size; i++)
        ((u32*)&points->m_data[hull->m_edges.m_data[i].m_vertex])[3] = 0x40000000;
    {
        hkLocalArray<int> remap(points->m_size);
        int k = 0;
        for (int i = 0; i < points->m_size; i++) {
            if (((const u32*)&points->m_data[i])[3] == 0x40000000) {
                points->m_data[k] = points->m_data[i];
                remap.m_data[i] = k;
                k++;
            } else {
                remap.m_data[i] = -1;
            }
        }
        hkArray_setSize(*points, k);
        for (int i = 0; i < hull->m_edges.m_size; i++) {
            hkGeomEdge& e = hull->m_edges.m_data[i];
            e.m_vertex = (u16)remap.m_data[e.m_vertex];
        }
    }
    for (int i = 0; i < hull->m_edges.m_size; i++)
        ((u32*)&points->m_data[hull->m_edges.m_data[i].m_vertex])[3] = 0;
}

// ---- removing redundant vertices ------------------------------------------------------------
// "tetra": a tetrahedron hull at 0x40000100 (twelve half edges at 0x4D800000,
// faces (0 2 1), (0 1 3), (1 2 3), (2 0 3); m_info words stale) over eight
// points: 0-3 the corners (apex 3 at height 1, or 0.01 in the flat set at
// 0x4D000100), 4-6 on the line of edge 0-1 (between, beyond 1, beyond 0), 7
// inside (or on edge 1-2 in the flat set, a duplicate of point 1 in the set at
// 0x4D000200, whose point 6 is inside); points 4 and 7 marked in some seeds.
// PON_FIXTURE tetra: poke=0x40000100:{0x4D000000|0x4D000100|0x4D000200} poke=0x40000104:0x4D800000
// PON_FIXTURE tetra: poke=0x40000108:{12|12|12|2} poke=0x4000010C:0x80000080
// PON_FIXTURE tetra: poke=0x4D000200:0x00000000 poke=0x4D000204:0x00000000 poke=0x4D000208:0x00000000
// PON_FIXTURE tetra: poke=0x4D00020C:0x00000000 poke=0x4D000210:0x3F800000 poke=0x4D000214:0x00000000
// PON_FIXTURE tetra: poke=0x4D000218:0x00000000 poke=0x4D00021C:0x00000000 poke=0x4D000220:0x00000000
// PON_FIXTURE tetra: poke=0x4D000224:0x3F800000 poke=0x4D000228:0x00000000 poke=0x4D00022C:0x00000000
// PON_FIXTURE tetra: poke=0x4D000230:0x3E99999A poke=0x4D000234:0x3E99999A poke=0x4D000238:0x3F800000
// PON_FIXTURE tetra: poke=0x4D00023C:0x00000000 poke=0x4D000240:0x3F000000 poke=0x4D000244:0x00000000
// PON_FIXTURE tetra: poke=0x4D000248:0x00000000 poke=0x4D00024C:0x00000000 poke=0x4D000250:0x3FC00000
// PON_FIXTURE tetra: poke=0x4D000254:0x00000000 poke=0x4D000258:0x00000000 poke=0x4D00025C:0x00000000
// PON_FIXTURE tetra: poke=0x4D000260:0x3E4CCCCD poke=0x4D000264:0x3E4CCCCD poke=0x4D000268:0x3E4CCCCD
// PON_FIXTURE tetra: poke=0x4D00026C:0x00000000 poke=0x4D000270:0x3F800000 poke=0x4D000274:0x00000000
// PON_FIXTURE tetra: poke=0x4D000278:0x00000000 poke=0x4D00027C:0x00000000
// PON_FIXTURE tetra: poke=0x4D800000:0x00090000 poke=0x4D800004:0x5A5A0001 poke=0x4D800008:0x00060002
// PON_FIXTURE tetra: poke=0x4D80000C:0x5A5A0002 poke=0x4D800010:0x00030001 poke=0x4D800014:0x5A5A0000
// PON_FIXTURE tetra: poke=0x4D800018:0x00020000 poke=0x4D80001C:0x5A5A0004 poke=0x4D800020:0x00080001
// PON_FIXTURE tetra: poke=0x4D800024:0x5A5A0005 poke=0x4D800028:0x000A0003 poke=0x4D80002C:0x5A5A0003
// PON_FIXTURE tetra: poke=0x4D800030:0x00010001 poke=0x4D800034:0x5A5A0007 poke=0x4D800038:0x000B0002
// PON_FIXTURE tetra: poke=0x4D80003C:0x5A5A0008 poke=0x4D800040:0x00040003 poke=0x4D800044:0x5A5A0006
// PON_FIXTURE tetra: poke=0x4D800048:0x00000002 poke=0x4D80004C:0x5A5A000A poke=0x4D800050:0x00050000
// PON_FIXTURE tetra: poke=0x4D800054:0x5A5A000B poke=0x4D800058:0x00070003 poke=0x4D80005C:0x5A5A0009
// PON_FIXTURE tetra: poke=0x4D000000:0x00000000 poke=0x4D000004:0x00000000 poke=0x4D000008:0x00000000
// PON_FIXTURE tetra: poke=0x4D00000C:0x00000000 poke=0x4D000010:0x3F800000 poke=0x4D000014:0x00000000
// PON_FIXTURE tetra: poke=0x4D000018:0x00000000 poke=0x4D00001C:0x00000000 poke=0x4D000020:0x00000000
// PON_FIXTURE tetra: poke=0x4D000024:0x3F800000 poke=0x4D000028:0x00000000 poke=0x4D00002C:0x00000000
// PON_FIXTURE tetra: poke=0x4D000030:0x3E99999A poke=0x4D000034:0x3E99999A poke=0x4D000038:0x3F800000
// PON_FIXTURE tetra: poke=0x4D00003C:0x00000000 poke=0x4D000040:0x3F000000 poke=0x4D000044:0x00000000
// PON_FIXTURE tetra: poke=0x4D000048:0x00000000 poke=0x4D00004C:{0|0x3F800000|0} poke=0x4D000050:0x3FC00000
// PON_FIXTURE tetra: poke=0x4D000054:0x00000000 poke=0x4D000058:0x00000000 poke=0x4D00005C:0x00000000
// PON_FIXTURE tetra: poke=0x4D000060:0xBF000000 poke=0x4D000064:0x00000000 poke=0x4D000068:0x00000000
// PON_FIXTURE tetra: poke=0x4D00006C:0x00000000 poke=0x4D000070:0x3E4CCCCD poke=0x4D000074:0x3E4CCCCD
// PON_FIXTURE tetra: poke=0x4D000078:0x3E4CCCCD poke=0x4D00007C:{0|0x3F800000} poke=0x4D000100:0x00000000
// PON_FIXTURE tetra: poke=0x4D000104:0x00000000 poke=0x4D000108:0x00000000 poke=0x4D00010C:0x00000000
// PON_FIXTURE tetra: poke=0x4D000110:0x3F800000 poke=0x4D000114:0x00000000 poke=0x4D000118:0x00000000
// PON_FIXTURE tetra: poke=0x4D00011C:0x00000000 poke=0x4D000120:0x00000000 poke=0x4D000124:0x3F800000
// PON_FIXTURE tetra: poke=0x4D000128:0x00000000 poke=0x4D00012C:0x00000000 poke=0x4D000130:0x3E99999A
// PON_FIXTURE tetra: poke=0x4D000134:0x3E99999A poke=0x4D000138:0x3C23D70A poke=0x4D00013C:0x00000000
// PON_FIXTURE tetra: poke=0x4D000140:0x3F000000 poke=0x4D000144:0x00000000 poke=0x4D000148:0x00000000
// PON_FIXTURE tetra: poke=0x4D00014C:{0|0x3F800000|0} poke=0x4D000150:0x3FC00000 poke=0x4D000154:0x00000000
// PON_FIXTURE tetra: poke=0x4D000158:0x00000000 poke=0x4D00015C:0x00000000 poke=0x4D000160:0xBF000000
// PON_FIXTURE tetra: poke=0x4D000164:0x00000000 poke=0x4D000168:0x00000000 poke=0x4D00016C:0x00000000
// PON_FIXTURE tetra: poke=0x4D000170:0x3F000000 poke=0x4D000174:0x3F000000 poke=0x4D000178:0x00000000
// PON_FIXTURE tetra: poke=0x4D00017C:{0|0x3F800000}

// Two passes when the tolerances ask for it (*changed: a point was marked w = 1):
// - per edge pair (a, b) whose points are in use: the points of [lo, hi] in use
//   on the line ab (|(b - a) x (p - a)|^2 below m_08) are ordered by
//   (b - a).(p - a); all but the two extreme ones are marked;
// - per point v of [lo, hi] in use (more than three points, more than two
//   edges): the unit normals of the faces around v (walking the half edges);
//   when their sum's length^2 exceeds m_0C and every normal's dot product with
//   the sum's direction is at least 1 - m_0C, v is marked.
// The arrays' reallocations are stubbed (the out= rows give them storage).
// PON_TEST: args=0x40000100,{0|0|0|1|3},{7|7|7|6|5},0x40300100,0x40400100 ret=void use=tetra use=mem
// PON_TEST: poke=0x40300100:{1|1|1|0} poke=0x40300108:{0x368637BD|0x3A83126F} poke=0x4030010C:{0x358637BD|0x3DCCCCCD|0x41200000}
// PON_TEST: out=0x00184D90:0@0:0x4DB00000 out=0x00184D90:0@8:{8|0x80000008|1|2|0x80000002}
// PON_TEST: out=0x00184D20:0@0:0x4DA00000 out=0x00184D20:0@8:{16|0x80000010} seeds=96
PON_FUNC(0x001B93A0) void hkGeom_removeRedundantVertices_001B93A0(hkGeomHull* hull, int lo, int hi,
                                                                 const hkGeomConvexHullTolerances* tol,
                                                                 hkBool* changed) {
    changed->m_bool = 0;
    if (!tol->m_removeRedundantVertices.m_bool)
        return;
    hkGeomEdge* edges = hull->m_edges.m_data;
    hkVector4* verts = hull->m_vertexBase;
    for (int i = 0; i < hull->m_edges.m_size; i++)
        hull->m_edges.m_data[i].m_info = 0;
    // Points on the hull's edges.
    for (int i = 0; i < hull->m_edges.m_size; i++) {
        hkGeomEdge& e = hull->m_edges.m_data[i];
        if (e.m_info == 1)
            continue;
        int t = e.m_twin;
        e.m_info = 1;
        edges[t].m_info = 1;
        int a = e.m_vertex;
        int b = edges[t].m_vertex;
        const f32* pa = (const f32*)&verts[a];
        const f32* pb = (const f32*)&verts[b];
        hkVector4 d;
        f32* dd = (f32*)&d;
        dd[0] = (f32)((x87)pb[0] - (x87)pa[0]);
        dd[1] = (f32)((x87)pb[1] - (x87)pa[1]);
        dd[2] = (f32)((x87)pb[2] - (x87)pa[2]);
        dd[3] = (f32)((x87)pb[3] - (x87)pa[3]);
        hkArray<int> between;
        between.m_data = 0;
        between.m_size = 0;
        between.m_capacityAndFlags = (s32)0x80000000;
        int first = a;
        int last = b;
        f32 maxProj = hkGeomLength3Sq(d.m_quad * d.m_quad);
        f32 minProj = 1e-6f;
        if (b != a && pa[3] == 0.0f && pb[3] == 0.0f) {
            for (int k = lo; k < hi + 1; k++) {
                if (a == k || b == k)
                    continue;
                const f32* pk = (const f32*)&verts[k];
                if (!(pk[3] == 0.0f))
                    continue;
                hkVector4 v;
                f32* vv = (f32*)&v;
                vv[0] = (f32)((x87)pk[0] - (x87)pa[0]);
                vv[1] = (f32)((x87)pk[1] - (x87)pa[1]);
                vv[2] = (f32)((x87)pk[2] - (x87)pa[2]);
                vv[3] = (f32)((x87)pk[3] - (x87)pa[3]);
                f32 proj = hkGeomLength3Sq(d.m_quad * v.m_quad);
                hkQuadReal c = hkGeomCross(d.m_quad, v.m_quad);
                f32 dist2 = hkGeomLength3Sq(c * c);
                if (!(dist2 < tol->m_08))
                    continue;
                if (proj < minProj) {
                    hkArray_pushBack(between, first);
                    first = k;
                    minProj = proj;
                } else if (proj > maxProj) {
                    hkArray_pushBack(between, last);
                    last = k;
                    maxProj = proj;
                } else {
                    hkArray_pushBack(between, k);
                }
            }
        }
        for (int j = 0; j < between.m_size; j++) {
            int m = between.m_data[j];
            if (m != first && m != last) {
                ((u32*)&verts[m])[3] = 0x3F800000;
                changed->m_bool = 1;
            }
        }
        hkArray_free(between);
    }
    for (int i = 0; i < hull->m_edges.m_size; i++)
        hull->m_edges.m_data[i].m_info = 0;
    // Points whose faces are coplanar.
    if (hi - lo <= 2 || hull->m_edges.m_size <= 2)
        return;
    for (int v = lo; v < hi + 1; v++) {
        if (!(((const f32*)&verts[v])[3] == 0.0f))
            continue;
        hkArray<hkVector4> normals;
        normals.m_data = 0;
        normals.m_size = 0;
        normals.m_capacityAndFlags = (s32)0x80000000;
        for (int i = 0; i < hull->m_edges.m_size; i++) {
            if (hull->m_edges.m_data[i].m_info == 1)
                continue;
            if (hull->m_edges.m_data[i].m_vertex != v)
                continue;
            hull->m_edges.m_data[i].m_info = 1;
            const hkGeomEdge* start = &edges[hull->m_edges.m_data[i].m_twin];
            const hkGeomEdge* cur = start;
            do {
                edges[cur->m_next].m_info = 1;
                const hkGeomEdge* n = &edges[cur->m_next];
                const f32* p0 = (const f32*)&verts[cur->m_vertex];
                const f32* p1 = (const f32*)&verts[n->m_vertex];
                const f32* p2 = (const f32*)&verts[edges[n->m_next].m_vertex];
                hkVector4 a;
                f32* aa = (f32*)&a;
                aa[0] = (f32)((x87)p0[0] - (x87)p1[0]);
                aa[1] = (f32)((x87)p0[1] - (x87)p1[1]);
                aa[2] = (f32)((x87)p0[2] - (x87)p1[2]);
                aa[3] = (f32)((x87)p0[3] - (x87)p1[3]);
                hkVector4 b;
                f32* bb = (f32*)&b;
                bb[0] = (f32)((x87)p2[0] - (x87)p1[0]);
                bb[1] = (f32)((x87)p2[1] - (x87)p1[1]);
                bb[2] = (f32)((x87)p2[2] - (x87)p1[2]);
                bb[3] = (f32)((x87)p2[3] - (x87)p1[3]);
                int ni = normals.m_size;
                hkArray_setSize(normals, ni + 1);
                hkQuadReal c = hkGeomCross(a.m_quad, b.m_quad);
                f32 s = hkGeomInvSqrt(hkGeomLength3Sq(c * c));
                normals.m_data[ni].m_quad = hkQuadSplat(s) * c;
                cur = &edges[edges[cur->m_next].m_twin];
            } while (cur != start);
        }
        if (normals.m_size > 0) {
            hkQuadReal sum = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
            for (int j = 0; j < normals.m_size; j++)
                sum = sum + normals.m_data[j].m_quad;
            f32 len2 = hkGeomLength3Sq(sum * sum);
            if (len2 > tol->m_0C) {
                hkQuadReal dir = hkQuadSplat(hkGeomInvSqrt(len2)) * sum;
                bool coplanar = true;
                if (normals.m_size > 0) {
                    f32 limit = (f32)((x87)1.0f - (x87)tol->m_0C);
                    for (int j = 0; j < normals.m_size; j++) {
                        if (hkGeomLength3Sq(normals.m_data[j].m_quad * dir) < limit) {
                            coplanar = false;
                            break;
                        }
                    }
                }
                if (coplanar) {
                    ((u32*)&verts[v])[3] = 0x3F800000;
                    changed->m_bool = 1;
                }
            }
        }
        hkArray_free(normals);
    }
}

// ---- building the hull ------------------------------------------------------------------
// "cube": an array at 0x40100100 of eight points in lexicographic order (the
// corners of the unit cube, except that point 3 continues the line of points 0
// and 1: (0, 0, 2)) in three sets: w lanes varying per seed (0x4D000000), the
// last four unused (0x4D000100), the first four unused (0x4D000200).
// PON_FIXTURE cube: poke=0x40100100:{0x4D000000|0x4D000000|0x4D000100|0x4D000200} poke=0x40100104:8
// PON_FIXTURE cube: poke=0x40100108:0x80000008
// PON_FIXTURE cube: poke=0x4D000000:0x00000000 poke=0x4D000004:0x00000000 poke=0x4D000008:0x00000000
// PON_FIXTURE cube: poke=0x4D00000C:{0|0|0x3F800000} poke=0x4D000010:0x00000000 poke=0x4D000014:0x00000000
// PON_FIXTURE cube: poke=0x4D000018:0x3F800000 poke=0x4D00001C:{0|0x3F800000|0} poke=0x4D000020:0x00000000
// PON_FIXTURE cube: poke=0x4D000024:0x3F800000 poke=0x4D000028:0x00000000 poke=0x4D00002C:0x00000000
// PON_FIXTURE cube: poke=0x4D000030:0x00000000 poke=0x4D000034:0x00000000 poke=0x4D000038:0x40000000
// PON_FIXTURE cube: poke=0x4D00003C:{0|0x7FC00000} poke=0x4D000040:0x3F800000 poke=0x4D000044:0x00000000
// PON_FIXTURE cube: poke=0x4D000048:0x00000000 poke=0x4D00004C:{0|0x3F800000} poke=0x4D000050:0x3F800000
// PON_FIXTURE cube: poke=0x4D000054:0x00000000 poke=0x4D000058:0x3F800000 poke=0x4D00005C:{0|0|0x40000000}
// PON_FIXTURE cube: poke=0x4D000060:0x3F800000 poke=0x4D000064:0x3F800000 poke=0x4D000068:0x00000000
// PON_FIXTURE cube: poke=0x4D00006C:0x00000000 poke=0x4D000070:0x3F800000 poke=0x4D000074:0x3F800000
// PON_FIXTURE cube: poke=0x4D000078:0x3F800000 poke=0x4D00007C:{0x3F800000|0} poke=0x4D000100:0x00000000
// PON_FIXTURE cube: poke=0x4D000104:0x00000000 poke=0x4D000108:0x00000000 poke=0x4D00010C:0x00000000
// PON_FIXTURE cube: poke=0x4D000110:0x00000000 poke=0x4D000114:0x00000000 poke=0x4D000118:0x3F800000
// PON_FIXTURE cube: poke=0x4D00011C:0x00000000 poke=0x4D000120:0x00000000 poke=0x4D000124:0x3F800000
// PON_FIXTURE cube: poke=0x4D000128:0x00000000 poke=0x4D00012C:0x00000000 poke=0x4D000130:0x00000000
// PON_FIXTURE cube: poke=0x4D000134:0x00000000 poke=0x4D000138:0x40000000 poke=0x4D00013C:0x00000000
// PON_FIXTURE cube: poke=0x4D000140:0x3F800000 poke=0x4D000144:0x00000000 poke=0x4D000148:0x00000000
// PON_FIXTURE cube: poke=0x4D00014C:0x3F800000 poke=0x4D000150:0x3F800000 poke=0x4D000154:0x00000000
// PON_FIXTURE cube: poke=0x4D000158:0x3F800000 poke=0x4D00015C:0x3F800000 poke=0x4D000160:0x3F800000
// PON_FIXTURE cube: poke=0x4D000164:0x3F800000 poke=0x4D000168:0x00000000 poke=0x4D00016C:0x3F800000
// PON_FIXTURE cube: poke=0x4D000170:0x3F800000 poke=0x4D000174:0x3F800000 poke=0x4D000178:0x3F800000
// PON_FIXTURE cube: poke=0x4D00017C:0x3F800000 poke=0x4D000200:0x00000000 poke=0x4D000204:0x00000000
// PON_FIXTURE cube: poke=0x4D000208:0x00000000 poke=0x4D00020C:0x3F800000 poke=0x4D000210:0x00000000
// PON_FIXTURE cube: poke=0x4D000214:0x00000000 poke=0x4D000218:0x3F800000 poke=0x4D00021C:0x3F800000
// PON_FIXTURE cube: poke=0x4D000220:0x00000000 poke=0x4D000224:0x3F800000 poke=0x4D000228:0x00000000
// PON_FIXTURE cube: poke=0x4D00022C:{0|0x3F800000} poke=0x4D000230:0x00000000 poke=0x4D000234:0x00000000
// PON_FIXTURE cube: poke=0x4D000238:0x40000000 poke=0x4D00023C:0x3F800000 poke=0x4D000240:0x3F800000
// PON_FIXTURE cube: poke=0x4D000244:0x00000000 poke=0x4D000248:0x00000000 poke=0x4D00024C:0x00000000
// PON_FIXTURE cube: poke=0x4D000250:0x3F800000 poke=0x4D000254:0x00000000 poke=0x4D000258:0x3F800000
// PON_FIXTURE cube: poke=0x4D00025C:0x00000000 poke=0x4D000260:0x3F800000 poke=0x4D000264:0x3F800000
// PON_FIXTURE cube: poke=0x4D000268:0x00000000 poke=0x4D00026C:0x00000000 poke=0x4D000270:0x3F800000
// PON_FIXTURE cube: poke=0x4D000274:0x3F800000 poke=0x4D000278:0x3F800000 poke=0x4D00027C:0x00000000

// Points [lo, hi] in use: up to three make a point, segment or triangle hull
// (at most three indices are pushed into the three in place: the
// reallocation 0x001BC79A-0x001BC7B1 and so the storage's release
// 0x001BC81F-0x001BC834 are dead); more are split at the middle
// index, both halves built (each rebuilt while 0x001B93A0 removes points),
// both checked against the whole range, all repeated while that removes
// points; then merged (or the non-empty half copied; the left half's edges
// when nothing came out). The recursion runs in both builds, as do the hulls'
// constructor and the removal pass (its callees stubbed). The leaf hulls are
// stubbed with fixed edges: segment 0-1 or 2-3, triangle 0 1 2 (the real ones
// copy a stale m_info half word, different stack in each build); some get
// owned storage. The
// merge is stubbed (it leaves 0 or 9 edges).
// PON_TEST: args=0x40000100,0x40100100,{0|0|0|1|3|5},{7|7|7|6|4|2},0x40400100 ret=void use=cube use=mem
// PON_TEST: poke=0x40000100:{1|1|0} poke=0x40000108:0x368637BD poke=0x4000010C:{0x358637BD|0x3DCCCCCD}
// PON_TEST: poke=0x40400104:0x4D800000 poke=0x40400108:{0|3} poke=0x4040010C:{0x80000080|8|2|0x80000003}
// PON_TEST: execute=0x001BCFE0 shallow=0x001B93A0 out=0x001BB940:3@8:{0|9} dead=0x001BC79A-0x001BC7B1 dead=0x001BC81F-0x001BC834 seeds=128
// PON_TEST: out=0x001BCAE0:ecx@8:1 out=0x001BCAE0:ecx@0x10:0 out=0x001BCAE0:ecx@0x14:0
// PON_TEST: out=0x001BCB40:ecx@8:2 out=0x001BCB40:ecx@0xC:{0x80000080|0x80000080|8}
// PON_TEST: out=0x001BCB40:ecx@0x10:{0x00010000|0x00010002} out=0x001BCB40:ecx@0x14:1
// PON_TEST: out=0x001BCB40:ecx@0x18:{0x00000001|0x00000003} out=0x001BCB40:ecx@0x1C:0
// PON_TEST: out=0x001BCBF0:ecx@8:6 out=0x001BCBF0:ecx@0xC:{0x80000080|8}
// PON_TEST: out=0x001BCBF0:ecx@0x10:0x00010000 out=0x001BCBF0:ecx@0x14:2 out=0x001BCBF0:ecx@0x18:0x00000001
// PON_TEST: out=0x001BCBF0:ecx@0x1C:5 out=0x001BCBF0:ecx@0x20:0x00030001 out=0x001BCBF0:ecx@0x24:4
// PON_TEST: out=0x001BCBF0:ecx@0x28:0x00020002 out=0x001BCBF0:ecx@0x2C:1 out=0x001BCBF0:ecx@0x30:0x00050002
// PON_TEST: out=0x001BCBF0:ecx@0x34:0 out=0x001BCBF0:ecx@0x38:0x00040000 out=0x001BCBF0:ecx@0x3C:3
PON_FUNC(0x001BC3F0) void hkGeom_buildHullRecursive_001BC3F0(const hkGeomConvexHullTolerances* tol,
                                                            hkArray<hkVector4>* points, int lo, int hi,
                                                            hkGeomHull* hull) {
    int count = 0;
    if (lo < hi + 1) {
        for (int k = lo; k < hi + 1; k++)
            count += ((const f32*)&points->m_data[k])[3] == 0.0f ? 1 : 0;
        if (count > 3) {
            int mid = (lo + hi) / 2;
            hkGeomHull left;
            left.m_vertexBase = points->m_data;
            hkGeomHull right;
            right.m_vertexBase = points->m_data;
            hkBool changed;
            do {
                do {
                    left.m_edges.m_size = 0;
                    hkGeom_buildHullRecursive_001BC3F0(tol, points, lo, mid, &left);
                    hkGeom_removeRedundantVertices_001B93A0(&left, lo, mid, tol, &changed);
                } while (changed.m_bool);
                do {
                    right.m_edges.m_size = 0;
                    hkGeom_buildHullRecursive_001BC3F0(tol, points, mid + 1, hi, &right);
                    hkGeom_removeRedundantVertices_001B93A0(&right, mid + 1, hi, tol, &changed);
                } while (changed.m_bool);
                hkBool changedLeft;
                changedLeft.m_bool = 1;
                hkGeom_removeRedundantVertices_001B93A0(&left, lo, hi, tol, &changedLeft);
                hkBool changedRight;
                changedRight.m_bool = 1;
                hkGeom_removeRedundantVertices_001B93A0(&right, lo, hi, tol, &changedRight);
                changed.m_bool = (changedLeft.m_bool || changedRight.m_bool) ? 1 : 0;
            } while (changed.m_bool);
            if (left.m_edges.m_size == 0) {
                for (int j = 0; j < right.m_edges.m_size; j++)
                    hkArray_pushBack(hull->m_edges, right.m_edges.m_data[j]);
            } else if (right.m_edges.m_size == 0) {
                for (int j = 0; j < left.m_edges.m_size; j++)
                    hkArray_pushBack(hull->m_edges, left.m_edges.m_data[j]);
            } else {
                hkGeom_mergeHulls_001BB940(tol, &left, &right, hull);
            }
            if (hull->m_edges.m_size == 0)
                hull->m_edges = left.m_edges;
            return;
        }
    }
    hull->m_vertexBase = points->m_data;
    hkInplaceArray<int, 3> idx;
    for (int k = lo; k < hi + 1; k++) {
        if (((const f32*)&points->m_data[k])[3] == 0.0f)
            hkArray_pushBack(idx, k);
    }
    switch (count) {
    case 0:
        break;
    case 1:
        hull->setPoint(idx.m_data[0]);
        break;
    case 2:
        hull->setSegment(idx.m_data[0], idx.m_data[1]);
        break;
    default:
        hull->setTriangle(idx.m_data[0], idx.m_data[1], idx.m_data[2]);
        break;
    }
    hkArray_free(idx);
}

// The points are copied into usedPoints, sorted (x, y, z), moved into the unit
// box and welded; the hull is built from all of them (w lanes cleared), unused
// points dropped, 0x001B93A0's pass run over the hull and its marked points
// dropped, until two passes in a row remove nothing; then the points are moved
// back. The callees are stubbed (the pass's flag from out=).
// PON_TEST: args=0x40000100,0x4D000000,{0|1|2|5},0x40300100,0x40400100 ret=void use=mem
// PON_TEST: poke=0x40000104:0x37A7C5AC poke=0x40400100:0x4DC00000 poke=0x40400104:{0|3}
// PON_TEST: poke=0x40400108:{8|0x80000008|0x80000000|2} out=0x001B93A0:4@0:{0|0|1}
// PON_TEST: poke=0x4D000000:0x3F800000 poke=0x4D000014:0x3F800000 poke=0x4D000028:0x3F800000 poke=0x4D00003C:0x3F800000
// PON_TEST: deref=0x001B8BE0:0:4
PON_FUNC(0x001BC850) void hkGeom_buildHull_001BC850(const hkGeomConvexHullTolerances* tol, const hkVector4* points,
                                                   int numPoints, hkGeomHull* hull, hkArray<hkVector4>* usedPoints) {
    usedPoints->m_size = 0;
    for (int n = numPoints; n > 0; n--) {
        if (usedPoints->m_size == (usedPoints->m_capacityAndFlags & 0x7FFFFFFF))
            hkArrayUtil::reserveMore(usedPoints, sizeof(hkVector4));
        hkVector4* d = &usedPoints->m_data[usedPoints->m_size];
        usedPoints->m_size++;
        *d = *points++;
    }
    if (usedPoints->m_size > 1)
        hkGeom_quickSortVectors_001B76D0(usedPoints->m_data, 0, usedPoints->m_size - 1, hkGeom_lessXyz_001B75D0);
    hkVector4 center;
    hkVector4 extent;
    hkGeom_normalizePoints_001B7BA0(usedPoints, &extent, &center);
    int numWelded;
    hkGeom_weldSortedPoints_001B8BE0(tol->m_weldDistance2, usedPoints, &numWelded);
    hkBool changed;
    changed.m_bool = 1;
    bool lastPass = false;
    while (!lastPass || changed.m_bool) {
        bool unchanged = changed.m_bool == 0;
        for (int i = 0; i < usedPoints->m_size; i++)
            ((u32*)&usedPoints->m_data[i])[3] = 0;
        hull->m_edges.m_size = 0;
        hkGeom_buildHullRecursive_001BC3F0(tol, usedPoints, 0, usedPoints->m_size - 1, hull);
        hkGeom_compactVertices_001BA920(hull, usedPoints);
        hkGeom_removeMarkedPoints_001B8F90(usedPoints);
        hkGeom_removeRedundantVertices_001B93A0(hull, 0, usedPoints->m_size - 1, tol, &changed);
        hkGeom_removeMarkedPoints_001B8F90(usedPoints);
        lastPass = unchanged;
    }
    hkGeom_denormalizePoints_001B7D80(usedPoints, &extent, &center);
}

// Attempts with the default tolerances; then with the redundant-vertex pass;
// then m_08 = 2e-7; then also m_30 = 1e-6 (the last result is not checked).
// The verification runs its own body (its callees stubbed; its verdict is the
// byte at 0x40500100, which the stubs of 0x001BD440 / 0x001BD340 return and
// set per call).
// PON_TEST: args=ptr,{0|4|9},ptr,ptr ret=void use=mem shallow=0x001BD610
// PON_TEST: stub=0x001BD440:0x40500100 stub=0x001BD340:0x40500100
// PON_TEST: out=0x001BD440:*0x40500100:{0|0|0|1} out=0x001BD340:*0x40500100:{0|0|0|1}
// PON_TEST: deref=0x001BC850:0:1 deref=0x001BC850:0@4:0x30 deref=0x001BD610:1:1 deref=0x001BD610:1@4:0x30
PON_FUNC(0x001BC990) void hkGeom_buildConvexHull_001BC990(const hkVector4* points, int numPoints, hkGeomHull* hull,
                                                         hkArray<hkVector4>* usedPoints) {
    hkGeomConvexHullTolerances tol;
    tol.m_weldDistance2 = 2e-5f;
    tol.m_08 = 4e-6f;
    tol.m_0C = 1e-6f;
    tol.m_planeWeldDistance2 = 1e-5f;
    tol.m_verifyTolerance = 0.05f;
    tol.m_18 = 1e-6f;
    tol.m_1C = 1e-6f;
    tol.m_20 = 1e-8f;
    tol.m_24 = 1e-6f;
    tol.m_28 = 1e-4f;
    tol.m_2C = 1e-5f;
    tol.m_30 = 2e-5f;
    tol.m_removeRedundantVertices.m_bool = 0;
    hkGeom_buildHull_001BC850(&tol, points, numPoints, hull, usedPoints);
    hkBool ok;
    hkGeom_verifyHull_001BD610(&ok, &tol, points, numPoints, hull, usedPoints);
    if (ok.m_bool)
        return;
    tol.m_removeRedundantVertices.m_bool = 1;
    hkGeom_buildHull_001BC850(&tol, points, numPoints, hull, usedPoints);
    hkBool r;
    ok = *hkGeom_verifyHull_001BD610(&r, &tol, points, numPoints, hull, usedPoints);
    if (ok.m_bool)
        return;
    tol.m_08 = 2e-7f;
    hkGeom_buildHull_001BC850(&tol, points, numPoints, hull, usedPoints);
    ok = *hkGeom_verifyHull_001BD610(&r, &tol, points, numPoints, hull, usedPoints);
    if (ok.m_bool)
        return;
    tol.m_30 = 1e-6f;
    hkGeom_buildHull_001BC850(&tol, points, numPoints, hull, usedPoints);
    hkGeom_verifyHull_001BD610(&r, &tol, points, numPoints, hull, usedPoints);
}

// ---- the entry points -----------------------------------------------------------------
// Vertices already 16-byte vectors (stride 16, aligned) go straight to the
// builder; others are copied (x, y, z; w left as the storage holds it) into a
// temporary array. "strided": five points of stride 12, 16 or 20 at
// 0x4D000000 (0x4D000004: unaligned).
// PON_TEST: args=0x40000100,ptr,ptr ret=void use=mem
// PON_TEST: poke=0x40000100:{0x4D000000|0x4D000000|0x4D000004} poke=0x40000104:{0|1|5|5}
// PON_TEST: poke=0x40000108:{16|12|20|16|-4} out=0x00184D20:0@0:0x4DC00000 out=0x00184D20:0@8:{8|0x80000008|2}
// PON_TEST: poke=0x4D000000:0x3F800000 poke=0x4D000008:0xBF800000 poke=0x4D000010:0x40000000 poke=0x4D000020:0x3F000000
PON_FUNC(0x001B7100) void hkGeometryUtility_buildConvexHull_001B7100(const hkStridedVertices* vertices,
                                                                    hkGeomHull* hull,
                                                                    hkArray<hkVector4>* usedPoints) {
    int striding = vertices->m_striding;
    if (striding == 16 && ((u32)vertices->m_vertices & 0xF) == 0) {
        hkGeom_buildConvexHull_001BC990((const hkVector4*)vertices->m_vertices, vertices->m_numVertices, hull,
                                        usedPoints);
        return;
    }
    hkArray<hkVector4> points;
    points.m_data = 0;
    points.m_size = 0;
    points.m_capacityAndFlags = (s32)0x80000000;
    int step = striding / 4;
    int offset = 0;
    for (int i = 0; i < vertices->m_numVertices; i++) {
        int n = points.m_size;
        hkArray_setSize(points, n + 1);
        u32* d = (u32*)&points.m_data[n];
        d[0] = ((const u32*)vertices->m_vertices)[offset];
        d[1] = ((const u32*)vertices->m_vertices)[offset + 1];
        d[2] = ((const u32*)vertices->m_vertices)[offset + 2];
        offset += step;
    }
    hkGeom_buildConvexHull_001BC990(points.m_data, vertices->m_numVertices, hull, usedPoints);
    hkArray_free(points);
}

// The hull of the vertices into the geometry (its vertices and triangles),
// then the plane equations of its faces (the builder's tolerances, the
// redundant-vertex pass on).
// PON_TEST: args=ptr,ptr,ptr ret=void use=mem execute=0x001BCFE0
// PON_TEST: out=0x001B7100:1@4:0x4DC00000 out=0x001B7100:1@0xC:{0x80000080|0x10}
// PON_TEST: deref=0x001BA870:1:1 deref=0x001BA870:1@4:0x30
PON_FUNC(0x001B7290) void hkGeometryUtility_createConvexGeometry_001B7290(const hkStridedVertices* vertices,
                                                                         hkGeometry* geometry,
                                                                         hkArray<hkVector4>* planes) {
    hkGeomHull hull;
    hkGeometryUtility_buildConvexHull_001B7100(vertices, &hull, &geometry->m_vertices);
    hkGeom_hullToGeometry_001BA7B0(&hull, geometry);
    hkGeomConvexHullTolerances tol;
    tol.m_removeRedundantVertices.m_bool = 1;
    tol.m_weldDistance2 = 2e-5f;
    tol.m_08 = 4e-6f;
    tol.m_0C = 1e-6f;
    tol.m_planeWeldDistance2 = 1e-5f;
    tol.m_verifyTolerance = 0.05f;
    tol.m_18 = 1e-6f;
    tol.m_1C = 1e-6f;
    tol.m_20 = 1e-8f;
    tol.m_24 = 1e-6f;
    tol.m_28 = 1e-4f;
    tol.m_2C = 1e-5f;
    tol.m_30 = 2e-5f;
    hkBool result;
    hkGeom_buildPlaneEquations_001BA870(&result, &tol, &hull, &geometry->m_vertices, planes);
}
