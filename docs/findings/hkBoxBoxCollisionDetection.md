# hkBoxBoxCollisionDetection.cpp (0x0019EAF0-0x0019FFFF)

The box-box query object (0x110 bytes, constructor 0x00191690 in part 1's
hkBoxBoxAgent.cpp) and its manifold (0x60 bytes, constructor 0x001A1600 in
part 2's range); the object's code continues to 0x001A16AF (part 2:
0x001A0150-0x001A16AF). Shared declarations: hkBoxBoxCollisionDetection.h.
All 21 functions VALIDATED.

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
