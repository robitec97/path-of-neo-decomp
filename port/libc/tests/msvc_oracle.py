#!/usr/bin/env python3
"""Expected results of LIBCMT functions, computed by running the original code.

Runs the XBE's own LIBCMT (MSVC 7.1) functions in Unicorn (the PE wrapper of
default.xbe, extracted/pe/default.pe.exe) and writes port/libc/tests/msvc_vectors.inc:
C macro calls that port/libc/tests/test_libc.c checks port/libc against.

  ~/tools/venv-pon/bin/python -I port/libc/tests/msvc_oracle.py

Only CRT code runs (sprintf -> _output -> _cfltcvt..., atof, strtol, qsort, rand,
string functions); the CRT's per-thread data is a static block (single-thread
path of _getptd), the float conversion table is set up as _cfltcvt_init does.
"""
import json
import os
import random
import struct
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
from unicorn import (UC_ARCH_X86, UC_HOOK_MEM_READ_UNMAPPED, UC_HOOK_MEM_WRITE_UNMAPPED, UC_MODE_32,  # noqa: E402
                     Uc)
from unicorn.x86_const import (UC_X86_REG_CR0, UC_X86_REG_CR4, UC_X86_REG_CS, UC_X86_REG_DS,  # noqa: E402
                               UC_X86_REG_EAX, UC_X86_REG_EDX, UC_X86_REG_ES, UC_X86_REG_ESP, UC_X86_REG_FP0,
                               UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FS, UC_X86_REG_GDTR, UC_X86_REG_GS,
                               UC_X86_REG_MXCSR, UC_X86_REG_SS)

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "msvc_vectors.inc")

# Original addresses (config/symbols.tsv).
SPRINTF, VSNPRINTF, ATOF, ATOL, STRTOL = 0x001FA2C8, 0x001FC257, 0x001FAA24, 0x001FC4C7, 0x001FC499
RAND, SRAND, QSORT, STRICMP, STRCMP, STRNCMP, MEMCMP = (0x001F9A11, 0x001F9A04, 0x001FADC0, 0x001FC68A,
                                                        0x001FA580, 0x001FAA80, 0x001FB050)
STRTOK, STRNCPY, STRSTR, STRRCHR, STRCHR, MEMCHR = 0x001FBC82, 0x001FA350, 0x001FA490, 0x001FA320, 0x001FB120, 0x001FC710
ISDIGIT, ISSPACE, ISALNUM, TOLOWER = 0x001FA9A4, 0x001FA9CD, 0x001FA9F6, 0x001FB397
CFLTCVT_INIT = 0x001F924E
MALLOC, FREE = 0x001FA569, 0x001FA608
PTD_STATIC = 0x0049FDCC       # _getptd's single-thread pointer

PAGE = 0x1000
STACK, STACK_SIZE = 0x7F000000, 0x100000
SCRATCH, SCRATCH_SIZE = 0x60000000, 0x400000
KPCR = 0x7E000000
GDT = 0x7D003000
SENTINEL = 0x7D000000


def gdt_entry(base, limit, access, flags):
    return struct.pack("<HHBBBB", limit & 0xFFFF, base & 0xFFFF, (base >> 16) & 0xFF, access,
                       ((limit >> 16) & 0xF) | (flags << 4), (base >> 24) & 0xFF)


class Crt:
    def __init__(self):
        # The PE wrapper of default.xbe (tools/xbe2pe.py), mapped at its image base.
        manifest = json.load(open(os.path.join(ROOT, "analysis", "binary", "pe_wrapper.json")))
        base = int(manifest["image_base"], 16)
        data = open(os.path.join(ROOT, "extracted", "pe", "default.pe.exe"), "rb").read()
        self.uc = uc = Uc(UC_ARCH_X86, UC_MODE_32)
        uc.mem_map(base, (len(data) + PAGE - 1) & ~(PAGE - 1))
        uc.mem_write(base, data)
        uc.mem_map(STACK, STACK_SIZE)
        uc.mem_map(SCRATCH, SCRATCH_SIZE)
        uc.mem_map(SENTINEL, 4 * PAGE)
        uc.mem_write(SENTINEL, b"\xF4" * PAGE)
        gdt = bytes(8) + gdt_entry(0, 0xFFFFF, 0x9A, 0xC) + gdt_entry(0, 0xFFFFF, 0x92, 0xC) \
            + gdt_entry(KPCR, 0xFFFFF, 0x92, 0xC)
        uc.mem_write(GDT, gdt)
        uc.reg_write(UC_X86_REG_GDTR, (0, GDT, len(gdt) - 1, 0))
        uc.reg_write(UC_X86_REG_CS, 0x08)
        for reg in (UC_X86_REG_DS, UC_X86_REG_ES, UC_X86_REG_SS, UC_X86_REG_GS):
            uc.reg_write(reg, 0x10)
        uc.reg_write(UC_X86_REG_FS, 0x18)
        uc.reg_write(UC_X86_REG_CR0, (uc.reg_read(UC_X86_REG_CR0) & ~0x4) | 0x2)
        uc.reg_write(UC_X86_REG_CR4, uc.reg_read(UC_X86_REG_CR4) | 0x600)
        uc.reg_write(UC_X86_REG_FPCW, 0x027F)       # the game's x87 control word (53-bit precision)
        uc.reg_write(UC_X86_REG_MXCSR, 0x1F80)
        uc.hook_add(UC_HOOK_MEM_READ_UNMAPPED | UC_HOOK_MEM_WRITE_UNMAPPED, self._lazy)
        self.top = SCRATCH
        # _getptd's static block: holdrand = 1 (+0x14), +0x54 as _getptd initialises it.
        ptd = self.alloc(0x88)
        self.w32(ptd + 0x14, 1)
        self.w32(ptd + 0x54, 0x002E8A00)
        self.w32(PTD_STATIC, ptd)
        self.call(CFLTCVT_INIT)
        # _output mallocs a buffer for precisions above 163 digits: malloc returns a
        # scratch buffer, free does nothing (the CRT heap is not set up here).
        heapbuf = self.alloc(0x1000)
        uc.mem_write(MALLOC, b"\xB8" + struct.pack("<I", heapbuf) + b"\xC3")
        uc.mem_write(FREE, b"\xC3")
        self.mark = self.top

    def _lazy(self, uc, access, address, size, value, user):
        page = address & ~(PAGE - 1)
        uc.mem_map(page, PAGE)
        if (address + size - 1) & ~(PAGE - 1) != page:
            uc.mem_map(page + PAGE, PAGE)
        return True

    def reset_scratch(self):
        self.top = self.mark

    def alloc(self, n, data=None):
        a = self.top
        self.top = (self.top + n + 15) & ~15
        self.uc.mem_write(a, bytes(n) if data is None else data + bytes(n - len(data)))
        return a

    def w32(self, a, v):
        self.uc.mem_write(a, struct.pack("<I", v & 0xFFFFFFFF))

    def r32(self, a):
        return struct.unpack("<I", self.uc.mem_read(a, 4))[0]

    def cstr(self, s):
        b = s if isinstance(s, bytes) else s.encode("latin-1")
        return self.alloc(len(b) + 1, b + b"\0")

    def wstr(self, s):
        b = b"".join(struct.pack("<H", ord(c)) for c in s) + b"\0\0"
        return self.alloc(len(b), b)

    def read_cstr(self, a, limit=4096):
        raw = bytes(self.uc.mem_read(a, limit))
        return raw[:raw.index(b"\0")] if b"\0" in raw else raw

    def call(self, addr, words=(), insns=5_000_000):
        uc = self.uc
        esp = STACK + STACK_SIZE - 0x1000
        for w in reversed(list(words)):
            esp -= 4
            self.w32(esp, w)
        esp -= 4
        self.w32(esp, SENTINEL)
        uc.reg_write(UC_X86_REG_ESP, esp)
        uc.emu_start(addr, SENTINEL, count=insns)
        return uc.reg_read(UC_X86_REG_EAX)

    def st0_double(self):
        top = (self.uc.reg_read(UC_X86_REG_FPSW) >> 11) & 7
        mant, se = self.uc.reg_read(UC_X86_REG_FP0 + top)
        sign, e = se >> 15, se & 0x7FFF
        if e == 0x7FFF:
            v = float("nan") if mant & 0x7FFFFFFFFFFFFFFF else float("inf")
            bits = struct.unpack("<Q", struct.pack("<d", v))[0]
            if e == 0x7FFF and mant & 0x7FFFFFFFFFFFFFFF:
                bits = 0x7FF0000000000000 | ((mant >> 11) & 0x000FFFFFFFFFFFFF)
            return bits | (sign << 63)
        if e == 0 and mant == 0:
            return sign << 63
        # atof's value is a double loaded with fld: exact in 80 bits.
        from fractions import Fraction
        v = Fraction(mant) * (Fraction(2) ** (e - 16383 - 63))
        d = float(v)
        bits = struct.unpack("<Q", struct.pack("<d", d))[0]
        return bits | (sign << 63)


# ---- argument packing --------------------------------------------------------------------------
# An argument is (kind, value): i (int), u (unsigned), ll (int64), d (double bits), s (str or None),
# w (wide str), p (pointer value as int).
def pack_args(crt, args):
    words = []
    for kind, v in args:
        if kind in ("i", "u", "p"):
            words.append(v & 0xFFFFFFFF)
        elif kind == "ll":
            v &= 0xFFFFFFFFFFFFFFFF
            words += [v & 0xFFFFFFFF, v >> 32]
        elif kind == "d":
            words += [v & 0xFFFFFFFF, v >> 32]
        elif kind == "s":
            words.append(0 if v is None else crt.cstr(v))
        elif kind == "w":
            words.append(0 if v is None else crt.wstr(v))
        else:
            raise ValueError(kind)
    return words


def c_str(b):
    out = '"'
    for ch in b:
        if ch in (0x22, 0x5C):
            out += "\\" + chr(ch)
        elif 0x20 <= ch < 0x7F:
            out += chr(ch)
        else:
            out += f'\\{ch:03o}'
    return out + '"'


def c_arg(kind, v):
    if kind == "i":
        return f"(int){v}" if v != -0x80000000 else "(int)0x80000000"
    if kind in ("u", "p"):
        return f"(int)0x{v & 0xFFFFFFFF:X}"
    if kind == "ll":
        return f"(long long)0x{v & 0xFFFFFFFFFFFFFFFF:X}ull"
    if kind == "d":
        return f"D(0x{v:016X}ull)"
    if kind == "s":
        return "(const char*)0" if v is None else c_str(v.encode("latin-1") if isinstance(v, str) else v)
    if kind == "w":
        if v is None:
            return "(const unsigned short*)0"
        return "((const unsigned short[]){" + "".join(f"{ord(c)}, " for c in v) + "0})"
    raise ValueError(kind)


def dbits(x):
    return struct.unpack("<Q", struct.pack("<d", x))[0]


# ---- cases ---------------------------------------------------------------------------------------
def sprintf_cases(rng):
    cases = []
    I = lambda v: ("i", v)  # noqa: E731
    D = lambda v: ("d", dbits(v) if isinstance(v, float) else v)  # noqa: E731
    S = lambda v: ("s", v)  # noqa: E731
    # integers
    for fmt in ("%d", "%i", "%u", "%x", "%X", "%o", "%5d", "%-5d|", "%05d", "%+d", "% d", "%.3d", "%8.3d",
                "%-08d|", "%#x", "%#X", "%#o", "%#.0o", "%.0d", "%.0x", "%hd", "%hu", "%hx", "%ld", "%lx",
                "%08lX", "%04x", "%6X", "%08x", "%*d", "%-*d|", "%.*d", "%+.0d", "%I32d", "%c", "%5c", "%-3c|"):
        for v in (0, 1, -1, 42, -42, 255, 65535, 65536, 0x7FFFFFFF, -0x80000000, 123456789):
            args = [I(v)]
            if "*" in fmt:
                args = [I(7), I(v)] if fmt != "%.*d" else [I(4), I(v)]
            if fmt.endswith("c") or fmt.endswith("c|"):
                if not 0 <= v < 256:
                    continue
            cases.append((fmt, args))
    for fmt in ("%I64d", "%I64u", "%I64x", "%I64X", "%20I64d", "%-20I64d|", "%I64o"):
        for v in (0, 1, -1, 0x7FFFFFFFFFFFFFFF, -0x8000000000000000, 1234567890123456789):
            cases.append((fmt, [("ll", v)]))
    cases.append(("%p", [("p", 0x1234)]))
    cases.append(("%p", [("p", 0xDEADBEEF)]))
    cases.append(("%#p", [("p", 0x1234)]))
    # strings
    for fmt in ("%s", "%10s", "%-10s|", "%.2s", "%10.2s", "%.0s", "%5s", "[%s]"):
        for v in ("", "a", "hello", "hello world", None):
            cases.append((fmt, [S(v)]))
    for fmt in ("%S", "%ls", "%ws", "%-8S|", "%.3S", "%hs", "%hS"):
        for v in ("", "abc", "wideé", None):
            cases.append((fmt, [("w", v) if fmt not in ("%hs", "%hS") else S(v)]))
    cases.append(("%S", [("w", "abĀcd")]))
    cases.append(("%C", [I(0x41)]))
    cases.append(("%lc", [I(0x42)]))
    cases.append(("%C", [I(0x141)]))
    cases.append(("%hC", [I(0x43)]))
    # odd formats
    for fmt in ("%%", "100%%", "%y", "%", "a%", "%5%", "%-%", "%I", "%Ix", "%I6", "%I64", "%l", "%h", "%w", "%F",
                "%N", "%L", "%q", "%5", "%.", "%#", "%+", "% ", "%0"):
        cases.append((fmt, [I(5)]))
    cases.append(("%d %s %x %c %u", [I(-3), S("str"), I(255), I(0x5A), I(-1)]))
    cases.append(("%3$d", [I(1), I(2), I(3)]))
    # floating point
    fmts = ["%f", "%e", "%E", "%g", "%G", "%.0f", "%.1f", "%.2f", "%.3f", "%2.3f", "%2.2f", "%6.1f", "%1.1f", "%.0e",
            "%.1e", "%.10e", "%.16e", "%.20e", "%.0g", "%.1g", "%.2g", "%.10g", "%.17g", "%.20f", "%#.0f", "%#.0e",
            "%#g", "%#.3g", "%+f", "% f", "%010.3f", "%-10.2f|", "%+.3e", "%12.4E", "%Lf", "%lf", "%.30f", "%.40e",
            "%.200f", "%.600f", "%.17f", "%.15g", "%#.10g"]
    values = [0.0, -0.0, 1.0, -1.0, 0.5, 0.125, 0.375, 2.5, 0.05, 0.25, 1.005, 2.675, 1.0 / 3, 2.0 / 3, 10.0, 100.0,
              123.456, 1e6, 999999.5, 9999995.0, 99999.95, 0.0001, 0.00001, 0.000123456, 1.5e-5, 123456789.0,
              1e15, 1e16, 1e17, 1e21, 1e22, 1e100, 1.7976931348623157e308, 5e-324, 2.2250738585072014e-308,
              1e-300, 3.14159265358979, -2.71828, 1e-5, 9.5, 0.95, 0.995, 99.5, 0.000099999, 6.02214076e23,
              float("inf"), float("-inf")]
    specials = [0x7FF8000000000000, 0xFFF8000000000000, 0x7FF0000000000001, 0x7FF4000000000000, 0xFFF8000000000001]
    for fmt in fmts:
        for v in values:
            cases.append((fmt, [D(v)]))
        for b in specials:
            cases.append((fmt, [D(b)]))
    for fmt in ("%f", "%.2f", "%g", "%e", "%.1f", "%.0f", "%.3f", "%.17g", "%.20e"):
        for _ in range(250):
            kind = rng.randrange(4)
            if kind == 0:
                b = rng.getrandbits(64)
                if (b >> 52) & 0x7FF == 0x7FF:
                    continue
                if fmt in ("%f", "%.2f", "%.1f", "%.0f", "%.3f") and (b >> 52) & 0x7FF > 1023 + 200:
                    continue
                cases.append((fmt, [D(b)]))
            elif kind == 1:
                cases.append((fmt, [D(rng.uniform(-1000, 1000))]))
            elif kind == 2:
                cases.append((fmt, [D(round(rng.uniform(-100, 100), rng.randrange(1, 5)))]))
            else:
                cases.append((fmt, [D(rng.randrange(-10**6, 10**6) / 1000.0)]))
    # exact ties at the 18th digit: LIBCMT's scaled approximation decides them
    for b in (0xC2E6E97F91F3EC6C, 0xC2E87075FA94183C, 0x4302BB657EE3ACD5, 0x43051AF4926942E9, 0x431D09B45CD26571):
        for fmt in ("%.17g", "%f", "%.20e"):
            cases.append((fmt, [D(b)]))
    # floats widened to double (the game's usual %f argument)
    for _ in range(300):
        f32 = struct.unpack("<f", struct.pack("<I", rng.getrandbits(32) & 0xBFFFFFFF))[0]
        if f32 == f32 and abs(f32) < 1e12:
            cases.append((rng.choice(["%f", "%.1f", "%.2f", "%.3f", "%2.3f", "%6.1f", "%.0f", "%g"]), [D(f32)]))
    cases.append(("x=%f y=%f z=%f", [D(1.5), D(-2.25), D(1e-3)]))
    cases.append(("%s: %d (%.2f%%)", [S("load"), I(42), D(99.5)]))
    return cases


def atof_cases(rng):
    out = ["0", "1", "-1", "+1", "1.5", " 1.5", "\t\n 2.25", "+.5", "-.5", ".", "-", "+", "", "abc", "1e", "1e+",
           "1e-", "1e5", "1E5", "1d5", "1D-5", "1e+05", "1.e3", ".5e1", "0x10", "inf", "nan", "1.#INF", "-0", "-0.0",
           "0.1", "0.2", "0.3", "3.14159", "2.718281828459045", "1e308", "1.8e308", "1e309", "1e-308", "4.9e-324",
           "2.5e-324", "2.4e-324", "1e-400", "1e400", "123456789012345678901234567890", "0.000000000000000000001",
           "12345678901234567890.123", "1.7976931348623157e308", "2.2250738585072014e-308", "  -  1", "1.2.3",
           "1e5x", "5 6", "00001", "0.0000", "1,5", "9007199254740993", "9007199254740992.5", "0.1e-5",
           "100000000000000000000000", "1e22", "1e23", "8.98846567431158e307", "1.0000000000000002",
           "0.30000000000000004", "4.35", "0.07", "1.15", "33.33", "99.99", "1e-10", "6.5e-7", "123.456e-2"]
    # exact ties (LIBCMT rounds them toward zero) and subnormals (rounded twice)
    out += ["9007199254740993", "9007199254740995", "18014398509481990", "4503599627370497.5", "3e-324",
            "7.5e-324", "1e-323", "2.2250738585072011e-308", "2.2250738585072012e-308"]
    for _ in range(150):
        d = struct.unpack("<d", struct.pack("<Q", rng.getrandbits(52)))[0]
        out.append(repr(d) if rng.random() < 0.5 else "%.*e" % (rng.randrange(1, 20), d))
    for _ in range(400):
        k = rng.randrange(5)
        if k == 0:
            s = f"{rng.uniform(-1000, 1000):.{rng.randrange(0, 8)}f}"
        elif k == 1:
            s = f"{rng.uniform(0, 1):.{rng.randrange(1, 18)}f}"
        elif k == 2:
            s = f"{rng.uniform(1, 10):.{rng.randrange(1, 17)}f}e{rng.randrange(-320, 309)}"
        elif k == 3:
            s = repr(struct.unpack("<d", struct.pack("<Q", rng.getrandbits(62)))[0])
        else:
            s = "".join(rng.choice("0123456789") for _ in range(rng.randrange(1, 25)))
            if rng.random() < 0.5:
                p = rng.randrange(len(s) + 1)
                s = s[:p] + "." + s[p:]
        out.append(s)
    return out


def strtol_cases():
    strs = ["0", "1", "-1", "+1", "123", " 42", "\t-17x", "0x1A", "0X1a", "0x", "0xg", "012", "08", "09", "z", "Z",
            "zz", "-zz", "2147483647", "2147483648", "-2147483648", "-2147483649", "4294967295", "4294967296",
            "99999999999999999999", "-99999999999999999999", "", " ", "+", "-", "abc", "0b101", "  +0x10", "1e5",
            "077", "0777777777777", "\xe9", "7fffffff", "80000000", "ffffffff", "100000000"]
    bases = [0, 2, 8, 10, 16, 36, 1, 37, -1]
    return [(s, b) for s in strs for b in bases]


def qsort_cases(rng):
    out = []
    for n in (0, 1, 2, 3, 5, 8, 9, 10, 16, 31, 64, 100, 257):
        for keys in (4, 1000):
            arr = [(rng.randrange(keys) << 8) | (i & 0xFF) for i in range(n)]
            out.append(arr)
    out.append([(i << 8) | i for i in range(50)])
    out.append([((50 - i) << 8) | i for i in range(50)])
    out.append([(7 << 8) | i for i in range(40)])
    return out


# The comparator (x86): (*(u32*)a >> 8) - (*(u32*)b >> 8), signed.
CMP_CODE = bytes.fromhex("8B442404 8B00 C1E808 8B4C2408 8B09 C1E908 2BC1 C3".replace(" ", ""))


def main():
    rng = random.Random(20261101)
    crt = Crt()
    lines = ["// Generated by port/libc/tests/msvc_oracle.py: results of the original LIBCMT",
             "// (default.xbe, run in Unicorn). Do not edit.", ""]

    # sprintf / _vsnprintf
    n = 0
    for fmt, args in sprintf_cases(rng):
        crt.reset_scratch()
        buf = crt.alloc(4096)
        crt.uc.mem_write(buf, b"\xAA" * 4096)
        f = crt.cstr(fmt)
        ret = crt.call(SPRINTF, [buf, f] + pack_args(crt, args))
        ret = ret - (1 << 32) if ret & 0x80000000 else ret
        out = crt.read_cstr(buf)
        cargs = ", ".join(c_arg(k, v) for k, v in args)
        lines.append(f"SPRINTF({c_str(out)}, {ret}, {c_str(fmt.encode('latin-1'))}{', ' + cargs if cargs else ''})")
        n += 1
    for fmt, args, count in [("%d", [("i", 12345)], 3), ("%d", [("i", 12345)], 5), ("%d", [("i", 12345)], 6),
                             ("%s", [("s", "abc")], 0), ("abc", [], 3), ("abc", [], 2), ("%5d|", [("i", 7)], 4),
                             ("%f", [("d", dbits(3.25))], 4), ("x%sy", [("s", "")], 2), ("", [], 0), ("", [], 1),
                             ("%10s", [("s", "a")], 10), ("%d%n%d", [("i", 1), ("i", 0), ("i", 2)], 8)]:
        if "%n" in fmt:
            continue
        crt.reset_scratch()
        buf = crt.alloc(64)
        crt.uc.mem_write(buf, b"\xAA" * 64)
        f = crt.cstr(fmt)
        ap = crt.alloc(64, b"".join(struct.pack("<I", w) for w in pack_args(crt, args)))
        ret = crt.call(VSNPRINTF, [buf, count, f, ap])
        ret = ret - (1 << 32) if ret & 0x80000000 else ret
        out = bytes(crt.uc.mem_read(buf, 16))
        cargs = ", ".join(c_arg(k, v) for k, v in args)
        lines.append(f"VSNPRINTF({c_str(out)}, {ret}, {count}, {c_str(fmt.encode())}{', ' + cargs if cargs else ''})")
    # %n
    crt.reset_scratch()
    buf = crt.alloc(64)
    slot = crt.alloc(8)
    f = crt.cstr("abc%nde%hn")
    crt.w32(slot, 0xAAAAAAAA)
    crt.w32(slot + 4, 0xAAAAAAAA)
    ret = crt.call(SPRINTF, [buf, f, slot, slot + 4])
    lines.append(f"PERCENT_N({c_str(crt.read_cstr(buf))}, {ret}, 0x{crt.r32(slot):08X}, 0x{crt.r32(slot + 4):08X})")
    print(f"sprintf: {n} cases")

    # atof
    cases = atof_cases(rng)
    for s in cases:
        crt.reset_scratch()
        crt.call(ATOF, [crt.cstr(s)])
        lines.append(f"ATOF(0x{crt.st0_double():016X}ull, {c_str(s.encode('latin-1'))})")
    print(f"atof: {len(cases)} cases")

    # atol, strtol
    for s, base in strtol_cases():
        crt.reset_scratch()
        p = crt.cstr(s)
        endp = crt.alloc(4)
        v = crt.call(STRTOL, [p, endp, base & 0xFFFFFFFF])
        lines.append(f"STRTOL(0x{v:08X}u, {crt.r32(endp) - p}, {c_str(s.encode('latin-1'))}, {base})")
        if base == 0:
            v = crt.call(ATOL, [p])
            lines.append(f"ATOL(0x{v:08X}u, {c_str(s.encode('latin-1'))})")

    # string comparisons
    pairs = [("", ""), ("a", ""), ("", "a"), ("abc", "abd"), ("abd", "abc"), ("abc", "abc"), ("ABC", "abc"),
             ("abc", "ABD"), ("_", "A"), ("a", "_"), ("[", "a"), ("Z", "z"), ("\xe9", "e"), ("e", "\xe9"),
             ("hello", "help"), ("x", "xy"), ("xy", "x"), ("TEXTURES\\A.TGA", "textures\\a.tga"), ("@", "`"),
             ("abc\x80", "abc\x7f"), ("aBcDeF", "AbCdEf"), ("ab", "abc")]
    for a, b in pairs:
        crt.reset_scratch()
        pa, pb = crt.cstr(a), crt.cstr(b)
        r = {}
        r["stricmp"] = crt.call(STRICMP, [pa, pb])
        r["strcmp"] = crt.call(STRCMP, [pa, pb])
        for n_ in (0, 1, 2, 3, 10):
            r[f"strncmp{n_}"] = crt.call(STRNCMP, [pa, pb, n_])
        la, lb = len(a) + 1, len(b) + 1
        for n_ in sorted({0, 1, min(la, lb), max(0, min(la, lb) - 1)}):
            r[f"memcmp{n_}"] = crt.call(MEMCMP, [pa, pb, n_])
        sa, sb = c_str(a.encode("latin-1")), c_str(b.encode("latin-1"))
        lines.append(f"CMP(_stricmp, {sa}, {sb}, {r['stricmp']:#x})")
        lines.append(f"CMP(strcmp, {sa}, {sb}, {r['strcmp']:#x})")
        for n_ in (0, 1, 2, 3, 10):
            lines.append(f"NCMP(strncmp, {sa}, {sb}, {n_}, {r[f'strncmp{n_}']:#x})")
        for k, v in r.items():
            if k.startswith("memcmp"):
                lines.append(f"NCMP(memcmp, {sa}, {sb}, {k[6:]}, {v:#x})")

    # ctype
    for c in range(-1, 256):
        vals = [crt.call(fn, [c & 0xFFFFFFFF]) for fn in (ISDIGIT, ISSPACE, ISALNUM, TOLOWER)]
        lines.append(f"CTYPE({c}, {vals[0]:#x}, {vals[1]:#x}, {vals[2]:#x}, {vals[3]:#x})")

    # strtok
    for text, delim in [("  a b  c ", " "), ("a,b;;c", ",;"), ("", " "), ("   ", " "), ("abc", ""), ("x=1&y=2", "=&")]:
        crt.reset_scratch()
        p = crt.cstr(text)
        d = crt.cstr(delim)
        toks = []
        r = crt.call(STRTOK, [p, d])
        while r and len(toks) < 10:
            toks.append(crt.read_cstr(r))
            r = crt.call(STRTOK, [0, d])
        lines.append(f"STRTOK({c_str(text.encode())}, {c_str(delim.encode())}, {len(toks)}, "
                     f"{', '.join(c_str(t) for t in toks) or '0'})")

    # strncpy, strstr, strrchr, strchr, memchr
    for src, n_ in [("abc", 0), ("abc", 2), ("abc", 3), ("abc", 4), ("abc", 8), ("", 5)]:
        crt.reset_scratch()
        dst = crt.alloc(16)
        crt.uc.mem_write(dst, b"\xAA" * 16)
        crt.call(STRNCPY, [dst, crt.cstr(src), n_])
        lines.append(f"STRNCPY({c_str(bytes(crt.uc.mem_read(dst, 12)))}, {c_str(src.encode())}, {n_})")
    for hay, needle in [("hello world", "o w"), ("hello", ""), ("", ""), ("", "a"), ("aaab", "aab"), ("abc", "abcd")]:
        crt.reset_scratch()
        h = crt.cstr(hay)
        r = crt.call(STRSTR, [h, crt.cstr(needle)])
        lines.append(f"STRSTR({r - h if r else -1}, {c_str(hay.encode())}, {c_str(needle.encode())})")
    for s, c in [("a/b/c", ord("/")), ("abc", ord("x")), ("abc", 0), ("", 0), ("a\xe9b", 0xE9), ("a\xe9b", -23)]:
        crt.reset_scratch()
        p = crt.cstr(s)
        r1 = crt.call(STRRCHR, [p, c & 0xFFFFFFFF])
        r2 = crt.call(STRCHR, [p, c & 0xFFFFFFFF])
        r3 = crt.call(MEMCHR, [p, c & 0xFFFFFFFF, len(s) + 1])
        lines.append(f"CHR({c_str(s.encode('latin-1'))}, {c}, {r1 - p if r1 else -1}, {r2 - p if r2 else -1}, "
                     f"{r3 - p if r3 else -1})")

    # rand
    for seed in (None, 0, 1, 42, 0xDEADBEEF):
        if seed is not None:
            crt.call(SRAND, [seed])
        else:
            crt.w32(crt.r32(PTD_STATIC) + 0x14, 1)
        vals = [crt.call(RAND) for _ in range(20)]
        lines.append(f"RAND({-1 if seed is None else seed:#x}, {', '.join(str(v) for v in vals)})")

    # qsort
    cmp_addr = None
    for arr in qsort_cases(rng):
        crt.reset_scratch()
        cmp_addr = crt.alloc(len(CMP_CODE), CMP_CODE)
        base = crt.alloc(max(4, 4 * len(arr)), b"".join(struct.pack("<I", v) for v in arr))
        crt.call(QSORT, [base, len(arr), 4, cmp_addr], insns=50_000_000)
        res = struct.unpack(f"<{len(arr)}I", bytes(crt.uc.mem_read(base, 4 * len(arr)))) if arr else ()
        lines.append(f"QSORT({len(arr)}, ((u32[]){{{', '.join(str(v) for v in arr) or '0'}}}), "
                     f"((u32[]){{{', '.join(str(v) for v in res) or '0'}}}))")
    # qsort of 12-byte records, keys in the first word
    crt.reset_scratch()
    recs = [(rng.randrange(5), i, 0x11111111 * (i % 15)) for i in range(40)]
    cmp_addr = crt.alloc(len(CMP_CODE), CMP_CODE)
    data = b"".join(struct.pack("<III", k << 8, i, x) for k, i, x in recs)
    base = crt.alloc(len(data), data)
    crt.call(QSORT, [base, len(recs), 12, cmp_addr], insns=50_000_000)
    res = struct.unpack(f"<{3 * len(recs)}I", bytes(crt.uc.mem_read(base, len(data))))
    flat = [w for k, i, x in recs for w in (k << 8, i, x)]
    lines.append(f"QSORT12({len(recs)}, ((u32[]){{{', '.join(map(str, flat))}}}), "
                 f"((u32[]){{{', '.join(map(str, res))}}}))")

    with open(OUT, "w") as f:
        f.write("\n".join(line + ";" if line[:1].isupper() else line for line in lines) + "\n")
    print(f"wrote {OUT} ({len(lines)} lines)")


if __name__ == "__main__":
    main()
