# The level / background-object file after SX3HeightMap.cpp (`0x000C0617`-`0x000C78CB`)

Source: `src/unknown/Level3D2.cpp` (file and directory names unknown; "Level3D2" after the "Loading
3D2-File %s" / "Freeing 3D2-File %s" messages). 95 functions, 94 VALIDATED. Not reconstructed:
the ease curve `0x000C5DDB` (harness limitation, below).

## Bounds

- **observed** `.rdata`: its own FLT_EPSILON / FLT_MAX / pi triple `0x0028986C` (right after
  SX3HeightMap.cpp's path and labels), then "Loading 3D2-File %s", "BGobjexheader",
  "gAnimHeaderCache", "activecolobj" / "activevisobj" / "activeobjstr", RIM errors, "lowmemptrlist",
  "Skipping %s", the out-of-bound and BGExplo messages, the clip statistics formats,
  "BGkfpathnode", ".rmp_%d", "BGsecclipplanes", "exlightptr", "BGConnectedTriggers", "Freeing
  3D2-File %s", "PlayDoorSound()" and "HidePos" strings; then CNP3MixMan's messages (an inline of
  NoisePilot3's mixer emitted first by the next file) and CIMS (`0x00289BC8`-).
- **inferred** The file ends before `0x000C78CC` (CNP3MixMan / CIMS, the interactive music
  system); `.data` `0x002D4E1C`-`0x002D4E58` holds its tunables (fade steps `0x002D4E4C`-`0x002D4E4E`).

## Observed (first part, `0x000C0617`-`0x000C1548`)

- `0x000C0617` lays out a RIM trigger's variable data after its 0x88-byte record (used by
  rimRunTime.cpp); type-3 boxes are lowered by 20.
- `0x000C06D8` loads "<name>_63" (format version 0x3F) through XBFile, frees a wrong version.
- `0x000C0792` picks an entry of a 16-byte list by key and distance (random among equals).
- Sectors are 0xF0-byte records (gamepointers +0x13C: count +0x4C, array +0x9C): flags +0,
  objects (0x90 bytes) +0x30/+0x68, triggers (0x88 bytes) +0x34/+0x6C, emitters (0x58 bytes)
  +0x3C/+0x90, space warps (0x64 bytes) +0x40/+0x94. Emitter and space-warp objects carry a matrix
  relative to an optional parent; with a parent the product gets the parent's translation.
- Sound objects (`0x000C09B5`, `0x000C0A94`): audible flag 0x800 by camera distance or six planes;
  volume curves v^4 / fourth root.
- `0x000C117C` counts render statistics into the platform block (`0x002EF658`-`0x002EF68C`).
- `0x000C12C0` fades objects in front of the player (alpha +0x75, target +0x76, steps +0x77) and
  draws them through the object renderer (gamepointers +0x140, slot 3).

## Original quirks (reproduced)

- `Level_PickEntry` compares the following entries' distance unsquared with the best squared
  distance (equal only at distance 0 or 1); its clamp of the random choice cannot run.
- `Level_FadeObjects`' "step == 0" store cannot run (the step is never 0).
- `0x000C06D8` writes the level name into gamepointers +0xC with `sprintf("%s")`.

## Harness notes

- /GL conventions: `0x000C09B5` takes its object in ESI, `0x000C0A94` its mode in EAX and object
  in ECX (`config/custom_conventions.d/Level3D2.tsv`).
- Virtual calls on the object renderer (unknown class) are pointed at a known `ret 0x14` function
  (`0x000244F7`) so the stub pops the five argument words.

## Observed (`0x000C1549`-`0x000C78CB`)

- **Loader** `Level_Load` (`0x000C43E0`, args name, required, keepGame, ?, setCurrent, data, inPlace):
  after `Level_Load3D2File` it lays the whole block out in place, 16-byte aligned relative to the
  block: markers (0x94, `+0xB0`), models (0xC0, `+0xA4`; vertex data in the extra block `+0x44`
  when header flag 4 is clear, `0x0030AB8C` is its cursor), sectors (0xF0, `+0x9C`) and per sector
  0x9C-byte records (`+0x74`, count `+0x48`), triggers (connected triggers: up to 8 other sphere /
  box / plane triggers a trigger touches, "BGConnectedTriggers"; trigger types set bits of the
  sector's 96-bit mask `+0xE4`), sound objects (entry volumes in dB through NP3's `0x000E3917`,
  halved and clamped to [0.0001, 1]), emitters, space warps, scripts (0x7C, `+0x98`), groups
  (0x78, `+0x9C`, eight pointer lists), lights (0x1DC, `+0x70`), animations (0x2C, `+0x7C`) and
  paths; then the objects (models, groups, extra data, "BGobjexheader" headers, "exlightptr"),
  "BGsecclipplanes" and camera paths (0xE0, `+0xA0`). Then it links everything (nine link
  passes), loads the scripts from "<name>.rmp_5" (debug `+0x2EC`), the navigation tables, the
  materials or starts streaming, and asks the platform (`0x002EF334`) to accept the level.
  `Level_RelocateModels` (`0x000C337A`) is the in-place variant for models of a block with a
  relocation table (`+0xE8`). `Level_Free` (`0x000C5124`) undoes it all.
- **RIM binder** `Level_BindRim` (`0x000C1F98`): a script reference (0x28 bytes: name, sector id
  `+0x18`, handle `+0x1C` with the type in bits 18-22, object `+0x20`) is looked up by type in the
  script's group, its sector or the level: 2 objects, 3 lights, 5 triggers, 6 markers, 7 path nodes,
  0xB camera paths, 0xC emitters, 0xD sound objects, 0xE scripts, 0x10 space warps, 0x11 groups;
  scripts loaded without a level carry the objects in their own data. Low-memory mode stores
  indices into a "lowmemptrlist". Commands with flag 8 get their jump parameters (3-5) turned into
  command pointers once.
- **Visibility** `Level_UpdateVisibility` (`0x000C3AE9`): per visible sector, clip planes from its
  screen rectangle, active lists, group fading, sphere test (`Level_ClassifySphere`: 0 out, -1
  partly, 1 inside), LOD pick (`Level_PickEntry`), at most 200 objects for lighting
  (gamepointers `+0x6C0`, count `+0x6BC`), and the "dynamic far distance" (viewport `+0x78`,
  `+0x7C`). `Level_DrawSectors` (`0x000C3A1A`) draws them between the sort callbacks.
- **Explosions** `Level_Explode` (`0x000C3740`, "BGExplo"): up to 64 colliding objects sorted by
  distance; model types 0xBED (only weapon 0xB1) and 0xBEC (grenades, weapons 0x2B / 0x2D);
  `Level_DamageObjects` subtracts a quarter of the damage from health `+0x70`, breaks breakable
  objects and pushes physics bodies (impulse `0x002D4E50` per damage and force, y unscaled).
- **Sound objects** (`0x000C5469`-`0x000C5BFF`, NoisePilot3 through `CSingleton<CNP3>`): a quarter
  of a sector's objects per frame (all below 20) update audibility and start entries; entries
  with flag 0x400 take over a playing instance of the same sound from another object
  (`Level_SoundAdopt`); playing entries fade in / out by their curves. `Level_PlayDoorSound`
  ("PlayDoorSound()") plays "DoorSoundsV1.bin" (`0x0030AB94`, per checkpoint) ids.
- **Animation** (`0x000C5DDB`-`0x000C77DD`): position / scale tracks of 0x2C-byte keys (Hermite
  with ease in / out) and rotation tracks of 0x20-byte keys (packed quaternions, squad); an
  object's pose is pose * base (packed, header `+0x24`) * parent, with the rotation mirrored in z
  (`0x002D4E58`); play-once / ping-pong / looping animations, bounces and turn frames
  (`Level_AnimTurn`), trigger-started animations (`Level_TriggerAnimations`), animated lights
  (`Level_AnimateLight`, shadow view `Level_UpdateLightShadow`) and keyframed path nodes
  ("BGkfpathnode", "HidePos" edge planes).

## Original quirks (reproduced, second part)

- `Level_SoundAdopt` does not advance past the caller's own entry or past an entry without flag
  0x400, so the entries after those are never looked at.
- `Level_TrackRotation` returns a key's own value as its four raw shorts (not scaled by 1/32767
  like the interpolated path through `Quat(const s16*)`).
- `Level_LayoutPaths` gives a node with flag 1 a 0xD0-byte block at `+0x38` and then, when it has
  words (`+0x1A`), overwrites the same pointer.
- `Level_AnimTurn` tests `hi > frame` twice in a row (the second "else" cannot run; `dead=`).
- `Level_DistanceOutsideTrigger` returns the L1 length of the radius vector for spheres.

## Harness notes (second part)

- `0x000C5DDB` (ease curve) takes t, ease-in and ease-out in XMM4 / XMM2 / XMM5 and returns XMM0
  (a /GL SSE register convention). Since 2026-10-15 (harness agent) custom conventions take XMM
  registers (`xmm4,xmm2,xmm5->xmm0`): `Level_Ease` is reconstructed as a plain float function
  and VALIDATED, and its callers (`0x000C5EAC`, `0x000C6A0A`) call it directly instead of the
  former inline-asm wrapper (they still run it with `execute=`; both validate).
- An executed callee with a /GL register convention cannot be called from a reconstruction (the
  harness passes its stack arguments, not the registers): `Level_SoundFade`'s test stubs
  `Level_SoundCurve`, so the curve value stays 0 (a NaN gain covers the clamp's second test, but
  the `> 1` boundary is untested). (2026-10-15: the harness now moves the reconstruction's
  leading stack words into the callee's registers for `execute=`/`shallow=`, so
  `execute=0x000C0A94` is possible.)
- Register conventions: `0x000C5469` eax,ebx; `0x000C568F` ecx,edi; `0x000C57AE` eax,ecx,edx;
  `0x000C594C` edi (`config/custom_conventions.d/Level3D2.tsv`).
- `0x000C3063` (the 0xD0-byte path keys' assignment) is presumably the implicit operator= (member
  loops, x87 float copies); written out because clang's would copy the floats bitwise (sNaN).
- Tests re-anchor the loader's layout through stubbed layout helpers (their return value is the
  next free pointer), so objects of a variable-size block sit at fixed addresses.
