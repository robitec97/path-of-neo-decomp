## CDiskManRequestFront (`DiskManRequestFront.cpp`), `0x000F57EF`–`0x000F5966` (leftovers pass, 2026-10-14)

Source: `src/NoisePilot3/unknown/DiskManRequestFront.cpp` (7 functions; the header
`DiskManRequestFront.h` existed already, written by the DiskManFront agent).

- **observed** Bounds. CDiskManFront's file ends with `CDiskManFront::setup`
  (`0x000F562E`-`0x000F57EE`) and its `.rdata` with the CDiskManFront vftable (up
  to `0x0029DE40`). This file's `.rdata` is the CDiskManRequestFront vftable
  `0x0029DEA4` and its two messages (`0x0029DEB8` setFilename, `0x0029DEF8`
  operator=); it has no `.data` or BSS. The code runs from the constructor
  `0x000F57EF` to operator= (ends `0x000F5966`). `0x000F5967` is the WAD file's
  first function (its global lies in WadFile.cpp's `.data`; see
  `docs/findings/WadFile.md`, "Addition").
- **observed** Order: constructor, operator== (slot 4), getFilename, destructor,
  setFilename, scalar deleting destructor (slot 0, compiler-generated:
  `config/generated_functions.d/DiskManRequestFront.tsv`), operator= (slot 3).
  Slots 1/2 are CDiskManRequest's operator=/operator== (the derived versions take
  a `CDiskManRequestFront&`, so they are new virtual functions, not overrides).
- **observed** The constructor clears flag bit 8 (`and byte [esi+5], 0xFE`; no
  other code in the disk manager tests it) and zeroes state, name and byte count.
- **observed** operator== compares the base (same id) == 1, the state and the
  byte count, but not the names: only "this has no name, the other has one"
  makes two requests differ.
- **observed** setFilename(NULL) frees the name and succeeds; a name of 0x60
  bytes or more (terminator included) is refused with the message *before* the
  old copy is freed; otherwise the old copy is freed, then
  `CHeap::getIsAllocationPossible` decides (on failure the request is left
  without a name), then `0x000C7D32` allocates and strcpy copies.
- **observed** operator= copies the base, the state, a new copy of the name (a
  failure is only reported: "Failed to copy filename!") and the byte count.
- **observed** Folded code: getFilename `0x000F584B` (`mov eax, [ecx+0x2C]; ret`) is
  also sgVertexBuffer_Xbox's vftable slot 2; its placement inside this file's
  code makes this file the owner.
- **complete** 7 VALIDATED (`0x000F57EF`, `0x000F5810`, `0x000F584B`, `0x000F584F`,
  `0x000F588F`, `0x000F590D`, `0x000F5929`). The name test builds the string with
  pokes (8, 0x5F and 0x60 characters, plus NULL). Mutations fail: `>=` for the
  length limit, operator== without the test of this request's name, the wrong
  flag bit, the wrong field copied in operator=.
- **header** `DiskManRequestFront.h`: only its "declarations only" comment was
  updated; DiskManFront.cpp keeps its PON_REFs / symbols.d rows (same addresses).
