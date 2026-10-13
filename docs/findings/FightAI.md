# AnimEd FightAI.cpp (`0x00056CDB`–`0x000629AC`)

Source: `src/AnimEd/FightAI.cpp`, `FightAI.h` (FightAI, actor views, moods,
strategies), `FightTriangle.h` (cloth simulation types, the fight triangle
`FightCom`). Kinds as in `docs/FINDINGS.md`. 83 functions.

## Translation unit

- **observed** `Z:\M3\Code\AnimEd\FightAI.cpp` (`.rdata` `0x002853D4`) is the
  `__FILE__` of `operator new(0x4B4, file, 0x1501)` in the creator `0x00062925`,
  whose debug label is "NEWFightAI" (`0x002853C8`).
- **observed** The file's strings (`0x00284E6C`–`0x002853D4`) appear in the
  order of the functions that use them (moods, "Resetting fight triangle",
  "ScriptAI", leaving FightAI, strategies, moves, entering FightAI, mood layers,
  "successfully performs", block combos, NEWFightAI). The float constants before
  them (`0x00284DA4`–`0x00284E68`) are Camera.cpp's, except `0x00284DD0` and
  `0x00284E5C` (first used by `0x00056DA5` / `0x00057F17`).
- **observed** The `.data` globals `0x002CF9F4`–`0x002CFA7C` and the `.bss`
  globals `0x002F39D0`–`0x002F3A54` of the cloth / fight-triangle code and of
  the FightAI code are interleaved (e.g. `0x002CFA20` 0x0005F719,
  `0x002CFA28` 0x00060A3C, `0x002CFA2C` 0x0005E940, `0x002CFA30` 0x0005A073;
  `.bss` `0x002F3A08` moods, `0x002F3A28` 0x0005E940, `0x002F3A30` slot
  rotations), so the code before the mood functions is not a file of its own:
  the whole range is one object. The next file (`0x000629AD`, FlightFight)
  starts its `.data` at `0x002CFA9C` and `.bss` at `0x002F3A58`;
  `0x002F3AB8`, cleared by `PerformMove`, is one of its globals.
- **observed** The sin/cos statics `0x002F3A30`–`0x002F3A54` are set by this
  file's dynamic initializers `0x00218EAA`–`0x00218F8B` (outside the game
  range; written as initializers).
- **observed** `0x00056CDB`–`0x00056D97` are out-of-line header helpers (Mat4
  copy, Vec3 length², normalize with (1, 0, 0) fallback, `max(*p, 3)`), also
  used by the next object.

## FightAI (0x4B4 bytes, actor AI `+0x864`)

- **observed** Owner (`+0x000`) is the actor AI (actor `+0x178`; its `+0x41C`
  is the actor). The creator (`0x00062925`) and `0x0005E7C6`/`0x0005E7DF`/
  `0x0005E7F1` are methods of the actor AI.
- **observed** Moods: the mood sheet (`g_moodTable` `0x002F3A08`, count
  `0x002F3A0C`, records of 0x1C4 bytes: name, id `+0x10`, kind `+0x14`,
  HpMax `+0x18`, ~300 byte/short fields, 68 move records of 4 bytes at
  `+0xB4`). FightAI keeps a base mood (`+0x4`, kind 0/1/6), up to 10 mood layers
  (`+0x3F4` count, `+0x3F8` pointers) and a "ScriptAI" layer (`+0x1D4`, all -1
  when reset). `UpdateMood` merges them (every field that is not -1 overrides)
  into `+0x10`; `ApplyMood` copies values to the brain (`actor+0x16C`), the AI
  agent (`brain+0x5C`) and agent flags `+0x330` (bits locked by `+0x398` are
  left alone). The base mood follows the actor class (`SetBaseMoodForClass`,
  default type 0x8D).
- **observed** Strategies (`0x002F3A18`, count `0x002F3A1C`, 0x28 bytes): class
  mask, type, group bytes, up to 10 actor events (`+0x17`) and weights per
  mood phase (`+0x21`-`+0x27`, phase = mood `+0x6D`). `PickStrategy` sorts the
  candidates by weight and draws one; `RunStrategy` raises one event per update.
- **observed** Moves: 0 strike, 1 grapple, 2 killing blow, 4 jumpstrike, 5 aerial
  grapple, 6 aerial killing blow, 10-14 evade (strings of `PerformMove`). Move
  sequences (`0x002F3A20`, 0x18 bytes, six moves) are tried by `DecideMove`
  with the mood's chance bytes, ranges `m_3B4[0]`/`[1]`/`[4]` and the plane test
  `m_3B4[10]`/`[11]` (level 12 load point 2 widens them).
- **observed** Reactions to the opponent's attack timers (actor AI
  `+0x260`/`+0x268`/`+0x26C`): block or evade (`ReactToStrike`), counter
  grapple (`ReactToGrapple`), evade (`TryDodge`); blocks form "block combo
  chains" (`BlockCombo`, `+0x488`, max mood `+0x71`). Damage types adapt the
  chances (`AdaptToDamage`, `+0x45C`), which wear off (`DecayDamageAdapt`).
- **observed** `Update` (`0x000626CE`): HandleMessages, CanFight,
  SelectOpponent, CheckMove, BlockCombo, EnterFight, ChooseStrategy,
  CountDown428, RunStrategy, then (after the attack delay `+0x43C`, counted
  down in ms) MayAttack, DecideMove and PerformMove.
- **observed** Debug settings: `+0x2B4` logs moves, `+0x2CC` == 4 logs
  entering / leaving FightAI (named in `GamePointers.h`).
- **hypothesis** The actor AI timers `+0x260`-`+0x270` are per-attack recovery
  timers (0x260 strike, 0x268 grapple, 0x26C jumpstrike); the AI acts only while
  all are non-zero.

## Cloth simulation and fight triangle (first part)

- **observed** `0x00056DA5`–`0x00057F17` is a Verlet cloth (hypothesis: Neo's
  coat): particles (0x30 bytes), links (0x50), spans (0x18), skeleton capsules
  (0x2C), per-group settings at `+0x60`-`+0x7F`. `ClothStep` reads the first
  group's settings once into function statics (guard bits at `0x002F3A04`),
  follows the root bone (blend by quaternion slerp `0x00057DBB`), integrates,
  applies span constraints and capsules (`PushBonesOutOfCapsule`). Level 7 load
  point 0 adds a ground capsule (`0x002CF9F4`-`FC`). `BuildBoneMatrices`
  rebuilds the bone matrices.
- **observed** The fight triangle `FightCom` (label "FightCom", 0x200 bytes,
  actor `+0x4A8`): six 0x44-byte slots (0-2 inner, 3-5 outer), rotated by the
  sin/cos statics, distances 240/340/180. `Update` (`0x00061373`) rebuilds it
  while somebody fights the actor, re-places one slot per frame, every fifth
  frame assigns fighters (`PlaceSlots`) and sends them (`DirectFighters`).
  FightAI `+0x444` is a fighter's slot (-1 none, 6 waiting), `+0x450` "in place".

## Original quirks (all reproduced)

- **observed** `FindBaseMoodIndex` ignores its argument and searches
  `m_moodType`, so `SetBaseMood`'s fallback to the default type searches the
  same type again ("Couldn't assign default mood" whenever the type is
  missing); its "Defaulting base" path uses that lookup unchecked (index -1).
- **observed** `AddMoodLayer` passes the mood's id to `IsBaseMood`, which takes
  a table index.
- **observed** `UpdateMood` copy slips: move 46's value takes move 44's, move
  46's second byte move 45's, and setting `+0x99` also copies `+0x43` (even -1).
- **observed** `RemoveMoodLayer` with the base mood's id (`FindMoodLayer` -2)
  shifts from slot -1: it moves the count byte's word into `m_3B4[15]` and the
  bottom layer's pointer over the count byte.
- **observed** `GetMoveParams` (move parameters by a 68-case switch): moves
  0x32-0x42 use records 0x33-0x43 and move 0x43 record 0x32; moves 0x19 and
  0x32 take their second byte from record 0.
- **observed** `CheckOpponentMessage20` cannot clear the opponent's message
  0x20 (`dead=`); `PickStrategy`'s "phase is out of bound" message cannot appear
  (every candidate has a positive weight; `dead=`) and its candidate array (16)
  is not bounded; `BlockCombo` reads the opponent's action before testing the
  pointers (`dead=` for the fallback); `PerformMove`'s second argument is unused;
  `SetBaseMoodForClass` discards an `IsPlayer` call and `StartFight` a `rand()`.
- **observed** `ClothStep` transforms the capsules' previous ends once per group
  with the first group's count; `PushBonesOutOfCapsule` scales both points by
  1 / w1; `FightCom::Rebuild` / `UpdateSlot` normalize vectors that are never
  used; `PlaceSlots` keeps occupants whose health is NaN.

## Tests and harness notes

- **observed** /GL: callers keep EDX / ECX across calls to callees that do not
  change them (`IsBaseMood`, `ResetMove`, `IsIdle26C`, `CountDown428`,
  `StrategyToMoveKind`, `MoveMoodChance`); those callees are executed in the
  tests (stubs clobber EAX/ECX/EDX).
- **observed** For callees returning float/double, `stub=` sets only EAX: the
  ST0 value comes from the harness's own per-seed choice (0, ±1, 0.5, 100,
  random). Fixtures move thresholds instead.
- **observed** The push analysis counts a third argument word for one RimTrace
  call of `PerformMove` (a `push 4; pop edi` before the shared tail); masked with
  `argmask` (RimTrace reads only the id).
- **observed** `deref=` compares the point `PerformMove` passes to the nav path
  test (a pointer into the stack frame otherwise relaxed).
- **observed** clang rewrites `a - b*c` as `a + (-b)*c` (NaN sign flips); an
  empty-asm barrier (`FpKeep`) keeps the subtraction (cloth code). Executed CRT
  `sqrt`/`sin` with NaN inputs trap in both builds; those tests avoid NaN.
- **observed** Mutations with boundary values (`>=` vs `>`) are only caught with
  equal inputs; the fixtures include them (rand stub values 10/66, heights at
  the plane limits, -0.0 health). Remaining survivors are equivalent (stores of
  the same value) or double-rounding variants of x87 sums.

## Open questions

- Meanings of most mood fields, of `m_3B4[]` (ranges), the fight message bits
  (`+0x440`: 1 leave, 2 wait, 8 enter, 0x10 evade, 0x20 opponent wait) and the
  actor events of `0x00086C6A`.
- Whether the header helpers `0x00056CDB`–`0x00056D97` come from a header
  shared with the next object (they are emitted here).
