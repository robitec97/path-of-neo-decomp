# SX2Game.cpp, `0x0003F9F6`–`0x0004648C`

Source: `src/Matrix/Shared/General/SX2Game.cpp` / `.h`. Kinds as in
`docs/FINDINGS.md`. All 84 functions (27,287 bytes) VALIDATED.

## Translation unit and boundaries

- **observed** `Z:\M3\Code\Matrix\Shared\General\SX2Game.cpp` is the `__FILE__`
  of the tracked `new`s in `0x00040349` (line 0x623), `0x0004293A`
  (0x74E–0x766), `0x00043505` (0x5D3) and `0x00043D51` (0xFDA). Function names
  from its messages: "SX2FirstTimeEngine()", "InitLevel Check Allocations",
  "firstTimeGame", "SX2GameMain()", "SX2UNLOADLEVEL COMPLETE", "SG: LOAD GAME
  INITIALIZE".
- **observed** The "rpginterface" file ends with `0x0003F504` (its body ends at
  `0x0003F9F5`); none of its functions call `0x0003F9F6`.
- **inferred** The file starts at `0x0003F9F6`: that colour clamp is an inline
  method (COMDAT) whose first caller in link order is `0x00040EC2` here, and
  `0x0003FA81` (`IsPal50Hz`, only called from other files) sits before the
  loaders. **hypothesis**: both are header code emitted with this file.
- **inferred** The file runs to `0x00046152` (SXAlloc follows): the BSS
  statics are laid out in code order (`0x002F20D0` letterbox count,
  `0x002F20D4`–`D7` bytes, `0x002F20D8` max fps, `0x002F20E0` the portal walk
  queue of `0x00045739`), so the sector/portal visibility code
  (`0x00044F93`–`0x00046151`) belongs to this file too. Its initialised data:
  three tables at `0x002CE540`/`0x002CE670`/`0x002CEA40`, floats
  `0x002CED8C`, `0x002CEDCC`, `0x002CEDD0` (defined with `PON_DATA`), and the
  RTTI type descriptors of `CRimExecute`/`CGameRimExecute` (`0x002CED90`).

## Contents

- Engine start (`SX2FirstTimeEngine`), level start (`firstTimeGame`,
  `InitLevel`, `LoadLevel`), unload (`SX2UnloadLevel`), the frame entry
  `0x00044EC5` (called by `main`) and `SX2GameMain` with up to three update
  steps per frame (`SX2Game_FrameSteps`), pause and sound fades, Louie HUD set-up,
  time-scale blending (viewport `+0x2B0..+0x2C4`), viewport/frustum update and
  the sector/portal visibility walk.
- **observed** Game data loaders: `common\misc\*.bin` tables (counts =
  file size / record size); GrenadeStats/WeaponStats records get a 4/5 flag.
- **observed** RIM: `CGameRimExecute` (vftable `0x00283B3C`, emitted here;
  its `Run` override and destructor are tail jumps to `CRimExecute`) plus 12
  `CGameRim*` executors created at gamepointers `+0x410..+0x440` with debug
  names "RimExe*" and registered under ids 0, 3, 14, 7, 13, 17, 15, 12, 4, 6,
  18, 8. Only the runner's destructor runs on unload; the executors are freed
  with `operator delete` only.
- **observed** Save game: `0x002EFB60` (0x2570 bytes) with 51
  "SaveGameLevelSpecific" records (0x8C) at `+0x98C`, a 300-id table of seen NIM
  scripts at `+0x1A0`, and the current record at `0x002EED60`. InitLevel writes
  it through Louie `0x00144831`.
- **observed** `0x00044F93` has no observable effect in this build (it only
  recurses through portals); validation of it is therefore weak by nature.

## Original quirks reproduced

- `SX2Game_RestoreSoundState` (`0x00043F15`) pushes one argument for the
  three-argument `0x00043ECE`, which reads the two words left by the previous
  call (0, 1) as `b`, `c`; reconstructed as the call with (x, 0, 1).
- `LoadpointKeeps*` take no argument but `SaveGame_StoreLevelState` passes the
  level index (an unused parameter in the reconstruction).
- `SX2FirstTimeEngine` converts an uninitialised local when the time callback
  is NULL (srand's argument is masked in the test; the reconstruction zeroes
  the field so clang keeps the NULL test).
- `Vis_Walk` reads `start->rect` before testing `start` for NULL (reproduced
  through an integer address so clang cannot drop the test).
- `SX2UnloadLevel` reads the resource manager's `+0x3B` without a NULL test
  when `0x002EEC64` is 0.

## Shared headers changed

- `src/unknown/GamePointers.h` (additive, padding replaced): DebugSettings
  `m_0D8`…`m_418` (values set by SX2FirstTimeEngine; few have meanings) and
  GamePointers `m_008`, `actorCount`, `m_110`, `prevLoadpoint`/`prevLevel`,
  `loadGameRecord`, `m_140` (typed), `m_154`…`m_1B8`, `m_1D4`, `m_1D8`, `m_3D4`,
  the player status block `0x3E8`–`0x40B`, `m_40C`, the RIM executors
  `0x410`–`0x440`, `m_6BC`. Re-validated: SX3Collide, WeaponStats, SX3Player,
  SXCamera, gameRimExeAI (all VALIDATED).

## Harness notes

- The push-count heuristic counts register saves pushed after the first
  instruction (`push esi/edi/ebx` following a load) as arguments of the first
  call with no cleanup right after it (`SaveGame_RecordNim` in `0x00044154`,
  `Plane_Dist` in `0x00045180`/`0x00045739`); those words are masked with
  `argmask` in the specs.
- Recursive calls of the function under test run inline in the original but
  are stubbed in the reconstruction; the relaxation for "two copies of the
  function under test" makes this pass.

## Open questions

- Meanings of most DebugSettings fields set at engine start, of the slots at
  `0x002EB778`, and of level 19 (front end, hypothesis) / the 34th level
  record used by `SaveGame_RedirectLevel`.
- Whether `0x00044F93`–`0x00046151` is a separate file (no `__FILE__`).
- The unload frees the weather systems with `SX3WeatherSystem_FreeAll` (`0x000AB8E0`) from
  `Matrix/Shared/Rendering/SX3WeatherSystem.h` (was the local `Fn_000AB8E0`).
