# SF_MemoryCard_Xbox.cpp (`0x00155272`–`0x00155A93`)

Source: `src/SF_FileSystem/Xbox/SF_MemoryCard_Xbox.{h,cpp}`. All 27 functions VALIDATED.

## Bounds

- **observed** `__FILE__` "Z:\M3\Code\SF_FileSystem\Xbox\SF_MemoryCard_Xbox.cpp" is used by the last
  function, `sfInitialiseMemoryCard_HardDisk` (`0x00155A2A`). Data: `0x002D891C`–`0x002D8928`,
  header string `0x002D892C`, type descriptor `0x002D8948`; BSS `0x0030FF5C`/`0x0030FF60`.
- **observed** `0x00155A94` (`rdtsc; ret`) belongs to the next unit: XBRender's timer multiplies its
  result by the double `0x002D8970` (1/733 MHz), the first `.data` word after this unit's type
  descriptor, followed by the controller code's data and string `0x002D8994`.

## Contents

- **observed** sfMemoryCard_HardDisk (vftable `0x002ABFAC`, 0x10 bytes, no own members) implements
  LoadSaveManager.h's CMemoryCard on the hard disk: only port 8 (`0x002D8920`) succeeds. Saves are
  XAPI save games on "U:\": found by display name (`FindSaveGame_Internal`, narrowing the WCHAR
  name byte by byte), created with XCreateSaveGame (OPEN_EXISTING to read, OPEN_ALWAYS to write),
  each holding one file: a 0x14-byte XCalculateSignature digest of the data, then the data.
  LoadFile succeeds only when the stored digest matches; GetFileSize reports the length minus 0x14.
- **observed** The constructor stores the blocks the saves need (`0x0030FF60`): blocks(0x400
  settings) + 4 × blocks(0x2570 game), blocks(n) = ceil((n + 0x14) / 16 KB) + 1 + 1;
  `sfMemoryCard_LaunchDashboard` boots the dashboard's memory screen with drive 'U' and that count.
- **observed** Identical code folding in the vftable: slots 7/12, 9/10, 18/19.
- **observed** Quirks: WriteFile returns 1 even when the save could not be created (it then
  deletes the save game); GetFileSize always returns 1 (-1 size when not found); `0x002D8928` is
  set to -1 by WriteFile and never read; the free-space check reports success when
  GetDiskFreeSpaceExA fails.

## Harness notes

- /GL conventions: `FindSaveGame_Internal` takes the find data in EBX, `SaveGame_AsciiToWide` the
  source in ESI (`config/custom_conventions.d/SF_MemoryCard_Xbox.tsv`).
- The destructor `0x00155405` stores the vftable and tail-jumps to the out-of-line `~CMemoryCard`
  (`0x0003B6E8`); a C++ destructor would inline LoadSaveManager.h's inline base destructor, so it
  and the deleting destructor are written as `__thiscall` free functions.
- LoadFile's digest comparison (`memcmp`, transparent) is driven with `out=` on the stubbed Read and
  XCalculateSignatureEnd. Spec strings cannot contain blanks (the spec is split at white space).
