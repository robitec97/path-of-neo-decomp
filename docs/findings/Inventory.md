# Inventory, `0x0003B089`–`0x0003B68D`

Source: `src/unknown/Inventory.cpp` / `.h` (file name and directory unknown).
Kinds as in `docs/FINDINGS.md`. All 14 functions (1,541 bytes) VALIDATED.

## Translation unit and boundaries

- **observed** Class name from the message "Warning
  Inventory::setInventoryItemAtNextEmptySlot -- reached "empty" slot code!"
  (`.rdata` `0x002829F8`, printed by `0x0003B1C0`). No `__FILE__` string.
- **observed** Start: the code before is the font loader `0x0003AF8E` ("Font",
  ends `0x0003B088`), unrelated to the inventory. End: `0x0003B4D0` ends at
  `0x0003B68D`; `0x0003B68E` (memory-card state test) and the
  CMemoryCard / CLoadSaveManager code after it belong to the next file.
- **observed** No `.data`/`.bss` of its own. `.rdata`: only the message, placed
  right after the previous file's literals ("Font", "%c") and before the
  memory-card file's const tables (`0x00282A50` level table, `0x00282CA8`).
- **inferred** Own translation unit: the header-level `std::string` statics
  (one per including file, `_Tidy` atexit thunks `0x0021AF6F`/`0x0021AF7E`)
  `0x002CE458` and `0x002CE490` sit between the previous files' and
  MoviePlayer's (`0x002CE4E4`). Data of a file surrounds its string (SX2Game:
  tables, string, floats, RTTI descriptors), so `0x002CE490` with the
  memory-card table `0x002CE474` before it and the CMemoryCard type descriptor
  `0x002CE4AC` after it is the memory-card file's, and `0x002CE458` (nothing
  else around it) is this file's.
- **hypothesis** `Matrix\Shared\General\Inventory.cpp`: the directory's files
  look alphabetically linked (… Input*/"recordinput", Inventory,
  LoadSave/MemoryCard, MoviePlayer, RpgInterface, SX2Game, …).

## Layout (0x34 bytes; actor+0x440, CSX3Player+0xD8)

- **observed** Four slots `{left +0, right +4}`; slot 3 is a spare written only
  by the "empty slot code" and released by `ReleaseSpare`. `+0x20`/`+0x24` the
  last left/right item taken out by `RemoveItem`, `+0x28` count of right items
  in slots 0–2, `+0x2C` (player's inventory) the item left in the slot by the
  last removal, bytes `+0x30`/`+0x31` only cleared by `Init`.
- **observed** Right items are equipped into the right hand (`0x000B4F02` with
  1, compared with actor+0x420), left ones into the left hand. Two items of one
  id share a slot when the item's `weaponFX(+0x43C)->+0x128->+0xD4` is set
  (**hypothesis**: dual-wieldable); category (`+0x144->+0x28`) 1 always goes
  to slot 0's left hand, 0x1E never pairs. `weaponFX+0x126` is a rank
  (reselect the highest, replace the lowest below 1).

## Quirks of the original

- `Find` skips a slot whose right item is NULL (its left item is not found)
  and reports hand 0 for right / 1 for left, the opposite of `GetItem`'s flag.
- `GetItem` and `ReleaseSpare` test `this` for NULL (callers pass a NULL
  inventory); the reconstruction hides `this` behind an empty asm, else clang
  drops the test.
- `AddItem` increments the count also when it replaces a slot (the count can
  exceed 3); a slot is a replacement candidate only while a player actor
  exists, even for other owners.
- `RemoveItem`: a left item removed without keepPair clears the right item of
  the slot without detaching it; slot 3 never decrements the count; keepPair
  and drop are tested `!= 0` first and `== 1` later (byte compares).
- `Compact` advances past a filled gap, so two adjacent gaps leave one.
- `setInventoryItemAtNextEmptySlot` tests its result for -1 after every path
  assigned 0–3.

## Harness notes

- `RemoveItem` relies on `Compact` preserving ECX (`BestRankedSlot` is called
  without reloading it); the spec executes `0x0003B2D4`, `0x0003B0A8`,
  `0x0003B38F`. `CanPairWith` relies on `IsPairable` preserving ECX/EDX; its
  callers' specs execute `0x0003B13B`.
- `config/callee_types.d/Inventory.tsv` declares the byte flags of
  `0x0003B089`, `0x0003B1C0`, `0x0003B4D0` (callers in other files re-checked).
