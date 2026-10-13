# SG\Stripper (triangle stripper library), `0x0017A784`–`0x0017BBAC`

Four translation units at the very end of Shiny's code, in alphabetical link
order, reconstructed in `src/SG/Stripper/`. All 34 functions are VALIDATED.

## File bounds

- **observed** `__FILE__` anchors: Adjacency.cpp `0x0017A9B8`/`0x0017AA9C`,
  CustomArray.cpp `0x0017ACD3`/`0x0017AE4B`, RevisitedRadix.cpp
  `0x0017AFE2`/`0x0017B024`, Striper.cpp `0x0017B36C`/`0x0017B5E7`/`0x0017B6A5`/`0x0017B986`.
- **observed** Adjacency.cpp starts at `0x0017A784`, right after the last
  SG_Material function (`sgMaterial_Skeleton::vf01`, `0x0017A56D`–`0x0017A783`).
  Its constructor (`0x0017A784`) and destructor (`0x0017A797`) are used only by
  Striper::Init/FreeUsedRam, and the helpers `0x0017A7C0`–`0x0017A949` only by
  Adjacency/Striper code.
- **inferred** `0x0017ACB6`/`0x0017ACCB` (block/cell destructors, used only by
  ~CustomArray) open CustomArray.cpp; `0x0017AF81` (sorter destructor) opens
  RevisitedRadix.cpp, before its constructor; `0x0017B2AB` (Striper
  constructor) and `0x0017B2BE` (TrackStrip) open Striper.cpp, before the
  first anchor. So the link order inside a file is not the source order
  (constructor after destructor), as expected with /GL.
- **observed** Striper.cpp ends at `0x0017BBAC`. `0x0017BBAD` and `0x0017BBF6`
  (up to the XAPI symbol `XapiCallThreadNotifyRoutines` at `0x0017BC1F`) call
  `ExQueryNonVolatileSetting` for settings 8 (video flags: `>> 16 & 0x5F`,
  then cleared bits depending on `0x0017E5E4` and the AV region) and 0x103
  (factory AV region, byte 1): XAPI library code (XGetVideoFlags-like) that
  XbSymbolDatabase does not name. **The game region therefore really ends at
  `0x0017BBAD`**, not `0x0017BC1F`; these two are not reconstructed.

## The library

- **observed** One user: `0x001643AC` (prints "sgStripifyMesh() - non-manifold
  strip", "sgStripifyMesh() - Striper.Compute() failed", "... Partial object
  contains no valid strips"). It builds the input from an `sgMeshDatabase`
  (16-bit indices, `NbFaces = count / 3`), sets all four option bytes to 1,
  and destroys the stack `Striper` through `0x0017B981`.
- **hypothesis** The four file names are those of Pierre Terdiman's public
  triangle stripper; the class names Adjacencies, RadixSorter (and the
  CustomArray/Striper names, which are also the file names) follow it. Code
  was reconstructed from the binary only.
- **observed** Adjacencies (0x14 bytes): triangles (`VRef[3]`, `ATri[3]`,
  24 bytes) and edges (`Ref0 <= Ref1`, face; 12 bytes). A link is
  `neighbour | edgeInNeighbour << 30`, -1 = border. CreateDatabase sorts the
  edges with three chained `RadixSorter::Sort` calls (face, Ref0, Ref1), links
  pairs and fails on an edge shared by three triangles; the edge list is freed
  on success. Failed allocations leak the buffers allocated before them.
- **observed** CustomArray (0x1C bytes): a linked list of blocks
  (`next, bytes, used, size`); a full block gets a successor twice its size;
  values are 8/16/32-bit or single bits (MSB first, flushed before any other
  store); Collapse copies everything into one buffer. Fields `+0x0C` (freed by
  the destructor), `+0x14`/`+0x16` (16-bit, cleared) are not used by any linked
  function (**hypothesis** an address stack whose push/pop were not linked).
- **observed** RadixSorter (0x14 bytes): LSB-first 8-bit passes over u32 keys
  on an index permutation, a pass is skipped when one byte value holds all
  keys, early exit when the current order is already sorted, signed mode puts
  negative keys first in the last pass. Always called with signed = 1.
- **observed** Striper (0x20 bytes): for each unused triangle (optionally in
  order of fewest neighbours) it tracks three strips (one per start edge,
  forwards then backwards), keeps the longest, fixes the winding of one-sided
  strips (swap, or reverse and shift), and stores lengths and references
  (16-bit when option byte `+0x1C` is set). Option `+0x1F` joins all strips
  into one with repeated vertices (`ConnectAllStrips`).

## Compiler observations

- **observed** `new` of a class calls the constructor only when the
  allocation is non-NULL and stores the constructor's EAX (`this`). Clang
  stores the pointer returned by `operator new` instead; the reconstruction
  declares the tracked `operator new(size, file, line)` `throw()` so clang
  emits the NULL test (`src/SG/Stripper/StripperAlloc.h`).
- **observed** Arrays of plain data are allocated through the same operator
  with `count * size` (no overflow check, no count prefix) and freed with
  `operator delete` (`0x0004697B`), never `operator delete[]`.
- **observed** `CustomArray::Store(u8)` has `EndBits()` inlined (direct
  StoreBit calls) while Store(u16)/Store(u32)/Collapse call it out of line.
- **observed** /GL: `AddTriangle` keeps `this` in ECX across its three
  `AddEdge` calls (AddEdge preserves ECX).
- **observed** Bool tests are byte tests (`cmp byte ptr [..], 0`); clang
  assumes a `bool` is 0 or 1 and may test bit 0 only. The used-triangle tag
  arrays are therefore `u8` in the reconstruction.
- **observed** The strips are reversed with three-xor swaps through memory.

## Harness notes

- Constructor stubs return a random EAX, but MSVC uses that value as the
  object pointer: tests of functions that `new` a class with a stubbed
  constructor make `operator new` and the constructor stub return the same
  constant (Striper::ConnectAllStrips, Striper::Compute). In Compute every
  allocation then shares one buffer. A stub kind "return ECX" would let these
  tests use distinct buffers.
- An executed callee that re-enters the function under test can hit the
  address the harness uses as its return address (StoreBit → Store(u8): the
  nested Store passes `0x0017AD7E`), ending pass-through too early. The
  Store(u8) test uses bit counts that wrap to 0 without completing a byte.
- Executed callees cannot allocate (operator new reaches kernel imports), so
  the sorter constructor/destructor are stubbed where a local sorter exists;
  a fake sorter object returned by the `Sort` stub provides the index list.
- `stub=…:ptr` gives every call its own buffer (`0x40000100 + (300+n) * 0x100000`),
  used wherever no NULL result is needed.
