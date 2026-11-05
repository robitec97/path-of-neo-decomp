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
| 11 | 7/0 | B5_Lobby | yes (movie `B4_Trns_B5_014`, 113 s) | moved 3139 u, the lobby shoot-out with Trinity (dust, SMG), 30 fps. 2026-11-05 (lv-b5): ends the game's way (`finish`: `RIM_End` -> chapter end 19/1, autosave, upgrade screen -> 7/1) | - |
| 12 | 7/1 | B5_Ascent_Rooftop | yes (2026-11-05: 12 of 12 Level Select loads, 6 of them with real movies after the fix; control after 59 s; also from B5_Lobby's end) | the 2026-11-03 freeze after `SGBg_FreeLevelMemory` was a livelock in `SX3ResourceLock`'s spin against the loading screen thread (reproduced 2026-11-05 at a 19/1 -> 8/1 switch, `sample`d): port-only fix in SX3ResourceManager.cpp (port_levels_b5.md). Rooftop fight with Trinity and an agent renders fine; `LevelEndRIM` -> 7/2 | fixed (lv-b5) |
| 13 | 7/2 | B5_Helicopter | yes (control after 43-44 s, GamePointers flags 0x8100) | the chain gun level: the player aims (LS) and fires (RT) from the flying helicopter at SWAT and agents on the roofs; plays and renders fine. `untilcontrol` counted flag 0x100 (set by RIM GLOBAL 0x80 all through this level) as a cutscene: mask now 0x2039 (script.c). The 2026-11-03 "nothing after criMw_Init" was most likely a restart after being shot down. `MorpheusPowerJump` -> 8/0 B6_Subway_Showdown | fixed (script, lv-b5) |
| 14 | 8/0 | B6_Subway_Showdown | yes (movie `B5_Trns_B6_018`, 4 s) (lv-mid 2026-11-05) | moved 3920 u, the fight with Agent Smith, 30 fps; the script loses -> Mission failed -> reload works; `finish` -> 19/1 (Saving...) -> B6_Train_Station, the pistol carried over | - |
| 15 | 8/1 | B6_Train_Station | yes (13 s) | moved 1455 u, sewer with rats, no enemy in 60 s, 30 fps; `finish` (RIM_Exit) -> 19/1 -> B6_Urban_Sprawl. Before lv-b5's resource-lock fix this hand-over froze (19/1 -> 8/3, sampled: the `SX3ResourceLock` spin) | fixed by lv-b5 (SX3ResourceManager.cpp) |
| 16 | 8/3 | B6_Urban_Sprawl | yes (movie `B6_TS_019S`, 14-19 s) | moved 3336 u, 30 fps; agents shoot from the start, the idle script dies -> reload works; `finish` -> B6_5_Hotel_Hallway directly | - |
| 17 | 9/0 | B6_5_Hotel_Hallway | yes (movie `B6_Trns_B65_020S`, 18 s) | moved 1249 u, the fight with three agents, 30 fps; `finish` -> 19/1 -> B7_Red_Pill_Interface | - |
| 37 | 10/1 | B7_Hallway_Warehouse_Loft | yes (61 s intro cutscene) | moved 3902 u, 30 fps; enemies kill the script player in 15 s; one reload froze in the first run (the same resource-lock spin), 6 later reloads fine; `finish` -> 19/1 -> B7_Red_Pill_Interface | fixed by lv-b5 |
| 38 | 10/2 | B7_Chinatown | yes (12 s) | moved 910 u, alleys, no fight in 60 s, 30 fps; `finish` -> B7_Red_Pill_Interface directly | - |
| 39 | 10/3 | B7_Library_Meuseum | yes (60 s) | moved 3098 u, agents and riot police in the library, 30 fps; `finish` -> 19/1 -> B7_Red_Pill_Interface | - |
| 36 | 10/5 | B7_Church_Tower | yes (73 s) | moved 612 u in the dark tower, no enemy near, 30 fps; `finish` -> 19/1 -> B7_Red_Pill_Interface | - |
| 40 | 10/8 | B7_Club_Hel | yes (34 s load, 128 s intro cutscene) | moved 1421 u with the companion, 30 fps; `finish` -> 19/1 -> B7_Red_Pill_Interface | - |
| 18 | 10/9 | B7_Red_Pill_Interface | mission select (no pad player) | Neo flies over the city, CHOOSE MISSION with the D-pad, A: the chosen level loads (Chinatown, The Librarian ...); each B7 mission's end returns here until all its player bits (`m_bits24`) are set, then 19/1 -> B8_Captains_Meeting (checked with the bits poked: port_levels_mid.md) | - |
| 19 | 11/0 | B8_Captains_Meeting | yes (movie `B7_Trns_B8_023`, 18 s) | moved 696 u, the fight with three agents, dies -> reload works, 30 fps; `finish` -> B8_Captains_Interface directly | - |
| 42 | 11/1 | B8_AI_Tutorial | yes (10 s) | moved 490 u on night rooftops, 30 fps; `finish` -> 19/1 -> B8_Captains_Interface | - |
| 44 | 11/2 | B8_Sewer_Junction | yes (39 s) | moved 1262 u, a fight, an SMG, a cutscene, agents arrive, 30 fps; `finish` -> 19/1 -> B8_Captains_Interface | - |
| 41 | 11/3 | B8_Dilapidated_Warehouse | yes (29 s) | moved 2447 u, 30 fps; "You failed to protect Roland" (escort) -> reload works; `finish` -> 19/1 -> B8_Captains_Interface | - |
| 43 | 11/4 | B8_Restaurant_Bar | yes (29 s) | moved 1552 u, a fight, 30 fps, no float mismatch at all; `finish` -> 19/1 -> B8_Captains_Interface | - |
| 20 | 11/7 | B8_Captains_Interface | mission select (no pad player) | the same flight interface (Captain Roland, Morpheus and Trinity, ...); A loads the chosen level (B8_Dilapidated_Warehouse, B8_AI_Tutorial seen); with every `m_bits28` bit set a B8 mission's end goes 19/1 -> B9_Teahouse | - |
| 21 | 12/0 | B9_Teahouse | yes (12 s) | lv-late 2026-11-05: moved 1486 u, Seraph fight, 30 fps, no trap / mismatch (docs/findings/port_levels_late.md) | - |
| 47 | 12/1 | B9_Teahouse_Part2 | yes (24 s) | moved 1852 u, Seraph fight (scripted play loses: "not the One", expected) | - |
| 45 | 12/2 | B9_Chinese_Market | yes (23 s) | moved 1648 u, pole fight above fire | - |
| 46 | 12/3 | B9_Movie_Theatre | yes (39 s) | moved 1188 u; the movie `serpahfight_256` is a projector light: projected onto the fighters in its beam (they look "re-costumed") and, clamped, as streaks on the screen; movie texture and projector target checked correct (port_levels_late.md), believed as on the Xbox | - |
| 22 | 13/0 | B10_Big_Brawl | yes (5 s) | moved 3252 u, Burly Brawl, 30 fps | - |
| 23 | 14/0 | B11_Great_Hall | yes (4 s) | moved 2072 u; Neo killed while idle -> Mission failed -> RELOAD LEVEL works | - |
| 24 | 14/1 | B11_Endless_Chambers_A | yes (2 s) | moved 2830 u, door corridors, no enemy near | - |
| 25 | 14/2 | B11_Endless_Chambers_B | yes (31 s) | moved 1186 u | - |
| 26 | 14/3 | B11_Endless_Chambers_C | yes (40 s) | moved 2571 u, armoury hall | - |
| 27 | 15/0 | B12_Television_Superstore | yes (41 s) | moved 1975 u, TV wall with Smith's face | - |
| 28 | 15/1 | B12_Old_Church | yes (19 s) | moved 2210 u, no enemy near in 30 s | - |
| 29 | 15/2 | B12_Senate_Floor | yes (94 s) | moved 3693 u, staff fight with agents; once "free of 0x4CBEBC20: not a heap block" (a double free, ignored by the port) | - |
| 34 | 16/0 | B12_5_Bane | no player control by design | an 81 s in-engine cutscene, then the game loads 17/1 B13_Street itself (same with or without A); after the chapter end it starts from blocks preloaded in 19/1 (see B13_Street) | - |
| - | 17/0 | B13_Crater (no chapter) | yes (13 s) | Smith fight; Neo killed -> Mission failed -> RELOAD LEVEL loaded 17/4 B13_Sky (see port_levels_late.md) | - |
| 30 | 17/1 | B13_Street | yes (47 s) | moved 2631 u, rain, rows of Smiths. Reached Senate -> 19/1 -> Bane -> Street it sometimes had no transition movie, ~135 s black, a white Smith crowd and a trap in `~SX3ActorEntry` when unloaded. Cause: the space-warp phantoms' `hkShapePhantomCinfo` was never constructed in the port (a library header's implicit inline constructor took the original's name), its destructor freed stack garbage into SXAlloc heap 0, which then failed every allocation from the next level change on (port_levels_late.md "Root cause") | fixed (PON_PORT, SX2SimpleSpaceWarp.cpp) |
| 48 | 17/2 | B13_Canyon | yes (4 s) | flying chase; ends itself after ~76 s -> 17/3 B13_Building_Interior | - |
| - | 17/3 | B13_Building_Interior (no chapter) | yes (2 s) | moved 3899 u, Smith fight | - |
| 31 | 17/4 | B13_Sky | yes (2 s) | flying fight above the city | - |
| 32 | 17/5 | B13_Mega_Smith | yes (4 s) | the giant Smith, flying | - |
| 33 | 19/3 | Credits | (no control) | plays 355 s to its end, then the GAME MENU; A skips it | - |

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
