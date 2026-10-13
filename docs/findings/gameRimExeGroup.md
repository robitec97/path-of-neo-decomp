# CGameRimExeGroup file (`0x00127CC8`–`0x001280C4`)

Source: `src/unknown/gameRimExeGroup.cpp`, `src/unknown/gameRimExeGroup.h` (file name a hypothesis after
gameRimExeAI.cpp; directory probably `Matrix\Shared\RIM`). 12 functions, all VALIDATED: the constructor,
10 command handlers and `RegisterFunctions`.

## Bounds

- **observed** Code from the constructor `0x00127CC8` (right after CGameRimExeGlobal::RegisterFunctions) to
  CGameRimExeGroup::RegisterFunctions (`0x00128034`-`0x001280C4`, RTTI vftable slot 5); `0x001280C5` is the
  CGameRimExeLight constructor. `.rdata`: COL / vftable `0x002A59A4` directly after the Global file's strings
  (no per-file float constants), "GROUP", the messages. "did not find actor" is the BgObj file's literal
  (`0x002A5138`, string pooling). All 12 functions are in the REA inventory.

## Class and handlers

- **observed** `CGameRimExeGroup` = `CRimExecuteClass("GROUP")` with 0x0B handler slots; slot 5 registers ids
  1-0x0A. Created as "RimExeGroup" (GamePointers +0x41C).
- **observed** The second handler argument is the group (`RimGroup`): the same layout as gameRimExeAI.h's
  `RimLocals`, i.e. the group a script header points to (`RimHeader::locals`): name, +0x38 / +0x3A / +0x3C
  counts of background objects / triggers / scripts, +0x4C flags (1: command 0x0A; 2: hidden; 4: scripts
  paused), +0x50 user value (also the scripts' "owner value", gameRimExeRim.cpp), +0x58 / +0x5C / +0x60
  the arrays (background objects are gameRimExeBgObj.h's `RimBgObject`, scripts are 0x7C-byte headers).
- **observed** HIDEGROUP / UNHIDEGROUP only set / clear group flag 2 and mark the render info of the
  group's *first* object (bit 3 of `0x000C089E`'s record); the objects' own flags are not touched. GROUPCOL
  sets / clears every object's 0x1000 (no collision) and marks the changed ones (bit 4).
- **observed** Command 8 stores the group in actor +0x4D4 (the field gameRimExeAI.cpp's command 0x9D tests).
- **observed** Command 9 pauses (params[1] == 0: CRim byte +4 |= 0x10, byte +0x12 |= 2, as RIMPAUSE) or
  resumes the group's scripts (clears 0x10, 0x04 and +0x12 bit 1, then the runner's start `0x0012BF73`,
  RpgInterface.cpp's `Rpg_RimStart_0012BF73`).

## Harness notes

- Mutants that fail: `> 0` for `!= 0` of the object count, the GROUPCOL change test, the 0x04 clear of
  command 9, the result type of GROUPGETUSERVALUE.
