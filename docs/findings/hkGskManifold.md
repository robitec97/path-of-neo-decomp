# hkGskManifold.cpp (0x0019CD50-0x0019D48F)

The GSK agents' contact manifold: up to four cached points (0x30 bytes: the
point on A and on B in their bodies' spaces, the normal; lane w holds the
weight, the contact point id | 0x3F000000 as float bits, the distance).
All four functions VALIDATED.

- Observed: the GSK agent's processCollision 0x00192600 ("LtGsk") keeps the
  points at agent+0x30 and the count at +0x18; 0x00188E30 is the other caller.
- Observed: the tolerances block at hkCollisionInput+0x0C: +4 the radius within
  which a new point replaces a cached one (squared on the x87 stack, unrounded),
  +8 the lateral drift that drops a cached point (squared, rounded to float).
- Observed: 0x0019CD90 returns the new count (4) in EAX; 0x0019CFF0 stores it.
  Its two body arguments are not read.
- 0x0019CFF0's fifth point lives in a frame local; the reduction copies the
  last point over the dropped one, so the spare is never kept.
- Tests: contact manager stub vftable (fake slots 0x5B610004 / 0x5B610008,
  config/stub_stack_bytes.d/hkGskManifold.tsv); 0x001B69D0 executed,
  0x0019CD90 shallow; the built contact point is compared with `deref`.
- Mutation note: replacing `drift < maxDrift2` by `<=` survives (no seed hits
  equality); other mutations fail.
