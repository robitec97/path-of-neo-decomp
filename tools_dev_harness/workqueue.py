#!/usr/bin/env python3
"""Work queue for parallel reconstruction: what is done, what is assigned, what is left.

  workqueue.py                       progress, active assignments, largest open gaps
  workqueue.py --gaps N              list N open gaps in address order (default: 25 largest)
  workqueue.py --claim LO HI LABEL   record an assignment (half-open range [LO, HI))
  workqueue.py --release LO          mark the assignment starting at LO as finished

A gap is a maximal run of game functions that are not VALIDATED and not inside
an active assignment. Anchors shown for a gap are the source files (__FILE__
strings) and RTTI classes found in it, the usual evidence for file bounds.
Assignments live in analysis/workqueue.tsv.
"""
import argparse
import csv
import os
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
DB = os.path.join(ROOT, "analysis", "functions", "function_db.csv")
QUEUE = os.path.join(ROOT, "analysis", "workqueue.tsv")


def load_queue():
    rows = []
    if os.path.exists(QUEUE):
        for line in open(QUEUE):
            if line.strip() and not line.startswith(("#", "start")):
                start, end, label, status, when = (line.rstrip("\n").split("\t") + [""] * 5)[:5]
                rows.append(dict(start=int(start, 16), end=int(end, 16), label=label, status=status, when=when))
    return rows


def save_queue(rows):
    tmp = QUEUE + ".tmp"
    with open(tmp, "w") as f:
        f.write("start\tend\tlabel\tstatus\twhen\n")
        for r in sorted(rows, key=lambda r: r["start"]):
            f.write(f"0x{r['start']:08X}\t0x{r['end']:08X}\t{r['label']}\t{r['status']}\t{r['when']}\n")
    os.replace(tmp, QUEUE)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--gaps", type=int)
    ap.add_argument("--claim", nargs=3, metavar=("LO", "HI", "LABEL"))
    ap.add_argument("--release", metavar="LO")
    args = ap.parse_args()

    queue = load_queue()
    now = time.strftime("%Y-%m-%d %H:%M")
    if args.claim:
        lo, hi, label = int(args.claim[0], 16), int(args.claim[1], 16), args.claim[2]
        for r in queue:
            if r["status"] == "active" and r["start"] < hi and lo < r["end"]:
                raise SystemExit(f"overlaps active assignment {r['label']} 0x{r['start']:08X}-0x{r['end']:08X}")
        queue.append(dict(start=lo, end=hi, label=label, status="active", when=now))
        save_queue(queue)
    if args.release:
        lo = int(args.release, 16)
        for r in queue:
            if r["start"] == lo and r["status"] == "active":
                r["status"], r["when"] = "finished", now
        save_queue(queue)

    funcs = [r for r in csv.DictReader(open(DB)) if r["region"] == "game"]
    funcs.sort(key=lambda r: int(r["address"], 16))
    active = [r for r in queue if r["status"] == "active"]
    total = sum(int(f["size"]) for f in funcs)
    done = sum(int(f["size"]) for f in funcs if f["status"] == "VALIDATED")
    ndone = sum(f["status"] == "VALIDATED" for f in funcs)
    print(f"validated {ndone}/{len(funcs)} functions, {done:,}/{total:,} bytes ({100 * done / total:.2f}%)")
    for r in active:
        print(f"  active  0x{r['start']:08X}-0x{r['end']:08X}  {r['label']}  (since {r['when']})")

    gaps, cur = [], None
    for f in funcs:
        a = int(f["address"], 16)
        open_ = f["status"] != "VALIDATED" and not any(r["start"] <= a < r["end"] for r in active)
        if open_:
            if cur is None:
                cur = dict(start=a, n=0, bytes=0, anchors=[])
            cur["n"] += 1
            cur["bytes"] += int(f["size"])
            cur["end"] = a + int(f["size"])
            for anchor in (f["source_file"].replace("Z:\\M3\\Code\\", ""), f["owner_class"]):
                if anchor and anchor not in cur["anchors"]:
                    cur["anchors"].append(anchor)
        elif cur is not None:
            gaps.append(cur)
            cur = None
    if cur is not None:
        gaps.append(cur)
    print(f"{len(gaps)} open gaps")
    shown = gaps if args.gaps else sorted(gaps, key=lambda g: -g["bytes"])[:25]
    if args.gaps:
        shown = gaps[:args.gaps]
    for g in shown:
        anchors = ", ".join(g["anchors"][:6]) + (" ..." if len(g["anchors"]) > 6 else "")
        print(f"  0x{g['start']:08X}-0x{g['end']:08X} {g['n']:5} fn {g['bytes']:8,} B  {anchors}")


if __name__ == "__main__":
    main()
