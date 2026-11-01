# Block 0x00204500-0x00218D1F: what it is and what the port needs

Assignment: the unowned code after the CRT and before the static initializers
(0x00218D20). `analysis/port/platform_surface.json` calls it "lib.zlib+?"
(120 retained functions). Result: **six different things share the block;
the port needs only the Havok code in the middle (0x00206430-0x00210370),
about 75 functions, 40 KB.** Everything else is zlib, CRT/XAPI, CRI or
compiler-generated exception plumbing that the port already replaces.

## Layout (observed)

| Range | What | Evidence | Port |
|---|---|---|---|
| 0x00204500-0x0020458F | LIBCMT tail (`__setmode_lk` 0x0020451C) | CRT names | port/libc |
| 0x00204590-0x002062B9 | zlib 1.1.4 inflate (inflateEnd 0x002045CF, inflateInit2_ 0x0020460D, inflateInit_ 0x002046F2, inflate 0x00204709, blocks/codes/trees/fast, adler32) | strings "incorrect header check", "invalid block type", "oversubscribed dynamic bit lengths tree", ...; WadFile.cpp calls with version "1.1.4" | **not needed**: port/libc/zlib compiles zlib from source |
| 0x002062BA-0x0020642C | CRT / XAPI tail: 0x002062BA (soundtrack WMA path builder, called from CRI 0x001C5A70; "\Device\Harddisk0\Partition1\TDATA\FFFE0000\MUSIC\", "%s%04x\%08x.WMA"), 0x0020634A / 0x002063AF / 0x00206418 (SEH frames, scope tables 0x002B9FC0 / 0x002B9FD0, called only by CRT code 0x00202Bxx), 0x00206426 `jmp [0x0027E7CC]` (import thunk, called by CRT 0x001F9453 / 0x001F97F8) | callers all in CRT/CRI | **not needed** (port/libc, host) |
| 0x00206430-0x0020F7FF | **Havok** (no RTTI): monitor stream, union-find, broad-phase dispatcher, sort, world ray caster, null collision filter, 3-axis-sweep broad phase, keycode check, constraint solver, Jacobian builders | memory singleton 0x0037B1A0 everywhere, hkArray reallocation 0x00184D20, Havok vftables, "Havok evaluation key has expired or is invalid", "hkNullCollisionFilter", callers in Havok parts 1/2 | **needed** (below) |
| 0x002103B0-0x00211DF0 | CRI (ADX/Sofdec helpers): 0x002103D0 called by CRI 0x001D25C0, its callees 0x00210500-0x00211DF0; 0x002103B0/0x002103C0 (`inc`/`dec [0x00396A40]`, no reference at all) | havok3_scope.md; banner "ADX ENC/XBOX Ver.1.09" in .rdata 0x002BA234 (pointer at .data 0x002EA424) | **not needed** (port/host/movie) |
| 0x00211E30 | the game's ASCII lower-casing (9 game callers) | | already in port/libc/string.c |
| 0x00211E60 / 0x00211E6B | LIBCMT `time(NULL)` wrapper and `time()` (GetSystemTimeAsFileTime 0x0017E4C6, minus 116444736000000000, `__aulldiv` by 10^7) | code | needed only by the keycode check (see below) |
| 0x00211EB0-0x00218D1F | ~300 exception-unwind funclets of game and Havok functions, referenced only by the FuncInfo unwind maps in .rdata 0x002C2xxx-0x002CCFxx | every reference is from an unwind map | **not needed**: the port has no exceptions |

Not functions: `sfFileDataBlock::vf12` (0x00206425) is not code: RTTI's slot
list for sfFileDataBlock (vftable 0x002A0B4C) runs past the table's end into
the format strings "%d ", "%f ", "{ ", "} " at 0x002A0B94-0x002A0BA0
(0x00206425 = bytes `25 64 20 00`). platform_surface counts it as a data root
by mistake. The same holds for its neighbour "0x00206625".

## The Havok part (observed / inferred)

Class names have no RTTI here; names come from strings, the vftables other
agents named (config/symbols.d/hkWorld.tsv) and what the code does (inferred
names marked in the source).

| Address(es) | What | Reached from |
|---|---|---|
| 0x002064D0 | singleton creation: 8-byte hkReferencedObject (vftable 0x002B9FDC), clears the monitor stream globals 0x003969D8-0x003969E4 (start, end, capacity end, ...) | singleton list node 0x002EA3F4 (instance 0x003969E8), linked by the static initializer 0x0021AE96 |
| 0x00206430 / 0x002064A0 | its destructor (frees the buffer at 0x003969D8) / deleting destructor (vftable slot 0) | quit (hkBaseSystem) |
| 0x00206920 | singleton creation: 0x4020-byte object (vftable 0x002B9FE0, one slot 0x001835A0) holding a 0x4000-byte scratch buffer at +0x20 (pointer +8, size +0xC, in-use flag +0x10) | singleton list node 0x002EA400 (instance 0x003969EC); the solver driver 0x001B5D30 uses the buffer |
| 0x00206510-0x00206919 | union-find (find with path compression, union by size, collapse, group assignment) | island splitting 0x001A8E30 (Havok part 2) |
| 0x00206960, 0x00206970, 0x002069A0, 0x00206B20 | broad-phase dispatcher: the null listener (vftable 0x002B9FE4; base vftable 0x002B1E48), the 8x8 listener table, pair add/remove dispatch | hkWorld 0x001AA8A0, 0x001AB110, 0x001A86D0 ... |
| 0x00206B60 / 0x00206C30 | quicksort of broad-phase handle pairs / its driver | 0x001A8BE0, 0x001AC2A0, 0x001B1260 |
| 0x00206C80, 0x00206D10 | world ray cast: broad-phase cast set-up, hkWorldRayCaster slot 1 (vftable 0x002B1E7C) | hkWorld 0x001A6C20 |
| 0x00206EE0, 0x00206EF0, 0x00206F30 | hkNullCollisionFilter: getClassType (returns the hkClass at 0x003969F0), cinfo destroy / create (table 0x002B9FF4, name 0x002BA00C) | vftable 0x002B1EBC, static initializer 0x0021AED0 |
| 0x00206F90-0x0020CC1F | 3-axis-sweep broad phase: factory 0x0020C200 (0x80-byte object), constructor 0x00208FA0, destructor 0x0020C280, the 16-slot vftable 0x002BA080 (0x0020CBF0, 0x00209740, 0x0020C360, 0x00209C40, 0x0020C820, 0x00207640, 0x0020AD90, 0x00208310, 0x00208380, 0x002083A0, 0x00208930, 0x00207410, 0x0020AFD0, 0x002072F0, 0x0020A600, 0x0020B8F0) and ~25 helpers; quantisation constants 65536 / 65532 / 65531 at 0x002BA030-0x002BA07C | hkWorld constructor 0x001AA8A0 |
| 0x0020CC20-0x0020D03C | keycode check: product string "rigidbodysoftcloth", the game's key "SHINYMATRIX2" (0x002D6F3C), flag 0x00396A20; error "Havok evaluation key has expired or is invalid" | 0x0020D040 |
| 0x0020D040-0x0020EE3F | the constraint solver (7.5 KB, switch table 0x0020EDA2) | solver driver 0x001B5D30 |
| 0x0020EE40-0x0020F7FF | Jacobian builders (schema headers such as 0x00011801) | contact constraint code 0x001AD9D0-0x001AF9A0 |
| 0x0020F740 | 3,175 bytes: called at 0x001B627D from 0x001B6260 (slot 9 of vftable 0x002B33C4, the contact constraint built through 0x001B6470 from hkContactMgrFactory1::createContactMgr 0x001B31B0; Ghidra missed 0x001B6260) | **needed** (hkJacobianBuilder.md) |

## Decision for the port

1. Now: the two singleton creations and the monitor stream singleton's
   destructors (the Mac build traps at 0x00206920 in initSingletons).
2. Then in the order a level needs them: broad-phase dispatcher, union-find,
   sort, world ray caster, null collision filter, the 3-axis-sweep broad
   phase, then keycode check, solver and Jacobian builders.
3. Skip zlib, CRT/XAPI, CRI, the unwind funclets (reasons above).

Progress and results: `docs/findings/<File>.md` per file.

## Addition: the gap 0x001BF000-0x001BF86F (observed)

havok3_scope.md took CRI to start at 0x001BF1C0; it starts at **0x001BF700**
(`push 0x003AD460; call [0x0027E600]` and the counter 0x0037B8B0: CRI's
ADXM lock; string "1060102: Internal Error: adxm_goto_mwidle_border" at
0x002B36E0 used from 0x001BF7A9). Everything before is Havok:

| Address | What | Owner / status |
|---|---|---|
| 0x001BEEC0-0x001BF1B1 | slot 8 of a collision agent's vftable 0x002B3694 (stored by 0x001BEDE9) | starts in Havok part 2's range |
| 0x001BF1C0-0x001BF4F8 | slot 4 of the same vftable (timer "TtConvexSweep") | same object file as 0x001BEEC0 (part 2's file); not reconstructed here |
| 0x001BF500-0x001BF6F3 | two singletons of the list: nodes 0x002E4810 (creation 0x001BF570, vftable 0x002B36D4, 0x14 bytes, class 0x0C, an array of 4-byte entries; destructor 0x001BF500, deleting 0x001BF5B0) and 0x002E481C (creation 0x001BF5E0, vftable 0x002B36D8, 0x18 bytes, class 0x13, an array of 12-byte entries starting with a reference-counted string; destructor 0x001BF650, deleting 0x001BF620). No code reads their instances (0x0037B888 / 0x0037B88C) | **VALIDATED**, src/havok/hkbase/hkSingletons_001BF500.cpp |
| 0x001BF700-0x001BF86F | CRI | port replaces |

tools/platform_surface.py's LIB_RANGES "cri" should start at 0x001BF700.

## Port status (2026-11-01)

With the singletons above and 0x002064D0 / 0x00206920, initSingletons
completes. The world is then created; its broad phase factory 0x0020C200
(3-axis sweep) is currently a logging stub returning NULL in the Mac build
(`stub: hkBroadPhase_create_0020C200`), and the run traps at 0x001A7870
(hkNullCollisionFilter's deleting destructor, Havok part 2's range) in
hkWorld::setCollisionFilter.

## Reconstruction status (end of this session)

VALIDATED (34): hkMonitorStream 0x00206430 / 0x002064A0 / 0x002064D0; hkSolverBuffer
0x00206920; hkUnionFind 0x00206510-0x00206800 (6); dispatcher and pair sort 0x00206960,
0x00206970, 0x002069A0, 0x00206B20, 0x00206B60, 0x00206C30; hkWorldRayCaster::castRay
0x00206C80; hk3AxisSweep 0x00208AC0, 0x00208FA0, 0x0020C200, 0x0020C280, 0x0020CBF0; gap
singletons 0x001BF500-0x001BF650 (6). Remaining for the port: the sweep's slots 1-15 and
helpers (hk3AxisSweep.md), 0x00206D10 (ray caster slot 1), hkNullCollisionFilter's
0x00206EE0 / 0x00206EF0 / 0x00206F30, the keycode check 0x0020CC40 / 0x0020CED0 (+ CRT time
0x00211E60 / 0x00211E6B, or a port replacement), the solver 0x0020D040 with 0x0020CC20 /
0x0020CC30, the Jacobian builders 0x0020EE40-0x0020F540, and 0x001BF1C0 (part 2's file).

Second session (2026-11-01, continued): also VALIDATED 0x00206D10 (ray caster slot 1,
hkWorldRayCaster.cpp) and 0x00206EE0 / 0x00206EF0 / 0x00206F30 (hkNullCollisionFilter.cpp).
The sweep slots, the solver / key check and the Jacobian builders went to three agents
(hk3AxisSweep.md, hkSolve.md, hkJacobianBuilder.md hold their results).

End of the second session: the three agents stopped before writing code; their decoding is in
hk3AxisSweep.md ("Decoded so far"), hkSolve.md and hkJacobianBuilder.md. Still to reconstruct:
the sweep's slots 1-15 and helpers, 0x0020CC20 / 0x0020CC30 / 0x0020CC40 / 0x0020CED0 /
0x0020D040 / 0x00211E60 (+ `time`, `_time` at 0x00211E6B, `long time(long*)`, for port/libc),
and 0x0020EE40 / 0x0020EE80 / 0x0020EFD0 / 0x0020F160 / 0x0020F2C0 / 0x0020F540 / 0x0020F740.
