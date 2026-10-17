"""Self-test of the differential harness: correct reconstructions must pass and
deliberately wrong ones (mutants) must fail for the expected reason.

Run: ~/tools/venv-pon/bin/python -m pytest tests/harness -q
"""
import os
import subprocess
import sys
import tempfile

import pytest

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import validate  # noqa: E402,F401  (first: emu/kernel.py puts tools/ at the front of sys.path)

from build import CXXFLAGS  # noqa: E402
from emu.differential import Differential, parse_spec  # noqa: E402
from emu.image import Image  # noqa: E402
from emu.symbols import SymbolMap  # noqa: E402

IMAGE = Image(ROOT)

VEC3 = """
#include <pon/pon.h>
struct V { u32 v[3]; V& Assign(const V& o); };
PON_FUNC(0x00011000) V& V::Assign(const V& o) { BODY }
"""

LIST = """
#include <pon/pon.h>
void* operator new(unsigned int size, const char* file, int line);
PON_REF(0x00046D5B, static_cast<void* (*)(unsigned int, const char*, int)>(&operator new));
struct Node { u32 a, b, c, d; };
struct List { u32 head, tail; s32 count; Node* Add(u32 x, u32 y, u32 z); };
PON_FUNC(0x0003DE95) Node* List::Add(u32 x, u32 y, u32 z) { BODY }
"""

LIST_OK = 'Node* n = (Node*)operator new(0x10, "z:/m3/code/SU/SU_LinkList.h", 0x14d); ' \
          'n->b = x; n->a = y; count++; return n;'

CASES = [
    # (name, template, body, spec, expect_pass, expected diff fragment)
    ("vec3 correct", VEC3, "v[0]=o.v[0]; v[1]=o.v[1]; v[2]=o.v[2]; return *this;",
     "conv=thiscall args=ptr ret=ptr", True, None),
    ("vec3 wrong field", VEC3, "v[0]=o.v[0]; v[1]=o.v[1]; v[2]=o.v[1]; return *this;",
     "conv=thiscall args=ptr ret=ptr", False, "mem"),
    ("vec3 wrong return", VEC3, "v[0]=o.v[0]; v[1]=o.v[1]; v[2]=o.v[2]; return (V&)o;",
     "conv=thiscall args=ptr ret=ptr", False, "eax"),
    ("list correct", LIST, LIST_OK, "conv=thiscall args=int,int,int ret=ptr", True, None),
    # (A wrong line number is no longer a failure: operator new(size, file, line)
    # never reads its line argument in this build, so the value is unobservable.)
    ("list wrong size", LIST, LIST_OK.replace("operator new(0x10,", "operator new(0x14,"),
     "conv=thiscall args=int,int,int ret=ptr", False, "call #0"),
    ("list wrong string", LIST, LIST_OK.replace("LinkList.h", "LinkList.x"),
     "conv=thiscall args=int,int,int ret=ptr", False, "call #0"),
    ("list swapped fields", LIST, LIST_OK.replace("n->b = x; n->a = y;", "n->b = y; n->a = x;"),
     "conv=thiscall args=int,int,int ret=ptr", False, "mem"),
    ("list no count", LIST, LIST_OK.replace("count++;", ""),
     "conv=thiscall args=int,int,int ret=ptr", False, "mem"),
    ("list returns null", LIST, LIST_OK.replace("return n;", "return 0;"),
     "conv=thiscall args=int,int,int ret=ptr", False, "eax"),
    ("list extra call", LIST, "operator new(4, 0, 0); " + LIST_OK,
     "conv=thiscall args=int,int,int ret=ptr", False, "call #0"),
    ("list wrong stack cleanup", LIST.replace("u32 z", "u32 z, u32 w").replace("u32 z)", "u32 z, u32 w)"),
     LIST_OK, "conv=thiscall args=int,int,int ret=ptr", False, "esp"),
]


def compile_snippet(src):
    tmp = tempfile.mkdtemp()
    cpp, obj = os.path.join(tmp, "t.cpp"), os.path.join(tmp, "t.obj")
    open(cpp, "w").write(src)
    subprocess.run(["clang++", *CXXFLAGS, "-Wno-unused-parameter", "-c", cpp, "-o", obj], check=True,
                   capture_output=True)
    return obj


@pytest.mark.parametrize("name,template,body,spec,expect_pass,fragment", CASES, ids=[c[0] for c in CASES])
def test_case(name, template, body, spec, expect_pass, fragment):
    obj = compile_snippet(template.replace("BODY", body))
    symmap = SymbolMap([obj], ROOT)
    (addr, (path, _sec, symbol)), = symmap.functions().items()
    spec = parse_spec(spec)
    spec["seeds"] = 16
    res = Differential(IMAGE, symmap).run(addr, symmap.objects[path], symbol, spec)
    if expect_pass:
        assert res.passed, res.summary()
        assert res.coverage == 1.0
    else:
        assert not res.passed, f"mutant survived: {name}"
        diffs = [d for f in res.failures for d in f["diffs"]]
        assert any(fragment in d for d in diffs), diffs[:6]


def test_write_to_readonly_section_is_detected():
    """A stray write into .rdata must fail even though the section is not writable on hardware."""
    body = "v[0]=o.v[0]; v[1]=o.v[1]; v[2]=o.v[2]; *(volatile u32*)0x00280000 = 1; return *this;"
    obj = compile_snippet(VEC3.replace("BODY", body))
    symmap = SymbolMap([obj], ROOT)
    (addr, (path, _sec, symbol)), = symmap.functions().items()
    spec = parse_spec("conv=thiscall args=ptr ret=ptr seeds=4")
    res = Differential(IMAGE, symmap).run(addr, symmap.objects[path], symbol, spec)
    assert not res.passed
    assert any("0x00280000" in d for f in res.failures for d in f["diffs"])


def test_caller_still_passes_argument_the_reconstructed_callee_ignores():
    """With both functions in one file, clang must not drop an argument just because
    the reconstructed callee ignores it: the original callee may read it (PON_FUNC is weak)."""
    src = """
#include <pon/pon.h>
PON_FUNC(0x000468FE) void Free(void* p, int unused) { *(volatile int*)p = 0; }
PON_FUNC(0x0004697B) void Delete(void* p) { Free(p, 1); }
"""
    obj = compile_snippet(src)
    symmap = SymbolMap([obj], ROOT)
    path, _sec, symbol = symmap.functions()[0x0004697B]
    spec = parse_spec("args=ptr ret=void seeds=8")
    res = Differential(IMAGE, symmap).run(0x0004697B, symmap.objects[path], symbol, spec)
    assert res.passed, res.summary()


# ---- mutants of real reconstructed sources ------------------------------------------
# Each mutant changes one detail of a VALIDATED function in src/ and must fail with
# the function's own PON_TEST spec (fixtures, stub=, out=:kind, argument masks).

def validate_source_mutant(rel, old, new, addr, seeds=None):
    import validate
    from build import build
    path = os.path.join(ROOT, rel)
    text = open(path).read()
    assert text.count(old) == 1, f"mutation anchor not unique in {rel}: {old!r}"
    tmp = tempfile.mkdtemp()
    cpp, obj = os.path.join(tmp, os.path.basename(rel)), os.path.join(tmp, "mutant.obj")
    open(cpp, "w").write(text.replace(old, new))
    subprocess.run(["clang++", *CXXFLAGS, "-I", os.path.dirname(path), "-c", cpp, "-o", obj], check=True,
                   capture_output=True)
    objs, failed = build(quiet=True)
    assert not failed
    from build import obj_path
    others = [o for o in objs if os.path.abspath(o) != os.path.abspath(obj_path(path))]
    symmap = SymbolMap([obj] + others, ROOT)
    spec = parse_spec(validate.find_specs()[addr][0])
    if seeds:
        spec["seeds"] = seeds
    diff = validate.make_differential(IMAGE, symmap)
    _path, _sec, symbol = symmap.functions()[addr]
    return diff.run(addr, symmap.objects[obj], symbol, spec)


SOURCE_MUTANTS = [
    # (name, file, old, new, address, expected diff fragment)
    ("setup write-combines the wrong heap", "src/unknown/SX3Heap.cpp", "id == 2);", "id == 1);",
     0x000477E3, "call #"),
    ("setup unmasked bool still compared", "src/unknown/SX3Heap.cpp", "id == 2);", "id != 2);",
     0x000477E3, "call #"),
    ("addHole drops the second failure trace", "src/unknown/SX3Heap.cpp",
     '            RimTrace("CSX3Heap::addHole():  Could not add old hole, either!\\n");', "            ;",
     0x000475B4, ""),
    ("addHole merges toward the larger start", "src/unknown/SX3Heap.cpp",
     "adjacent.start < start ? adjacent.start : start", "adjacent.start > start ? adjacent.start : start",
     0x000475B4, ""),
    ("addHole inserts before an equal-sized hole", "src/unknown/SX3Heap.cpp",
     "hole->size > size)", "hole->size >= size)", 0x000475B4, ""),
    ("unlinkHole forgets the tail", "src/unknown/SX3Heap.cpp",
     "    if (m_holeTail == index)\n        m_holeTail = prev;\n", "", 0x0004741E, "mem"),
    ("removeHoleAt ignores the size", "src/unknown/SX3Heap.cpp",
     "hole->size >= size && hole->Contains(address) == TRUE", "hole->Contains(address) == TRUE",
     0x0004776D, ""),
    ("capture does not track the peak", "src/unknown/SX3Heap.cpp",
     "    if (m_used > m_peakUsed)\n        m_peakUsed = m_used;\n    if (m_allocCount > m_peakAllocs)\n"
     "        m_peakAllocs = m_allocCount;\n    return TRUE;",
     "    if (m_allocCount > m_peakAllocs)\n        m_peakAllocs = m_allocCount;\n    return TRUE;",
     0x00047A93, "mem"),
    ("shutdown does not destroy itself", "src/unknown/SX3Heap.cpp", "    this->~CSX3Heap();\n", "",
     0x000474F4, "call #"),
    # Float semantics: the slide is computed on x87 and rounded once (SSE rounds twice).
    ("step slides in SSE", "src/unknown/SX3Collide.cpp",
     "c->dir.x = (f32)(c->dir.x - along * c->normal.x);", "c->dir.x = c->dir.x - (f32)along * c->normal.x;",
     0x0004702F, "mem"),
    ("step treats a NaN normal as a floor", "src/unknown/SX3Collide.cpp",
     "if (!(fabs(c->normal.y) >= 0.7071f)) {", "if (fabs(c->normal.y) < 0.7071f) {", 0x0004702F, "mem"),
    ("step rounds the dot product to float", "src/unknown/SX3Collide.cpp",
     "x87 along = Vec3_Dot(&c->dir, &c->normal);", "x87 along = (f32)Vec3_Dot(&c->dir, &c->normal);",
     0x0004702F, "mem"),
    ("bounds grow by the wrong margin", "src/unknown/SX3Collide.cpp", "c->radius + 3.0f", "c->radius + 2.0f",
     0x00046E37, "mem"),
    # argmask must hide only the bits the original leaves uninitialised.
    ("effect flags set an assigned bit", "src/Matrix/Shared/General/SX3Player.cpp",
     "only bits 0x273FFFF7 are assigned (0).\n        u32 flags = 0;",
     "only bits 0x273FFFF7 are assigned (0).\n        u32 flags = 0x00000010;", 0x000480A2, "call #"),
    ("sweep counts rays as spheres", "src/unknown/SX3Collide.cpp", "    if (radius == 0.0f)\n        g_statRaySweeps++;",
     "    if (radius != 0.0f)\n        g_statRaySweeps++;", 0x00047263, "mem"),
    # out=callee:esi: the point a /GL callee returns through its ESI result pointer.
    ("smithling drops off at the wrong height", "src/Matrix/Shared/ActorSystem/SX3Critters.cpp",
     "        m_pos.z = p.z;\n        m_brp = -1;", "        m_pos.z = p.y;\n        m_brp = -1;", 0x000BF273, "mem"),
    # poll=: successive reads of the vertical blank counter (a wait loop with no call in it).
    ("swap accepts three blanks", "src/Matrix/xbox/Code/Graphics/SG_GraphicsDevice_Xbox.cpp",
     "while (blanks == elapsed || blanks < 2 || blanks == 3);", "while (blanks == elapsed || blanks < 2);",
     0x00161208, "mem"),
    ("swap compares the blanks unsigned", "src/Matrix/xbox/Code/Graphics/SG_GraphicsDevice_Xbox.cpp",
     "while (blanks == elapsed || blanks < 2 || blanks == 3);",
     "while (blanks == elapsed || (u32)blanks < 2 || blanks == 3);", 0x00161208, "mem"),
    # guard=: a loop of 2^31 rings ends at the guard page after ring 1.
    ("fan converts the ring count signed", "src/Matrix/Shared/Rendering/SX3PostFX.cpp",
     "f32 ringCount = (f32)(x87)rings;", "f32 ringCount = (f32)(s32)rings;", 0x000A9A25, "mem"),
    # stub=callee:k1/k2/...: the n-th allocation fails.
    ("render surface keeps a failed level surface", "src/Matrix/xbox/Code/Graphics/SG_RenderSurface_Xbox.cpp",
     "            m_levels[i] = new (SG_RENDERSURFACE_XBOX_FILE, 0x61) sgRenderSurface_Xbox(level);",
     "            sgRenderSurface_Xbox* s = new (SG_RENDERSURFACE_XBOX_FILE, 0x61) sgRenderSurface_Xbox(level);\n"
     "            m_levels[i] = s ? s : (sgRenderSurface_Xbox*)level;", 0x0016A721, "mem"),
]


@pytest.mark.parametrize("name,rel,old,new,addr,fragment", SOURCE_MUTANTS, ids=[m[0] for m in SOURCE_MUTANTS])
def test_source_mutant_fails(name, rel, old, new, addr, fragment):
    res = validate_source_mutant(rel, old, new, addr)
    assert not res.passed, f"mutant survived: {name}"
    diffs = [d for f in res.failures for d in f["diffs"]]
    assert any(fragment in d for d in diffs), diffs[:6]


def test_multiline_spec_and_fixtures():
    import validate
    specs = validate.find_specs()
    text = specs[0x000475B4][0]
    assert "use=" not in text
    spec = parse_spec(text)
    assert "0x4F00012C:0x4E000000" in spec["poke"]          # from fixture "holes"
    assert spec["args"] == ["{0x4D000040|0x4D000080|0x4D000000|0x4D001080|0x4D010000}", "{0x40|0x80|0x1000}"]
    assert spec["stub"] == ["0x0004741E:{0|1|1|1}"]


def test_float_return_value_is_compared():
    """A function returning an x87 value must fail when the value differs (ST0 = R[TOP])."""
    src = """
#include <pon/pon.h>
struct V { f32 x, y, z; };
PON_FUNC(0x00113E24) x87 Dot(const V* a, const V* b) { return (x87)a->z * b->z + (x87)a->y * b->y + BODY; }
"""
    def run(body):
        obj = compile_snippet(src.replace("BODY", body))
        symmap = SymbolMap([obj], ROOT)
        path, _sec, symbol = symmap.functions()[0x00113E24]
        spec = parse_spec("args=ptr,ptr ret=float seeds=8")
        return Differential(IMAGE, symmap).run(0x00113E24, symmap.objects[path], symbol, spec)
    assert run("(x87)a->x * b->x").passed
    res = run("(x87)a->x * b->y")
    assert not res.passed and any("st0" in d for f in res.failures for d in f["diffs"])


def test_string_relaxation_only_for_reconstruction_literals():
    """Two different addresses of the ORIGINAL image with equal bytes are a real
    difference (e.g. vftables sharing slot 0); only the reconstruction's own
    string literals are matched to the original's by content."""
    src = """
#include <pon/pon.h>
extern const char* g_languages[11];
PON_REF(0x002D7F18, &g_languages);
PON_FUNC(0x00138460) const char* LanguageName(int i) { BODY }
"""
    def run(body):
        obj = compile_snippet(src.replace("BODY", body))
        symmap = SymbolMap([obj], ROOT)
        path, _sec, symbol = symmap.functions()[0x00138460]
        # A second copy of "English" in .bss at 0x002F3500.
        spec = parse_spec("args={0|1|12} ret=ptr seeds=16 poke=0x002F3500:0x6C676E45 poke=0x002F3504:0x00687369")
        return Differential(IMAGE, symmap).run(0x00138460, symmap.objects[path], symbol, spec)
    ok = "if (i >= 0 && i < 11) return g_languages[i]; return g_languages[0];"
    assert run(ok).passed
    assert run(ok.replace("return g_languages[0];", 'return "English";')).passed          # literal: relaxed
    res = run(ok.replace("return g_languages[0];", "return (const char*)0x002F3500;"))    # other image copy
    assert not res.passed and any("eax" in d for f in res.failures for d in f["diffs"])


def test_tail_call_stack_bytes_come_from_the_target():
    """A callee ending in `jmp target` pops what the target pops, not what the next
    function in memory pops."""
    for addr in (0x00116174, 0x0011619B, 0x001188C9):   # ~length_error, ~out_of_range, ~sfStreamBinary
        assert IMAGE.ret_bytes(addr) == 0, hex(addr)


def test_merged_pon_refs_resolve_every_name():
    src = """
#include <pon/pon.h>
int First(int);
int Second(int);
PON_REF(0x00047480, &First);
PON_REF(0x00047480, &Second);
PON_FUNC(0x00011000) int Both(int a) { return First(a) + Second(a); }
"""
    obj = compile_snippet(src)
    symmap = SymbolMap([obj], ROOT)
    assert symmap.resolve("?First@@YAHH@Z") == 0x00047480
    assert symmap.resolve("?Second@@YAHH@Z") == 0x00047480


def test_fpu_starts_like_a_game_thread():
    """53-bit x87 precision with exceptions masked (the CRT's _controlfp at 0x001FD85C),
    SSE exceptions masked; Unicorn would start both at 0."""
    from unicorn.x86_const import UC_X86_REG_FPCW, UC_X86_REG_MXCSR
    from emu.machine import Machine
    m = Machine(IMAGE, 0)
    assert m.uc.reg_read(UC_X86_REG_FPCW) == 0x027F
    assert m.uc.reg_read(UC_X86_REG_MXCSR) == 0x1F80


def test_arguments_stored_into_reused_argument_area_are_counted():
    """`fstp qword ptr [esp]; call _cos` after an earlier call left the area in place."""
    counts = IMAGE.push_counts(0x0011283D)
    assert counts[0x00112859] == 2      # sin: push ecx; push ecx; fstp qword ptr [esp]
    assert counts[0x0011287B] == 2      # cos: fstp qword ptr [esp] into the same slots


def test_dead_code_is_excluded_from_coverage_only():
    obj = compile_snippet(VEC3.replace("BODY", "v[0]=o.v[0]; v[1]=o.v[1]; v[2]=o.v[2]; return *this;"))
    symmap = SymbolMap([obj], ROOT)
    (addr, (path, _sec, symbol)), = symmap.functions().items()
    spec = parse_spec("conv=thiscall args=ptr ret=ptr seeds=4 dead=0x00011003-0x00011005")
    res = Differential(IMAGE, symmap).run(addr, symmap.objects[path], symbol, spec)
    assert res.passed and res.coverage == 1.0
    assert not any(0x00011003 <= a <= 0x00011005 for a in res.instructions)


def test_callee_argument_reads():
    """Words a callee reads bound the argument words compared (register saves the
    push count may take for arguments are not compared); unknown -> None."""
    assert IMAGE.callee_arg_reads(0x00047480) == 2      # SX3Heap_AlignDown(value, align)
    assert IMAGE.callee_arg_reads(0x00046F44) == 4      # SX3Collide_Begin, ebp frame
    assert IMAGE.callee_arg_reads(0x00117227) is None   # RimTrace: varargs (address of args)
    assert IMAGE.callee_arg_reads(0x001188C9) is None   # tail call: the target reads them
    assert IMAGE.callee_arg_reads(0x00047263) is None   # takes the address of an argument slot


def test_use_lists_expand_every_fixture():
    import validate
    text = validate.expand_fixtures("use=a,b ret=int", {"a": "poke=0x1:1", "b": "poke=0x2:2"}, "t")
    spec = parse_spec(text)
    assert spec["poke"] == ["0x1:1", "0x2:2"]


def _x87_value(reg):
    """Unicorn's 80-bit register (mantissa, sign|exponent) -> float."""
    mantissa, se = reg
    if not mantissa:
        return 0.0
    v = mantissa * 2.0 ** ((se & 0x7FFF) - 16383 - 63)
    return -v if se & 0x8000 else v


def test_float_stub_returns_spec_values_in_st0():
    """stub=callee:f{...} sets the ST0 value of a float/double-returning stub."""
    from emu.machine import RECON_BASE, Machine
    callee = 0x00113E41                              # returns double (config/callee_types.tsv)
    rel = callee - (RECON_BASE + 5)
    blob = b"\xE8" + (rel & 0xFFFFFFFF).to_bytes(4, "little") + b"\xC3"   # call callee; ret
    for want in (2.5, -0.75):
        m = Machine(IMAGE, 3, extra=((RECON_BASE, blob),),
                    signatures={callee: dict(conv="cdecl", stack_args=3, ret="double")})
        m.stub_float_returns[callee] = lambda n, want=want: want
        assert m.run(RECON_BASE, [(RECON_BASE, RECON_BASE + len(blob))], {}, []) == "returned"
        assert _x87_value(m.fp_top()[0]) == want
    spec = parse_spec("args=ptr,ptr ret=float seeds=2 stub=0x00011000:f{1.5}")   # Vec3 Assign: not float
    obj = compile_snippet(VEC3.replace("BODY", "v[0]=o.v[0]; v[1]=o.v[1]; v[2]=o.v[2]; return *this;"))
    symmap = SymbolMap([obj], ROOT)
    (addr, (path, _sec, symbol)), = symmap.functions().items()
    with pytest.raises(ValueError, match="float/double"):
        Differential(IMAGE, symmap).run(addr, symmap.objects[path], symbol, spec)


def test_shallow_callee_runs_its_body_and_stubs_its_callees():
    """shallow=G: G's own body runs, G's callees are stubbed and recorded; execute=G
    runs everything below G without recording it."""
    from emu.machine import Machine
    new, alloc = 0x00046D5B, 0x00046AC8            # tracked operator new -> SXAlloc_Alloc
    def calls(**sets):
        m = Machine(IMAGE, 1, signatures=IMAGE.signatures, executed=sets.get("executed", ()))
        m.shallow = set(sets.get("shallow", ()))
        from unicorn.x86_const import UC_X86_REG_ECX
        regs = {UC_X86_REG_ECX: 0x4F000100}
        m.run(0x0003DE95, IMAGE.body(0x0003DE95), regs, [1, 2, 3])
        return [c[0] for c in m.calls], m.calls
    assert calls()[0] == [new]
    targets, recs = calls(shallow=[new])
    assert targets == [new, alloc]
    assert recs[1][3][0] == 0x10                   # SXAlloc_Alloc(size = 0x10, ...)
    assert calls(executed=[new])[0][0] == new


def test_deref_targets():
    from emu.differential import deref_label, parse_deref
    assert parse_deref("0x00046D5B:1:8") == (0x00046D5B, (1, 0, 8))
    assert parse_deref("0x00046D5B:2@0x10:4") == (0x00046D5B, (2, 0x10, 4))
    assert parse_deref("0x00046D5B:ecx@8:4") == (0x00046D5B, ("ecx", 8, 4))
    assert parse_deref("0x00046D5B:*0x4F000140:4") == (0x00046D5B, (("abs", 0x4F000140), 0, 4))
    assert deref_label(("abs", 0x4F000140), 0) == "*0x4F000140"
    assert deref_label("ecx", 8) == "*ecx+0x8"


def test_deref_at_a_fixed_address_sees_memory_at_call_time():
    """A field cleared before a call and restored after it is only visible at the call."""
    hidden = LIST_OK.replace("Node* n =", "s32 saved = count; count = 0; Node* n =").replace(
        "count++;", "count = saved + 1;")      # same final memory, but count is 0 during the call
    spec = "conv=thiscall args=int,int,int ret=ptr deref=0x00046D5B:*0x4F000108:4"
    for body, ok in ((hidden, False), (LIST_OK, True)):
        obj = compile_snippet(LIST.replace("BODY", body))
        symmap = SymbolMap([obj], ROOT)
        (addr, (path, _sec, symbol)), = symmap.functions().items()
        s = parse_spec(spec)
        s["seeds"] = 16
        res = Differential(IMAGE, symmap).run(addr, symmap.objects[path], symbol, s)
        assert res.passed == ok, res.summary()
        if not ok:
            assert any("*0x4F000108" in d for f in res.failures for d in f["diffs"])


def test_out_targets_registers_and_fixed_addresses():
    """out=callee:ecx@8 writes into the callee's object; out=callee:**0xADDR@4 through a
    pointer stored at a fixed address; out=callee:*0xADDR at the address itself."""
    import struct
    from emu.machine import RECON_BASE, Machine
    callee = 0x00046D5B
    def run(prologue, where, offset, load):
        call_at = RECON_BASE + len(prologue)
        blob = prologue + b"\xE8" + struct.pack("<i", callee - (call_at + 5)) + b"\xA1" + struct.pack("<I", load) + b"\xC3"
        m = Machine(IMAGE, 2, extra=((RECON_BASE, blob),), signatures={})
        m.out_params[callee] = [(where, offset, lambda n: 0x12345678)]
        assert m.run(RECON_BASE, [(RECON_BASE, RECON_BASE + len(blob))], {}, []) == "returned"
        from unicorn.x86_const import UC_X86_REG_EAX
        return m.uc.reg_read(UC_X86_REG_EAX)
    mov_ecx = b"\xB9" + struct.pack("<I", 0x4F000100)
    assert run(mov_ecx, "ecx", 8, 0x4F000108) == 0x12345678
    store_ptr = b"\xC7\x05" + struct.pack("<II", 0x002F3500, 0x4F000200)
    assert run(store_ptr, ("ptr", 0x002F3500), 4, 0x4F000204) == 0x12345678
    assert run(b"", ("abs", 0x002F3504), 0, 0x002F3504) == 0x12345678


def test_thiscall_without_stack_arguments_owns_no_pushes():
    """`push handle; call GetZone (thiscall, plain ret); push eax; ... call StartParticle;
    add esp, 0x1C`: all seven words are StartParticle's. A cdecl callee keeps words it
    never reads (`push 1; call Stub_000187A3` with a deferred cleanup)."""
    counts = IMAGE.push_counts(0x00034B9A)
    assert counts[0x00034CF2] == 7          # StartParticle after GetZone + GetWeaponFX
    assert counts[0x00034CD6] == 0          # GetZone
    counts = IMAGE.push_counts(0x00046AC8)
    assert counts[0x00046B2B] == 1          # Stub_000187A3(1)


def test_shallow_tail_jump_into_another_shallow_callee():
    """main: call A; mov eax, 7; ret.  A: jmp B.  B: mov eax, 1; ret.  With A and B
    shallow, the code after `call A` is main's own again (not a call)."""
    import struct
    from unicorn.x86_const import UC_X86_REG_EAX
    from emu.machine import RECON_BASE, Machine
    a, b = RECON_BASE + 0x20, RECON_BASE + 0x40
    blob = bytearray(b"\x90" * 0x60)
    blob[0:5] = b"\xE8" + struct.pack("<i", a - (RECON_BASE + 5))      # call A
    blob[5:11] = b"\xB8\x07\x00\x00\x00\xC3"                            # mov eax, 7; ret
    blob[0x20:0x25] = b"\xE9" + struct.pack("<i", b - (a + 5))          # A: jmp B
    blob[0x40:0x46] = b"\xB8\x01\x00\x00\x00\xC3"                       # B: mov eax, 1; ret

    class Img:
        def __getattr__(self, name):
            return getattr(IMAGE, name)
        def body(self, addr):
            return {a: [(a, a + 5)], b: [(b, b + 6)]}[addr]
    m = Machine(Img(), 0, extra=((RECON_BASE, bytes(blob)),), signatures={})
    m.shallow = {a, b}
    assert m.run(RECON_BASE, [(RECON_BASE, RECON_BASE + 11)], {}, []) == "returned"
    assert [c[0] for c in m.calls] == [a, b]
    assert m.uc.reg_read(UC_X86_REG_EAX) == 7


def test_reused_argument_slot_keeps_the_earlier_calls_count():
    """`push ecx; movss [esp], xmm0; call 0xE3853; fstp [esp]; push 1; push x;
    call 0xCADE2 (ret 0xC)`: the slot is 0xE3853's argument, then 0xCADE2's
    first. `fstp qword ptr [esp]; call sqrt; pop ecx; ...; pop ecx` passes 2 words."""
    counts = IMAGE.push_counts(0x00037354)
    assert counts[0x00037C2F] == 1          # 0x000E3853(float)
    assert counts[0x00037C48] == 3          # 0x000CADE2
    assert IMAGE.push_counts(0x0008309E)[0x00083147] == 2   # sqrt(double)


def test_c_string_at_the_end_of_mapped_memory():
    """A literal in the last bytes of the reconstructed object is still readable."""
    from emu.machine import RECON_BASE, Machine
    blob = b"\xC3" + b"\x00" * (0x1000 - 7) + b"abcde\x00"     # one page, string in its last 6 bytes
    m = Machine(IMAGE, 0, extra=((RECON_BASE, blob),), signatures={})
    assert m.c_string(RECON_BASE + 0x1000 - 6) == b"abcde"
    assert m.c_string(RECON_BASE + 1) is None                    # empty string: not relaxed


def test_out_through_a_custom_convention_register():
    """out=callee:esi@4 on a /GL callee that takes its result pointer in ESI (0x000BB581):
    the original passes it in ESI, the reconstruction (cdecl) as its first stack word;
    the stub writes through the same argument in both. Index 0 means the same argument
    (register arguments count first, as in the call record and deref=)."""
    import struct
    from unicorn.x86_const import UC_X86_REG_EAX
    from emu.machine import RECON_BASE, Machine
    callee = 0x000BB581
    def run(original, where):
        pushes = b"\x6A\x03\x6A\x02\x6A\x01"                                    # push 3; push 2; push 1
        if original:
            pre, cleanup = b"\xBE" + struct.pack("<I", 0x4F000200) + pushes, 0x0C   # mov esi, out
        else:
            pre, cleanup = pushes + b"\x68" + struct.pack("<I", 0x4F000200), 0x10   # push out
        call_at = RECON_BASE + len(pre)
        blob = pre + b"\xE8" + struct.pack("<i", callee - (call_at + 5)) + b"\x83\xC4" + bytes([cleanup]) \
            + b"\xA1" + struct.pack("<I", 0x4F000204) + b"\xC3"                  # mov eax, [out+4]; ret
        m = Machine(IMAGE, 2, extra=((RECON_BASE, blob),), signatures={})
        m.custom_conv = {callee: ["esi"]}
        m.is_original = original
        m.out_params[callee] = [(where, 4, lambda n: 0x12345678)]
        assert m.run(RECON_BASE, [(RECON_BASE, RECON_BASE + len(blob))], {}, []) == "returned"
        return m.uc.reg_read(UC_X86_REG_EAX)
    for where in ("esi", 0):
        assert run(True, where) == 0x12345678
        assert run(False, where) == 0x12345678
    # Index 1 is the first stack word in both builds (the original's ESI comes first).
    from emu.machine import Machine as M
    m = M(IMAGE, 0, signatures={})
    m.custom_conv = {callee: ["esi"]}
    m.write_u32(0x7F0EFF00 + 4, 0x11)
    m.is_original = True
    assert m.arg_value(callee, 1, 0x7F0EFF00) == 0x11
    m.is_original = False
    assert m.arg_value(callee, 0, 0x7F0EFF00) == 0x11


def test_register_targets_need_a_custom_convention():
    """`esi` names an argument only for a callee whose /GL convention passes one there."""
    from emu.differential import check_register_target, parse_deref
    conv = {0x000BB581: ["esi"]}
    check_register_target("out", 0x000BB581, "esi", conv)
    check_register_target("out", 0x00046D5B, "ecx", conv)          # thiscall object: always allowed
    with pytest.raises(ValueError, match="no argument in esi"):
        check_register_target("out", 0x00046D5B, "esi", conv)
    assert parse_deref("0x000BB581:esi@4:12") == (0x000BB581, ("esi", 4, 12))
    spec = parse_spec("args=ptr,ptr ret=ptr seeds=2 out=0x00046D5B:edi@0:float")
    obj = compile_snippet(VEC3.replace("BODY", "v[0]=o.v[0]; v[1]=o.v[1]; v[2]=o.v[2]; return *this;"))
    symmap = SymbolMap([obj], ROOT)
    (addr, (path, _sec, symbol)), = symmap.functions().items()
    with pytest.raises(ValueError, match="no argument in edi"):
        Differential(IMAGE, symmap).run(addr, symmap.objects[path], symbol, spec)


THUNK = """
#include <pon/pon.h>
struct A { virtual ~A(); FIELD };
struct B { virtual ~B(); };
struct SX2BlendAnimationJoint : A, B { ~SX2BlendAnimationJoint(); };
SX2BlendAnimationJoint::~SX2BlendAnimationJoint() {}
SX2BlendAnimationJoint* Make() { return new SX2BlendAnimationJoint; }   // emits the vftables
"""


def test_adjustor_thunk_jumps_to_the_original_generated_function():
    """`sub ecx, 8; jmp ??_G` (0x0010B38D): the deleting destructor is a generated function
    with a known address (config/generated_functions.d), so clang's thunk jumps to the
    original like the original's thunk (a call in both) instead of running its own copy.
    The stub returns ECX (stub=:this), so a wrong adjustment changes EAX."""
    def run(field, symbol):
        obj = compile_snippet(THUNK.replace("FIELD", field))
        symmap = SymbolMap([obj], ROOT)
        assert symmap.resolve("??_GSX2BlendAnimationJoint@@UAEPAXI@Z") == 0x0010B395
        spec = parse_spec("conv=thiscall args={0|1} ret=ptr seeds=8 stub=0x0010B395:this")
        return Differential(IMAGE, symmap).run(0x0010B38D, symmap.objects[obj], symbol, spec)
    res = run("u32 a;", "??_ESX2BlendAnimationJoint@@W7AEPAXI@Z")      # B at +8, as in the original
    assert res.passed and res.coverage == 1.0, res.summary()
    res = run("", "??_ESX2BlendAnimationJoint@@W3AEPAXI@Z")            # B at +4: this -= 4
    assert not res.passed and any("eax" in d for f in res.failures for d in f["diffs"])


def test_kernel_import_inside_an_executed_callee_stops_unless_stubbed():
    """execute=G where G calls kernel imports (SXAlloc_CriticalSection 0x0004650E:
    RtlInitializeCriticalSection, RtlEnterCriticalSection): there is no kernel code, so
    the run stops at the import (alike in both builds) unless the spec names it in stub=;
    then it is stubbed (not recorded) and G returns."""
    import struct
    from unicorn.x86_const import UC_X86_REG_EAX
    from emu.machine import RECON_BASE, Machine
    callee, init, enter = 0x0004650E, 0x80000123, 0x80000115
    blob = b"\xB9" + struct.pack("<I", 0x4F000100) \
        + b"\xE8" + struct.pack("<i", callee - (RECON_BASE + 10)) + b"\xC3"      # mov ecx, this; call; ret
    for seed in range(4):
        for stubbed in (False, True):
            m = Machine(IMAGE, seed, extra=((RECON_BASE, blob),), signatures=IMAGE.signatures, executed=[callee],
                        stub_stack_bytes=dict(IMAGE.kernel_stub_bytes))
            if stubbed:
                m.stub_returns = {init: lambda n: 0, enter: lambda n: 0}
            out = m.run(RECON_BASE, [(RECON_BASE, RECON_BASE + len(blob))], {}, [])
            assert [c[0] for c in m.calls] == [callee]
            if stubbed:
                assert out == "returned" and m.uc.reg_read(UC_X86_REG_EAX) == 0x4F000100
            else:
                assert out == "trap: ('interrupt', 3)"


def test_executed_custom_convention_callee_gets_its_register_arguments():
    """The reconstruction calls sgCmpToD3D (0x00160A6F, /GL: argument in EAX) as cdecl;
    run for real (execute=), the original body must see the argument in EAX. The
    caller's stack and callee-saved registers are as a normal convention leaves them."""
    import struct
    from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESI, UC_X86_REG_ESP
    from emu.machine import INIT_ESP, RECON_BASE, Machine
    callee = 0x00160A6F
    for cmp, want in ((7, 0x207), (0, 0x200), (9, 0x206)):
        # push cmp; call callee; mov esi, [esp]; add esp, 4; ret
        blob = b"\x6A" + bytes([cmp]) + b"\xE8" + struct.pack("<i", callee - (RECON_BASE + 7)) \
            + b"\x8B\x34\x24\x83\xC4\x04\xC3"
        for shallow in (False, True):
            m = Machine(IMAGE, 1, extra=((RECON_BASE, blob),), signatures=IMAGE.signatures,
                        executed=[] if shallow else [callee])
            m.shallow = {callee} if shallow else set()
            m.custom_conv = {callee: ["eax"]}
            assert m.run(RECON_BASE, [(RECON_BASE, RECON_BASE + len(blob))], {}, []) == "returned"
            assert m.uc.reg_read(UC_X86_REG_EAX) == want
            assert m.uc.reg_read(UC_X86_REG_ESI) == cmp          # the argument word is intact
            assert m.uc.reg_read(UC_X86_REG_ESP) == INIT_ESP    # returned to the sentinel normally
            assert [(c[0], c[3][0]) for c in m.calls] == [(callee, cmp)]


def test_out_values_differ_per_entry_except_aligned_lists():
    """Two `float` entries of one call get different values (x/y or sine/cosine were equal,
    hiding swapped fields); `{...}` lists of equal length stay aligned (one draw)."""
    from emu.machine import Machine
    spec = parse_spec("out=0x00046D5B:0@0:float out=0x00046D5B:0@4:float "
                      "out=0x00046D5B:1@0:{1|2|3|4} out=0x00046D5B:1@4:{11|12|13|14}")
    diff = Differential(IMAGE, None)
    for seed in (3, 7, 11, 15):         # "random" seeds: floats drawn from a range
        m = Machine(IMAGE, seed, signatures={})
        diff._inputs(spec, seed)
        diff._poke(m, spec, seed)
        (_, _, x), (_, _, y), (_, _, a), (_, _, b) = m.out_params[0x00046D5B]
        assert all(x(n) != y(n) for n in range(1, 5))
        assert all(b(n) == a(n) + 10 for n in range(1, 9))


def test_custom_convention_register_arguments_are_compared():
    """The words compared for a /GL callee are its register arguments (leading, see
    Machine._call_record) plus the stack words its body reads: 0x00046BEE takes its
    only argument in EDI and reads no stack word (it was never compared)."""
    diff = Differential(IMAGE, None, custom_conv={0x00046BEE: ["edi"], 0x000BB581: ["esi"]})
    window = (0x40, 1, 2, 3) + (0,) * 12
    assert diff._arg_words((0x00046BEE, None, None, window, 4, ())) == 1
    assert diff._arg_words((0x000BB581, None, None, window, 16, ())) == 4     # out (ESI), actor, brp, point
    assert Differential(IMAGE, None)._arg_words((0x00046BEE, None, None, window, 4, ())) == 0


def test_stub_overrides_a_transparent_helper():
    """stub=0x001FB050:{...} (memcmp, transparent) stubs it in that test: the call is
    recorded and returns the chosen values, instead of running memcmp."""
    src = """
#include <pon/pon.h>
extern "C" int memcmp(const void*, const void*, unsigned int);
PON_FUNC(0x00011000) int Cmp(const void* a, const void* b) { return memcmp(a, b, 8) == 0 ? 5 : 7; }
"""
    obj = compile_snippet(src)
    symmap = SymbolMap([obj], ROOT)
    path, _sec, symbol = symmap.functions()[0x00011000]
    import validate
    diff = validate.make_differential(IMAGE, symmap)
    assert 0x001FB050 in diff.transparent
    seen = []
    from unicorn.x86_const import UC_X86_REG_EAX
    from emu import machine
    orig = machine.Machine.run
    def run(self, *a, **k):
        out = orig(self, *a, **k)
        if not self.is_original:        # (the original at 0x00011000 is another function)
            seen.append(([c[0] for c in self.calls], self.uc.reg_read(UC_X86_REG_EAX)))
        return out
    machine.Machine.run = run
    try:
        diff.run(0x00011000, symmap.objects[path], symbol, parse_spec("args=ptr,ptr ret=int seeds=16 "
                                                                      "stub=0x001FB050:{0|1}"))
    finally:
        machine.Machine.run = orig
    assert all(calls == [0x001FB050] for calls, _ in seen), seen
    assert {eax for _, eax in seen} == {5, 7}


def test_lazy_page_limit_reached_by_both_builds_is_inconclusive():
    """A walk through lazily filled memory that never ends stops at MAX_LAZY_PAGES; when
    both builds reach it the seed is inconclusive, not a silent pass (nothing is compared
    at that outcome). (The limit is lowered here so the test runs in seconds.)"""
    import copy
    from emu import machine
    from emu.machine import RECON_BASE, Machine
    # mov eax, 0x40000000; L: mov ebx, [eax]; add eax, 0x1000; jmp L
    loop = b"\xB8\x00\x00\x00\x40\x8B\x18\x05\x00\x10\x00\x00\xEB\xF7"
    saved, machine.MAX_LAZY_PAGES = machine.MAX_LAZY_PAGES, 256
    try:
        m = Machine(IMAGE, 2, extra=((RECON_BASE, loop),), signatures={})
        out = m.run(RECON_BASE, [(RECON_BASE, RECON_BASE + len(loop))], {}, [])
        assert out.startswith("trap: ('lazy-limit'") and len(m.lazy_pages) == 256
        _lazy_walk_both_builds(loop)
    finally:
        machine.MAX_LAZY_PAGES = saved


def _lazy_walk_both_builds(loop):
    import copy
    # The same walk as "original" (patched into a copy of the image) and reconstruction.
    image = copy.copy(IMAGE)
    o = 0x00011000 - IMAGE.base
    image.data = IMAGE.data[:o] + loop + IMAGE.data[o + len(loop):]
    assert image.body(0x00011000)[0][1] >= 0x00011000 + len(loop)
    obj = compile_snippet("""
#include <pon/pon.h>
PON_FUNC(0x00011000) void Walk() { volatile u32* p = (u32*)0x40000000; for (;;) { (void)*p; p += 0x400; } }
""")
    symmap = SymbolMap([obj], ROOT)
    path, _sec, symbol = symmap.functions()[0x00011000]
    res = Differential(image, symmap).run(0x00011000, symmap.objects[path], symbol, parse_spec("ret=void seeds=1"))
    assert not res.failures and len(res.inconclusive) == 1 and not res.passed


def test_no_stack_probe_for_large_frames():
    """The original never probes the stack (__chkstk); clang must not either, for frames
    over 4 KiB (LoadSaveManager's 0x2970-byte frames)."""
    from emu.coff import CoffObject
    obj = compile_snippet("""
#include <pon/pon.h>
void Use(u8* p);
PON_FUNC(0x00011000) void Big() { u8 buf[0x3000]; Use(buf); }
""")
    o = CoffObject(obj)
    names = {o.symbols[si].name for sec in o.sections for _off, si, _t in sec.relocs}
    assert not any("chkstk" in n or "alloca_probe" in n for n in names), names


def test_single_valued_spec_keys_must_not_repeat():
    """A second `args=` on a continuation line replaced the first silently (captureWave
    compared 5 of its 15 arguments); list keys accumulate."""
    from emu.differential import SpecError
    for text in ("args=ptr,int ret=int args=int", "seeds=64 conv=thiscall seeds=128", "ret=void ret=void",
                 "this=ptr conv=thiscall this=null"):
        with pytest.raises(SpecError, match="given twice"):
            parse_spec(text)
    spec = parse_spec("args=ptr stub=0x1:{0} poke=0x2:1 stub=0x3:this poke=0x4:2 out=0x5:0 out=0x6:1 "
                      "execute=0x7 execute=0x8 deref=0x9:0:4 deref=0xA:1:4 dead=1-2 dead=3 shallow=0xB shallow=0xC")
    assert spec["args"] == ["ptr"] and spec["stub"] == ["0x1:{0}", "0x3:this"]
    assert len(spec["poke"]) == len(spec["out"]) == len(spec["execute"]) == len(spec["deref"]) == 2
    assert len(spec["dead"]) == len(spec["shallow"]) == 2


def test_xmm_custom_convention_stub_and_execute():
    """0x000C5DDB (ease curve) takes t, a, b in XMM4/XMM2/XMM5 and returns XMM0 (/GL).
    The original passes registers, the reconstruction (cdecl float) stack words and reads
    ST0. Stubbed: both record the same three argument words and get the same value
    (XMM0 / ST0). Executed: the reconstruction's stack words reach the registers and
    XMM0 comes back in ST0."""
    import struct
    from unicorn.x86_const import UC_X86_REG_XMM0
    from emu.machine import RECON_BASE, Machine
    from emu.differential import x87_to_float_bits
    ease = 0x000C5DDB
    f = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
    t, a, b = f(0.7), f(0.3), f(0.45)
    def movd(xmm, v):         # mov eax, v; movd xmmN, eax
        return b"\xB8" + struct.pack("<I", v) + b"\x66\x0F\x6E" + bytes([0xC0 | (xmm << 3)])
    def call(at):
        return b"\xE8" + struct.pack("<i", ease - (RECON_BASE + at + 5))
    orig = movd(4, t) + movd(2, a) + movd(5, b)
    orig += call(len(orig)) + b"\xC3"
    recon = b"\x68" + struct.pack("<I", b) + b"\x68" + struct.pack("<I", a) + b"\x68" + struct.pack("<I", t)
    recon += call(len(recon)) + b"\x83\xC4\x0C\xC3"
    def run(blob, original, executed):
        m = Machine(IMAGE, 3, extra=((RECON_BASE, blob),), signatures={ease: dict(conv="cdecl", stack_args=3,
                                                                                   ret="float")},
                    executed=[ease] if executed else [])
        m.custom_conv, m.custom_ret, m.is_original = {ease: ["xmm4", "xmm2", "xmm5"]}, {ease: "xmm0"}, original
        assert m.run(RECON_BASE, [(RECON_BASE, RECON_BASE + len(blob))], {}, []) == "returned"
        return m.calls[0][3][:3], m.uc.reg_read(UC_X86_REG_XMM0) & 0xFFFFFFFF, x87_to_float_bits(m.fp_top()[0])
    for executed in (False, True):
        o_args, o_xmm0, _ = run(orig, True, executed)
        r_args, _, r_st0 = run(recon, False, executed)
        assert o_args == r_args == (t, a, b)
        assert o_xmm0 == r_st0
    h = 1.0 / (2.0 - 0.3 - 0.45)
    assert abs(struct.unpack("<f", struct.pack("<I", o_xmm0))[0] - (1 - h / 0.45 * 0.3 * 0.3)) < 1e-6   # t > 1 - b


EASE = """
#include <pon/pon.h>
PON_FUNC(0x000C5DDB) f32 Ease(f32 t, f32 a, f32 b) {
    f32 sum = a + b;
    if (t == 0.0f || t == 1.0f || sum == 0.0f)
        return t;
    if (sum > 1.0f) {
        f32 k = 1.0f / sum;
        a = k * a;
        b = k * b;
    }
    f32 h = 1.0f / (2.0f - a - b);
    if (a > t)
        return h / a * t * t;
    if (1.0f - b > t)
        return (t * 2.0f - a) * h;
    f32 u = 1.0f - t;
    return 1.0f - h / b * u * u;
}
"""


def test_function_under_test_with_xmm_arguments_and_result():
    """A /GL function taking floats in XMM4/XMM2/XMM5 and returning XMM0 is tested from
    the reconstruction's cdecl float version: the arguments go into the registers, XMM0
    is compared with the reconstruction's ST0 (exactly that float)."""
    spec = parse_spec("args={0|0x3F800000|0x3E800000|0x3F666666|0x7FC00000|0x3F333333|0x3DFBE76D},"
                      "{0|0x3E800000|0x3F400000|0x3F800000|0x7FC00000|0x3EE66666|0x3F19999A},"
                      "{0|0x3E800000|0x3F000000|0x3F99999A|0x3E99999A|0x3EE66666} ret=float seeds=256")
    def run(body):
        obj = compile_snippet(body)
        symmap = SymbolMap([obj], ROOT)
        path, _sec, symbol = symmap.functions()[0x000C5DDB]
        diff = Differential(IMAGE, symmap, custom_conv={0x000C5DDB: ["xmm4", "xmm2", "xmm5"]},
                            custom_ret={0x000C5DDB: "xmm0"})
        return diff.run(0x000C5DDB, symmap.objects[path], symbol, spec)
    res = run(EASE)
    assert res.passed and res.coverage == 1.0, res.summary()
    res = run(EASE.replace("1.0f - h / b * u * u", "1.0f - h * u * u / b"))
    assert not res.passed and any("xmm0/st0" in d for f in res.failures for d in f["diffs"])
    from emu.differential import x87_to_float_bits
    assert x87_to_float_bits((0xC000000000000000, 0x3FFF)) == 0x3FC00000       # 1.5
    assert x87_to_float_bits((0xC000000000000001, 0x3FFF)) is None             # not a float
    assert x87_to_float_bits((0xC000000000000000, 0xFFFF)) == 0xFFC00000       # default NaN


def test_callee_convention_override():
    """config/callee_conventions corrects Ghidra's convention: std::_Sort 0x00169735 is
    cdecl (its `push ecx` reserves locals), so ECX is not compared at calls to it."""
    import struct
    import validate
    from emu.machine import RECON_BASE, Machine
    image = Image(ROOT)
    assert image.signatures[0x00169735]["conv"] == "thiscall"           # Ghidra
    validate.make_differential(image, None)
    assert image.signatures[0x00169735]["conv"] == "cdecl"
    blob = b"\x6A\x01\x6A\x02\xE8" + struct.pack("<i", 0x00169735 - (RECON_BASE + 9)) + b"\x83\xC4\x08\xC3"
    m = Machine(image, 1, extra=((RECON_BASE, blob),), signatures=image.signatures)
    assert m.run(RECON_BASE, [(RECON_BASE, RECON_BASE + len(blob))], {}, []) == "returned"
    assert m.calls[0][1] is None and m.calls[0][3][:2] == (2, 1)


def test_ptr_in_a_value_list():
    """{0|ptr}: NULL or a fresh block per argument / stub call (a fixed address in a list
    would hand the same block to every call)."""
    from emu.differential import make_value
    from emu.machine import ARENA_BASE
    seen = {make_value("{0|ptr}", seed, 305) for seed in range(16)}
    assert seen == {0, ARENA_BASE + 305 * 0x100000 + 0x100}
    assert make_value("{ptr}", 3, 301) != make_value("{ptr}", 3, 302)
