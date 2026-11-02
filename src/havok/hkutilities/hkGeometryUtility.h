// hkGeometryUtility.h - Havok library: the convex hull builder behind
// hkGeometryUtility::createConvexGeometry (0x001B7100-0x001BD83F).
//
// Library code reconstructed from the binary. No __FILE__ strings and no RTTI
// cover this range: the name createConvexGeometry is the game's binding
// (SX2Physics.cpp builds cylinders and level shapes with it); every other name
// is descriptive (a hypothesis) and carries its address.
//
// Overview (docs/findings/hkGeometryUtility.md): the points are copied, sorted
// lexicographically (x, y, z), scaled into the unit box, welded, and the hull is
// built divide and conquer (0x001BC3F0: point / segment / triangle leaves,
// 0x001BB940 merges two hulls by wrapping a band of triangles around them). The
// hull is a half-edge list in place (128 edges); the vertices' w lanes mark
// points (0 in use, 1 removed, 2 kept while compacting). A verification pass
// (0x001BD610) checks the result against the input and the builder retries with
// other tolerances (0x001BC990). The scalar code is x87 (53-bit precision,
// rounded where the original stores to memory), the vector code SSE.
#pragma once
#include "havok/hkdynamics/hkdynamics.h"

// The strided input points (hkcollide/hkShapes.h declares the same structure;
// that header cannot be included next to hkdynamics.h).
struct hkStridedVertices {
    const f32* m_vertices;   // 0x00
    s32 m_numVertices;       // 0x04
    s32 m_striding;          // 0x08: bytes
};

// ---- the hull --------------------------------------------------------------------------------
// A half edge (8 bytes): the vertex it starts at, the opposite half edge, the
// next edge around its face, and a mark the passes use (visited; the merge's
// states 1-3). The constructors of hulls leave m_info unassigned (it is stale
// stack in the original: a local edge copied as 8 bytes).
struct hkGeomEdge {
    u16 m_vertex;   // 0x00
    u16 m_twin;     // 0x02: index into the hull's edges
    u16 m_next;     // 0x04: index into the hull's edges
    u16 m_info;     // 0x06
};
PON_SIZE(hkGeomEdge, 8);

// The hull's edges: an hkArray with storage for 128 edges in place. Its copy
// assignment (0x001BA4B0, compiler generated) copies the elements through
// hkArray::operator= and then the in-place storage.
struct hkGeomEdgeArray : public hkArray<hkGeomEdge> {
    hkGeomEdge m_storage[128];
    hkGeomEdgeArray& operator=(const hkGeomEdgeArray& other);   // 0x001BA4B0
};
PON_SIZE(hkGeomEdgeArray, 0x40C);

// A hull (0x410 bytes, built on the stack): the vertex array the edges index.
struct hkGeomHull {
    hkVector4* m_vertexBase;   // 0x00
    hkGeomEdgeArray m_edges;   // 0x04
    hkGeomHull();              // 0x001BCFE0
    ~hkGeomHull() { hkArray_free(m_edges); }
    // The hull of one point, of a segment and of a triangle (a collinear
    // triangle gives the segment of its longest side).
    void setPoint(int a);                      // 0x001BCAE0
    void setSegment(int a, int b);             // 0x001BCB40
    void setTriangle(int a, int b, int c);     // 0x001BCBF0
};
PON_SIZE(hkGeomHull, 0x410);

// The builder's tolerances (0x34 bytes, on the callers' stacks). Offsets
// whose use is known are named after it (hypotheses).
struct hkGeomConvexHullTolerances {
    hkBool m_removeRedundantVertices;   // 0x00: enables 0x001B93A0's pass
    f32 m_weldDistance2;                // 0x04: sorted points closer than this (squared) are welded
    f32 m_08;                           // 0x08
    f32 m_0C;                           // 0x0C
    f32 m_planeWeldDistance2;           // 0x10: 0x001B9C10 welds plane equations with it
    f32 m_verifyTolerance;              // 0x14: 0x001BD610's plane distance
    f32 m_18;                           // 0x18
    f32 m_1C;                           // 0x1C
    f32 m_20;                           // 0x20: the merge's starting wrap tolerance
    f32 m_24;                           // 0x24
    f32 m_28;                           // 0x28
    f32 m_2C;                           // 0x2C
    f32 m_30;                           // 0x30: 0x001B8860's angle tolerance
};
PON_SIZE(hkGeomConvexHullTolerances, 0x34);

// hkGeometry (Havok header structure; SX2Physics.cpp declares the same):
// vertices and 12-byte triangles.
struct hkGeometryTriangle {
    s32 m_a, m_b, m_c;
};
struct hkGeometry {
    hkArray<hkVector4> m_vertices;              // 0x00
    hkArray<hkGeometryTriangle> m_triangles;    // 0x0C
};

// ---- elements of the sorted arrays ------------------------------------------------------------
// An edge with an angle (8 bytes; 0x001B7990 sorts them by the angle).
struct hkGeomEdgeAngle {
    hkGeomEdge* m_edge;   // 0x00
    f32 m_angle;          // 0x04
};
PON_SIZE(hkGeomEdgeAngle, 8);
// A candidate triangle of the merge's wrap (20 bytes; 0x001B77F0 sorts them by
// the key at +0x10).
struct hkGeomWrapCandidate {
    hkGeomEdge* m_edgeA;   // 0x00
    hkGeomEdge* m_edgeB;   // 0x04
    void* m_parent;        // 0x08
    u32 m_vertex;          // 0x0C
    f32 m_key;             // 0x10
};
PON_SIZE(hkGeomWrapCandidate, 0x14);

// The comparisons (cdecl, hkBool returned through the hidden pointer), passed
// as immediates to the sorts (config/function_overrides.d/hkGeometryUtility.tsv).
typedef hkBool* (*hkGeomVectorLess)(hkBool* result, const hkVector4* a, const hkVector4* b);
typedef hkBool* (*hkGeomEdgeAngleLess)(hkBool* result, const hkGeomEdgeAngle* a, const hkGeomEdgeAngle* b);
typedef hkBool* (*hkGeomWrapCandidateLess)(hkBool* result, const hkGeomWrapCandidate* a,
                                           const hkGeomWrapCandidate* b);
hkBool* hkGeom_lessXyz_001B75D0(hkBool* result, const hkVector4* a, const hkVector4* b);
hkBool* hkGeom_lessAngle_001B7670(hkBool* result, const hkGeomEdgeAngle* a, const hkGeomEdgeAngle* b);
hkBool* hkGeom_lessKey_001B76A0(hkBool* result, const hkGeomWrapCandidate* a, const hkGeomWrapCandidate* b);

// Quicksorts of [lo, hi] (cdecl; the second recursion is a loop).
void hkGeom_quickSortVectors_001B76D0(hkVector4* p, int lo, int hi, hkGeomVectorLess less);
void hkGeom_quickSortWrapCandidates_001B77F0(hkGeomWrapCandidate* p, int lo, int hi, hkGeomWrapCandidateLess less);
void hkGeom_quickSortEdgeAngles_001B7990(hkGeomEdgeAngle* p, int lo, int hi, hkGeomEdgeAngleLess less);

// ---- helpers (src/havok/hkutilities/hkGeometryUtility.cpp) -------------------------------------
// out = a - b, four lanes (x87). /GL convention (config/custom_conventions.d):
// out in EAX, b in ECX, a on the stack.
void hkGeom_sub4_001B7640(hkVector4* out, const hkVector4* b, const hkVector4* a);
// The box of the points (min at +0, max at +0x10); untouched when empty.
void hkGeom_calcAabb_001B7AA0(const hkArray<hkVector4>* points, hkAabb* aabb);
// Moves the points into the unit box around the origin: extent = max - min,
// center = (min + max) / 2, p = (p - center) / extent (per axis where the extent
// exceeds FLT_EPSILON), w = 0.
void hkGeom_normalizePoints_001B7BA0(hkArray<hkVector4>* points, hkVector4* extent, hkVector4* center);
// The inverse: p = p * extent + center.
void hkGeom_denormalizePoints_001B7D80(hkArray<hkVector4>* points, const hkVector4* extent, const hkVector4* center);
// Welds sorted points closer than sqrt(distance2) (the first stays); the
// number left in *numOut.
void hkGeom_weldSortedPoints_001B8BE0(f32 distance2, hkArray<hkVector4>* points, int* numOut);
// Keeps the points whose w is 0.
void hkGeom_removeMarkedPoints_001B8F90(hkArray<hkVector4>* points);
// Marks (w = 1) points on hull edges between their neighbours and points whose
// faces are coplanar; *changed when one was marked.
void hkGeom_removeRedundantVertices_001B93A0(hkGeomHull* hull, int lo, int hi, const hkGeomConvexHullTolerances* tol,
                                             hkBool* changed);
// The hull's triangles into the geometry.
void hkGeom_hullToGeometry_001BA7B0(const hkGeomHull* hull, hkGeometry* geometry);
// Drops the points the hull does not use and renumbers its edges.
void hkGeom_compactVertices_001BA920(hkGeomHull* hull, hkArray<hkVector4>* points);
// The hull of points[lo..hi] (w == 0), divide and conquer.
void hkGeom_buildHullRecursive_001BC3F0(const hkGeomConvexHullTolerances* tol, hkArray<hkVector4>* points, int lo,
                                        int hi, hkGeomHull* hull);
// One attempt: points copied into usedPoints, sorted, normalised, welded, the
// hull built (repeated while vertices are removed), the points restored.
void hkGeom_buildHull_001BC850(const hkGeomConvexHullTolerances* tol, const hkVector4* points, int numPoints,
                               hkGeomHull* hull, hkArray<hkVector4>* usedPoints);
// Up to four attempts with relaxed tolerances until 0x001BD610 accepts one.
void hkGeom_buildConvexHull_001BC990(const hkVector4* points, int numPoints, hkGeomHull* hull,
                                     hkArray<hkVector4>* usedPoints);
// The strided input as hkVector4s (copied unless already 16-byte vectors).
void hkGeometryUtility_buildConvexHull_001B7100(const hkStridedVertices* vertices, hkGeomHull* hull,
                                                hkArray<hkVector4>* usedPoints);
// The game's entry point: hull vertices and triangles into the geometry, plane
// equations into planes.
void hkGeometryUtility_createConvexGeometry_001B7290(const hkStridedVertices* vertices, hkGeometry* geometry,
                                                     hkArray<hkVector4>* planes);

// ---- the merge (src/havok/hkutilities/hkGeomConvexHullMerge.cpp) --------------------------------
// The hull of two hulls (left's points before right's) into out: 0 when merged
// (also hulls of one or two points), 1 when no wrapped band closed (out keeps
// no edges; the caller then takes the left hull's).
int hkGeom_mergeHulls_001BB940(const hkGeomConvexHullTolerances* tol, hkGeomHull* left, hkGeomHull* right,
                               hkGeomHull* out);

// ---- plane equations and verification (src/havok/hkutilities/hkGeomConvexHullPlanes.cpp) --------
// The plane equations of the hull's faces; *result: whether no plane was left.
hkBool* hkGeom_buildPlaneEquations_001BA870(hkBool* result, const hkGeomConvexHullTolerances* tol,
                                            const hkGeomHull* hull, const hkArray<hkVector4>* points,
                                            hkArray<hkVector4>* planes);
// Whether the hull is valid for the input points.
hkBool* hkGeom_verifyHull_001BD610(hkBool* result, const hkGeomConvexHullTolerances* tol, const hkVector4* points,
                                   int numPoints, hkGeomHull* hull, hkArray<hkVector4>* usedPoints);
