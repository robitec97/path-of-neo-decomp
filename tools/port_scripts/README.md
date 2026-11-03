# Scripts for unattended runs of the Mac port

Run with `tools/port_run.py` (it copies the owner's saves into a private data
folder with `--saves`, so the owner's own saves are never written):

```sh
python3 -I tools/port_run.py /tmp/run1 --saves --seconds 330 \
    --script tools/port_scripts/to_gameplay.txt --append my_test.txt
```

Regression test of the whole path (boot, LOAD GAME, control, movement, the
fight, no traps, 30 fps): `python3 -I tools/port_regress.py [OUTDIR]` (about
4 minutes; exit code 1 on a failure).

Commands: `port/host/input/script.c` (wait, until, pressuntil, press/hold/release,
watch, watchmem, untilmem, shot, log, quit).

| Script | What it does | Needs |
|---|---|---|
| `to_fight.txt` | append after `to_gameplay.txt`: runs into the guards' cutscene and fights them for ~20 s (closest approach to a guard in a coordinator run: 70 units) | `to_gameplay.txt` first |
| `to_gameplay.txt` | boot, LOAD GAME slot 1, Continue Game, `B1_Lobby_Dream`, intro cutscenes skipped with A, the red pill, until the player has control (viewport letterbox flag `0x002EEC5C -> +0x4C8` back to 0); about 3-4 minutes | `--saves` (the owner's save "Matrix PON Game 1") |
| `to_menu.txt` | boot, the intro movies skipped, the first menu screen (`menu.png`: the autosave notice without saves, the main menu with `--saves`), A, `main.png`; about 30 s. The Linux/Windows smoke test (docs/PORTING.md, "Building for Linux and Windows") | nothing |

Useful memory (`watchmem`): the player actor is `0x002EEC54 *0x144` (GamePointers
+0x144); its position `... *0xCC f3`; its AI `... *0x178`, the AI placement
matrix `... *0x178 *0x40 f16`; its Havok character controller `... *0x468`,
the controller's Havok-space position and velocity `... *0x468 *0x10 f8`.
