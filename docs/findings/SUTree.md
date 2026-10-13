# SUTree (red-black tree), `0x001177CE`–`0x00117B52`

Source: `src/unknown/SUTree.cpp`, `src/unknown/SUTree.h`. All 6 functions VALIDATED.

## Placement

- **observed** Six functions between SUString.cpp (ends `0x001177CD`) and the
  SF_Serialiser.cpp stream code (`0x00117B53`). They have no strings or globals and no
  `.rdata`. Callers are template code in other files: keyed inserts for u32 (`0x001037D1`),
  u16 (`0x0013C565`) and s32 (`0x0014769E`) link a node (key at +0x10) and call
  `InsertFixup`; `0x000A9061`/`0x001406E7` call `Remove`; `0x0013FFAC` calls `Next`.
- **observed** Those templates allocate 0x18-byte nodes in blocks (`0x0013FFC9`, nodes linked
  through right/parent as a free list, capacity at tree +4) and 0x20-byte overflow trees
  (`0x001044FB`, tree +0x14, grow count 10 at +0x1C) with the file name
  "z:/m3/code/SU/SUTree.h". The layout matches the SUList block scheme.
- **inferred** One non-template copy serves three key types, and it sits in the SU part of the
  link order rather than next to the first user (`0x000A9061`): a non-template base class
  compiled in its own SU file.
- **hypothesis** The file is `SU\SUTree.cpp` (case-insensitive alphabetical order
  SU_DataSet < SUString < SUTree matches the link order). It does not belong to
  SU_DataSet.cpp (SUString.cpp lies between them) and is not used by the stream code.
  File, class (`SUTreeBase`, `SUTreeNode`) and member names are descriptive.

## Behaviour

- **observed** Node `{left, right, parent, colour}`; colour is a 32-bit field, 0 = red,
  1 = black, and every test is against red (`cmp [x+0xC], 0`), so any non-zero value is
  black. Tree: root +8, count +0xC, free list +0x10; NULL-terminated (no sentinel node).
- **observed** `Remove` is not the textbook delete: the node is replaced by the leftmost node
  of its right subtree (or its only child), the replacement keeps its own colour, and the
  fix-up runs from the replacement when the removed node was not red. The removed node goes
  to the head of the free list (`right` = old head, old head's `parent` = node; `left` and
  colour are left as they were) and the count is decremented.
- **observed** `RemoveFixup` treats a missing sibling as "move up".

## Tests

- A 18-node fixture tree (some links and colours vary per seed, colours 0/1/2) with the
  rotations executed for real; `Remove` executes the original `RemoveFixup`. Mutants
  (wrong child in `Next`, wrong rotation, `== black` instead of `!= red`, missing parent
  link) fail.
