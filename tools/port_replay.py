#!/usr/bin/env python3
"""Differential replay: runs the ORIGINAL x86 code of a function on the guest
memory the Mac port captured at the function's entry, and compares the result
with what the port computed (docs/findings/port_replay.md).

  port_replay.py CAPTURE_DIR [CAPTURE_DIR ...] [--build DIR] [-j N] [--quiet] [--top N]
                 [--tol R] [--limit INSNS] [--calls] [--no-uninit] [--json OUT] [--summary]
                 [--resume FILE.jsonl] [--max-mem MB] [--max-stubs N] [--base-cache N]

The replays run in worker processes (also with -j 1), 250-550 MB each; a worker
whose memory passes --max-mem (default 3072 MB) stops with a message, and the
results so far are still reported; --resume FILE.jsonl keeps every result and
skips the captures already in it (docs/findings/port_replay.md, "Memory").

CAPTURE_DIR is one capture (NNN_ADDR/ with meta.txt, pre.dump, post.dump) or a
folder of them (port/host/replay.c writes them; how to capture: the header of
port/host/replay.c). --build: the port build the capture came from (default
$PON_PORT_BUILD): table.tsv, names.tsv, report.txt, game.i386.bc.

The pre-state is mapped into Unicorn (x86-32) at the same addresses, the call
gets its arguments in the function's calling convention (from the i386
front end's IR: thiscall/stdcall/fastcall/cdecl, config/custom_conventions*
for /GL register conventions), a fresh stack and a sentinel return address,
and the original code at the original address runs with its real callees
(game code, Havok, CRT maths are all in the image). Library functions the port
replaces by host code (report.txt imports: XAPI, D3D, DSOUND, CRT heap and
files) and kernel imports are stubbed: the CRT heap by a bump allocator,
everything else returns 0; every stubbed call is listed. An allocation gets the
block the port's own call allocated (so both builds hold the same pointers).
The original's C runtime state the port never sets up is supplied: printf's float
conversion table (CRT_INIT) and the thread data with rand's seed, taken from the
port's own seed (Capture.port_rand_seed).

Then: the return value, and every memory difference with the port's
post-state outside the two stacks (the replay's x86 stack, the port's shadow
stack below the entry SP) and the vertical-blank counter, grouped, named
(names.tsv; heap blocks by their header and vftable) and shown as hex and as
floats, ranked by size: integer/pointer differences first, then floats by
relative difference. Differences below --tol (relative, default 1e-5) are
counted as rounding (x87 80-bit vs double) and listed last.
"""
import argparse
import bisect
import gzip
import json
import math
import os
import re
import struct
import subprocess
import sys
import time

from unicorn import (UC_ARCH_X86, UC_HOOK_BLOCK, UC_HOOK_CODE, UC_MEM_WRITE_UNMAPPED, UC_HOOK_INTR, UC_HOOK_MEM_FETCH_UNMAPPED, UC_HOOK_MEM_READ_UNMAPPED,
                     UC_HOOK_MEM_WRITE_UNMAPPED, UC_MODE_32, Uc, UcError)
from unicorn.x86_const import (UC_X86_REG_CR0, UC_X86_REG_CR4, UC_X86_REG_CS, UC_X86_REG_DS, UC_X86_REG_EAX,
                               UC_X86_REG_EBP, UC_X86_REG_EBX, UC_X86_REG_ECX, UC_X86_REG_EDI, UC_X86_REG_EDX,
                               UC_X86_REG_EIP, UC_X86_REG_ES, UC_X86_REG_ESI, UC_X86_REG_ESP, UC_X86_REG_FP0,
                               UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FS, UC_X86_REG_GDTR, UC_X86_REG_GS,
                               UC_X86_REG_MXCSR, UC_X86_REG_SS, UC_X86_REG_XMM0)

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from emu import config  # noqa: E402

LLVM = os.environ.get("PON_LLVM", "/opt/homebrew/opt/llvm/bin")
PAGE = 0x1000
ZERO = bytes(PAGE)
CODE_LO, CODE_HI = 0x00011000, 0x0027E600       # .text .. XPP of default.xbe
VBLANK_COUNT = 0x00328328                       # g_sgVBlankCount: a host thread increments it
HEAP_MAGIC = 0x484E4F50                         # port/host/memory.c block header

# Replay-only memory, outside every guest range the port uses (heap < 0x70000000,
# contiguous memory >= 0x80000000).
BUMP_LO, BUMP_SIZE = 0x74000000, 0x04000000     # malloc & co
KTRAP = 0x7C000000                              # kernel import slot k -> KTRAP + 4 * ordinal
SENTINEL = 0x7D000000                           # return address of the replayed call
GDT_ADDR = 0x7D001000
KPCR = 0x7D100000                               # FS base (Xbox code reads fs:[...])
STACK_LO, STACK_SIZE = 0x7E000000, 0x00200000
STACK_TOP = STACK_LO + STACK_SIZE - 0x1000

REGS = {"eax": UC_X86_REG_EAX, "ebx": UC_X86_REG_EBX, "ecx": UC_X86_REG_ECX, "edx": UC_X86_REG_EDX,
        "esi": UC_X86_REG_ESI, "edi": UC_X86_REG_EDI, "ebp": UC_X86_REG_EBP}
REGS.update({f"xmm{i}": UC_X86_REG_XMM0 + i for i in range(8)})

# CRT heap entry points of the original (config/symbols.tsv): the port's are host functions.
ALLOC = {0x001FA569: "malloc", 0x001FA53D: "_nh_malloc", 0x001FA608: "free", 0x001FA660: "realloc",
         0x001FC5B4: "_aligned_malloc", 0x001FC524: "_aligned_offset_malloc", 0x001FC59F: "_aligned_free"}
PURECALL = 0x001FA474
# CRT start-up state the port never sets up (it runs the game's initializers, not
# LIBCMT's): _cfltcvt_init (0x001F924E) points printf's float conversions
# (_cfltcvt_tab, 0x002E820C) at _cfltcvt & co; in the XBE image they still point
# at _fptrap, and the original's printf("%f") ends in R6002 "floating point not
# loaded". The replay sets them for the run and puts the captured words back
# before the comparison.
CRT_INIT = {0x002E820C: 0x001FD80B, 0x002E8210: 0x001FD4B8, 0x002E8214: 0x001FD51D,
            0x002E8218: 0x001FD460, 0x002E821C: 0x001FD503, 0x002E8220: 0x001FD80B}
# LIBCMT's per-thread data (_getptd 0x001FE2B4): fs:[0x28] is the current KTHREAD; with no
# TLS (KTHREAD+0x28 == 0) the pointer lives at 0x0049FDCC; rand (0x001F9A11) keeps its seed
# at +0x14. The port's libc keeps its own (port/host/crt/crt.c: a 16-byte guest heap block
# per thread, the seed at +0). The replay gives the original a thread-data block seeded
# with the port's seed (found as the word the call advanced by the same generator), so
# that functions that draw random numbers compare like the others.
PTD_SLOT, FAKE_PTD, FAKE_KTHREAD = 0x0049FDCC, 0x7D101000, 0x7D101800


def u32(b, o=0):
    return struct.unpack_from("<I", b, o)[0]


def f32(v):
    return struct.unpack("<f", struct.pack("<I", v & 0xFFFFFFFF))[0]


def f64(v):
    return struct.unpack("<d", struct.pack("<Q", v & 0xFFFFFFFFFFFFFFFF))[0]


# ---- memory -----------------------------------------------------------------------------------
# A run holds one base dump per 20-30 captures (4,500 captures: 46 bases; batch 2 of
# the second validation: 161), each a full page map of 45-70 MB of guest memory, and
# every replay maps that much into Unicorn twice. Kept unbounded, four workers grew to
# 10-12 GB each and the Mac ran out of memory (2026-11-03). So: a few bases cached,
# Unicorn instances closed after each capture, stubbed calls counted (not listed), and
# a guard thread that stops a worker passing --max-mem.

def memory_mb():
    """This process's memory in MB: on macOS the physical footprint (what Activity
    Monitor shows: resident + compressed, the figure that fills swap), else the
    resident size."""
    if sys.platform == "darwin":
        try:
            import ctypes
            libc = _mach()
            buf = (ctypes.c_uint32 * 128)()
            count = ctypes.c_uint32(128)
            # task_info(mach_task_self(), TASK_VM_INFO = 22, ...): phys_footprint at byte 144
            if libc.task_info(ctypes.c_uint32.in_dll(libc, "mach_task_self_"), 22, buf, ctypes.byref(count)) == 0 \
                    and count.value >= 38:
                b = bytes(buf)
                return max(struct.unpack_from("<Q", b, 144)[0], struct.unpack_from("<Q", b, 16)[0]) >> 20
        except (OSError, ValueError, AttributeError):
            pass
    else:
        try:
            with open("/proc/self/statm") as f:
                return int(f.read().split()[1]) * os.sysconf("SC_PAGE_SIZE") >> 20
        except OSError:
            pass
    try:
        return int(subprocess.run(["ps", "-o", "rss=", "-p", str(os.getpid())], capture_output=True,
                                  text=True).stdout.strip() or 0) >> 10
    except (OSError, ValueError):
        return 0


_libc = None


def _mach():
    global _libc
    if _libc is None:
        import ctypes
        _libc = ctypes.CDLL("/usr/lib/libSystem.B.dylib")
    return _libc


_current = None     # the capture this process is replaying (for the guard's message)
_peak_mb = 0        # the highest memory the guard saw


def start_memory_guard(limit_mb, interval=0.25):
    """A thread that stops this process (exit status 3) once its memory passes
    limit_mb, with a message naming the capture, instead of letting it grow."""
    import threading

    def watch():
        global _peak_mb
        while True:
            mb = memory_mb()
            _peak_mb = max(_peak_mb, mb)
            if mb > limit_mb:
                sys.stdout.flush()
                sys.stderr.write(f"\nport_replay: process {os.getpid()} uses {mb} MB, more than the limit of "
                                 f"{limit_mb} MB (--max-mem), while replaying {_current or '-'}: stopping\n")
                sys.stderr.flush()
                os._exit(3)
            time.sleep(interval)
    threading.Thread(target=watch, daemon=True, name="memory-guard").start()


# ---- captures --------------------------------------------------------------------------------
_bases = {}         # path -> Dump, most recently used last
BASE_CACHE = 3      # bases kept: captures come in run order, so the next base's parent is cached


def load_base(path):
    """A run's base dump. Chained bases share their parents' pages; only the last
    BASE_CACHE are kept (a chained base whose parent is gone loads it again)."""
    d = _bases.pop(path, None)
    if d is None:
        # A long chain (thousands of bases when every capture differs from the last
        # base in many pages) is loaded from its oldest missing parent up, so that no
        # Dump has to load its parent recursively.
        chain = []
        p = path
        while p not in _bases:
            parent = _base_parent(p)
            if parent is None:
                break
            chain.append(parent)
            p = parent
        for q in reversed(chain):
            if q not in _bases:
                _bases[q] = Dump(q)
                while len(_bases) > BASE_CACHE:
                    del _bases[next(iter(_bases))]
        d = Dump(path)
    _bases[path] = d
    while len(_bases) > BASE_CACHE:
        del _bases[next(iter(_bases))]
    return d


def _base_parent(path):
    """The parent of a chained base ("BASD", u32 N: base_N.dump next to it), else None."""
    with open(path, "rb") as f:
        gz = f.read(2) == b"\x1f\x8b"
    with (gzip.open(path) if gz else open(path, "rb")) as f:
        head = f.read(12)
        if head[:8] != b"PONRPAG1":
            return None
        f.read(8 * u32(head, 8))
        mark = f.read(8)
    if mark[:4] != b"BASD":
        return None
    return os.path.join(os.path.dirname(os.path.abspath(path)), f"base_{u32(mark, 4)}.dump")


class Dump:
    """A page dump of port/host/replay.c: ranges in use and {page address: bytes}.
    A delta dump ("BASE" after the ranges) takes the pages it does not list from
    the run's base.dump (in the parent folder)."""

    def __init__(self, path, ref=None):
        """ref(page address) -> the page an "XOR1" dump's records are XOR-ed with."""
        with open(path, "rb") as f:
            gz = f.read(2) == b"\x1f\x8b"
        data = (gzip.open(path) if gz else open(path, "rb")).read()
        if data[:8] != b"PONRPAG1":
            raise SystemExit(f"{path}: not a replay dump")
        n = u32(data, 8)
        self.ranges = [(u32(data, 12 + 8 * i), u32(data, 16 + 8 * i)) for i in range(n)]
        self.pages = {}
        mv = memoryview(data)
        o = 12 + 8 * n
        xor_ref = None
        if data[o:o + 4] == b"BASD":
            # A chained base: the previous base's pages (within these ranges), then
            # the pages that differ, stored XOR the previous base's page.
            parent = load_base(os.path.join(os.path.dirname(os.path.abspath(path)), f"base_{u32(data, o + 4)}.dump"))
            o += 8
            rs = merge(self.ranges)
            starts = [r[0] for r in rs]
            for a, pg in parent.pages.items():
                i = bisect.bisect_right(starts, a) - 1
                if i >= 0 and a < rs[i][1]:
                    self.pages[a] = pg
            xor_ref = parent.pages.get
        elif data[o:o + 4] == b"XOR1":
            o += 4
            xor_ref = ref
        elif data[o:o + 4] in (b"BASE", b"BAS2", b"BAS3"):
            run_dir = os.path.dirname(os.path.dirname(os.path.abspath(path)))
            if data[o:o + 4] in (b"BAS2", b"BAS3"):
                bpath = os.path.join(run_dir, f"base_{u32(data, o + 4)}.dump")
                if data[o:o + 4] == b"BAS3":
                    xor_ref = "base"
                o += 8
            else:
                bpath = os.path.join(run_dir, "base.dump")
                o += 4
            base = load_base(bpath)
            rs = merge(self.ranges)
            starts = [r[0] for r in rs]
            for a, pg in base.pages.items():
                i = bisect.bisect_right(starts, a) - 1
                if i >= 0 and a < rs[i][1]:
                    self.pages[a] = pg
        while o + 4 <= len(data):
            a = u32(data, o)
            if a == 0xFFFFFFFF:
                break
            page = mv[o + 4:o + 4 + PAGE]
            if xor_ref is not None:
                r = base.pages.get(a) if xor_ref == "base" else xor_ref(a)
                if r is not None:
                    page = (int.from_bytes(page, "little") ^ int.from_bytes(r, "little")).to_bytes(PAGE, "little")
            if page == ZERO and xor_ref is not None and xor_ref != "base" and a in self.pages:
                del self.pages[a]          # (a chained base: the page became zero)
            else:
                self.pages[a] = page
            o += 4 + PAGE
        else:
            print(f"warning: {path} is truncated (the run stopped during the capture?)")


class Capture:
    def __init__(self, path):
        self.path = path
        self.meta = {}
        for line in open(os.path.join(path, "meta.txt")):
            k, _, v = line.rstrip("\n").partition("=")
            self.meta[k] = v
        if self.meta.get("done") != "1":
            raise ValueError(f"{path}: the capture has no exit state (the call never returned)")
        self.addr = int(self.meta["addr"], 16)
        self.sig = self.meta["sig"]
        self.args = [int(self.meta[f"arg{i}"], 16) for i in range(len(self.sig))]
        self.pre = Dump(os.path.join(path, "pre.dump"))
        self.post = Dump(os.path.join(path, "post.dump"), lambda a: self.pre.pages.get(a, ZERO))
        self.sp = int(self.meta["sp"], 16)
        self.stack_lo = int(self.meta["stack_lo"], 16)
        self.stack_hi = int(self.meta["stack_hi"], 16)

    def port_after(self, page):
        p = self.post.pages.get(page)
        if p is None:
            p = self.pre.pages.get(page, ZERO)
        return p

    def port_before(self, page):
        return self.pre.pages.get(page, ZERO)

    def port_rand_seed(self, max_steps=1 << 20):
        if not hasattr(self, "_rand_seed"):
            self._rand_seed = self._find_rand_seed(max_steps)
        return self._rand_seed

    def _find_rand_seed(self, max_steps):
        """(address, seed at entry, seed at exit, draws) of the port's rand seed if the
        call drew random numbers: the first word of a 16-byte heap block (port/host/crt/crt.c's
        thread data) whose exit value is the entry value advanced by LIBCMT's generator."""
        magic = struct.pack("<I", HEAP_MAGIC)
        for page in sorted(self.post.pages):
            after, before = bytes(self.post.pages[page]), bytes(self.port_before(page))
            for o in range(16, PAGE, 16):
                if after[o:o + 4] == before[o:o + 4] or before[o - 16:o - 12] != magic or u32(before, o - 12) != 16:
                    continue
                x, want = u32(before, o), u32(after, o)
                for k in range(1, max_steps):
                    x = (x * 214013 + 2531011) & 0xFFFFFFFF
                    if x == want:
                        return page + o, u32(before, o), want, k
        return None

    def heap_changes(self):
        """The port's heap headers (port/host/memory.c: magic, usable size, block start,
        class) that the call changed: [(header address, usable size, header bytes at
        exit, new)]. new: a block the call allocated (no header there at entry)."""
        out = []
        magic = struct.pack("<I", HEAP_MAGIC)
        for page in sorted(self.post.pages):
            after = bytes(self.post.pages[page])
            before = bytes(self.port_before(page))
            for o in range(0, PAGE, 16):
                was, now = before[o:o + 4] == magic, after[o:o + 4] == magic
                if (was or now) and before[o:o + 16] != after[o:o + 16]:
                    out.append((page + o, u32(after, o + 4) if now else 0, after[o:o + 16], now and not was))
        return out


# ---- the build: names, signatures, host functions -----------------------------------------------
class Build:
    def __init__(self, path):
        self.path = path
        self.table = {}
        for line in open(os.path.join(path, "table.tsv")):
            a, export, ir = line.rstrip("\n").split("\t")
            self.table[int(a, 16)] = ir
        names = {}
        for line in open(os.path.join(path, "names.tsv")):
            a, _, n = line.rstrip("\n").partition("\t")
            names[int(a, 16)] = n
        # Original data the reconstruction names (bind.tsv: IR name, "data", address).
        bind = os.path.join(path, "bind.tsv")
        if os.path.exists(bind):
            for line in open(bind):
                f = line.rstrip("\n").split("\t")
                if len(f) >= 3 and f[1] == "data":
                    a = int(f[2], 16)
                    if a not in names:
                        m = re.match(r"^\??([^@?]+)", f[0])
                        names[a] = m.group(1) if m else f[0]
        self.names = names
        self.name_addrs = sorted(names)
        # Library functions the port replaces by host functions.
        self.imports = {}
        sec = None
        for line in open(os.path.join(path, "report.txt")):
            if line.startswith("== "):
                sec = line
                continue
            m = re.match(r"^  0x([0-9A-F]{8}) (\S+)", line)
            if m and sec and sec.startswith("== import (") and "no original address" not in sec:
                a = int(m.group(1), 16)
                if a != PURECALL:
                    self.imports.setdefault(a, m.group(2))
        self.custom = {}
        for row in config.rows(ROOT, "custom_conventions.tsv"):
            if len(row) >= 2 and row[0].startswith("0x"):
                regs, _, ret = row[1].partition("->")
                self.custom[int(row[0], 16)] = ([r for r in regs.split(",") if r], ret or None)
        self._sigs = {}
        self.types = {}     # IR struct types seen in llvm-extract outputs: name -> body

    def size_align(self, ty):
        """(size, alignment) of an IR type on i386 (MSVC data layout)."""
        ty = ty.strip()
        simple = {"i1": (1, 1), "i8": (1, 1), "i16": (2, 2), "i32": (4, 4), "float": (4, 4), "ptr": (4, 4),
                  "i64": (8, 8), "double": (8, 8)}
        if ty in simple:
            return simple[ty]
        if ty.startswith("%"):
            body = self.types.get(ty)
            if body is None or body == "opaque":
                raise SystemExit(f"type {ty}: no layout")
            return self.size_align(body)
        m = re.match(r"^\[(\d+) x (.*)\]$", ty)
        if m:
            n, (sz, al) = int(m.group(1)), self.size_align(m.group(2))
            return n * sz, al
        m = re.match(r"^<(\d+) x (.*)>$", ty)
        if m:
            n, (sz, _al) = int(m.group(1)), self.size_align(m.group(2))
            return n * sz, n * sz
        packed = ty.startswith("<{")
        if ty.startswith("{") or packed:
            inner = ty[2:-2] if packed else ty[1:-1]
            fields, depth, cur = [], 0, ""
            for ch in inner:
                if ch in "{[<(":
                    depth += 1
                elif ch in "}]>)":
                    depth -= 1
                if ch == "," and depth == 0:
                    fields.append(cur)
                    cur = ""
                else:
                    cur += ch
            if cur.strip():
                fields.append(cur)
            off, maxal = 0, 1
            for f in fields:
                sz, al = self.size_align(f)
                if packed:
                    al = 1
                off = (off + al - 1) // al * al + sz
                maxal = max(maxal, al)
            return (off + maxal - 1) // maxal * maxal, maxal
        raise SystemExit(f"type {ty}: unknown layout")

    def name(self, a):
        n = self.names.get(a)
        if n is not None:
            return n
        i = bisect.bisect_right(self.name_addrs, a) - 1
        if i >= 0 and a - self.name_addrs[i] < 0x1000:
            b = self.name_addrs[i]
            return f"{self.names[b]}+0x{a - b:X}"
        return f"0x{a:08X}"

    def signature(self, a):
        """The i386 IR definition: (cc, return type, [(type, attributes)])."""
        if a in self._sigs:
            return self._sigs[a]
        ir = self.table.get(a)
        if ir is None:
            raise SystemExit(f"0x{a:08X}: not in table.tsv")
        res = subprocess.run(f"{LLVM}/llvm-extract --func='{ir}' {self.path}/game.i386.bc -o - | {LLVM}/llvm-dis",
                             shell=True, capture_output=True, text=True)
        line = next((ln for ln in res.stdout.splitlines() if ln.startswith("define ")), None)
        for ln in res.stdout.splitlines():
            m = re.match(r"^(%[\w.\"$:<>-]+) = type (.*)$", ln)
            if m:
                self.types[m.group(1)] = m.group(2).strip()
        if line is None:
            raise SystemExit(f"0x{a:08X}: no definition of {ir} in game.i386.bc\n{res.stderr}")
        head, _, rest = line.partition(' @"' if ' @"' in line else " @")
        cc = next((c for c in ("x86_thiscallcc", "x86_stdcallcc", "x86_fastcallcc", "x86_vectorcallcc")
                   if c in head.split()), "cdecl")
        ret = head.split()[-1]
        params_text = rest[rest.index("(") + 1:]
        depth, cur, params = 0, "", []
        for ch in params_text:
            if ch == "(":
                depth += 1
            elif ch == ")":
                if depth == 0:
                    break
                depth -= 1
            if ch == "," and depth == 0:
                params.append(cur.strip())
                cur = ""
            else:
                cur += ch
        if cur.strip():
            params.append(cur.strip())
        out = []
        for p in params:
            toks = p.split()
            out.append((toks[0], p))
        self._sigs[a] = (cc.replace("x86_", "").replace("cc", ""), ret, out)
        return self._sigs[a]


# ---- the replay ---------------------------------------------------------------------------------
def gdt_entry(base, limit, access, flags):
    return struct.pack("<HHBBBB", limit & 0xFFFF, base & 0xFFFF, (base >> 16) & 0xFF, access,
                       ((limit >> 16) & 0xF) | (flags << 4), (base >> 24) & 0xFF)


def x87_value(reg):
    mantissa, se = reg
    sign, exp = se >> 15, se & 0x7FFF
    if exp == 0x7FFF:
        v = float("nan") if mantissa & ((1 << 63) - 1) else float("inf")
    elif mantissa == 0:
        v = 0.0
    else:
        try:
            v = math.ldexp(mantissa, exp - 16383 - 63)
        except OverflowError:
            v = float("inf")
    return -v if sign else v


class Kernel:
    """Kernel imports: thunk slots, names, conventions."""

    def __init__(self):
        from xbe import Xbe
        names = {}
        for line in open(os.path.join(ROOT, "config", "xboxkrnl_exports.tsv")):
            if line[:1].isdigit():
                o, n = line.rstrip("\n").split("\t")
                names[int(o)] = n
        sigs = {}
        for row in config.rows(ROOT, "kernel_signatures.tsv"):
            if len(row) >= 3 and row[2].isdigit():
                sigs[row[0]] = (row[1], int(row[2]))
        xbe = Xbe(open(os.path.join(ROOT, "extracted", "disc", "default.xbe"), "rb").read())
        self.slots = []                       # (slot address, ordinal, name, kind, stack bytes)
        for slot, ordinal in xbe.kernel_imports():
            name = names.get(ordinal, f"ordinal{ordinal}")
            kind, n = sigs.get(name, ("stdcall", 0))
            self.slots.append((slot, ordinal, name, kind, n))
        self.by_ordinal = {o: (name, kind, n) for _s, o, name, kind, n in self.slots}


class Replay:
    def __init__(self, cap, build, kernel, limit, trace_calls=False, stack_fill=0, max_stubs=100_000):
        self.cap, self.build, self.kernel = cap, build, kernel
        self.limit = limit
        self.stubbed = {}          # name -> [calls, [(args, result) of the first 3]]
        self.stub_calls = 0
        self.max_stubs = max_stubs
        self.lazy = []             # pages mapped on first access (not in the capture)
        self.bump = BUMP_LO
        self.allocs = []           # (address, size)
        self.alloc_size = {}
        self.paired = 0
        self.freed = {}            # usable size -> [(header, usable, header bytes)]: blocks freed during the call
        self.port_blocks = [(h, usable, hdr) for h, usable, hdr, new in cap.heap_changes() if new]
        self.port_order = port_alloc_order(cap, self.port_blocks)
        self.error = None
        self.blocks = 0
        self.trace_calls = trace_calls
        self.called = {}
        uc = self.uc = Uc(UC_ARCH_X86, UC_MODE_32)

        # The captured memory: each range in use, its non-zero pages.
        self.mapped = []
        for lo, hi in merge(cap.pre.ranges):
            uc.mem_map(lo, hi - lo)
            self.mapped.append((lo, hi))
        for a in sorted(cap.pre.pages):
            uc.mem_write(a, bytes(cap.pre.pages[a]))
        for lo, size in ((BUMP_LO, BUMP_SIZE), (KTRAP, 0x2000), (SENTINEL, 0x2000), (KPCR, 0x2000),
                         (STACK_LO, STACK_SIZE)):
            uc.mem_map(lo, size)
        uc.mem_write(SENTINEL, b"\xF4" * PAGE)
        if stack_fill:
            # A second run with another fill shows which results come from
            # uninitialised stack memory (garbage in both builds).
            uc.mem_write(STACK_LO, bytes([stack_fill]) * STACK_SIZE)
        uc.mem_write(KTRAP, b"\xF4" * 0x2000)
        # Kernel function imports: their slots point at trap addresses (the port's
        # copy of the XBE holds the raw 0x80000000|ordinal values).
        self.slot_bytes = {}
        for slot, ordinal, _name, kind, _n in kernel.slots:
            if kind != "data":
                self.slot_bytes[slot] = bytes(uc.mem_read(slot, 4))
                uc.mem_write(slot, struct.pack("<I", KTRAP + 4 * ordinal))
        for a, v in CRT_INIT.items():
            self.slot_bytes[a] = bytes(uc.mem_read(a, 4))
            uc.mem_write(a, struct.pack("<I", v))
        # The original's thread data, seeded with the port's rand seed (when the call drew).
        self.rand = cap.port_rand_seed()
        uc.mem_write(KPCR + 0x28, struct.pack("<I", FAKE_KTHREAD))     # KTHREAD, TlsData (+0x28) 0
        ptd = bytearray(0x88)
        struct.pack_into("<IiI", ptd, 0, int(cap.meta.get("thread", "0")), -1, 0)
        struct.pack_into("<I", ptd, 0x14, self.rand[1] if self.rand else 1)
        struct.pack_into("<I", ptd, 0x54, 0x002E8A00)
        uc.mem_write(FAKE_PTD, bytes(ptd))
        self.slot_bytes[PTD_SLOT] = bytes(uc.mem_read(PTD_SLOT, 4))
        uc.mem_write(PTD_SLOT, struct.pack("<I", FAKE_PTD))
        # Flat segments, FS -> a zeroed fake KPCR.
        gdt = bytes(8) + gdt_entry(0, 0xFFFFF, 0x9A, 0xC) + gdt_entry(0, 0xFFFFF, 0x92, 0xC) \
            + gdt_entry(KPCR, 0xFFFFF, 0x92, 0xC)
        uc.mem_write(GDT_ADDR, gdt)
        uc.reg_write(UC_X86_REG_GDTR, (0, GDT_ADDR, len(gdt) - 1, 0))
        uc.reg_write(UC_X86_REG_CS, 0x08)
        for reg in (UC_X86_REG_DS, UC_X86_REG_ES, UC_X86_REG_SS, UC_X86_REG_GS):
            uc.reg_write(reg, 0x10)
        uc.reg_write(UC_X86_REG_FS, 0x18)
        uc.reg_write(UC_X86_REG_CR0, (uc.reg_read(UC_X86_REG_CR0) & ~0x4) | 0x2)
        uc.reg_write(UC_X86_REG_CR4, uc.reg_read(UC_X86_REG_CR4) | 0x600)
        # A game thread's FPU: 53-bit precision, exceptions masked (the CRT's
        # _controlfp(_PC_53)); SSE exceptions masked, round to nearest.
        uc.reg_write(UC_X86_REG_FPCW, 0x027F)
        uc.reg_write(UC_X86_REG_MXCSR, 0x1F80)

        self.stubs = dict(build.imports)
        if trace_calls:
            uc.hook_add(UC_HOOK_BLOCK, self._on_block)    # every block (counts calls; slower)
        else:
            # Ranged hooks only: Unicorn runs the code between them without calling Python.
            for a in self.stubs:
                uc.hook_add(UC_HOOK_CODE, self._on_stub, None, a, a)
            uc.hook_add(UC_HOOK_BLOCK, self._on_block, None, 0, CODE_LO - 1)
            uc.hook_add(UC_HOOK_BLOCK, self._on_block, None, CODE_HI, 0xFFFFFFFF)
        uc.hook_add(UC_HOOK_MEM_READ_UNMAPPED | UC_HOOK_MEM_WRITE_UNMAPPED, self._on_unmapped)
        uc.hook_add(UC_HOOK_MEM_FETCH_UNMAPPED, self._on_fetch_unmapped)
        uc.hook_add(UC_HOOK_INTR, self._on_intr)

    # -- hooks --
    def _on_unmapped(self, uc, access, address, size, value, user):
        for page in range(address & ~(PAGE - 1), ((address + max(size, 1) - 1) & ~(PAGE - 1)) + PAGE, PAGE):
            try:
                uc.mem_map(page, PAGE)       # the port reads zeros there (all 4 GB are guest memory)
            except UcError:
                continue
            self.lazy.append((page, uc.reg_read(UC_X86_REG_EIP), "write" if access == UC_MEM_WRITE_UNMAPPED else "read"))
        return True

    def _on_fetch_unmapped(self, uc, access, address, size, value, user):
        self.error = f"execution at unmapped 0x{address:08X}"
        return False

    def _on_intr(self, uc, intno, user):
        self.error = f"interrupt {intno} at 0x{uc.reg_read(UC_X86_REG_EIP):08X}"
        uc.emu_stop()

    def _on_stub(self, uc, address, size, user):
        self._stub(address)

    def _on_block(self, uc, address, size, user):
        self.blocks += 1
        if CODE_LO <= address < CODE_HI:
            if address in self.stubs:
                self._stub(address)
            elif self.trace_calls and address in self.build.table:
                self.called[address] = self.called.get(address, 0) + 1
            return
        if address == SENTINEL:
            uc.emu_stop()
        elif KTRAP <= address < KTRAP + 0x2000:
            self._kernel((address - KTRAP) // 4)
        else:
            self.error = f"execution outside the code at 0x{address:08X}"
            uc.emu_stop()

    def _read(self, a, n):
        return bytes(self.uc.mem_read(a, n))

    def _arg(self, i):
        return u32(self._read(self.uc.reg_read(UC_X86_REG_ESP) + 4 + 4 * i, 4))

    def _return(self, eax, pop):
        uc = self.uc
        esp = uc.reg_read(UC_X86_REG_ESP)
        ret = u32(self._read(esp, 4))
        uc.reg_write(UC_X86_REG_EAX, eax & 0xFFFFFFFF)
        uc.reg_write(UC_X86_REG_ESP, esp + 4 + pop)
        uc.reg_write(UC_X86_REG_EIP, ret)

    def _alloc(self, size, align=16):
        # The block the port's own call allocated for this request, so that both
        # builds hold the same pointers (its header as the port wrote it): the next
        # one of the request's size class in the port allocator's order, else the
        # smallest that fits.
        # A block of the request's class that the call freed earlier comes first: the
        # port's allocator pushes a freed block onto its class's free list and pops the
        # most recent one (port/host/memory.c), so e.g. a string's free-then-malloc gets
        # the same block back (no header appears there, so it is not in port_blocks).
        reuse = self.freed.get(port_usable(size, align)) if align <= 16 else None
        if reuse:
            h, _usable, hdr = reuse.pop()
            self.uc.mem_write(h, hdr)
            self.allocs.append((h + 16, size))
            self.alloc_size[h + 16] = size
            self.paired += 1
            return h + 16
        order = self.port_order.get(port_usable(size, align))
        fits = [b for b in self.port_blocks if b[1] >= size and not (b[0] + 16) % align]
        pick = order[0] if order else min(fits, key=lambda b: (b[1], b[0])) if fits else None
        if pick is not None:
            h, usable, hdr = pick
            if pick in self.port_blocks:
                self.port_blocks.remove(pick)
            for lst in self.port_order.values():
                if pick in lst:
                    lst.remove(pick)
            for page in range(h & ~(PAGE - 1), ((h + 16 + max(size, 1) - 1) & ~(PAGE - 1)) + PAGE, PAGE):
                if not any(lo <= page < hi for lo, hi in self.mapped) and \
                        not any(pg == page for pg, _e, _k in self.lazy):
                    self.uc.mem_map(page, PAGE)
                    self.uc.mem_write(page, bytes(self.cap.port_before(page)))
                    self.mapped.append((page, page + PAGE))
            self.uc.mem_write(h, hdr)
            self.allocs.append((h + 16, size))
            self.alloc_size[h + 16] = size
            self.paired += 1
            return h + 16
        a = (self.bump + align - 1) & ~(align - 1)
        if a + size > BUMP_LO + BUMP_SIZE:
            return 0
        self.bump = a + max(size, 1)
        self.allocs.append((a, size))
        self.alloc_size[a] = size
        return a

    def _freed_push(self, p):
        """A small block of the port's heap (16-byte aligned: the header right before
        it, the block starting there) freed by the call: reusable by a later
        allocation of its class (see _alloc)."""
        try:
            hdr = self._read(p - 16, 16)
        except UcError:
            return
        if u32(hdr) == HEAP_MAGIC and u32(hdr, 8) == p - 16 and u32(hdr, 12) != 0xFFFFFFFF:
            self.freed.setdefault(u32(hdr, 4), []).append((p - 16, u32(hdr, 4), hdr))

    def _old_size(self, p):
        if p in self.alloc_size:
            return self.alloc_size[p]
        try:
            h = self._read(p - 16, 8)
            if u32(h) == HEAP_MAGIC:
                return u32(h, 4)
        except UcError:
            pass
        return 0

    def _note_stub(self, name, args, result):
        rec = self.stubbed.get(name)
        if rec is None:
            rec = self.stubbed[name] = [0, []]
        rec[0] += 1
        if len(rec[1]) < 3:
            rec[1].append((args, result))
        self.stub_calls += 1
        if self.stub_calls >= self.max_stubs and not self.error:
            # A thread's wait loop on host state (files, events, the GPU): it would
            # only spin until the instruction limit.
            self.error = f"{self.stub_calls} stubbed calls (a loop waiting on host state?)"
            self.uc.emu_stop()

    def close(self):
        """Free Unicorn's memory now (the instance and its hooks form a cycle with
        this object that only a full garbage collection would free)."""
        uc, self.uc = self.uc, None
        if uc is not None:
            fin = getattr(uc, "_Uc__finalizer", None)
            if fin is not None:
                fin()                               # uc_close: guest memory, translated code
            getattr(uc, "_callbacks", {}).clear()

    def _stub(self, a):
        name = self.stubs[a]
        args = [self._arg(i) for i in range(4)]
        kind = ALLOC.get(a)
        if kind in ("malloc", "_nh_malloc"):
            r = self._alloc(args[0])
            self._note_stub(kind, args[:1], r)
            return self._return(r, 0)
        if kind in ("_aligned_malloc", "_aligned_offset_malloc"):
            r = self._alloc(args[0], max(args[1], 16) if args[1] and not args[1] & (args[1] - 1) else 16)
            self._note_stub(kind, args[:2], r)
            return self._return(r, 0)
        if kind in ("free", "_aligned_free"):
            if kind == "free" and args[0]:
                self._freed_push(args[0])
            self._note_stub(kind, args[:1], 0)
            return self._return(0, 0)
        if kind == "realloc":
            r = self._alloc(args[1]) if args[1] else 0
            if r and args[0]:
                n = min(self._old_size(args[0]), args[1])
                self.uc.mem_write(r, self._read(args[0], n))
            self._note_stub(kind, args[:2], r)
            return self._return(r, 0)
        pop = ret_bytes(self.uc, a)
        r = 0
        if name == "GetCurrentThreadId":
            r = int(self.cap.meta.get("thread", "0"))     # the capturing thread's id, as the port answered
        self._note_stub(name, args[:max(pop // 4, 2)], r)
        self._return(r, pop)

    def _kernel(self, ordinal):
        name, kind, n = self.kernel.by_ordinal.get(ordinal, (f"ordinal{ordinal}", "stdcall", 0))
        self._note_stub(f"kernel {name}", [self._arg(i) for i in range(max(n // 4, 1))], 0)
        self._return(0, n if kind in ("stdcall", "fastcall") else 0)

    # -- the call --
    def run(self):
        cap, build, uc = self.cap, self.build, self.uc
        cc, ret, params = build.signature(cap.addr)
        variadic = bool(params) and params[-1][0] == "..."
        if variadic:
            # wasm32 passes the variable arguments as a pointer to a buffer in the
            # caller's frame (the last argument); x86 has them on the stack.
            params = params[:-1] + [("...", "...")]
        if len(params) != len(cap.args):
            raise SystemExit(f"0x{cap.addr:08X}: {len(params)} IR parameters, {len(cap.args)} captured arguments")
        custom_regs, custom_ret = build.custom.get(cap.addr, ([], None))
        regs, stack = {}, []
        inreg = [UC_X86_REG_ECX, UC_X86_REG_EDX]
        for i, ((ty, text), v, s) in enumerate(zip(params, cap.args, cap.sig)):
            if "inalloca" in text:
                raise SystemExit(f"0x{cap.addr:08X}: argument {i} is passed with inalloca ({text}): not supported")
            if ty == "...":
                # (4-byte variable arguments as they are; a double after an int would sit
                # 8-aligned in the wasm buffer: not handled)
                try:
                    data = bytes(uc.mem_read(v & 0xFFFFFFFF, 64))
                except UcError:
                    data = bytes(64)    # no variable arguments (the port passed NULL)
                stack += [u32(data, o) for o in range(0, 64, 4)]
                continue
            m = re.search(r"byval\((%[^)]+|[^)]+)\)", text)
            if m:
                # By value: the x86 caller copies the struct onto the stack; the port
                # passes a pointer to its copy (in the captured memory).
                size, _al = build.size_align(m.group(1))
                data = bytes(uc.mem_read(v & 0xFFFFFFFF, size)) + bytes(-size % 4)
                stack += [u32(data, o) for o in range(0, len(data), 4)]
                continue
            if i < len(custom_regs):
                regs[REGS[custom_regs[i]]] = v
            elif cc == "thiscall" and i == 0:
                regs[UC_X86_REG_ECX] = v
            elif cc == "fastcall" and " inreg " in f" {text} " and inreg:
                regs[inreg.pop(0)] = v
            elif s in "Id":
                stack += [v & 0xFFFFFFFF, v >> 32]
            else:
                stack.append(v & 0xFFFFFFFF)
        esp = STACK_TOP
        for w in reversed(stack):
            esp -= 4
            uc.mem_write(esp, struct.pack("<I", w))
        esp -= 4
        uc.mem_write(esp, struct.pack("<I", SENTINEL))
        uc.reg_write(UC_X86_REG_ESP, esp)
        uc.reg_write(UC_X86_REG_EBP, 0)
        for r, v in regs.items():
            if r >= UC_X86_REG_XMM0:
                uc.reg_write(r, v)
            else:
                uc.reg_write(r, v & 0xFFFFFFFF)
        t0 = time.time()
        try:
            uc.emu_start(cap.addr, SENTINEL, count=self.limit)
        except UcError as e:
            self.error = self.error or f"{e} at 0x{uc.reg_read(UC_X86_REG_EIP):08X}"
        self.seconds = time.time() - t0
        for slot, b in self.slot_bytes.items():       # the captured slot/CRT values again, for the comparison
            uc.mem_write(slot, b)
        if self.rand:
            # The original's seed where the port keeps its own: equal when both drew as often.
            uc.mem_write(self.rand[0], bytes(uc.mem_read(FAKE_PTD + 0x14, 4)))
        eip = uc.reg_read(UC_X86_REG_EIP)
        if not self.error and eip != SENTINEL:
            self.error = f"stopped at 0x{eip:08X} (instruction limit {self.limit})"
        # The result as the original returns it.
        top = (uc.reg_read(UC_X86_REG_FPSW) >> 11) & 7
        self.ret = dict(eax=uc.reg_read(UC_X86_REG_EAX), edx=uc.reg_read(UC_X86_REG_EDX),
                        st0=x87_value(uc.reg_read(UC_X86_REG_FP0 + top)), xmm0=uc.reg_read(UC_X86_REG_XMM0),
                        ret_type=ret, custom_ret=custom_ret)


# port/host/memory.c's size classes: a request of `size` bytes (alignment 16) gets a
# block whose usable size is the class size - 16 (small) or the page-rounded total - 16.
_PORT_CLASSES = []
_s = 16
while _s <= 32768 and len(_PORT_CLASSES) < 48:
    _PORT_CLASSES.append(_s)
    _s = _s + 16 if _s < 128 else (_s + _s // 4 + 15) & ~15
_PORT_CLASSES[-1] = 32768


def port_usable(size, align=16):
    total = ((size or 1) + 15 & ~15) + 16 + (align if align > 16 else 0)
    for c in _PORT_CLASSES:
        if c >= total:
            return c - 16
    return ((total + PAGE - 1) & ~(PAGE - 1)) - 16


def port_alloc_order(cap, blocks):
    """{usable size: [blocks in the order the port's allocator handed them out]}: per
    class, the blocks that were on its free list at entry (their old header words
    still say this class; the first word links to the next free block) from the
    list's head on, then fresh slab blocks by address."""
    groups = {}
    for b in blocks:
        groups.setdefault(b[1], []).append(b)
    out = {}
    for usable, lst in groups.items():
        pre = {}
        for h, _u, hdr in lst:
            page = bytes(cap.port_before(h & ~(PAGE - 1)))
            pre[h] = page[h & (PAGE - 1):(h & (PAGE - 1)) + 16]
        members = [b for b in lst if u32(pre[b[0]], 4) == usable and u32(pre[b[0]], 12) == u32(b[2], 12)]
        fresh = sorted((b for b in lst if b not in members), key=lambda b: b[0])
        nxt = {b[0]: u32(pre[b[0]], 0) for b in members}
        pointed = {nxt[h] for h in nxt if nxt[h] in nxt}
        ordered, seen = [], set()
        for head in sorted(h for h in nxt if h not in pointed):
            h = head
            while h in nxt and h not in seen:
                seen.add(h)
                ordered.append(next(b for b in members if b[0] == h))
                h = nxt[h]
        ordered += sorted((b for b in members if b[0] not in seen), key=lambda b: b[0])
        out[usable] = ordered + fresh
    return out


def merge(ranges):
    out = []
    for lo, hi in sorted(ranges):
        if out and lo <= out[-1][1]:
            out[-1] = (out[-1][0], max(out[-1][1], hi))
        else:
            out.append((lo, hi))
    return out


_ret_cache = {}


def ret_bytes(uc, a):
    """Bytes a library function pops (`ret N` of its first return)."""
    if a not in _ret_cache:
        from capstone import CS_ARCH_X86, CS_MODE_32, Cs
        md = Cs(CS_ARCH_X86, CS_MODE_32)
        n, prev = 0, None
        for ins in md.disasm(bytes(uc.mem_read(a, 0x2000)), a):
            if ins.mnemonic == "ret":
                n = int(ins.op_str, 16) if ins.op_str else 0
                break
            # (int3 after `int 0x2d` is the debug service's breakpoint, e.g. in
            # OutputDebugStringA: `int 0x2d; int3; leave; ret 4`, not the end)
            if ins.mnemonic in ("int3", "hlt") and not (prev and prev.mnemonic == "int" and prev.op_str == "0x2d"):
                break
            prev = ins
        _ret_cache[a] = n
    return _ret_cache[a]


# ---- comparison ---------------------------------------------------------------------------------
def is_floatish(v):
    if v == 0 or v == 0x80000000:
        return True
    e = (v >> 23) & 0xFF
    return 0x40 <= e <= 0xBE          # about 1e-19 .. 1e19


class Diff:
    def __init__(self, lo, hi, port, orig, before, where, cap=None, other=None):
        """other: the original's bytes in the run with the other stack fill."""
        self.lo, self.hi, self.port, self.orig, self.before, self.where = lo, hi, port, orig, before, where
        self.words = []
        self.kind, self.rel = "int", math.inf
        for o in range(0, hi - lo, 4):
            p = u32(port, o) if o + 4 <= len(port) else None
            q = u32(orig, o) if o + 4 <= len(orig) else None
            b = u32(before, o) if o + 4 <= len(before) else None
            self.words.append((lo + o, p, q, b))
        diffs = [(a, p, q) for a, p, q, _b in self.words if p is not None and p != q]
        if diffs and all(is_floatish(p) and is_floatish(q) for _a, p, q in diffs):
            self.kind = "float"
            self.rel = max(abs(f32(p) - f32(q)) / max(abs(f32(p)), abs(f32(q)), 1e-30) for _a, p, q in diffs)
        elif diffs and all(BUMP_LO <= q < BUMP_LO + BUMP_SIZE for _a, _p, q in diffs):
            self.kind, self.rel = "alloc", 0.0
        if diffs and cap and all(cap.stack_lo <= p < cap.stack_hi and STACK_LO <= q < STACK_LO + STACK_SIZE
                                 for _a, p, q in diffs):
            self.kind, self.rel = "stack", 0.0      # the address of a local: each build's own stack
        if diffs and other is not None and all(u32(other, a - lo) != q for a, _p, q in diffs if a + 4 <= hi):
            self.kind, self.rel = "uninit", 0.0     # the original's value depends on its stack's old contents


def word_text(v):
    if v is None:
        return "-"
    return f"0x{v:08X} ({f32(v):.9g})" if is_floatish(v) and v not in (0,) else f"0x{v:08X}"


class Compare:
    def __init__(self, rp, tol, other=None):
        """other: the same replay with another stack fill (uninitialised data check)."""
        cap, build, uc = rp.cap, rp.build, rp.uc
        self.rp, self.tol = rp, tol
        self.other = other.uc if other else None
        self.diffs = []
        # Heap headers the port's allocator changed (allocations, frees): the
        # replay's heap functions do not write them.
        skip = [(cap.stack_lo, cap.sp), (VBLANK_COUNT, VBLANK_COUNT + 4)] + \
            [(h, h + 16) for h, _u, _hdr, _new in cap.heap_changes()]
        regions = list(rp.mapped) + [(p, p + PAGE) for p, _eip, _k in rp.lazy]
        for lo, hi in regions:
            data = bytes(uc.mem_read(lo, hi - lo))
            for a in range(lo, hi, PAGE):
                mine = data[a - lo:a - lo + PAGE]
                theirs = bytes(cap.port_after(a))
                if mine == theirs:
                    continue
                self._page_diffs(a, theirs, mine, bytes(cap.port_before(a)), skip)
        # Pages the port's call wrote outside the memory in use at entry (its own
        # allocations): the replay's allocations are elsewhere (BUMP_LO).
        self.port_new = sorted(a for a in cap.post.pages if not any(lo <= a < hi for lo, hi in regions))

    def _page_diffs(self, page, port, orig, before, skip):
        idx = [i for i in range(PAGE) if port[i] != orig[i]]
        runs = []
        for i in idx:
            a = page + i
            if any(lo <= a < hi for lo, hi in skip):
                continue
            if runs and i - runs[-1][1] <= 4:
                runs[-1][1] = i + 1
            else:
                runs.append([i, i + 1])
        for s, e in runs:
            s &= ~3
            e = (e + 3) & ~3
            other = bytes(self.other.mem_read(page + s, e - s)) if self.other else None
            d = Diff(page + s, page + e, port[s:e], orig[s:e], before[s:e], self.where(page + s), self.rp.cap, other)
            if d.kind in ("int", "float") and self.free_at_exit(page + s, page + e):
                d.kind, d.rel = "freed", 0.0        # memory the port's heap holds as free after the call
            self.diffs.append(d)

    def where(self, a):
        cap, build = self.rp.cap, self.rp.build
        if a < 0x004AB000:
            return build.name(a)
        if cap.sp <= a < cap.stack_hi:
            return f"caller's frame (shadow stack sp+0x{a - cap.sp:X})"
        if 0x00500000 <= a < 0x01000000:
            return f"module data 0x{a:08X}"
        blk = self.heap_block(a)
        if blk:
            start, size, vt = blk
            what = f" {build.name(vt)}" if vt and CODE_LO <= vt < 0x004AB000 else ""
            kind = "contiguous block" if a >= 0x80000000 else "heap block"
            return f"{kind} 0x{start:08X} (0x{size:X} bytes{what})+0x{a - start:X}"
        return f"contiguous memory 0x{a:08X}" if a >= 0x80000000 else f"0x{a:08X}"

    def free_at_exit(self, lo, hi):
        """Whether [lo, hi) lies in a small block of the port's heap that is free when
        the call returns: port/host/memory.c's free_in() clears the magic and links the
        block into its class's free list through its first word (the header's), the
        rest of the header stays (usable size, block start = the header, class). Such
        memory holds whatever the last user left (e.g. a temporary buffer the call
        allocated and freed, which the original's replay got elsewhere)."""
        cap = self.rp.cap
        h = (lo - 16) & ~15
        for _ in range(_PORT_CLASSES[-1] // 16 + 1):
            page = h & ~(PAGE - 1)
            data = cap.port_after(page)
            o = h - page
            if u32(data, o) == HEAP_MAGIC:
                return False
            c = u32(data, o + 12)
            if u32(data, o + 8) == h and c < len(_PORT_CLASSES) and u32(data, o + 4) == _PORT_CLASSES[c] - 16:
                return h + 16 <= lo and hi <= h + _PORT_CLASSES[c]
            h -= 16
        return False

    def heap_block(self, a):
        cap = self.rp.cap
        h = (a - 16) & ~15
        for _ in range(0x10000):
            page = h & ~(PAGE - 1)
            data = cap.port_before(page)
            o = h - page
            if u32(data, o) == HEAP_MAGIC:
                size = u32(data, o + 4)
                if h + 16 <= a < h + 16 + size:
                    vt = u32(cap.port_before((h + 16) & ~(PAGE - 1)), (h + 16) & (PAGE - 1))
                    return h + 16, size, vt
                return None
            h -= 16
        return None


# ---- report -------------------------------------------------------------------------------------
def compare_return(cap, rp, tol=1e-5):
    rt, r = cap.meta.get("ret_type"), rp.ret
    port = int(cap.meta.get("ret", "0"), 16)
    ty = r["ret_type"]
    if rt == "v":
        return None, "void"
    if r["custom_ret"] == "xmm0":
        orig = r["xmm0"] & 0xFFFFFFFF
        return (port & 0xFFFFFFFF) == orig, f"port {word_text(port)}, original xmm0 {word_text(orig)}"
    if ty in ("float", "double"):
        pv = f32(port) if rt == "f" else f64(port)
        ov = r["st0"]
        if rt == "f":
            try:
                ov_r = struct.unpack("<f", struct.pack("<f", ov))[0]
            except OverflowError:
                ov_r = math.copysign(math.inf, ov)
        else:
            ov_r = ov
        ok = pv == ov_r or (math.isnan(pv) and math.isnan(ov))
        rel = abs(pv - ov) / max(abs(pv), abs(ov), 1e-30) if not (math.isnan(pv) or math.isnan(ov)) else 0.0
        if not ok and rel <= tol:
            ok = "rounding"
        return ok, f"port {pv!r}, original ST0 {ov!r} (relative difference {rel:.3g})"
    if ty in ("i1", "i8"):
        return (port & 0xFF) == (r["eax"] & 0xFF), f"port 0x{port & 0xFF:X}, original AL 0x{r['eax'] & 0xFF:X}"
    if ty == "i16":
        return (port & 0xFFFF) == (r["eax"] & 0xFFFF), f"port 0x{port & 0xFFFF:X}, original AX 0x{r['eax'] & 0xFFFF:X}"
    if ty == "i64":
        orig = r["eax"] | (r["edx"] << 32)
        return port == orig, f"port 0x{port:X}, original EDX:EAX 0x{orig:X}"
    return (port & 0xFFFFFFFF) == r["eax"], f"port 0x{port & 0xFFFFFFFF:X}, original EAX 0x{r['eax']:X}"


def report(cap, rp, cmp, top, out, words=8):
    p = lambda *a: print(*a, file=out)  # noqa: E731
    m = cap.meta
    p(f"== {os.path.basename(cap.path)}: 0x{cap.addr:08X} {m.get('name')} call {m.get('call')} "
      f"(thread {m.get('thread')})")
    cc, ret, params = rp.build.signature(cap.addr)
    args = ", ".join(f"{word_text(v) if s == 'i' else repr(f32(v)) if s == 'f' else hex(v)}"
                     for v, s in zip(cap.args, cap.sig))
    p(f"   {cc}({args}) -> {ret}; replay {f'{rp.blocks} blocks, ' if rp.blocks else ''}{rp.seconds:.2f} s"
      f"{'; ERROR: ' + rp.error if rp.error else ''}")
    if m.get("interleaved") == "1":
        p("   interleaved: another guest thread ran during the call (it blocked); its writes are in the port's "
          "exit state too")
    ok, text = compare_return(cap, rp, cmp.tol)
    p(f"   return: {'rounding' if ok == 'rounding' else 'same' if ok else 'DIFFERENT' if ok is False else '-'}: {text}")
    if rp.stubbed:
        p(f"   stubbed calls: " + ", ".join(f"{n} x{v[0]}" for n, v in rp.stubbed.items()))
        for name, (_n, calls) in rp.stubbed.items():
            if not name.startswith(("malloc", "free", "_aligned", "realloc", "_nh")):
                for args, r in calls[:3]:
                    p(f"      {name}({', '.join(hex(x) for x in args)})")
    if rp.lazy:
        p(f"   memory outside the capture touched (zero pages, as in the port): " +
          ", ".join(f"0x{pg:08X} ({k} at 0x{eip:08X})" for pg, eip, k in rp.lazy[:8]) +
          (f" and {len(rp.lazy) - 8} more" if len(rp.lazy) > 8 else ""))
    if rp.allocs:
        p(f"   allocations: {len(rp.allocs)} in the replay, {rp.paired} of them given the block the port's call "
          f"allocated" + (f"; {len(rp.allocs) - rp.paired} at 0x{BUMP_LO:08X}+" if len(rp.allocs) > rp.paired else ""))
    if cmp.port_new:
        p(f"   the port wrote {len(cmp.port_new)} pages outside the memory in use at entry")
    real = [d for d in cmp.diffs if d.kind == "int" or (d.kind == "float" and d.rel > cmp.tol)]
    rounding = [d for d in cmp.diffs if d.kind == "float" and d.rel <= cmp.tol]
    allocs = [d for d in cmp.diffs if d.kind == "alloc"]
    benign = [d for d in cmp.diffs if d.kind in ("stack", "uninit", "freed")]
    nfreed = sum(d.kind == "freed" for d in benign)
    p(f"   memory: {len(real)} differences beyond rounding, {len(rounding)} rounding (relative <= {cmp.tol:g}), "
      f"{len(allocs)} allocation addresses, {sum(d.kind == 'stack' for d in benign)} stack addresses, "
      f"{sum(d.kind == 'uninit' for d in benign)} uninitialised" + (f", {nfreed} in blocks free after the call" if nfreed else ""))
    real.sort(key=lambda d: (d.kind != "int", -d.rel if d.kind == "float" else 0, d.lo))
    for d in real[:top] + rounding[:max(0, min(5, top - len(real)))] + benign[:max(0, min(6, top - len(real)))]:
        tag = "INT  " if d.kind == "int" else f"rel {d.rel:.2g}" if d.kind == "float" else d.kind
        p(f"   [{tag:>9}] 0x{d.lo:08X} {d.hi - d.lo:3d} bytes  {d.where}")
        shown = [w for w in d.words if w[1] != w[2]]
        for a, pv, ov, bv in shown[:words]:
            p(f"        0x{a:08X}: port {word_text(pv)}  original {word_text(ov)}  (before {word_text(bv)})")
        if len(shown) > words:
            p(f"        ... {len(shown) - words} more words")
    if len(real) > top:
        p(f"   ... {len(real) - top} more")
    if rp.called:
        p("   functions run (original code): " + ", ".join(
            f"{rp.build.name(a)} x{n}" for a, n in sorted(rp.called.items(), key=lambda kv: -kv[1])[:40]))
    return dict(capture=os.path.basename(cap.path), addr=f"0x{cap.addr:08X}", name=m.get("name"),
                error=rp.error, ret_same=ok, ret=text, real=len(real), rounding=len(rounding),
                stubbed=sorted(rp.stubbed), lazy=len(rp.lazy),
                interleaved=m.get("interleaved") == "1", uninit=sum(d.kind == "uninit" for d in benign),
                diffs=[dict(addr=f"0x{d.lo:08X}", size=d.hi - d.lo, where=d.where, kind=d.kind,
                            rel=None if math.isinf(d.rel) else d.rel,
                            words=[(f"0x{a:08X}", pv, ov) for a, pv, ov, _b in d.words if pv != ov])
                       for d in real[:top]])


def captures(paths):
    out = []
    for p in paths:
        if os.path.exists(os.path.join(p, "meta.txt")):
            out.append(p)
        else:
            # In capture order (NNN_ADDR: "1000_" after "999_"): the bases are used in that order.
            seq = lambda d: (int(d.split("_")[0]) if d.split("_")[0].isdigit() else 1 << 30, d)  # noqa: E731
            out += [os.path.join(p, d) for d in sorted(os.listdir(p), key=seq)
                    if os.path.exists(os.path.join(p, d, "meta.txt"))]
    return out


_W = None   # (build, kernel, args) of a worker process


def _init_worker(build_path, args):
    global _W, BASE_CACHE
    _W = (Build(build_path), Kernel(), args)
    BASE_CACHE = max(1, args.base_cache)
    if args.max_mem:
        start_memory_guard(args.max_mem)


def replay_one(path):
    """(report text, result dict or None) for one capture folder."""
    import io
    global _current
    build, kernel, a = _W
    _current = path
    out = io.StringIO()
    try:
        cap = Capture(path)
    except (ValueError, SystemExit) as e:
        meta = {}
        try:
            for line in open(os.path.join(path, "meta.txt")):
                k, _, v = line.rstrip("\n").partition("=")
                meta[k] = v
        except OSError:
            pass
        return f"== {os.path.basename(path)}: {e}\n", \
            dict(capture=os.path.basename(path), addr=meta.get("addr", "?"), name=meta.get("name"),
                 error="never returned" if "exit state" in str(e) else str(e), noexit="exit state" in str(e),
                 ret_same=None, real=0, rounding=0, stubbed=[], diffs=[])
    rp = other = None
    try:
        rp = Replay(cap, build, kernel, a.limit, a.calls, max_stubs=a.max_stubs)
        rp.run()
        if not a.no_uninit:
            other = Replay(cap, build, kernel, a.limit, False, stack_fill=0xA7, max_stubs=a.max_stubs)
            other.run()
        cmp = Compare(rp, a.tol, other)
        res = report(cap, rp, cmp, a.top, out)
        if other is not None and other.error != rp.error:
            out.write(f"   (with the stack filled with 0xA7 the replay ends differently: {other.error})\n")
    except (SystemExit, Exception) as e:      # (one capture's failure does not end a long run)
        if not isinstance(e, SystemExit):
            import traceback
            e = f"{type(e).__name__}: {e} ({traceback.extract_tb(e.__traceback__)[-1].lineno})"
        return f"== {os.path.basename(path)}: 0x{cap.addr:08X} {cap.meta.get('name')}: {e}\n", \
            dict(capture=os.path.basename(path), addr=f"0x{cap.addr:08X}", name=cap.meta.get("name"),
                 error=str(e), ret_same=None, real=0, rounding=0, stubbed=[], diffs=[])
    finally:
        for r in (rp, other):
            if r is not None:
                r.close()
    res["mem_mb"] = memory_mb()
    res["peak_mb"] = max(_peak_mb, res["mem_mb"])
    return out.getvalue(), res


BENIGN_STUBS = ("malloc", "free", "_aligned", "realloc", "_nh", "kernel RtlEnterCriticalSection",
                "kernel RtlLeaveCriticalSection", "GetCurrentThreadId")


def classify(res):
    """identical | rounding | real | host | interleaved | not replayable | never returned."""
    if res.get("noexit"):
        return "never returned"
    if res["error"]:
        return "not replayable"
    differs = res["ret_same"] is False or res["real"]
    if not differs:
        return "rounding" if res["rounding"] or res["ret_same"] == "rounding" else "identical"
    if res.get("interleaved"):
        return "interleaved"
    if any(not st.startswith(BENIGN_STUBS) for st in res["stubbed"]) or res.get("lazy"):
        return "host"
    return "real"


def summarize(results):
    """The second-validation table: per function, the worst class of its captures."""
    order = ["real", "rounding", "host", "interleaved", "not replayable", "never returned", "identical"]
    per = {}
    for r in results:
        c = classify(r)
        k = (r["addr"], r["name"])
        if k not in per or order.index(c) < order.index(per[k]):
            per[k] = c
    counts = {c: sum(1 for v in per.values() if v == c) for c in order}
    capc = {c: sum(1 for r in results if classify(r) == c) for c in order}
    print(f"== second validation: {len(per)} functions captured ({len(results)} captures)")
    for c in order:
        print(f"   {c:15s} {counts[c]:5d} functions  {capc[c]:5d} captures")
    real = [r for r in results if classify(r) in ("real", "rounding")]

    def severity(r):
        ints = sum(1 for d in r["diffs"] if d["kind"] == "int")
        rel = max([d["rel"] or 0 for d in r["diffs"] if d["kind"] == "float"] + [0])
        return (r["ret_same"] is False, ints, rel)
    real.sort(key=severity, reverse=True)
    if real:
        print("== differences beyond rounding / rounding only, ranked:")
    for r in real:
        d0 = r["diffs"][0] if r["diffs"] else None
        first = f"{d0['where']}: port {d0['words'][0][1]:#x} original {d0['words'][0][2]:#x}" \
            if d0 and d0["words"] and d0["words"][0][1] is not None and d0["words"][0][2] is not None else ""
        print(f"   {r['addr']} {r['name']} [{r['capture']}] {classify(r)}: return "
              f"{'DIFFERENT' if r['ret_same'] is False else 'same'}, {r['real']} groups; {first}")
    return per


def notable(res):
    return res is None or classify(res) != "identical"


def main():
    sys.setrecursionlimit(20000)   # chained bases load recursively
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("captures", nargs="*")
    ap.add_argument("--from-list", metavar="FILE", help="more capture folders, one per line")
    ap.add_argument("--build", default=os.path.expanduser(os.environ.get("PON_PORT_BUILD", "~/tools/pon-port/build")))
    ap.add_argument("--top", type=int, default=30)
    ap.add_argument("--tol", type=float, default=1e-5)
    ap.add_argument("--limit", type=int, default=50_000_000, help="instruction limit")
    ap.add_argument("--max-stubs", type=int, default=100_000,
                    help="stop a replay after this many stubbed calls (a wait loop on host state)")
    ap.add_argument("--calls", action="store_true", help="count the reconstructed functions the replay runs")
    ap.add_argument("--json", help="write the results as JSON")
    ap.add_argument("--no-uninit", action="store_true",
                    help="skip the second run (stack filled with 0xA7) that tells uninitialised data apart")
    ap.add_argument("-j", "--jobs", type=int, default=1, help="replay captures in N worker processes")
    ap.add_argument("--max-mem", type=int, default=3072,
                    help="MB: a worker using more stops with an error (0: no limit); default 3072")
    ap.add_argument("--base-cache", type=int, default=3, help="base dumps a worker keeps loaded")
    ap.add_argument("--recycle", type=int, default=0,
                    help="replace a worker after N captures (0: never)")
    ap.add_argument("--resume", metavar="FILE.jsonl",
                    help="append each capture's result to FILE; captures already in it are not replayed again")
    ap.add_argument("--quiet", action="store_true", help="report only captures with differences, errors or stubs")
    ap.add_argument("--summary", action="store_true", help="the per-function second-validation table at the end")
    a = ap.parse_args()
    paths = captures(a.captures + ([ln.strip() for ln in open(a.from_list) if ln.strip()] if a.from_list else []))
    if not paths:
        ap.error("no captures")
    done = {}
    if a.resume and os.path.exists(a.resume):
        for line in open(a.resume):
            try:
                rec = json.loads(line)
            except ValueError:
                continue                     # (a line cut by a stop)
            done[rec["path"]] = (rec["text"], rec["res"])
    todo = [p for p in paths if os.path.abspath(p) not in done]
    if done:
        print(f"== resuming: {len(paths) - len(todo)} of {len(paths)} captures already replayed ({a.resume})")
    log = open(a.resume, "a") if a.resume else None

    # The replays run in worker processes (also with -j 1): a worker that passes
    # --max-mem stops, and this process still reports what was done.
    import concurrent.futures
    import multiprocessing
    from concurrent.futures.process import BrokenProcessPool
    ex = concurrent.futures.ProcessPoolExecutor(
        max(1, a.jobs), mp_context=multiprocessing.get_context("spawn"), initializer=_init_worker,
        initargs=(a.build, a), max_tasks_per_child=a.recycle or None)
    fresh = iter(ex.map(replay_one, todo, chunksize=1))
    results, stopped, peak = [], None, 0
    for p in paths:
        key = os.path.abspath(p)
        if key in done:
            text, res = done[key]
        else:
            try:
                text, res = next(fresh)
            except BrokenProcessPool as e:
                stopped = f"a worker process stopped ({e}; its message is above) at or after {os.path.basename(p)}"
                break
            if log:
                log.write(json.dumps(dict(path=key, text=text, res=res)) + "\n")
                log.flush()
        if res is not None:
            results.append(res)
            peak = max(peak, res.get("mem_mb") or 0, res.get("peak_mb") or 0)
        if not a.quiet or notable(res):
            sys.stdout.write(text)
            sys.stdout.flush()
    ex.shutdown(wait=not stopped, cancel_futures=True)
    same = sum(1 for r in results if not notable(r))
    print(f"== {len(results)} of {len(paths)} captures: {same} identical to the original (beyond stack addresses and "
          f"uninitialised data), {len(results) - same} with differences, errors or stubbed calls"
          f"{f'; worker memory peak {peak} MB' if peak else ''}")
    if stopped:
        print(f"== STOPPED: {stopped}" + (f"; run again with --resume {a.resume} to go on" if a.resume else ""))
    if a.summary:
        summarize(results)
    if a.json:
        json.dump(results, open(a.json, "w"), indent=1)
    if stopped:
        sys.exit(3)


if __name__ == "__main__":
    main()
