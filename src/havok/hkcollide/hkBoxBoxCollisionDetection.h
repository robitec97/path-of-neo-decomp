// hkBoxBoxCollisionDetection.h - Havok's box-box collision query (the stack
// object of the box-box agent, hkBoxBoxAgent.cpp) and its contact manifold,
// as the library code 0x0019EAF0-0x0019FFFF (hkBoxBoxCollisionDetection.cpp,
// Havok part 3) and 0x001A0150-0x001A16AF (Havok part 2's range) uses them.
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

    // No points (the points' ids zeroed); 0x001A1600.
    hkBoxBoxManifold();
    // Whether the feature pair is in the manifold (hidden result pointer
    // explicit).
    hkBool* findInManifold(hkBool* result, const hkFeaturePointCache& fpp) const;   // 0x0019ED00
    // Adds the pair (its index, -1 if full or present); removes point `index`
    // (the last one takes its place; the manifold is no longer complete). The
    // bodies are not used.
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
    u16 m_featureIndexB;     // 0x3A: edge pairs: B's edge (axis, vertex bits 4..6)
    u8 m_3C[4];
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

    // Part 2's methods (0x001A0150-0x001A14F0).
    // 0x001A0150: A's vertex deepest along B's axis `axis` (feature axis + 3).
    void getSupportVertexOfA(hkBoxBoxVertexInfo& info, int axis);
    // 0x001A02C0: the normal of the edge pair (A's axis m_featureIndex, B's
    // axis m_featureIndexB), pointing from A to B: in A's space into
    // m_pointInA, in B's into m_pointInB.
    void calcEdgeNormal(hkBoxBoxVertexInfo& info);
    // 0x001A03D0: the closest points of the edge pair (edges with vertex bits):
    // true and the point on A's edge, the normal and the distance when the
    // closest points lie inside both edges, the edges are not parallel and the
    // distance is within the tolerance.
    hkBool* calcEdgeContact(hkBool* result, hkBoxBoxVertexInfo& info);
    // 0x001A0740: recomputes the manifold's points (contact points appended
    // to the result); drops those no longer valid.
    void updateManifoldPoints(hkBoxBoxManifold& manifold);
    // 0x001A0980: drops the points whose contact normal is no longer within
    // 0.95 of the manifold's; caches the normal in B's space.
    void removeDivergentPoints(hkBoxBoxManifold& manifold);
    // 0x001A0AF0 / 0x001A0B70: adds an edge pair (and its three neighbours)
    // if not in the manifold and not deeper than minDistance.
    void tryEdgePair(hkBoxBoxManifold& manifold, hkFeaturePointCache& fpp, f32 minDistance);
    void tryEdgeNeighbours(hkBoxBoxManifold& manifold, int axisA, int axisB, int flipAxisA, int flipAxisB,
                           const hkVector4& normalA, const hkVector4& normalB, f32 minDistance);
    // 0x001A0C90: adds the neighbours of the faces most aligned with the first
    // point's normal.
    void completeManifold(hkBoxBoxManifold& manifold, hkFeaturePointCache fpp);
    // 0x001A1090: the axis of least penetration's feature: 0 none, 1 already
    // in the manifold, 2 a new one (in fpp and info).
    int findNextFeature(hkBoxBoxManifold& manifold, hkFeaturePointCache& fpp, hkBoxBoxVertexInfo& info);
    // 0x001A13E0: the closest point (true if the boxes are within the
    // tolerance).
    hkBool* calcClosestPoints(hkBool* result, hkCdPoint& point);
    // 0x001A14F0: updates the manifold and adds new points.
    void calcManifold(hkBoxBoxManifold& manifold);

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
    f32 m_keepRadius;                     // 0x64: 0.01; calcEdgeContact's minimum |edge x edge|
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
