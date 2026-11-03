#!/usr/bin/env python3
"""Runs the Mac port unattended with a scripted controller and a time limit.

    python3 -I tools/port_run.py OUTDIR --script tools/port_scripts/to_gameplay.txt \
        [--append EXTRA.txt] [--seconds 300] [--build DIR] [--saves | --saves-from U_DIR] [ENV=VALUE ...]

OUTDIR gets: script.txt (the script, plus --append files), data/ (the data folder:
saves, settings, pon.log; --saves copies the owner's saves from
~/Library/Application Support/PathOfNeo/U first, so LOAD GAME works without
touching them; --saves-from copies another U folder instead, e.g. the fixed
first-level save ~/tools/pon-port/fixtures/saves_b1/U that the scripts expect), stdout.log (the game's log), and whatever the script saves
(`shot NAME.png` is relative to OUTDIR). The game runs from --build (default
$PON_PORT_BUILD or ~/tools/pon-port/build). Only the process started here is
stopped at the time limit; the owner's own game sessions are never touched.

Script commands: port/host/input/script.c. Prints the script's progress lines,
traps and saved frames, and exits with the game's exit code (124 when the time
limit stopped it, 3 when an `until` timed out).
"""
import argparse
import os
import shutil
import signal
import subprocess
import sys
import time

HOME = os.path.expanduser("~")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("outdir")
    ap.add_argument("--script", required=True)
    ap.add_argument("--append", action="append", default=[], help="more script lines (files), run after --script")
    ap.add_argument("--seconds", type=float, default=300)
    ap.add_argument("--build", default=os.environ.get("PON_PORT_BUILD", os.path.join(HOME, "tools/pon-port/build")))
    ap.add_argument("--saves", action="store_true", help="copy the owner's saves into OUTDIR/data/U first")
    ap.add_argument("--saves-from", metavar="U_DIR", help="copy this U folder into OUTDIR/data/U first (a fixed save)")
    ap.add_argument("env", nargs="*", help="extra environment, NAME=VALUE")
    a = ap.parse_args()

    out = os.path.abspath(a.outdir)
    os.makedirs(out, exist_ok=True)
    data = os.path.join(out, "data")
    os.makedirs(data, exist_ok=True)
    if a.saves or a.saves_from:
        src = a.saves_from or os.path.join(HOME, "Library/Application Support/PathOfNeo/U")
        dst = os.path.join(data, "U")
        if os.path.isdir(src):
            shutil.rmtree(dst, ignore_errors=True)
            shutil.copytree(src, dst)
    script = os.path.join(out, "script.txt")
    with open(script, "w") as f:
        for p in [a.script] + a.append:
            f.write(open(p).read().rstrip("\n") + "\n")

    env = dict(os.environ, PON_DATA=data, PON_INPUT_SCRIPT=script)
    for kv in a.env:
        k, _, v = kv.partition("=")
        env[k] = v
    exe = os.path.join(a.build, "PathOfNeo")
    log = open(os.path.join(out, "stdout.log"), "w")
    p = subprocess.Popen([exe], cwd=out, env=env, stdout=log, stderr=subprocess.STDOUT)
    t0 = time.time()
    code = None
    while time.time() - t0 < a.seconds:
        code = p.poll()
        if code is not None:
            break
        time.sleep(0.5)
    if code is None:
        p.send_signal(signal.SIGTERM)
        try:
            p.wait(5)
        except subprocess.TimeoutExpired:
            p.kill()
            p.wait()
        code = 124
    log.close()
    for line in open(os.path.join(out, "stdout.log"), errors="replace"):
        if any(k in line for k in ("script]", " trap ", "saved to", "FLOAT MISMATCH", "no function there")):
            print(line.rstrip()[:200])
    print(f"exit {code} after {time.time() - t0:.0f} s; log {out}/stdout.log")
    sys.exit(code)


if __name__ == "__main__":
    main()
