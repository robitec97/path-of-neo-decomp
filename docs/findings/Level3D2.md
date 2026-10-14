# The level / background-object file after SX3HeightMap.cpp (`0x000C0617`-`0x000C78CB`), first part

Source: `src/unknown/Level3D2.cpp` (file and directory names unknown; "Level3D2" after the "Loading
3D2-File %s" / "Freeing 3D2-File %s" messages). Reconstructed so far: the 19 functions
`0x000C0617`-`0x000C1548`, all VALIDATED. **Not done: `0x000C1549`-`0x000C78CB`** (about 76
functions, among them the level loader `0x000C43E0`, the RIM binder `0x000C1F98`, the level free
`0x000C5124`, the sound updates `0x000C5469`-`0x000C594C`, door sounds `0x000C5C10`, the
background-object animation `0x000C6C6A` and the shadow/viewport set-up `0x000C417B` / `0x000C71F4`).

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

## Observed so far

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
