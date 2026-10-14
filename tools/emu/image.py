"""The original program image (PE wrapper) plus per-function metadata."""
import csv
import json
import os
import re

from .machine import PAGE, scan_ret_bytes

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))


def parse_signature(sig, body=""):
    """Ghidra signature (decompiler header preferred) -> {conv, ret, stack_args}.

    A body that reads `in_ECX` marks a function that takes `this` in ECX even
    when Ghidra did not assign __thiscall.
    """
    m = re.match(r"^(.*?)\s*(__\w+)?\s+([^\s(]+)\((.*)\)$", " ".join(sig.split()))
    if not m:
        return {}
    ret_type, conv, _name, params = m.groups()
    conv = (conv or "__cdecl").lstrip("_")
    params = [p.strip() for p in params.split(",") if p.strip() and p.strip() not in ("void", "...")]
    if conv == "thiscall" and params:
        params = params[1:]
    if conv == "fastcall":
        params = params[2:]
    if conv == "cdecl" and "in_ECX" in body:
        conv = "thiscall"
    ret_type = ret_type.replace("__", "").strip()
    ret = "float" if ret_type == "float" else "double" if ret_type in ("double", "longdouble", "float10") \
        else "void" if ret_type == "void" else "int"
    return dict(conv=conv, ret=ret, stack_args=min(len(params), 16))


class Image:
    def __init__(self, root=ROOT):
        self.root = root
        manifest = json.load(open(os.path.join(root, "analysis", "binary", "pe_wrapper.json")))
        self.base = int(manifest["image_base"], 16)
        self.data = open(os.path.join(root, "extracted", "pe", "default.pe.exe"), "rb").read()
        self.map_start = self.base
        self.map_size = (len(self.data) + PAGE - 1) & ~(PAGE - 1)
        self.sections = [dict(s, start=int(s["va"], 16), end=int(s["va"], 16) + int(s["vsize"], 16))
                         for s in manifest["sections"]]
        self.code = [(s["start"], s["end"]) for s in self.sections if s["kind"] == "code"]
        self.writable = [(s["start"], s["end"]) for s in self.sections if s["writable"]]
        self._ret = {}
        self.overrides = self._load_overrides()

        self.functions, self.signatures = {}, {}
        db = os.path.join(root, "analysis", "functions", "function_db.csv")
        decomp_path = os.path.join(root, "analysis", "functions", "decomp.json")
        decomp = json.load(open(decomp_path)) if os.path.exists(decomp_path) else {}
        for r in csv.DictReader(open(db)):
            a = int(r["address"], 16)
            self.functions[a] = r
            code = decomp.get(r["address"])
            if code and "{" in code:
                header, body = code.split("{", 1)
                sig = parse_signature(header, body)
            else:
                sig = parse_signature(r["signature"])
            if sig:
                self.signatures[a] = sig
        self.bodies = json.load(open(os.path.join(root, "analysis", "functions", "bodies.json")))
        from . import kernel
        ksyms, self.kernel_stub_bytes, ksigs = kernel.load(root)
        self.signatures.update(ksigs)
        by_slot = {}
        for name, slot in ksyms.items():
            m = re.search(r"@(\d+)$", name)
            by_slot[slot] = int(m.group(1)) if m and not name.startswith("__imp_@") else 0
        self.kernel_slot_bytes = by_slot

    def body(self, addr):
        """[(start, end_exclusive)] of an original function (config/function_overrides.tsv wins)."""
        if addr in self.overrides:
            return self.overrides[addr]
        return [(int(s, 16), int(e, 16) + 1) for s, e in self.bodies[f"0x{addr:08X}"]]

    def _load_overrides(self):
        """address<TAB>ranges ("0xA-0xB,0xC-0xD", inclusive ends)<TAB>reason."""
        from . import config
        out = {}
        for row in config.rows(self.root, "function_overrides.tsv"):
            addr, ranges = row[:2]
            out[int(addr, 16)] = [(int(a, 16), int(b, 16) + 1) for a, b in (r.split("-") for r in ranges.split(","))]
        return out

    def is_code(self, addr):
        return any(s <= addr < e for s, e in self.code)

    def ret_bytes(self, addr):
        if addr not in self._ret:
            if not self.is_code(addr):
                self._ret[addr] = None
            else:
                n = self._body_ret_bytes(addr)
                if n is None:
                    o = addr - self.base
                    n = scan_ret_bytes(self.data[o:o + 0x4000], addr)
                self._ret[addr] = n
        return self._ret[addr]

    def callee_arg_reads(self, addr):
        """Stack argument words the function's own body reads (highest index + 1),
        or None when that cannot be known safely: no known body, an argument
        whose address is taken (varargs, escape), a tail call or indirect jump,
        or a stack depth that cannot be followed. Arguments a callee never reads
        cannot change its behaviour, so callers' extra words need not match."""
        cache = self.__dict__.setdefault("_arg_reads_cache", {})
        if addr in cache:
            return cache[addr]
        cache[addr] = n = self._arg_reads(addr)
        return n

    def _arg_reads(self, addr):
        if f"0x{addr:08X}" not in self.bodies and addr not in self.overrides:
            return None
        from capstone import CS_ARCH_X86, CS_MODE_32, Cs
        md = Cs(CS_ARCH_X86, CS_MODE_32)
        ranges = self.body(addr)
        insns = []
        for s, e in ranges:
            insns += list(md.disasm(self.data[s - self.base:e - self.base], s))
        insns.sort(key=lambda i: i.address)
        prologue_helpers = {0x001F98E8, 0x001FBD27, 0x001FC7C0}
        d, ebp_base, top, at_target, unreachable = 0, None, -1, {}, False
        pushed = 0                         # bytes pushed since the previous call
        d0, prologue = 0, True             # depth after the prologue's register saves
        ebx_base = None                    # aligned frame: `mov ebx, esp; and esp, -16`
        mem_ebx = re.compile(r"(?:(byte|word|dword|qword|xmmword|tbyte) ptr )?\[ebx(?: ([+-]) (0x[0-9a-f]+|\d+))?\]")
        mem = re.compile(r"(?:(byte|word|dword|qword|xmmword|tbyte) ptr )?\[(esp|ebp)(?: ([+-]) (0x[0-9a-f]+|\d+))?\]")
        for i, ins in enumerate(insns):
            if unreachable:
                d = at_target.get(ins.address, d)
                unreachable = False
            m, ops = ins.mnemonic, ins.op_str
            if m == "lea" and ops == "esp, [esp]":
                continue                   # alignment padding (a no-op)
            if prologue and not ((m == "push" and ops in ("ebx", "esi", "edi", "ebp", "ecx"))
                                 or (m == "sub" and ops.startswith("esp, ")) or (m == "mov" and ops == "ebp, esp")):
                prologue, d0 = False, d
                pushed = 0
            refs = mem.findall(ops)
            if ebx_base is not None:
                refs += [(size, "ebx", sign, off) for size, sign, off in mem_ebx.findall(ops)]
            for size, reg, sign, off in refs:
                k = (int(off, 0) if off else 0) * (-1 if sign == "-" else 1)
                if reg == "ebx":
                    rel = k - ebx_base
                elif reg == "esp":
                    if d is None:
                        if ebp_base is None and ebx_base is None:
                            return None    # esp depth lost: this may be an argument read
                        continue
                    rel = k - d - 4
                else:
                    if ebp_base is None:
                        continue
                    rel = k - ebp_base
                if rel < 0:
                    continue
                if m == "lea":
                    return None            # address of an argument: varargs or escape
                words = {"qword": 2, "tbyte": 3, "xmmword": 4}.get(size, 1)
                top = max(top, (rel + 4 * words - 1) // 4)
            if m == "push":
                d = None if d is None else d + 4
                pushed += 4
            elif m == "pop":
                d = None if d is None else d - 4
                pushed = max(0, pushed - 4)
            elif m in ("sub", "add") and ops.startswith("esp, "):
                imm = ops.split(", ")[1]
                if d is not None and re.fullmatch(r"0x[0-9a-f]+|\d+", imm):
                    d += int(imm, 0) * (1 if m == "sub" else -1)
                else:
                    d = None
                pushed = pushed + int(imm, 0) if m == "sub" and re.fullmatch(r"0x[0-9a-f]+|\d+", imm) else 0
            elif m == "mov" and ops == "ebp, esp":
                ebp_base = None if d is None else d + 4
            elif m == "mov" and ops == "ebx, esp" and d is not None:
                ebx_base = d + 4
            elif ebx_base is not None and ops.split(",")[0].strip() in ("ebx", "bx", "bl", "bh") and m not in ("cmp", "test", "push"):
                return None                # ebx reused: the aligned frame cannot be followed
            elif ops.split(",")[0].strip() == "esp" and m not in ("cmp", "test"):
                d = None                   # esp changed in a way not followed (mov esp, ebp; leave)
            elif m == "leave":
                d = None
            if m == "call":
                if ops.startswith("0x") and int(ops, 16) in prologue_helpers:
                    ebp_base, d = 8, None  # __EH_prolog: standard ebp frame, esp depth unknown
                else:
                    n = self.ret_bytes(int(ops, 16)) if ops.startswith("0x") else None
                    if n is None:
                        above = None if (d is None or d0 is None) else max(0, d - d0)
                        if above is not None:
                            pushed = min(pushed, above)
                        n = self._unknown_callee_pops(insns, i, pushed, above)
                    d = None if d is None else d - n
                pushed = 0
            if m.startswith("j"):
                if not ops.startswith("0x"):
                    return None            # indirect jump (switch table or tail call)
                t = int(ops, 16)
                if not any(a <= t < b for a, b in ranges):
                    return None            # tail call: the target reads the arguments
                at_target.setdefault(t, d)
                if m == "jmp":
                    unreachable = True
            if m == "ret":
                unreachable = True
        return top + 1

    def _unknown_callee_pops(self, insns, i, pushed, above=None):
        """Bytes popped by the callee of insns[i] (an indirect call or a callee whose
        `ret N` is unknown). It can only pop the `pushed` bytes pushed for it (pushed
        since the previous call, not counting the prologue's saves); `above` is the
        depth above the prologue (ours plus bytes still pending from earlier
        caller-cleaned calls), when known. MSVC cleans cdecl calls with `add esp, M`,
        often merged with the cleanup of other calls: following the code up to the
        next `add esp, M` (other unknown calls taken as caller-cleaned), M covering
        our bytes means the caller cleans (0), M covering only the others means the
        callee popped ours. Anything else (a branch, an epilogue, no match) is
        undecided and assumes the callee popped all: over-estimating pops makes later
        reads look further up the stack, so more argument words are compared, never
        fewer."""
        if not pushed:
            return 0
        prior = None if above is None else above - pushed
        later, popped, lp = 0, 0, 0        # `pop ecx` frees 4 bytes like `add esp, 4`
        for j in range(i + 1, min(i + 400, len(insns))):
            ins = insns[j]
            m, ops = ins.mnemonic, ins.op_str
            if m == "push":
                later += 4
            elif m == "pop" and ops != "ecx":
                later -= 4
            elif m == "sub" and re.fullmatch(r"esp, (0x[0-9a-f]+|\d+)", ops):
                later += int(ops.split(", ")[1], 0)
            elif (m == "add" and ops.startswith("esp, ")) or (m == "pop" and ops == "ecx"):
                imm = ops.split(", ")[1] if m == "add" else "4"
                if not re.fullmatch(r"0x[0-9a-f]+|\d+", imm):
                    break
                rest = [x.mnemonic for x in insns[j + 1:j + 6]]
                if "ret" in rest and all(x in ("pop", "ret") for x in rest[:rest.index("ret")]):
                    break                  # epilogue: may free locals as well
                k = int(imm, 0) + popped
                if k in (later + pushed, None if prior is None else later + pushed + prior):
                    return 0               # cleans our bytes: caller-cleaned (cdecl)
                if m == "pop":
                    popped, lp = k, later  # more `pop ecx` may follow: judged at the end
                    continue
                if k == later or (prior is not None and k == later + prior):
                    return pushed          # cleans the others only: the callee popped ours
                if later < k <= later + pushed or (prior is not None and later + prior < k <= later + pushed + prior):
                    return 0               # more than the others' bytes: ours are cleaned too (cdecl)
                break
            elif m == "call":
                if ops.startswith("0x"):
                    n = self.ret_bytes(int(ops, 16))
                    if n is None:
                        break
                    later -= n
            elif m.startswith("j") or m in ("ret", "leave") or ops.split(",")[0].strip() == "esp":
                break
        if popped and lp < popped <= lp + pushed:
            return 0                       # `pop ecx` cleaned part of what we counted: cdecl
        return pushed

    def _body_ret_bytes(self, addr, depth=0):
        """`ret N` immediate found inside the function's known body; a function that
        ends in a tail call (`jmp` out of its body) pops what the target pops.
        None when the body is unknown or has neither."""
        if f"0x{addr:08X}" not in self.bodies and addr not in self.overrides:
            return None
        from capstone import CS_ARCH_X86, CS_MODE_32, Cs
        md = Cs(CS_ARCH_X86, CS_MODE_32)
        ranges = self.body(addr)
        tail = None
        for s, e in ranges:
            for ins in md.disasm(self.data[s - self.base:e - self.base], s):
                if ins.mnemonic == "ret":
                    return int(ins.op_str, 16) if ins.op_str else 0
                if ins.mnemonic == "jmp" and ins.op_str.startswith("0x"):
                    t = int(ins.op_str, 16)
                    if not any(a <= t < b for a, b in ranges):
                        tail = t
        if tail is not None and depth < 4 and self.is_code(tail):
            n = self._body_ret_bytes(tail, depth + 1)
            if n is None:
                o = tail - self.base
                n = scan_ret_bytes(self.data[o:o + 0x4000], tail)
            return n
        return None

    def site_cleanup(self, ret_addr):
        """Stack bytes the caller pops right after a call returning to ret_addr, or None."""
        if not self.is_code(ret_addr):
            return None
        from capstone import CS_ARCH_X86, CS_MODE_32, Cs
        md = Cs(CS_ARCH_X86, CS_MODE_32)
        o = ret_addr - self.base
        pops = 0
        for ins in md.disasm(self.data[o:o + 16], ret_addr):
            if ins.mnemonic == "add" and ins.op_str.startswith("esp, "):
                return pops + int(ins.op_str.split(", ")[1], 16)
            if ins.mnemonic == "pop" and ins.op_str == "ecx":
                pops += 4
                continue
            break
        return pops or None

    def delayed_cleanup(self, ret_addr):
        """Stack bytes of an `add esp, N` a few instructions after a call (MSVC schedules
        unrelated loads before the cleanup), or None. Stops at anything that moves ESP,
        transfers control or touches the stack pointer."""
        if not self.is_code(ret_addr):
            return None
        from capstone import CS_ARCH_X86, CS_MODE_32, Cs
        md = Cs(CS_ARCH_X86, CS_MODE_32)
        o = ret_addr - self.base
        for n, ins in enumerate(md.disasm(self.data[o:o + 48], ret_addr)):
            if ins.mnemonic == "add" and ins.op_str.startswith("esp, "):
                return int(ins.op_str.split(", ")[1], 16)
            if n >= 6 or "esp" in ins.op_str or ins.mnemonic in ("push", "pop", "call", "ret", "leave", "pushal",
                                                                    "popal", "pushfd", "popfd") \
                    or ins.mnemonic.startswith(("j", "loop", "rep")):
                return None
        return None

    def cleanup_table(self):
        """{callee: most common caller cleanup in bytes} over every direct call site in .text."""
        path = os.path.join(self.root, "analysis", "functions", "call_cleanup.json")
        if os.path.exists(path):
            return {int(k, 16): v for k, v in json.load(open(path)).items()}
        from collections import Counter, defaultdict
        from capstone import CS_ARCH_X86, CS_MODE_32, Cs
        md = Cs(CS_ARCH_X86, CS_MODE_32)
        seen = defaultdict(Counter)
        for key, ranges in self.bodies.items():
            for s, e in ranges:
                s, e = int(s, 16), int(e, 16) + 1
                for ins in md.disasm(self.data[s - self.base:e - self.base], s):
                    if ins.mnemonic == "call" and ins.op_str.startswith("0x"):
                        n = self.site_cleanup(ins.address + ins.size)
                        if n:
                            seen[int(ins.op_str, 16)][n] += 1
        table = {t: c.most_common(1)[0][0] for t, c in seen.items()}
        with open(path, "w") as f:
            json.dump({f"0x{k:08X}": v for k, v in sorted(table.items())}, f)
        return table

    def push_counts(self, addr):
        """{return address: argument words} for each call in an original function.

        Simulates the pushes on the stack and who owns them. MSVC passes stack
        arguments with push:
          * a cdecl (or unknown) call tentatively owns the pushes made since
            the previous call;
          * a callee that pops its own arguments (`ret N`, kernel stdcall)
            owns exactly the top N/4 pushes, taking them away from an earlier
            call if needed (arguments evaluated before a nested call);
          * at a caller cleanup (`add esp, X` / `pop ecx`), tentatively owned
            pushes that survive the cleanup were register saves, not arguments;
          * register saves at entry / after a prologue helper are ignored.
        """
        from capstone import CS_ARCH_X86, CS_MODE_32, Cs
        md = Cs(CS_ARCH_X86, CS_MODE_32)
        insns = []
        for s, e in self.body(addr):
            insns += list(md.disasm(self.data[s - self.base:e - self.base], s))
        insns.sort(key=lambda i: i.address)
        prologue_helpers = {0x001F98E8, 0x001FBD27, 0x001FC7C0}  # __EH_prolog, __EH_prolog2, __SEH_prolog
        saves = ("ebp", "ebx", "esi", "edi", "ecx")
        out = {}
        stack = []          # owner of each pushed word (return address of the owning call, or None)
        fresh = 0           # pushes since the previous call
        group = set()       # cdecl calls whose arguments are still on the stack
        in_prologue = True
        esp_slots = set()   # outgoing-argument words stored with mov/fstp [esp+k] since the last call
        # Register saves among the pushes (used where no cleanup tells): a callee-saved
        # register's first pushes, as many as the function pops it; later pushes of
        # it are arguments (e.g. ebx = 0 pushed as NULL).
        pops = {}
        for i in insns:
            if i.mnemonic == "pop" and i.op_str in ("ebx", "esi", "edi", "ebp"):
                pops[i.op_str] = pops.get(i.op_str, 0) + 1
        save_pushes, seen = set(), {}
        for i in insns:
            if i.mnemonic == "push" and i.op_str in pops:
                if seen.get(i.op_str, 0) < pops[i.op_str]:
                    save_pushes.add(i.address)
                seen[i.op_str] = seen.get(i.op_str, 0) + 1
        fresh_args = 0      # pushes since the previous call that are not register saves

        def disown(items):
            for owner in items:
                if owner is not None:
                    out[owner] -= 1

        # Stack state flows along jumps: code after an unconditional transfer
        # starts from the state recorded at a jump that targets it.
        at_target, unreachable = {}, False
        for idx, i in enumerate(insns):
            if unreachable:
                stack, fresh, group = at_target.get(i.address, ([], 0, set()))
                stack, group = list(stack), set(group)
                fresh_args = fresh
                unreachable = False
            mnem, ops = i.mnemonic, i.op_str
            if mnem.startswith("j") and ops.startswith("0x"):
                at_target.setdefault(int(ops, 16), (list(stack), fresh, set(group)))
            if mnem in ("jmp", "ret"):
                unreachable = True
            if mnem == "push" and in_prologue and ops in saves:
                continue
            if not (mnem in ("push", "mov", "sub") and (ops in saves or ops.startswith(("ebp, esp", "esp,", "eax, 0x")))):
                in_prologue = False
            if mnem == "call" and ops.startswith("0x") and int(ops, 16) in prologue_helpers:
                in_prologue, stack, fresh, fresh_args = True, [], 0, 0
                continue
            if mnem == "call":
                ret = i.address + i.size
                callee_words = 0
                if ops.startswith("0x"):
                    callee_words = (self.ret_bytes(int(ops, 16)) or 0) // 4
                elif ops.startswith("dword ptr [0x") and int(ops[11:-1], 16) in self.kernel_slot_bytes:
                    callee_words = self.kernel_slot_bytes[int(ops[11:-1], 16)] // 4
                else:
                    # Indirect call (virtual, function pointer): decide from the code
                    # after it whether the caller cleans or the callee popped (MSVC
                    # thiscall/stdcall); callee-popped words leave the stack.
                    pushed = 4 * min(fresh_args, len(stack))
                    callee_words = self._unknown_callee_pops(insns, idx, pushed, 4 * len(stack)) // 4
                if callee_words:
                    taken = stack[-callee_words:] if callee_words <= len(stack) else list(stack)
                    disown(taken)
                    del stack[len(stack) - len(taken):]
                    out[ret] = callee_words
                else:
                    words = fresh
                    imm = self.site_cleanup(ret)
                    delayed = None if imm else self.delayed_cleanup(ret)
                    if imm or delayed:
                        # The caller pops this call's arguments right after it: they are
                        # the top N words, down to the first word an earlier call
                        # (awaiting a deferred cleanup) still owns. Fresh pushes below
                        # them belong to a later call or are register saves. A delayed
                        # cleanup only claims words that are tracked on the stack (it
                        # could also be freeing locals).
                        top, words = len(stack), 0
                        while words < (imm or delayed) // 4:
                            if words == top:
                                if imm:           # untracked stack (sub esp / mov [esp]): trust the cleanup
                                    words = imm // 4
                                break
                            if stack[top - 1 - words] is not None:
                                break
                            words += 1
                    # Words stored at [esp], [esp+4], ... since the previous call are
                    # arguments too (`fstp qword ptr [esp]; call sqrt; pop ecx; ...;
                    # pop ecx`: the first cleanup pops only one of the two words).
                    stored = 0
                    while stored in esp_slots:
                        stored += 1
                    words = max(words, stored)
                    if not imm and ops.startswith("0x") and \
                            self.signatures.get(int(ops, 16), {}).get("conv") in ("thiscall", "fastcall") and \
                            self.callee_arg_reads(int(ops, 16)) == 0:
                        # MSVC thiscall/fastcall callees pop their own stack arguments
                        # (`ret N`): one that returns with a plain `ret` and reads none
                        # takes none, so pushes before it belong to a later call
                        # (`push x; call GetZone; push eax; ...; call f; add esp, N`).
                        # A cdecl callee may be passed words it never reads (an
                        # empty `Stub(1)` with a deferred cleanup), so it keeps them.
                        words = 0
                    out[ret] = words
                    for k in range(max(0, len(stack) - words), len(stack)):
                        stack[k] = ret
                    group.add(ret)
                fresh = fresh_args = 0
                esp_slots.clear()
                continue
            cleanup = 0
            if not fresh and stack and mnem == "add" and ops.startswith("esp, "):
                cleanup = int(ops.split(", ")[1], 16) // 4
            elif not fresh and group and mnem == "pop" and ops == "ecx":
                cleanup = 1
            if cleanup:
                del stack[len(stack) - min(cleanup, len(stack)):]
                # Whatever these calls still own below the cleanup was a register save.
                if mnem == "add" or sum(out[g] for g in group) <= 0:
                    survivors = [o for o in stack if o in group]
                    disown(survivors)
                    stack = [None if o in group else o for o in stack]
                    group = set()
                continue
            if mnem == "push":
                stack.append(None)
                fresh += 1
                fresh_args += i.address not in save_pushes
                esp_slots.clear()
            elif mnem == "pop":
                if stack:
                    owner = stack.pop()
                    if owner is not None:
                        out[owner] -= 1
                fresh = max(0, fresh - 1)
                fresh_args = min(fresh_args, fresh)
                esp_slots.clear()
            elif mnem == "sub" and not in_prologue and re.fullmatch(r"esp, (0x[0-9a-f]+|\d+)", ops) \
                    and int(ops.split(", ")[1], 0) % 4 == 0 and int(ops.split(", ")[1], 0) <= 0x40:
                # Room for arguments filled with mov/fstp [esp+k] (a Vec3 or double by
                # value): the same as pushing that many words.
                n = int(ops.split(", ")[1], 0) // 4
                stack += [None] * n
                fresh += n
                fresh_args += n
                esp_slots.clear()
            elif mnem in ("add", "sub", "mov", "lea") and ops.startswith("esp,"):
                stack, fresh, fresh_args = [], 0, 0
                esp_slots.clear()
            else:
                # Arguments stored into a reused outgoing-argument area
                # (`sub esp, N` once, then `fstp qword ptr [esp]; call sin` ...).
                m = re.match(r"(dword|qword) ptr \[esp(?: \+ (0x[0-9a-f]+|\d+))?\](,?)", ops)
                is_store = m and (mnem in ("fstp", "fst", "fistp", "fist", "fisttp") if not m.group(3)
                                  else not mnem.startswith(("cmp", "test")))
                if is_store:
                    off = int(m.group(2), 0) if m.group(2) else 0
                    if off % 4 == 0:
                        slots = range(off // 4, off // 4 + (2 if m.group(1) == "qword" else 1))
                        esp_slots.update(slots)
                        # A word an earlier call already took as its argument is
                        # reused for a later call (`push ecx; movss [esp], xmm0;
                        # call f; fstp [esp]; push; push; call g` with g popping
                        # 3 words): f keeps its count, the word is unowned again.
                        for k in slots:
                            if k < len(stack) and stack[-1 - k] is not None:
                                stack[-1 - k] = None
        return {k: max(0, v) for k, v in out.items()}

    def instructions(self, addr):
        """Instruction addresses of an original function body."""
        from capstone import CS_ARCH_X86, CS_MODE_32, Cs
        md = Cs(CS_ARCH_X86, CS_MODE_32)
        out = []
        for s, e in self.body(addr):
            out += [i.address for i in md.disasm(self.data[s - self.base:e - self.base], s)]
        return out
