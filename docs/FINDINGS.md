# Findings ledger

Each entry says what was observed, how, and what is still unknown. Evidence
IDs refer to REA records in `analysis/rea/*.jsonl`. Addresses are original
Xbox virtual addresses (the PE wrapper preserves them).

Kinds: **observed** = read directly from bytes or a tool result;
**inferred** = interpretation of observed facts; **hypothesis** = needs checking.

## Disc

- **observed** Redump-layout Xbox image; XDVDFS game partition at byte offset
  `0x18300000`; 352 files, 8 directories, 5,696,264,850 bytes of file data
  (`tools/xdvdfs.py`, `analysis/disc/disc_tree.csv`).
- **observed** Content by size: levels `Levels/*.lvl_3` (54 files, 2.2 GiB),
  sound banks `Sound/*.WAD` + `Sound/IMS` (2.1 GiB, per-language `NSD_*`/`NSF_*`
  banks for EN/FR/GE/IT/SP), Sofdec movies `Movies/*.sfd` (43, 848 MiB),
  `wad1.dfu` (119 MiB), compiled shaders `Shaders/*.xvu|*.xpu`,
  `Resources.xpr`, per-level `*.mmp_63` / `*.mmpdebug_63` and two `*.hmap`.
- **inferred** The numeric suffixes (`lvl_3`, `mmp_63`, `rmp_5`, `txt_28`)
  look like format versions. Unverified.

## Executable identity

- **observed** `/default.xbe`, SHA-256
  `7237512d0d2b8828d64b043a0ded9a056bae09f3595b46f1b3c68896ffc5a817`, retail
  XBE, base `0x10000`, entry `0x0017E572`, kernel thunk table `0x0027E600`
  (117 imports), title ID `0x4947007C`, title name "The Matrix: PON",
  region `0x4` (rest of world), XDK libraries 1.0.5849 (XAPILIB, D3D8,
  XGRAPHC, DSOUND, XBOXKRNL, LIBCPMT, LIBCMT) (`tools/xbe.py`).
- **observed** Debug path
  `Z:\M3\Code\Matrix\xbox\Project\Xbox_Submission_RESTOFWORLD\Default.exe`.
- **observed** 14 sections: `.text` (2.0 MiB code), XDK library sections
  `D3D`, `XGRPH`, `DSOUND`, `XPP`, Sofdec-looking `PSFD_*`/`PSFD00`, `.rdata`,
  `.data` (1.8 MiB, mostly BSS), `DOLBY`, and inserted images `$$XTIMAGE`,
  `$$XSIMAGE`.
- **hypothesis** `DOLBY` holds APU DSP microcode rather than x86 code; the PE
  wrapper maps it as data. `PSFD*` = CRI Sofdec player code. Both unverified.

## Analysis baseline (REA + Ghidra 12.1.4)

- **observed** REA `binary_overview` on the wrapper: 17 segments at original
  addresses, 12,138 procedures, 5,615 strings
  (`ev_c0cdd1a33d2660790f18b6a8e2d53cb80e6c8969f1e1d5b8ee00d2a854c6489d`).
- **observed** With 1,191 exported function seeds the count rises to 12,612
  procedures (`ev_2e1a94338ffd3a9541bc3a3113d0e127e9cedd9c7f8eb35691ef3b81aa3d377e`).
- **observed** Names applied per session: 2,775 (305 XDK symbols from
  XbSymbolDatabase, 1,278 RTTI structures, 1,190 virtual functions, 2 manual),
  all accepted by `set_addresses_names` with readback.

## Start-up chain

- **observed** `entry` `0x0017E572` creates a thread whose start routine is
  `0x0017E4FE` and waits on it
  (`ev_9ca526102e6fbd12d3e60ec200e07081976185462b94d2927b37b024f363e91f`).
- **observed** `main_thread_start` `0x0017E4FE` calls `XapiInitProcess`,
  sets up TLS, `_rtinit`, `_cinit`, then `0x0015672D(0, 0, 0)`, then
  `XapiBootToDash(1, 1, 0)`
  (`ev_7d46ffddfa0714731ab74f0a52c933c38b9320b27f9afd63806521b2d57f72d0`).
- **inferred** `0x0015672D` is the game's `main()` (named `main`).

## Original source tree

- **observed** 97 strings contain source paths, 93 of them distinct, rooted at
  `Z:\M3\Code\` (`ev_9cc6b740f5ada07d28d7f029a141af89c1ea9526ff4104c2c232d8216314b4ba`).
  Top-level modules: `Matrix\Shared\{General,AI,ActorSystem,Rendering,havok,
  RIM,Dialog,Streaming}`, `Matrix\Scripts`, `Matrix\xbox\Code\{General,Graphics}`,
  `SG` (graphics, incl. `SG\Shaders`, `SG\Stripper`), `SU` (utilities, lists,
  math, datasets, strings), `SF_FileSystem` (incl. `Xbox\SF_MemoryCard_Xbox.cpp`),
  `Louie` (UI), `SoGlo` (particles), `AnimEd` (camera, fight AI, skeleton,
  lip sync, LTF files), `NoisePilot3` (heap; likely the audio engine).
  Havok (`hkError.cpp`, `hkWorld.cpp`) and a Havok keycode check are linked in.
- **observed** 434 code references to those strings sit in 270 functions,
  covering 83 source files (`analysis/functions/source_file_xrefs.csv`).
- **inferred** These are mostly `__FILE__` arguments to asserts and tracked
  `new`. They give a function-to-file attribution for those 270 functions.

## Classes (MSVC RTTI)

- **observed** 448 type descriptors; 433 complete object locators; 412
  classes with vftables (433 vftables); 36 descriptors have no locator
  (abstract or base-only, e.g. most `hk*` Havok bases)
  (`tools/rtti.py`, `analysis/structures/rtti.json`).
- **observed** Class families: `sg*` scene graph/graphics, `hk*` Havok,
  `Louie*` UI, `CNP3*` NoisePilot3 audio, `SX2*`/`SX3*` game layer, `su*`/`sf*`
  utilities and filesystem, `CChain<T>` intrusive lists. The largest vftable
  is `sgGraphicsDevice` (64 slots).

## Code regions (link order)

- **observed** Game code (Shiny's `Z:\M3\Code\...`) occupies `.text`
  `0x00011000`–`0x0017BBAC`: every `.cpp` source-path reference from Shiny's
  tree lies in it, the last ones being `SG\Stripper\*.cpp` (Striper.cpp ends
  at `0x0017BBAC`), and every non-Havok RTTI vfunction lies below `0x0017A56D`.
  XAPI code starts at `0x0017BBAD`: `0x0017BBAD`/`0x0017BBF6` read video flags
  and the factory AV region with `ExQueryNonVolatileSetting` (unnamed by
  XbSymbolDatabase), then `XapiCallThreadNotifyRoutines` at `0x0017BC1F`
  (earlier taken as the boundary); the C runtime, Havok (`hkError.cpp`,
  `hkWorld.cpp`, Havok keycode check) and other libraries follow up to
  `0x0021BD00`.
- **inferred** The linker kept object files contiguous, so functions between
  two anchors of the same source file belong to that file (1,487 functions
  are enclosed this way from 134 `__FILE__` anchors + 163 class-name anchors).

## Build settings of the original (inferred from code)

- **observed** Scalar SSE dominates float code (≈55,000 SSE vs 12,300 x87
  instructions in the game region) → MSVC `/arch:SSE`.
- **observed** Tiny same-file helpers (e.g. `0x000464EE`, 32 bytes) are called
  out of line from every function in their file → only `inline`-marked
  functions were inlined (MSVC `/Ob1`).
- **observed** Functions with destructible locals use `__EH_prolog`
  (`0x001F98E8`) unwind frames → C++ EH enabled (`/EHsc`).
- **observed** `0x00046BEE` receives its size argument in EDI from
  `0x00046C44` (no pushes) → whole-program optimisation (`/GL`, LTCG) gave
  some static functions custom register conventions. Such functions are
  listed in `config/custom_conventions.tsv`; the harness passes the listed
  registers as leading arguments to the (cdecl) reconstruction and records
  them for calls from the original.
- **observed** Global `operator new(size, file, line)` (`0x00046D5B`) drops
  the line number; `operator new(size)` (`0x00046D72`) passes the name "new".

## SXAlloc (memory manager), `0x0004648D`–`0x00046D89`

- **observed** One translation unit: preceded by `0x00046152` (prints
  "SG: LOAD GAME INITIALIZE") and followed at `0x00046D8A` by collision code
  (allocates "SX3Collide", "SX2StoreColData").
- **observed** RAII lock `SXAlloc_CriticalSection` (ctor `0x0004650E`, inline
  dtor) around one lazily-initialised critical section (`0x002F2D68`); per-thread
  state for two slots (main thread / other, `0x000464EE`; main thread id
  initialised to `0x42424242`); five `CSX3Heap` objects of `0x48` bytes at
  `0x002F2DC8`, searched in order 0, 3, 4, 1, 2 by address; system-heap
  fallback through CRT `malloc`/`free`; zero-fill unless "skip clear" is set;
  out-of-memory report through RIMTRACE (`0x00117227`).
- **observed** Ghidra missed `0x00046C44` (an allocator variant only reached
  through a pointer) and split `0x000464BA` into a 2-byte thunk plus a
  mid-loop "function" at `0x000464C1`.
- **observed** The platform interface (struct at `0x002EEC88`, `0xED4` bytes,
  cleared and filled by `0x000A7D58`) holds the allocator callbacks:
  `+0xE78` alloc = `SXAlloc_AllocNamed`, `+0xE7C` memalign = `SXAlloc_MemAlign`,
  `+0xE80` realloc = `SXAlloc_Realloc`, `+0xE84` free = `0x0004696D`
  (`SXAlloc_Free(p, 0)`). The same function allocates "debugsettings" (0x424)
  and "gamepointers" (0x9E4).
- **observed** `0x00046540` is the out-of-line `~SXAlloc_CriticalSection`
  (callers inline it); only the C++ unwind tables reference it.
- **complete** The whole translation unit — 34 functions, 2,301 bytes,
  including 2 compiler-generated ones — is reconstructed in
  `src/unknown/SXAlloc.cpp` and VALIDATED; see `docs/PROGRESS.md`.

## Function discovery

- **observed** Before seeding, 46 KB of the game region lay outside every
  Ghidra function: 3.9 KB of switch jump tables and ~42 KB of code starting
  after a `ret`/`jmp`/padding (functions reached only through pointers).
  `tools/find_missed_functions.py` seeds them as PE exports;
  `tools/refresh.py` repeats until no new seeds appear.
- **fixed** (2026-10-17) Functions known only from `config/function_overrides`
  (79: tail-jump targets and the code after jump tables that Ghidra merged into
  a neighbour, e.g. `0x00158315`) were missing from the scope: the function
  database is built from REA's inventory. `tools/build_function_db.py` now adds
  them with the override's body. All 79 were already VALIDATED.
- **observed** (2026-10-17) An audit of every byte of `0x00011000`-`0x0017BBAC`
  (function bodies with overrides winning, `not_functions`, padding) found 7 more
  functions no tool knew: out-of-line container destructors (a `jmp` to the
  container's `Clear`) that only EH unwind funclets call (`mov ecx, [ebp-k];
  add ecx, member; jmp`), e.g. `SU_LinkList<SX3FileResource>::~SU_LinkList`
  `0x0014C700` (`SX3ResourceManager::m_files`), `SX2ShapeTree_Destroy`
  `0x001037CC`, five Louie trees. All reconstructed and VALIDATED. What remains
  outside functions: 62 switch tables (6,292 B, each the operand of an indirect
  `jmp [reg*4 + table]` or a byte index load), padding, one byte inside
  `0x0006FE57`'s `movss` at `0x00070003` (Ghidra's body skips it) and the rest of the
  jump table `0x00103283` (`0x0010328A`-`0x001032DA`).
- **fixed** (2026-10-17) `find_missed_functions.py` took 7 switch tables (case
  addresses followed by a byte index table, too few dwords for its 75% rule) for
  functions and seeded them (`0x00049717`, `0x0004979B`, `0x0004ADC5`,
  `0x0006957F`, `0x0007A9DF`, `0x000BAAD6`, `0x001453B4`); a refresh would have
  made Ghidra create functions out of data. It now recognises such tables and
  drops earlier seeds that are tables.
- **decided** EH catch funclets (22, 1,763 B: the STL's `catch (...) { delete;
  throw; }` of `_Insert_n` / `_Buynode` / `reserve` instances, `DkString::_Copy`,
  `mgBulletTrails::Update`, `sgShader_Skeleton::SetupLighting`) and one resume
  block stay outside the scope (`not_functions`, region `excluded`): they run only
  during exception dispatch, which the harness does not emulate (the build uses
  `-fno-exceptions`; a throw ends a run). Each parent's source documents its catch
  block at the `try`.

## CSX3Heap (pool allocator), `0x00047391`–`0x00047C55`

- **observed** Between SXAlloc and SX3Player lie the SX3Collide functions
  (`0x00046D8A`–`0x00047390`: "SX3Collide"/"SX2StoreColData" allocations,
  swept-sphere math) and then one translation unit for `CSX3Heap`: 17
  functions, 2,245 bytes. It ends before an LCG random-number helper
  (`0x00047C56`, constants 1664525/1013904223) that precedes SX3Player code.
- **observed** Method names come from its RIMTRACE messages: `setup`,
  `shutdown`, `capture`, `captureAt`, `release`, `addHole`, `removeHole`,
  `removeHoleAt` (one message misspells the class as "CSC3Heap"). vftable
  `0x002840FC`: deleting destructor, `setup`, `shutdown`.
- **observed** `setup(id, size, count, align)` gets the pool from the platform
  memalign callback with SXAlloc's physical-allocation flag (`0x002F2D94`) set,
  zero-fills it, places `count` 12-byte hole records `{start, size, next}` at
  its start and the allocatable space after them, then sets the pool's pages
  to write-combined (heap 2) or plain read/write through `0x001608A3`.
- **observed** Free blocks ("holes") are an index-linked list sorted by size
  (best fit); `addHole` merges a block with an adjacent hole by unlinking it
  and re-adding the union recursively. Each allocation has an `align`-byte
  header holding its total size; the caller gets header + align.
- **observed** `shutdown` with allocations outstanding only sets a pending
  flag (the last `release` completes it); otherwise it frees the pool through
  SXAlloc on the system heap, reports leaks and calls its own virtual
  destructor (`this->~CSX3Heap()`).
- **complete** Reconstructed in `src/unknown/SX3Heap.cpp` (file name follows
  Shiny's `SX3Player.cpp` convention; directory unknown); all 17 functions,
  including the compiler-generated deleting destructor, VALIDATED.

## SX3Collide (swept-sphere collision), `0x00046D8A`–`0x00047390`

- **observed** One translation unit of 7 functions (1,543 bytes) between
  SXAlloc and CSX3Heap. The collider is a 0x108-byte "SX3Collide" with a
  0x28-byte "SX2StoreColData" (allocation names); a default instance lives at
  `0x002F2F38` for callers that pass none.
- **observed** `SX3Collide_Sweep` (`0x00047263`) moves a sphere (radius 0: a
  ray) from start towards end: each iteration asks the level's collision
  object (`gamepointers+0x1BC`, `0x001032EE`) for the first hit, then
  `SX3Collide_Step` advances to the hit minus a skin distance, removes the
  normal component from the direction (sliding), records the first hit and
  the first wall (|normal.y| < 0.7071, ≈45°) and floor normals, and aims at
  the rest of the movement. It counts sweeps in the platform interface
  (`0x002EF6CC`/`D8`/`DC`) and the last iteration count at `0x002F2F30`.
- **observed** A debug hook (`0x00023ECD`, empty in this build) is called when
  `debugsettings+0x180` is set.
- **observed** Float code: values returned in ST0 by the vector helpers
  (`Vec3_Dot` `0x00113E24`, `Vec3_DirLength` `0x00113E41`) are used
  unrounded on the x87 stack; the rest of the arithmetic is scalar SSE.
  MSVC compiled `fabs(y) < 0.7071f` with `jb`, so a NaN normal counts as a
  wall.
- **complete** Reconstructed in `src/unknown/SX3Collide.cpp`; all 7 functions
  VALIDATED.

## Translation units reconstructed in parallel

Details, evidence and open questions are in `docs/findings/<File>.md`.

- **SX3Player.cpp** (`0x00047C56`–`0x000495C7`, 82 functions,
  `src/Matrix/Shared/General/`): the static player object `0x002F3040`
  (`g_pPlayer` `0x002CF220`), flag sets (unlocks, hypothesis), inventory,
  checkpoint, character death/hurt handling, the LCG `SXRandom`, and the
  `SUList` template (`src/SU/SUList.h`). `gamepointers+0x120/+0x124` are the
  level and load point. Original bugs: `FindStoredPlayerActor` always returns
  NULL; the `SUList` "release all" at `0x00138B45` frees only the tail node.
  [findings](findings/SX3Player.md)
- **Inventory** (`0x0003B089`–`0x0003B68D`, 14 functions,
  `src/unknown/Inventory.cpp`; name and directory hypotheses): the 0x34-byte
  weapon inventory (slots {left, right}, a spare slot 3, last-removed items,
  dual-wield pairing through stats `+0xD4`). Original quirks: `Find` reports
  hands the other way round from `GetItem`; `AddItem` counts replacements (the
  count can exceed 3); `Compact` leaves a gap after two adjacent gaps.
  [findings](findings/Inventory.md)
- **NoisePilot3 CChain instances + AI tutorial script** (`0x00011019`–`0x00016F5C`,
  189 + 10 functions, `src/NoisePilot3/unknown/ChainInstances.cpp`,
  `src/unknown/AITutorialScript.cpp`; names hypotheses): the CChain<T>
  COMDATs for seven element types (CDiskManRequestFront, CDiskManFrontFile,
  CNP3Preset, CNP3PresetData, CNP3SampleInstance, CNP3PresetInstance,
  CNP3SequenceInstance), written once in `Heap/ChainImpl.h`; folded bodies
  are defined once and mapped for the other types. Element operator=/== stay
  virtual calls. The AI tutorial level script (level 0xE) walks the tutor
  through nine trigger positions. [chains](findings/ChainInstances.md),
  [tutorial](findings/AITutorialScript.md)
- **ScripterCams.cpp, flag set, pad layer, font loader** (`0x00038AF6`–`0x0003B088`,
  25 + 11 + 25 + 1 functions, `src/Matrix/Scripts/ScripterCams.cpp`,
  `src/unknown/{Flags128,Pad,Font}.cpp`; only ScripterCams' path is known):
  CTrackTriggerCamera and CRimCamera (path blending, fades), a 128-bit flag
  set, CRIMovie and the controller layer (five 0x2A4-byte pads, repeat/combo
  tracking, rumble, "recordinput"; an unused table of PlayStation controller
  names). Original quirks: the RIM camera moves its target with the eye's
  frame; `GetActor` returns a heap copy that cutscene code compares with the
  real actor (only equal when both are NULL).
  [cams](findings/ScripterCams.md), [flags](findings/Flags128.md),
  [pad](findings/Pad.md), [font](findings/Font.md)
- **CLoadSaveManager / memory card** (`0x0003B68E`–`0x0003DBA3`, 91 functions,
  `src/unknown/LoadSaveManager.cpp`; name from its messages, a hypothesis):
  the save manager (0x5D0 bytes, at `+0x20` of the Louie UI shell
  `*0x002EFB4C`) and the abstract `CMemoryCard` interface (22 of 26 slots pure
  virtual; implemented by `sfMemoryCard_HardDisk`). Saves live in directory
  "PON": "PON Settings" (0x400 bytes) and "Matrix PON Game 1–4" (0x2570 bytes
  each). Bounds with Inventory from the order of per-file header strings
  (`0x002CE458` / `0x002CE490`). Original bugs: `IsFileCorrupt` tests
  `index < 0 && index > 4` (never true); two load states queue messages with
  uninitialised arguments; `DoPendingLoad` swaps the first two
  `ScheduleLoadLevel` words. [findings](findings/LoadSaveManager.md)
- **MoviePlayer.cpp, LevelLoadGate, RpgInterface** (`0x0003DBA4`–`0x0003F9F5`,
  29 + 1 + 27 functions, `src/Matrix/Shared/General/MoviePlayer.cpp`,
  `src/unknown/{LevelLoadGate,RpgInterface}.cpp`, list template
  `src/SU/SU_LinkList.h`): the CRI movie player (`MoviePlayer`, `Movie2`,
  movie sound records whose `+0x4C` mutes the game's sound), a one-function
  file found through the order of dynamic initializers, and the RPG upgrade
  menu ("rpginterface"): its 34 item flags are mostly the ids of SX3Player's
  table at `0x002CEE60`, which therefore schedules when upgrades become
  buyable. The CLoadSaveManager / memory-card file ends at `0x0003DBA3`.
  Original quirks: `ResolvePages` returns false whenever pages exist (so
  `Open` returns false after building them); `~RpgPage` clears its list
  twice. [movie](findings/MoviePlayer.md),
  [gate](findings/LevelLoadGate.md), [rpg](findings/RpgInterface.md)
- **SX2Game.cpp** (`0x0003F9F6`–`0x00046151`, 84 functions,
  `src/Matrix/Shared/General/`): game-data loaders ("common\misc\*.bin"),
  `SX2FirstTimeEngine` (debugsettings defaults), the 13 RIM executors in
  gamepointers `+0x410`–`+0x440`, the player status block, save-game layout
  (`0x002EFB60`, 51 per-level records), actor effects and visibility/portal
  code (inferred part of the file). The rpginterface file ends at
  `0x0003F9F5`. Original quirk: `0x00043F15` passes one argument to a
  three-argument function, which reads stale stack values (0, 1).
  [findings](findings/SX2Game.md)
- **SXCamera.cpp** (`0x0004B22B`–`0x0004CAB6`, 27 functions,
  `src/Matrix/Shared/General/`): camera init callback, the 0x4CC-byte
  viewport (current at `0x002EEC5C`, camera at `+0x234`), a
  Sutherland–Hodgman triangle clipper with a static vertex pool
  (`0x002F3288`), projection/frustum planes, random helpers and header
  helpers emitted here. `AnimEd\Camera.cpp` starts at `0x0004CAB7`.
  [findings](findings/SXCamera.md)
- **AnimEd\FightAI.cpp** (`0x00056CDB`–`0x000629AC`, 83 functions,
  `src/AnimEd/FightAI.cpp`, `FightAI.h`, `FightTriangle.h`): one file (the
  globals of the early code and of FightAI interleave): header helpers, a
  Verlet cloth simulation (hypothesis: Neo's coat), the fight triangle
  (`FightCom`) and the FightAI class (0x4B4 bytes at actor AI `+0x864`): moods
  and mood layers, strategies, move sequences, attack reactions, block
  combos, the update and the "NEWFightAI" creator. Original quirks: the
  base-mood lookup ignores its argument; AddMoodLayer passes a mood id as a
  table index; three copy slips in the mood merge; removing the base layer
  shifts from slot -1 (overwriting the count byte); PickStrategy's
  16-candidate array has no bound check. [findings](findings/FightAI.md)
- **AnimEd flight fight** (`0x000629AD`–`0x00066A8A`, 20 functions,
  `src/AnimEd/FlightFight.cpp`; name a hypothesis between FightAI and LTFFile
  in AnimEd's link order): the flying Smith fight (B13_Mega_Smith): repel
  triggers, ripple effect, Smith's decisions and attacks, "lil' smith"
  spawning, player/Smith updates. LTFFile.cpp starts at `0x00066A8B`.
  Original bugs: spawning lil' smiths clears 0xDC bytes at
  gamepointers+0x5C4 (wiping the level sound objects of RIM command 0x17);
  the chase speed-up compares a band index (0–2) with 1060.0; the attack-6
  fallback picks the bad entry's index. [findings](findings/FlightFight.md)
- **SX3Ticker.cpp + weapon code** (`0x000495C8`–`0x0004B22A`, 6 + 28
  functions, `src/Matrix/Shared/General/SX3Ticker.cpp`,
  `src/unknown/WeaponStats.cpp`): `CSX3Ticker` (begin/end tracking; its code
  is folded with NoisePilot3's `CTicker`) and a weapon/projectile file
  without a `__FILE__` string (stats lookup with the "WEAPON NOT FOUND!"
  pistol fallback, ammo, ribbon/bullet FX, `Weapon_Fire`). Both file names
  are hypotheses after the alphabetical link order of `Matrix\Shared\General`.
  [ticker](findings/SX3Ticker.md), [weapons](findings/WeaponStats.md)
- **AnimEd\Camera.cpp** (`0x0004CAB7`–`0x00056CDA`, 88 functions,
  `src/AnimEd/`): the byte-packed camera classes `CBaseCamera`,
  `CCameraTweaker`, `CFollowCamera2`, `CTargetLockCamera`,
  `CAnimScriptEventCamera`, `CSpecialMoveCamLinkUp`, `CFlightCam`,
  `CTurretCam`, `CRimCamera` and the blender `CCamBlender`. The follow
  camera's KeepDistance is the RIM "constraint system". 87 VALIDATED;
  `CFollowCamera2::Update` (`0x00055471`, 6.2 KB) is PARTIAL at 99.86%
  coverage (two blocks behind a dead `m_C0` test path). Original quirks:
  a vector read before it is written, a "grow back" branch that cannot run,
  discarded `sin`/`acos`/length calls. [findings](findings/Camera.md)
- **SG\Shaders: shader base, manager and shader classes** (`0x00171943`–`0x00175845`,
  138 functions, `src/SG/Shaders/`): `SG_Shader.cpp` (sgShader, sgShaderManager,
  pixel-shader override, Dinkumware vector/map instances), the Xbox manager
  (vertex declarations, program loaders), `SG_ShaderUtility.cpp`, and the
  Background (incl. CodeVision / ProjectedVertex), Lit, MotionVector, Particle
  and Reflection shader files (names other than SG_Shader, SG_ShaderUtility
  and SG_Shader_Reflection are hypotheses). Two data-only translation units
  sit in the range (`0x002E1FD8` pixel shaders, `0x002E20E4` normal-map shader
  names). Not validated: `0x00171D47` (`vector::_Xlen`, throws with the
  exception frame registered) and the catch fragment `0x00172338`. Original
  bugs: no range check on vertex-declaration stream/register; the codevision
  shader uploads 9 registers from a 3-register block; the `sgShader_Reflection`
  program is never registered. [manager](findings/SG_Shader.md),
  [Xbox](findings/SG_ShaderManager_Xbox.md), [utility](findings/SG_ShaderUtility.md),
  [background](findings/SG_Shader_Background.md), [lit](findings/SG_Shader_Lit.md),
  [motion vector](findings/SG_Shader_MotionVector.md), [particle](findings/SG_Shader_Particle.md),
  [reflection](findings/SG_Shader_Reflection.md)
- **SG shaders, fonts, XBRender** (`0x00175846`–`0x0017811A`, 77 functions):
  shader registration (64 shaders + 9 pixel shaders, `src/unknown/SG_ShaderRegistration.cpp`),
  `SG_Shader_Screen.cpp` and `SG_Shader_Skeleton.cpp` (names hypotheses, in
  `src/SG/Shaders/`), `XBFont.cpp`, `XBBufferAllocator.cpp`, and
  `Matrix\xbox\Code\Graphics\XBRender.cpp` (platform render callbacks).
  The skeleton lighting function was compiled without optimisation; one
  shader's class-name pointer is a copy-paste slip in the original.
  `SG_Shader_Reflection.cpp` ends at `0x00175845`.
  [XBRender](findings/XBRender.md), [registration](findings/SG_ShaderRegistration.md),
  [screen](findings/SG_Shader_Screen.md), [skeleton](findings/SG_Shader_Skeleton.md),
  [font](findings/XBFont.md), [buffers](findings/XBBufferAllocator.md)
- **SG\SG_Material.cpp + Xbox XBTextureManager.cpp** (`0x0017811B`–`0x0017A783`,
  4 + 65 functions, `src/SG/`, `src/Matrix/xbox/Code/Graphics/`): the material
  hierarchy suSharedObject → sgMaterial → sgMaterial_SX3LayerMaterial →
  Background/Louie/Particle/Skeleton (0xC-byte objects, one shared destructor),
  shader-handle structs (0xFFFFB000 until loaded), the skeleton material's
  1024-record table at `0x00374EB0`, and MMX texture code (an `__asm` block in
  the original). XBRender.cpp ends at `0x0017811A`.
  [findings](findings/SG_Material.md), [textures](findings/XBTextureManager.md)
- **SG\Stripper** (Adjacency, CustomArray, RevisitedRadix, Striper;
  `0x0017A784`–`0x0017BBAC`, 34 functions, `src/SG/Stripper/`): the
  triangle stripifier used by `sgStripifyMesh` (`0x001643AC`); class names
  follow Pierre Terdiman's public stripper (hypothesis), code from the binary
  only. [findings](findings/Stripper.md)
- **NoisePilot3 Heap.cpp** (`0x000EE28E`–`0x000F0242`, 69 functions,
  `src/NoisePilot3/Engine/Extras/Common/Source/Heap/`): the audio engine's
  CHeap with `CChain<CHeapRecord>`/`CTrain<CHeapRecord>` templates (`Chain.h`,
  `Train.h`), MSVC `new T[n]` with count cookie and vector deleting
  destructors written out. The "coalesced" flag is never cleared in this file
  (coalescing may be dead code). `0x000F0243`–`0x000F03FA` (CHeapBase,
  CCriticalSection) belong to other files. [findings](findings/Heap.md)
- **NoisePilot3 threads and disk manager** (`0x000F0243`–`0x000F57EE`, 193
  functions, `src/NoisePilot3/unknown/`; no `__FILE__` strings, bounds from
  `.rdata` order): CHeapBase, CCriticalSection, CSleeper, CThread, CTicker,
  utilities, and the disk manager: back end (`DiskManBack.cpp`, 8-state
  request machine, CChain<CDiskManCacheSlot*>), read cache (sequential /
  random / super slot lists in MRU order), back-end requests, files, requests
  and the front end (`DiskManFront.cpp`, from `0x000F43CA`). The front/back
  courier protocol (version 0x6D) is mapped; file handles 0–57 are the front
  end's, 58–61 the back end's. Not validated: `CThread::threadProc`
  (`0x000F04C4`) ends in `ExitThread` without `ret` (harness has no
  "never returns" callee). [overview](findings/NP3ThreadDiskMan.md),
  [back](findings/DiskManBack.md), [cache](findings/DiskManCache.md),
  [front](findings/DiskManFront.md)
- **Matrix\Shared\havok: SX2 physics wrappers** (`0x000FA10A`–`0x000FF0B4`,
  144 functions, `src/Matrix/Shared/havok/`; only SX2BaseSystem.cpp and
  SX2CharacterController.cpp are known paths): SX2ActorBody, anti-gravity
  action/region, the base system (Havok console/stream classes emitted
  inline), the broadphase border, buoyancy (a polyhedral volume integral) and
  the character controller (phantom, collectors, `Move`). Each Havok-using
  file starts its `.rdata` with its own FLT_EPSILON / FLT_MAX / pi, which with
  the unwind-stub order gives exact file bounds. 143 VALIDATED;
  `SX2CharacterController::Move` (`0x000FE9E3`) PARTIAL at 94% (one block
  needs a value the stubbed `Step` writes). Original bugs: the buoyancy cap
  walk never closes for planes through box corners; SX2AnimatedCollector
  frees 8 of its 0x60 bytes. [base](findings/SX2BaseSystem.md),
  [actor body](findings/SX2ActorBody.md), [buoyancy](findings/SX2BuoyancyAction.md),
  [controller](findings/SX2CharacterController.md)
- **WAD loader + HUD/UI overlays** (`0x000F5A23`–`0x000F9BBB`, 5 + 195 + 4
  functions, `src/unknown/{WadFile,Overlays}.cpp`; names hypotheses): zlib
  1.1.4 alloc/inflate, `InitWadFile`, block loading; every Louie overlay class
  (subtitles, health bars, reticle, FMV, weapon selector, focus bar, pause
  menu, prompts, start screen, goals). `0x002EF59C` is the language option;
  `0x002F0340` holds the "FMV seen" bits. The WAD file starts at `0x000F5967`
  (its first four functions are not reconstructed yet). Original bugs:
  `Wad_LoadBlock` with a caller buffer reads address 0; the NPC health-bar
  slot check uses `&&` for `||`; the low-health flag is never set; floats
  printed with `%d`. [wad](findings/WadFile.md), [overlays](findings/Overlays.md)
- **SU\SU_DataSet.cpp** (`0x00114857`–`0x00117226`, 141 functions incl. 8
  compiler-generated; `src/SU/`): data-set registration and
  `suDataSetManager`, 70 shader creators (`SU_DataSet_Registration.h`: one
  `new` per header line 23–115, a `__LINE__` macro list, reconstructed as one
  template with a specialization per address), VC7.1 Dinkumware string /
  vector / map / logic_error code mirrored with exact layouts (`DkString.h`,
  `DkStdexcept.h`). Not validated: `0x001161C8` (`vector::_Xlen`, ends in
  int3 after `_CxxThrowException`; retry with the trap fix) and the catch
  handler fragments. [findings](findings/SU_DataSet.md)
- **RimTrace / suTimer** (`0x00117227`–`0x00117478`, 13 functions,
  `src/unknown/RimTrace.cpp`): RIMTRACE, a colour packer, a date struct and
  `suTimer`; file name unknown. [findings](findings/RimTrace.md)
- **Matrix / Perlin / Quaternion** (`0x001100F5`–`0x00112C56`, 53 functions,
  `src/unknown/{Matrix,Perlin,Quaternion}.cpp`, types in `VectorMath.h`): 4x4
  matrix methods and the identity matrix (`0x0030BF80`), a Perlin noise
  whose `Init` ignores its seed, and (x, y, z, w) quaternions.
  `SetAxisRotation` rotates the opposite way to `Mat4_RotationX/Y/Z`.
  [findings](findings/Matrix.md)
- **Vector math** (`0x00112C57`–`0x00114856`, 45 functions,
  `src/unknown/VectorMath.cpp` + `VectorMath.h`, `Vec3.h`; directory probably
  `SU\sumath`, file name unknown): Vec2/Vec3 helpers, x87 dot/length/distance,
  look-at and quaternion matrices, intersection tests, a 1280-entry sine
  table (`0x0030C028`) and a matrix transform object (`0x0030BFD0`). Float
  rounding points and association orders differ per function and are
  reproduced exactly. Preceded by quaternion, Perlin-noise and 4x4 matrix
  code (`0x001100F5`–`0x00112C56`, not done yet).
  [findings](findings/VectorMath.md)
- **SU\SUString.cpp** (`0x00117479`–`0x001177CD`, 22 of 23 functions; not
  `0x0011772B` CompareNoCase, see its findings).
  [findings](findings/SUString.md)

- **RIM: gameRimDialogLoader.cpp + AI command file** (`0x001189A6`–`0x00121CA6`,
  4 + 256 functions, `src/Matrix/Shared/RIM/`, `src/unknown/gameRimExeAI.cpp`):
  the dialog loader singleton (`0x0030F770`) and the CGameRimExeAI command
  file: 242 RIM command handlers registered under 245 ids (teleport, anim
  actions, locks, move/turn to trigger, ...). Original bugs: CheckAbilityFlag
  is inverted; some handlers continue with a NULL actor; the dialog loader
  tests only a frame's first command. 55 handlers are missing from the REA
  inventory (bodies given in `function_overrides.d`; a REA refresh will add
  them to `function_db.csv`). [findings](findings/gameRimDialogLoader.md),
  [AI](findings/gameRimExeAI.md)
- **RIM command files BgObj / Camera / Global** (`0x00121CA7`–`0x00127CC7`,
  45 + 23 + 211 functions, `src/unknown/gameRimExe{BgObj,Camera,Global}.cpp`):
  handlers and `RegisterFunctions` for each executor. Original quirks: 0xE3
  clears god mode with `&= 0x40`, 0xE0 swaps platform ids 1 and 2,
  ActorImpulse passes (x, x, x). [BgObj](findings/gameRimExeBgObj.md),
  [Camera](findings/gameRimExeCamera.md), [Global](findings/gameRimExeGlobal.md)
- **RIM command files Group / Light / Particle / PathNode / Rim / Sound /
  Spacewarp** (`0x00127CC8`–`0x0012A0F4`, 12 + 8 + 8 + 3 + 20 + 22 + 4
  functions, `src/unknown/gameRimExe<Name>.cpp`): one file per executor. The
  group object is gameRimExeAI's `RimLocals`; `RimHeader` and `RimRimRef` are
  the same 0x7C-byte script record (reach `+0x58`, direction `+0x5C`, trigger
  `+0x70`, sound bank `+0x78`). In the Sound file 11 handlers precede the
  constructor. Five handlers are missing from the REA inventory (bodies in
  `function_overrides.d`). Original quirks: RIMFRAME logs an integer's bits as
  a float; RIMTOUCHING ends its search early only while the RIM log is on;
  Spacewarp stop always returns false; LoadSoundRimExternal waits on the
  running script's flag instead of the loaded one's.
  [Group](findings/gameRimExeGroup.md), [Light](findings/gameRimExeLight.md),
  [Particle](findings/gameRimExeParticle.md), [PathNode](findings/gameRimExePathNode.md),
  [Rim](findings/gameRimExeRim.md), [Sound](findings/gameRimExeSound.md),
  [Spacewarp](findings/gameRimExeSpacewarp.md)
- **RIM Trigger commands + execution core** (`0x0012A0F5`–`0x0012C521`, 30 + 37
  functions, `src/unknown/{gameRimExeTrigger,RimExecute}.cpp`; core name and
  directory `Matrix\Shared\RIM` are hypotheses): the trigger command file (its
  actor-in-trigger test `0x0012A113` is also used by the AI file), the RIM log,
  CGameRimExecute, CRimExecuteClass (handler table, `SetFunction`) and
  CRimExecute (the script runner), with three `SU_LinkList<CRim*>` instances.
  The runner passes a handler's result byte through unchanged. `SX2Game.h` now
  includes `RimExecute.h`. `0x0012C522`–`0x0012C743` belong to rimRunTime.cpp.
  Original quirk: GetActorsInTrigger's low-byte character-type comparison can
  never match. [trigger](findings/gameRimExeTrigger.md), [core](findings/RimExecute.md)
- **rimRunTime.cpp + SoGlo particle engine** (`0x0012C522`–`0x00135783`, 24 + 7 +
  50 functions, `src/Matrix/Shared/RIM/rimRunTime.cpp`,
  `src/SoGlo/ParticleEngine/{ParticleEngine,ParticleEffect}.cpp`): the RIM
  run-time object `0x0030F7B4` (`+0x0C` the running entry, `+0x10` the list
  of script copies actors run, which gameRimExeGlobal.md calls the NIM list),
  the particle engine's C API and the single ParticleEffect instance
  (`0x0030F894`): emitters, keyframes, trails. SpaceWarps.cpp starts at
  `0x00135784`. Original quirks: scripts cached by name hash from packs but
  by path hash from files; a looping emitter's restart is decided from the
  first emitter's flags. [rim](findings/rimRunTime.md),
  [engine](findings/ParticleEngine.md), [effect](findings/ParticleEffect.md)
- **SUTree** (`0x001177CE`–`0x00117B52`, 6 functions, `src/unknown/SUTree.cpp`;
  probably `SU\SUTree.cpp`): the non-template red-black tree base (insert
  fix-up, remove, rotations, next) behind `SUTree.h` templates.
  [findings](findings/SUTree.md)
- **SF_FileSystem\SF_Serialiser.cpp** (`0x00117B53`–`0x001189A5`, 70
  functions, `src/SF_FileSystem/`): `sfFileDataBlock` (memory file),
  `sfStream`/`sfStreamBinary`/`sfStreamText`, `sfFileHeader` ("SHINY",
  machine name "OC-MAJABURN") and `sfSerialiser`. The stream's 0xC800-byte
  double buffering is dead code (its flag is cleared before the test).
  Original bugs: 4-byte access through a `bool*`, a 16-char limit message with
  a 32-char copy, no NULL test after creating the file object.
  [findings](findings/SF_Serialiser.md)
- **Level scripts + ScriptObjects.cpp** (`0x00016F5D`–`0x0001F0AD`, 175 + 62
  + 57 functions, `src/unknown/LevelScript_<beat>.cpp` (+ `LevelScript.h`),
  `src/Matrix/Scripts/ScriptObjects.cpp`): per-level init / actor-script
  getters chosen by MainScript.cpp through GamePointers `+0x120`/`+0x124`
  (level table `0x00028CB8`); `+0x6A4` is the level condition callback,
  `+0x6A8` the level event callback. Functions are ordered B1, B10–B13,
  B2–B9 (beats sorted as names); one file per beat is a hypothesis, only the
  B13 and ScriptObjects starts are proven by `.rdata` triples. CScriptObjects
  (singleton `0x002EA678`): 15 countdown timers firing the event callback,
  an on-screen clock, counters, flag sets, saved actor positions/health; the
  CChain<SX3NP3Resource> members reuse `ChainImpl.h`. Original bugs: a
  sliding door's Close keeps only the bit it meant to clear; the B13 teleport
  uses the loop's end pointer; Library Museum's condition reads
  uninitialised actor pointers; Sewer Sluice's init never sets its update;
  Lobby Fight Demo fighter 0x10 reads fighter 0xE's step variable.
  [scripts](findings/LevelScripts.md), [objects](findings/ScriptObjects.md)
- **SoGlo SpaceWarps.cpp, particleMain.cpp, Louie\LouieFile.cpp (start)**
  (`0x00135784`–`0x00138B1F`, 13 + 11 + 25 functions; LouieFile.cpp is
  finished in the next entry,
  `src/SoGlo/ParticleEngine/SpaceWarps.cpp`, `src/SoGlo/particleMain.cpp`,
  `src/Louie/LouieFile.cpp`): space warps (box / sphere / cylinder force
  fields from WAD definitions, `SpaceWarpEffect` `0x0030F88C`), the particle
  engine's init / update / purge, and LouieFile's first functions
  (ScheduleLoadLevel, language names). LouieFile.cpp runs to about
  `0x0013C3E2`; LouieFont.cpp, LouieHooks.cpp and LouieKeyframe.cpp follow
  (alphabetical order, hypothesis). Original quirks: the emitter-to-cylinder
  distance is measured the wrong way round; `SetPos` writes the definition's
  shared matrix; the engine version is printed with `%f` from the int 7;
  ScheduleLoadLevel's "queued" message prints the old level.
  [warps](findings/SpaceWarps.md), [particleMain](findings/particleMain.md),
  [LouieFile](findings/LouieFile.md)
- **PathRoutines + Matrix\Scripts\WeaponScript.cpp** (`0x0002D387`–`0x00038AF5`,
  30 + 147 of 151 functions, `src/unknown/PathRoutines.cpp`,
  `src/Matrix/Scripts/WeaponScript.cpp`): MainScript's "PathRoutineList" (19
  trigger routines: doors and door sounds, hurt, upside-down flip, player
  flags, kill triggers), and the
  weapon scripts: dropped / decaying weapons, shots (recoil, rumble, sound),
  bullet info ("BulletDamageTable"), impacts, grenades, remote charge,
  rockets, melee, turret, gun runners; 61 "ActorLocalVar" thunks. All 151
  WeaponScript.cpp functions VALIDATED (a second agent finished the bullet
  flight `0x0003071E`, gun script `0x0003175A`, mounted gun `0x00037354` and
  charge-gun runner `0x000365CA`, whose "timeouts" were a fixture writing 0x100
  bytes too far). `0x002EB72C` is never written, so bullets pushing/breaking
  background objects is dead code in this build. Original quirks: the bullet particle
  list reads 16 shorts from 24-byte records; the rocket's impulse gets the
  damage as its 4th argument; `HandleWeaponDrop` discards `Weapon_IsGun`;
  routine 10 writes to a NULL actor on one path; the bullet's second
  following effect is tested through the first; the mounted gun copies the
  player's shot sounds into the others' slots.
  [paths](findings/PathRoutines.md), [weapons](findings/WeaponScript.md)
- **Leftovers 2026-10-14**: CDiskManRequestFront (7 functions,
  `src/NoisePilot3/unknown/DiskManRequestFront.cpp`; the folded
  sgVertexBuffer_Xbox slot 2 `0x000F584B` is its getFilename), WadFile.cpp's
  first four functions (`.data` word `0x002D5CF0` before its name array;
  original bug: a 17th open file overwrites `g_wadDirectory`), the "gooptrs"
  decal pool (`src/unknown/Goo.cpp`, 7 functions, 64 slots at GamePointers
  `+0x174`), `SUString::CompareNoCase`. [leftovers](findings/Leftovers-2026-10-14.md),
  [disk](findings/DiskManRequestFront.md), [goo](findings/Goo.md)
- **ControllerSettings + AI header** (`0x00082091`–`0x00089B8A`, 7 + 134
  functions, `src/unknown/{ControllerSettings,AIHeader}.cpp`, `AIHeader.h`):
  Skeleton.cpp ends at `0x00082090`. ControllerSettings
  ("common\misc\ControllerSettingsV2.bin"); the AI header code (head
  tracking, team positions, hide nodes and entrances, paths, strafe/engage
  helpers). Its `.data`/`.bss` run straight into SX2AI.cpp's statics and the
  tunables `0x002D0840`–`0x002D0854` are read only by SX2AI's `0x0008E8C0`:
  **hypothesis** this is the first part of SX2AI.cpp. Original quirks:
  `WantsMelee` compares a length with a squared distance; `Actor_LOSBlocked`
  uses the first actor's height for both; `ControllerSettings_Set` can read 3
  records past the file; `EngageOnPath` scans on with a single actor;
  `ReleasePath` has no NULL check. Harness notes: /GL callees that keep EDX
  must run with `execute=`; an unknown indirect callee's stub pops nothing
  (point the slot at a known `ret 4` function); fixture names are file-wide.
  [settings](findings/ControllerSettings.md), [AI header](findings/AIHeader.md)
- **Havok wrappers: collision filter / mesh, constraints, contacts,
  levitation** (`0x000FF0B5`–`0x00102E24`, 109 functions in 9 files,
  `src/Matrix/Shared/havok/SX2{CollisionAgents,CollisionFilter,CollisionMesh,
  Constraints,ContactEventHandler,FlagMovedAction,KeyframeBodyAction,
  LevitateLaunchAction,LevitateSystemController}.cpp`; only SX2CollisionMesh's
  path is confirmed): the collision filter's 12x12 group table (`0x0030BD90`),
  the `.mop_63` level collision mesh (file layout, quantised AABB tree),
  breakable hinge / ball-socket constraints, the contact handler (rejects
  some background contacts, its listener queues impact bodies), levitation
  launch and system controllers. `HavokLib.h` gained declarations (slot 13 of
  hkShapeCollection is `getChildShapeInBuffer`: clang groups overloaded
  virtuals). SX2Physics.cpp starts at `0x00102E25`; `0x0010F800`–`0x001100F4`
  was never reconstructed (the Matrix/Noise/Quat range began at
  `0x001100F5`). Original quirks: a NULL buffer gets a radius write at
  address 0x0C; the levitation controller deletes itself in its callback and
  keeps using the object; an iterator reused across two loops skips an
  update; the cone test uses a radius-scaled direction; integer-bit float
  compares for clipping. Rounding-order mutations survive on untested
  boundary values (contact Newton step, FlagMovedAction quaternion dot, cone
  `>` vs `>=`). [filter](findings/SX2CollisionFilter.md),
  [mesh](findings/SX2CollisionMesh.md), [constraints](findings/SX2Constraints.md),
  [contacts](findings/SX2ContactEventHandler.md),
  [levitate](findings/SX2LevitateSystemController.md)
- **Louie manager, render objects, text sources, viewports + DialogMan.cpp**
  (`0x001446C0`–`0x0014A137`, 70 + 39 + 27 + 17 + 54 functions,
  `src/Louie/{LouieManager,LouieRenderObject,LouieTextSource,LouieViewport}.cpp`,
  `src/Louie/LouieTree.h` (int-key SUTree part), `src/Matrix/Shared/Dialog/`):
  LouieManager.cpp starts at `0x001446C0` (before the planned range). The
  UI manager (modal file stack, focus, pause, subtitles), blit/quad/text
  render objects, text groups and viewports; DialogMan (actor lines, shouts,
  subtitle timing). `SU_LinkList.h` / `SUList.h` gained members (additive).
  Original quirks: the subtitle index check allows 69 of a 69-entry table
  (index 69 reads "%s%s_%d"); `GetText` returns the group's first text, or
  address 0x14 for an empty group, when the id and fallback 0x76 are both
  missing; dialog line timers compare with their own sign and never
  advance; a shout starts only within 10 units; `LoadFileData` drops the
  first character of a path without a backslash. Open: `LouieManager.h`,
  `Overlays.h`, `LoadSaveManager.h` and `LouieFile.h` each define their own
  `LouieFile` view (merge them when LouieFile.cpp is finished).
  [manager](findings/LouieManager.md), [render](findings/LouieRenderObject.md),
  [text](findings/LouieTextSource.md), [viewport](findings/LouieViewport.md),
  [dialog](findings/DialogMan.md)
- **Louie\LouieFile.cpp, LouieFont.cpp, LouieHooks.cpp** (`0x001383B3`–`0x0013EF93`,
  176 + 42 + 57 functions, `src/Louie/`; Font and Hooks names from
  alphabetical link order, Hooks also from "LouieHooksGetWeaponStatus"):
  LouieFile.cpp ends at `0x0013C2B1` (the loader `0x0013BBCA` gives the full
  LouieFile layout); font sources and glyph maps (`LouieFontGlyph`); the hook
  table the UI calls into the game. The SUList "release all" `0x00138B45` is
  also SX3Player's goal list. LouieKeyframe.cpp follows at `0x0013EF94`.
  Original bugs: the actor/material map is reset before it is written; the
  overlay and hook loaders loop forever when their second argument is
  non-zero; Load leaks its serialiser on failure;
  `LouieFontSource::Serialise` inserts the key as a tree node when reading
  into an existing font; a sub id -1 file's texture library is never freed;
  MapNewButtonIcon's messages name the wrong variables.
  [file](findings/LouieFile.md), [font](findings/LouieFont.md),
  [hooks](findings/LouieHooks.md)
- **Matrix\Shared\AI\SX2AI.cpp** (`0x00089B8B`–`0x00097863`, all 72
  functions, `src/Matrix/Shared/AI/SX2AI.cpp`, `SX2AI.h`): perception, side
  scoring, cover state machine, lock-on, the player's lock-on
  (`0x0009042C`), OnDeath / OnHurt / Steer / Kill, `SX2AIHeader::Update`
  (`0x000925B2`, 13 KB) and the route network (`0x00095A30`–`0x00097839`:
  breadth-first route search, link planes, zone-to-zone search, "APathHdr" /
  "APNodes" route records, AI_FindPath, CeilingHeight). SX2AI.cpp ends at `0x00097863`;
  the next TU (`0x00097864`, no `__FILE__`; SX3AIEntity, SX3AICombatantBase,
  SX3AIBrain, SX3AIFactionController; `.rdata` triple `0x002879AC`, type
  descriptor `0x002D08BC`) may run past `0x0009CB8C` (hypothesis: it is
  SX3AIOverlord.cpp). The tunables `0x002D0840`–`0x002D0854` (inside
  AIHeader.cpp's `.data`) are defined here. Original quirks: the sight
  counter tests a flag never set; side scoring wraps angles by 180°;
  `0x0008BABB` passes its own actor parameter's address as an output id; a
  65000-update cover wait is unreachable; a lock that is neither actor nor
  object leaves a stale point; the player lock-on updates the first weapon's
  hit chance twice when nothing is locked (and can read address 0x60); with
  the debug "melee kills" setting OnHurt passes the victim as its own killer;
  Update calls `TryMelee(NULL)`; AI_RouteSearch leaves nodes marked visited
  after a failure; AI_ZonePath records deeper routes but returns false;
  AI_NearestNodeInZone resets its best distance per group; AI_FindPath skips
  the previous path before scoring it; AI_FindRoute uses one static goal node
  for every AI. [findings](findings/SX2AI.md)
- **Character scripts, Matrix\Scripts\MainScript.cpp, script setup**
  (`0x0001F0AE`–`0x0002D386`, 96 + 40 + 77 functions,
  `src/unknown/CharacterScripts.cpp`, `src/Matrix/Scripts/MainScript.cpp`,
  `src/unknown/ScriptSetup.cpp`; `LevelScript.h` extended additively):
  per-character scripts (ActorLocalVar scripts and their creators; no `.rdata`
  triple of their own, so possibly part of the Lobby Fight Demo file,
  hypothesis); MainScript.cpp `0x0002359A`–`0x00027554` with the level-init
  and actor-script dispatchers (`0x00025BDB`, `0x000245C3`, 128 level cases
  each); a second `.rdata` triple at `0x0027F248` shows a separate TU
  `0x00027565`–`0x0002D386` (script setup helpers: preloads, triggers,
  sounds, hit reactions). PathRoutines.cpp starts at `0x0002D387`. Original
  slips: a debug printf with a NULL format (`0x0002A973`); a fade compares
  its third value with the second instead of its target (`0x0002A9FE`); an
  inverted enable flag (`0x0002B78B`); a NULL test after use (`0x000220E1`);
  list Clear functions leave the head dangling.
  [characters](findings/CharacterScripts.md), [main](findings/MainScript.md),
  [setup](findings/ScriptSetup.md)
- **SX3NavLoad.cpp, SX3NavMesh.cpp, SX3Scheduler.cpp** (`0x0009F523`–`0x000A5500`,
  5 + 91 + 24 functions, `src/Matrix/Shared/AI/`; the NavLoad/NavMesh split at
  `0x0009FCEC` is a guess): nav meshes (polygons, neighbour links), path tables
  built by A*, the nav manager `0x00300830` (routing tables, portals, links),
  the brain's 0x30-byte route record at `+0x248`, the per-frame Steer
  (`0x000A3C10`, returns a state 0–9) and the event scheduler. A rendering
  file (dcs models, rtlight, shadows, viewport, platform init `0x000A7D58`)
  and SX3FastInstance.cpp (`0x000A884D`) follow; SX3Material.cpp starts at
  `0x000A888B`. Original bugs: A* never ends when the goal neighbours the
  start polygon; auto-pull checks the wrong vertex's mark; FindPoly never
  uses polygon 1 as a hint; two functions read one past the three vertex
  indices; the scheduler inserts after the first later event.
  [navmesh](findings/SX3NavMesh.md), [scheduler](findings/SX3Scheduler.md)
- **Matrix\Shared\Streaming\SX3ResourceManager.cpp + nav stream loader**
  (`0x0014A138`–`0x00150485`, 141 + 10 functions,
  `src/Matrix/Shared/Streaming/`, `src/unknown/SX3NavStream.cpp` (name a
  guess)): level / cluster loading and preloading, the memory map, level
  switching; the streamed nav-data chunk loader. Linker-folded game-wide
  routines live here (`SU_LinkList::Clear` `0x0014A9F7`, `DeleteNode`
  `0x0014AA73`, CChain setup/shutdown/getLinkFast used by the disk manager).
  `0x0030FDE8` is the platform subclass SG_SX3ResourceManager (a deque at
  `+0x140`, a critical section at `+0x154`). MeshMender follows at
  `0x00150486`. Original bugs: FindPreloadedBlock checks one block past each
  list; UnLoadCluster(force) clears every cluster flag but the sound one;
  missing memory-map entries are dereferenced after the warning; SwitchLevel's
  in-place reload leaks the old level struct; NavGeometry_FindTrigger only
  searches the first zone. [resources](findings/SX3ResourceManager.md),
  [nav stream](findings/SX3NavStream.md)
- **Louie\LouieKeyframe.cpp** (`0x0013EF94`–`0x0014448A`, 233 functions,
  `src/Louie/LouieKeyframe.cpp`, `.h`; `LouieFile.h`, `LouieRenderObject.h`,
  `LouieTree.h` extended additively): layer groups (constructor, destructor,
  Serialise), the 28 keyframe command classes, the command factory
  `0x00143777`, the renderer `0x00141D69` and the hook dispatcher
  `0x00140B07` (hook ids 0–72; 43–48 do nothing). Timelines advance 33 ms per
  update and 33.33 ms per keyframe whatever "KeyframesPerSecond" says (it only
  times tweens); commands run only while the file's state is 2 (playing).
  Original quirks: quad render objects are never deleted; the renderer reuses
  the previous object's copy for objects that are neither blit nor text
  (uninitialised for the first); Remove Object does not check the id; writing
  a layer writes no keyframes and returns FALSE; files before version 7 embed
  a layer group per object that is read and discarded. Open: `LouieBounds` is
  defined in both `LouieFile.h` and `LouieViewport.h`.
  [findings](findings/LouieKeyframe.md)
- **Matrix\Shared\AI\SX3AIOverlord.cpp** (`0x00097864`–`0x0009F522`, 161
  functions, `src/Matrix/Shared/AI/SX3AIOverlord.cpp`, `.h`): SX3AIEntity,
  SX3AICombatantBase, SX3AIBrain, SX3AIFactionController, SX3AIOverlord (the
  instance `0x002FBEA8`, `g_aiOverlord`; gameRimExeAI's "NIM locks" object is
  the same) and SX3AISquad, a line-of-sight cache and the difficulty table.
  Original bugs: `ConsiderAssault` compares the ready ratio with 49.0 instead
  of 0.49, so squads never order an assault; `PickTarget` with more than 16
  candidates replaces the nearest instead of sparing it; `ForgetActor` loops
  over 20 squad slots of a 12-slot array (the first 8 brains are treated as
  squads); `AddBrain`'s missing-nav-mesh warning prints 999999; `AvoidBlast`
  overwrites the direction's height before normalising; the line-of-sight
  retest (`0x0009DD9A`) has one comparison reversed.
  [findings](findings/SX3AIOverlord.md)
- **MeshMender** (`0x00150486`–`0x00154D06`, 138 functions + 9 catch funclets
  in `config/not_functions.d/MeshMender.tsv`, `src/unknown/MeshMender.cpp`,
  `.h`; class names from RTTI `MeshMender`, `MeshMender::CanSmoothChecker`,
  method names after NVIDIA's public MeshMender are hypotheses): tangent-space
  mender (`Mend` `0x00154BC8`: set-up, smoothing groups, normal / tangent /
  binormal passes, cylindrical wrap fix, orthogonalisation), the three
  CanSmooth checkers and ~115 Dinkumware vector / set / map instances. One TU
  (no float triple, no `__FILE__`, no data). The vector `_Xlen` thrower
  `0x00151D9F` is in `noreturn.d`. Quirks: the checkers normalise before their
  "both zero" test (zero normalises to (0,0,1), so it passes only for
  overflowing lengths); `SetUpData` copies triangles with uninitialised
  `handled`/`group` fields (every pass resets them).
  [findings](findings/MeshMender.md)
- **SX2Physics.cpp and the rest of the havok wrappers** (`0x00102E25`–`0x001100F4`,
  214 functions: SX2Physics 92, HavokConvert 6, SX2CharacterRigidBody 41
  (the ragdoll), SX2RigidBody 12, SX2ObjHeaderBody 16, SXRigidBody 24
  (impact/break sounds), SX2SimpleSpaceWarp 19, ShinyMath 7 (HSV, packed
  colour, pow/wrap/gaussian); `src/Matrix/Shared/havok/`, `src/unknown/`;
  new `SX2PhysicsLib.h`, additions to `HavokLib.h`, `SX2RigidBody.h`): the
  physics world is GamePointers `+0x1BC` (other files call it
  SXCollisionWorld). `0x00103283` is a jump table (`not_functions.d`); the
  adjustor thunks `0x0010B38D` / `0x0010B653` are not validated (the
  original's `jmp` to the deleting destructor is recorded as a call, the
  reconstruction's runs inline). Original quirks: shell/bullet offsets added
  unrotated; the ragdoll's Drive keyframes the root body for every bone; Reset
  leaves a pointer to its own stack buffer; the pair collector prints "Tell
  Ross that this code has been called, he doesn't think it should be".
  [physics](findings/SX2Physics.md), [convert](findings/HavokConvert.md),
  [ragdoll](findings/SX2CharacterRigidBody.md), [rigid body](findings/SX2RigidBody.md),
  [obj header](findings/SX2ObjHeaderBody.md), [sounds](findings/SXRigidBody.md),
  [space warp](findings/SX2SimpleSpaceWarp.md), [math](findings/ShinyMath.md)
- **Render platform, frame render, SX3FastInstanceDraw.cpp** (`0x000A5501`–`0x000A888A`,
  44 + 8 + 1 functions, `src/unknown/{RenderPlatform,RenderFrame}.cpp` (names
  descriptive; probably `Matrix\Shared\Rendering`, no string names them),
  `src/Matrix/Shared/Rendering/SX3FastInstanceDraw.cpp` (`.rdata` triple
  `0x00288AB0`)): `.dcs` patch models, real-time lights and colour fades,
  shadow pools, viewports, render callbacks, the shared render init
  `0x000A7AFB` and platform init `0x000A7D58`; the per-frame world render and
  material cameras rendering into 8 extra viewports. The file split comes from
  the dynamic initializers and `.bss` order (no triple). `Render_Init` copies
  its 0x1A8-byte callback block `0x002EF240` to `0x002EF3E8`; `main` stores the
  shared init there and `XBRender_Init` calls it through the copy. Original
  quirks: the model free leaks objects, joints and cloth; expired lights
  flagged 0x8000 are unlinked when their successor is removed; the ninth
  viewport's shadow list is freed in a loop of eight; background-object
  bounds grow by 0.375 where actors use 0.5. [findings](findings/RenderPlatform.md)
- **Rendering: SX3Material, SX3MaterialLibrary, SX3PostFX, SX3Prim,
  SX3WeatherSystem; Matrix\Shared\ActorSystem\SX2Actor.cpp**
  (`0x000A888B`–`0x000B64FA`, 36 + 15 + 47 + 1 + 8 + 123 functions; 3 PARTIAL:
  `SX3PostFX_Fan` `0x000A9A25` (unsigned-to-float fix-ups for counts ≥ 2^31),
  `Bullet_HitActors` `0x000B3285` (a heading wrap loop `0x000B3AE6`),
  `Actor_Free` `0x000B4160` (the held-item loop needs the real
  `Actor_SetOwner`; `0x000B4493` is unreachable: aiheader `+0x1F0` is tested
  twice)): materials and the material library, post-processing effects,
  weather, and the SX2Actor class (creation, frame tick `0x000B19EC`, equip,
  pick-up, bullets hitting actors, free). ScripterCams' "ScriptActor" is
  SX2Actor. `0x000B19C6` is Actor_Create's jump table. Actor_Equip
  `0x000B59FB` tests only the low byte of its 4th argument (callee_types rows
  of SX2Actor and WeaponStats now agree: `ptr,ptr,bool,u8,int`). Original
  quirks: Actor_Free clears the debug flight-list entries of the other actors;
  `0x000B1DB7` reads a NULL actor's handle; Actor_PickUp always empties the
  clip of a weapon picked up for the first time (two category checks can
  never both be false). SX2AnimPlayerCallback.cpp starts at `0x000B65AB`.
  [material](findings/SX3Material.md), [postfx](findings/SX3PostFX.md),
  [weather](findings/SX3WeatherSystem.md), [actor](findings/SX2Actor.md)
- **SX3Critters.cpp, SX3HeightMap.cpp, level file (start)** (`0x000BB4A0`–`0x000C1548`,
  132 + 9 + 19 functions; 3 PARTIAL: `SX3Critter_Smithling::Update`
  `0x000BE3B3` 88%, `::UpdateTarget` `0x000BF273` 83%,
  `SX3CritterFlock::SpawnOnActor` `0x000BF672` 32% — /GL callees `0x000BB581`
  / `0x000BB5D5` return their result through a pointer in ESI, which no stub
  can fill; `src/Matrix/Shared/ActorSystem/`, `src/unknown/Level3D2.cpp` (name
  a guess)): SX3Critters.cpp starts at `0x000BB4A0` (no triple; its `.rdata`
  from `0x00289474`; `0x000BB380`, actor attachments, ends the previous
  file). Flock modes, sorted-list neighbour search, Smiths promoted to real
  actors, Smithlings on actor hardpoints ("BRP"), critter sounds
  ("CritterSoundsV2.bin"). Original bugs: the lean test compares with +1
  degree instead of -1; Smiths face the player only when a dot product is
  exactly -0.4; `SetTargetBRP` ignores its radius; flock modes 0/1 never
  retarget; `SpawnOnActor` returns false for a flock with a drawer; the height
  map steps rows by the height instead of the width and mixes up its x/z
  fractions. [critters](findings/SX3Critters.md), [level](findings/Level3D2.md)
- **SX2AnimPlayerCallback.cpp** (`0x000B65AB`–`0x000BB49F`, 12 functions
  + a jump table at `0x000BB35C`; `src/Matrix/Shared/ActorSystem/`;
  2026-10-15): the actor AI's message handler `0x000B65AB` (17.7 KB, 121
  commands, unknown ones go to SkAI_ScriptCommand; 18,432 seeds; `dead=`
  `0xB913F`–`0xB919A` needs a local set to 0 at entry and never written),
  the item message handler, attachments and hardpoint groups (kept in this
  file; their `.data`/`.bss` follow SX2Actor.cpp's, no direct evidence).
  The file name is confirmed by the `__FILE__` of its two
  `new SX2LevitateLaunchController`. Also brought SX2Actor.cpp's
  `Actor_Free` `0x000B4160` and `Bullet_HitActors` `0x000B3285` to
  VALIDATED (tests only). clang dropped NULL checks after a dereference in
  three places (kept with empty `asm` statements).
  [findings](findings/SX2AnimPlayerCallback.md)
- **Level file, rest** (`0x000C1549`–`0x000C78CB`, 76 functions, continued in
  `src/unknown/Level3D2.cpp`; 2026-10-15): the loader `Level_Load`
  `0x000C43E0`, the RIM binder `Level_BindRim` `0x000C1F98`, `Level_Free`
  `0x000C5124`, link passes, per-sector visibility (200-object lighting list,
  dynamic far distance), "BGExplo" explosions, shared sound instances, door
  sounds, keyframe animation (Hermite position/scale, squad rotation,
  ping-pong/once/loop, animated lights, keyframed path nodes). 75 VALIDATED;
  the ease curve `0x000C5DDB` takes floats in XMM2/XMM4/XMM5 and returns in
  XMM0 (/GL), which custom conventions cannot express (its two callers
  validate by running it through an inline-asm wrapper; request passed to the
  harness agent). Original quirks: `Level_SoundAdopt` never looks past the
  caller's entry or an entry without flag 0x400; `Level_TrackRotation` returns
  unscaled shorts; `Level_LayoutPaths` writes one node pointer twice;
  `Level_DistanceOutsideTrigger` uses the L1 length for spheres.
- **NoisePilot3 audio, part 1** (`0x000C9CAA`–`0x000D3453`, 328 functions + 11
  generated, `src/NoisePilot3/unknown/{NP3,NP3Group,NP3Instance,NP3MiscMan,NP3MixMan}.cpp`
  and headers; file names from RTTI classes, hypotheses): CAudioManVector,
  the CChain<u16> / CChain<CNP3ResourceManRequest> / CTrain<CNP3PresetData> /
  CTrain<CNP3Preset> instances, CNP3Group, CNP3Instance (abstract; its slot
  0 `0x000D2220` written out), the misc manager and the mix manager
  (CNP3MixManProgram). `0x000C9C01`, `0x000C9C22`, `0x000C9C43` belong to the
  CIMS file (stale result entries for them remain in
  `build/validation_results.json` until it is reconstructed). CNP3Preset
  starts at `0x000D3454`. Notes: destructors the original inlines must be
  `inline`, with the out-of-line copy listed as a generated function.
  [findings](findings/NP3.md)
- **CIMS interactive music** (`0x000C78CC`–`0x000C9CA9`, 69 functions,
  `src/NoisePilot3/unknown/IMS.cpp`/`.h`; 2026-10-15): the loader
  (VersionV3.BIN, `_<v>`.IDX, `_<v>`.WAD as CNP3 aux source 1, `_<v>`.IMS)
  and the player state machine: songs, looping regular segments,
  beginnings/ends, style jumps through transitions, fade-out, callbacks for
  NP3 / AudioMan / DiskMan. Header inlines the linker kept here (NP3New
  instances, CNP3Preset addRef/release, CNP3 group gain queries, ...).
  `NP3Views.h`'s minimal CIMS view now includes `IMS.h` (NP3.cpp's 218
  functions re-validated). Original bugs: `start(-1, ...)` stores the loop
  limit before checking the style (writes `m_loopCount[0x2B]`);
  `playRegularSegment`/`playBeginning` return TRUE after a failed sample
  setup; the data-header state leaks its buffer on a failed read; the batch
  name hash depends on the stack address of the name copy. Harness:
  Unicorn's x87 `fld`/`fstp` does not quiet a signalling NaN (real hardware
  does), so x87 and SSE float copies are indistinguishable.
  [findings](findings/IMS.md)
- **NoisePilot3 audio, part 2** (`0x000D3454`–`0x000DD4B4`, 312 functions +
  16 generated, `src/NoisePilot3/unknown/{NP3Preset,NP3PresetInstance,
  NP3ResourceMan,NP3ResourceManRequest,NP3SampleInstance,NP3Sequence,
  NP3SequenceInstance,NP3Slider,ReverbMan,AudioManBack}.cpp` and headers,
  `AudioManBackChains.h`; 2026-10-15): CAudioManBack's file runs past
  `0x000DC000` (NP3Back's first file is CAudioManBankBack at `0x000DD4B5`).
  The local-WAD loader reads a 0x800-byte preset id list (at most 16 loads at
  once; times out after 10 s / 300 updates with "Bug this to Eric H.!");
  surround groups get rear channels at 0.5 only on Dolby Digital output;
  sequences pick the next preset at random and prefetch an unloaded one.
  Original bugs: the start delay stores only the random offset;
  `setChannelGains` sends the previous gains; `CNP3SequenceInstance::resume`
  ignores `all` and reports pause()'s message. The file splits
  CNP3ResourceMan/-Request and CNP3Slider/CReverbMan are guesses (each pair
  shares one `.rdata` run). Harness: `out=` writes the same argument index on
  every call, so `receivePackets` `0x000D96A3` (varargs member calls) gives
  values to only two pointers. [preset](findings/NP3Preset.md),
  [slider](findings/NP3Slider.md)
- **NoisePilot3 audio manager back end** (`0x000DD4B5`–`0x000E4076`, 263
  functions + 13 generated, 13 files `src/NoisePilot3/unknown/AudioMan{BankBack,
  PerformanceBack,PlayStateBack,VoiceBack,VoiceBuffer,VoiceFrame,WaveBack,
  PlayState,Matrix,Utility,Vector,Voice,Wave}.cpp`; 2026-10-15; file bounds
  from `.rdata` runs, names = classes, hypotheses): the audio-thread side
  that turns courier packets into bank/performance calls and sends type-3
  notifications back. Bank: four source files, preloaded header arrays,
  four voice lists (3D, 2D mono, stereo, surround), Xbox ADPCM 36/72-byte
  blocks for 3D/mono/stereo and 6-channel PCM for surround, 44.1 kHz;
  performance: listener, headphones, seven I3DL2 reverb presets. Original
  slips: `setMinMaxDistance` sets both to the maximum;
  `CAudioManVoiceBack::operator==` assigns instead of comparing;
  `CAudioManPerformanceBack::enqueue` reads a NULL play state on a failed
  lookup; wrong class names in several messages. Harness: a stubbed NULL
  object whose vptr is called crashes only the clang build (ESP frame), so
  tests keep such objects non-NULL. [findings](findings/NP3AudioManBackEnd.md)
- **NoisePilot3 audio manager front end** (`0x000E4077`–`0x000EE28D`, 387
  functions incl. 20 generated, `src/NoisePilot3/unknown/{AudioManBankFront,
  AudioManFront,AudioManPerformanceFront,AudioManPlayStateFront,
  AudioManVoiceFront,AudioManWaveFront,Courier}.cpp`, `AudioManFrontChains.h`;
  2026-10-15): the game-thread side of the audio manager and the courier
  ring between threads. `Courier.h` got named members in place of
  `m_state[8]` (same offsets and size). Original slips: the front end's
  constructor and shutdown clear 0x60 filename slots, mostly past the
  0x208-byte object; `setFilenameSource` checks the performance twice (the
  second was meant for the bank); out-of-range voice handles run into
  `m_callbacks`; `setMinMaxDistance`'s minimum clamp has no effect;
  "Perfromance" typos. Float-to-int goes through `__ftol2` (NaN -> 0).
  Harness: a second `args=` on a PON_TEST continuation line silently
  replaced the first (`captureWave` compared 5 of 15 arguments until found;
  passed to the harness agent); register-save pushes are taken as arguments
  (argmask workarounds). Open: bank commands 2/3, performance command 9,
  `CAudioManConfig` +0xE0 (30.0). Findings: `docs/findings/{AudioManBankFront,
  AudioManFront,AudioManPerformanceFront,AudioManPlayStateFront,
  AudioManVoiceFront,AudioManWaveFront,Courier}.md`
- **AnimEd LTFFile.cpp, LipSync.cpp, Skeleton.cpp** (`0x00066A8B`–`0x00082090`,
  14 + 4 + 147 functions, `src/AnimEd/`; Skeleton.cpp is ~790 KB, partly
  generated by the agent from tables): 141 of Skeleton's 147 are VALIDATED
  in the agent's runs; 6 had no result yet (the agent was stopped while
  re-running coverage). Re-validated by the coordinator (2026-10-15): all
  165 VALIDATED except `SkAI_RunEvents` `0x0007AF15` (PARTIAL 99.78%, 11
  uncovered instructions, 11 inconclusive seeds). A finishing agent brought
  it to VALIDATED (100%, 16384 seeds, 6 inconclusive from contradictory
  random links; ~37 min per run) by swapping single list elements or
  appending pokes so other seeds keep their draws (a new attacker object,
  `+0x7F4` = 10, negative FModF remainders, 15-deep nested actions, an
  `out=` on SkAI_UpdateAnim changing the target); C++ unchanged. Not
  compared: `0x0007E354`–`0x0007E360`, reached only by a seed that times
  out. The harness change giving each `float` `out=` entry its own value
  (2026-10-15) exposed a real error: in the y and z steps of `0x00068156`
  and `0x000682C8` the reconstruction used cosine where the original uses
  sine and vice versa (the old harness gave sine and cosine the same value);
  fixed, both VALIDATED.
  [LTF](findings/LTFFile.md), [lip sync](findings/LipSync.md),
  [skeleton](findings/Skeleton.md)
- **SF file system, Xbox platform layer, MG/SG display and graphics device**
  (`0x00154D00`–`0x00162CCA`, ~390 functions: SF_File_SXSystem 26,
  StreamingHold 2, SF_MemoryCard_Xbox 27, XBInput 15, XBMain 5, XBMemory 22,
  XBResource 4, XBFile 19, MG_Display 54, MG_DripText / ShadowRenderList /
  DisplayEffects 56, FontTexture / SG_Camera / SG_Display /
  SG_FastInstanceDraw 44, SG_GraphicsDevice(_Xbox) 118): all VALIDATED in the
  agent's runs except `0x00155A94` and `0x001608DF` (they read `rdtsc`,
  which the emulator takes from the host clock) and `0x00161208` (PARTIAL
  97%: waits for a vertical blank). `0x00158315` (letterbox bars) was split
  from RenderScene `0x0015B7F1` in `function_overrides.d/MG_Display.tsv`; it
  needs a names/seeds rebuild and REA refresh to become an inventory
  function. `Sound_SetState_0015D663` and `sgIsShadowPass_0015D6C4` are
  misnamed (codevision blend functions); `0x0016A635` is
  `sgRemappedRenderSurface_Xbox`. Re-validated by the coordinator
  (2026-10-15): 381 of 382 VALIDATED (the rdtsc pair too, after the harness
  fix); `0x00161208` stays PARTIAL 97%: its vertical-blank wait re-reads
  `0x00328328` with no call in the loop, so only another thread ends it.
  Harness request: successive values for successive reads of one address
  (e.g. `poll=0xADDR:v1,v2,...`; reads `last, last, last+1, last+3, last+4`
  with `last` = `0x0032C534` would cover every exit).
  Findings: `docs/findings/{SF_File_SXSystem,SF_MemoryCard_Xbox,XBInput,XBMain,
  XBMemory,XBResource,XBFile,MG_Display,MG_DripText,ShadowRenderList,
  DisplayEffects,SG_Display,SG_FastInstanceDraw,SG_GraphicsDevice,
  SG_GraphicsDevice_Xbox}.md`
- **SG mesh database, movie player, render lists and surfaces**
  (`0x00162CCB`–`0x0016A9DF`, 247 functions; 2026-10-15):
  `src/SG/{SG_MeshDatabase,SG_MoviePlayer,SG_NormalizationCubeMap,
  SG_RenderList,SG_RenderSurface}.cpp`,
  `src/Matrix/xbox/Code/Graphics/SG_RenderSurface_Xbox.cpp`, and (no
  `__FILE__`, names guessed) `src/unknown/{SG_IndexBuffer,SG_RenderElement,
  SG_ParticleElement}.cpp`. 245 VALIDATED; std::sort `0x001699E5` FAILS only
  on ECX at its call to `_Sort` `0x00169735` (Ghidra takes `push ecx`, a
  local reservation, for a register argument; harness request: per-callee
  convention override); the sgRenderSurface_Xbox constructor `0x0016A721` is
  PARTIAL 99% (NULL texture/surface branches). Catch blocks `0x00163E4C`,
  `0x00164010`, `0x0016992B` are in `not_functions.d`. `MoviePlayer.h`: the
  `sgMoviePlayer_CRI` stub became `CRIMoviePlayer` (0x18 bytes) +
  `sgMoviePlayer_CRI`. Findings: `0x00169E11` copies one remapped surface into
  another (MG_Display.cpp renamed accordingly by the coordinator; its source
  is the remapped depth buffer `0x0032C53C`); a full particle batch writes its
  colour into slot 100 of the 100-vertex array `0x0033E9E4`;
  sgRenderSurface_Xbox never deletes its per-level surfaces; the stripper's
  index-buffer factory is a `return 0` stub in this build.
  Findings: `docs/findings/{SG_MeshDatabase,SG_MoviePlayer,
  SG_NormalizationCubeMap,SG_RenderList,SG_RenderSurface,SG_RenderSurface_Xbox,
  SG_IndexBuffer,SG_RenderElement,SG_ParticleElement}.md`
- **SG resource manager, backgrounds, textures, vertex buffers, weather**
  (`0x0016A9E0`–`0x00171942`, 226 functions + 9 generated; 2026-10-15):
  `src/SG/{SG_SX3ResourceManager,SG_SXBackground,SG_SXBackgroundObject,
  SG_SXChar_Export,SG_SXPrim,SG_SceneNode,SG_Texture,SG_VertexBuffer,
  SG_WeatherSystem}.cpp`, `src/Matrix/xbox/Code/Graphics/{SG_Texture_Xbox,
  SG_VertexBuffer_Xbox}.cpp` (SG_SceneNode and SG_ReserveBlock's placement
  in SG_VertexBuffer.cpp are guesses). All VALIDATED. `sgSceneNode` and
  `SX3WeatherSystem` are declared locally with the same layouts (the
  coordinator was re-validating `unknown/SG_Camera.h`'s range; to be unified).
  Original bugs: `sgTexture_Xbox::GetLevelData` loops forever for levels
  other than 0; the texture, cube and vertex-buffer destructors free nothing;
  the Xbox vertex data starts one byte into its allocation; `sgPackPosition`
  always packs zeros; `sgTexture_ToD3DFormat` returns its flags argument for
  unknown formats (the uninitialised result shares its stack slot). The pause
  bytes `0x00367768/9` and jitter offsets `0x00367760/4` are never written.
  `0x00170080` is both `~mgTextureProcedure_SpecularFalloff` and the
  out-of-line `~sgTextureProcedure` (folded). Clang emits a trap for an
  abstract class's deleting destructor, so `0x001700C8`/`0x001700E4` are
  written out by hand.

## Harness (`tools/emu/`)

- **observed** MSVC passes `bool` arguments as `setcc al; push eax`, so the
  upper 24 bits of the stack word are stale. `config/callee_types.tsv` lists
  callees with narrow arguments; only their low bits are compared.
- **observed** MSVC evaluates a nested call's arguments after pushing the
  outer call's later arguments, and sometimes schedules loads between a call
  and its `add esp, N`. Push counting now takes the caller's cleanup (right
  after the call, or a few neutral instructions later) as the exact argument
  count where available.
- **fixed** Float/double return values were never compared: Unicorn's
  `FP0` is physical register R0, not ST0 (= R[TOP]); only TOP was compared.
  Found by the RimTrace/suTimer work; fixed with a self-test, and every
  function re-validated.
- **fixed** The emulated FPU started with control word 0 (24-bit x87
  precision, all exceptions unmasked) and MXCSR 0; runs now start like a game
  thread: x87 0x027F (the CRT sets 53-bit precision, `_controlfp` call at
  `0x001FD85C`), MXCSR 0x1F80.
- **fixed** Arguments stored with `mov`/`fstp [esp+k]` into a reused
  outgoing-argument area (no pushes, e.g. consecutive `sin`/`cos` calls) were
  never compared; they are now counted.
- **fixed** String-content relaxation now applies only to the
  reconstruction's own literals (two original addresses with equal bytes,
  e.g. vftables sharing slot 0, hid a wrong vftable); `ret N` of a callee
  that ends in a tail call comes from its target; traps compare calls and
  memory without their address; merged `PON_REF` sections resolve every name.
- **changed** The harness hooks basic blocks instead of instructions
  (coverage per block, trimmed at the stop point): 10-100x faster; all 833
  previously validated functions re-validated identically.
- **fixed** Register saves pushed in the middle of a function were counted
  as arguments of the next call (agents masked them with `argmask`). The
  compared words are now capped by the arguments the callee's body reads
  (`Image.callee_arg_reads`); a value the callee never reads is unobservable
  (e.g. the line number passed to `operator new(size, file, line)`).
  Register-convention callees no longer compare ECX/EDX separately;
  `use=a,b` expands every fixture.
- **added** Stubs of constructors return ECX (MSVC constructors return
  `this`); `argmask` compares only the assigned bits of a partly
  uninitialised argument; a spec error in one file no longer stops other
  validations.
- **fixed** The cap on compared argument words (`Image.callee_arg_reads`)
  lost the stack depth after an indirect call and then silently ignored
  later `[esp+k]` argument reads, so some callees got a cap of 0 and no
  arguments were compared (found by the MoviePlayer agent:
  `MoviePlayer_SetGameSoundPaused` `0x0003DBBA`). The depth now continues
  through unknown callees: MSVC's cleanup (`add esp, M` or `pop ecx`, often
  merged over several calls) decides caller- or callee-cleaned; undecided
  cases assume the callee popped everything pushed for it (over-estimating
  reads, never under). Aligned frames (`mov ebx, esp; and esp, -16`) read
  arguments through `ebx`; a lost depth with no frame register now means
  "unknown" (compare all). 92 callees changed (all up, or to unknown); the 18
  validated functions calling them stay VALIDATED; harness self-test passes.
- **fixed** Argument counts of calls in the original (`Image.push_counts`):
  room made with `sub esp, N` and filled with `mov`/`fstp [esp+k]` (a Vec3 or
  double passed by value) reset the tracker, so e.g. the 14-word calls of
  `0x0008CBAB` compared 4 words; it now counts as N/4 pushed words. Words
  pushed for an indirect callee-cleaned call (virtual thiscall) stayed on the
  tracked stack and were later "disowned", so such calls often compared no
  arguments; the cleanup analysis of indirect calls now decides, and pushes
  of a callee-saved register are taken as saves (the first as many as the
  function pops) rather than arguments. 153 validated functions changed
  counts (206 up, 21 down, all down cases register saves); all re-validate.
- **added** Callees that never return (`config/noreturn.tsv`) end the run at
  the call: `CThread::threadProc` (ends in `ExitThread`) and the two
  `vector::_Xlen` throw helpers (`0x001161C8`, `0x00171D47`) now validate.
  `deref=callee:index:bytes` (and `config/deref.tsv`) compares what a pointer
  argument points to at the call (objects built in the frame were compared
  only as relaxed pointers; e.g. throwing `out_of_range` instead of
  `length_error` passed). `build.py` now keys objects on the contents of the
  source and its included headers (a mutated file restored with an older
  timestamp had reused the mutant's object) and skips iCloud conflict copies.
- **fixed** Float-returning stubs could not run (their code page overlapped
  the sentinel mapping), and returned a value chosen by call position only;
  they now return per-seed values, including non-float doubles.
- **added** (2026-10-14) `stub=callee:f{...}` (ST0 of float-returning stubs),
  `deref=` targets `index@offset`, `ecx`/`edx[@offset]` and `*0xADDR` (memory
  at call time), and `shallow=callee` (the callee's own body runs, its
  callees are stubbed and recorded). Existing specs are unaffected: all
  validated functions re-validate identically.
- **fixed** (2026-10-14) `Image.push_counts`: a thiscall/fastcall callee that
  returns with a plain `ret` and reads no stack arguments (MSVC pops a
  thiscall's stack arguments with `ret N`) took the words pushed before it,
  e.g. `push handle; call GetZone; push eax; ...; call StartParticle; add
  esp, 0x1C` gave StartParticle 6 of its 7 words, and 1 when a second such
  call (GetWeaponFX) intervened. Such callees now own no pushes (cdecl callees
  keep words they never read: `push 1; call Stub_000187A3` with a deferred
  cleanup). 161 functions changed counts (165 call sites up); the 79
  validated ones re-validate (WeaponScript's gun script `0x0003175A` was
  being rewritten at the time).
- **fixed** (2026-10-14) A `shallow=` callee that tail-jumps into another
  shallow callee left two pass-through frames with one return address, and
  the caller's next block was taken for a call (`LouieManager::ReleaseFocus`
  `0x001459D3`: Pop jumps to RemoveHead). Both frames now end at that
  address; ReleaseFocus validates.
- **fixed** (2026-10-14) `Image.push_counts`: an argument slot reused for a
  later call (`push ecx; movss [esp], xmm0; call 0x000E3853; fstp [esp];
  push 1; push x; call 0x000CADE2` popping 3 words) was taken away from the
  first call (0 words compared); a store into a word an earlier call took
  now leaves that call's count and frees the word. Words stored at `[esp]`,
  `[esp+4]`, ... since the previous call count as arguments even when a
  cleanup is found (`fstp qword ptr [esp]; call sqrt; pop ecx; ...; pop ecx`).
  61 call sites in 44 functions went up (none down); the 21 validated ones
  re-validate.

- **fixed** (2026-10-14) The reconstructed object (`RECON_BASE`
  `0x60000000`) was mapped only in the reconstruction's machine, so a random
  pointer from a "small"/"random" seed landing there read code bytes in one
  build and lazily filled memory in the other (a false failure in
  `SX3AIFactionController::UpdateBlocks`). It is now mapped in both (the
  original cannot run it: it is not in its allowed code); this can only remove
  differences that came from the asymmetric mapping.
- **fixed** (2026-10-15) `rdtsc` read the host clock, so the two builds read
  different counters. It now returns a per-seed counter (seeded start, seeded
  step per read) through Unicorn's RDTSC instruction hook (the core supports
  it; the Python binding does not wrap it, so `Machine` registers it with
  CPUID's callback type). `XB_ReadTimeStamp` `0x00155A94` and
  `sgSwapCallback` `0x001608DF` validate (a mutant fails); harness self-test
  passes.
- **added** (2026-10-15) `out=`/`deref=` WHERE may name an argument register of
  a /GL custom-convention callee: `out=0x000BB581:esi@0:float` writes through the
  result pointer the original passes in ESI (the reconstruction's first stack
  word). Such callees' argument indices count their register arguments first (as
  the compared call does); a register other than ECX/EDX that the callee does not
  take is a spec error. SX3Critters' `0x000BE3B3`, `0x000BF273`, `0x000BF672`
  (PARTIAL) are VALIDATED with new specs (mutants fail).
- **fixed** (2026-10-15) The words compared at a call of a custom-convention
  callee were capped by its stack reads only, dropping its register arguments:
  e.g. `0x00046BEE`, `0x000AFEA3`, `0x00155C8D` (no stack reads) never had their
  register arguments compared, `0x0015F674` not its three stack words. The cap
  now adds the register arguments; the 23 validated callers re-validate.
- **fixed** (2026-10-15) `out=` entries of one call with a random kind (`float`,
  `int`, ...) all got the same value (x = y = z of a Vec3, sine = cosine). They
  now draw per entry; `{...}` lists of one call still share the draw (aligned
  tuples, used by SX2AI). This exposed swapped sine and cosine in the y and z
  steps of `Mat4_RotateRowsXYZ` `0x00068156` and `Mat4_RotateColumnsXYZ`
  `0x000682C8` (AnimEd/Skeleton.cpp): the original multiplies `m[-4]` by the
  first output of the second `Sk_SinCosDegrees` call; fixed, VALIDATED (they
  passed before only because both outputs were equal).
- **added** (2026-10-15) Compiler-generated functions listed with an address in
  `config/generated_functions` are bound to the original like PON_FUNCs (no
  validated function ran one inline). The adjustor thunks `0x0010B38D` /
  `0x0010B653` (clang's `??_E...@@W7AEPAXI@Z`; `stub=...:this` compares the
  adjusted ECX through EAX) are VALIDATED generated functions of
  SX2CharacterRigidBody.
- **fixed** (2026-10-15) `execute=`: the "__EH_prolog trap" (XBMemory) was a
  kernel import (RtlInitializeCriticalSection below `operator delete`) running
  into the int3 page. Stubbing such imports by default let CRT error paths run on
  past their first kernel call and write stack-dependent values (false failures in
  ~15 functions), so the run still stops there unless the spec names the import
  in `stub=`. The reconstruction's calls of an executed or shallow
  custom-convention callee now get their leading stack words in its registers
  (stack and callee-saved registers restored after), e.g. `execute=0x000C0A94`.
- **added** (2026-10-15) XMM registers in custom conventions
  (`xmm4,xmm2,xmm5->xmm0`): a tested function gets its float arguments in XMM
  registers and its XMM0 result is compared with the reconstruction's ST0 (which
  must hold exactly that float); stubs compare XMM arguments (low 32 bits) and
  return in XMM0 (and ST0 for the reconstruction); executed callees are
  translated. `Level_Ease` `0x000C5DDB` (Level3D2.cpp) is reconstructed and
  VALIDATED; its callers `0x000C5EAC` / `0x000C6A0A` call it directly instead of
  an inline-asm wrapper (VALIDATED).
- **added** (2026-10-15) `stub=` on a transparent helper (`fabs`, `memcmp`,
  `strcmp`, ...) stubs it in that test (it was ignored silently; 6 validated
  specs had one and re-validate).
- **added** (2026-10-15) `config/callee_conventions.tsv` (+ `.d`) corrects
  Ghidra's calling convention of a callee. std::_Sort `0x00169735` is cdecl (its
  `push ecx` reserves locals), so std::sort `0x001699E5` (SG_RenderList.cpp) no
  longer compares ECX: VALIDATED.
- **added** (2026-10-15) `ptr` inside value lists: `{0|ptr|ptr}` gives NULL or a
  fresh block per argument or stub call (a fixed address in a list hands one
  block to every call).
- **changed** (2026-10-15) A spec key holding one value (`conv`, `this`, `args`,
  `ret`, `seeds`) given twice is an error (a second `args=` used to replace the
  first: captureWave compared 5 of 15 arguments). 13 specs now fail to parse:
  `0x00017DEF`, `0x00017E3F` (LevelScript_B13.cpp), `0x000223F8`, `0x00022D7B`
  (CharacterScripts.cpp), `0x000AF568` (SX2Actor.cpp), `0x000CABB9` (NP3.cpp),
  `0x000FCBD8` (SX2CharacterController.cpp), `0x00155278` (SF_MemoryCard_Xbox.cpp)
  with two `args=`; `0x000697FE` (Skeleton.cpp), `0x000FE9E3`
  (SX2CharacterController.cpp), `0x0015053E`, `0x001505F7`, `0x00150D49`
  (MeshMender.cpp) with two `seeds=` (the last one was used; `0x000FE9E3`,
  `0x0015053E`, `0x00150D49` still validate with it).
- **changed** (2026-10-15) `tools/build.py`: `-mstack-probe-size=1048576`, no
  `__chkstk` for frames over 4 KiB (the original has none). All sources compiled
  with and without it: only LoadSaveManager's `0x0003CD7B` / `0x0003D056` change
  (`-mno-stack-arg-probe` would also change an inalloca argument area in
  SX3Critters); both re-validate. LoadSaveManager's own `_chkstk` and the
  shrunk 4 KiB array of SX2CharacterRigidBody's `Reset` are no longer needed.
- **changed** (2026-10-15) A seed where both builds reach the lazy-page limit is
  inconclusive (it passed with nothing compared). The limit stays 8192 pages:
  legitimate seeds use up to 5378 (Louie `0x00141D69`, 48 s per build), so a
  lower limit would cut them; reaching it still takes minutes (Unicorn's
  `mem_map` slows down with the number of mapped regions).
- **checked** (2026-10-15) Every validated function whose spec uses `out=`, `stub=`, `deref=`,
  `execute=` or `shallow=`, every caller of a custom-convention callee and every
  custom-convention function (4058) re-validated with the final `tools/`
  (`--no-record`): 4051 keep their recorded status, the other 7 are the
  repeated-key specs above. Harness self-test: 63 passed (16 new tests).
- **added** (2026-10-17) `poll=0xADDR:v1/v2/...`: successive reads of a dword see
  successive values (a read hook writes the next one; the last stays), for wait
  loops on a counter an interrupt advances. `SwapBackBuffer` `0x00161208`
  VALIDATED.
- **added** (2026-10-17) `guard=0xADDR[-0xEND]`: write-protected pages; the first
  write into them stops the run as a trap (`trap: ('guard', page)`), so calls and
  memory up to it are compared. `SX3PostFX_Fan` `0x000A9A25` (a ring loop of
  2^31 + 1 iterations) VALIDATED.
- **added** (2026-10-17) `stub=callee:k1/k2/...`: the callee's n-th call returns a
  value of kind kn (the last stays). The render surface constructor `0x0016A721`
  fails two particular allocations: VALIDATED.
- **checked** (2026-10-17) The three options are opt-in (no existing spec uses `poll`,
  `guard` or a `/` in a stub kind). Harness self-test: 67 passed (4 new mutants
  for the three functions).

## Coordinator status (2026-10-17)

State: **8,491 of 8,491 game functions VALIDATED, 100.00% of the code bytes
(1,478,536)**. The scope grew from 8,405 functions (1,469,740 B) by the 79
override-only functions now counted and 7 functions found by the byte audit
(see Function discovery). The three PARTIALs of 2026-10-15 are VALIDATED with the
new harness options `poll=`, `guard=` and per-call stub kinds (see Harness).
Every byte of the game region is a validated function, a switch table, padding,
or one of the 22 EH catch funclets left outside the scope (1,763 B; they run
only during exception dispatch).

Final check (2026-10-17, after the cleanups below): every function of the scope
re-validated with the final `tools/` (8,479 in one `-j 7` run, 1 h 19 min; the 12
of SX2AnimPlayerCallback.cpp separately): all 8,491 recorded VALIDATED at 100%
coverage, each with the spec its source holds now. Harness self-test: 67 passed.

The REA refresh planned on 2026-10-15 was not needed for the scope (the function
database now takes override-only functions from the overrides) and was not run;
`config/names.tsv`, `config/function_seeds.tsv` and
`config/function_seeds_extra.tsv` are regenerated, so a future refresh seeds the
new functions and no longer seeds switch tables.

Cleanups of 2026-10-17 (the 2026-10-15 list):
- **done** LoadSaveManager's own `_chkstk` removed (its 0x297C/0x2970-byte frames
  are a plain `sub esp` now); SX2CharacterRigidBody's `Reset` `0x0010BBAE` has its
  original 64-matrix array again (0x1000 bytes; frame `sub esp, 0x1188`, array at
  `ebp-0x1190`). `IsFileCorrupt` compares the slot it passes through ECX
  (`deref=`; a wrong slot passed before). 134 functions VALIDATED. A store of a
  wrong pointer into the frame (`pose + 1`) still passes: pointers into the
  function's own frame are relaxed by design.
- **done** Level3D2's sound tests: `Level_SoundFade` `0x000C5469` runs
  `Level_SoundCurve` `0x000C0A94` for real (`execute=`; gains either side of both
  clamp limits, NaN), all 18 clamp mutants fail; the 3 that survive (`>=` for
  `>`, a dropped `else`) behave identically (the limit is stored either way).
  `Level_UpdateSoundObjects` runs `Level_UpdateSoundAudible` with `shallow=`, so
  the audible flag really changes; stubs of the start, fade and adoption helpers
  write what the callers read back. [Level3D2](findings/Level3D2.md)
- **done** One declaration each of `sgSceneNode` (`src/SG/SG_SceneNode.h`) and
  `SX3WeatherSystem` (`src/Matrix/Shared/Rendering/SX3WeatherSystem.h`,
  `src/SG/SG_WeatherSystem.h`); SG_RenderList's five PON_REFs of MSVC's
  vcall thunks are gone (the methods are bound by their mangled names). 275
  functions of the including files VALIDATED. Follow-up: gameRimExeGlobal's
  `RimWeather` was the same class (its `Start` returns a full BOOL in EAX: both
  weather classes now declare it so); MG_Display, SX2Game, MG_DripText,
  DisplayEffects, SG_GraphicsDevice_Xbox and SG_Display use the shared headers
  instead of local aliases (`sgIsPaused` / `sgViewportJitter_IsOn` return `u8`:
  every caller tests AL). 625 functions of the 12 files VALIDATED.
- **fixed** `validate.py -j`: the workers' block-buffered output merged result
  lines (two functions seemed to print nothing); output is line-buffered now.
- **done** SX2AnimPlayerCallback `0x000B65AB` (spec only): trigger test 6 gets
  planes whose distances land between 150 and 160 (a `limits` fixture), 0x47
  non-exact float offsets, the heading stub `0x000680A4` values with more than
  float precision. The 160 -> 150 limit, both re-associations of 0x47's sums and
  0x26's heading subtraction in SSE now fail. 0x26's `t.x - ai.x` in SSE cannot
  fail and is equivalent: a difference of two floats rounded to 53 bits, then to
  24, equals the difference rounded once (53 >= 2 x 24 + 2); only NaN payloads
  could differ, and Unicorn applies the x87 NaN rule to SSE too. VALIDATED,
  18,432 seeds (a full run takes ~30 minutes, not hours).
  [SX2AnimPlayerCallback](findings/SX2AnimPlayerCallback.md)

## Coordinator open items (end of 2026-10-15)

(Superseded by the status above: the three PARTIALs and the inventory refresh are
done; the cleanups below are tracked in the 2026-10-17 status.)

State: 8,402 of 8,405 game functions VALIDATED, 99.90% of the code bytes
(1,468,293 of 1,469,740; `python3 -I tools/workqueue.py`). The final
coordinator run of 2026-10-15 re-validated every PON_FUNC and generated
function (8,483 entries) with the final tools/: 8,480 VALIDATED, 3 PARTIAL;
`SX2AnimPlayerCallback` `0x000B65AB` (18,432 seeds, hours per run) was
validated in its agent's own run instead, with the same final tools/ (last
changed 15:19, its result recorded ~15:50). No agent is running and no claim
is active. Everything is committed and pushed.

Not VALIDATED (all PARTIAL, all harness-bound):
- `SX3PostFX_Fan` `0x000A9A25` (99.3%): `0x000A9B4D` needs rings >= 2^31,
  i.e. 2^31 loop iterations (instruction limit 2,000,000); 10 of 160 seeds
  time out alike in both builds.
- `sgGraphicsDevice_Xbox::SwapBackBuffer` `0x00161208` (97%): the vertical
  blank wait re-reads `0x00328328` with no call in the loop. Needs a harness
  option giving successive values for successive reads of one address
  (`poll=0xADDR:v1,v2,...`; reads `last, last, last+1, last+3, last+4` with
  `last` = `0x0032C534` cover every exit).
- `sgRenderSurface_Xbox::sgRenderSurface_Xbox` `0x0016A721` (99%): the
  branches for a NULL level texture or surface allocation are not reached
  (try `stub=` on the allocators now that `{0|ptr}` lists work).

Next session:
- Rebuild names/seeds and refresh REA (`tools/refresh.py`) so `0x00158315`
  (letterbox bars, split from RenderScene in `function_overrides.d/
  MG_Display.tsv`) and other split or seeded functions enter the inventory;
  then reconstruct what appears.
- The three PARTIALs above (`poll=` for SwapBackBuffer).
- Owner cleanups the harness changes allow: LoadSaveManager's own `_chkstk`
  and SX2CharacterRigidBody's shrunk 4 KiB array are no longer needed
  (clang builds with `-mstack-probe-size=1048576`); Level_SoundFade could use
  `execute=0x000C0A94`; unify `sgSceneNode` / `SX3WeatherSystem` (declared
  locally in the SG resource files) with `unknown/SG_Camera.h`; SG_RenderList
  still binds vcall thunks with PON_REF (the NP3 pass removed that pattern).
- Mutation survivors worth a stronger test: SX2AnimPlayerCallback's trigger
  limit (160 vs 150), command 0x47's re-associated sums, command 0x26's x87
  subtraction; Level3D2's `0x000C5469` gain clamp (now that executed
  register-convention callees work, run Level_SoundCurve for real).
- Harness requests still open: `deref=` reads one level only; executed CRT
  math runs into the CRT error path on NaN unless stubbed; a seed reaching
  the lazy-page limit is inconclusive but takes minutes.

Done on 2026-10-15 (details in the TU list and the Harness section above):
CIMS; NoisePilot3 parts 2, back end and front end; the rest of the level
file; SG mesh database / movie player / render lists and surfaces; SG
resource manager / backgrounds / textures / vertex buffers / weather; the
actor system after SX2Actor.cpp (SX2AnimPlayerCallback.cpp); SkAI_RunEvents;
the three critter PARTIALs; Level_Ease; the adjustor thunks; harness:
deterministic rdtsc, register and XMM conventions in `out=`/`deref=`/custom
conventions, per-entry float `out=` values (which exposed swapped sine and
cosine in `0x00068156`/`0x000682C8`), callee convention overrides, repeated
spec keys are errors (13 specs fixed), no `__chkstk`.

NoisePilot3 naming pass (done 2026-10-15, all 1858 NP3 functions
re-validated): `0x000D372A` is `CNP3Preset::unloadData` (`0x000D353E`
`unload`, `0x000D3F1D` `shutdown`); CNP3Instance slots 12/19 are
`setReverbWetness`/`setDopplerFactor`; `CNP3ReverbMan` was a slip for
`CReverbMan`, whose `setIsPaused` is the counted `setIsEnabled`; bank
commands 2/3 are `batchWaveLoadBegin`/`End`; performance commands
8/7/9/10 are `activateReverb`/`deactivateReverb`/`setReverbType`/
`setReverbWetness` (so `CNP3::pauseAll` switches the reverb off while
paused); sample instance `+0x7C` is the source index. View classes in
`NP3Views.h`, `ChainInstances.h`, `NP3MiscMan.h` and `IMS.cpp` replaced by
the real headers; free-function aliases of members and 11 PON_REFs that
bound vcall thunks removed. [NP3](findings/NP3.md)

## Open questions

Answered since the first day (2026-10-12):

- The actor field disagreement: `SX2Actor.h` settles `+0x1A0` as the actor's
  level zone and `+0x3C0`/`+0x3C4` as health and its cap
  ([SX2Actor](findings/SX2Actor.md)).
- `main` and its frame loop: [XBMain](findings/XBMain.md) (`main` `0x0015672D`),
  the per-frame loop `SX2GameMain` in [SX2Game](findings/SX2Game.md).
- File formats: `.lvl_3` and `.mmp_63` (level streams and their memory maps)
  in [SX3ResourceManager](findings/SX3ResourceManager.md), `.WAD` and `.dfu` in
  [WadFile](findings/WadFile.md), `Resources.xpr` in
  [XBResource](findings/XBResource.md).
- Functions mapped to source files: every game function now lives in a source
  file (`__FILE__` paths mirrored under `src/`, the rest in `src/unknown/`).

Still open (outside the reconstruction scope):

- Confirm the contents of `DOLBY` (APU DSP microcode?) and `PSFD*` (CRI Sofdec
  player?): XDK/middleware sections, not Shiny's code.
- Names: many classes and members have descriptive names only (no RTTI or
  strings); the original file of each `src/unknown/` file.
