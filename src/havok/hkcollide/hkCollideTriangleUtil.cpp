// hkCollideTriangleUtil.cpp - Havok library (hkcollide): closest points on
// triangles and line segments (0x0019D490-0x0019E34F).
//
// Callers: the convex vertices / triangle code at 0x001A4CB0 (barycentric
// coordinates), the capsule agents (0x00189820 ...: segment-segment), the
// sphere-triangle agents (0x001901B0 ...: point-segment, point-triangle and
// its cache). No strings; file and function names are hypotheses (Havok part 1
// calls 0x0019DFC0 / 0x0019DB40 hkCollideTriangleUtil_closestPointTriangle /
// _setupClosestPointTriangleCache in hkAgentLibB.h).
//
// Float code: vector differences and dot products are SSE (summed (y + x) + z,
// stored as floats); the scalar arithmetic after them is x87 (53-bit precision
// under the game's control word) and rounds only where the original stores a
// float.
#include "havok/hkcollide/hkCollideMathUtil.h"

// ---- test fixtures ----------------------------------------------------------------
// "tri": four points at 0x40000100.. (p, a, b, c) in a plane or not, with
// coincident and collinear choices so that the degenerate branches run.
// PON_FIXTURE tri: poke=0x40000100:{0|0x3F800000|0x3F000000|0xBF800000|0x7FC00000} poke=0x40000104:{0|0x3F800000|0x3E800000}
// PON_FIXTURE tri: poke=0x40000108:{0|0x3F000000|0xBF800000} poke=0x4000010C:{0|0x3F800000}
// PON_FIXTURE tri: poke=0x40100100:{0|0x3F800000|0x40000000|0xBF800000} poke=0x40100104:{0|0|0|0x3F800000} poke=0x40100108:{0|0|0|0x3DCCCCCD}
// PON_FIXTURE tri: poke=0x40200100:{0|0x3F800000|0x40000000|0x3F000000} poke=0x40200104:{0|0|0|0x3F800000} poke=0x40200108:{0|0|0|0x3DCCCCCD}
// PON_FIXTURE tri: poke=0x40300100:{0|0x3F800000|0x40400000|0xBF800000} poke=0x40300104:{0|0|0|0x3F800000|0x40000000} poke=0x40300108:{0|0|0|0x3F8CCCCD}

// p's barycentric coordinates in triangle (a, b, c), written to out[0..2]
// (the weights of a, b, c). A degenerate triangle (det <= 0) is treated as
// its longest edge; a single point gives (0, 0, 0).
// PON_TEST: args=ptr,ptr,ptr,ptr,ptr ret=void use=tri seeds=400
PON_FUNC(0x0019D490) void hkCollideTriangleUtil_calcBarycentricCoordinates(const hkVector4& p, const hkVector4& a,
                                                                          const hkVector4& b, const hkVector4& c,
                                                                          f32* out) {
    hkQuadReal vb = b.m_quad;
    hkQuadReal va = a.m_quad;
    hkQuadReal vc = c.m_quad;
    hkQuadReal ab = va - vb;
    f32 lenAB = hkLengthSq3M(ab);
    hkQuadReal cb = vc - vb;
    f32 lenCB = hkLengthSq3M(cb);
    f32 dot = hkDot3M(cb, ab);
    x87 detx = (x87)lenCB * lenAB - (x87)dot * dot;
    f32 det = (f32)detx;
    if (detx > 0) {
        x87 inv = (x87)1.0f / det;
        hkQuadReal w = vb - p.m_quad;
        f32 s0 = hkDot3M(w, ab);
        f32 s1 = hkDot3M(w, cb);
        x87 u = (x87)s1 * dot - (x87)s0 * lenCB;
        f32 v = (f32)((x87)dot * s0 - (x87)s1 * lenAB);
        out[0] = (f32)(u * inv);
        out[1] = (f32)(((x87)det - u - v) * inv);
        out[2] = (f32)(v * inv);
        return;
    }
    hkQuadReal ac = va - vc;
    f32 lenAC = hkLengthSq3M(ac);
    if (lenAB >= lenCB) {
        if (lenAC >= lenAB) {
            out[1] = 0.0f;
            if (lenAC > 0) {
                x87 t = (x87)hkDot3M(p.m_quad - vc, ac) / lenAC;
                out[0] = (f32)t;
                out[2] = (f32)((x87)1.0f - t);
                return;
            }
            out[0] = 0.0f;
            out[2] = 0.0f;
            return;
        }
        x87 t = (x87)hkDot3M(p.m_quad - vb, ab) / lenAB;
        out[2] = 0.0f;
        out[0] = (f32)t;
        out[1] = (f32)((x87)1.0f - t);
        return;
    }
    if (lenAC >= lenCB) {
        x87 t = (x87)hkDot3M(p.m_quad - vc, ac) / lenAC;
        out[1] = 0.0f;
        out[0] = (f32)t;
        out[2] = (f32)((x87)1.0f - t);
        return;
    }
    x87 t = (x87)hkDot3M(p.m_quad - vb, cb) / lenCB;
    out[0] = 0.0f;
    out[2] = (f32)t;
    out[1] = (f32)((x87)1.0f - t);
}

// 2^-20: segments whose Gram determinant is below this fraction of its terms
// count as parallel (.rdata 0x002AC464).
extern const f32 g_hkSegParallelEps_002AC464;
PON_REF(0x002AC464, &g_hkSegParallelEps_002AC464);

// "seg": two segments (start, direction) at 0x40000100 / 0x40100100 and
// 0x40200100 / 0x40300100: crossing, parallel (equal directions), zero length
// or apart, so that every clamp runs.
// PON_FIXTURE seg: poke=0x40000100:{0|0x3F800000|0xBF800000} poke=0x40000104:{0|0x3F800000} poke=0x40000108:{0|0x3DCCCCCD} poke=0x4000010C:{0|0x3F800000}
// PON_FIXTURE seg: poke=0x40100100:{0x3F800000|0|0x40000000|0x3F8CCCCD} poke=0x40100104:{0|0|0x3F800000} poke=0x40100108:{0|0|0x3E800000} poke=0x4010010C:{0|0x40000000}
// PON_FIXTURE seg: poke=0x40200100:{0|0x3F000000|0x40400000|0xC0000000} poke=0x40200104:{0|0xBF800000|0x3F800000} poke=0x40200108:{0|0x3DCCCCCD} poke=0x4020010C:{0|0x3F800000}
// PON_FIXTURE seg: poke=0x40300100:{0x3F800000|0|0x40000000|0xBF800000} poke=0x40300104:{0|0x3F800000|0x40000000} poke=0x40300108:{0|0|0x3E800000|0x7FC00000} poke=0x4030010C:{0|0x3F800000}

// The closest points of segments A (start, direction) and B. A's parameter t
// comes from the infinite lines (clamped to [0, 1]; parallel lines take 1),
// then B's u = (t (A.B) - B.w) / |B|^2 is clamped and, if it was, t
// recomputed from u.
// PON_TEST: args=ptr,ptr,ptr,ptr,ptr ret=int use=seg seeds=300
PON_FUNC(0x0019D7C0) int hkLineSegmentUtil_closestLineSegLineSeg(const hkVector4& startA, const hkVector4& dirA,
                                                                 const hkVector4& startB, const hkVector4& dirB,
                                                                 hkClosestLineSegLineSegResult& result) {
    hkQuadReal dA = dirA.m_quad;
    hkQuadReal a0 = startA.m_quad;
    hkQuadReal w = startB.m_quad - a0;
    hkQuadReal dB = dirB.m_quad;
    f32 ab = hkDot3M(dA, dB);
    f32 aw = hkDot3M(dA, w);
    f32 bw = hkDot3M(dB, w);
    f32 aa = hkLengthSq3M(dA);
    f32 bb = hkLengthSq3M(dB);
    f32 aabb = (f32)((x87)bb * aa);
    f32 abab = (f32)((x87)ab * ab);
    f32 denom = (f32)__builtin_fabsl((x87)aabb - abab);
    x87 num = (x87)bb * aw - (x87)bw * ab;
    f32 numF = (f32)num;
    x87 t;
    int code;
    if ((x87)denom * denom <= num * denom) {
        t = 1.0f;
        code = 1;
    } else if (numF <= 0) {
        t = 0.0f;
        code = 2;
    } else if (((x87)abab + aabb) * g_hkSegParallelEps_002AC464 < denom) {
        t = (x87)numF / denom;
        code = 0;
    } else {
        t = 1.0f;
        code = 1;
    }

    x87 ux = (x87)ab * t - bw;
    f32 u = (f32)ux;
    if (ux >= bb) {
        u = 1.0f;
        code = 4;
    } else if (u <= 0) {
        u = 0.0f;
        code = 8;
    } else {
        u = (f32)((x87)u / bb);
        goto done;
    }
    {
        // B was clamped: A's parameter again, for B's end.
        x87 s = (x87)ab * u + aw;
        f32 sF = (f32)s;
        if (s <= 0) {
            t = 0.0f;
            code |= 2;
        } else if (sF >= aa) {
            t = 1.0f;
            code |= 1;
        } else {
            t = (x87)sF / aa;
        }
    }
done:
    f32 tF = (f32)t;
    hkQuadReal pA = a0 + hkQuadSplat(tF) * dA;
    result.m_closestPointA.m_quad = pA;
    hkQuadReal pB = startB.m_quad + hkQuadSplat(u) * dirB.m_quad;
    result.m_closestAminusB.m_quad = pA - pB;
    result.m_distanceSquared = hkLengthSq3M(result.m_closestAminusB.m_quad);
    return code;
}

// The point of segment (a, b) closest to p: a (returns 8), b (4) or between (0).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=int use=tri
PON_FUNC(0x0019DA60) int hkLineSegmentUtil_closestPointLineSeg(const hkVector4& p, const hkVector4& a, const hkVector4& b,
                                                              hkVector4& out) {
    hkQuadReal va = a.m_quad;
    hkQuadReal ab = b.m_quad - va;
    f32 t = -hkDot3M(ab, va - p.m_quad);
    f32 len = hkLengthSq3M(ab);
    if (t <= 0) {
        out.m_quad = va;
        return 8;
    }
    if (t >= len) {
        out.m_quad = va + ab;
        return 4;
    }
    f32 s = (f32)((x87)t / len);
    out.m_quad = va + hkQuadSplat(s) * ab;
    return 0;
}

// The cache of triangle vertices[0..2]: |e0|^2 / det, |e1|^2 / det, (e0.e1) /
// det with e0 = v0 - v1, e1 = v2 - v1 and det their Gram determinant
// (unrounded), and 1 / |e0 x e1|.
// PON_TEST: args=0x40100100,ptr ret=void use=tri
PON_FUNC(0x0019DB40) void hkCollideTriangleUtil_setupClosestPointTriangleCache(const hkVector4* vertices,
                                                                             hkClosestPointTriangleCache& cache) {
    hkQuadReal v1 = vertices[1].m_quad;
    hkQuadReal e0 = vertices[0].m_quad - v1;
    hkQuadReal e1 = vertices[2].m_quad - v1;
    f32 l0 = hkLengthSq3M(e0);
    f32 l1 = hkLengthSq3M(e1);
    f32 d = hkDot3M(e1, e0);
    x87 inv = (x87)1.0f / ((x87)l1 * l0 - (x87)d * d);
    f32 n = __builtin_ia32_sqrtss((hkQuadReal){hkLengthSq3M(hkCrossM(e0, e1)), 0.0f, 0.0f, 0.0f})[0];
    cache.m_data[0] = (f32)(l0 * inv);
    cache.m_data[1] = (f32)(l1 * inv);
    cache.m_data[2] = (f32)(d * inv);
    cache.m_data[3] = (f32)((x87)1.0f / n);
}

// The triangle's inverse edge lengths (from rsqrtss, one Newton step), the
// normal's length (sqrtss) and its inverse.
// PON_TEST: args=0x40100100,ptr ret=void use=tri
PON_FUNC(0x0019DC80) void hkCollideTriangleUtil_setupTriangleEdgeCache(const hkVector4* vertices,
                                                                      hkTriangleEdgeCache& cache) {
    hkQuadReal v2 = vertices[2].m_quad;
    hkQuadReal v1 = vertices[1].m_quad;
    hkQuadReal v0 = vertices[0].m_quad;
    hkQuadReal e12 = v2 - v1;
    hkQuadReal e01 = v1 - v0;
    hkQuadReal e20 = v0 - v2;
    cache.m_invEdgeLength[0] = hkInvSqrtNewtonM(hkLengthSq3M(e12));
    cache.m_invEdgeLength[1] = hkInvSqrtNewtonM(hkLengthSq3M(e20));
    cache.m_invEdgeLength[2] = hkInvSqrtNewtonM(hkLengthSq3M(e01));
    f32 n = __builtin_ia32_sqrtss((hkQuadReal){hkLengthSq3M(hkCrossM(e12, e20)), 0.0f, 0.0f, 0.0f})[0];
    cache.m_normalLength = n;
    cache.m_invNormalLength = (f32)((x87)1.0f / n);
}

// "edge": an edge cache at 0x40100100 (inverse lengths, normal) for the
// triangle at 0x40000100.
// PON_FIXTURE edge: poke=0x40100100:{0x3F800000|0x3F3504F3|0x3E800000} poke=0x40100104:{0x3F800000|0x3F3504F3|0x40000000}
// PON_FIXTURE edge: poke=0x40100108:{0x3F800000|0x3F3504F3|0x3DCCCCCD} poke=0x4010010C:{0x3F800000|0x3F000000|0x7FC00000}
// PON_FIXTURE edge: poke=0x40100110:{0x40000000|0x3F800000|0x3FB504F3}
// PON_FIXTURE edge: poke=0x40000100:{0|0x3F800000|0xBF800000} poke=0x40000104:{0|0x3F800000} poke=0x40000108:{0|0x3DCCCCCD}
// PON_FIXTURE edge: poke=0x40000110:{0x3F800000|0x40000000} poke=0x40000114:{0|0x3F000000} poke=0x40000118:{0|0x3E800000}
// PON_FIXTURE edge: poke=0x40000120:{0|0x3F800000} poke=0x40000124:{0x3F800000|0x40400000} poke=0x40000128:{0|0x3F8CCCCD}

// The edge planes: each scaled edge crossed with the scaled normal; the 3x3
// part is transposed, the normal goes into the last column, the last row is
// (-|normal| / |v2 - v1|, 0, 0, 0).
// PON_TEST: args=0x40000100,0x40100100,ptr,ptr ret=void use=edge
PON_FUNC(0x0019DE50) void hkCollideTriangleUtil_setupEdgePlanes(const hkVector4* vertices,
                                                               const hkTriangleEdgeCache& cache, hkVector4* planes,
                                                               hkVector4& normal) {
    hkQuadReal v2 = vertices[2].m_quad;
    hkQuadReal v0 = vertices[0].m_quad;
    hkQuadReal v1 = vertices[1].m_quad;
    hkQuadReal e12 = v2 - v1;
    hkQuadReal e20 = v0 - v2;
    hkQuadReal e01 = v1 - v0;
    hkQuadReal n = hkQuadSplat(cache.m_invNormalLength) * hkCrossM(e12, e20);
    normal.m_quad = n;
    hkQuadReal a = hkQuadSplat(cache.m_invEdgeLength[0]) * e12;
    hkQuadReal b = hkQuadSplat(cache.m_invEdgeLength[1]) * e20;
    hkQuadReal c = hkQuadSplat(cache.m_invEdgeLength[2]) * e01;
    planes[0].m_quad = hkCrossM(a, n);
    planes[1].m_quad = hkCrossM(b, n);
    planes[2].m_quad = hkCrossM(c, n);
    f32* m = (f32*)planes;
    f32 t = m[1];
    m[1] = m[4];
    m[4] = t;
    t = m[2];
    m[2] = m[8];
    m[8] = t;
    t = m[6];
    m[6] = m[9];
    m[9] = t;
    m[3] = normal.m_quad[0];
    m[7] = normal.m_quad[1];
    m[11] = normal.m_quad[2];
    planes[3].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    m[12] = (f32)-((x87)cache.m_normalLength * cache.m_invEdgeLength[0]);
}

// Barycentric slack (.rdata): 0.001 (0x0027F138) and 1.001 (0x002B1808); the
// region table (0x002B17F4: by the sign mask of the three weights, an edge
// (< 0, whose end indices follow at +0x10 / +0x12) or a vertex (0..2, whose
// neighbours follow at +0x0A / +0x08).
extern const f32 g_hkBaryEps_0027F138;
PON_REF(0x0027F138, &g_hkBaryEps_0027F138);
extern const f32 g_hkBaryOneEps_002B1808;
PON_REF(0x002B1808, &g_hkBaryOneEps_002B1808);
extern const s8 g_hkTriangleRegion_002B17F4[];
PON_REF(0x002B17F4, &g_hkTriangleRegion_002B17F4);
// The sign mask (0x80000000 in every lane; .rdata 0x0029F950).
extern const hkQuadReal g_hkSignMaskM_0029F950;
PON_REF(0x0029F950, &g_hkSignMaskM_0029F950);

// "ptri": a point (0x40000100) near the triangle 0x40100100 (inside, beyond an
// edge or a vertex); the cache (0x40200100) of a right triangle with legs 1
// (c = (1, 1, 0) / 1 + rounding choices; 1 / |n| = 1).
// PON_FIXTURE ptri: poke=0x40000100:{0|0x3E800000|0x3F800000|0xBF000000|0x40000000} poke=0x40000104:{0|0x3E800000|0xBF000000|0x40000000}
// PON_FIXTURE ptri: poke=0x40000108:{0|0x3F000000|0xBF000000} poke=0x4000010C:0
// PON_FIXTURE ptri: poke=0x40100100:0x3F800000 poke=0x40100104:0 poke=0x40100108:0 poke=0x4010010C:0
// PON_FIXTURE ptri: poke=0x40100110:0 poke=0x40100114:0 poke=0x40100118:0 poke=0x4010011C:0
// PON_FIXTURE ptri: poke=0x40100120:{0|0x40400000|0xBF800000} poke=0x40100124:0x3F800000 poke=0x40100128:{0|0x3DCCCCCD} poke=0x4010012C:0
// PON_FIXTURE ptri: poke=0x40200100:{0x3F800000|0x3F8CCCCD} poke=0x40200104:{0x3F800000|0x3F7FFFFF} poke=0x40200108:{0|0x3DCCCCCD|0xBF000000} poke=0x4020010C:{0x3F800000|0x3F7D70A4}

// The closest point of the triangle to p from the barycentric weights (with
// 0.001 slack): inside, the plane distance (the normal turned towards p);
// otherwise the nearer of the region's edges (edge points from
// closestPointLineSeg, normalised with rsqrtss / fsqrt).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=int use=ptri seeds=500 shallow=0x0019DA60
PON_FUNC(0x0019DFC0) int hkCollideTriangleUtil_closestPointTriangle(const hkVector4& p, const hkVector4* vertices,
                                                                    const hkClosestPointTriangleCache& cache,
                                                                    hkPointTriangleResult& result) {
    hkQuadReal vp = p.m_quad;
    hkQuadReal v1 = vertices[1].m_quad;
    hkQuadReal e0 = vertices[0].m_quad - v1;
    hkQuadReal w = v1 - vp;
    f32 s0 = hkDot3M(w, e0);
    hkQuadReal e1 = vertices[2].m_quad - v1;
    f32 s1 = hkDot3M(w, e1);
    x87 u = (x87)s1 * cache.m_data[2] - (x87)s0 * cache.m_data[1];
    x87 v = (x87)s0 * cache.m_data[2] - (x87)s1 * cache.m_data[0];
    hkQuadReal weights;
    weights[0] = (f32)(u + g_hkBaryEps_0027F138);
    weights[1] = (f32)(((x87)g_hkBaryOneEps_002B1808 - u) - v);
    weights[2] = (f32)(v + g_hkBaryEps_0027F138);
    weights[3] = 0.001f;
    int mask = hkQuadSignMask((hkQuadReal)(g_hkVectorZero_0037B7C0.m_quad < weights)) & 7;
    if (mask == 7) {
        hkQuadReal n = hkCrossM(e0, e1);
        result.m_normal.m_quad = n;
        n = hkQuadSplat(cache.m_data[3]) * n;
        f32 d = hkDot3M(n, w);
        result.m_normal.m_quad = n;
        result.m_distance = d;
        if (d > 0) {
            result.m_normal.m_quad = (hkQuadReal)((hkQuadInt)n ^ (hkQuadInt)g_hkSignMaskM_0029F950);
            return 0;
        }
        result.m_distance = -d;
        return 0;
    }
    int region = g_hkTriangleRegion_002B17F4[mask];
    if (region < 0) {
        hkVector4 q;
        hkLineSegmentUtil_closestPointLineSeg(p, vertices[g_hkTriangleRegion_002B17F4[0x12 + region]],
                                              vertices[g_hkTriangleRegion_002B17F4[0x10 + region]], q);
        hkQuadReal d = vp - q.m_quad;
        f32 len2 = hkLengthSq3M(d);
        f32 inv = hkInvSqrtNewtonM(len2);
        result.m_distance = len2 * inv;
        result.m_normal.m_quad = hkQuadSplat(inv) * d;
        return 1;
    }
    hkVector4 qa, qb;
    const hkVector4& corner = vertices[region];
    hkLineSegmentUtil_closestPointLineSeg(p, corner, vertices[g_hkTriangleRegion_002B17F4[0x0A + region]], qa);
    hkLineSegmentUtil_closestPointLineSeg(p, vertices[g_hkTriangleRegion_002B17F4[0x08 + region]], corner, qb);
    hkQuadReal da = vp - qa.m_quad;
    hkQuadReal db = vp - qb.m_quad;
    f32 la = hkLengthSq3M(da);
    f32 lb = hkLengthSq3M(db);
    if (la < lb) {
        x87 inv = (x87)1.0f / hkFsqrt(la);
        result.m_distance = (f32)(la * inv);
        result.m_normal.m_quad = hkQuadSplat((f32)inv) * da;
        return 1;
    }
    x87 inv = (x87)1.0f / hkFsqrt(lb);
    result.m_distance = (f32)(lb * inv);
    result.m_normal.m_quad = hkQuadSplat((f32)inv) * db;
    return 1;
}
