#!/usr/bin/env python3
"""Wrap an XBE in a PE32 so PE-only tools (REA, Ghidra's PE loader) can analyse it.

The PE is a "low-alignment" image (SectionAlignment == FileAlignment == 0x20),
so every file offset equals its RVA and the file is a flat memory image:

  * ImageBase = XBE base - 0x1000; the PE headers occupy that first page.
  * Section XBEHDR maps the original XBE header at the original XBE base.
  * Every XBE section keeps its original virtual address and bytes.
  * The XBE kernel thunk table is used, unmodified, as the IAT of an import
    descriptor for xboxkrnl.exe. Names come from config/xboxkrnl_exports.tsv.
  * With --exports, known function starts are exported by name. Ghidra
    creates a function at every export, including code it would otherwise
    miss because only data pointers reach it.
  * The import/export tables live in a synthetic section .pewrap appended
    after the last XBE section. It is the only memory that does not exist in
    the original image.
  * The XBE TLS directory is exposed as the PE TLS directory (same layout).

  xbe2pe.py default.xbe default.pe.exe [--manifest M.json] [--exports config/function_seeds.tsv]
"""
import argparse
import hashlib
import json
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from xbe import Xbe  # noqa: E402

ALIGN = 0x20
HEADER_PAGE = 0x1000

SCN_CNT_CODE = 0x00000020
SCN_CNT_INITIALIZED_DATA = 0x00000040
SCN_MEM_EXECUTE = 0x20000000
SCN_MEM_READ = 0x40000000
SCN_MEM_WRITE = 0x80000000

# XBE marks almost every section EXECUTABLE, so the flag cannot tell code from
# data. These sections are mapped as non-executable data instead:
#   .rdata, .data       MSVC data sections (.rdata also holds the kernel thunks)
#   DOLBY               believed to be APU DSP microcode, not x86 (hypothesis)
#   $$XTIMAGE/$$XSIMAGE inserted title/save images (INSERTED_FILE flag)
DATA_SECTIONS = {".rdata", ".data", "DOLBY", "$$XTIMAGE", "$$XSIMAGE"}


def align(v, a=ALIGN):
    return (v + a - 1) & ~(a - 1)


def load_kernel_names(path):
    names = {}
    for line in open(path):
        if line.startswith("#") or line.startswith("ordinal"):
            continue
        ordinal, name = line.rstrip("\n").split("\t")
        names[int(ordinal)] = name
    return names


def build(xbe: Xbe, kernel_names, exports=()):
    image_base = xbe.base - HEADER_PAGE
    rva = lambda va: va - image_base  # noqa: E731

    # (pe_name, original_name, rva, vsize, raw_bytes, characteristics, origin)
    sections = []
    first_va = min(s["va"] for s in xbe.sections)
    sections.append(("XBEHDR", "<xbe header>", rva(xbe.base), first_va - xbe.base,
                     xbe.data[:xbe.size_of_headers], SCN_CNT_INITIALIZED_DATA | SCN_MEM_READ, "xbe-header"))
    for s in sorted(xbe.sections, key=lambda s: s["va"]):
        raw = xbe.data[s["raw"]: s["raw"] + s["rsize"]]
        if s["name"] in DATA_SECTIONS:
            ch = SCN_CNT_INITIALIZED_DATA | SCN_MEM_READ
        else:
            ch = SCN_CNT_CODE | SCN_MEM_EXECUTE | SCN_MEM_READ
        if s["flags"] & 0x1:
            ch |= SCN_MEM_WRITE
        sections.append((s["name"][:8], s["name"], rva(s["va"]), s["vsize"], raw, ch, "xbe-section"))

    # Sections must be ascending and adjacent at ALIGN granularity.
    for a, b in zip(sections, sections[1:]):
        if align(a[2] + a[3]) != b[2]:
            raise SystemExit(f"sections {a[1]} and {b[1]} are not adjacent: "
                             f"0x{align(a[2] + a[3]):X} != 0x{b[2]:X}")

    # Synthetic import section.
    imports = xbe.kernel_imports()
    idata_rva = align(sections[-1][2] + sections[-1][3])
    desc_size = 20 * 2
    ilt_off = desc_size
    names_off = ilt_off + 4 * (len(imports) + 1)
    blob = bytearray(names_off)
    ilt = []
    for _thunk_va, ordinal in imports:
        name = kernel_names.get(ordinal)
        if not name:
            raise SystemExit(f"no name for kernel ordinal {ordinal}")
        ilt.append(idata_rva + len(blob))
        blob += struct.pack("<H", ordinal) + name.encode() + b"\0"
        if len(blob) % 2:
            blob += b"\0"
    dll_rva = idata_rva + len(blob)
    blob += b"xboxkrnl.exe\0"
    struct.pack_into(f"<{len(ilt) + 1}I", blob, ilt_off, *ilt, 0)
    iat_rva = rva(xbe.kernel_thunk_addr)
    struct.pack_into("<5I", blob, 0, idata_rva + ilt_off, 0, 0, dll_rva, iat_rva)

    # Optional export table: known function starts, so Ghidra creates them.
    export_dir = (0, 0)
    code_ranges = [(s[2], s[2] + s[3]) for s in sections if s[5] & SCN_CNT_CODE]
    exports = sorted(((n.encode(), rva(va)) for va, n in exports),
                     key=lambda e: e[0])
    for name, e_rva in exports:
        if not any(a <= e_rva < b for a, b in code_ranges):
            raise SystemExit(f"export {name.decode()} at 0x{e_rva + image_base:X} is not in a code section")
    if exports:
        while len(blob) % 4:
            blob += b"\0"
        dir_off = len(blob)
        n = len(exports)
        funcs_off = dir_off + 40
        names_tbl_off = funcs_off + 4 * n
        ords_off = names_tbl_off + 4 * n
        strings_off = ords_off + 2 * n
        blob += bytes(strings_off - dir_off)
        module_rva = idata_rva + len(blob)
        blob += b"default.xbe\0"
        name_rvas = []
        for name, _ in exports:
            name_rvas.append(idata_rva + len(blob))
            blob += name + b"\0"
        struct.pack_into("<IIHHIIIIIII", blob, dir_off, 0, xbe.timedate, 0, 0, module_rva, 1, n, n,
                         idata_rva + funcs_off, idata_rva + names_tbl_off, idata_rva + ords_off)
        struct.pack_into(f"<{n}I", blob, funcs_off, *(r for _, r in exports))
        struct.pack_into(f"<{n}I", blob, names_tbl_off, *name_rvas)
        struct.pack_into(f"<{n}H", blob, ords_off, *range(n))
        export_dir = (idata_rva + dir_off, len(blob) - dir_off)

    sections.append((".pewrap", "<synthetic imports/exports>", idata_rva, len(blob), bytes(blob),
                     SCN_CNT_INITIALIZED_DATA | SCN_MEM_READ, "synthetic"))

    size_of_image = align(idata_rva + len(blob))
    out = bytearray(size_of_image)

    # DOS + PE headers.
    out[0:2] = b"MZ"
    struct.pack_into("<I", out, 0x3C, 0x40)
    out[0x40:0x44] = b"PE\0\0"
    struct.pack_into("<HHIIIHH", out, 0x44, 0x14C, len(sections), xbe.timedate, 0, 0, 0xE0,
                     0x0001 | 0x0002 | 0x0100)  # RELOCS_STRIPPED | EXECUTABLE_IMAGE | 32BIT_MACHINE
    code = [s for s in sections if s[5] & SCN_CNT_CODE]
    data = [s for s in sections if not s[5] & SCN_CNT_CODE]
    data_dirs = [(0, 0)] * 16
    data_dirs[0] = export_dir                                     # export table
    data_dirs[1] = (idata_rva, desc_size)                         # import table
    data_dirs[9] = (rva(xbe.tls_addr), 0x18) if xbe.tls_addr else (0, 0)  # TLS
    data_dirs[12] = (iat_rva, 4 * (len(imports) + 1))              # IAT
    opt = struct.pack(
        "<HBBIIIIIIIIIHHHHHHIIIIHHIIIIII",
        0x10B, 0, 0,
        sum(s[3] for s in code), sum(s[3] for s in data), 0,
        rva(xbe.entry), code[0][2], next(s[2] for s in data if s[6] == "xbe-section"),
        image_base, ALIGN, ALIGN,
        4, 0, 0, 0, 4, 0, 0,
        size_of_image, HEADER_PAGE, 0,
        14, 0,  # IMAGE_SUBSYSTEM_XBOX
        xbe.stack_commit, xbe.stack_commit, xbe.heap_reserve, xbe.heap_commit,
        0, 16,
    ) + b"".join(struct.pack("<II", *d) for d in data_dirs)
    assert len(opt) == 0xE0
    out[0x58:0x58 + 0xE0] = opt

    sec_table = 0x58 + 0xE0
    for i, (pe_name, _orig, s_rva, vsize, raw, ch, _origin) in enumerate(sections):
        raw_size = min(align(len(raw)), size_of_image - s_rva)
        struct.pack_into("<8sIIIIIIHHI", out, sec_table + 40 * i, pe_name.encode(), vsize, s_rva,
                         raw_size, s_rva, 0, 0, 0, 0, ch)
    if sec_table + 40 * len(sections) > HEADER_PAGE:
        raise SystemExit("section table overflows the header page")

    for (_n, _o, s_rva, _v, raw, _c, _origin) in sections:
        out[s_rva:s_rva + len(raw)] = raw

    manifest = dict(
        xbe_sha256=hashlib.sha256(xbe.data).hexdigest(),
        pe_sha256=hashlib.sha256(out).hexdigest(),
        pe_size=len(out),
        image_base=f"0x{image_base:08X}",
        entry=f"0x{xbe.entry:08X}",
        kernel_thunk_table=f"0x{xbe.kernel_thunk_addr:08X}",
        kernel_imports=len(imports),
        exports=len(exports),
        file_offset_rule="file_offset = va - image_base (low-alignment PE)",
        sections=[dict(pe_name=n, original_name=o, va=f"0x{image_base + r:08X}", vsize=f"0x{v:X}",
                       raw_size=f"0x{len(raw):X}",
                       kind="code" if c & SCN_CNT_CODE else "data",
                       writable=bool(c & SCN_MEM_WRITE), origin=origin)
                  for (n, o, r, v, raw, c, origin) in sections],
    )
    return bytes(out), manifest


def verify(xbe: Xbe, pe: bytes, manifest):
    """Every original byte must be at file offset va - image_base."""
    base = int(manifest["image_base"], 16)
    assert pe[xbe.base - base: xbe.base - base + xbe.size_of_headers] == xbe.data[:xbe.size_of_headers]
    for s in xbe.sections:
        o = s["va"] - base
        assert pe[o:o + s["rsize"]] == xbe.data[s["raw"]:s["raw"] + s["rsize"]], s["name"]
        assert pe[o + s["rsize"]:o + s["vsize"]] == bytes(max(0, s["vsize"] - s["rsize"])), s["name"]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("xbe")
    ap.add_argument("out")
    ap.add_argument("--manifest")
    ap.add_argument("--exports", help="TSV of address<TAB>name function starts to export")
    ap.add_argument("--kernel-names", default=os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "..", "config", "xboxkrnl_exports.tsv"))
    args = ap.parse_args()

    xbe = Xbe(open(args.xbe, "rb").read())
    exports = []
    if args.exports:
        for line in open(args.exports):
            if line.strip() and not line.startswith(("#", "address")):
                addr, name = line.rstrip("\n").split("\t")[:2]
                exports.append((int(addr, 16), name))
    pe, manifest = build(xbe, load_kernel_names(args.kernel_names), exports)
    verify(xbe, pe, manifest)
    with open(args.out, "wb") as f:
        f.write(pe)
    if args.manifest:
        with open(args.manifest, "w") as f:
            json.dump(manifest, f, indent=1)
            f.write("\n")
    print(f"{manifest['pe_sha256']}  {len(pe)}  {args.out}")
    print(f"verified: header + {len(xbe.sections)} sections byte-identical at original VAs")


if __name__ == "__main__":
    main()
