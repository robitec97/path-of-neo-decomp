#!/usr/bin/env python3
"""The Mac app's Finder icon from the game's dashboard title image.

    python3 -I tools/port_icon.py DEFAULT.XBE OUT.icns

The XBE's $$XTIMAGE section is an XPR0 bundle {"XPR0", total size, header size, texture
header {Common, Data, Lock, Format, Size}} with the texels at header size + Data: a 128x128
DXT1 texture with transparent corners (the round "The Matrix / Path of Neo" badge), the same
image the running game sets as its Dock icon (port/host/d3d/d3d_device.c set_app_icon).
Decoded here, written as PNG, scaled with sips and packed with iconutil (macOS tools).
Exit code 1 (and no output) when the image is missing or not DXT1.
"""
import os
import struct
import subprocess
import sys
import tempfile
import zlib

XBE_BASE = 0x10000


def title_image(xbe):
    if xbe[:4] != b"XBEH":
        return None
    base, = struct.unpack_from("<I", xbe, 0x104)
    count, headers = struct.unpack_from("<II", xbe, 0x11C)
    for i in range(count):
        off = headers - base + i * 0x38
        flags, vaddr, vsize, raw, rawsize, name = struct.unpack_from("<6I", xbe, off)
        end = xbe.index(b"\0", name - base)
        if xbe[name - base:end] == b"$$XTIMAGE":
            return xbe[raw:raw + rawsize]
    return None


def rgb565(c):
    r, g, b = (c >> 11) & 31, (c >> 5) & 63, c & 31
    return (r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2)


def decode_dxt1(data, w, h):
    px = bytearray(w * h * 4)
    pos = 0
    for by in range(0, h, 4):
        for bx in range(0, w, 4):
            c0, c1, bits = struct.unpack_from("<HHI", data, pos)
            pos += 8
            a, b = rgb565(c0), rgb565(c1)
            if c0 > c1:
                pal = [a + (255,), b + (255,),
                       tuple((2 * x + y) // 3 for x, y in zip(a, b)) + (255,),
                       tuple((x + 2 * y) // 3 for x, y in zip(a, b)) + (255,)]
            else:
                pal = [a + (255,), b + (255,), tuple((x + y) // 2 for x, y in zip(a, b)) + (255,), (0, 0, 0, 0)]
            for i in range(16):
                x, y = bx + (i & 3), by + (i >> 2)
                if x < w and y < h:
                    px[(y * w + x) * 4:(y * w + x) * 4 + 4] = bytes(pal[(bits >> (2 * i)) & 3])
    return bytes(px)


def png(w, h, rgba):
    def chunk(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body) & 0xFFFFFFFF)
    rows = b"".join(b"\0" + rgba[y * w * 4:(y + 1) * w * 4] for y in range(h))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    xbe = open(sys.argv[1], "rb").read()
    img = title_image(xbe)
    if not img or img[:4] != b"XPR0":
        print("port_icon: no XPR0 title image in the XBE", file=sys.stderr)
        sys.exit(1)
    hdr, = struct.unpack_from("<I", img, 8)
    common, data, lock, fmt, size = struct.unpack_from("<5I", img, 12)
    kind = (fmt >> 8) & 0xFF
    w, h = 1 << ((fmt >> 20) & 15), 1 << ((fmt >> 24) & 15)
    if kind != 0x0C or w > 512 or h > 512:      # D3DFMT_DXT1 on the Xbox
        print(f"port_icon: title image format 0x{kind:02X} {w}x{h}, not DXT1", file=sys.stderr)
        sys.exit(1)
    rgba = decode_dxt1(img[hdr + data:], w, h)
    with tempfile.TemporaryDirectory() as tmp:
        src = os.path.join(tmp, "title.png")
        open(src, "wb").write(png(w, h, rgba))
        iconset = os.path.join(tmp, "PathOfNeo.iconset")
        os.mkdir(iconset)
        for pt in (16, 32, 128, 256, 512):
            for scale, suffix in ((1, ""), (2, "@2x")):
                px = pt * scale
                out = os.path.join(iconset, f"icon_{pt}x{pt}{suffix}.png")
                subprocess.run(["sips", "-z", str(px), str(px), src, "--out", out], check=True,
                               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        subprocess.run(["iconutil", "-c", "icns", iconset, "-o", sys.argv[2]], check=True)
    print(f"port_icon: {sys.argv[2]} from the {w}x{h} title image")


if __name__ == "__main__":
    main()
