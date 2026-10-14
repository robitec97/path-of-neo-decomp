# Matrix\Shared\ActorSystem\SX3Critters.cpp and SX3HeightMap.cpp (`0x000BB4A0`-`0x000C0616`)

Sources: `src/Matrix/Shared/ActorSystem/SX3Critters.cpp` / `.h` (132 functions,
`0x000BB4A0`-`0x000C01D0`) and `SX3HeightMap.cpp` / `.h` (9 functions,
`0x000C01D1`-`0x000C0616`). Kinds as in `docs/FINDINGS.md`.

## Status

SX3HeightMap.cpp: 9/9 VALIDATED. SX3Critters.cpp: 129 VALIDATED, 3 PARTIAL because of a harness
limitation (below): `SX3Critter_Smithling::Update` `0x000BE3B3` (88%: the first block),
`SX3Critter_Smithling::UpdateTarget` `0x000BF273` (83%: the drop-off path) and
`SX3CritterFlock::SpawnOnActor` `0x000BF672` (32%: the placement loop) copy a local Vec3 that
`Critter_HardpointToWorld` / `Critter_WorldToHardpoint` return through ESI; no stub can write it.

## Bounds

- **observed** `__FILE__` `Z:\M3\Code\Matrix\Shared\ActorSystem\SX3Critters.cpp` (`0x00289488`)
  is used by the height-map allocation (`0x000BBCA6`, line 0xD06), the critter allocations of
  `SX3CritterFlock::Spawn` (`0x000BF3B3`, lines 0x977-0x98B) and the flock allocations
  (`0x000BF7FE` 0xD1B, `0x000BF8B8` 0xD39); `SX3HeightMap.cpp` (`0x002897E0`) by
  `SX3HeightMap::Serialise` (`0x000C03AD`, line 0xEA).
- **observed** Neither file has its own FLT_EPSILON / FLT_MAX / pi triple. SX3Critters' `.rdata`
  starts with "Levels\%s%s" (`0x00289474`) right after SX2AnimPlayerCallback.cpp's strings
  (triple `0x002893F0`, path, "weaponinterpolation ...", used by `0x000BA2E3`-`0x000BA6F8`); then
  ".hmap", the path, the RIMTRACE strings and the vftables SX3Critter `0x002895A4`, Rat
  `0x002895DC`, Smith `0x00289608`, Smithling `0x00289634`, Flock `0x00289660`, Crow `0x002896B8`.
  SX3HeightMap's `.rdata` is its vftable `0x002897C0`, labels and path; the next file's triple
  is `0x0028986C`.
- **inferred** **SX3Critters.cpp starts at `0x000BB4A0`, before `0x000BBC00`** (the coordinator's
  range boundary): `0x000BB380` (the actor-attachment code, called by RimBg_AttachToActorPart)
  still uses the static array `0x00307130`; `0x000BB4A0`-`0x000BB646` are header helpers this
  file emitted first (their only other callers are SX3HeightMap.cpp, `0x00110024`,
  SG_Shader_Skeleton and gameRimExeGlobal) and `0x000BB6B5`-`0x000BBBC9` are critter code (its
  `.data` `0x002D4C50`- and `.bss` `0x00307BB0`, `0x00308BB0`-`0x0030AB84`). `0x000BB2B0` /
  `0x000BB300` (hardpoint groups, tables `0x002D4B40`-`0x002D4C4F`) belong to the previous file.
- **observed** SX3HeightMap.cpp is `0x000C01D1` (constructor) to `0x000C0616`; `0x000C0617` (RIM
  trigger data layout) starts the next file (triple `0x0028986C`, "Loading 3D2-File %s").
- **observed** `.data` of SX3Critters is `0x002D4C50`-`0x002D4DFC`: tunables (globals, not
  literals: they are loaded, e.g. 2000.0 is squared at run time) interleaved with the RTTI type
  descriptors; float literals of the code are in `.rdata`.

## Classes (RTTI) and layouts (see the header)

- `SX3Critter` (0x120): position `+0x10`, home `+0x1C`, velocity `+0x28`, direction `+0x34`,
  acceleration `+0x40`, goal `+0x4C`, target `+0x68`, flock `+0x8C`, state `+0x90` (3 frozen, 4
  falling), kind `+0x94` (0/1/3 crow, 2 rat, 4 Smith, 5 Smithling), neighbours (SUArray of 10)
  `+0x98`, matrix `+0xA4`, current animation `+0xE4`, queued animation `+0x104`, frame `+0x108`.
  vftable: 0 deleting dtor, 1 Update, 2 Draw, 3 SetState, 4 GetParams (pure), 5 UpdateMatrix,
  6 UpdateOrientation, 7 pure (empty in all subclasses), 8 UpdateTarget, 9 GetPos (by value).
- Subclasses: Crow (0x120), Rat and Smith (0x124, ground height `+0x120`), Smithling (0x148,
  derives from Smith: hardpoint `+0x124`, slide time `+0x128`, actor `+0x12C`, offset `+0x130`,
  offset goal `+0x13C`). The four subclass destructors and deleting destructors are one folded
  body each (`0x000BF26E` = `jmp ~SX3Critter`, `0x000BEEAB`).
- `SX3CritterFlock` (0x1F8): average position `+0x04`, position `+0x10`, home `+0x1C`, tunables
  `+0x28`-`+0x6D`, its own SXRandom `+0x70` (seed 0x5287), mode `+0x74` / previous mode `+0x78`,
  spawn marker `+0x80`, critters (SUArray, 1002) `+0x88`, targets (SUArray of 0x20-byte records,
  42) `+0x94`, animation set `+0xA0` (0x148 bytes), instance drawer `+0x1E8`, age `+0x1EC`, sound
  timer `+0x1F0`, hidden flag `+0x1F4`.
- Flock modes (from the code): 0/1 wander between point targets, 2 circle the target, 3 mill
  around targets (wander offsets, stop within 500), 4/8 walk the target list and stay, 5 loop, 6
  loop via home, 7 back and forth, 9 everybody falls (temporary), 10 scatter from the player
  (temporary), 11 stop. RIM command 0x6D maps script values 0-10 to modes 4, 5, 7, 11, 0, 1, 2,
  6, 9, 8, 3 (`0x000BB6B5`).
- Manager (static data): 256 flocks `0x00308BB0`, critters sorted by x `0x00307BB0` and z
  `0x00308FB8` (1024 each, no bound check), 8 animation sets `0x0030A040` (one per kind; built-in
  sets by `0x000BD010`), up to 16 shared instance drawers `0x00309FB8` (an SX3FastInstanceDraw
  per distinct animation set, found with memcmp), the height map `0x0030A014`, the critter
  nearest to the player `0x0030A020`.
- `SX3HeightMap` (0x28): position `+0x04`, range `+0x10` (the file stores half sizes; Load
  doubles x/z), width `+0x1C`, height `+0x20`, 16-bit samples `+0x24` (value / 65535 * range.y +
  position.y). Loaded from "Levels\<level>.hmap" (RIM command 0x78).

## Behaviour

- **observed** Flocking: separation from up to 10 neighbours within the kind's maximum speed,
  cohesion towards the flock centre (scaled by the distance within 2000), seek towards the target
  (perpendicular inside 1.5 * 600 in mode 2); neighbours come from the x/z sorted lists (mode 1:
  integer distances, marking pass) or, in mode 0, from the x list sorted by z distance.
- **observed** Smiths circle the player between 0.75 and 1.25 times the flee range, land on the
  height map and are clamped to it; a Smith flock can promote its critter nearest to the player to
  a real actor at a spawn marker (`TryActivateRealActor`; in level 0xD, load point 0, only when the
  sweep from the player to the marker is clear; without a marker a dummy Smith is created from
  the level's actor headers). Smithlings sit on actor hardpoints ("BRP") and slide to an offset
  over 140 updates.
- **observed** Sounds: "CritterSoundsV2.bin" (`0x00309FF8`, 0x30-byte records, loaded by
  SX2Game.cpp) by animation-set sound id; three sounds by flock age, a Smith column, random delays.

## Original bugs and quirks (reproduced)

- `SX3Critter::UpdateOrientation` leans down for every heading change below +1 degree (the
  second test should be -1): the pitch only levels out at a change of exactly 1 degree.
- `SX3Critter_Smith::UpdateOrientation` faces the player only when the dot product is exactly
  -0.4 (both limits are -0.4).
- `SX3CritterFlock::SetTargetBRP` ignores its radius argument (always 300).
- `SX3Critter::PickWanderDirection` stores the critter's height as the wander vector's y.
- `SX3Critter_Smithling::UpdateTarget`, switching hardpoints, transforms the old offset with the
  old hardpoint's world-to-local matrix before placing it on the new hardpoint.
- `SX3CritterFlockManager::UpdateAudio`: once a Smithling flock is seen, every later flock of the
  frame uses the Smith sound column (the flag is never reset).
- `SX3CritterFlock::Spawn` returns false (and skips the drawer) for a flock that already has a
  drawer, i.e. for every spawn into an existing flock.
- `SX3CritterFlock::Update` stores 0 / count as the "spread" (`+0x28`), so the retargeting of
  modes 0 and 1 (spread above 0.1) never runs with the shipped tunables.
- `SX3HeightMap::GetSample` steps rows by the map height instead of its width; `GetHeight`'s
  interpolation blends the z neighbour with the x fraction.
- `CreateFlock` / `CreateSmithlings` use a NULL flock from a failed `new`.

## Harness notes

- /GL gave `Critter_HardpointToWorld` / `Critter_WorldToHardpoint` (`0x000BB581` / `0x000BB5D5`)
  the result pointer in ESI (`config/custom_conventions.d/SX3Critters.tsv`). `out=` cannot target
  that register argument (indices count the original's stack words), so callers' tests run them
  `shallow=` with the inner transform's result defined.
- Functions returning a Vec3 by value are declared with the result pointer explicit: many callers
  read the result back through EAX, which a stub sets to its own value (the tests give those
  stubs a fixed pointer to poked memory). `Cohesion` and `Separation` leave GetParams' result in
  EAX (their callers never read it): their tests do not compare EAX.
- Unknown virtual call targets pop nothing; clang's ESP-relative frames then fail where MSVC's
  EBP frames survive, so tests poke real vftables (sgFastInstanceDraw `0x002AD3E8` for the drawer,
  the critter vftables) and avoid NULL objects the original would call through.
- `config/callee_types.d/SX3Critters.tsv`: bool arguments passed on as whole words, x87 returns.
