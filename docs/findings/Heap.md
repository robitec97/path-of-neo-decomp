## NoisePilot3 heap (`Heap.cpp`), `0x000EE28E`–`0x000F0242`

- **observed** Path from `__FILE__` (pushed by `0x000EE4AE` and `0x000EFD17`):
  `Z:\M3\Code\NoisePilot3\Engine\Extras\Common\Source\Heap\Heap.cpp`. The
  translation unit holds 69 functions (8,117 bytes): CHeap, its four hole
  comparators, and the `CChain<CHeapRecord>` / `CTrain<CHeapRecord>` /
  link-array template instances it uses.
- **observed** Bounds. It starts after Courier.cpp (`0x000EE263`
  `CCourier::enqueuePacketDataF32`): its first four functions are the
  comparators only `CHeap::setup` references. It ends before `0x000F0243`
  (`CHeapBase` constructor): in `.rdata`, Heap.cpp's strings end at
  `0x0029B848` with `CHeap::setup`'s, and the CHeapBase vftable (`0x0029B84C`)
  starts the next object's data, followed by the CHeapBase and
  CCriticalSection strings (each class's vftable precedes its strings, as
  CCourier's and CHeap's do). So `0x000F0243`–`0x000F02F2` (CHeapBase ctor,
  dtor, `operator new`/`delete` "CHeapBase::operator new():..." and two thunks,
  deleting dtor) and `0x000F030F`–`0x000F039E` (CCriticalSection) belong to
  other files, not to Heap.cpp.
- **observed** `CHeap` (0x5C bytes, no base class) is a singleton at
  `0x0030ACF4`, created on first use by `CHeap::create` (`0x000EE4AE`,
  `SXAlloc_Alloc(0x5C, "NP3 Heap Object", 1, __FILE__, 411)`). Members: setup
  flag, shutdown-pending flag, alignment, pool (from `SXAlloc_Alloc(...,
  "NP3 Heap", ..., 560)`), last pool byte, capacity, used bytes, record count,
  live allocations, hole train, a "coalesced" flag, a `CCriticalSection`
  (`+0x30`, vptr + set-up flag + `RTL_CRITICAL_SECTION`) and two peaks.
  vftable `0x0029AFA8`: `setup(size, count, align)`, `shutdown()`, scalar
  deleting destructor.
- **observed** Allocation scheme (same header convention as CSX3Heap): each
  allocation has an `align`-byte header holding its total size. Free blocks are
  `CHeapRecord {start, size}` kept in a `CTrain`: a `CChain` list sorted by
  address (for merging neighbours: `addHole`, `coalesce`) that is also a
  binary search tree by size (best fit: `CTrain::findBestFit`). `setup` counts
  `count * 0x24` bytes (one 0x14-byte chain link + one 0x10-byte tree node
  per record) against the pool size although the records are allocated
  separately.
- **observed** `capture`/`getIsAllocationPossible` retry once after
  `coalesce()` unless the "coalesced" flag (`+0x2C`) is 1; the constructor,
  `setup` and `coalesce` set it to 1 and nothing in this file clears it, so in
  this build coalescing only happens if another file clears it.
- **observed** `CHeap::shutdown` with allocations outstanding only sets the
  pending flag (the last `release` completes it); otherwise it frees the pool
  (`SXAlloc_Free(pool, 1)`), shuts down the critical section and the train,
  deletes the train, calls its own virtual destructor (flag 0) and frees
  itself with `SXAlloc_Free(this, 1)`.
- **observed** `CChain<T>` (0x34 bytes): a chunked array of links
  `{index, next, prev, T}`; further blocks hang off `+0x20`, and the first
  block (`+0x24`) holds the used list (head, tail, count) and the free list.
  15 virtual functions; slots 3, 6, 11, 12 (and helpers such as `getFirst`
  `0x00013833`, `isEmpty` `0x000CA874`, `allocLink` `0x00015BAC`, tree
  rotations `0x000CB5D4`/`0x000CB62C`, `insertNode` `0x000CF706`) are identical
  code folded with other instantiations (/OPT:ICF), so they live in other
  files' ranges. `sort()` is a quicksort over list positions (`partition`
  swaps links, then exchanges its lo/hi indices).
- **observed** `CTrain<T>` (0x4C bytes) adds a tree (`+0x3C` root, `+0x40`
  node array, `+0x44`/`+0x48` key comparators); `insertNode` sets `+0x38` when
  the tree gets too deep and `balance()` rebuilds it Day-Stout-Warren style
  (rotate right to a vine, then left-rotation compression).
- **observed** NoisePilot3 classes have class-level operator new/delete whose
  identical copies were folded: `0x000E6242` / `0x000E449A` (CHeap capture /
  release when the heap is set up, else the global operators). `0x000EF5A1` /
  `0x000EF1A1` (this file, called with four zero arguments from other files)
  do the same with "HEAP: Out of memory!" / "HEAP: Heap is corrupted!" traces.
- **observed** Compiled-out debug hooks: `0x00023ECD` (empty function) is
  called as `(pointer, "CHeap Hole Tree" / "CChainLinks" / "CTrainLinks")`
  and is also passed as the link classes' (empty) destructor to the eh vector
  iterators; `0x000EED2B` (returns 1) is called after every NP3 allocation
  with `(p, bytes)` and after every free with `(p)`.
- **observed** MSVC 7.1 code shapes clang does not produce, written out by
  hand: `new T[n]` (count cookie + `eh vector constructor iterator`
  `0x001F93BA` with the out-of-line ctor/dtor addresses), and the vector
  deleting destructors of `CChain<CHeapRecord>` (`0x000EFAD9`, vftable slot 0)
  and `CChainLink<CHeapRecord>` (`0x000EF52E`). MSVC's `new` stores the
  constructor's return value, not the allocation.
- **inferred** The comparators are file-level functions of Heap.cpp (only
  `CHeap::setup` references them); `getIsAllocationPossible` is static (cdecl,
  uses the singleton).
- **hypothesis** Link classes are named `CChainLink<T>` / `CTrainLink<T>`
  after the arrays' debug names; `NP3New`/`NP3Delete`, `trackAlloc`, the
  comparator names and most CChain/CTrain method names are descriptive.
- **harness** (`tools/emu/image.py` `push_counts`): a callee-saved register
  push that MSVC scheduled after the first body instruction (e.g.
  `mov esi,[ebp+0xC]; push edi`, or a `push edi` shrink-wrapped right before
  a call) is counted as an argument of the next call; worked around with
  `argmask=callee:index:0` in `NP3New` (x3), `CChain::operator=`,
  `CChain::operator==` and `CHeap::addHole`. The vftable thunk `0x00014878`
  (`jmp [eax+0x14]`) got the following function's `ret 8` (real: 4), fixed in
  `config/stub_stack_bytes.d/Heap.tsv`.
- **test design** Retry loops (`capture`, `getIsAllocationPossible`) only end
  once a failure is transient or the heap counts as coalesced, so their tests
  pick between two heap objects through `this` / `s_heap` (one coalesced, one
  never failing for good). `CTrain::balance` on a chain that is not set up
  counts 0 elements and runs ~2^31 rotations; those seeds are rare and end as
  timeouts in both versions (6 of 256 inconclusive). `partition` is driven by
  stubbed compare/neighbour results (the realistic run with the real list also
  passes, at 94% coverage: the boundary updates after a swap are unreachable
  with a consistent list).
- **fixed during validation** `partition` exchanges its lo/hi indices after
  swapping two links (on the early exit `hi` is the old `lo`); the first
  reconstruction missed it and only a realistic sort exposed the difference.
- **complete** Reconstructed in
  `src/NoisePilot3/Engine/Extras/Common/Source/Heap/Heap.cpp` (+ `Heap.h`,
  `Chain.h`, `Train.h`): 65 functions with PON_FUNC and 4 compiler-generated
  ones (`config/generated_functions.d/Heap.tsv`).
