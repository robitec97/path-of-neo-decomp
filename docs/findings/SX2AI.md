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

## Functions (all VALIDATED)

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

| `0x0009042C` | AI_UpdatePlayerLock | the player's lock-on (stick switching, free aim ahead) |
| `0x000917D4` | SX2AIHeader::OnDeath | death barks, allies hate the killer, overlord removal |
| `0x00091BCD` | SX2AIHeader::OnHurt | hurt barks, noise 22, target change, ally reactions |
| `0x00092262` | SX2AIHeader::Steer | nav-mesh steering (SX3NavMesh::Steer states 2-9) |
| `0x00092523` | AI_PerceiveWhenDue | "EventTime" record vs actor clock +0x94 |
| `0x00092583` | SX2AIHeader::Kill | |
| `0x000925B2` | SX2AIHeader::Update | the 13 KB per-update function; 8192 seeds |
| `0x00095A30`-`0x00097839` | route network | 35 functions: erase helper, breadth-first route search, on-node / on-link tests and link planes, edges, groups, zone portals (recursive depth-first), nearest nodes, route building across zones, "APathHdr"/"APNodes" routes, AI_FindPath (corridor choice), CeilingHeight |

The whole file is VALIDATED (72 functions).

## The update (SX2AIHeader::Update, `0x000925B2`)

- **observed** Order: debug "kill all AIs" (debugsettings +0x2AC, not the player, not header +0xB8 &
  0x4000080), pending bark, "recently shot" bit (AI +0x5D6 bit 0) cleared after 60 updates, freezes
  (`0x002FBE48` all, `0x002FBE47` entities of kind `0x002D08AC` = 999, `0x002FBE46` the others), dead
  actors aim 1000 behind themselves (header +0x7C), head tracking, target bookkeeping (dead / disabled
  targets dropped, faction groups `0x002FBF9C` + kind * 0x1D0 pick targets, the leader's target is
  adopted), melee update, routes (weapon pickup, cover, back-off, approach, flee to hide nodes, the
  brain's +0x6DA "stay near" modes), steering with corridor blending (k 0.1 / 0.2 / 0.3, 45 degree
  limit, 60-update hold), arrival, shooting / grenade / melee decisions, aiming (StartAim / StopAim),
  crouching, speed and turn, the probe 230 units ahead, BeginUpdate. `0x002FBE34` holds the brain id
  while an AI updates.
- **observed** `.data` `0x002D08A8` (10.0, header +0x278 fatigue lost per update) and `0x002D08AC` (999).

## Route network (`0x00095A30`-`0x00097839`)

- **observed** A zone (the actor's team, 0xF0 bytes, `gamepointers+0x13C` +0x9C, count +0x4C) holds
  node groups (+0x50/+0x80, 0x18 bytes: flags, kind mask, count, first node, id), nodes (+0x54/+0x84,
  0x3C bytes: flags (bit 31 search mark), position, radius, +0x19 capacity, +0x1A link count, +0x38
  link offsets in records), edges (+0x58/+0x88, 0x7C bytes, flags 2 / 4 per direction), volumes
  (+0x34/+0x6C, 0x88 bytes) and portals (+0x48/+0x74, 0x9C bytes, +0 the zone they lead to).
- **observed** A place on the network (0x20 bytes) is {zone, node a, node b, point, t, distance}; a
  link is tested against four planes (ends, vertical, lateral) set up by `AI_RouteLinkSetup`.
- **observed** Routes ("APathHdr" 0x24 bytes at header +0x2A4, "APNodes" copies) are built by
  `AI_FindRoute`: both ends located (else the three nearest nodes), zones joined through portals
  (`AI_ZonePath`, depth 4), breadth-first inside zones (depth 30), the goal appended as the static
  node `0x002FBE4C` (guard `0x002FBE88`).
- **observed** `AI_FindPath` picks a corridor path object: modes 0/4 nearest (height above 60 counts
  more), 1/3 and 2 score aim reach, nearness, facing, height and the path's penalty (info +0xCC) with
  weights 0.4/0.53/0.1 or `.data` `0x002D08B0`-`0x002D08B8` (0.55, 0.5, -0.1).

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

- `AI_UpdatePlayerLock` updates the first weapon's hit chance twice when nothing is locked; after
  `AI_LockWeapons` leaves no aim data it reads the hit timer at address 0x60.
- `SX2AIHeader::OnHurt`: with debugsettings +0x278 the player's melee kills at once, and the victim
  is passed as its own killer (`OnDeath(actor, 1)`).
- `SX2AIHeader::Update`: the melee decision of the shooting code calls `TryMelee(NULL)` (the register
  holding the target was cleared before); `OnTargetLost` and `Actor_CanReach` get byte locals pushed
  as dwords (upper bytes stale).
- `AI_RouteSearch` leaves every searched node marked (bit 31) when the goal is not found, so later
  searches skip them; `AI_RouteLocateInGroup` leaves the marks to its callers.
- `AI_ZonePath` updates out[] / the best length on deeper finds but returns false for them.
- `AI_NearestNodeInZone` restarts from 1e8 for every group unless the caller asks for the group, so
  the last group with a free node wins.
- `AI_FindPath` skips the previous path (+0x2C4) before scoring it, so its "keep the previous path"
  fallback only runs when a callee changes +0x2C4 (tested by writing it from a stub).
- `AI_FindRoute`'s "goal node" is one static record for every AI.

## Harness notes

- /GL: callers keep EDX across `AI_ClipFill` (`0x00085E40`), `AIHeader::WeaponIsReady`
  (`0x00083540`), `AI_ThrowTimingOk` (`0x00087261`) and `AIPathRef::SlotW` (`0x0008542C`); the
  tests execute them.
- Out-parameters written by stubbed callees (GetPosition / GetTargetVector / CorridorPoint /
  FlatFacing / NormalizedColumn2 buffers that the original reads directly) use `out=`.
- `config/callee_types.d/SX2AI.tsv`: ST0 returns (Vec3_DistanceSq, Vec3_LengthSq, AI_ScaledStat,
  ChestHeight, HeadingDegreesUnit, AngleTo, ClipFill, DistanceSqXZ, SlotW, CrossSignXZ,
  AI_AngleToActor) and NextCorridorSlot's bool argument.
- /GL: the original keeps registers across `IsRecent` (`0x00083751`, EDX = the target actor or 0),
  `AI_ThrowTimingOk` (`0x00087261`) and `AI_PathActorCount` (`0x000961CE`, EDX = the room); the tests
  execute them.
- Calls of a function to itself run (the recursion is not stubbed): `AI_ZonePath`'s test gives the
  zones it reaches real portal lists (random ones loop until the lazy-page limit, minutes per seed).
- Values chosen for several `out=` of one call share the random draw: lists of the same length give
  aligned tuples (used for FindLockTarget's actor / object / type).
- Code that runs only after a callee changes memory (FindPath's previous path, BuildRoute's link of
  the portal place, Update's melee distances) is covered with `out=` writes from stubs.
- Surviving mutations (boundaries the random stubs do not reach): FindPath's `ady > 60` vs `>=` and
  its x87 `ady * 0.4` rounding; Update's `keep + 40` on the rare route move; OnHurt's `22 > noise` vs
  `>=` (writes the same value).
