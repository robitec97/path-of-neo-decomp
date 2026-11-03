#!/usr/bin/env python3
"""Regression run of the Mac port: boot, LOAD GAME, the first level, movement, a fight.

    python3 -I tools/port_regress.py [OUTDIR] [--build DIR] [--seconds 480]

Plays tools/port_scripts/to_gameplay.txt, then
tools/port_scripts/to_fight.txt (its run-up is the movement check), with the fixed first-level save
~/tools/pon-port/fixtures/saves_b1/U (--saves-from; the owner's own saves move on as they play) copied into a
private data folder (tools/port_run.py), and checks:

  boot        the start screen level loads
  load        LOAD GAME reaches B1_Lobby_Dream
  control     the player gets control (to_gameplay.txt's last condition)
  moves       the stick moves the player at least 300 units in the first 3 s of the run-up
  fight       the fight script runs to its end
  separation  no other character comes closer than 20 units (horizontal) during the fight
  traps       no wasm trap, no missing function, no float mismatch (except into functions that
              read no arguments: 0x001B4AD0)
  fps         median presents per second in gameplay >= 28

Prints one line per check and exits 1 if any fails. Screenshots: OUTDIR/r*.png.
"""
import argparse
import os
import re
import statistics
import subprocess
import sys
import tempfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
SCRIPTS = os.path.join(ROOT, "tools", "port_scripts")

MOVE = """shot r0.png
watch 10
"""
END = """shot r1.png
wait 1
quit
"""


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("outdir", nargs="?")
    ap.add_argument("--build", default=os.environ.get("PON_PORT_BUILD", os.path.expanduser("~/tools/pon-port/build")))
    ap.add_argument("--seconds", type=float, default=480)
    ap.add_argument("--saves-from", default=os.path.expanduser("~/tools/pon-port/fixtures/saves_b1/U"),
                    help="U folder whose LOAD GAME reaches B1_Lobby_Dream")
    a = ap.parse_args()
    out = os.path.abspath(a.outdir or tempfile.mkdtemp(prefix="pon-regress-"))
    os.makedirs(out, exist_ok=True)
    extra = []
    for name, text in (("move.txt", MOVE), ("end.txt", END)):
        p = os.path.join(out, name)
        open(p, "w").write(text)
        extra.append(p)
    cmd = [sys.executable, "-I", os.path.join(ROOT, "tools", "port_run.py"), out, "--saves-from", a.saves_from, "--seconds", str(a.seconds),
           "--build", a.build, "--script", os.path.join(SCRIPTS, "to_gameplay.txt"), "--append", extra[0],
           "--append", os.path.join(SCRIPTS, "to_fight.txt"), "--append", extra[1]]
    subprocess.run(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    log = open(os.path.join(out, "stdout.log"), errors="replace").read().splitlines()

    def t_of(line):
        m = re.match(r"\[\s*([\d.]+)", line)
        return float(m.group(1)) if m else None

    def seen(text):
        return next((t_of(l) for l in log if text in l), None)

    watch = []   # (time, frame, x, z, nearest distance)
    for l in log:
        m = re.search(r"\[\s*([\d.]+) watch\s*\] frame (\d+): player \S+ pos (\S+) \S+ (\S+) .*nearest \S+ (\S+)", l)
        if m:
            watch.append((float(m.group(1)), int(m.group(2)), float(m.group(3)), float(m.group(4)), float(m.group(5))))
    results = []

    def check(name, ok, detail):
        results.append(ok)
        print(f"{'PASS' if ok else 'FAIL'}  {name:<11} {detail}")

    check("boot", seen("StartScreen.lvl_3") is not None, "start screen level loaded")
    check("load", seen("B1_Lobby_Dream.mmp_63") is not None, "LOAD GAME reached B1_Lobby_Dream")
    t_ctl = seen("--- gameplay")
    check("control", t_ctl is not None, f"player control at {t_ctl} s" if t_ctl else "never")
    t0 = seen("--- forward to the guards")
    moved = 0.0
    if t0:
        pts = [w for w in watch if t0 <= w[0] <= t0 + 3]
        if pts:
            moved = max(((p[2] - pts[0][2]) ** 2 + (p[3] - pts[0][3]) ** 2) ** 0.5 for p in pts)
    check("moves", moved >= 300, f"{moved:.0f} units in 3 s")
    t_f0, t_f1 = seen("--- fight"), seen("--- fight script done")
    check("fight", t_f0 is not None and t_f1 is not None, f"fight {t_f0}-{t_f1} s")
    near = [w[4] for w in watch if t_f0 and t_f1 and t_f0 <= w[0] <= t_f1 and w[4] > 0]
    check("separation", bool(near) and min(near) >= 20, f"closest {min(near):.1f} units" if near else "no samples")
    # FLOAT MISMATCH lines whose callee reads none of its arguments are harmless:
    # 0x001B4AD0 is the empty function the linker folded into four hkRigidMotion
    # slots, one of which passes two floats.
    benign = ("indirect call to 0x001B4AD0 ",)
    bad = [l for l in log if " trap " in l or "no function there" in l
           or ("FLOAT MISMATCH" in l and not any(b in l for b in benign))]
    check("traps", not bad, bad[0][:120] if bad else "none")
    g = [w for w in watch if t_ctl and w[0] > t_ctl]
    rates = [(b[1] - a[1]) / (b[0] - a[0]) for a, b in zip(g, g[1:]) if b[0] > a[0]]
    med = statistics.median(rates) if rates else 0
    check("fps", med >= 28, f"median {med:.1f} presents/s in gameplay ({len(rates)} samples)")
    print(f"{sum(results)}/{len(results)} passed; run folder {out}")
    sys.exit(0 if all(results) else 1)


if __name__ == "__main__":
    main()
