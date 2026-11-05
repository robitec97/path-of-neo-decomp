# Scripts for unattended runs of the Mac port

Run with `tools/port_run.py` (it copies saves into a private data folder, so
the owner's own saves are never written). The scripts expect LOAD GAME to reach
`B1_Lobby_Dream`: use the fixed save `--saves-from ~/tools/pon-port/fixtures/saves_b1/U`
(the owner's save of 2026-11-02 22:51). `--saves` copies the owner's current
saves, which move on as they play (on 2026-11-03 evening: `B2_Rat_Maze`).

```sh
python3 -I tools/port_run.py /tmp/run1 --saves-from ~/tools/pon-port/fixtures/saves_b1/U --seconds 330 \
    --script tools/port_scripts/to_gameplay.txt --append my_test.txt
```

Regression test of the whole path (boot, LOAD GAME, control, movement, the
fight, no traps, 30 fps): `python3 -I tools/port_regress.py [OUTDIR]` (about
4 minutes; exit code 1 on a failure).

Commands: `port/host/input/script.c` (wait, until, pressuntil, press/hold/release,
watch, watchmem, untilmem, shot, log, quit; since 2026-11-03 also `untilcontrol`,
`ontimeout continue|quit`, `poke`, `unlockall`; since 2026-11-05 `rimscan`, `finish`, `nextlevel`,
`loadlevel`, and "level" log lines for every level change). `PON_SCRIPT_ONLY=1` makes the
script port 0's only input (keys typed into another window cannot leak in);
`PON_UNLOCK_ALL=1` unlocks every chapter of Level Select without a script.

Every level from Level Select (boot, LOAD GAME, Level Select, the level, its movie
and cutscene, player control, movement, attacks, enemies; summary of traps, float
mismatches, frame rate): `tools/port_level.py OUTDIR LEVEL` (`--list` names the
levels; `--no-play` stops at control). Results: docs/findings/port_levels.md.

```sh
python3 -I tools/port_level.py /tmp/b3 B3_Dojo --build ~/tools/pon-port/agents/levels2
```

Level-to-level transitions the game's way (docs/findings/port_levels_b5.md, recipe at the top):
`finish` makes the level's own RIM script run its REQUESTLOADLEVEL (the end of the level),
`nextlevel` waits for the next level (past the chapter end 19/1: autosave, then the upgrade
screen, where it buys the offered upgrade and leaves with START; also after Continue Game). `tools/port_level.py OUTDIR LEVEL --finish` (or `--finish-chain COUNT`) appends them
after the play part (or after control with `--no-play`):

```sh
python3 -I tools/port_level.py /tmp/b5 B5_Lobby --no-play --finish-chain 3 --seconds 1200 PON_MOVIE_SKIP=2
```

Long sessions (resources sampled every minute, leaks, hangs): `tools/port_soak.py OUTDIR long
LEVEL --minutes 60`, `... loads L1,L2,... --rounds 2` (Level Select, play, EXIT TO MENU, again),
`... saves --rounds 6` (level-end autosave, LOAD GAME, Continue Game), `... summary`; the game logs a
`soak` line every `PON_SOAK_STATS` seconds. Results: docs/findings/port_soak.md. Script lesson: a
`shot` stalls the game's thread for the PNG (~0.2 s at render scale 2), so a 0.15 s `press` right
after it can be lost: wait ~1.5 s after a shot before pressing.

| Script | What it does | Needs |
|---|---|---|
| `to_level_select.txt` | boot, LOAD GAME slot 1, GAME MENU, every chapter unlocked (`unlockall`), LEVEL SELECT with the cursor on the first cell (RIGHT/DOWN move it, RT/LT change the page, A loads); about 30 s. `tools/port_level.py` adds the lines that load any level | `--saves-from ~/tools/pon-port/fixtures/saves_b1/U` |
| `level_play.txt` | append once the player has control: ~30 s of movement (forward, right, back, left), attacks, 12 s idle for enemies, attacks; `play0`..`play5.png` | control (`untilcontrol`) |
| `to_fight.txt` | append after `to_gameplay.txt`: runs into the guards' cutscene and fights them for ~20 s (closest approach to a guard in a coordinator run: 70 units) | `to_gameplay.txt` first |
| `to_gameplay.txt` | boot, LOAD GAME slot 1, Continue Game, `B1_Lobby_Dream`, intro cutscenes skipped with A, the red pill, until the player has control (viewport letterbox flag `0x002EEC5C -> +0x4C8` back to 0); about 3-4 minutes | `--saves-from ~/tools/pon-port/fixtures/saves_b1/U` ("Matrix PON Game 1" in `B1_Lobby_Dream`) |
| `to_menu.txt` | boot, the intro movies skipped, the first menu screen (`menu.png`: the autosave notice without saves, the main menu with `--saves`), A, `main.png`; about 30 s. The Linux/Windows smoke test (docs/PORTING.md, "Building for Linux and Windows") | nothing |

Useful memory (`watchmem`): the player actor is `0x002EEC54 *0x144` (GamePointers
+0x144); its position `... *0xCC f3`; its AI `... *0x178`, the AI placement
matrix `... *0x178 *0x40 f16`; its Havok character controller `... *0x468`,
the controller's Havok-space position and velocity `... *0x468 *0x10 f8`.
