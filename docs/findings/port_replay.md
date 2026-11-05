# Differential replay: the port against the original x86 code

A tool that shows where the Mac port computes something different from the
original game. The port's guest memory has the Xbox layout and holds the
original `default.xbe` at its original addresses (code included, never run),
so at the entry of a reconstructed function the guest memory is a state the
ORIGINAL code can run on. The port captures that state at entry and exit of
chosen functions; offline, Unicorn runs the original x86 function on the
entry state, and the result is compared with the port's exit state.

Files: `port/host/replay.c` (capture), `tools/port_replay.py` (replay and
comparison), the `PON_REPLAY_FUNCS` option in `tools/build_port.py`
(`add_replay_wrappers`), `pon_heap_used_ranges()` in `port/host/memory.c`.

## Usage

```sh
PY=~/tools/venv-pon/bin/python3
export PON_PORT_BUILD=~/tools/pon-port/agents/replay
# 1. build with capture wrappers around the chosen functions (off by default)
PON_REPLAY_FUNCS=0x000FE9E3,0x000FE5A5 $PY -I tools/build_port.py --from c
# 2. run; captures start when the script's `shot arm.png` has written the file
$PY -I tools/port_run.py RUN --saves --seconds 330 --script tools/port_scripts/to_gameplay.txt \
    --append my_lines.txt PON_REPLAY_DIR=RUN/cap PON_REPLAY_ARM=RUN/arm.png \
    PON_REPLAY_COUNT=2 PON_REPLAY_EVERY=10 "PON_REPLAY_MATCH=0 0x002EEC54 *0x144 *0x468"
# 3. replay every capture (or one capture folder)
$PY -I tools/port_replay.py RUN/cap [-j 1] [--quiet] [--summary] [--calls] [--top 30] [--tol 1e-5] [--json out.json] \
    [--resume RUN.jsonl] [--max-mem 3072] [--max-stubs 100000]
```

A whole-game sweep (the "second validation" below): wrap ~5,000 functions per
build (`PON_REPLAY_FUNCS=@FILE`), arm several stages from the input script and
let each stage capture for a short window of game time:

```sh
PON_REPLAY_FUNCS=@batch.txt $PY -I tools/build_port.py --from c
$PY -I tools/port_run.py RUN --saves --seconds 1500 --script tools/port_scripts/to_gameplay.txt \
    --append fight_replay.txt PON_REPLAY_DIR=RUN/cap \
    PON_REPLAY_ARM=RUN/arm1.png,RUN/arm2.png,RUN/arm3.png,RUN/arm4.png PON_REPLAY_WINDOW=0.3 \
    "PON_REPLAY_COUNT=1,0x000B65AB:6" "PON_REPLAY_MATCH=0x000B65AB:0 0x002D0668"
$PY -I tools/port_replay.py RUN/cap -j 2 --quiet --summary --resume RUN.jsonl --json RUN.json > RUN.txt
```

`fight_replay.txt` (in `~/tools/pon-port/agents/replay/runs/`) is
`tools/port_scripts/to_fight.txt` with `shot armN.png` / `until stage N settled`
around its parts: after each arming the game stalls while the burst of first
calls is written (10-25 s for 1,000-1,400 captures); the log line
`replay: stage N settled` (no capture for 3 s) lets the script go on.

Sweeps: `PON_REPLAY_FUNCS=@FILE` takes a list of addresses (one or more per line,
`#` comments); 1,684 wrappers build in about 1.5 minutes (`--from c`). With
`PON_REPLAY_COUNT=1` every wrapped function is captured at its first call after
arming; `port_replay.py -j 2 --quiet` then prints only the captures that differ
and a summary line.

Run-time settings (all in the header of `port/host/replay.c`):

| Variable | Meaning |
|---|---|
| `PON_REPLAY_DIR` | where captures go; nothing is captured without it |
| `PON_REPLAY_SKIP`, `PON_REPLAY_COUNT`, `PON_REPLAY_EVERY` | calls to let pass, captures per function, then every E-th call; per-function values after the default: `"2,0x000B65AB:8"` |
| `PON_REPLAY_ARM=FILE[,FILE...]` | count calls only once FILE exists (the input script's `shot FILE` makes it); each further file starts a new stage (counts start again); a host thread polls every 20 ms |
| `PON_REPLAY_WINDOW=SECONDS` | after each arming, capture only for this much game time (time spent writing captures not counted); functions with a per-function COUNT are exempt |
| `PON_REPLAY_FUNCS` (build) | addresses, comma-separated, or `@FILE` |
| `PON_REPLAY_MATCH` | `"[ADDR:]I EXPR; ..."`: argument I must equal the u32 at EXPR (`watchmem` syntax: `0x002EEC54 *0x144 *0x468` is the word at player actor + 0x468, the player's character controller); `ADDR:` limits a condition to one function, e.g. `0x000B65AB:0 0x002D0668` (the AI message handler, hurt messages only) |

**Memory** (since 2026-11-03 evening): the replays run in worker processes (`-j N`,
default 1), each using 250-500 MB whatever the number of captures; a worker
whose memory passes `--max-mem` (MB, default 3072; on macOS the physical
footprint from `task_info`, elsewhere the resident size) stops with a message
naming the capture, and the main process prints what was done. `--resume
FILE.jsonl` appends every result as it comes and skips captures already in
the file, so a stopped run goes on where it was. `-j 2` is fine on the 16 GB
Mac when `memory_pressure | tail -1` shows more than 50 % free; do not go
higher while a game runs. What used the memory before (four workers at
10-12 GB each, the kernel panic of 15:25): every `Uc` instance (69 MB mapped,
about 45 MB written, two per capture) formed a reference cycle with its hook
callbacks and was freed only by a full garbage collection, which rarely ran;
a wait loop on host state (the disk manager's thread procedures) recorded
every one of its ~1 million stubbed calls with its arguments, 1.5-2 GB per
capture; and every base of the run (161 in batch 2) stayed loaded. Now each
replay closes its `Uc` when done, stubbed calls are counted (three examples
kept), a replay stops after `--max-stubs` stubbed calls (default 100,000:
"a loop waiting on host state?", not replayable as before, 20 s instead of
2 x 60 s), and a worker keeps its last three bases (`--base-cache`).
Measured with `/usr/bin/time -l`: 59 captures of batch 2 (four wait loops
among them), maximum resident 423 MB, 101 s (before: 2.0 GB after the first
wait loop, still growing); 148 captures spread over all 161 bases of batch 2,
563 MB; the whole of batch 2 with `-j 2`, 456 MB per worker at most. The
guard, tried with `--max-mem 330`: the worker stopped at 367 MB naming the
capture, the main process printed the 3 of 5 results done and "STOPPED ...
run again with --resume", exit status 3; the second run went on from the
file. A capture whose replay raises an unexpected Python error is reported
as not replayable (with the error) instead of ending the run.

`--summary` ends with the per-function table: each function's worst capture
class (real, rounding, host, interleaved, not replayable, never returned,
identical) and the real differences ranked. `--calls` lists the reconstructed functions the original run went through
(slower: a Python hook per basic block). The replay runs twice, the second time
with its stack filled with 0xA7, to tell results that come from uninitialised
stack memory apart (`--no-uninit` skips that).

## How it works

**Capture** (`tools/build_port.py`, stage `c`): for each address in
`PON_REPLAY_FUNCS`, the wasm2c definition of the function behind export
`pon_XXXXXXXX` is renamed `NAME__replay_impl`, and `c/game_replay.c` defines
`NAME` as a wrapper that calls `pon_replay_enter(addr, "iifi", args)` and
`pon_replay_exit(token, addr, ret_type, ret)` around it. Direct calls, table
(indirect) calls and the export all go through `NAME`, so every call is seen.
`port/host/replay.c` then writes, for a selected call:

- `meta.txt`: address, name, call number, thread, the wasm signature letters
  (i/I/f/d), the arguments' bits, the shadow stack pointer at entry and the
  thread's shadow stack bounds, and at exit the result.
- `pre.dump`: the memory in use at entry: the XBE range 0x00010000-0x004AB000,
  the module data and main shadow stack 0x00500000-`__heap_base`, the used
  ranges of the guest heap and of contiguous memory (`pon_heap_used_ranges`).
  The first capture of a run writes all non-zero pages as `DIR/base.dump`
  (11,300-11,500 pages, 23 MB compressed, about 0.8 s); every `pre.dump` holds
  only the pages that differ from the base (typically 1-260 pages, 5-15 ms).
- `post.dump`: the pages that differ at exit.
Compression is gzip through the system's libz (`dlopen`, no link flag).
Pages are stored XOR their reference (the base's page in `pre.dump`, the entry
page in `post.dump`): mostly zeros, so a capture takes 5-50 kB. A base is
replaced when a capture differs from it in more than 128 pages; later bases are
stored as the pages that differ from the previous one (`base_N.dump`, "BASD").
4,500 captures of a run took 530 MB, 46 bases included. Captures record
`interleaved=1` when another guest thread ran guest code during the call (the
function blocked and gave the guest lock up), and the capturing thread's id
(the replay's `GetCurrentThreadId` answers it).

**Replay** (`tools/port_replay.py`): Unicorn x86-32 maps every range in use and
writes the captured pages; the calling convention comes from the i386 front
end's IR (`llvm-extract` of `game.i386.bc`: `x86_thiscallcc`, `x86_stdcallcc`,
`x86_fastcallcc` with `inreg`, cdecl; `config/custom_conventions*` for /GL
register conventions); arguments go to ECX/EDX/the stack (f32 as 4 bytes,
f64/i64 as 8; a `byval` struct is copied onto the stack from the port's pointer
argument, its size from the IR type; the variable arguments of a `...` function,
which wasm32 passes as a pointer to a buffer, are copied onto the stack, 16
words), the return address is a sentinel page,
the stack is fresh (0x7E000000). FPU control word 0x027F (53-bit precision, the CRT's setting),
MXCSR 0x1F80. The original code runs at its original address with all its real
callees (game code, Havok, CRT maths). Library functions the port replaces by
host functions (`report.txt`'s imports: XAPI, D3D, DSOUND, XGRAPHICS, XPP, CRI,
CRT files) are stubbed (return 0, `ret N` popped) and listed in the report;
the CRT heap (`malloc`, `_nh_malloc`, `free`, `realloc`, `_aligned_malloc`,
`_aligned_offset_malloc`, `_aligned_free`) is emulated: an allocation gets the
block the port's own call allocated (a heap header that appeared during the
call), so both builds hold the same pointers: the request's size class as
port/host/memory.c computes it, and within it the allocator's own order (the
free list as linked in the entry memory from its head, then fresh slab blocks
by address); else the smallest that fits, else a bump allocator at 0x74000000;
`GetCurrentThreadId` answers the capturing thread's id; heap headers the call changed (the port's
allocations and frees) are not compared;
kernel imports: their thunk slots point at trap addresses (the port's copy of
the XBE holds the raw `0x80000000|ordinal`), stubbed with the stack size of
`config/kernel_signatures.tsv` (and restored before the comparison).

**Comparison**: the return value (EAX, AL for `i1`/`i8`, EDX:EAX, ST0 for
float/double rounded to the port's type, XMM0 for `->xmm0` conventions), then
every page of the replay's memory against the port's exit state, skipping the
port's shadow stack below the entry SP (the callee's own frames) and the
vertical-blank counter 0x00328328 (a host thread increments it without the
guest lock). Differences are grouped (runs of words), named (`names.tsv`,
`bind.tsv`'s data names, heap blocks by their `PONH` header and first word as
a vftable, the caller's frame on the shadow stack) and classified:

| Class | Meaning |
|---|---|
| `INT` | an integer/pointer word differs: listed first |
| `rel X` | float words, by relative difference; up to `--tol` (1e-5) counted as rounding |
| `stack` | each build stored the address of its own stack local (port: shadow stack; replay: 0x7E...) |
| `uninit` | the original's value changes with the stack fill: data copied from uninitialised stack memory, garbage in both builds |
| `alloc` | a pointer to a replay allocation (the port's own allocations land elsewhere) |

Small differences of the x87-vs-double kind would show as `rel` below the
tolerance. None appeared on the controller path.

## Results (2026-11-03)

Build `~/tools/pon-port/agents/replay`, B1_Lobby_Dream, the player walking
(stick forward), standing and attacking; 9 capture runs, about 350 captures
replayed. Reports: `~/tools/pon-port/agents/replay/evidence/` (`move_prefix.txt`,
`move_postfix.txt`, `fight1.txt`, `sweep.txt`/`.json`, `fight4.txt`/`.json`);
one capture set kept as an example: `~/tools/pon-port/agents/replay/runs/fight/cap`
(20 captures of the controller path, 25 MB):
`port_replay.py ~/tools/pon-port/agents/replay/runs/fight/cap --build ~/tools/pon-port/agents/replay`.
(The build there now has the 1,684 sweep wrappers; rebuild `--from c` without
`PON_REPLAY_FUNCS` for a plain build.)

**Proof on the pre-fix build** (before the coordinator's `sretReturns()` in
PonPort.cpp): the replay of the player's `SX2CharacterController::Move`
(0x000FE9E3, `this` 0x0123E760) shows the bug that kept Neo from walking. The
controller's Havok position (`this`+0x10) after the call:

```
port     (0.0,          -3.41509271, 0.0)          before: (0.0, -3.41506171, 0.0)
original (-9.0657e-07,  -4.26506186, 3.7378e-06)
```

and the same in the caller's matrix (shadow stack sp+0x98: port
(-0, -341.5, 0), original (-0.00037, -426.5, -0.00009)), in the controller's
phantom (contiguous memory 0x8268EA90), the step counters and the collector.
The port's x and z are exactly 0: `GameMatrixToHavok` (0x0010A81F, an sret
function) was called through a declaration returning `Mat4*`, the port's call
adapter gave NULL, and Move read the target from address 0 (zeros). That is
the collapse toward the world origin seen in the owner's run. After the fix
(full rebuild) the same replay shows no difference beyond a stack address and
two uninitialised fields (below).

**After the fix**, identical to the original (0 differences beyond rounding,
0 rounding differences) in every capture:

| Function | Captures | Notes |
|---|---|---|
| HavokToGamePoint 0x000FCA6A, GameToHavokPoint 0x000FCABB | 2+2 | |
| SX2Physics_MoveCharacter 0x000FED4C | 4 | one `stack` word (below) |
| SX2CharacterController::Move 0x000FE9E3 | 6 | `stack`, sometimes `uninit` (below) |
| SX2CharacterController::Step 0x000FE5A5 | 8 | runs hkCachingShapePhantom::getClosestPoints, hkBvTreeAgent, hkWelderAgent, hkCapsuleTriangleAgent::staticGetClosestPoints, hkLineSegmentUtil, the 3-axis sweep's updateAabbs |
| SX2CharacterController::ResolvePenetrations 0x000FD163 | 6 | |
| SX2PenetrationPointCollector::addCdPoint 0x000FD7D9 | 8 | |
| SX2CharacterController::HurtTouchedBodies 0x000FCFBD | 4 | |
| Actor_UpdatePhysics 0x000AFEA3 (the actor update that calls MoveCharacter) | 4 | `stack` |
| SX2AnimPlayerCallback 0x000B65AB | 2 | x87 result in ST0 identical to the port's double |
| SX2Physics::Step 0x0010592B, hkWorld::stepDeltaTime 0x001AB700 | 4+4 | the lobby has few active bodies |

The two benign differences: `g_penetrationCollector.m_result` (0x0030BD28)
holds the address of Move's local `contacts` (each build's own stack); and
`*result = contacts` copies fields Move never sets when there is no wall
contact (`m_wallNormal`, `m_wallPosition`, result+0x14..0x34), uninitialised in
both builds (the caller reads them only when `m_hitWall` is set).

**Sweep of Havok and the game's Havok glue** (run `sweep`: 1,680 functions
wrapped: every table function in 0x00182000-0x001BF6FF and 0x00206430-0x0020F7FF
plus every PON_FUNC of `src/Matrix/Shared/havok/*.cpp`; captured at their
first call after arming while the player walks, and at call 300; a guard was
spawned meanwhile, so the controller creation path ran): 143 complete
captures of 113 distinct functions; **140 identical** to the original
(including hkWorld::addPhantom with the 3-axis sweep insertion, the phantom
broad-phase listener, hkCachingShapePhantom::addOverlappingCollidable and the
capsule welder agent's creation, hkPoolMemory, the BV tree queries,
fireCollidableAdded with its by-value hkBool). The other 3 are one divergence:

- **SX2CharacterController::Init 0x000FED76** (and its callers, the
  constructor 0x000FEFF0 and SX2Physics_CreateCharacterController 0x000FF05F):
  the new phantom's transform translation lane w (phantom + 0xBC, here
  0x8268EE9C) is 0x00000400 in the port and 0xFFFFFFFF in the original. Init
  sets only x, y, z of its local `position` and copies all four lanes into
  `info.m_translation` (the original: `movaps xmm0, [esp+0x30]` at 0x000FEEE7;
  [esp+0x3C] was never written by Init). Both builds read uninitialised stack;
  the original's slot deterministically holds 0xFFFFFFFF (an EH state word an
  earlier callee left), the port's whatever its shadow stack held. Harmless as
  far as seen: the next Step's `setPosition` writes a vector whose w is 0, and
  the replays of the phantom's AABB and broad-phase functions agree. A port
  fix, if wanted, would set `position.m_quad[3]` under `#ifdef PON_PORT`; I
  left the source unchanged.

**Walk-and-fight runs** (`fight`, `fight2`, `fight4`, the last with the sweep
build plus WS_MeleeScript 0x0003230D, Script_HurtActor 0x0002746D, the AI
message handler 0x000B65AB restricted to hurt messages, Actor_UpdatePhysics):
124 + 18 + 20 captures, 114 distinct functions in the last (SX2Physics::Step,
hkWorld::stepDeltaTime / collide / simulate / splitSimulationIslands /
castRay, SXCollisionWorld::Sweep, SX2ContactEventHandler::postSimulationCallback,
the BV tree and welder agents, the controller path). All identical except the
Init lane w above.

**Not reached: NPC contact and melee hits.** In B1_Lobby_Dream the guards run
in from the far doors when Neo walks up the corridor; the closest one came
within 3.1-3.7 m, then the dream corridor put Neo back at its start (z from
about 1,840 to -170.8; the same in every run). So no character-vs-character
query (hkCapsuleCapsuleAgent, hkGskAgent: wrapped, never called), no
SX2PhantomLimbCollider::addCdPoint and no hurt message happened in the
scripted runs. Testing those needs a save at a fight (or a later part of the
level) and a script that reaches it; the wrappers and `PON_REPLAY_MATCH`
settings above are ready for it.

## Second validation: Shiny's game code at run time (2026-11-03)

PORTING.md's "second validation" (does the port's compiler give the behaviour
the i386 build was validated for?) done at run time instead of with the
harness fixtures: all 8,491 game functions (0x00011000-0x0017BBAD) wrapped in
two builds (batch 1: 4,244 functions 0x00011000-0x000EF8A9; batch 2: the
other 4,247 plus the 1,304 Havok and 376 Havok-glue functions and, again, the
functions fixed after batch 1), each captured at its first call after each
arming, in B1_Lobby_Dream from player control through the guards' fight
(`to_gameplay.txt` + `to_fight.txt`, armed at gameplay start / fight start /
mid-fight), replayed against the original code.

Both batches are complete. Batch 2's replay was interrupted once (15:25, a
kernel panic: four replay workers at 10-12 GB each, see "Memory" under Usage)
and redone after the memory fix with `-j 2` (worker peak 456 MB, 3,722
captures in about 75 minutes). Batch 2's captures came from a build of 14:33,
which already had the asin and SkAI_BlendFocus fixes but not the hit-effects
fix (15:02) nor 112ab4d (port-only types of three pointers to 0x000B65AB,
whose results those callers ignore); every other function was unchanged, so
the captures stayed usable. Per function, the worst class of its captures
(`port_replay.py --summary`; evidence in `~/tools/pon-port/agents/replay/evidence/`:
`b1.txt`/`.json`, `b2full.txt`/`.json`/`.jsonl`):

| Class | Batch 1: functions (captures) | Batch 2: functions (captures) |
|---|---|---|
| identical | 1,426 (4,353) | 741 (3,386) |
| real | 32 (92) | 22 (80) |
| rounding | 1 (1) | 0 |
| host | 37 (88) | 36 (118) |
| not replayable | 1 (4) | 37 (138) |
| interleaved, never returned | 0 | 0 |
| **captured** | **1,497 of 4,244 wrapped (4,538 captures)** | **836 of 5,563 wrapped (3,722 captures)** |

Batch 2 wrapped 4,259 game functions (the other half of 0x00011000-0x0017BBAD,
with the 376 Havok-glue functions and 14 re-checks of batch 1's fixes) and
1,304 Havok functions; captured were 768 game functions (52 of them glue) and
68 Havok functions, **all 68 Havok functions identical** (hkWorld stepping,
collision agents, the broad phase, the solver as far as the lobby fight
reaches) and 49 of the 52 glue functions (the other 3: Init's lane w).

Batch 2's 22 "real" functions, each explained:

| Explanation | Functions |
|---|---|
| the batch 1 bug, fixed after this build (confirmed on the current build below) | `Ss_PlayHitEffects_0002CD9D` (17 of 24 captures) |
| struct padding (`sgRenderList::Add`'s key dword; checked over every difference group with `--top 3000`: in all 63 captures the low 16 bits agree, only the high half differs) | `mgBuildShadowRenderList`, `SG_SubmitActor`, `SG_DrawActorPatch`, `Level_DrawSectors`, `SGBg_DrawSector`, `SGBg_DrawObjectFlat`, `sgBackgroundObject::Draw`, `sgUpdateParticles`, `particleEngineUpdate`, `ParticleEffect::vf04` |
| time (`rdtsc`, timers) | `XB_ReadTimeStamp`, `XBTimer::GetSeconds`, `XBRender_GetFrameTime`, `sgSwapCallback` |
| vptr reset of a destroyed object (to `CHeapBase::vftable`) | `CDiskManRequest::~CDiskManRequest`, `CDiskManRequestFront::~...`, `CDiskManRequestBack::~...` |
| Init's lane w | `SX2CharacterController::Init`, its constructor, `SX2Physics_CreateCharacterController`, `RimAI_Spawn` |

The 36 "host" functions: the disk manager and its ticker (`GetTickCount`,
`SetFilePointer`), `suTimer`/`mgUpdateFrameRate` (`QueryPerformanceCounter`),
`CDialogMan::SoundCallback`, `XBInput_PollControllers`/`XBInput_Update` (the
pads), the render-state setters whose D3D calls the port's host implements
(`D3D_g_RenderState` written by the host, not by the replay's stubs), and
`mgDisplayGame::UpdateEffects` (the particles' `rand`, CRT per-thread data).
The 37 "not replayable": the render path through objects the host's D3D
created (`execution outside the code at 0x01ABA5E0` and the like), and loops
waiting on host state (the disk manager's `CDiskManFile::read` /
`CDiskManCacheSlot::fetch`, `SwapBackBuffer`/`BeginScene` spinning on the
vertical blank), now cut by `--max-stubs` or the instruction limit.
**No new reconstruction or port bug in batch 2.**

### Fixed (real reconstruction bugs; i386 build re-validated)

1. **asin taken for acos** (`Acos_0004AE43`, `CTargetLockCamera::Update`
   0x0004FEC0). The CRT function at 0x001FA764 is asin: it runs `fpatan` on
   x over sqrt((1+x)(1-x)) without the `fxch` the acos at 0x001F9E64 has, and
   its error name is "asin" (0x002E8140; acos's is at 0x002E8130).
   `config/symbols.d/WeaponStats.tsv` bound `_acos` to it, so the i386 build
   called the right address under a wrong name, and the port called the
   host's real acos. Replay: `Acos_0004AE43(0.010829)` returned 1.55997 in the
   port and 0.010829 in the original. Its callers (`Mat4_ToEulerDegrees`, so
   `SkAI_BuildPose` and `SkAI_UpdateSkeleton`: skeleton poses; the camera's
   target lock) were affected. Fix: `_asin` in the config,
   `asin` in WeaponStats.cpp, `Crt_asin_001FA764` in Camera.cpp, `asin` and
   `Crt_asin_001FA764` in port/libc/math.c as LIBCMT computes it
   (atan2(x, sqrt((1+x)(1-x)))). `validate.py 0x0004AE43 0x0004FEC0`:
   VALIDATED. After the rebuild the replay of `Acos_0004AE43` and
   `Mat4_ToEulerDegrees` is identical.
2. **SkAI_BlendFocus 0x0006E8F0 measured from the wrong position.** Cases 1
   and 2 subtract the translation of the matrix at `self+0x00` (`[ecx+0x30]`,
   the placement before this frame's move); the reconstruction used
   `self->pos` (`+0x70`, the current one). The fixture poked equal values at
   +0x30 and +0x70, so the test could not see it. Replay: the focus point
   `self+0x2D0` x 0.0720 (port) vs 0.1023 (original), and from there the
   actors' AI, `SkAI_Update`, `Actors_UpdateAll`, `SX2Game_StepPre/PostPhysics`
   and the broad phase. Fix: `m[12..14]`; the fixture now gives +0x70 other
   values (the old code FAILS it, the fix is VALIDATED and recorded).
3. **Ss_PlayHitEffects_0002CD9D: hit effects at the weapon, not at the hit.**
   The original copies the weapon's matrix (`obj+0x40`) and writes the hit
   point into its translation (`[ebp-0x1C..-0x14]` = `m[12..14]`) before
   `Script_StartParticle`; the reconstruction wrote the point into a dead
   local (`Vec3 copy; (void)copy;`). The test did not compare the matrix
   handed to the particle start. Replay (fight): the effect created by
   `particleEngineCreateEffect` (identical on its own) at (674.9, ., 1747.9)
   in the port for a hit at (670.9, ., 1805.0). Fix: `m.m[12..14] = p`; the
   test gains `deref=0x0002B6B9:1:12 deref=0x0002B6B9:3:64
   execute=0x001101ED` (the old code FAILS it, the fix is VALIDATED and
   recorded).

All three were wrong in the i386 reconstruction too (the validated objects did
the same as the port: same source); the fixes change three objects, the
validation records were renewed (`validate.py`: 8,491 / 8,491 VALIDATED).

4. **Ss_Weapon_Shoot_0002AE3B: bullets from the weapon's origin along its own
   axis** (found 2026-11-03 evening in B5_Lobby, where Neo starts with guns;
   batch 1 and 2 never fired a gun). The original's frame overlaps its locals:
   after `m = *weapon->matrix` it stores the muzzle's world point (`start`) at
   `[ebp+0x30..0x38]` and the normalised aim direction at `[ebp+0x20..0x28]`,
   which are `m.m[12..14]` and `m.m[8..10]`, before `Ss_JitterMatrix(&jittered,
   &m, ...)` builds the shot's matrix (both branches, player and AI). The
   reconstruction kept `start` and `dirCopy` as separate locals
   (`(void)dirCopy;`), so the projectile started at the weapon's origin with the
   weapon's own third row instead of at the muzzle toward the target. Replay:
   the shot's matrix (`weaponFX+0x134`, and the projectile's) row 2
   (-0.205, -0.083, -0.975) in the port vs (-0.112, 0.015, -0.994), translation
   (316.6, 118.3, 3077.4) vs (311.6, 120.5, 3057.5); the same in its caller
   `WS_WeaponShot` and, through the shots' collisions, in `SX2Game_StepPostPhysics`
   and `Actors_UpdateAll` (Havok pool counters, a new contact's vectors). The test
   could not see it: `Mat4::operator=` (0x001101ED) was stubbed, so neither
   `m = *wm` nor `*shotMatrix = jittered` copied anything in either build. Fix:
   `m.m[12..14] = p`, `m.m[8..10] = dir`; the test gains
   `execute=0x001101ED,0x001115A2`; the old code FAILS it (row 2 and the
   translation of the matrix handed to `Ss_SpawnProjectile`), the fix is
   VALIDATED and recorded (8,491 / 8,491). Only this function's code changed in
   ScriptSetup's i386 object (77 functions compared).

### Explained (not bugs)

| Kind | Functions | Why |
|---|---|---|
| vptr reset of a destroyed object | 19 destructors (`CNP3*`, `CAudioMan*`, `sfFileBase`, `CDiskManRequest*`) | the original's last store resets the vptr to the base class's vftable (`CHeapBase` etc.); clang's code omits that dead store on the destroyed object |
| struct padding | `Level_DrawSectors`, `Render_DrawWorld`, `Actors_PrepareFrame`, `Actor_PrepareDraw`, `SGBg_DrawSector`, `sgBackgroundObject::Draw`, `SG_DrawActorPatch`, `particleEngineUpdate` | `sgRenderList::Add` builds `{u32; u16 key; u32}` on its stack and writes only the low half of the key's dword; the high half is each build's stack garbage (the original's comes from earlier calls, so the stack-fill check does not see it) |
| Init's lane w | `Actor_Create`, `Actor_SpawnMarker`, `SX2Physics_CreateCharacterController`, `SX2CharacterController::SX2CharacterController`/`Init` | as above (Init leaves `position.m_quad[3]` unset; left as it is) |
| time | `sgSwapCallback`, `XB_ReadTimeStamp` (`rdtsc`), every function with `GetTickCount` / `QueryPerformanceCounter` / DirectSound positions | host values |
| random (batch 1, before the replay seeded `rand`) | `Random_Float`, `FightAI::RandomBelow` / `RandomStatRange` / `DecideMove` / `PerformMove`, `SkAI_StartAnim`, `SX2GameMain`, `Render_Frame`, `SX3PostFX*` | LIBCMT's `rand` keeps its seed in the thread's CRT data (`_getptd`), which the original's replay did not have (it read zeros near address 0). Since the evening the replay gives the original the port's seed (below), and these compare: in the priority sweep `FightAI::DecideMove`/`RandomBelow`/`RandomStatRange`, `SkAI_StartAnim`, `Actors_UpdateAll`, `SX2AIHeader::TryMelee`/`EnterMelee` are identical. Batch 1's captures were deleted, so its own rand-class functions were not replayed again |
| rendering | `mgDisplayGame::RenderScene` and the draw path below it (not replayable: calls into objects the host's D3D created; 39 functions), the rest with D3D stubs | host state |
| rounding | `NP3_ScalarToDb_000E38D6`, `Acos_00023F1D`, `Vec3_HeadingXDegrees` | relative 1-2e-16 (x87 `fpatan`/acos vs the host's libm in double) |
| a field copied from stale stack in both builds | `AI_UpdatePlayerLock` and its callers (`Script_UpdateLockMode`, `SX2Actor_FrameTick`, ...; B5_Lobby with lock-on) | `AI_LockWeapons`' player branch fills a local `SX2AIAimData` without +0x74 (the aim drift) and `CSX3Player::SetStoredData` copies all of it (the original too: `[ebp+0x58]` is never written; its slot holds the target pointer an earlier callee left, so the stack-fill check cannot see it). No effect: `SetStoredData` also sets `m_60` to 0, and `AI_UpdateHitChance` then resets the drift to 0. The copied matrix (+0x18..+0x57) is stale in both, too |
| vptr reset of a destroyed Havok object | `SX2CharacterController::~SX2CharacterController`, `SX2Physics_DeleteCharacterController`, `SX2CharacterPhantom::~SX2CharacterPhantom`, `SX2Physics_RemoveRagdoll`, `AI_DeleteHeader` (B5_Lobby) | as the first row: the original's destructors store the base classes' vftables into the dying objects |
| stores into memory the same call frees | `SX2Actor::SetLTF` (priority sweep) | `~LTFCurve` sets `m_times`/`m_values` to NULL after deleting them and the curve array is freed right after (`LTFFile::Release`); clang drops those dead stores, the original keeps them (zeros in freed memory, stale pointers in the port's: only a use-after-free could tell) |

### Priority sweep on the current source (2026-11-03 evening)

A deeper look at the areas the owner notices, on a build of the current tree
(asin, SkAI_BlendFocus and hit-effect fixes, 112ab4d):
`~/tools/pon-port/agents/replay2` with 1,402 functions wrapped (every
PON_FUNC of Skeleton.cpp, Camera.cpp, FightAI.cpp, FlightFight.cpp,
WeaponStats.cpp, WeaponScript.cpp, ControllerSettings.cpp,
SX2CharacterController.cpp, MainScript.cpp, ScriptSetup.cpp, AIHeader.cpp,
SX2AI.cpp, SX2Actor.cpp, SX2AnimPlayerCallback.cpp, gameRimExeCamera.cpp,
gameRimExeAI.cpp, CharacterScripts.cpp, plus batch 1's re-checks; list in
`replay2/prio_funcs.txt`), two captures per function and stage (the first
call and the 30th after it, `PON_REPLAY_COUNT=2 PON_REPLAY_EVERY=29
PON_REPLAY_WINDOW=1.5`) in five stages: walking at gameplay start, walking up
the hall (run `p1`, script `replay2/runs/prio_capture.txt`), the fight's
start, the fight with RT held (lock-on button of the default scheme), and
other moves (run `p2`, `prio_fight.txt`). 2,549 captures of 434 functions:
**408 identical** (among them `SkAI_BuildPose`, `SkAI_UpdateSkeleton`,
`Mat4_ToEulerDegrees`, `Acos_0004AE43`, `SkAI_BlendFocus`,
`Ss_PlayHitEffects_0002CD9D` in 3 captures, the follow camera, the fight AI,
the controller path), 10 "real" (padding: `Actor_PrepareDraw`,
`Actors_PrepareFrame`, `Level_DrawSectors`; Init's lane w: `Actor_Create`,
`Actor_SpawnMarker`, the controller's creation, `RimAI_Spawn`; dead stores
into freed memory: `SX2Actor::SetLTF`), 2 rounding (`Acos_00023F1D`,
`Vec3_HeadingXDegrees`, last bit of a double), 12 host (the CRT's `rand` in
the fight AI and animation starts) and 2 not replayable, which turned out to
be replay artifacts, now fixed in the tool (below); replayed again, both
identical. **No new bug** in B1_Lobby_Dream. `CTargetLockCamera::Update` was
not reached there (RT is not the lock button; see the B5 runs below). Reports:
`~/tools/pon-port/agents/replay2/evidence/prio.txt`/`.json`.

**Aiming with guns (B5_Lobby).** B1_Lobby_Dream has no gun to pick up (two
exploration runs: the guards hold nothing, the level's actor lists hold no
pickup), so the aim path was captured in B5_Lobby, where Neo starts with
pistols, through the levels agent's Level Select tool
(`tools/port_level.py ... B5_Lobby --no-play --append aim_captureN.txt`, the same
replay2 build and settings). Lock-on needs LT (the default scheme's button 0
held: lock mode 2; RT is not the lock button) and, with a gun, the move flag
0x20 (`IsFlag98Set(0x20)` in `Script_UpdateLockMode`), which the first-level save
lacks: `poke 0x002EF594 *0x1AC u32 1` (the debug setting that unlocks every move)
before holding LT gives lock mode 3 and the target-lock camera. Runs (scripts in
`replay2/runs/`): `a1` standing, firing (X) and moving, 2,401 captures of 505
functions: 491 identical, the new bug 4 above (`Ss_Weapon_Shoot_0002AE3B`,
`WS_WeaponShot`, and through the shots `SX2Game_StepPostPhysics`,
`Actors_UpdateAll`), Havok destructors' vptr resets, padding; `a3` locked on
(LT, every move unlocked) and firing, 1,528 captures of 448 functions: 436
identical, **`CTargetLockCamera::Update` identical in 4 captures** (the asin fix
holds on the aim camera), the drift copy above; `a4`, the same after the
rebuild with bug 4 fixed, 1,518 captures of 442 functions: 432 identical,
`Ss_Weapon_Shoot_0002AE3B`, `WS_WeaponShot`, `SX2Game_StepPostPhysics` and
`CTargetLockCamera::Update` all identical, the rest explained (drift copy,
padding, two last-bit roundings). Reports: `replay2/evidence/aim.txt`, `aim3.txt`,
`aim4.txt` (and `.json`). The captures of these runs were deleted after
the replay (the reports keep the results).

**The original's `rand`.** LIBCMT's `_getptd` (0x001FE2B4) finds the thread data
through `fs:[0x28]` (the KTHREAD; no TLS: the static slot 0x0049FDCC); in the
replay both were zero, so `rand` read and wrote near address 0 and every function
that draws a random number differed ("host"). The replay now gives the original a
thread-data block (0x88 bytes in replay-only memory, `fs:[0x28]` a fake KTHREAD)
seeded with the port's own seed, which it finds in the capture as the word the
port's call advanced by LIBCMT's generator (a 16-byte heap block, port/host/crt's
thread data; `Capture.port_rand_seed`), and afterwards writes the original's
final seed there, so the comparison checks that both drew as often. Batch 2's
non-identical captures replayed again with it: no change except
`mgDisplayGame::UpdateEffects` (now only padding and a timing word).

Replay fixes found on the way (`SkAI_TakeHit`, `SX2Actor::Hurt`): their
`RimTrace("%s Health is now %f")` runs the original's printf, which reaches
float formatting through `_cfltcvt_tab` (0x002E820C); LIBCMT's
`_cfltcvt_init` (0x001F924E) fills it at start-up, the port never runs that,
so in the captured memory it pointed at `_fptrap` and the original replay
ended in R6002 "floating point not loaded" (`_amsg_exit`). The replay now
sets the six words for the run and puts the captured ones back before the
comparison (`CRT_INIT`). And the stub of `OutputDebugStringA` popped no
argument: `ret_bytes` stopped at the `int3` of `int 0x2d; int3; leave;
ret 4` (it now reads past an `int3` that follows `int 0x2d`).

## Later levels (2026-11-03 night)

Nothing past B1_Lobby_Dream had been compared, and the one gun capture in
B5_Lobby found bug 4. So: the replay in the other levels, reached with the
levels agent's Level Select tool. Build `~/tools/pon-port/agents/replay2` with
**every game and Havok function wrapped** (9,793: batch 1 + batch 2's lists,
`replay2/all_funcs.txt`); per level one run of `replay2/runs/capture_level.sh
LEVEL RUN` (`tools/port_level.py ... --no-play --append level_capture.txt`,
`PON_REPLAY_COUNT=1` with the hurt-message handler at 6, `PON_REPLAY_WINDOW=1.0`)
armed three times: at player control, in a fight (moving, X/Y, after waiting 8 s
for enemies) and locked on and firing (`poke 0x002EF594 *0x1AC u32 1` to unlock
every move, LT held, X). Then `port_replay.py RUN/cap -j 2 --summary --resume`,
triage, and the captures deleted (the reports stay in `replay2/evidence/`).

Status when the work stopped for the day: the build is ready (with the
shooting fix), and one level is captured, not yet replayed:

| Level | Run | Captures (functions) | Replayed |
|---|---|---|---|
| B4_Lafayette_Hotel | `replay2/runs/L_B4_Lafayette_Hotel` (control after 112 s; stages at 1,593 / 3,483 / 5,467 captures; no trap, no float mismatch) | 5,467 (2,070) | no |

5,467 captures are about 1-2 hours of replay with `-j 2`, too slow per level.
`replay2/runs/select.py RUN/cap OUT.txt KNOWN.json...` picks every capture of a
function no earlier replay found identical and only the last capture (the
firing stage) of the others; for B4: 283 functions never compared (579
captures) plus 1,787 known ones, 2,366 captures in
`replay2/runs/L_B4_Lafayette_Hotel.sel.txt`. `port_replay.py --from-list FILE`
replays such a list. `replay2/runs/tag.py RESULTS.json BUILD` lists the
non-identical functions and marks the known explanations (padding, vptr
reset, Init's lane w, timers, the aim drift copy) so that only the rest
(`!!`) needs reading.

### Next (later levels)

1. Replay B4: `port_replay.py --from-list replay2/runs/L_B4_Lafayette_Hotel.sel.txt
   --build ~/tools/pon-port/agents/replay2 -j 2 --quiet --summary --resume
   replay2/evidence/L_B4.jsonl --json replay2/evidence/L_B4.json`, then `tag.py`,
   triage the `!!` lines, delete the captures. (If src/ changed in between,
   rebuild replay2 first with `PON_REPLAY_FUNCS=@replay2/all_funcs.txt` and
   recapture: replay against the build the captures came from.)
2. Then one level at a time (`replay2/runs/capture_level.sh LEVEL L_LEVEL`,
   about 4-6 minutes; captures about 400 MB per level, delete after the replay),
   in this order: guns B5_Ascent_Rooftop, B3_Gunrunners; weapons and melee
   B3_Axe_Army, B3_Dojo; vehicles and special B5_Helicopter,
   B6_Subway_Showdown, B6_Train_Station; later chapters B7_Chinatown,
   B7_Club_Hel, B8_Restaurant_Bar; the final levels B12_5_Bane, B13_Mega_Smith.
   Pass the earlier levels' result JSONs to `select.py` as known too.
3. Levels where `level_capture.txt` does not fit (no enemies near the start,
   vehicles, scripted fights): check the stage screenshots (`armN.png`) and
   the `actors` lines, and adapt the waits or moves per level.
4. Fix the real bugs as before (validate.py VALIDATED with a test the old code
   fails, the i386 object compare), rebuild replay2, recapture the level and
   confirm.

## Later levels (2026-11-05)

Agent replay3. Build `~/tools/pon-port/agents/replay2`, all 9,793 functions wrapped: for
B4_Lafayette_Hotel to B3_Dojo the build of 2026-11-03 (nothing in `src/`, `config/`,
`port/libc` or `tools/port` had changed since, checked with `find -newer game.i386.bc`);
from B5_Helicopter on rebuilt at 18:01 with bug 5 fixed (and the tree of that time;
`PON_REPLAY_FUNCS=@replay2/all_funcs.txt tools/build_port.py --jobs 4`). Capture script
`replay2/runs/capture_level.sh`, from B5_Helicopter on `capture_level2.sh` (the same plus
`PON_MOVIE_SKIP=2`; captures start at player control, after the movies). Same selection
(`select.py`, every earlier result JSON as known: `replay2/runs/known.lst`, each
replayed level appended). Replays `-j 2 --max-mem 3072`, worker peak about 450 MB.
New helpers in `replay2/runs/`: `tag2.py` (like `tag.py`, but each difference group
is tagged, so a capture counts as explained only when all its groups are; reads
`.json` or a running `.jsonl`), `newnonid.py` (host / not-replayable functions no
earlier replay had in that class). Reports: `replay2/evidence/L_<level>.txt/.json/.jsonl`.
Captures deleted after each replay.

New explanations (not bugs):

| Kind | Functions | Why |
|---|---|---|
| uninitialised vertex fields copied | `SX2Game_UpdateViewport`, `Render_Frame` (`s_clipVerts` 0x002F3288) | `Clip_Quad` copies whole `ScreenVertex`es (0x54 bytes) from the caller's stack locals, of which only the position is set; the other fields (colour, u/v, screen position) are each build's stack garbage (the original's partly deterministic, so `INT`, partly `uninit`). Only the positions are used (the sector rectangle planes) |
| vptr reset with a base vftable that has no name | `hkIslandPairCollector::~hkIslandPairCollector` 0x001A83D0 | `mov [esi], 0x2B1E48` before returning, the same dead store as the other destructors |

| Level | Captures (functions) | Replayed | Identical | Result |
|---|---|---|---|---|
| B4_Lafayette_Hotel | 5,467 (2,070) | 2,366 selected (283 functions new) | 1,932 of 2,070 functions | nothing new: 55 "real" all explained (padding, vptr resets, timers, LTF stores into freed memory, the two above), 3 rounding (`Vec3_HeadingXDegrees`, `Atan2_00027528`, `NP3_ScalarToDb`), 44 host (D3D render state, `GetTickCount`), 36 not replayable (the render path, disk waits) |
| B3_Gunrunners | 6,083 (2,585) | 2,796 (451 new) | 2,412 of 2,585 | Havok collision differs: `hkWorld::collide` (and its callers `hkWorld::stepDeltaTime`, `SX2Physics::Step`) in stage 3, see "hkWorld::collide in B3_Gunrunners" below; the rest explained (vptr resets of the levitation and constraint objects destroyed when shot, the aim drift copy, `s_clipVerts`, NaN sign in `Mat4_FromDirectionTransposed`) |
| B5_Ascent_Rooftop | 6,936 (2,648) | 2,963 (306 new) | 2,497 of 2,648 | nothing new: 44 "real" explained (padding, vptr, timers), 6 rounding (`hkQuaternion::getAngle`, `hkMath_acos`, `Ms_Acosf_00023E24`, `Vec2::HeadingDegrees`, `SX2Game_StepPostPhysics`, `NP3_ScalarToDb`: last bits of x87 results), 59 host, 42 not replayable (render path); 7 functions (`SUString::Set`/`operator=`, `LouieLayerGroup::Start`/`Restart`, `LouieFile::Restart`, `CWeaponSelectorOverlay::SetAmmoText`) differed only through a replay artifact, fixed in the tool (below) and identical when replayed again |
| B3_Axe_Army | 6,531 (2,464) | 2,686 (190 new) | 2,301 of 2,464 | nothing new beyond the Havok cases: 57 "real" explained (padding, vptr, LTF and `SpaceWarp::~SpaceWarp` stores into memory being freed, NaN sign in `FightCom::RankFreeSlots`, `hkSimulationIsland_backstep` = the welder's uninitialised entries, see below), `SUString::Format` a replay artifact (now the `freed` class), 9 rounding (Louie events, `Mat4::YawDegrees`, `NP3_ScalarToDb`: x87 last bits), 64 host, 33 not replayable |
| B3_Dojo | 6,056 (2,122) | 2,297 (100 new) | 2,007 of 2,122 | nothing new: 37 "real" explained (padding, vptr, timers, `s_clipVerts`), 1 rounding, 42 host, 35 not replayable (the scripted Morpheus fight) |
| B5_Helicopter | 6,956 (2,460) | 2,676 (150 new) | 2,319 of 2,460 | first level on the rebuilt replay2 (with bug 5 fixed); nothing new: 49 "real" explained (padding, vptr, timers, `s_clipVerts`, LTF), 4 rounding (`Vec3_AngleDegrees`, `Vec2::HeadingDegreesUnit`, `Acos_00023F1D`, `NP3_ScalarToDb`), 51 host, 36 not replayable. Control from Level Select after 42 s (GamePointers flags 0x8100: the chain gun), stage 3 locked on with the turret |
| B6_Subway_Showdown | 6,350 (2,377) | 2,584 (124 new) | 2,249 of 2,377 | nothing new (the fight with Smith): 38 "real" explained (padding, vptr, timers, `s_clipVerts`), 54 host, 36 not replayable; `RimTrace` was not replayable through a tool bug (its variable-argument pointer NULL), fixed, identical |
| B6_Train_Station | 5,574 (2,255) | 2,475 (164 new) | 2,094 of 2,255 | nothing new: 77 "real" explained: vptr resets, padding, timers, `s_clipVerts`; Havok (`hkWorld::collide`, `stepDeltaTime`, `SX2Physics::Step`, `hkSimulationIsland_backstep`) only in one freed weld-array chunk with `uninit` groups (item 2 of the investigation); `SX3Critter::Cohesion` / `Separation` (the rats' flocking) differ in EAX only: the original leaves `GetParams`' result there and its callers read the result from their local (as the function's test notes); 1 rounding, 47 host, 36 not replayable |
| B7_Chinatown | 4,576 (1,989) | 2,134 (111 new) | 1,854 of 1,989 | nothing new: 51 "real" explained (padding, vptr, timers, `s_clipVerts`), 1 rounding, 48 host, 35 not replayable (no fight near the start, as port_levels_mid.md says) |
| B7_Club_Hel | 5,905 (2,341) | 2,516 (191 new) | 2,200 of 2,341 | nothing new: 64 "real" explained (padding, vptr, timers, `s_clipVerts`; `hkSimulationIsland_backstep` only in weld-array chunks, entries at a 0x80 stride with `uninit` groups: the welder's uninitialised entries), 41 host, 36 not replayable |
| B8_Restaurant_Bar | 6,126 (2,309) | 2,478 (114 new) | 2,162 of 2,309 | nothing new: 57 "real" explained (padding, vptr, timers, `s_clipVerts`), 1 rounding, 51 host, 38 not replayable |
| B12_5_Bane | 5,539 (2,085) | 2,315 (129 new) | 1,963 of 2,085 | nothing new: 36 "real" explained (padding, vptr, timers, `s_clipVerts`), 48 host, 38 not replayable (stage 2 fell into the Bane / Smiths cutscene; new among them the rain's draw path, `sgWeatherSystem::Draw`, `mgDisplayGame::DrawParticleVolumes`, `sgShader_ParticleVolume_Draw`: calls into objects the host's D3D created, as the other render paths) |
| B13_Mega_Smith | 5,087 (2,016) | 2,223 (133 new) | 1,902 of 2,016 | nothing new (the giant Smith fight): 34 "real" explained (padding, vptr, timers, `s_clipVerts`), 42 host, 38 not replayable |
| B3_Gunrunners again (rebuilt replay2, bug 5 fixed) | 6,216 (2,773) | 2,924 (164 new) | 2,604 of 2,773 | **`hkWorld::collide`, `hkWorld::stepDeltaTime`, `SX2Physics::Step`, `hkGskAgent::processCollision` identical** in all their captures (before the fix: different in the firing stage); `hkSimulationIsland_backstep` differs only in a freed weld-array chunk with `uninit` groups (item 2); the rest explained as before (78 "real", 3 rounding: `Vec3_HeadingXDegrees`, `Vec2::HeadingDegreesUnit`, `Acos_00023F1D`) |

More explanations: the NaN sign (`Mat4_FromDirectionTransposed` 0x00113B87 in the particle
draw path, a zero-length direction: x87's default NaN is 0xFFC00000, arm64's 0x7FC00000; both
builds compute NaN, only the sign bit differs).

**Replay tool fix** (`tools/port_replay.py`): a block that the call frees and then allocates
again. The port's allocator pushes a freed small block onto its class's free list and the
next allocation of that class pops it (port/host/memory.c), so a string's free-then-malloc
(`SUString::operator=`) gets the same block back; no heap header appears there, so the replay
did not find it among the port's new blocks and gave the original's `malloc` a bump-allocator
block: the string landed elsewhere ("allocations: 1 in the replay, 0 of them given the block
the port's call allocated"). The replay now keeps the blocks the original frees (port header
intact, 16-byte aligned, small class) per class and hands the most recent one back first
(`Replay._freed_push`, `_alloc`). The 5 B5_Ascent_Rooftop captures that showed it are identical
now (21 of 21 allocations paired).

**Level Select load stall seen once** (for the levels agents): a diagnosis run of
B3_Gunrunners (`replay2/runs/D_weld_stall`, replay2 build of 2026-11-03) stopped after the
Level Select pokes and A at 31.1 s: no `.lvl_3` file opened in 150 s, no log line at all (as
port_levels.md describes for B5_Ascent_Rooftop). The same level loaded in two other runs of
the same build, and B5_Ascent_Rooftop loaded in `L_B5_Ascent_Rooftop` (control after 139.6 s):
the stall is intermittent, not tied to a level.

**Second replay tool fix**: differences inside a block of the port's heap that is free when
the call returns (port/host/memory.c's `free_in` clears the magic and links the block through
its first word; usable size, block start and class stay in the header) are now their own
class, `freed`, counted with the benign ones (`Compare.free_at_exit`). Case: `SUString::Format`
(B3_Axe_Army) formats into a temporary 100-byte buffer it frees again; the port's buffer
came from its free list (no header appears: allocated and freed within the call), the
original's replay got a bump block, so the text "4:28" stood in a free port block only.

**Fourth replay tool fix**: a variadic function called without variable arguments (the port
passes a NULL buffer pointer, e.g. `RimTrace(fmt)`) made the replay read 64 bytes at address 0
(`UcError`, "not replayable"); it now pushes zeros.

**Preemption points (commit cdac692, 18:47)**: PonPort.cpp now puts a volatile load of guest
word 0x004AF000 and, when it is non-zero, a call to the host's `pon.Preempt` at every loop
back-edge. The replay is not affected by the loads (the word lies between the XBE and the
module data, outside the captured ranges, and the comparison looks at writes), but a
preemption inside a captured call would let other guest threads run (`interleaved=1`).
Build replay builds with `PON_NO_PREEMPT_POINTS=1` from now on. replay2 (built 18:01) has no
preemption points (`imports.tsv` has no `Preempt`), so every capture of this section is
unaffected.

**Third replay tool fix**: a run whose captures each differ from the last base in more than
128 pages (the diagnosis runs: thousands of small captures over minutes of play) chains
thousands of bases (`D_pen`: 2,273); `load_base` loaded a base's parent recursively and hit
Python's recursion limit. It now walks the chain to the nearest cached base and loads it from
there upwards, keeping only the last three (`_base_parent`).

**Note**: `~/tools/pon-port/agents/replay` (the 2026-11-03 build with the evidence files
`b1.json`, `b2full.json`, `sweep.json`, `fight4.json`) was gone by 19:15 (removed to free disk,
not by this agent); the selections from then on use the remaining result files
(`replay2/runs/known.lst`). The numbers recorded above for those runs stand.

**Environment (for the coordinator)**: with the disk at 96 % (8-9 GB free) macOS evicts
iCloud Desktop files: at 18:00 566 files of `src/`, 253 of `docs/`, 74 of `tools/` and 837 of
`build/obj` were `dataless` (`ls -lO`), and reading one blocks until iCloud has fetched it
(a `grep` of a just-written source hung for minutes; `validate.py` of six functions took
40 minutes, most of it in `read` of build/obj files). Every agent's build reads `src/`.
Freeing disk space (or keeping the tree out of iCloud) avoids it.

### hkWorld::collide in B3_Gunrunners (investigation)

`hkWorld::collide` 0x001AA3B0 differed in the firing stage (and with it `stepDeltaTime`,
`SX2Physics::Step`). Its first-call captures of every callee were identical, so the later
calls inside one collide had to be compared. Method (scripts in the scratchpad, see below):
diagnosis runs of B3_Gunrunners with only a few functions captured, every call
(`replay2/runs/diag_level.sh LEVEL RUN "0,0xADDR:N,..."`: PON_REPLAY_COUNT default 0, a
per-function count per stage), then a **bisection inside one outer capture**: the original's
`hkWorld::collide` runs in Unicorn and, at each entry of a function that has nested captures,
the original's memory is compared with the port's memory at that call (the nested capture's
pre-state, stacks excluded). The first nested call whose entry already differs brackets the
divergence; a write watch on the first differing word then names the original's instruction.

Runs: `D_gsk` (GSK functions; 40 of 120 collide captures differ), `D_weld` (welder, array,
pool functions; 35 of 120), `D_gcp` (every `hkGskAgent::getClosestPoint`; 89 of 180), `D_proc`
(GSK `processCollision`, `processPoints`, `addPoint`, backstep). Results so far:

1. Every nested GSK call (`hkGskAgent::getClosestPoint`, `hkGsk::getClosestFeature`,
   `hkGsk::getPenetration`; 102 calls in `D_gsk` 3489) replays identically on its own, and the
   memory at each entry matches the original's until the convex welder grows its entry array.
2. **Uninitialised welder entries (original Havok code, both builds).** `hkConvexWeldArrayW::expandOne`
   0x001889C0 appends a copy of a local entry of which only `m_hasPoint`/`m_weldable` are set
   (original: `mov byte [esp+0x8c/0x8d], 0`, then `operator=` copies all 0x80 bytes). For a child
   without a closest point the welder (0x00188E30) fills nothing else, then reads that entry's
   `m_distance` twice: as the starting `best` of its sort by depth and as `minDistance - offset`
   for `hkGskManifold_processPoints` (which keeps a cached point only while `dist > minDistance`).
   In the original these are stack leftovers (traced: -17.8, 4.73, 43.8, 643.9, 0 ...), in the
   port other leftovers, so the scratch copies of the array differ (`D_weld`: all differences of
   35 collides are in the freed array chunks, 0x8270A980 and 0x82728xxx) and, through
   `processPoints`, stale manifold points may be kept by one build and dropped by the other.
   Not a reconstruction bug; nothing the port can match.
3. In `D_gcp` 132 the first divergence came before any welder call: the island's first agent
   (a plain `hkGskAgent`, 0x827770E0, one cached point) got `getClosestFeature` = 0 and a point
   at -0.167 in the original (so the backstep count went 1 -> 2 and
   `hkSimulationIsland_backstep` ran), while the port ended with no point (count 0). `D_proc`
   (every `hkGskAgent::processCollision`) then gave single calls that differ on their own: 2 of
   709 (`D_proc`), 29 of 1,115 (`D_pen`), always the original finding a contact the port drops.
   Inside them the nested `hkGsk::getClosestFeature` capture replayed identically (both return
   3), yet the original inside `processCollision` returned 0 after running the penetration
   query: the memory outside the stacks matched at that call (bisection), so the difference was
   in the hkGsk object on the stack. That is **bug 5** below.

5. **hkGskAgent: the GJK solver's `m_skipPenetration` never set (bug, both builds).** The six
   callers of `hkGsk::getClosestFeature` 0x001A3080 store the flag at `hkGsk+0x0C` right before
   the call: 1 in the overlap queries `hkGskAgent::getPenetrations` 0x00191EB0 and
   `staticGetPenetrations` 0x00191FC0 (`mov byte [esp+0x90], 1` at 0x00191F32 / 0x00192060),
   0 in `getClosestPoint` 0x001920D0, `staticGetClosestPoints` 0x00192370, `processCollision`
   0x00192600 and `getClosestPoints` 0x00192990 (0x001921FD, 0x00192427, 0x00192755,
   0x00192AE2). The reconstruction declared the object as 0x170 opaque bytes and never set the
   flag (hkGsk.cpp even said "never set by the callers (stack contents)"), so it was stack
   garbage: when non-zero in the closest-point and collision queries, shapes whose cores touch
   returned 3 at once instead of running the penetration query, and `processCollision` emptied
   the manifold: a penetrating pair (a box pushed into another, debris on a crate) lost its
   contact points for that step, which the original keeps (backstepping included); with 0 in the
   overlap queries they ran the full penetration query. The validation could not see it: the
   harness's stack is zero-filled and the overlap tests stubbed `getClosestFeature` without
   looking at the object. Fix (`src/havok/hkcollide/agent/hkGskAgent.cpp`): the field named in
   the local `hkGsk` (`m_00[0x0C]`, `m_skipPenetration`, `m_0D[...]`, `PON_SIZE` 0x170) and set in
   each caller before the call; the comment in hkGsk.cpp corrected. Test: each of the six gains
   `deref=0x001A3080:ecx@0xC:1 stackfill=0xA7` (the byte compared at the call; `stackfill`, new
   in the harness, starts the stack filled with 0xA7 instead of zeros, see below). The old code
   FAILS all six (`validate.py --no-record`: 0x00191EB0, 0x00191FC0, 0x001920D0, 0x00192370,
   0x00192600, 0x00192990 FAILED, cov 100 %); the fix is VALIDATED (`validate.py -j 2` of the six:
   all VALIDATED, cov 100 %, recorded; the whole game 8,491 / 8,491 VALIDATED). i386 objects: in
   hkGskAgent.obj exactly these six functions changed (one store each, 12 functions compared);
   hkGsk.obj identical apart from the COFF timestamp.

   **Confirmed in the port**: replay2 rebuilt with the fix (all 9,793 wrappers), a diagnosis run
   of B3_Gunrunners capturing every `hkGskAgent::processCollision` and 60 `hkWorld::collide`
   per stage (`D_fix`): **1,718 of 1,718 `processCollision` calls identical** to the original
   (before the fix 29 of 1,115 and 2 of 709 differed). `hkWorld::collide`: 103 of 180
   identical; the other 77 differ almost only in the freed weld-array chunks (pages 0x8270A,
   0x8272E-0x82731) plus a few words of contact data, as item 2 explains (the welder's
   uninitialised entries). Evidence: `replay2/evidence/D_fix/`.

**Harness option** (`tools/emu/differential.py`, documented in `tools/validate.py`):
`stackfill=0xNN` fills the stack below the entry with that byte in both builds before each
seed (default: zeros, as before). Opt-in; only the six tests above use it.

### Files changed (replay3, 2026-11-05)

| File | Why |
|---|---|
| `src/havok/hkcollide/agent/hkGskAgent.cpp` | bug 5: `hkGsk::m_skipPenetration` set by the six callers; tests gain the `deref`/`stackfill` check |
| `src/havok/hkcollide/hkGsk.cpp` | comment on `m_skipPenetration` corrected (object unchanged) |
| `tools/emu/differential.py`, `tools/validate.py` | opt-in `stackfill=` test key |
| `tools/port_replay.py` | freed-block reuse, `freed` class, iterative base chains, NULL varargs |
| `docs/findings/port_replay.md` | this section |

Own files outside the tree: `replay2/runs/{tag2.py,newnonid.py,diag_level.sh,capture_level2.sh,replay_queue.sh,known.lst}`,
reports in `replay2/evidence/` (`L_<level>.txt/.json/.jsonl/.tag.txt`, `D_*` diagnosis results).
The bisection / tracing scripts used for the Havok investigation (`bisect.py`, `watchw.py`,
`trace.py`, `agent.py`, `gskpc.py`, `backstep.py`, `garbage.py`) are in the session scratchpad
(`.../scratchpad/r3/`, lost at reboot); the method is described above.

### Next (after 2026-11-05)

1. Not yet replayed: B2_*, B3_KungFu_Compound / Bamboo_Forest / Japanese_winter,
   B4_Sewer_Underground, B6_Urban_Sprawl, B6_5_Hotel_Hallway, the other B7/B8 levels, B9-B11,
   B12_Television_Superstore / Old_Church / Senate_Floor, B13_Crater / Street / Canyon /
   Building_Interior / Sky. Same recipe (`capture_level2.sh`, `replay_queue.sh`); rebuild the
   replay build first (with `PON_NO_PREEMPT_POINTS=1`) since src/ has moved on.
2. Bug 5's class (a local the original sets right before a call and the reconstruction leaves
   uninitialised) is invisible to the zero-filled harness. A sweep: re-validate with
   `stackfill=0xA7` added to every test (`validate.py --no-record`; both builds then read the
   same 0xA7 garbage wherever both leave a local unset, so only such one-sided omissions should
   fail), starting with Havok, and look at the failures.
3. The convex welder's uninitialised entries (item 2) stay a source of port-vs-original
   differences in contact handling on triangle meshes; nothing to fix unless the owner sees
   physics differences there.

## Limits

- `inalloca` arguments (non-trivially-copyable structs by value) are not
  supported (the replay says so); none seen.
- The uninitialised-data check (second run with the stack filled with 0xA7)
  finds values that come from the stack's contents at entry. A value the
  original leaves on its own stack in an earlier callee (an EH state word, say)
  and then reads uninitialised is deterministic in the original and shows as
  `INT` (the Init case below).
- Unicorn computes `rsqrtss`/`rcpss` exactly (QEMU), like the port, not with
  the 12-bit estimate of the Xbox CPU: the replay compares the port with the
  original code, not with the hardware's approximations.
- Memory outside the ranges in use at entry reads as zero in the replay; the
  port may have stale data there (freed heap). Reported as "memory outside the
  capture touched".
- Stubbed host functions return 0: a function whose result depends on one
  (time, files, D3D state) is listed in "stubbed calls" and may differ.
- A capture costs host memory for the base (about 45 MB) and stalls the game
  for 0.8 s once, then 5-15 ms per capture; nested captures (a wrapped function
  inside another) work, up to 32 at a time.
- Captures only cover calls that do not return through a trap; a capture
  whose call never returned (the game quit inside it) is skipped by the replay.
