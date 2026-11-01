// hkTriangleShape.cpp - Havok library (hkcollide): the triangle shape
// (0x0019A0A0-0x0019A744; RTTI vftable 0x0029F124, 0x40 bytes: user data,
// radius, three vertices). The object's .rdata: the members "vertexA/B/C",
// the reflection function table 0x002B13E4 (create, construct the info, destroy
// the info (the folded empty function 0x001D66A0), get the info, set from the
// info) and the name "hkTriangleShape" (0x002B13B4-0x002B1414).
//
// Float code: vectors are SSE; the plane distances and the ray fraction are
// x87 (53-bit precision under the game's control word), rounded where the
// original stores a float.
#include "havok/hkcollide/hkShapes.h"

// The ones vector (0x002B09F0) and -1e-4 (0x00283BC4: the inside tolerance
// factor of the edge tests); the code uses equal constants of its own.
static const f32 kEdgeTolerance = -0.0001f;

// ---- test fixtures --------------------------------------------------------------
// "tri": the triangle at `this` (vertices 0x4F000110, 0x4F000120, 0x4F000130).
// PON_FIXTURE tri: poke=0x4F000110:{0|0x3F800000|0xBF000000|0} poke=0x4F000114:{0|0x3E800000|0}
// PON_FIXTURE tri: poke=0x4F000118:{0|0x3DCCCCCD|0|0x3F800000} poke=0x4F00011C:{0|0x3F800000}
// PON_FIXTURE tri: poke=0x4F000120:{0x3F800000|0x40000000|0|0x3F800000} poke=0x4F000124:{0|0x3F000000|0}
// PON_FIXTURE tri: poke=0x4F000128:{0|0xBDCCCCCD|0|0x3F800000} poke=0x4F00012C:{0|0x40000000}
// PON_FIXTURE tri: poke=0x4F000130:{0|0x3E800000|0} poke=0x4F000134:{0x3F800000|0x3FC00000|0x3F800000}
// PON_FIXTURE tri: poke=0x4F000138:{0|0x3D4CCCCD|0x3F800000} poke=0x4F00013C:{0|0x7FC00000}
// PON_FIXTURE tri: poke=0x4F00010C:{0x3D4CCCCD|0|0x3F800000} poke=0x4F000108:{0|7}
// "mem": the memory manager is the pool allocator (real vftable; its slots are stubbed).
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C

// Slot 5.
// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x0019A0A0) s32 hkTriangleShape::getType() {
    return HK_SHAPE_TRIANGLE;
}

// Slot 15: three collision spheres. The same `return 3` is hkBvTreeShape's
// slot 5 (HK_SHAPE_BV_TREE) and slots of other library vftables (0x0029FA04,
// 0x002B26B8, 0x002B2D58): folded by the linker.
// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x0019A0B0) int hkTriangleShape::getNumCollisionSpheres() const {
    return 3;
}

// Slot 10.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x0019A0C0) void hkTriangleShape::getCollisionSpheresInfo(hkCollisionSpheresInfo& info) const {
    info.m_numSpheres = 3;
    info.m_sphereSize = 0x10;
    info.m_useBuffer.m_bool = 1;
}

// PON_TEST: conv=thiscall args=ptr ret=void use=tri stub=0x00199F60:this
PON_FUNC(0x0019A0E0) void hkTriangleShape::getCinfo(hkTriangleShapeCinfo& cinfo) const {
    hkConvexShape::getCinfo(cinfo);
    cinfo.m_vertices[0] = m_vertices[0];
    cinfo.m_vertices[1] = m_vertices[1];
    cinfo.m_vertices[2] = m_vertices[2];
}

// Slot 13: the vertices of ids (byte offsets 0, 0x10, 0x20), each with its id
// in w.
// PON_TEST: conv=thiscall args=ptr,{0|1|3|-1},ptr ret=void use=tri
// PON_TEST: poke=0x40000100:{0x00100000|0x00200010|0x00000020} poke=0x40000104:{0x00000010|0x00200000}
PON_FUNC(0x0019A110) void hkTriangleShape::convertVertexIdsToVertices(const u16* ids, int numIds,
                                                                      hkVector4* vertices) const {
    for (int i = numIds - 1; i >= 0; i--) {
        hkSetVertexWithId(*vertices, m_vertices, *ids);
        vertices++;
        ids++;
    }
}

// Slot 14: a point of the shape (vertex A).
// PON_TEST: conv=thiscall args=ptr ret=void use=tri
PON_FUNC(0x0019A150) void hkTriangleShape::getFirstVertex(hkVector4& vertex) const {
    vertex = m_vertices[0];
}

// Slot 6: the box around the transformed vertices, grown by the tolerance plus
// the radius.
// PON_TEST: conv=thiscall args=ptr,float,ptr ret=void use=tri seeds=150
// PON_TEST: out=0x001B69D0:ecx@0:{0x3F800000|0xBF800000|0x7FC00000|0} out=0x001B69D0:ecx@4:{0|0x40000000|0xC0000000}
// PON_TEST: out=0x001B69D0:ecx@8:{0x3E800000|0xBE800000|0x40400000} out=0x001B69D0:ecx@12:{0|0x3F800000}
// PON_TEST: deref=0x001B69D0:1:16
PON_FUNC(0x0019A160) void hkTriangleShape::getAabb(const hkTransform& localToWorld, f32 tolerance, hkAabb& out) {
    f32 r = (f32)((x87)tolerance + m_radius);
    hkQuadReal radius = hkQuadSplat(r);
    hkVector4 p0, p1, p2;
    p0.setTransformedPos_001B69D0(localToWorld, m_vertices[0]);
    p1.setTransformedPos_001B69D0(localToWorld, m_vertices[1]);
    p2.setTransformedPos_001B69D0(localToWorld, m_vertices[2]);
    hkQuadReal lo = __builtin_ia32_minps(__builtin_ia32_minps(p0.m_quad, p1.m_quad), p2.m_quad);
    hkQuadReal hi = __builtin_ia32_maxps(__builtin_ia32_maxps(p0.m_quad, p1.m_quad), p2.m_quad);
    out.m_min.m_quad = lo - radius;
    out.m_max.m_quad = hi;
    out.m_max.m_quad = out.m_max.m_quad + radius;
}

// Slot 11: the vertices as spheres of the shape's radius (w).
// PON_TEST: conv=thiscall args=ptr ret=ptr use=tri
PON_FUNC(0x0019A200) hkVector4* hkTriangleShape::getCollisionSpheres(hkVector4* spheres) const {
    spheres[0] = m_vertices[0];
    spheres[0].m_quad[3] = m_radius;
    spheres[1] = m_vertices[1];
    spheres[1].m_quad[3] = m_radius;
    spheres[2] = m_vertices[2];
    spheres[2].m_quad[3] = m_radius;
    return spheres;
}

// Slot 8: the ray against the triangle's plane, then the three edges (with a
// small inside tolerance relative to the normal's length). A hit replaces the
// output's fraction (only when nearer), with the unit normal facing the ray's
// start and key -1.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr use=tri seeds=300
// PON_TEST: poke=0x40100100:{0x3E800000|0x3F000000|0x40000000|0|0x3E800000} poke=0x40100104:{0x3E800000|0x3E99999A|0|0x3E800000}
// PON_TEST: poke=0x40100108:{0x3F800000|0xBF800000|0|0x40000000|0x3DCCCCCD} poke=0x4010010C:0
// PON_TEST: poke=0x40100110:{0x3E800000|0x3F000000|0xBF800000|0x3E800000} poke=0x40100114:{0x3E800000|0x3E4CCCCD|0x40000000}
// PON_TEST: poke=0x40100118:{0xBF800000|0x3F800000|0|0x3F000000|0xBF800000} poke=0x4010011C:0
// PON_TEST: poke=0x40200114:{0x3F800000|0x3F000000|0x3E99999A|0x3F800000}
PON_FUNC(0x0019A240) hkBool* hkTriangleShape::castRay(hkBool* result, const hkShapeRayCastInput& input,
                                                      hkShapeRayCastOutput& output) const {
    hkQuadReal v0 = m_vertices[0].m_quad;
    hkQuadReal v1 = m_vertices[1].m_quad;
    hkQuadReal v2 = m_vertices[2].m_quad;
    hkQuadReal normal = hkCrossS(v1 - v0, v2 - v0);
    f32 planeDist = hkDot3S(v0, normal);
    hkQuadReal from = input.m_from.m_quad;
    hkQuadReal to = input.m_to.m_quad;
    f32 distFrom = (f32)((x87)hkDot3S(normal, from) - planeDist);
    x87 distToX = (x87)hkDot3S(normal, to) - planeDist;
    f32 distTo = (f32)distToX;
    if (distToX * distFrom >= 0.0f) {
        if (distFrom != 0.0f || distTo == 0.0f) {
            result->m_bool = 0;
            return result;
        }
    }
    f32 fraction = (f32)((x87)distFrom / ((x87)distFrom - distTo));
    if (!(fraction < output.m_hitFraction)) {
        result->m_bool = 0;
        return result;
    }
    f32 normalLengthSq = hkDot3S(normal, normal);
    hkQuadReal f = hkQuadSplat(fraction);
    hkQuadReal point = ((hkQuadReal){1.0f, 1.0f, 1.0f, 1.0f} - f) * from + f * to;
    hkQuadReal a = v0 - point;
    hkQuadReal b = v1 - point;
    f32 tolerance = (f32)((x87)normalLengthSq * kEdgeTolerance);
    if (!(hkDot3S(hkCrossS(a, b), normal) >= tolerance)) {
        result->m_bool = 0;
        return result;
    }
    hkQuadReal c = v2 - point;
    if (!(hkDot3S(hkCrossS(b, c), normal) >= tolerance)) {
        result->m_bool = 0;
        return result;
    }
    if (!(hkDot3S(hkCrossS(c, a), normal) >= tolerance)) {
        result->m_bool = 0;
        return result;
    }
    output.m_hitFraction = fraction;
    if (!(distFrom > 0.0f))
        normal = hkQuadNeg(normal);
    output.m_normal.m_quad = normal;
    output.m_normal.m_quad = hkNormalize3S(output.m_normal.m_quad);
    output.m_shapeKey = (u32)-1;
    result->m_bool = 1;
    return result;
}

// Slot 12: the vertex farthest along `direction` (the later of equals loses:
// A before B before C), with its id in w.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void use=tri seeds=150
// PON_TEST: poke=0x40000100:{0x3F800000|0xBF800000|0|0x3F13CD3A|0x7FC00000} poke=0x40000104:{0|0x3F800000|0xBF800000|0x3F13CD3A}
// PON_TEST: poke=0x40000108:{0|0x3F800000|0xBF13CD3A}
PON_FUNC(0x0019A590) void hkTriangleShape::getSupportingVertex(const hkVector4& direction, hkVector4& vertex) const {
    hkQuadReal rx, ry, rz;
    hkTranspose3(m_vertices[0].m_quad, m_vertices[1].m_quad, m_vertices[2].m_quad, rx, ry, rz);
    hkQuadReal dots = hkRotateInverseDir(rx, ry, rz, direction.m_quad);
    u32 id;
    f32 best;
    if (dots[2] > dots[1]) {
        best = dots[2];
        id = 0x20;
    } else {
        best = dots[1];
        id = 0x10;
    }
    if (dots[0] > best)
        id = 0;
    hkSetVertexWithId(vertex, m_vertices, id);
}

// ---- reflection (the function table 0x002B13E4; cdecl) ---------------------------------------
// Sets a shape's user data from an info (the shared "set from info" entry of
// several shape tables: 0x002B13F4, 0x002B1490, 0x002B1734, 0x002B1924,
// 0x002B195C, 0x002B19AC).
// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x0019A660) void hkShape_setFromCinfoFunc(hkShape* shape, const hkShapeCinfo* cinfo) {
    hkShape_setFromCinfo(shape, *cinfo);
}

// PON_TEST: args=ptr,ptr ret=void
PON_FUNC(0x0019A650) void hkTriangleShape_getCinfoFunc(const hkTriangleShape* shape, hkTriangleShapeCinfo* cinfo) {
    shape->getCinfo(*cinfo);
}

// Slot 3: the class description.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0019A670) const hkClass* hkTriangleShape::getClassType() {
    return &g_hkTriangleShapeClass_0037B310;
}

// Builds a default info (zero vertices) in place.
// PON_TEST: args={0|0x40000100} ret=void stub=0x0019A070:this
PON_FUNC(0x0019A680) void hkTriangleShapeCinfo_construct(void* where) {
    // (clang assumes placement new's result is not NULL: the test is explicit.)
    if (where)
        new (where) hkTriangleShapeCinfo;
}

// A new triangle from an info.
// PON_TEST: args=ptr ret=ptr use=mem stub=0x00182EE0:{0x4C000000}
// PON_TEST: poke=0x40000100:{0|7} poke=0x40000104:{0x3D4CCCCD|0} poke=0x40000110:{0x3F800000|0} poke=0x4000013C:{0|0x3F800000}
PON_FUNC(0x0019A6F0) hkShape* hkTriangleShape_create(const hkTriangleShapeCinfo* cinfo) {
    return new hkTriangleShape(*cinfo);
}
