# CGameRimExeRim file (`0x001286C5`–`0x00129445`)

Source: `src/unknown/gameRimExeRim.cpp`, `src/unknown/gameRimExeRim.h` (file name a hypothesis after
gameRimExeAI.cpp; directory probably `Matrix\Shared\RIM`). 20 functions, all VALIDATED: the constructor,
16 command handlers, two global-script helpers and `RegisterFunctions`.

## Bounds

- **observed** Constructor `0x001286C5` ("RIM", 0x12 slots, vftable `0x002A5C78`; "RimExeRim", GamePointers
  +0x430) to RegisterFunctions `0x00129361`-`0x00129445` (ids 1-0x0F, 0x11). The functions after it
  (`0x00129446`...) are registered only by CGameRimExeSound (gameRimExeSound.md). All 20 functions are in
  the REA inventory.

## Scripts

- **observed** The second handler argument and the records the commands search are 0x7C-byte script
  headers (`RimScript`: RimTypes.h's `RimHeader` = gameRimExeAI.h's `RimRimRef`): name, +0x44 the running
  CRim, +0x4C position, +0x58 reach, +0x5C direction, +0x68 handle, +0x6C owning group (`RimHeader::locals`,
  gameRimExeGroup.h's `RimGroup`), +0x70 trigger, +0x78 sound bank handle (gameRimExeSound.cpp).
- **observed** Scripts are found by handle in the current script's group (pointer array, count +0x3C) or in
  the level zones (`RimZone` +0x5C count, +0x98 records). RIMSTOP / RIMPAUSE search only the zones.
- **observed** CRim flag bits used: 0x02 (cleared by RIMSKIPNEXTWAIT), 0x04 (cleared on start), 0x08 skip
  the next wait, 0x10 stopped, 0x20 touched from any direction, 0x200 (RIMSTOP stops the running script
  itself), 0x1000 log, 0x2000 / 0x8000 sound bank loading / requested; byte +0x12 bit 1 paused, bit 0 an
  actor script (`0x0012CC6A`).
- **observed** "Owner value" (RIMGETOWNERVALUE / RIMSETOWNERVALUE) is the owning group's user value
  (+0x50, GROUPGETUSERVALUE), or the zone's +0xDC for scripts without a group.
- **observed** Touching (RIMTOUCHING, ACTORTOUCHINGRIM, PLAYERTOUCHINGRIM, ACTORGROUPTOUCHINGRIM, written
  out in each): with a trigger, `0x0012A113(actor, trigger)`; else the actor must face along the script
  (`dir.y*m[6] + dir.x*m[2] - dir.z*m[10] >= 0.85f`, NaN fails, skipped with flag 0x20) and
  `(actor +0x1AC + reach)^2 > dz^2 + dy^2 + dx^2` (summed in that order). RIMTOUCHING walks the actor list
  (GamePointers +0x14C) filtered by kind (1: any; else the class's +0x44 or its low byte).
- **observed** The run-time object `0x0030F7B4` holds the level's global scripts (+4 count, +8 records);
  commands 0x0D / 0x0F add / remove a script for the camera actor (`0x0012CC6A` "ADDACTORRIM", `0x0012CD6B`
  "REMOVEACTORRIM") or start / stop global scripts. The runner's vftable slot 8 (`0x0012BFF3`) is IsActive.
- **observed** Command 5 asks the level script's callback in GamePointers +0x6A4 (set by Matrix\Scripts
  code at `0x0001xxxx`) with params[0..2].

## Original quirks (reproduced)

- RIMFRAME logs the result's integer bits as a float (`fld dword`, promoted to double) for `%d`.
- RIMTOUCHING: an actor in the script's trigger ends the search only while the RIM log is on; otherwise later
  actors overwrite the result.
- RIMSTART does not test the runner for NULL when the script was found in the current group.
- RIMSKIPNEXTWAIT does not test the script's CRim; the trigger test 0x0C returns true either way.

## Harness notes

- Float edges found by search and pinned in the tests: dir (1, 0.2, 0.35) with an identity facing gives
  0.85000002 (passes only with the original association), an actor at (0.1, 0.1, 0.2) with reach
  0x3E7AD3E8 lies on the reach sphere only with the original summation order. Mutants that fail: both
  orders (each touching handler and command 0x0C), `>=` for `>`, the log-dependent trigger exit of
  RIMTOUCHING, the kind rule, the RIMSTART runner test, RIMFRAME passing the integer, the 0x200 bit.
