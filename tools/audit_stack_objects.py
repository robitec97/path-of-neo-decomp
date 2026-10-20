#!/usr/bin/env python3
"""Find stack objects that original library code may write past (hybrid build).

  audit_stack_objects.py [--xbe build/default.xbe] [--all]

The harness stubs library calls, so a reconstructed function that declares a
library type (e.g. hkWorldCinfo) smaller than the library's real layout passes
validation; in the running game the library writes the whole object and
overwrites the caller's other locals, saved registers or return address.

For every call in the rebuilt code (PONCODE) to original non-game code whose
`this` (ECX) or a pushed argument is the address of one of the caller's stack
locals, this reports the callee's furthest write through that pointer
(a scan of the callee's own body for `[reg + offset]` stores after the pointer
is copied into a register; nested calls are not followed) and the room the
local has up to the caller's return address. Rows where the write reaches the
return address (or, with --all, every row) are printed.
"""
import argparse
import bisect
import os
import re
import struct
import sys

from capstone import CS_ARCH_X86, CS_MODE_32, Cs

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
LIB = (0x0017BBAD, 0x0027E600)      # XAPI, CRT, Havok, D3D, XGRAPHICS, DSOUND, XPP
REG32 = {"eax", "ecx", "edx", "ebx", "esi", "edi", "ebp"}


def load_xbe(path):
    x = open(path, "rb").read()
    base, (nsec, sh) = struct.unpack_from("<I", x, 0x104)[0], struct.unpack_from("<II", x, 0x11C)
    secs = []
    for i in range(nsec):
        fl, va, vs, raw, rs = struct.unpack_from("<5I", x, sh - base + i * 0x38)
        secs.append((va, vs, raw, rs))
    return x, secs


def reader(x, secs):
    def read(va, n):
        for sva, vs, raw, rs in secs:
            if sva <= va < sva + rs:
                o = raw + va - sva
                return x[o:o + min(n, sva + rs - va)]
        return b""
    return read


def callee_extent(md, read, addr, arg_reg, cache):
    """Furthest byte the callee writes through the pointer it receives in arg_reg
    ("ecx", or "stack:N" for the N-th stack argument)."""
    key = (addr, arg_reg)
    if key in cache:
        return cache[key]
    code = read(addr, 0x1000)
    regs, ext, depth = set(), 0, 0
    if arg_reg == "ecx":
        regs.add("ecx")
    stack_slot = int(arg_reg.split(":")[1]) if arg_reg.startswith("stack") else None
    for i in md.disasm(code, addr):
        m, ops = i.mnemonic, i.op_str
        if m in ("ret", "jmp") or m.startswith("int"):
            break
        if m == "push":
            depth += 4
        elif m == "pop":
            depth -= 4
            if ops in regs:
                regs.discard(ops)
        elif m == "sub" and ops.startswith("esp, 0x"):
            depth += int(ops.split(", ")[1], 16)
        dst = ops.split(", ")[0] if ", " in ops else ops
        src = ops.split(", ")[1] if ", " in ops else ""
        # pointer copies: mov reg, reg  /  mov reg, [esp + 4 + 4*N + depth]
        if m == "mov" and dst in REG32:
            if src in regs:
                regs.add(dst)
                continue
            if stack_slot is not None:
                mm = re.fullmatch(r"dword ptr \[esp \+ (0x[0-9a-f]+|\d+)\]", src)
                if mm and int(mm.group(1), 0) == depth + 4 + 4 * stack_slot:
                    regs.add(dst)
                    continue
            regs.discard(dst)
        elif dst in regs and m not in ("cmp", "test", "push"):
            regs.discard(dst)
        if m.startswith(("mov", "and", "or", "xor", "add", "sub", "inc", "dec", "fstp", "fst", "fist", "stos")):
            for mm in re.finditer(r"(byte|word|dword|qword|xmmword) ptr \[(\w+)(?: \+ (0x[0-9a-f]+|\d+))?\]", dst):
                size = {"byte": 1, "word": 2, "dword": 4, "qword": 8, "xmmword": 16}[mm.group(1)]
                if mm.group(2) in regs:
                    ext = max(ext, (int(mm.group(3), 0) if mm.group(3) else 0) + size)
    cache[key] = ext
    return ext


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--xbe", default=os.path.join(ROOT, "build", "default.xbe"))
    ap.add_argument("--all", action="store_true")
    a = ap.parse_args()
    x, secs = load_xbe(a.xbe)
    read = reader(x, secs)
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    rows = [l.rstrip("\n").split("\t") for l in open(a.xbe + ".map") if not l.startswith("#")]
    funcs = sorted((int(r[1], 16), int(r[0], 16), r[3]) for r in rows)
    starts = [f[0] for f in funcs]
    cache, found = {}, 0
    for k, (new, orig, name) in enumerate(funcs):
        end = starts[k + 1] if k + 1 < len(starts) else new + 0x4000
        depth = 0                      # bytes pushed since entry (return address at depth 0);
        ebp_depth = None               # `and esp, -16` (aligned frames) is ignored: rooms are minimums
        stack_regs = {}                # register -> offset of the local below the return address
        pushed = []                    # offsets (or None) of the words pushed for the next call
        for i in md.disasm(read(new, end - new), new):
            m, ops = i.mnemonic, i.op_str
            if m == "push":
                depth += 4
                pushed.append(stack_regs.get(ops))
            elif m == "pop":
                depth -= 4
                if pushed:
                    pushed.pop()
            elif m in ("sub", "add") and re.fullmatch(r"esp, (0x[0-9a-f]+|\d+)", ops):
                n = int(ops.split(", ")[1], 0)
                depth += n if m == "sub" else -n
                if m == "add":
                    pushed = []
            elif m == "lea":
                dst, src = ops.split(", ")
                mm = re.fullmatch(r"\[esp(?: \+ (0x[0-9a-f]+|\d+))?\]", src)
                me = re.fullmatch(r"\[ebp - (0x[0-9a-f]+|\d+)\]", src)
                if mm:
                    stack_regs[dst] = depth - (int(mm.group(1), 0) if mm.group(1) else 0)
                elif me and ebp_depth is not None:
                    stack_regs[dst] = ebp_depth + int(me.group(1), 0)
                else:
                    stack_regs.pop(dst, None)
            elif m == "mov" and ops == "ebp, esp":
                ebp_depth = depth           # [ebp + 4] is the return address
            elif m == "mov" and ", " in ops:
                dst, src = ops.split(", ", 1)
                if src in stack_regs:
                    stack_regs[dst] = stack_regs[src]
                elif dst in stack_regs:
                    stack_regs.pop(dst)
            elif m == "call":
                if ops.startswith("0x"):
                    target = int(ops, 16)
                    if LIB[0] <= target < LIB[1]:
                        cands = []
                        if "ecx" in stack_regs:
                            cands.append(("ecx", stack_regs["ecx"]))
                        for n, off in enumerate(reversed(pushed)):
                            if off is not None:
                                cands.append((f"stack:{n}", off))
                        for reg, room in cands:
                            ext = callee_extent(md, read, target, reg, cache)
                            if ext and (a.all or ext >= room):
                                found += 1
                                print(f"0x{orig:08X} {name}\n    calls 0x{target:08X} with a local in {reg}: "
                                      f"callee writes 0x{ext:X} bytes, 0x{room:X} bytes to the return address")
                pushed = []
                stack_regs.pop("eax", None)
                stack_regs.pop("ecx", None)
                stack_regs.pop("edx", None)
            elif m.startswith("ret") or m == "jmp" and not ops.startswith("0x"):
                depth, pushed, stack_regs, ebp_depth = 0, [], {}, None
            if m != "lea" and ", " in ops and ops.split(", ")[0] in stack_regs and m not in ("mov", "cmp", "test"):
                stack_regs.pop(ops.split(", ")[0])
    print(f"{found} suspicious call(s)")


if __name__ == "__main__":
    main()
