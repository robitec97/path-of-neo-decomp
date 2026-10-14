# Actor AI helpers: barks, the "aiheader" object, corridors (`0x00082F37`–`0x00089B8A`)

Source: `src/unknown/AIHeader.cpp` / `AIHeader.h` (name and directory are
hypotheses). 134 functions, all VALIDATED. Kinds as in `docs/FINDINGS.md`.

## Translation unit

- **observed** The file starts after ControllerSettings.cpp's last string
  ("common\misc\ControllerSettingsV2.bin", `0x00285F24`) and an unreferenced
  zero word: its first data is the bark table at `0x00285F50`. It ends where
  SX2AI.cpp's header creator (`0x00089B8B`, allocation tag "aiheader")
  begins.
- **observed** Its `.data` (`0x002D0810`–`0x002D088F`) and `.bss`
  (`0x002FBE28`–) continue without a gap into SX2AI.cpp's statics
  (`0x002D0890` used by `0x0008A059`, `0x002FBE40` by `0x0008D3C5`), and the
  tunables `0x002D0840`–`0x002D0854` are read only by SX2AI.cpp's `0x0008E8C0`.
- **hypothesis** So this code may be the first part of SX2AI.cpp itself rather
  than a file of its own. It is kept separate here; the data only SX2AI.cpp
  reads (`0x002D0840`–`0x002D0854`, `.bss` `0x002FBE38`) and the AI group
  object `0x002FBEA8` are left to that file.
- **inferred** File name from the allocation tag of the 0x360-byte object at
  actor `+0x16C` ("aiheader"); most functions are its methods (`this` in ECX,
  `+0x5C` the 0x6E4-byte "AI_Brain", `+0x60` the actor).

## Barks (dialog lines per event)

- **observed** Three `.rdata` tables: lines per event and voice set
  (`0x00285F50`, 177 records of {event, set, line alone, line in group}; set
  0x2C = any), voice set per actor type (`0x00286A60`) and up to eight voices
  per set (`0x00286F20`, -1 terminated). Column 3 is used when the actor's
  group (or squad) has more than one member.
- **observed** Repeat delays come from "common\misc\ReactDelayTimes.bin"
  (records of 0x10 bytes, count `0x002FBE28`, base `0x002FBE2C`; SX2Game.cpp
  loads it); the player never waits. Volume falls by 0.01 per unit of the
  target's distance to the player. Lines play through the dialog manager
  (`0x00149CD3`).

## The aiheader object (fields used here, see AIHeader.h)

- **observed** `+0x1B4` target, `+0x1D4` aim target, `+0x1F8` a level time
  tested by the hide-node entrance, `+0x214` hide node / second point,
  `+0x2C4`/`+0x2C8` previous / current path object, `+0x300` corridor slot,
  `+0x314`/`+0x315` states (4: moving), `+0x324` grenades, `+0x348` the
  collider of the last blocked line of sight.
- **observed** Path objects: `+0x04` position, `+0x19` byte (below 2 also
  alerts friendly actors on it), `+0x38` info: four corners (`+0x00`), widths
  (`+0x70`, below 50.001 too narrow), four slot directions with a limit in w
  (`+0x80`, 1e8 = unused), `+0xC4`/`+0xC5` slot masks, `+0xC8` actor links.
- **observed** Brain virtual pad bits `+0x320` (4 / 8 strafe, from
  `StrafeInCorridor`), previous pad `+0x324`, options `+0x330` (0x8000,
  0x20000, 0x400000 used by `EngageOnPath`), busy flags in `+0x84 | +0x8C`
  (0x400, 0x2000, 0x4000), nav polygon `+0x244` and layer `+0x25C`.
- **observed** Hide-node special entrances (`HideEntrance`, RimTrace "Actor %d
  Hide node special entrance %d at time %d"): animations 0x291A/0x291B/0x291C
  by distance (250-310-400-500), 0x2907 within 60 updates of `+0x1F8`, plus
  0x627-0x63A on the ceiling.
- **observed** `AI_DeleteHeader` (`0x000891C3`) deletes the brain only when
  actor `+0x498` is set, through vtable slot 0 with argument 1.

## Original quirks (reproduced)

- `WantsMelee` compares the melee vortex + 120 with a squared distance.
- `Actor_LOSBlocked` raises the second actor's point by the first actor's
  height.
- `EngageOnPath`, on the player's path, scans on to the next actor on the path
  even when a single `other` actor was given.
- `ReleasePath` uses `+0x2C8` without a NULL test.

## Harness notes

- /GL callees whose callers keep EDX across the call (`0x00082F37`,
  `0x000831BF`, `0x000831E2`, `0x00083751`, `0x00087261`, `0x000845F1`,
  `0x00083571`) are executed, not stubbed (a stub randomises EDX).
- Stubs of unknown indirect targets pop no arguments: the brain's virtual
  destructor (thiscall, `ret 4`) is pointed at a known `ret 4` function.
- `AI_DeleteHeader` disables tail calls (the original calls the free hook);
  clang's `jmp [hook]` is recorded with the wrong argument.
- `dead=` ranges with proofs: `0x000860F8` (AI_UpdateHitChance),
  `0x00087456`–`0x0008746F` (FindBackOffPoint's switch default),
  `0x000885E5` (OnTargetLost); `AI_OPAQUE` keeps NULL tests clang would drop.
