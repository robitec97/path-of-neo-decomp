# Havok part 3 (0x001D2000-0x001F8FFF): what this block is and what the port needs

Assignment: the 578 functions of `analysis/port/platform_surface.json`
"retained" / "lib.havok?" (0x001D2000-0x001F8FFF). Result: **the block is not
Havok. It is CRI Sofdec (the movie middleware), the rest of the library that
starts at 0x001BF1C0. The port replaces all of it with pl_mpeg, except two
one-instruction functions that Havok shares with it through identical-code
folding.** Those two are reconstructed in `src/havok/hkbase/hkFoldedStubs.cpp`.

## What the block is (observed)

867 Ghidra functions, 144,346 bytes, from 0x001D2090 to 0x001F9113 (the last
one, 0x001F8840, ends at 0x001F9113; LIBCPMT's `std::_Xran` / `_Xlen` follow
at 0x001F9114, then LIBCMT's `_sqrt` at 0x001F91A8). Every string in the block
is CRI's, every module has its CRI version banner, all built
"Sep 22 2004":

| From | Module (banner / strings) | Evidence |
|---|---|---|
| 0x001D2090 | MWSFD, Sofdec middleware layer (continues from lib.cri) | `mwPlySfdStart`, `mwSfdStop`, `mwSfdPause`, `mw_sfd_start_ex`, `mwPlyStartFname`, `MWSTM_ReqStart`, `mwlSfdExecDecSvrPlaying`, `mwPlyExecSvrHndl`, `mwPlyCreate` (0x001D7510-0x001D8740) |
| ~0x001D8840 | SFD (`CRI SFD/XBOX Ver.1.947`, 0x001DA630) | `SFXINFE/S`, `CRITAGE/S` tags |
| ~0x001DBD80 | SUD (`CRI SUD/XBOX Ver.0.05`) | `<SUDPS_>` |
| ~0x001DC3F0 | SFH (`CRI SFH/XBOX Ver.1.19`) | `SofdecStream` header |
| ~0x001DD100 | SFX glue | `SFX_CnvFrmArgb8888` |
| ~0x001DF6F0 | MPV, MPEG video decoder (`CRI MPV/XBOX Ver.1.933`, 0x001DFF80) | `IDCPREC`, `STCCODE` |
| ~0x001E3100 | MPS, MPEG system stream (`CRI MPS/XBOX Ver.1.924`) | |
| ~0x001E4A30 | SFX, frame conversion (`CRI SFX/XBOX Ver.2.08`) | `sfx_InitHn`, `ZMHDR`, `sfxcnv_MakeTable`, `CnvToArgb8888` |
| ~0x001E65C0 | MPV decoder core (references the MPV version `1.933`) | large table-driven functions |
| ~0x001F4440 | CFT colour conversion + DCT (`CRI DCT/XBOX Ver.1.945`, 0x001F6F80) | `cft_c_/cft_mmx_/cft_sse_Ycc420plnToArgb8888*` (C, MMX and SSE variants) |

No RTTI, no C++ (no vftables of its own, no `__EH_prolog`/`fs:[0]` frames), no
LIBCPMT/iostream/locale code: plain C with handle tables and function-pointer
tables in `.rdata` (0x002B6D78-0x002B82D4, 0x002B8654-0x002B8678) and `.data`
(0x002E4C48-0x002E4F90, 0x002E4FF0-0x002E5068), all referenced only by CRI code
(checked: every code reference to those tables lies in 0x001BF1C0-0x001F9113).
Ghidra missed some small functions reached only through those tables (e.g.
0x001D2020, 0x001D2620, 0x001D24E0); they do not matter here.

## Why it counted as Havok (observed)

`tools/platform_surface.py` labels the range "havok?" because one function in
it, 0x001E65B0, is named `hkDebugConsoleStreamWriter::vf06` (an RTTI vftable
slot). That function is `or eax, -1; ret`; the linker folded identical
functions (/OPT:ICF), so one body serves CRI's MPV (direct calls from
0x001E1AD0 and 0x001E2810) and Havok's `hkStreamWriter::tell()` default.

## What reaches the block (observed, from the closure graph)

The closure from the port's roots (calls from rebuilt code, compiler-generated
and too-short game functions, function pointers in `.rdata`/`.data`), with the
CRI range taken as 0x001BF1C0-0x001F9113:

- **All 578** are reachable from CRI roots; 380 from the 14 CRI entry points
  the game calls (`criMw_*`, `criMwPly_*`, `docs/PORTING.md`), the other 198
  from CRI's own function tables (data roots, all referenced only by CRI code).
- From outside CRI (rebuilt game code, Havok, CRT, XAPI, zlib), without passing
  through CRI code, exactly **two** functions of the block are reachable:

| Address | Code | Reached by | Needed by the port |
|---|---|---|---|
| 0x001D66A0 | `ret` (an empty function) | Havok: vftable 0x002B0554 slot 1 (an 8-byte hkReferencedObject singleton, instance 0x0037B1B0, created by 0x001838E0 from the singleton list at 0x002E470C) and about 25 more Havok vftable slots in 0x002B0740-0x002BA004; stored as the default entry of three 32x32 function tables by 0x001975B0; called directly by 0x001A8E30 (at 0x001A93EA, ECX = a local object) and 0x001AA5F0 (at 0x001AA690, "LtSimulate" timer). Also CRI's (many callers) and CRI tables 0x002E4960, 0x002E4C64-0x002E4CA0 | **yes** |
| 0x001E65B0 | `or eax, -1; ret` | game: vftable of hkDebugConsoleStreamWriter (0x0029EB68, slot 6), which the rebuilt `hkDefaultStreambufFactory::openConsole` (0x000FAA13) installs; Havok: slot 6 of the stream-writer vftable 0x002B0608 | **yes** |

(The closure records one reason per root; a scan of every section for pointers
to the block's function starts finds only these two outside CRI's tables.)

- No rebuilt game function calls into the block directly
  (`platform_surface.json` "direct" has no `lib.havok?` entries).
- The block calls out of itself into CRI (0x001BF1C0-0x001D2000), CRT
  (`__ftol2`, `__alldiv`, `__allmul`, `_strncmp` and a few others), XAPI
  (`QueryPerformanceCounter`/`Frequency`), two folded Havok-range bodies
  (0x001AC3E0 `return 1`, 0x001B60E0 `return 0`) and CRI code in the "zlib+?"
  range (0x001D25C0 calls 0x002103D0, which calls back into 0x001DA430 /
  0x001DA440, `jmp`s to 0x001C00F0 / 0x001C0590). None of that matters once
  CRI is replaced.

## Decision for the port

- **Skip the 576 CRI functions**: the port replaces CRI Sofdec at its 14 entry
  points with pl_mpeg (`docs/PORTING.md`, "What the port must replace"; the
  `.sfd` files are MPEG-1 video without audio). Nothing outside CRI reaches
  them. They are also the costliest code in the binary to rebuild (MMX/SSE
  colour conversion, IDCT, VLC tables).
- **Reconstruct 0x001D66A0 and 0x001E65B0** (Havok needs them in the
  function table at their original addresses): `src/havok/hkbase/hkFoldedStubs.cpp`.
- Nothing here is CRT/LIBCPMT, so nothing for `port/libc`.
- For the coordinator: `tools/platform_surface.py`'s `LIB_RANGES` could mark
  0x001BF1C0-0x001F9114 as "cri" (and the CRI code in the "zlib+?" range,
  e.g. 0x002103D0 / 0x00211B10); then "lib.havok?" disappears and the Havok
  count drops by 576.

## Assignment 3: Havok 0x001B0000-0x001BEFFF (stopped at the owner's wrap-up)

Status and remaining work of 0x001B1E60-0x001B32FF: docs/findings/hkWorldCallbackUtil.md.
Forks own 0x001B3300-0x001B66FF, 0x001B7100-0x001BD83F, 0x001BD840-0x001BEFFF (their own
findings files). 0x001B0000-0x001B1E5F is hkSimulationIsland (Havok part 2's file).
