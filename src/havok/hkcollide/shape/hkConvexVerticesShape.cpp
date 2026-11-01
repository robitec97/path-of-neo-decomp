// hkConvexVerticesShape.cpp - Havok library (hkcollide): the convex vertices
// shape (0x0019B190-0x0019C085; vftable 0x002B1658, no RTTI, 0xE0 bytes; type
// 8 "HK_SHAPE_CONVEX_VERTICES"): the vertices in transposed blocks of four, the
// vertices' AABB (centre and half extents) and the face planes. Slot 3
// (0x001A4170) is other code; 7, 9 are hkConvexShape's, 15 the folded `return
// -1` 0x000FA179. No .rdata of its own. The game builds one from strided
// vertices and planes (SX2Physics.cpp).
//
// Float code: vectors are SSE; the ray clipping fractions are x87 (53-bit
// precision), rounded where the original stores a float.
#include "havok/hkcollide/hkShapes.h"

// The AABB of strided points (library, cdecl).
void hkAabbUtil_calcAabbOfPoints_001A4070(const f32* points, int numPoints, int striding, hkAabb& out);
PON_REF(0x001A4070, &hkAabbUtil_calcAabbOfPoints_001A4070);

// ---- test fixtures --------------------------------------------------------------
// "cvs": `this` is a shape with two vertex blocks at 0x4E800000 (5-8 vertices),
// three planes at 0x4E900000 and the radius 0.05.
// PON_FIXTURE cvs: poke=0x4F000100:0x002B1658 poke=0x4F00010C:{0x3D4CCCCD|0} poke=0x4F000130:0x4E800000 poke=0x4F000134:{2|1}
// PON_FIXTURE cvs: poke=0x4F0001D0:{5|8|7} poke=0x4F0001D4:0x4E900000 poke=0x4F0001D8:{3|2|0}
// PON_FIXTURE cvs: poke=0x4E800000:{0x3F800000|0|0xBF800000} poke=0x4E800004:{0xBF800000|0x3F000000} poke=0x4E800008:{0|0x40000000|0x3F800000}
// PON_FIXTURE cvs: poke=0x4E80000C:{0x3F800000|0xBF800000} poke=0x4E800010:{0|0x3F800000} poke=0x4E800014:{0x3F800000|0xBF800000|0}
// PON_FIXTURE cvs: poke=0x4E800018:{0xBF800000|0x3F800000} poke=0x4E80001C:{0|0x40000000} poke=0x4E800020:{0x3F800000|0}
// PON_FIXTURE cvs: poke=0x4E800024:{0|0xBF000000} poke=0x4E800028:{0x3F800000|0xBF800000} poke=0x4E80002C:{0|0x3E800000}
// PON_FIXTURE cvs: poke=0x4E800030:{0x40000000|0|0xBF800000} poke=0x4E800034:{0|0x3F800000} poke=0x4E800038:{0x3F800000|0x40000000}
// PON_FIXTURE cvs: poke=0x4E80003C:{0x3F800000|0} poke=0x4E800040:{0|0x40000000} poke=0x4E800044:{0xBF800000|0x3F800000}
// PON_FIXTURE cvs: poke=0x4E800048:{0x3F800000|0} poke=0x4E80004C:{0|0x3F800000} poke=0x4E800050:{0x3F800000|0xC0000000}
// PON_FIXTURE cvs: poke=0x4E800054:{0|0x3F800000} poke=0x4E800058:{0x3F800000|0xBF800000} poke=0x4E80005C:{0|0x3F000000}
// "planes": x > 1, y > 1 and -x - y + z > 1 are outside (some seeds give fewer planes).
// PON_FIXTURE planes: poke=0x4E900000:{0x3F800000|0x3F3504F3} poke=0x4E900004:0 poke=0x4E900008:{0|0x3F3504F3} poke=0x4E90000C:0xBF800000
// PON_FIXTURE planes: poke=0x4E900010:0 poke=0x4E900014:0x3F800000 poke=0x4E900018:0 poke=0x4E90001C:{0xBF800000|0xBF000000}
// PON_FIXTURE planes: poke=0x4E900020:0xBF13CD3A poke=0x4E900024:0xBF13CD3A poke=0x4E900028:0x3F13CD3A poke=0x4E90002C:0xBF800000
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C

// Slot 5.
// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x0019B190) s32 hkConvexVerticesShape::getType() {
    return HK_SHAPE_CONVEX_VERTICES;
}

// Slot 10: one collision sphere per vertex.
// PON_TEST: conv=thiscall args=ptr ret=void use=cvs
PON_FUNC(0x0019B1A0) void hkConvexVerticesShape::getCollisionSpheresInfo(hkCollisionSpheresInfo& info) const {
    info.m_numSpheres = m_numVertices;
    info.m_sphereSize = 0x10;
    info.m_useBuffer.m_bool = 1;
}

// Slot 14: vertex 0 (w 0).
// PON_TEST: conv=thiscall args=ptr ret=void use=cvs
PON_FUNC(0x0019B1C0) void hkConvexVerticesShape::getFirstVertex(hkVector4& vertex) const {
    u32* out = (u32*)&vertex;
    out[0] = *(const u32*)&m_rotatedVertices.m_data->m_x;
    out[1] = *(const u32*)&m_rotatedVertices.m_data->m_y;
    out[2] = *(const u32*)&m_rotatedVertices.m_data->m_z;
    out[3] = 0;
}

// The lane of the largest of the four dot products among the lanes `mask`
// marks (those above the best so far): the original's switch, which skips the
// comparisons of lanes it knows to be lower (the first of equals wins).
static inline int hkConvexVertices_bestLane(const f32* d, int mask) {
    switch (mask) {
    case 1:
        return 0;
    case 2:
        return 1;
    case 4:
        return 2;
    case 8:
        return 3;
    case 13:
        goto lane0;
    case 14:
        goto lane1;
    default:
        break;
    }
    if (d[0] > d[1]) {
    lane0:
        if (!(d[0] > d[2]))
            goto lane2;
        return d[0] > d[3] ? 0 : 3;
    }
lane1:
    if (!(d[1] > d[2]))
        goto lane2;
    return d[1] > d[3] ? 1 : 3;
lane2:
    return d[2] > d[3] ? 2 : 3;
}

// Slot 12: the vertex with the largest dot product, its index in w.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void use=cvs seeds=200
// PON_TEST: poke=0x40000100:{0x3F800000|0xBF800000|0|0x3F13CD3A|0x7FC00000} poke=0x40000104:{0|0x3F800000|0xBF800000|0x3F13CD3A}
// PON_TEST: poke=0x40000108:{0|0x3F800000|0xBF13CD3A}
PON_FUNC(0x0019B1F0) void hkConvexVerticesShape::getSupportingVertex(const hkVector4& direction, hkVector4& vertex) const {
    const hkFourTransposedPoints* block = m_rotatedVertices.m_data;
    int numVertices = m_rotatedVertices.m_size << 2;
    hkQuadReal best = hkQuadSplat(-3.40282346638528859812e+38f);
    int bestIndex = 0;
    if (numVertices > 0) {
        hkQuadReal dz = hkQuadSplat(direction.m_quad[2]);
        hkQuadReal dy = hkQuadSplat(direction.m_quad[1]);
        hkQuadReal dx = hkQuadSplat(direction.m_quad[0]);
        for (int i = 0; i < numVertices; i += 4, block++) {
            hkVector4 dots;
            dots.m_quad = (dx * block->m_x.m_quad + dy * block->m_y.m_quad) + dz * block->m_z.m_quad;
            int mask = hkQuadSignMask(__builtin_ia32_cmpltps(best, dots.m_quad));
            if (mask) {
                const f32* d = (const f32*)&dots;
                int lane = hkConvexVertices_bestLane(d, mask);
                bestIndex = i + lane;
                best = hkQuadSplat(d[lane]);
            }
        }
    }
    const hkFourTransposedPoints& b = m_rotatedVertices.m_data[bestIndex >> 2];
    int lane = bestIndex & 3;
    u32* out = (u32*)&vertex;
    out[0] = ((const u32*)&b.m_x)[lane];
    out[1] = ((const u32*)&b.m_y)[lane];
    out[2] = ((const u32*)&b.m_z)[lane];
    out[3] = (u32)bestIndex | 0x3F000000;
}

// Slot 13: the vertices of ids (vertex indices), each with its id in w.
// PON_TEST: conv=thiscall args=ptr,{0|1|3|4|6|9|-1},ptr ret=void use=cvs
// PON_TEST: poke=0x40000100:{0x00070000|0x00030005|0x00010002} poke=0x40000104:{0x00060004|0x00000007}
// PON_TEST: poke=0x40000108:{0x00020001|0x00040003} poke=0x4000010C:{0x00000006|0x00050007} poke=0x40000110:{0x00030000|0x00010006}
PON_FUNC(0x0019B3C0) void hkConvexVerticesShape::convertVertexIdsToVertices(const u16* ids, int numIds,
                                                                          hkVector4* vertices) const {
    for (int i = 0; i < numIds; i++) {
        u32 id = ids[i];
        const hkFourTransposedPoints& b = m_rotatedVertices.m_data[(s32)id >> 2];
        u32* out = (u32*)&vertices[i];
        out[0] = ((const u32*)&b.m_x)[id & 3];
        out[1] = ((const u32*)&b.m_y)[id & 3];
        out[2] = ((const u32*)&b.m_z)[id & 3];
        out[3] = id | 0x3F000000;
    }
}

// Slot 8: the ray clipped by the planes (from the last): entering planes raise
// the near fraction (-1 at first) and give the normal, leaving planes lower the
// far fraction (the output's at first); a ray outside one plane at both ends
// misses, a ray that starts inside (near fraction < 0) too. A hit gives the near
// fraction and key -1.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=ptr use=cvs use=planes seeds=400
// PON_TEST: poke=0x40100100:{0x40000000|0|0xC0000000|0x3F000000|0x40400000} poke=0x40100104:{0|0x40400000|0xBF800000|0x3E800000}
// PON_TEST: poke=0x40100108:{0|0x3F800000|0xC0400000|0x40800000} poke=0x4010010C:0
// PON_TEST: poke=0x40100110:{0xC0000000|0|0x40000000|0x3E800000} poke=0x40100114:{0|0xC0400000|0x3F800000|0x40400000}
// PON_TEST: poke=0x40100118:{0|0xBF800000|0x40400000} poke=0x4010011C:0
// PON_TEST: poke=0x40200114:{0x3F800000|0x3F000000|0x3E800000}
PON_FUNC(0x0019B550) hkBool* hkConvexVerticesShape::castRay(hkBool* result, const hkShapeRayCastInput& input,
                                                            hkShapeRayCastOutput& output) const {
    f32 tEnter = -1.0f;
    f32 tExit = output.m_hitFraction;
    hkVector4 normal;
    int i = m_planeEquations.m_size - 1;
    if (i < 0) {
        result->m_bool = 0;
        return result;
    }
    hkQuadReal from = input.m_from.m_quad;
    hkQuadReal to = input.m_to.m_quad;
    const hkVector4* plane = &m_planeEquations.m_data[i];
    for (; i >= 0; i--, plane--) {
        hkQuadReal p = plane->m_quad;
        hkQuadReal pf = p * from;
        f32 distFrom = (pf[1] + pf[0]) + (pf[2] + p[3]);
        hkQuadReal pt = p * to;
        f32 distTo = (pt[1] + pt[0]) + (pt[2] + p[3]);
        if (distFrom < 0.0f) {
            if (distTo < 0.0f)
                continue;
            x87 t = (x87)distFrom / ((x87)distFrom - distTo);
            if (!(tExit < t))
                tExit = (f32)t;
        } else {
            if (!(distTo < 0.0f)) {
                result->m_bool = 0;
                return result;
            }
            x87 t = (x87)distFrom / ((x87)distFrom - distTo);
            if (tEnter <= t) {
                tEnter = (f32)t;
                normal.m_quad = p;
            }
        }
        if (tExit < tEnter) {
            result->m_bool = 0;
            return result;
        }
    }
    if (tEnter < 0.0f) {
        result->m_bool = 0;
        return result;
    }
    output.m_normal = normal;
    output.m_hitFraction = tEnter;
    output.m_shapeKey = (u32)-1;
    result->m_bool = 1;
    return result;
}

// The AABB of the box around `center` with `halfExtents` under the transform:
// the box's extent along each world axis plus the radius, around the
// transformed centre.
// PON_TEST: args=ptr,ptr,ptr,float,ptr ret=void seeds=150
// PON_TEST: poke=0x40000100:{0x3F800000|0x3F3504F3|0xBF800000|0x4CBEBC20} poke=0x40000104:{0|0x3F3504F3|0x3E800000}
// PON_TEST: poke=0x40000108:{0|0x3DCCCCCD|0xBF000000} poke=0x40000110:{0|0xBF3504F3|0x3F800000|0xCCBEBC20}
// PON_TEST: poke=0x40000114:{0x3F800000|0x3F3504F3|0} poke=0x40000118:{0|0x3E4CCCCD} poke=0x40000120:{0|0x3F800000}
// PON_TEST: poke=0x40000124:{0|0xBF800000|0x3F000000} poke=0x40000128:{0x3F800000|0x3F3504F3}
// PON_TEST: poke=0x40000130:{0|0x41200000|0xC0000000} poke=0x40000134:{0|0x3F800000} poke=0x40000138:{0x42C80000|0}
// PON_TEST: poke=0x40100100:{0x3F800000|0x40000000|0x3E800000} poke=0x40100104:{0x3F000000|0x3F800000}
// PON_TEST: poke=0x40100108:{0x40000000|0x3DCCCCCD} poke=0x40200100:{0x3F800000|0|0xC1200000|0x4B000001}
// PON_TEST: poke=0x40200104:{0|0x3F000000|0xBF800000} poke=0x40200108:{0x40000000|0|0x3DCCCCCD}
PON_FUNC(0x0019B6C0) void hkAabbUtil_calcAabbWithCenter(const hkTransform& localToWorld, const hkVector4& halfExtents,
                                                        const hkVector4& center, f32 extraRadius, hkAabb& out) {
    hkQuadReal h = halfExtents.m_quad;
    hkQuadReal z = hkQuadAbs(HK_SPLAT(h, 2) * localToWorld.m_rotation[2].m_quad) + hkQuadSplat(extraRadius);
    hkQuadReal y = hkQuadAbs(HK_SPLAT(h, 1) * localToWorld.m_rotation[1].m_quad);
    hkQuadReal x = hkQuadAbs(HK_SPLAT(h, 0) * localToWorld.m_rotation[0].m_quad);
    hkQuadReal extent = (x + y) + z;
    out.m_max.m_quad = extent;
    out.m_min.m_quad = hkQuadNeg(extent);
    hkQuadReal c = center.m_quad;
    hkQuadReal cz = localToWorld.m_rotation[2].m_quad * HK_SPLAT(c, 2) + localToWorld.m_translation.m_quad;
    hkQuadReal cy = localToWorld.m_rotation[1].m_quad * HK_SPLAT(c, 1);
    hkQuadReal cx = localToWorld.m_rotation[0].m_quad * HK_SPLAT(c, 0);
    hkQuadReal worldCenter = (cx + cy) + cz;
    out.m_max.m_quad = out.m_max.m_quad + worldCenter;
    out.m_min.m_quad = out.m_min.m_quad + worldCenter;
}

// Slot 11: the vertices as spheres of the shape's radius.
// PON_TEST: conv=thiscall args=ptr ret=ptr use=cvs
PON_FUNC(0x0019B7A0) hkVector4* hkConvexVerticesShape::getCollisionSpheres(hkVector4* spheres) const {
    for (int i = 0; i < m_numVertices; i++) {
        const hkFourTransposedPoints& b = m_rotatedVertices.m_data[i >> 2];
        hkVector4 s;
        u32* p = (u32*)&s;
        p[0] = ((const u32*)&b.m_x)[i & 3];
        p[1] = ((const u32*)&b.m_y)[i & 3];
        p[2] = ((const u32*)&b.m_z)[i & 3];
        p[3] = *(const u32*)&m_radius;
        spheres[i] = s;
    }
    return spheres;
}

// Slot 6: the vertices' box under the transform, grown by the tolerance plus
// the radius.
// PON_TEST: conv=thiscall args=ptr,float,ptr ret=void use=cvs deref=0x0019B6C0:1:32
PON_FUNC(0x0019B910) void hkConvexVerticesShape::getAabb(const hkTransform& localToWorld, f32 tolerance, hkAabb& out) {
    hkAabbUtil_calcAabbWithCenter(localToWorld, m_aabbHalfExtents, m_aabbCenter, (f32)((x87)tolerance + m_radius), out);
}

// dst = src for arrays of vectors as the library inlines it (exact capacity,
// memory class 0x12).
static inline void hkConvexVertices_copyVectors(hkArray<hkVector4>& dst, const hkArray<hkVector4>& src) {
    int cap = dst.m_capacityAndFlags;
    if ((cap & 0x7FFFFFFF) < src.m_size) {
        if (cap >= 0)
            g_hkMemory_0037B1A0->deallocateChunk(dst.m_data, (cap & 0x7FFFFFFF) << 4, HK_MEMCLASS_ARRAY);
        dst.m_data = (hkVector4*)g_hkMemory_0037B1A0->allocateChunk(src.m_size << 4, HK_MEMCLASS_ARRAY);
        dst.m_capacityAndFlags = src.m_size;
    }
    dst.m_size = src.m_size;
    int n = src.m_size;
    const hkVector4* s = src.m_data;
    hkVector4* d = dst.m_data;
    for (int i = 0; i < n; i++)
        d[i] = s[i];
}

// The info: the convex info, the planes and the vertices (w 0). (The part 2
// reflection helper 0x001A4160 calls it.)
// PON_TEST: conv=thiscall args=ptr ret=void use=cvs use=mem stub=0x00199F60:this
// PON_TEST: poke=0x40000114:{0x4D000000|0} poke=0x4000011C:{8|2|0x80000004|0} stub=0x00182EE0:{0x4D200000}
// PON_TEST: poke=0x40000108:0x4D400000 poke=0x40000110:{0x80000010|2|0} poke=0x0037B1A0:0x4E000000
PON_FUNC(0x0019B940) void hkConvexVerticesShape::getCinfo(hkConvexVerticesShapeCinfo& info) const {
    hkConvexShape::getCinfo(info);
    hkConvexVertices_copyVectors(info.m_planeEquations, m_planeEquations);
    hkArray<hkVector4>& vertices = info.m_vertices;
    hkArraySetSizeS(vertices, m_numVertices);
    for (int i = 0; i < m_numVertices; i++) {
        const hkFourTransposedPoints& b = m_rotatedVertices.m_data[i / 4];
        int lane = i & 3;
        hkVector4 v;
        u32* p = (u32*)&v;
        p[2] = ((const u32*)&b.m_z)[lane];
        p[1] = ((const u32*)&b.m_y)[lane];
        p[0] = ((const u32*)&b.m_x)[lane];
        p[3] = 0;
        vertices.m_data[i] = v;
    }
}

// Copies the vertices into blocks of four (the last block padded with the last
// vertex) and computes their box.
// PON_TEST: conv=thiscall args=ptr,{12|16|20},{1|3|4|5|8|9} ret=void use=cvs seeds=100
// PON_TEST: stub=0x00184D20:{0} poke=0x4F000138:{0x80000003|2|0x80000001}
// PON_TEST: out=0x001A4070:3@0:{0xBF800000|0|0xC0000000} out=0x001A4070:3@4:{0xBF000000|0x3E800000}
// PON_TEST: out=0x001A4070:3@8:{0|0xC1200000} out=0x001A4070:3@12:{0|0x3F800000}
// PON_TEST: out=0x001A4070:3@16:{0x3F800000|0x40000000} out=0x001A4070:3@20:{0x3F000000|0x3F800000}
// PON_TEST: out=0x001A4070:3@24:{0x41200000|0x3DCCCCCD} out=0x001A4070:3@28:{0|0x3F800000}
PON_FUNC(0x0019BB10) void hkConvexVerticesShape::copyVertexData(const f32* vertices, int striding, int numVertices) {
    int padded = (numVertices + 3) & ~3;
    int numBlocks = padded / 4;
    m_numVertices = numVertices;
    hkArraySetSizeS(m_rotatedVertices, numBlocks);
    const u8* v = (const u8*)vertices;
    int i = 0;
    for (; i < numVertices; i++) {
        hkFourTransposedPoints& b = m_rotatedVertices.m_data[(u32)i >> 2];
        ((u32*)&b.m_x)[i & 3] = ((const u32*)v)[0];
        ((u32*)&b.m_y)[i & 3] = ((const u32*)v)[1];
        ((u32*)&b.m_z)[i & 3] = ((const u32*)v)[2];
        v += striding;
    }
    v -= striding;
    for (; i < padded; i++) {
        hkFourTransposedPoints& b = m_rotatedVertices.m_data[i >> 2];
        ((u32*)&b.m_x)[i & 3] = ((const u32*)v)[0];
        ((u32*)&b.m_y)[i & 3] = ((const u32*)v)[1];
        ((u32*)&b.m_z)[i & 3] = ((const u32*)v)[2];
    }
    hkAabb aabb;
    hkAabbUtil_calcAabbOfPoints_001A4070(vertices, numVertices, striding, aabb);
    m_aabbCenter.m_quad = aabb.m_min.m_quad + aabb.m_max.m_quad;
    m_aabbCenter.m_quad = hkQuadSplat(0.5f) * m_aabbCenter.m_quad;
    m_aabbHalfExtents.m_quad = aabb.m_max.m_quad - aabb.m_min.m_quad;
    m_aabbHalfExtents.m_quad = hkQuadSplat(0.5f) * m_aabbHalfExtents.m_quad;
}

// The game's constructor: the default radius, the planes, the vertices.
// The original's release of the planes' old storage cannot run (the capacity
// word was just set to 0x80000000, "not owned"): dead=0x0019BE14-0x0019BE25.
// PON_TEST: conv=thiscall args=ptr,{1|5},{12|16},ptr ret=ptr use=mem dead=0x0019BE14-0x0019BE25
// PON_TEST: poke=0x002E4784:{0x3D4CCCCD|0x3C23D70A} poke=0x40300100:0x4D000000 poke=0x40300104:{0|2|3}
// PON_TEST: stub=0x00182EE0:{0x4D200000}
PON_FUNC(0x0019BD90) hkConvexVerticesShape::hkConvexVerticesShape(hkStridedVertices vertices,
                                                                  const hkArray<hkVector4>& planeEquations) {
    m_radius = g_hkConvexShapeDefaultRadius_002E4784;
    m_userData = 0;
    m_rotatedVertices.m_data = m_rotatedVerticesStorage;
    m_rotatedVertices.m_size = 0;
    m_rotatedVertices.m_capacityAndFlags = (s32)0x80000003;
    m_planeEquations.m_data = NULL;
    m_planeEquations.m_size = 0;
    m_planeEquations.m_capacityAndFlags = (s32)0x80000000;
    hkConvexVertices_copyVectors(m_planeEquations, planeEquations);
    copyVertexData(vertices.m_vertices, vertices.m_striding, vertices.m_numVertices);
}

// From an info (the part 2 reflection helper 0x001A4180 builds it in place).
// Same dead release: dead=0x0019BF2F-0x0019BF40.
// PON_TEST: conv=thiscall args=ptr ret=ptr use=mem dead=0x0019BF2F-0x0019BF40
// PON_TEST: poke=0x40000100:{0|3} poke=0x40000104:{0x3D4CCCCD|0} poke=0x40000108:0x4D400000 poke=0x4000010C:{0|4|5}
// PON_TEST: poke=0x40000114:0x4D000000 poke=0x40000118:{0|2|3} stub=0x00182EE0:{0x4D200000}
PON_FUNC(0x0019BEA0) hkConvexVerticesShape::hkConvexVerticesShape(const hkConvexVerticesShapeCinfo& info) {
    m_userData = info.m_userData;
    m_radius = info.m_radius;
    m_rotatedVertices.m_data = m_rotatedVerticesStorage;
    m_rotatedVertices.m_size = 0;
    m_rotatedVertices.m_capacityAndFlags = (s32)0x80000003;
    m_planeEquations.m_data = NULL;
    m_planeEquations.m_size = 0;
    m_planeEquations.m_capacityAndFlags = (s32)0x80000000;
    hkConvexVertices_copyVectors(m_planeEquations, info.m_planeEquations);
    copyVertexData((const f32*)info.m_vertices.m_data, 0x10, info.m_vertices.m_size);
}

// Frees the owned storage of the planes and the blocks, then ~hkSerializable
// (out of line). The deleting destructor 0x0019BFC0 is compiler-generated
// (config/generated_functions.d/hkConvexVerticesShape.tsv).
// PON_TEST: conv=thiscall ret=void use=mem poke=0x4F000100:0x002B1658
// PON_TEST: poke=0x4F0001D4:0x4D000000 poke=0x4F0001DC:{4|0x80000004|0} poke=0x4F000130:0x4D100000 poke=0x4F000138:{2|0x80000003|5}
PON_FUNC(0x0019BFF0) hkConvexVerticesShape::~hkConvexVerticesShape() {
    if (m_planeEquations.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(m_planeEquations.m_data,
                                             (m_planeEquations.m_capacityAndFlags & 0x7FFFFFFF) << 4, HK_MEMCLASS_ARRAY);
    if (m_rotatedVertices.m_capacityAndFlags >= 0)
        g_hkMemory_0037B1A0->deallocateChunk(m_rotatedVertices.m_data,
                                             (m_rotatedVertices.m_capacityAndFlags & 0x7FFFFFFF) * 0x30,
                                             HK_MEMCLASS_ARRAY);
}
