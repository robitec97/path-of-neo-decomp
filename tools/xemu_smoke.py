#!/usr/bin/env python3
"""Drive a running xemu through the game's opening and take a screenshot at each step.

  xemu_smoke.py [--out DIR] [--prefix NAME] [--steps SPEC]

The default path (from the boot to the first level of a new game, as the
original plays it on a pristine HDD):
  boot:45     autosave notice           -> a
  notice:3    title ("Press START")     -> start
  menu:6      main menu (START)         -> a
  slot:4      new game, save slot 1     -> a
  load:30     loading / first cutscene
  game:20     later
Each step waits the given seconds, takes OUT/PREFIX_<n>_<step>.png, then
presses its buttons. Run tools/xemu_gdb.py at the same time to catch faults.
"""
import argparse
import os
import subprocess
import sys
import time

TOOLS = os.path.dirname(os.path.abspath(__file__))
DEFAULT = "boot:45:a,notice:3:start,menu:6:a,slot:4:a,load:30:,game:20:"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", default=os.path.expanduser("~/tools/pon-xbox/shots"))
    ap.add_argument("--prefix", default="run")
    ap.add_argument("--sock", default=os.path.expanduser("~/tools/pon-xbox/mon.sock"))
    ap.add_argument("--steps", default=DEFAULT)
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    for n, step in enumerate(a.steps.split(",")):
        name, wait, buttons = (step.split(":") + ["", ""])[:3]
        time.sleep(float(wait))
        shot = os.path.join(a.out, f"{a.prefix}_{n}_{name}.png")
        r = subprocess.run([sys.executable, "-I", os.path.join(TOOLS, "xemu_shot.py"), a.sock, shot],
                           capture_output=True, text=True)
        print(f"{name}: {shot if r.returncode == 0 else 'screenshot failed: ' + r.stderr.strip()[-200:]}", flush=True)
        if buttons:
            subprocess.run([sys.executable, "-I", os.path.join(TOOLS, "xemu_key.py"), *buttons.split("+")], check=True)


if __name__ == "__main__":
    main()
