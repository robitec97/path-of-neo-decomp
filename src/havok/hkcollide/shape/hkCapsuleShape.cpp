// hkCapsuleShape.cpp - Havok library (hkcollide): the capsule shape
// (0x00185730-0x00186225; vftable 0x002B0A00, type 7 "HK_SHAPE_CAPSULE").
//
// Slots: 0 the deleting destructor 0x00185B50, 1-2 hkSerializable's, 3 the
// class description 0x0019A770, 5 the type 0x001AD630 (both shared), 6 getAabb,
// 7 / 9 hkConvexShape's (0x00199F80 / 0x00199FE0), 8 castRay, 10-12 and 14
// below, 13 the shared vertex-id conversion 0x0019A110, 15 0x001ACCA0. The
// two helpers 0x00185A20 / 0x00185850 are member functions that do not use
// `this`. Names are hypotheses.
//
// Float code: SSE vectors; the scalar steps the original does on the x87
// stack (53-bit precision) are written with x87 and rounded where it stores.
#include "havok/hkcollide/agent/hkAgentLibA.h"

// A ray cast against a shape: from, to; +0x24 the shape-collection filter
// (NULL here; +0x20 is not written for the sub-cast).
struct hkShapeRayCastInput {
    hkShapeRayCastInput() : m_rayShapeCollectionFilter(NULL) {}
    hkVector4 m_from;                         // 0x00
    hkVector4 m_to;                           // 0x10
    u32 m_filterInfo;                         // 0x20
    const void* m_rayShapeCollectionFilter;   // 0x24
};
PON_OFFSET(hkShapeRayCastInput, m_rayShapeCollectionFilter, 0x24);
// The hit: normal, the shape key (-1: this shape), the fraction of the ray.
struct hkShapeRayCastOutput {
    hkVector4 m_normal;   // 0x00
    u32 m_shapeKey;       // 0x10
    f32 m_hitFraction;    // 0x14
};
PON_OFFSET(hkShapeRayCastOutput, m_hitFraction, 0x14);

// The sphere shape (part 3's file): its constructor and castRay are called on a
// local sphere for the caps (config/symbols.d/hkCapsuleShape.tsv).
class hkSphereShape : public hkShape {
public:
    hkSphereShape(f32 radius);   // 0x0019ACA0
    hkBool* castRay(hkBool* result, const hkShapeRayCastInput& input,
                    hkShapeRayCastOutput& output) const override;   // 0x0019AAB0
    u32 m_userData;    // 0x08
    f32 m_radius;      // 0x0C
};

// hkShape's and hkConvexShape's construction-info helpers (shared library code).
void __thiscall hkShape_updateFromCinfo_001999C0(hkShape* shape, const void* info);
PON_REF(0x001999C0, &hkShape_updateFromCinfo_001999C0);
void __thiscall hkConvexShape_getCinfo_00199F60(const hkShape* shape, void* info);
PON_REF(0x00199F60, &hkConvexShape_getCinfo_00199F60);
// The out-of-line hkSimdReal(float) (SX2AntiGravityAction.cpp's copy, which
// castRay calls).
void __thiscall hkSimdReal_ctor_000FA325(hkSimdReal* self, f32 x);
PON_REF(0x000FA325, &hkSimdReal_ctor_000FA325);

// FLT_EPSILON, FLT_MAX, (1, 1, 1, 1) and 2^-20 (.rdata).
extern const f32 g_hkFltEpsilon_002B09E8;
extern const hkVector4 g_hkOnes_002B09F0;
extern const f32 g_hkParallelEps_002AC464;
PON_REF(0x002B09E8, &g_hkFltEpsilon_002B09E8);
PON_REF(0x002B09F0, &g_hkOnes_002B09F0);
PON_REF(0x002AC464, &g_hkParallelEps_002AC464);

// ---- test fixtures --------------------------------------------------------------
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "capsule": `this` (0x4F000100) is a capsule: radius, A, B (A == B in some seeds).
// PON_FIXTURE capsule: poke=0x4F00010C:{0x3F000000|0x3F800000|0x3E800000}
// PON_FIXTURE capsule: poke=0x4F000110:{0|0x3F800000|0xBF800000} poke=0x4F000114:{0|0x3F000000}
// PON_FIXTURE capsule: poke=0x4F000118:{0|0x3F800000} poke=0x4F00011C:0x3F000000
// PON_FIXTURE capsule: poke=0x4F000120:{0|0x40000000|0x3F800000} poke=0x4F000124:{0x40000000|0|0x3F000000}
// PON_FIXTURE capsule: poke=0x4F000128:{0|0x3F800000} poke=0x4F00012C:0x3F000000

// ---- small slots ----------------------------------------------------------------------------
// Slot 10: two spheres (the end points with the radius in w), 16 bytes apart,
// read in place.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x00185730) void hkCapsuleShape::getCollisionSpheresInfo(hkCollisionSpheresInfo& info) const {
    info.m_numSpheres = 2;
    info.m_sphereStride = 0x10;
    info.m_useBuffer.m_bool = 0;
}

// Slot 11: the spheres are the vertices themselves.
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00185750) const hkVector4* hkCapsuleShape::getCollisionSpheres(void*) const {
    return &m_vertexA;
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x00185760) void hkCapsuleShape::getCinfo(hkCapsuleShapeCinfo& info) const {
    hkConvexShape_getCinfo_00199F60(this, &info);
    info.m_vertexA = m_vertexA;
    info.m_vertexB = m_vertexB;
}

// The vertices from the info, each with the info's radius in w (the radius
// field itself is not updated).
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x00185790) void hkCapsuleShape::updateFromCinfo(const hkCapsuleShapeCinfo& info) {
    hkShape_updateFromCinfo_001999C0(this, &info);
    m_vertexA = info.m_vertexA;
    ((f32*)&m_vertexA)[3] = info.m_radius;
    m_vertexB = info.m_vertexB;
    ((f32*)&m_vertexB)[3] = info.m_radius;
}

// Slot 12: the end point farther along `direction` (A when (B - A).d < 0),
// its vertex id (0 / 0x10) in w.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void use=capsule seeds=128
// PON_TEST: poke=0x40000100:{0|0x3F800000|0xBF800000|0x7FC00000} poke=0x40000104:{0|0x3F800000|0xBF800000}
// PON_TEST: poke=0x40000108:{0|0x3F800000|0xBF800000}
PON_FUNC(0x001857C0) void hkCapsuleShape::getSupportingVertex(const hkVector4& direction, hkVector4& out) const {
    hkQuadReal a = m_vertexA.m_quad;
    hkQuadReal b = m_vertexB.m_quad;
    if (hkDot3A(b - a, direction.m_quad) < g_hkZeroF_0027ECCC) {
        out.m_quad = a;
        ((u32*)&out)[3] = 0 | 0x3F000000;
    } else {
        out.m_quad = b;
        ((u32*)&out)[3] = 0x10 | 0x3F000000;
    }
}

// Slot 14.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x00185840) void hkCapsuleShape::getFirstVertex(hkVector4& out) const {
    out = m_vertexB;
}

// ---- segment helpers -----------------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr,ptr,ptr,ptr,ptr,ptr ret=void seeds=384
// PON_TEST: poke=0x40000100:{0|0x3F800000|0xC0000000} poke=0x40000104:{0|0x3F000000} poke=0x40000108:{0|0x3F800000}
// PON_TEST: poke=0x40100100:{0|0x3F800000|0x40000000} poke=0x40100104:{0|0x3F800000} poke=0x40100108:{0|0xBF800000}
// PON_TEST: poke=0x40200100:{0|0x3F800000} poke=0x40200104:{0|0x40000000|0x3F800000} poke=0x40200108:{0|0x3F000000}
// PON_TEST: poke=0x40300100:{0|0x3F800000|0x40000000} poke=0x40300104:{0|0x3F800000|0x7FC00000} poke=0x40300108:{0|0x3F800000}
// Nearly parallel directions with values whose products round:
// PON_TEST: poke=0x40100100:{0x3F8CCCCD|0x3E4CCCCD|0x3F800000} poke=0x40300100:{0x3F8CCCCE|0x3E4CCCCD|0x3F800001}
PON_FUNC(0x00185850) void hkCapsuleShape::closestPointsLineLine(const hkVector4& p0, const hkVector4& d0,
                                                                const hkVector4& p1, const hkVector4& d1,
                                                                f32& distSq, f32& t, f32& u, hkVector4& c0,
                                                                hkVector4& c1) const {
    hkQuadReal r = p1.m_quad - p0.m_quad;
    f32 b = hkDot3A(d0.m_quad, d1.m_quad);
    f32 d0r = hkDot3A(d0.m_quad, r);
    f32 d1r = hkDot3A(d1.m_quad, r);
    f32 a = hkDot3A(d0.m_quad, d0.m_quad);
    f32 c = hkDot3A(d1.m_quad, d1.m_quad);
    x87 ca = (x87)c * a;
    x87 bb = (x87)b * b;
    f32 bbF = (f32)bb;
    x87 denom = ca - bb;
    f32 denomF = (f32)denom;
    x87 absDenom = __builtin_fabsl(denom);
    x87 absCa = __builtin_fabsl(ca);
    if ((absCa + bbF) * g_hkParallelEps_002AC464 < absDenom)
        t = (f32)(((x87)c * d0r - (x87)d1r * b) / denomF);
    else
        t = 0.0f;
    x87 uu = ((x87)b * t - d1r) / c;
    u = (f32)uu;
    f32 uF = (f32)uu;
    hkQuadReal q0 = p0.m_quad + hkQuadSplat(t) * d0.m_quad;
    c0.m_quad = q0;
    hkQuadReal q1 = p1.m_quad + hkQuadSplat(uF) * d1.m_quad;
    c1.m_quad = q1;
    hkQuadReal d = q0 - q1;
    distSq = hkDot3A(d, d);
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void seeds=192
// PON_TEST: poke=0x40000100:{0|0x3F800000|0xC0000000|0x40400000} poke=0x40000104:{0|0x3F000000|0x7FC00000}
// PON_TEST: poke=0x40000108:{0|0x3F800000}
// PON_TEST: poke=0x40100100:{0|0x3F800000} poke=0x40100104:{0|0x3F800000} poke=0x40100108:{0|0xBF800000}
// PON_TEST: poke=0x40200100:{0|0x3F800000|0x40000000} poke=0x40200104:{0|0x3F800000} poke=0x40200108:{0|0x3F800000}
PON_FUNC(0x00185A20) void hkCapsuleShape::closestPointOnSegment(const hkVector4& p, const hkVector4& a,
                                                                const hkVector4& b, hkVector4& out) const {
    hkQuadReal av = a.m_quad;
    hkQuadReal bv = b.m_quad;
    hkQuadReal dir = bv - av;
    f32 negDot = (f32)-(x87)hkDot3A(dir, av - p.m_quad);
    f32 lenSq = hkDot3A(dir, dir);
    if (negDot <= g_hkZeroF_0027ECCC) {
        out.m_quad = av;
    } else if (negDot >= lenSq) {
        out.m_quad = bv;
    } else {
        f32 t = (f32)((x87)negDot / lenSq);
        out.m_quad = av + hkQuadSplat(t) * dir;
    }
}

// ---- construction ---------------------------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr,ptr,float ret=ptr
PON_FUNC(0x00185B00) hkCapsuleShape::hkCapsuleShape(const hkVector4& vertexA, const hkVector4& vertexB, f32 radius) {
    m_radius = radius;
    m_userData = 0;
    m_vertexA = vertexA;
    m_vertexB = vertexB;
    ((f32*)&m_vertexA)[3] = radius;
    ((f32*)&m_vertexB)[3] = radius;
}
// 0x00185B50 is the deleting destructor (memory class 0x22):
// config/generated_functions.d/hkCapsuleShape.tsv.

// Slot 6: the box of both end points, grown by radius + tolerance.
// PON_TEST: conv=thiscall args=ptr,float,ptr ret=void use=capsule seeds=128
// PON_TEST: poke=0x40000100:{0x3F800000|0|0xBF000000} poke=0x40000104:{0|0x3F800000} poke=0x40000114:{0x3F800000|0|0x3F000000}
// PON_TEST: poke=0x40000124:{0x3F800000|0x7FC00000} poke=0x40000130:{0|0x40000000} poke=0x40000134:{0|0xC0000000}
PON_FUNC(0x00185B80) void hkCapsuleShape::getAabb(const hkTransform& localToWorld, f32 tolerance, hkAabb& out) {
    f32 r = (f32)((x87)tolerance + m_radius);
    hkQuadReal rs = hkQuadSplat(r);
    hkQuadReal c0 = localToWorld.m_rotation[0].m_quad;
    hkQuadReal c1 = localToWorld.m_rotation[1].m_quad;
    hkQuadReal c2 = localToWorld.m_rotation[2].m_quad;
    hkQuadReal tr = localToWorld.m_translation.m_quad;
    hkQuadReal w[2];
    const hkVector4* v = &m_vertexA;
    for (int i = 0; i < 2; i++) {
        hkQuadReal p = v[i].m_quad;
        w[i] = (c0 * HK_SPLAT(p, 0) + c1 * HK_SPLAT(p, 1)) + (c2 * HK_SPLAT(p, 2) + tr);
    }
    out.m_max.m_quad = __builtin_ia32_maxps(w[0], w[1]);
    out.m_min.m_quad = __builtin_ia32_minps(w[0], w[1]) - rs;
    out.m_max.m_quad = out.m_max.m_quad + rs;
}

// Slot 8: a ray against the capsule. A ray starting inside reports nothing.
// The side of the cylinder is solved directly (the closest points of the ray
// and the axis line, then back along the ray by the chord); hits outside the
// cylinder's length are cast against a sphere at the nearer end point.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr use=capsule seeds=384
// PON_TEST: poke=0x40100100:{0|0x40000000|0xC0000000|0x3F800000} poke=0x40100104:{0|0xBF800000|0x40400000|0x3F000000}
// PON_TEST: poke=0x40100108:{0|0x3F800000|0x3E800000}
// PON_TEST: poke=0x40100110:{0|0xC0000000|0x40000000|0x3F000000} poke=0x40100114:{0|0x40400000|0x3F800000|0xC0000000}
// PON_TEST: poke=0x40100118:{0|0xBF800000|0x3E800000}
// PON_TEST: execute=0x00185A20 execute=0x00185850 execute=0x000FA325
// PON_TEST: deref=0x0019AAB0:1:0x20 deref=0x0019AAB0:1@0x24:4
PON_FUNC(0x00185C40) hkBool* hkCapsuleShape::castRay(hkBool* result, const hkShapeRayCastInput& input,
                                                     hkShapeRayCastOutput& output) const {
    hkVector4 closest;
    closestPointOnSegment(input.m_from, m_vertexA, m_vertexB, closest);
    hkQuadReal from = input.m_from.m_quad;
    hkQuadReal toStart = from - closest.m_quad;
    f32 startDist = hkSqrtSSA(hkDot3A(toStart, toStart));
    if (startDist < m_radius) {
        result->m_bool = 0;
        return result;
    }

    hkQuadReal to = input.m_to.m_quad;
    hkQuadReal a = m_vertexA.m_quad;
    hkQuadReal b = m_vertexB.m_quad;
    hkVector4 rayDir;
    rayDir.m_quad = to - from;
    hkVector4 axis;
    axis.m_quad = b - a;
    f32 distSq = 3.40282346638528859812e+38f;
    f32 t, u;
    hkVector4 p0, p1;
    closestPointsLineLine(input.m_from, rayDir, m_vertexA, axis, distSq, t, u, p0, p1);
    if (distSq > (x87)m_radius * m_radius) {
        result->m_bool = 0;
        return result;
    }

    f32 axisLen;
    hkQuadReal unitAxis;
    f32 axisLenSq = hkDot3A(axis.m_quad, axis.m_quad);
    if (axisLenSq > g_hkFltEpsilon_002B09E8) {
        f32 s = hkInvLenA(axisLenSq);
        axisLen = axisLenSq * s;
        unitAxis = hkQuadSplat(s) * axis.m_quad;
    } else {
        axisLen = g_hkZeroF_0027ECCC;
        unitAxis = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    }
    f32 negDot = (f32)-(x87)hkDot3A(rayDir.m_quad, unitAxis);
    hkQuadReal perp = rayDir.m_quad + hkQuadSplat(negDot) * unitAxis;
    x87 chord = hkFsqrt((x87)m_radius * m_radius - distSq);
    f32 perpInvLen = hkInvLenA(hkDot3A(perp, perp));
    f32 tHit = (f32)(t - chord * perpInvLen);
    if (tHit > g_hkOneF_0027ECD0) {
        result->m_bool = 0;
        return result;
    }

    hkQuadReal ones = g_hkOnes_002B09F0.m_quad;
    f32 dotA = hkDot3A(a, unitAxis);
    hkQuadReal hit = (ones - hkQuadSplat(tHit)) * from + hkQuadSplat(tHit) * to;
    f32 proj = (f32)((x87)hkDot3A(hit, unitAxis) - dotA);
    if (tHit >= g_hkZeroF_0027ECCC && proj > g_hkZeroF_0027ECCC && proj < axisLen) {
        hkQuadReal frac;
        hkSimdReal_ctor_000FA325((hkSimdReal*)&frac, (f32)((x87)proj / axisLen));
        hkQuadReal sf = HK_SPLAT(frac, 0);
        hkQuadReal onAxis = (ones - sf) * a + sf * b;
        hkQuadReal n = hit - onAxis;
        output.m_normal.m_quad = hkQuadSplat(hkInvLenA(hkDot3A(n, n))) * n;
        output.m_hitFraction = tHit;
        output.m_shapeKey = 0xFFFFFFFF;
        result->m_bool = 1;
        return result;
    }

    // The caps: the start's projection on the axis decides whether the ray can
    // still reach one.
    f32 s = (f32)(((x87)hkDot3A(from, unitAxis) - dotA) / axisLen);
    hkQuadReal onAxis = (ones - hkQuadSplat(s)) * a + hkQuadSplat(s) * b;
    hkQuadReal fromAxis = from - onAxis;
    f32 dist = hkSqrtSSA(hkDot3A(fromAxis, fromAxis));
    if (dist > m_radius && tHit < g_hkZeroF_0027ECCC) {
        result->m_bool = 0;
        return result;
    }
    hkQuadReal centre = proj <= g_hkZeroF_0027ECCC ? a : b;
    hkSphereShape sphere(m_radius);
    hkShapeRayCastInput sub;
    sub.m_from.m_quad = from - centre;
    sub.m_to.m_quad = to - centre;
    sphere.castRay(result, sub, output);
    return result;
}

// From a construction info: the user data and radius, both vertices with the
// radius in w.
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x001861E0) hkCapsuleShape::hkCapsuleShape(const hkCapsuleShapeCinfo& info) {
    m_userData = info.m_userData;
    m_radius = info.m_radius;
    m_vertexA = info.m_vertexA;
    ((f32*)&m_vertexA)[3] = info.m_radius;
    m_vertexB = info.m_vertexB;
    ((f32*)&m_vertexB)[3] = info.m_radius;
}
