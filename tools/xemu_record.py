#!/usr/bin/env python3
"""Record the game's audio output for one build through a fixed input sequence.

  xemu_record.py original|rebuilt OUT.wav [--steps SPEC]

Boots the build (tools/xemu_run.py: pristine HDD), captures the emulated
APU's output with QEMU's `wavcapture` from the first moment, presses the
buttons of each step after its delay (same default path as xemu_smoke.py, but
no screenshots: pausing the VM would cut the audio), stops the capture and
quits xemu. Two recordings of the same steps can be compared with
tools/audio_compare.py.
"""
import argparse
import os
import subprocess
import sys
import time

TOOLS = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, TOOLS)
from xemu_mon import run as monitor  # noqa: E402
from xemu_run import stop_xemu  # noqa: E402

SOCK = os.path.expanduser("~/tools/pon-xbox/mon.sock")
DEFAULT = "boot:45:a,notice:3:start,menu:8:a,slot:4:a,intro:45:"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("which", choices=["original", "rebuilt"])
    ap.add_argument("out")
    ap.add_argument("--steps", default=DEFAULT)
    a = ap.parse_args()
    out = os.path.abspath(a.out)
    if os.path.exists(out):
        os.remove(out)
    subprocess.run([sys.executable, "-I", os.path.join(TOOLS, "xemu_run.py"), a.which, "--", "-S"], check=True)
    # Frozen at start (-S): arm the capture, then run.
    monitor(SOCK, [f'wavcapture "{out}" #default', "cont"])
    t0 = time.time()
    marks = []
    for step in a.steps.split(","):
        name, wait, buttons = (step.split(":") + ["", ""])[:3]
        time.sleep(float(wait))
        marks.append((name, round(time.time() - t0, 1)))
        if buttons:
            subprocess.run([sys.executable, "-I", os.path.join(TOOLS, "xemu_key.py"), *buttons.split("+")], check=True)
    monitor(SOCK, ["stopcapture 0"])
    time.sleep(0.5)
    stop_xemu()
    print(f"{out}: " + ", ".join(f"{n}@{t}s" for n, t in marks))


if __name__ == "__main__":
    main()
