#!/usr/bin/env python3
"""Show everything known about one original function.

  fn.py 0x00011CCE              metadata + REA pseudocode + annotated disassembly
  fn.py 0x00011CCE --asm        disassembly only
  fn.py --pick N [--max-size B] list N unreconstructed game functions, smallest first

Pseudocode comes from the local REA decompilation cache
(analysis/rea/decomp.jsonl, produced by batch_decompile). It is Ghidra
output, never original source.
"""
import argparse
import csv
import json
import os
import struct

from capstone import CS_ARCH_X86, CS_MODE_32, Cs

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))


def load_names():
    names = {}
    for line in open(os.path.join(ROOT, "config", "names.tsv")):
        if not line.startswith(("#", "address")):
            a, n, _s = line.rstrip("\n").split("\t")
            names[int(a, 16)] = n
    return names


def load_db():
    return {int(r["address"], 16): r for r in csv.DictReader(open(os.path.join(ROOT, "analysis", "functions",
                                                                               "function_db.csv")))}


DECOMP_CACHE = os.path.join(ROOT, "analysis", "functions", "decomp.json")


def build_decomp_cache():
    """analysis/rea/decomp.jsonl (batch_decompile records) -> {address: pseudocode}."""
    cache = {}
    for line in open(os.path.join(ROOT, "analysis", "rea", "decomp.jsonl")):
        rec = json.loads(line)
        res = rec.get("result")
        if rec.get("tool") != "batch_decompile" or not isinstance(res, dict):
            continue
        for item in res["normalized_result"]["items"]:
            if item.get("status") == "ok":
                cache[f"0x{int(item['address'], 16):08X}"] = item["pseudocode"].strip("\n")
    with open(DECOMP_CACHE, "w") as f:
        json.dump(cache, f)
    return cache


def pseudocode(addr):
    if not os.path.exists(DECOMP_CACHE):
        return None
    return json.load(open(DECOMP_CACHE)).get(f"0x{addr:08X}")


def disasm(addr, db, names):
    manifest = json.load(open(os.path.join(ROOT, "analysis", "binary", "pe_wrapper.json")))
    base = int(manifest["image_base"], 16)
    data = open(os.path.join(ROOT, "extracted", "pe", "default.pe.exe"), "rb").read()
    bodies = json.load(open(os.path.join(ROOT, "analysis", "functions", "bodies.json")))
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    out = []
    for s, e in bodies[f"0x{addr:08X}"]:
        s, e = int(s, 16), int(e, 16) + 1
        for ins in md.disasm(data[s - base:e - base], s):
            note = ""
            for tok in ins.op_str.replace("[", " ").replace("]", " ").replace(",", " ").split():
                if tok.startswith("0x"):
                    v = int(tok, 16)
                    if v in names:
                        note += f"  ; {names[v]}"
                    elif v in db:
                        note += f"  ; {db[v]['name']}"
                    elif base <= v < base + len(data) and ins.mnemonic in ("push", "mov", "lea"):
                        o = v - base
                        raw = data[o:o + 64].split(b"\0")[0]
                        if len(raw) >= 4 and all(32 <= c < 127 for c in raw):
                            note += f'  ; "{raw.decode()}"'
            out.append(f"  {ins.address:08X}  {ins.bytes.hex():<20} {ins.mnemonic} {ins.op_str}{note}")
    return "\n".join(out)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("address", nargs="?")
    ap.add_argument("--asm", action="store_true")
    ap.add_argument("--pick", type=int)
    ap.add_argument("--max-size", type=int, default=10**9)
    ap.add_argument("--rebuild-cache", action="store_true", help="rebuild decomp.json from decomp.jsonl")
    args = ap.parse_args()
    if args.rebuild_cache:
        print(f"{len(build_decomp_cache())} functions cached")
        return
    db, names = load_db(), load_names()
    if args.pick:
        rows = [r for r in db.values() if r["region"] == "game" and r["status"] in ("UNKNOWN", "NAMED")
                and int(r["size"]) <= args.max_size]
        for r in sorted(rows, key=lambda r: int(r["size"]))[:args.pick]:
            print(r["address"], r["size"], r["name"], r["source_file"])
        return
    addr = int(args.address, 16)
    r = db[addr]
    if not args.asm:
        for k in ("address", "name", "size", "blocks", "region", "owner_class", "source_file", "status",
                  "reconstructed_in", "signature"):
            print(f"{k:16} {r[k]}")
        print("\n--- REA pseudocode (Ghidra) ---")
        print(pseudocode(addr) or "(not in cache)")
    print("\n--- disassembly ---")
    print(disasm(addr, db, names))


if __name__ == "__main__":
    main()
