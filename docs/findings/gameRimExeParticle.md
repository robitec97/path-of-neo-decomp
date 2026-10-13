# CGameRimExeParticle file (`0x001282A8`–`0x00128659`)

Source: `src/unknown/gameRimExeParticle.cpp`, `src/unknown/gameRimExeParticle.h` (file name a hypothesis).
8 functions, all VALIDATED: the constructor, 6 command handlers and `RegisterFunctions`.

- **observed** Bounds: constructor `0x001282A8` ("PARTICLE", 9 slots, vftable `0x002A5AC4`) to
  RegisterFunctions `0x001285F3`-`0x00128659` (ids 1, 3-8; id 7 is the shared `return true` `0x000A8D8C`);
  `0x0012865A` is the CGameRimExePathNode constructor. Created as "RimExeParticle" (GamePointers +0x428).
- **observed** Two handlers are missing from the REA inventory (`0x00128475` command 4, `0x00128529`
  command 5); their bodies are in `config/function_overrides.d/gameRimExeParticle.tsv`.
- **observed** Commands on placed effects (1, 3, 4, 5) return false while DebugSettings +0x2DC (particle
  system) is 0. A placed effect (`RimParticle`): +0 effect id, +2 flags (8 stopped, 0x80 disabled), +8 the
  running effect, +0x14 owner (+0x48 its section). Without an owner the section comes from the script
  instance's +0x18 "track handle" (`0x000C1F73`, as in gameRimExeGlobal.cpp); `0x000C0C20` spawns.
- **observed** Commands 4 / 5 fade every emitter of the running effect (list +0x16C, linked through +0x84):
  the emitter's value +0x28 is saved in +0x8C on the first change (while +0x8C == 0.0f), target =
  base * pct * 0.01f (4) or base - base * pct * 0.01f (5), step +0x3C = (target - value) / frames, target
  +0x40; effect flags +0x123 get 2 (up) or 1 (down) and lose the other.
- **observed** Commands 6 / 8 attach effect params[1] to part params[0] of the camera actor (`0x0030F7C0`)
  or its left / right weapons (params[3] / params[4]; "GlobalAddParticleToWeapon"). `0x000AFC62` returns the
  effect (gameRimExeAI.h declares it void); effects the player carries get +0x133 bit 0x10.
- Mutants that fail: the association of the fade target, the NaN test of the saved base, the flag mask of
  command 5, the left / right messages, skipping the "stopped" clear of command 1.
