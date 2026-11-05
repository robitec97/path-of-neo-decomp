#!/usr/bin/env python3
"""Long-session (soak) runs of the Mac port: one game process for a long time, resources sampled.

    python3 -I tools/port_soak.py OUTDIR long  LEVEL [--minutes 60]       play LEVEL in a loop
    python3 -I tools/port_soak.py OUTDIR loads LEVEL[,LEVEL...] [--rounds N]  level after level,
                                                     back to the front end through the pause menu
    python3 -I tools/port_soak.py OUTDIR saves [--rounds N]    save (level end) / LOAD GAME / Continue cycles
    python3 -I tools/port_soak.py OUTDIR script FILE [--minutes M]        any script (port_scripts/*.txt)
    python3 -I tools/port_soak.py OUTDIR summary                          summarise an earlier run
    common: [--build DIR] [--interval 60] [--stats 30] [--rss-limit-gb 3] [ENV=VALUE ...]

The game runs like tools/port_run.py does (private data folder OUTDIR/data with the fixed
first-level save, PON_SCRIPT_ONLY=1, a time limit) with PON_SOAK_STATS=--stats, so its log has
a `soak` line every --stats seconds (port/host/soak/soak.c: guest heap, NoisePilot3 heap, GL
objects, DirectSound buffers, guest handles, host footprint / malloc / threads / fds, frame
times). Every --interval seconds this script samples the process from outside too (ps RSS,
`footprint` and its graphics / malloc / VM categories, lsof, threads). The run is stopped when
RSS passes --rss-limit-gb.

OUTDIR gets script.txt, stdout.log, samples.tsv (outside), soak.tsv (the game's lines),
summary.txt (start / end / min / max / slope per hour of each quantity, after the first
--warmup minutes). docs/findings/port_soak.md has the results.
"""
import argparse
import os
import re
import shutil
import signal
import subprocess
import sys
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import port_level  # noqa: E402  (LEVELS, go_lines)

SCRIPTS = os.path.join(ROOT, "tools", "port_scripts")
HOME = os.path.expanduser("~")
SAVES_B1 = os.path.join(HOME, "tools/pon-port/fixtures/saves_b1/U")

# One loop of play (~60 s): the four directions, attacks, standing for enemies, attacks.
# `untilcontrol A 1.5 any` before each part presses A through prompts, cutscenes, "Mission
# Failed" (A retries).
PLAY_LOOP = """log --- loop {n}
untilcontrol A 1.5 any
hold LY 32767
wait 5
release LY
untilcontrol A 1.5 any
hold LX 32767
wait 5
release LX
untilcontrol A 1.5 any
hold LY-
wait 5
release LY-
untilcontrol A 1.5 any
hold LX-
wait 5
release LX-
untilcontrol A 1.5 any
hold LY 16000
press X
wait 0.4
press X
wait 0.4
press Y
wait 0.4
press X
wait 0.4
press X
wait 0.4
press Y
wait 0.4
press X
wait 0.4
press Y
wait 0.4
release all
untilcontrol A 1.5 any
wait 8
press X
wait 0.4
press Y
wait 0.4
press X
wait 0.4
press X
wait 0.4
press Y
wait 0.4
wait 2
"""


def level_by_name(spec):
    return port_level.find_level(spec)


def script_long(level, minutes):
    lv, lp, name, _ch = level_by_name(level)
    s = open(os.path.join(SCRIPTS, "to_level_select.txt")).read().rstrip("\n") + "\n"
    s += port_level.go_lines(lv, lp, name)
    s += "ontimeout continue\ntimeout 30\nwatch 300\n"
    loops = int(minutes * 60 / 55) + 2
    for n in range(loops):
        s += PLAY_LOOP.format(n=n)
        if n % 10 == 0:
            s += f"shot loop{n:03d}.png\n"
    s += "log --- soak done\nquit 0\n"
    return s


# From player control back to the front end's GAME MENU (seen on the Mac, 2026-11-05): START
# opens the pause menu (RESUME GAME, OBJECTIVES, OPTIONS, CONTROLS, RETRY, EXIT TO MENU; the
# cursor on RESUME GAME, UP wraps to EXIT TO MENU), A, then "Are you sure you wish to leave the
# game?" A CONFIRM. The front end comes back on the GAME MENU (Continue Game, Level Select,
# Extras, Quit) with the cursor on Continue Game; its movie system logs criMw_SetPath again.
# (Level files are logged only at their first open: `until .lvl_3` cannot see a second load.)
# A `shot` stalls the game's thread while the PNG is written (~0.2 s at render scale 2): a
# 0.15 s press right after it is lost, hence the waits after shots and the 0.3 s presses.
QUIT_TO_MENU = """log --- quit to the front end {n}
untilcontrol A 1.5 any
press START 0.3
wait 2
press UP 0.3
wait 1
shot pause{n:02d}.png
wait 1.5
press A 0.3
wait 3
shot quit{n:02d}.png
wait 1.5
press A 0.3
timeout 60
until now 19/2
log --- front end {n}
wait 6
shot menu{n:02d}.png
wait 1.5
press DOWN 0.3
wait 1.5
press A 0.3
wait 3
log --- level select {n}
"""


def go_lines(level, lp, name):
    v = (lp << 16) | level
    return f"""log --- load {name} ({level}/{lp})
poke 0x002F04F0 u32 0x{v:08X}
poke 0x002EED60 *4 u32 0x{v:08X}
press A
ontimeout continue
timeout 420
untilcontrol {port_level.SKIP.get(name, "A 2 any")}
timeout 30
"""


def script_loads(levels, rounds, play_loops):
    s = open(os.path.join(SCRIPTS, "to_level_select.txt")).read().rstrip("\n") + "\n"
    n = 0
    for r in range(rounds):
        for level in levels:
            lv, lp, name, _ch = level_by_name(level)
            s += f"log --- round {r} load {n}\n"
            s += go_lines(lv, lp, name)
            s += f"shot control{n:02d}.png\n"
            for k in range(play_loops):
                s += PLAY_LOOP.format(n=f"{n}.{k}")
            s += QUIT_TO_MENU.format(n=n)
            n += 1
    s += "log --- soak done\nquit 0\n"
    return s


# Save / load cycles (seen on the Mac, 2026-11-05): B2_Scaffolding from Level Select, `finish`
# ends it the game's way -> B2_Chased_Streets, whose load writes the autosave into the loaded
# slot (SX2Game_InitLevel, docs/findings/port_levels_b5.md); back to the GAME MENU, its Quit (UP
# from Continue Game wraps to it) -> the main menu with LOAD GAME selected, A -> the slot list,
# A -> slot 1 is read from disk -> GAME MENU, Continue Game -> the saved level must load (4/2).
GAME_MENU_TO_LOAD = """log --- load game {n}
press UP 0.3
wait 1.5
press A 0.3
wait 4
shot main{n:02d}.png
wait 1.5
press A 0.3
wait 3
shot slots{n:02d}.png
wait 1.5
press A 0.3
wait 4
log --- continue game {n}
press A 0.3
ontimeout continue
timeout 300
nextlevel
untilcontrol A 2 any
timeout 30
log --- continued {n}
shot cont{n:02d}.png
wait 1.5
"""


def script_saves(cycles):
    s = open(os.path.join(SCRIPTS, "to_level_select.txt")).read().rstrip("\n") + "\n"
    for n in range(cycles):
        s += f"log --- save cycle {n}\n"
        s += go_lines(4, 1, "B2_Scaffolding")
        s += "finish\ntimeout 300\nnextlevel\nuntilcontrol A 2 any\ntimeout 30\n"
        s += f"log --- saved {n}\nshot saved{n:02d}.png\nwait 1.5\n"
        q = QUIT_TO_MENU.format(n=n)
        s += q.split("press DOWN 0.3")[0]            # to the GAME MENU only
        s += GAME_MENU_TO_LOAD.format(n=n)
        s += QUIT_TO_MENU.format(n=100 + n)            # back to the GAME MENU, then Level Select
        s += "unlockall\n"
    s += "log --- soak done\nquit 0\n"
    return s


# ---- sampling ----------------------------------------------------------------------------------
def sh(cmd):
    try:
        return subprocess.run(cmd, capture_output=True, text=True, timeout=20).stdout
    except Exception:
        return ""


def mb(text):
    m = re.match(r"\s*([\d.]+)\s*(B|KB|MB|GB)", text)
    if not m:
        return None
    v = float(m.group(1))
    return v * {"B": 1 / 1048576, "KB": 1 / 1024, "MB": 1, "GB": 1024}[m.group(2)]


def sample(pid):
    r = {}
    out = sh(["ps", "-o", "rss=", "-p", str(pid)]).strip()
    r["rss_mb"] = int(out) / 1024 if out.isdigit() else None
    fp = sh(["footprint", "-p", str(pid)])
    m = re.search(r"Footprint:\s*([\d.]+\s*[KMG]?B)", fp)
    r["footprint_mb"] = mb(m.group(1)) if m else None
    cats = {"graphics": 0.0, "malloc": 0.0, "vm": 0.0, "iosurface": 0.0}
    for line in fp.splitlines():
        m = re.match(r"\s*([\d.]+ [KMG]?B)\s+([\d.]+ [KMG]?B)\s+([\d.]+ [KMG]?B)\s+\d+\s+(.*)", line)
        if not m:
            continue
        dirty, cat = mb(m.group(1)) or 0, m.group(4)
        if "graphics" in cat:
            cats["graphics"] += dirty
        elif cat.startswith("MALLOC"):
            cats["malloc"] += dirty
        elif "VM_ALLOCATE" in cat:
            cats["vm"] += dirty
        elif "IOSurface" in cat:
            cats["iosurface"] += dirty
    for k, v in cats.items():
        r["fp_" + k + "_mb"] = round(v, 1)
    lsof = sh(["lsof", "-p", str(pid)])
    r["lsof"] = max(0, len(lsof.splitlines()) - 1)
    r["lsof_reg"] = sum(1 for l in lsof.splitlines() if " REG " in l)
    th = sh(["ps", "-M", "-p", str(pid)])
    r["threads"] = max(0, len(th.splitlines()) - 1)
    # CPU: cumulative time ([[dd-]hh:]mm:ss.cc) -> percent of one core since the last sample
    t = sh(["ps", "-o", "time=", "-p", str(pid)]).strip()
    secs = None
    if t:
        days, _, rest = t.rpartition("-")
        parts = [float(x) for x in rest.split(":")]
        secs = sum(v * 60 ** i for i, v in enumerate(reversed(parts))) + (float(days) * 86400 if days else 0)
    now = time.time()
    prev = _cpu_prev.get(pid)
    r["cpu_pct"] = round(100 * (secs - prev[0]) / (now - prev[1]), 1) if secs is not None and prev else None
    if secs is not None:
        _cpu_prev[pid] = (secs, now)
    return r


_cpu_prev = {}


def run(out, script_text, seconds, build, interval, stats, rss_limit, env_extra):
    os.makedirs(out, exist_ok=True)
    data = os.path.join(out, "data")
    os.makedirs(data, exist_ok=True)
    dst = os.path.join(data, "U")
    shutil.rmtree(dst, ignore_errors=True)
    shutil.copytree(SAVES_B1, dst)
    script = os.path.join(out, "script.txt")
    open(script, "w").write(script_text)
    env = dict(os.environ, PON_DATA=data, PON_INPUT_SCRIPT=script, PON_SCRIPT_ONLY="1", PON_RENDER_SCALE="1",
               PON_SOAK_STATS=str(stats))
    for kv in env_extra:
        k, _, v = kv.partition("=")
        env[k] = v
    log = open(os.path.join(out, "stdout.log"), "w")
    p = subprocess.Popen([os.path.join(build, "PathOfNeo")], cwd=out, env=env, stdout=log, stderr=subprocess.STDOUT)
    t0 = time.time()
    samples = open(os.path.join(out, "samples.tsv"), "w")
    keys = None
    code = None
    next_sample = t0
    stopped = ""
    # hang watch: no `soak` line (they come from presented frames) for 2.5 intervals -> `sample`
    logpath = os.path.join(out, "stdout.log")
    last_soak, last_soak_t, hangs, next_hang, log_off = 0, t0, 0, 0, 0
    while True:
        code = p.poll()
        if code is not None:
            break
        now = time.time()
        n = last_soak
        try:
            with open(logpath, "rb") as lf:
                lf.seek(log_off)
                chunk = lf.read()
            cut = chunk.rfind(b"\n") + 1
            log_off += cut
            n += chunk[:cut].count(b"| heap")
        except OSError:
            pass
        if n != last_soak:
            last_soak, last_soak_t = n, now
        elif n and now - last_soak_t > max(45, 2.5 * stats) and hangs < 3 and now >= next_hang:
            hangs += 1
            hp = os.path.join(out, f"hang{hangs}.txt")
            print(f"no presented frame for {now - last_soak_t:.0f} s at +{now - t0:.0f} s: sample -> {hp}")
            sh(["sample", str(p.pid), "3", "-file", hp])
            next_hang = now + 60
        if now - t0 > seconds:
            stopped = "time limit"
            break
        if now >= next_sample:
            next_sample = now + interval
            r = sample(p.pid)
            r = {"t": round(now - t0)} | r
            if keys is None:
                keys = list(r)
                samples.write("\t".join(keys) + "\n")
            samples.write("\t".join("" if r.get(k) is None else str(r.get(k)) for k in keys) + "\n")
            samples.flush()
            if r["rss_mb"] and r["rss_mb"] > rss_limit * 1024:
                stopped = f"RSS {r['rss_mb']:.0f} MB over the limit"
                break
        time.sleep(1)
    if code is None:
        p.send_signal(signal.SIGTERM)
        try:
            code = p.wait(10)
        except subprocess.TimeoutExpired:
            p.kill()
            p.wait()
            code = 124
    log.close()
    samples.close()
    print(f"game exit code {code} after {time.time() - t0:.0f} s"
          f"{'; stopped (SIGTERM, as Cmd+Q): ' + stopped if stopped else ''}")
    return 124 if stopped == "time limit" else code


# ---- summary -----------------------------------------------------------------------------------
SOAK_FIELDS = [
    ("fps", r"fps ([\d.]+)"), ("frame_avg_ms", r"avg ([\d.]+) max"), ("frame_max_ms", r"max ([\d.]+) ms over50"),
    ("over50", r"over50 (\d+)"),
    ("heap_pages_mb", r"heap pages ([\d.]+) MB"), ("heap_live_blocks", r"live (\d+) blocks"),
    ("heap_live_mb", r"blocks ([\d.]+) MB \(small"), ("heap_small_blocks", r"small (\d+) "),
    ("heap_small_mb", r"small \d+ ([\d.]+) MB"), ("heap_large_blocks", r"large (\d+) "),
    ("heap_large_mb", r"large \d+ ([\d.]+) MB"),
    ("contig_pages_mb", r"contig pages ([\d.]+) MB"), ("contig_live", r"contig pages [\d.]+ MB live (\d+)"),
    ("contig_live_mb", r"contig pages [\d.]+ MB live \d+ ([\d.]+) MB"),
    ("np3_used", r"np3 (\d+)/"), ("np3_allocs", r"bytes (\d+) allocs"),
    ("gl_tex", r"gl tex (\d+)"), ("gl_tex_mb", r"gl tex \d+ ([\d.]+) MB"), ("gl_rt", r"rt (\d+) "),
    ("gl_rt_mb", r"rt \d+ ([\d.]+) MB"), ("gl_fbo", r"fbo (\d+)"), ("gl_prog", r"prog (\d+)"),
    ("ds_buffers", r"ds (\d+) buffers"), ("ds_playing", r"(\d+) playing"),
    ("h_file", r"file (\d+)"), ("h_event", r"event (\d+)"), ("h_thread", r"thread (\d+)"), ("h_find", r"find (\d+)"),
    ("footprint_mb", r"footprint ([\d.]+)"), ("rss_mb", r"rss ([\d.]+)"), ("malloc_mb", r"malloc ([\d.]+)"),
    ("threads", r"threads (-?\d+)"), ("fds", r"fds (-?\d+)"),
]


def parse_soak(out):
    rows = []
    for line in open(os.path.join(out, "stdout.log"), errors="replace"):
        if " soak" not in line or "| heap" not in line:
            continue
        m = re.search(r"\bt (\d+) frame (\d+)", line)
        r = {"t": float(m.group(1)), "frame": int(m.group(2))}
        for k, rx in SOAK_FIELDS:
            mm = re.search(rx, line)
            r[k] = float(mm.group(1)) if mm else None
        rows.append(r)
    return rows


def slope(xs, ys):
    pts = [(x, y) for x, y in zip(xs, ys) if y is not None]
    if len(pts) < 3:
        return None
    n = len(pts)
    mx = sum(x for x, _ in pts) / n
    my = sum(y for _, y in pts) / n
    sxx = sum((x - mx) ** 2 for x, _ in pts)
    if not sxx:
        return None
    return sum((x - mx) * (y - my) for x, y in pts) / sxx


def table(rows, keys, warm):
    lines = []
    rows_w = [r for r in rows if r["t"] >= warm] or rows
    for k in keys:
        ys = [r.get(k) for r in rows_w]
        ys_ok = [y for y in ys if y is not None]
        if not ys_ok:
            continue
        s = slope([r["t"] / 3600 for r in rows_w], ys)
        lines.append(f"  {k:<18} start {ys_ok[0]:>10.1f}  end {ys_ok[-1]:>10.1f}  min {min(ys_ok):>10.1f}  "
                     f"max {max(ys_ok):>10.1f}  slope/h {s if s is not None else float('nan'):>9.1f}")
    return lines


def summarise(out, warm_minutes):
    warm = warm_minutes * 60
    soak = parse_soak(out)
    with open(os.path.join(out, "soak.tsv"), "w") as f:
        if soak:
            keys = list(soak[0])
            f.write("\t".join(keys) + "\n")
            for r in soak:
                f.write("\t".join("" if r[k] is None else str(r[k]) for k in keys) + "\n")
    samples = []
    p = os.path.join(out, "samples.tsv")
    if os.path.exists(p):
        lines = open(p).read().splitlines()
        if lines:
            keys = lines[0].split("\t")
            for l in lines[1:]:
                vals = l.split("\t")
                samples.append({k: (float(v) if v not in ("", "None") else None) for k, v in zip(keys, vals)})
    log = open(os.path.join(out, "stdout.log"), errors="replace").read().splitlines()
    rep = [f"run {out}", f"soak lines {len(soak)}, outside samples {len(samples)}; slopes after {warm_minutes} min"]
    rep.append("game (soak lines):")
    rep += table(soak, [k for k, _ in SOAK_FIELDS], warm)
    rep.append("outside (ps, footprint, lsof):")
    if samples:
        rep += table(samples, [k for k in samples[0] if k != "t"], warm)
    is_load = re.compile(r"--- load \S+ \(-?\d+/-?\d+\)")
    loads = [l for l in log if is_load.search(l)]
    # per load: the last soak line before its quit (or the end), the lowest fps while it played
    marks = []
    for l in log:
        m = re.match(r"\[\s*([\d.]+)", l)
        if m and (is_load.search(l) or "--- quit to the front end" in l):
            marks.append((float(m.group(1)), l.split("--- ", 1)[1]))
    if loads and soak:
        rep.append("per load (the last soak line before leaving it):")
        rep.append(f"  {'t':>6} {'level':<28} {'fps min':>7} {'footprint':>9} {'malloc':>7} {'tex':>5} {'rt':>4} "
                   f"{'rt MB':>6} {'prog':>5} {'np3 KB':>7} {'heap':>6} {'contig':>6} {'ds':>4} {'thr':>4}")
        for i, (t, what) in enumerate(marks):
            if not what.startswith("load"):
                continue
            end = next((tt for tt, w in marks[i + 1:] if w.startswith("quit")), 1e18)
            rows = [r for r in soak if t < r["t"] <= end + 1]
            if not rows:
                continue
            r = rows[-1]
            fmin = min((x["fps"] for x in rows[1:] if x["fps"]), default=r["fps"])
            rep.append(f"  {r['t']:>6.0f} {what[5:33]:<28} {fmin:>7.1f} {r['footprint_mb']:>9.1f} {r['malloc_mb']:>7.1f} "
                       f"{r['gl_tex']:>5.0f} {r['gl_rt']:>4.0f} {r['gl_rt_mb']:>6.1f} {r['gl_prog']:>5.0f} "
                       f"{r['np3_used'] / 1024:>7.0f} {r['heap_pages_mb']:>6.1f} {r['contig_pages_mb']:>6.1f} "
                       f"{r['ds_buffers']:>4.0f} {r['threads']:>4.0f}")
    ctl = [l for l in log if "player control after" in l]
    traps = [l for l in log if re.search(r"\btrap\s*\]", l)]
    rep.append(f"loads {len(loads)}, control reached {len(ctl)}, traps {len(traps)}")
    pre = [l for l in log if "preempted a guest thread" in l]
    if pre:
        m = re.search(r"\((\d+) so far\)", pre[-1])
        rep.append(f"preemptions: {m.group(1) if m else '?'} by the last report: {pre[-1][:160]}")
    if any("PON_PREEMPT=0" in l for l in log):
        rep.append("preemption off (PON_PREEMPT=0)")
    for l in traps[:5]:
        rep.append("  " + l[:200])
    for key in ("no function there", "FLOAT MISMATCH", "out of guest", "out of contiguous", "more than",
                "evicting", "fatal"):
        hits = [l for l in log if key in l]
        if hits:
            rep.append(f"'{key}': {len(hits)}: {hits[0][:200]}")
    rep.append("last: " + (log[-1][:200] if log else ""))
    text = "\n".join(rep)
    open(os.path.join(out, "summary.txt"), "w").write(text + "\n")
    print(text)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("outdir")
    ap.add_argument("mode", choices=["long", "loads", "saves", "script", "summary"])
    ap.add_argument("what", nargs="?")
    ap.add_argument("--minutes", type=float, default=60)
    ap.add_argument("--rounds", type=int, default=1)
    ap.add_argument("--play-loops", type=int, default=1)
    ap.add_argument("--build", default=os.environ.get("PON_PORT_BUILD", os.path.join(HOME, "tools/pon-port/build")))
    ap.add_argument("--interval", type=float, default=60)
    ap.add_argument("--stats", type=float, default=30)
    ap.add_argument("--rss-limit-gb", type=float, default=3)
    ap.add_argument("--warmup", type=float, default=5, help="minutes left out of the slopes")
    ap.add_argument("--seconds", type=float, help="time limit (default: from --minutes / the loads)")
    a, env = ap.parse_known_args()
    out = os.path.abspath(a.outdir)
    if a.mode == "summary":
        summarise(out, a.warmup)
        return
    if a.mode == "long":
        text = script_long(a.what, a.minutes)
        seconds = a.seconds or a.minutes * 60 + 600
    elif a.mode == "loads":
        levels = a.what.split(",")
        text = script_loads(levels, a.rounds, a.play_loops)
        seconds = a.seconds or len(levels) * a.rounds * (300 + 60 * a.play_loops) + 120
    elif a.mode == "saves":
        text = script_saves(a.rounds)
        seconds = a.seconds or a.rounds * 420 + 120
    else:
        text = open(a.what).read()
        seconds = a.seconds or a.minutes * 60
    code = run(out, text, seconds, a.build, a.interval, a.stats, a.rss_limit_gb, env)
    summarise(out, a.warmup)
    sys.exit(code)


if __name__ == "__main__":
    main()
