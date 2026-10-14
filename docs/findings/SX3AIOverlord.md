# Matrix\Shared\AI\SX3AIOverlord.cpp (`0x00097864`-`0x0009F522`)

Source: `src/Matrix/Shared/AI/SX3AIOverlord.cpp`, `SX3AIOverlord.h`. 161 functions (the whole
inventory of the range), all VALIDATED. Kinds as in `docs/FINDINGS.md`.

## Bounds

- **observed** `__FILE__` `Z:\M3\Code\Matrix\Shared\AI\SX3AIOverlord.cpp` (`0x00287F40`) is used by
  `SX3AIOverlord::GetSquad` (`0x0009D393`, `new` of the 0x2C4-byte "AI_Squad", line 0x37).
- **observed** `.rdata`: one FLT_EPSILON / FLT_MAX / pi triple (`0x002879AC`), then the SX3AIEntity
  vftable (`0x002879BC`), the strings of the brain code, SX3AIBrain (`0x00287C00`),
  SX3AICombatantBase (`0x00287DC4`), SX3AIFactionController (`0x00287DD4`), SX3AIOverlord
  (`0x00287DE0`) vftables, overlord strings, the path, squad strings, SX3AISquad (`0x00288028`,
  followed by the float 49.0 used by `ConsiderAssault`). One translation unit.
- **observed** `.data` `0x002D08BC`-`0x002D0D67` (RTTI descriptors interleaved with the tunables
  `0x002D08D8`-`0x002D0900`, `0x002D0944`/`48`, `0x002D094C` debug-draw object, `0x002D0998`) and the
  difficulty table `0x002D09B8` (0x3B0 bytes, initial level 1); `.bss` `0x002FBE8C`-`0x002FD3C8+0x3404`
  (two flags, pending locks, the overlord `0x002FBEA8` (0x1520 bytes), the line-of-sight cache
  `0x002FD3C8`).
- **observed** The dynamic initializers `0x00218FBC` (overlord constructor `0x0009D53A` + atexit) and
  `0x00218FD2` (LOS cache `0x0009DBE1`) belong to this file. `0x0009F3EA`-`0x0009F519` (difficulty
  table, `g_navMeshes.Reset` wrapper) end the file; SX3NavLoad.cpp starts at `0x0009F523`.
- **observed** Two jump tables lie inside function ranges and are not functions: `0x0009AA44`
  (AvoidBlast's 8 angles) and `0x0009B615` (StartAction's 54 action kinds).

## Classes (RTTI)

- `SX3AIEntity` (0x98): vptr, flags `+0x08`, ten lock records {bits `+0x0C`, release conditions
  `+0x34`, owner task `+0x5C`} ("RIMLock" in a message), or-ed bits `+0x84` / releases `+0x88`,
  bits inherited from the group `+0x8C`, a 0x200000 skip count `+0x90`, re-entry guard `+0x92`,
  number `+0x94`. Slot 1 (`UpdateBlocks`, pure here) passes `+0x84|+0x8C` down.
- `SX3AICombatantBase` (0x23C): faction `+0x98` (row of the relation table), group (faction
  controller) `+0x9C`, ten opinions of 0x28 bytes `+0xA0` (header, position, time, level, max level,
  counts, decaying weight; `+0x190` count, `+0x194` owner), courage bytes `+0x238`/`+0x239`.
- `SX3AIBrain` (0x6E4, "AI_Brain"): nav mesh `+0x244` + NavRoute `+0x248`, squad `+0x27C`, header
  `+0x280`, state / search / mode with times and waits `+0x288`-`+0x2B8`, give-way timer `+0x2BC`,
  push / crowd / separation / avoidance vectors `+0x2E4`-`+0x314`, wait `+0x318`, pad `+0x320`,
  options `+0x330`, events this update `+0x338`, a 14-slot action queue `+0x340` (tail `+0x490`, head
  `+0x494`), the current action `+0x498`, next-action fields `+0x4B4`-`+0x4C4`, a 16-record history
  `+0x4C8`, tether (volume `+0x6CC`, actor `+0x6D0`, radius `+0x6D8`, kind `+0x6DA`), overlord slot
  `+0x6DC`, guard words 0x37373737 at `+0x23C` / `+0x6E0`.
- `SX3AIFactionController` (0x1D0): faction `+0x98`, count, 64 brains, 12 squads.
- `SX3AISquad` (0x2C4): 20 members, followed header, captain, number, counts, state (5 attack, 6-8
  chase), target trigger, phase and its time.
- `SX3AIOverlord` (0x1520, `0x002FBEA8`): six watched threats `+0x98`, LOS statistics, ten faction
  controllers `+0xF4` (built with the EH vector constructor iterator), 12 squads `+0x1314`, 64 brains
  `+0x1344`, relations `s16[10][10]` `+0x1444` (= `0x002FD2EC`: -1000 friends ... +1000 hostile;
  `IsAlly` <= -300, `Hates` >= 300, `IsCloseAlly` <= -900; faction 8 friends with all, 9 hostile to
  all), default mesh `+0x150C` (`0x00303B08`), next number `+0x1510` (2000), last brain `+0x1518`.
- The deleting destructors of brain, combatant, faction controller and squad are one folded body
  (`0x00099845`); their destructors are empty, so `~SX3AIEntity` (`0x00097864`) is called out of line.
- **inferred** `0x002FBEA8` is the SX3AIOverlord (constructor + vptr): `gameRimExeAI.tsv` names it
  `g_nimLocks_002FBEA8` (both names in names.manual.d; the coordinator may want to merge them).

## Original bugs and quirks (reproduced)

- `SX3AISquad::ConsiderAssault` compares ready/count with 49.0 (not 0.49): no assault is ever
  ordered (the rest is dead code, excluded with `dead=` and the proof in the source). It also uses the
  player as the target only when the first member does *not* hate him.
- `SX3AIFactionController::PickTarget`, with more than 16 candidates, draws random slots until it hits
  the nearest one and replaces it.
- `SX3AIOverlord::ForgetActor` loops over 20 squad slots of a 12-entry array, so the first eight brains
  get `SX3AISquad::Forget` too.
- `AddBrain`'s no-nav-mesh warning prints the overlord's number (999999); `TetherToActor`'s NULL
  message has a `%i` without argument.
- `AvoidBlast` overwrites the direction's y with the actor's height before normalizing.
- `StartAction` kind 0xB computes a heading direction and throws it away; `UpdateGrenade` always
  returns false; `PickEnemy` computes a position and a `HasBrain` test it never uses.
- `LOS_CanSeeFar` (`0x0009DD9A`) repeats an old blocked test only when the block lies within 160 of the
  *target's* head and not within 160 of the viewer's (the second compare is reversed).
- `CrowdedAhead` / `CrowdedAt` use an uninitialised direction when no move bit is set;
  `SX3AIOpinions::RemoveOldest` with no opinions removes record -1.
- `CheckAction`'s 0x2F test cannot be reached (`dead=0x000995BA-0x000995C3`).

## Harness notes

- Tests of brains passed as arguments must poke the brain's fields at their real offsets (owner
  `+0x280`, flags `+0x08`, lock bits `+0x84`): several fixtures first used wrong offsets and passed on
  random memory; all were corrected and re-validated, and mutants were checked on the larger functions.
- /GL: `LOSCache::Create` keeps EDX/ECX across `FindFree`/`Init`, the opinion adders keep ECX across
  `Find`; those callees run with `execute=`.
- Random pointers of the "pointers"/"small" seed modes can reach `0x60000000`, where the
  reconstruction's code is loaded in one machine and lazily filled memory in the other (seen in
  `SX3AIFactionController::UpdateBlocks`); the tests poke the arrays completely instead.
- Executed `fabs` with NaN runs into XAPI error handling (known); the yaw stub of `Separate` has no NaN.
- `Enqueue`'s overflow `RimTrace` shares its cleanup with the next call, so a stale word is masked
  (`argmask=0x00117227:1:0`).
- `config/callee_types.d/SX3AIOverlord.tsv`: the byte arguments of `SX3AIBrain::Enqueue`.
