// hkBoxShape.cpp - Havok library (hkcollide): the box shape (0x0019AD30-
// 0x0019B18B; vftable 0x002B1610, no RTTI, 0x20 bytes; type 6 "HK_SHAPE_BOX")
// and the box AABB helper 0x0019AD60. Slot 3 (0x001A3FA0) is other code; 7, 9
// are hkConvexShape's, 14 the triangle's (vertex 0 = the half extents, folded),
// 15 the folded `return -1` 0x000FA179. The object's .rdata: the corner sign
// tables 0x002B1510 (8 corners, w 0) and 0x002B1590 (w 1). The game builds
// boxes with the extents constructor (SX2Physics.cpp, SX2SimpleSpaceWarp.cpp).
//
// Float code: vectors are SSE; the slab test's distances and fractions are
// x87 (53-bit precision), rounded where the original stores a float.
#include "havok/hkcollide/hkShapes.h"

// The corners' sign vectors (+-1, w 0 / w 1) and the |x| mask (0x0029F440).
extern const hkVector4 g_hkBoxCornerSigns_002B1510[8];
extern const hkVector4 g_hkBoxSphereSigns_002B1590[8];
PON_REF(0x002B1510, &g_hkBoxCornerSigns_002B1510);
PON_REF(0x002B1590, &g_hkBoxSphereSigns_002B1590);

// ---- test fixtures --------------------------------------------------------------
// "box": `this` is a box (half extents 0x4F000110, radius 0x4F00010C).
// PON_FIXTURE box: poke=0x4F00010C:{0x3D4CCCCD|0|0x3F800000} poke=0x4F000108:{0|3}
// PON_FIXTURE box: poke=0x4F000110:{0x3F800000|0x40000000|0x3E800000} poke=0x4F000114:{0x3F000000|0x3F800000|0x40400000}
// PON_FIXTURE box: poke=0x4F000118:{0x40000000|0x3F800000|0x3DCCCCCD} poke=0x4F00011C:{0x3F000000|0}

// Slot 5.
// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x0019AD30) s32 hkBoxShape::getType() {
    return HK_SHAPE_BOX;
}

// Slot 10: eight collision spheres (the corners).
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x0019AD40) void hkBoxShape::getCollisionSpheresInfo(hkCollisionSpheresInfo& info) const {
    info.m_numSpheres = 8;
    info.m_sphereSize = 0x10;
    info.m_useBuffer.m_bool = 1;
}

// The box's extent along each world axis: |hx * c0| + |hy * c1| + |hz * c2| +
// the radius, around the translation.
// PON_TEST: args=ptr,ptr,float,ptr ret=void seeds=150
// PON_TEST: poke=0x40000100:{0x3F800000|0x3F3504F3|0xBF800000|0x4CBEBC20} poke=0x40000104:{0|0x3F3504F3|0x3E800000}
// PON_TEST: poke=0x40000108:{0|0x3DCCCCCD|0xBF000000} poke=0x40000110:{0|0xBF3504F3|0x3F800000|0xCCBEBC20}
// PON_TEST: poke=0x40000114:{0x3F800000|0x3F3504F3|0} poke=0x40000118:{0|0x3E4CCCCD} poke=0x40000120:{0|0x3F800000}
// PON_TEST: poke=0x40000124:{0|0xBF800000|0x3F000000} poke=0x40000128:{0x3F800000|0x3F3504F3}
// PON_TEST: poke=0x40000130:{0|0x41200000|0xC0000000} poke=0x40000134:{0|0x3F800000} poke=0x40000138:{0x42C80000|0}
// PON_TEST: poke=0x40100100:{0x3F800000|0x40000000|0x3E800000} poke=0x40100104:{0x3F000000|0x3F800000}
// PON_TEST: poke=0x40100108:{0x40000000|0x3DCCCCCD|0x7FC00000}
PON_FUNC(0x0019AD60) void hkAabbUtil_calcAabb(const hkTransform& localToWorld, const hkVector4& halfExtents,
                                              f32 extraRadius, hkAabb& out) {
    hkQuadReal h = halfExtents.m_quad;
    hkQuadReal z = hkQuadAbs(HK_SPLAT(h, 2) * localToWorld.m_rotation[2].m_quad) + hkQuadSplat(extraRadius);
    hkQuadReal y = hkQuadAbs(HK_SPLAT(h, 1) * localToWorld.m_rotation[1].m_quad);
    hkQuadReal x = hkQuadAbs(HK_SPLAT(h, 0) * localToWorld.m_rotation[0].m_quad);
    hkQuadReal extent = (x + y) + z;
    out.m_max.m_quad = extent;
    out.m_min.m_quad = hkQuadNeg(extent);
    out.m_max.m_quad = out.m_max.m_quad + localToWorld.m_translation.m_quad;
    out.m_min.m_quad = out.m_min.m_quad + localToWorld.m_translation.m_quad;
}

// The info (convex info and the half extents; the part 2 reflection helper
// 0x001A3F80 calls it).
// PON_TEST: conv=thiscall args=ptr ret=void use=box stub=0x00199F60:this
PON_FUNC(0x0019AE00) void hkBoxShape::getCinfo(hkBoxShapeCinfo& info) const {
    hkConvexShape::getCinfo(info);
    info.m_halfExtents = m_halfExtents;
}

// Slot 6.
// PON_TEST: conv=thiscall args=ptr,float,ptr ret=void use=box deref=0x0019AD60:1:16
PON_FUNC(0x0019AE20) void hkBoxShape::getAabb(const hkTransform& localToWorld, f32 tolerance, hkAabb& out) {
    hkAabbUtil_calcAabb(localToWorld, m_halfExtents, (f32)((x87)tolerance + m_radius), out);
}

// Slot 12: the corner on the direction's side (the signs of x, y, z), its id
// (the sign bits) in w.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void use=box seeds=100
// PON_TEST: poke=0x40000100:{0x3F800000|0xBF800000|0|0x80000000} poke=0x40000104:{0|0xBF800000|0x3F000000|0x80000000}
// PON_TEST: poke=0x40000108:{0xBF800000|0|0x3F800000} poke=0x4000010C:{0|0xBF800000}
PON_FUNC(0x0019AE50) void hkBoxShape::getSupportingVertex(const hkVector4& direction, hkVector4& vertex) const {
    vertex.m_quad = m_halfExtents.m_quad;
    hkQuadReal corner = hkQuadXor(m_halfExtents.m_quad, hkQuadAnd(direction.m_quad, g_hkShapeSignMask_002B1290));
    u32 id = (hkQuadSignMask(corner) & 7) | 0x3F000000;
    vertex.m_quad = corner;
    ((u32*)&vertex)[3] = id;
}

// Slot 13: the corners of ids 0-7 (sign bits), each with its id in w.
// PON_TEST: conv=thiscall args=ptr,{0|1|3|-1},ptr ret=void use=box
// PON_TEST: poke=0x40000100:{0x00070000|0x00030005|0x00010002} poke=0x40000104:{0x00060004|0x00000007}
PON_FUNC(0x0019AE90) void hkBoxShape::convertVertexIdsToVertices(const u16* ids, int numIds, hkVector4* vertices) const {
    for (int i = numIds - 1; i >= 0; i--) {
        vertices->m_quad = m_halfExtents.m_quad * g_hkBoxCornerSigns_002B1510[*ids].m_quad;
        ((u32*)vertices)[3] = *ids | 0x3F000000;
        vertices++;
        ids++;
    }
}

// Slot 11: the eight corners as spheres of the shape's radius.
// PON_TEST: conv=thiscall args=ptr ret=ptr use=box
PON_FUNC(0x0019AEF0) hkVector4* hkBoxShape::getCollisionSpheres(hkVector4* spheres) const {
    hkVector4 v;
    v.m_quad = m_halfExtents.m_quad;
    v.m_quad[3] = m_radius;
    hkQuadReal e = v.m_quad;
    for (int i = 0; i < 8; i += 2) {
        spheres[i].m_quad = e * g_hkBoxSphereSigns_002B1590[i].m_quad;
        spheres[i + 1].m_quad = e * g_hkBoxSphereSigns_002B1590[i + 1].m_quad;
    }
    return spheres;
}

// Slot 8: the slab test. Only a ray that starts outside the box and does not
// stay outside one face pair is cast; the + faces, then the - faces, z to x.
// Entering faces raise the near fraction (0 at first) and give the normal,
// leaving faces lower the far fraction (the output's at first); a hit gives
// the near fraction and key -1. (A NaN coordinate can leave the normal unset:
// stack contents, so the tests use none.)
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr use=box seeds=400
// PON_TEST: poke=0x40100100:{0x40000000|0|0xC0000000|0x3F000000|0x3F800000} poke=0x40100104:{0|0x40400000|0xBF800000|0x3E800000}
// PON_TEST: poke=0x40100108:{0|0x3F800000|0xC0400000|0x40800000} poke=0x4010010C:0
// PON_TEST: poke=0x40100110:{0xC0000000|0|0x40000000|0x3E800000|0x3F800000} poke=0x40100114:{0|0xC0400000|0x3F800000}
// PON_TEST: poke=0x40100118:{0|0xBF800000|0x40400000} poke=0x4010011C:0
// PON_TEST: poke=0x40200114:{0x3F800000|0x3F000000|0x3E800000}
PON_FUNC(0x0019AF50) hkBool* hkBoxShape::castRay(hkBool* result, const hkShapeRayCastInput& input,
                                                 hkShapeRayCastOutput& output) const {
    hkQuadReal ext = m_halfExtents.m_quad;
    hkVector4 negExt;
    negExt.m_quad = hkQuadNeg(ext);
    hkQuadReal from = input.m_from.m_quad;
    hkQuadReal to = input.m_to.m_quad;
    int fromOutPos = hkQuadSignMask(__builtin_ia32_cmpleps(ext, from)) & 7;
    int fromOutNeg = hkQuadSignMask(__builtin_ia32_cmpleps(from, negExt.m_quad)) & 7;
    int toOutPos = hkQuadSignMask(__builtin_ia32_cmpleps(ext, to)) & 7;
    int toOutNeg = hkQuadSignMask(__builtin_ia32_cmpleps(to, negExt.m_quad)) & 7;
    if ((fromOutPos & toOutPos) || (fromOutNeg & toOutNeg) || !(fromOutNeg | fromOutPos)) {
        result->m_bool = 0;
        return result;
    }
    int bits[3] = {1, 2, 4};
    f32 tNear = 0.0f;
    f32 tFar = output.m_hitFraction;
    hkVector4 normal;
    x87 sign = 1.0f;
    int crossed = toOutPos | fromOutPos;
    int entering = fromOutPos;
    for (int pass = 1; pass >= 0; pass--) {
        for (int axis = 2; axis >= 0; axis--) {
            int bit = bits[axis];
            if (!(crossed & bit))
                continue;
            x87 negE = negExt.m_quad[axis];
            x87 distFrom = sign * input.m_from.m_quad[axis] + negE;
            x87 distTo = negE + sign * input.m_to.m_quad[axis];
            x87 t = distFrom / (distFrom - distTo);
            if (entering & bit) {
                if (t >= tNear) {
                    tNear = (f32)t;
                    normal.m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
                    normal.m_quad[axis] = (f32)sign;
                }
            } else {
                if (!(tFar < t))
                    tFar = (f32)t;
            }
            if (tFar < tNear) {
                result->m_bool = 0;
                return result;
            }
        }
        sign = -1.0f;
        crossed = toOutNeg | fromOutNeg;
        entering = fromOutNeg;
    }
    output.m_normal = normal;
    output.m_hitFraction = tNear;
    output.m_shapeKey = (u32)-1;
    result->m_bool = 1;
    return result;
}

// The game's constructor: half extents and the extra radius.
// PON_TEST: conv=thiscall args=ptr,float ret=ptr
// PON_TEST: poke=0x40000100:{0x3F800000|0x40000000|0x3E800000|0x3F800000} poke=0x40000104:{0x3F000000|0x3F800000|0x40400000|0x7FC00000}
// PON_TEST: poke=0x40000108:{0x40000000|0x3F800000|0x3DCCCCCD|0x3F000000}
PON_FUNC(0x0019B0D0) hkBoxShape::hkBoxShape(const hkVector4& halfExtents, f32 radius) {
    m_radius = radius;
    m_userData = 0;
    m_halfExtents = halfExtents;
    setMinExtentW();
}

// From an info (the part 2 reflection helper 0x001A3FB0 builds it in place).
// PON_TEST: conv=thiscall args=ptr ret=ptr
// PON_TEST: poke=0x40000110:{0x3F800000|0x40000000|0x3E800000|0x3F800000} poke=0x40000114:{0x3F000000|0x3F800000|0x40400000|0x7FC00000}
// PON_TEST: poke=0x40000118:{0x40000000|0x3F800000|0x3DCCCCCD|0x3F000000}
PON_FUNC(0x0019B130) hkBoxShape::hkBoxShape(const hkBoxShapeCinfo& info) {
    m_userData = info.m_userData;
    m_radius = info.m_radius;
    m_halfExtents = info.m_halfExtents;
    setMinExtentW();
}
