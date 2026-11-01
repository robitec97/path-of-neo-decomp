#!/usr/bin/env python3
"""Build the game core for the port: the reconstruction as a wasm32 module,
translated to C by wasm2c (docs/PORTING.md).

  build_port.py [--jobs N] [--until STAGE]

Stages (outputs in $PON_PORT_BUILD, default ~/tools/pon-port/build, outside iCloud):
  bc     every src/**/*.cpp through clang's i386-pc-windows-msvc front end
         (MSVC ABI: the vtable slots, mangled names and layouts the validated
         objects have), with -DPON_PORT, to bc/*.bc
  link   llvm-link -> game.i386.bc; pon-dump -> symbols.tsv
  bind   bind.tsv: every global bound like tools/link_xbe.py binds it (original
         data -> its address; reconstructed function -> table slot at its
         original address; library function -> port libc or a host import)
  wasm   pon-port (tools/port/PonPort.cpp) -> game.wasm32.bc -> game.o (wasm32 -O2)
  ld     port/libc + game.o -> game.wasm (wasm-ld), then the elem segments that
         put every function with an original address at that table index
  c      wasm2c -> c/pon*.c, c/pon.h

report.txt lists the imports (what the host must provide) and what is missing.
"""
import argparse
import collections
import concurrent.futures
import glob
import hashlib
import json
import os
import re
import struct
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import build  # noqa: E402
from emu import config  # noqa: E402
from emu.image import Image  # noqa: E402
from emu.symbols import SymbolMap  # noqa: E402

LLVM = os.environ.get("PON_LLVM", "/opt/homebrew/opt/llvm/bin")
LLD = os.environ.get("PON_LLD", "/opt/homebrew/opt/lld/bin")
OUT = os.path.expanduser(os.environ.get("PON_PORT_BUILD", "~/tools/pon-port/build"))
PLUGIN = os.path.join(OUT, "PonPort.dylib")
STAGES = ["bc", "link", "bind", "wasm", "ld", "c"]

# The i386 build's flags (tools/build.py) with the port's changes:
#  -mlong-double-64   x87 expressions are computed in double (pon.h: x87)
#  -DPON_PORT         port variants of the few x86-only constructs
#  -fno-delete-null-pointer-checks, -fwrapv, -fno-strict-aliasing: MSVC 7.1 does not
#                     exploit these kinds of undefined behaviour; guest address 0 is
#                     valid memory in the port
#  -O2 -Xclang -disable-llvm-passes: front end only; the optimiser runs for wasm32
FRONT_FLAGS = [f for f in build.CXXFLAGS if f not in ("-mlong-double-80", "-Wall")] + [
    "-mlong-double-64", "-DPON_PORT", "-Xclang", "-disable-llvm-passes",
    "-fno-delete-null-pointer-checks", "-fwrapv", "-fno-strict-aliasing", "-w",
]
WASM_FLAGS = ["--target=wasm32-unknown-unknown", "-O2", "-mno-simd128", "-mnontrapping-fptoint",
              "-mbulk-memory", "-msign-ext", "-mmutable-globals"]

# Guest memory layout (docs/PORTING.md "Guest memory").
GLOBAL_BASE = 0x00500000      # module data, after the XBE image (ends 0x004AA760)
STACK_SIZE = 0x00100000       # main thread's shadow stack (in module data)
TABLE_BASE = 0x00400000       # module-assigned table slots, above every original address

PON_SEC = re.compile(r"^\.(text|data|rdata|bss)\$PON_(0x[0-9A-Fa-f]+)$")
PONREF_SEC = re.compile(r"^\.ponref\$")


def run(cmd, **kw):
    res = subprocess.run(cmd, capture_output=True, text=True, **kw)
    if res.returncode != 0:
        sys.stderr.write(" ".join(cmd) + "\n" + res.stdout + res.stderr)
        raise SystemExit(f"failed: {os.path.basename(cmd[0])}")
    return res


def sha(paths, extra=""):
    h = hashlib.sha1(extra.encode())
    for p in paths:
        with open(p, "rb") as f:
            h.update(p.encode() + b"\0" + f.read())
    return h.hexdigest()


# ---- bc ----------------------------------------------------------------------
def bc_path(src):
    rel = os.path.relpath(src, os.path.join(ROOT, "src"))
    return os.path.join(OUT, "bc", os.path.splitext(rel)[0].replace(os.sep, "__") + ".bc")


def front_end(src):
    out = bc_path(src)
    key_file = out + ".key"
    try:
        info = json.load(open(key_file))
        if sha(info["deps"], " ".join(FRONT_FLAGS)) == info["key"] and os.path.exists(out):
            return out, None
    except (OSError, ValueError, KeyError):
        pass
    dep = out + ".d"
    res = subprocess.run([os.path.join(LLVM, "clang++"), *FRONT_FLAGS, "-MD", "-MF", dep, "-c", "-emit-llvm",
                          src, "-o", out], capture_output=True, text=True, cwd=ROOT)
    if res.returncode != 0:
        return None, res.stderr
    deps = build._deps(dep, src)
    os.remove(dep)
    json.dump({"key": sha(deps, " ".join(FRONT_FLAGS)), "deps": deps}, open(key_file, "w"))
    return out, None


def stage_bc(jobs):
    os.makedirs(os.path.join(OUT, "bc"), exist_ok=True)
    srcs = build.sources()
    bcs, failed = [], []
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for src, (out, err) in zip(srcs, ex.map(front_end, srcs)):
            if err:
                failed.append(src)
                sys.stderr.write(err)
            else:
                bcs.append(out)
    if failed:
        raise SystemExit(f"{len(failed)} translation units failed: " +
                         ", ".join(os.path.relpath(s, ROOT) for s in failed))
    print(f"bc: {len(bcs)} translation units")
    return bcs


# ---- link ----------------------------------------------------------------------
def stage_link(bcs):
    merged = os.path.join(OUT, "game.i386.bc")
    run([os.path.join(LLVM, "llvm-link"), "-o", merged, *bcs])
    env = dict(os.environ, PON_DUMP=os.path.join(OUT, "symbols.tsv"))
    run([os.path.join(LLVM, "opt"), f"--load-pass-plugin={PLUGIN}", "-passes=pon-dump", "-disable-output", merged],
        env=env)
    print("link: game.i386.bc, symbols.tsv")


# ---- bind ----------------------------------------------------------------------
Sym = collections.namedtuple("Sym", "ir coff kind defined linkage section cc noncall used")


def read_symbols():
    out = []
    for line in open(os.path.join(OUT, "symbols.tsv")):
        f = line.rstrip("\n").split("\t")
        out.append(Sym(f[0], f[1], f[2], f[3] == "def", int(f[4]), f[5], int(f[6]), f[7] == "1", f[8] == "1"))
    return out


def undecorate(coff):
    """`_f@8` -> f, `@f@8` -> f, `_f` -> f; C++ names unchanged."""
    if coff.startswith("?"):
        return coff
    m = re.match(r"^[_@]?(.*?)(@\d+)?$", coff)
    return m.group(1)


def readable(coff):
    """A C identifier for an import: MSVC names become scope_name."""
    if not coff.startswith("?"):
        return re.sub(r"[^A-Za-z0-9_]", "_", undecorate(coff))
    m = re.match(r"^\?([^@?]+)@((?:[^@?]+@)*)@", coff)
    if m:
        scopes = [s for s in m.group(2).split("@") if s]
        return "_".join(reversed(scopes)) + ("_" if scopes else "") + m.group(1)
    return "fn_" + hashlib.sha1(coff.encode()).hexdigest()[:10]


def libc_symbols():
    """Names port/libc defines (llvm-nm of its objects)."""
    out = set()
    for obj in glob.glob(os.path.join(OUT, "libc", "*.o")):
        res = run([os.path.join(LLVM, "llvm-nm"), "--defined-only", "--extern-only", obj])
        for line in res.stdout.splitlines():
            parts = line.split()
            if len(parts) >= 3:
                out.add(parts[2])
    return out


def section_of(img, a):
    for s in img.sections:
        if s["start"] <= a < s["end"]:
            return s
    return None


def stage_bind():
    syms = read_symbols()
    objs, failed = build.build(quiet=True)
    if failed:
        raise SystemExit("i386 build failed")
    sm = SymbolMap(objs, ROOT)
    img = Image(ROOT)
    libc = libc_symbols()
    names = {}
    for row in config.rows(ROOT, "names.tsv"):
        names[int(row[0], 16)] = row[1]

    binds = {}
    func_at = {}          # original address -> IR name of the defined function bound there
    report = collections.defaultdict(list)

    def is_code(a):
        s = section_of(img, a)
        return s is not None and s["kind"] == "code"

    # 1. definitions with an address: PON sections first, then names the symbol map knows.
    # A template PON_FUNC also tags clang's helpers for it (e.g. the deleting destructor
    # next to `CTrain<T>::~CTrain`): the symbol the i386 objects define at that address wins.
    def pon_rank(s):
        m = PON_SEC.match(s.section)
        return 0 if m and sm.resolve(s.coff) == int(m.group(2), 16) else 1
    for s in sorted(syms, key=pon_rank):
        if PONREF_SEC.match(s.section):
            binds[s.ir] = ("drop",)
            continue
        m = PON_SEC.match(s.section)
        if m and s.defined:
            a = int(m.group(2), 16)
            if s.kind == "F":
                if a in func_at:
                    report["duplicate PON function"].append(f"0x{a:08X} {s.ir} (kept {func_at[a]})")
                    continue
                binds[s.ir] = ("func", f"{a:08X}")
                func_at[a] = s.ir
            else:
                binds[s.ir] = ("data", f"{a:08X}")
    for s in syms:
        if s.ir in binds or not s.defined:
            continue
        a = sm.resolve(s.coff)
        if a is None:
            continue
        if s.kind in "FA" and is_code(a):
            if a not in func_at:                     # inline / compiler-generated body for an original address
                # (an alias, e.g. clang's `??_E` = `??_G`, is exported under its own name)
                binds[s.ir] = ("func", f"{a:08X}") if s.kind == "F" else ("export", f"{a:08X}")
                func_at[a] = s.ir
                report["generated or inline function bound to its original address"].append(f"0x{a:08X} {s.ir}")
        elif s.kind == "V":
            binds[s.ir] = ("data", f"{a:08X}")       # e.g. a vftable: the original one is used

    # 2. declarations.
    for s in syms:
        if s.ir in binds or s.defined or s.ir.startswith("llvm."):
            continue
        if not s.used:
            continue
        a = sm.resolve(s.coff)
        if a is not None and a in func_at and s.kind == "F":
            binds[s.ir] = ("alias", func_at[a], f"{a:08X}")
            continue
        if a is not None and (s.kind == "V" or not is_code(a)):
            binds[s.ir] = ("data", f"{a:08X}")      # (XDK sections hold data too: D3D, DSOUND, XPP)
            continue
        if s.kind != "F":
            report["UNRESOLVED DATA"].append(f"{s.ir} ({s.coff})")
            continue
        clean = readable(s.coff)
        plain = undecorate(s.coff)
        if plain in libc or clean in libc or s.ir in libc:
            target = s.ir if s.ir in libc else plain if plain in libc else clean
            if target != s.ir:
                binds[s.ir] = ("rename", target)
            continue
        if a is not None:
            if 0x00011000 <= a < 0x0017BBAD or 0x00218D20 <= a < 0x0021BD00:
                kind = "game code without source"
            else:
                sec = section_of(img, a)
                kind = f"library {sec['original_name'] if sec else '?'}"
            if not clean.endswith(f"{a:08X}") and not names.get(a, "").startswith("0x"):
                pass
            binds[s.ir] = ("import", "pon", clean)
            report[f"import ({kind})"].append(f"0x{a:08X} {clean}  [{s.coff}]")
        else:
            binds[s.ir] = ("import", "pon", clean)
            report["import (no original address)"].append(f"{clean}  [{s.coff}]")

    with open(os.path.join(OUT, "bind.tsv"), "w") as f:
        for name, b in sorted(binds.items()):
            f.write("\t".join((name, *b)) + "\n")
    with open(os.path.join(OUT, "table.tsv"), "w") as f:   # address, wasm export, IR name
        for a, name in sorted(func_at.items()):
            export = f"pon_{a:08X}" if binds[name][0] == "func" else name
            f.write(f"{a:08X}\t{export}\t{name}\n")
    with open(os.path.join(OUT, "report.txt"), "w") as f:
        for k in sorted(report):
            f.write(f"== {k}: {len(report[k])}\n")
            for line in sorted(report[k]):
                f.write(f"  {line}\n")
    counts = collections.Counter(b[0] for b in binds.values())
    print("bind: " + ", ".join(f"{k} {v}" for k, v in sorted(counts.items())) +
          f"; table {len(func_at)}; see report.txt")
    for k in sorted(report):
        print(f"  {k}: {len(report[k])}")


# ---- wasm ----------------------------------------------------------------------
def stage_wasm():
    env = dict(os.environ, PON_BIND=os.path.join(OUT, "bind.tsv"))
    ported = os.path.join(OUT, "game.wasm32.bc")
    run([os.path.join(LLVM, "opt"), f"--load-pass-plugin={PLUGIN}", "-passes=pon-port,verify", "-o", ported,
         os.path.join(OUT, "game.i386.bc")], env=env)
    run([os.path.join(LLVM, "clang"), *WASM_FLAGS, "-c", ported, "-o", os.path.join(OUT, "game.o")])
    print("wasm: game.o")


# ---- ld ------------------------------------------------------------------------
LIBC_FLAGS = [*WASM_FLAGS, "-ffreestanding", "-nostdlib", "-fno-builtin", "-std=c11", "-Wall", "-Wno-unused-function",
              "-I", os.path.join(ROOT, "port", "libc")]


def stage_libc():
    os.makedirs(os.path.join(OUT, "libc"), exist_ok=True)
    srcs = sorted(glob.glob(os.path.join(ROOT, "port", "libc", "*.c")))
    for src in srcs:
        obj = os.path.join(OUT, "libc", os.path.splitext(os.path.basename(src))[0] + ".o")
        run([os.path.join(LLVM, "clang"), *LIBC_FLAGS, "-c", src, "-o", obj])
    print(f"libc: {len(srcs)} files")


def leb_u(b, i):
    r = shift = 0
    while True:
        x = b[i]
        i += 1
        r |= (x & 0x7F) << shift
        shift += 7
        if not x & 0x80:
            return r, i


def enc_u(v):
    out = bytearray()
    while True:
        x = v & 0x7F
        v >>= 7
        out.append(x | (0x80 if v else 0))
        if not v:
            return bytes(out)


def enc_s(v):
    out = bytearray()
    while True:
        x = v & 0x7F
        v >>= 7
        done = (v == 0 and not x & 0x40) or (v == -1 and x & 0x40)
        out.append(x | (0 if done else 0x80))
        if done:
            return bytes(out)


def wasm_sections(b):
    assert b[:8] == b"\0asm\x01\0\0\0"
    i, out = 8, []
    while i < len(b):
        sid = b[i]
        size, j = leb_u(b, i + 1)
        out.append((sid, j, j + size, i))
        i = j + size
    return out


def wasm_exports(b):
    """{export name: (kind, index)}"""
    out = {}
    for sid, s, e, _h in wasm_sections(b):
        if sid != 7:
            continue
        n, i = leb_u(b, s)
        for _ in range(n):
            ln, i = leb_u(b, i)
            name = b[i:i + ln].decode("utf-8", "replace")
            i += ln
            kind = b[i]
            idx, i = leb_u(b, i + 1)
            out[name] = (kind, idx)
    return out


def add_elem_segments(b, entries):
    """Append one active segment (table 0, offset = original address) per function."""
    secs = wasm_sections(b)
    segs = bytearray()
    for addr, fidx in sorted(entries):
        segs += b"\x00\x41" + enc_s(addr if addr < 0x80000000 else addr - (1 << 32)) + b"\x0B" + enc_u(1) + enc_u(fidx)
    elem = next((x for x in secs if x[0] == 9), None)
    if elem:
        sid, s, e, h = elem
        n, i = leb_u(b, s)
        body = enc_u(n + len(entries)) + b[i:e] + segs
        return b[:h] + bytes([9]) + enc_u(len(body)) + body + b[e:]
    # no elem section yet: it goes after the export (7) and start (8) sections
    at = max(x[2] for x in secs if x[0] in (1, 2, 3, 4, 5, 6, 7, 8))
    body = enc_u(len(entries)) + segs
    return b[:at] + bytes([9]) + enc_u(len(body)) + body + b[at:]


def stage_ld():
    stage_libc()
    table = [line.rstrip("\n").split("\t") for line in open(os.path.join(OUT, "table.tsv"))]
    alias_exports = [f"--export={t[1]}" for t in table if not t[1].startswith("pon_")]
    libc_objs = sorted(glob.glob(os.path.join(OUT, "libc", "*.o")))
    raw = os.path.join(OUT, "game.raw.wasm")
    res = run([os.path.join(LLD, "wasm-ld"), "--no-entry", "--no-demangle", "--import-memory", "--max-memory=4294967296",
               "--allow-undefined", f"--table-base={TABLE_BASE}", "--export-table", "--growable-table",
               f"--global-base={GLOBAL_BASE}", "-z", f"stack-size={STACK_SIZE}",
               "--export=__heap_base", "--export=__data_end", "--export=__stack_pointer",
               *alias_exports, "-o", raw, os.path.join(OUT, "game.o"), *libc_objs])
    if res.stderr.strip():
        open(os.path.join(OUT, "ld.log"), "w").write(res.stderr)
    b = open(raw, "rb").read()
    exports = wasm_exports(b)
    entries, missing = [], []
    for addr, export, name in table:
        e = exports.get(export)
        if e is None or e[0] != 0:
            missing.append(f"{addr} {export} {name}")
            continue
        entries.append((int(addr, 16), e[1]))
    out = add_elem_segments(b, entries)
    open(os.path.join(OUT, "game.wasm"), "wb").write(out)
    if missing:
        open(os.path.join(OUT, "table_missing.txt"), "w").write("\n".join(missing) + "\n")
    imports = wasm_imports(out)
    with open(os.path.join(OUT, "imports.tsv"), "w") as f:
        for mod, name, kind, desc in imports:
            f.write(f"{mod}\t{name}\t{kind}\t{desc}\n")
    print(f"ld: game.wasm, {len(entries)} table entries at original addresses"
          f"{f' ({len(missing)} not exported, table_missing.txt)' if missing else ''}; "
          f"{sum(1 for i in imports if i[2] == 'func')} imported functions (imports.tsv)")


VALTYPES = {0x7F: "i32", 0x7E: "i64", 0x7D: "f32", 0x7C: "f64", 0x7B: "v128", 0x70: "funcref", 0x6F: "externref"}


def wasm_types(b):
    out = []
    for sid, s, e, _h in wasm_sections(b):
        if sid != 1:
            continue
        n, i = leb_u(b, s)
        for _ in range(n):
            assert b[i] == 0x60
            np_, i = leb_u(b, i + 1)
            params = [VALTYPES[x] for x in b[i:i + np_]]
            i += np_
            nr, i = leb_u(b, i)
            results = [VALTYPES[x] for x in b[i:i + nr]]
            i += nr
            out.append((params, results))
    return out


def wasm_imports(b):
    types = wasm_types(b)
    out = []
    for sid, s, e, _h in wasm_sections(b):
        if sid != 2:
            continue
        n, i = leb_u(b, s)
        for _ in range(n):
            ln, i = leb_u(b, i)
            mod = b[i:i + ln].decode()
            i += ln
            ln, i = leb_u(b, i)
            name = b[i:i + ln].decode()
            i += ln
            kind = b[i]
            i += 1
            if kind == 0:
                t, i = leb_u(b, i)
                p, r = types[t]
                out.append((mod, name, "func", f"({', '.join(p)}) -> ({', '.join(r)})"))
            elif kind == 1:
                i += 1
                fl = b[i]
                mn, i = leb_u(b, i + 1)
                if fl & 1:
                    _mx, i = leb_u(b, i)
                out.append((mod, name, "table", ""))
            elif kind == 2:
                fl = b[i]
                mn, i = leb_u(b, i + 1)
                if fl & 1:
                    _mx, i = leb_u(b, i)
                out.append((mod, name, "memory", f"min {mn} pages"))
            else:
                vt = b[i]
                i += 2
                out.append((mod, name, "global", VALTYPES.get(vt, "?")))
    return out


# ---- c -------------------------------------------------------------------------
def stage_c():
    cdir = os.path.join(OUT, "c")
    os.makedirs(cdir, exist_ok=True)
    for old in glob.glob(os.path.join(cdir, "*")):
        os.remove(old)
    run(["wasm2c", os.path.join(OUT, "game.wasm"), "-n", "game", "--num-outputs=16",
         "-o", os.path.join(cdir, "game.c")])
    # Every guest thread runs the one module instance with its own shadow stack:
    # the stack pointer global becomes a host thread-local (port/host/runtime.h).
    sp = "instance->w2c_0x5F_stack_pointer"
    n = 0
    for path in glob.glob(os.path.join(cdir, "game*.c")):
        text = open(path).read()
        n += text.count(sp)
        open(path, "w").write(text.replace(sp, "pon_guest_sp"))
    impl = os.path.join(cdir, "game-impl.h")
    text = open(impl).read()
    open(impl, "w").write(text.replace('#include "game.h"', '#include "game.h"\nextern _Thread_local u32 pon_guest_sp;', 1))
    print(f"c: {len(glob.glob(os.path.join(cdir, '*.c')))} files, stack pointer accesses made thread-local: {n}")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--jobs", type=int, default=os.cpu_count())
    ap.add_argument("--from", dest="start", choices=STAGES, default="bc")
    ap.add_argument("--until", choices=STAGES, default=STAGES[-1])
    args = ap.parse_args()
    os.makedirs(OUT, exist_ok=True)
    todo = STAGES[STAGES.index(args.start):STAGES.index(args.until) + 1]
    bcs = None
    for st in todo:
        if st == "bc":
            bcs = stage_bc(args.jobs)
        elif st == "link":
            stage_link(bcs or sorted(glob.glob(os.path.join(OUT, "bc", "*.bc"))))
        elif st == "bind":
            stage_bind()
        elif st == "wasm":
            stage_wasm()
        elif st == "ld":
            stage_ld()
        elif st == "c":
            stage_c()


if __name__ == "__main__":
    main()
