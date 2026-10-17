#!/usr/bin/env python3
"""Build analysis/functions/function_db.csv from REA inventory + project knowledge.

Columns:
  address, size, blocks, name, region, owner_class, source_file, status, signature

region:  game     Shiny's code (.text 0x00011000-0x0017BBAC), the reconstruction scope
         library  XAPI / C runtime / Havok / middleware in the rest of .text
         xdk      functions in the XDK library sections (D3D, XGRPH, DSOUND, XPP, PSFD*)
         excluded Ghidra "functions" in the game region that are not functions
                  (config/not_functions.tsv: jump tables, EH catch funclets)
status:  EXTERNAL (library/xdk), UNKNOWN, NAMED (has a non-FUN_ name),
         RECONSTRUCTED / VALIDATED (from src/ annotations + test results)
"""
import csv
import glob
import json
import os
import re
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
sys.path.insert(0, os.path.join(ROOT, "tools"))
GAME_START, GAME_END = 0x00011000, 0x0017BBAD   # see docs/FINDINGS.md "Code regions"
TEXT_END = 0x0021BD00


def region(a):
    if GAME_START <= a < GAME_END:
        return "game"
    if a < TEXT_END:
        return "library"
    return "xdk"


def reconstructed_status():
    """Address -> status from PON_FUNC annotations in src/ and test results."""
    status = {}
    for path in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        if re.search(r" \d+$", os.path.splitext(os.path.basename(path))[0]):
            continue                       # iCloud conflict copy (see build.py)
        rel = os.path.relpath(path, ROOT)
        for m in re.finditer(r"PON_FUNC\(\s*(0x[0-9A-Fa-f]+)", open(path).read()):
            status[int(m.group(1), 16)] = ("RECONSTRUCTED", rel)
    # Compiler-generated functions: produced by the compiler from a reconstructed class.
    from emu import config
    for row in config.rows(ROOT, "generated_functions.tsv"):
        status[int(row[0], 16)] = ("RECONSTRUCTED", "(compiler-generated)")
    results = os.path.join(ROOT, "build", "validation_results.json")
    if os.path.exists(results):
        for addr, res in json.load(open(results)).items():
            a = int(addr, 16)
            if a in status and res.get("status") in ("VALIDATED", "PARTIAL"):
                status[a] = (res["status"], status[a][1])
    return status


def main():
    infos = {}
    for line in open(os.path.join(ROOT, "analysis", "rea", "inventory.jsonl")):
        r = json.loads(line)
        if not r["id"].startswith("info:") or r["is_error"]:
            continue
        nr = r["result"]["normalized_result"]
        infos[int(nr["entrypoint"], 16)] = nr

    src_file = {}
    for r in csv.DictReader(open(os.path.join(ROOT, "analysis", "functions", "source_file_xrefs.csv"))):
        if r["function"]:
            src_file.setdefault(int(r["function"], 16), r["source_file"])

    names = {}
    for line in open(os.path.join(ROOT, "config", "names.tsv")):
        if line.startswith(("#", "address")):
            continue
        a, n, s = line.rstrip("\n").split("\t")
        names[int(a, 16)] = n

    # Body corrections: overridden functions get their real size; Ghidra
    # "functions" that start inside an overridden body are folded into it.
    overrides = {}
    from emu import config
    for row in config.rows(ROOT, "function_overrides.tsv"):
        addr, ranges = row[:2]
        overrides[int(addr, 16)] = [(int(x, 16), int(y, 16)) for x, y in (r.split("-") for r in ranges.split(","))]
    folded = {a for a in infos for o, rs in overrides.items() if a != o and any(x <= a <= y for x, y in rs)}
    not_functions = {int(row[0], 16) for row in config.rows(ROOT, "not_functions.tsv")}
    # Functions known only from an override: Ghidra merged them into a neighbour (a
    # tail-jump target, the code after a jump table) or never reached them (called
    # only from an EH unwind funclet). Their body is the override's.
    for a, rs in overrides.items():
        if a not in infos:
            infos[a] = dict(entrypoint=f"0x{a:x}", name=f"FUN_{a:08x}", basicblock_count=0, signature="",
                            body=dict(ranges=[dict(start=f"0x{x:x}", end=f"0x{y:x}") for x, y in rs],
                                      total_bytes=sum(y - x + 1 for x, y in rs)))

    recon = reconstructed_status()
    rows = []
    for a, nr in sorted(infos.items()):
        if a in folded:
            continue
        if a in overrides:
            nr = dict(nr, body=dict(nr["body"], total_bytes=sum(y - x + 1 for x, y in overrides[a])))
        name = names.get(a, nr["name"])
        reg = "excluded" if a in not_functions else region(a)
        owner = name.split("::")[0] if "::" in name else ""
        if a in recon:
            status, srcpath = recon[a]
        elif reg != "game":
            status, srcpath = "EXTERNAL", ""
        else:
            status, srcpath = ("UNKNOWN" if name.startswith("FUN_") else "NAMED"), ""
        rows.append(dict(address=f"0x{a:08X}", size=nr["body"]["total_bytes"], blocks=nr["basicblock_count"],
                         name=name, region=reg, owner_class=owner,
                         source_file=src_file.get(a, ""), status=status, reconstructed_in=srcpath,
                         signature=nr.get("signature", "")))
    bodies = {f"0x{a:08X}": [(r["start"], r["end"]) for r in nr["body"]["ranges"]] for a, nr in sorted(infos.items())}
    with open(os.path.join(ROOT, "analysis", "functions", "bodies.json"), "w") as f:
        json.dump(bodies, f, separators=(",", ":"))

    out = os.path.join(ROOT, "analysis", "functions", "function_db.csv")
    with open(out, "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0]))
        w.writeheader()
        w.writerows(rows)

    game = [r for r in rows if r["region"] == "game"]
    by = {}
    for r in game:
        by[r["status"]] = by.get(r["status"], 0) + 1
    gb = sum(r["size"] for r in game)
    done = sum(r["size"] for r in game if r["status"] == "VALIDATED")
    print(f"{len(rows)} functions; game: {len(game)} functions, {gb} bytes; status {by}; "
          f"validated bytes {done} ({100 * done / gb:.2f}%)")
    write_progress(game, by, gb, done)


def write_progress(game, by, total_bytes, done_bytes):
    """docs/PROGRESS.md: generated summary of reconstruction status."""
    files = {}
    for r in game:
        if r["reconstructed_in"]:
            files.setdefault(r["reconstructed_in"], []).append(r)
    lines = ["# Progress", "",
             "Generated by `tools/build_function_db.py` (run by `tools/validate.py`). Do not edit.", "",
             f"Scope: {len(game)} game functions, {total_bytes:,} bytes of code.", "",
             "| Status | Functions |", "|---|---|"]
    for k in ("VALIDATED", "PARTIAL", "RECONSTRUCTED", "NAMED", "UNKNOWN"):
        lines.append(f"| {k} | {by.get(k, 0)} |")
    lines += ["", f"Validated code: {done_bytes:,} of {total_bytes:,} bytes "
                  f"({100 * done_bytes / total_bytes:.2f}%).", "", "## Reconstructed files", ""]
    for path in sorted(files):
        fs = files[path]
        ok = sum(1 for r in fs if r["status"] == "VALIDATED")
        lines += [f"### `{path}` — {ok}/{len(fs)} validated", "", "| Address | Size | Status | Name |",
                  "|---|---|---|---|"]
        lines += [f"| `{r['address']}` | {r['size']} | {r['status']} | `{r['name']}` |" for r in fs]
        lines.append("")
    with open(os.path.join(ROOT, "docs", "PROGRESS.md"), "w") as f:
        f.write("\n".join(lines))


if __name__ == "__main__":
    main()
