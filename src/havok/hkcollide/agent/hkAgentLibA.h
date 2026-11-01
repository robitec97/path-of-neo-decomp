// hkAgentLibA.h - declarations shared by the Havok reconstruction files of
// 0x00185730-0x0018F46F (the capsule shape and the agents up to the
// capsule-capsule agent): shapes and helpers beyond hkcollide.h.
//
// Names are descriptive (hypotheses) unless they come from Havok's strings
// (RTTI hkConvexShape / hkTriangleShape, "HK_SHAPE_CAPSULE", the timer names).
// Helpers are static inline with an `A` suffix so that they cannot clash with
// other files' inline code.
#pragma once
#include "havok/hkcollide/hkcollide.h"

// ---- inline vector arithmetic in the library's operation order ----------------------------
// x*x' + y*y' + z*z' as the library's dot3 sums it: (y + x) + z.
static inline f32 hkDot3A(hkQuadReal a, hkQuadReal b) {
    hkQuadReal p = a * b;
    return p[2] + (p[1] + p[0]);
}
// rsqrtss (the port computes it exactly, see port/libc/x86.c).
static inline f32 hkRsqrtA(f32 x) {
    return __builtin_ia32_rsqrtss((hkQuadReal){x, 0.0f, 0.0f, 0.0f})[0];
}
// sqrtss.
static inline f32 hkSqrtSSA(f32 x) {
    return __builtin_ia32_sqrtss((hkQuadReal){x, 0.0f, 0.0f, 0.0f})[0];
}
// The inverse length from one Newton step on rsqrtss (hkVector4::normalize3).
static inline f32 hkInvLenA(f32 len2) {
    f32 r = hkRsqrtA(len2);
    return (0.5f * r) * (3.0f - len2 * r * r);
}

// ---- convex shapes ----------------------------------------------------------------------------
// hkConvexShape (RTTI vftable 0x0029F0DC) adds slots 10-15 to hkShape: 10 the
// collision spheres' info, 11 the collision spheres, 12 the supporting vertex
// in a direction, 13 vertex ids to vertices (0x0019A110, shared), 14 a vertex
// of the shape, 15 (0x001ACCA0). Its vertex ids are byte offsets from +0x10
// ORed with 0x3F000000 into the w lane of a returned vertex.
struct hkCollisionSpheresInfo {
    s32 m_numSpheres;      // 0x00
    hkBool m_useBuffer;    // 0x04
    u8 m_05[3];
    s32 m_sphereStride;    // 0x08
};

// The capsule's construction info (0x30 bytes).
struct hkCapsuleShapeCinfo {
    u32 m_userData;        // 0x00
    f32 m_radius;          // 0x04
    u8 m_08[8];
    hkVector4 m_vertexA;   // 0x10
    hkVector4 m_vertexB;   // 0x20
};
PON_SIZE(hkCapsuleShapeCinfo, 0x30);

struct hkShapeRayCastInput;
struct hkShapeRayCastOutput;

// hkCapsuleShape ("HK_SHAPE_CAPSULE" = 7; vftable 0x002B0A00, 0x30 bytes,
// memory class 0x22): a segment A-B with a radius. The vertices' w lanes hold
// the radius as well. The game declares the same class
// (SX2CharacterController.h) for its constructor.
class hkCapsuleShape : public hkShape {
public:
    hkCapsuleShape(const hkVector4& vertexA, const hkVector4& vertexB, f32 radius);   // 0x00185B00
    hkCapsuleShape(const hkCapsuleShapeCinfo& info);                                  // 0x001861E0
    ~hkCapsuleShape();                                                                // 0x001B3D10 (shared)

    void getAabb(const hkTransform& localToWorld, f32 tolerance, hkAabb& out) override;        // slot 6
    hkBool* castRay(hkBool* result, const hkShapeRayCastInput& input,
                    hkShapeRayCastOutput& output) const override;                             // slot 8
    // hkConvexShape slots (not virtual here: the vftable is the original's).
    void getCollisionSpheresInfo(hkCollisionSpheresInfo& info) const;      // slot 10
    const hkVector4* getCollisionSpheres(void* buffer) const;              // slot 11
    void getSupportingVertex(const hkVector4& direction, hkVector4& out) const;   // slot 12
    void getFirstVertex(hkVector4& out) const;                             // slot 14: vertex B

    void getCinfo(hkCapsuleShapeCinfo& info) const;                        // 0x00185760
    void updateFromCinfo(const hkCapsuleShapeCinfo& info);                 // 0x00185790
    // The point of the segment a-b closest to p.
    void closestPointOnSegment(const hkVector4& p, const hkVector4& a, const hkVector4& b,
                               hkVector4& out) const;                      // 0x00185A20
    // The closest points of the lines p0 + t d0 and p1 + u d1 (t, u not clamped).
    void closestPointsLineLine(const hkVector4& p0, const hkVector4& d0, const hkVector4& p1,
                               const hkVector4& d1, f32& distSq, f32& t, f32& u, hkVector4& c0,
                               hkVector4& c1) const;                       // 0x00185850

    u32 m_userData;        // 0x08
    f32 m_radius;          // 0x0C
    hkVector4 m_vertexA;   // 0x10 (w = radius)
    hkVector4 m_vertexB;   // 0x20 (w = radius)
};
PON_OFFSET(hkCapsuleShape, m_radius, 0x0C);
PON_OFFSET(hkCapsuleShape, m_vertexB, 0x20);
PON_SIZE(hkCapsuleShape, 0x30);

// ---- triangles ---------------------------------------------------------------------------------
// hkTriangleShape (RTTI vftable 0x0029F124): the radius at +0x0C, the three
// vertices at +0x10.
static inline f32 hkTriangleRadiusA(const hkShape* tri) {
    return *(const f32*)((const u8*)tri + 0x0C);
}
static inline const hkVector4* hkTriangleVerticesA(const hkShape* tri) {
    return (const hkVector4*)((const u8*)tri + 0x10);
}
// The per-triangle cache the capsule-triangle agent keeps (five floats, set
// up by 0x0019DC80 from the vertices, read by 0x0019DE50).
struct hkTriangleCacheA {
    f32 m_data[5];
};
// Sets up the cache of a triangle (three vertices; cdecl).
void hkCollideTriangleUtil_setupCache_0019DC80(const hkVector4* vertices, hkTriangleCacheA* cache);
PON_REF(0x0019DC80, &hkCollideTriangleUtil_setupCache_0019DC80);
// The triangle's edge planes (three rows: x, y, z of the three edge normals,
// the w lanes the triangle normal; a fourth row (offset, 0, 0, 0)) and its
// normal, from the world vertices and the cache (cdecl).
void hkCollideTriangleUtil_calcPlanes_0019DE50(const hkVector4* vertices, const hkTriangleCacheA* cache,
                                               hkVector4* planes, hkVector4* normal);
PON_REF(0x0019DE50, &hkCollideTriangleUtil_calcPlanes_0019DE50);
// The vertex indices of the triangle's edges: edge j runs from vertex
// [0x002B17FE + j] to [0x002B17FC + j] (2 0 1 / 1 2 0).
extern const s8 g_hkTriangleEdgeVertex_002B17FC[5];
PON_REF(0x002B17FC, &g_hkTriangleEdgeVertex_002B17FC);

// t * v as the library's transform loops compute it: (c0 x + c1 y) + (c2 z + t).
static inline hkQuadReal hkTransformPosA(const hkTransform& t, hkQuadReal v) {
    hkQuadReal z = t.m_rotation[2].m_quad * HK_SPLAT(v, 2) + t.m_translation.m_quad;
    hkQuadReal y = t.m_rotation[1].m_quad * HK_SPLAT(v, 1);
    hkQuadReal x = t.m_rotation[0].m_quad * HK_SPLAT(v, 0);
    return (x + y) + z;
}
// a x b in Havok's shuffle order: a.yzx * b.zxy - a.zxy * b.yzx.
static inline hkQuadReal hkCrossA(hkQuadReal a, hkQuadReal b) {
    return __builtin_shufflevector(a, a, 1, 2, 0, 3) * __builtin_shufflevector(b, b, 2, 0, 1, 3) -
           __builtin_shufflevector(a, a, 2, 0, 1, 3) * __builtin_shufflevector(b, b, 1, 2, 0, 3);
}
// The sign bits of the lanes (movmskps).
static inline int hkSignMaskA(hkQuadReal v) {
    return __builtin_ia32_movmskps(v);
}
// -v (xorps with the sign mask 0x0029F950).
static inline hkQuadReal hkNegA(hkQuadReal v) {
    typedef u32 hkQuadU32 __attribute__((vector_size(16)));
    return (hkQuadReal)((hkQuadU32)v ^ (hkQuadU32){0x80000000u, 0x80000000u, 0x80000000u, 0x80000000u});
}

// The MSVC array construction helper (game code, `eh vector constructor
// iterator`) and the out-of-line hkVector4 constructor it is given
// (SX2AntiGravityAction.cpp's copy).
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
void __thiscall hkVector4_ctor_000FA33B(hkVector4* self);
PON_REF(0x000FA33B, &hkVector4_ctor_000FA33B);

// A point of the capsule's manifolds (0x30 bytes): the contact point, then
// what the users keep with it.
struct __attribute__((aligned(16))) hkCapsuleManifoldPointA {
    hkContactPoint m_contact;   // 0x00 (position w = distance)
    u8 m_20[0x10];
};
PON_SIZE(hkCapsuleManifoldPointA, 0x30);
// The capsule-capsule manifold of a capsule body against a segment with a
// radius (0x0018DA70, cdecl; hkCapsuleCapsuleAgent.cpp).
void hkCapsuleCapsule_calcManifold(const hkCdBody& capsuleBody, const hkVector4* segment, f32 radius,
                                   hkCapsuleManifoldPointA* out);
PON_REF(0x0018DA70, &hkCapsuleCapsule_calcManifold);
// The capsule-triangle manifold: up to three points (the end points, then an
// edge or the crossing point) (0x00189820, cdecl; hkCapsuleTriangleAgent.cpp).
void hkCapsuleTriangle_calcManifold(const hkCdBody& capsuleBody, const hkCdBody& triangleBody,
                                    const hkCollisionInput& input, const hkTriangleCacheA* cache, int welding,
                                    hkCapsuleManifoldPointA* out);
PON_REF(0x00189820, &hkCapsuleTriangle_calcManifold);

// ---- flipped collectors ----------------------------------------------------------------------
// The collectors the swapped agents put between a query with the bodies
// exchanged and the caller's collector (vftables in .rdata; their slot code,
// 0x0019CBE0 / 0x0019CC00 / 0x0019CC80 and the destructors 0x00186480 /
// 0x00198AC0, is shared library code). Standalone here: their destructors
// must stay inline (no call when a local one ends).
// Pairs (vftable 0x002B0A54): passes (B, A) on as (A, B).
class hkFlippedPairCollectorA {
public:
    hkFlippedPairCollectorA(hkCdBodyPairCollector* collector) : m_collector(collector) { m_earlyOut.m_bool = 0; }
    virtual ~hkFlippedPairCollectorA() {
        ;
    }
    virtual void addCdBodyPair(const hkCdBody& bodyA, const hkCdBody& bodyB);
    hkBool m_earlyOut;                     // 0x04
    hkCdBodyPairCollector* m_collector;    // 0x08
};
// Points (vftable 0x002B0A44): the point moved to the other body's surface,
// the normal negated. The base part (vftable pointer, early-out distance)
// keeps MSVC's layout of hkCdPointCollector (fields from +4).
class hkPointCollectorBaseA {
public:
    hkPointCollectorBaseA() : m_earlyOutDistance(3.40282346638528859812e+38f) {}
    virtual ~hkPointCollectorBaseA() {
        ;
    }
    virtual void addCdPoint(const hkCdPoint& point);
    f32 m_earlyOutDistance;                // 0x04
};
class hkFlippedPointCollectorA : public hkPointCollectorBaseA {
public:
    hkFlippedPointCollectorA(hkCdPointCollector* collector) : m_collector(collector) {}
    hkCdPointCollector* m_collector;       // 0x08
};
// Linear cast hits (vftable 0x002B0A4C): as the point collector, the point
// moved along the cast path.
class hkFlippedCastCollectorA : public hkPointCollectorBaseA {
public:
    hkFlippedCastCollectorA(hkCdPointCollector* collector, const hkVector4& path)
        : m_path(path), m_collector(collector) {}
    hkVector4 m_path;                      // 0x10
    hkCdPointCollector* m_collector;       // 0x20
};
PON_OFFSET(hkFlippedPointCollectorA, m_collector, 0x08);
PON_OFFSET(hkFlippedCastCollectorA, m_path, 0x10);
PON_OFFSET(hkFlippedCastCollectorA, m_collector, 0x20);

// The input of a linear cast: the collision input's first words, the path
// (+0x10) and two words after it.
struct __attribute__((aligned(16))) hkLinearCastInputA {
    u32 m_00[4];
    hkVector4 m_path;     // 0x10
    u32 m_20;
    u32 m_24;
};
PON_OFFSET(hkLinearCastInputA, m_24, 0x24);
