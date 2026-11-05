"""Unicorn-based x86 machine that runs one function of the original image.

Memory model
  * The PE wrapper image is mapped at its original addresses (RWX).
  * Any other address is mapped lazily on first access and filled with
    deterministic content derived from (seed, mode, page), so the original
    and the reconstructed function see identical "unknown" memory.
  * FS points at a lazily filled fake KPCR (Xbox code reads fs:[...]).

Calls
  Execution is confined to the function under test. Reaching any other
  address is treated as a call: it is recorded (target, ECX/EDX when the
  callee uses them, stack arguments) and answered by a deterministic stub
  that sets EAX/EDX (or ST0 for float returns), pops the callee's stack
  arguments (stdcall/thiscall `ret N`) and returns. Callees listed as
  transparent run for real and are not recorded; callees listed as
  executed run for real and are recorded; shallow callees run their own
  body for real while their callees are stubbed (and recorded) again.

Time stamp counter
  `rdtsc` reads a per-seed counter (a seeded start value plus a seeded step
  per read) instead of the host clock, so both builds read the same values.

Polled words and guard pages
  A polled word (spec `poll=`) gives successive values to successive reads
  (a hardware counter advanced by an interrupt, read in a wait loop). A write
  into a guard page (spec `guard=`) stops the run like a trap, alike in both
  builds, before the write happens.
"""
import os
import random
import struct

from capstone import CS_ARCH_X86, CS_MODE_32, Cs
from unicorn import (UC_ARCH_X86, UC_HOOK_BLOCK, UC_HOOK_INSN, UC_HOOK_INTR, UC_HOOK_MEM_FETCH_UNMAPPED,
                     UC_HOOK_MEM_READ, UC_HOOK_MEM_READ_UNMAPPED, UC_HOOK_MEM_WRITE_PROT, UC_HOOK_MEM_WRITE_UNMAPPED,
                     UC_MODE_32, UC_PROT_EXEC, UC_PROT_READ, Uc, UcError)
from unicorn.unicorn_py3.arch.intel import HOOK_INSN_CPUID_CFUNC
from unicorn.unicorn_py3.unicorn import uccallback
from unicorn.x86_const import (UC_X86_REG_CR0, UC_X86_REG_CR4, UC_X86_REG_CS, UC_X86_REG_DS, UC_X86_REG_EAX,
                               UC_X86_REG_EBP, UC_X86_REG_EBX, UC_X86_REG_ECX, UC_X86_REG_EDI, UC_X86_REG_EDX,
                               UC_X86_REG_EIP, UC_X86_REG_ES, UC_X86_REG_ESI, UC_X86_REG_ESP, UC_X86_REG_FP0,
                               UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FS, UC_X86_REG_GDTR, UC_X86_REG_GS,
                               UC_X86_REG_MXCSR, UC_X86_REG_SS, UC_X86_REG_XMM0, UC_X86_INS_RDTSC)

PAGE = 0x1000
ARENA_BASE = 0x40000000
RECON_BASE = 0x60000000
SENTINEL = 0x7D000000          # return address of the function under test
STUB_PAGE = 0x7D001000         # float-return stub snippets
ADAPTER_RET = STUB_PAGE + 0xFF0  # return address of an adapted custom-convention call (see _adapt_call)
FLOAT_SLOT = 0x7D002000        # value loaded by float stubs
XMM_TO_ST0 = STUB_PAGE + 0xFE0  # snippet: movss [FLOAT_SLOT + 8], xmm0; fld dword [FLOAT_SLOT + 8]; ret
GDT_ADDR = 0x7D003000
KPCR = 0x7E000000              # FS base, lazily filled
STACK_BASE, STACK_SIZE = 0x7F000000, 0x100000
STACK_TOP = STACK_BASE + STACK_SIZE
INIT_ESP = STACK_TOP - 0x10000  # leaves room for the caller frame / arguments
# Lazily mapped pages per run (32 MB). Legitimate runs use up to ~5400 (Louie's layer
# render, 0x00141D69); reaching the limit in both builds (a walk through lazily filled
# memory that never ends) is inconclusive. Unicorn's mem_map slows down with the number
# of regions, so such a run takes minutes (2048 pages: ~5 s, 8192: ~4.5 minutes).
# PON_MAX_LAZY_PAGES lowers it for a sweep (the stackfill sweep used 2048: with a filled stack,
# random pointer walks no longer stop in the zero-filled stack and run to the limit).
MAX_LAZY_PAGES = int(os.environ.get("PON_MAX_LAZY_PAGES", "8192"))
INSN_LIMIT = 2_000_000

MODES = ("zero", "small", "pointers", "random")
CALLEE_SAVED = (UC_X86_REG_EBX, UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EBP)
REGS = {"eax": UC_X86_REG_EAX, "ebx": UC_X86_REG_EBX, "ecx": UC_X86_REG_ECX, "edx": UC_X86_REG_EDX,
        "esi": UC_X86_REG_ESI, "edi": UC_X86_REG_EDI, "ebp": UC_X86_REG_EBP}
# /GL also passes floats in SSE registers (config/custom_conventions, e.g. xmm4,xmm2,xmm5->xmm0):
# an argument is the register's low 32 bits.
REGS.update({f"xmm{i}": UC_X86_REG_XMM0 + i for i in range(8)})


class Inconclusive(Exception):
    pass


def mode_for(seed):
    return MODES[seed % len(MODES)]


def page_fill(seed, page):
    """Deterministic initial content of a lazily mapped page."""
    mode = mode_for(seed)
    if mode == "zero":
        return bytes(PAGE)
    rng = random.Random((seed * 0x9E3779B1) ^ page)
    if mode == "random":
        return rng.getrandbits(PAGE * 8).to_bytes(PAGE, "little")
    words = []
    for _ in range(PAGE // 4):
        r = rng.random()
        if mode == "small":
            words.append(0 if r < 0.6 else rng.randint(1, 16) if r < 0.9 else rng.getrandbits(32))
        else:  # pointers
            words.append(0 if r < 0.3 else rng.randint(1, 16) if r < 0.6
                         else ARENA_BASE + rng.randrange(0, 0x1000) * PAGE + rng.randrange(0, PAGE, 4))
    return struct.pack(f"<{len(words)}I", *words)


def gdt_entry(base, limit, access, flags):
    return struct.pack("<HHBBBB", limit & 0xFFFF, base & 0xFFFF, (base >> 16) & 0xFF, access,
                       ((limit >> 16) & 0xF) | (flags << 4), (base >> 24) & 0xFF)


class Machine:
    def __init__(self, image, seed, extra=(), transparent=(), executed=(), signatures=None,
                 stub_stack_bytes=None):
        """image: tools.emu.image.Image; extra: [(addr, bytes)] mapped RWX (reconstructed code)."""
        self.image, self.seed = image, seed
        self.transparent, self.executed = set(transparent), set(executed)
        self.signatures = signatures or {}
        self.stub_stack_bytes = stub_stack_bytes or {}
        self.site_args = {}          # original run: {return address: pushed argument words}
        self.out_params = {}         # {callee: [(stack argument index, field offset, value fn or None)]}
        self.custom_conv = {}        # {callee: [registers carrying its leading arguments in the original]}
        self.custom_ret = {}         # {callee: "xmm0"}: a /GL callee returning its float in XMM0
        self.stub_returns = {}       # {callee: f(call number) -> EAX} overriding the default stub values
        self.stub_float_returns = {}  # {callee: f(call number) -> ST0 value} of float/double-returning stubs
        self.shallow = set()         # callees whose own body runs; their callees are stubbed
        self.returns_this = set()    # callees whose stub returns ECX (constructors)
        self.is_original = False
        self.uc = uc = Uc(UC_ARCH_X86, UC_MODE_32)
        self.lazy_pages = set()
        self.calls = []
        self.covered = set()
        self.allowed = []            # [(start, end)] code the current run may execute
        self.trap = None             # set when a fault/interrupt stops the run
        self.noreturn = set()        # callees that never return (config/noreturn.tsv)
        self.deref = {}              # callee -> [(where, offset, bytes)]: memory compared at the call
        self.frame_deref = 0         # framederef=N: bytes kept behind each argument pointing into the frame
        self.polls = {}              # {address: [values]}: the dword's value at each successive read
        self._poll_reads = {}        # {address: reads so far}
        self.guards = set()          # pages whose first write stops the run (trap 'guard')
        # Running transparent/executed/shallow callees: (return address, body
        # ranges of a shallow callee or None = everything until it returns,
        # adapted custom-convention call to undo on return or None).
        self._passthrough = []
        self._rng = random.Random(seed * 7919 + 17)

        uc.mem_map(image.map_start, image.map_size)
        uc.mem_write(image.base, image.data)
        self.extra = []
        for addr, blob in extra:
            size = (len(blob) + PAGE - 1) & ~(PAGE - 1)
            uc.mem_map(addr, size)
            uc.mem_write(addr, blob)
            self.extra.append((addr, addr + size))
        uc.mem_map(STACK_BASE, STACK_SIZE)
        uc.mem_map(SENTINEL, 4 * PAGE)        # sentinel, STUB_PAGE, FLOAT_SLOT, GDT_ADDR
        uc.mem_write(SENTINEL, b"\xF4" * PAGE)
        uc.mem_write(ADAPTER_RET, b"\xCC")
        slot = struct.pack("<I", FLOAT_SLOT + 8)
        uc.mem_write(XMM_TO_ST0, b"\xF3\x0F\x11\x05" + slot + b"\xD9\x05" + slot + b"\xC3")

        # Flat segments plus FS -> fake KPCR (Xbox code reads fs:[...]).
        gdt = bytes(8) + gdt_entry(0, 0xFFFFF, 0x9A, 0xC) + gdt_entry(0, 0xFFFFF, 0x92, 0xC) \
            + gdt_entry(KPCR, 0xFFFFF, 0x92, 0xC)
        uc.mem_write(GDT_ADDR, gdt)
        uc.reg_write(UC_X86_REG_GDTR, (0, GDT_ADDR, len(gdt) - 1, 0))
        uc.reg_write(UC_X86_REG_CS, 0x08)
        for reg in (UC_X86_REG_DS, UC_X86_REG_ES, UC_X86_REG_SS, UC_X86_REG_GS):
            uc.reg_write(reg, 0x10)
        uc.reg_write(UC_X86_REG_FS, 0x18)
        # Enable SSE: CR0.EM=0, CR0.MP=1, CR4.OSFXSR=1, CR4.OSXMMEXCPT=1.
        uc.reg_write(UC_X86_REG_CR0, (uc.reg_read(UC_X86_REG_CR0) & ~0x4) | 0x2)
        uc.reg_write(UC_X86_REG_CR4, uc.reg_read(UC_X86_REG_CR4) | 0x600)
        # FPU state of a game thread: the CRT sets 53-bit precision
        # (_controlfp(_PC_53, _MCW_PC) at 0x001FD85C), exceptions masked, round to
        # nearest -> 0x027F; SSE: all exceptions masked, round to nearest.
        # (Unicorn starts both at 0: 24-bit precision, exceptions unmasked.)
        uc.reg_write(UC_X86_REG_FPCW, 0x027F)
        uc.reg_write(UC_X86_REG_MXCSR, 0x1F80)

        uc.hook_add(UC_HOOK_MEM_READ_UNMAPPED | UC_HOOK_MEM_WRITE_UNMAPPED, self._lazy_map)
        uc.hook_add(UC_HOOK_MEM_FETCH_UNMAPPED, self._fetch_unmapped)
        # One callback per executed basic block (not per instruction): calls leave the
        # function under test at block starts, and coverage is recorded per block.
        uc.hook_add(UC_HOOK_BLOCK, self._on_block)
        self._blocks = []            # (start, size) of blocks entered inside the allowed code
        uc.hook_add(UC_HOOK_INTR, self._on_intr)
        self._stub_snippets = {}
        # The core can hook rdtsc (Unicorn >= 2.1) but the Python binding only
        # wraps IN/OUT/SYSCALL/CPUID hooks; rdtsc's callback has CPUID's
        # signature (returning 1 skips the instruction's own semantics).
        tsc_rng = random.Random(seed * 0x2545F491 + 3)
        self._tsc, self._tsc_step = tsc_rng.getrandbits(48), tsc_rng.randrange(1, 1 << 20)
        self._rdtsc_cb = uccallback(uc, HOOK_INSN_CPUID_CFUNC)(self._on_rdtsc)
        uc._Uc__do_hook_add(UC_HOOK_INSN, self._rdtsc_cb, 1, 0, UC_X86_INS_RDTSC)

    def _on_rdtsc(self, uc, _key):
        self._tsc = (self._tsc + self._tsc_step) & 0xFFFFFFFFFFFFFFFF
        uc.reg_write(UC_X86_REG_EAX, self._tsc & 0xFFFFFFFF)
        uc.reg_write(UC_X86_REG_EDX, self._tsc >> 32)
        return 1

    # ---- memory -------------------------------------------------------------
    def _map_lazy(self, page, content):
        if len(self.lazy_pages) >= MAX_LAZY_PAGES:
            raise Inconclusive("too many lazily mapped pages")
        self.uc.mem_map(page, PAGE)
        self.uc.mem_write(page, content)
        self.lazy_pages.add(page)

    def _lazy_map(self, uc, access, address, size, value, user):
        try:
            for page in range(address & ~(PAGE - 1), (address + max(size, 1) - 1 & ~(PAGE - 1)) + PAGE, PAGE):
                if page not in self.lazy_pages:
                    self._map_lazy(page, page_fill(self.seed, page))
            return True
        except Inconclusive:
            self.trap = ("lazy-limit", address)
            return False

    def _fetch_unmapped(self, uc, access, address, size, value, user):
        # Map a trap page; _on_code intercepts before anything executes there.
        page = address & ~(PAGE - 1)
        if page not in self.lazy_pages:
            self._map_lazy(page, b"\xCC" * PAGE)
        return True

    def write_bytes(self, addr, data):
        """Write anywhere, mapping lazily filled pages first if needed."""
        for page in range(addr & ~(PAGE - 1), ((addr + len(data) - 1) & ~(PAGE - 1)) + PAGE, PAGE):
            if not self._is_mapped(page) and page not in self.lazy_pages:
                self._map_lazy(page, page_fill(self.seed, page))
        self.uc.mem_write(addr, bytes(data))

    def _on_poll(self, uc, access, address, size, value, addr):
        """Before a read of a polled dword: its next value (the last one stays)."""
        n = self._poll_reads.get(addr, 0)
        self._poll_reads[addr] = n + 1
        values = self.polls[addr]
        self.write_u32(addr, values[min(n, len(values) - 1)])

    def _on_guard(self, uc, access, address, size, value, user):
        page = address & ~(PAGE - 1)
        if page not in self.guards:
            return False             # write-protected for another reason: a real fault
        self.trap = ("guard", page)  # the writing instruction's address differs between the builds
        uc.emu_stop()
        return False

    def _arm_polls_and_guards(self):
        for addr in self.polls:
            if not self._is_mapped(addr & ~(PAGE - 1)) and (addr & ~(PAGE - 1)) not in self.lazy_pages:
                self._map_lazy(addr & ~(PAGE - 1), page_fill(self.seed, addr & ~(PAGE - 1)))
            self.uc.hook_add(UC_HOOK_MEM_READ, self._on_poll, addr, addr, addr + 3)
        for page in sorted(self.guards):
            if not self._is_mapped(page) and page not in self.lazy_pages:
                self._map_lazy(page, page_fill(self.seed, page))
            self.uc.mem_protect(page, PAGE, UC_PROT_READ | UC_PROT_EXEC)
        if self.guards:
            self.uc.hook_add(UC_HOOK_MEM_WRITE_PROT, self._on_guard)

    def _is_mapped(self, page):
        return any(start <= page < start + size for start, size in
                   ((r[0], r[1] - r[0] + 1) for r in self.uc.mem_regions()))

    def read_u32(self, addr):
        return struct.unpack("<I", self.uc.mem_read(addr, 4))[0]

    def write_u32(self, addr, value):
        self.uc.mem_write(addr, struct.pack("<I", value & 0xFFFFFFFF))

    # ---- execution control ------------------------------------------------
    def _in_allowed(self, a):
        return any(s <= a < e for s, e in self.allowed)

    def _on_block(self, uc, address, size, user):
        if self._passthrough:
            ret, body, _adapted = self._passthrough[-1]
            if address == ret:
                # A tail jump from one shallow callee into another leaves two frames
                # with the same return address: both end here.
                while self._passthrough and self._passthrough[-1][0] == ret:
                    adapted = self._passthrough.pop()[2]
                    if adapted:
                        self._adapter_return(adapted)
                        return           # resumes at the caller's return address
                if self._passthrough:
                    return               # back inside an outer executed/shallow callee
            elif body is None and address in self.stub_returns and address in self.image.kernel_stub_bytes:
                # A kernel import reached inside an executed callee has no code to run:
                # the run stops there (the int3 trap page, alike in both builds) unless
                # the spec names it in stub= (e.g. the critical sections of an executed
                # allocator); then it is stubbed, not recorded (calls below an executed
                # callee are not). Not by default: stubbed, the CRT's error paths run on
                # past their first kernel call and write stack-dependent values.
                self._external_call(address, record=False)
                return
            elif body is None or STUB_PAGE <= address < STUB_PAGE + PAGE or \
                    any(s <= address < e for s, e in body):
                return
            else:
                self._external_call(address)   # a call (or tail jump) out of a shallow callee
                return
        if self._in_allowed(address):
            self._blocks.append((address, size))
            return
        if STUB_PAGE <= address < STUB_PAGE + PAGE:
            return
        if address == SENTINEL:
            uc.emu_stop()
            return
        self._external_call(address)

    def _on_intr(self, uc, intno, user):
        self.trap = ("interrupt", intno)         # the address differs between the two builds
        self.trap_eip = uc.reg_read(UC_X86_REG_EIP)
        uc.emu_stop()

    def stack_bytes(self, target):
        """Bytes of stack arguments the callee pops (`ret N`), or 0 for cdecl."""
        if target in self.stub_stack_bytes:
            return self.stub_stack_bytes[target]
        if target & 0x80000000 and (target & 0x7FFFFFFF) < 400:
            raise Inconclusive(f"kernel import ordinal {target & 0x7FFFFFFF} needs a stack-size entry")
        n = self.image.ret_bytes(target)
        if n is None:
            n = 0
        self.stub_stack_bytes[target] = n
        return n

    def _external_call(self, target, record=True):
        uc = self.uc
        esp = uc.reg_read(UC_X86_REG_ESP)
        ret = self.read_u32(esp)
        canonical = self.alias.get(target, target)
        if canonical in self.transparent or canonical in self.executed or canonical in self.shallow:
            if canonical in self.executed or canonical in self.shallow:
                self.calls.append(self._call_record(canonical, esp, self.stack_bytes(target)))
            deep = canonical in self.transparent or canonical in self.executed
            body = None if deep else self.image.body(canonical)
            if canonical in self.custom_conv and not self.is_original and not self._passthrough:
                # The reconstruction calls a /GL custom-convention callee with a normal
                # convention; the original's body expects its leading arguments in
                # registers.
                self._passthrough.append((ADAPTER_RET, body, self._adapt_call(canonical, esp)))
            else:
                self._passthrough.append((ret, body, None))
            return
        try:
            n = self.stack_bytes(target)
        except Inconclusive as e:
            self.trap = ("inconclusive", str(e))
            uc.emu_stop()
            return
        if record:
            self.calls.append(self._call_record(canonical, esp, n))
        if canonical in self.noreturn:
            # The callee never returns (throw, thread exit): the run ends at the call.
            self.trap = ("noreturn", canonical)
            uc.emu_stop()
            return
        for where, offset, value in self.out_params.get(canonical, ()):
            # The callee writes a result through a pointer argument (a stack index or a
            # register), a pointer stored at a fixed address, or at a fixed address (plus
            # a field offset).
            v = value(len(self.calls)) if value else self._stub_value()
            try:
                if isinstance(where, (int, str)):
                    base = self.arg_value(canonical, where, esp)
                elif where[0] == "ptr":
                    base = self.read_u32(where[1])
                else:
                    base = where[1]
                self.write_bytes((base + offset) & 0xFFFFFFFF, struct.pack("<I", v & 0xFFFFFFFF))
            except Exception:
                pass
        rv = self._stub_value()
        if canonical in self.stub_returns:
            rv = self.stub_returns[canonical](len(self.calls))
        elif canonical in self.returns_this:
            rv = uc.reg_read(UC_X86_REG_ECX)
        uc.reg_write(UC_X86_REG_EAX, rv)
        uc.reg_write(UC_X86_REG_EDX, self._stub_value())
        kind = self.signatures.get(canonical, {}).get("ret")
        xmm_ret = self.custom_ret.get(canonical)
        if xmm_ret:
            kind = "float"
        if kind in ("float", "double"):
            # Per seed and call: exact small values, and values with more precision
            # than a float (a double stub exposes code that rounds an x87 result early).
            if canonical in self.stub_float_returns:
                v = self.stub_float_returns[canonical](len(self.calls))
            elif mode_for(self.seed) == "zero":
                v = 0.0
            else:
                v = self._rng.choice((0.0, 1.0, -1.0, 0.5, 100.0, self._rng.uniform(-1000, 1000),
                                      self._rng.uniform(-1, 1), self._rng.uniform(-1, 1)))
            uc.mem_write(FLOAT_SLOT, struct.pack("<f" if kind == "float" else "<d", v))
            if xmm_ret:
                # A /GL callee returning in XMM0: the original's caller reads XMM0; the
                # reconstruction (a normal float return) reads ST0 as well.
                uc.reg_write(REGS[xmm_ret], struct.unpack("<I", struct.pack("<f", v))[0])
                if self.is_original:
                    uc.reg_write(UC_X86_REG_ESP, esp + 4 + n)
                    uc.reg_write(UC_X86_REG_EIP, ret)
                    return
            uc.reg_write(UC_X86_REG_EIP, self._float_stub(kind, n))
            return
        uc.reg_write(UC_X86_REG_ESP, esp + 4 + n)
        uc.reg_write(UC_X86_REG_EIP, ret)

    def _call_record(self, target, esp, n):
        """(target, ecx, edx, stack window, argument bytes or None).

        Argument bytes: `ret N` of a callee-cleanup function, else the
        caller's own cleanup right after the call (only meaningful for the
        original code), else None; differential.py decides how many words
        of the window to compare.
        """
        sig = self.signatures.get(target, {})
        conv = sig.get("conv", "")
        window = tuple(self.read_u32(esp + 4 + 4 * i) for i in range(16))
        # A /GL custom convention's register arguments are compared as leading
        # stack words (below); ECX/EDX are then not separate `this`/fastcall values.
        custom = target in self.custom_conv
        ecx = self.uc.reg_read(UC_X86_REG_ECX) if conv in ("thiscall", "fastcall") and not custom else None
        edx = self.uc.reg_read(UC_X86_REG_EDX) if conv == "fastcall" and not custom else None
        if target in self.custom_conv and self.is_original:
            # Register arguments of a /GL custom convention, as leading arguments.
            regs = tuple(self.reg_value(r) for r in self.custom_conv[target])
            window = (regs + window)[:16]
        ret = self.read_u32(esp)
        if target in self.custom_conv and self.is_original:
            arg_bytes = 4 * (len(self.custom_conv[target]) + self.site_args.get(ret, 0))
        elif n:
            arg_bytes = n
        elif ret in self.site_args:
            arg_bytes = 4 * self.site_args[ret]
        else:
            arg_bytes = self.image.site_cleanup(ret)
        # deref: memory as the callee would see it: behind a pointer argument
        # (objects built in the caller's frame and passed by address), behind
        # ECX/EDX, or at a fixed address (a field set around the call).
        snaps = []
        for where, offset, size in self.deref.get(target, ()):
            if isinstance(where, int):
                ptr = window[where] if where < len(window) else None
            elif isinstance(where, str):    # a register (custom convention: its argument)
                ptr = self.arg_value(target, where, esp)
            else:                       # ("abs", address)
                ptr = where[1]
            try:
                data = bytes(self.uc.mem_read((ptr + offset) & 0xFFFFFFFF, size)) if ptr is not None else None
            except Exception:
                data = None
            snaps.append((where, offset, data))
        if not self.frame_deref:
            return (target, ecx, edx, window, arg_bytes, tuple(snaps))
        record_ecx, record_edx = ecx, edx
        # framederef=N (with stackfill=): up to N bytes behind every argument word and
        # ECX/EDX that point into the running frame (between the call's arguments and
        # the entry ESP): objects built in the frame and passed by address.
        frame = {}
        # ECX/EDX also when the signature misses them (a thiscall seen as cdecl) but the
        # callee's code reads the register before writing it.
        if ecx is None and reads_register(self.image, target, "ecx"):
            ecx = self.uc.reg_read(UC_X86_REG_ECX)
        if edx is None and reads_register(self.image, target, "edx"):
            edx = self.uc.reg_read(UC_X86_REG_EDX)
        for key, v in (("ecx", ecx), ("edx", edx), *enumerate(window)):
            if v is not None and esp + 4 <= v < self.entry_esp:
                try:
                    a = v & ~3      # from the aligned word (the stale-word test reads whole words)
                    frame[key] = (v, bytes(self.uc.mem_read(a, min(self.frame_deref + (v - a), self.entry_esp - a))))
                except Exception:
                    pass
        try:        # fs:[0]: the original's EH registration record (next, handler, state) in the frame
            frame["_eh"] = (self.read_u32(KPCR), b"")
        except Exception:
            pass
        frame["_ret"] = (ret, b"")          # the call site (its return address), for the report
        return (target, record_ecx, record_edx, window, arg_bytes, tuple(snaps), frame)

    def _adapt_call(self, target, esp):
        """Turn the reconstruction's call of a /GL custom-convention callee that runs
        for real (execute=/shallow=) into the original's convention: its leading
        stack words go into the convention's registers and the callee sees only its
        stack arguments, returning to ADAPTER_RET; _adapter_return undoes it."""
        uc, regs = self.uc, self.custom_conv[target]
        k = len(regs)
        saved = {r: uc.reg_read(r) for r in CALLEE_SAVED}
        for i, r in enumerate(regs):
            uc.reg_write(REGS[r], self.read_u32(esp + 4 + 4 * i))
        new_esp = esp + 4 * k              # [new_esp] = return address, then stack arguments
        adapted = dict(esp=esp, ret=self.read_u32(esp), new_esp=new_esp, word=self.read_u32(new_esp),
                       saved=saved, xmm_ret=self.custom_ret.get(target))
        self.write_u32(new_esp, ADAPTER_RET)
        uc.reg_write(UC_X86_REG_ESP, new_esp)
        return adapted

    def _adapter_return(self, a):
        """Back from an adapted call: the caller's argument words and callee-saved
        registers as they were (its normal convention preserves them), ESP as if
        the callee had popped what it popped, then on at the return address."""
        uc = self.uc
        popped = uc.reg_read(UC_X86_REG_ESP) - (a["new_esp"] + 4)
        self.write_u32(a["new_esp"], a["word"])
        for r, v in a["saved"].items():
            uc.reg_write(r, v)
        if a["xmm_ret"]:
            # The reconstruction reads a float result in ST0: XMM_TO_ST0 loads XMM0
            # there and returns to the caller (its return address back on the stack).
            self.write_u32(a["esp"] + popped, a["ret"])
            uc.reg_write(UC_X86_REG_ESP, a["esp"] + popped)
            uc.reg_write(UC_X86_REG_EIP, XMM_TO_ST0)
            return
        uc.reg_write(UC_X86_REG_ESP, a["esp"] + 4 + popped)
        uc.reg_write(UC_X86_REG_EIP, a["ret"])

    def arg_value(self, target, where, esp):
        """Argument WHERE of a call to `target` (ESP at the call): a stack argument index
        or a register name. A /GL custom-convention callee (config/custom_conventions)
        takes its leading arguments in registers in the original and on the stack in
        the reconstruction (a normal convention), so its arguments count as the call
        record compares them, register arguments first: index 0 and the name of its
        first register are the same argument in both builds (e.g. a result pointer
        passed in ESI is the reconstruction's first stack word)."""
        regs = list(self.custom_conv.get(target, ()))
        if isinstance(where, int):
            if self.is_original and regs:
                if where < len(regs):
                    return self.reg_value(regs[where])
                where -= len(regs)
            return self.read_u32(esp + 4 + 4 * where)
        if where in regs and not self.is_original:
            return self.read_u32(esp + 4 + 4 * regs.index(where))
        return self.reg_value(where)

    def reg_value(self, name):
        """A register as an argument word (an XMM register: its low 32 bits, a float)."""
        return self.uc.reg_read(REGS[name]) & 0xFFFFFFFF

    def _stub_value(self):
        mode = mode_for(self.seed)
        if mode == "zero":
            return 0
        if mode == "small":
            return self._rng.choice((0, 1, 2, 3, 0xFFFFFFFF))   # includes the common -1 sentinel
        return self._rng.getrandbits(32)

    def _float_stub(self, kind, n):
        key = (kind, n)
        if key not in self._stub_snippets:
            off = STUB_PAGE + 16 * len(self._stub_snippets)
            fld = (b"\xD9\x05" if kind == "float" else b"\xDD\x05") + struct.pack("<I", FLOAT_SLOT)
            ret = b"\xC2" + struct.pack("<H", n) if n else b"\xC3"
            self.uc.mem_write(off, fld + ret)
            self._stub_snippets[key] = off
        return self._stub_snippets[key]

    # ---- run ---------------------------------------------------------------
    def run(self, entry, allowed, regs, stack_args, alias=None):
        """Call `entry` with the given registers and stack arguments."""
        uc = self.uc
        self.allowed, self.alias = allowed, alias or {}
        esp = INIT_ESP
        self.stack_args = list(stack_args)
        for v in reversed(stack_args):
            esp -= 4
            self.write_u32(esp, v)
        esp -= 4
        self.write_u32(esp, SENTINEL)
        for reg, v in regs.items():
            uc.reg_write(reg, v)
        uc.reg_write(UC_X86_REG_ESP, esp)
        self.entry_esp = esp
        self._arm_polls_and_guards()
        outcome = "returned"
        try:
            uc.emu_start(entry, SENTINEL, count=INSN_LIMIT)
        except UcError as e:
            outcome = f"fault: {e}"
        eip = uc.reg_read(UC_X86_REG_EIP)
        for i, (start, size) in enumerate(self._blocks):
            end = start + size
            if i == len(self._blocks) - 1 and start <= eip < end:
                end = eip + 1        # stopped inside its last block (timeout, trap)
            self.covered.update(range(start, end))
        if self.trap:
            outcome = f"trap: {self.trap}"
        elif outcome == "returned" and uc.reg_read(UC_X86_REG_EIP) != SENTINEL:
            outcome = "timeout"
        return outcome

    def fp_top(self):
        """(ST0, TOP). Unicorn's FP0..FP7 are the physical registers R0..R7;
        ST0 is R[TOP]."""
        top = (self.uc.reg_read(UC_X86_REG_FPSW) >> 11) & 7
        return self.uc.reg_read(UC_X86_REG_FP0 + top), top

    def state(self, compare_regions):
        uc = self.uc
        regs = {r: uc.reg_read(r) for r in (UC_X86_REG_EAX, UC_X86_REG_EDX, UC_X86_REG_ESP, *CALLEE_SAVED)}
        regs[UC_X86_REG_XMM0] = uc.reg_read(UC_X86_REG_XMM0) & 0xFFFFFFFF
        mem = {start: bytes(uc.mem_read(start, end - start)) for start, end in compare_regions}
        lazy = {p: bytes(uc.mem_read(p, PAGE)) for p in self.lazy_pages}
        stack = bytes(uc.mem_read(self.entry_esp + 4, STACK_TOP - self.entry_esp - 4))
        return dict(regs=regs, fp=self.fp_top(), mem=mem, lazy=lazy, stack=stack, calls=list(self.calls))

    def c_string(self, addr, limit=256):
        """The C string at addr (up to `limit` bytes, or to the end of mapped
        memory: a literal may sit at the very end of the reconstructed object)."""
        raw = b""
        while len(raw) < limit:
            n = min(limit - len(raw), PAGE - ((addr + len(raw)) & (PAGE - 1)))
            try:
                chunk = bytes(self.uc.mem_read(addr + len(raw), n))
            except UcError:
                break
            raw += chunk
            if b"\0" in chunk:
                break
        end = raw.find(b"\0")
        return raw[:end] if end > 0 else None


_md = Cs(CS_ARCH_X86, CS_MODE_32)
_reg_reads = {}
_REG_FAMILY = {"ecx": {"ecx", "cx", "cl", "ch"}, "edx": {"edx", "dx", "dl", "dh"}}


def reads_register(image, target, reg, limit=96):
    """Does the callee's code read `reg` (ecx/edx) before writing it? Linear scan from
    the entry (a leading `jmp` is followed once, as for a thunk; conditional branches fall
    through), stopping at a jmp, call or return; a `push ecx` reserving a local and
    `xor r, r` are not reads. For framederef= only (an argument the signature does not
    name)."""
    key = (target, reg)
    if key not in _reg_reads:
        names, found = _REG_FAMILY[reg], False
        md = Cs(CS_ARCH_X86, CS_MODE_32)
        md.detail = True
        addr, followed = target, False
        try:
            while True:
                off = addr - image.base
                if not 0 <= off < len(image.data):
                    break
                insns = list(md.disasm(image.data[off:off + 16 * limit], addr, limit))
                if insns and insns[0].mnemonic == "jmp" and insns[0].op_str.startswith("0x") and not followed:
                    addr, followed = int(insns[0].op_str, 16), True
                    continue
                for ins in insns:
                    ops = ins.op_str.replace(" ", "")
                    if ins.mnemonic == "push" and ops == "ecx" and reg == "ecx":
                        continue
                    read, written = ins.regs_access()
                    rn = {ins.reg_name(r) for r in read}
                    wn = {ins.reg_name(r) for r in written}
                    if ins.mnemonic in ("xor", "sub") and len(set(ops.split(","))) == 1:
                        rn = set()
                    if rn & names:
                        found = True
                        break
                    if wn & names or ins.mnemonic in ("jmp", "call", "ret") or ins.mnemonic.startswith("int"):
                        break
                break
        except Exception:
            found = False
        _reg_reads[key] = found
    return _reg_reads[key]


def scan_ret_bytes(code, addr, limit=0x4000):
    """Linear scan for the first ret; returns its immediate (0 for plain ret)."""
    for ins in _md.disasm(code[:limit], addr):
        if ins.mnemonic == "ret":
            return int(ins.op_str, 16) if ins.op_str else 0
        if ins.mnemonic in ("int3", "hlt"):
            return None
    return None
