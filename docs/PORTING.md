# Porting: the reconstruction on other platforms

The second goal after the reconstruction (100% validated) and the boot test
(the rebuilt game plays in xemu, [BOOT_TEST.md](BOOT_TEST.md)): run the game
natively on other platforms.

## Decisions

| Question | Answer |
|---|---|
| First target | **macOS on Apple silicon** (the owner's M4 Mac), native. The same code then builds for Windows x64 and Linux. (2026-10-27; the 2026-10-22 plan was 32-bit Windows first.) |
| Test machine | the Mac. There is no Windows PC for now. |
| How | a **32-bit game core** (the reconstruction compiled to WebAssembly, translated to C by `wasm2c`, compiled natively) inside a native 64-bit app (the platform layer). Reasons below. |
| Licences of borrowed code | personal use only, nothing is distributed: GPL/AGPL code may be used as well as CC0/MIT. Keep each borrowed file's licence and origin in `third_party/` (or the file header) anyway. The repo stays private. |
| Path of Neo PC version (2005) | not owned yet; the owner may get a copy. Optional reference (keyboard/mouse, settings, Shiny's own PC shaders). |
| Audio issue in the xemu boot test | dropped (2026-11-01): the owner thinks it was the emulator, not the game |
| Controller | an Xbox controller on the Mac through SDL3's gamepad API (2026-11-01) |

## Status (end of 2026-11-05)

**Every level plays on the Mac and hands over to the next one** (B1 to B13_Mega_Smith and the
credits; Level Select and the levels' own ends, chapter-end save, upgrade screen, Continue Game).
The owner's copy: `~/Applications/Path of Neo.app` and `~/tools/pon-port/play/` (built from a clean
git worktree, `~/tools/pon-port/agents/play-tree`, outside iCloud; the 2026-11-03 build kept as
`PathOfNeo.2026-11-03-2053`).

Fixed today:
- Level switches froze (main thread spinning on the loading screen's lock while holding the guest
  lock): `SX3ResourceLock` sleeps under PON_PORT (lv-b5), and **guest-thread preemption** for the
  whole class (loop back-edges, watchdog; "Guest memory and threads").
- B13_Street after Bane (black screen, white Smiths, trap at unload): the port linked clang's empty
  inline `hkShapePhantomCinfo` constructor instead of the original's 0x001AD310, the warp phantoms'
  info kept stack garbage and its destructor freed it, corrupting SXAlloc heap 0 (lv-late). General
  fix in the bind stage: a name the i386 link binds to an address with a reconstructed function is
  bound to that function (19 names; callers inside the target keep the inline body). Verified 4 of 4
  on the slowed repro.
- Havok: hkGsk +0x0C left uninitialised by the six hkGskAgent callers (replay3; re-VALIDATED).
- Soak: ~3.5 h measured play, 36 loads, 6 save cycles: no leak, no slowdown.
- Test aids: `PON_MOVIE_SKIP=N`, script `finish`/`nextlevel`/`loadlevel`/`rimscan`/`actors -1`,
  `port_level.py --finish(-chain)`, `PON_SOAK_STATS`, `tools/port_soak.py`, the app's Finder icon.

Findings: docs/findings/port_levels_{b5,mid,late}.md, port_soak.md, port_replay.md ("Later levels
(2026-11-05)"). Running at the end of the day: the stackfill sweep (every test with the stack filled,
docs/findings/port_stackfill.md).

Open / next:
1. stackfill results: fix and re-validate what it finds, then rebuild the owner's copy.
2. Owner feedback from real play (B7/B8 mission screens: if a finished mission is offered again,
   watch 0x002F3064 / 0x002F3068; B9_Movie_Theatre projector and B12_TV_Superstore start look as
   believed on the Xbox, not compared in xemu).
3. Replay of the levels not yet covered (build replay builds with `PON_NO_PREEMPT_POINTS=1`).
4. The project folder is on iCloud and the disk is 96% full: macOS evicts ~2,500 project files every
   few minutes. Build from the worktree in ~/tools, or set "Keep Downloaded" on the folder.

## Status (end of 2026-11-03)

**The owner played the Mac build** with keyboard and a real Xbox Series X
controller ("graphic super smooth", combat works), through B1_Lobby_Dream into
B2_Rat_Maze; their save is now in B2. They reported Neo's head bending while
walking and a wrong camera when aiming at an enemy with a weapon (both from
the asin/acos bug below, fixed in the owner's copy, not yet re-tried by them)
and thought the right stick did not move the camera: it does (scripted test in
B1, the follow camera orbits); B2's office part uses fixed overhead cameras.

**15:25 kernel panic** (WindowServer watchdog): `port_replay.py -j 4` workers
at 10-12 GB each exhausted memory and swap. Fixed in the replay (workers
0.4-0.6 GB, `--max-mem` guard); rules: one game instance per agent, build with
`--jobs 4` when agents run in parallel, notes in docs/findings (a reboot wipes
/tmp), check `memory_pressure` before heavy runs.

Fixed today evening (all re-validated by the coordinator where the i386 build
changed; port-only fixes under `#ifdef PON_PORT`, i386 objects identical apart
from the COFF timestamp):
- Reconstruction bugs found by the differential replay (the Xbox rebuild had
  them too): CRT 0x001FA764 is asin, not acos (`Acos_0004AE43` ->
  skeleton poses; `CTargetLockCamera::Update`); `SkAI_BlendFocus` 0x0006E8F0
  measured from the matrix translation; `Ss_PlayHitEffects_0002CD9D` effects at
  the hit; `Ss_Weapon_Shoot_0002AE3B` bullets from the muzzle toward the target
  (184cb18, 015ff1b).
- Port: the actors' message handler 0x000B65AB through three more f32 pointer
  types (112ab4d); breakable objects' slot 8 (0x000FA16F / 0x0010D220) called
  with a float where the definition takes its bits as s32 (`Level_DamageObjects`,
  `RimBg_PhysicsImpulse`).
- Second validation batch 2 complete (docs/findings/port_replay.md); a sweep of
  skeleton, cameras, fight AI, weapons and the controller in B1 found nothing new.

**Levels** (docs/findings/port_levels.md): `unlockall` / `PON_UNLOCK_ALL=1`,
`tools/port_level.py LEVEL` (any level, also those without a Level Select cell).
13 of 15 levels tried reach control and play at 30 fps with no trap: B1, the
three B2, the six B3, B4_Lafayette_Hotel, B4_Sewer_Underground, B5_Lobby.
Open: **B5_Ascent_Rooftop does not load** (one run: nothing after the front end
is freed), **B5_Helicopter** control never detected in 220 s (not hung).
B6-B13 and Credits not run yet.

Test tooling: `tools/port_run.py --saves-from ~/tools/pon-port/fixtures/saves_b1/U`
(fixed first-level save; the owner's own save moves on), `PON_SCRIPT_ONLY=1`
(the script is port 0's only input: the owner's pad reaches every instance),
script commands `poke`, `unlockall`, `untilcontrol`, `ontimeout`.
`tools/port_regress.py` uses the fixed save.

Next (when the owner says continue):
1. B5_Ascent_Rooftop load stall and B5_Helicopter control (port_levels.md "Next").
2. The remaining levels B6-B13 and Credits (`runs/batch.sh` list in port_levels.md).
3. Replay in the later levels: B4_Lafayette_Hotel is captured (replay2 build),
   then guns/melee/vehicles/later chapters (port_replay.md "Next (later levels)").
4. A host switch to fast-forward level movies (each costs ~1.5 min per test run).
5. Owner feedback on the head and aim camera in the new build.

## Status (2026-11-03, midday)

**Neo walks, runs and fights.** Scripted runs (below) reach player control
in `B1_Lobby_Dream`: the stick moves him in every direction, walls stop him,
the guards' cutscene triggers and the fight works (closest approach to a guard
in 20 s of fighting: 70 units, no interpenetration). The owner's copy in
`~/tools/pon-port/play/` has this build (yesterday's kept as
`PathOfNeo.2026-11-02`).

Root causes (x86 behaviour the port had lost; all fixed in
`tools/port/PonPort.cpp` for every function, not per call site):
- **Struct results returned in EAX.** MSVC returns the hidden result pointer
  of a function returning a structure by value (`sret`) in EAX, and game code
  uses it: `SX2CharacterController::Move`/`Init` call `GameToHavokMatrix`
  through `Mat4* GameMatrixToHavok(Mat4* result, const Mat4*)`;
  `hkGskAgent::getClosestPoint` and `getEarlyOut` return `hkBool` by value and
  callers read it through the pointer; `AIHeader::Backward/Left`, the navmesh
  projections, `Vec3_Lerp`, `Quat::Rotate` and 40 more. The port's call adapter
  gave such callers NULL, so the character controller read its target matrix
  from guest address 0 (Neo pulled toward the origin, collision results lost).
  `sretReturns()` makes every defined `sret` function return its pointer and
  every indirect `sret` call expect it.
- **ECX ignored by non-thiscall callees.** A direct call declared `thiscall`
  to a function that is not (x86: `this` in ECX, ignored; the arguments on the
  stack) shifted every argument by one in the port (`WsActor::Hit` ->
  `Script_HurtActor`, the melee and bullet hits). `adaptCalls()` now drops the
  ECX argument (or supplies `this = 0` the other way round), from the
  conventions recorded before they are erased (39 sites, 2 that mattered).
- Four reconstructed functions now return what the original leaves in EAX and
  callers use (`Vec3_ClampToSphere`, `Level_ClampToTrigger` and
  `mgPositioned::GetPosition` return `out`, `CAudioManWave::setIsLooping`
  TRUE): re-VALIDATED with `ret=` checks; the i386 objects of these four
  changed accordingly.
- Yesterday's three float-type fixes stay (they are needed too).

**Unattended test runs**: `PON_INPUT_SCRIPT` drives controller port 0 from a
script (`port/host/input/script.c`: wait, until LOGTEXT, untilmem/pressuntil on
memory conditions, press/hold/release, watch/watchmem, actors, shot, quit),
`PON_DATA` gives a private data folder, `tools/port_run.py` runs a script with
a time limit (only its own process) and copies the owner's saves with
`--saves`; `tools/port_scripts/to_gameplay.txt` goes from boot through LOAD
GAME and the intro to player control in about 170 s.

## Status (end of 2026-11-02)

**Plays natively on the Mac** (`~/tools/pon-port/build/PathOfNeo.app`, or
`PathOfNeo`; disc image `~/tools/pon-xbox/pon.iso` or `PON_ISO`; the owner's
copy for playing is `~/tools/pon-port/play/`): intro movies with sound,
menus, NEW GAME and LOAD, the first level `B1_Lobby_Dream` (rendering,
animation, sound, NPCs, Neo attacks), autosave and save games under
`~/Library/Application Support/PathOfNeo/U/`. The owner played it with the
keyboard on 2026-11-02 (several sessions of 3-4 minutes, no trap, no stub
left: `stubbed.txt` and `table_missing.txt` are empty).

**Open: Neo cannot walk and passes through NPCs** (owner's screenshot: Neo
inside a guard). Attacks work. Found and fixed so far (all under
`PON_PORT`, the i386 build is unchanged), **not yet tried by the owner**:
the port's indirect calls must use the definition's exact type, because
arm64 reads a float result from the wrong register when the caller expects
a double (x86 returned both in ST0) and passes integers and floats in
different registers:
- the broad phase's cast collector slot (hk3AxisSweep.h: f32, not x87): every
  ray cast "hit" at a fraction near 0;
- the actor message handler at AI+0x5F0 (0x000B65AB returns x87;
  `ControllerSettings.cpp` and `AIHeader.h` declared f32): message 0x26 is
  read for the player's input;
- `XBRender_Forward434` -> `Viewport_Create` (two integer arguments).
The host now logs every mismatched indirect call with both signatures
(`c/game_functypes.c`, generated) and a backtrace when floats are involved
(`[FLOAT MISMATCH ...]` in the log): run, play into the level, grep the log,
fix each one the same way. If Neo still cannot walk after that, compare the
character controller's Havok queries (ray casts, linear casts, closest
points) per frame between the port and xemu running the original.

| Module | State |
|---|---|
| Build pipeline, host runtime, input, app bundle | coordinator; done |
| libc (`port/libc`, zlib 1.1.4) | done; 6,799/6,799 checks against the XBE's LIBCMT (`port/libc/tests`) |
| Files, saves, system queries (`port/host/files`) | done; save games work |
| Direct3D 8 + XGRAPHICS on GL 4.1 (`port/host/d3d`) | done for menus, attract scene and the first level; see docs/findings/port_d3d.md "Not done" |
| Shaders (`port/host/d3d/shaders`) | done; all 93 disc shaders translate and match CPU models |
| DirectSound, CRI movies (`port/host/dsound`, `movie`) | done; tests 18/18, 46/46 |
| Static initializers, data-referenced generated functions | done (704 re-validated) |
| Havok, all ranges | reconstructed; every function the port reaches exists. Re-validated by the coordinator on 2026-11-02: part 1 0x182000-0x193FFF (328, incl. the 0x00188E30 test fix), phantoms and unary action (73), motions/deactivators/contact constraint/solver step (96), keyframe/inertia/convex sweep shape (35+22 welder file), solver/key check/Jacobian builders (13), constraints/rigid body/cinfo (77), simulation island/entity callbacks/contact managers (68), 3-axis sweep (42), geometry utility (50), box-box/GSK/penetration/AABB/collectors/reflection (103 incl. neighbours); thunks 0x001A7850/0x001A7860/0x001AD450/0x001B10E0 and 0x001A7750 written out |
| Havok `hkWorld.cpp` | the 8 functions that failed the coordinator's re-validation are VALIDATED (hk-world agent): one real bug (0x001A9AC0 queued no merge for a constraint whose second body is fixed; harmless at run time), seven test problems (docs/findings/hkWorld.md). A recorded run of the whole file (123 addresses) and mutation checks are still to do |

Next items (2026-11-02; items 1, 2 and 4 done on 2026-11-03, see above):
1. Owner test of the three float fixes (build in `~/tools/pon-port/build`).
2. The remaining `[FLOAT MISMATCH]` lines of a run into the first level.
3. One recorded validation run of all of hkWorld.cpp (123 addresses).
4. `SX2CharacterController` / character proxy: if Neo still cannot walk,
   the per-frame comparison with xemu described above.

Corrected boundaries: 0x1D2000-0x1F9113 is CRI Sofdec, not Havok
(docs/findings/havok3_scope.md); CRI starts at **0x001BF700**; the block
0x204500-0x218D1F holds zlib, a CRT tail, CRI, Havok (0x206430-0x20F7FF) and
exception-unwind funclets. Static reachability misses functions reached only
through data (singleton lists, vftables): the port's trap log names them
(`indirect call to 0x... : no function there`).

Notes for later:
- iCloud: with ~10 GB free, macOS evicts project files continually (up to
  2,600 at a time on 2026-11-02); builds and validations then stall or fail
  with `TimeoutError` reading `function_db.csv`. Restore with
  `find . -flags +dataless -type f -not -name '*.iso' -print0 | xargs -0 -P 32 -n 4 cat >/dev/null`
  before long runs. Owner's fix: free space or turn off "Optimize Mac Storage".
- Port-only type fixes for indirect calls: keep the i386 declaration in the
  `#else` branch, so the validated objects stay byte-identical.
- The vertical-blank callback (`0x001613BD`, one increment) runs on its own
  60 Hz host thread without the guest lock, like the Xbox interrupt:
  SwapBackBuffer spins on its counter while holding the lock.
- Harness limits met by the agents: ECX compared only for callees known as
  thiscall (`config/callee_conventions.d` fixes it); `deref=` follows one
  pointer only; `out=` always writes 4 bytes.
- Precision: the port computes `rsqrtss` exactly (a few Havok results can
  differ in the last bits) and maths functions through the Mac's libm.
- Done 2026-11-03: data sizes fixed (`0x002D07AC` a 0x1C-byte std::string in
  ControllerSettings.cpp, `g_sgParticleBatch[104]`, `g_sgParticleElements`
  6004; code unchanged, 36 functions re-validated); platform_surface.py
  classifies 0x1BF700-0x1F9113 and 0x2103B0-0x211E2F as CRI ("What the port
  must replace" updated).

## Why a 32-bit game core

The reconstruction is behaviourally equivalent code, validated function by
function, and it assumes 32-bit pointers throughout (counted 2026-10-27):

| Assumption in `src/` | Count |
|---|---|
| raw field offsets (`SK_FIELD(type, p, 0x5E0)` and similar) | ~3,060 |
| other `p + 0x..` offset arithmetic | ~2,120 |
| pointer/`u32` casts | ~330 |
| `PON_SIZE` / `PON_OFFSET` layout checks (Xbox layouts) | 890 / 1,948 |
| allocations with a constant size | ~55 |

Plain 64-bit code would change every structure that holds a pointer, so each
of these sites would have to be retyped by hand, and data from disc needs
32-bit pointers anyway. The approach OpenCE and Chupathingy use for Halo (32-bit
x86 code, mapped low in the address space) is not available on arm64 macOS,
which reserves the low 4 GB of every process. x86 code under Rosetta or Wine is
not native, is hard to debug, and depends on Rosetta, which Apple has said it
will cut back after macOS 27.

WebAssembly is a 32-bit target with 4-byte pointers, and `wasm2c` turns a
module into portable C that clang compiles to native code (Firefox ships
libraries built this way). Guest addresses are offsets into one memory
block, so the game keeps its Xbox layouts, original addresses included, inside
a normal 64-bit process.

### How the core is built (implemented 2026-11-01)

`tools/build_port.py` (outputs in `$PON_PORT_BUILD`, default
`~/tools/pon-port/build`, outside iCloud):

1. **Front end: clang for `i386-pc-windows-msvc`**, as the validated build
   (`tools/build.py` flags), plus `-DPON_PORT -mlong-double-64
   -fno-delete-null-pointer-checks -fwrapv -fno-strict-aliasing`, emitting
   LLVM bitcode. The plan of 2026-10-27 compiled for wasm32 directly; clang
   only offers the Itanium C++ ABI there, which gives a virtual destructor two
   vtable slots (MSVC: one) and so would mis-dispatch virtual calls in the
   177 classes with virtual destructors. Keeping the MSVC front end keeps the
   validated ABI exactly (vtable slots, mangled names, layouts, bit-fields).
2. `llvm-link` of all 244 TUs; **`tools/port/PonPort.cpp`** (an LLVM pass
   plugin) lists every global with the COFF name the i386 back end would give
   it (LLVM's `Mangler`), `build_port.py` binds each through
   `tools/emu/symbols.py` like `link_xbe.py` does, and the pass applies it:
   - original data (`PON_DATA`, `PON_REF`'d globals, RTTI vftables): every use
     becomes the constant original address, the definition is dropped (the
     loaded XBE has the bytes);
   - reconstructed functions: direct calls stay direct, every other use
     becomes the original address, and the function is exported as
     `pon_XXXXXXXX`; clang's own copies of compiler-generated functions with a
     known original address (deleting destructors, inline functions) too;
   - declarations of a reconstructed function under another name or type
     call the definition; **calls whose type differs from the callee's**
     (x86 tolerated them: stack arguments, result in EAX) are adapted to the
     callee's type (extra arguments dropped, missing ones zero, int/float bits
     reinterpreted, unused results dropped): 1,950 sites, `adapted_calls.tsv`;
   - library functions become wasm imports `pon.NAME` (or port/libc);
   - then x86-only constructs go: calling conventions, `inreg`/`inalloca`,
     empty inline-asm barriers (identities), `call __ftol2` (fptosi), SSE
     intrinsics (`pon_x86_*` in port/libc), COFF sections; wasm32 triple and
     data layout. The original `llvm.global_ctors` are dropped: the original
     initializer table runs instead.
3. `clang --target=wasm32 -O2` (no SIMD; non-trapping float-to-int), then
   `wasm-ld` without PIC: `--import-memory` (4 GB), module data at
   `0x00500000`, the main shadow stack after it (`--no-stack-first`), the
   module's own table slots from `0x00400000`. A post-link step adds one
   element segment per function at its **original address**, so a guest
   function pointer is the original address and original vtables and callback
   tables work unchanged (8,488 functions).
4. `wasm2c` (16 C files); the shadow stack pointer becomes a host
   thread-local; `call_indirect`'s slow path goes to the host (a missing
   function is reported by address and name; a signature mismatch is logged
   and called anyway, as x86 did).
5. The host (`port/host`, C on SDL3) and the generated C are compiled for
   arm64 and linked into `PathOfNeo`.

The i386 objects stay byte-identical: port-only source variants are under
`#ifdef PON_PORT` (`pon.h`: `x87`, `__builtin_ia32_sqrtss`;
`XBTextureManager.cpp`: the MMX loop in C). Checked on 2026-11-01 by
comparing sections, relocations and symbols of all 244 objects.

### Guest memory and threads

| Guest addresses | Contents |
|---|---|
| `0x00010000`-`0x004AA760` | `default.xbe` from the owner's disc image (SHA-256 checked), sections at their original addresses; its code is never run |
| `0x004AF000` | the preemption flag (below): one word, set by the host's watchdog, read by every loop back-edge |
| `0x00500000`- | the module's own data, then the main thread's shadow stack |
| `0x01000000`-`0x70000000` | guest heap (`malloc`, `VirtualAlloc`, thread stacks): `port/host/memory.c` |
| `0x80000000`-`0x88000000` | contiguous memory (`XPhysicalAlloc`, `D3D_AllocContiguousMemory`); GPU address = `A & 0x7FFFFFFF` |

Guest threads run on host threads but hold one **guest lock** while they run
guest code (the Xbox had one CPU; the game's synchronisation was written for
it). Host functions that block release it (`port/host/threads.h`).

**Preemption** (2026-11-05). The Xbox scheduler preempts a thread that spins
waiting for another one; with one guest lock such a spin never ends (the level
switch freeze: `SX3ResourceLock` spun on the loading screen's lock while that
thread waited for the guest lock, docs/findings/port_levels_b5.md). So
`tools/port/PonPort.cpp` (`insertPreemptPoints`) puts at every loop back-edge of
the game code (6,431 in the C) a volatile load of the word at `0x004AF000` and,
when it is set, a call to the host import `pon.Preempt`; a watchdog thread in
`port/host/threads.c` sets the word when a thread has waited for the guest lock
while the holder kept it longer than 20 ms (`PON_PREEMPT_MS`), and `Preempt`
hands the lock to the waiter and takes it back. Off: `PON_PREEMPT=0` (the points
stay, the flag is never set); without the points: build with
`PON_NO_PREEMPT_POINTS=1`. Lock order is guest lock, then the renderer lock, and
no host code runs guest code while holding a host lock, so a preemption cannot
deadlock. Test: with lv-b5's targeted `Sleep(1)` removed and the presenting
thread's time outside the guest lock widened (60 ms), Continue Game from the B6
chapter-end save froze with `PON_PREEMPT=0` (265 s, no level loaded) and reached
B6_Train_Station in 75 s with preemption; B3_KungFu_Compound plays at 30 fps as
before (1676 units moved, no trap).

Startup (`port/host/main.c`): SDL window with an OpenGL 4.1 core context, the
module on a 4 GB memory, `default.xbe` from the image, the original C++
initializer table (`0x002CD030`-`0x002CD580`, library entries skipped), then
`main()` (`0x0015672D`) on the main thread; window events are pumped from the
frame swap and from waits.

## What the port must replace

Measured from `build/obj` by `tools/platform_surface.py` (output:
`analysis/port/platform_surface.json`). Nothing original can run on arm64, so
every row needs a replacement, not just the XDK:

| Dependency | Direct use by rebuilt code | Replacement |
|---|---|---|
| D3D8 + XGRAPHICS | 46 + 8 functions, 1 global (`D3D__RenderState[D3DRS_FILLMODE]`); only through function calls (the `NotInline` entry points, no `BeginPush`, no raw NV2A writes) | Xbox D3D8 on OpenGL 4.1 (SDL3) |
| DirectSound | 35 functions (mix bins, I3DL2 reverb, 3D, headroom, buffer `Lock`/`GetCurrentPosition` streaming) | software mixer on SDL3 audio |
| XInput (XPP) | 10 functions + 2 device-type globals | SDL3 gamepad |
| XAPI | 44 (Win32-style files, threads, events, time; saves, signatures, video flags, language, launch) | host calls, a virtual disc file system, a saves folder |
| Kernel imports | 3 (critical sections) | host critical sections |
| CRT, zlib | 70 + 5 (zlib's 3 inflate entry points, plus `time` and an ASCII lower-casing from the same block) | a small libc inside the module (musl math, as OpenCE uses for identical results everywhere), zlib from source |
| CRI Sofdec (movies) | 14 | pl_mpeg: the `.sfd` files are MPEG-1 video 512x256 without audio streams (checked `Atari.sfd`, `B10_Trns_B11_27.sfd`) |
| Havok | 46 entry points (130 before its reconstruction; now mostly deleting destructors); ~1,050 functions (~200 KB) reachable from them | **reconstructed** with the existing pipeline (Phase 2) |
| Compiler-generated (6) and too-short (50) functions | called and pointed to by data | source |
| Original data | 517 vtables, ~2,150 `.data`/`.bss` + ~220 `.rdata` globals | the owner's XBE, loaded at the original addresses in guest memory |

Graphics memory: game code computes Xbox physical addresses itself
(`address & 0x7FFFFFFF` for the GPU, `| 0x80000000` for the CPU view;
`SG_GraphicsDevice_Xbox.cpp`, `SG_VertexBuffer_Xbox.cpp`,
`XBBufferAllocator.cpp`, `SX3Heap.cpp`). Contiguous allocations
(`XPhysicalAlloc`, `D3D_AllocContiguousMemory`) must come from guest addresses
`0x80000000` and up, so that both views name the same bytes. OpenCE reserves
the Xbox memory at host `0x80000000` for the same reason.

Disc assets stay in Xbox formats and are converted at load time: 60 vertex
shaders (`.xvu`) and 33 pixel shaders (`.xpu`) as compiled NV2A microcode and
register-combiner programs (some shaders are assembled at run time with
`XGAssembleShader`), swizzled/DXT textures registered from level data
(`D3DResource_Register`), Xbox ADPCM audio.

## Code to reuse

| Source | Licence | Use |
|---|---|---|
| [Chupathingy](https://github.com/ChupathingyCE/chupathingyce) (fork of OpenCE) | GPL-3.0 since 0.8.0 | **renderer base**: its `d3d8_gl.c`, `nv2a_vsh.c`, `nv2a_psh.c` run on OpenGL 4.1 (native 64-bit macOS); its 64-bit platform layer reads Xbox-layout data through 32-bit addresses (`XPTR`, `xbox_pointer`), as our host layer reads guest memory; `port/macos` (bundle, vsync) |
| [OpenCE](https://github.com/OpenCommunityEdition/OpenCE) (Halo CE decomp port) | AGPL-3.0 since `4b09168e7f` (2026-10-19); CC0 up to `81a768bc81` | `dsound_sdl.c` (PCM + Xbox ADPCM, mix bins, 3D, reverb sends), `xbox_textures.c`, `xinput_sdl.c`, `xiso.c` (reads the disc image), `memory_watch.c`, `port_config.c` (TOML settings), `port/include/xdk` (SDK declarations written without the SDK) |
| [xboxrecomp](https://github.com/sp00nznet/xboxrecomp) | MIT (APU, NV2A registers: LGPL-2.1) | a second D3D8 implementation built for XDK 5849 (Burnout 3), to compare against; its DirectSound covers the buffer methods OpenCE lacks; MCPX APU emulation if exact DSP effects are wanted |
| [xemu](https://github.com/xemu-project/xemu), [Cxbx-Reloaded](https://github.com/Cxbx-Reloaded/Cxbx-Reloaded) | GPL-2.0 | NV2A and DirectSound behaviour |
| [SDL3](https://github.com/libsdl-org/SDL), [pl_mpeg](https://github.com/phoboslab/pl_mpeg), [wabt](https://github.com/WebAssembly/wabt) (`wasm2c`) | zlib, MIT, Apache-2.0 | window, input, audio; MPEG-1 movies; the wasm-to-C step |

Coverage of our calls (by name, 2026-10-27): of the 46 D3D functions OpenCE
has 22 and xboxrecomp 21; neither has `LoadVertexShaderProgram`,
`SelectVertexShaderDirect`, `SetVertexShaderConstant1`/`1Fast`/`NotInlineFast`,
`SetTile`/`GetTile`, `InsertFence`/`BlockOnFence`, `BlockUntilIdle`,
`SetDepthClipPlanes`, `DrawVerticesUP`, `D3DVertexBuffer_Lock2`,
`SetSwapCallback`, `D3D_SetPushBufferSize` or the contiguous-memory calls, nor
the XGraphics helpers. Halo uses the 2001 XDK; ours is 5849 (push-buffer era).
The hard parts (NV2A microcode and register combiners to GLSL, texture
formats, the mixer) exist; the 5849 front end is ours to write. Of the 35
DirectSound functions OpenCE has 18 (Halo plays streams, we use buffers),
xboxrecomp 25.

Differences from Halo that nothing above solves for us: the Halo decomp
compiles its data from source (it matches a build with a PDB), so its ports
never needed the original executable at run time; Halo 1 has no Havok and
uses Bink.

## Phases

### Phase 0: close out the Xbox side

1. The audio item is dropped (2026-11-01, the owner: emulator, not the game).
2. `tools/platform_surface.py`: done 2026-10-22.

### Phase 1: the game core as WebAssembly

Status 2026-11-01: done as described in "How the core is built"; the second
validation (fixtures on the wasm build) is not done yet. First run on the Mac:
`main()` runs, creates its threads and the D3D device, sets render states and
opens its first files, all against logging stubs.

The original plan for this phase:

- Portability macros for the 56 TUs above; the i386 objects must stay
  byte-identical (compare `build/obj` before and after).
- `tools/build_wasm.py`: compile every TU for wasm32 (flags above, `-fPIC`,
  `PON_FUNC` not weak in this build so direct calls stay direct), link the
  shared module, run `wasm2c`, compile the C for the host.
- Loader (host C): reserve the 4 GB guest memory (`wasm2c` guard pages), read
  `default.xbe` from the owner's ISO (check its SHA-256), copy its sections to
  their original addresses, fill `GOT.mem`/`GOT.func` and the table from the
  link map, run the original static-initialiser order.
- **Second validation:** run every function's harness fixture (`PON_TEST`
  pokes, stubs, expected outputs) against the wasm build. This proves the
  second compiler gives the behaviour the first was validated for. Expected
  differences: functions that compute in x87 80-bit (`x87` becomes `double`)
  and `rsqrtss` approximations (become exact); list them and accept them.
- Indirect calls: `call_indirect` traps when the caller's function type and
  the callee's differ, where x86 tolerated it (extra arguments, an ignored
  return value). A debug build logs each mismatch with both signatures
  instead of trapping; fix the declarations in the source.

Milestone: every reconstructed function passes its fixture in the wasm build.

### Phase 2: replace the remaining original code

Needed by every non-x86 build:

- Havok: reconstruct the ~970 reachable functions with the existing pipeline
  (one TU per agent, validated as before). Until then a stub world is enough
  to reach the menus.
- The 247 compiler-generated and 36 too-short functions as source.
- CRT as a small libc in the module; zlib from source.
- CRI Sofdec's 14 entry points on pl_mpeg (host).

### Phase 3: the platform layer on the Mac

Portable host C on SDL3, one module per agent. Host code receives guest
addresses (`u32`) and reads Xbox-layout structures in guest memory, as
Chupathingy's 64-bit layer does. Each module is checked against traces of the
original game captured in xemu:

| Module | Replaces | Starting point | Checked against |
|---|---|---|---|
| Files | XAPI files; `D:\` (disc), `T:\` `U:\` `Z:\` | OpenCE `xiso.c`, `tools/xdvdfs.py` | xemu file trace |
| System | threads (one `wasm2c` instance per thread on shared memory), events, critical sections, timers, memory, video flags, language | OpenCE `xbox_kernel.c`, `xbox_xapi.c` | |
| Input | XPP / XInput | OpenCE `xinput_sdl.c` | |
| Renderer | D3D8 + XGRAPHICS | Chupathingy `d3d8_gl.c`, `nv2a_*.c`; OpenCE `xbox_textures.c` | D3D call trace + memory captured in xemu, replayed on the Mac, image-diffed with xemu's frame |
| Audio | DSOUND | OpenCE `dsound_sdl.c` + the buffer methods + an I3DL2-style reverb | `xemu_dstrace.py` traces replayed to WAV |
| Movies | CRI Sofdec | pl_mpeg | frame compare |
| Saves | `XCreateSaveGame` & co, `XCalculateSignature*` | | |

Renderer specifics this game needs: resources registered from level data,
GPU memory regions the game manages itself (`sgGpu_TakeRegionAddress`, movie
frames), render-target memory reused as textures (post effects), shadow
buffers, the 192-constant shader mode, packed normals. Where game code writes
texture memory with the CPU, add an explicit "changed" call in the game source
instead of page-protection tricks.

Milestones: boot to the main menu on the Mac; then playable with picture,
sound and a pad.

### Phase 4: polish

60 Hz pacing (this is the PAL build: check how it uses `XGetVideoStandard` /
`XGetVideoFlags` and report a 60 Hz mode), widescreen, resolution scaling,
window/fullscreen, keyboard and mouse (game code changes), settings file, an
app bundle, and a regression suite comparing the port with xemu at scripted
checkpoints (screenshots, game-state hashes).

Game-code changes for the port are marked as port divergences and kept out
of the Xbox build, so the harness and the xemu hybrid stay valid.

### Phase 5: Windows and Linux

Status 2026-11-03: **the Linux and Windows builds run.** linux-arm64 (in a VM on
the Mac) and windows-x64 (under Wine on the Mac) play into `B1_Lobby_Dream`
(LOAD GAME, the level, the intro, player control, Neo walks); linux-x64 (under
Rosetta in the VM) reaches the main menu. Not yet run on a real Linux or
Windows machine. Notes, differences and open items: docs/findings/port_platforms.md.

#### Building for Linux and Windows

The game core's C is generated on the Mac (it needs the owner's XBE); the other
platforms are built from it, cross-compiled on the Mac:

```sh
PY=~/tools/venv-pon/bin/python3
$PY -I tools/build_port.py                                # the core's C in $PON_PORT_BUILD
$PY -I tools/build_port_cross.py --target linux-arm64     # or linux-x64, windows-x64, all
```

- **Toolchain**: `zig cc` (clang with glibc and mingw-w64 for any target, lld)
  and SDL3 3.4.14 built from source per target as a static library; both are
  fetched and checksummed by the script into `$PON_CROSS`
  (`~/tools/pon-port/cross`, outside iCloud), with Ubuntu 24.04 headers for
  SDL3's Linux back ends. Needs `cmake ninja pkg-config xz zstd` (Homebrew).
  First build per target about 4 minutes (SDL3), then about a minute.
- **Output**: `$PON_CROSS/out/<target>/PathOfNeo` (Linux: one binary, glibc
  2.31 or newer, X11/XWayland, OpenGL 4.1, ALSA/PulseAudio/PipeWire) or
  `PathOfNeo.exe` + `PathOfNeo.pdb` (Windows 10/11, x64), plus `names.tsv`
  (diagnostics). Copy these to the machine; the disc image is `pon.iso` in the
  data folder (`~/.local/share/PathOfNeo` on Linux, `%APPDATA%\PathOfNeo` on
  Windows) unless `PON_ISO`, `--iso` or settings.ini `disc_image` say otherwise.
  Saves, settings.ini and pon.log are in the same folder.
- **Windows ABI: mingw-w64 (GNU) with the UCRT**, not MSVC: the host is POSIX C
  (pthreads, dirent, unistd), which mingw-w64 provides (winpthreads linked
  statically); it cross-compiles without the Windows SDK; the core is plain C.
  The exe imports only system DLLs. GUI subsystem: the log goes to pon.log.
- **Platform code** is in `port/host/os/`: `os.h` (data folder, default disc
  image, directories, SHA-256), `gl.h` (OpenGL: Apple's framework on macOS;
  elsewhere Khronos `glcorearb.h` and a loader for every GL 1.0-4.1 function),
  `linux/compat.h` and `win32/` (force-included by the cross build: what glibc
  and mingw-w64 lack). Host code stays POSIX; `#ifdef __APPLE__` only around
  CGL/CoreVideo in d3d_device.c and CommonCrypto in xbe.c.
- **The GL context follows the guest lock** on Linux and Windows: GLX/WGL let a
  context be current on one thread only, and two guest threads draw (the game
  and the loading screen). A thread that gives the guest lock up releases the
  context (threads.c calls `pon_gl_on_block`), the next `d3d_enter` makes it
  current on the drawing thread (os/gl.c). On macOS nothing changes.

Testing on the Mac, with a scripted controller (`port/host/input/script.c`):
- **Linux**: a Lima VM (Ubuntu 24.04 arm64, Mesa llvmpipe under Xvfb, Rosetta
  for the x64 build; about 2.7 GB while it exists; `tools/port_linux_vm.yaml`
  has the recipe and the commands to create and delete it; the disc image is
  mounted read-only) and `tools/port_vm_run.sh`. llvmpipe is slow: use
  `PON_VM_ENV=PON_RENDER_SCALE=1` and longer waits than the Mac's scripts
  (`to_gameplay.txt` with `wait 8` for `wait 3` reached gameplay).
- **Windows**: Wine 11 for macOS (Gcenx's build: Homebrew's cask is disabled;
  ~850 MB + a 330 MB prefix; x86_64 through Rosetta 2, OpenGL 4.1 through
  Wine's macOS driver) and `tools/port_wine_run.sh` (its header has the setup).

```sh
tools/port_vm_run.sh linux-arm64 menu tools/port_scripts/to_menu.txt 150
tools/port_vm_run.sh linux-x64 menu-x64 tools/port_scripts/to_menu.txt 200
tools/port_wine_run.sh menu-win tools/port_scripts/to_menu.txt 120
```

Results (2026-11-03): all three reach the main menu with `to_menu.txt` (intro
movies, autosave notice, main menu; the screenshots match the Mac's);
linux-arm64 and windows-x64 also played `to_gameplay.txt` to player control
and walked (Wine: unchanged script, 170 s as on the Mac); the loading-screen
thread takes the GL context and gives it back on GLX and WGL.
Not yet: real Linux and Windows machines, Wayland, controllers and audio
devices on Linux (the VM has none), a display-synchronised vertical blank off
the Mac, packaging.

## Risks

1. Indirect-call signature mismatches (Phase 1): unknown count until the
   debug build runs.
2. Threads under `wasm2c`: shared memory and per-thread instances are
   supported, but not yet tried here.
3. Render-target/texture aliasing in the post effects: the hardest renderer part.
4. Havok reconstruction size (~970 functions, math-heavy).
5. Floating point: x87 80-bit expressions computed in `double`, exact
   reciprocal square roots; small drift in physics or animation is possible.
   The second validation shows where.
6. Debugging generated C: function names survive `wasm2c`; logic bugs
   reproduce in the i386 build, in the harness and in xemu.
7. Audio fidelity: the DSP effects image and HRTF can only be approximated
   (or emulated with xboxrecomp's/xemu's APU code).

## Considered and set aside

- **32-bit Windows hybrid** (the 2026-10-22 plan: a loader at 0x00010000,
  original Havok/CRT/Sofdec x86 code kept): fastest to playable on a Windows
  PC, but there is none for now, and on the Mac it would only run under
  Wine/Rosetta.
- **Static recompilation of the hybrid XBE** (xboxrecomp-style x86 to C):
  keeps Havok without reconstructing it, but turns our source into lifted
  machine code and depends on a young tool. A fallback for Havok only.
- **Emulating the NV2A under the original XDK D3D library** (xboxrecomp's
  push-buffer path): an emulator's worth of work; the game uses D3D only
  through function calls, so replacing the API is enough.
- **A true 64-bit core**: retyping the sites counted above. Not needed while
  the wasm core works.
