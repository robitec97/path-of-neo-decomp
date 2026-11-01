# hkUnionFind (0x00206510-0x0020691C)

src/havok/hkbase/algorithm/hkUnionFind.{h,cpp}; used by the island splitting 0x001A8E30 (Havok part 2).

## Observed
- Parent array entries: parent index, or minus the tree size for a root. addEdge (0x00206530)
  finds both roots with path compression and hangs the larger root index under the smaller
  (union by index, sizes added). collapseTree (0x002065F0) points every node and every edge
  root at its root. init (0x00206670) sets n entries to -1, joins every 8-byte edge (smaller
  index first) and stores each edge's root. assignGroups (0x00206800) makes one 12-byte group
  {nodes (hkMemory::allocate, class 1), size, count} per root in index order and empties both
  arrays; 0x00206770 frees such a group array (hkMemory slot 1 per group, then the storage).
- assignGroups' two setSize(0) carry dead reserve calls (masked capacity < 0 never holds):
  `dead=` ranges with that proof.

## Status
All six VALIDATED; mutations (return value, -1 fill, group count, collapse loop) fail.
Names hypotheses. Header for part 2's island code: hkUnionFind.h.
