# SoGlo particle effect TU (`0x0012D460`–`0x00135783`)

Source: `src/SoGlo/ParticleEngine/ParticleEffect.cpp`, `ParticleEffect.h` (directory after
`Z:\M3\Code\SoGlo\ParticleEngine\SpaceWarps.cpp`; the file name follows the RTTI class and is a hypothesis).
50 functions, all VALIDATED (written in three address ranges by three agents and merged).

## Bounds

- **observed** `.rdata` `0x002A7724`–`0x002A7837`: the FLT_EPSILON / FLT_MAX / pi triplet that starts a TU, then
  "particlePnt2k", "This particle effect demands a matrix...", the ParticleEffect COL / vftable (`0x002A7790`),
  "pKeyframeInf", "EmitKF", "ParticleEffect", "You can't have more than 2000 particles at once sucka, tweak yo
  shit!!!" and 32000.0. SpaceWarps.cpp's triplet follows at `0x002A7838`.
- **observed** `.data` `0x002D7D44`–`0x002D7EB3`: the random seeds, an 80-entry seed table (`0x002D7D50`), a static
  std::string (`0x002D7E90`, atexit `0x0021B536` registered by the initializer `0x00219C24`, the first after
  rimRunTime.cpp's) and the generator's multipliers (`0x002D7EAC` / `0x002D7EB0`), then the ParticleEngine /
  ParticleEffect / SpaceWarpEffect type descriptors. `.bss` from `0x0030F7F4`.
- **observed** First function: the emitter's particle removal `0x0012D460` (the WAD code before it is
  ParticleEngine.cpp, findings/ParticleEngine.md). Last: ParticleEffect's vftable slot 0 `0x0013489A`–`0x00135783`.
  `0x00135784`–`0x001358E2` (a Vec3→Vec4 helper used by XBRender code, spacewarp helpers called by the RIM
  spacewarp commands and game code) and the "newwarp" allocator `0x001358E3` belong to SpaceWarps.cpp
  (inferred: their callers; no `.rdata` of their own decides it).

## Classes and data

- **observed** `ParticleEffect` (vftable `0x002A7790`, base `ParticleEngine` without a vftable of its own) is the
  engine object itself, one instance behind `0x0030F894`: `+0x08` detail level (emission quartered above 1,
  halved above 0.5), `+0x0C` 100, `+0x14` emitter memory, `+0x18`/`+0x1C`/`+0x20` update counters, `+0x28` collision
  tests this frame, `+0x4C`/`+0x50` first / last emitter, `+0x54`/`+0x58` free particles / the 2000-particle pool
  ("particlePnt2k", 0x6D600 bytes). Slots: 0 update (dt in frames, `visible` byte; returns 0), 1 render pass marker,
  2 / 3 the folded `return 0` `0x000187A3`, 4 render.
- **inferred** `PfxEmitter` (0x1CC bytes, "ParticleEffect") is a running effect (SX2Game.h's SX2Effect,
  gameRimExeParticle.h's RimParticleFx); `PfxParticle` (0xE0) is gameRimExeParticle.h's RimParticleEmitter;
  `PfxEmitterDef` is the WAD record (ParticleEngine.h's PfxDef): four flag words at +4 copied into the emitter's
  flags124..130, key data from +0x270 (a range, then 27 key lists `{count, {value, time}[]}`).
- **observed** Keys: when a key's time is reached its value is applied and the rate becomes (value - next value) /
  (time - next time); particle times are scaled by `0x0012DDC4`, emitter times are raw plus def +0x132. Random
  spreads use the u32 generator converted exactly on the x87 stack (+2^32 when negative) times 2^-32 / 2^-31,
  rounded once. Angles are 1024 per turn (degrees * 2.8444445).

## Emitters (`CreateEmitter` `0x001326BC`, `vf00` `0x0013489A`)

- **observed** CreateEmitter links the new emitter first and last, merges creation flags (0xC00000 / 0x18000000 /
  0xC0000008) into the definition's, sets position (or the definition's offset, added with 0x40000000) and
  direction, both matrices (identity, then the given one: copied with flags128 0x08000000, else followed), colours
  (clamped to 1 for additive textures), drag (def * 0.2725), drift, frames, the light (def flag 0x80000:
  `0x000A5B28` at the position plus the def's light offset, transformed by the matrix), the sound and the key
  table ("EmitKF", only when one of the keyed groups has more than one key).
- **observed** vf00 per emitter: follows the particle that spawned it, tests visibility (sector flags, sphere
  test `0x00045180` with def +0x160 * 100, distance against def +0x48 * 100: negative = hidden when nearer;
  beyond 32000 always visible), computes a distance divisor (`0x00023EAD` / (def +0xD6 * 100) + 1), then hidden
  emitters drop their particles, active ones emit (`count / divisor`, quartered or halved by the detail level,
  half steps above dt 1), finished ones restart (flag 1), stop emitting or are removed.
- **observed** Particles: alive ones get UpdateParticle2 (`0x001343FB`, emitters with flags124 4 only) or
  UpdateParticle (`0x00133CCC`: keys, facing fade, wobble, drag, damping, collisions, frames), child emitters inside
  the age window def +0x120..+0x11E; dead ones are removed (their key blocks freed). Trails: particles with
  m_71 leave copies behind once they moved far enough (`len * dt >= m_71 / len`).
- **observed** Collisions: up to two emitter planes (300 tests a frame) or the level (sweep from the previous
  position, 25 a frame, every def +0x96-th update); bounces keep +0xD4 of the velocity (def +0xC0 lost per hit),
  below 1e-5 the particle rests and spin angles snap.

## Original quirks (reproduced)

- CreateEmitter: emitters with flags130 0x200000 return before key tables, light, sound and rotation; without key
  data (def +0x268) the emitter keeps a pointer to the creator's stack table; unassigned bytes of that table are
  copied into "EmitKF"; the light position reads the position argument even when it is NULL.
- vf00: a looping emitter restarts and runs again at once, and whether its time resets depends on the *first*
  emitter's flags130 0x200000; the divisor comes from def +0xD6 * 100 (0 would fault); hidden-and-looping emitters
  are revived only through sector flags 0x200 / 0x400.
- UpdateParticle computes the facing scale in float, UpdateParticle2 on the x87 stack (both reproduced).
- KeyColour does not set the colour at the first key; KeySize2's y reads its current key from +0x84 but its count
  and next key from +0x8C; KeySpin / KeySpinSpread add rates without dt; NewParticle ignores its argument; every key
  function searches the key ranges and drops the result; InitParticle's key block pointer is cleared before its
  NULL test (a new "pKeyframeInf" block every time); the cone's roll rebuilds only x and y.

## Harness notes

- The sine table (`0x0030C028`) is filled at run time: fixtures poke the entries reached. A NULL emission divisor
  (m_174 = 0, impossible after CreateEmitter) makes vf00's emission loop endless (count / 0): fixtures poke 1-2.
- CreateEmitter's stack table: other locals are declared at function scope so that clang does not overlap them
  with it (overlap made the stale bytes copied into "EmitKF" differ).
- Pointers to the callers' frames (light position, sweep ends, plane normal / point, collision movement) are
  compared with `deref=`; RemoveParticle (`0x0012D460`, in vf00), ToWorld (`0x0012D625`, in Wobble) and the CRT
  atan (`0x001FA81C`, in UpdateParticle) run for real where their effect matters.
- About 60 mutants fail across the file (float vs x87, summation orders, flag masks, bounds, the first-emitter
  quirk, rounding constants). Survivors: equivalent ones (`0 - (a + b) - c`, `b - 1e-5 > 0` vs `b > 1e-5`, damping
  `1 > dt` vs `>=`, `step >= 1` in Pfx_ScaleTime), and ones these inputs do not reach: x87 vs float of the cone's
  random offsets / roll elevation, `>` for `>=` in the 2-pi wrap and the pi limit, and `>` for `>=` in the trail test
  (needs `len * dt` exactly equal to `m_71 / len`).
