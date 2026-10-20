#!/usr/bin/env python3
"""Screenshot of a running xemu through its QEMU monitor (no screen-recording
permission needed): reads the scan-out address from the NV2A CRTC, dumps the
frame buffer with `pmemsave` and writes a PNG.

  xemu_shot.py SOCK OUT.png [--width 640 --height 480]

Assumes a linear 32-bit X8R8G8B8 front buffer. xemu renders with the host GPU
and writes surfaces back to guest memory, so the picture can lag a frame.
The VM is paused around the dump: a `pmemsave` while the GPU emulation renders
can deadlock xemu (seen with 0.8.138); a running VM is resumed afterwards.
"""
import argparse
import os
import struct
import sys
import time
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from xemu_mon import run  # noqa: E402

PCRTC_START = 0xFD600800


def png(path, w, h, rgb_rows):
    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
    raw = b"".join(b"\0" + r for r in rgb_rows)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b""))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("sock")
    ap.add_argument("out")
    ap.add_argument("--width", type=int, default=640)
    ap.add_argument("--height", type=int, default=480)
    a = ap.parse_args()
    was_running = "running" in run(a.sock, ["info status"])[0]
    run(a.sock, ["stop"])
    time.sleep(0.3)
    reply = run(a.sock, [f"xp /1wx 0x{PCRTC_START:x}"])[0]
    addr = int(reply.split(f"{PCRTC_START:016x}:")[1].split()[0], 16)
    dump = os.path.abspath(a.out) + ".raw"
    size = a.width * a.height * 4
    run(a.sock, [f"pmemsave 0x{addr:x} {size} \"{dump}\""])
    if was_running:
        run(a.sock, ["cont"])
    for _ in range(50):                      # the monitor replies before the file is complete
        if os.path.exists(dump) and os.path.getsize(dump) >= size:
            break
        time.sleep(0.1)
    data = open(dump, "rb").read()
    if len(data) < size:
        raise SystemExit(f"frame buffer dump incomplete ({len(data)} of {size} bytes)")
    os.remove(dump)
    rows = []
    for y in range(a.height):
        line = data[y * a.width * 4:(y + 1) * a.width * 4]
        rows.append(bytes(b for i in range(0, len(line), 4) for b in (line[i + 2], line[i + 1], line[i])))
    png(a.out, a.width, a.height, rows)
    print(f"{a.out}: frame buffer 0x{addr:08X}")


if __name__ == "__main__":
    main()
