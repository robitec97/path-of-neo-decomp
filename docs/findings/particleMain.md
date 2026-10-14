# SoGlo\particleMain.cpp (`0x00137CFD`–`0x001383B2`)

Source: `src/SoGlo/particleMain.cpp`, `particleMain.h` (path from `__FILE__`). 11 functions, all VALIDATED.

## Bounds

- **observed** `.rdata` `0x002A78D0`–`0x002A7A3B` ("ParticleGen" … "PURGE: Particle Engine\n", no float triplet);
  BSS `0x0030F880`–`0x0030F8DB`. The language names and "ScheduleLoadLevel" strings that follow belong to the Louie
  file TU (its `.data` table `0x002D7F18` of language names is read by `0x00138460`); its code starts with
  ScheduleLoadLevel at `0x001383B3`.
- **inferred** `0x00137CFD` / `0x00137D06` (get / set the ParticleEffect's free particle list, called by
  ParticleEffect.cpp) open this file: they follow SpaceWarpEffect's last slot and work on this file's global.

## Behaviour

- **observed** Globals: `0x0030F888` / `0x0030F894` the ParticleEffect (as engine / as itself), `0x0030F88C` /
  `0x0030F890` the SpaceWarpEffect, `0x0030F898` the Perlin noise, `0x0030F880` / `0x0030F884` the time spent in
  the two engine updates (platform frame timer `0x002EFB18`, x87), summed into ParticleEffect `+8` at the next
  update; `0x0030F89C`–`0x0030F8B0` are cleared every update and read nowhere.
- **observed** The update (SG's "sgUpdateParticles()") clears ParticleEffect `+0x18`–`+0x48` (not `+0x10`, `+0x14`,
  `+0x2C`), adds dt to `+0x2C`, runs slot 0 of both engines unless the debug switches `0x0030F8BC` / `0x0030F8D8`
  are set (`0x0030F8C0` forces it; nothing writes any of them), then renders through slot 4 between the platform
  hooks `0x002EF38C` / `0x002EF390` and copies statistics to `0x002EF6A4`–`0x002EF6C4` (maxima decaying by 1 / 3
  every 32 frames of `0x002EEC88`).
- **observed** Effect start (`0x002EF3E0`): returns the handle's effect if it holds one; clears definition flag bits
  (`+0xC` 0x10, `+4` 0x30), stores the id at `+0x1D6`, limits non-flag-1 effects to `+0xD1` copies (`+0xD0`) and all
  to one start per `+0xCE` frames (`+0xD2`: frame of the last start, ParticleEffect `+0x2C` rounded); definition
  flag `+4` 0x80000 blocks.
- **observed** The purge prints "-- PlatformFreeParticles" before calling `Pfx_FreeWads` (`0x0012CF9E`), so that
  is the original name's meaning ("PlatformFreeParticles", hypothesis for the name); it is skipped while the
  resource manager (`0x0030FDE8`) has `+0x39` set. With its argument it also frees the 2000-particle pool.

## Original quirks (reproduced)

- The version is printed with `%1.1f` from the int 7.
- Effect start tests definition flag 0x10 after clearing it (never true).
- RemoveParticles sets the `prev` it passes to the removal once for all emitters.
- `particleEngineRemoveSpaceWarps` gets the list head through `0x00117B81`, which the linker folded with
  `sfFileDataBlock::Tell` (`return m_0C`); the warp destructor is out of line (`0x001357A8`).
- Perlin's constructor is the folded empty constructor `0x000FA33B` (mapped by `config/symbols.d/particleMain.tsv`).

## Tests

- Real vftables poked into the engine objects; float frame-timer stubs; the three constructors executed in the
  init test. Mutants that fail: rounding the timer before the sum, the 32-frame mask, the start interval
  comparison. Equivalent survivors: rounding the timer in the first subtraction (its other operand was just set to
  0), resetting `prev` per emitter (the stubbed / real removal never writes it).
