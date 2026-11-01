// hkShapes.h - Havok's shape classes as reconstructed from the library code
// 0x001999B0-0x0019CD4F (src/havok/hkcollide/hk*Shape.cpp, Havok part 3):
// the shape base classes, the convex shapes (triangle, sphere, box, capsule,
// convex vertices), the welder, list and transform shapes, their construction
// infos and reflection helpers, the symmetric agents' flipping collectors and
// the null agent.
//
// Class names: RTTI (hkShape, hkConvexShape, hkTriangleShape,
// hkConvexWelderShape, hkBvTreeShape) and Havok's reflection strings
// ("hkShapeCollection", "hkSphereRepShape", "hkCapsuleShape", "hkListShape",
// "hkTransformShape", member names "vertexA", "childShapes", "transform" ...)
// and the shape type names (hkCollisionDispatcher.h); sphere, box and convex
// vertices from the game's declarations (SX2Physics.cpp) and their type
// numbers. Method and field names are descriptive (hypotheses) unless stated.
//
// HavokLib.h (the game's header) declares hkShape / hkShapeCollection with the
// slots the game uses; the classes here derive from them. Slots whose
// HavokLib.h declaration is a placeholder (vf07, vf09, vf0A ...) are defined as
// non-virtual members with descriptive names (the original vftables are used,
// so only the addresses matter); calls into other shapes' slots go through the
// call view hkShapeVt.
#pragma once
#include "havok/hkcollide/hkcollide.h"
#include "havok/hkcollide/hkCollisionDispatcher.h"

// Placement new (as MSVC's: the object is built only when the pointer is not NULL).
inline void* operator new(unsigned int, void* where) throw() {
    return where;
}

// ---- class descriptions (hkClass objects in .bss, built by the library's
// static initializers 0x0021A653-0x0021A84E) ------------------------------------------------
extern hkClass g_hkCollisionFilterClass_0037B220;
extern hkClass g_hkBvTreeShapeClass_0037B248;
extern hkClass g_hkShapeCollectionClass_0037B270;
extern hkClass g_hkShapeClass_0037B298;
extern hkClass g_hkConvexShapeClass_0037B2E8;
extern hkClass g_hkTriangleShapeClass_0037B310;
extern hkClass g_hkCapsuleShapeClass_0037B338;
extern hkClass g_hkConvexWelderShapeClass_0037B360;
extern hkClass g_hkTransformShapeClass_0037B388;
extern hkClass g_hkListShapeClass_0037B3B0;
PON_REF(0x0037B220, &g_hkCollisionFilterClass_0037B220);
PON_REF(0x0037B248, &g_hkBvTreeShapeClass_0037B248);
PON_REF(0x0037B270, &g_hkShapeCollectionClass_0037B270);
PON_REF(0x0037B298, &g_hkShapeClass_0037B298);
PON_REF(0x0037B2E8, &g_hkConvexShapeClass_0037B2E8);
PON_REF(0x0037B310, &g_hkTriangleShapeClass_0037B310);
PON_REF(0x0037B338, &g_hkCapsuleShapeClass_0037B338);
PON_REF(0x0037B360, &g_hkConvexWelderShapeClass_0037B360);
PON_REF(0x0037B388, &g_hkTransformShapeClass_0037B388);
PON_REF(0x0037B3B0, &g_hkListShapeClass_0037B3B0);

// ---- constants ------------------------------------------------------------------------------
// The sign mask (0x80000000 in every lane) of the shape files' .rdata (0x002B1290).
extern const hkQuadReal g_hkShapeSignMask_002B1290;
PON_REF(0x002B1290, &g_hkShapeSignMask_002B1290);
// The default extra radius of convex shapes (0.05; 0x002E4784, library .data).
extern f32 g_hkConvexShapeDefaultRadius_002E4784;
PON_REF(0x002E4784, &g_hkConvexShapeDefaultRadius_002E4784);

static inline hkQuadReal hkQuadXor(hkQuadReal a, hkQuadReal b) {
    return (hkQuadReal)((hkQuadInt)a ^ (hkQuadInt)b);
}
static inline hkQuadReal hkQuadAnd(hkQuadReal a, hkQuadReal b) {
    return (hkQuadReal)((hkQuadInt)a & (hkQuadInt)b);
}
// x*y summed over x, y, z in the original's order: (y + x) + z.
static inline f32 hkDot3S(hkQuadReal a, hkQuadReal b) {
    hkQuadReal m = a * b;
    return m[2] + (m[1] + m[0]);
}

// ---- ray casts ------------------------------------------------------------------------------
class hkRayShapeCollectionFilter;
// The input of a shape ray cast (the library's view: the game's
// SX2CollisionMesh.h names +0x20 after its own use).
struct hkShapeRayCastInput {
    hkVector4 m_from;                                         // 0x00
    hkVector4 m_to;                                           // 0x10
    u32 m_filterInfo;                                         // 0x20
    hkRayShapeCollectionFilter* m_rayShapeCollectionFilter;   // 0x24: may be NULL
};
PON_OFFSET(hkShapeRayCastInput, m_rayShapeCollectionFilter, 0x24);

// The result of a shape ray cast: the normal, the key of the child hit, the
// fraction of the ray (initialised by the caller: hits further away are ignored).
struct __attribute__((aligned(16))) hkShapeRayCastOutput {
    hkVector4 m_normal;     // 0x00
    u32 m_shapeKey;         // 0x10
    f32 m_hitFraction;      // 0x14
};
PON_OFFSET(hkShapeRayCastOutput, m_hitFraction, 0x14);

// Slot 0: whether the ray may hit the collection's child `key`.
class hkRayShapeCollectionFilter {
public:
    virtual hkBool* isCollisionEnabled(hkBool* result, const hkShapeRayCastInput& input,
                                       const hkShapeCollection& collection, u32 key) const;
};

// Collects the hits of castRay with a body (slot 9): slot 0 receives a hit,
// +4 the fraction beyond which hits are not wanted.
class hkRayHitCollector {
public:
    virtual void addRayHit(const hkCdBody& body, const hkShapeRayCastOutput& output);
    f32 m_earlyOutHitFraction;   // 0x04
};

// ---- construction infos --------------------------------------------------------------------
// The common part (0x00199F30): the user data.
struct hkShapeCinfo {
    hkShapeCinfo();          // 0x00199F30
    u32 m_userData;          // 0x00
};
// A derived info that adds nothing (0x00199F50; folded: the convex and the list
// shapes' infos both start with it).
struct hkShapeCinfo2 : public hkShapeCinfo {
    hkShapeCinfo2();         // 0x00199F50
};
struct hkConvexShapeCinfo : public hkShapeCinfo2 {
    hkConvexShapeCinfo();    // 0x0019A070: the default radius
    f32 m_radius;            // 0x04
};
PON_SIZE(hkConvexShapeCinfo, 8);
struct __attribute__((aligned(16))) hkTriangleShapeCinfo : public hkConvexShapeCinfo {
    // Inline (0x0019A680): zero vertices.
    hkTriangleShapeCinfo() {
        m_vertices[0].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
        m_vertices[1].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
        m_vertices[2].m_quad = (hkQuadReal){0.0f, 0.0f, 0.0f, 0.0f};
    }
    hkVector4 m_vertices[3]; // 0x10 ("vertexA", "vertexB", "vertexC")
};
PON_SIZE(hkTriangleShapeCinfo, 0x40);
// The capsule's info (0x0019A7E0; the game calls it hkShellShapeCinfo):
// the segment from vertexA (origin) to vertexB (1, 0, 0).
struct __attribute__((aligned(16))) hkCapsuleShapeCinfo : public hkConvexShapeCinfo {
    hkCapsuleShapeCinfo();   // 0x0019A7E0
    hkVector4 m_vertices[2]; // 0x10 ("vertexA", "vertexB")
};
PON_SIZE(hkCapsuleShapeCinfo, 0x30);
// The welder's info (0x0019A8F0): the compound shape to weld.
struct hkConvexWelderShapeCinfo : public hkShapeCinfo {
    hkConvexWelderShapeCinfo();       // 0x0019A8F0
    hkShape* m_compoundShapeToBeWelded;   // 0x04
};
PON_SIZE(hkConvexWelderShapeCinfo, 8);
// The transform shape's info (0x0019C980): the child shape and the transform
// (identity by default).
struct __attribute__((aligned(16))) hkTransformShapeCinfo : public hkShapeCinfo {
    hkTransformShapeCinfo();          // 0x0019C980
    hkShape* m_childShape;            // 0x04
    hkTransform m_transform;          // 0x10
};
PON_SIZE(hkTransformShapeCinfo, 0x50);
// The list shape's info (0x0019CB40; the game calls it hkShapeArrayLocal): the
// child shapes and, when there are as many, their collision filter infos.
struct hkListShapeCinfo : public hkShapeCinfo2 {
    hkListShapeCinfo();               // 0x0019CB40
    hkArray<hkShape*> m_childShapes;          // 0x04
    hkArray<u32> m_childShapeFilterInfo;      // 0x10
};
PON_SIZE(hkListShapeCinfo, 0x1C);

// ---- shape slots (call view) -----------------------------------------------------------------
// The virtual slots of hkShape (0-9), hkConvexShape (10-15) and
// hkShapeCollection (10-16) for calls; no object has this type.
class hkShapeVt {
public:
    virtual void* deletingDtor(u32 flags);                                                       // 0
    virtual int getName(char* buf, int bufSize);                                                 // 1
    virtual void setName(int name);                                                              // 2
    virtual const hkClass* getClassType();                                                       // 3
    virtual void vf04();                                                                         // 4
    virtual s32 getType() const;                                                                 // 5
    virtual void getAabb(const hkTransform& localToWorld, f32 tolerance, hkAabb& out) const;     // 6
    virtual x87 getMaximumProjection(const hkVector4& direction) const;                          // 7: ST0, maybe unrounded
    virtual hkBool* castRay(hkBool* result, const hkShapeRayCastInput& input,
                            hkShapeRayCastOutput& output) const;                                 // 8
    virtual void castRayWithCollector(const hkShapeRayCastInput& input, const hkCdBody& body,
                                      hkRayHitCollector& collector) const;                       // 9
    // hkShapeCollection
    virtual s32 getNumChildShapes() const;                                                       // 10
    virtual u32 getFirstKey() const;                                                             // 11
    virtual u32 getNextKey(u32 key) const;                                                       // 12
    virtual const hkShape* getChildShape(u32 key, void* buffer) const;                           // 13
};
static inline const hkShapeVt* hkVt(const void* shape) {
    return (const hkShapeVt*)shape;
}
// hkConvexShape slot 10 - 15 call views, by their own names.
class hkConvexSlots {
public:
    virtual void s00();
    virtual void s01();
    virtual void s02();
    virtual void s03();
    virtual void s04();
    virtual void s05();
    virtual void s06();
    virtual void s07();
    virtual void s08();
    virtual void s09();
    virtual void getCollisionSpheresInfo(struct hkCollisionSpheresInfo& info) const;             // 10
    virtual hkVector4* getCollisionSpheres(hkVector4* spheres) const;                            // 11
    virtual void getSupportingVertex(const hkVector4& direction, hkVector4& vertex) const;       // 12
    virtual void convertVertexIdsToVertices(const u16* ids, int numIds, hkVector4* vertices) const;   // 13
    virtual void getFirstVertex(hkVector4& vertex) const;                                        // 14
    virtual int getNumCollisionSpheres() const;                                                  // 15
};

// The count and layout of a convex shape's collision spheres (slot 10).
struct hkCollisionSpheresInfo {
    s32 m_numSpheres;        // 0x00
    hkBool m_useBuffer;      // 0x04: hypothesis
    u8 m_05[3];
    s32 m_sphereSize;        // 0x08: 0x10
};
PON_SIZE(hkCollisionSpheresInfo, 0x0C);
static inline const hkConvexSlots* hkConvexVt(const void* shape) {
    return (const hkConvexSlots*)shape;
}

// ---- hkShape level (HavokLib.h declares hkShape without fields) ------------------------------
// Every shape's user data (+0x08).
static inline u32& hkShapeUserData(const hkShape* shape) {
    return *(u32*)((u8*)shape + 8);
}
void __thiscall hkShape_setFromCinfo(hkShape* self, const hkShapeCinfo& cinfo);            // 0x001999C0
void __thiscall hkShape_getCinfo(const hkShape* self, hkShapeCinfo& cinfo);                // 0x001999D0
f32 __thiscall hkShape_getMaximumProjection(const hkShape* self, const hkVector4& direction);   // 0x001999E0
const hkClass* __thiscall hkShape_getClassType(const hkShape* self);                       // 0x00199F40

// hkShapeCollection's slots (the game's SX2CollisionMesh uses them).
hkBool* __thiscall hkShapeCollection_castRay(const hkShapeCollection* self, hkBool* result,
                                             const hkShapeRayCastInput& input, hkShapeRayCastOutput& output);   // 0x00199AC0
void __thiscall hkShapeCollection_getAabb(const hkShapeCollection* self, const hkTransform& localToWorld,
                                          f32 tolerance, hkAabb& out);                     // 0x00199C10
f32 __thiscall hkShapeCollection_getMaximumProjection(const hkShapeCollection* self,
                                                      const hkVector4& direction);         // 0x00199D10
void __thiscall hkShapeCollection_castRayWithCollector(const hkShapeCollection* self, const hkShapeRayCastInput& input,
                                                       const hkCdBody& body, hkRayHitCollector& collector);   // 0x00199DE0
const hkClass* __thiscall hkShapeCollection_getClassType(const hkShapeCollection* self);   // 0x00199F20

// ---- convex shapes ---------------------------------------------------------------------------
// hkConvexShape (RTTI vftable 0x0029F0DC, 16 slots): the user data and the
// extra radius. Slot 5 is the folded `return 1` 0x001AC3E0 (HK_SHAPE_CONVEX).
class hkConvexShape : public hkShape {
public:
    const hkClass* getClassType() override;                                    // 0x0019A090
    void getCinfo(hkConvexShapeCinfo& cinfo) const;                            // 0x00199F60
    x87 getMaximumProjection(const hkVector4& direction) const;                // 0x00199F80 (slot 7)
    void castRayWithCollector(const hkShapeRayCastInput& input, const hkCdBody& body,
                              hkRayHitCollector& collector) const;             // 0x00199FE0 (slot 9)

    u32 m_userData;          // 0x08
    f32 m_radius;            // 0x0C
};
PON_SIZE(hkConvexShape, 0x10);

// Havok's cross product (a.yzx * b.zxy - a.zxy * b.yzx, the w lane included).
static inline hkQuadReal hkCrossS(hkQuadReal a, hkQuadReal b) {
    hkQuadReal ayzx = __builtin_shufflevector(a, a, 1, 2, 0, 3);
    hkQuadReal azxy = __builtin_shufflevector(a, a, 2, 0, 1, 3);
    hkQuadReal byzx = __builtin_shufflevector(b, b, 1, 2, 0, 3);
    hkQuadReal bzxy = __builtin_shufflevector(b, b, 2, 0, 1, 3);
    return ayzx * bzxy - azxy * byzx;
}
// hkVector4::normalize3: rsqrtss and one Newton step; all four lanes scaled.
static inline hkQuadReal hkNormalize3S(hkQuadReal v) {
    f32 len2 = hkDot3S(v, v);
    f32 r = __builtin_ia32_rsqrtss((hkQuadReal){len2, 0.0f, 0.0f, 0.0f})[0];
    f32 s = (0.5f * r) * (3.0f - len2 * r * r);
    return hkQuadSplat(s) * v;
}
// A vertex with its id (the byte offset of the vertex in the shape's array)
// in the w lane's low bits (0x3F000000 | id: Havok's vertex id encoding).
static inline void hkSetVertexWithId(hkVector4& out, const hkVector4* vertices, u32 id) {
    out.m_quad = ((const hkVector4*)((const u8*)vertices + id))->m_quad;
    ((u32*)&out)[3] = id | 0x3F000000;
}

// hkTriangleShape (RTTI vftable 0x0029F124; 0x40 bytes).
class hkTriangleShape : public hkConvexShape {
public:
    hkTriangleShape(const hkTriangleShapeCinfo& cinfo) {
        m_userData = cinfo.m_userData;
        m_radius = cinfo.m_radius;
        m_vertices[0] = cinfo.m_vertices[0];
        m_vertices[1] = cinfo.m_vertices[1];
        m_vertices[2] = cinfo.m_vertices[2];
    }
    const hkClass* getClassType() override;                                                      // 0x0019A670
    s32 getType() override;                                                                      // 0x0019A0A0
    void getAabb(const hkTransform& localToWorld, f32 tolerance, hkAabb& out) override;          // 0x0019A160
    hkBool* castRay(hkBool* result, const hkShapeRayCastInput& input,
                    hkShapeRayCastOutput& output) const override;                                // 0x0019A240
    void getCollisionSpheresInfo(hkCollisionSpheresInfo& info) const;                            // 0x0019A0C0 (10)
    hkVector4* getCollisionSpheres(hkVector4* spheres) const;                                    // 0x0019A200 (11)
    void getSupportingVertex(const hkVector4& direction, hkVector4& vertex) const;               // 0x0019A590 (12)
    void convertVertexIdsToVertices(const u16* ids, int numIds, hkVector4* vertices) const;      // 0x0019A110 (13)
    void getFirstVertex(hkVector4& vertex) const;                                                // 0x0019A150 (14)
    int getNumCollisionSpheres() const;                                                          // 0x0019A0B0 (15)
    void getCinfo(hkTriangleShapeCinfo& cinfo) const;                                            // 0x0019A0E0

    hkVector4 m_vertices[3];   // 0x10
};
PON_OFFSET(hkTriangleShape, m_vertices, 0x10);
PON_SIZE(hkTriangleShape, 0x40);

// hkCapsuleShape (vftable 0x002B0A00; 0x30 bytes: two vertices): its code is in
// Havok part 1's src/havok/hkcollide/shape/hkCapsuleShape.cpp; the reflection
// helpers are in hkCapsuleShapeReflection.cpp. Declared with the same names.
class hkCapsuleShape : public hkConvexShape {
public:
    hkCapsuleShape(const hkCapsuleShapeCinfo& info);                 // 0x001861E0 (part 1)
    const hkClass* getClassType() override;                          // 0x0019A770
    void getCinfo(hkCapsuleShapeCinfo& info) const;                  // 0x00185760 (part 1)
    void updateFromCinfo(const hkCapsuleShapeCinfo& info);           // 0x00185790 (part 1)
    hkVector4 m_vertices[2];   // 0x10
};
PON_SIZE(hkCapsuleShape, 0x30);

// hkConvexWelderShape (RTTI vftable 0x0029F510; 0x10 bytes): forwards the
// queries to the compound shape it welds ("compoundShapeToBeWelded").
class hkConvexWelderShape : public hkShape {
public:
    hkConvexWelderShape(const hkConvexWelderShapeCinfo& info) {
        m_userData = info.m_userData;
        m_compoundShape = info.m_compoundShapeToBeWelded;
        m_compoundShape->addReference();
    }
    const hkClass* getClassType() override;                                                      // 0x0019A920
    s32 getType() override;                                                                      // 0x0019A880
    void getAabb(const hkTransform& localToWorld, f32 tolerance, hkAabb& out) override;          // 0x0019A870
    hkBool* castRay(hkBool* result, const hkShapeRayCastInput& input,
                    hkShapeRayCastOutput& output) const override;                                // 0x0019A890
    void castRayWithCollector(const hkShapeRayCastInput& input, const hkCdBody& body,
                              hkRayHitCollector& collector) const;                               // 0x0019A8B0 (9)

    u32 m_userData;          // 0x08
    hkShape* m_compoundShape;   // 0x0C: referenced
};
PON_SIZE(hkConvexWelderShape, 0x10);

// The (1, 1, 1, 1) vector of the library's .rdata (0x002B09F0).
static inline hkQuadReal hkQuadOnes() {
    return (hkQuadReal){1.0f, 1.0f, 1.0f, 1.0f};
}

// The sphere shape (vftable 0x002B14C8, no RTTI; type 4; 0x10 bytes): a convex
// shape that is only its radius around the origin. Name from the game's
// declaration (SX2Physics.cpp) and the type.
class hkSphereShape : public hkConvexShape {
public:
    hkSphereShape(f32 radius);                                                                   // 0x0019ACA0
    hkSphereShape(const hkConvexShapeCinfo& info);                                               // 0x0019AD00
    s32 getType() override;                                                                      // 0x0019A9D0
    void getAabb(const hkTransform& localToWorld, f32 tolerance, hkAabb& out) override;          // 0x0019AA70
    hkBool* castRay(hkBool* result, const hkShapeRayCastInput& input,
                    hkShapeRayCastOutput& output) const override;                                // 0x0019AAB0
    void getCollisionSpheresInfo(hkCollisionSpheresInfo& info) const;                            // 0x0019A9E0 (10)
    hkVector4* getCollisionSpheres(hkVector4* spheres) const;                                    // 0x0019ACC0 (11)
    void getSupportingVertex(const hkVector4& direction, hkVector4& vertex) const;               // 0x0019AA00 (12)
    void convertVertexIdsToVertices(const u16* ids, int numIds, hkVector4* vertices) const;      // 0x0019AA20 (13)
    void getFirstVertex(hkVector4& vertex) const;                                                // 0x0019AA50 (14)
    void getCinfo(hkConvexShapeCinfo& info) const;                                               // 0x0019A9C0
};
PON_SIZE(hkSphereShape, 0x10);

// The box shape's info: the convex info and the half extents.
struct __attribute__((aligned(16))) hkBoxShapeCinfo : public hkConvexShapeCinfo {
    hkVector4 m_halfExtents;   // 0x10
};
PON_SIZE(hkBoxShapeCinfo, 0x20);

// The AABB of a box (half extents) under a transform, grown by a radius (cdecl;
// 0x0019AD60, between the sphere and box code).
void hkAabbUtil_calcAabb(const hkTransform& localToWorld, const hkVector4& halfExtents, f32 extraRadius,
                         hkAabb& out);

// The box shape (vftable 0x002B1610, no RTTI; type 6; 0x20 bytes): half extents
// (w: the smallest of x, y, z). Name from the game's declaration (SX2Physics.cpp)
// and the type.
class hkBoxShape : public hkConvexShape {
public:
    hkBoxShape(const hkVector4& halfExtents, f32 radius);                                        // 0x0019B0D0
    hkBoxShape(const hkBoxShapeCinfo& info);                                                     // 0x0019B130
    s32 getType() override;                                                                      // 0x0019AD30
    void getAabb(const hkTransform& localToWorld, f32 tolerance, hkAabb& out) override;          // 0x0019AE20
    hkBool* castRay(hkBool* result, const hkShapeRayCastInput& input,
                    hkShapeRayCastOutput& output) const override;                                // 0x0019AF50
    void getCollisionSpheresInfo(hkCollisionSpheresInfo& info) const;                            // 0x0019AD40 (10)
    hkVector4* getCollisionSpheres(hkVector4* spheres) const;                                    // 0x0019AEF0 (11)
    void getSupportingVertex(const hkVector4& direction, hkVector4& vertex) const;               // 0x0019AE50 (12)
    void convertVertexIdsToVertices(const u16* ids, int numIds, hkVector4* vertices) const;      // 0x0019AE90 (13)
    void getCinfo(hkBoxShapeCinfo& info) const;                                                  // 0x0019AE00
    // The w lane: the smallest half extent (inline in both constructors).
    void setMinExtentW() {
        f32* e = (f32*)&m_halfExtents;
        f32 m = e[0] < e[1] ? e[0] : e[1];
        e[3] = m;
        if (m > e[2])
            m = e[2];
        e[3] = m;
    }

    hkVector4 m_halfExtents;   // 0x10
};
PON_SIZE(hkBoxShape, 0x20);

// hkArray<T>::setSize as the library inlines it: grow (to the larger of double
// the capacity and the new size) through hkArrayUtil::reserve, then set the size.
template <typename T>
static inline void hkArraySetSizeS(hkArray<T>& a, int n) {
    int cap = a.m_capacityAndFlags & 0x7FFFFFFF;
    if (cap < n) {
        int newCap = cap + cap;
        if (!(n < newCap))
            newCap = n;
        hkArrayUtil::reserve(&a, newCap, sizeof(T));
    }
    a.m_size = n;
}

// Four points with their coordinates transposed (x, y, z of four points).
struct __attribute__((aligned(16))) hkFourTransposedPoints {
    hkVector4 m_x;   // 0x00
    hkVector4 m_y;   // 0x10
    hkVector4 m_z;   // 0x20
};
PON_SIZE(hkFourTransposedPoints, 0x30);

// Points with a stride in bytes (passed by value; the game's SX2Physics.cpp).
struct hkStridedVertices {
    const f32* m_vertices;   // 0x00
    s32 m_numVertices;       // 0x04
    s32 m_striding;          // 0x08
};

struct hkConvexVerticesShapeCinfo : public hkConvexShapeCinfo {
    hkArray<hkVector4> m_vertices;         // 0x08
    hkArray<hkVector4> m_planeEquations;   // 0x14
};
PON_SIZE(hkConvexVerticesShapeCinfo, 0x20);

// The AABB of a box with a centre (half extents, centre in local space) under a
// transform, grown by a radius (cdecl; 0x0019B6C0).
void hkAabbUtil_calcAabbWithCenter(const hkTransform& localToWorld, const hkVector4& halfExtents,
                                   const hkVector4& center, f32 extraRadius, hkAabb& out);

// The convex vertices shape (vftable 0x002B1658, no RTTI; type 8; 0xE0 bytes):
// its vertices in blocks of four (transposed; the last block padded with the
// last vertex), their AABB, and the face planes. Name from the game's
// declaration (SX2Physics.cpp) and the type.
class __attribute__((aligned(16))) hkConvexVerticesShape : public hkConvexShape {
public:
    hkConvexVerticesShape(hkStridedVertices vertices, const hkArray<hkVector4>& planeEquations);   // 0x0019BD90
    hkConvexVerticesShape(const hkConvexVerticesShapeCinfo& info);                                 // 0x0019BEA0
    ~hkConvexVerticesShape();                                                                      // 0x0019BFF0
    s32 getType() override;                                                                        // 0x0019B190
    void getAabb(const hkTransform& localToWorld, f32 tolerance, hkAabb& out) override;            // 0x0019B910
    hkBool* castRay(hkBool* result, const hkShapeRayCastInput& input,
                    hkShapeRayCastOutput& output) const override;                                  // 0x0019B550
    void getCollisionSpheresInfo(hkCollisionSpheresInfo& info) const;                              // 0x0019B1A0 (10)
    hkVector4* getCollisionSpheres(hkVector4* spheres) const;                                      // 0x0019B7A0 (11)
    void getSupportingVertex(const hkVector4& direction, hkVector4& vertex) const;                 // 0x0019B1F0 (12)
    void convertVertexIdsToVertices(const u16* ids, int numIds, hkVector4* vertices) const;        // 0x0019B3C0 (13)
    void getFirstVertex(hkVector4& vertex) const;                                                  // 0x0019B1C0 (14)
    void getCinfo(hkConvexVerticesShapeCinfo& info) const;                                         // 0x0019B940
    void copyVertexData(const f32* vertices, int striding, int numVertices);                       // 0x0019BB10

    // The planes' array assigned from another (inline in the constructors).
    void setPlaneEquations(const hkArray<hkVector4>& planes);

    hkVector4 m_aabbHalfExtents;                        // 0x10
    hkVector4 m_aabbCenter;                             // 0x20
    hkArray<hkFourTransposedPoints> m_rotatedVertices;  // 0x30: inline storage for three blocks
    hkFourTransposedPoints m_rotatedVerticesStorage[3]; // 0x40
    s32 m_numVertices;                                  // 0xD0
    hkArray<hkVector4> m_planeEquations;                // 0xD4
};
PON_OFFSET(hkConvexVerticesShape, m_rotatedVertices, 0x30);
PON_OFFSET(hkConvexVerticesShape, m_numVertices, 0xD0);
PON_OFFSET(hkConvexVerticesShape, m_planeEquations, 0xD4);
PON_SIZE(hkConvexVerticesShape, 0xE0);

// The vftables a destructor written out by hand stores (RTTI: hkSerializable,
// hkBaseObject).
extern const void* const g_hkSerializableVftable_0029EF2C[];
extern const void* const g_hkBaseObjectVftable_0029EAFC[];
PON_REF(0x0029EF2C, &g_hkSerializableVftable_0029EF2C);
PON_REF(0x0029EAFC, &g_hkBaseObjectVftable_0029EAFC);
static inline void hkSetVftable(void* object, const void* const* vftable) {
    *(const void* const**)object = vftable;
}

// A child of the list shape: the shape (referenced) and its collision filter info.
struct hkListShapeChildInfo {
    hkShape* m_shape;               // 0x00
    u32 m_collisionFilterInfo;      // 0x04
};
PON_SIZE(hkListShapeChildInfo, 8);

// The list shape (vftable 0x002B1698, no RTTI; type 10 "HK_SHAPE_LIST"; 0x38
// bytes): a shape collection of up to four children in place (more on the
// heap); keys are child indices.
class hkListShape : public hkShapeCollection {
public:
    hkListShape(const hkListShapeCinfo* info);                                                   // 0x0019C2E0
    const hkClass* getClassType() override;                                                      // 0x0019CAD0
    s32 getType() override;                                                                      // 0x0019C090
    void getAabb(const hkTransform& localToWorld, f32 tolerance, hkAabb& out) override;          // 0x0019C0E0
    u32 getNextKey(u32 key) override;                                                            // 0x0019C170
    hkShape* getChildShapeInBuffer(u32 key, void* buffer) override;                              // 0x0019C190
    hkShape* getChildShape(u32 key) override;                                                    // 0x0019C1B0
    s32 getNumChildShapes() const;                                                               // 0x0019C160 (10)
    u32 getCollisionFilterInfo(u32 key) const;                                                   // 0x0019C1A0 (14)
    void updateFromCinfo(const hkListShapeCinfo& info);                                          // 0x0019C0A0
    void getCinfo(hkListShapeCinfo& info) const;                                                 // 0x0019C1C0
    void setShapes(hkShape** shapes, int numShapes, const u32* filterInfo);                      // 0x0019C260

    u32 m_userData;                                 // 0x08
    hkArray<hkListShapeChildInfo> m_childInfo;      // 0x0C
    hkListShapeChildInfo m_childInfoStorage[4];     // 0x18
};
PON_OFFSET(hkListShape, m_childInfo, 0x0C);
PON_SIZE(hkListShape, 0x38);
// The destructor and the deleting destructor (written out: the original
// inlines ~hkSerializable into the destructor).
void __thiscall hkListShape_destructor(hkListShape* self);                       // 0x0019C370
hkListShape* __thiscall hkListShape_deletingDtor(hkListShape* self, u32 flags);  // 0x0019C430

// The transform shape (vftable 0x002B16DC, no RTTI; type 21
// "HK_SHAPE_TRANSFORM"; 0x50 bytes): a child shape (referenced) under a
// transform. Its allocator does not record the size (0x50 when freed).
class __attribute__((aligned(16))) hkTransformShape : public hkShape {
public:
    static void* operator new(unsigned int nbytes) throw() {
        return g_hkMemory_0037B1A0->allocateChunk(nbytes, 0x22);
    }
    static void operator delete(void* p) {
        g_hkMemory_0037B1A0->deallocateChunk(p, 0x50, 0x22);
    }
    hkTransformShape(const hkTransformShapeCinfo* info);                                         // 0x0019C910
    ~hkTransformShape();                                                                         // 0x0019C470
    const hkClass* getClassType() override;                                                      // 0x0019C970
    s32 getType() override;                                                                      // 0x0019C460
    void getAabb(const hkTransform& localToWorld, f32 tolerance, hkAabb& out) override;          // 0x0019C510
    hkBool* castRay(hkBool* result, const hkShapeRayCastInput& input,
                    hkShapeRayCastOutput& output) const override;                                // 0x0019C680
    f32 getMaximumProjection(const hkVector4& direction) const;                                  // 0x0019C580 (7)
    void castRayWithCollector(const hkShapeRayCastInput& input, const hkCdBody& body,
                              hkRayHitCollector& collector) const;                               // 0x0019C7C0 (9)
    void getCinfo(hkTransformShapeCinfo& info) const;                                            // 0x0019C4D0

    u32 m_userData;          // 0x08
    hkShape* m_childShape;   // 0x0C
    hkTransform m_transform; // 0x10
};
PON_OFFSET(hkTransformShape, m_transform, 0x10);
PON_SIZE(hkTransformShape, 0x50);

// ---- the null agent ---------------------------------------------------------------------------
// The agent for pairs nothing handles (vftable 0x002B17D0, no RTTI): every query
// is empty. One static instance (0x0037B3D8, built at start-up by 0x0021A885).
class hkNullAgent : public hkCollisionAgent {
public:
    hkNullAgent();                                                                               // 0x0019CD20
    static hkCollisionAgent* getNullAgent();                                                     // 0x0019CD10
    void getPenetrations(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                         hkCdBodyPairCollector& collector) override;                             // 0x0019CD30
    void linearCast(const hkCdBody& bodyA, const hkCdBody& bodyB, const hkCollisionInput& input,
                    hkCdPointCollector& collector, hkCdPointCollector* startCollector) override; // 0x0019CD40
};
