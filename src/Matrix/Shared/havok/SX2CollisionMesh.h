// SX2CollisionMesh.h - Z:\M3\Code\Matrix\Shared\havok\SX2CollisionMesh.cpp
// (0x000FF84A-0x00100BA3): the level's collision mesh as a Havok shape
// collection (RTTI SX2CollisionMesh, vftable 0x0029F034), its quantized AABB
// tree (RTTI SX2BvTreeShape, vftable 0x0029F074, base hkBvTreeShape) and the
// Havok header classes the file emitted (hkShape, hkBvTreeShape,
// hkTriangleShape).
//
// Class names from RTTI; layouts and slots from this file's code. Method and
// field names are descriptive (hypotheses) unless they are Havok's RTTI names.
#pragma once
#include "Matrix/Shared/havok/HavokLib.h"
#include "unknown/Vec3.h"

// The game's tracked operator new (SXAlloc.cpp, 0x00046D5B). Declared
// non-throwing: MSVC tests its result before running a constructor.
void* operator new(unsigned int size, const char* file, int line) throw();

// The include / exclude masks of a collision query (0x0030BE20: the
// character controller's, SX2CharacterController.cpp).
struct SX2CollisionMask {
    u32 m_include;   // 0x00: when set, a triangle's sub-material must have none of these bits (+0x38)
    u32 m_exclude;   // 0x04: a triangle whose material group has one of these bits (+0x50) is skipped
};
extern SX2CollisionMask g_sx2CollisionMask_0030BE20;
PON_REF(0x0030BE20, &g_sx2CollisionMask_0030BE20);
// Set while the character controller queries the world (SX2CharacterController.cpp):
// the AABB tree then reports nothing.
extern u8 g_characterQuery_0030BE30;
PON_REF(0x0030BE30, &g_characterQuery_0030BE30);

// ---- materials (level data; layouts partial) -----------------------------------------
// One 0x14-byte entry of a material (constructor 0x000A888B zeroes it).
struct SX2MaterialEntry {
    u32 m_00[5];
};
void* __thiscall SX2MaterialEntry_Ctor_000A888B(SX2MaterialEntry* self);
PON_REF(0x000A888B, &SX2MaterialEntry_Ctor_000A888B);

// A surface material. The decoder returns a pointer to one for a triangle's
// sub-material, or the default at 0x0030BE38 (constructed at start-up by
// 0x000FFAB3; another instance at 0x0032C5C8). Name hypothesis.
struct SX2SurfaceMaterial {
    SX2SurfaceMaterial();       // 0x000FFAB3
    u8 m_00[0x38];
    u32 m_flags;                // 0x38: tested against SX2CollisionMask::m_include
    f32 m_3C[4];                // 0x3C: zero
    u8 m_4C[0xD0 - 0x4C];
    SX2MaterialEntry m_D0[1];   // 0xD0
};
PON_OFFSET(SX2SurfaceMaterial, m_D0, 0xD0);
PON_SIZE(SX2SurfaceMaterial, 0xE4);

// The material group record (0xF0 bytes in the level's table, GamePointers
// +0x13C -> +0x9C).
struct SX2MaterialGroup {
    u8 m_00[0x50];
    u32 m_flags;   // 0x50: tested against SX2CollisionMask::m_exclude
};

// Decodes a triangle's material word (group = word >> 23, index = word >> 10 &
// 0x1FFF): returns the group record, writes both numbers and, when `material`
// is not NULL, the sub-material (or the default 0x0030BE38). cdecl.
SX2MaterialGroup* SX2DecodeMaterial_000AB993(u32 code, u32* group, u32* index, SX2SurfaceMaterial** material);
PON_REF(0x000AB993, &SX2DecodeMaterial_000AB993);

// ---- Havok ray casts --------------------------------------------------------------------
// The input of a shape ray cast: segment and, at +0x20, the collision masks
// (Shiny's use of the filter info word).
struct hkShapeRayCastInput {
    hkVector4 m_from;                 // 0x00
    hkVector4 m_to;                   // 0x10
    const SX2CollisionMask* m_mask;   // 0x20
};
PON_OFFSET(hkShapeRayCastInput, m_mask, 0x20);

// The result of a shape ray cast.
struct hkShapeRayCastOutput {
    hkVector4 m_normal;     // 0x00
    u32 m_shapeKey;         // 0x10: the triangle hit
    f32 m_hitFraction;      // 0x14: 1 = no hit
    // Whether something was hit (fraction < 1). 0x000FF899.
    hkBool* hasHit(hkBool* result) const;
};
PON_OFFSET(hkShapeRayCastOutput, m_hitFraction, 0x14);

// The user data of a world ray cast (see SX2CollisionFilter.h): the masks the
// filter passes to SX2RigidBody slot 15, and the object hit.
struct SX2WorldRayCastData {
    u32 m_maskA;            // 0x00
    u32 m_maskB;            // 0x04
    class SX2RigidBody* m_hit;   // 0x08
};
// hkWorld::castRay's input and output (0x001A6C20).
struct hkWorldRayCastInput {
    hkVector4 m_from;                       // 0x00
    hkVector4 m_to;                         // 0x10
    u8 m_enableShapeCollectionFilter;       // 0x20: 1
    u8 m_21[3];
    SX2WorldRayCastData* m_userData;        // 0x24
};
PON_OFFSET(hkWorldRayCastInput, m_userData, 0x24);
struct hkWorldRayCastOutput {
    hkVector4 m_normal;     // 0x00
    u32 m_shapeKey;         // 0x10: -1 when the object hit is not a mesh
    f32 m_hitFraction;      // 0x14: 1 = no hit
    u32 m_18[2];
    void* m_rootCollidable; // 0x20
};
PON_OFFSET(hkWorldRayCastOutput, m_rootCollidable, 0x20);
void __thiscall hkWorld_castRay_001A6C20(hkWorld* world, const hkWorldRayCastInput& input, hkWorldRayCastOutput& output);
PON_REF(0x001A6C20, &hkWorld_castRay_001A6C20);

// ---- Havok shapes -----------------------------------------------------------------------
// A triangle (RTTI hkTriangleShape, vftable 0x0029F124; built in a caller's
// buffer by SX2CollisionMesh::getChildShape). Vertices have w = 0.
extern f32 g_hkConvexShapeDefaultRadius_002E4784;   // 0.05
PON_REF(0x002E4784, &g_hkConvexShapeDefaultRadius_002E4784);
class hkTriangleShape : public hkShape {
public:
    hkTriangleShape(const Vec3& a, const Vec3& b, const Vec3& c)
        : m_userData(0), m_radius(g_hkConvexShapeDefaultRadius_002E4784) {
        m_vertices[0].m_quad = (hkQuadReal){a.x, a.y, a.z, 0.0f};
        m_vertices[1].m_quad = (hkQuadReal){b.x, b.y, b.z, 0.0f};
        m_vertices[2].m_quad = (hkQuadReal){c.x, c.y, c.z, 0.0f};
    }
    u32 m_userData;          // 0x08
    f32 m_radius;            // 0x0C
    hkVector4 m_vertices[3]; // 0x10
};
PON_SIZE(hkTriangleShape, 0x40);

// A bounding-volume tree over a child shape (RTTI hkBvTreeShape, vftable
// 0x0029EFF8): slot 12 collects the keys whose volume overlaps an AABB.
class hkBvTreeShape : public hkShape {
public:
    hkBvTreeShape(hkShape* child);   // 0x000FFB0E
    ~hkBvTreeShape();                // 0x000FF8B6
    virtual void vf0B();
    virtual void queryAabb(const hkAabb& aabb, hkArray<u32>& hits) const;   // slot 12 (+0x30)

    u32 m_userData;          // 0x08
    hkShape* m_childShape;   // 0x0C: referenced
};
PON_SIZE(hkBvTreeShape, 0x10);

// ---- SX2CollisionMesh -------------------------------------------------------------------
// The level's triangles (GamePointers +0x1BC -> +0x04). Shape type 11; keys
// are triangle numbers 0 .. n-1.
class SX2BvTreeShape;
class SX2CollisionMesh : public hkShapeCollection {
public:
    SX2CollisionMesh(struct SX2CollisionMeshSource* source);   // 0x00100691
    ~SX2CollisionMesh();                                        // 0x000FF95A

    s32 getType() override;                                     // 0x000FF9FF: 11
    u32 getNextKey(u32 key) override;                           // 0x000FF9EF
    hkShape* getChildShapeInBuffer(u32 key, void* buffer) override;     // 0x000FFD5C

    // Casts the segment start -> end of `query` through the world and records
    // the hit (0x000FFB56; SXCollisionWorld::Sweep's ray part).
    void CastRay(hkWorld* world, struct SX2RayQuery* query, s32 a3, s32 a4, u32 maskA, u32 maskB);

    u32 m_userData;          // 0x08
    u32 m_numTriangles;      // 0x0C
    u32 m_numIndices;        // 0x10
    u32 m_numVertices;       // 0x14
    u8 m_ownsArrays;         // 0x18: the arrays below are copies (freed by the destructor)
    u8 m_19[3];
    void* m_fileData;        // 0x1C: the preloaded file the arrays point into, freed by the destructor
    Vec3* m_vertices;        // 0x20
    u32* m_indices;          // 0x24: three per triangle
    u32* m_materials;        // 0x28: material word per triangle
    SX2BvTreeShape* m_bvTree;   // 0x2C
    u32* m_materials2;       // 0x30: second word per triangle
};
PON_OFFSET(SX2CollisionMesh, m_numTriangles, 0x0C);
PON_OFFSET(SX2CollisionMesh, m_materials2, 0x30);
PON_SIZE(SX2CollisionMesh, 0x34);

// What the constructor reads from its argument (the level, hypothesis): a
// preloaded ".mop" file, taken over (cleared) by the mesh.
struct SX2CollisionMeshSource {
    u8 m_00[0xE0];
    u8* m_E0;
};

// Whether a triangle can be hit by a query with these masks (cdecl).
bool SX2CollisionMesh_IsTriangleEnabled(u32 triangle, const SX2CollisionMesh* mesh, const SX2CollisionMask* mask);   // 0x000FF8FD

// ---- SX2BvTreeShape -----------------------------------------------------------------------
// The quantized AABB of a node or a query (s16 grid units).
struct SX2QuantizedAabb {
    s16 m_min[3];
    s16 m_max[3];
};
// A tree node (0x18 bytes): box, a material word (bit 31: the node has one to
// test), two children: (index << 2) | 1 = triangle, else a node (an index in
// the file, a pointer once loaded).
struct SX2BvNode {
    SX2QuantizedAabb m_box;   // 0x00
    u32 m_material;           // 0x0C
    u32 m_child[2];           // 0x10
    // The OR of the six min/max differences: negative (or 0) when the boxes do
    // not overlap. 0x000FFA03.
    s32 Overlaps(const SX2QuantizedAabb* box) const;
};
PON_SIZE(SX2BvNode, 0x18);

class SX2BvTreeShape : public hkBvTreeShape {
public:
    // 0x00100470: `data` = scale (f32), node count, nodes; `shared`: use the
    // nodes in place instead of copying them.
    SX2BvTreeShape(SX2CollisionMesh* mesh, const u8* data, bool shared);
    ~SX2BvTreeShape();   // 0x000FFA52

    void getAabb(const hkTransform& localToWorld, f32 tolerance, hkAabb& out) override;   // 0x000FFA72
    hkBool* castRay(hkBool* result, const hkShapeRayCastInput& input,
                    hkShapeRayCastOutput& output) const override;                         // 0x001002C0
    void queryAabb(const hkAabb& aabb, hkArray<u32>& hits) const override;                // 0x00100912

    bool IsNodeEnabled(const SX2BvNode* node, const SX2CollisionMask* mask) const;        // 0x000FFA8B
    bool ClipRay(const SX2QuantizedAabb* box, const hkVector4* from, const hkVector4* to) const;   // 0x000FFE61
    void CastRayTriangle(const hkShapeRayCastInput& input, const hkVector4& dir, u32 triangle,
                         hkShapeRayCastOutput& output) const;                              // 0x00100168
    bool TriangleOverlaps(const hkAabb& aabb, u32 triangle) const;                         // 0x0010059D

    u8 m_ownsNodes;          // 0x10
    u8 m_11[3];
    const Vec3* m_vertices;  // 0x14: the mesh's
    const u32* m_indices;    // 0x18: the mesh's
    f32 m_quantize;          // 0x1C: world -> grid scale
    f32 m_dequantize;        // 0x20: 1 / m_quantize
    SX2BvNode* m_nodes;      // 0x24: root first
    SX2CollisionMesh* m_mesh;   // 0x28
};
PON_OFFSET(SX2BvTreeShape, m_nodes, 0x24);
PON_SIZE(SX2BvTreeShape, 0x2C);

// The query SXCollisionWorld::Sweep passes (an SX3Collide, src/unknown/SX3Collide.h;
// only the fields the ray cast uses).
struct SX2RayQuery {
    u8 m_00[0x20];
    Vec3 m_start;            // 0x20
    u32 m_2C;
    Vec3 m_end;              // 0x30
    u8 m_3C[0xA0 - 0x3C];
    Vec3 m_normal;           // 0xA0: game space
    u8 m_AC[0xCC - 0xAC];
    f32 m_t;                 // 0xCC: hit fraction (1 = none)
    void* m_material;        // 0xD0: material group, or the hit object's loaded object
    u32 m_D4;
    SX2SurfaceMaterial* m_surface;   // 0xD8
    u8 m_DC[0xF4 - 0xDC];
    u32 m_triangle;          // 0xF4
    u32 m_material2;         // 0xF8
    Vec3 m_meshNormal;       // 0xFC
};
PON_OFFSET(SX2RayQuery, m_t, 0xCC);
PON_OFFSET(SX2RayQuery, m_surface, 0xD8);
PON_OFFSET(SX2RayQuery, m_meshNormal, 0xFC);
PON_SIZE(SX2RayQuery, 0x108);
