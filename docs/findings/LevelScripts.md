## Level scripts before ScriptObjects.cpp (`LevelScript_*.cpp`), `0x00016F5D`–`0x0001ADD5`

- **observed** MainScript.cpp's dispatchers choose a level's script by
  GamePointers `+0x120` (level list) / `+0x124` (index in the list):
  `0x00025BDB` calls the level's *init* `(game, actor, state)` and `0x000245C3`
  the level's *actor script getter* `(game, actor, state, &callback, id)`. The
  lists and names come from the level table `0x00028CB8` (`"Beat 7 Levels"`,
  `B7_Church_Tower`, ...; flying levels are added through `0x00028BE7`).
- **observed** An init preloads resources through `0x0002BEE1` (it loops on
  `0x0002B523` until the resource is in; nothing happens while `0x002EEC64` is
  set, and most lists are skipped then too), may install callbacks in
  GamePointers `+0x6A0` / `+0x6A4` (the level *condition* `(game, actor, id) ->
  bool`) / `+0x6A8` (the level *event* `(id)`), and sets the state's per-frame
  update `+0x1C`, usually to the empty `Stub_000187A3`. Getters give the player
  and the other actors their per-frame callbacks.
- **observed** The functions are ordered B1, B10, B11, B12, B13, B2, B3, ...,
  B9 (6.5 after 6), then test levels: the beats sorted as names. Only one
  translation-unit boundary is proven by data: the B13 code's `.rdata` opens
  with the per-TU FLT_EPSILON / FLT_MAX / pi triple at `0x0027ECE8` (the next
  triple, `0x0027ED48`, opens ScriptObjects.cpp). **hypothesis** one file per
  beat (file names descriptive, `src/unknown/LevelScript_<beat>.cpp`); the
  directory is probably `Matrix\Scripts`.
- **observed** Folded functions (linker ICF), each defined once: the empty
  script function `0x000187A3` (also ParticleEffect / SX2ActorBody vftable
  slots), the empty init `0x0001700E` (54 levels), the getters `0x00018F63`
  (IsPlayer, both branches empty) and `0x0001932C` (no IsPlayer), the false
  condition `0x00018760`, `0x000191E7` (zone index, unused). Inline helpers
  emitted out of line here and called by other files: `0x00017B23` /
  `0x00019817` (agent behaviour flags +0x330 add / remove), `0x00017DC0`
  (x87 squared distance), `0x00018FA6` (actor in zone n), `0x00019E01` /
  `0x00019E36` (Vec3 subtraction / length).
- **observed** Level content worth noting: Endless Chambers A has four
  sliding double doors (`LsDoor`, `0x002EA5A4`); Scaffolding a lift
  (`LsLift`, `.data 0x002CD714`) driven by the condition ids (floors 0..900,
  negative ids keep the doors shut) and the event callback; Axe Army scores
  enemies that reach trigger 80 (the condition id sets the score); Subway
  Showdown flags the agent's / player's health steps (x87 compares with the
  double constants 0.25 / 0.5 / 0.75); Street teleports the player and actor 1
  to the triggers nearest to positions saved in CScriptObjects; the flying
  levels (Canyon, Sky, Mega Smith) run a CFlightCam with far clip planes
  (450000) and timed speed changes; Darran Character Test swaps the player for
  the next character record (`0x002EA674`).
- **observed** Original bugs and quirks: `LsDoor::Close` does `flags &= 0x40000`
  (keeps the bit it meant to clear); the B13 teleport (`0x00017E9E`) tests the
  loop's end pointer instead of the found trigger and takes the heading from
  the trigger after the zone's last one (with no candidate it reads address
  0x34); the Library Museum condition (`0x00019F90`) uses uninitialized actor
  pointers when the actors are missing (id 1: the argument slot, i.e. 1); the
  Old Church `+0x14C == 0xD` branch computes a zone index and drops it; the
  Sewer Sluice init (`0x0001AA17`) leaves the state's update unset; the
  character search compares with 0x11C, beyond its 0x115 bound.
- **reconstruction** Views of the game structures are in
  `src/unknown/LevelScript.h` (names descriptive; layouts follow
  gameRimExeAI.h / gameRimExeBgObj.h / SX2Game.h). Simple preloads, inits and
  getters were transcribed from instruction summaries; NULL tests of computed
  trigger / object addresses are written on integers (clang would fold
  `&array[i] != NULL`).
- **test design** Fixtures build the level (zones, triggers, objects,
  animation states) so the scripts' branches run with real values; stubs pick
  the IsPlayer / trigger results. Mutations checked (all detected): door flag
  masks, lift frame order / segment bounds / u16 start, the x87-vs-float
  distance compare of the teleport and of the Library Museum condition, the
  association of float sums, threshold operators, skip indices of the
  character search; two survivors were equivalent (`!(a < 0)` vs `a >= 0`
  when both branches agree; re-setting an already set flag).
- **complete** 15 files, all functions VALIDATED.

## Level scripts after ScriptObjects.cpp, `0x0001C167`–`0x0001F0AD`

- **observed** `LevelScript_AITests.cpp` (`0x0001C167`–`0x0001D0F8`, 37
  functions): Gameplay Test Scenario (0.20), the "AI Testing Grounds" list
  (1.1–1.5, 1.9), Franco Test Lobby (0.25), Designer RIM tests (0.30–0.35).
  Triggers that fire spawn groups through `0x0002B615(game, group, zone)` and
  are marked (+0x31 bit 1) so they fire once; agents are walked to trigger
  positions (`0x0002B5AB`, `0x00099AEB` / `0x00099FC7`) under AI locks; a
  game-clock value turns infinite ammo on (debug settings +0xB0); Mesh
  Destruction shows / hides a trigger's object (`0x0002B4E8`, `0x0002B71B`).
  This part has no `.rdata`; its global is `0x002EA680`.
- **observed** `LevelScript_LobbyFightDemo.cpp` (`0x0001D0F9`–`0x0001F0AD`,
  20 functions): level 2.1. `.rdata` from `0x0027F048` ("IMS_SETUP() / IMS_STOP()
  disabled -- please use RIM command instead!", the effect position
  (-315, 325, 245), 8.0, 200.0), globals `0x002EA684`–`0x002EA6CC`. The player
  keeps the AI tutorial's space warp; at clock 60 an effect starts and the
  first wave (+0x14C 0xE–0x12) walks to two trigger positions each, then
  attacks the player (`0x000273BD`); when all five are done (trigger 0:0x27 or
  out of the fight) groups 1–8 spawn: the second wave (+0x14C 1–8) walks its
  waypoints from frame 20 and attacks with its own action (0x161B, 0x1620–0x1625);
  the agent (+0x14C 0x13) never drops below 200 health and unlocks after
  8 x `0x002EECB4` frames of the second wave. The IMS (music) calls are only
  messages in this build.
- **observed** Original bug: first-wave kind 0x10 (`0x0001D6B1`) reads kind
  0xE's step variable (`0x002EA6B8`) and writes its own (`0x002EA694`), so it
  follows kind 0xE's progress (copy-paste).
- **reconstruction** The fighters are two inline templates with per-kind
  parameters (lock / unlock at start, waypoints, action, attack order, flag
  bits) — the original code repeats the bodies with these differences.
- **test design** The trigger position helper `0x0002B5AB` is executed on a
  level fixture (the stub would leave the returned Vec3 as stale stack, which
  the walk calls pass on). Mutations checked: flag masks, the 8 x frame-rate
  compare, the attack order, the ladder flag updates, group / zone numbers,
  the hide flag.
- **complete** Both files, all 57 functions VALIDATED.
