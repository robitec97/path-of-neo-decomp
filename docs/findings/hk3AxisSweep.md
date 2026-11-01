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

## Decoded so far (observed from the disassembly, nothing written yet)
- Object quantisation in slot 1: min = (bits(((min + m_offsetLow) * scale) clamped + 65536) >> 7)
  & 0xFFFE (bit 0 clear), max = (same with m_offsetHigh >> 7) & 0xFFFF | 1. (The constructor's
  epsilon bisection uses the `| 1` form; that is not the min rule.)
- The handle's dword +0 is the node index (slot 1 writes it, slot 8 reads it).
- 0x00208270 (thiscall on one axis array, ret 0x18): (nodesData unused, nodeIndex, minValue,
  maxValue, u16* outMin, u16* outMax). size += 2 (reserve: max(2 x capacity, size)); moves end
  points up by 2 while maxValue <= value (unsigned), stores max at p[2], then by 1 while
  minValue < value, stores min at p[1]; out indices = position. Slot 1 passes m_nodes.m_data
  as the unused first word (compare it).
- 0x00206FB0 / 0x002070B0 (thiscall, `this` unused, ret 0xC; MMX): (nodes, count, node) shift
  every node's six end point indices after an insert / removal: per u16 lane (signed compare)
  +1 if > newMin - 1 and +1 if > newMax - 2 (insert); 0x002070B0 compares with min / max and
  subtracts. Lanes of the handle are masked (0x00206FB0 leaves those stack words unset).
  Write as scalar code (behaviour, not MMX).
- Slot 1 0x00209740 (handle, aabb, hkArray<hkBroadPhaseHandlePair>& newPairs): new node at
  m_nodes.m_size (reserveMore 16), 0x00208270 on axes 0 / 1 / 2 (x: min_x / max_x, y: min_y /
  max_y, z: min_z / max_z), 0x00206FB0(nodes, nodeIndex, node), node->m_handle = handle,
  handle->m_id = index; bitfield hkLocalArray (0x00208C10, (size >> 5) + 4 words; needs
  `out=0x00208C10:ecx@0:...` because the constructor is stubbed), (size >> 7) + 1 movaps
  clears; marker (index minX >> (16 - ld2), if > 0): toggle the marker's node and its list,
  clear bits of minima inside the marker's own [min_x + 1, max_x); toggle every end point
  from there (or axis[1]) up to the new min_x; skip one; toggle minima up to max_x. Then per
  set bit: y/z overlap test `((newMax - otherMin) | (otherMax - newMin)) & 0x80008000` on
  packed dwords (+0, +4); handle bit 0 clear: pairs.pushBack({handle, other}) (reserveMore 8),
  else markers[(handle & ~1)].list.pushBack((u16)nodeIndex) (reserveMore 2). Destructor
  0x00208CA0.
- 0x00207310 (thiscall, ret 8): node -> AABB: x, y = value * (x87)(1 / scale) (53-bit), z =
  value * (f32)(1 / scale.z) (spilled), each rounded to float; w 0; minus m_offsetLow (min
  and max alike). Slot 7 0x00208310 (ret 4): out.setSize(m_nodes.m_size) (reserve exact, 0x20)
  and 0x00207310 per node. Slot 8 0x00208380: node = &nodes[handle->m_id], `jmp 0x00207310`.
- Slot 11 0x00207410 (ret 0xC): slot 10(-shift, &effective, arg3); m_offsetLow += effective;
  m_offsetHigh = m_offsetLow + (f32)(1 / scale) per lane (w 0); *arg2 = -effective.
- Slot 13 0x002072F0: `(m_nodes.m_size - m_numMarkers) * 24 + 0x24`.
- 0x002071B0 (stdcall, ret 0xC): (begin, end, u16 value) binary search over 4-byte end points
  while the span exceeds 0x40 bytes, then a linear scan to the first value >= value.
- 0x00207210 / 0x00207540 / 0x002075C0: three identical quicksorts (cdecl; 4-byte elements by
  the u16 at +0, unsigned; pivot data[(lo + hi) >> 1]; second recursion a loop; 4th argument
  a comparison object passed on, use argmask as 0x00206B60 does); 0x002074B0 the same over
  u16 elements. 0x00207290 (thiscall on an axis, ret 8): removes the end points at indices
  arg1 < arg2 with two `rep movsd` moves (by one up to arg2 - 1, then by two), size -= 2.
- Local arrays: element sizes 4 (0x00208AE0 / 0x00208B70), 4 (0x00208C10 / 0x00208CA0), 16
  (0x00208D40 / 0x00208DD0), 1 (0x00208E70 / 0x00208F00); same code as part 2's
  hkLocalArray_construct / _destruct with bytes (n x size + 15) & ~15. Specialise with element
  types part 2 does not use (it has hkBroadPhaseHandlePair, hkWorldObject*, hkUnionFindEdge,
  hkIslandAgentEntry). Slot 6 calls part 2's hkLocalArray<hkWorldObject*> 0x001A8060 / 0x001A7E90.
  Including hkdynamics.h means removing this file's own placement new (it defines one).

## Status
VALIDATED: 0x00208AC0, 0x00208FA0, 0x0020C200, 0x0020C280, 0x0020CBF0 (generated); re-validated
2026-11-01.
Not reconstructed (session stopped by the coordinator before any code was written): slots
1-15 (0x00209740, 0x0020C360, 0x00209C40, 0x0020C820, 0x00207640, 0x0020AD90, 0x00208310,
0x00208380, 0x002083A0, 0x00208930, 0x00207410, 0x0020AFD0, 0x002072F0, 0x0020A600, 0x0020B8F0)
and helpers 0x00206F90, 0x00206FB0, 0x002070B0, 0x002071B0, 0x00207210, 0x00207290, 0x00207310,
0x002074B0, 0x00207540, 0x002075C0, 0x00208270, 0x00209420, 0x00209600, 0x0020A200, 0x00208AE0,
0x00208B70, 0x00208C10, 0x00208CA0, 0x00208D40, 0x00208DD0, 0x00208E70, 0x00208F00. The world
calls them once objects are added (next traps of the Mac build after part 2's).
