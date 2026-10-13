// Adjacency.h - triangle adjacency for the stripper (Z:\M3\Code\SG\Stripper\Adjacency.cpp).
//
// observed: the file name comes from the __FILE__ strings of its allocations.
// Init() copies the triangles (32-bit or 16-bit vertex references, or the
// implicit 0,1,2 when the caller gives none) and lists their three edges with
// the smaller vertex reference first; CreateDatabase() radix-sorts the edges
// (by face, then first, then second reference) and links the two triangles of
// every shared edge; an edge shared by three triangles fails (non-manifold;
// the caller then prints "sgStripifyMesh() - non-manifold strip").
// observed: a link holds the neighbour's triangle index in its low 30 bits and
// the edge number within the neighbour in the top 2 bits; -1 = no neighbour.
// hypothesis: the library is Pierre Terdiman's public triangle stripper (same
// four file names); the names Adjacencies / AdjTriangle / AdjEdge follow it.
// Member names are descriptive.
#pragma once
#include <pon/pon.h>

// One edge of one triangle (Ref0 < Ref1 or equal).
struct AdjEdge {
    u32 Ref0;     // 0x00
    u32 Ref1;     // 0x04
    u32 FaceNb;   // 0x08: triangle the edge belongs to
};
PON_SIZE(AdjEdge, 0x0C);

// Edge e of a triangle runs between: 0 = VRef[0]-VRef[1], 1 = VRef[0]-VRef[2], 2 = VRef[1]-VRef[2].
struct AdjTriangle {
    u32 VRef[3];   // 0x00: vertex references
    u32 ATri[3];   // 0x0C: link per edge (see above)

    u8 FindEdge(u32 vref0, u32 vref1);         // 0x0017A7F8: edge number, 0xFF = none
    u32 OppositeVertex(u32 vref0, u32 vref1);  // 0x0017A84E: vertex not on that edge, -1 = none
};
PON_SIZE(AdjTriangle, 0x18);

// Input of Adjacencies::Init().
struct AdjacenciesCreate {
    u32 NbFaces;         // 0x00
    const u32* DFaces;   // 0x04: 3 references per triangle, or NULL
    const u16* WFaces;   // 0x08: used when DFaces is NULL
};
PON_SIZE(AdjacenciesCreate, 0x0C);

class Adjacencies {
public:
    Adjacencies();                                                         // 0x0017A784
    ~Adjacencies();                                                        // 0x0017A797

    bool Init(AdjacenciesCreate& create);                                  // 0x0017A9B8
    bool CreateDatabase();                                                 // 0x0017AA9C
    bool AddEdge(u32 ref0, u32 ref1, u32 face);                            // 0x0017A7C0
    bool AddTriangle(u32 ref0, u32 ref1, u32 ref2);                        // 0x0017A8A9
    bool UpdateLink(u32 firstTri, u32 secondTri, u32 ref0, u32 ref1);      // 0x0017A949

    u32 mNbEdges;           // 0x00
    u32 mCurrentNbFaces;    // 0x04: triangles added so far
    AdjEdge* mEdges;        // 0x08: 3 per triangle; freed by CreateDatabase()
    u32 mNbFaces;           // 0x0C
    AdjTriangle* mFaces;    // 0x10
};
PON_SIZE(Adjacencies, 0x14);
PON_OFFSET(Adjacencies, mEdges, 0x08);
PON_OFFSET(Adjacencies, mFaces, 0x10);
