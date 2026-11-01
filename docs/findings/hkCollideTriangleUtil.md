# hkCollideTriangleUtil.cpp (0x0019D490-0x0019E34F)

Closest points on triangles and line segments; all seven VALIDATED.

| Address | Function | Callers |
|---|---|---|
| 0x0019D490 | calcBarycentricCoordinates(p, a, b, c, out[3]) | 0x001A4CB0 |
| 0x0019D7C0 | hkLineSegmentUtil_closestLineSegLineSeg(startA, dirA, startB, dirB, result) -> clamp flags | capsule agents |
| 0x0019DA60 | hkLineSegmentUtil_closestPointLineSeg(p, a, b, out) -> 8 / 4 / 0 | sphere-triangle agents, 0x0019DFC0 |
| 0x0019DB40 | setupClosestPointTriangleCache(vertices, cache) | sphere-triangle agents |
| 0x0019DC80 | setupTriangleEdgeCache(vertices, cache) | 0x00189700 ... |
| 0x0019DE50 | setupEdgePlanes(vertices, cache, planes[4], normal) | capsule-triangle agents |
| 0x0019DFC0 | closestPointTriangle(p, vertices, cache, result) -> 0 inside / 1 | sphere-triangle agents |

- Observed: the Gram determinant in 0x0019D490 is compared unrounded but used
  rounded (fst); in 0x0019DB40 it stays unrounded.
- Observed: the region table 0x002B17F4 (bytes FF 00 01 FA 02 F9 F8 FF, then
  edge ends at +0x08 / +0x0A / +0x10 / +0x12) maps the sign mask of the three
  barycentric weights (0.001 slack, 0x0027F138 / 0x002B1808) to a vertex
  (0..2, its two edges tested) or an edge (< 0).
- Inverse lengths: rsqrtss with one Newton step (0x0019DC80, edge case of
  0x0019DFC0) or x87 fsqrt + fdivr (vertex case of 0x0019DFC0). The port
  computes rsqrtss exactly (port/libc/x86.c), so these results can differ
  slightly there.
- Mutation notes: x87 vs float division of a single quotient and `sF` vs `s`
  in a compare survive (double rounding rarely differs); the others fail.
