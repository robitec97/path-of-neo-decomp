#!/usr/bin/env python3
"""Link the reconstructed game code into the original XBE (a hybrid executable).

  link_xbe.py [--out build/default.xbe] [--keep-original SPEC ...]

Every object in build/obj is linked as one program into a new XBE section
(PONCODE, page-aligned after the last original section). Each reconstructed
function's original entry gets a `jmp` to its rebuilt body, so vtables,
callbacks and other pointers in the original data reach the new code
unchanged. The original image supplies everything that was never rebuilt:
the libraries (XAPI, CRT, D3D8, DSOUND, XGRAPHICS, XPP, Havok), the
compiler-generated functions in config/generated_functions, and all data
(PON_DATA and PON_REF symbols stay at their original addresses).

Binding rules
  * A reference to a reconstructed function goes straight to its rebuilt body,
    by name or through an address that is a reconstructed function's entry.
  * Functions with a /GL register convention (config/custom_conventions) are
    never patched: the rebuilt body uses a normal convention, so only rebuilt
    callers may reach it; original callers (if any still run) keep the original.
  * Functions shorter than a `jmp rel32` (5 bytes) keep their original body.
  * --keep-original SPEC (an address, a range 0xA-0xB, or a source path such as
    src/unknown/SX3Heap.cpp) leaves those functions unpatched and binds rebuilt
    callers to the original too (for bisecting a crash).

The header's RSA signature is not (cannot be) renewed; the section digests are.
Writes OUT and OUT.map (original -> rebuilt address of every function).
"""
import argparse
import collections
import hashlib
import os
import struct
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import build  # noqa: E402
from emu import config  # noqa: E402
from emu.coff import (REL_ABSOLUTE, REL_DIR32, REL_REL32, SCN_CNT_UNINITIALIZED_DATA,  # noqa: E402
                      CoffObject)
from emu.image import Image  # noqa: E402
from emu.symbols import SymbolMap  # noqa: E402

GAME_TEXT = (0x00011000, 0x0017BBAD)
JMP_LEN = 5
SECTION_NAME = b"PONCODE\0"
# XBE section flags
WRITABLE, PRELOAD, EXECUTABLE = 0x1, 0x2, 0x4
# Free bytes in the XBE header (after the logo bitmap, before the PE header copy at
# 0x10BA0); the section names and shared-page counters move there to make room for
# one more section header.
HEADER_FREE = (0x10A7C, 0x10BA0)


class LinkError(Exception):
    pass


def section_align(sec):
    n = (sec.flags >> 20) & 0xF
    return max(16, 1 << (n - 1)) if n else 16


class Linker:
    def __init__(self, objects, keep_specs):
        self.sm = SymbolMap(objects, ROOT)
        self.objs = self.sm.objects
        self.img = Image(ROOT)
        # PON_FUNC definitions: original address -> (object, section, name)
        self.funcs = {}
        for path, o in self.objs.items():
            for a, (sec, name) in o.function_sections().items():
                self.funcs[a] = (path, sec, name)
        self.func_by_name = {name: a for a, (_p, _s, name) in self.funcs.items()}
        # Other public definitions (inline functions, COMDAT constants): first one wins.
        self.defs = {}
        for path, o in self.objs.items():
            for name, s in o.public_symbols():
                if o.section(s.section).pon_address() is None:
                    self.defs.setdefault(name, (path, s))
        self.custom = {int(r[0], 16) for r in config.rows(ROOT, "custom_conventions.tsv")}
        self.keep = self._keep(keep_specs)

    def _keep(self, specs):
        out = set()
        for spec in specs:
            if spec.startswith("0x") and "-" in spec:
                lo, hi = (int(x, 16) for x in spec.split("-"))
                out |= {a for a in self.funcs if lo <= a <= hi}
            elif spec.startswith("0x"):
                if int(spec, 16) not in self.funcs:
                    raise LinkError(f"--keep-original {spec}: no reconstructed function there")
                out.add(int(spec, 16))
            else:
                src = os.path.abspath(spec)
                rel = os.path.splitext(os.path.relpath(src, os.path.join(ROOT, "src")))[0] + ".obj"
                obj = os.path.join(ROOT, "build", "obj", rel)
                hits = {a for a, (p, _s, _n) in self.funcs.items() if p == obj}
                if not hits:
                    raise LinkError(f"--keep-original {spec}: no functions from that file")
                out |= hits
        return out

    # ---- which entries get a jmp, which addresses callers use ------------------
    def entry_length(self, a):
        for s, e in self.img.body(a):
            if s == a:
                return e - s
        return 0

    def plan_patches(self):
        self.patched, self.unpatched = set(), {}
        for a in sorted(self.funcs):
            if a in self.keep:
                self.unpatched[a] = "kept original (--keep-original)"
            elif a in self.custom:
                self.unpatched[a] = "custom /GL convention (rebuilt callers bind to the rebuilt body)"
            elif self.entry_length(a) < JMP_LEN:
                self.unpatched[a] = f"{self.entry_length(a)} bytes, too short for a jmp (original body runs)"
            else:
                self.patched.add(a)

    def uses_rebuilt(self, a):
        """Do rebuilt callers of reconstructed function `a` call its rebuilt body?"""
        return a not in self.keep or a in self.custom

    # ---- layout ----------------------------------------------------------------
    def layout(self, base):
        """GC from every PON_FUNC section; lay out code, then constants, then data."""
        needed, todo = set(), [(p, s.index) for p, s, _n in self.funcs.values()]
        while todo:
            p, idx = todo.pop()
            if (p, idx) in needed or not self.objs[p].section(idx).loadable:
                continue
            needed.add((p, idx))
            for _off, si, typ in self.objs[p].section(idx).relocs:
                if typ == REL_ABSOLUTE:
                    continue
                dest = self.resolve(p, idx, si)
                if dest[0] == "section":
                    todo.append(dest[1:3])
        pon_order = {(p, s.index): a for a, (p, s, _n) in self.funcs.items()}

        def rank(key):
            sec = self.objs[key[0]].section(key[1])
            kind = 0 if sec.is_code else 2 if sec.flags & SCN_CNT_UNINITIALIZED_DATA else 1
            return (kind, 0 if key in pon_order else 1, pon_order.get(key, 0), key)

        self.place, cursor = {}, base
        for key in sorted(needed, key=rank):
            sec = self.objs[key[0]].section(key[1])
            al = section_align(sec)
            cursor = (cursor + al - 1) // al * al
            self.place[key] = cursor
            cursor += sec.size
        self.end = cursor
        self.new_addr = {a: self.place[(p, s.index)] for a, (p, s, _n) in self.funcs.items()}

    # ---- symbol resolution -------------------------------------------------------
    def resolve(self, path, from_idx, symidx):
        """("section", path, index, offset) for new code/data, or ("addr", address)."""
        o = self.objs[path]
        sym = o.symbols[symidx]
        t = o.target(sym)
        name = sym.name
        if t.is_defined:
            sec = o.section(t.section)
            pon = sec.pon_address()
            if pon is not None and not sec.is_code:
                return ("addr", pon + t.value)                     # PON_DATA: original global
            if pon is not None:
                if t.section == from_idx:
                    return ("section", path, t.section, t.value)   # inside the function itself
                return self.bind_function(pon, path, t.section, t.value)
            if sym.storage not in (2, 105):
                return ("section", path, t.section, t.value)       # static / section symbol
        elif t.section == -1:
            return ("addr", t.value)
        if name in self.func_by_name:
            a = self.func_by_name[name]
            p, s, _n = self.funcs[a]
            return self.bind_function(a, p, s.index, 0)
        a = self.sm.resolve(name)
        if a is not None:
            return self.bind_address(a)
        if name in self.defs:
            p, s = self.defs[name]
            return ("section", p, s.section, s.value)
        if t.is_defined:
            return ("section", path, t.section, t.value)
        raise LinkError(f"unresolved symbol {name} (referenced from {os.path.relpath(path, ROOT)})")

    def bind_function(self, a, path, idx, value):
        if self.uses_rebuilt(a):
            return ("section", path, idx, value)
        return ("addr", a + value)

    def bind_address(self, a):
        if a in self.funcs:
            p, s, _n = self.funcs[a]
            return self.bind_function(a, p, s.index, 0)
        if GAME_TEXT[0] <= a < GAME_TEXT[1]:
            self.game_text_refs[a] += 1
        return ("addr", a)

    def address_of(self, dest):
        if dest[0] == "addr":
            return dest[1]
        _k, p, idx, off = dest
        return self.place[(p, idx)] + off

    # ---- output ----------------------------------------------------------------
    def link(self, base):
        self.game_text_refs = collections.Counter()
        self.plan_patches()
        self.layout(base)
        blob = bytearray(self.end - base)
        for (p, idx), at in self.place.items():
            sec = self.objs[p].section(idx)
            if sec.data is not None:
                blob[at - base:at - base + len(sec.data)] = sec.data
        for (p, idx), at in self.place.items():
            sec = self.objs[p].section(idx)
            for off, si, typ in sec.relocs:
                if typ == REL_ABSOLUTE:
                    continue
                target = self.address_of(self.resolve(p, idx, si))
                where = at + off
                cur = struct.unpack_from("<I", blob, where - base)[0]
                if typ == REL_DIR32:
                    val = cur + target
                elif typ == REL_REL32:
                    val = cur + target - (where + 4)
                else:
                    raise LinkError(f"relocation type 0x{typ:X} in {sec.name} of {p}")
                struct.pack_into("<I", blob, where - base, val & 0xFFFFFFFF)
        return bytes(blob)


def xbe_sections(x):
    base, nsec, sh = struct.unpack_from("<I", x, 0x104)[0], *struct.unpack_from("<II", x, 0x11C)
    out = []
    for i in range(nsec):
        o = sh - base + i * 0x38
        fl, va, vs, raw, rs, na, nrc, hp, tp = struct.unpack_from("<9I", x, o)
        out.append(dict(off=o, flags=fl, va=va, vsize=vs, raw=raw, rsize=rs, name=na, nrc=nrc, head=hp, tail=tp))
    return base, out


def digest(data):
    return hashlib.sha1(struct.pack("<I", len(data)) + data).digest()


def build_xbe(orig, linker):
    x = bytearray(orig)
    base, secs = xbe_sections(x)
    last_end = max(s["va"] + s["vsize"] for s in secs)
    new_va = (last_end + 0xFFF) & ~0xFFF
    blob = linker.link(new_va)

    # Patch the entries: jmp rel32 to the rebuilt body.
    text = next(s for s in secs if s["va"] == GAME_TEXT[0])
    entries = sorted(linker.funcs)
    for i, a in enumerate(entries):
        if a not in linker.patched:
            continue
        if i + 1 < len(entries) and a + JMP_LEN > entries[i + 1]:
            raise LinkError(f"jmp at 0x{a:08X} would overwrite the next function")
        o = text["raw"] + a - text["va"]
        struct.pack_into("<Bi", x, o, 0xE9, linker.new_addr[a] - (a + JMP_LEN))

    # Header: move section names and shared-page counters into the free tail, then
    # append the new section header where they were.
    # The counters and names sit between the section headers and the library versions.
    sh_end = secs[0]["off"] + len(secs) * 0x38
    old_lo, old_hi = sh_end, struct.unpack_from("<I", x, 0x164)[0] - base
    free_lo, free_hi = HEADER_FREE[0] - base, HEADER_FREE[1] - base
    if any(x[free_lo:free_hi]):
        raise LinkError("the header's free area is not empty")
    counters = sorted({s["head"] for s in secs} | {s["tail"] for s in secs})
    if not all(old_lo <= v - base < old_hi for s in secs for v in (s["head"], s["tail"], s["name"])):
        raise LinkError("section names or counters lie outside the area being moved")
    names = [bytes(x[s["name"] - base:x.index(b"\0", s["name"] - base) + 1]) for s in secs] + [SECTION_NAME]
    cursor = free_lo
    new_counter = {}
    for c in counters:
        new_counter[c] = base + cursor
        cursor += 2
    head_new, tail_new = base + cursor, base + cursor + 2
    cursor += 4
    name_at = []
    for n in names:
        name_at.append(base + cursor)
        x[cursor:cursor + len(n)] = n
        cursor += len(n)
    if cursor > free_hi:
        raise LinkError("section names and counters do not fit in the header's free area")
    if sh_end + 0x38 > old_hi:
        raise LinkError("no room for another section header")
    x[old_lo:old_hi] = b"\0" * (old_hi - old_lo)
    for i, s in enumerate(secs):
        struct.pack_into("<I", x, s["off"] + 0x14, name_at[i])
        struct.pack_into("<I", x, s["off"] + 0x1C, new_counter[s["head"]])
        struct.pack_into("<I", x, s["off"] + 0x20, new_counter[s["tail"]])

    raw = (len(x) + 0xFFF) & ~0xFFF
    x += b"\0" * (raw - len(x)) + blob
    struct.pack_into("<9I", x, sh_end, WRITABLE | PRELOAD | EXECUTABLE, new_va, len(blob), raw, len(blob),
                     name_at[-1], 0, head_new, tail_new)
    x[sh_end + 0x24:sh_end + 0x38] = digest(blob)
    x[text["off"] + 0x24:text["off"] + 0x38] = digest(bytes(x[text["raw"]:text["raw"] + text["rsize"]]))
    struct.pack_into("<I", x, 0x11C, len(secs) + 1)
    struct.pack_into("<I", x, 0x10C, new_va + len(blob) - base)

    # Every other section must still carry its digest.
    _b, check = xbe_sections(x)
    for s in check:
        d = bytes(x[s["off"] + 0x24:s["off"] + 0x38])
        if digest(bytes(x[s["raw"]:s["raw"] + s["rsize"]])) != d:
            raise LinkError(f"digest mismatch in section at 0x{s['va']:08X}")
    return bytes(x), new_va, blob


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "default.xbe"))
    ap.add_argument("--xbe", default=os.path.join(ROOT, "extracted", "disc", "default.xbe"))
    ap.add_argument("--keep-original", nargs="*", default=[])
    ap.add_argument("--no-build", action="store_true", help="link build/obj as it is")
    args = ap.parse_args()

    # Objects of the current sources only (build/obj can hold objects of renamed files).
    if args.no_build:
        objects = [build.obj_path(s) for s in build.sources()]
    else:
        objects, failed = build.build(quiet=True)
        if failed:
            raise SystemExit(f"build failed: {failed}")
    linker = Linker(objects, args.keep_original)
    out, new_va, blob = build_xbe(open(args.xbe, "rb").read(), linker)
    os.makedirs(os.path.dirname(os.path.abspath(args.out)), exist_ok=True)
    with open(args.out, "wb") as f:
        f.write(out)

    with open(args.out + ".map", "w") as m:
        m.write("# original\trebuilt\tstatus\tsymbol\tobject\n")
        for a in sorted(linker.funcs):
            p, _s, name = linker.funcs[a]
            st = "jmp" if a in linker.patched else linker.unpatched[a]
            m.write(f"0x{a:08X}\t0x{linker.new_addr[a]:08X}\t{st}\t{name}\t{os.path.relpath(p, ROOT)}\n")
    reasons = collections.Counter(r.split(" (")[0].split(",")[0] if "bytes" not in r else "too short"
                                  for r in linker.unpatched.values())
    print(f"{args.out}: {len(out):,} bytes, sha256 {hashlib.sha256(out).hexdigest()}")
    print(f"PONCODE at 0x{new_va:08X}-0x{new_va + len(blob):08X} ({len(blob):,} bytes), "
          f"{len(linker.place)} object sections")
    print(f"{len(linker.funcs)} reconstructed functions: {len(linker.patched)} entries patched; "
          f"not patched: {dict(reasons)}")
    if linker.game_text_refs:
        print(f"rebuilt code still references {len(linker.game_text_refs)} original game addresses "
              f"that are not reconstructed functions (compiler-generated helpers etc.)")


if __name__ == "__main__":
    main()
