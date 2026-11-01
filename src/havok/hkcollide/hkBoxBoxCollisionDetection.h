// hkBoxBoxCollisionDetection.h - Havok's box-box collision query (the stack
// object of the box-box agent, hkBoxBoxAgent.cpp) and its contact manifold,
// as the library code 0x0019EAF0-0x0019FFFF (hkBoxBoxCollisionDetection.cpp,
// Havok part 3) and 0x001A0150-0x001A16AF (part 2) uses them.
//
// Layout from the constructor 0x00191690 (part 1) and these methods; names are
// descriptive (hypotheses). Feature encoding (observed): a feature index 0..2
// is a face of A, 3..5 a face of B, 6.. an edge pair; a vertex is the sign
// bits 4..6 (x, y, z negative) of a u16 (bit 11: the vertex's sign).
#pragma once
#include "havok/hkcollide/hkcollide.h"

// A manifold point's feature pair and its contact point id (6 bytes).
struct hkFeaturePointCache {
    u16 m_featureIndex;      // 0x00
    u16 m_vertices;          // 0x02
    u16 m_contactPointId;    // 0x04
};
PON_SIZE(hkFeaturePointCache, 6);

// The contact manifold of two boxes (0x60 bytes; constructor 0x001A1600).
struct __attribute__((aligned(16))) hkBoxBoxManifold {
    hkVector4 m_normal;                  // 0x00: the separating normal (A's space)
    hkVector4 m_normalInB;               // 0x10: m_normal in B's space (valid when m_normalInBValid)
    hkFeaturePointCache m_points[8];     // 0x20
    s32 m_faceVertexPoints;              // 0x50: points from a face and a vertex
    s32 m_numPoints;                     // 0x54
    u8 m_isComplete;                     // 0x58
    u8 m_normalInBValid;                 // 0x59
    u8 m_5A[6];

    // Whether the feature pair is in the manifold (hidden result pointer
    // explicit).
    hkBool* findInManifold(hkBool* result, const hkFeaturePointCache& fpp) const;   // 0x0019ED00
    // Library (part 2): adds the pair (its index, -1 if full or present);
    // removes point `index` (the last one takes its place).
    int addPoint(const hkCdBody& bodyA, const hkCdBody& bodyB, hkFeaturePointCache& fpp);   // 0x001A1650
    void removePoint(int index, const hkCdBody& bodyA, const hkCdBody& bodyB);             // 0x001A15D0
};
PON_OFFSET(hkBoxBoxManifold, m_points, 0x20);
PON_OFFSET(hkBoxBoxManifold, m_numPoints, 0x54);
PON_SIZE(hkBoxBoxManifold, 0x60);

// A vertex (or edge pair) of the query, in both boxes' spaces (0x40 bytes).
struct __attribute__((aligned(16))) hkBoxBoxVertexInfo {
    hkVector4 m_pointInA;    // 0x00
    hkVector4 m_pointInB;    // 0x10
    hkVector4 m_normal;      // 0x20: edge pairs: the normal in A's space
    f32 m_sign;              // 0x30: +-1 (the side of the face)
    f32 m_distance;          // 0x34
    u16 m_featureIndex;      // 0x38
    u8 m_3A[6];
};
PON_OFFSET(hkBoxBoxVertexInfo, m_sign, 0x30);
PON_SIZE(hkBoxBoxVertexInfo, 0x40);

// The query (a stack object, 0x110 bytes).
struct __attribute__((aligned(16))) hkBoxBoxCollisionDetection {
    // 0x0019F850: B's transform in A's space and the translations the
    // separating axis tests use.
    void setupTransforms();
    // 0x0019F9D0: the 15 separating axis tests; stores the separations; true
    // if no axis separates the boxes by more than the tolerance.
    hkBool* checkIntersection(hkBool* result);
    // 0x0019EE30: the separating normal of a feature (A's space); the fourth
    // word is not used.
    void calcSeparatingNormal(hkVector4& normal, const hkFeaturePointCache& fpp, const hkBoxBoxVertexInfo& info,
                              int unused);
    // 0x0019EEB0: whether the manifold's normal moved (or the manifold has
    // fewer than two points).
    hkBool* manifoldNormalChanged(hkBool* result, hkBoxBoxManifold& manifold);
    // 0x0019EF80: |t[j] row_i - t[i] row_j| (an edge axis' lever arms).
    void calcEdgeTerms(hkVector4& out, int i, int j);
    // 0x0019F040 / 0x0019F190: the vertex `fpp` of B (in A's space) / of A
    // (in B's space).
    void getVertexOfB(hkBoxBoxVertexInfo& info, const hkFeaturePointCache& fpp);
    void getVertexOfA(hkBoxBoxVertexInfo& info, const hkFeaturePointCache& fpp);
    // 0x0019F0F0 / 0x0019F260 / 0x0019F300: a world contact point from a
    // vertex of B on a face of A / a vertex of A on a face of B / an edge pair.
    void setPointFromVertexOfB(hkProcessCdPoint& point, const hkFeaturePointCache& fpp,
                               const hkBoxBoxVertexInfo& info);
    void setPointFromVertexOfA(hkProcessCdPoint& point, const hkFeaturePointCache& fpp,
                               const hkBoxBoxVertexInfo& info);
    void setPointFromEdges(hkProcessCdPoint& point, const hkFeaturePointCache& fpp, const hkBoxBoxVertexInfo& info);
    // 0x0019F3B0: adds a manifold point (and a contact point) unless one is
    // that close already.
    void addManifoldPoint(hkBoxBoxManifold& manifold, hkBoxBoxVertexInfo& info, hkFeaturePointCache& fpp);
    // 0x0019F610 / 0x0019F730: tries the neighbours of a vertex of B / A.
    void tryVertexOfBNeighbours(hkBoxBoxManifold& manifold, hkFeaturePointCache fpp, u16 excludeMask,
                                f32 minDistance);
    void tryVertexOfANeighbours(hkBoxBoxManifold& manifold, hkFeaturePointCache fpp, u16 excludeMask,
                                f32 minDistance);
    // 0x0019FFE0: B's vertex deepest along A's axis `axis`.
    void getSupportVertexOfB(hkBoxBoxVertexInfo& info, int axis);
    // 0x0019EBE0: sets manifold.m_isComplete from which edges its points
    // cover (`this` is not used).
    void checkManifoldComplete(hkBoxBoxManifold& manifold, int verticesA, int verticesB);

    const hkCdBody* m_bodyA;              // 0x00
    const hkCdBody* m_bodyB;              // 0x04
    const hkCollisionInput* m_input;      // 0x08
    hkContactMgr* m_contactMgr;           // 0x0C
    hkProcessCollisionOutput* m_result;   // 0x10
    const hkTransform* m_wTa;             // 0x14
    const hkTransform* m_wTb;             // 0x18
    u32 m_1C;
    hkVector4 m_radiusA;                  // 0x20: half extents plus radius
    hkVector4 m_radiusB;                  // 0x30
    hkVector4 m_boundaryA;                // 0x40: m_radiusA + tolerance
    hkVector4 m_boundaryB;                // 0x50
    f32 m_tolerance;                      // 0x60
    f32 m_keepRadius;                     // 0x64
    u8 m_68[8];
    hkVector4 m_aTb[4];                   // 0x70: B's rotation columns and translation in A's space
    hkVector4 m_translation;              // 0xB0: B's centre in A's space
    hkVector4 m_translationInB;           // 0xC0: the same in B's space
    f32 m_faceSepA[3];                    // 0xD0
    f32 m_faceSepB[3];                    // 0xDC
    f32 m_edgeSep[9];                     // 0xE8
    u8 m_10C[4];
};
PON_OFFSET(hkBoxBoxCollisionDetection, m_tolerance, 0x60);
PON_OFFSET(hkBoxBoxCollisionDetection, m_aTb, 0x70);
PON_OFFSET(hkBoxBoxCollisionDetection, m_faceSepA, 0xD0);
PON_OFFSET(hkBoxBoxCollisionDetection, m_edgeSep, 0xE8);
PON_SIZE(hkBoxBoxCollisionDetection, 0x110);

// Static helpers (cdecl; 0x0019EAF0 / 0x0019EB80 have /GL register
// conventions, config/custom_conventions.d/hkBoxBoxCollisionDetection.tsv).
void hkBoxBox_countFaceVertexEdges(int vertices, u32* edgeCounts, int face);   // 0x0019EAF0 (eax, ebx)
void hkBoxBox_countEdge(int feature, u32* edgeCounts);                         // 0x0019EB80 (eax, edi)
void hkBoxBox_maskGreater(const hkVector4& v, const f32& s, int& mask);        // 0x0019ED50
void hkBoxBox_invSqrt3(hkVector4& v);                                          // 0x0019ED90
void hkBoxBox_selectIfGreater(hkVector4& a, const hkVector4& b, const hkVector4& c, const hkVector4& d);   // 0x0019EDE0
