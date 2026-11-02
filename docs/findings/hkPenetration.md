# hkPenetration.cpp (Havok, 0x001A42E0-0x001A607F)

The penetration depth of two overlapping convex shapes, called only by the GJK solver 0x001A25B0
(hkGsk.cpp) through 0x001A5810 (cdecl: shapeA, shapeB, aTb, simplex, simplex points, output;
timer "TtPenetration" 0x002B19F8). Names are descriptive (hypotheses).

- Observed: the solver (0x60-byte local of 0x001A5810): aTb (+0x00), the shapes (+0x40/+0x44), the
  caller's simplex (+0x48: A's points, B's points (B's space), count at +0x80), a restart counter
  (+0x4C), the simplex points A - B (+0x50). solve 0x001A4CB0 grows the simplex to a tetrahedron
  (0x001A4690 first point from -translation, 0x001A47D0 segment, 0x001A48C0 triangle, the triangle's
  normal both ways for the fourth); degenerate steps drop a point and retry once. A point at the
  origin (|p|^2 <= 1e-6), a degenerate segment or a support within 0.001 of the triangle write the
  output directly (normal, point on A, distance 0 / sqrt, weight 0.5) and return 0; repeated
  degeneracy returns 2.
- Observed: the polytope (0x27F0-byte local, constructor 0x001A4BB0 / destructor 0x001A4AF0):
  free faces (in place, 100), faces (0x50 bytes: plane, three half edges {vertex, next, twin,
  face}, a state byte at +0x44; in place, 100), vertices (0x20 bytes: position, horizon edge; in
  place, 55). The tetrahedron comes from the link table 0x002B1A20 and is turned outwards by face
  3's plane. Each step: the closest face (first of equal distances), the support along its normal;
  converged when the support's height over any of the face's vertices is below 0.001 (.data vector
  0x002E4790); else the horizon (classify window starts at (1e-5, FLT_MAX), seen faces flooded
  recursively and freed with distance FLT_MAX) and the cone of new faces. A failed horizon or cone
  restarts: from one point, then from none with aTb's translation moved by a random vector in
  [-1e-4, 1e-4) (seeded by the restart count), giving up after 20 (result 2). Running out of
  vertices or faces gives result 1. The output face is the closest one, descended (at most ten
  times, 0x001A5C20) while the origin's barycentric projection is outside it; the simplex gets its
  three vertices (count 3), the output the point on A, minus the face's distance and normal.
- Observed: the polytope's arrays never reallocate (no capacity checks before appends; the
  frees in the destructor and in solve are dead in practice: the capacities keep the not-owned
  bit).
- Uninitialised data (original): growToTriangle's perpendicular direction leaves its w lane as it
  is (only x, y, z set; harmless for box / sphere supports, which overwrite w); the random
  offset's w lane is never written, so a second restart adds stack garbage to aTb's translation w.
  The reconstruction keeps both (undefined) lanes; the solve test stubs randomVector and writes
  all four lanes with `out=`.
- Not reconstructed: 0x001A4AC0 (an hkArray of 0x50-byte elements' destructor), reached only from
  the exception-unwind funclets 0x002179E4 / 0x00217A14. The jump table of solve is
  0x001A57F8-0x001A580B. The original's frame (0x3004 bytes) is allocated through __chkstk
  0x001FCB90 (config/transparent.d/hkPenetration.tsv).
- Status: all 22 functions VALIDATED (0x001A42E0, 0x001A43C0, 0x001A4430, 0x001A44C0, 0x001A45A0,
  0x001A4690, 0x001A47D0, 0x001A48C0, 0x001A4AF0, 0x001A4BB0, 0x001A4CB0, 0x001A5810, 0x001A58D0,
  0x001A5970, 0x001A59E0, 0x001A5AB0, 0x001A5B30, 0x001A5C20, 0x001A5D40, 0x001A5DB0, 0x001A5E80,
  0x001A5FD0).
- Harness notes: the polytope functions run on a tetrahedron built by pokes ("tet", generated from
  the link table); solve runs everything for real (execute=) on box / segment / flat box / point
  boxes, a 96-point convex vertices sphere (fills the polytope: result 1) and a fake shape whose
  slot-12 stub writes random vertices (restarts, 20-restart limit with the counter poked); a second
  `this` (0x4F100100) holds the exact flat case (support exactly 0.001 from the triangle: result 2).
  Point against point loops for ever in both builds (about 2% of solve's seeds time out:
  inconclusive). The list / array frees are `dead=` (capacities never lose the not-owned bit).
- Mutations: x87 -> float in randomVector, the cross operand order in computePlane and the tie in
  the perpendicular lane choice fail; `t >= lo` for `t > lo` in classify survives (equivalent: equal
  values store the same float).
