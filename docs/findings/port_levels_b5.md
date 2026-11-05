# B5 levels and level-to-level transitions on the Mac port (lv-b5, 2026-11-05)

## How to finish a level from a script (recipe)

A level hands over to the next one through its own RIM scripts: RIM GLOBAL command 0x1E
REQUESTLOADLEVEL (`RimGlb_RequestLoadLevel` 0x001242B7; params level, load point, -, -, via19)
calls `ScheduleLoadLevel` (0x001383B3). With via19 the target is kept in 0x002EFB54 / 0x002EFB58
and level 19 load point 1 (`RPG_Interface`, the chapter end: autosave, upgrade screen) loads it
when the player leaves it with START (`RpgInterface.cpp`). `port/host/input/script.c` finds those
commands in the loaded scripts and lets the game run one:

```
rimscan        # log every REQUESTLOADLEVEL of the level's scripts ("rim" lines)
finish         # the first one to another level (not the level itself, not the menu 19/2)
nextlevel      # wait for the next level (in 19/1: shots, spends the upgrade point, START)
untilcontrol A 2 any
```

- `finish [N | LEVEL/LP] [now]`: picks the N-th command of `rimscan`, or the first to LEVEL/LP, or
  by default the first whose target is neither the current level / load point nor the front end
  19/2. The script holding it jumps to the frame record of the command (what RIM GLOBAL 0x37
  GOTOFRAME does: frame, previous frame, record index, nothing executed yet; flags 2/4/0x10
  cleared) and is started (`CRimExecute::Start` 0x0012BF73) if it is not running: the RIM runner
  then executes that record from its first command (the level's own end commands, then the
  request). The record's commands are logged (type, id, flags, handler name). If no request
  follows within 450 frames (15 s; a WAIT or IF earlier in the record holds it, e.g.
  B2_Scaffolding's `B2SC_EndLevel`), the command runs alone through its handler, logged as
  "finish: no request ... the command alone". `now`: the command alone at once. Quits (code 3)
  when nothing matches, unless `ontimeout continue`.
- `nextlevel [BUTTON[,BUTTON...] INTERVAL]`: waits (`timeout`) until GamePointers level / load point
  (+0x120 / +0x124) is neither the level `finish` ended (without `finish`: the front end 19/2, e.g.
  after Continue Game) nor 19/1, and no request is pending (0x002EED4C == -1). In 19/1 it takes
  `chapter_end.png` (then `chapter_end_1..7.png` every 6 steps), spends the upgrade point and
  leaves with START (below); with buttons given it presses those in turn instead.
- `loadlevel LEVEL/LP [via19]`: `ScheduleLoadLevel(LEVEL, LP, 0, 0)` at the next frame, as
  REQUESTLOADLEVEL calls it (via19: through 19/1 with the target stored). Not a level's own end:
  for stress tests and levels whose end is not a RIM command.
- Whenever a script runs, level changes and load requests are logged: `level ] now 7/1 (was 19/1)`,
  `level ] load request 19/1`, `level ] stored request (after 19/1) 7/1`.
- `tools/port_level.py OUTDIR LEVEL --finish` (once) or `--finish-chain COUNT` (COUNT levels in a
  row) appends, after the play part (or with `--no-play` after control): `rimscan`, `finish`
  (`--finish-args` passes N / LEVEL/LP / now), `nextlevel`, `untilcontrol A 2 any`, shots
  `next<i>.png` and `next<i>_control.png`; the summary lists the level changes and finish lines.

```sh
python3 -I tools/port_level.py ~/tools/pon-port/agents/NAME/runs/x B5_Lobby --no-play --finish-chain 3 \
    --build ~/tools/pon-port/agents/NAME --seconds 1200 PON_MOVIE_SKIP=2
```

What `finish` picked in B5 (the level's own end scripts):

| Level | Script (rimscan) | Frame | Target |
|---|---|---|---|
| B5_Lobby 7/0 | `b5_lobby\RIM_End` (also `RIM_3Min`: 7/0, the restart) | 265 (record 18 of 23) | 7/1 via 19/1 |
| B5_Ascent_Rooftop 7/1 | `B5_Ascent_Rooftop\LevelEndRIM` (also `OpeningRIM` 7/1 itself, `B5_Rooftop_Player_Inside_Copter` 7/2 at frame 1000) | 1 | 7/2 |
| B5_Helicopter 7/2 | `b5_helicopter\MorpheusPowerJump` | 2 | 8/0 |

Other levels tried with `finish` (2026-11-05):

| Level | Script | Record | Target | Note |
|---|---|---|---|---|
| B2_Rat_Maze 4/0 | `B2_Rat_Maze\End_Level` | 3 (SetNIM, the request) | 4/1 | |
| B2_Scaffolding 4/1 | `b2_scaffolding_climb\B2SC_EndLevel` (also `B2SC_WrongWay2`: 4/1 itself) | 1 (IF Script5F ... WAIT, the request) | 4/2 | the IF waits for the climb: request run alone after 15 s |
| B3_Dojo 5/5 | `B3_Dojo\RIM_LoadNextLevel` | 1 | 6/0 via 19/1 | no upgrade point; START leaves after ~12 s |
| B6_Subway_Showdown 8/0 | `b6_subway_showdown\RIM_B6_Showdown_LoadNextLevel` (also `NeoWeakeningVO`: 8/0) | 0 | 8/1 via 19/1 | one upgrade point |

### The chapter end (19/1: autosave, upgrade screen)

- Leaving a level for another chapter, `SX2UnloadLevel` (0x000442BF) stores the level record and
  sets the save flag; `SX2Game_InitLevel` (0x00043913) of the next level (19/1 when the request
  went via 19/1, else the next level itself) writes the save game through Louie
  (`LouieGameUI::Save` 0x00144831 -> `CLoadSaveManager::Save`): the autosave into the slot that was
  loaded ("Matrix PON Game 1" in the run's `data/U/6D93D2718B8F/`). No prompt: it is silent.
  Seen: B5_Lobby -> 19/1 (save written 1 s after "now 19/1"), B5_Ascent_Rooftop -> B5_Helicopter
  (direct request, saved at the load of 7/2), B6_Subway_Showdown -> 19/1.
- 19/1 is `RPG_Interface` (the "Path of Neo" upgrade ring; `RpgInterface.cpp`). START leaves it
  (`ScheduleLoadLevel` of the stored target) only when the player has no point left: `Open()`
  (0x0003F504) gives one point when an item can be bought (its flag in the player's flagsC0, its
  prerequisite in flags98, not bought yet); with a point left START opens a prompt that only B
  closes. `nextlevel` buys such an item (RIGHT through the ring, DOWN / UP to the next ring, A,
  DOWN "Acquire this upgrade", A, UP "yes", A) and logs each step ("upgrade:" lines), then START.
  B6_Subway_Showdown's chapter end: the item is on the second ring (flag 16, "Aerial Strike
  Level 2"); bought after ~55 s (the ring's camera ignores RIGHT for ~15 s after the screen
  opens), then 8/1 B6_Train_Station.

## Level switches froze: SX3ResourceLock's spin (issue 1, fixed)

- 2026-11-03: B5_Ascent_Rooftop from Level Select froze after `SGBg_FreeLevelMemory` (no file
  opened, no log line for 150 s). Not reproduced in 6 Level Select loads and a stress run of 39
  level switches and 12 reloads (`loadlevel`, all with `PON_MOVIE_SKIP=2`). Reproduced on
  2026-11-05 (`runs/cont_b6b_pre`): Continue Game from a chapter-end save, the upgrade bought, START:
  "load request 8/1", then the level stayed 19/1 forever (the script thread kept logging).
  `sample` (`runs/cont_b6b_pre/sample_stall.txt`):
  - main thread: `SX3ResourceManager::SwitchLevel` -> `SX2UnloadLevel` -> `SX3ResourceManager_FlushPlatform`
    (0x0014E755) -> `SX3ResourceLock::SX3ResourceLock` (0x0014AACF) -> `SG_SX3ResourceManager::TryLock`
    (0x0016AACE) -> Enter/LeaveCriticalSection, round and round, holding the guest lock;
  - loading screen thread: `SG_LoadingScreenThreadProc` -> `SG_UpdateLoadingScreen` (0x0016AE1E) ->
    BeginScene -> SwapBackBuffer -> `D3DDevice_Swap` -> `pon_block_end`: waiting for the guest lock.
- Cause: the "screen lock" is a flag (0x0033EBEC) under a critical section. The loading screen
  thread takes it (TryLock(0)), draws and presents the loading screen, then clears it.
  `SX3ResourceLock`'s constructor spins `while (!TryLock(id)) {}` with an empty body. On the Xbox
  the scheduler preempts the spin and the loading screen thread finishes; in the port a guest
  thread runs only while it holds the guest lock, the spin never blocks (the critical section
  itself is free, so `RtlEnterCriticalSection` never waits), and the flag holder, which released
  the guest lock in its present, never gets it back: a livelock. It happens only when a switch
  starts (the unload sets GamePointers 0x2000, which starts the loading screen) while the loading
  screen thread is inside its present, hence rare. The other users of the lock:
  `sgGraphicsDevice_Xbox::UnbindTextures` (0x00162090, freeing textures: fits the 2026-11-03 stall
  inside `Level_Free`, after `SGBg_FreeLevelMemory`), and `FlushPlatform` itself.
- Fix (port only, `src/Matrix/Shared/Streaming/SX3ResourceManager.cpp`, `#ifdef PON_PORT`, the
  original's empty loop in `#else`): `Sleep(1)` (XAPI, the port's host Sleep gives the guest lock
  up) between the tries. i386 object compiled before and after: only bytes 4-7 (COFF timestamp)
  differ.
- Verification of the fix (build `agents/lv-b5` with it): the frozen scenario (Continue Game from
  the B6 chapter-end save, upgrade, START) 3 of 3 reach B6_Train_Station 8/1 and control
  (`runs/cont_b6b_1..3`); B5_Ascent_Rooftop from Level Select with real movies (no
  `PON_MOVIE_SKIP`) 6 of 6 (`runs/stall/ascm_1..6`); the `loadlevel` stress run with real movies
  (`runs/stress2`, stopped after 530 s): 9 requests, 2 switches and 3 lobby restarts, no freeze
  (with real movies a request waits for the level's movie to end, so few switches fit).
- If a freeze shows up again: `runs/watchdog.sh RUNDIR SECONDS` samples the lv-b5 game when its
  log has been silent that long (`sample_N.txt`); a guest thread spinning in guest code while
  holding the guest lock (no `pon_block_begin` in its stack) and another one in `pon_block_end`
  is this pattern: a guest spin-wait with an empty body. The other empty-body polls in `src/`
  (searched 2026-11-05) end by themselves: `Render_WaitFrame` polls the clock,
  `Script_LoadResource_0002BEE1` polls a function that always returns 1, MainScript.cpp's level
  start polls `SX2Game_InitLevel` and `Ms_Actor_LoadLevel` (synchronous loads). One could spin:
  `while (!Ms_Fn_0002B373(game)) {}` (player spawn) if `Actor_Spawn` failed while another thread
  still loads; not seen.
- The 2026-11-03 B5_Helicopter "nothing after criMw_Init at 253 s" was most likely no freeze: it
  matches the start of a level restart (an in-place reload opens no level file; seen in the
  stress run), the player probably shot down while the script only pressed A (health ran low
  within 3 minutes in `runs/heli1`); frames still ran (the d3d "display asleep" line at
  295 s comes from a present).

## B5_Helicopter: the chain gun (issue 2)

- What the player does: after the cutscene (Neo at the helicopter's chain gun, letterboxed) and a
  tutorial prompt ("Chain Gun Operation: Aim L stick, Shoot R trigger, Focus L, Press A to
  continue"), the helicopter flies around the rooftops on its path and the player aims (left stick)
  and fires (RT) at the SWAT and agents on the roofs and behind office windows ("Defeat enemies to
  build Focus", "Use L + R to kill Agents"). RIM GLOBAL 0x13 SetTurretMode makes the turret actor
  the player (camera 12, CTurretCam). The level ends with `b5_helicopter\MorpheusPowerJump` ->
  8/0 B6_Subway_Showdown (movie `B5_Trns_B6_018`).
- The port plays it as it should (run `runs/heli1`, 2026-11-05): RT fires (muzzle flash, broken
  glass, enemies hit), the helicopter moves along its path (player actor position from (4305, -197,
  2846) through (-1044, -678, -1108) in 75 s), health drops under fire, HUD (health, focus, the
  Morpheus portrait, the aiming reticle, prompts) correct; no trap, only the benign 0x001B4AD0
  mismatch.
- Why `untilcontrol` never matched: during the chain gun part GamePointers flags are 0x8100
  (0x8101 while firing): bit 0x100 is set by RIM GLOBAL 0x80 (`RimGlb_Flag100` 0x00125648, param 0)
  and the level keeps it on. `in_control()` counted 0x100 / 0x200 as "a cutscene camera"
  (mask 0x2339). The game's own pad input test (`SX2Game_UpdatePadInput` 0x00040C5A) only reads
  actor +0x8A bit 2 and flag 0x10 (NIM); SetNIM (RIM GLOBAL) sets 0x310 together, and a search of
  src/ for reads of GamePointers +0 found none of 0x100 / 0x200. Fix
  (port/host/input/script.c): mask 0x2039. Cutscenes are still caught by 0x10 (NIM), the bars and
  the frame pause. Re-run (`runs/heli2`, `runs/heli3`): control after 43-44 s (flags 0x8100).

## Transitions verified in one session (the game's own end of each level)

Runs under `~/tools/pon-port/agents/lv-b5/runs/` (build `agents/lv-b5`, `PON_MOVIE_SKIP=2`).

| From | To | Run | Result |
|---|---|---|---|
| B5_Lobby 7/0 | 19/1 -> B5_Ascent_Rooftop 7/1 | `lobby2` | autosave at 19/1, no point, START; Ascent loads (movie `B5_LO_016`), control |
| B5_Ascent_Rooftop 7/1 | B5_Helicopter 7/2 | `lobby2` | direct, autosave at 7/2's load; chain gun cutscene |
| B5_Helicopter 7/2 | B6_Subway_Showdown 8/0 | `heli2`, `heli3` | movie `B5_Trns_B6_018`; control in B6 after 4.5 s |
| B6_Subway_Showdown 8/0 | 19/1 -> B6_Train_Station 8/1 | `b6b` | one upgrade bought ("Aerial Strike Level 2"), START; control after 13 s |
| B2_Rat_Maze 4/0 | B2_Scaffolding 4/1 | `b2chain` | control after 6 s |
| B2_Scaffolding 4/1 | B2_Chased_Streets 4/2 | `b2chain` | request run alone after 15 s (IF/WAIT); control after 2 s |
| B3_Dojo 5/5 | 19/1 -> B4_Lafayette_Hotel 6/0 | `dojo` | movie `B3_Trns_B4_012`; control after 10.5 s |

No trap, no missing function, no guest assert; the only float mismatch is the known benign
0x001B4AD0 (port_levels.md).

## Saving at a chapter end and LOAD GAME

- The autosave goes to the slot that was loaded (`data/U/6D93D2718B8F/Matrix PON Game 1`, file
  time = the moment of "now 19/1" or of the next level's load) without a question: no save prompt
  appeared in any of these transitions (the save manager asks only on errors such as no space,
  which the port never reports; after a save it shows its "saved" message for 30 frames,
  `CLoadSaveManager::FinishSave`).
- LOAD GAME -> Continue Game from the save written at B5_Ascent_Rooftop -> B5_Helicopter
  (`cont_lobby2`): loads 7/2 B5_Helicopter, control after 10 s (`continue_control.png`).
- From the save written at B6_Subway_Showdown's chapter end (`cont_b6b_pre`): Continue Game
  resumes at the chapter end itself (19/1, the stored target 8/1 restored from the record), the
  upgrade point is offered again; after buying, START -> "load request 8/1" froze: the
  SX3ResourceLock livelock above (sampled there). With the fix: see "Verification of the fix".
- `tools/port_scripts`-style script for this: `runs/continue.txt` (boot, LOAD GAME slot 1, GAME
  MENU shot, Continue Game, `nextlevel`, `untilcontrol`).

## Rendering seen in the shots

Looked at: B5_Lobby (lobby, guards, Trinity, HUD with SMG), B5_Ascent_Rooftop (rooftop fight,
crane, sky), B5_Helicopter (cutscene letterbox, chain gun, rooftops, office windows, broken glass,
prompts, reticle), RPG_Interface (Matrix-code tunnel, upgrade ring, item menu "View / Acquire this
upgrade", button icons), loading screen ("Loading" over code rain), GAME MENU, B6_Subway_Showdown,
B6_Train_Station (rats), B4_Lafayette_Hotel (subtitles). No missing or wrong textures, no black or
garbage areas, colours as expected, HUD complete. Nothing to report.

## Files changed (lv-b5)

- `port/host/input/script.c`: commands `rimscan`, `finish`, `nextlevel` (with the upgrade screen
  helper), `loadlevel`; "level" log lines (level changes, load requests); `in_control()` mask
  0x2039 (B5_Helicopter's turret mode keeps GamePointers flag 0x100 on).
- `tools/port_level.py`: `--finish`, `--finish-chain COUNT`, `--finish-args`; summary lines
  "levels" and "finish".
- `tools/port_scripts/README.md`: the new commands and `--finish`.
- `src/Matrix/Shared/Streaming/SX3ResourceManager.cpp`: port-only `Sleep(1)` in
  `SX3ResourceLock`'s spin (`#ifdef PON_PORT`; i386 object identical apart from the timestamp).
- `docs/findings/port_levels.md`: the B5 rows; this file (new).

## Notes for the other level agents

- `untilcontrol` now ignores GamePointers flags 0x100 / 0x200 (B5_Helicopter). A level that keeps
  the player still with only those flags (a RIM camera shot without NIM, bars or pause) would now
  count as "control" one second in; none seen in B1-B6.
- A level request issued while a level movie plays waits for the movie's end (stress run with
  real movies: `loadlevel 7/1` during `B4_Trns_B5_014` took effect 98 s later). `finish` /
  `loadlevel` in a level's first minute need `PON_MOVIE_SKIP` or a longer `timeout`.
- `finish` jumps into the middle of a script: the level's commands before that record (goals,
  dialogue) do not run. The next level starts from what the save record holds, as after the
  real end. To test the real end of a level, play it.
- Environment, 2026-11-05 17:20: the Data volume was 97 % full (7.8 GB free) and iCloud had evicted
  ~2,700 files of the project (`ls -lO` shows `compressed,dataless`: tools/*.py, include/pon/pon.h,
  src, build/obj keys and objects, even files edited minutes before). Every build_port.py and
  port_run.py blocked in `read()` for minutes. Reading the files in parallel brought them back
  (`find tools port include src config build/obj -flags +dataless -type f -print0 | xargs -0 -P 24
  -n 8 cat >/dev/null`); they get evicted again while the disk stays this full.
