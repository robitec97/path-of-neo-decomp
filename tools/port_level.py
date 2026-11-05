#!/usr/bin/env python3
"""Plays one level of the Mac port from Level Select and summarises the run.

    python3 -I tools/port_level.py OUTDIR LEVEL [--build DIR] [--seconds 600] [--saves-from U_DIR]
                                   [--no-play] [--append EXTRA.txt] [--finish | --finish-chain COUNT]
                                   [--finish-args ARGS]
                                   [ENV=VALUE ...]
    python3 -I tools/port_level.py --list

LEVEL: a level file name (B3_Dojo, case-insensitive), a chapter (c5) or LEVEL/LOADPOINT (5/5).

The script (OUTDIR/script.txt, run by tools/port_run.py with a private data folder):
  tools/port_scripts/to_level_select.txt   boot, LOAD GAME slot 1 (the fixed first-level save),
                                           every chapter unlocked (`unlockall`), LEVEL SELECT
  generated                                the first cell's chapter record and the current level
                                           record point at LEVEL (two `poke`s), A: the game's own
                                           LouieHook_LoadChapter loads it (docs/findings/port_levels.md)
  untilcontrol A 2 any                     the level's movie and cutscene (A skips cutscene lines)
                                           until the player has control
  tools/port_scripts/level_play.txt        movement, attacks, enemies, screenshots (unless --no-play)
  --finish, --finish-chain COUNT           then once / COUNT times: `finish` (the level's own RIM script runs
                                           its REQUESTLOADLEVEL: the game ends the level its way),
                                           `nextlevel` (past the chapter end 19/1: the offered upgrade
                                           bought, START), control in the next level, shots next<i>.png
                                           (docs/findings/port_levels_b5.md)

Prints: loaded, control, movement, traps, missing functions, float mismatches, guest asserts,
frame rate, screenshots; also OUTDIR/summary.txt. Exit code: port_run.py's (0 = the script ran
to its `quit`).
"""
import argparse
import math
import os
import re
import statistics
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
SCRIPTS = os.path.join(ROOT, "tools", "port_scripts")
HOME = os.path.expanduser("~")

# (level, load point, file, chapter): GamePointers level / load point (ScriptSetup.cpp
# Ss_BuildLevelLists) and the chapter of g_loadSaveLevels (LoadSaveManager.cpp), None when the
# load point has no chapter (reached from the level before it).
LEVELS = [
    (3, 0, "B1_Lobby_Dream", 0),
    (4, 0, "B2_Rat_Maze", 1), (4, 1, "B2_Scaffolding", 35), (4, 2, "B2_Chased_Streets", 2),
    (5, 0, "B3_KungFu_Compound", 3), (5, 1, "B3_Bamboo_Forest", 4), (5, 2, "B3_Japanese_winter", 5),
    (5, 3, "B3_Axe_Army", 6), (5, 4, "B3_Gunrunners", 7), (5, 5, "B3_Dojo", 8),
    (6, 0, "B4_Lafayette_Hotel", 9), (6, 2, "B4_Sewer_Underground", 10),
    (7, 0, "B5_Lobby", 11), (7, 1, "B5_Ascent_Rooftop", 12), (7, 2, "B5_Helicopter", 13),
    (8, 0, "B6_Subway_Showdown", 14), (8, 1, "B6_Train_Station", 15), (8, 3, "B6_Urban_Sprawl", 16),
    (9, 0, "B6_5_Hotel_Hallway", 17),
    (10, 1, "B7_Hallway_Warehouse_Loft", 37), (10, 2, "B7_Chinatown", 38), (10, 3, "B7_Library_Meuseum", 39),
    (10, 5, "B7_Church_Tower", 36), (10, 8, "B7_Club_Hel", 40), (10, 9, "B7_Red_Pill_Interface", 18),
    (11, 0, "B8_Captains_Meeting", 19), (11, 1, "B8_AI_Tutorial", 42), (11, 2, "B8_Sewer_Junction", 44),
    (11, 3, "B8_Dilapidated_Warehouse", 41), (11, 4, "B8_Restaurant_Bar", 43), (11, 7, "B8_Captains_Interface", 20),
    (12, 0, "B9_Teahouse", 21), (12, 1, "B9_Teahouse_Part2", 47), (12, 2, "B9_Chinese_Market", 45),
    (12, 3, "B9_Movie_Theatre", 46),
    (13, 0, "B10_Big_Brawl", 22),
    (14, 0, "B11_Great_Hall", 23), (14, 1, "B11_Endless_Chambers_A", 24), (14, 2, "B11_Endless_Chambers_B", 25),
    (14, 3, "B11_Endless_Chambers_C", 26),
    (15, 0, "B12_Television_Superstore", 27), (15, 1, "B12_Old_Church", 28), (15, 2, "B12_Senate_Floor", 29),
    (16, 0, "B12_5_Bane", 34),
    (17, 0, "B13_Crater", None), (17, 1, "B13_Street", 30), (17, 2, "B13_Canyon", 48),
    (17, 3, "B13_Building_Interior", None), (17, 4, "B13_Sky", 31), (17, 5, "B13_Mega_Smith", 32),
    (19, 3, "Credits", 33),
]


def find_level(spec):
    s = spec.strip()
    for lv in LEVELS:
        if s.lower() == lv[2].lower():
            return lv
    m = re.fullmatch(r"c(\d+)", s, re.I)
    if m:
        for lv in LEVELS:
            if lv[3] == int(m.group(1)):
                return lv
    m = re.fullmatch(r"(\d+)/(\d+)", s)
    if m:
        for lv in LEVELS:
            if (lv[0], lv[1]) == (int(m.group(1)), int(m.group(2))):
                return lv
        return (int(m.group(1)), int(m.group(2)), "", None)
    sys.exit(f"unknown level {spec!r} (--list)")


# untilcontrol's buttons per level (default: A every 2 s while there is no control): B1's intro
# needs LEFT for the red pill (to_gameplay.txt).
SKIP = {"B1_Lobby_Dream": "A,LEFT 1.5 any"}


def go_lines(level, lp, name):
    v = (lp << 16) | level
    return f"""log --- load {name or '?'} ({level}/{lp})
# the first cell's chapter record (g_saveGame.levels[0] +4: level, load point) and the current
# level record (*0x002EED60 +4, for load points without a chapter) name the level; A loads it
poke 0x002F04F0 u32 0x{v:08X}
poke 0x002EED60 *4 u32 0x{v:08X}
press A
timeout 150
until .lvl_3
log --- level file open
ontimeout continue
timeout 420
untilcontrol {SKIP.get(name, "A 2 any")}
ontimeout quit
"""


def finish_lines(count, args, no_play):
    text = "shot control.png\nwait 1\n" if no_play else ""
    for i in range(1, count + 1):
        text += f"""log --- finish {i}
ontimeout continue
rimscan
finish {args}
timeout 420
nextlevel
log --- next level {i}
shot next{i}.png
untilcontrol A 2 any
shot next{i}_control.png
wait 1
"""
    return text + "quit 0\n"


def summarise(out, name):
    lines = open(os.path.join(out, "stdout.log"), errors="replace").read().splitlines()
    res = {}

    def t_of(l):
        m = re.match(r"\[\s*([\d.]+)", l)
        return float(m.group(1)) if m else None

    res["loaded"] = any(name and ("levels\\" + name.lower() + ".lvl_3") in l.lower() and "open" in l for l in lines)
    ctl = [l for l in lines if "player control after" in l or "no player control within" in l]
    res["control"] = ctl[0].split("] ", 1)[-1] if ctl else "-"   # the first: after the level loaded
    res["traps"] = [l for l in lines if re.search(r"\btrap\s*\]", l)]
    res["nofunc"] = sorted({re.sub(r"^\[[^\]]*\]\s*", "", l) for l in lines if "no function there" in l})
    res["float"] = sorted({re.sub(r"^\[[^\]]*\]\s*", "", l)[:160] for l in lines if "FLOAT MISMATCH" in l})
    res["asserts"] = [l for l in lines if re.search(r"assert", l, re.I) and "guest" in l][:10]
    res["guest"] = len([l for l in lines if re.search(r"\bguest\s*\]", l)])
    res["movies"] = [re.sub(r"^\[[^\]]*\]\s*", "", l).split(":")[0] for l in lines if re.search(r"movie\s*\] Movies", l)]
    res["script"] = [re.sub(r"^\[[^\]]*\]\s*", "", l) for l in lines if "script]" in l and ("---" in l or "quit" in l or "continuing" in l or "quitting" in l)]
    res["shots"] = [l.split("saved to ")[-1] for l in lines if "saved to" in l]
    res["levels"] = [re.sub(r"^\[[^\]]*\]\s*", "", l) for l in lines if re.search(r"level\s*\] now ", l)]
    res["finish"] = [re.sub(r"^\[[^\]]*\]\s*", "", l) for l in lines
                     if re.search(r"rim\s*\] (finish|loadlevel)", l) or ("script]" in l and ("next level" in l or "still in level" in l))]
    # movement after "--- play": the largest horizontal distance from the first position
    play_t = next((t_of(l) for l in lines if "--- play" in l), None)
    pos, frames = [], []
    for l in lines:
        m = re.search(r"\[\s*([\d.]+) watch\s*\] frame (\d+): player \S+ pos (\S+) (\S+) (\S+)", l)
        if m:
            t = float(m.group(1))
            frames.append((t, int(m.group(2))))
            if play_t is not None and t >= play_t:
                pos.append((float(m.group(3)), float(m.group(5))))
    res["moved"] = max((math.hypot(x - pos[0][0], z - pos[0][1]) for x, z in pos), default=None)
    fps = [(f2 - f1) / (t2 - t1) for (t1, f1), (t2, f2) in zip(frames, frames[1:]) if t2 > t1 and f2 > f1]
    res["fps"] = statistics.median(fps) if fps else None
    res["quit"] = next((l for l in lines if re.search(r"main\s*\] quit", l)), None)
    res["last"] = lines[-1] if lines else ""
    return res


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("outdir", nargs="?")
    ap.add_argument("level", nargs="?")
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--build", default=os.environ.get("PON_PORT_BUILD", os.path.join(HOME, "tools/pon-port/build")))
    ap.add_argument("--seconds", type=float, default=600)
    ap.add_argument("--saves-from", default=os.path.join(HOME, "tools/pon-port/fixtures/saves_b1/U"))
    ap.add_argument("--no-play", action="store_true", help="stop at player control (a screenshot, then quit)")
    ap.add_argument("--append", action="append", default=[], help="more script lines after control (before the play)")
    ap.add_argument("--finish", action="store_const", const=1, default=0,
                    help="after the play (or control): end the level the game's way (script `finish`), then the next level")
    ap.add_argument("--finish-chain", type=int, dest="finish", metavar="COUNT",
                    help="as --finish, COUNT levels in a row")
    ap.add_argument("--finish-args", default="", help="arguments of each `finish` (N | LEVEL/LP, `now`)")
    ap.add_argument("--summary-only", action="store_true", help="summarise an earlier run in OUTDIR")
    a, env = ap.parse_known_args()
    if a.list:
        for lv in LEVELS:
            print(f"{lv[0]:>2}/{lv[1]:<2} {lv[2]:<28} chapter {lv[3] if lv[3] is not None else '-'}")
        return
    if not a.outdir or not a.level:
        ap.error("OUTDIR and LEVEL are needed")
    level, lp, name, chapter = find_level(a.level)
    out = os.path.abspath(a.outdir)
    os.makedirs(out, exist_ok=True)
    if not a.summary_only:
        go = os.path.join(out, "go.txt")
        open(go, "w").write(go_lines(level, lp, name))
        tail = os.path.join(out, "tail.txt")
        open(tail, "w").write("shot control.png\nwait 1\nquit 0\n")
        cmd = [sys.executable, "-I", os.path.join(ROOT, "tools", "port_run.py"), out, "--saves-from", a.saves_from,
               "--seconds", str(a.seconds), "--build", a.build,
               "--script", os.path.join(SCRIPTS, "to_level_select.txt"), "--append", go]
        for p in a.append:
            cmd += ["--append", p]
        if a.finish:
            if not a.no_play:   # the play part without its quit
                play = os.path.join(out, "play.txt")
                open(play, "w").write("".join(l for l in open(os.path.join(SCRIPTS, "level_play.txt"))
                                              if not l.startswith("quit")))
                cmd += ["--append", play]
            fin = os.path.join(out, "finish.txt")
            open(fin, "w").write(finish_lines(a.finish, a.finish_args, a.no_play))
            cmd += ["--append", fin]
        else:
            cmd += ["--append", tail if a.no_play else os.path.join(SCRIPTS, "level_play.txt")]
        cmd += ["PON_RENDER_SCALE=1", "PON_SCRIPT_ONLY=1"] + env
        code = subprocess.run(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode
    else:
        code = None
    r = summarise(out, name)
    rep = [f"level     {name} ({level}/{lp}, chapter {chapter if chapter is not None else '-'}); exit {code}",
           f"loaded    {r['loaded']}",
           f"control   {r['control']}",
           f"moved     {r['moved']:.0f} units after '--- play'" if r["moved"] is not None else "moved     -",
           f"fps       {r['fps']:.1f} (median presents per second)" if r["fps"] else "fps       -",
           f"movies    {', '.join(r['movies']) or '-'}",
           f"traps     {len(r['traps'])}" + "".join("\n          " + l[:200] for l in r["traps"][:5]),
           f"nofunc    {len(r['nofunc'])}" + "".join("\n          " + l[:200] for l in r["nofunc"][:5]),
           f"float     {len(r['float'])}" + "".join("\n          " + l for l in r["float"]),
           f"asserts   {len(r['asserts'])}" + "".join("\n          " + l[:200] for l in r["asserts"]),
           f"guest     {r['guest']} debug lines",
           f"quit      {r['quit'] or '-'}",
           f"script    " + " | ".join(r["script"][-8:]),
           f"levels    " + " | ".join(r["levels"]),
           f"finish    " + "".join("\n          " + l[:200] for l in r["finish"]),
           f"shots     {' '.join(r['shots'])}",
           f"last      {r['last'][:200]}"]
    text = "\n".join(rep)
    print(text)
    open(os.path.join(out, "summary.txt"), "w").write(text + "\n")
    sys.exit(code or 0)


if __name__ == "__main__":
    main()
