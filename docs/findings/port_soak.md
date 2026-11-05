# Long play sessions on the Mac port (soak agent, 2026-11-05)

Goal: the owner plays for hours at a time. Find what breaks or degrades over time (leaks,
tables that fill up, slowdowns) in one long session, many level loads, save/load cycles and
the menus, and fix it. (A soak agent of 2026-11-03 lost its notes in a reboot; its build
folder had no runs.)

## Tooling

- `PON_SOAK_STATS=SECONDS` (`port/host/soak/soak.c`, new): every SECONDS one `soak` log line:
  frame times, the guest heap (pages in use, live blocks found by their header magic, small /
  large), contiguous memory, NoisePilot3's own heap (`CHeap::s_heap` 0x0030ACF4), GL textures /
  render targets / FBOs / shader programs, DirectSound buffers, guest handles by type, host
  footprint / RSS / malloc / threads / fds. `PON_SOAK_STATS_DETAIL=1`: live small blocks per
  size class. Off by default (no cost).
- `tools/port_soak.py OUTDIR long LEVEL --minutes M` / `loads L1,L2,... --rounds N` /
  `script FILE` / `summary`: runs one game process like port_run.py (fixed first-level save,
  PON_SCRIPT_ONLY=1, time limit), samples it from outside every minute (ps RSS, `footprint`
  categories, lsof, threads), stops it past 3 GB RSS, and writes samples.tsv, soak.tsv and
  summary.txt (start / end / min / max / slope per hour after a warm-up).

## Files changed

| File | Why |
|---|---|
| `port/host/soak/soak.c` (new) | the soak statistics (PON_SOAK_STATS; off by default); builds for Linux and Windows too (`build_port_cross.py --target all` in a private PON_CROSS: all three link, no warning from these files) |
| `port/host/d3d/d3d_device.c` | calls `pon_soak_frame()` after each presented frame (one line + declaration) |
| `port/host/d3d/d3d_texture.c` | `d3d_soak_totals()`: texture / render target / FBO counts and bytes |
| `port/host/d3d/shaders/shaders_gl.c`, `shaders.h` | `pon_shader_cache_counts()` |
| `tools/port_soak.py` (new) | the soak runs: `long`, `loads`, `saves`, `script`, `summary`; outside samples (RSS, footprint categories, lsof, threads, CPU %); hang watch (`sample` into hangN.txt when no frame for 2.5 stats intervals); per-load table; preemption count |
| `docs/findings/port_soak.md` (new) | this file |

## Results

### 1. One long session (long1: B3_KungFu_Compound, render scale 2, 31 min)

`tools/port_soak.py runs/long1 long B3_KungFu_Compound --minutes 65 PON_RENDER_SCALE=2` (build
agents/soak; stopped after 31 min by SIGTERM to restart with the NP3 census, see long2). The
script loops ~55 s of play: the four directions, attacks, standing for enemies.
Numbers after the 5-minute warm-up (start -> end, slope per hour):

| Quantity | Start | End | Slope/h | Verdict |
|---|---|---|---|---|
| fps (median presents/s) / frame avg | 30.0 / 33.3 ms | 30.0 / 33.3 ms | 0 | flat; one frame over 50 ms in 26 min |
| guest heap pages (memory.c arena) | 19.8 MB | 19.8 MB | 0 | flat |
| guest heap live blocks | 14601 (12.6 MB) | 14828 (12.6 MB) | +58 blocks, 0 MB | flat |
| contiguous memory | 3 blocks 43.5 MB | same | 0 | flat (the game's own pools) |
| NoisePilot3 heap (CHeap) | 5.35 MB / 2356 allocs | 5.52 MB / 2514 allocs | +0.38 MB, +334 allocs | grows, decelerating; capacity 6.59 MB (see long2) |
| GL textures | 147 (7.7 MB) | 119 (7.2 MB) | 0 | flat (unused ones freed after 60 s) |
| GL render targets / FBOs / programs | 23 (38.8 MB) / 21 / 68 | same | 0 | flat |
| DirectSound buffers | 78 | 78 | 0 | flat (1-6 playing) |
| guest handles file / event / thread | 11 / 3 / 5 | same | 0 | flat |
| host footprint | 462 MB | 476 MB | +23 MB | IOSurface 56 -> 70 MB (the drawable), else flat |
| host malloc in use | 155.4 MB | 155.5 MB | +0.2 MB | flat |
| host threads / fds / lsof | 22 / 13 / 50 | same | 0 | flat |
| RSS | 326 MB | 287 MB | - | pages compressed/purged |

### 1b. long2: the same, 62 min (build agents/soak2: agents/soak plus the NoisePilot3 census; removed since)

`runs/long2`, B3_KungFu_Compound, render scale 2, 62 min (499 control checks passed, no trap).
After the warm-up: fps 30.0 throughout (frame avg 33.3-33.7 ms; 1-2 frames over 50 ms per
minute at most, a 643 ms one when a new shader compiled); guest heap 19.8 MB pages and 12.6 ->
12.7 MB live; contiguous memory 43.5 MB (3 blocks, the game's pools); GL 116-158 textures (7-8 MB),
23 render targets (38.8 MB), 21 FBOs, 65 -> 68 programs; 78 DirectSound buffers; handles 11 files
/ 3 events / 5 threads; host malloc 154.7 -> 156.1 MB; threads 22; fds 11-13; footprint
457 -> 479 MB (max 500; IOSurface 56 -> 70 MB, VM 127 -> 158 MB early, then flat).

**NoisePilot3's heap** (`CHeap::s_heap`, 6.59 MB capacity, 4-byte headers): 0.74 MB after
boot, 4.7 MB a minute into the level, then a cache that fills ever more slowly: 5.37 MB at
5 min, 5.45 at 8, 5.46 at 13, 5.47 at 34, 5.48 MB at 62 min (+49 KB/h over the hour, +0.1 KB/min
at the end; allocations 2445 -> 2575). The census (allocations grouped by size and first word)
shows new blocks of many different sizes (104, 136, 168, 200, 508, 724 ... bytes, plus one
130756-byte block replaced each minute: a streaming buffer), i.e. sounds cached as they are
first played, not a leak of one kind of object. With 1.1 MB left it would take far longer than
a play session to fill; the loads run shows whether a level change empties it.

### 1c. long3: with guest-thread preemption (cdac692), 39 min, CPU measured

`runs/long3`, build agents/soak4 (the tree after cdac692: loop back-edges check the preemption
flag, a watchdog thread), B3_KungFu_Compound, render scale 2, 39 min (the script's 50 loops),
307 control checks, no trap. After the warm-up: fps 30.0 (min 29.8), frame avg 33.3 ms, one frame
over 50 ms in 34 min (a 400 ms shader compile); guest heap 19.8 MB / 12.6 MB live, contiguous
43.5 MB, NoisePilot3 5.33 -> 5.44 MB (the same saturating cache as long2), GL 116-158 textures,
23 render targets, 68 programs, host malloc 156.0-156.3 MB, footprint 466-478 MB (outside:
469-478, graphics 135-138 MB, IOSurface 70 MB), lsof 50, fds 13. Threads 22-24 (one more than
without preemption: the watchdog). CPU (outside, `ps` time per minute): 14-44 % of one core,
26-33 % typical. Preemptions: 3, all in the level's first 34 s (the loading screen thread
waiting while the main thread loads; the log reports the first 3 and every 1000th).

Comparison with `PON_PREEMPT=0` (`runs/long3np`, same build, level and scale; 8 min, then
something outside stopped every game process on the machine at 20:07, mine included): fps
29.9-30.0, frame avg 33.3-33.4 ms until a "Mission failed" reload at 439 s (one 1011 ms frame);
threads 21-22; CPU 25-36 % of one core. With preemption: the same frame times, one thread more,
CPU in the same range. Nothing measurable costs or changes in play.

### 2. Many level loads in one process (loads1: 24 loads, 42 min)

`tools/port_soak.py runs/loads1 loads B2_Chased_Streets,B3_KungFu_Compound,B2_Scaffolding,
B3_Bamboo_Forest,B3_Japanese_winter,B3_Axe_Army,B3_Gunrunners,B3_Dojo,B4_Lafayette_Hotel,
B4_Sewer_Underground,B5_Lobby,B2_Rat_Maze --rounds 2 PON_RENDER_SCALE=2 PON_MOVIE_SKIP=2` (build
agents/soak3, removed since: the tree of 17:22 with lv-b5's SX3ResourceLock fix, before preemption). Each load:
Level Select (the first cell's record poked, A), the level's cutscene, control, ~60 s of play,
then the pause menu's EXIT TO MENU + confirm, back on the GAME MENU, Level Select again. All 24
loads reached control (192 control checks), no trap, no freeze, 30 fps in every level (lowest
30-s average 26.9 fps in B3_Japanese_winter's snow, the same in both rounds). One quit went wrong
in the script (Neo died in B5_Lobby just before START: the "Mission failed" menu took the presses
and reloaded the level; the script went on).

The last soak line in each level before leaving it:

| # | Level | fps min | footprint MB | host malloc MB | GL tex | RT (MB) | programs | NP3 KB | guest heap pages MB |
|---|---|---|---|---|---|---|---|---|---|
| 1 | B2_Chased_Streets | 28.5 | 449.5 | 150.7 | 165 | 22 (37.8) | 49 | 4269 | 19.7 |
| 2 | B3_KungFu_Compound | 29.7 | 468.3 | 159.7 | 140 | 22 | 90 | 4603 | 19.8 |
| 3 | B2_Scaffolding | 30.0 | 489.4 | 163.2 | 451 | 22 | 98 | 4553 | 19.8 |
| 6 | B3_Axe_Army | 29.8 | 491.2 | 165.2 | 161 | 23 (38.8) | 113 | 5477 | 19.8 |
| 11 | B5_Lobby | 30.0 | 497.0 | 168.8 | 312 | 23 | 124 | 5273 | 20.1 |
| 12 | B2_Rat_Maze | 28.9 | 494.0 | 169.0 | 285 | 23 | 124 | 4178 | 20.3 |
| 13 | B2_Chased_Streets (again) | 30.0 | 492.2 | 168.8 | 236 | 23 | 124 | 4285 | 20.4 |
| 18 | B3_Axe_Army (again) | 29.9 | 503.1 | 169.1 | 304 | 23 | 124 | 5594 | 20.3 |
| 24 | B2_Rat_Maze (again) | 29.1 | 496.5 | 169.2 | 322 | 23 | 124 | 4281 | 20.3 |

(all 24 rows: `~/tools/pon-port/agents/soak/runs/loads1/summary.txt`)

- What grows in the first round stops when the same levels come again: host malloc 150.7 ->
  169.0 MB over the first 12 loads (GL driver state for the new programs: 49 -> 124), then
  168.4-170.0 MB over the 12 repeats; programs stay 124; footprint 449 -> ~495 MB, then 490-507.
- Render targets: the same 22-23 (38.8 MB at scale 2) in every level (the game allocates its
  targets once); FBOs 21; no eviction ever (limit 256).
- GL textures: 125-461 alive, freed 60 s after their last use; never more than 18.5 MB.
- NoisePilot3's heap is emptied by each level change (4.2-5.8 MB in each level).
- Guest heap pages 19.7 -> 20.3-20.5 MB (slabs of small blocks stay, memory.c), flat in round 2;
  contiguous memory 43.6 MB throughout; DirectSound buffers 78; threads 21-23; fds 11-13.
- Guest file handles 11 -> 33 in round 1 (+2 for each level not loaded before), flat in round 2:
  the game keeps the files of every level it has opened (a cache by name). Bounded by the number
  of level files (~50 levels: ~110 of the 4096 handles); host fds stay 13 (disc files are read
  through the image's one fd).

loads2 (the 12 levels once more, build agents/soak4 with preemption, render scale 2,
`PON_MOVIE_SKIP=2`, 23 min): 12 of 12 loads reached control (96 control checks), no trap, no
freeze; per level within 0.2-3 MB / 1-2 programs of loads1 (footprint 465 -> 496 MB, host malloc
151.0 -> 168.8 MB, programs 49 -> 123, the same 22-23 render targets, NoisePilot3 4.3-5.5 MB, guest
heap 19.7 -> 20.3 MB); threads 23; CPU 18-38 % of one core; preemptions: 3, all during the first
load's loading screen.

### 3. Save / load cycles (saves1: 6 cycles in one process, then LOAD GAME after a restart)

`tools/port_soak.py runs/saves1 saves --rounds 6 PON_MOVIE_SKIP=2` (build agents/soak4, with
preemption). Each cycle: Level Select -> B2_Scaffolding, `finish` (lv-b5's script command: the
level's own REQUESTLOADLEVEL) -> B2_Chased_Streets, whose load writes the autosave into the
loaded slot (`SX2Game_InitLevel` -> `LouieGameUI::Save`; the settings file is rewritten with it);
pause menu EXIT TO MENU -> GAME MENU -> Quit -> main menu (LOAD GAME selected) -> slot 1 (read from
disk) -> GAME MENU -> Continue Game -> must load 4/2 -> control -> EXIT TO MENU -> Level Select.

- 6 of 6 cycles: saved (file time = the moment of the 4/2 load; `Matrix PON Game 1` 9604 bytes
  and `PON Settings` 1044 bytes every time), LOAD GAME accepted the file (the game checks its
  signature), Continue Game loaded 4/2 B2_Chased_Streets in 1.3 s and gave control. 12 level
  loads, no trap.
- Resources over the 10 min: footprint 417-440 MB, host malloc 155.4 -> 155.9 MB, GL 423-441
  textures, 22 render targets, 66 -> 69 programs, NoisePilot3 3.7-4.5 MB, guest heap 19.1-19.6 MB,
  threads 21-23. Nothing grows.
- LOAD GAME after a restart (`runs/restart1`, a new process with the data folder of saves1; the
  fixture save had B1_Lobby_Dream): LOAD GAME slot 1 -> Continue Game -> "now 4/2" after 1.3 s,
  Neo at the start of B2_Chased_Streets (`continued.png`), moves.

### 4. Pause menu, options, quit, Cmd+Q, a 60-second stall

- Pause menu (START): RESUME GAME, OBJECTIVES, OPTIONS, CONTROLS, RETRY, EXIT TO MENU; the cursor
  wraps (UP from RESUME = EXIT TO MENU). EXIT TO MENU asks "If you leave the game now, you will
  lose your progress in this level" (A CONFIRM, B CANCEL) and returns to the GAME MENU in ~1.5 s
  (32 times in loads1/saves1, every time).
- OPTIONS (Music, Sound Effects, Voice 0-10, Brightness 0-10, Subtitles; A ACCEPT, B CANCEL):
  `runs/opt1` with `PON_AUDIO_WAV` and `PON_SHOT_WINDOW=1`: Music, Sound Effects and Voice
  10 -> 0 and ACCEPT: the mixed output's RMS 1898 (8 s of running and punching before) -> 0.9
  (the same 8 s after: silence). Brightness 5 -> 10: the window's mean RGB 84/96/72 -> 242/248/242.
  That is the game's own scale: the option is stored as value x 10, the brightness is that x 0.02
  (`Louie_ApplySetting` case 0: 5 -> 1.0, 10 -> 2.0) and `mgSetGammaRamp` (0x00158F80) builds the
  ramp i x brightness clamped to 255 (so 10 doubles every level and clips the upper half; the
  colour-control shader adds shift x (brightness - 1) as well): the Xbox does the same. Options
  changed in the pause menu reach the save files at the next autosave (both files are written
  then), not at ACCEPT.
- B (CANCEL) in OPTIONS returns to the pause menu. Note for scripts: the options screen ignores
  input for ~2 s after it opens.
- Quit: SIGTERM (what Cmd+Q and the close button produce: `SDL_EVENT_QUIT`) ended every run here
  with exit code 0 within a second ("main ] quit", settings written); no crash report was
  written (`~/Library/Logs/DiagnosticReports` has none for PathOfNeo). The save files are written
  by `sfMemoryCard_HardDisk::WriteFile` in one call on the main thread, and the quit is handled on
  the main thread between frames, so a quit cannot cut a save in half.
- A 60-second stall (`runs/frz1`: SIGSTOP / SIGCONT in B2_Chased_Streets, as a debugger, App Nap
  or a sleeping Mac would cause): the next soak line shows the 60 s frame, then 29.6 fps in the
  following 5 s and 30.0 after; the player stays where he was (no jump from the 60 s step),
  sound continues (RMS 1648 before, 2400 after), no trap. The vertical blank thread does not
  burst after a stall (d3d_device.c), the game's clocks (GetTickCount, QueryPerformanceCounter)
  count from the process start as the Xbox's count from boot.

## Summary: what grows, what was found

No leak, no table filling up and no slowdown was found in the port over ~3.5 h of measured play
(long1 31 min, long2 62 min, long3 39 min, 24 + 12 level loads, 6 save/load cycles, a restart;
runs in `~/tools/pon-port/agents/soak/runs/`, the last build in `~/tools/pon-port/agents/soak4`):
frame times stay at 33.3 ms, every resource is flat after warm-up or bounded by the game's
content. Nothing needed a fix. Details per quantity:

| Quantity | Behaviour | Bound |
|---|---|---|
| guest heap (memory.c) | 19.7 -> 20.5 MB pages over 24 loads, then flat; live blocks flat | small-block slabs are never handed back to the page arena (memory.c by design): the high-water mark of each size class stays |
| contiguous memory | 43.5 MB in 3 blocks from boot to the end | the game's own pools |
| NoisePilot3 heap (6.59 MB) | a sound cache within a level: +1 MB in the first 5 min, then ever slower (+49 KB in the next hour); emptied at each level change | about 5.5 MB in the longest level session; hours of headroom |
| GL textures | freed 60 s after their last use (d3d_texture.c) | 7-18 MB |
| render targets / FBOs | the same 22-23 targets in every level (38.8 MB at scale 2), 21 FBOs | the game makes its targets once; LRU limit 256 never reached |
| shader programs | +1 per new shader combination, compiled once (a 0.4-0.6 s frame then) | 124 after 12 different levels; repeats add none |
| host malloc | follows the programs (GL driver state): 150 -> 169 MB over 12 new levels, flat on repeats | content-bound |
| footprint | 450-507 MB in every scenario | - |
| DirectSound buffers | 78 alive, 1-36 playing | DS_MAX_BUFFERS 1024 |
| guest handles | files +2 per level not opened before (the game keeps its level files open), events 3, threads 5 | ~110 of 4096 for the whole game |
| host threads / fds | 21-24 / 11-13 | - |
| critical sections (threads.c table of 4096, fatal when full, entries never removed) | not visible in the stats; by the code: only ~10 critical sections exist, all in long-lived objects (SXAlloc, XBFile, XBRender, SG_GraphicsDevice, SX3 resource manager, NoisePilot3's heap and disk managers); host malloc flat over 24 loads | - |
| log file (pon.log) | a few lines per level without a script | - |

Things that look odd but are the original game: brightness 10 doubles the gamma ramp and clips
(4.); options changed in the pause menu are written at the next autosave.

## Open

- Levels B6-B13 were not part of these soak runs (the level agents play them one at a time);
  loads1 covered B2-B5. A long `loads` run over all levels (`--finish-chain` style) would close it.
- A real sleep / wake of the Mac (display link stops, audio device may change) was only
  approximated by SIGSTOP/SIGCONT; unplugging headphones or switching the audio device mid-game,
  and a controller disconnect, were not tested.
- `PON_SOAK_STATS` cannot see the guest handle and critical-section tables' own counts
  (threads.c is a coordinator file): handles are counted by probing `pon_handle_type`; a counter
  for the critical-section table would make it measurable.
