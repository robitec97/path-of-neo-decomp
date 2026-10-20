#!/usr/bin/env python3
"""Make an XISO (the game partition alone, which xemu loads) and swap its default.xbe.

  xiso.py build OUT.iso [--image IMAGE | --7z ARCHIVE]
      Copy the game partition of the redump image into a compact XISO: the
      volume descriptor, every directory table (entries re-pointed) and every
      file, back to back in the original order. Reads the source once, front
      to back, so it can stream straight out of a .7z without unpacking it
      (`7zz e -so`); the stream's SHA-1 is checked against the redump hash.
  xiso.py set-xbe OUT.iso XBE
      Put XBE at the end of the image and point /default.xbe at it.
  xiso.py set-xbe OUT.iso --original
      Point /default.xbe back at the original executable (kept in place).

The layout plan comes from analysis/disc/disc_tree.csv (made from this image by
xdvdfs.py); every directory table read from the stream is checked against it.
A sidecar OUT.iso.json records where /default.xbe's entry and data live.
"""
import argparse
import csv
import hashlib
import json
import os
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from xdvdfs import ATTR_DIRECTORY, MAGIC, SECTOR  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
PARTITION = 0x18300000                       # redump (XGD1) game partition offset
REDUMP_SHA1 = "d94c98e8eab03786527a2c619b8696b282dfdebd"
ISO_NAME = "Matrix, The - Path of Neo (Europe) (En,Fr,De,Es,It).iso"
CHUNK = 8 << 20


def sectors(n):
    return (n + SECTOR - 1) // SECTOR


def table_entries(table):
    """[(offset in table, name, start, size, attr)] reached through the entry tree."""
    out, stack, seen = [], [0], set()
    while stack:
        off = stack.pop()
        if off in seen or off + 14 > len(table):
            continue
        seen.add(off)
        left, right, start, size, attr, name_len = struct.unpack_from("<HHIIBB", table, off)
        if left == 0xFFFF and right == 0xFFFF:
            continue
        out.append((off, table[off + 14:off + 14 + name_len].decode("latin-1"), start, size, attr))
        stack += [x * 4 for x in (left, right) if x]
    return out


class Stream:
    """Front-to-back reader that hashes everything it passes."""

    def __init__(self, f):
        self.f, self.pos, self.sha1 = f, 0, hashlib.sha1()

    def read(self, n):
        out = bytearray()
        while len(out) < n:
            chunk = self.f.read(min(CHUNK, n - len(out)))
            if not chunk:
                raise SystemExit(f"source ended at 0x{self.pos + len(out):X}")
            out += chunk
        self.sha1.update(out)
        self.pos += n
        return bytes(out)

    def skip_to(self, pos):
        if pos < self.pos:
            raise SystemExit(f"regions overlap or are out of order at 0x{pos:X}")
        while self.pos < pos:
            self.read(min(CHUNK, pos - self.pos))

    def drain(self):
        while True:
            chunk = self.f.read(CHUNK)
            if not chunk:
                return
            self.sha1.update(chunk)
            self.pos += len(chunk)


def build(args):
    rows = list(csv.DictReader(open(os.path.join(ROOT, "analysis", "disc", "disc_tree.csv"))))
    if args.sevenz:
        proc = subprocess.Popen(["7zz", "e", "-so", args.sevenz, ISO_NAME], stdout=subprocess.PIPE,
                                stderr=subprocess.DEVNULL, bufsize=CHUNK)
        src = proc.stdout
    else:
        proc, src = None, open(args.image, "rb")
    s = Stream(src)

    s.skip_to(PARTITION + 32 * SECTOR)
    vd = bytearray(s.read(SECTOR))
    if vd[:20] != MAGIC or vd[-20:] != MAGIC:
        raise SystemExit("no XDVDFS volume descriptor at the redump partition offset")
    root_sector, root_size = struct.unpack_from("<II", vd, 20)

    # Plan: directory tables first (root, then by old sector), then files in disc order.
    dirs = [("/", root_sector, root_size)] + [(r["path"], int(r["start_sector"]), int(r["size"]))
                                              for r in rows if r["kind"] == "dir" and int(r["size"])]
    files = [(r["path"], int(r["start_sector"]), int(r["size"])) for r in rows if r["kind"] == "file"]
    new_sector, cursor = {}, 33
    for _p, old, size in sorted(dirs, key=lambda d: d[1]) + sorted(files, key=lambda f: f[1]):
        if size == 0:
            continue
        if old in new_sector:
            raise SystemExit(f"two entries share sector {old}")
        new_sector[old] = cursor
        cursor += sectors(size)
    end_sector = cursor

    regions = sorted([(PARTITION + old * SECTOR, size, "dir", path) for path, old, size in dirs]
                     + [(PARTITION + old * SECTOR, size, "file", path) for path, old, size in files if size],
                     key=lambda r: r[0])
    tables, xbe = {}, None
    os.makedirs(os.path.dirname(os.path.abspath(args.out)), exist_ok=True)
    with open(args.out + ".part", "wb") as out:
        out.truncate(end_sector * SECTOR)
        done = 0
        for pos, size, kind, path in regions:
            s.skip_to(pos)
            dest = new_sector[(pos - PARTITION) // SECTOR] * SECTOR
            if kind == "dir":
                tables[path] = (dest, bytearray(s.read(size)))
                continue
            out.seek(dest)
            left, h = size, hashlib.sha256() if path.lower() == "/default.xbe" else None
            while left:
                chunk = s.read(min(CHUNK, left))
                out.write(chunk)
                if h:
                    h.update(chunk)
                left -= len(chunk)
            if h:
                xbe = dict(sha256=h.hexdigest(), sector=dest // SECTOR, size=size)
            done += size
            print(f"\r{done / 1e9:6.2f} GB copied", end="", file=sys.stderr, flush=True)
        print(file=sys.stderr)
        s.drain()
        if proc and proc.wait() != 0:
            raise SystemExit("7zz failed")

        # Re-point every entry and check the tables against disc_tree.csv.
        expect = {(r["path"], int(r["start_sector"]), int(r["size"])) for r in rows}
        seen, xbe_entry = set(), None
        for path, (dest, table) in tables.items():
            prefix = path if path.endswith("/") else path + "/"
            for off, name, start, size, attr in table_entries(table):
                seen.add((prefix + name, start, size))
                struct.pack_into("<I", table, off + 4, new_sector[start] if size else 0)
                if prefix + name == "/default.xbe":
                    xbe_entry = dest + off
            out.seek(dest)
            out.write(table)
        if seen != expect:
            raise SystemExit(f"directory tables differ from disc_tree.csv: {sorted(seen ^ expect)[:5]}")
        struct.pack_into("<II", vd, 20, new_sector[root_sector], root_size)
        out.seek(32 * SECTOR)
        out.write(vd)

    digest = s.sha1.hexdigest()
    if digest != REDUMP_SHA1:
        raise SystemExit(f"source SHA-1 {digest} is not the redump image {REDUMP_SHA1}; output left in {args.out}.part")
    os.replace(args.out + ".part", args.out)
    json.dump(dict(xbe_entry=xbe_entry, original=xbe, tail_sector=end_sector, current="original"),
              open(args.out + ".json", "w"), indent=1)
    print(f"{args.out}: {end_sector * SECTOR:,} bytes, source SHA-1 verified ({digest})")
    print(f"/default.xbe sha256 {xbe['sha256']}")


def set_xbe(args):
    meta = json.load(open(args.iso + ".json"))
    with open(args.iso, "r+b") as f:
        if args.original:
            sector, size = meta["original"]["sector"], meta["original"]["size"]
            f.truncate(meta["tail_sector"] * SECTOR)
            meta["current"] = "original"
        else:
            data = open(args.xbe, "rb").read()
            sector, size = meta["tail_sector"], len(data)
            f.truncate(sector * SECTOR)
            f.seek(sector * SECTOR)
            f.write(data + b"\0" * (sectors(size) * SECTOR - size))
            meta["current"] = dict(path=os.path.abspath(args.xbe), sha256=hashlib.sha256(data).hexdigest())
        f.seek(meta["xbe_entry"] + 4)
        f.write(struct.pack("<II", sector, size))
    json.dump(meta, open(args.iso + ".json", "w"), indent=1)
    print(f"/default.xbe -> sector {sector}, {size:,} bytes ({'original' if args.original else args.xbe})")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    b = sub.add_parser("build")
    b.add_argument("out")
    g = b.add_mutually_exclusive_group(required=True)
    g.add_argument("--image")
    g.add_argument("--7z", dest="sevenz")
    x = sub.add_parser("set-xbe")
    x.add_argument("iso")
    x.add_argument("xbe", nargs="?")
    x.add_argument("--original", action="store_true")
    args = ap.parse_args()
    if args.cmd == "set-xbe" and not (args.original or args.xbe):
        ap.error("set-xbe needs XBE or --original")
    build(args) if args.cmd == "build" else set_xbe(args)


if __name__ == "__main__":
    main()
