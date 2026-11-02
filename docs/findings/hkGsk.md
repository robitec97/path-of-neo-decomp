# hkGsk.cpp (Havok, 0x001A16B0-0x001A3E7F)

The GJK-type closest point solver of the convex agents ("Gsk" after the
agent's timers; hkGskAgent.cpp declares the four entry points) and its
simplex cache. Ten functions, all VALIDATED unless noted in the status list
at the end. No strings; names are hypotheses.

- Observed layout of the cache (0x0C bytes): four u16 vertex ids (A's first,
  then B's), s8 dimA (+8), dimB (+9), maxDimA (+0xA), maxDimB (+0xB). The
  maxima come from the shapes' slot 15 (box: the folded `or eax, -1` 0x000FA179,
  i.e. no limit; sphere: 1; a triangle B: 3).
- Observed layout of the solver (0x170 bytes, a stack object the agents never
  initialise): +0 dimA, +4 dimB, +8 dimB when the direction was last set
  (reduceEdgeTriangle uses `== 2` to pick its method), +0x0C a byte that
  makes a touching simplex return 3 without the penetration query (never
  written by any caller: stack contents), +0x10 a side blocked for this
  iteration (1: A, -1: B; set by reduceEdgeTriangle, cleared each
  iteration), +0x20 A's vertices (A's space, w = id), +0x60 a parallel array
  only moved, never filled or read, +0xA0 B's vertices in A's space, +0xE0
  B's in B's space (w = id), +0x120 the direction (from A to B), +0x130 the
  closest segment points (hkClosestLineSegLineSegResult), +0x160 the last
  triangle region tests.
- getClosestFeature 0x001A3080: GJK in A's space. Each iteration doubles a
  tolerance (from 1e-10, 0x2EDBE6FF), clears +0x10 and runs the simplex step:
  a switch on (dimA << 3 | dimB) - 9 (jump table 0x001A3E30, index bytes
  0x001A3E5C): (1,1) point, (1,2)/(2,1) edge, (1,3)/(3,1) triangle
  (getTriangleRegion), (1,4)/(4,1) tetrahedron (0x001A1D20), (2,2) segments
  (hkLineSegmentUtil_closestLineSegLineSeg), (2,3)/(3,2) reduceEdgeTriangle;
  the step ends with a direction (+8 = dimB) or "touching". It stops when
  touching or when FLT_EPSILON * tolerance * |n|^2 >= d^3 (x87, d the
  distance of B0 - A0 along n); otherwise it adds A's support vertex along n
  (odd iterations first) or B's against it (even iterations first) if it is
  beyond the simplex by more than |n|^2 * tolerance (|s| s compared in x87).
  Touching: the penetration query 0x001A25B0, or (with +0x0C set) the counts
  limited to 3 + 1 / 1 + 3 and result 3. Output: unit normal and distance,
  ids back into the cache.
- The simplex step is one inline function: 0x001A25B0 has a second copy
  (jump table 0x001A302C / 0x001A3058) whose direction is overwritten by the
  query's normal; its (2,3), (3,2), (1,4) and (4,1) cases cannot run there
  (counts after the copy-back and reduceSimplex: see the dead= proof).
- getPenetration 0x001A25B0 hands up to four Minkowski points (A's vertex
  paired with B's) and the vertices to 0x001A5810 ("TtPenetration", another
  file) with a 6-argument cdecl call (shapes, aTb, the simplex {A[4], B[4] in
  B's space, count at +0x80}, the Minkowski points, a 0x30-byte output of
  which only the normal is used: hkPenetration.cpp), copies
  three vertices per side back, drops duplicates (|a - b| not above Havok's
  zero vector 0x0037B7C0), reduces more than four vertices (reduceSimplex
  0x001A2360) and runs the simplex step; the direction becomes -normal.
- /GL conventions (config/custom_conventions.d/hkGsk.tsv): 0x001A18F0 (EDI
  vertices) and 0x001A1D20 (EAX vertices, EBX point, + the sign on the
  stack). getTriangleRegion 0x001A1B40 preserves ECX: reduceEdgeTriangle
  uses ECX after calling it (tests execute it).
- Tables (.rdata): 0x002B17F4 s8[8] (triangle region -> vertex, < 0: edge
  index - 8), 0x002B17FC {2, 0, 1} / 0x002B17FE {1, 2, 0} (a triangle
  vertex's two others), 1e-6 (0x0029F0A8), 1.1 (0x0027ED08), FLT_EPSILON
  (0x002B1908).
- Float: products in comparisons are x87 (exact 53-bit products of floats);
  divisions x87 where the original stores the quotient (tetrahedron ratios);
  the crossing parameter of reduceEdgeTriangle is SSE (divss).

## Tests

- Real shapes (boxes, a sphere, a triangle) and five transforms (apart,
  overlapping, rotated, deep inside, touching) with the shapes' slots and the
  vector library executed ("geo" fixture); the helpers on small-coordinate
  simplices with ties ("st").
- getPenetration's query is stubbed: its outputs are 35 aligned scenarios
  (out= lists of equal length share a draw): duplicate vertices of each kind,
  a point side against a triangle (vertex, edge and inside regions, obtuse
  corners, collinear triangles); an identity transform (0x40200600) keeps the
  scenarios' geometry.
- Mutations: the float version of selectTriangleVertex's product comparison
  fails (a crafted near tie, (1 + 2^-12)^2 against 1 + 2^-11); float versions
  of the other x87 comparisons (tetrahedron ratio, GJK stop test, |s| s
  tests, the edge-triangle ratios) survive: products of two floats are exact
  in x87, so only products within an ulp of each other decide differently.
  Logic mutants: see the report.

## Status

All ten VALIDATED: 0x001A16B0, 0x001A17A0, 0x001A18F0, 0x001A1AA0, 0x001A1B40,
0x001A1D20, 0x001A1F80, 0x001A2360, 0x001A25B0 (with dead= for its
unreachable cases, proof in the test comment), 0x001A3080.
