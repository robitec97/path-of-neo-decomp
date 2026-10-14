// SX2CollisionMesh.cpp - Z:\M3\Code\Matrix\Shared\havok\SX2CollisionMesh.cpp
// (0x000FF84A-0x00100BA3): the level's collision mesh, its quantized AABB tree
// and their ray / AABB queries.
//
// Bounds: the __FILE__ string 0x0029F168 (tracked new in 0x00100470 and
// 0x00100691); .rdata from the per-file FLT_EPSILON / FLT_MAX / pi copies at
// 0x0029EFE8 to 0x0029F1AB (vftables of hkBvTreeShape, SX2CollisionMesh,
// SX2BvTreeShape, hkShape, hkConvexShape, hkTriangleShape, the string,
// ".mop_%d" and -32767); the next triple (0x0029F1AC) starts the breakable
// constraint file, whose code begins at 0x00100BA4. The code starts with
// hkShape's out-of-line destructor and Havok header code. .bss 0x0030BE20
// (query masks, used by SX2CharacterController.cpp too), 0x0030BE30 and the
// default material 0x0030BE38 belong to this object. See SX2CollisionMesh.h.
#include "Matrix/Shared/havok/SX2CollisionMesh.h"

#include "Matrix/Shared/havok/SX2RigidBody.h"
#include "unknown/GamePointers.h"
#include <pon/crt.h>

extern "C" {
int sprintf(char* buffer, const char* format, ...);
char* strtok(char* string, const char* delimiters);
double floor(double x);
}

inline void* operator new(unsigned int, void* where) throw() {
    return where;
}

// Game <-> Havok coordinates (SX2CharacterController.cpp).
hkVector4* GameToHavokPoint(hkVector4* result, const hkVector4* v);       // 0x000FCABB
hkVector4* HavokToGameDirection(hkVector4* result, const hkVector4* v);   // 0x000FE23F
// hkArray growth (library): room for at least one more element.
void hkArray_reserveMore_00184D90(void* array, int elementSize);
PON_REF(0x00184D90, &hkArray_reserveMore_00184D90);
// MSVC's vector constructor iterator and the folded empty constructor.
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
void EmptyCtor_000FA33B();
PON_REF(0x000FA33B, &EmptyCtor_000FA33B);
// Loads a file whole (SG_ShaderManager_Xbox.cpp's name).
void* File_Incbin_001576CD(const char* name, bool inWad, bool a3);
PON_REF(0x001576CD, &File_Incbin_001576CD);
// The platform's free callback (platform interface +0xE84).
extern void (*g_pfnPlatformFree_002EFB0C)(void* p);
PON_REF(0x002EFB0C, &g_pfnPlatformFree_002EFB0C);
// Havok library function called with false after the mesh is built (cdecl,
// one byte argument; meaning unknown).
void hkLib_Fn_001950E0(bool flag);
PON_REF(0x001950E0, &hkLib_Fn_001950E0);

static const char kFile[] = "Z:\\M3\\Code\\Matrix\\Shared\\havok\\SX2CollisionMesh.cpp";

static inline s32 FloatBits(f32 f) {
    s32 i;
    __builtin_memcpy(&i, &f, 4);
    return i;
}

// ---- test fixtures --------------------------------------------------------------
// "mem": the Havok memory manager is the pool allocator (real vftable).
// PON_FIXTURE mem: poke=0x0037B1A0:0x4E000000 poke=0x4E000000:0x002B045C
// "mesh": an SX2BvTreeShape at `this` over a mesh at 0x4E800000 with four
// vertices (0x4E900000) and two triangles (indices 0x4EA00000).
// PON_FIXTURE mesh: poke=0x4F000114:0x4E900000 poke=0x4F000118:0x4EA00000 poke=0x4F000128:0x4E800000
// PON_FIXTURE mesh: poke=0x4F00010C:0x4E800000 poke=0x4E800120:0x4E900000 poke=0x4E800124:0x4EA00000
// PON_FIXTURE mesh: poke=0x4EA00000:0 poke=0x4EA00004:{1|2} poke=0x4EA00008:{2|1} poke=0x4EA0000C:{3|0}
// PON_FIXTURE mesh: poke=0x4EA00010:{2|3} poke=0x4EA00014:1
// PON_FIXTURE mesh: poke=0x4E900000:{0|0x3F800000|0xC0000000} poke=0x4E900004:{0|0xBF000000} poke=0x4E900008:{0|0x40400000}
// PON_FIXTURE mesh: poke=0x4E90000C:{0x3F800000|0x40000000|0} poke=0x4E900010:{0|0x3E800000} poke=0x4E900014:{0|0x3F800000|0xBF800000}
// PON_FIXTURE mesh: poke=0x4E900018:{0|0x3F000000} poke=0x4E90001C:{0x3F800000|0x40800000} poke=0x4E900020:{0x3F800000|0}
// PON_FIXTURE mesh: poke=0x4E900024:{0x40000000|0xC0400000} poke=0x4E900028:{0x3F800000|0x3DCCCCCD} poke=0x4E90002C:{0|0x7FC00000}

// ---- Havok header code ---------------------------------------------------------------
// hkShape's out-of-line destructor (`jmp ~hkSerializable`; inlined elsewhere,
// e.g. ~hkBvTreeShape calls ~hkSerializable directly). Written out as a
// function: clang replaces an empty inline destructor by its base's and emits
// no copy.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x000FF84A) void __thiscall hkShape_Destructor(hkShape* self) {
    self->hkSerializable::~hkSerializable();
}

// hkShape's deleting destructor (slot 0 of the hkShape, hkConvexShape and
// hkTriangleShape vftables): the out-of-line destructor, then the class
// operator delete (memory class 0x22). Written out with the destructor above.
// PON_TEST: conv=thiscall args={0|1} ret=ptr use=mem poke=0x4F000104:{0x40|0x8040}
PON_FUNC(0x000FFAE6) void* __thiscall hkShape_DeletingDtor(hkShape* self, u32 flags) {
    hkShape_Destructor(self);
    if (flags & 1)
        hkShape::operator delete(self);
    return self;
}

// Touching boxes overlap; only x, y and z are compared (SSE compare masks).
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr seeds=200
// PON_TEST: poke=0x4F000100:{0|0x3F800000|0xBF800000|0x7FC00000} poke=0x4F000104:{0|0x40000000|0x3F800000}
// PON_TEST: poke=0x4F000108:{0|0xC0000000|0x3F000000} poke=0x4F000110:{0x3F800000|0x40000000|0}
// PON_TEST: poke=0x4F000114:{0x40000000|0x3F800000} poke=0x4F000118:{0x3F800000|0x40400000|0x7FC00000}
// PON_TEST: poke=0x40100100:{0|0x3F800000|0x40400000} poke=0x40100104:{0|0x3F800000|0x40800000}
// PON_TEST: poke=0x40100108:{0|0xBF800000|0x3F800000} poke=0x40100110:{0x3F800000|0x40000000|0xBF800000}
// PON_TEST: poke=0x40100114:{0x40000000|0x3F800000|0} poke=0x40100118:{0x3F800000|0x40000000|0xBF000000}
PON_FUNC(0x000FF84F) hkBool* hkAabb::overlaps(hkBool* result, const hkAabb& other) const {
    if ((__builtin_ia32_movmskps(__builtin_ia32_cmpleps(m_min.m_quad, other.m_max.m_quad)) & 7) == 7 &&
        (__builtin_ia32_movmskps(__builtin_ia32_cmpleps(other.m_min.m_quad, m_max.m_quad)) & 7) == 7)
        result->m_bool = true;
    else
        result->m_bool = false;
    return result;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x4F000114:{0x3F800000|0x3F7FFFFF|0|0x7FC00000|0x40000000|0xBF800000}
PON_FUNC(0x000FF899) hkBool* hkShapeRayCastOutput::hasHit(hkBool* result) const {
    result->m_bool = m_hitFraction < 1.0f;
    return result;
}

// Releases the child shape, then ~hkShape (~hkSerializable).
// PON_TEST: conv=thiscall ret=void poke=0x4F00010C:0x40100100 poke=0x40100106:{1|2|0x100}
// PON_TEST: poke=0x40100100:0x4E100000 poke=0x4E100000:0x0016F10B
PON_FUNC(0x000FF8B6) hkBvTreeShape::~hkBvTreeShape() {
    m_childShape->removeReference();
}

// ---- SX2CollisionMesh helpers ----------------------------------------------------------
// A triangle is skipped when its material group has an excluded bit, or (with
// include bits) when its sub-material has one of them.
// PON_TEST: args=int,ptr,ptr ret=bool poke=0x40100128:0x4E100000 poke=0x40200100:{0|0x10|3}
// PON_TEST: poke=0x40200104:{0|1|0x30} stub=0x000AB993:0x4E200000 poke=0x4E200050:{0|1|0x20|0x31}
// PON_TEST: out=0x000AB993:3:{0|0x4E300000|0x4E300000} poke=0x4E300038:{0|1|2|0x10}
PON_FUNC(0x000FF8FD) bool SX2CollisionMesh_IsTriangleEnabled(u32 triangle, const SX2CollisionMesh* mesh,
                                                             const SX2CollisionMask* mask) {
    SX2SurfaceMaterial* material = NULL;
    u32 include = mask->m_include;
    u32 group, index;
    SX2MaterialGroup* record =
        SX2DecodeMaterial_000AB993(mesh->m_materials[triangle], &group, &index, include ? &material : NULL);
    if (record->m_flags & mask->m_exclude)
        return false;
    if (material)
        return (material->m_flags & include) == 0;
    return true;
}

// Frees the arrays it copied, or the preloaded file the arrays point into.
// The tree is not released.
// PON_TEST: conv=thiscall ret=void poke=0x4F000118:{0|1|0x100} poke=0x4F00011C:{0|0x40100100}
// PON_TEST: poke=0x002EFB0C:0x0004696D poke=0x4F000104:{0x34|0x8034}
PON_FUNC(0x000FF95A) SX2CollisionMesh::~SX2CollisionMesh() {
    if (m_ownsArrays) {
        ::operator delete(m_materials);
        ::operator delete(m_vertices);
        ::operator delete(m_indices);
        ::operator delete(m_materials2);
    } else if (m_fileData) {
        g_pfnPlatformFree_002EFB0C(m_fileData);
    }
}
// 0x000FF9C7 is the deleting destructor (memory class 0x22, generated_functions.d).

// Keys run 0 .. numTriangles - 1, then -1.
// PON_TEST: conv=thiscall args={0|1|2|5|-1|-2} ret=int poke=0x4F00010C:{0|1|3|6|0xFFFFFFFF}
PON_FUNC(0x000FF9EF) u32 SX2CollisionMesh::getNextKey(u32 key) {
    key++;
    if (key >= m_numTriangles)
        key = (u32)-1;
    return key;
}

// PON_TEST: conv=thiscall ret=int
PON_FUNC(0x000FF9FF) s32 SX2CollisionMesh::getType() {
    return 11;
}

// PON_TEST: conv=thiscall args=ptr ret=int seeds=200
// PON_TEST: poke=0x4F000100:{0|0x00050003|0xFFFF0010} poke=0x4F000104:{0x00070002|0x8000FFFF|0}
// PON_TEST: poke=0x4F000108:{0x00030004|0x7FFF0001|0} poke=0x40000100:{0x00040002|0|0x00100010}
// PON_TEST: poke=0x40000104:{0x00060001|0xFFFF0005|0} poke=0x40000108:{0x00050005|0x00010002|0x80000000}
PON_FUNC(0x000FFA03) s32 SX2BvNode::Overlaps(const SX2QuantizedAabb* box) const {
    return (m_box.m_max[2] - box->m_min[2]) | (m_box.m_max[1] - box->m_min[1]) |
           (box->m_max[2] - m_box.m_min[2]) | (box->m_max[1] - m_box.m_min[1]) |
           (m_box.m_max[0] - box->m_min[0]) | (box->m_max[0] - m_box.m_min[0]);
}

// Frees the nodes it copied, then ~hkBvTreeShape.
// PON_TEST: conv=thiscall ret=void poke=0x4F000110:{0|1|0x100}
PON_FUNC(0x000FFA52) SX2BvTreeShape::~SX2BvTreeShape() {
    if (m_ownsNodes)
        ::operator delete(m_nodes);
}

// The mesh's AABB, without the tolerance.
// PON_TEST: conv=thiscall args=ptr,float,ptr ret=void poke=0x4F000128:0x40300100 poke=0x40300100:0x4E300000
// PON_TEST: poke=0x4E300018:0x5A300018
PON_FUNC(0x000FFA72) void SX2BvTreeShape::getAabb(const hkTransform& localToWorld, f32, hkAabb& out) {
    m_mesh->getAabb(localToWorld, 0.0f, out);
}

// Decodes the node's material (the result is not used) and accepts the node.
// PON_TEST: conv=thiscall args=ptr,ptr ret=bool poke=0x4000010C:{0|0x80000005|0xFFFFFFFF|0x7FFFFFFF}
PON_FUNC(0x000FFA8B) bool SX2BvTreeShape::IsNodeEnabled(const SX2BvNode* node, const SX2CollisionMask*) const {
    u32 group, index;
    SX2DecodeMaterial_000AB993(node->m_material & 0x7FFFFFFF, &group, &index, NULL);
    return true;
}

// The default material: four zero floats and one zeroed entry (through the
// vector constructor iterator, as for an array member).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000FFAB3) SX2SurfaceMaterial::SX2SurfaceMaterial() {
    m_3C[0] = 0.0f;
    m_3C[1] = 0.0f;
    m_3C[2] = 0.0f;
    m_3C[3] = 0.0f;
    VectorConstructorIterator_00011087(m_D0, sizeof(SX2MaterialEntry), 1, (void*)&SX2MaterialEntry_Ctor_000A888B);
}

// PON_TEST: conv=thiscall args=ptr ret=ptr poke=0x40000106:{1|5}
PON_FUNC(0x000FFB0E) hkBvTreeShape::hkBvTreeShape(hkShape* child) : m_userData(0), m_childShape(child) {
    child->addReference();
}
// 0x000FFB2E is hkBvTreeShape's deleting destructor (memory class 0x22).

// Casts query->start -> query->end (game space) through the world with the
// two masks (each | 0x1000) as ray user data. A hit records the fraction (also
// without a hit), the game-space normal and, for a mesh triangle, its material
// group, sub-material, triangle, second material word and normal again; for
// other objects the hit object's loaded object (SX2RigidBody slot 12).
// Arguments 3 and 4 are not used.
// PON_FIXTURE ray: conv=thiscall args=ptr,ptr,int,int,int,int ret=void seeds=200
// PON_FIXTURE ray: execute=0x000FCABB execute=0x000FE23F
// PON_FIXTURE ray: poke=0x40100120:{0x3F800000|0xC2C80000|0} poke=0x40100124:{0x40000000|0x41200000}
// PON_FIXTURE ray: poke=0x40100128:{0xC0400000|0x3E800000} poke=0x40100130:{0x42C80000|0|0xBF800000}
// PON_FIXTURE ray: poke=0x40100134:{0x3F000000|0xC1200000} poke=0x40100138:{0x40A00000|0x3DCCCCCD}
// PON_FIXTURE ray: out=0x001A6C20:1@0x14:{0x3F800000|0x3F000000|0x3E800000|0|0x7FC00000|0x3F7FFFFF}
// PON_FIXTURE ray: out=0x001A6C20:1@0x10:{0|1|0xFFFFFFFF|3} out=0x001A6C20:1@0:{0x3F800000|0xBF000000}
// PON_FIXTURE ray: out=0x001A6C20:1@4:{0|0x3F000000} out=0x001A6C20:1@8:{0x3E800000|0xBF800000}
// PON_FIXTURE ray: out=0x001A6C20:1@0xC:{0}
// PON_FIXTURE ray: poke=0x4F000128:0x4E200000 poke=0x4F000130:0x4E300000 stub=0x000AB993:{0x4E400000|0x4E500000}
// PON_FIXTURE ray: deref=0x001A6C20:0:0x21 deref=0x001A6C20:1@0x14:4 deref=0x001A6C20:1@0x20:4
// PON_TEST: use=ray
PON_FUNC(0x000FFB56) void SX2CollisionMesh::CastRay(hkWorld* world, SX2RayQuery* query, s32, s32, u32 maskA,
                                                    u32 maskB) {
    hkVector4 point;
    point.m_quad = (hkQuadReal){query->m_start.x, query->m_start.y, query->m_start.z, 1.0f};
    hkVector4 from;
    GameToHavokPoint(&from, &point);
    point.m_quad = (hkQuadReal){query->m_end.x, query->m_end.y, query->m_end.z, 1.0f};
    hkVector4 to;
    GameToHavokPoint(&to, &point);

    SX2WorldRayCastData data;
    data.m_maskA = maskA | 0x1000;
    data.m_maskB = maskB | 0x1000;
    data.m_hit = NULL;
    hkWorldRayCastInput input;
    input.m_from = from;
    input.m_to = to;
    input.m_enableShapeCollectionFilter = 1;
    input.m_userData = &data;
    hkWorldRayCastOutput output;
    output.m_hitFraction = 1.0f;
    output.m_rootCollidable = NULL;
    hkWorld_castRay_001A6C20(world, input, output);

    if (output.m_hitFraction < 1.0f) {
        hkVector4 normal;
        if (output.m_shapeKey != (u32)-1) {
            u32 key = output.m_shapeKey;
            u32 group, index;
            query->m_material = SX2DecodeMaterial_000AB993(m_materials[key], &index, &group, &query->m_surface);
            query->m_triangle = output.m_shapeKey;
            query->m_material2 = m_materials2[key];
            HavokToGameDirection(&normal, &output.m_normal);
            query->m_meshNormal.x = normal.m_quad[0];
            query->m_meshNormal.y = normal.m_quad[1];
            query->m_meshNormal.z = normal.m_quad[2];
        } else {
            query->m_material = data.m_hit->GetLoadedObject();
        }
        HavokToGameDirection(&normal, &output.m_normal);
        query->m_normal.x = normal.m_quad[0];
        query->m_normal.y = normal.m_quad[1];
        query->m_normal.z = normal.m_quad[2];
    }
    query->m_t = output.m_hitFraction;
}

// A triangle built in `buffer` (radius 1/256 instead of Havok's default).
// Original quirk: with a NULL buffer the radius is written to address 0x0C.
// PON_TEST: conv=thiscall args={0|1|0},{0x40100100|0x40100100|0} ret=ptr use=mesh
// PON_TEST: poke=0x4F000124:0x4EA00000 poke=0x4F000120:0x4E900000 poke=0x002E4784:{0x3D4CCCCD|0x3F800000}
PON_FUNC(0x000FFD5C) hkShape* SX2CollisionMesh::getChildShapeInBuffer(u32 key, void* buffer) {
    const u32* triangle = &m_indices[key * 3];
    hkTriangleShape* shape = NULL;
    if (buffer)
        shape = ::new (buffer)
            hkTriangleShape(m_vertices[triangle[0]], m_vertices[triangle[1]], m_vertices[triangle[2]]);
    // (An empty asm hides the NULL case from clang, which would otherwise drop
    // the buffer test because of the store below.)
    __asm__("" : "+r"(shape));
    shape->m_radius = 0.00390625f;
    return shape;
}

// Clips the segment from -> to against a node's box (grid units * m_dequantize,
// max + 1): x max, x min, z max, z min, then tests y. Inside / outside is
// decided on the bits of the float differences (MSVC's integer compares: -0
// counts as negative), as in the original.
// PON_FIXTURE clip: conv=thiscall args=ptr,ptr,ptr ret=bool seeds=600
// PON_FIXTURE clip: poke=0x4F000120:{0x3F800000|0x3E800000|0x40000000}
// PON_FIXTURE clip: poke=0x40000100:{0x00000000|0x0001FFFF|0x00020003|0xFFFE0000}
// PON_FIXTURE clip: poke=0x40000104:{0x00030000|0x00040002|0x0002FFFF|0x00000001}
// PON_FIXTURE clip: poke=0x40000108:{0x00030003|0x00010002|0x00040001|0x00000000}
// PON_FIXTURE clip: poke=0x40100100:{0xBF800000|0x3F800000|0x40800000|0|0x80000000|0x40400000}
// PON_FIXTURE clip: poke=0x40100104:{0x3F000000|0xC0000000|0x40000000|0x3F800000}
// PON_FIXTURE clip: poke=0x40100108:{0x3F800000|0xBF800000|0x40A00000|0x40000000|0}
// PON_FIXTURE clip: poke=0x40200100:{0x40800000|0xBF800000|0x3F000000|0x40A00000|0x80000000}
// PON_FIXTURE clip: poke=0x40200104:{0x40000000|0xC0400000|0x3F800000|0x40800000}
// PON_FIXTURE clip: poke=0x40200108:{0x40000000|0xC0000000|0x40A00000|0x3F000000|0x40400000}
// PON_TEST: use=clip
PON_FUNC(0x000FFE61) bool SX2BvTreeShape::ClipRay(const SX2QuantizedAabb* box, const hkVector4* from,
                                                  const hkVector4* to) const {
    hkVector4 p0 = *from;
    hkVector4 p1 = *to;
    f32 minX = (f32)box->m_min[0] * m_dequantize;
    f32 minY = (f32)box->m_min[1] * m_dequantize;
    f32 minZ = (f32)box->m_min[2] * m_dequantize;
    f32 maxX = (f32)(box->m_max[0] + 1) * m_dequantize;
    f32 maxY = (f32)(box->m_max[1] + 1) * m_dequantize;
    f32 maxZ = (f32)(box->m_max[2] + 1) * m_dequantize;
    f32 ax = p0.m_quad[0], ay = p0.m_quad[1], az = p0.m_quad[2];
    f32 bx = p1.m_quad[0], by = p1.m_quad[1], bz = p1.m_quad[2];

    // x max
    f32 d0 = maxX - ax;
    f32 d1 = maxX - bx;
    if (FloatBits(d0) > 0) {
        if (FloatBits(d1) < 0) {
            f32 t = d0 / (bx - ax);
            by = (by - ay) * t + ay;
            bz = (bz - az) * t + az;
            bx = maxX;
        }
    } else {
        if (FloatBits(d1) <= 0)
            return false;
        f32 t = d0 / (bx - ax);
        ay = (by - ay) * t + ay;
        az = (bz - az) * t + az;
        ax = maxX;
    }
    // x min
    d0 = minX - ax;
    d1 = minX - bx;
    if (FloatBits(d0) >= 0) {
        if (FloatBits(d1) >= 0)
            return false;
        f32 t = d0 / (bx - ax);
        ay = (by - ay) * t + ay;
        az = (bz - az) * t + az;
    } else if (FloatBits(d1) > 0) {
        f32 t = d0 / (bx - ax);
        by = (by - ay) * t + ay;
        bz = (bz - az) * t + az;
    }
    // z max
    d0 = maxZ - az;
    d1 = maxZ - bz;
    if (FloatBits(d0) > 0) {
        if (FloatBits(d1) < 0) {
            f32 t = d0 / (bz - az);
            by = (by - ay) * t + ay;
            bz = maxZ;
        }
    } else {
        if (FloatBits(d1) <= 0)
            return false;
        f32 t = d0 / (bz - az);
        ay = (by - ay) * t + ay;
        az = maxZ;
    }
    // z min
    d0 = minZ - az;
    d1 = minZ - bz;
    if (FloatBits(d0) >= 0) {
        if (FloatBits(d1) >= 0)
            return false;
        f32 t = d0 / (bz - az);
        ay = t * (by - ay) + ay;
    } else if (FloatBits(d1) > 0) {
        f32 t = d0 / (bz - az);
        by = t * (by - ay) + ay;
    }
    // y
    if ((FloatBits(maxY - ay) & FloatBits(maxY - by)) < 0)
        return false;
    return (FloatBits(minY - ay) | FloatBits(minY - by)) <= 0;
}

// Casts against one triangle if it faces the ray (normal . dir < -1e-6): the
// triangle is built in a stack buffer by the mesh (slot 13) and cast with its
// own slot 8.
// Directions of +-1e8 make the association order of the dot product decide
// the facing test for some triangles.
// PON_TEST: conv=thiscall args=ptr,ptr,{0|1},ptr ret=void use=mesh seeds=1000
// PON_TEST: poke=0x40100100:{0x3F800000|0|0xBF800000|0x3E800000|0xBF800000|0xBF800000}
// PON_TEST: poke=0x40100104:{0|0x3F800000|0xBF000000|0x4CBEBC20|0xCCBEBC20|0x4CBEBC20}
// PON_TEST: poke=0x40100108:{0xBF800000|0x3F800000|0|0x3F000000|0x4CBEBC20|0xCCBEBC20|0x4CBEBC20}
// PON_TEST: poke=0x4E800000:0x4E810000 poke=0x4E810034:0x0016F111 stub=0x0016F111:0x40500100
// PON_TEST: poke=0x40500100:0x4E820000 poke=0x4E820020:0x0016F108
PON_FUNC(0x00100168) void SX2BvTreeShape::CastRayTriangle(const hkShapeRayCastInput& input, const hkVector4& dir,
                                                          u32 triangle, hkShapeRayCastOutput& output) const {
    const u32* t = &m_indices[triangle * 3];
    const Vec3& v0 = m_vertices[t[0]];
    const Vec3& v1 = m_vertices[t[1]];
    const Vec3& v2 = m_vertices[t[2]];
    f32 e1x = v1.x - v0.x, e1y = v1.y - v0.y, e1z = v1.z - v0.z;
    f32 e2x = v2.x - v0.x, e2y = v2.y - v0.y, e2z = v2.z - v0.z;
    f32 nx = e1y * e2z - e1z * e2y;
    f32 ny = e1z * e2x - e1x * e2z;
    f32 nz = e1x * e2y - e1y * e2x;
    f32 d = nz * dir.m_quad[2] + (ny * dir.m_quad[1] + nx * dir.m_quad[0]);
    output.m_hitFraction = 1.0f;
    if (d < -1e-6f) {
        hkVector4 buffer[4];
        hkShape* shape = m_mesh->getChildShapeInBuffer(triangle, buffer);
        hkBool hit;
        shape->castRay(&hit, input, output);
    }
}

// Walks the tree (a stack of 64) for the closest triangle hit within the
// masks of input +0x20; the result says whether anything was hit.
// PON_FIXTURE cast: conv=thiscall args=ptr,ptr,ptr ret=ptr seeds=300
// PON_FIXTURE cast: poke=0x4F000124:0x4E700000 poke=0x4F00010C:0x4E800000
// PON_FIXTURE cast: poke=0x4E700010:{1|0x4E700018|5} poke=0x4E700014:{0x4E700030|9|0x4E700018}
// PON_FIXTURE cast: poke=0x4E700028:{0xD|0x4E700030|1} poke=0x4E70002C:{0x11|5}
// PON_FIXTURE cast: poke=0x4E700040:{0x15|0x19} poke=0x4E700044:{0x1D|0x21}
// PON_FIXTURE cast: stub=0x000FFE61:{1|1|0|1} stub=0x000FF8FD:{1|1|0|1|1}
// PON_FIXTURE cast: out=0x00100168:3@0x14:{0x3F000000|0x3E800000|0x3F800000|0x3F400000|0x7FC00000|0x3F7FFFFF}
// PON_FIXTURE cast: out=0x00100168:3@0:{0x3F800000|0} out=0x00100168:3@4:{0x3F000000|0xBF800000}
// PON_FIXTURE cast: out=0x00100168:3@8:{0|0x3E800000} out=0x00100168:3@0xC:{0}
// PON_FIXTURE cast: poke=0x40100100:{0x3F800000|0} poke=0x40100110:{0x40800000|0xBF800000}
// PON_FIXTURE cast: poke=0x40100104:{0x3F000000|0x40000000} poke=0x40100114:{0x40000000|0xC0000000}
// PON_FIXTURE cast: deref=0x00100168:1:16 execute=0x000FF899
// PON_TEST: use=cast
PON_FUNC(0x001002C0) hkBool* SX2BvTreeShape::castRay(hkBool* result, const hkShapeRayCastInput& input,
                                                     hkShapeRayCastOutput& output) const {
    const SX2CollisionMask* mask = input.m_mask;
    hkVector4 dir;
    dir.m_quad = input.m_to.m_quad - input.m_from.m_quad;
    f32 best = 2.0f;
    output.m_hitFraction = 1.0f;
    hkShapeRayCastOutput hit;
    hit.m_hitFraction = 1.0f;
    const SX2BvNode* stack[64];
    s32 count = 1;
    stack[0] = m_nodes;
    do {
        const SX2BvNode* node = stack[--count];
        if (ClipRay(&node->m_box, &input.m_from, &input.m_to)) {
            for (s32 i = 0; i < 2; i++) {
                u32 child = node->m_child[i];
                if (child & 1) {
                    u32 triangle = child >> 2;
                    if (SX2CollisionMesh_IsTriangleEnabled(triangle, (const SX2CollisionMesh*)m_childShape, mask)) {
                        CastRayTriangle(input, dir, triangle, hit);
                        f32 fraction = hit.m_hitFraction;
                        if (fraction < 1.0f && fraction < best) {
                            best = fraction;
                            output.m_normal = hit.m_normal;
                            output.m_hitFraction = fraction;
                            output.m_shapeKey = triangle;
                        }
                    }
                } else {
                    stack[count++] = (const SX2BvNode*)(child & ~3u);
                }
            }
        }
    } while (count != 0);
    return output.hasHit(result);
}

// Builds the tree over `mesh` from the file data: the quantization scale, the
// node count, then the nodes, used in place (`shared`) or copied; child
// node indices are turned into pointers (in place in the shared data too).
// PON_TEST: conv=thiscall args=ptr,ptr,{0|1} ret=ptr seeds=100
// PON_TEST: poke=0x40000120:0x4E900000 poke=0x40000124:0x4EA00000
// PON_TEST: poke=0x40100100:{0x41000000|0x3E800000|0x40400000} poke=0x40100104:{0|1|3}
// PON_TEST: poke=0x40100118:{1|4|8} poke=0x4010011C:{0x15|8} poke=0x40100130:{4|0x19} poke=0x40100134:{0x1D|8}
// PON_TEST: poke=0x40100148:{0x21|4} poke=0x4010014C:{0|0x25}
// PON_TEST: stub=0x00046D5B:{0x4E100000|0x4E100000|0}
PON_FUNC(0x00100470) SX2BvTreeShape::SX2BvTreeShape(SX2CollisionMesh* mesh, const u8* data, bool shared)
    : hkBvTreeShape(mesh) {
    m_mesh = mesh;
    m_indices = mesh->m_indices;
    m_vertices = mesh->m_vertices;
    m_quantize = *(const f32*)data;
    m_dequantize = 1.0f / m_quantize;
    u32 count = *(const u32*)(data + 4);
    const u8* nodes = data + 8;
    if (shared) {
        m_nodes = (SX2BvNode*)nodes;
        m_ownsNodes = 0;
    } else {
        m_ownsNodes = 1;
        u32 size = count * sizeof(SX2BvNode);
        void* p = ::operator new(size, kFile, 0x2A8);
        if (p) {
            VectorConstructorIterator_00011087(p, sizeof(SX2BvNode), count, (void*)&EmptyCtor_000FA33B);
            m_nodes = (SX2BvNode*)p;
        } else {
            m_nodes = NULL;
        }
        memcpy(m_nodes, nodes, size);
    }
    for (u32 i = 0; i < count; i++) {
        u32 child = m_nodes[i].m_child[0];
        if (!(child & 1))
            m_nodes[i].m_child[0] = (u32)&m_nodes[child >> 2];
        child = m_nodes[i].m_child[1];
        if (!(child & 1))
            m_nodes[i].m_child[1] = (u32)&m_nodes[child >> 2];
    }
}
// 0x00100575 is SX2BvTreeShape's deleting destructor (memory class 0x22).

// The triangle's AABB (SSE min / max of its corners, w = 0) against `aabb`.
// PON_TEST: conv=thiscall args=ptr,{0|1} ret=bool use=mesh execute=0x000FF84F deref=0x000FF84F:1:32 seeds=200
// PON_TEST: poke=0x40000100:{0|0xBF800000|0x40000000} poke=0x40000104:{0|0xBF800000|0x3F800000}
// PON_TEST: poke=0x40000108:{0|0xBF800000|0x40800000} poke=0x40000110:{0x3F800000|0|0x40400000}
// PON_TEST: poke=0x40000114:{0x3F800000|0x3F000000} poke=0x40000118:{0x3F800000|0x40400000|0}
PON_FUNC(0x0010059D) bool SX2BvTreeShape::TriangleOverlaps(const hkAabb& aabb, u32 triangle) const {
    const u32* t = &m_indices[triangle * 3];
    const Vec3& a = m_vertices[t[0]];
    const Vec3& b = m_vertices[t[1]];
    const Vec3& c = m_vertices[t[2]];
    hkQuadReal va = (hkQuadReal){a.x, a.y, a.z, 0.0f};
    hkQuadReal vb = (hkQuadReal){b.x, b.y, b.z, 0.0f};
    hkQuadReal vc = (hkQuadReal){c.x, c.y, c.z, 0.0f};
    hkAabb box;
    box.m_min.m_quad = __builtin_ia32_minps(__builtin_ia32_minps(va, vb), vc);
    box.m_max.m_quad = __builtin_ia32_maxps(__builtin_ia32_maxps(va, vb), vc);
    hkBool overlap;
    return aabb.overlaps(&overlap, box)->m_bool != 0;
}

// Loads the level's collision mesh: "<level>.mop_63" (the level name up to its
// first '.'), unless the level already holds the file (+0xE0, then taken
// over). Layout: index count, vertex count, a material word per triangle, the
// indices, the vertices (12 bytes), a second word per triangle, then the AABB
// tree. Arrays are copied out of a loaded file, which is freed afterwards.
// PON_FIXTURE load: conv=thiscall args=ptr ret=ptr seeds=100 use=mem poke=0x002EFB0C:0x0004696D
// PON_FIXTURE load: poke=0x400001E0:{0|0x4E100000} stub=0x001576CD:0x4E200000
// PON_FIXTURE load: poke=0x4E100000:{6|3|0} poke=0x4E100004:{4|2} poke=0x4E200000:{6|9|0} poke=0x4E200004:{4|3}
// PON_FIXTURE load: stub=0x00046D5B:{0x4E300000|0x4E400000|0x4E500000|0x4E600000|0}
// PON_FIXTURE load: stub=0x00100470:this
// PON_TEST: use=load
PON_FUNC(0x00100691) SX2CollisionMesh::SX2CollisionMesh(SX2CollisionMeshSource* source) : m_userData(0) {
    char name[256];
    sprintf(name, "%s", (const char*)g_gamePointers->m_00C);
    strtok(name, ".");
    sprintf(name + strlen(name), ".mop_%d", 63);
    u8* file;
    if (source->m_E0)
        file = source->m_E0;
    else
        file = (u8*)File_Incbin_001576CD(name, true, false);
    u8* p = file;
    m_numIndices = *(u32*)p;
    p += 4;
    m_numVertices = *(u32*)p;
    m_numTriangles = (s32)m_numIndices / 3;
    p += 4;
    bool preloaded;
    if (source->m_E0) {
        m_materials = (u32*)p;
        m_ownsArrays = 0;
        preloaded = true;
        m_fileData = source->m_E0;
    } else {
        preloaded = false;
        u32* a = (u32*)::operator new(m_numTriangles * 4, kFile, 0xE8);
        m_fileData = NULL;
        m_materials = a;
        m_ownsArrays = 1;
        memcpy(a, p, m_numTriangles * 4);
    }
    p += m_numTriangles * 4;
    if (source->m_E0) {
        m_indices = (u32*)p;
    } else {
        m_indices = (u32*)::operator new(m_numIndices * 4, kFile, 0xF8);
        memcpy(m_indices, p, m_numIndices * 4);
    }
    u8* vertices = p + m_numIndices * 4;
    if (source->m_E0) {
        m_vertices = (Vec3*)vertices;
    } else {
        u32 n = m_numVertices;
        void* a = ::operator new(n * 12, kFile, 0x108);
        Vec3* copy;
        if (a) {
            VectorConstructorIterator_00011087(a, 12, n, (void*)&EmptyCtor_000FA33B);
            copy = (Vec3*)a;
        } else {
            copy = NULL;
        }
        m_vertices = copy;
        memcpy(copy, vertices, m_numVertices * 12);
    }
    u8* materials2 = vertices + m_numVertices * 12;
    if (preloaded) {
        m_materials2 = (u32*)materials2;
    } else {
        m_materials2 = (u32*)::operator new(m_numTriangles * 4, kFile, 0x11F);
        memcpy(m_materials2, materials2, m_numTriangles * 4);
    }
    u8* tree = materials2 + m_numTriangles * 4;
    m_bvTree = new SX2BvTreeShape(this, tree, source->m_E0 != NULL);
    if (source->m_E0 == NULL)
        g_pfnPlatformFree_002EFB0C(file);
    else
        source->m_E0 = NULL;
    hkLib_Fn_001950E0(false);
}

// The triangles whose box overlaps `aabb` (nothing while the character
// controller queries): the box is quantized (floor, clamped to +-32767; max
// + 1), the tree walked with a stack of 64; nodes with a material word are
// checked (always accepted), triangles by the global masks (0x0030BE20) and
// their own boxes.
// The original's hkArray reserve before clearing the result is dead:
// `and eax, 0x7FFFFFFF` leaves SF = OF = 0, so the `jge` at 0x00100938 is
// always taken (0x0010093A-0x0010094B never run).
// PON_FIXTURE query: conv=thiscall args=ptr,ptr ret=void seeds=300 dead=0x0010093A-0x0010094B
// PON_FIXTURE query: stub=0x001FBBAF:f{0|1.5|-3|-40000|40000|nan|32766.5|-32767.5|100|-0.0} poke=0x0030BE30:{0|0|0|0|1}
// PON_FIXTURE query: poke=0x4F00011C:{0x41000000|0x3F800000|0x47000000} poke=0x4F000124:0x4E700000 poke=0x4F00010C:0x4E800000
// PON_FIXTURE query: poke=0x40000100:{0xBF800000|0x40200000|0xC7000000|0x7FC00000} poke=0x40000104:{0|0x3F000000|0x48000000}
// PON_FIXTURE query: poke=0x40000108:{0xBE800000|0x40A00000} poke=0x40000110:{0x3F800000|0x40800000|0x47800000|0x7FC00000}
// PON_FIXTURE query: poke=0x40000114:{0x3F000000|0x40000000|0xC8000000} poke=0x40000118:{0x3F800000|0x41000000}
// PON_FIXTURE query: poke=0x40100100:0x4E600000 poke=0x40100104:{0|3} poke=0x40100108:{0|4|0x80000004}
// PON_FIXTURE query: poke=0x4E70000C:{0|0x80000003} poke=0x4E700010:{1|0x4E700018|5} poke=0x4E700014:{0x4E700030|9|0x4E700018}
// PON_FIXTURE query: poke=0x4E700024:{0x80000001|0} poke=0x4E700028:{0xD|0x4E700030|1} poke=0x4E70002C:{0x11|5}
// PON_FIXTURE query: poke=0x4E700040:{0x15|0x19|0} poke=0x4E700044:{0x1D|0x21}
// PON_FIXTURE query: stub=0x000FFA03:{1|1|0|-1|1|5} stub=0x000FFA8B:{1|0|1} stub=0x000FF8FD:{1|1|0|1|1}
// PON_FIXTURE query: stub=0x0010059D:{1|0|1|1}
// PON_TEST: use=query
PON_FUNC(0x00100912) void SX2BvTreeShape::queryAabb(const hkAabb& aabb, hkArray<u32>& hits) const {
    if (g_characterQuery_0030BE30)
        return;
    hits.m_size = 0;
    SX2QuantizedAabb q;
    f32 x = (f32)floor((double)m_quantize * (double)aabb.m_min.m_quad[0]);
    f32 y = (f32)floor((double)aabb.m_min.m_quad[1] * (double)m_quantize);
    f32 z = (f32)floor((double)aabb.m_min.m_quad[2] * (double)m_quantize);
    q.m_min[0] = (s16)(s32)(x > -32767.0f ? x : -32767.0f);
    q.m_min[1] = (s16)(s32)(y > -32767.0f ? y : -32767.0f);
    q.m_min[2] = (s16)(s32)(z > -32767.0f ? z : -32767.0f);
    x = (f32)(floor((double)aabb.m_max.m_quad[0] * (double)m_quantize) + 1.0);
    y = (f32)(floor((double)aabb.m_max.m_quad[1] * (double)m_quantize) + 1.0);
    z = (f32)(floor((double)aabb.m_max.m_quad[2] * (double)m_quantize) + 1.0);
    q.m_max[0] = (s16)(s32)(32767.0f > x ? x : 32767.0f);
    q.m_max[1] = (s16)(s32)(32767.0f > y ? y : 32767.0f);
    q.m_max[2] = (s16)(s32)(32767.0f > z ? z : 32767.0f);

    const SX2BvNode* stack[64];
    s32 count = 1;
    stack[0] = m_nodes;
    do {
        const SX2BvNode* node = stack[--count];
        if (!node || node->Overlaps(&q) <= 0)
            continue;
        if ((node->m_material & 0x80000000) && !IsNodeEnabled(node, &g_sx2CollisionMask_0030BE20))
            continue;
        for (s32 i = 0; i < 2; i++) {
            u32 child = node->m_child[i];
            if (child & 1) {
                u32 triangle = child >> 2;
                if (SX2CollisionMesh_IsTriangleEnabled(triangle, (const SX2CollisionMesh*)m_childShape,
                                                       &g_sx2CollisionMask_0030BE20) &&
                    TriangleOverlaps(aabb, triangle)) {
                    if (hits.m_size == (hits.m_capacityAndFlags & 0x7FFFFFFF))
                        hkArray_reserveMore_00184D90(&hits, 4);
                    hits.m_data[hits.m_size] = triangle;
                    hits.m_size++;
                }
            } else {
                stack[count++] = (const SX2BvNode*)(child & ~3u);
            }
        }
    } while (count != 0);
}
