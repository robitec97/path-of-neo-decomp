#!/usr/bin/env python3
"""Build src/ and differentially validate reconstructed functions against the original.

  validate.py                    every PON_FUNC in src/
  validate.py 0x0015672D ...     selected functions
  validate.py -v                 show failure details

Each PON_FUNC needs a PON_TEST comment in the comment block directly above it:

  // PON_TEST: conv=thiscall args=ptr,int ret=int seeds=64
  PON_FUNC(0x00011CCE) int CChain::Find(...)

  conv     cdecl | stdcall | thiscall | fastcall          (default cdecl)
  this     argument kind for ECX in thiscall              (default ptr)
  args     comma list: ptr int small bool float null <number>
  ret      void | int | ptr | bool | int16 | int64 | float | double
  seeds    number of seeds (default 64; modes cycle zero/small/pointers/random)
  execute  callees (addresses) to run for real instead of stubbing; still recorded (a kernel
           import below them stops the run unless named in stub=; a /GL custom-convention
           callee gets its register arguments from the reconstruction's stack words)
  shallow  callees whose own body runs for real, their callees stubbed and recorded
  poke     addr:kind pairs written into the image before each run
  out      callee:WHERE[@offset][:kind]: the stub of that callee writes a value (of kind) at WHERE:
           argument #index, a register (ecx/edx; for a /GL custom-convention callee any of its
           argument registers, e.g. `esi` for a result pointer passed in ESI: the original's
           register, the reconstruction's stack word), *0xADDR or **0xADDR. A custom-convention
           callee's indices count its register arguments first. Random kinds (float, int, ...)
           draw per entry; {..|..} lists of one call share the draw (aligned tuples)
  deref    callee:WHERE:bytes: compare memory at WHERE (as for out=) when the call is made
  stub     callee:kind: the stub of that callee returns values of this kind, e.g. {0|1|1|1};
           kind `this` returns ECX (constructors; known ??0 symbols do this automatically);
           f{...} the ST0 value of a float-returning callee; k1/k2/... the kind of each
           successive call (the last stays). A transparent helper (fabs,
           memcmp, ...) named here is stubbed (and recorded) in that test
  argmask  callee:index:mask: compare only these bits of that stack argument (bits the
           original leaves uninitialised, e.g. unassigned bit-fields)
  dead     A-B: original instructions that provably cannot run, excluded from coverage
           (give the proof in the comment above)
  poll     0xADDR:v1/v2/...: successive reads of that dword see v1, v2, ... (the last stays);
           several for one address: one sequence per seed
  guard    0xADDR[-0xEND]: the first write into these pages stops the run (a trap: calls
           and memory up to it are compared)
  stackfill 0xNN: the stack below the entry starts filled with this byte instead of zeros
           (both builds), so a local the original sets and the reconstruction leaves
           uninitialised differs even where the original stores 0
  framederef N (with stackfill): at every compared call, the first N bytes behind each
           argument (and ECX/EDX) that points into the frame in both builds: a byte the
           original has set while the reconstruction's still holds the fill fails (a
           candidate: bytes past the object's end are other locals, laid out differently)

Mutation experiments: run with --no-record so the shared results stay clean.
--stackfill 0xNN applies stackfill=0xNN to every selected test (replacing a spec's own value)
and implies --no-record: a sweep for locals the original sets and the reconstruction leaves
uninitialised (docs/findings/port_stackfill.md); --framederef N adds framederef=N.
  use      name of a `// PON_FIXTURE name: ...` defined in the same file (spec text)

A spec may continue over several `// PON_TEST:` lines. Keys holding one value (conv, this,
args, ret, seeds) may appear only once; the list keys above accumulate.

Status: VALIDATED = every seed passes and every instruction of the original
function was executed; PARTIAL = passes with incomplete coverage; FAILED.
Results go to build/validation_results.json.
"""
import argparse
import glob
import json
import os
import re
import subprocess
import sys

TOOLS = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(TOOLS, ".."))
sys.path.insert(0, TOOLS)

from build import build, sources as build_sources  # noqa: E402
from emu.differential import Differential, SpecError as SpecValueError, parse_spec  # noqa: E402
from emu.image import Image  # noqa: E402
from emu.symbols import SymbolMap  # noqa: E402

RESULTS = os.path.join(ROOT, "build", "validation_results.json")


class SpecError(Exception):
    pass


def expand_fixtures(text, fixtures, where):
    """Replace every use=NAME with the text of fixture NAME (fixtures may use others)."""
    for _ in range(8):
        m = re.search(r"\buse=([\w,]+)", text)
        if not m:
            return text
        names = [n for n in m.group(1).split(",") if n]     # use=a,b == use=a use=b
        for n in names:
            if n not in fixtures:
                raise SpecError(f"{where}: unknown fixture {n!r}")
        text = text[:m.start()] + " ".join(fixtures[n] for n in names) + text[m.end():]
    raise SpecError(f"{where}: fixtures nested too deeply")


def find_specs():
    """{address: (spec text, source, line)} from the PON_TEST lines above each PON_FUNC.

    A spec may span several `// PON_TEST:` lines in the comment block. A file
    can define reusable spec text with `// PON_FIXTURE name: ...` (repeated
    lines append) and a spec includes it with `use=name`.
    """
    specs = {}
    for path in build_sources():
        lines = open(path).read().splitlines()
        rel = os.path.relpath(path, ROOT)
        fixtures = {}
        for line in lines:
            f = re.match(r"\s*//\s*PON_FIXTURE\s+(\w+):(.*)", line)
            if f:
                fixtures[f.group(1)] = (fixtures.get(f.group(1), "") + " " + f.group(2)).strip()
        for i, line in enumerate(lines):
            m = re.search(r"PON_FUNC\(\s*(0x[0-9A-Fa-f]+)\s*\)", line)
            if not m or line.lstrip().startswith(("#define", "//")):
                continue
            parts = []
            j = i - 1
            while j >= 0 and lines[j].strip().startswith("//"):
                t = re.search(r"PON_TEST:(.*)", lines[j])
                if t:
                    parts.insert(0, t.group(1).strip())
                j -= 1
            try:
                spec_text = expand_fixtures(" ".join(parts), fixtures, f"{rel}:{i + 1}") if parts else None
            except SpecError as e:      # only this function fails (other files may be mid-edit)
                spec_text = f"error={e}"
            specs[int(m.group(1), 16)] = (spec_text, rel, i + 1)
    return specs


def load_tsv_addresses(name):
    """config/NAME and config/NAME-stem.d/*.tsv: {address: [other columns]}."""
    from emu import config
    return {int(row[0], 16): row[1:] for row in config.rows(ROOT, name)}


def make_differential(image, symmap):
    """Differential harness configured from config/*.tsv (also used by tests/harness)."""
    transparent = load_tsv_addresses("transparent.tsv")
    stack_bytes = {a: int(v[0]) for a, v in load_tsv_addresses("stub_stack_bytes.tsv").items()}
    # registers[->xmm0]: leading arguments in these registers, a float result in XMM0.
    custom, custom_ret = {}, {}
    for a, v in load_tsv_addresses("custom_conventions.tsv").items():
        regs, _, ret = v[0].partition("->")
        custom[a] = [r.strip() for r in regs.split(",") if r.strip()]
        if ret.strip():
            if ret.strip() != "xmm0":       # (a bad row must not stop every validation)
                print(f"warning: config/custom_conventions: 0x{a:08X} returns in {ret}: only xmm0 is supported",
                      file=sys.stderr)
                continue
            custom_ret[a] = "xmm0"
            image.signatures.setdefault(a, {"conv": "cdecl", "stack_args": 0})["ret"] = "float"
    # config/callee_conventions: Ghidra's calling convention corrected (e.g. a cdecl
    # function whose prologue `push ecx` reserves a local looks like thiscall, and its
    # callers' ECX would be compared).
    for a, v in load_tsv_addresses("callee_conventions.tsv").items():
        conv = v[0].strip()
        if conv not in ("cdecl", "stdcall", "thiscall", "fastcall"):
            print(f"warning: config/callee_conventions: 0x{a:08X}: unknown convention {conv!r}", file=sys.stderr)
            continue
        image.signatures.setdefault(a, {"conv": conv, "ret": "int", "stack_args": 0})["conv"] = conv
    callee_types = load_tsv_addresses("callee_types.tsv")
    arg_types = {a: v[1].split(",") for a, v in callee_types.items() if len(v) > 1 and v[1]}
    for a, v in callee_types.items():
        if v and v[0]:
            image.signatures.setdefault(a, {"conv": "cdecl", "stack_args": 0})["ret"] = v[0]
    noreturn = load_tsv_addresses("noreturn.tsv")
    from emu import config
    deref = {}
    for row in config.rows(ROOT, "deref.tsv"):
        deref.setdefault(int(row[0], 16), []).append((int(row[1]), int(row[2], 0)))
    return Differential(image, symmap, transparent=transparent, stub_stack_bytes=stack_bytes, custom_conv=custom,
                        arg_types=arg_types, noreturn=noreturn, deref=deref, custom_ret=custom_ret)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("functions", nargs="*")
    ap.add_argument("-v", "--verbose", action="store_true")
    ap.add_argument("--no-record", action="store_true",
                    help="do not write build/validation_results.json (mutation experiments)")
    ap.add_argument("-j", "--jobs", type=int, default=1,
                    help="validate in N worker processes (each records its own results)")
    ap.add_argument("--stackfill", metavar="0xNN",
                    help="apply stackfill=0xNN to every selected test (replaces a spec's own value); "
                         "implies --no-record")
    ap.add_argument("--framederef", metavar="N",
                    help="with --stackfill: apply framederef=N to every selected test")
    ap.add_argument("--no-db", action="store_true", help=argparse.SUPPRESS)   # worker of -j: parent rebuilds the db
    args = ap.parse_args()
    if args.stackfill is not None:
        try:
            fill = int(args.stackfill, 0)
        except ValueError:
            fill = -1
        if not 0 <= fill <= 0xFF:
            ap.error(f"--stackfill {args.stackfill}: a byte value (e.g. 0xA7) is expected")
        args.stackfill = f"0x{fill:02X}"
        args.no_record = True       # the specs run differ from the sources: never recorded
    if args.framederef is not None and args.stackfill is None:
        ap.error("--framederef needs --stackfill")
    # -j workers share the parent's stdout: one write per result line, or block-buffered
    # output of two workers merges lines.
    sys.stdout.reconfigure(line_buffering=True)

    objs, failed = build(quiet=True)
    if failed:
        # Other files may be mid-edit (parallel work); only the selected functions matter.
        print("warning: not compiled: " + ", ".join(os.path.relpath(f, ROOT) for f in failed), file=sys.stderr)
    image = Image(ROOT)
    symmap = SymbolMap(objs, ROOT)
    funcs = symmap.functions()
    specs = find_specs()
    diff = make_differential(image, symmap)

    # Compiler-generated functions: validate the symbol clang generates from the class.
    for addr, (symbol, spec_text, *_rest) in load_tsv_addresses("generated_functions.tsv").items():
        for path, obj in symmap.objects.items():
            if any(s.name == symbol and obj.target(s).is_defined for s in obj.symbols.values()):
                funcs.setdefault(addr, (path, None, symbol))
                specs.setdefault(addr, (spec_text, os.path.relpath(path, ROOT), 0))
                break

    selected = sorted(funcs) if not args.functions else [int(a, 16) for a in args.functions]
    if args.jobs > 1 and len(selected) > 1:
        sys.exit(run_workers(selected, args))
    results = {}
    bad = 0
    for addr in selected:
        key = f"0x{addr:08X}"
        name = image.functions.get(addr, {}).get("name", "?")
        if addr not in funcs:
            print(f"{key} {name}: no PON_FUNC definition")
            bad += 1
            continue
        path, _sec, symbol = funcs[addr]
        spec_text, src, line = specs.get(addr, (None, "?", 0))
        if spec_text is None:
            print(f"{key} {name}: missing PON_TEST in {src}:{line}")
            bad += 1
            continue
        if spec_text.startswith("error="):
            print(f"{key} {name}: bad PON_TEST: {spec_text[6:]}")
            bad += 1
            continue
        try:
            spec = parse_spec(spec_text)
        except SpecValueError as e:
            print(f"{key} {name}: bad PON_TEST in {src}:{line}: {e}")
            bad += 1
            continue
        if args.stackfill is not None:
            spec["stackfill"] = args.stackfill
        if args.framederef is not None:
            spec["framederef"] = args.framederef
        try:
            res = diff.run(addr, symmap.objects[path], symbol, spec)
            summary = res.summary()
        except Exception as e:  # link errors etc.
            summary = dict(passed=False, error=f"{type(e).__name__}: {e}", seeds=0, coverage=0.0)
        status = ("VALIDATED" if summary["coverage"] >= 1.0 else "PARTIAL") if summary["passed"] else "FAILED"
        summary.update(status=status, symbol=symbol, source=f"{src}:{line}", spec=spec_text.strip())
        results[key] = summary
        bad += status == "FAILED"
        extra = f" error={summary['error']}" if "error" in summary else ""
        print(f"{key} {status:9} cov={summary['coverage']:.0%} seeds={summary['seeds']} "
              f"inconclusive={summary.get('inconclusive', 0)} relaxed={summary.get('relaxed', 0)} "
              f"{symbol}{extra}")
        if args.verbose and status != "VALIDATED":
            for f in summary.get("failures", [])[:3]:
                print(f"    seed {f['seed']} ({f['mode']}):")
                for d in f["diffs"]:
                    print(f"      {d}")
            for r in summary.get("inconclusive_reasons", []):
                print(f"    inconclusive: {r}")
            if summary.get("uncovered"):
                print(f"    uncovered: {' '.join(summary['uncovered'][:16])}")

    if args.no_record:
        sys.exit(1 if bad else 0)
    # Merge into the shared results under a lock (several validations may run at once).
    from emu import config
    with config.locked(ROOT, "results"):
        merged = json.load(open(RESULTS)) if os.path.exists(RESULTS) else {}
        merged.update(results)
        tmp = f"{RESULTS}.{os.getpid()}"
        with open(tmp, "w") as f:
            json.dump(merged, f, indent=1, sort_keys=True)
        os.replace(tmp, RESULTS)
        if not args.no_db:
            rebuild_db()
    sys.exit(1 if bad else 0)


def rebuild_db():
    for tool in ("build_names.py", "build_function_db.py"):
        subprocess.run([sys.executable, "-I", os.path.join(TOOLS, tool)], check=False,
                       stdout=subprocess.DEVNULL if tool == "build_names.py" else None)


def run_workers(selected, args):
    """Split the functions over worker processes (interleaved, for balance); the
    objects are already built, so workers only validate. Returns the exit code."""
    chunks = [selected[i::args.jobs] for i in range(args.jobs)]
    procs = []
    for chunk in chunks:
        if not chunk:
            continue
        cmd = [sys.executable, "-I", os.path.abspath(__file__), "--no-db"]
        cmd += ["-v"] * args.verbose + ["--no-record"] * args.no_record
        cmd += ["--stackfill", args.stackfill] if args.stackfill is not None else []
        cmd += ["--framederef", args.framederef] if args.framederef is not None else []
        cmd += [f"0x{a:08X}" for a in chunk]
        procs.append(subprocess.Popen(cmd))
    codes = [p.wait() for p in procs]
    if not args.no_record:
        from emu import config
        with config.locked(ROOT, "results"):
            rebuild_db()
    return 1 if any(codes) else 0


if __name__ == "__main__":
    main()
