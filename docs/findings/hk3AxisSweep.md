# hk3AxisSweep, the world's broad phase (0x00206F90-0x0020CC1F)

src/havok/hkcollide/broadphase/hk3AxisSweep.{h,cpp}. Class name hypothesis (sweep and prune
over three axes of 16-bit quantised end points).

## Observed
- Object 0x80 bytes, memory class 0x1C, vftable 0x002BA080 (16 slots). Layout: +0x10
  -worldMin, +0x20 -worldMin + span x 0x37800200, +0x30 65532 / span (w 0), +0x40
  hkArray<node 16 bytes>, +0x4C three hkArray<end point 4 bytes> (built / destroyed by the
  CRT's eh vector iterators with 0x00208AC0 / 0x001A7750), +0x70 2^n - 1 markers, +0x74 n,
  +0x78 markers (16 bytes: node index, value, hkArray<u16>), +0x7C an epsilon found by a
  23-step x87 bisection.
- Node: u16 min_y, min_z, max_y, max_z, min_x, max_x (end point indices), +0xC handle (a
  marker node: its byte offset | 1). End point: u16 value (bit 0 = maximum), u16 node.
  Node 0 holds the sentinels 0 and 0xFFFD on every axis.
- Quantisation (inline): (v + offset) * scale, minps 65532, maxps 0, + 65536, mantissa bits
  7-22, | 1 (min) or the 65531 / offsetHigh variant for maxima (0x002BA060 / 0x002BA070).
- Factory 0x0020C200: n = floor(log2(max(count, 1))); the world passes its marker count
  (0 in the game's first level).

## Slot map (vftable 0x002BA080) and helpers
Names follow Havok's broad phase interface where the behaviour matches (hypotheses).
| Slot | Address | Name | Notes |
|---|---|---|---|
| 0 | 0x0020CBF0 | deleting destructor | generated |
| 1 | 0x00209740 | addObject(handle, aabb, newPairs) | ret 0xC |
| 2 | 0x0020C360 | addObjectBatch(handles, aabbs, newPairs) | sorts + merges new end points |
| 3 | 0x00209C40 | removeObject(handle, delPairs) | moves the last node into the hole |
| 4 | 0x0020C820 | removeObjectBatch(handles, delPairs) | compacts nodes and axes |
| 5 | 0x00207640 | updateAabbs(handles[], aabbs, n, newPairs, delPairs) | incremental sort and sweep |
| 6 | 0x0020AD90 | defragment() | nodes reordered by x minimum |
| 7 | 0x00208310 | getAllAabbs(out) | |
| 8 | 0x00208380 | getAabb(handle, out) | `jmp 0x00207310` |
| 9 | 0x002083A0 | querySingleAabb(aabb, pairs) | pairs (NULL, handle), no markers |
| 10 | 0x00208930 | shiftAllObjects(shift, effective, objectsEnteringBorder) | |
| 11 | 0x00207410 | shiftBroadPhase(shift, effective, objectsEnteringBorder) | calls slot 10 with -shift |
| 12 | 0x0020AFD0 | castRay(input, collectors, striding) | world ray casts |
| 13 | 0x002072F0 | getAabbCacheSize() | (nodes - markers) x 24 + 0x24 |
| 14 | 0x0020A600 | calcAabbCache(aabb, cache) | the cache slots 12 / 15 accept |
| 15 | 0x0020B8F0 | castAabb(input, collector) | linear AABB cast |

Helpers: 0x00206F90 operator delete (class 0x1C, no reference), 0x00206FB0 / 0x002070B0
node renumbering after insert / remove, 0x002071B0 lower bound (thiscall on an axis, `this`
unused), 0x00207210 / 0x00207540 / 0x002075C0 quicksorts of 4-byte end points (identical code,
own recursion each, so never folded), 0x002074B0 the same over u16, 0x00207290 axis remove,
0x00207310 node -> AABB, 0x00208270 axis insert, 0x00209420 axis merge (slot 2), 0x00209600 axis
compaction (slot 4), 0x0020A200 batch pairs (slots 2 / 4), local arrays 0x00208AE0 / 0x00208B70
(4 bytes), 0x00208C10 / 0x00208CA0 (4 bytes, bit field), 0x00208D40 / 0x00208DD0 (16 bytes),
0x00208E70 / 0x00208F00 (1 byte). Data: 0x002EA40C, the node field offsets {8, 0xA, 0, 4, 2, 6}
(min / max per axis), defined here (PON_DATA).

## Semantics (observed)
- Quantisation (slots 1, 2, 5, 9, 14): min = ((v + offsetLow) x scale clamped to [0, 65532] +
  65536) bits >> 7, & 0xFFFE; max the same with offsetHigh, | 1. The casts use offsetLow for
  both corners, clamp at 65531 and keep bit 0 as it is.
- x overlaps (slots 1, 3, 9, 14): a bit per node, toggled by the end points scanned from the
  marker below the minimum (its own bit, its list, minus minima inside its interval) or from
  index 1, up to the minimum; then minima up to the maximum. y / z by the packed test
  `((a.max - b.min) | (b.max - a.min)) & 0x80008000` on the dwords at +0 / +4 (32-bit
  subtraction: the borrow of the low half reaches the high half). Slot 5 uses 16-bit
  differences for its y (z, x) and z (x, y) moves.
- Markers have no end points on y / z (their y / z indices are the sentinels'); objects
  overlapping a marker on x are in its list (u16 node indices), kept by slots 1, 3, 5 (x only),
  2, 4 (through 0x0020A200), 6 (renumbered).
- Slots 3, 4 and 6 renumber nodes; slot 4 marks removed nodes with the address of one of its
  locals (written into the nodes' handle field; nodes past the new size keep it).
- Slot 10 rounds shift x scale with fistp (round to nearest), clears bit 0, shifts every end
  point value strictly between 1 and 0xFFFC, clamping to 0 / 1 or 0xFFFC / 0xFFFD and reporting
  the node's handle (markers' included). The port computes the rounding with rint.
- castRay: a byte per node, low nibble = start inside on x / y / z (0x11 / 0x22 / 0x44 per end
  point at or below the start's value, scanned from the nearer end), high nibble = current
  point inside. 0x77 nodes go to every cast's collector first; then per cast the end points are
  walked in parameter order (t = value x 1/(dir x scale) - offset), entering a node (high
  nibble 7) reports it; the walk stops when t passes the fraction. Axes moving less than 2^-23
  of the position are not stepped (t = 2). Collector slot 1 returns the fraction in ST0
  (compared unrounded, stored as float).
- castAabb: the same with the box's leading faces (enter, report at 7) and trailing faces
  (leave); for a non-positive direction the faces and cursors swap.

## Harness notes
- Fixtures: three consistent sweeps generated by a Python model of the constructor and addObject
  (scratch `hk-sweep/gen.py`, `states.py`, `emit.py`; fixture "sweep"), one without markers and
  two with three, nodes reordered so that the last node is an object spanning two markers or a
  marker. The handles 0x4A040000 + 0x20 j hold the same node index in all three, so `this={...}`
  and handle lists combine freely (pokes are drawn independently per seed: aligned choices are
  not possible).
- Capacities include "full" and "below the size" so the reserve paths run; marker list sizes
  include one less than the list (an object missing from its marker list: the -1 index paths).
- Local arrays and pure helpers are executed (`execute=`); hkMemory's stack at 0x4C000000.
- The quicksorts' comparison object and 0x0020A200's add flag are single bytes in pushed dwords:
  config/callee_types.d rows compare the low byte.
- Collector slot 1 (0x00206D10 in the tests) is declared `ret=float` (callee_types) for
  `stub=...:f{...}`.

## Status (2026-11-02, hk-sweep)
All 42 functions of the range are VALIDATED (100% coverage, all seeds): the 5 of 2026-11-01
(0x00208AC0, 0x00208FA0, 0x0020C200, 0x0020C280, 0x0020CBF0, re-validated with the new
fixtures' header) and slots 1-15 (0x00209740, 0x0020C360, 0x00209C40, 0x0020C820, 0x00207640,
0x0020AD90, 0x00208310, 0x00208380, 0x002083A0, 0x00208930, 0x00207410, 0x0020AFD0, 0x002072F0,
0x0020A600, 0x0020B8F0) with their helpers 0x00206F90, 0x00206FB0, 0x002070B0, 0x002071B0,
0x00207210, 0x00207290, 0x00207310, 0x002074B0, 0x00207540, 0x002075C0, 0x00208270, 0x00209420,
0x00209600, 0x0020A200 and the local arrays 0x00208AE0, 0x00208B70, 0x00208C10, 0x00208CA0,
0x00208D40, 0x00208DD0, 0x00208E70, 0x00208F00. None of them is reached only from unwind
funclets; the funclets of their EH tables (0x00218B18-0x00218D08) lie in the block's unwind area
outside this range and are not needed by the port.
Ghidra missed 0x00206F90, 0x002072F0, 0x00208310, 0x00208380 (config/function_overrides.d rows).

Mutation checks (--no-record) failed as they should for slots 1, 3, 4, 5 and 0x00207310; three
surviving mutants are equivalent on reachable states: slot 3's `max_x > minIdx` vs `>=`
(distinct end points never share an index), castAabb's `v > 8` vs `>= 8` (8 only past an AABB
cache's 0xFFFC end sentinel, where the original walks past the array), castRay's x87 vs float
compare in `min(frac, f)` (same minimum either way).

Open points / hypotheses: Havok's names for slots 2-15 and the helpers (behaviour-based);
slot 4 writes the address of a local into removed nodes' handle field (nodes past the new size
keep it; the harness relaxes the stack pointer). The port computes slot 10's fistp rounding with
rint (`PON_PORT`), which differs from fistp only for |shift x scale| >= 2^31.

Port: the constructor / destructor passed 0x001A7750 to the CRT's eh vector iterators through
a PON_REF of their own (`hkArray_destruct_001A7750`), which the port linked as an unresolved
library import (its only remaining stub, ~/tools/pon-port/build/stubbed.txt). They now name
hkWorld.cpp's PON_FUNC `hkArray4_destruct_001A7750` (re-validated). Port build in
~/tools/pon-port/agents/hk-sweep: all 42 functions are in table.tsv at their addresses, none in
table_missing.txt.
