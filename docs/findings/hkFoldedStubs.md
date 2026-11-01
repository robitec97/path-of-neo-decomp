# hkFoldedStubs.cpp (0x001D66A0, 0x001E65B0)

`src/havok/hkbase/hkFoldedStubs.cpp`: the only two functions of
0x001D2000-0x001F8FFF that the port needs. The block itself is CRI Sofdec
(`docs/findings/havok3_scope.md`); these two are bodies the linker folded
(/OPT:ICF) between CRI and Havok, and the copy it kept lies in CRI's code.
Both VALIDATED (8 seeds, 100% coverage); mutations (return 0 / -2, a
`__stdcall` variant popping an argument, a write to a global) fail.

## 0x001D66A0 `hkEmptyFunction_001D66A0` (`ret`)

Observed uses, all with no argument read:

- Havok vftable slots (`.rdata`): 0x002B0558 (vftable 0x002B0554 slot 1: an
  8-byte hkReferencedObject singleton, instance 0x0037B1B0, created by
  0x001838E0 from the singleton node at 0x002E470C), and about 25 more slots
  in 0x002B0740-0x002BA004 (e.g. the vftables stored by 0x0019CD20,
  0x001A67CA/0x001A6C10/0x001A83D0/0x001B1030 (slot 12 of 0x002B1E48), and
  the ones the initializers at 0x0021A74E-0x0021AEDB install).
- The default entry of three 32x32 function tables that 0x001975B0 fills
  (the fourth table gets the value at `this+8`); hypothesis: a collision
  dispatcher's agent tables.
- Direct calls: Havok 0x001A8E30 (at 0x001A93EA, ECX = a local object) and
  0x001AA5F0 (at 0x001AA690, inside the "LtSimulate" timer).
- CRI: many direct calls, the tables at 0x002E4960 and 0x002E4C64-0x002E4CA0.

Declared cdecl `void()`: in the wasm core, `call_indirect`s that pass
arguments (thiscall slots, the 4-argument table entries) differ from that
signature and are logged once by the host and called anyway
(`port/host/core.c`), which is correct for a body that reads nothing.

## 0x001E65B0 `hkStreamWriter::tell` (`or eax, -1; ret`)

Slot 6 of two hkStreamWriter vftables: hkDebugConsoleStreamWriter (RTTI,
0x0029EB68, installed by the rebuilt 0x000FAA13) and 0x002B0608 (by its
slots the buffered writer: dtor 0x00184BF0, isOk 0x00184B30, write
0x00184A60, flush 0x00184B20, seekTellSupported 0x0019CD00 = false, seek
0x00184590 = failure, tell = this). hkStdioStreamWriter overrides slot 6
with its `ftell` (0x000FAD6F), which places `tell` there. Name: hypothesis
(Havok's default `hkStreamWriter::tell() const`). CRI's MPV calls the same
body directly (0x001E1AD0, 0x001E2810).

Defined as the member declared in `Matrix/Shared/havok/SX2BaseSystem.h`
(no header change): thiscall, `this` unused, so the port's virtual calls
(`(i32) -> i32`) match its wasm type.

## Notes

- Both are shorter than a `jmp` (1 and 4 bytes): `link_xbe.py` leaves the
  original bodies in place in the Xbox build, as for the 36 too-short game
  functions.
- Other Havok agents that call or store these addresses: bind to the names
  above (or a `PON_REF` under another name; the port binds it to this
  definition).
