# LoadSaveManager.cpp (hypothesis), `0x0003B68E`–`0x0003DBA3`

Source: `src/unknown/LoadSaveManager.cpp` / `.h` (file name and directory
unknown; no `__FILE__` string names it). Kinds as in `docs/FINDINGS.md`.
All 91 functions (9,494 bytes; 90 written + the compiler-generated
`CMemoryCard` deleting destructor in `config/generated_functions.d`) VALIDATED.

## Translation units and boundaries

- **observed** Header-level static `std::string`s (atexit `_Tidy` thunks in
  `.CRT$XCU` order, one per including file): `0x002CDC1C`, `0x002CDC3C`,
  `0x002CE458`, `0x002CE490`, then MoviePlayer's `0x002CE4E4`. `.data` between
  them: `0x002CE474` (13 × s16 text ids, read only by this file) lies after
  `0x002CE458`, the `CMemoryCard` type descriptor `0x002CE4AC` after
  `0x002CE490`; MoviePlayer's own type descriptor `0x002CE4C8` precedes its
  string. In SX2Game.cpp too the file's data surrounds its string (tables
  before, floats/RTTI after).
- **inferred** Two translation units between the font loader (`0x0003AF8E`,
  ends `0x0003B088`, previous range) and MoviePlayer.cpp: the inventory
  (`0x0003B089`–`0x0003B68D`, string `0x002CE458`, no other data; reconstructed
  separately as `src/unknown/Inventory.cpp`) and this file (string
  `0x002CE490`, table `0x002CE474`, `CMemoryCard` RTTI). The first file start in
  the assigned range is therefore `0x0003B089`; nothing of the range belongs
  to the previous one. `.rdata` agrees: the inventory message `0x002829F8`
  precedes this file's const tables (`0x00282A50`…), whose string literals
  follow in function order up to `0x002835A8`.
- **hypothesis** The file name: `LoadSaveManager.cpp` after the class of its
  messages; alphabetical link order of `Matrix\Shared\General`
  (`Inventory` < `LoadSaveManager` < `MoviePlayer` < `RpgInterface` < `SX2Game`)
  fits.
- **observed** `0x0003B68E` (memory-card UI enabled test) belongs here, not to
  the inventory: it tests `0x002EFB4C` and `debugsettings+0x2E8` like the rest
  of this file.

## Contents

- **observed** `CLoadSaveManager` (0x5D0 bytes) is a member of the Louie shell
  (`*0x002EFB4C`, at `+0x20`: Louie's constructor `0x00144981` calls
  `0x0003CBBF`, its destructor `0x001449A9` jumps to `0x0003CC94`, its save entry
  `0x00144831` to `Save`, `0x00145C5D` calls `Update` every frame). The shell's
  `+0x5F0` (RimLouie's `m_5F0`) is the first field after the manager.
- **observed** Requests (`+0xC`, 11 = idle) are started by overlay hooks
  (`Hook_MemCardBoot` context 0, `Hook_LoadCheck`/`Hook_LoadGame` context 3,
  `ShowNoSpace` context 2, `ShowDashboardPrompt` context 1, the message box
  context 4) and run by `Update` through the state machines named by the
  messages (`Update_MemCardStatusCheck`, `_MemCardSave`, `_MemCardLoad`,
  `_MemCardLoadCheck`, `_FormatCheck`, `_GetCardFormattedStatus`) and two
  descriptive ones (`Update_CreateDir`, `Update_FileSizes`). Results go back
  through `LouieHookData` (`+0xC` value id, `+0x10` event id) / `LouieFile`
  pairs (`0x001396D9` hook value slot, `0x00139A0F` event).
- **observed** `CMemoryCard` is an abstract interface (26 slots, 22 `_purecall`)
  implemented by `sfMemoryCard_HardDisk` (vftable `0x002ABFAC`; the instance is
  `*0x002EFB50`). This file emits its inline constructor, destructor, deleting
  destructor and slots 6 (`GetBlocks`: returns its argument), 17 (`"%s%d"`,
  "PON Settings", 4) and 25 (`"SHINYSHINY%d"`). Slot names are descriptive;
  the hard disk is port 8, slot 0; files live in directory "PON": the options
  ("PON Settings", 0x400 bytes, `PonSettings` at `+0x1D0`) and four game files
  "Matrix PON Game 1..4" of 0x2570 bytes (the `SaveGame` of SX2Game.h).
- **observed** The array class from `z:\m3\code\su\sumath\..\SU_CommonFunctions.h`
  (line 0x152, `new` of 8-byte elements through the CRT's vector constructor
  iterator, no cookie) holds up to 5 queued messages `{index, s16 args[2]}`;
  their text ids come from `0x002CE474`; `ShowQueuedMessages` shows them with
  `CStaticPromptOverlay::ShowStaticPopupMessage` (`0x000F88E7`). Message boxes
  use `CChoicePromptOverlay::ShowChoicePrompt` (`0x000F9762`, message string)
  with 8 words of choice data.
- **observed** Implicit constructors of SX2Game.h's `SaveGame` (`0x0003C5E2`;
  SX2Game.cpp's initializer `0x00218E20` jumps to it for `g_saveGame`) and
  `SaveGameLevelSpecific` (`0x0003BA26`) are emitted here, the first file in
  link order that constructs them. Reconstructed as `__thiscall` free
  functions (`SaveGame_Construct`, ...) so SX2Game.h needs no constructor
  declarations; likewise the out-of-line copies of the inline destructors
  (`0x0003B6E8`, `0x0003CBB7`, the latter used only by the unwind funclet
  `0x0021202C`).
- **observed** The level table `0x00282A50` (50 records: name text id, level,
  load point, chapter; chapter < 0x22 = main) is used by SX2Game.cpp
  (`0x0003BBE8`) and the Louie code; `0x00282CA8`/`0x00282CB4` (slot name text
  ids, hook ids) are read by the overlay code `0x0013F1E6` too.
- **observed** Original quirks: `IsFileCorrupt` tests `index < 0 && index > 4`
  (never true; its message is dead code); `Update_LoadSettings` repeats
  `IsFileCorrupt(0, 0x400)` inline, constructing an unused `SaveGame` on the
  stack (so does `IsFileCorrupt`); `DoPendingLoad` swaps the first two
  ScheduleLoadLevel words and prints the old values; the queued messages of
  `Update_MemCardLoad`/`_MemCardLoadCheck` carry uninitialised arguments
  (in `_MemCardLoadCheck` MSVC overlapped them with the error variable);
  `SaveSlotBackup` writes zeros; the message "AUT0SAVE" (zero) typo.

## Harness notes

- `0x0003B6B0` has a /GL convention (slot in EAX):
  `config/custom_conventions.d/LoadSaveManager.tsv`.
- /GL register reuse: `Hook_MemCardBoot`, `ResetHooks`, `Save` keep `this`
  (and arguments) in ECX/EDX across `IsIdle`/`CanSave`; `Update_MemCardLoadCheck`
  stores EDX after `ResetSlotNames`. Their tests execute those leaf callees.
- **limitation** Calls to `Finish` (`0x0003BEE9`, ends in a tail jump) and to
  `Update_MemCardSave`/`Update_MemCardLoad` (take the address of a local) get
  no argument-read cap, so stale words were compared; masked with `argmask`
  (the callees read no stack arguments).
- **limitation** Buffers passed by pointer to stubbed callees are not compared
  (only the pointers, relaxed for stack addresses): the choice data of the
  message boxes, the queued message arguments/ids handed to `QueueMessage`,
  and `IsFileCorrupt`'s temporary load slot are unverified (mutations there pass).
  `execute=` would run the whole Louie call tree (it ends in `int3`).
- The two 0x2970-byte frames (`IsFileCorrupt`, `Update_LoadSettings`) are a
  plain `sub esp` as in the original: `tools/build.py` passes
  `-mstack-probe-size=1048576` (2026-10-15), so the file's own `_chkstk` was
  removed (2026-10-17; both re-validate). `IsFileCorrupt` compares the size and
  slot `LoadGameFile` sees (`deref=...:ecx@0x1B0:8`; before, a wrong slot passed
  because the fields are restored after the stubbed call).
- Page 0 gets the hard-disk vftable in `Update_MemCardSave`'s test so seeds
  with a NULL card (needed for the NULL tests) stay comparable.

## Open questions

- Meanings of `m_op` bits, `m_cardInfo` 0x10/0x20, game state of the overlay
  events 100–0x74, and the choice-data layout (text id, then button/event
  pairs?).
- Whether `Inventory.cpp` and this file really are separate objects (no code
  or data links them; the boundary rests on the header strings and data order).
