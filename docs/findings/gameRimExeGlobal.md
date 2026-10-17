# CGameRimExeGlobal file (`0x00123A3A`–`0x00127CC7`)

Source: `src/unknown/gameRimExeGlobal.cpp`, `src/unknown/gameRimExeGlobal.h` (file name a hypothesis after
gameRimExeAI.cpp; directory probably `Matrix\Shared\RIM`). 211 functions, all VALIDATED: the constructor,
203 command handlers, the critter-kind helper, five list helpers of the NIM list and `RegisterFunctions`.

## Bounds

- **observed** The file starts at `0x00123A3A` (CGameRimExeGlobal constructor, "GLOBAL", right after
  CGameRimExeCamera::RegisterFunctions) and ends with CGameRimExeGlobal::RegisterFunctions
  (`0x00126FEF`-`0x00127CC7`, RTTI vftable slot 5); `0x00127CC8` is the CGameRimExeGroup constructor
  (SX2Game.tsv). The RTTI vf05 address (`0x00126FEF`) is the end of the file, not its start.
- **observed** Unlike the AI / BgObj / Camera files, most functions here keep a frame pointer
  (`push ebp; mov ebp, esp`): a different optimisation setting for this file (hypothesis).
- **observed** All 211 functions are in the REA inventory; the jump tables of `0x0012499D`,
  `0x00125A20` and `0x0012610D` (byte index table `0x001262E1`) follow their functions.

## Class and handlers

- **observed** `CGameRimExeGlobal` = `CRimExecuteClass("GLOBAL")` with 0xE5 handler slots; slot 5 makes 214
  SetFunction calls (ids 1-0xE4 with gaps; 0x08, 0x35, 0x64, 0xC5-0xC7 and 0xD1 get the shared
  `return true` 0x000A8D8C; 0x9C/0x9D, 0x75/0x7E, 0x7F/0xAE, 0xBD/0xDD share handlers). Created as
  "RimExeGlobal" (GamePointers +0x414).
- **observed** The handlers forward parameters to other modules: the Louie UI (`0x002EFB4C`) and its HUD,
  script variables (CScriptObjects, 20 methods), critters (24 functions of `0x000BB6B5`-`0x000BF7FE`), the
  player (CSX3Player goals, score, kills, deaths, flags), the viewport (time scale, far clip, letterbox,
  extras at +0x4BC), cameras (turret mode, flight camera), sound (mix manager programs), level loading
  requests, sections, materials (MaterialReplace copies 0x50 + 0x10 bytes of layers), a weather system
  and "constraint system" globals.
- **observed** `0x00124FB1` maps a critter kind (0, 1, 2, 3, 4 -> 0, 2, 4, 3, 5) with its argument in ECX and
  keeps EDX (/GL): reconstructed as `__fastcall`; callers that rely on EDX are tested with it executed.
- **observed** Command 0x0C (SetNIM) turns NIM mode on/off: music program of the checkpoint (mix manager
  config byte +2), GamePointers flags 0x310, the dialog loader's look-ahead, pruning of the list at
  `0x0030F7C4` against the run-time entry with hash `0xEBF92C49`, the follow camera reset, removal of
  category-0xF actors, grenades (except type 0xB1) and bullets; off unpauses and sets the frame-time
  globals. The list (head, tail, count; nodes next/prev/payload with destructor `0x0012C666`) has its
  helpers emitted here: node destructor, scalar deleting destructor (called directly), delete, clear,
  remove.
- **observed** RimHeader +0x4C is a position (Vec3) used by the critter commands; CRim +0x0E / +0x10 /
  +0x20 are set by command 0x37 (go to frame).

## Original quirks (reproduced)

- 0x0B passes params[1] three times; 0xE0 maps 1 -> platform 2 and 2 -> platform 1; 0xE3 clears god mode
  with `&= 0x40` (keeps only that bit); 0x86 reads the camera actor's AI before testing the actor;
  0x76 does not test the trigger; 0x10, 0xC9 and 0xD3 have no return statement (EAX = 1); AreaCollision
  orders x the other way round than y and z; 0x59 / 0xB5-0xB7 / 0x60 family keep values in globals.

## Shared headers changed

- `src/unknown/GamePointers.h`: `rimFlags` (+0x44C), `m_45C`, `m_460[4]`, `rimCounter` (+0x470), `m_474`,
  `m_484` comment, the +0x524-0x5B4 block (Vec3Raw fields, `m_560`, `m_570`, `m_574`, `m_5B4`),
  `rimRandomInt` / `rimRandomFloat` (+0x6B4 / +0x6B8); new `Vec3Raw` (GamePointers.h only forward-declares
  Vec3). Padding replaced, PON_SIZE kept.
- `src/Matrix/Shared/RIM/RimTypes.h`: `RimHeader::pos` (+0x4C), `CRim::m_0E`, `frameIndex` (+0x10), `m_20`.

## Harness notes

- **limitation** `Image.push_counts` gives the arguments pushed before a call to the ECX helper `0x00124FB1`
  to that helper: the outer call's earlier arguments are not compared (`0x000BF7FE` in `0x00124FD3` /
  `0x0012503F`, `0x000BBD38`, `0x000BEC86`), and the helper's "stack arguments" differ (masked with
  `argmask`, fixture `kindmask`). Also `0x0008CBAB` in BgObj `0x00122576` (sub esp block) and the second
  argument of `Rim_FindTrigger` in Camera `0x0012332D`. These calls were re-checked with full argument
  comparison by a scratch wrapper around the harness (`_arg_words` overridden per callee): all pass, and
  argument mutants (speed clamp bound, position component) fail there.
- Calls through vftables are tested with fake vftables pointing at real functions with the right `ret N`
  (`0x000244F7`, `ret 0x14`, for the weather object's slot 0).
- **observed** `0x000AB8DD` (the weather object's last call, 10 argument words) is only `ret 0x28` in this
  build; the harness (callee_arg_reads) compares none of its arguments, which is right: they cannot matter.
- Mutants that fail: sphere height, the fight-stat table, the frame search bound, the NULL player test,
  the run-time hash, the x swap direction, the HUD id table, a preset constant, a flag default, the
  decimal `0.567234f` (0x3F11363F, the binary has 0x3F113640), the reset copy source, list unlinking,
  "fixing" the god-mode bug; the speed clamp bound of 0xA5 fails under the strict argument comparison.
  Surviving (equivalent): argument changes of the empty `0x000AB8DD`.

## Views replaced (2026-10-17)

- `RimWeather` (gameRimExeGlobal.h) was a view of sgWeatherSystem / SX3WeatherSystem: the handler
  `0x00125C7D` uses `SG/SG_WeatherSystem.h` (`SX3WeatherSystem_Create`, `Start`, `m_near` / `m_far`
  for `+0x10` / `+0x14`, `AddBox`, `SetParams` for `0x000AB8DD`); its PON_REFs are gone (the
  definitions in SX3WeatherSystem.cpp bind them). Start stays a BOOL, as the view had it.
