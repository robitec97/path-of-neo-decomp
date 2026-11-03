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
$PY -I tools/port_replay.py RUN/cap [-j 4] [--quiet] [--calls] [--top 30] [--tol 1e-5] [--json out.json]
```

Sweeps: `PON_REPLAY_FUNCS=@FILE` takes a list of addresses (one or more per line,
`#` comments); 1,684 wrappers build in about 1.5 minutes (`--from c`). With
`PON_REPLAY_COUNT=1` every wrapped function is captured at its first call after
arming; `port_replay.py -j 4 --quiet` then prints only the captures that differ
and a summary line.

Run-time settings (all in the header of `port/host/replay.c`):

| Variable | Meaning |
|---|---|
| `PON_REPLAY_DIR` | where captures go; nothing is captured without it |
| `PON_REPLAY_SKIP`, `PON_REPLAY_COUNT`, `PON_REPLAY_EVERY` | calls to let pass, captures per function, then every E-th call; per-function values after the default: `"2,0x000B65AB:8"` |
| `PON_REPLAY_ARM=FILE` | count calls only once FILE exists (the input script's `shot FILE` makes it) |
| `PON_REPLAY_FUNCS` (build) | addresses, comma-separated, or `@FILE` |
| `PON_REPLAY_MATCH` | `"[ADDR:]I EXPR; ..."`: argument I must equal the u32 at EXPR (`watchmem` syntax: `0x002EEC54 *0x144 *0x468` is the word at player actor + 0x468, the player's character controller); `ADDR:` limits a condition to one function, e.g. `0x000B65AB:0 0x002D0668` (the AI message handler, hurt messages only) |

`--calls` lists the reconstructed functions the original run went through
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

**Replay** (`tools/port_replay.py`): Unicorn x86-32 maps every range in use and
writes the captured pages; the calling convention comes from the i386 front
end's IR (`llvm-extract` of `game.i386.bc`: `x86_thiscallcc`, `x86_stdcallcc`,
`x86_fastcallcc` with `inreg`, cdecl; `config/custom_conventions*` for /GL
register conventions); arguments go to ECX/EDX/the stack (f32 as 4 bytes,
f64/i64 as 8; a `byval` struct is copied onto the stack from the port's pointer
argument, its size from the IR type), the return address is a sentinel page,
the stack is fresh (0x7E000000). FPU control word 0x027F (53-bit precision, the CRT's setting),
MXCSR 0x1F80. The original code runs at its original address with all its real
callees (game code, Havok, CRT maths). Library functions the port replaces by
host functions (`report.txt`'s imports: XAPI, D3D, DSOUND, XGRAPHICS, XPP, CRI,
CRT files) are stubbed (return 0, `ret N` popped) and listed in the report;
the CRT heap (`malloc`, `_nh_malloc`, `free`, `realloc`, `_aligned_malloc`,
`_aligned_offset_malloc`, `_aligned_free`) is emulated: an allocation gets the
block the port's own call allocated (a heap header that appeared during the
call, smallest usable size that fits), so both builds hold the same pointers,
else a bump allocator at 0x74000000; heap headers the call changed (the port's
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
`port_replay.py ~/tools/pon-port/agents/replay/runs/fight/cap --build ~/tools/pon-port/agents/replay -j 4`.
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
