# Porting: the reconstruction on other platforms

The second goal after the reconstruction (100% validated) and the boot test
(the rebuilt game plays in xemu, [BOOT_TEST.md](BOOT_TEST.md)): run the game
natively on other platforms, Windows first.

## Decisions (2026-10-22)

| Question | Answer |
|---|---|
| First target | Windows, **32-bit x86** (reasons below) |
| Test machine | the owner's Windows PC (plus, for quick checks, Wine on the Mac) |
| Licences of borrowed code | personal use only, nothing is distributed: GPL/AGPL code may be used as well as CC0/MIT. Keep each borrowed file's licence and origin in `third_party/` (or the file header) anyway. The repo stays private. |
| Path of Neo PC version (2005) | not owned yet; the owner may get a copy. Optional reference (keyboard/mouse, settings, Shiny's own PC shaders). |
| Audio issue in the xemu boot test | fix first (Phase 0), with the owner listening |

## Why Windows, and why 32-bit first

- The reconstruction already compiles for `i386-pc-windows-msvc` (`tools/build.py`):
  MSVC struct layout, `__thiscall`, 32-bit `long`, 16-bit `wchar_t`. Nothing
  about the ABI changes on 32-bit Windows.
- A 32-bit process can map the owner's `default.xbe` at its original
  addresses, so the PC build can start as the same **hybrid** that plays in
  xemu: rebuilt game code, original data/vtables/Havok/CRT/Sofdec, only the XDK
  libraries replaced. That is what Cxbx-Reloaded's loader does (a loader exe at
  base 0x00010000 that reserves the Xbox range).
- 64-bit needs the data moved off fixed addresses and Havok reconstructed or
  replaced: the two largest jobs. They come after a playable Windows build.
- One 32-bit Windows build also runs under Proton/Wine (Linux, Steam Deck) and
  CrossOver/Wine (macOS) until native ports exist.

## What the PC build must replace

Measured from `build/obj` by `tools/platform_surface.py` (output:
`analysis/port/platform_surface.json`):

| Dependency | Direct use by rebuilt code | PC replacement |
|---|---|---|
| D3D8 + XGRAPHICS | 46 + 8 functions | Xbox D3D8 on OpenGL (SDL3) |
| DirectSound | 35 functions (mix bins, I3DL2 reverb, 3D, headroom) | software mixer on SDL3 audio |
| XInput (XPP) | 10 functions + 2 device-type globals | SDL3 gamepad |
| XAPI | 44 (Win32-style files, threads, events, time; saves, signatures, video flags, language, launch) | host calls, a virtual disc file system, a saves folder |
| Kernel imports | 3 (critical sections) | host critical sections |
| CRT, zlib | 67 + 4 | the host's |
| CRI Sofdec (movies) | 14 | pl_mpeg: the `.sfd` files are MPEG-1 video 512x256 without audio streams (checked `Atari.sfd`, `B10_Trns_B11_27.sfd`) |
| Havok | 130 entry points; ~970 functions (~225 KB) reachable from them | kept as original x86 code in the 32-bit build; Phase 4 |
| Original data | 424 vtables, ~1,900 `.data`/`.bss` + ~40 `.rdata` globals | read from the owner's XBE in the hybrid; Phase 4 |

The retained original code (Havok, CRT, Sofdec, the 36 too-short and 247
compiler-generated game functions) may call XDK or kernel functions the
rebuilt code never calls directly; `platform_surface.py` lists them (the
"boundary"), and the PC layer must cover those too. Results (2026-10-22):

- Keeping XAPI as original code would need ~52 kernel functions (`Nt*` files,
  `Mm*` memory, `Ps*`/`Ke*` threads, `Xc*` SHA, ...): Cxbx-style kernel
  emulation.
- Replacing XAPI and CRI Sofdec wholesale (`--redirect lib.xapi,lib.cri`)
  leaves only CRT internals that reach XAPI's heap, `RaiseException`,
  `XRegisterThreadNotifyRoutine`, `FlushFileBuffers`-style helpers and
  `KeBugCheck`, plus Havok's debug output. Replacing the CRT's heap and file
  entry points with the host's removes those too: **no kernel emulation
  beyond the 3 critical-section imports.** That is the Phase 1 design.
- Sofdec (original code) also reaches `D3DDevice_BlockUntilVerticalBlank` and
  `IDirectSoundBuffer_Stop`; replacing it with pl_mpeg removes both.
- Library ranges inside `.text` are approximate (`LIB_RANGES`): Sofdec's
  decoder extends past 0x001D2000 into code the tool labels `havok?`.

Disc assets stay in Xbox formats and are converted at load time: 60 vertex
shaders (`.xvu`) and 33 pixel shaders (`.xpu`) as compiled NV2A microcode and
register-combiner programs, swizzled/DXT textures registered from level data
(`D3DResource_Register`), Xbox ADPCM audio.

## Code to reuse

| Source | Licence | Use |
|---|---|---|
| [OpenCE](https://github.com/OpenCommunityEdition/OpenCE) (Halo CE decomp port) | AGPL-3.0 since `4b09168e7f` (2026-10-19); CC0 up to `81a768bc81` | `port/linux/src`: `d3d8_gl.c` (Xbox D3D8 on OpenGL 4.5), `nv2a_vsh.c` / `nv2a_psh.c` (NV2A vertex programs and register combiners to GLSL), `xbox_textures.c`, `dsound_sdl.c` (PCM + Xbox ADPCM, mix bins, 3D, reverb sends), `xinput_sdl.c`, `xbox_files.c`, `xbox_kernel.c`, `xbox_xapi.c`, `memory_watch.c`; `port/include/xdk` (SDK declarations written without the SDK) |
| [Chupathingy](https://github.com/ChupathingyCE/chupathingyce) (fork of OpenCE) | GPL-3.0 since 0.8.0 | the 64-bit/macOS recipe (`port/macos/README.md`), `bink_ffmpeg.c`, `xbox_heap.c`, GL 4.1 adaptations |
| [xboxrecomp](https://github.com/sp00nznet/xboxrecomp) | MIT (APU, NV2A registers: LGPL-2.1) | a second D3D8 implementation (D3D11, GL 3.3) to compare against; MCPX APU emulation if exact DSP effects are wanted |
| [xemu](https://github.com/xemu-project/xemu), [Cxbx-Reloaded](https://github.com/Cxbx-Reloaded/Cxbx-Reloaded) | GPL-2.0 | NV2A and DirectSound behaviour; Cxbx-R's loader design |
| [SDL3](https://github.com/libsdl-org/SDL), [pl_mpeg](https://github.com/phoboslab/pl_mpeg) | zlib, MIT | window, input, audio; MPEG-1 movies |

Differences from Halo that nothing above solves for us: the Halo decomp
compiles its data from source (it matches a build with a PDB), so its port
never needed the original executable at runtime; Halo 1 has no Havok and uses
Bink; and its XDK is the 2001 one, ours is 5849 (push-buffer era D3D calls:
`SetShaderConstantMode`, `LoadVertexShaderProgram`, `SelectVertexShaderDirect`,
`SetTile`, fences, ...).

## Phases

### Phase 0: close out the Xbox side

1. The open audio issue ([BOOT_TEST.md](BOOT_TEST.md) "Open: audio"): A/B by
   ear and with `tools/xemu_dstrace.py --compare` (original vs rebuilt). A
   NoisePilot bug would follow us to PC, where it is harder to isolate.
2. `tools/platform_surface.py`: the surface above and the boundary of the
   retained code (done 2026-10-22; `--redirect REGIONS` models replaced
   libraries, `--paths` prints a call path to each boundary function).

### Phase 1: Windows hybrid, headless

- Toolchain on the Mac: LLVM (`clang`, `lld-link`) cross-compiling for
  `i386-pc-windows-msvc`; the game objects are the ones `build.py` makes
  today. CI on a GitHub Actions Windows runner later.
- `pon.exe`: a loader linked at base 0x00010000 with a reserved section over
  the Xbox image range. `pon_game.dll` (fixed base above the image):
  rebuilt game code + platform layer.
- Startup: read `default.xbe` from the owner's ISO (check its SHA-256), copy
  the sections to their original addresses, apply the entry `jmp` patches
  (`link_xbe.py`'s planner), redirect the XDK entry points the boundary lists
  and fill the kernel thunk table with the platform layer's functions, run the
  original static initialisers, call the game's `main`.
- Every platform function starts as a logging stub (no video, no audio).
- Milestone: boot, menu and level load on Windows, with a call log matching
  xemu's.
- Remote runs on the Windows PC (needs the owner): OpenSSH server, and an
  interactive-session launcher (a scheduled task), so builds can be deployed,
  run, screenshotted and their logs read from the Mac.

### Phase 2: the platform layer

Portable C++ on SDL3, one module per agent, each developed natively on the
Mac against traces of the original game captured in xemu, then integrated
into the Windows hybrid:

| Module | Replaces | Starting point | Checked against |
|---|---|---|---|
| Files | XAPI files; `D:\` (disc), `T:\` `U:\` `Z:\` | `tools/xdvdfs.py` ported to C++ (reads the ISO) | xemu file trace |
| System | threads, events, critical sections, timers, memory, video flags, language | OpenCE `xbox_kernel.c`, `xbox_xapi.c` | |
| Input | XPP / XInput | OpenCE `xinput_sdl.c` | |
| Renderer | D3D8 + XGRAPHICS | OpenCE `d3d8_gl.c`, `nv2a_*.c`, `xbox_textures.c` | D3D call trace + memory captured in xemu, replayed on the Mac, image-diffed with xemu's frame |
| Audio | DSOUND | OpenCE `dsound_sdl.c` + an I3DL2-style reverb | `xemu_dstrace.py` traces replayed to WAV |
| Movies | CRI Sofdec | pl_mpeg | frame compare |
| Saves | `XCreateSaveGame` & co, `XCalculateSignature*` | | |

Renderer specifics this game needs: resources registered from level data,
GPU memory regions the game manages itself (`sgGpu_TakeRegionAddress`, movie
frames), render-target memory reused as textures (post effects), shadow
buffers, the 192-constant shader mode, packed normals. Where game code writes
texture memory with the CPU, add an explicit "changed" call in the game source
instead of page-protection tricks.

Milestone: playable on Windows with picture, sound and a pad.

### Phase 3: Windows polish

60 Hz pacing (this is the PAL build: check how it uses `XGetVideoStandard` /
`XGetVideoFlags` and report a 60 Hz mode), widescreen, resolution scaling,
window/fullscreen, keyboard and mouse (game code changes), settings file,
and a regression suite comparing the PC build with xemu at scripted
checkpoints (screenshots, game-state hashes).

Game-code changes for the port are marked as port divergences and kept out
of the Xbox build, so the harness and the xemu hybrid stay valid.

### Phase 4: independence from the original executable

- Host CRT and zlib; the too-short and compiler-generated functions as source.
- Havok: reconstruct it with the existing harness (identical physics) or put
  the 135 entry points on Jolt (different feel). Decide after Phase 2.
- Data: compiler-emitted vtables, globals defined in source with their initial
  values, symbolic pointer tables. After this the build is an ordinary
  program; a native 32-bit Linux build is then easy.

### Phase 5: 64-bit and other systems

Chupathingy's recipe: a 4 GB arena at a fixed host base for Xbox-layout data
loaded from disc (it holds 32-bit pointers), 32-bit pointer fields (`XPTR`)
in those structures, `PON_SIZE` / `PON_OFFSET` checks on 32-bit builds only,
`-Werror=pointer-to-int-cast`. Then macOS arm64 (OpenGL 4.1), Linux x64,
Steam Deck, Windows x64.

## Risks

1. Mapping an exe at 0x00010000: Windows allows it (Cxbx-R does it); Wine on
   Apple silicon is unverified (only matters for quick tests on the Mac).
2. Render-target/texture aliasing in the post effects: the hardest renderer part.
3. Havok as original x86 code keeps every build 32-bit x86 until Phase 4.
4. Behaviour details: per-thread FPU/MXCSR state as the Xbox sets it, 50/60 Hz
   and frame-rate assumptions.
5. Audio fidelity: the DSP effects image and HRTF can only be approximated
   (or emulated with xboxrecomp's/xemu's APU code).
