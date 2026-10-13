## NoisePilot3 disk cache (`DiskManCache.cpp`), `0x000F2E05`–`0x000F3CB4`

- **observed** Bounds. The translation unit starts after CDiskManBack's code
  (`0x000F2BBF` `CDiskManBack::setup` is the last function with CDiskManBack
  strings) and ends before `0x000F3CB5` (CDiskManRequestBack constructor). In
  `.rdata` its data follows the CDiskManBack strings: the CDiskManCacheSlot
  vftable (`0x0029C6A8`) and bind/unbind strings, the CSingleton<CDiskManCache>
  vftable (`0x0029C76C`), the CDiskManCache/CDiskManCacheSlot strings, the
  CDiskManCache vftable (`0x0029CB9C`) and the setup strings up to
  `0x0029CFE8`; CDiskManRequestBack's vftable (`0x0029D01C`) follows. The two
  classes' strings are interleaved, so both live in one file. No `__FILE__`
  string: `src/NoisePilot3/unknown/DiskManCache.cpp`. 24 functions, all
  reconstructed and VALIDATED.
- **observed** `CDiskManCacheSlot` (0x24 bytes, base CHeapBase): set-up flag,
  lock count, raw block (`0x000C7D32`, size + 63) and its 64-byte aligned
  buffer, size, bound back-end file handle (-1 = none), file offset of the
  buffer (-1) and bytes held. `setup(size)` requires a multiple of 0x800 (one
  DVD sector) and asks `CHeap::getIsAllocationPossible` first; `bind`/`unbind`
  refuse while locked; `fetch(offset, size, cachedOnly, &data, &bytes)` reads
  `m_size` bytes from the sector below `offset` through the back end's
  `CDiskManFile` (`CDiskManBack::getFile` -> `seek` + `read`) unless the slot
  already holds `offset` or `cachedOnly`, then returns a pointer into the
  buffer and min(size, bytes available).
- **observed** `CDiskManCache` (0xB0 bytes, a CSingleton, instance `0x0030B6C0`):
  set-up flag, locked-slot count per type, and three `CChain<CDiskManCacheSlot*>`
  lists (sequential `+0x14`, random `+0x48`, super `+0x7C`), most recently
  used first. `setup(seqSlots, randSlots, superSlots, seqKB, randKB, superKB)`:
  1..32 slots of each type, sizes even (whole sectors); it creates the first
  slot of each type (failure = shutdown) and then adds the rest round-robin
  (random, sequential, super): a random slot that fails `setup` ends the
  additions, a sequential/super one is deleted and skipped; it reports
  "Could only set up %i/%i/%i ..." when the counts fall short but still
  succeeds. `fetch(file, offset, size, type, cachedOnly, &slot, lock, &data,
  &bytes, &fromDisk)` looks for a slot bound to the file or to the same file's
  other handle (`CDiskManBackFile::m_link`, +0x80) holding the offset (only
  slot `*slot` when that is not -1), else (unless cachedOnly) rebinds the first
  unbound slot or the least recently used unlocked one and reads from disk;
  the slot used is moved to the front (virtual `move`, slot 9) and optionally
  locked. `getNewHotness` reports the front slot's file/offset/size,
  `getIsEntireCacheLocked` compares a list's count with its locked count,
  `unbindFile` unbinds every slot of a file.
- **observed** MSVC 7.1 calls the lists' virtual members (`operator[]`,
  `append`, `move`) through the vftable even on member objects; the
  reconstruction goes through `SlotList*` pointers so clang keeps them virtual.
  Non-virtual members (`getFirst`, `getNext`, `getLast`, `setup`, `shutdown`)
  are direct calls, most of them folded with other instances' code.
- **observed** `~CSingleton<CDiskManCache>` is inlined into `~CDiskManCache`
  but called out of line (`0x000F2EFB`) by its scalar deleting destructor
  `0x000F2F06`: the destructor is an inline `used` specialization (validated as
  a generated function), the scalar deleting destructor a hand-written
  `__thiscall` function calling the out-of-line copy by address.
  `CDiskManCacheSlot`'s vftable slot 0 is a vector deleting destructor
  (`0x000F3326`, written out like Heap.cpp's); slot 1 (`0x000F0919`) is
  CDiskManBackFile's folded `operator==` (config/symbols.d/DiskManCache.tsv).
- **observed** The size checks in `CDiskManCache::setup` test `size < 2`
  before an inline "is a multiple" helper whose `size == 0` branch is therefore
  unreachable (`dead=` in the test).
- **inferred** `CChain<CDiskManCacheSlot*>::getPrev` (`0x000F30B3`) was placed
  here because this file uses it first; the instance's other members are in
  DiskManBack.cpp's range.
- **hypothesis** Member names, `lock`, `shutdown`, `unbindFile`, the type names
  sequential/random/super (from the setup messages) and the meaning of
  "hotness" (most recently used slot) are descriptive.
- **test design** The "cache" fixture builds the three lists with the real
  CChain vftable over shared links to three poked slots; "walk" executes the
  original list members (`getFirst`, `getNext`, `getLast`, `getPrev`,
  `getLink`, the slot-3 thunk and `getElement`), so traversals are real.
  Mutations (wrong comparison, getLast for getFirst, missing link test,
  missing `*slot`, sector rounding 0x400, min/max swap, skipped list,
  skipped lock-count guard, wrong locked counter, next for prev, break on
  sequential failure) all fail.
