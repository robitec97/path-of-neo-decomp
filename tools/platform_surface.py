#!/usr/bin/env python3
"""What a PC build must supply in place of the Xbox: the platform surface.

  platform_surface.py [--out analysis/port/platform_surface.json] [--paths]

Two questions, answered from build/obj and the original image:

1. Direct surface: every original address the rebuilt objects bind to (the
   symbols link_xbe.py resolves to the original image), grouped by where it
   lives: an XDK library section (D3D, XGRPH, DSOUND, XPP), library code in
   .text (XAPI, Havok, CRI Sofdec, CRT, ...), the kernel thunk table, original
   game code, or data.

2. Retained original code: the original code a hybrid PC build would still
   run (library .text the rebuilt code calls, the compiler-generated and
   too-short game functions, library functions that original data points at),
   closed over its direct calls, jumps and function-pointer operands. The
   closure stops at rebuilt game functions (they are our code) and at XDK
   library sections and kernel imports: those are the boundary the PC
   platform layer must implement even though no rebuilt code calls them
   directly. Indirect calls in retained code are counted, not followed.

Library .text ranges are approximate (named functions and their neighbours);
see LIB_RANGES.
"""
import argparse
import bisect
import collections
import glob
import json
import os
import struct
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import link_xbe  # noqa: E402
from emu import config, kernel  # noqa: E402
from emu.coff import REL_ABSOLUTE  # noqa: E402

GAME_TEXT = link_xbe.GAME_TEXT
# Library code inside .text, by address (approximate boundaries; see the module doc).
LIB_RANGES = [
    (0x0017BBAD, 0x00182000, "xapi"),       # XAPI, kernel wrappers, CRT startup (_cinit, _rtinit)
    (0x00182000, 0x001BF700, "havok"),      # Havok (a few CRT routines linked in between)
    # CRI Sofdec/ADX (criMw*, MWSFD, SFD, MPV, SFX, CFT/DCT); its last function 0x001F8840
    # ends at 0x001F9113 (docs/findings/havok3_scope.md, block_204500_scope.md "Addition")
    (0x001BF700, 0x001F9114, "cri"),
    (0x001F9114, 0x002045C0, "crt"),        # LIBCMT / LIBCPMT (std::_Xran 0x001F9114)
    # zlib inflate at 0x002045CF, CRT/XAPI tail, Havok 0x00206430-0x0020F7FF
    # (docs/findings/block_204500_scope.md)
    (0x002045C0, 0x002103B0, "zlib+?"),
    (0x002103B0, 0x00211E30, "cri"),        # CRI ADX/Sofdec helpers (0x002103B0-0x00211DF0)
    (0x00211E30, 0x0021BD00, "zlib+?"),     # lower-casing, CRT time(), exception-unwind funclets
]
XDK_SECTIONS = ("D3D", "XGRPH", "DSOUND", "PSFD_I", "PSFD_B", "PSFD_P", "PSFD00", "XPP", "DOLBY")


def lib_range(a):
    for lo, hi, name in LIB_RANGES:
        if lo <= a < hi:
            return name
    return None


class Surface:
    def __init__(self):
        objs = sorted(glob.glob(os.path.join(ROOT, "build", "obj", "**", "*.obj"), recursive=True))
        if not objs:
            raise SystemExit("no objects in build/obj: run tools/build.py first")
        self.L = link_xbe.Linker(objs, [])
        self.L.game_text_refs = collections.Counter()
        self.L.plan_patches()
        self.img = self.L.img
        self.names = {}
        for row in config.rows(ROOT, "names.tsv"):
            if row and row[0].startswith("0x"):
                self.names.setdefault(int(row[0], 16), row[1])
        ksyms, _bytes, _sigs = kernel.load(ROOT)
        self.thunk_name = {slot: name for name, slot in ksyms.items()}
        thunks = sorted(self.thunk_name)
        self.thunk_range = (thunks[0], thunks[-1] + 4) if thunks else (0, 0)
        self.starts = sorted(self.img.functions)
        self.generated = {int(r[0], 16) for r in config.rows(ROOT, "generated_functions.tsv") if r and r[0].startswith("0x")}

    # ---- classification --------------------------------------------------------------
    def section(self, a):
        for s in self.img.sections:
            if s["start"] <= a < s["end"]:
                return s["original_name"]
        return None

    def region(self, a):
        if self.thunk_range[0] <= a < self.thunk_range[1]:
            return "kernel"
        if GAME_TEXT[0] <= a < GAME_TEXT[1]:
            return "game.text"
        lr = lib_range(a)
        if lr:
            return "lib." + lr
        sec = self.section(a)
        if sec in XDK_SECTIONS:
            return "xdk." + sec
        return sec or "unmapped"

    def name(self, a):
        if a in self.thunk_name:
            return self.thunk_name[a]
        return self.names.get(a, f"0x{a:08X}")

    def containing(self, a):
        """Start of the original function whose body holds `a`, or None."""
        i = bisect.bisect_right(self.starts, a) - 1
        for j in (i, i - 1, i - 2):
            if j < 0:
                continue
            f = self.starts[j]
            try:
                if any(s <= a < e for s, e in self.img.body(f)):
                    return f
            except KeyError:
                pass
        return None

    def is_rebuilt(self, f):
        """Calls into this original game function land in rebuilt code."""
        return f in self.L.patched

    # ---- 1. direct surface -------------------------------------------------------------
    def direct(self):
        refs = collections.defaultdict(collections.Counter)    # region -> address -> count
        symname = {}
        for path, o in self.L.objs.items():
            idx = 1
            while True:
                try:
                    sec = o.section(idx)
                except Exception:
                    break
                if sec is None:
                    break
                if sec.loadable:
                    for _off, si, typ in sec.relocs:
                        if typ == REL_ABSOLUTE:
                            continue
                        try:
                            d = self.L.resolve(path, idx, si)
                        except link_xbe.LinkError:
                            continue
                        if d[0] != "addr":
                            continue
                        a = d[1]
                        refs[self.region(a)][a] += 1
                        symname.setdefault(a, o.symbols[si].name)
                idx += 1
        return refs, symname

    # ---- 2. retained original code ---------------------------------------------------------
    def edges(self, f):
        """(direct targets, kernel slots, indirect call count) of original function f."""
        from capstone import CS_ARCH_X86, CS_MODE_32, Cs
        from capstone.x86 import X86_OP_IMM, X86_OP_MEM
        md = Cs(CS_ARCH_X86, CS_MODE_32)
        md.detail = True
        body = self.img.body(f)
        targets, slots, indirect = set(), set(), 0
        for s, e in body:
            for ins in md.disasm(self.img.data[s - self.img.base:e - self.img.base], s):
                group_call = ins.mnemonic == "call"
                group_jmp = ins.mnemonic.startswith("j")
                for op in ins.operands:
                    if op.type == X86_OP_IMM:
                        t = op.imm & 0xFFFFFFFF
                        if (group_call or group_jmp) and any(bs <= t < be for bs, be in body):
                            continue
                        if group_call or group_jmp or t in self.img.functions:
                            targets.add(t)
                    elif op.type == X86_OP_MEM:
                        disp = op.mem.disp & 0xFFFFFFFF
                        if op.mem.base == 0 and op.mem.index == 0 and disp in self.thunk_name:
                            slots.add(disp)
                        elif group_call or (group_jmp and ins.mnemonic == "jmp"):
                            if op.mem.index == 0 or op.mem.base != 0:
                                indirect += 1   # call [reg+x] / jmp [reg+x]: vtables, function pointers
                if (group_call or ins.mnemonic == "jmp") and ins.operands and ins.operands[0].type == 1:
                    indirect += 1               # call reg
        return targets, slots, indirect

    def data_function_pointers(self):
        """Dwords in .rdata/.data equal to a library/XDK function start: {target: [data addresses]}."""
        out = collections.defaultdict(list)
        lib_starts = {a for a in self.img.functions if not (GAME_TEXT[0] <= a < GAME_TEXT[1])}
        for s in self.img.sections:
            if s["original_name"] not in (".rdata", ".data"):
                continue
            lo = s["start"] - self.img.base
            raw = self.img.data[lo:lo + (s["end"] - s["start"])]
            for off in range(0, len(raw) - 3, 4):
                v = struct.unpack_from("<I", raw, off)[0]
                if v in lib_starts:
                    out[v].append(s["start"] + off)
        return out

    def closure(self, direct_refs, redirect=()):
        """`redirect`: regions the PC build replaces wholesale (e.g. lib.xapi): calls into
        them are boundary, their code is not followed."""
        roots = {}   # function -> why
        for region, c in direct_refs.items():
            if region.startswith(("lib.", "game.text")) and region not in redirect:
                for a in c:
                    f = self.containing(a) or a
                    if region == "game.text" and self.is_rebuilt(f):
                        continue
                    roots.setdefault(f, "called by rebuilt code")
        for a, why in self.L.unpatched.items():
            if a not in self.L.custom:
                roots.setdefault(a, "game function kept original: " + why)
        for a in self.generated:
            roots.setdefault(a, "compiler-generated (original bytes)")
        datap = self.data_function_pointers()
        boundary_via_data = {}
        for t, where in datap.items():
            reg = self.region(t)
            if reg.startswith("lib.") and reg not in redirect:
                roots.setdefault(t, f"pointed at by data 0x{where[0]:08X}")
            elif reg.startswith("xdk."):
                boundary_via_data[t] = where

        seen, parent = set(), {}
        boundary = collections.defaultdict(set)     # xdk function / kernel name -> retained callers
        indirect = collections.Counter()
        todo = list(roots)
        while todo:
            f = todo.pop()
            if f in seen:
                continue
            seen.add(f)
            try:
                targets, slots, ind = self.edges(f)
            except KeyError:
                continue                            # no known body (data, mid-function entry)
            indirect[f] = ind
            for s in slots:
                boundary["kernel:" + self.thunk_name[s]].add(f)
            for t in targets:
                reg = self.region(t)
                if reg.startswith("xdk.") or reg in redirect:
                    g = self.containing(t) or t
                    boundary[reg + ":" + self.name(g)].add(f)
                elif reg in ("game.text",) or reg.startswith("lib."):
                    g = self.containing(t)
                    if g is None or g in seen:
                        continue
                    if reg == "game.text" and self.is_rebuilt(g):
                        continue
                    parent.setdefault(g, f)
                    todo.append(g)
        return roots, seen, parent, boundary, boundary_via_data, indirect

    def path(self, f, parent, roots):
        out = [f]
        while out[-1] in parent and out[-1] not in roots and len(out) < 12:
            out.append(parent[out[-1]])
        return " <- ".join(self.name(a) for a in out)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", default=os.path.join(ROOT, "analysis", "port", "platform_surface.json"))
    ap.add_argument("--paths", action="store_true", help="print a call path from a root to each boundary function")
    ap.add_argument("--redirect", default="", help="comma-separated regions the PC build replaces wholesale "
                    "(e.g. lib.xapi,lib.cri): calls into them count as boundary and their code is not followed")
    args = ap.parse_args()

    S = Surface()
    refs, symname = S.direct()
    print("== Direct surface: original addresses the rebuilt code binds to")
    print(f"{'region':16} {'targets':>8} {'refs':>7}")
    for region in sorted(refs):
        c = refs[region]
        print(f"{region:16} {len(c):8} {sum(c.values()):7}")

    redirect = tuple(r for r in args.redirect.split(",") if r)
    roots, seen, parent, boundary, via_data, indirect = S.closure(refs, redirect)
    size = collections.Counter()
    count = collections.Counter()
    for f in seen:
        try:
            n = sum(e - s for s, e in S.img.body(f))
        except KeyError:
            n = 0
        size[S.region(f)] += n
        count[S.region(f)] += 1
    print("\n== Retained original code (closure from %d roots)" % len(roots))
    print(f"{'region':16} {'functions':>9} {'bytes':>8}")
    for region in sorted(count):
        print(f"{region:16} {count[region]:9} {size[region]:8}")
    print(f"indirect call/jmp sites in retained code (not followed): {sum(indirect.values())}")

    direct_xdk = {f"{r}:{S.name(S.containing(a) or a)}" for r, c in refs.items()
                  if r.startswith("xdk.") or r in redirect for a in c}
    direct_kernel = {"kernel:" + S.name(a) for a in refs.get("kernel", {})}
    extra = {k: v for k, v in boundary.items() if k not in direct_xdk | direct_kernel}
    print(f"\n== Boundary reached only through retained code ({len(extra)}; "
          f"{len(boundary)} reached in all, rebuilt code calls {len(direct_xdk)} XDK + {len(direct_kernel)} kernel directly)")
    for k in sorted(extra):
        callers = sorted(extra[k])
        line = f"  {k}  <- {len(callers)} retained: {', '.join(S.name(c) for c in callers[:3])}"
        print(line + (" ..." if len(callers) > 3 else ""))
        if args.paths:
            print("      path:", S.path(callers[0], parent, roots))
    print(f"\nXDK functions pointed at by .rdata/.data (library-internal tables, mostly): {len(via_data)}")

    out = {
        "direct": {r: [[f"0x{a:08X}", symname.get(a, ""), S.name(a), n] for a, n in c.most_common()]
                   for r, c in refs.items()},
        "retained": {r: sorted(f"0x{f:08X} {S.name(f)}" for f in seen if S.region(f) == r) for r in count},
        "roots": {f"0x{f:08X}": why for f, why in sorted(roots.items())},
        "boundary": {k: sorted(f"0x{c:08X}" for c in v) for k, v in sorted(boundary.items())},
        "xdk_pointed_by_data": {f"0x{t:08X} {S.name(t)}": [f"0x{w:08X}" for w in where[:8]]
                                for t, where in sorted(via_data.items())},
        "indirect_sites": sum(indirect.values()),
        "redirect": list(redirect),
    }
    os.makedirs(os.path.dirname(args.out), exist_ok=True)
    with open(args.out, "w") as f:
        json.dump(out, f, indent=1)
    print(f"\nwrote {os.path.relpath(args.out, ROOT)}")


if __name__ == "__main__":
    main()
