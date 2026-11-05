# Levels B6-B8 on the Mac port (agent lv-mid, 2026-11-05)

Levels: B6_Subway_Showdown, B6_Train_Station, B6_Urban_Sprawl, B6_5_Hotel_Hallway,
B7_Hallway_Warehouse_Loft, B7_Chinatown, B7_Library_Meuseum, B7_Church_Tower, B7_Club_Hel,
B7_Red_Pill_Interface, B8_Captains_Meeting, B8_AI_Tutorial, B8_Sewer_Junction,
B8_Dilapidated_Warehouse, B8_Restaurant_Bar, B8_Captains_Interface.

Build: `~/tools/pon-port/agents/lv-mid` (full builds of the tree at 16:00 and, with lv-b5's
resource-lock fix, at 17:45). Play runs (16:00 build): `runs/batch.sh LEVEL...` = `tools/port_level.py
runs/L_<level> <level> --build ~/tools/pon-port/agents/lv-mid PON_MOVIE_SKIP=2` with
`scripts/diag_control.txt` appended (logs what `untilcontrol` tests, health, the load request and
the card state every second), one at a time. Hand-over runs (17:45 build): `TAG=fin2
EXTRA="--no-play --finish --append scripts/watch30.txt --append scripts/diag_control.txt"
runs/batch.sh ...` (folders `runs/L_<level>_fin2`).

**Summary**: all 16 levels load from Level Select, the 14 pad levels give control, move, fight
where enemies are near, 30 fps, no wasm trap, no missing function, no float mismatch but the
benign 0x001B4AD0, no guest assert; the two interfaces work as mission selects. With the
17:45 build every pad level hands over to the next one through its own end script (`finish`),
including the chapter end 19/1 ("Saving...", START) and the interfaces; no stall in 14
hand-overs. No rendering problem seen in the ~50 screenshots I looked at (gameplay, cutscenes, the interfaces, the loading screen, the chapter-end upgrade screen). No fix of my own was needed; the one
real bug met (a freeze at level switches) is lv-b5's resource-lock fix.

## Results

| Level | Loads | Control | Problems | Fixed? |
|---|---|---|---|---|
| B6_Subway_Showdown (8/0) | yes (movie `B5_Trns_B6_018`) | 4 s | moved 3920 u, 30 fps; the fight with Agent Smith (punches, hit effects, his portrait and health on the HUD); the script loses: "Mission failed" -> RELOAD LEVEL (the movie again) -> control again. Pistol HUD, green subway look right. No trap, no new once-line | - |
| B6_Train_Station (8/1) | yes | 13 s | moved 1455 u, 30 fps; starts in a sewer with rats, "Objectives Updated"; no enemy met in the first 60 s; one shot black (camera pushed into a dark corner; a rerun with a shot every 1.4 s, `L_B6_Train_Station_shots`, had none). New benign once-line `Cs_Create_00021D48` as (i32,i32), defined with an unused third argument | - |
| B6_Urban_Sprawl (8/3) | yes (movie `B6_TS_019S`) | 14-19 s | moved 3336 u, 30 fps (3 runs). Agents shoot from the start: health 1000 -> 0 in ~45 s while the script wanders -> "Mission failed" -> reload (expected for a script that does not fight). Green code walls mark the level limits (on purpose). Run 1 had two 30 s spells where `untilcontrol` saw no control while Neo still moved (cause not caught; runs 2-3 with the control fields logged did not repeat it) | - |
| B6_5_Hotel_Hallway (9/0) | yes (movie `B6_Trns_B65_020S`) | 18 s | moved 1249 u, 30 fps; the fight with three agents in the corridor (their portraits on the HUD, the X counter prompt) -> Neo beaten -> "Mission failed". New benign once-line `Cs_Create_00021C88` (unused third argument) | - |
| B7_Hallway_Warehouse_Loft (10/1) | yes | 61 s (intro cutscene) | moved 3902 u, 30 fps; enemies kill Neo in 15 s (1500 -> 0 hp) -> "Mission failed" -> A (RELOAD LEVEL) -> **no frame presented any more** (190 s, no log line, the script's later shots never saved): the resource-lock livelock, see below; 6 later reloads fine | fixed by lv-b5 |
| B7_Chinatown (10/2) | yes | 12 s | moved 910 u, 30 fps; Neo in the long coat, alleys; two far actors, no fight in 60 s | - |
| B7_Library_Meuseum (10/3) | yes | 60 s | moved 3098 u, 30 fps; agents and riot police fight in the library (books, wallpaper, the companion's portrait), health 1500 -> 456 | - |
| B7_Church_Tower (10/5) | yes | 73 s | moved 612 u in the dark tower interior, 30 fps; no enemy near the start; the first shot at control is black (fade-in), the next ones fine | - |
| B7_Club_Hel (10/8) | yes (34 s load: 64 MB level + 53 MB sound bank) | 128 s (long intro cutscene) | moved 1421 u, 30 fps; club interior with the companion (red jacket); no fight in 60 s. New benign once-lines `Cs_Create_00021B08`, `Cs_Create_00021B48` (unused third argument) | - |
| B7_Red_Pill_Interface (10/9) | yes | (mission select) | not a pad level: Neo flies over the city (green code city, clouds), "CHOOSE MISSION" with the D-pad (Skull's Lament, The Librarian, ...), A selects: the flight transition, then the chosen level loads (A every 2 s chose Chinatown: `B7_Chinatown.lvl_3` opened 43 s after the interface, control there 11 s later). Shots `runs/L_RPI_look/i*.png` | - |
| B8_Captains_Meeting (11/0) | yes (movie `B7_Trns_B8_023`) | 18 s | moved 696 u, 30 fps; the fight with three agents in a back yard (portraits, "Objectives Updated"), Neo dies at +30 s -> RELOAD LEVEL (the movie again) -> the fight again | - |
| B8_AI_Tutorial (11/1) | yes | 10 s | moved 490 u, 30 fps; night rooftops, city lights, a short cutscene after a few steps; no enemy within 2500 u. New benign once-lines `Cs_Create_00021788`, `Cs_Create_00021988` | - |
| B8_Sewer_Junction (11/2) | yes | 39 s | moved 1262 u, 30 fps; the companion's portrait, a fight in the flooded junction (three enemies dead), an SMG picked up (HUD 30 rounds), a mid-level cutscene, then four agents arrive. New benign once-line `Level_DoorSoundEvent` 0x000C32B1 called as (5 x i32), defined with one | - |
| B8_Dilapidated_Warehouse (11/3) | yes | 29 s | moved 2447 u, 30 fps; enemies shoot from the start; "Mission failed. You failed to protect Roland." -> reload, three times in 200 s (an escort level the script does not play) | - |
| B8_Restaurant_Bar (11/4) | yes | 29 s | moved 1552 u, 30 fps; storeroom corridor ("Sounds like there's a war going on in there."), a fight, Neo dies slowly; no float mismatch at all in this level | - |
| B8_Captains_Interface (11/7) | yes | (mission select) | the same flight interface as the Red Pill one: "Captain Roland", RIGHT -> "Morpheus and Trinity" (portraits change, the route lights up), A: B8_AI_Tutorial loads (`runs/L_CI_look`); A every 2 s chose Captain Roland -> B8_Dilapidated_Warehouse | - |

## Hand-over to the next level (`finish`, 17:45 build)

| Level | End script picked by `finish` | Path | Next level reached, control |
|---|---|---|---|
| B6_Subway_Showdown | RIM record 0 | 19/1 ("Saving...", START) | B6_Train_Station, the pistol carried over |
| B6_Train_Station | `RIM_Exit` frame 6 | 19/1 | B6_Urban_Sprawl (froze here before the fix) |
| B6_Urban_Sprawl | frame 1 | direct | B6_5_Hotel_Hallway |
| B6_5_Hotel_Hallway | frame 300 | 19/1 | B7_Red_Pill_Interface -> (A) B7_Chinatown |
| B7_Hallway_Warehouse_Loft | frame 630 | 19/1 | B7_Red_Pill_Interface -> B7_Chinatown |
| B7_Chinatown | `RIM_EndSequence` frame 6 | direct | B7_Red_Pill_Interface -> B7_Chinatown |
| B7_Library_Meuseum | `RIM_SwatFrontDoor` frame 381 | 19/1 | B7_Red_Pill_Interface -> B7_Chinatown |
| B7_Church_Tower | frame 603 | 19/1 | B7_Red_Pill_Interface -> B7_Chinatown |
| B7_Club_Hel | frame 1 | 19/1 | B7_Red_Pill_Interface -> B7_Chinatown |
| B8_Captains_Meeting | frame 1500 | direct | B8_Captains_Interface -> (A) B8_Dilapidated_Warehouse |
| B8_AI_Tutorial | frame 478 | 19/1 | B8_Captains_Interface -> B8_Dilapidated_Warehouse |
| B8_Sewer_Junction | frame 52 | 19/1 | B8_Captains_Interface -> B8_Dilapidated_Warehouse |
| B8_Dilapidated_Warehouse | frame 577 | 19/1 | B8_Captains_Interface -> B8_Dilapidated_Warehouse |
| B8_Restaurant_Bar | frame 2 | 19/1 | B8_Captains_Interface -> B8_Dilapidated_Warehouse |

The B7 missions end in a record that tests global bits (`RimGlb_IsBit24Set`, RIM GLOBAL 0x25)
before its REQUESTLOADLEVEL 11/0 (B8_Captains_Meeting via 19/1); while not every mission bit is set
the script goes on to the next record, REQUESTLOADLEVEL 10/9 (the interface). So after a single
mission (and with `unlockall`'s save) the game sends the player back to the Red Pill Interface, as
designed; B8 likewise to the Captains Interface. The interface's A on the first entry chose
Chinatown / Captain Roland again each time (`finish` jumps straight to the record of the request,
so a mission's own RIM GLOBAL 0x23 / 0x24 `SetBit24` / `SetBit28` earlier in its end script does
not run; also seen in `runs/L_RPI_chain`: interface -> Chinatown -> finish -> interface ->
Chinatown -> finish -> interface -> Chinatown).

The way on once every mission is done, checked by setting the bits (`scripts/allbits.txt`: poke
the player object's `m_bits24` 0x002F3064 / `m_bits28` 0x002F3068 = 0xFFFFFFFF after control,
then `finish`):
- B7_Library_Meuseum, all of `m_bits24` (`runs/L_B7_Library_allbits`): 19/1 -> **11/0
  B8_Captains_Meeting**.
- B8_Restaurant_Bar, `m_bits24` only (`L_B8_Restaurant_allbits`): 19/1 -> 11/7 (B8 tests
  `IsBit28Set`, RIM GLOBAL 0x26); both (`L_B8_Restaurant_allbits2`): 19/1 -> **12/0 B9_Teahouse**.
So beat 7 -> beat 8 -> beat 9 hand over as the game intends once the missions' bits are set.

New once-lines in these runs, all integer-only and benign: `Cs_Create_000217xx..00021Dxx`
(script creators called with two arguments, defined with an unused third), `Level_DoorSoundEvent`
0x000C32B1 (five arguments passed, one used), `sgParticles_Clear` 0x00166302 (one passed, none
used).

## Files changed

None in src/ or port/host (no fix of my own was needed). Created: this file; my rows (chapters
14-20, 36-44) in docs/findings/port_levels.md. Scratch (not in the repo):
`~/tools/pon-port/agents/lv-mid/{runs,scripts}` (`batch.sh`, `hangwatch.sh`, `tab.py`,
`newonce.sh`, `fin_summary.sh`, `diag_control.txt`, `level_play_shots.txt`, `die_reload*.txt`,
`go_rpi.txt`, `go_ci.txt`).

## Log of runs

(folders under `~/tools/pon-port/agents/lv-mid/runs`; batch summaries in `runs/batch.log`)

- 16:03-16:13 play runs B6 (16:00 build): `L_B6_*`, `L_B6_Urban_Sprawl_2`, `_3` (control fields,
  health, a shot every 1.4 s).
- 16:20-16:39 play runs B7 (`L_B7_*`); `L_RPI_look` (the Red Pill Interface, shots, D-pad, A).
- 16:40-17:00 the reload stall: `L_B7_HWL_reload` (with a 3 s `sample`), `L_B7_HWL_loop`,
  `L_B7_HWL_loop2` (no stall).
- 16:50-17:09 play runs B8 (`L_B8_*`); `L_CI_look` (the Captains Interface).
- 17:11-17:20 hand-over runs (`L_*_fin`, 16:00 build): B6_Subway_Showdown fine, B6_Train_Station
  froze at 19/1 -> 8/3 (`hang_manual.txt`); batch stopped.
- 17:45-18:10 hand-over runs with the 17:45 build (`L_*_fin2`): all 14 pad levels hand over.
- 18:10-18:30 `L_B6_Train_Station_shots` (no black frame), `L_RPI_chain` (interface chain),
  `L_B7_Library_allbits`, `L_B8_Restaurant_allbits`, `L_B8_Restaurant_allbits2` (beat 7 -> 8 -> 9).

## Stalls at a level switch: the resource lock spin (found by lv-b5, fixed in src)

Two stalls in my runs, both at a level switch, both before lv-b5's fix reached my build:
- B7_Hallway_Warehouse_Loft, first run (`runs/L_B7_Hallway_Warehouse_Loft`, 16:20): Neo died,
  "Mission failed", A (RELOAD LEVEL); the last frame at +116.4 s, then no frame and no log line for
  190 s (GamePointers flags 0xA001: the switch started, no `criMw_SetPath`, no file opened). Not
  reproduced in 6 later reloads (`L_B7_HWL_reload`, `L_B7_HWL_loop`, `L_B7_HWL_loop2`).
- B6_Train_Station with `--finish` (`runs/L_B6_Train_Station_fin`, 17:15): RIM_Exit -> the chapter
  end 19/1 -> START -> "load request 8/3" at +61.3 s, last frame +62.3 s, then nothing (the
  script's own "upgrade" lines kept the log growing). `sample` of the live process
  (`hang_manual.txt`): main thread at 99 % CPU in `SX3ResourceManager::SwitchLevel` ->
  `SX2UnloadLevel` -> `SX3ResourceManager_FlushPlatform` -> `SX3ResourceLock::SX3ResourceLock`
  (0x0014AACF) -> `SG_SX3ResourceManager::TryLock` (0x0016AACE), round and round with the guest
  lock held.
That is the livelock lv-b5 diagnosed the same afternoon (docs/findings/port_levels_b5.md, the
B5_Ascent_Rooftop stall): the loading screen thread holds the screen-lock flag while it presents
and waits for the guest lock; the spin never gives the guest lock up. lv-b5's fix (`Sleep(1)` in
the spin under `#ifdef PON_PORT`, SX3ResourceManager.cpp) was not in my first build (16:00);
rebuilt at 17:30 and the hand-over runs repeated with it.

`runs/hangwatch.sh DIR` (with every batch run): samples the process when no `watch` line (no
presented frame) came for 20 s after the play / run mark (`hangN.txt`).

## Open / next

- Not shown by scripted runs: a mission played to its real end sets its `m_bits24` / `m_bits28`
  bit (RIM GLOBAL 0x23 / 0x24 inside the mission's end scripts, which `finish` jumps over). The
  owner's own play-through of B7/B8 is the check; if the interface keeps offering a finished
  mission, watch `0x002F3064` / `0x002F3068` (`watchmem bits 0x002F3064 x2`) across a mission end.
- B6_Urban_Sprawl, first run only: two 30 s spells where `untilcontrol` saw no control while Neo
  moved under the script's stick (GamePointers flags 0x8000 at both timeouts); not repeated in two
  runs with the control fields logged. A test-script matter unless the owner sees control drop.
- The level end through the player's real actions (triggers, outros) is not covered: `finish`
  runs the end script's last records only.
