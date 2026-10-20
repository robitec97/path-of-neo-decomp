#!/usr/bin/env python3
"""Trace the game's DirectSound calls in a running xemu (started frozen with -S).

  xemu_dstrace.py OUT.jsonl [--seconds 120] [--map build/default.xbe.map]
  xemu_dstrace.py --compare A.jsonl B.jsonl

DirectSound is original library code at the same addresses in both builds, so
tracing its entry points shows what the game's audio engine asks for, in the
original and in the rebuilt game alike. Each call is logged with its stack
arguments, the caller (named through the link map), mix-bin volume tables
(dereferenced) and a hash of audio data handed to the library (SetBufferData,
Unlock). --compare summarises two traces per function: call counts and the
distribution of every argument, flagging values seen in only one of them.
"""
import argparse
import collections
import hashlib
import json
import os
import struct
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from xemu_gdb import CodeMap, Gdb, XBE_ENTRY  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
# name, address, stack argument words (stdcall: the callee pops them)
FUNCS = [
    ("IDirectSound_Release", 0x00257ACB, 1), ("IDirectSoundBuffer_Unlock", 0x00257AE1, 5),
    ("IDirectSoundBuffer_Release", 0x00257AE6, 1), ("DirectSoundUseFullHRTF", 0x00257AFC, 0),
    ("IDirectSound_DownloadEffectsImage", 0x002587D5, 5), ("IDirectSound_EnableHeadphones", 0x002587FC, 2),
    ("IDirectSound_SetMixBinHeadroom", 0x00258818, 3), ("IDirectSoundBuffer_SetVolume", 0x00258838, 2),
    ("IDirectSoundBuffer_SetHeadroom", 0x00258854, 2), ("IDirectSoundBuffer_SetMixBinVolumes", 0x00258870, 2),
    ("IDirectSoundBuffer_Play", 0x0025888C, 4), ("IDirectSoundBuffer_StopEx", 0x002588C8, 4),
    ("IDirectSoundBuffer_GetStatus", 0x002588EC, 2), ("IDirectSoundBuffer_GetCurrentPosition", 0x00258908, 3),
    ("IDirectSoundBuffer_SetCurrentPosition", 0x00258928, 2), ("IDirectSoundBuffer_Lock", 0x00258944, 8),
    ("DirectSoundCreate", 0x0025A154, 3), ("IDirectSound_SetI3DL2Listener", 0x00259F8E, 3),
]
EXTRA = {   # looked up by name in config/names.tsv (address only)
    "IDirectSoundBuffer_SetFrequency": 2, "IDirectSoundBuffer_SetMixBins": 2,
    "IDirectSoundBuffer_SetMaxDistance": 3, "IDirectSoundBuffer_SetMinDistance": 3,
    "IDirectSoundBuffer_SetPosition": 5, "IDirectSoundBuffer_SetVelocity": 5,
    "IDirectSoundBuffer_SetFormat": 2, "IDirectSoundBuffer_SetBufferData": 3,
    "IDirectSound_CommitDeferredSettings": 1, "IDirectSound_CreateSoundBuffer": 4,
    "IDirectSound_SetDistanceFactor": 3, "IDirectSound_SetDopplerFactor": 3,
    "IDirectSound_SetOrientation": 8, "IDirectSound_SetPosition": 5, "IDirectSound_SetRolloffFactor": 3,
}
FLOAT_ARGS = {"IDirectSoundBuffer_SetPosition": (1, 2, 3), "IDirectSoundBuffer_SetVelocity": (1, 2, 3),
              "IDirectSoundBuffer_SetMaxDistance": (1,), "IDirectSoundBuffer_SetMinDistance": (1,),
              "IDirectSound_SetPosition": (1, 2, 3), "IDirectSound_SetOrientation": (1, 2, 3, 4, 5, 6),
              "IDirectSound_SetDistanceFactor": (1,), "IDirectSound_SetDopplerFactor": (1,),
              "IDirectSound_SetRolloffFactor": (1,)}


def functions():
    names = {}
    for line in open(os.path.join(ROOT, "config", "names.tsv")):
        f = line.rstrip("\n").split("\t")
        if len(f) >= 2 and f[0].startswith("0x"):
            names.setdefault(f[1], int(f[0], 16))
    out = list(FUNCS)
    for n, words in EXTRA.items():
        if n in names:
            out.append((n, names[n], words))
    return out


class Callers:
    """Return address -> original game function (address of its start), in either build."""

    def __init__(self, cmap):
        import bisect
        import csv
        self.bisect = bisect.bisect_right
        rows = csv.DictReader(open(os.path.join(ROOT, "analysis", "functions", "function_db.csv")))
        self.starts = sorted(int(r["address"], 16) for r in rows if r["region"] == "game")
        self.cmap = cmap

    def __call__(self, ret):
        n = self.cmap.name(ret) or ""
        if n.startswith("rebuilt "):
            return n.split()[1].split("+")[0]
        if 0x00011000 <= ret < 0x0017BBAD:
            i = self.bisect(self.starts, ret) - 1
            return f"0x{self.starts[i]:08X}" if i >= 0 else f"0x{ret:08X}"
        return f"lib 0x{ret:08X}"


def trace(a):
    cmap = CodeMap(a.map)
    callers = Callers(cmap)
    funcs = {addr: (n, w) for n, addr, w in functions()}
    g = Gdb()
    g.send("?")
    g.send(f"Z0,{XBE_ENTRY:x},1")
    g.s.sendall(b"$c#63")
    g.wait_stop(300)
    g.send(f"z0,{XBE_ENTRY:x},1")
    for addr in funcs:
        if g.send(f"Z0,{addr:x},1") != "OK":
            raise SystemExit(f"breakpoint at 0x{addr:08X} refused")
    print(f"tracing {len(funcs)} DirectSound entry points for {a.seconds:.0f} s", flush=True)
    t0, n = time.time(), 0
    with open(a.out, "w") as out:
        while time.time() - t0 < a.seconds:
            g.s.sendall(b"$c#63")
            try:
                g.wait_stop(max(1.0, a.seconds - (time.time() - t0)))
            except OSError:
                break
            r = g.regs()
            eip = r["eip"]
            if eip not in funcs:
                continue               # a pause from the monitor
            name, words = funcs[eip]
            raw = g.mem(r["esp"], 4 * (words + 1)) or b""
            vals = list(struct.unpack(f"<{len(raw) // 4}I", raw))
            ret, args = (vals[0], vals[1:]) if vals else (0, [])
            rec = {"t": round(time.time() - t0, 3), "f": name, "caller": callers(ret),
                   "args": [f"0x{v:08X}" for v in args]}
            if name in FLOAT_ARGS:
                rec["floats"] = {i: round(struct.unpack("<f", struct.pack("<I", args[i]))[0], 4)
                                 for i in FLOAT_ARGS[name] if i < len(args)}
            if name == "IDirectSoundBuffer_SetMixBinVolumes" and len(args) > 1 and args[1]:
                cnt, pairs = struct.unpack("<II", g.mem(args[1], 8) or b"\0" * 8)
                if 0 < cnt <= 32 and pairs:
                    pv = g.mem(pairs, 8 * cnt) or b""
                    rec["mixbins"] = [list(struct.unpack_from("<Ii", pv, 8 * i)) for i in range(len(pv) // 8)]
            if name == "IDirectSoundBuffer_SetBufferData" and len(args) > 2 and args[1] and 0 < args[2] <= 1 << 20:
                rec["data"] = hashlib.sha1(g.mem(args[1], min(args[2], 0x4000)) or b"").hexdigest()[:12]
            if name == "IDirectSoundBuffer_Unlock" and len(args) > 2 and args[1] and 0 < args[2] <= 1 << 20:
                rec["data"] = hashlib.sha1(g.mem(args[1], min(args[2], 0x4000)) or b"").hexdigest()[:12]
            out.write(json.dumps(rec) + "\n")
            n += 1
            # step over the breakpoint
            g.send(f"z0,{eip:x},1")
            g.s.sendall(b"$s#73")
            g.wait_stop(10)
            g.send(f"Z0,{eip:x},1")
    for addr in funcs:
        g.send(f"z0,{addr:x},1")
    g.s.sendall(b"$c#63")
    print(f"{n} calls -> {a.out}")


def compare(a, b):
    def load(p):
        return [json.loads(l) for l in open(p)]
    ta, tb = load(a), load(b)
    print(f"A {a}: {len(ta)} calls   B {b}: {len(tb)} calls")
    fa, fb = collections.Counter(r["f"] for r in ta), collections.Counter(r["f"] for r in tb)
    for f in sorted(set(fa) | set(fb)):
        print(f"\n{f}: A {fa[f]}  B {fb[f]}")
        for key in ("args", "floats", "mixbins", "data", "caller"):
            da, db = collections.Counter(), collections.Counter()
            for recs, d in ((ta, da), (tb, db)):
                for r in recs:
                    if r["f"] != f or key not in r:
                        continue
                    if key == "args":
                        for i, v in enumerate(r["args"][1:], 1):        # skip `this`
                            if f in FLOAT_ARGS and i in FLOAT_ARGS[f]:
                                continue
                            if "Lock" in f or "Unlock" in f or "BufferData" in f or "Position" in f:
                                continue                              # pointers / sizes vary
                            d[f"arg{i}={v}"] += 1
                    elif key == "floats":
                        for i, v in r["floats"].items():
                            d[f"f{i}={v:.2f}"] += 1
                    elif key == "mixbins":
                        d["mix=" + ",".join(f"{b}:{v}" for b, v in r["mixbins"])] += 1
                    else:
                        d[f"{key}={r[key]}"] += 1
            only_a = [(k, c) for k, c in da.most_common() if k not in db]
            only_b = [(k, c) for k, c in db.most_common() if k not in da]
            if only_a or only_b:
                print(f"  {key}: only in A {only_a[:6]}")
                print(f"  {key}: only in B {only_b[:6]}")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out", nargs="?")
    ap.add_argument("--seconds", type=float, default=120)
    ap.add_argument("--map", default=os.path.join(ROOT, "build", "default.xbe.map"))
    ap.add_argument("--compare", nargs=2)
    a = ap.parse_args()
    if a.compare:
        compare(*a.compare)
    else:
        trace(a)


if __name__ == "__main__":
    main()
