#!/usr/bin/env python3
"""Re-run the REA analysis pipeline until function discovery converges.

Each round: rebuild names + PE wrapper (with function seeds), open it in ONE
REA/Ghidra session, apply names, collect procedure_info for every function
and batch_decompile every game function, rebuild the function database, then
look for uncovered code (tools/find_missed_functions.py). Stops when a round
adds no seeds.

  refresh.py [--rounds 3]
"""
import argparse
import json
import os
import subprocess
import sys

TOOLS = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(TOOLS, ".."))
sys.path.insert(0, TOOLS)

from rea_session import McpClient, apply_names, load_names, result_payload  # noqa: E402

PY = sys.executable
GAME_START, GAME_END = 0x00011000, 0x0017BBAD


def run(*args):
    subprocess.run([PY, "-I", *args], check=True)


def seed_count():
    path = os.path.join(ROOT, "config", "function_seeds_extra.tsv")
    return sum(1 for l in open(path) if l.startswith("0x")) if os.path.exists(path) else 0


def analyse():
    pe = os.path.join(ROOT, "extracted", "pe", "default.pe.exe")
    client = McpClient()
    try:
        client.initialize()
        client.call("open_binary", {"path": pe, "provider_id": "ghidra"})
        client.call("binary_overview", {})
        ok, failed = apply_names(client, load_names(os.path.join(ROOT, "config", "names.tsv")))
        print(f"  names: {ok} applied, {len(failed)} failed", file=sys.stderr)
        procs = result_payload(client.call("list_procedures", {}))["normalized_result"]
        addrs = sorted(int(p["address"], 16) for p in procs if not p["address"].startswith("EXT"))
        print(f"  {len(addrs)} procedures", file=sys.stderr)
        with open(os.path.join(ROOT, "analysis", "rea", "inventory.jsonl"), "w") as out:
            for a in addrs:
                if a >= 0x0021BD00:
                    continue
                res = result_payload(client.call("procedure_info", {"procedure": f"0x{a:x}"}))
                out.write(json.dumps(dict(id=f"info:0x{a:x}", tool="procedure_info", is_error=False,
                                          result=res)) + "\n")
        game = [a for a in addrs if GAME_START <= a < GAME_END]
        with open(os.path.join(ROOT, "analysis", "rea", "decomp.jsonl"), "w") as out:
            for i in range(0, len(game), 40):
                res = result_payload(client.call("batch_decompile",
                                                  {"addresses": [f"0x{a:x}" for a in game[i:i + 40]]}))
                out.write(json.dumps(dict(id=f"dec:{i}", tool="batch_decompile", is_error=False,
                                          result=res)) + "\n")
        print(f"  decompiled {len(game)} game functions", file=sys.stderr)
        client.call("close_binary", {})
    finally:
        client.close()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--rounds", type=int, default=3)
    args = ap.parse_args()
    for rnd in range(1, args.rounds + 1):
        print(f"round {rnd}", file=sys.stderr)
        run(os.path.join(TOOLS, "build_names.py"))
        run(os.path.join(TOOLS, "xbe2pe.py"), os.path.join(ROOT, "extracted", "disc", "default.xbe"),
            os.path.join(ROOT, "extracted", "pe", "default.pe.exe"),
            "--manifest", os.path.join(ROOT, "analysis", "binary", "pe_wrapper.json"),
            "--exports", os.path.join(ROOT, "config", "function_seeds.tsv"))
        analyse()
        run(os.path.join(TOOLS, "fn.py"), "--rebuild-cache")
        run(os.path.join(TOOLS, "build_function_db.py"))
        before = seed_count()
        run(os.path.join(TOOLS, "find_missed_functions.py"))
        if seed_count() == before:
            print("converged: no new seeds", file=sys.stderr)
            break
    # cached per-callee cleanup statistics depend on the function list
    path = os.path.join(ROOT, "analysis", "functions", "call_cleanup.json")
    if os.path.exists(path):
        os.remove(path)


if __name__ == "__main__":
    main()
