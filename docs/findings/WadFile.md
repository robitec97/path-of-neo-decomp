## The WAD batch file loader (`WadFile.cpp`), `0x000F5967`–`0x000F5DB2`

- **observed** Bounds. No `__FILE__` string. The file's `.rdata` starts right
  after CDiskManRequestFront's strings with the WAD file names "wad1_b.dfu",
  "wad1.dfu" (pointed to by the `.data` array `0x002D5D18`), then "Wadfile",
  "1.1.4", the InitWadFile / WadLoadBlock messages, "Done", ": Decompression...",
  "SorenWad"; the overlay file's tables follow at `0x0029E07C`. Its BSS is
  `0x0030B760`–`0x0030B8F7` (the overlay file's statics start at `0x0030B8F8`).
  The first function is `0x000F5967` (returns the flag `0x002D5CF0`), right
  after CDiskManRequestFront::operator= (`0x000F5929`-`0x000F5966`).
- **boundary** The assignment started this range at `0x000F5A23`; the file's
  first four functions `0x000F5967`, `0x000F596D` (NP3Batch_GetLocation,
  already PON_REF'ed by DiskManFront.cpp), `0x000F59C4` (open a slot) and
  `0x000F5A0F` (close a slot) were assigned with the CDiskManRequestFront code.
  They are **not** defined in `src/unknown/WadFile.cpp` (to avoid a second
  definition of the same address); they belong at its top. (Since done: see
  "Addition" below.)
- **observed** zlib 1.1.4 is linked in: `0x002046F2` inflateInit_ (calls
  inflateInit2_ `0x0020460D` with windowBits 15), `0x00204709` inflate,
  `0x002045CF` inflateEnd (`config/symbols.d/WadFile.tsv`). `Wad_Inflate`
  (`0x000F5A47`) is zlib's `uncompress` without its error handling: the
  inflate result is compared with Z_STREAM_END and ignored, the stream's
  `opaque` is never set, and the allocator callbacks are `Wad_ZAlloc`
  ("Wadfile", platform alloc callback) / `Wad_ZFree`.
- **observed** Layout. The directory ("WADHeader", re-read as "WADDirectory"):
  entry count at +0, data start at +0x10 (set by InitWadFile), entries of 16
  bytes from +0x18 {hash, stored size, offset, size}, sorted by hash
  (NP3Batch_Find `0x000C9B2E`). The data area starts at the directory size
  rounded up to 2 KB: `(count * 16 + 0x18 + 0x7FF) & ~0x7FF`. An entry is
  compressed when its stored size differs from its size. Up to 16 open files
  ("slots", handle `0x7FEE0000 | index`): {entry, position, -, compressed}.
- **observed** `Wad_LoadBlock` (`0x000F5BE9`, messages "WadLoadBlock():")
  delivers up to `size` bytes of an open file. A compressed partial block reads
  at most `2 * size + 0x40` stored bytes into the end of a new 64-byte aligned
  buffer ("SorenWad") and inflates in place with Z_SYNC_FLUSH (Z_FINISH for the
  whole file). Reads below 256 KB use disk-manager cache type 1.
- **original bug** With a caller-supplied buffer a compressed block is read to
  address 0 (the scratch pointer stays NULL) and that NULL pointer is passed to
  the free callback afterwards.
- **data** `.data 0x002D5D20` points to "REVIEW DISK" (`0x0029E130`, just before
  the overlay file's vftables); no code reads it.
- **complete** 5 functions (`0x000F5A23`, `0x000F5A3B`, `0x000F5A47`,
  `0x000F5AAD`, `0x000F5BE9`) VALIDATED; mutation checks on the block sizes,
  the 256 KB cache threshold and the data start fail as they should.

### Addition (leftovers pass, 2026-10-14): the file's first four functions

- **inferred** Attribution. `0x000F5967`-`0x000F5A22` belong to this file, not to
  CDiskManRequestFront's: CDiskManRequestFront's code ends with its operator=
  (`0x000F5966`) and its object has no `.data` or BSS (its `.rdata` is the vftable
  `0x0029DEA4` and two messages); `0x000F5967` reads the `.data` word
  `0x002D5CF0`, which lies 0x28 bytes before this file's name array `0x002D5D18`
  (nothing else in the game code references `0x002D5CF0`-`0x002D5D14`; the
  values there are 1, -1 and 0xF); the other three use only this file's BSS
  (`0x0030B760`-`0x0030B8F7`).
- **observed** `0x000F5967` returns `0x002D5CF0` (initially 1, never written);
  callers `Rim_Load` (`0x0012C778`) and `0x000C1FD2` ("lowmemptrlist").
  `Game_LowMemoryMode_000F5967` is rimRunTime.cpp's name (hypothesis), kept.
- **observed** `NP3Batch_GetLocation_000F596D` (callers: CDiskManFront
  `0x000F4B4E`, `0x000F50B1`, and `0x000CCB90`): a compressed entry gives NULL
  with offset and size 0; otherwise the size, and the offset `entry offset +
  data start` in the first file (`g_wadPath`) while it is below the first file's
  size (unsigned), else `offset - first file size + data start` in the second
  file, whose path `0x0030B8B0` (`g_wadPath2`) nothing ever writes (empty).
- **observed** `Wad_OpenFile` (`0x000F59C4`, caller File_Open `0x001570A5`) takes
  the first free slot; with all 16 slots open it writes slot 16, i.e. over
  `g_wadDirectory` and the first 8 bytes of `g_wadPath` (**original bug**, no
  check). `Wad_CloseFile` (`0x000F5A0F`, caller `0x00157266`) clears the slot's
  entry only.
- **complete** All 4 VALIDATED; mutations (open's slot clamp and compressed
  flag, GetLocation's boundary `<`/`<=` at offset+start = file size, its
  second-file offset, a signed compare) fail.
