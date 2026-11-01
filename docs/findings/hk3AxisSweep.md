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
| Slot | Address | Notes |
|---|---|---|
| 0 | 0x0020CBF0 | deleting destructor (VALIDATED) |
| 1 | 0x00209740 | 1,280 bytes, ret 0xC: add an object (uses 0x00206FB0, 0x00208270, local arrays 0x00208C10 / 0x00208CA0) |
| 2 | 0x0020C360 | ret 0xC (0x00209420, 0x0020A200, 0x00207540) |
| 3 | 0x00209C40 | ret 8: remove an object (0x002070B0, 0x00207290) |
| 4 | 0x0020C820 | ret 8 (0x00209600, 0x0020A200, calls 0x001BA680 / 0x001BA710) |
| 5 | 0x00207640 | 3,120 bytes, ret 0x14: update AABBs |
| 6 | 0x0020AD90 | no arguments (0x002075C0, hkdynamics 0x001A8060 / 0x001A7E90) |
| 7 / 8 | 0x00208310 / 0x00208380 | get AABBs of all / one object (0x00207310: dequantise one node) |
| 9 | 0x002083A0 | ret 8: query one AABB (0x002071B0) |
| 10 | 0x00208930 | ret 0xC |
| 11 | 0x00207410 | ret 0xC |
| 12 | 0x0020AFD0 | 2,336 bytes, ret 0xC: cast rays (collector slot 1 per handle) |
| 13 | 0x002072F0 | `(m_nodes.size - m_numMarkers) * 24 + 0x24` (a memory size) |
| 14 | 0x0020A600 | ret 8 |
| 15 | 0x0020B8F0 | 2,320 bytes, ret 8: cast AABB |
- Local arrays (hkLocalArray<T> ctor / dtor pairs on hkMemory's stack, slots 9 / 10):
  0x00208AE0 / 0x00208B70, 0x00208C10 / 0x00208CA0, 0x00208D40 / 0x00208DD0,
  0x00208E70 / 0x00208F00; recursive sorts 0x00207210, 0x002074B0, 0x00207540, 0x002075C0;
  0x00206F90 a class-0x1C operator delete (cdecl, size from +4; no code reference).

## Status
VALIDATED: 0x00208AC0, 0x00208FA0, 0x0020C200, 0x0020C280, 0x0020CBF0 (generated).
Not reconstructed: slots 1-15 and their helpers (about 40 functions, 20 KB of SSE code):
the world calls them once objects are added (next traps of the Mac build after part 2's).
