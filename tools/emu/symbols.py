"""Global map: linker symbol name -> original address.

Sources
  * PON_FUNC / PON_DATA definitions in every compiled object (section names)
  * PON_REF references in every compiled object
  * primary vftables, type descriptors and object locators from RTTI
  * config/symbols.tsv for library symbols (CRT helpers, XDK, ...)
"""
import json
import os

from . import kernel
from .coff import CoffObject


class SymbolConflict(Exception):
    pass


class SymbolMap:
    def __init__(self, objects, root):
        self.addr, self.origin = {}, {}
        self.objects = {}
        for path in objects:
            obj = CoffObject(path)
            self.objects[path] = obj
            rel = os.path.relpath(path, root)
            for name, a in obj.pon_definitions().items():
                self._add(name, a, f"{rel} (definition)")
            for name, a in obj.pon_references().items():
                self._add(name, a, f"{rel} (PON_REF)")

        rtti = json.load(open(os.path.join(root, "analysis", "structures", "rtti.json")))
        for c in rtti["classes"]:
            core = c["mangled"][4:]                     # ".?AVFoo@@" -> "Foo@@"
            self._add("??_R0" + c["mangled"][1:] + "@8", int(c["type_descriptor"], 16), "rtti")
            for v in c["vftables"]:
                if v["this_offset"] == 0:
                    self._add(f"??_7{core}6B@", int(v["address"], 16), "rtti")
                    self._add(f"??_R4{core}6B@", int(v["col"], 16), "rtti")

        for name, slot in kernel.load(root)[0].items():
            self._add(name, slot, "kernel import")

        from . import config
        for row in config.rows(root, "symbols.tsv"):
            self._add(row[0], int(row[1], 16), "config/symbols.tsv")
        # Compiler-generated functions with a known original address (deleting
        # destructors, ...) are reconstructed functions like PON_FUNCs: calls and
        # jumps to them go to the original (e.g. an adjustor thunk's `jmp ??_G...`
        # is a call there, as in the original); the one under test is bound to its
        # loaded copy (coff.load). A name already mapped keeps its mapping.
        for row in config.rows(root, "generated_functions.tsv"):
            if row[1] not in self.addr:
                self._add(row[1], int(row[0], 16), "config/generated_functions.tsv")

    def _add(self, name, addr, origin):
        if name in self.addr and self.addr[name] != addr:
            raise SymbolConflict(f"{name}: 0x{self.addr[name]:08X} ({self.origin[name]}) "
                                 f"vs 0x{addr:08X} ({origin})")
        self.addr[name] = addr
        self.origin.setdefault(name, origin)

    def resolve(self, name):
        return self.addr.get(name)

    def functions(self):
        """{original address: (object path, section, symbol)} for every PON_FUNC."""
        out = {}
        for path, obj in self.objects.items():
            for a, (sec, sym) in obj.function_sections().items():
                if a in out:
                    raise SymbolConflict(f"0x{a:08X} defined in {out[a][0]} and {path}")
                out[a] = (path, sec, sym)
        return out
