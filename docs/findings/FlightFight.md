# AnimEd FlightFight.cpp (`0x000629AD`–`0x00066A8A`, name hypothesis)

Source: `src/AnimEd/FlightFight.cpp`, `FlightFight.h`. Kinds as in
`docs/FINDINGS.md`. 20 functions, all VALIDATED.

## Translation unit

- **observed** No `__FILE__` string, RTTI class or allocation name lies in the
  range. Its strings ("Found %d repel triggers", "Not all repel triggers ...",
  "ERROR: trying to spawn an actor on Mega Smith, but the pointer is null after
  SX2AddActor", "ERROR: trying to spawn lil' smith off brp %d, ...") and float
  constants occupy `.rdata` `0x00285420`–`0x002855A3`, after FightAI.cpp's
  "NEWFightAI" / `__FILE__` strings (`0x002853C8`/`0x002853D4`; the doubles at
  `0x002853F8`–`0x0028541F` are used by library code at `0x00218EAC`). The
  LTFFile phoneme names ("Flap", "ShortSil", ...) follow from `0x002855A4`.
- **observed** `.data` `0x002CFA9C`–`0x002CFB43` and `.bss`
  `0x002F3A58`–`0x002F3ACB` are used only by this range (except below), in the
  order of the functions; FightAI.cpp's data ends at `0x002CFA7C` / `0x002F3A54`.
  `0x002CFA80`–`0x002CFA98` (zeros and 15) are unreferenced and left alone.
- **inferred** It is a translation unit of its own: `0x000629AD` (sets bits at
  `+8` of the faction object at actor+0x16C->+0x5C; called from this file and
  14 functions in `0x00083B15`–`0x0009EB59`) is a header helper emitted at the
  start of the object, right after FightAI.cpp's last function `0x00062925`
  ("NEWFightAI"). It is called first by this file's `0x0006398D`.
- **inferred** The file ends at `0x00066A8A`. `0x00066A8B` (three-word clear;
  also called from `0x00040BD0`, `0x000A8EF8`, `0x001181C6`, folded) and
  `0x00066A98` (frees `+4`/`+8`) are the constructor/destructor of the
  0xC-byte LTFFile.h record that `0x00066AC4` ("z:\m3\code\animed\LTFFile.h")
  allocates; they are only called from LTFFile code (`0x00066B5B`,
  `0x00066CB8`, `0x00066F88`), so LTFFile.cpp starts at `0x00066A8B` with
  header helpers, two functions before the assigned boundary `0x00066AC4`.
  Not reconstructed here (left to the LTFFile owner).
- **hypothesis** File name: the AnimEd objects are linked in case-sensitive
  name order (Camera, FightAI, LTFFile, LipSync, Skeleton), so the name sorts
  between "FightAI" and "LTFFile". "FlightFight" is descriptive (CFlightCam,
  RIM "FlightCamera", level flag "flying" of B13_Mega_Smith).

## What the code does

- **observed** Everything runs in a flying level (`debugsettings+0x314 == 4`)
  from `0x000668D6`, a thiscall on an actor's AI called by the actor update
  `0x000B24D9`. Gamepointers `+0x444`–`+0x6A0` hold the state: steering input
  (`+0x444`/`+0x448`), flags (`+0x44C`, GamePointers::rimFlags; 1 restart,
  0x800 tie-up end, 0x10000/0x20000 second/third part, 0x800000 camera
  intro, 0x40000/0x80000/0x100000 walls), tie-up timer and press count
  (`+0x450`/`+0x454`), Smith's attack timer and pattern (`+0x458`–`+0x474`),
  the flight origin (`+0x484`, Vec3 + Mat4) copied from what CFlightCam
  publishes (`+0x4D0`), two 0x54-byte flier records (`+0x51C` player,
  `+0x570` Smith; GamePointers.h's tieUpActor/tieUpFlags are the player
  record's first fields) and the lil' smith block (`+0x5C4`, 0xDC bytes).
- **observed** A flier record: actor, flags, offset from the origin, speed
  (x sideways, z forwards), start offset, last flight position, `+0x40`
  (compared with the move limit), `+0x44` stun counter, `+0x48` state,
  `+0x4C` distance band, `+0x50` previous state.
- **observed** `FlightFight_Move` (`0x000649CA`) is the shared flight model:
  accelerate/decelerate per axis (tunables `0x002CFA9C`–`0x002CFAB4`),
  orbit speed `dist * 2pi / 150`, arena radius 1900 (6000 in the second part),
  minimum distance 160 between the fliers, repel triggers (radius at trigger
  `+0x54`) in the second part, and an x corridor (-2697..2615) in the third.
- **observed** Smith's AI: `0x000632F1` (first part) chooses chase / attack /
  dodge states by distance bands 460/1060 and the player's input;
  `0x00064003` (second part) plays patterns of 2-3 attacks (ids by
  difficulty `0x002EF598`) with turn animations and spawns 3-6 lil' smiths
  (actor type 0x34, ids 100-199, one "leader" +100) at Smith's branch points.
- **observed** Tie-ups: every 900 updates (`0x002CFAE4`) Smith is told to start
  one (`0x0005C200` on his fight AI); the player wins by pressing buttons 6-9
  more often than stat 0x11 * 20 (15 in the second part) before the timer
  (stat 0x12 * 120 updates) runs out; the result is signalled through
  `+0x44` flags 8/0x10 of both animation objects.

## Original quirks (reproduced)

- `FlightFight_SpawnLilSmiths` clears all 0xDC bytes at gamepointers+0x5C4,
  including the three level sound objects that RIM command 0x17
  (`RimSound_SetSoundObject`, `0x00129924`) stores at `+0x5C4`; Smith's update
  then has no sounds to start/stop.
- `FlightFight_UpdateLilSmiths` builds its cone directions with
  y = player.y - player.y (0, or NaN for a non-finite height).
- `FlightFight_UpdateSmith` compares the band index (0-2) converted to float
  with `g_flyFarDistance` (1060), so the chase speed-up (up to 2.5x) never
  applies.
- `FlightFight_SmithAttacks`: when attack 6 is due while Smith is not facing
  the player, the replacement search returns the index of the first pattern
  entry that is not an attack id 0-5, i.e. the position of attack 6 itself.
- `FlightFight_Move`: inside a tie-up the "same direction as the speed" input
  cut cannot fire (speeds were zeroed at the top) — `dead=` in the test.
- `FlightFight_UpdatePlayer`: the stunned branch's "clear 0x8000000" cannot
  run (the flag was cleared earlier in the update) — `dead=` in the test.
- The tunable `0x002CFAE0` is written with the others and read for the tie-up
  press count; `0x002CFAB8`/`0x002CFABC`/`0x002CFAD8` are only written;
  `0x002CFAD4`, `0x002CFAF8`, `0x002CFB04`–`0x002CFB10`, `0x002CFB34` are never
  used; `0x002CFB38` (forced Smith state) is read but never written here.
- `0x002F3AB8` (Smith's chase counter) is defined here and also read by
  FightAI.cpp's `0x00061725`.

## Tests

- Vector helpers (length, distance, normalize, signed angle with acos, the
  Mat4 copy and look-at) run for real; fixtures keep positions finite because
  a NaN reaching the CRT `sqrt`/`acos` enters XAPI error code that writes
  stack-dependent values (both builds, different bytes).
- Frame-local vectors passed to stubbed callees are compared with `deref=`
  (ripple position/matrix, SX2AddActor position, turn targets,
  Actor_SetPosition).
- `rand` is stubbed with explicit values (executing it calls the CRT's
  per-thread data getter, which is stubbed, and misbehaves in "small" seeds).
- Float-returning stubs cannot be given values (`stub=` only sets EAX), so
  branches on stubbed distances/angles are reached through real math.
- Mutation checks (wrong constants, operands, comparisons, call arguments)
  were run for every function (about 45 mutants, all but two killed). The
  two survivors are boundary mutations on deep, rarely drawn paths of the
  random fixtures (`0x000632F1`: r <= 70 vs 71 in the far band;
  `0x00064003`: the attack-6 replacement loop's bound 6 vs 5), a coverage
  weakness of the fixtures, not a mismatch.

## Open questions

- Exact meaning of several flier flag bits and of `gamepointers+0x44C` bits
  0x40000/0x80000/0x100000 (set by RIM; they block moving left/right/forwards).
- File name.
