# SoGlo particle effect WADs (`0x0012CE67`–`0x0012D45F`)

Source: `src/SoGlo/ParticleEngine/ParticleEngine.cpp`, `ParticleEngine.h` (directory after
`Z:\M3\Code\SoGlo\ParticleEngine\SpaceWarps.cpp`; file name a hypothesis). 7 functions, all VALIDATED.

## Bounds

- **observed** Starts after rimRunTime.cpp's last function (the run-time object's constructor,
  `0x0012CE48`–`0x0012CE66`). Strings `0x002A75D8`–`0x002A7723` ("SPACEWARP %d NOT IN WAD" … "ERROR: Effect (%d)
  does not exist"), `.bss` `0x0030F7D8`–`0x0030F7F3`, no `.data`, no dynamic initializer.
- **observed** Ends before `0x0012D460`: the next TU's `.rdata` starts with the FLT_EPSILON / FLT_MAX / pi triplet
  at `0x002A7724` ("particlePnt2k" follows), and its `.data` (`0x002D7D44` random seeds, `0x002D7D50` table, a
  static std::string `0x002D7E90` whose initializer `0x00219C24` directly follows rimRunTime.cpp's, the random
  multipliers `0x002D7EAC`/`0x002D7EB0`) is contiguous only if the random generator `0x0012D4BA` and the
  emitter-list helpers around it (`0x0012D460`, `0x0012D503`) belong to that TU (findings/ParticleEffect.md).
- **hypothesis** This code has no float triplet before its strings, so it is either a TU without the math
  header or the end of rimRunTime.cpp's TU (`.rdata`/`.bss` cannot tell); it is the particle engine's C API
  (`particleEngineGetMaterialCRC` names itself in its message), hence a SoGlo file. A strictly alphabetical
  link order would put it before ParticleEffect.cpp, which "ParticleEngine.cpp" does not satisfy.

## WADs and textures

- **observed** `Pfx_LoadWads(effects, spaceWarps, streamed)` is the platform's "PFX WADS" hook (`0x002EF3DC`,
  set by XBRender.cpp): `common\effects\<effects>.wad` (`0x0030F7D8`), `common\effects\<spaceWarps>_SW.wad`
  (`0x0030F7DC`) and the material library `particles\<effects>_TEX.mlb` (`0x000A96BA`(path, 3, 7, 0),
  `0x0030F7E0`). Returns 0 while WADs are loaded and no streamed load is pending. Streamed loading
  (third argument, a byte test) starts only when all three files exist and loads one file per call
  (stage `0x0030F7F0`: 1, 2, 3, then 0 and a "\n" trace); it returns 0 when a load fails. Then the counts are
  refreshed (`0x0012CE67`) and the platform hook `0x002EF3A8` may replace the texture library.
- **observed (quirk)** A streamed call whose files do not all exist loads nothing and still returns 1; the
  non-streamed path fails only when the texture library fails.
- **observed** WAD layout: count, offset table (-1 = missing), records after the table. Lookups by index
  report a missing record only while GamePointers +4 (the frame counter) is below 30.
- **observed** Particle definitions: version 7 at +0, name +0x14, child definition index +0x36 (linked
  recursively into +0x128 on every lookup), two s16 limits (+0xC8, +0x164) whose negative values become 0x7FFF,
  texture frames: last +0x1DC, first +0x1E0, mode +0x1E2 (> 1: frame 0), texture indices (bytes) +0x1E8.
- **observed** `Pfx_GetTextureType(kind, id)`: kind 0 the definition's texture, kind 1 a random frame
  `first - ftol(rand * (last - first) * -2^-32)` (u32 random from `0x0012D4BA`, x87, unrounded), else `id`
  is the texture index; returns 1 / 2 / 0 for texture flags 2 / 4 / neither. The texture accessor `0x000A8DD9`
  (record 0 for an index past the end; Overlays.h's Louie movie accessor, identical code) never returns NULL,
  so the "Texture (%d) does not exist" messages (index `(i - 8) >> 3`) cannot appear in practice.
- **observed** `Pfx_FreeWads` hands the texture library to the platform hook `0x002EF3A4` first, then frees both
  WADs (platform free callback) and deletes the library through its virtual destructor.

## Harness notes

- `Pfx_FindParticle` (`execute=`) runs for real in the texture tests so the definition fixture is used; the
  library's deleting destructor is a real `ret 4` function (`0x00126C78`) in a fake vftable (an unknown target
  pops nothing and unbalances the stack).
- Mutants that fail: float instead of x87 for the random frame, a signed random, the frame-mode bound (both
  lookups), the limit fix-up test, the frame-counter bound, the streamed stage reset, the streamed flag of the
  space warp load, the offset table skip. Equivalent survivors: `flags & 6` for `& 4` after the `& 2` test,
  `first + ftol(-x)` for `first - ftol(x)`.
