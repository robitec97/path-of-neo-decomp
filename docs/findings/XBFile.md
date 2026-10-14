# XBFile.cpp (hypothesis), `0x00156E91`–`0x00157863`

Source: `src/unknown/XBFile.{h,cpp}` (file name unknown; probably `Matrix\xbox\Code\General`).
All 19 functions VALIDATED.

## Bounds

- **observed** Starts after XBResource.cpp (`0x00156E8C`). `.rdata` from the float triple
  `0x002AC7CC` (0.01, 0.5, 1.5 — the same triple opens XBInput's and XBMain's `.rdata`) through the
  Incbin messages (to `0x002AC94B`); MG_Display.cpp's vftables follow at `0x002AC950`. The next
  code (`0x00157864`) belongs to MG_Display.cpp. No header std::string of its own was found.

## Contents

- **observed** Debug console: 32 lines of 0x40 bytes (`0x00311624`), a cursor and home position
  (`0x00311618`–`0x0031161E`, `0x00311E28`); drawing goes through the folded empty function, and
  `XBDebug_Printf` formats into a local buffer and drops it, so the console never shows anything
  in this build.
- **observed** Files: names without a drive letter get "D:\" and '/' → '\' (a doubled '/' gives
  one). `XBFile_Open` looks in the wad first (`NP3Batch_Find(NP3Batch_Hash(name))`), else opens
  one disc file into the static record `0x00311E2C`; `XBFile_OpenDisc` retries for ever unless
  its third argument is set, holding streaming after 10 failures. `XBFile_Read` fills a new block
  from the platform allocator when the buffer is NULL, retries ReadFile and puts the game in the
  menu-suspend state from the 10th try (`SX2Game_SuspendForMenu(0)`, released with `(1)`).
  `0x00312661` is a test hook that fails 20 reads; `0x00312660` reports every read.
- **observed** `XBFile_Incbin(name, inWad, split)` loads a whole file into a block named after the
  last 15 characters of the name; with `split` a disc file is read in two calls (state
  `0x00312668`).
- **observed** "MATRIX_ASYNC_LOAD": a reader thread over a queue of 0x20-byte requests (handle,
  position, end, buffer +0x14, remaining +0x18, next +0x1C; 0x80 records at `0x003103A8`, lock
  `0x003113AC`), 256 KB chunks; a request leaves the queue when nothing is left or a chunk comes
  back short.
- **observed** Quirks: `XBFile_Seek` dereferences wad handles like disc records (no wad check);
  `XBFile_Open`'s hold-streaming call is dead (the counter is set to 0 just before); in the thread
  the "previous request" link is never non-NULL, so the branches that unlink after a previous
  request are dead (they would set "previous" to the unlinked request); Incbin with an unknown
  split state returns its uninitialised result, which shares the `inWad` argument's stack slot
  (the reconstruction returns the argument word); the second memory report prints the memory load
  as a percentage.

## Harness notes

- `dead=` ranges: `0x00157135` (Open), `0x001573FB`/`0x001574EC` (thread), with the proofs in the
  comments. The thread's test ends through `out=` on Sleep setting the stop flag.
- Two pokes on overlapping words (`0x00312660`/`0x00312661`) clobber each other: one combined
  poke is used.
