#!/usr/bin/env python3
"""Recover MSVC (x86) RTTI from the XBE: classes, base classes and vftables.

Works on the flat PE wrapper (file offset = VA - image base), so every
address is an original Xbox address.

  rtti.py extracted/pe/default.pe.exe analysis/binary/pe_wrapper.json --out analysis/structures/rtti.json

Layout used (MSVC 7.x, 32-bit):
  TypeDescriptor            { pVFTable, spare, char name[] }            name = ".?AV..."
  CompleteObjectLocator     { 0, offset, cdOffset, pTypeDescriptor, pClassHierarchyDescriptor }
  ClassHierarchyDescriptor  { 0, attributes, numBaseClasses, pBaseClassArray }
  BaseClassDescriptor       { pTypeDescriptor, numContainedBases, mdisp, pdisp, vdisp, attributes }
  vftable[-1] = &CompleteObjectLocator
"""
import argparse
import json
import os
import re
import struct


class Image:
    def __init__(self, data, manifest):
        self.data = data
        self.base = int(manifest["image_base"], 16)
        self.sections = [(int(s["va"], 16), int(s["va"], 16) + int(s["vsize"], 16), s)
                         for s in manifest["sections"]]
        self.code = [(a, b) for a, b, s in self.sections if s["kind"] == "code"]

    def u32(self, va):
        return struct.unpack_from("<I", self.data, va - self.base)[0]

    def mapped(self, va):
        return self.base <= va < self.base + len(self.data)

    def is_code(self, va):
        return any(a <= va < b for a, b in self.code)

    def cstr(self, va):
        o = va - self.base
        return self.data[o:self.data.index(b"\0", o)].decode("latin-1")


BASIC = {"C": "signed char", "D": "char", "E": "unsigned char", "F": "short", "G": "unsigned short",
         "H": "int", "I": "unsigned int", "J": "long", "K": "unsigned long", "M": "float", "N": "double",
         "_N": "bool", "X": "void", "_J": "__int64", "_K": "unsigned __int64"}


def demangle_type(name):
    """Best-effort demangle of '.?AV...' type names (classes, nesting, simple templates)."""
    if not name.startswith(".?A"):
        return name
    s = name[4:]
    try:
        out, rest = _qualified(s)
        return out if rest in ("", "@") else name
    except (IndexError, ValueError):
        return name


def _qualified(s):
    parts = []
    while not s.startswith("@"):
        part, s = _name_fragment(s)
        parts.append(part)
    return "::".join(reversed(parts)), s[1:]


def _name_fragment(s):
    if s.startswith("?$"):
        end = s.index("@", 2)
        base, s = s[2:end], s[end + 1:]
        args = []
        while not s.startswith("@"):
            arg, s = _template_arg(s)
            args.append(arg)
        return f"{base}<{','.join(args)}>", s[1:]
    end = s.index("@")
    return s[:end], s[end + 1:]


def _template_arg(s):
    if s[0] in "VU":
        return _qualified(s[1:])
    if s.startswith("_") and s[:2] in BASIC:
        return BASIC[s[:2]], s[2:]
    if s[0] in BASIC:
        return BASIC[s[0]], s[1:]
    if s[0] == "$" and s[1] == "0":  # integer constant
        m = re.match(r"\$0([0-9]|[A-P]+@)", s)
        tok = m.group(1)
        val = int(tok) + 1 if tok.isdigit() else int("".join("%x" % ("ABCDEFGHIJKLMNOP".index(c)) for c in tok[:-1]), 16)
        return str(val), s[m.end():]
    if s[0] == "P" and s[1] == "A":  # pointer
        inner, rest = _template_arg(s[2:])
        return inner + "*", rest
    raise ValueError(s)


def recover(img):
    data = img.data
    # 1. Type descriptors: every ".?AV"/".?AU" string, TD = string - 8.
    tds = {}
    for m in re.finditer(rb"\.\?A[VU][\x21-\x7e]+?@@\x00", data):
        td = img.base + m.start() - 8
        tds[td] = m.group(0)[:-1].decode("latin-1")

    # 2. Scan every aligned dword once; index locations by the value they hold.
    refs = {}
    words = struct.unpack_from(f"<{len(data) // 4}I", data, 0)
    for i, v in enumerate(words):
        if v in tds or (img.base <= v < img.base + len(data)):
            refs.setdefault(v, []).append(img.base + 4 * i)

    # 3. Complete object locators point at a TD from offset +12 and start with 0.
    cols = {}
    for td in tds:
        for loc in refs.get(td, []):
            col = loc - 12
            if col < img.base or img.u32(col) != 0:
                continue
            chd = img.u32(col + 16)
            if not img.mapped(chd) or img.u32(chd) != 0:
                continue
            cols[col] = dict(td=td, offset=img.u32(col + 4), cd_offset=img.u32(col + 8), chd=chd)

    def bases_of(chd):
        attrs, n, arr = img.u32(chd + 4), img.u32(chd + 8), img.u32(chd + 12)
        out = []
        for i in range(n):
            bcd = img.u32(arr + 4 * i)
            out.append(dict(name=demangle_type(tds.get(img.u32(bcd), "?")),
                            contained_bases=img.u32(bcd + 4),
                            mdisp=struct.unpack("<i", struct.pack("<I", img.u32(bcd + 8)))[0],
                            pdisp=struct.unpack("<i", struct.pack("<I", img.u32(bcd + 12)))[0],
                            vdisp=img.u32(bcd + 16), attributes=img.u32(bcd + 20)))
        return attrs, out

    # 4. vftables: a dword pointing at a COL, followed by code pointers.
    classes = {}
    for col, info in sorted(cols.items()):
        name = demangle_type(tds[info["td"]])
        attrs, bases = bases_of(info["chd"])
        cls = classes.setdefault(name, dict(name=name, mangled=tds[info["td"]], type_descriptor=f"0x{info['td']:08X}",
                                            hierarchy_attributes=attrs, bases=bases[1:], vftables=[]))
        for loc in refs.get(col, []):
            vft = loc + 4
            slots = []
            while img.mapped(vft + 4 * len(slots)):
                target = img.u32(vft + 4 * len(slots))
                if not img.is_code(target):
                    break
                slots.append(target)
            cls["vftables"].append(dict(address=f"0x{vft:08X}", col=f"0x{col:08X}", this_offset=info["offset"],
                                        slots=[f"0x{s:08X}" for s in slots]))

    # Trim slots that run into the next vftable's COL pointer.
    col_ptr_locs = {int(v["address"], 16) - 4 for c in classes.values() for v in c["vftables"]}
    for c in classes.values():
        for v in c["vftables"]:
            start = int(v["address"], 16)
            for i in range(len(v["slots"])):
                if start + 4 * i in col_ptr_locs:
                    v["slots"] = v["slots"][:i]
                    break

    return dict(type_descriptors=len(tds), complete_object_locators=len(cols),
                classes=sorted(classes.values(), key=lambda c: c["name"].lower()),
                unmatched_type_descriptors=sorted(demangle_type(n) for td, n in tds.items()
                                                  if not any(c["td"] == td for c in cols.values())))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("pe")
    ap.add_argument("manifest")
    ap.add_argument("--out", required=True)
    args = ap.parse_args()
    img = Image(open(args.pe, "rb").read(), json.load(open(args.manifest)))
    res = recover(img)
    os.makedirs(os.path.dirname(os.path.abspath(args.out)), exist_ok=True)
    with open(args.out, "w") as f:
        json.dump(res, f, indent=1)
    nvft = sum(len(c["vftables"]) for c in res["classes"])
    print(f"{res['type_descriptors']} type descriptors, {res['complete_object_locators']} object locators, "
          f"{len(res['classes'])} classes with locators, {nvft} vftables, "
          f"{len(res['unmatched_type_descriptors'])} descriptors without a locator")


if __name__ == "__main__":
    main()
