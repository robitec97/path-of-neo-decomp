# hkBoxBoxCollisionDetection.cpp (0x0019EAF0-0x001A16AF)

The box-box query object (0x110 bytes, constructor 0x00191690 in part 1's
hkBoxBoxAgent.cpp) and its manifold (0x60 bytes, constructor 0x001A1600 in
part 2's range); the object's code continues to 0x001A16AF (part 2:
0x001A0150-0x001A16AF). Shared declarations: hkBoxBoxCollisionDetection.h.
All 21 functions of part 3 VALIDATED; the 14 of part 2's range (added
2026-11-02, hk-shapeutil) VALIDATED too (0x001A0150 getSupportVertexOfA,
0x001A02C0 calcEdgeNormal, 0x001A03D0 calcEdgeContact, 0x001A0740
updateManifoldPoints, 0x001A0980 removeDivergentPoints, 0x001A0AF0
tryEdgePair, 0x001A0B70 tryEdgeNeighbours, 0x001A0C90 completeManifold,
0x001A1090 findNextFeature, 0x001A13E0 calcClosestPoints, 0x001A14F0
calcManifold, 0x001A15D0 removePoint, 0x001A1600 the manifold constructor,
0x001A1650 addPoint).

- Layout (observed): +0x70..+0xA0 aTb (columns, translation), +0xB0 B's centre
  in A's space, +0xC0 in B's space, +0xD0 / +0xDC face separations of A / B,
  +0xE8..+0x108 the nine edge separations (stored by group: [0], [3], [6] ...).
- Manifold points are 6 bytes at +0x20 (feature index, vertices, contact point
  id); +0x50 face-vertex points, +0x54 count, +0x58 complete, +0x59 the B-space
  normal at +0x10 is valid. Part 1's local struct has the id at +0x24 as well.
- Features: index 0..2 faces of A, 3..5 faces of B, 6.. edge pairs; a vertex is
  bits 4..6 of the u16 (corner table 0x002B1870); its sign float is 1.0 with
  bits 8..11 moved to bits 28..31.
- /GL register conventions: 0x0019EAF0 (EAX, EBX + one stack word) and
  0x0019EB80 (EAX, EDI) (config/custom_conventions.d).
- checkIntersection: degenerate edge axes (inverse length above 999.99994) get
  the separation -1e17 (0xDBB1A2BC) via 0x0019EDE0; the tolerance is read
  again for each edge group; the third group compares through 0x0019ED50.
- Mutation note: reordering one four-term x87 sum of positive products
  survives (53-bit sums of positive float products rarely round differently in
  float); other mutations fail.
- Fixture note: two `{...}` lists of equal length in one test appeared to be
  drawn together (a branch stayed uncovered until one list got another
  length).

## Part 2's range (0x001A0150-0x001A16AF)

- Observed: the object continues after 0x0019FFE0 with the query's other
  methods and the manifold's (removePoint / constructor / addPoint end at
  0x001A16A6; hkGsk.cpp starts at 0x001A16B0).
- The vertex info's +0x3A is B's feature of an edge pair (axis in bits 0..3,
  vertex bits 4..6); an edge pair's feature index is 0x4000 | A's vertex
  bits | A's axis. For edges, calcEdgeNormal writes the normal into the
  info's first two vectors (A's / B's space); calcEdgeContact then the point
  on A's edge, the normal (+0x20) and the distance.
- findNextFeature: the largest of the 15 separations (x87 compares of the
  floats at +0xD0) picks the feature; a failed feature's separation becomes
  -FLT_MAX; at most eight tries. Tables 0x002B1820 (0, 1, 2 x3: A's axis;
  completeManifold reads it at axis + 1 / + 2 for the other axes) and
  0x002B1844 (B's axis).
- calcEdgeContact solves the edges' 2x2 system in x87 (53-bit): det =
  |(-2 rA_i)^2 4 rB_j^2 - c^2|, the parameters must lie strictly inside
  (FLT_EPSILON at .data 0x002E478C, a tunable), |edge x edge| >= m_keepRadius
  (+0x64), distance <= tolerance.
- calcClosestPoints moves the point onto B (position - distance * normal)
  for features other than A's faces; the distance it stores again is the
  moved position's w.
- completeManifold's edge-neighbour part runs only when the .bss byte
  0x0037B21C is set; nothing in the image writes it (always skipped in the
  game).
- removePoint / addPoint ignore the bodies (the agent passes them).
- Mutation note: computing calcEdgeContact's second parameter from the
  rounded float t instead of the 53-bit quotient survives 1000 seeds (it only
  matters at the epsilon bounds); the float versions of det, num and the point
  update fail. findNextFeature's distance in float instead of x87 survives
  (sign * x is exact; only a double-rounding tie could differ).
