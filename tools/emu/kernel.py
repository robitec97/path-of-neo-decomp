"""Kernel imports: linker symbols for reconstructed code and stub data for the harness.

Reconstructed code declares kernel functions as dllimport, so the compiler
references `__imp__Name@N` (stdcall), `__imp_@Name@N` (fastcall),
`__imp__Name` (cdecl / data). Each binds to the function's slot in the
original kernel thunk table. When the emulator reaches the slot's ordinal
value (0x80000000 | ordinal) the harness stubs the call using the stack size
and convention recorded here.
"""
import os
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))

from xbe import Xbe  # noqa: E402


def load(root=ROOT):
    """Returns (symbols {name: slot address}, stub_bytes {target: n}, signatures {target: sig})."""
    names = {}
    for line in open(os.path.join(root, "config", "xboxkrnl_exports.tsv")):
        if line[:1].isdigit():
            o, n = line.rstrip("\n").split("\t")
            names[int(o)] = n
    sigs = {}
    for line in open(os.path.join(root, "config", "kernel_signatures.tsv")):
        if line.startswith(("#", "name")) or not line.strip():
            continue
        name, kind, nbytes, proto = line.rstrip("\n").split("\t")
        params = [p for p in proto[proto.index("(") + 1:proto.rindex(")")].split(",") if p.strip()] \
            if "(" in proto else []
        sigs[name] = (kind, int(nbytes), 4 * len(params))

    xbe = Xbe(open(os.path.join(root, "extracted", "disc", "default.xbe"), "rb").read())
    symbols, stub_bytes, signatures = {}, {}, {}
    for slot, ordinal in xbe.kernel_imports():
        name = names[ordinal]
        if name not in sigs:
            raise KeyError(f"kernel import {name} (ordinal {ordinal}) missing from config/kernel_signatures.tsv")
        kind, n, all_bytes = sigs[name]
        target = 0x80000000 | ordinal
        if kind == "stdcall":
            symbols[f"__imp__{name}@{n}"] = slot
        elif kind == "fastcall":
            symbols[f"__imp_@{name}@{all_bytes}"] = slot   # decoration counts register arguments too
        else:
            symbols[f"__imp__{name}"] = slot
        if kind != "data":
            stub_bytes[target] = n if kind != "cdecl" else 0
            signatures[target] = dict(conv=kind, ret="int", stack_args=n // 4)
    return symbols, stub_bytes, signatures
