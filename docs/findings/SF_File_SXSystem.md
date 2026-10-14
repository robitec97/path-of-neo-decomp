# SF_File_SXSystem.cpp (`0x00154D07`–`0x0015523F`) + StreamingHold (`0x00155240`–`0x00155271`)

Sources: `src/SF_FileSystem/SF_File_SXSystem.{h,cpp}`, `src/unknown/StreamingHold.{h,cpp}`.
All 26 + 2 functions VALIDATED (24 `PON_FUNC`, 2 compiler-generated deleting destructors).

## Bounds

- **observed** `__FILE__` "Z:\M3\Code\SF_FileSystem\SF_File_SXSystem.cpp" is used by the first
  function (`0x00154D07`, right after MeshMender's `Mend`). `.rdata`: sfFile_SXSystem vftable
  `0x002ABC74`, the `__FILE__` string, "sfFile_SXSystem::Read", the sfFile_Xbox messages, "D:\",
  sfFile_Xbox vftable `0x002ABE1C`, then "U:\" and the memory card's strings.
- **observed** The atexit thunks of the per-unit header `std::string` (`0x0021B626`, `0x0021B635`,
  `0x0021B644`, in `.CRT$XCU` order) destroy `0x002D88C8`, `0x002D8900`, `0x002D892C`: three units
  between MeshMender (no data) and the controller unit (string `0x002D8994`). `.data` order:
  sfFile_SXSystem type descriptor, retry count 10 (`0x002D88C4`, read by sfFile_Xbox), string 1,
  sfFile_Xbox type descriptor, string 2, memory-card data `0x002D891C`–`0x002D8928`, string 3,
  sfMemoryCard_HardDisk type descriptor.
- **inferred** sfFile_SXSystem and sfFile_Xbox share one unit (the retry count sits between their
  type descriptors, before string 1); the two streaming-hold helpers `0x00155240`/`0x00155259`
  (own BSS flag `0x0030FF58`, before the memory card's `0x0030FF5C`) are the unit of string 2
  (`src/unknown/StreamingHold.cpp`, name descriptive). **hypothesis**: sfFile_Xbox could instead
  be its own unit (e.g. `SF_FileSystem\Xbox\SF_File_Xbox.cpp`) if SF_File_SXSystem.cpp has no
  header string; no code or data decides it.

## Contents

- **observed** sfFile_SXSystem (8 bytes) keeps a 0x14-byte record `{file, open, mode, name, size}`
  allocated in the constructor (mode from the shared constant 5 at `0x002A0B30`; size never
  initialised). It reads through the XB file layer (`src/unknown/XBFile.h`): wad entries or disc
  files. Quirks: Read returns the requested size whatever was read; Seek ignores the origin and
  returns the offset; Write only calls the folded empty function `0x00023ECD` and reports
  everything written; opening for writing calls the folded `return 0` (`0x000187A3`), so it fails.
- **observed** sfFile_Xbox (0x2C bytes: handle, an unused `std::string` name, mode, a "file type"
  word set by slot 12 and returned by slot 13) wraps XAPI files. Names without ":\" get "D:\".
  Mode bits: 1 read, 2 write (share mode FILE_SHARE_READ unless writing), 0x10 sequential scan
  (else random access), 0x20 open existing. Open and Read retry for ever; after 10 failures they
  hold streaming (SX2Game_HoldStreaming) until the operation succeeds. Slot 10 is XAPI
  SetEndOfFile (identified from its NtSetInformationFile class 0x14), used after writing saves.
- **observed** Original bugs: Read/Write test `(m_mode | 1) == 0` / `(m_mode | 2) == 0` (never
  true), so the "does not have read/write access" messages are dead code (`dead=` in the tests);
  Seek maps origin 0 (relative for sfFileDataBlock) to FILE_BEGIN like origin 2; the messages
  print `m_name`, which is never assigned.

## Harness notes

- `~sfFileBase` is inline here (the original stores the base vftable in place; SF_Serialiser.cpp's
  sfFileDataBlock calls the out-of-line copy `0x000A8DAC`), defined inline in this file with an
  empty statement so clang keeps the vptr store.
- XAPI `WriteFile` (`0x0017CBA5`) and `SetEndOfFile` (`0x0017CC7B`) added to
  `config/symbols.d/SF_File_SXSystem.tsv` (plus the memory card's save-game XAPI functions).
