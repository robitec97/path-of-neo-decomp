#!/usr/bin/env python3
"""Minimal XBE (Xbox executable) parser.

  xbe.py default.xbe            human-readable summary
  xbe.py default.xbe --json     machine-readable summary
"""
import argparse
import hashlib
import json
import struct
import sys

# Retail / debug XOR keys for the entry point and kernel thunk address.
ENTRY_KEYS = {"retail": 0xA8FC57AB, "debug": 0x94859D4B}
THUNK_KEYS = {"retail": 0x5B6D40B6, "debug": 0xEFB1F152}

SECTION_FLAGS = {0x1: "WRITABLE", 0x2: "PRELOAD", 0x4: "EXECUTABLE", 0x8: "INSERTED_FILE",
                 0x10: "HEAD_PAGE_RO", 0x20: "TAIL_PAGE_RO"}


class Xbe:
    def __init__(self, data: bytes):
        if data[:4] != b"XBEH":
            raise ValueError("not an XBE (missing XBEH magic)")
        self.data = data
        (self.base, self.size_of_headers, self.size_of_image, self.size_of_image_header,
         self.timedate, self.cert_addr, self.num_sections, self.section_headers_addr,
         self.init_flags, entry_enc, self.tls_addr, self.stack_commit, self.heap_reserve,
         self.heap_commit, self.pe_base, self.pe_size_of_image, self.pe_checksum,
         self.pe_timedate, self.debug_path_addr, self.debug_file_addr, self.debug_ufile_addr,
         thunk_enc, self.nonkernel_import_addr, self.num_libs, self.libs_addr,
         self.kernel_lib_addr, self.xapi_lib_addr, self.logo_addr, self.logo_size,
         ) = struct.unpack_from("<29I", data, 0x104)

        # Pick the key pair that puts the entry point inside the image.
        self.kind = None
        for kind in ("retail", "debug"):
            entry = entry_enc ^ ENTRY_KEYS[kind]
            if self.base <= entry < self.base + self.size_of_image:
                self.kind, self.entry = kind, entry
                self.kernel_thunk_addr = thunk_enc ^ THUNK_KEYS[kind]
                break
        if self.kind is None:
            raise ValueError("entry point does not decode with retail or debug keys")

        self.sections = []
        for i in range(self.num_sections):
            off = self.va_to_header_off(self.section_headers_addr) + i * 0x38
            flags, va, vsize, raw, rsize, name_addr = struct.unpack_from("<6I", data, off)
            digest = data[off + 0x24: off + 0x38].hex()
            name = self.cstr(name_addr)
            self.sections.append(dict(index=i, name=name, flags=flags, va=va, vsize=vsize,
                                      raw=raw, rsize=rsize, digest=digest))

    # --- address helpers -------------------------------------------------
    def va_to_header_off(self, va):
        off = va - self.base
        if not 0 <= off < self.size_of_headers:
            raise ValueError(f"0x{va:X} is not in the XBE header")
        return off

    def va_to_file_off(self, va):
        if self.base <= va < self.base + self.size_of_headers:
            return va - self.base
        for s in self.sections:
            if s["va"] <= va < s["va"] + s["rsize"]:
                return s["raw"] + va - s["va"]
        return None

    def cstr(self, va, wide=False):
        off = self.va_to_file_off(va)
        if off is None:
            return None
        if wide:
            end = off
            while self.data[end:end + 2] != b"\0\0":
                end += 2
            return self.data[off:end].decode("utf-16le")
        return self.data[off:self.data.index(b"\0", off)].decode("latin-1")

    # --- derived tables ----------------------------------------------------
    def kernel_imports(self):
        """[(thunk_va, ordinal)] from the kernel thunk table."""
        out, va = [], self.kernel_thunk_addr
        while True:
            (val,) = struct.unpack_from("<I", self.data, self.va_to_file_off(va))
            if val == 0:
                return out
            if not val & 0x80000000:
                raise ValueError(f"kernel thunk at 0x{va:X} is not an ordinal: 0x{val:X}")
            out.append((va, val & 0x7FFFFFFF))
            va += 4

    def libraries(self):
        libs = []
        for i in range(self.num_libs):
            off = self.va_to_header_off(self.libs_addr) + i * 16
            name = self.data[off:off + 8].rstrip(b"\0").decode("latin-1")
            major, minor, build, flags = struct.unpack_from("<HHHH", self.data, off + 8)
            libs.append(dict(name=name, version=f"{major}.{minor}.{build}",
                             qfe=flags & 0x1FFF, approved=(flags >> 13) & 3,
                             debug=bool(flags & 0x8000)))
        return libs

    def certificate(self):
        off = self.va_to_header_off(self.cert_addr)
        size, timedate, title_id = struct.unpack_from("<III", self.data, off)
        title_name = self.data[off + 0xC: off + 0xC + 80].decode("utf-16le").rstrip("\0")
        media, region, ratings, disk, version = struct.unpack_from("<5I", self.data, off + 0x9C)
        return dict(title_id=f"0x{title_id:08X}", title_name=title_name, timedate=timedate,
                    allowed_media=f"0x{media:08X}", game_region=f"0x{region:08X}",
                    game_ratings=ratings, disk_number=disk, version=version)

    def summary(self):
        return dict(
            sha256=hashlib.sha256(self.data).hexdigest(), file_size=len(self.data), kind=self.kind,
            base=f"0x{self.base:08X}", size_of_headers=f"0x{self.size_of_headers:X}",
            size_of_image=f"0x{self.size_of_image:X}", entry=f"0x{self.entry:08X}",
            kernel_thunk_table=f"0x{self.kernel_thunk_addr:08X}", tls=f"0x{self.tls_addr:08X}",
            timedate=self.timedate, init_flags=f"0x{self.init_flags:X}",
            debug_path=self.cstr(self.debug_path_addr) if self.debug_path_addr else None,
            certificate=self.certificate(), libraries=self.libraries(),
            kernel_import_count=len(self.kernel_imports()),
            sections=[dict(s, va=f"0x{s['va']:08X}", vsize=f"0x{s['vsize']:X}", raw=f"0x{s['raw']:X}",
                           rsize=f"0x{s['rsize']:X}",
                           flags="|".join(n for b, n in SECTION_FLAGS.items() if s["flags"] & b))
                      for s in self.sections],
        )


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("xbe")
    ap.add_argument("--json", action="store_true")
    args = ap.parse_args()
    x = Xbe(open(args.xbe, "rb").read())
    s = x.summary()
    if args.json:
        json.dump(s, sys.stdout, indent=1)
        print()
        return
    for k in ("sha256", "file_size", "kind", "base", "size_of_image", "entry", "kernel_thunk_table",
              "tls", "debug_path", "kernel_import_count"):
        print(f"{k:20} {s[k]}")
    print("certificate         ", s["certificate"])
    print("libraries           ", ", ".join(f"{l['name']} {l['version']}" for l in s["libraries"]))
    print(f"{'#':>2} {'name':10} {'va':>10} {'vsize':>9} {'raw':>9} {'rsize':>9}  flags")
    for sec in s["sections"]:
        print(f"{sec['index']:>2} {sec['name']:10} {sec['va']:>10} {sec['vsize']:>9} {sec['raw']:>9} "
              f"{sec['rsize']:>9}  {sec['flags']}")


if __name__ == "__main__":
    main()
