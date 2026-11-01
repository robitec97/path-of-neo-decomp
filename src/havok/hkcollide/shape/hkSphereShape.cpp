// hkSphereShape.cpp - Havok library (hkcollide): the sphere shape
// (0x0019A9C0-0x0019AD29; vftable 0x002B14C8, no RTTI, 0x10 bytes; type 4
// "HK_SHAPE_SPHERE"). Slots 0 (0x00185B50), 3 (0x001A3EE0) and 15 (the folded
// `return 1` 0x001AC3E0) are other objects' code; 7 and 9 are hkConvexShape's.
// No .rdata of its own. The game builds spheres with the radius constructor
// (SX2Physics.cpp, SX2SimpleSpaceWarp.cpp); the capsule's castRay uses one
// for its caps.
//
// Float code: vectors are SSE; the ray cast's quadratic is x87 (53-bit
// precision), rounded where the original stores a float.
#include "havok/hkcollide/hkShapes.h"

// ---- test fixtures --------------------------------------------------------------
// "sphere": `this` is a sphere of radius 0.05 / 0.5 / 1 / 2.
// PON_FIXTURE sphere: poke=0x4F00010C:{0x3D4CCCCD|0x3F000000|0x3F800000|0x40000000} poke=0x4F000108:{0|5}

// The info (the convex shape's: user data, radius).
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x0019A9C0) void hkSphereShape::getCinfo(hkConvexShapeCinfo& info) const {
    hkConvexShape::getCinfo(info);
}

// Slot 5.
// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x0019A9D0) s32 hkSphereShape::getType() {
    return HK_SHAPE_SPHERE;
}

// Slot 10: one collision sphere.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x0019A9E0) void hkSphereShape::getCollisionSpheresInfo(hkCollisionSpheresInfo& info) const {
    info.m_numSpheres = 1;
    info.m_sphereSize = 0x10;
    info.m_useBuffer.m_bool = 1;
}

// Slot 12: the centre (the radius is the shape's extra radius).
// PON_TEST: conv=thiscall args=ptr,ptr ret=void
PON_FUNC(0x0019AA00) void hkSphereShape::getSupportingVertex(const hkVector4&, hkVector4& vertex) const {
    vertex.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
}

// Slot 13: every id is the centre.
// PON_TEST: conv=thiscall args=ptr,{0|1|3|-1},ptr ret=void
PON_FUNC(0x0019AA20) void hkSphereShape::convertVertexIdsToVertices(const u16*, int numIds, hkVector4* vertices) const {
    for (int i = 0; i < numIds; i++)
        vertices[i].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
}

// Slot 14: the centre.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x0019AA50) void hkSphereShape::getFirstVertex(hkVector4& vertex) const {
    vertex.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
}

// Slot 6: the cube around the transform's translation, the tolerance plus the
// radius on every side.
// PON_TEST: conv=thiscall args=ptr,{0|0x3C23D70A|0x3F800000|0x7FC00000},ptr ret=void use=sphere
// PON_TEST: poke=0x40000130:{0|0x3F800000|0xC1200000} poke=0x40000134:{0x3F000000|0x7FC00000|0}
// PON_TEST: poke=0x40000138:{0x42C80000|0xBF800000} poke=0x4000013C:{0|0x3F800000}
PON_FUNC(0x0019AA70) void hkSphereShape::getAabb(const hkTransform& localToWorld, f32 tolerance, hkAabb& out) {
    f32 r = (f32)((x87)tolerance + m_radius);
    hkQuadReal radius = hkQuadSplat(r);
    out.m_min.m_quad = localToWorld.m_translation.m_quad - radius;
    out.m_max.m_quad = localToWorld.m_translation.m_quad + radius;
}

// Slot 8: the ray against the sphere (no early out on the output's fraction).
// When the start is far compared with the radius, the quadratic is solved from
// a point on the ray nearer the centre for precision. A hit gives the fraction,
// the unit normal at the hit point and key -1.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr use=sphere seeds=300
// PON_TEST: poke=0x40100100:{0|0x3F800000|0x41200000|0xC1200000|0x461C4000|0x3F000000} poke=0x40100104:{0|0x3F000000|0xBF800000|0x3D4CCCCD}
// PON_TEST: poke=0x40100108:{0x40400000|0|0xC0000000|0x3E800000} poke=0x4010010C:0
// PON_TEST: poke=0x40100110:{0|0xBF800000|0x40000000|0xC6EA6000|0x3F000000} poke=0x40100114:{0|0x3F000000|0x3F800000}
// PON_TEST: poke=0x40100118:{0xC0400000|0|0x40000000|0x3E800000} poke=0x4010011C:0
PON_FUNC(0x0019AAB0) hkBool* hkSphereShape::castRay(hkBool* result, const hkShapeRayCastInput& input,
                                                    hkShapeRayCastOutput& output) const {
    hkQuadReal from = input.m_from.m_quad;
    hkQuadReal to = input.m_to.m_quad;
    x87 r = m_radius;
    f32 radiusSq = (f32)(r * r);
    hkQuadReal dir = to - from;
    f32 b = hkDot3S(dir, from);
    if (b >= 0.0f) {
        result->m_bool = 0;
        return result;
    }
    f32 a = hkDot3S(dir, dir);
    x87 s;
    f32 shift;
    hkQuadReal start;
    if ((x87)a * radiusSq * 100.0f < (x87)b * b) {
        if (a < radiusSq) {
            result->m_bool = 0;
            return result;
        }
        shift = -b;
        f32 t0 = (f32)((x87)shift / a);
        s = 0.0f;
        hkQuadReal t = hkQuadSplat(t0);
        start = (hkQuadOnes() - t) * from + t * to;
    } else {
        shift = 0.0f;
        start = from;
        s = b;
    }
    f32 c = hkDot3S(start, start);
    x87 d = s * s - ((x87)c - radiusSq) * a;
    if (d <= 0.0f) {
        result->m_bool = 0;
        return result;
    }
    x87 hit = (-s - hkFsqrt(d)) + shift;
    f32 hitF = (f32)hit;
    if (hit >= a) {
        result->m_bool = 0;
        return result;
    }
    if (hitF < 0.0f) {
        result->m_bool = 0;
        return result;
    }
    x87 fraction = (x87)hitF / a;
    output.m_hitFraction = (f32)fraction;
    hkQuadReal f = hkQuadSplat((f32)fraction);
    hkQuadReal point = (hkQuadOnes() - f) * from + f * to;
    output.m_normal.m_quad = point;
    f32 invRadius = (f32)((x87)1.0f / m_radius);
    output.m_shapeKey = (u32)-1;
    output.m_normal.m_quad = hkQuadSplat(invRadius) * point;
    result->m_bool = 1;
    return result;
}

// PON_TEST: conv=thiscall args=float ret=ptr
PON_FUNC(0x0019ACA0) hkSphereShape::hkSphereShape(f32 radius) {
    m_userData = 0;
    m_radius = radius;
}

// Slot 11: the centre with the radius in w.
// PON_TEST: conv=thiscall args=ptr ret=ptr use=sphere
PON_FUNC(0x0019ACC0) hkVector4* hkSphereShape::getCollisionSpheres(hkVector4* spheres) const {
    hkVector4 sphere;
    sphere.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, m_radius};
    spheres[0] = sphere;
    return spheres;
}

// From an info (the part 2 reflection helper 0x001A3EF0 builds it in place).
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x0019AD00) hkSphereShape::hkSphereShape(const hkConvexShapeCinfo& info) {
    m_userData = info.m_userData;
    m_radius = info.m_radius;
}
