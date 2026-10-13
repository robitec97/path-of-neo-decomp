"""Minimal i386 COFF object reader and loader for the validation harness."""
import re
import struct

SCN_CNT_CODE = 0x20
SCN_CNT_UNINITIALIZED_DATA = 0x80
SCN_LNK_REMOVE = 0x800
SCN_MEM_DISCARDABLE = 0x02000000

REL_ABSOLUTE = 0x00
REL_DIR32 = 0x06
REL_DIR32NB = 0x07
REL_REL32 = 0x14

PON_SECTION = re.compile(r"^\.(text|data|rdata|bss)\$PON_(0x[0-9A-Fa-f]+)$")
PONREF_SECTION = re.compile(r"^\.ponref\$(0x[0-9A-Fa-f]+)$")


class Section:
    def __init__(self, index, name, data, size, flags, relocs):
        self.index, self.name, self.data, self.size, self.flags, self.relocs = index, name, data, size, flags, relocs

    @property
    def is_code(self):
        return bool(self.flags & SCN_CNT_CODE)

    @property
    def loadable(self):
        n = self.name
        return not (self.flags & (SCN_LNK_REMOVE | SCN_MEM_DISCARDABLE)) and not n.startswith(
            (".debug", ".drectve", ".llvm_addrsig", ".ponref")) and self.size > 0

    def pon_address(self):
        m = PON_SECTION.match(self.name)
        return int(m.group(2), 16) if m else None


WEAK_EXTERNAL = 105


class Symbol:
    def __init__(self, index, name, value, section, typ, storage):
        self.index, self.name, self.value, self.section, self.type, self.storage = \
            index, name, value, section, typ, storage
        self.alias = None      # weak external: index of the symbol it falls back to

    @property
    def is_function(self):
        return (self.type >> 4) == 2

    @property
    def is_defined(self):
        return self.section > 0


class CoffObject:
    def __init__(self, path):
        self.path = path
        data = open(path, "rb").read()
        machine, nsec, _ts, symptr, nsym, opt, _ch = struct.unpack_from("<HHIIIHH", data, 0)
        if machine != 0x14C:
            raise ValueError(f"{path}: not an i386 COFF object")
        strtab_off = symptr + nsym * 18
        self._strtab = data[strtab_off:]

        self.sections = []
        for i in range(nsec):
            off = 20 + opt + i * 40
            raw_name = data[off:off + 8]
            vsize, vaddr, rsize, rptr, relptr, _ln, nrel, _nln, flags = struct.unpack_from("<IIIIIIHHI", data, off + 8)
            name = raw_name.rstrip(b"\0").decode("latin-1")
            if name.startswith("/"):
                name = self._string(int(name[1:]))
            relocs = [struct.unpack_from("<IIH", data, relptr + 10 * r) for r in range(nrel)]
            sec_data = None if flags & SCN_CNT_UNINITIALIZED_DATA else data[rptr:rptr + rsize]
            self.sections.append(Section(i + 1, name, sec_data, rsize, flags, relocs))

        self.symbols = {}
        i = 0
        while i < nsym:
            off = symptr + i * 18
            raw = data[off:off + 8]
            value, secnum, typ, storage, naux = struct.unpack_from("<IhHBB", data, off + 8)
            if raw[:4] == b"\0\0\0\0":
                name = self._string(struct.unpack_from("<I", raw, 4)[0])
            else:
                name = raw.rstrip(b"\0").decode("latin-1")
            sym = Symbol(i, name, value, secnum, typ, storage)
            if storage == WEAK_EXTERNAL and naux:
                sym.alias = struct.unpack_from("<I", data, off + 18)[0]
            self.symbols[i] = sym
            i += 1 + naux

    def _string(self, off):
        end = self._strtab.index(b"\0", off)
        return self._strtab[off:end].decode("latin-1")

    def section(self, index):
        return self.sections[index - 1]

    def target(self, sym):
        """Follow weak-external aliases (PON_FUNC definitions are weak) to the defining symbol."""
        seen = 0
        while sym.storage == WEAK_EXTERNAL and sym.alias is not None and seen < 8:
            sym, seen = self.symbols[sym.alias], seen + 1
        return sym

    def public_symbols(self):
        """(public name, defining symbol): external definitions and weak externals."""
        for s in self.symbols.values():
            if s.storage == WEAK_EXTERNAL:
                t = self.target(s)
                if t.is_defined:
                    yield s.name, t
            elif s.is_defined and s.storage == 2 and not s.name.startswith((".", ".weak.")):
                yield s.name, s

    # ---- address annotations ---------------------------------------------
    def pon_definitions(self):
        """{symbol name: original address} for symbols defined in PON sections."""
        out = {}
        # External symbols only; statics are resolved inside their own object.
        for name, s in self.public_symbols():
            addr = self.section(s.section).pon_address()
            if addr is not None:
                out[name] = addr + s.value
        return out

    def pon_references(self):
        """{symbol name: original address} from PON_REF sections."""
        out = {}
        for sec in self.sections:
            m = PONREF_SECTION.match(sec.name)
            if not m:
                continue
            # clang merges PON_REFs to the same address into one section, one
            # relocation per reference.
            for _off, symidx, typ in sec.relocs:
                if typ == REL_DIR32:
                    out[self.symbols[symidx].name] = int(m.group(1), 16)
        return out

    def function_sections(self):
        """{original address: (section, symbol name)} for PON_FUNC definitions."""
        out = {}
        for name, s in self.public_symbols():
            if s.value == 0:
                sec = self.section(s.section)
                addr = sec.pon_address()
                if addr is not None and sec.is_code:
                    out[addr] = (sec, name)
        return out


class LinkError(Exception):
    pass


def load(obj, base, resolve, under_test):
    """Lay out loadable sections from `base` and apply relocations.

    resolve(name) -> original address or None. Symbols in `under_test`
    (names) are bound to the loaded copy; every other symbol with an original
    address is bound to the original. Returns (image bytes, section bases,
    symbol addresses, code ranges).
    """
    # Like a linker's section GC: load only the sections reachable from the
    # function under test through symbols that are not bound to the original.
    def bound_to_original(sym):
        if sym.name in under_test:
            return False
        t = obj.target(sym)
        if t.is_defined and obj.section(t.section).pon_address() is not None:
            return True
        return sym.storage in (2, WEAK_EXTERNAL) and resolve(sym.name) is not None

    roots = {obj.target(s).section for s in obj.symbols.values()
             if s.name in under_test and obj.target(s).is_defined}
    needed, todo = set(), list(roots)
    while todo:
        idx = todo.pop()
        if idx in needed or not obj.section(idx).loadable:
            continue
        needed.add(idx)
        for _off, symidx, _typ in obj.section(idx).relocs:
            sym = obj.symbols[symidx]
            t = obj.target(sym)
            if t.is_defined and not bound_to_original(sym) and t.section not in needed:
                todo.append(t.section)

    layout, cursor = {}, base
    for sec in obj.sections:
        if sec.index in needed:
            cursor = (cursor + 15) & ~15
            layout[sec.index] = cursor
            cursor += sec.size
    blob = bytearray(cursor - base)
    for sec in obj.sections:
        if sec.index in layout and sec.data is not None:
            o = layout[sec.index] - base
            blob[o:o + len(sec.data)] = sec.data

    # Everything in the sections of the function under test (its own section
    # symbol, jump tables, local labels) stays bound to the loaded copy.
    local_sections = roots

    def sym_addr(sym):
        name, sym = sym.name, obj.target(sym)
        if name not in under_test and not (sym.is_defined and sym.section in local_sections):
            if sym.is_defined:
                pon = obj.section(sym.section).pon_address()
                if pon is not None:
                    return pon + sym.value  # defined here, annotated with its original address
            if sym.storage in (2, WEAK_EXTERNAL) or not sym.is_defined:  # external: global map
                orig = resolve(name)
                if orig is not None:
                    return orig
        if sym.is_defined:
            if sym.section not in layout:
                raise LinkError(f"{sym.name} is in non-loadable section {obj.section(sym.section).name}")
            return layout[sym.section] + sym.value
        if sym.section == -1:
            return sym.value
        raise LinkError(f"unresolved symbol {sym.name}")

    unresolved = set()
    for sec in obj.sections:
        if sec.index not in layout:
            continue
        for off, symidx, typ in sec.relocs:
            sym = obj.symbols[symidx]
            try:
                target = sym_addr(sym)
            except LinkError as e:
                unresolved.add(str(e))
                continue
            p = layout[sec.index] + off
            o = p - base
            cur = struct.unpack_from("<I", blob, o)[0]
            if typ == REL_DIR32:
                val = cur + target
            elif typ == REL_REL32:
                val = cur + target - (p + 4)
            elif typ == REL_ABSOLUTE:
                continue
            else:
                raise LinkError(f"unsupported relocation type 0x{typ:X} in {sec.name}")
            struct.pack_into("<I", blob, o, val & 0xFFFFFFFF)
    if unresolved:
        raise LinkError("; ".join(sorted(unresolved)))

    symbols = {}
    for s in obj.symbols.values():
        t = obj.target(s)
        if t.is_defined and t.section in layout:
            symbols[s.name] = layout[t.section] + t.value
    code = [(layout[s.index], layout[s.index] + s.size) for s in obj.sections if s.index in layout and s.is_code]
    return bytes(blob), layout, symbols, code
