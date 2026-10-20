#!/usr/bin/env python3
"""Boot the game in xemu with the original or the rebuilt default.xbe.

  xemu_run.py original|rebuilt [--xbe build/default.xbe] [--keep-hdd] [-- extra QEMU args]

Stops any running xemu, restores the HDD image from the pristine copy (so a
save written by one run cannot change the next; --keep-hdd keeps it), points
the XISO's /default.xbe at the requested executable (tools/xiso.py) and
starts xemu detached with the QEMU monitor on WORK/mon.sock and the GDB stub
on tcp:1234 (tools/xemu_gdb.py). Log: WORK/xemu.log.

WORK is ~/tools/pon-xbox (outside the iCloud-synced Desktop): pon.iso,
sys/{mcpx_1.0.bin,Complex_4627.bin,xbox_hdd.qcow2,pristine_hdd.qcow2}; xemu's
own settings (~/Library/Application Support/xemu/xemu/xemu.toml) name these files.
"""
import argparse
import os
import shutil
import subprocess
import sys
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
WORK = os.path.expanduser("~/tools/pon-xbox")
XEMU = "/Applications/xemu.app/Contents/MacOS/xemu"


def stop_xemu():
    subprocess.run(["pkill", "-f", "MacOS/xemu"], capture_output=True)
    for _ in range(30):
        if subprocess.run(["pgrep", "-f", "MacOS/xemu"], capture_output=True).returncode:
            return
        time.sleep(0.2)
    subprocess.run(["pkill", "-9", "-f", "MacOS/xemu"], capture_output=True)  # a deadlocked xemu ignores SIGTERM
    time.sleep(1)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("which", choices=["original", "rebuilt"])
    ap.add_argument("--xbe", default=os.path.join(ROOT, "build", "default.xbe"))
    ap.add_argument("--keep-hdd", action="store_true")
    ap.add_argument("extra", nargs="*")
    a = ap.parse_args()

    stop_xemu()
    hdd, pristine = os.path.join(WORK, "sys", "xbox_hdd.qcow2"), os.path.join(WORK, "sys", "pristine_hdd.qcow2")
    if not a.keep_hdd:
        os.remove(hdd)
        subprocess.run(["cp", "-c", pristine, hdd], check=True)     # APFS clone: instant, no extra space
        os.chmod(hdd, 0o644)                                         # the pristine copy is read-only
    iso = os.path.join(WORK, "pon.iso")
    xiso = [sys.executable, "-I", os.path.join(ROOT, "tools", "xiso.py"), "set-xbe", iso]
    subprocess.run(xiso + (["--original"] if a.which == "original" else [a.xbe]), check=True)

    sock = os.path.join(WORK, "mon.sock")
    if os.path.exists(sock):
        os.remove(sock)
    log = open(os.path.join(WORK, "xemu.log"), "w")
    subprocess.Popen([XEMU, "-monitor", f"unix:{sock},server,nowait", "-s", *a.extra],
                     stdout=log, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL, start_new_session=True)
    for _ in range(100):
        if os.path.exists(sock):
            break
        time.sleep(0.1)
    print(f"xemu started ({a.which}); monitor {sock}, GDB stub tcp:1234, log {log.name}")


if __name__ == "__main__":
    main()
