# Matrix\Shared\AI\SX2AI.cpp (`0x00089B8B`-`0x00097863`)

Source: `src/Matrix/Shared/AI/SX2AI.cpp`, `SX2AI.h` (this file's own views of the actor, the
"aiheader" and the AI brain; AIHeader.cpp keeps its views in `src/unknown/AIHeader.h`).

## Bounds

- **observed** The file starts with `AI_CreateHeader` (`0x00089B8B`): the only reference to the
  `__FILE__` string `Z:\M3\Code\Matrix\Shared\AI\SX2AI.cpp` (new of the 0x6E4-byte "AI_Brain",
  line 0x21A6). Its .rdata ("AI_Brain", the path, "aiheader", "A2Hide") follows AIHeader.cpp's
  last string ("Actor %d Hide node special entrance...", 96100.0 at `0x002876CC`).
- **observed** The next translation unit starts at `0x00097864` (`~SX3AIEntity`): its .rdata begins
  with its own FLT_EPSILON / FLT_MAX / pi at `0x002879AC` followed by the SX3AIEntity COL and
  vftable (`0x002879BC`); its .data begins with the SX3AIEntity type descriptor `0x002D08BC`,
  right after this file's last initialised word (`0x002D08B8`, used by `0x0009686F`). The last
  .rdata of this file before the triple are 0.53 / 0.12 (`0x002879A4/A8`, used by `0x0009686F`),
  after "APNodes" / "APathHdr" (`0x000965E2`).
- **inferred** `0x00096E11`-`0x00097839` (no .rdata references) are taken as this file's: their
  .bss (`0x002FBE4C`-`0x002FBE88`, `0x0009759A`) continues this file's .bss without a gap and
  precedes the next file's first .bss word (`0x002FBE8C`, `0x0009870A`).
- **observed** `0x002D0840`-`0x002D0854` lie inside AIHeader.cpp's .data but are read only by
  `SX3AIBrain::UpdateCover` (`0x0008E8C0`); they are defined here.
- **inferred** The next file (SX3AIEntity, SX3AICombatantBase, SX3AIBrain, SX3AIFactionController
  vftables, `0x00097864`-...) runs past `0x0009CB8C` into SX3AIOverlord's code; its file name is
  not known (no `__FILE__` before SX3AIOverlord.cpp's at `0x0009D393`).

## Objects

- **observed** actor+0x16C: the 0x360-byte "aiheader" (`SX2AIHeader`), +0x5C its `SX3AIBrain`
  (RTTI: SX3AIBrain : SX3AICombatantBase : SX3AIEntity, constructor `0x00099861`), +0x60 the actor.
- **observed** Brain fields used here: +0x08 flags, +0x84/+0x8C block bits (`AI_Blocked(n)`),
  +0x94 id, +0x98 faction (row of the relation table `0x002FD2EC`), +0x9C group (squad / faction
  controller), +0xA0 opinions (10 records of 0x28 bytes: header, counts +0x1C/+0x20, float +0x24),
  +0x238 courage, +0x2AC cover state (0-9), +0x320 virtual pad bits, +0x330 options.
- **observed** Header +0xD8..+0x180: the sense list rebuilt by `AI_UpdatePerception` (20 entries of
  8 bytes: actor, flags, sight and hearing counters).

## Functions (VALIDATED so far)

| Address | Name | Notes |
|---|---|---|
| `0x00089B8B` | AI_CreateHeader | "aiheader" / "AI_Brain", overlord registration (faction 6 for the player) |
| `0x00089D66` | AI_NearestListed | nearest listed actor with clear line of sight |
| `0x00089E20` | AI_AngleToActor | returns ST0 unrounded |
| `0x00089E9B` | AI_EnterCorridor | "A2Hide" link record |
| `0x0008A059` | AI_TargetScore | .data weights `0x002D0890`-`0x002D08A0`; arguments 1, 2 unused; 5th is an id out-pointer never written |
| `0x0008A297` | AI_AlertEnemies | |
| `0x0008A5D0` | AI_SideScore | wraps by 180 (not 360) |
| `0x0008A845` | AI_LockWeapons | |
| `0x0008AAE7` | AI_FindLockTarget | the player object's 15 lock candidates; `0x0008B778`-`0x0008B77E` dead |
| `0x0008BABB` | AI_UpdateAim | `0x0008C072`-`0x0008C07A` dead |
| `0x0008C340` | AI_Explosion | |
| `0x0008CBAB` | AI_ActorImpulse | RIM command ActorImpulse |
| `0x0008D271`-`0x0008DE6F` | SX2AIHeader:: EnterMelee, TryMelee, UpdateMelee, Forget, OnAttacked, OnSeenAttack, SetLookPoint, UpdateLook, CanEngage, SetPathNode, ShiftCorridorSlot, FindCoverPoint | |
| `0x0008E153` | SX2AIHeader::TakeCover | |
| `0x0008E48E` | SX3AIBrain::CoverStep | |
| `0x0008E8C0` | SX3AIBrain::UpdateCover | cover state machine; `0x0008EA36` dead; 10000 seeds |
| `0x0008F9AB` | AI_UpdateLookOf | |
| `0x0008F9FF` | AI_UpdatePerception | `0x0008FE90`-`0x0008FEFB` dead |
| `0x0009006B` | AI_UpdateHeader | |

## Not done yet

`0x0009042C`-`0x00097863` (the rest of this file, about 45 functions including the player aim
update `0x0009042C` (5 KB), `0x000917D4` (death handling), `0x00091BCD`, `0x00092262`, the
13 KB per-update brain function `0x000925B2`, and the path / route helpers `0x00095A30`-
`0x00097839`), then the next file from `0x00097864` (SX3AIEntity ... SX3AIFactionController) up
to `0x0009CB8C`. `0x0009042C` is the first address not done.

## Original bugs and quirks (reproduced)

- `AI_UpdatePerception` tests entry flag 2 before counting how long an actor was seen; no flag 2
  is ever set, so the sight counter (and flag 0x80, a difficulty-dependent limit) never works.
- `AI_SideScore` and the object scoring of `AI_FindLockTarget` wrap angles by 180 degrees.
- `AI_FindLockTarget` passes a stale point to `AI_SideScore` when the current lock is neither an
  actor nor an object (uninitialised local); the tests keep the lock valid.
- `AI_UpdateAim` passes the address of its `actor` parameter as AI_TargetScore's id output and
  copies it as the target id; with no target but aim flag 4 it passes a stale aim point.
- `SX3AIBrain::UpdateCover`: a 65000-update wait for courage below 10 sits behind the test for
  courage below 20 and cannot run.
- `AI_Explosion` / `AI_ActorImpulse` dereference the source's type without a NULL test after
  testing the source for NULL elsewhere (kept with `SX2AI_OPAQUE`).

## Harness notes

- /GL: callers keep EDX across `AI_ClipFill` (`0x00085E40`), `AIHeader::WeaponIsReady`
  (`0x00083540`), `AI_ThrowTimingOk` (`0x00087261`) and `AIPathRef::SlotW` (`0x0008542C`); the
  tests execute them.
- Out-parameters written by stubbed callees (GetPosition / GetTargetVector / CorridorPoint /
  FlatFacing / NormalizedColumn2 buffers that the original reads directly) use `out=`.
- `config/callee_types.d/SX2AI.tsv`: ST0 returns (Vec3_DistanceSq, Vec3_LengthSq, AI_ScaledStat,
  ChestHeight, HeadingDegreesUnit, AngleTo, ClipFill, DistanceSqXZ, SlotW, CrossSignXZ,
  AI_AngleToActor) and NextCorridorSlot's bool argument.
