#!/usr/bin/env python3
"""One line per original function in an address range: size, name, callees,
referenced C strings and globals. Use it to find translation-unit boundaries.

  overview.py 0x00047C56 0x000495C8
"""
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
if len(sys.argv) != 3:
    sys.exit(__doc__)
lo, hi = int(sys.argv[1], 16), int(sys.argv[2], 16)
sys.path.insert(0, os.path.join(ROOT, "tools"))
from emu.image import Image
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
im = Image(ROOT); md = Cs(CS_ARCH_X86, CS_MODE_32)
names = {}
for line in open(os.path.join(ROOT, "config", "names.tsv")):
    p = line.rstrip("\n").split("\t")
    if len(p) >= 2 and p[0].startswith("0x"): names[int(p[0], 16)] = p[1]
def cstr(a):
    o = a - im.base
    if not (0 <= o < len(im.data)): return None
    e = im.data.find(b"\0", o)
    if e - o < 3 or e - o > 120: return None
    s = im.data[o:e]
    if all(32 <= c < 127 or c in (9, 10) for c in s): return s.decode()
    return None
for a in sorted(k for k in im.functions if lo <= k < hi):
    r = im.functions[a]
    calls, strs, globs = [], [], set()
    for s, e in im.body(a):
        for i in md.disasm(im.data[s - im.base:e - im.base], s):
            if i.mnemonic == "call":
                t = i.op_str
                if t.startswith("0x"): t = names.get(int(t, 16), t)
                calls.append(t)
            for m in re.findall(r"0x[0-9a-f]{5,8}", i.op_str):
                v = int(m, 16)
                st = cstr(v)
                if st: strs.append(st[:50])
                elif 0x2C0000 <= v < 0x400000 and i.mnemonic != "call": globs.add(names.get(v, hex(v)))
    print(f"{a:#010x} {r['size']:>5} {r['name'][:28]:28} calls={','.join(dict.fromkeys(calls))[:110]}")
    if strs: print("            strs:", strs[:4])
    if globs: print("            data:", sorted(globs)[:8])
