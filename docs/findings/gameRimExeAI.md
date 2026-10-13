# CGameRimExeAI file (`0x00118AEC`–`0x00121CA6`)

Source: `src/unknown/gameRimExeAI.cpp`, `src/unknown/gameRimExeAI.h` (file name a hypothesis after
gameRimDialogLoader.cpp / CGameRimDialogLoader; directory probably `Matrix\Shared\RIM`). 256
functions, all VALIDATED: the constructor, 12 helpers, 242 command handlers and
`RegisterFunctions`.

## Bounds and function discovery

- **observed** `.rdata` of the unit: FLT_EPSILON, FLT_MAX, pi, then the CGameRimExeAI COL and
  vftable (`0x002A0EE0`, 6 slots) and one run of strings without another vftable or source path,
  up to the same three floats before the CGameRimExeBgObj vftable (`0x002A4C78`). Code: from the
  constructor `0x00118AEC` (after gameRimDialogLoader.cpp) to the end of `RegisterFunctions`
  (`0x00121CA6`); `0x00121CA7` is the CGameRimExeBgObj constructor. No `__FILE__` string.
- **observed** 55 handlers were missing from the REA inventory although they are seeded (code
  gaps `0x00119322`, `0x00119801`, `0x0011AB28`-`0x0011ACB7`, `0x0011B9E6`-`0x0011C0FB`,
  `0x0011C26A`, `0x0011C53D`, `0x0011C88A`-`0x0011CB8F`, ...); their bodies are given in
  `config/function_overrides.d/gameRimExeAI.tsv` so the harness can run them. They are therefore
  not counted in `function_db.csv` / PROGRESS.md until a REA refresh picks them up.
- **observed** `sub_0011AEF1` in the inventory is not a function: it is the 10-entry jump table of
  `0x0011AD94` (`0x0011AEF1`-`0x0011AF18`); the handler of command 0x0D starts at `0x0011AF19`.

## Classes

- **observed** `CRimExecuteClass` (RTTI, vftable `0x002A7304`): slot 0 trace, 1 allocate the
  handler table (`m_numFunctions` x 4, "RimExecuteAllocFunctions"), 2 free it, 3
  `SetFunction(id, handler)`, 4 and 5 pure. `CGameRimExeAI` sets 0x100 handlers ("AI" name);
  slot 4 is `0x000A8D8C` (`return true`, shared by every CGameRimExe* class: identical code
  folding; also registered as the handler of commands 0x5E, 0x6C, 0xEA); slot 5
  `RegisterFunctions` makes 245 virtual `SetFunction` calls (ids 1-0xFF except 0x2E, 0x45, 0x57,
  0x62, 0x98, 0x9C, 0xB2, 0xBA, 0xE2, 0xEE). The object is created by `0x00042AF3`/`0x00042B0B`
  and kept in `GamePointers +0x424`, which the lock commands pass as the lock originator.
- **observed** Handlers are `bool (RimContext*, void* obj, RimCommand*, RimParam* result)`; the
  runtime (`0x0012BB21`) passes the object the script belongs to (name first: printed with %s;
  actor/marker handle at +0x1C; a trigger group's children at +0x14/+0x24), a per-class object
  and the result slot (type 0 int/bool, 1 int, 2 float).

## Views of game objects (gameRimExeAI.h)

Fields are named only as far as the handlers show them; the actor view (`RimActor`) is kept apart
from SX3Player.h's `SX2Actor` and WeaponStats.h's `WeaponActor`. Notable readings:
- **inferred** actor `+0x1A0` is the actor's *zone* (a 0xF0-byte record of the level's zone array
  `GamePointers +0x13C ->+0x9C`; Teleport stores the trigger's zone there, SpawnAtActorPosition
  copies its `+4` number) - SX3Player.h calls it a team. `+0x3C0` is the health ("HealthPercent" =
  health / HpMax of FightAI `+0x28`); WeaponStats.h sees the same field as a gun's ammo.
- **observed** brain (`actor+0x16C`) `+0x5C` is the AI agent ("AI %i"), agent `+0x280` points back
  to the brain, brain `+0x60` to the actor; AI (`actor+0x178`) `+0x41C` is the AI's actor,
  `+0x680/+0x684` master / slave AIs (LinkWithSlave walks up the masters), `+0x6D4` the running
  animation action (secondary ones linked through `+0x208`), `+0x864` the "FightAI".
- **observed** level data: zones (triggers 0x88 bytes, path nodes 0x3C, script references 0x7C),
  markers (0x94 bytes: position, matrix, zone number, flags, name at +0x68, handle at +0x7C;
  unnamed markers after a spawn marker are the parts spawned with it). The current script's
  locals (`RimHeader +0x6C`) are searched before the zones.
- **observed** `0x002FBEA8` is a lock set that also iterates AI agents and finds squads by number;
  `0x002FBF9C` holds 10 faction lock sets of 0x1D0 bytes. `0x0001B49B` is
  `CScriptObjects::GetInstance()` (no argument: MSVC pushes the next thiscall's arguments first).

## Shared headers changed

- `src/unknown/GamePointers.h` (additive, padding replaced): `rimExeAI` (+0x424), `tieUpActor` /
  `tieUpFlags` (+0x51C/+0x520, "IsFlightActorInTieUp"), `nimMode` (+0x6AC), `DebugSettings::m_314`.
  The 117 finished functions of SX3Player.cpp, SX3Collide.cpp and WeaponStats.cpp were
  re-validated (all VALIDATED).
- New `src/Matrix/Shared/RIM/RimTypes.h` (owned by gameRimDialogLoader.cpp; also used by SX2Game.cpp).

## Original bugs and quirks (reproduced)

- PlayAnimActionActorInstant prints the actor handle as the action number; PrepareForRim,
  SaveHealth and RestoreSavedHealth go on with a NULL actor; CheckAbilityFlag's test is inverted
  (a found actor fails, a missing one reads the brain of NULL); HasWeaponDrawn reads the flags of a
  NULL right-hand object when only the left one exists; MoveToRim and command 0xCB do not test
  their pointers; SetNIMMode stores through a NULL `g_gamePointers`; ClearQueue returns false;
  TimeScaleActor logs its frame count as a float, HeadTrackAtAngle a double for %i, HASMOOD has a
  %d without argument, RibbonEffect an argument without %; LoadAhead (dialog loader) tests the
  first command only.
- These paths are kept with `__asm__("" : "+r"(p))` barriers (clang would otherwise treat the NULL
  accesses as undefined and fold the tests).

## Harness notes

- Callers keep EDX across `Rim_IsAIValueZero` (`0x00119135`, /GL): the tests of `0x0011E32F` /
  `0x0011E3A1` execute it.
- Delayed or reused argument slots make the harness count extra argument words: specs mask them
  (`0x000ABA35` in SetNIMMode, `0x0012B5F2` in PlayerRimControl, `0x0012D3C4` in CameraF2).
- `config/callee_types.d/gameRimExeAI.tsv` lists byte flags pushed with stale upper bits and the
  ST0 returns of `0x00019E36`, `0x00017DEF`, `0x0001B32C`, `0x0008CBAB`.
- Mutation checks (wrong held-object order, trigger-type stop, focus association, `-x` for
  `0 - x`, association of the teleport height, `>=` vs `>`, registration table, marker index, flag
  mask, the x87 product of 0x3A) fail. One mutant survives: the summation order of the squared
  distance in `0x0011ACB8` - in 3 million random inputs no case changes the comparison with the
  (integer) radius, so the tests cannot tell the orders apart.
