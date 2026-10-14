## ScriptSetup.cpp (descriptive name), `0x00027565`–`0x0002D386`

- **observed** No `__FILE__` string. Bounds: MainScript.cpp's .rdata ends
  before the per-TU FLT_EPSILON / FLT_MAX / pi triple at `0x0027F248`, which
  opens this file's .rdata (level table strings, "PathRoutineList",
  "LoadPointList", "LevelList", ".lvl_%d", "cameraTrackTrigger",
  "bulletAttractor", up to "playHitReax(): ..." at `0x002825D8`); the next
  triple (`0x0028261C`) opens PathRoutines.cpp (code from `0x0002D387`).
- **observed** Contents: `0x00027565` gives every character record its
  script creator (CharacterScripts.cpp) and builds the path routine list;
  `0x00028CB8` builds the level lists (GamePointers `+0x18C` / `+0x180`;
  "Matrix3 Test Levels", "AI Testing Grounds", the beats) through
  `0x00028B1A` / `0x00028BE7` (flying levels, entry `+0x00` = 4); level
  loading `0x0002AB8B` (file, or ".lvl_%d" pack when `0x002EEC64` is set);
  the scheduled level change `0x0002BF68`; the menu event handler
  `0x0002BCF4`; script helpers (triggers, objects, spawning, particles, space
  warps, rumble, weapons); the bullet attractor list (8-byte
  "bulletAttractor" nodes, triggers of kind 0x27); the camera track list
  (ScriptCamTrackList at `0x002EB6AC`, triggers of kind 0x23); hit effects,
  weapon sounds (table `0x002EB6BC`, 0x1C-byte records keyed by the weapon
  class `+0x44`) and bullet-on-body sounds (`0x003069D8`, 8-byte records).
- **observed** Template instances placed here: NP3New<CSleeper> /
  NP3New<CDiskManFront>, the CSleeper / CDiskManFront vector deleting
  destructors (vftable slot 0 at `0x0029B944` / `0x0029DC34`),
  CSingleton<CSleeper>::create, CSingleton<CDiskManFront>::create.
- **observed** Original slips kept: `0x0002A973` passes a NULL format to the
  debug printf `0x00156F2E` when it lists triggers; the fade step `0x0002A9FE`
  compares the third value with the second one rather than its target;
  `0x0002B78B` clears brain `+0xB0` bit 0 when its argument is set (the sense
  is inverted against the name); `0x0002C19E` / `0x0002C37F` (Clear) leave the
  head pointer dangling and loop forever on a list shorter than its count;
  `0x0002C8B6` does not use its 5th argument (the 4th is the door entry);
  `0x0002B8CA`'s flag is a dword. Vis_TraceSegment's return value (a zone) is
  used by the callers here.
- **inferred** `0x0002BF16` fades the audio over 30 sleeps (CNP3 `0x000CEFF0`
  with 1.0, 1.0); `0x0002A7DA` keeps the last hint in GamePointers `+0x1D4`
  (hypothesis).
- **harness** The c_string relaxation ignores empty strings, so `""`
  arguments are passed as the original's literal (`0x0027F6FF`, the tail of
  the previous literal) through `PON_REF`. Clear's looping seeds end as
  inconclusive (timeouts) by design. `0x0002C458` needs 1024 seeds for full
  coverage.
- **reconstruction** `src/unknown/ScriptSetup.cpp`, 77 functions, all
  VALIDATED. `Script_Fn_0002C8B6` (declared in LevelScript.h) now returns
  `s32`; its callers in LevelScript_B8.cpp / LevelScript_B12.cpp ignore it.
  Additive LevelScript.h fields (replacing padding) for the actor, AI, brain,
  agent, game, state (now 0x24 bytes with `+0x20` callback), trigger, level,
  actor class (`+0x44` sound key) and new views (LsWeaponStats, LsWeaponFX,
  LsBulletFX, LsActorTarget, LsTriggerShape, LsItemInfo, LsAnimPlayer,
  LsSurfaceInfo, LsActorContact). Names in `names.manual.d/ScriptSetup.tsv`.
