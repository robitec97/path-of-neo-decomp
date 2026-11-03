# Every level on the Mac port (levels agent, 2026-11-03)

Goal: reach every level of the game on the Mac port from Level Select, play
each one briefly (move, attack, enemies), and fix what breaks.

## How Level Select decides what is unlocked

- Level Select is a Louie menu (front end, `StartScreen`, GamePointers level 19
  load point 2). Its cells ask `LouieHook_IsChapterPlayed` (0x0013D7EC) /
  `LouieHook_CountPlayedChapters` (0x0013D6A4) and choosing one runs
  `LouieHook_LoadChapter` (0x0013D917), all in `src/Louie/LouieHooks.cpp`.
- A chapter is "played" when its record in the save game has a level:
  `g_saveGame` (0x002EFB60) `.levels[51]` at +0x98C (0x002F04EC), 0x8C bytes each
  (`SaveGameLevelSpecific`, `src/Matrix/Shared/General/SX2Game.h`), word +4 != 0.
  `SaveGame_Init` (0x00042878) fills only record 0 (level 3 = B1_Lobby_Dream);
  `SaveGame_StoreLevel` (0x00040A9C) fills the others as the player reaches them.
- `LoadChapter` maps the cell's text id to a chapter through the table
  `g_loadSaveLevels` (0x00282A50, `src/unknown/LoadSaveManager.cpp`: 50 rows of
  {text id, level, load point, chapter}), restores that chapter's record into the
  current level record (`SaveGame_RestoreLevel` 0x00040B1D) and loads its level.
- Not the unlock table of `CSX3Player::Update` (debug setting +0x1AC): that sets
  the player's move flags (`m_flags98`), not chapters.

## The port's way to unlock everything (host only, no change in src/)

The grid itself (seen on the Mac, 2026-11-03): LOAD GAME slot 1 -> GAME MENU (Continue Game,
Level Select, Extras, Quit) -> LEVEL SELECT, 12 cells per page in chapter order (page 1:
chapters 0-11, RT next page, LT previous; RIGHT/DOWN wrap within the page). Chapters 35-48
(the second load points of a beat) have no cell: they follow their level in play.

`port/host/input/script.c`:
- script command `unlockall`: at the next frame fills every unplayed chapter
  record as `SaveGame_Init` fills the first: -1, -1, the chapter's level and load
  point (from the game's own table), the rest 0 (no weapons or health carried
  over). Use it after LOAD GAME (which replaces the save game).
- `PON_UNLOCK_ALL=1` (environment): the same, every frame the front end runs and a
  chapter is still locked (survives LOAD GAME / NEW GAME). For the owner too.
- script command `poke ADDR STEP... u8|u16|u32|f32 VALUE` (generic memory write at
  the next frame, guest lock held).
- Any level / load point, including those without a cell: `tools/port_level.py` pokes
  the first cell's record (+4 = level, load point) and the current level record
  (`*0x002EED60 +4`, used when the load point has no chapter, B13_Crater and
  B13_Building_Interior) and presses A: the game's own LoadChapter path loads it.
- `untilcontrol [BUTTON[,BUTTON...] INTERVAL [any]]`: waits for player control
  (pad-controlled player, GamePointers flags & 0x2339 == 0, no letterbox, frame not
  paused: 0x002EED30 bit 0, set under tutorial prompts "Press A to continue" and the pause
  menu), pressing the buttons in turn while the bars are on (`any`: whenever there is no
  control). `level_play.txt` runs it before each part, so prompts are dismissed.
  Level movies (e.g. `B1_Trns_B2_002.sfd`, 90 s) are not skipped by A or START on a first
  viewing: the script waits them out.
- `ontimeout continue`, `PON_SCRIPT_ONLY=1` (script-only input: two of the first runs
  ended with an SDL quit event nobody in the script sent; keys typed elsewhere could
  also reach a window that took the focus).
- `tools/port_level.py OUTDIR LEVEL` runs one level (to_level_select.txt, the pokes,
  `untilcontrol A 2 any`, level_play.txt) and prints a summary (loaded, control, distance
  moved, fps, movies, traps, missing functions, float mismatches, guest asserts).
  ~2-4 min per level (level movies run in real time: B1_Trns_B2 90 s). Run folders:
  `~/tools/pon-port/agents/levels/runs/L_<level>`, batch summaries `runs/batch.log`,
  build `~/tools/pon-port/agents/levels2` (has every fix below).

## Chapters (g_loadSaveLevels) and levels

GamePointers level / load point -> file (ScriptSetup.cpp `Ss_BuildLevelLists`).

| Chapter | Level/LP | Level file | Reaches control? | Problems seen | Fixed? |
|---|---|---|---|---|---|
| 0 | 3/0 | B1_Lobby_Dream | yes (from Level Select: intro, red pill with A,LEFT; control after 143 s) | moved 1974 u, fight with the guards, 30 fps, no trap, no mismatch | - |
| 1 | 4/0 | B2_Rat_Maze | yes (movie 90 s, control after 106 s) | moved 843 u, 30 fps, no trap; the agents catch Neo -> "Mission Failed" (stealth level, expected); benign FLOAT MISMATCH 0x001B4AD0 (below) | - |
| 35 | 4/1 | B2_Scaffolding | yes (6 s) | moved 197 u on the ledge, then the game's "Continue your escape attempt, or ... accept capture?" prompt (expected); benign 0x001B4AD0 | - |
| 2 | 4/2 | B2_Chased_Streets | yes (2 s) | moved 969 u, 30 fps; benign 0x001B4AD0 | - |
| 3 | 5/0 | B3_KungFu_Compound | yes (51 s) | moved 1516 u, fight with 4 students, 30 fps; **FLOAT MISMATCH** `SX2ObjHeaderBody::vf08` 0x0010D220 called as (i32,i32,f32) from `Level_DamageObjects` (an explosion/strike damaging breakable objects): the breaking speed arrived as garbage | fixed (PON_PORT declarations, below); re-run: moved 1675 u, the mismatch gone |
| 4 | 5/1 | B3_Bamboo_Forest | yes (59 s) | moved 615 u (water, bridge fine); first run stuck behind a tutorial prompt "Press A to continue" (script: now presses A while the frame is paused) | script fixed |
| 5 | 5/2 | B3_Japanese_winter | yes (26 s) | moved 820 u; black and white on purpose (the level loads the `louiedata\oldfilm` overlays: film scratches, noise, corner darkening) | - |
| 6 | 5/3 | B3_Axe_Army | yes (52 s) | moved 2064 u, timer and counter HUD, 30 fps | - |
| 7 | 5/4 | B3_Gunrunners | yes (80 s) | moved 730 u, pistol HUD, 30 fps | - |
| 8 | 5/5 | B3_Dojo | yes (30 s) | moved 2110 u; the scripted Morpheus fight (X prompt) lost -> movie `B3_DO_006S` -> "Training program aborted" (expected for a scripted loss) | - |
| 9 | 6/0 | B4_Lafayette_Hotel | yes (movie `B3_Trns_B4_012`, control after 113 s) | moved 1193 u, 30 fps, no mismatch | - |
| 10 | 6/2 | B4_Sewer_Underground | yes (movie `B4_LH_013S`, 57 s) | moved 2138 u, three companions on the HUD, 30 fps | - |
| 11 | 7/0 | B5_Lobby | yes (movie `B4_Trns_B5_014`, 113 s) | moved 3139 u, the lobby shoot-out with Trinity (dust, SMG), 30 fps | - |
| 12 | 7/1 | B5_Ascent_Rooftop | **no** (one run) | after A in Level Select the front end is freed (`SGBg_FreeLevelMemory` logged at +1.7 s), then nothing: no file opened, no log line for 150 s (the script gave up). Hang or a load waiting forever; not yet sampled | open |
| 13 | 7/2 | B5_Helicopter | loads (`B5_Helicopter.lvl_3`), control not detected within 220 s | stopped at the owner's wrap-up. A stack sample at +250 s shows normal frames (render, particles, shadows), so not hung; at +253 s the movie system was set up again (a movie or the next part). The player may not be "pad-controlled" here (Neo on a helicopter rope / gunship): check `untilcontrol` on this level | open (script) |
| 14 | 8/0 | B6_Subway_Showdown | | | |
| 15 | 8/1 | B6_Train_Station | | | |
| 16 | 8/3 | B6_Urban_Sprawl | | | |
| 17 | 9/0 | B6_5_Hotel_Hallway | | | |
| 37 | 10/1 | B7_Hallway_Warehouse_Loft | | | |
| 38 | 10/2 | B7_Chinatown | | | |
| 39 | 10/3 | B7_Library_Meuseum | | | |
| 36 | 10/5 | B7_Church_Tower | | | |
| 40 | 10/8 | B7_Club_Hel | | | |
| 18 | 10/9 | B7_Red_Pill_Interface | | | |
| 19 | 11/0 | B8_Captains_Meeting | | | |
| 42 | 11/1 | B8_AI_Tutorial | | | |
| 44 | 11/2 | B8_Sewer_Junction | | | |
| 41 | 11/3 | B8_Dilapidated_Warehouse | | | |
| 43 | 11/4 | B8_Restaurant_Bar | | | |
| 20 | 11/7 | B8_Captains_Interface | | | |
| 21 | 12/0 | B9_Teahouse | | | |
| 47 | 12/1 | B9_Teahouse_Part2 | | | |
| 45 | 12/2 | B9_Chinese_Market | | | |
| 46 | 12/3 | B9_Movie_Theatre | | | |
| 22 | 13/0 | B10_Big_Brawl | | | |
| 23 | 14/0 | B11_Great_Hall | | | |
| 24 | 14/1 | B11_Endless_Chambers_A | | | |
| 25 | 14/2 | B11_Endless_Chambers_B | | | |
| 26 | 14/3 | B11_Endless_Chambers_C | | | |
| 27 | 15/0 | B12_Television_Superstore | | | |
| 28 | 15/1 | B12_Old_Church | | | |
| 29 | 15/2 | B12_Senate_Floor | | | |
| 34 | 16/0 | B12_5_Bane | | | |
| - | 17/0 | B13_Crater (no chapter) | | | |
| 30 | 17/1 | B13_Street | | | |
| 48 | 17/2 | B13_Canyon | | | |
| - | 17/3 | B13_Building_Interior (no chapter) | | | |
| 31 | 17/4 | B13_Sky | | | |
| 32 | 17/5 | B13_Mega_Smith | | | |
| 33 | 19/3 | Credits | | | |

## Benign float mismatch

`hkSimulationIsland_backstep` (0x001B0320) calls a motion's virtual slot with two floats;
for keyframed/fixed motions the slot is 0x001B4AD0 (`hkRigidMotion_ignoreTwoArguments`,
folded by the linker for slots 2, 24, 26, 29, defined with two pointers) and does nothing,
so the wrong argument registers on arm64 cannot matter. Logged once per run from the
first level with a fixed body (B2_Rat_Maze on).

## Fixed: breakable objects' slot 8 called with a float (port only)

`SX2RigidBody` slot 8 (`vf08`, 0x000FA16F; `SX2ObjHeaderBody::vf08` 0x0010D220 "breaks at
the impact speed") is defined as `(s32 a, s32 speedBits)` and reads the float's bits;
`SX2ContactEventHandler` passes the bits (`FloatArg`). Two callers declare the slot with an
`f32`: `Level3D2.cpp`'s `LevelBody::CanPush` (from `Level_DamageObjects` 0x000C3549,
explosions and strikes) and `gameRimExeBgObj.h`'s `RimBgBody::vf08` (`RimBg_PhysicsImpulse` 0x00121D4B, a RIM command).
On arm64 the f32 goes into a float register and the callee reads an integer one, so the
"impact speed" was whatever that register held. Fix under `#ifdef PON_PORT` (originals in
`#else`): the slot is declared `(s32, s32)` (`CanPushBits` / `vf08Bits`) with an inline
wrapper passing `__builtin_bit_cast(s32, f)`, so the call sites are unchanged. i386: the 7
recompiled objects (Level3D2, gameRimExeBgObj/Group/Light/PathNode/Rim/Sound) differ from
before only in bytes 4-7 (COFF timestamp).

## Summary (end of 2026-11-03)

- Run: 15 of the 50 game levels (B1 to B5_Helicopter). 13 reach control, move, fight;
  30 fps everywhere, no wasm trap, no missing function, no guest assert, no hang in play.
- Fixed: one port float mismatch (slot 8 of breakable bodies, above). The only float
  mismatch left in these levels is the benign 0x001B4AD0.
- Open: B5_Ascent_Rooftop does not load from Level Select (one run); B5_Helicopter loads,
  control not detected.
- Not run yet: B6_Subway_Showdown ... B13_Mega_Smith, B13_Crater and
  B13_Building_Interior (no chapter: loaded through the current-level poke, untested), Credits.

## Next

1. B5_Ascent_Rooftop: rerun `tools/port_level.py ... B5_Ascent_Rooftop --build
   ~/tools/pon-port/agents/levels2`; if it stalls again, `sample <pid> 2` ~20 s after
   "--- load" (which thread waits where), and try the real cell (page 2, first cell: RT,
   A) to rule out the poke path. Chapter 12's record is otherwise like chapter 11's.
2. B5_Helicopter: watch GamePointers flags, actor +0x8A and 0x002EED30 there (`watchmem`)
   to see why `untilcontrol` never matched; take shots.
3. The rest, one at a time (one instance at a time, check memory first):
   `runs/batch.sh B6_Subway_Showdown B6_Train_Station B6_Urban_Sprawl B6_5_Hotel_Hallway
   B7_Hallway_Warehouse_Loft B7_Chinatown B7_Library_Meuseum B7_Church_Tower B7_Club_Hel
   B7_Red_Pill_Interface B8_Captains_Meeting B8_AI_Tutorial B8_Sewer_Junction
   B8_Dilapidated_Warehouse B8_Restaurant_Bar B8_Captains_Interface B9_Teahouse
   B9_Teahouse_Part2 B9_Chinese_Market B9_Movie_Theatre B10_Big_Brawl B11_Great_Hall
   B11_Endless_Chambers_A B11_Endless_Chambers_B B11_Endless_Chambers_C
   B12_Television_Superstore B12_Old_Church B12_Senate_Floor B12_5_Bane B13_Crater
   B13_Street B13_Canyon B13_Building_Interior B13_Sky B13_Mega_Smith Credits`
   (BUILD=... selects the build; default agents/levels2).
4. Sub-level transitions in play (e.g. B5_Lobby -> B5_Ascent_Rooftop by the lift) are
   not covered by these runs: only loads from Level Select.
5. Optional: a host switch to fast-forward level movies would save ~1-2 min per level.

## Log of runs

(newest last; run folders ~/tools/pon-port/agents/levels/runs/L_<level>)

- 2026-11-03 B2_Rat_Maze: see table.
- 2026-11-03 batch 1 (build agents/levels, before the prompt handling and the slot 8 fix):
  B1, B2_Scaffolding, B2_Chased_Streets, B3_KungFu_Compound (mismatch found),
  B3_Bamboo_Forest and B3_Japanese_winter (stuck behind tutorial prompts).
- 2026-11-03 batch 2 (build agents/levels2, every fix): B3_Bamboo_Forest,
  B3_KungFu_Compound, B3_Japanese_winter re-run; B3_Axe_Army ... B5_Lobby;
  B5_Ascent_Rooftop (no load), B5_Helicopter (stopped).
