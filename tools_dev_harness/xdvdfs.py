#!/usr/bin/env python3
"""Read-only XDVDFS (Xbox DVD filesystem) lister/extractor.

Works on plain XISO images and on redump-style full-disc images, where the
game partition starts at a fixed offset. Never writes to the image.

  xdvdfs.py IMAGE --list [--csv OUT.csv]
  xdvdfs.py IMAGE --extract /default.xbe [/other ...] --out DIR
  xdvdfs.py IMAGE --extract-all --out DIR
"""
import argparse
import csv
import hashlib
import os
import struct
import sys

SECTOR = 2048
MAGIC = b"MICROSOFT*XBOX*MEDIA"
# Game-partition offsets: plain XISO, XGD1 (redump), XGD2, XGD3.
PARTITION_OFFSETS = (0x0, 0x18300000, 0xFD90000, 0x2080000)
ATTR_DIRECTORY = 0x10


def find_partition(f):
    for base in PARTITION_OFFSETS:
        f.seek(base + 32 * SECTOR)
        head = f.read(SECTOR)
        if head[:20] == MAGIC and head[-20:] == MAGIC:
            root_sector, root_size, filetime = struct.unpack_from("<IIQ", head, 20)
            return base, root_sector, root_size, filetime
    raise SystemExit("no XDVDFS volume descriptor found at any known offset")


def walk(f, base, sector, size, prefix="/"):
    """Yield (path, start_sector, size, attributes) depth-first, sorted by name."""
    if size == 0:
        return
    f.seek(base + sector * SECTOR)
    table = f.read(size)
    entries, stack, seen = [], [0], set()
    while stack:
        off = stack.pop()
        if off in seen or off + 14 > len(table):
            continue
        seen.add(off)
        left, right, start, length, attr, name_len = struct.unpack_from("<HHIIBB", table, off)
        if left == 0xFFFF and right == 0xFFFF:
            continue  # sector padding
        name = table[off + 14: off + 14 + name_len].decode("latin-1")
        entries.append((name, start, length, attr))
        if left:
            stack.append(left * 4)
        if right:
            stack.append(right * 4)
    for name, start, length, attr in sorted(entries, key=lambda e: e[0].lower()):
        path = prefix + name
        yield path, start, length, attr
        if attr & ATTR_DIRECTORY:
            yield from walk(f, base, start, length, path + "/")


def extract(f, base, start, length, dest):
    os.makedirs(os.path.dirname(dest), exist_ok=True)
    h = hashlib.sha256()
    f.seek(base + start * SECTOR)
    remaining = length
    with open(dest, "wb") as out:
        while remaining:
            chunk = f.read(min(remaining, 8 << 20))
            if not chunk:
                raise SystemExit(f"short read extracting {dest}")
            out.write(chunk)
            h.update(chunk)
            remaining -= len(chunk)
    return h.hexdigest()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("image")
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--csv")
    ap.add_argument("--extract", nargs="*", default=[])
    ap.add_argument("--extract-all", action="store_true")
    ap.add_argument("--out")
    args = ap.parse_args()

    with open(args.image, "rb") as f:
        base, root_sector, root_size, filetime = find_partition(f)
        print(f"partition offset 0x{base:X}, root sector {root_sector}, root size {root_size}", file=sys.stderr)
        tree = list(walk(f, base, root_sector, root_size))

        if args.list or args.csv:
            rows = [(p, s, n, f"0x{a:02X}", "dir" if a & ATTR_DIRECTORY else "file") for p, s, n, a in tree]
            if args.csv:
                os.makedirs(os.path.dirname(os.path.abspath(args.csv)), exist_ok=True)
                with open(args.csv, "w", newline="") as out:
                    w = csv.writer(out)
                    w.writerow(["path", "start_sector", "size", "attributes", "kind"])
                    w.writerows(rows)
            if args.list:
                for p, s, n, a, k in rows:
                    print(f"{k:4} {n:>12} {p}")
            files = [r for r in rows if r[4] == "file"]
            print(f"{len(files)} files, {len(rows) - len(files)} directories, "
                  f"{sum(r[2] for r in files)} bytes", file=sys.stderr)

        wanted = [t for t in tree if not t[3] & ATTR_DIRECTORY]
        if not args.extract_all:
            by_path = {t[0].lower(): t for t in wanted}
            missing = [p for p in args.extract if p.lower() not in by_path]
            if missing:
                raise SystemExit(f"not on disc: {missing}")
            wanted = [by_path[p.lower()] for p in args.extract]
        if wanted:
            if not args.out:
                raise SystemExit("--out is required when extracting")
            for path, start, length, _ in wanted:
                digest = extract(f, base, start, length, os.path.join(args.out, path.lstrip("/")))
                print(f"{digest}  {length:>12}  {path}")


if __name__ == "__main__":
    main()
