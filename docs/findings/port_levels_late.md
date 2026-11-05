# Late levels on the Mac port (agent lv-late, 2026-11-05)

Levels: B9_Teahouse, B9_Teahouse_Part2, B9_Chinese_Market, B9_Movie_Theatre, B10_Big_Brawl,
B11_Great_Hall, B11_Endless_Chambers_A/B/C, B12_Television_Superstore, B12_Old_Church,
B12_Senate_Floor, B12_5_Bane, B13_Crater, B13_Street, B13_Canyon, B13_Building_Interior, B13_Sky,
B13_Mega_Smith, Credits.

Build: `~/tools/pon-port/agents/lv-late` (full build of the tree at 16:00, host rebuilt at 16:35 for
lv-b5's `rimscan` / `finish` / `nextlevel`). Runs: `~/tools/pon-port/agents/lv-late/runs/L_<level>`
(tools/port_level.py, `PON_MOVIE_SKIP=2`), `O_<level>` (observation runs: `runs/observe.py`, the level
loaded as port_level.py does, then a shot every few seconds with no input or a chosen button, GamePointers
flags / player +0x88 / letterbox / pause logged). Batch summaries `runs/batch.log` (`runs/batch.sh LEVEL...`).
`runs/newmis.sh RUN` lists indirect-call signature mismatches and once-lines not seen in the 2026-11-03
B1-B5 runs.

## Results (first pass, build lv-late, 2026-11-05 16:02-16:55)

Every level: loads from Level Select (or the current-level poke), no wasm trap, no missing function, no
guest assert, no new [FLOAT MISMATCH] (only the benign 0x001B4AD0), 30.0 fps median.

| Level | Control after | Moved | What the run saw |
|---|---|---|---|
| B9_Teahouse 12/0 | 12 s (movie B8_Trns_B9_024) | 1486 u | Seraph fight, hint "Vary your attacks to break down Seraph's defenses" |
| B9_Teahouse_Part2 12/1 | 24 s | 1852 u | Seraph fight; the scripted play loses ("you are not the One we seek": expected) |
| B9_Chinese_Market 12/2 | 23 s | 1648 u | pole fight above fire, smoke, Seraph |
| B9_Movie_Theatre 12/3 | 39 s | 1188 u | fight with Seraph on the stage in front of the screen (in-world movie `serpahfight_256.sfd` 256x128), audience comments as subtitles; the fighters change costume (see below) |
| B10_Big_Brawl 13/0 | 5 s (movie B9_Trns_B10_025) | 3252 u | Burly Brawl, 6+ Smiths |
| B11_Great_Hall 14/0 | 4 s (movie B10_Trns_B11_27) | 2072 u | the Merovingian's men; Neo killed while idle -> "Mission failed" -> RELOAD LEVEL reloads it (movie again) |
| B11_Endless_Chambers_A 14/1 | 2 s | 2830 u | corridors and doors (door prompt), 77 actors, none near |
| B11_Endless_Chambers_B 14/2 | 31 s | 1186 u | crosses on the walls, no enemy near |
| B11_Endless_Chambers_C 14/3 | 40 s | 2571 u | the armoury hall, Persephone's portrait on the HUD |
| B12_Television_Superstore 15/0 | 41 s (movie B11_Trns_B12_028) | 1975 u | corridors with Morpheus, a wall of TVs showing Smith's face |
| B12_Old_Church 15/1 | 19 s | 2210 u | no enemy near in 30 s of play |
| B12_Senate_Floor 15/2 | 94 s (cutscene) | 3693 u | staff fight with agents on the stairs, Morpheus and the Keymaker on the HUD |
| B12_5_Bane 16/0 | never (see below) | - | an 81 s in-engine cutscene (Bane on the ship, the golden "fire" vision); then the game itself loads B13_Street 17/1 (movie B12_Trns_B13_30) |
| B13_Crater 17/0 | 13 s | - | Smith ("My power has grown as well Mr. Anderson!"); Neo killed while idle -> "Mission failed" -> RELOAD LEVEL loads **17/4 B13_Sky** (see below) |
| B13_Street 17/1 | 47 s | 2631 u | rain, rows of Smiths along the street, fight |
| B13_Canyon 17/2 | 4 s | (flight) | flying chase between the skyscrapers; at +76 s the level ends itself: cutscene, then **17/3 B13_Building_Interior** loads, control there |
| B13_Building_Interior 17/3 | 2 s | 3899 u | Smith fight in a warehouse, brick wall damage |
| B13_Sky 17/4 | 2 s | (flight) | flying fight with Smith above the city, cutscenes (debris, dark sky) |
| B13_Mega_Smith 17/5 | 4 s | (flight) | the giant Smith, Neo flying around him |
| Credits 19/3 | - | - | with A pressed every 2 s (the levels script) the credits end after ~12 s and the front end comes back (A skips them). Without input (`O_Credits2`): the credits scroll for 355 s (green code backgrounds, "Written and Directed by: The Wachowski Brothers", the studio lists, "www.shiny.com / www.atari.com"), then the game itself requests 19/2 and the GAME MENU (Continue Game, Level Select, Extras, Quit) comes back. Works. |

## Level-to-level hand-over (lv-b5's `--finish-chain`)

How the late beats chain in normal play (the levels' own REQUESTLOADLEVEL, run by `finish`):

| From | Script that ends it | To |
|---|---|---|
| B9_Teahouse 12/0 | `b9_teahouse\RIM_SeraphDead` | 12/2 B9_Chinese_Market |
| B9_Chinese_Market 12/2 | `b9_chinese_market\Seraph_lose` | 12/3 B9_Movie_Theatre |
| B9_Movie_Theatre 12/3 | `b9_movie_theater\B9_Theatre_Neo_Wins` | 12/1 B9_Teahouse_Part2 |
| B9_Teahouse_Part2 12/1 | `b9_teahouse_part2\RIM_SeraphDead` (SetFlagC0, BlackoutOn) | 13/0 B10_Big_Brawl via the chapter end 19/1 |
| B10_Big_Brawl 13/0 | `B10_Big_Brawl\Player_Wins` | 14/0 B11_Great_Hall via 19/1 |
| B11_Great_Hall 14/0 | `B11_Great_Hall\RIM_NextLevel` (also `RIM_NeoDead`: 14/0, the restart) | 14/1 B11_Endless_Chambers_A |
| B11_Endless_Chambers_A 14/1 | `B11_EndlessChambers_A\NIM_B11_CHAMBERS_OUTRO` (frame 571) | 14/2 |
| B11_Endless_Chambers_B 14/2 | `b11_endlesschambers_b\RIM_levelConnection` (also `RIM_NeoDead` 14/2) | 14/3 |
| B11_Endless_Chambers_C 14/3 | `b11_endlesschambers_c\RIM_LoadNextLevel` (also `RIM_NeoDead` 14/3) | 15/0 B12_Television_Superstore (direct, no chapter end) |
| B12_Television_Superstore 15/0 | `b12_television_superstore\NIM_B12_TV_Exit_To_Church` | 15/1 B12_Old_Church |
| B12_Old_Church 15/1 | `b12_old_church\B12_Church_To_Senate` (also `Neo_Dead` 15/1) | 15/2 B12_Senate_Floor |
| B12_Senate_Floor 15/2 | `b12_senate_floor\B12_SF_When_Smiths_Attack` (frame 568) | 16/0 B12_5_Bane via 19/1 |
| B12_5_Bane 16/0 | (its own cutscene, 81 s, no `finish` needed) | 17/1 B13_Street |

So beat 9 is played Teahouse -> Chinese Market -> Movie Theatre -> Teahouse Part 2 (the load point
numbers are not the play order). Every hand-over above ran without a stall in `runs/F_B9` (build of
16:00); the chapter end (19/1: "Saving...", then the upgrade ring) rendered.

Beat 13 (`runs/F_B13`, from B13_Street, every hand-over without a stall or trap):

| From | Script that ends it | To |
|---|---|---|
| B13_Street 17/1 | `b13_street\Player_Wins` | 17/2 B13_Canyon |
| B13_Canyon 17/2 | `b13_canyon\Rim_Neo_Wins` / `Rim_Smith_Wins` (both) | 17/3 B13_Building_Interior |
| B13_Building_Interior 17/3 | `b13_building_interior\SmithDefeated` | 17/4 B13_Sky |
| B13_Sky 17/4 | `b13_sky\NeoLoses` / `SmithLoses` (both; `Rim_EndCondition` 17/4 restarts) | 17/0 B13_Crater |
| B13_Crater 17/0 | `b13_crater\RIM_LevelStart` frame 100 (also `B13_Crater_Jurassic_Smith_Creation`) | 17/5 B13_Mega_Smith |
| B13_Mega_Smith 17/5 | `b13_mega_smith\EndCondition` | 19/3 Credits, then the front end |

So the play order of beat 13 is Street, Canyon, Building Interior, Sky, Crater, Mega Smith, Credits.
Crater and Building Interior have no chapter because they are mid-chapter parts (Canyon's and Sky's):
dying in the Crater and choosing RELOAD LEVEL reloads 17/4 B13_Sky (seen in the first pass), the
start of its chapter; that is the game's own choice, not a port problem.

## Trap after Senate Floor -> chapter end -> Bane -> Street (fixed, see "Root cause" below)

Seen 3 times out of 6 on the normal story path (`runs/F_B12`, `F2_B12`, `F4_B12` failed; `F5_B12`,
`S1`, `S2` passed; S1/S2 are the same path in a hand-written script, `runs/scripts/senate_street*.txt`):
- B12_5_Bane (reached through the chapter end 19/1 from B12_Senate_Floor) loads B13_Street itself as
  usual, but Street's transition movie `B12_Trns_B13_30` is never queued (no `criMwPly_Create`); the
  screen stays completely black for ~135 s (frame dumps `runs/F4_B12_dump`, frames 6800-10800), then
  Street's intro cutscene and control come (184 s after the load instead of 45 s);
- in Street the rows of Smiths (and some ground patches) are drawn plain white
  (`runs/F_B12/next3_control.png`, `runs/F2_B12/next1_control.png`; correct in the first pass and
  `F3_Bane`);
- when Street ends (`finish`, its own `Player_Wins` -> 17/2) the unload traps: `SX2UnloadLevel` ->
  `SX3ResourceManager::Reset` -> `UnloadAllClusters` -> `UnLoadCluster` -> `SU_LinkList<SX3ActorEntry>::DeleteNode`
  -> `SX3ActorEntry::~SX3ActorEntry` (0x0014ABA7): "indirect call to 0x00000000", i.e. the virtual
  destructor of an actor entry's `ResActor +0x4C` object whose vtable (or pointer) is 0.
- Level Select -> Bane -> Street (`F3_Bane`, the first-pass `L_B12_5_Bane`) and Level Select -> Street
  (`F_B13`) were fine every time; so are all the other hand-overs.
- Not the movie hold flag (0x002EEBB0, RIM GLOBAL 0x17, never cleared in the original either): 0 in
  `F5_B12`. In the good runs the exclusive movie is queued by Street's own Louie file ~1.1 s after the
  level starts (`Q_Bane`: queue 0x002EEBB4 gets texture 0x82888070, value = the LouieFile).
- All three failures were `tools/port_level.py --finish-chain` runs without per-frame logging; the
  hand-written scripts S1-S4 (same path, `runs/scripts/senate_street*.txt`) and F5 (chain + `watch 150`)
  passed: timing-dependent. Good runs list 9 resource-manager actor entries in Street, all with their
  object (`actors -1`, below).
- What only this path does (found by a diagnosis subagent, to be checked): the chapter end 19/1
  (`RpgInterface.cpp`) calls `SX3ResourceManager::PreloadNextLevel` (0x0014D25A) every frame, so Bane is
  the one level here that starts from *preloaded* blocks (heap 1 at fixed offsets, async reads, worker
  actor loads, `m_reloading` in `Reset`). The worker loaders in `SG_SX3ResourceManager.cpp`
  (`WorkerThread_LoadActor` 0x0016BA27, `LoadMaterials`, `LoadClusterGeometry`) silently give up when
  `SXAlloc_MemAlignInHeap` returns memory below 0x80000000 (`!XBMem_IsVirtual`): a failed `captureAt`
  in heap 1 (a preload block of Bane still occupying Street's offset) would explain all three symptoms
  (materials -> white Smiths, Street's Louie movie texture -> no movie, an actor library -> entry without
  its +0x4C object -> the trap). Cheapest check: the one-shot warning flags `s_warnAllocFailed`
  0x002CEE46, `s_warnAllocAtFailed` 0x002CEE47 (cleared at the first failed allocation) and
  0x002D8728 / 0x002D8729 (preload size / miss warnings) at Street's start in a bad run vs a good one
  (`runs/scripts/senate_street4.txt` watches them).
- Status at the end of the session: **not reproduced in the last 7 runs** (S1-S4, F5, and with the
  coordinator's guest-thread preemption build (cdac692) F6 and F7, F7 being exactly F4's command). In the
  good runs the one-shot warning flags stay set (0x002CEE44 = 01010040, 0x002D8728 = 0101: no failed
  heap allocation, no preload warning). The three failures happened between 17:41 and 18:19 while
  several agents were building in parallel (CPU load): a race that needs slow host threads is likely.
  Reproduce: `runs/run1.sh NAME B12_Senate_Floor --no-play --finish-chain 2 --seconds 900
  PON_MOVIE_SKIP=2` (signs: no `B12_Trns_B13_30` movie line after "now 17/1", control in Street ~270 s
  after Bane starts instead of ~130 s, then the trap at `finish 2`); with a failure in hand, read the
  flags above at Street's control and `actors -1`.
- Debug aid added: script command `actors -1` lists the resource manager's actor entries
  (`g_resourceManager` 0x0030FDE8 +0xA8) with their ResActor +0x4C object and its vtable, marking
  entries without one.

### Reproduced on a slowed game (coordinator's experiment, 19:00-20:00)

- Only the game slowed: `~/tools/pon-port/agents/lv-late-bg/PathOfNeo` is a wrapper that runs the
  lv-late build under `taskpolicy -c utility` (`-c background` was too slow: scripted button presses
  were missed). `runs/run_bg.sh NAME [ENV]` runs F4's command (`--finish-chain 2` from Senate,
  `PON_MOVIE_SKIP=2`) on it, with `runs/scripts/warnflags.txt` (SXAlloc warning flags every 900 frames),
  `runs/streetwatch.sh` (samples the game 20 s after Street loads when its movie has not started).
  Results in `runs/bg_results.txt`:

| Run | Preemption | Street movie | Trap at Street's end | 0x002CEE44 (good: 01010040) |
|---|---|---|---|---|
| BG0_1u | off (`PON_PREEMPT=0`) | no | yes | 00000040 |
| BG0_2 | off | yes | no | 01010040 |
| BG0_3 | off | no | yes | 00000040 |
| BG1_1 | on | yes | no | 01010040 |
| BG1_2 | on | yes | no | 01010040 |
| BG1_3 | on | no | yes | 00000040 |

- **Preemption does not fix it** (BG1_3 fails the same way; in the preemption runs the watchdog fired
  only during boot and Senate's load, never around 19/1, Bane or Street).
- The sample during the black screen (`BG0_1u/black_1.txt`, `black_2.txt`) shows **no wait**: the main
  thread renders frames (BeginScene, SwapBackBuffer, WaitVBlank), the worker, loading-screen, CDiskMan
  and XBFile threads sleep or wait idle. The black ~135 s is the game's own timeline running without
  the resources, not a poll loop.
- The deciding event is earlier: in every failing run `s_warnAllocFailed` (0x002CEE46) is already 0 at
  the first watch after Bane starts (frame 4500, ~14 s into Bane), i.e. an `SXAlloc_HeapAlloc` heap
  capture failed during the 19/1 -> Bane switch or Bane's load; `s_warnAllocAtFailed` (0x002CEE47, a
  failed `captureAt` at a memory-map offset) follows at Street's load. In good runs both stay 1. A failed
  heap allocation falls back to `malloc` (`SXAlloc_Alloc`), whose memory is below 0x80000000, and the
  worker loaders then give up on that resource (`!XBMem_IsVirtual`) -> the missing materials, Louie movie
  texture and actor object in Street.

- BG1_4 (preemption on) failed too: preemption on 2 of 4 failed, off 2 of 3.

### Heap 0 is left with a live-allocation count of -1 (run `H1`, the heap watch)

`runs/scripts/senate_heap.txt` (same path, my script, slowed game) logs the five CSX3Heaps (`g_heaps`
0x002F2DC8, 0x48 bytes each, src/unknown/SX3Heap.h) every second from Senate's end. H1 failed; the
SXAlloc warning flag flipped at the Senate -> 19/1 switch, not in Bane:

| Frame (time) | heap 0: setup, shutdownPending, used, allocCount |
|---|---|
| 3810 (150.7 s, Senate, just before `finish`) | 1, 0, 0x204D00, 0x164 (356 live blocks) |
| 3840 (154.5 s, 19/1 since 151.7 s) | 1, **1**, 0, **0xFFFFFFFF** |
| every frame until Street's end | unchanged |

Heap 0 (the per-level heap SXAlloc_Reserve carves out of heap 1) is shut down by `SXAlloc_46A6C`
from `SX2UnloadLevel`. Here all 356 blocks were released, then **one release too many** (a block whose
size header reads 0: `used` stays 0) took the unsigned count to 0xFFFFFFFF *before* `shutdown()`
ran, so `shutdown()` only set `m_shutdownPending` and the heap never finished shutting down. From then
on every heap-0 `capture` fails ("Out of allocations": count 0xFFFFFFFF >= maxAllocs 0x4FC7), heap 0 is
never set up again for Bane or Street (SXAlloc_Reserve needs it free), and every heap-0 allocation
falls back to `malloc` (below 0x80000000) -> the streaming loaders drop those resources (`!XBMem_IsVirtual`)
-> Street's missing materials, movie texture and actor object, and the trap.

So the root is a double release (a free of a block that is not a live heap-0 allocation) during the
Senate -> chapter-end unload, which happens only in some runs. Not a lock or spin problem (preemption
makes no difference). The two "free of ...: not a heap block (ignored)" lines seen in Senate runs (the
port's malloc heap) are probably the same double free landing in the system heap instead.
### Root cause: an uninitialized hkShapePhantomCinfo in the space-warp phantoms (port only)

A temporary diagnostic (`CSX3Heap::release` logs "PON-BT ..." when the block's size header is 0 or no
allocation is live; `script.c` adds the game frames of the native stack to such lines and to the
heap's "not a heap block") named the caller in run `H2` (failed):

```
135.169 PON-BT CSX3Heap::release: heap 0 block 82748480 size 0 count 352
  SXAlloc_Free <- SX2Physics::CreateSphereWarpPhantom (+1024: the local info's destructor, inlined)
  <- SpaceWarpEffect::Create <- particleEngineCreateSpaceWarp <- Level_CreateSpaceWarp
  <- Level_UpdateSpaceWarps <- SX2GameMain                       (Senate Floor's space warps)
137.627 PON-BT CSX3Heap::release: heap 0 block 826BC3C0 size 326080 count 0
  SXAlloc_Free <- ~SX3MaterialLibrary <- ~LouieFont <- ... <- LouieManager::Shutdown <- SX2UnloadLevel
  (the last legitimate heap-0 release of the unload: count 0 -> 0xFFFFFFFF)
```

`SX2Physics::CreateBoxWarpPhantom` / `CreateSphereWarpPhantom` (src/Matrix/Shared/havok/SX2SimpleSpaceWarp.cpp)
declare `hkShapePhantomCinfo info;`. The game's struct (SX2CharacterController.h) declares its
constructor, which the i386 link binds to 0x001AD310 (`hkCachingShapePhantomCinfo::hkCachingShapePhantomCinfo`,
which runs `hkShapePhantomCinfoHead`'s constructor 0x001B32C0: properties array, broadphase type,
identity transform). The Havok library's view of the same struct (havok/hkdynamics/phantom/hkPhantom.h,
flat, no user constructor) gets an *implicit* inline constructor with the same mangled name
`??0hkShapePhantomCinfo@@QAE@XZ` (linkonce_odr in hkCachingShapePhantom.cpp's bitcode). In the port all TUs
are linked into one module, so the game's calls bind to that implicit constructor (it is a definition,
so the address binding is skipped: `bind.tsv` has no entry for it), which only runs hkTransform's
constructor. The info's properties array (`+0x0C`, capacity word `+0x14`) and broadphase type stay stack
garbage; the destructor 0x000FB18E frees the array whenever the garbage capacity word is >= 0
(`hkMemory::deallocateChunk` -> SX2Havok_Free -> SXAlloc_Free on a garbage pointer): into heap 0 (the
count goes one low; at the next level change heap 0 ends at 0xFFFFFFFF as above), or into the port's
malloc heap ("free of 0x4CBEBC20: not a heap block", the same garbage value in many runs), or nowhere.
Stack contents differ from run to run, hence the intermittence. `SX2CharacterController::Init` uses the
same struct but memsets it after construction, so it is unaffected. The Xbox rebuild is unaffected
(its link binds 0x001AD310).

**Fix (port only, `#ifdef PON_PORT`, no `#else` needed: the i386 code is unchanged):** in
SX2SimpleSpaceWarp.cpp the two locals also get what 0x001AD310 does after its empty base constructor:
a call of 0x001B32C0 (the shape phantom info head's constructor: properties array, broadphase type,
identity transform), declared as hkPhantom.h declares it, `hkShapePhantomCinfo_construct_001B32C0(void*)`
(the same mangled name, known to the i386 objects, so the port binds it; a new name declared only under
PON_PORT would not be bound: the port resolves names through the i386 objects, it became an import
stub in a first try). i386 object compiled before and after: only the COFF timestamp differs.

The same hazard (a symbol the symbols config binds to an address, also defined linkonce_odr in the
linked port module, so the port calls clang's inline copy instead of the original) exists for 12 names
(`game.wasm32.bc` vs config/symbols.d): `??0CAudioManVector@@QAE@MMM@Z`, `??0SX3NP3Resource@@QAE@XZ`,
`??0hkShapePhantomCinfo@@QAE@XZ`, `??1CAudioManMatrix@@UAE@XZ`, `??1CAudioManPlayStateThief@@UAE@XZ`,
`??1CAudioManVector@@UAE@XZ`, `??1CHeapBase@@UAE@XZ`, `??1SX3NP3Resource@@QAE@XZ`,
`??1sgTextureProcedure@@UAE@XZ`, `??_GhkContactMgrFactory1/2@@UAEPAXI@Z`, `??_GsfStreamText@@UAEPAXI@Z`.
Harmless when the inline body is the original's; worth a look by whoever owns those headers (or a
warning in tools/build_port.py's bind stage).

**Superseded by a general fix (coordinator, 2026-11-05 evening):** `tools/build_port.py`'s bind stage now
binds every name the i386 link resolves to an original address that has a reconstructed function under
another name to that function (`alias`, report "inline definition replaced by the function at its original
address": 23 names, the 12 above among them, the rest identical-code-folded names such as
`sfStreamBinary::SerialiseU8` -> `SerialiseS8`), as the Xbox rebuild's link does; `tools/port/PonPort.cpp`
makes an alias of such a function (`??_EsfStreamText` = `??_GsfStreamText`) follow it. The warp phantoms'
`hkShapePhantomCinfo` constructor is now `hkCachingShapePhantomCinfo::hkCachingShapePhantomCinfo` (0x001AD310,
which calls 0x001B32C0), so the SX2SimpleSpaceWarp.cpp addition above was taken out again. The SX3Heap.cpp
diagnostic stays. Where the target itself calls the redirected inline body (a base constructor/destructor
the linker folded with the derived one: hkShapePhantomCinfo in 0x001AD310, sgTextureProcedure in
mgTextureProcedure_SpecularFalloff's destructor 0x00170080), only the other callers move (PonPort.cpp
`innerClosure`): redirecting those calls too made the target call itself (the first try trapped at boot in
`sgDisplay::sgDisplay`, the infinite recursion having become `unreachable`). `??_9` vcall thunks are not
redirected (19 names remain). Verified (coordinator, play-build, slowed game, F4's command): SU1-SU4 4 of 4
with the Street movie, no trap, control 15-16 s after Street, no "PON-BT" and no "not a heap block"; B1
plays (30 fps, fight). Before the refinement one of three runs (ST3) still failed.

### Verification (build of 21:00 with the fix, slowed game, F4's command, preemption on)

| Runs | Street movie | Trap | "PON-BT" (bogus heap release) | "not a heap block" |
|---|---|---|---|---|
| before the fix: BG0_1u, BG0_2, BG0_3, BG1_1-4, H1, H2 | 3 of 9 | 6 of 9 | H2: 2 (the run with the diagnostic) | 7 of 9 (always 0x4CBEBC20 or 0x4197618C) |
| after: FX1-FX4 | 4 of 4 (see bg_results.txt) | 0 | 0 | 0 |

The Senate Floor "free of 0x4CBEBC20: not a heap block" seen since the first pass was the same garbage
free landing in the port's malloc heap: gone with the fix.

The port diagnostic stays in `CSX3Heap::release` (src/unknown/SX3Heap.cpp, `#ifdef PON_PORT`, logs only
on a release of a block that is not live: "PON-BT CSX3Heap::release: heap H block B size S count C",
then the game frames of the native stack from script.c); i386 object identical apart from the
timestamp.

## The level-switch freeze (lv-b5's issue 1) seen here too

Twice in my runs with the 16:00 build a level switch froze right after "load request": `O_Credits`
(Level Select -> Credits: nothing for 150 s) and `F_B9` (the chapter end 19/1 -> 13/0 with START).
`runs/stallwatch.sh` sampled the second (`runs/F_B9/stall_1.txt`): the main thread spins in
`SX3ResourceManager::SwitchLevel` -> `SX2UnloadLevel` -> `SX3ResourceManager_FlushPlatform` ->
`SX3ResourceLock::SX3ResourceLock` -> `SG_SX3ResourceManager::TryLock`, exactly lv-b5's diagnosis
(docs/findings/port_levels_b5.md "Level switches froze"); their fix (`Sleep(1)` in the spin under
`PON_PORT`) was not in my build yet. Rebuilt at 17:30 with it; later runs below use that build.

## Files changed

| File | Why |
|---|---|
| `src/Matrix/Shared/havok/SX2SimpleSpaceWarp.cpp` | **the fix** (`#ifdef PON_PORT`): the box / sphere warp phantoms' `hkShapePhantomCinfo` local is constructed by 0x001B32C0 as the original's 0x001AD310 does; i386 object identical apart from the timestamp |
| `src/unknown/SX3Heap.cpp` | port diagnostic (`#ifdef PON_PORT`): `CSX3Heap::release` logs a release of a block that is not live ("PON-BT ..."); i386 object identical apart from the timestamp |
| `port/host/input/script.c` | debugging: a log line containing "PON-BT" or the heap's "not a heap block" gets the game frames of the native stack ("bt" lines; macOS/Linux only) |
| `port/host/input/script.c` | debugging only: `actors -1` lists the resource manager's actor entries and marks those without their ResActor +0x4C object (the object whose missing vtable trapped in `~SX3ActorEntry`); `actors` with a radius is unchanged |
| `port/host/d3d/d3d_draw.c` | debugging only, off by default: `PON_D3D_TRACE_DUMP=1` with `PON_D3D_TRACE=FRAME` saves each 2D texture of the traced frame at its first use (`$PON_DATA/trace_<GL name>_<w>x<h>.png`, render targets as they are at that draw) and logs the first vertices of each drawUP (used for the Movie Theatre projector) |

## Log of runs

- 16:02-16:55 first pass, one level at a time (batch.log).
- 16:33 O_B12_5_Bane: no input at all; the cutscene runs 36-117 s and B13_Street loads at the same time
  as with A pressed: B12_5_Bane is a cutscene level (GamePointers flags 0x8330, letterbox on throughout).
- 16:35-16:55 Credits: `L_Credits` (A skips the credits, the script loops front end <-> credits),
  `O_Credits` (no input; froze at the Level Select -> Credits switch: lv-b5's SX3ResourceLock spin),
  `O_Credits2` (no input: 355 s of credits, then the GAME MENU).
- 17:00-17:25 Movie Theatre projector: `M_`, `T_`, `T2_`, `T3_B9_Movie_Theatre` (no movie skip,
  `PON_D3D_TRACE=2200`, `PON_D3D_TRACE_DUMP=1`).
- 17:25 `F_B9` (finish chain from B9_Teahouse; froze at 19/1 -> 13/0 with the 16:00 build: the
  SX3ResourceLock spin, sampled). 17:30 full rebuild (lv-b5's Sleep(1)).
- 17:37-17:59 `F_B10`, `F_B11`, `F_B12` (trap in Street's unload), `F_B13` (Street -> ... -> Credits).
- 17:58-18:50 `F2_B12` (trap), `F3_Bane` (Level Select -> Bane -> Street: fine), `F4_B12` (trap, frame
  dumps), `F5_B12` (fine, watch), `Q_Bane` (movie queue watch), `S1`-`S4` (fine).
- 18:50 full rebuild with the coordinator's guest preemption (cdac692): `F6_B12`, `F7_B12` fine; a few
  "[threads] preempted a guest thread that held the lock ~21 ms" lines at load time, nothing else new.

## Notes on what the screenshots show

- HUD in every level: health and focus bars, the weapon panel outline top left (empty without a
  weapon; the staff icon in Senate Floor), the enemy / companion portraits on the right. Subtitles and
  "Checkpoint reached" / "Objectives Updated" boxes render.
- Neo semi-transparent when the camera is inside or next to him (narrow corridors of the Endless
  Chambers, the TV store): the game's camera fade. Endless Chambers A starts with the whole screen dark
  khaki at control in every run (`L_`, `F_B11/next1_control.png`); after the first moves the corridor
  and the doors render: most likely the camera starting inside Neo's coat, not checked further.
- B12_Television_Superstore at control: the figure in front of the camera, under a bright ceiling lamp,
  has white hair and a grey coat (`F_B11/next4_control.png`), while Neo is black-haired and black-coated
  everywhere else in the level: not explained; possibly a lit/projected light like the theatre's. Check
  against the Xbox if the owner finds it odd.
- B9_Movie_Theatre: the movie `serpahfight_256` is a projector light (a shadow light whose material is
  the movie): the game draws the 256x128 movie into the 256x256 target 005EE000, multiplies the
  casters' shadow mask (005CE000) into it, and adds it (blend ONE, ONE) onto every receiver in the beam
  with projective texturing (CLAMP addressing). Fighters in the beam show film footage on their bodies
  (the "costume changes": a woman in a green dress, a man with a hat) and the screen, mostly outside the
  narrowed cone, shows the clamped edge texels as horizontal streaks. The movie texture and the target
  were dumped and are correct (`T2_B9_Movie_Theatre/data/trace_167_256x128.png`, `trace_166_256x256.png`);
  the shadow-light code aims and narrows the cone at the casters (RenderPlatform.md). Believed to be as on
  the Xbox; not compared in xemu.
- One "free of 0x4CBEBC20: not a heap block (ignored)" in `L_B12_Senate_Floor` (during the fight) and one
  "free of 0x450B56E0" in `F4_B12` (in Senate): a double free in the game, ignored by the port's heap.
  Not traced to its caller (memory.c is a coordinator file; a backtrace on that log line would find it).

## Next

1. Street trap: fixed (above). Worth checking the other 11 names that the port links to clang's inline
   copies instead of the original addresses (list in "Root cause"); the coordinator could add a warning
   for that case to tools/build_port.py's bind stage.
2. Compare B9_Movie_Theatre (projector) and the B12_Television_Superstore start (white-haired figure)
   with the Xbox in xemu if the owner finds them odd.
3. (The Senate Floor "not a heap block" double free was the same bug: gone.)
