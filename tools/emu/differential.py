"""Differential test of one reconstructed function against the original.

Both versions run from identical machine state for every seed. They pass
when, for every seed, they reach the same outcome and agree on:
  * the return value (as declared by the test spec),
  * stack cleanup (ESP) and callee-saved registers (EBX, ESI, EDI, EBP),
  * every byte of writable image memory, lazily mapped memory and the
    caller's stack frame,
  * the ordered list of calls they make (target, ECX/EDX when used, stack
    arguments).
Two values that differ only because they are pointers to identical C
strings (string literals live in the reconstructed object) or to the two
copies of the function under test are treated as equal and counted as
"relaxed".
"""
import random
import re
import struct

from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EBX, UC_X86_REG_ECX, UC_X86_REG_EDI,
                               UC_X86_REG_EDX, UC_X86_REG_ESI, UC_X86_REG_ESP, UC_X86_REG_XMM0)

from . import coff
from .machine import (ARENA_BASE, CALLEE_SAVED, INIT_ESP, KPCR, PAGE, RECON_BASE, REGS, STACK_BASE, Inconclusive,
                      Machine, mode_for, page_fill)

REG_NAMES = {UC_X86_REG_EAX: "eax", UC_X86_REG_EDX: "edx", UC_X86_REG_ESP: "esp", UC_X86_REG_EBX: "ebx",
             UC_X86_REG_ESI: "esi", UC_X86_REG_EDI: "edi", UC_X86_REG_EBP: "ebp"}
INITIAL_REGS = {UC_X86_REG_EAX: 0xA5A50001, UC_X86_REG_EBX: 0xB0B00002, UC_X86_REG_ESI: 0x51510003,
                UC_X86_REG_EDI: 0xD1D10004, UC_X86_REG_EBP: 0xBEBE0005, UC_X86_REG_ECX: 0xC0C00006,
                UC_X86_REG_EDX: 0xD0D00007}
THIS_PTR = ARENA_BASE + 0x0F000000 + 0x100

# MSVC's `vector constructor iterator` (array, element size, count, constructor) in the game
# region: framederef= treats its array argument like the object of a constructor.
VECTOR_CTOR_ITERATOR = 0x00011087

ARG_MASKS = {"bool": 0xFF, "u8": 0xFF, "s8": 0xFF, "char": 0xFF, "u16": 0xFFFF, "s16": 0xFFFF}

DEFAULT_SPEC = dict(conv="cdecl", this="ptr", args=[], ret="int", seeds=64, execute=[], poke=[], out=[], stub=[],
                    argmask=[], dead=[], shallow=[], poll=[], guard=[])


REPEATABLE = ("execute", "poke", "out", "stub", "argmask", "dead", "deref", "shallow", "use", "poll", "guard")


class SpecError(ValueError):
    pass


def parse_spec(text):
    """'conv=thiscall args=ptr,int ret=bool seeds=32' -> dict.

    List keys (REPEATABLE) accumulate over repeats; a key that holds one value
    (args, ret, conv, this, seeds, ...) given twice is an error: a second `args=`
    on a continuation line used to replace the first silently."""
    spec = dict(DEFAULT_SPEC, execute=[], poke=[], out=[], stub=[], argmask=[], dead=[], deref=[], shallow=[],
                poll=[], guard=[])
    seen = {}
    for key, val in re.findall(r"(\w+)=(\S+)", text):
        if key not in REPEATABLE:
            if key in seen:
                raise SpecError(f"{key}= given twice ({key}={seen[key]} and {key}={val}); "
                                f"only {', '.join(REPEATABLE)} may repeat")
            seen[key] = val
        if key == "use":
            continue                 # fixtures are expanded before parsing (validate.expand_fixtures)
        if key in REPEATABLE:   # may repeat
            spec[key] = spec[key] + [v for v in val.split(",") if v]
        elif key == "args":
            spec[key] = [v for v in val.split(",") if v]
        elif key == "seeds":
            spec[key] = int(val)
        else:
            spec[key] = val
    return spec


def parse_deref(item):
    """deref=callee:WHERE:bytes -> (callee, (where, offset, bytes)).

    WHERE is a stack argument index (the pointer it holds), a register at the
    call (`ecx`, `edx`; for a /GL custom-convention callee any of its argument
    registers, e.g. `esi`), each optionally `@offset` into the pointee, or
    `*0xADDR`, a fixed address (e.g. a field of `this` = 0x4F000100 set
    around the call)."""
    callee, where, size = item.split(":")
    offset = 0
    if where.startswith("*"):
        where = ("abs", int(where[1:], 16))
    else:
        where, _, off = where.partition("@")
        offset = int(off or "0", 0)
        where = where.lower() if where.lower() in REGS else int(where)
    return int(callee, 16), (where, offset, int(size, 0))


def check_register_target(option, callee, where, custom_conv):
    """A register other than ECX/EDX names an argument of a /GL custom-convention
    callee (config/custom_conventions); anywhere else it would compare nothing
    meaningful (the reconstruction passes no argument there)."""
    if isinstance(where, str) and where not in ("ecx", "edx") and where not in custom_conv.get(callee, ()):
        raise ValueError(f"{option}: 0x{callee:08X} takes no argument in {where} "
                         f"(only ecx/edx, or a register listed in config/custom_conventions)")


def deref_label(where, offset):
    if isinstance(where, tuple):
        return f"*0x{where[1]:08X}"
    base = f"*arg{where}" if isinstance(where, int) else f"*{where}"
    return f"{base}+0x{offset:X}" if offset else base


def make_value(kind, seed, index, writes=None):
    """Value of one argument; `writes` collects memory the value needs (strings)."""
    rng = random.Random(seed * 1000003 + index * 7907)
    mode = mode_for(seed)
    if kind == "ptr":
        return ARENA_BASE + index * 0x00100000 + 0x100
    if kind.startswith("str:"):   # str:Unknown|other -> pointer to one of the strings
        addr = ARENA_BASE + index * 0x00100000 + 0x100
        if writes is not None:
            writes.append((addr, rng.choice(kind[4:].split("|")).encode() + b"\0"))
        return addr
    if kind == "null":
        return 0
    if kind == "bool":
        return rng.randint(0, 1)
    if kind == "small":
        return rng.randint(0, 7)
    if kind == "float":
        v = 0.0 if mode == "zero" else rng.choice((1.0, -1.0, 0.5)) if mode == "small" else rng.uniform(-1e3, 1e3)
        return struct.unpack("<I", struct.pack("<f", v))[0]
    if kind == "int":
        return 0 if mode == "zero" else rng.randint(0, 16) if mode == "small" else \
            rng.choice((rng.getrandbits(32), rng.randint(-64, 64) & 0xFFFFFFFF))
    if kind.startswith("{") and kind.endswith("}"):  # {-1|0|1|4}: pick one of the listed values
        choice = rng.choice(kind[1:-1].split("|"))
        if choice == "ptr":     # {0|ptr}: NULL or a fresh block (one per argument / stub call)
            return ARENA_BASE + index * 0x00100000 + 0x100
        return int(choice, 0) & 0xFFFFFFFF
    if re.fullmatch(r"0x[0-9A-Fa-f]+|-?\d+", kind):
        return int(kind, 0) & 0xFFFFFFFF
    raise ValueError(f"unknown argument kind {kind!r}")


class Result:
    def __init__(self, address):
        self.address, self.seeds, self.failures, self.inconclusive, self.relaxed = address, 0, [], [], 0
        self.covered, self.instructions = set(), []

    @property
    def coverage(self):
        if not self.instructions:
            return 0.0
        return len(self.covered & set(self.instructions)) / len(self.instructions)

    @property
    def passed(self):
        return not self.failures and self.seeds > len(self.inconclusive)

    def summary(self):
        return dict(passed=self.passed, seeds=self.seeds, inconclusive=len(self.inconclusive),
                    coverage=round(self.coverage, 4), relaxed=self.relaxed,
                    uncovered=[f"0x{a:08X}" for a in sorted(set(self.instructions) - self.covered)][:64],
                    failures=self.failures[:10], inconclusive_reasons=sorted(set(self.inconclusive))[:10])


class Differential:
    def __init__(self, image, symmap, transparent=(), stub_stack_bytes=None, custom_conv=None, arg_types=None,
                 noreturn=(), deref=None, custom_ret=None):
        self.image, self.symmap = image, symmap
        self.noreturn = set(noreturn)
        # {callee: [(argument index, bytes)]}: compare what a pointer argument points
        # to when the call is made (config/deref.tsv for every test; spec deref= adds).
        self.deref = {a: [e if len(e) == 3 else (e[0], 0, e[1]) for e in v] for a, v in (deref or {}).items()}
        self.custom_conv = custom_conv or {}
        # {function: "xmm0"}: a /GL convention returning a float in XMM0 (the reconstruction
        # returns it in ST0, as a normal float return).
        self.custom_ret = custom_ret or {}
        # {callee: [mask per stack argument]}: a bool/u8/u16 argument is passed in a
        # full stack word whose upper bits are whatever the register held (MSVC
        # `setcc al; push eax`), so only its low bits carry the value.
        self.arg_masks = {a: [ARG_MASKS.get(t.strip(), 0xFFFFFFFF) for t in ts]
                          for a, ts in (arg_types or {}).items()}
        self.transparent = set(transparent)
        self.stub_stack_bytes = dict(image.kernel_stub_bytes)
        self.stub_stack_bytes.update(stub_stack_bytes or {})
        self.cleanup = image.cleanup_table()
        # MSVC constructors return `this`; callers (clang's especially) may use EAX
        # instead of keeping `this`, so stubs of known constructors return ECX.
        self.returns_this = {a for n, a in (symmap.addr.items() if symmap else ()) if n.startswith("??0")}

    def _arg_words(self, call):
        """Stack words to compare for a call, decided from the ORIGINAL run's record:
        callee `ret N`, else the original call site's own cleanup, else the most
        common cleanup for that callee across the binary, else the signature."""
        target, _ecx, _edx, _window, arg_bytes = call[:5]
        if arg_bytes is None:
            arg_bytes = self.cleanup.get(target)
        if arg_bytes is None:
            arg_bytes = 4 * self.image.signatures.get(target, {}).get("stack_args", 0)
        words = min(arg_bytes // 4, 16)
        # Words the callee never reads cannot matter (and are often register saves
        # the push count took for arguments).
        reads = self.image.callee_arg_reads(target)
        if reads is not None and target in self.custom_conv:
            # A /GL custom convention's register arguments lead the compared words
            # (Machine._call_record); the body's reads count its stack words only.
            reads += len(self.custom_conv[target])
        if target in self.noreturn and not words:
            # Nothing cleans up after a call that never returns: the callee's own
            # argument reads say how many words it takes.
            return 16 if reads is None else min(reads, 16)
        return words if reads is None else min(words, reads)

    def run(self, address, obj, symbol, spec):
        res = Result(address)
        res.instructions = self.image.instructions(address)
        # dead=A-B: instructions of the original that provably cannot run (the
        # PON_TEST comment must give the reason); excluded from coverage only.
        for item in spec["dead"]:
            lo, _, hi = item.partition("-")
            lo, hi = int(lo, 16), int(hi or lo, 16)
            res.instructions = [a for a in res.instructions if not lo <= a <= hi]
        # The `int3` the compiler places after a call that never returns cannot run.
        res.instructions = [a for a in res.instructions if a not in self._after_noreturn(address)]
        blob, _layout, syms, code = coff.load(obj, RECON_BASE, self.symmap.resolve, {symbol})
        self._recon_end = RECON_BASE + len(blob)
        recon_entry = syms[symbol]
        alias = {recon_entry: address}
        executed = {int(x, 16) for x in spec["execute"]}
        # shallow=callee: its own body runs for real, its callees are stubs again.
        shallow = {int(x, 16) for x in spec["shallow"]}
        site_args = self.image.push_counts(address)
        # stub=callee:... on a transparent helper (fabs, memcmp, strcmp, ...) stubs it in
        # this test (recorded like any stubbed call) instead of running it.
        transparent = self.transparent - {int(item.split(":", 1)[0], 16) for item in spec["stub"]}
        deref = {a: list(v) for a, v in self.deref.items()}
        for item in spec["deref"]:
            # deref=callee:WHERE:bytes -> compare that many bytes at WHERE when the call is made
            callee, entry = parse_deref(item)
            check_register_target(f"deref={item}", callee, entry[0], self.custom_conv)
            deref.setdefault(callee, []).append(entry)
        for seed in range(spec["seeds"]):
            res.seeds += 1
            regs, stack = self._inputs(spec, seed)
            # Original with a /GL register convention: leading arguments in registers.
            orig_regs, orig_stack = dict(regs), list(stack)
            for r in self.custom_conv.get(address, ()):
                orig_regs[REGS[r]] = orig_stack.pop(0)
            states = []
            # The reconstructed object is mapped in both machines (the original
            # cannot run it: it is not in its allowed code), so a random pointer
            # into RECON_BASE reads the same bytes in both builds.
            for entry, allowed, extra, regs, stack in (
                    (address, self.image.body(address), ((RECON_BASE, blob),), orig_regs, orig_stack),
                    (recon_entry, code, ((RECON_BASE, blob),), regs, stack)):
                m = Machine(self.image, seed, extra=extra, transparent=transparent, executed=executed,
                            signatures=self.image.signatures, stub_stack_bytes=dict(self.stub_stack_bytes))
                m.custom_conv = self.custom_conv
                m.custom_ret = self.custom_ret
                m.returns_this = set(self.returns_this)
                m.noreturn = self.noreturn
                m.deref = deref
                m.shallow = shallow
                if spec.get("framederef") and spec.get("stackfill"):
                    m.frame_deref = int(spec["framederef"], 0)
                if entry == address:
                    m.site_args = site_args
                    m.is_original = True
                self._poke(m, spec, seed)
                if spec.get("stackfill"):
                    # The frames' stack below the entry filled with a byte instead of zeros
                    # (both builds): a local the original sets and the reconstruction
                    # leaves uninitialised then shows (a zero stack hides it when the
                    # original stores 0).
                    m.uc.mem_write(STACK_BASE, bytes([int(spec["stackfill"], 0) & 0xFF]) * (INIT_ESP - STACK_BASE))
                try:
                    outcome = m.run(entry, allowed, regs, stack, alias)
                except Inconclusive as e:
                    outcome = f"inconclusive: {e}"
                m.entry_regs = regs
                m.frame_end = m.entry_esp + 4 + 4 * len(stack)   # return address + argument slots
                states.append((m, outcome))
            (m1, o1), (m2, o2) = states
            res.covered |= m1.covered
            # Both builds ran away (instruction limit, or the lazy-page limit: e.g. a
            # walk through lazily filled memory that never ends): nothing to compare.
            if "inconclusive" in o1 or "inconclusive" in o2 or o1 == o2 == "timeout" or \
                    ("'lazy-limit'" in o1 and "'lazy-limit'" in o2):
                res.inconclusive.append(o1 if "inconclusive" in o1 else o2)
                continue
            diffs = self._compare(spec, seed, m1, o1, m2, o2, alias, res)
            if diffs:
                res.failures.append(dict(seed=seed, mode=mode_for(seed), diffs=diffs[:12]))
        return res

    @staticmethod
    def _deref_diff(s1, s2, same):
        """Compare deref snapshots word by word (pointers relaxed like arguments)."""
        for (where, offset, d1), (_w, _o, d2) in zip(s1, s2):
            label = deref_label(where, offset)
            if d1 is None or d2 is None:
                if d1 != d2:
                    return f"{label}: unreadable in one build"
                continue
            for off in range(0, len(d1) - len(d1) % 4, 4):
                v1 = struct.unpack_from("<I", d1, off)[0]
                v2 = struct.unpack_from("<I", d2, off)[0]
                if not same(v1, v2):
                    return f"{label} [+0x{off:X}]: 0x{v1:08X} / 0x{v2:08X}"
            if len(d1) % 4 and d1[-(len(d1) % 4):] != d2[-(len(d2) % 4):]:
                return f"{label} tail bytes differ"
        return None

    @staticmethod
    def _frame_deref_diff(f1, f2, words, fill, starts1=(), starts2=(), saved=(), eh=0, body=()):
        """framederef=: bytes behind a compared argument (or ECX/EDX) that points into the
        frame in both builds, which the original has set and the reconstruction still holds
        as the stack fill: a candidate for a field the original sets before the call and
        the reconstruction leaves uninitialised. Only bytes below the next frame address
        passed to a call (in either build) count: beyond it lies another object. Bytes past
        the object's end up to there are other locals (the frames' layouts differ), so a
        report is a candidate to triage."""
        out = []
        for key in sorted(set(f1) & set(f2), key=str):
            if isinstance(key, int) and key >= words:
                continue
            (p1, d1), (p2, d2) = f1[key], f2[key]
            s1, s2 = p1 & 3, p2 & 3          # the snapshots start at the aligned word
            lim = min(len(d1) - s1, len(d2) - s2, min((q - p1 for q in starts1 if q > p1), default=len(d1)),
                      min((q - p2 for q in starts2 if q > p2), default=len(d2)))
            offs = [o for o in range(lim) if d1[o + s1] != fill and d2[o + s2] == fill]
            # A word holding an entry register's value is a register save or a `push ecx`
            # that reserved a local (MSVC); one holding an address in the function's own code
            # is a stale return address (an earlier call's, __EH_prolog's): not fields.
            def stale(o, p1=p1, d1=d1):
                w = (p1 + o) - (p1 & ~3) & ~3
                if not 0 <= w <= len(d1) - 4:
                    return False
                v = struct.unpack_from("<I", d1, w)[0]
                return v in saved or any(lo <= v < hi for lo, hi in body)
            offs = [o for o in offs if not stale(o)]
            # The original's EH registration record (MSVC C++ EH; the reconstruction has none):
            # next, handler and the state word the function updates at each scope change.
            offs = [o for o in offs if not eh <= p1 + o < eh + 12]
            if offs:
                label = f"*{key}" if isinstance(key, str) else f"*arg{key}"
                runs = []                       # offsets as ranges: 0x10-0x17,0x30
                for o in offs:
                    if runs and runs[-1][1] == o - 1:
                        runs[-1][1] = o
                    else:
                        runs.append([o, o])
                text = ",".join(f"0x{a:X}" if a == b else f"0x{a:X}-0x{b:X}" for a, b in runs)
                out.append(f"{label}+{text} set only by the original")
        return "; ".join(out) or None

    def _after_noreturn(self, address):
        """Instructions after a call to a noreturn callee, up to the next jump target:
        they cannot run (the compiler's `int3`, or an epilogue it kept)."""
        cache = self.__dict__.setdefault("_after_noreturn_cache", {})
        if address not in cache:
            from capstone import CS_ARCH_X86, CS_MODE_32, Cs
            md = Cs(CS_ARCH_X86, CS_MODE_32)
            insns = []
            for s, e in self.image.body(address):
                insns += list(md.disasm(self.image.data[s - self.image.base:e - self.image.base], s))
            insns.sort(key=lambda i: i.address)
            targets = {int(i.op_str, 16) for i in insns
                       if i.mnemonic.startswith("j") and i.op_str.startswith("0x")}
            out, dead = set(), False
            for ins in insns:
                if ins.address in targets:
                    dead = False
                if dead:
                    out.add(ins.address)
                elif (ins.mnemonic == "call" and ins.op_str.startswith("0x")
                      and int(ins.op_str, 16) in self.noreturn):
                    dead = True
            cache[address] = out
        return cache[address]

    # ---- inputs ----------------------------------------------------------
    def _inputs(self, spec, seed):
        regs = dict(INITIAL_REGS)
        self._writes = []
        args = [make_value(k, seed, i, self._writes) for i, k in enumerate(spec["args"])]
        if spec["conv"] == "thiscall":
            regs[UC_X86_REG_ECX] = THIS_PTR if spec["this"] == "ptr" else make_value(spec["this"], seed, 99)
        elif spec["conv"] == "fastcall":
            if args:
                regs[UC_X86_REG_ECX] = args.pop(0)
            if args:
                regs[UC_X86_REG_EDX] = args.pop(0)
        return regs, args

    def _poke(self, m, spec, seed):
        for addr, data in self._writes:
            m.write_bytes(addr, data)
        for item in spec["out"]:
            # out=callee:WHERE[:kind] -> the stub writes a value (default stub value, or of
            # this kind) at WHERE: through argument #index, through ECX/EDX (`ecx@8`: a
            # field of the callee's object), through an argument register of a /GL custom
            # convention (`esi`: the result pointer of 0x000BB581; the reconstruction
            # passes it on the stack), at a fixed address (`*0xADDR`) or through a pointer
            # stored there (`**0xADDR@off`). A custom-convention callee's arguments count
            # register arguments first (as the call record and deref= do).
            callee, where, *kind = item.split(":", 2)
            where, _, offset = where.partition("@")
            if where.startswith("**"):
                where = ("ptr", int(where[2:], 16))
            elif where.startswith("*"):
                where = ("abs", int(where[1:], 16))
            elif where.lower() in REGS:
                where = where.lower()
                check_register_target(f"out={item}", int(callee, 16), where, self.custom_conv)
            else:
                where = int(where)
            entries = m.out_params.setdefault(int(callee, 16), [])
            # Values are drawn per call. `{...}` lists of one call share the draw (lists
            # of equal length give aligned tuples, e.g. an actor and its type); other
            # kinds draw per entry, so the fields of one result (x, y, z of a Vec3,
            # sine and cosine) differ (the first entry keeps the value it always had).
            k = 0 if kind and kind[0].startswith("{") else len(entries)
            value = (lambda n, kind=kind[0], k=k: make_value(kind, seed, 400 + n + 0x10000 * k)) if kind else None
            entries.append((where, int(offset or "0", 0), value))
        for item in spec["stub"]:
            # stub=callee:kind -> that callee's stub returns values of this kind
            # (e.g. {0|1|1|1}), drawn per call so failure paths can be reached on purpose.
            callee, kind = item.split(":", 1)
            if kind == "this":      # a constructor not declared in C++ yet: returns ECX
                m.returns_this.add(int(callee, 16))
            elif kind.startswith("f{") and kind.endswith("}"):
                # stub=callee:f{0|0.5|-1|nan} -> ST0 a float/double-returning stub returns
                addr = int(callee, 16)
                if m.signatures.get(addr, {}).get("ret") not in ("float", "double"):
                    raise ValueError(f"stub={item}: the callee is not known to return float/double "
                                     f"(add a config/callee_types.d row with ret=float or ret=double)")
                choices = [float(x) for x in kind[2:-1].split("|")]
                m.stub_float_returns[addr] = lambda n, choices=choices: \
                    random.Random(seed * 1000003 + (300 + n) * 7907).choice(choices)
            elif "/" in kind:
                # stub=callee:k1/k2/... -> the callee's n-th call returns a value of kind kn (the
                # last kind stays), e.g. ptr/ptr/0/0 to fail two particular allocations.
                kinds, calls = kind.split("/"), []
                m.stub_returns[int(callee, 16)] = lambda n, kinds=kinds, calls=calls: \
                    calls.append(n) or make_value(kinds[min(len(calls), len(kinds)) - 1], seed, 300 + n)
            else:
                m.stub_returns[int(callee, 16)] = lambda n, kind=kind: make_value(kind, seed, 300 + n)
        for i, item in enumerate(spec["poke"]):
            addr, kind = item.split(":")
            # write_bytes maps a lazily filled page first (pokes may target arena memory).
            m.write_bytes(int(addr, 16), struct.pack("<I", make_value(kind, seed, 200 + i) & 0xFFFFFFFF))
        sequences = {}
        for item in spec["poll"]:
            # poll=0xADDR:v1/v2/... -> successive reads of that dword see v1, v2, ... (the
            # last value stays); several poll= for one address: one sequence per seed.
            addr, values = item.split(":")
            sequences.setdefault(int(addr, 16), []).append([int(v, 0) & 0xFFFFFFFF for v in values.split("/")])
        for i, (addr, seqs) in enumerate(sorted(sequences.items())):
            m.polls[addr] = random.Random(seed * 1000003 + (500 + i) * 7907).choice(seqs)
        for item in spec["guard"]:
            # guard=0xADDR[-0xEND] -> the first write into these pages stops the run (a trap:
            # calls and memory up to it are compared), e.g. to end a loop of 2^31 iterations.
            lo, _, hi = item.partition("-")
            lo, hi = int(lo, 16), int(hi or lo, 16)
            m.guards.update(range(lo & ~(PAGE - 1), (hi & ~(PAGE - 1)) + PAGE, PAGE))

    # ---- comparison -------------------------------------------------------
    def _compare(self, spec, seed, m1, o1, m2, o2, alias, res):
        if o1 != o2:
            return [f"outcome: original {o1} / reconstructed {o2}"]
        # Both stopped at a trap instruction (e.g. int3 after a call that never
        # returns): no return value or stack cleanup to compare, but calls and
        # memory up to the trap are.
        trapped = o1.startswith(("trap: ('interrupt'", "trap: ('noreturn'", "trap: ('guard'"))
        if o1 != "returned" and not trapped:
            return []  # same fault/timeout in both; nothing more to compare
        regions = [(self.image.base, self.image.base + len(self.image.data))]  # whole image, incl. code and .rdata
        s1, s2 = m1.state(regions), m2.state(regions)
        diffs = []

        def same(v1, v2):
            if v1 == v2:
                return True
            if alias.get(v2) == v1:
                res.relaxed += 1
                return True
            # Pointers into the callee's own frame (addresses of locals, or of its
            # argument slots, which MSVC reuses as locals) depend on the compiler's
            # stack layout, not on behaviour.
            if STACK_BASE <= v1 < m1.frame_end and STACK_BASE <= v2 < m2.frame_end:
                res.relaxed += 1
                return True
            # A string literal of the reconstruction (in its own object) and the
            # original's copy in .rdata. Only literals qualify: two different
            # addresses of the original image with equal bytes (e.g. vftables
            # sharing slot 0) are a real difference.
            a = m1.c_string(v1)
            b = m2.c_string(v2) if RECON_BASE <= v2 < self._recon_end else None
            if a is not None and a == b:
                res.relaxed += 1
                return True
            return False

        r1, r2, ret = s1["regs"], s2["regs"], spec["ret"] if not trapped else "void"
        if ret in ("int", "ptr"):
            if not same(r1[UC_X86_REG_EAX], r2[UC_X86_REG_EAX]):
                diffs.append(f"eax: 0x{r1[UC_X86_REG_EAX]:08X} / 0x{r2[UC_X86_REG_EAX]:08X}")
        elif ret == "bool":
            if (r1[UC_X86_REG_EAX] & 0xFF) != (r2[UC_X86_REG_EAX] & 0xFF):
                diffs.append(f"al: 0x{r1[UC_X86_REG_EAX] & 0xFF:02X} / 0x{r2[UC_X86_REG_EAX] & 0xFF:02X}")
        elif ret == "int16":
            if (r1[UC_X86_REG_EAX] & 0xFFFF) != (r2[UC_X86_REG_EAX] & 0xFFFF):
                diffs.append("ax differs")
        elif ret == "int64":
            if (r1[UC_X86_REG_EAX], r1[UC_X86_REG_EDX]) != (r2[UC_X86_REG_EAX], r2[UC_X86_REG_EDX]):
                diffs.append("edx:eax differs")
        elif ret in ("float", "double") and res.address in self.custom_ret:
            # The original returns the float in XMM0, the reconstruction in ST0 (which must
            # hold exactly that float; the x87 stack depth differs by design).
            want, got = r1[UC_X86_REG_XMM0], x87_to_float_bits(s2["fp"][0])
            if want != got:
                diffs.append(f"xmm0/st0: 0x{want:08X} / {'not a float' if got is None else f'0x{got:08X}'}")
        elif ret in ("float", "double"):
            if s1["fp"] != s2["fp"]:
                diffs.append(f"st0/top: {s1['fp']} / {s2['fp']}")
        # Stack cleanup, relative to entry (a /GL register convention changes where
        # the arguments are, not how much the function pops beyond them).
        d1 = r1[UC_X86_REG_ESP] - m1.entry_esp   # 4 + bytes the callee popped
        d2 = r2[UC_X86_REG_ESP] - m2.entry_esp
        if d1 != d2 and not trapped:
            diffs.append(f"esp after return: 0x{r1[UC_X86_REG_ESP]:08X} / 0x{r2[UC_X86_REG_ESP]:08X}")
        for reg in (CALLEE_SAVED if not trapped else ()):
            for who, m, r in (("original", m1, r1), ("reconstructed", m2, r2)):
                if r[reg] != m.entry_regs.get(reg, INITIAL_REGS[reg]):
                    diffs.append(f"{who} clobbered {REG_NAMES[reg]}")

        c1, c2 = s1["calls"], s2["calls"]
        frame_notes = []
        # framederef=: frame addresses passed to any compared call (argument words, ECX/EDX)
        # in each build; an object passed at p ends at the next such address above it.
        starts1, starts2 = set(), set()
        constructed1, constructed2 = set(), set()
        for a, b in zip(c1, c2):
            if len(a) > 6 and len(b) > 6:
                # the compared words, or the words the original's call site pushed (a stubbed
                # virtual call's count is often unknown)
                k = max(self._arg_words(a), m1.site_args.get(a[6].get("_ret", (0, b""))[0], 0))
                starts1.update(v for key, (v, _d) in a[6].items() if not isinstance(key, int) or key < k)
                starts2.update(v for key, (v, _d) in b[6].items() if not isinstance(key, int) or key < k)
        for i in range(max(len(c1), len(c2))):
            if i >= len(c1) or i >= len(c2):
                k = 4
                diffs.append(f"call #{i}: {fmt_call(c1[i], k) if i < len(c1) else '-'} / "
                             f"{fmt_call(c2[i], k) if i < len(c2) else '-'}")
                break
            a, b = c1[i], c2[i]
            k = self._arg_words(a)
            masks = list(self.arg_masks.get(a[0], []))
            for item in spec["argmask"]:
                # argmask=callee:index:mask -> compare only these bits of that argument
                # (e.g. a partly assigned bit-field passed by value).
                callee, index, mask = item.split(":")
                if int(callee, 16) == a[0]:
                    index = int(index)
                    masks += [0xFFFFFFFF] * (index + 1 - len(masks))
                    masks[index] &= int(mask, 16)
            wa = [x & masks[j] if j < len(masks) else x for j, x in enumerate(a[3][:k])]
            wb = [y & masks[j] if j < len(masks) else y for j, y in enumerate(b[3][:k])]
            if a[0] != b[0] or not all(
                    x is None and y is None or (x is not None and y is not None and same(x, y))
                    for x, y in zip((a[1], a[2], *wa), (b[1], b[2], *wb))):
                diffs.append(f"call #{i}: {fmt_call(a, k)} / {fmt_call(b, k)}")
                break
            bad = self._deref_diff(a[5], b[5], same)
            if bad:
                diffs.append(f"call #{i}: {fmt_call(a, k)}: {bad}")
                break
            if len(a) > 6 and len(b) > 6:
                # An object built by a stubbed constructor: its bytes are the frame's earlier
                # contents in the original, the fill in the reconstruction; skip it at the
                # constructor's call and after.
                fa, fb = dict(a[6]), dict(b[6])
                eh = fa.pop("_eh", (0, b""))[0]
                site = fa.pop("_ret", (0, b""))[0]
                fb.pop("_eh", None)
                fb.pop("_ret", None)
                if a[0] in m1.returns_this and "ecx" in fa and "ecx" in fb:
                    constructed1.add(fa["ecx"][0])
                    constructed2.add(fb["ecx"][0])
                if a[0] == VECTOR_CTOR_ITERATOR and 0 in fa and 0 in fb:     # (array, size, count, ctor)
                    constructed1.add(fa[0][0])
                    constructed2.add(fb[0][0])
                for key in list(fa):
                    if key in fb and (fa[key][0] in constructed1 or fb[key][0] in constructed2):
                        del fa[key], fb[key]
                bad = self._frame_deref_diff(fa, fb, k, int(spec["stackfill"], 0) & 0xFF, starts1, starts2,
                                             {v for v in m1.entry_regs.values() if v >= 0x10000}
                                             | set(INITIAL_REGS.values()), eh,
                                             self.image.body(res.address))
                if bad:      # listed after the other differences (a candidate, see the method)
                    frame_notes.append(f"call #{i}: {fmt_call(a, k)}: framederef {bad} (returns to 0x{site:08X})")

        for start, _end in regions:
            diffs += self._mem_diff(start, s1["mem"][start], s2["mem"][start], same)
        for page in sorted(set(s1["lazy"]) | set(s2["lazy"])):
            p1 = s1["lazy"].get(page) or page_fill(seed, page)
            p2 = s2["lazy"].get(page) or page_fill(seed, page)
            if trapped and page == KPCR:
                # Stopped inside the function: the original's exception frame (MSVC EH,
                # compiler plumbing) is still linked at fs:[0].
                p1, p2 = b"\0" * 4 + p1[4:], b"\0" * 4 + p2[4:]
            diffs += self._mem_diff(page, p1, p2, same)
        # The caller's frame above the argument slots (writes to argument slots are
        # not observable by the caller).
        o1 = INIT_ESP - (m1.entry_esp + 4)
        o2 = INIT_ESP - (m2.entry_esp + 4)
        diffs += self._mem_diff(INIT_ESP, s1["stack"][o1:], s2["stack"][o2:], same, label="stack")
        return diffs + frame_notes

    @staticmethod
    def _mem_diff(base, b1, b2, same, label="mem"):
        if b1 == b2:
            return []
        out = []
        n = min(len(b1), len(b2)) & ~3
        for o in range(0, n, 4):
            if b1[o:o + 4] != b2[o:o + 4]:
                v1, v2 = struct.unpack_from("<I", b1, o)[0], struct.unpack_from("<I", b2, o)[0]
                if not same(v1, v2):
                    out.append(f"{label} 0x{base + o:08X}: 0x{v1:08X} / 0x{v2:08X}")
                    if len(out) >= 8:
                        break
        return out


def x87_to_float_bits(reg):
    """Unicorn's 80-bit register (mantissa, sign|exponent) -> the float's bits, or None
    when the value is not exactly a float."""
    mantissa, se = reg
    sign, exp = se >> 15, se & 0x7FFF
    if exp == 0x7FFF:                       # inf / NaN: the fraction's top 23 bits
        frac = (mantissa >> 40) & 0x7FFFFF
        return (sign << 31) | (0xFF << 23) | frac
    if mantissa == 0:
        return sign << 31
    if mantissa & ((1 << 40) - 1):
        return None                         # more than 24 significant bits
    value = mantissa * 2.0 ** (exp - 16383 - 63)
    bits = struct.unpack("<I", struct.pack("<f", value))[0]
    if struct.unpack("<f", struct.pack("<I", bits))[0] != value:
        return None                         # out of float range or below its denormals
    return bits | (sign << 31)


def fmt_call(c, k):
    target, ecx, edx, window = c[:4]
    regs = "".join(f" {n}=0x{v:X}" for n, v in (("ecx", ecx), ("edx", edx)) if v is not None)
    return f"0x{target:08X}({', '.join(f'0x{a:X}' for a in window[:k])}){regs}"
