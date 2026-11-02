# hkGeometryUtility / convex hull builder (0x001B7100-0x001BD83F)

Status: **reconstructed** (2026-11-02, agent hk-geometry with two forks, one
file each). Library code: no `__FILE__` strings or RTTI in the range; the name
createConvexGeometry is the game's binding (SX2Physics.cpp), every other name
is descriptive (a hypothesis) and carries its address.

Files (`src/havok/hkutilities/`):
- `hkGeometryUtility.h`: shared types (hull, edge, tolerances, sort elements)
  and the cross-file prototypes.
- `hkGeometryUtility.cpp`: entry points, driver, recursion, sorts and
  comparisons, point helpers, redundant-vertex pass (25 functions).
- `hkGeomConvexHullMerge.cpp`: the merge of two hulls (15 functions).
- `hkGeomConvexHullPlanes.cpp`: plane equations and the verification (10).

Config: `function_overrides.d/hkGeometryUtility.tsv` (the three comparisons
passed as immediates: 0x1B75D0-0x1B7635, 0x1B7670-0x1B7692, 0x1B76A0-0x1B76C2),
`custom_conventions.d/hkGeometryUtility.tsv` (0x1B7640: EAX = out, ECX = b),
`names.manual.d/{hkGeometryUtility,hkGeomConvexHullPlanes,hkGeomConvexHullMerge}.tsv`,
`callee_types.d/hkGeomConvexHullMerge.tsv` (byte flags of 0x1BA550 / 0x1BB350,
0x1B8860's unrounded double in ST0).

Skipped: 0x1B7260 (hkArray of 8-byte elements, destructor of the member at +4),
reached only from the unwind funclets 0x218796 / 0x2188E6 / 0x2188F1 (the port
has no exceptions). No function crosses 0x1BD840.

## Algorithm (observed)

- **0x1B7290 createConvexGeometry(vertices, geometry, planes)**: local hull;
  0x1B7100 builds it into geometry->m_vertices; 0x1BA7B0 appends one triangle
  per face; 0x1BA870 computes the plane equations with a tolerance block whose
  +0 flag is 1.
- **0x1B7100**: stride 16 and 16-byte aligned input goes straight to 0x1BC990;
  otherwise x, y, z are copied (w left as the storage holds it) into a
  temporary hkArray<hkVector4> (setSize growth: max(2 cap, n)).
- **0x1BC990**: tolerance block (+0 flag 0, then 2e-5, 4e-6, 1e-6, 1e-5, 0.05,
  1e-6, 1e-6, 1e-8, 1e-6, 1e-4, 1e-5, 2e-5); build (0x1BC850) and verify
  (0x1BD610); on failure retry with flag 1, then +8 = 2e-7, then +0x30 = 1e-6
  (the fourth result is not checked). The first verdict is read from the local
  hkBool, the later ones through the returned pointer.
- **0x1BC850**: copy the points into usedPoints, quicksort them (x, y, z),
  normalise into the unit box (0x1B7BA0), weld (0x1B8BE0, +4 squared distance),
  then repeat { w = 0; edges cleared; 0x1BC3F0 over [0, n-1]; 0x1BA920 compact;
  0x1B8F90 drop marked; 0x1B93A0 pass; 0x1B8F90 } until two passes in a row
  remove nothing; denormalise.
- **0x1BC3F0** (recursive): count points of [lo, hi] with w == 0; up to three
  give setPoint / setSegment / setTriangle (indices from a 3-int in-place
  array, so its reallocation and release are dead code); more split at
  (lo + hi) / 2, each half rebuilt while 0x1B93A0 removes points, both halves
  checked against [lo, hi], all repeated while that removes points; then merge
  (0x1BB940), or the non-empty half copied; if the result has no edges the left
  half's edges are assigned (0x1BA4B0). The non-leaf path never sets the
  output hull's m_vertexBase (the merge does; a copied half leaves it as it
  was).
- **0x1B93A0** (enabled by tolerance +0): (1) per twin edge pair (a, b) with
  both points in use: points of [lo, hi] in use with |(b-a) x (p-a)|^2 < +8 are
  ordered by (b-a).(p-a) (start range [1e-6, |b-a|^2]); every point that is
  not one of the two extremes gets w = 1. (2) per point v in use (only when
  hi - lo > 2 and more than two edges): unit normals of the faces around v
  (walking cur = twin(next(cur))); if |sum|^2 > +0xC and every normal's dot
  with the sum's direction is >= 1 - +0xC (x87), v gets w = 1.
- **0x1BA920**: used points marked w = 2.0 (bit pattern 0x40000000, compared as
  an integer), compacted in order through an hkLocalArray<int> map, edges
  renumbered, used points' w cleared.
- **0x1B8BE0** weld: each sorted point is compared with the kept points before
  it whose x >= its x - 0.01 (x87); within the squared distance (x87
  differences, SSE squares, z + (y + x)) it is dropped together with the
  following points within that distance of the same kept point.
- **0x1B7BA0 / 0x1B7D80**: extent = max - min, center = (min + max) * 0.5 (x87
  sums, SSE halving); points (p - center) * diag(1/extent) (1 where extent <=
  FLT_EPSILON) through hkMatrix3::mul of a matrix whose first row is the point
  and whose other rows come from Havok's zero vector (0x37B7C0); w = 0. The
  inverse multiplies by diag(extent) and adds center.

## Data structures (observed)

- Hull (0x410, stack objects): +0 point base, +4 hkArray of 8-byte half edges
  with 128 in place (capacity 0x80000080). Edge: u16 vertex, u16 twin index,
  u16 next index, u16 m_info (a mark: visited in 0x1B93A0, merge states).
  setTriangle(a, b, c) builds edges {a,1,2} {b,0,5} {b,3,4} {c,2,1} {c,5,0}
  {a,4,3}; a collinear triangle (unit directions a->b, b->c within 1e-6
  squared) gives setSegment of the longest side (four-lane lengths).
- The constructors build each edge in a local and copy 8 bytes, so m_info is
  stale stack (in setTriangle the last edge's m_info is the upper half of
  (c.z - b.z)^2, a leftover SSE temporary). The reconstruction copies the local
  the same way (an empty `"+m"` asm barrier keeps clang from dropping the
  unassigned half word; the port's IR pass erases it).
- Tolerances (0x34): +0 hkBool (enables 0x1B93A0), +4 weld distance^2, +8
  collinearity / face-area threshold, +0xC coplanarity, +0x10 plane weld
  distance^2, +0x14 verification distance, +0x18 opposite-plane threshold
  (squared), +0x20 the merge's starting wrap tolerance, +0x30 0x1B8860's
  angle tolerance; +0x1C, +0x24, +0x28, +0x2C unread in this range.
- Sort elements: 16-byte points (0x1B76D0 with 0x1B75D0), 8-byte {edge, angle}
  (0x1B7990 with 0x1B7670), 20-byte wrap candidates {edgeA, edgeB, parent,
  vertex, key} (0x1B77F0 with 0x1B76A0). The quicksorts copy the pivot and call
  the comparison cdecl with a result hkBool on the stack.

## Plane equations and verification (hkGeomConvexHullPlanes.cpp)

- Face record (32 bytes): plane, three edge pointers (+0x10..+0x18, sorted by
  vertex by the thiscall 0x1B8B90), +0x1C never written.
- 0x1B9C10: each face once, from its lowest edge index; plane =
  normalise(normalise(a-b) x normalise(c-b)), w = -n.a; dropped when the squared
  cross length is below +8. The flat flag starts as "no planes" and is set when
  two faces have opposite planes (|n1+n2|^2 < (+0x18)^2, the square unrounded
  in x87) and 0x1B73B0 finds their edges forking from a shared vertex; side
  planes are then added through those edges (0x1B8D70). Planes are sorted
  (0x1B76D0) and welded (0x1B8BE0, +0x10). Its points argument is unread.
- 0x1BD610 fails when a point lies outside a plane by +0x14 or more, when an
  edge of a face is not shared with another face, or (solid hull, 0x1BD440) a
  face is degenerate, two faces share a plane within 0.001 per lane, an edge is
  shared twice, or (more than two points) faces - edges/2 + points != 2.
- 0x1BD130's x87 sums are unrolled by four with two association orders ((y+z)+x
  for elements 0-1 and the rest, (x+y)+z for 2-3); the second point set is SSE
  ((y+x) + (z+w)).

## The merge (hkGeomConvexHullMerge.cpp)

- 0x1BB940 mergeHulls(tol, left, right, out): out->m_vertexBase = left's;
  hulls of one or two edges are merged directly (0x1B7E90: collinear points
  keep the longest side, else a triangle). Otherwise a bridge edge is found
  (0x1B8640: an edge between the hulls with every point on one side of the
  plane through it, normal from 0x1B8430) and the band of triangles around the
  two hulls is wrapped gift-wrapping style: each round allocates a candidate
  list (an hkInplaceArray of 16 wrap candidates, 0x150 bytes from the memory
  manager's stack: slot 9 / 10 when the stack block is short); per candidate
  the direction of its parent's triangle is computed (degenerate normals fall
  back to the previous direction), 0x1BB6C0 gathers the angles of both hulls'
  vertices around the current edge (0x1B8860: an x87 pseudo-angle in [0, 8],
  returned unrounded in ST0, 1.7e38 when too close; ties resolved by 0x1BAE10),
  0x1B90B0 adds candidates keyed by angle, the list is sorted (0x1B77F0 with
  0x1B76A0) and 0x1BB7E0 looks for a closed band. After `left + right + 2`
  rounds the wrap tolerance (+0x20) grows by 1.1 per round (and the limit by
  one once it exceeds 1). There is no round limit: the loop ends only when a
  band closes (return 1, "no band", happens only when the loop never runs).
- Closing (0x1BB7E0 / 0x1BB350 / 0x1BB1C0): both hulls' edges are classified
  by the band in m_info: 3 seam, 1 kept, 2 kept seam edge, 0 unmarked; a flood
  fill (0x1BB1C0, a stack of 128 edges in place) fails on a conflicting mark.
- Stitching (0x1BAA60): kept edges of both hulls are copied into out
  (0x1BA550, with u16 index maps in hkLocalArray<u16>, 0x1BA680 / 0x1BA710),
  then the band's 16-byte entries (two edge pointers, then three vertex
  indices at +8, +0xC, +0xE) are turned into two new half edges each and the
  copies rewired (twins, nexts).
- Element types: band entry 16 bytes, wrap candidate 20 bytes (edges, parent,
  vertex, key), edge/angle pairs 8 bytes (sorted by 0x1B7990 with 0x1B7670).
- Unused: 0x1BA550's flag argument (pushed as a byte with stale upper bytes,
  config/callee_types.d/hkGeomConvexHullMerge.tsv, as 0x1BB350's flag).
- Dead code: 0x1BB940's release of the one-candidate in-place array (it never
  grows) and the frees of the "no band" path (only reached when no round ran);
  0x1BB350's `xor al, al` at 0x1BB667 (an all-2 band is closed under twin, so
  the state-3 flood fill cannot fail).

## Float notes

- The scalar code of this range is x87 (fld / fsub / fstp: one 53-bit operation
  rounded to float on the store; written with the x87 type), the vector code SSE
  (normalize3 = rsqrtss + one Newton step (0.5 r)(3 - (x r) r); dot3 = z + (y +
  x); four-lane length = (z + x) + (w + y)).
- Single x87 operations on float inputs round exactly like SSE (53 >= 2*24+2),
  so x87-versus-SSE mutants of single subtractions survive by construction;
  the x87 forms are kept because the original computes them that way.
- Compares: min/max in 0x1B7AA0 keep the bound when it compares below / above
  (NaN coordinates replace a bound); `fcomp; test ah, 5; jp` forms are
  `a < b` with NaN false; `test ah, 0x41; jne` forms are `a > b`.

## Harness notes

- out= writes four bytes: for hkBool frame locals it can overwrite clang's
  neighbouring locals (0x1BC990: ok, r and the tolerance flag are adjacent).
  The tests avoid that by running the producer for real (shallow= of 0x1B93A0
  in 0x1BC3F0, of 0x1BD610 in 0x1BC990) or by out= entries that rewrite the
  touched fields afterwards.
- Functions whose stubbed callees would hand stale stack to the caller (the
  edges' m_info) are tested with the hull constructors stubbed and fixed edges
  given through out= (0x1BC3F0), since a real constructor's stack differs per
  build.
- Recursion runs for real in both builds (the reconstruction's self-call binds
  to the loaded copy, the original's to itself).
- Dead code proved (dead= with the proof above each test): 0x1BCFE0
  0x1BD023-0x1BD038 (setSize(0) after a masked capacity); 0x1BC3F0
  0x1BC79A-0x1BC7B1 and 0x1BC81F-0x1BC834 (at most three indices into a
  3-element in-place array); 0x1B73B0 0x1B74E3-0x1B74F2 and 0x1B7569-0x1B7572
  (contradictory edge-pair conditions); 0x1BB350 0x1BB667; 0x1BB940
  0x1BC30B-0x1BC329, 0x1BC34F-0x1BC36D, 0x1BC380-0x1BC39C, 0x1BC3B5-0x1BC3D3.
- Mutation checks (--no-record): hkGeometryUtility.cpp 9 distinct mutants
  (3 caught: the coplanar mark and `proj > maxProj` in 0x1B93A0, the latter
  after a duplicate-point set was added; the first early return of 0x1BC990), planes 16 (15 caught), merge 24 (20 caught).
  Survivors are equivalent mutants (single x87 operations on floats, which
  round like SSE; `m != last` in 0x1B93A0, which cannot be false; wrap-limit
  effects after the limit) or exact-equality boundaries (`<` versus `<=` at a
  tolerance) no input hits. The remaining driver mutants (0x1BC850, 0x1BC3F0,
  0x1B7100) were not run: each run waited minutes on the shared build lock.
- The merge's tests use points found with a float32 model of the unit-vector
  arithmetic (degenerate normals, an x87-versus-float sum probe in 0x1B8860);
  loops past their in-place capacity run hkArrayUtil::reserveMore shallow.

## Port

Full port build (PON_PORT_BUILD=~/tools/pon-port/agents/hk-geometry,
2026-11-02): all three files compile into the core, all 50 functions are in
table.tsv at their original addresses, none is an import, so stubbed.txt and
table_missing.txt list nothing from this range (createConvexGeometry was the
range's stub). PathOfNeo was not run.
