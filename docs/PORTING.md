# Porting: the reconstruction on other platforms

The second goal after the reconstruction (100% validated) and the boot test
(the rebuilt game plays in xemu, [BOOT_TEST.md](BOOT_TEST.md)): run the game
natively on other platforms.

## Decisions

| Question | Answer |
|---|---|
| First target | **macOS on Apple silicon** (the owner's M4 Mac), native. The same code then builds for Windows x64 and Linux. (2026-10-27; the 2026-10-22 plan was 32-bit Windows first.) |
| Test machine | the Mac. There is no Windows PC for now. |
| How | a **32-bit game core** (the reconstruction compiled to WebAssembly, translated to C by `wasm2c`, compiled natively) inside a native 64-bit app (the platform layer). Reasons below. |
| Licences of borrowed code | personal use only, nothing is distributed: GPL/AGPL code may be used as well as CC0/MIT. Keep each borrowed file's licence and origin in `third_party/` (or the file header) anyway. The repo stays private. |
| Path of Neo PC version (2005) | not owned yet; the owner may get a copy. Optional reference (keyboard/mouse, settings, Shiny's own PC shaders). |
| Audio issue in the xemu boot test | fix first (Phase 0), with the owner listening |

## Why a 32-bit game core

The reconstruction is behaviourally equivalent code, validated function by
function, and it assumes 32-bit pointers throughout (counted 2026-10-27):

| Assumption in `src/` | Count |
|---|---|
| raw field offsets (`SK_FIELD(type, p, 0x5E0)` and similar) | ~3,060 |
| other `p + 0x..` offset arithmetic | ~2,120 |
| pointer/`u32` casts | ~330 |
| `PON_SIZE` / `PON_OFFSET` layout checks (Xbox layouts) | 890 / 1,948 |
| allocations with a constant size | ~55 |

Plain 64-bit code would change every structure that holds a pointer, so each
of these sites would have to be retyped by hand, and data from disc needs
32-bit pointers anyway. The approach OpenCE and Chupathingy use for Halo (32-bit
x86 code, mapped low in the address space) is not available on arm64 macOS,
which reserves the low 4 GB of every process. x86 code under Rosetta or Wine is
not native, is hard to debug, and depends on Rosetta, which Apple has said it
will cut back after macOS 27.

WebAssembly is a 32-bit target with 4-byte pointers, and `wasm2c` turns a
module into portable C that clang compiles to native code (Firefox ships
libraries built this way). Guest addresses are offsets into one memory
block, so the game keeps its Xbox layouts, original addresses included, inside
a normal 64-bit process.

### Feasibility, measured 2026-10-27

- **Compiles.** Homebrew LLVM 23, `--target=wasm32-unknown-unknown -fms-extensions
  -fms-compatibility -fshort-wchar -fno-strict-aliasing -fwrapv`: 188 of 244
  TUs compile unchanged; **no `PON_SIZE`/`PON_OFFSET` check fails** (the
  Itanium layout clang uses for wasm32 equals the MSVC layout for every
  checked structure; `-fc++-abi=microsoft` is refused for wasm32). The 85
  errors in the other 56 TUs are all mechanical: x86 constraints in empty
  `__asm__` barriers (`+x`, `+t`, `=A`), `__builtin_ia32_rsqrtss`/`sqrtss`,
  `regparm`, `operator new(unsigned int)` where wasm32's `size_t` is
  `unsigned long`, `call __ftol2`, two MS-style `__asm` blocks. Each becomes a
  macro that expands as it does now on i386, so the validated objects do not
  change.
- **Addresses.** Linked position-independent (`-fPIC`, `wasm-ld --experimental-pic
  -shared --unresolved-symbols=import-dynamic`), every global the code
  references (a `PON_REF`'d original global, or a `PON_DATA` definition) is a
  `GOT.mem.<symbol>` import, and every function whose address is taken is a
  `GOT.func.<symbol>` import. The loader sets them: each global to its
  original address, where the original bytes are already loaded, and each
  reconstructed function's pointer to its **original address**, placing the
  function in the indirect-call table at that index. Original vtables and
  callback tables then work unmodified: a virtual call is a `call_indirect`
  with the original address (the same effect as the `jmp` patches in the xemu
  hybrid). The table is imported, so the loader sizes it.
- **Translates.** `wasm2c` (wabt 1.0.42) accepts such a module (GOT, table and
  memory imports), and its C compiles to an arm64 object.

## What the port must replace

Measured from `build/obj` by `tools/platform_surface.py` (output:
`analysis/port/platform_surface.json`). Nothing original can run on arm64, so
every row needs a replacement, not just the XDK:

| Dependency | Direct use by rebuilt code | Replacement |
|---|---|---|
| D3D8 + XGRAPHICS | 46 + 8 functions, 1 global (`D3D__RenderState[D3DRS_FILLMODE]`); only through function calls (the `NotInline` entry points, no `BeginPush`, no raw NV2A writes) | Xbox D3D8 on OpenGL 4.1 (SDL3) |
| DirectSound | 35 functions (mix bins, I3DL2 reverb, 3D, headroom, buffer `Lock`/`GetCurrentPosition` streaming) | software mixer on SDL3 audio |
| XInput (XPP) | 10 functions + 2 device-type globals | SDL3 gamepad |
| XAPI | 44 (Win32-style files, threads, events, time; saves, signatures, video flags, language, launch) | host calls, a virtual disc file system, a saves folder |
| Kernel imports | 3 (critical sections) | host critical sections |
| CRT, zlib | 67 + 4 | a small libc inside the module (musl math, as OpenCE uses for identical results everywhere), zlib from source |
| CRI Sofdec (movies) | 14 | pl_mpeg: the `.sfd` files are MPEG-1 video 512x256 without audio streams (checked `Atari.sfd`, `B10_Trns_B11_27.sfd`) |
| Havok | 130 entry points; ~970 functions (~225 KB) reachable from them | **reconstructed** with the existing pipeline (Phase 2) |
| Compiler-generated (247) and too-short (36) functions | called and pointed to by data | source |
| Original data | 424 vtables, ~1,900 `.data`/`.bss` + ~40 `.rdata` globals | the owner's XBE, loaded at the original addresses in guest memory |

Graphics memory: game code computes Xbox physical addresses itself
(`address & 0x7FFFFFFF` for the GPU, `| 0x80000000` for the CPU view;
`SG_GraphicsDevice_Xbox.cpp`, `SG_VertexBuffer_Xbox.cpp`,
`XBBufferAllocator.cpp`, `SX3Heap.cpp`). Contiguous allocations
(`XPhysicalAlloc`, `D3D_AllocContiguousMemory`) must come from guest addresses
`0x80000000` and up, so that both views name the same bytes. OpenCE reserves
the Xbox memory at host `0x80000000` for the same reason.

Disc assets stay in Xbox formats and are converted at load time: 60 vertex
shaders (`.xvu`) and 33 pixel shaders (`.xpu`) as compiled NV2A microcode and
register-combiner programs (some shaders are assembled at run time with
`XGAssembleShader`), swizzled/DXT textures registered from level data
(`D3DResource_Register`), Xbox ADPCM audio.

## Code to reuse

| Source | Licence | Use |
|---|---|---|
| [Chupathingy](https://github.com/ChupathingyCE/chupathingyce) (fork of OpenCE) | GPL-3.0 since 0.8.0 | **renderer base**: its `d3d8_gl.c`, `nv2a_vsh.c`, `nv2a_psh.c` run on OpenGL 4.1 (native 64-bit macOS); its 64-bit platform layer reads Xbox-layout data through 32-bit addresses (`XPTR`, `xbox_pointer`), as our host layer reads guest memory; `port/macos` (bundle, vsync) |
| [OpenCE](https://github.com/OpenCommunityEdition/OpenCE) (Halo CE decomp port) | AGPL-3.0 since `4b09168e7f` (2026-10-19); CC0 up to `81a768bc81` | `dsound_sdl.c` (PCM + Xbox ADPCM, mix bins, 3D, reverb sends), `xbox_textures.c`, `xinput_sdl.c`, `xiso.c` (reads the disc image), `memory_watch.c`, `port_config.c` (TOML settings), `port/include/xdk` (SDK declarations written without the SDK) |
| [xboxrecomp](https://github.com/sp00nznet/xboxrecomp) | MIT (APU, NV2A registers: LGPL-2.1) | a second D3D8 implementation built for XDK 5849 (Burnout 3), to compare against; its DirectSound covers the buffer methods OpenCE lacks; MCPX APU emulation if exact DSP effects are wanted |
| [xemu](https://github.com/xemu-project/xemu), [Cxbx-Reloaded](https://github.com/Cxbx-Reloaded/Cxbx-Reloaded) | GPL-2.0 | NV2A and DirectSound behaviour |
| [SDL3](https://github.com/libsdl-org/SDL), [pl_mpeg](https://github.com/phoboslab/pl_mpeg), [wabt](https://github.com/WebAssembly/wabt) (`wasm2c`) | zlib, MIT, Apache-2.0 | window, input, audio; MPEG-1 movies; the wasm-to-C step |

Coverage of our calls (by name, 2026-10-27): of the 46 D3D functions OpenCE
has 22 and xboxrecomp 21; neither has `LoadVertexShaderProgram`,
`SelectVertexShaderDirect`, `SetVertexShaderConstant1`/`1Fast`/`NotInlineFast`,
`SetTile`/`GetTile`, `InsertFence`/`BlockOnFence`, `BlockUntilIdle`,
`SetDepthClipPlanes`, `DrawVerticesUP`, `D3DVertexBuffer_Lock2`,
`SetSwapCallback`, `D3D_SetPushBufferSize` or the contiguous-memory calls, nor
the XGraphics helpers. Halo uses the 2001 XDK; ours is 5849 (push-buffer era).
The hard parts (NV2A microcode and register combiners to GLSL, texture
formats, the mixer) exist; the 5849 front end is ours to write. Of the 35
DirectSound functions OpenCE has 18 (Halo plays streams, we use buffers),
xboxrecomp 25.

Differences from Halo that nothing above solves for us: the Halo decomp
compiles its data from source (it matches a build with a PDB), so its ports
never needed the original executable at run time; Halo 1 has no Havok and
uses Bink.

## Phases

### Phase 0: close out the Xbox side

1. The open audio issue ([BOOT_TEST.md](BOOT_TEST.md) "Open: audio"): A/B by
   ear and with `tools/xemu_dstrace.py --compare` (original vs rebuilt). A
   NoisePilot bug would follow us to the port, where it is harder to isolate.
   xemu opens a window, plays sound and takes focus: run it when the owner
   does not mind.
2. `tools/platform_surface.py`: done 2026-10-22.

### Phase 1: the game core as WebAssembly

- Portability macros for the 56 TUs above; the i386 objects must stay
  byte-identical (compare `build/obj` before and after).
- `tools/build_wasm.py`: compile every TU for wasm32 (flags above, `-fPIC`,
  `PON_FUNC` not weak in this build so direct calls stay direct), link the
  shared module, run `wasm2c`, compile the C for the host.
- Loader (host C): reserve the 4 GB guest memory (`wasm2c` guard pages), read
  `default.xbe` from the owner's ISO (check its SHA-256), copy its sections to
  their original addresses, fill `GOT.mem`/`GOT.func` and the table from the
  link map, run the original static-initialiser order.
- **Second validation:** run every function's harness fixture (`PON_TEST`
  pokes, stubs, expected outputs) against the wasm build. This proves the
  second compiler gives the behaviour the first was validated for. Expected
  differences: functions that compute in x87 80-bit (`x87` becomes `double`)
  and `rsqrtss` approximations (become exact); list them and accept them.
- Indirect calls: `call_indirect` traps when the caller's function type and
  the callee's differ, where x86 tolerated it (extra arguments, an ignored
  return value). A debug build logs each mismatch with both signatures
  instead of trapping; fix the declarations in the source.

Milestone: every reconstructed function passes its fixture in the wasm build.

### Phase 2: replace the remaining original code

Needed by every non-x86 build:

- Havok: reconstruct the ~970 reachable functions with the existing pipeline
  (one TU per agent, validated as before). Until then a stub world is enough
  to reach the menus.
- The 247 compiler-generated and 36 too-short functions as source.
- CRT as a small libc in the module; zlib from source.
- CRI Sofdec's 14 entry points on pl_mpeg (host).

### Phase 3: the platform layer on the Mac

Portable host C on SDL3, one module per agent. Host code receives guest
addresses (`u32`) and reads Xbox-layout structures in guest memory, as
Chupathingy's 64-bit layer does. Each module is checked against traces of the
original game captured in xemu:

| Module | Replaces | Starting point | Checked against |
|---|---|---|---|
| Files | XAPI files; `D:\` (disc), `T:\` `U:\` `Z:\` | OpenCE `xiso.c`, `tools/xdvdfs.py` | xemu file trace |
| System | threads (one `wasm2c` instance per thread on shared memory), events, critical sections, timers, memory, video flags, language | OpenCE `xbox_kernel.c`, `xbox_xapi.c` | |
| Input | XPP / XInput | OpenCE `xinput_sdl.c` | |
| Renderer | D3D8 + XGRAPHICS | Chupathingy `d3d8_gl.c`, `nv2a_*.c`; OpenCE `xbox_textures.c` | D3D call trace + memory captured in xemu, replayed on the Mac, image-diffed with xemu's frame |
| Audio | DSOUND | OpenCE `dsound_sdl.c` + the buffer methods + an I3DL2-style reverb | `xemu_dstrace.py` traces replayed to WAV |
| Movies | CRI Sofdec | pl_mpeg | frame compare |
| Saves | `XCreateSaveGame` & co, `XCalculateSignature*` | | |

Renderer specifics this game needs: resources registered from level data,
GPU memory regions the game manages itself (`sgGpu_TakeRegionAddress`, movie
frames), render-target memory reused as textures (post effects), shadow
buffers, the 192-constant shader mode, packed normals. Where game code writes
texture memory with the CPU, add an explicit "changed" call in the game source
instead of page-protection tricks.

Milestones: boot to the main menu on the Mac; then playable with picture,
sound and a pad.

### Phase 4: polish

60 Hz pacing (this is the PAL build: check how it uses `XGetVideoStandard` /
`XGetVideoFlags` and report a 60 Hz mode), widescreen, resolution scaling,
window/fullscreen, keyboard and mouse (game code changes), settings file, an
app bundle, and a regression suite comparing the port with xemu at scripted
checkpoints (screenshots, game-state hashes).

Game-code changes for the port are marked as port divergences and kept out
of the Xbox build, so the harness and the xemu hybrid stay valid.

### Phase 5: Windows and Linux

The same host code and generated C, built with clang for Windows x64
(MSVC libraries through `xwin`) and Linux x64/arm64; CI on GitHub Actions
runners. Testing on Windows when a PC is available (Wine on the Mac in the
meantime).

## Risks

1. Indirect-call signature mismatches (Phase 1): unknown count until the
   debug build runs.
2. Threads under `wasm2c`: shared memory and per-thread instances are
   supported, but not yet tried here.
3. Render-target/texture aliasing in the post effects: the hardest renderer part.
4. Havok reconstruction size (~970 functions, math-heavy).
5. Floating point: x87 80-bit expressions computed in `double`, exact
   reciprocal square roots; small drift in physics or animation is possible.
   The second validation shows where.
6. Debugging generated C: function names survive `wasm2c`; logic bugs
   reproduce in the i386 build, in the harness and in xemu.
7. Audio fidelity: the DSP effects image and HRTF can only be approximated
   (or emulated with xboxrecomp's/xemu's APU code).

## Considered and set aside

- **32-bit Windows hybrid** (the 2026-10-22 plan: a loader at 0x00010000,
  original Havok/CRT/Sofdec x86 code kept): fastest to playable on a Windows
  PC, but there is none for now, and on the Mac it would only run under
  Wine/Rosetta.
- **Static recompilation of the hybrid XBE** (xboxrecomp-style x86 to C):
  keeps Havok without reconstructing it, but turns our source into lifted
  machine code and depends on a young tool. A fallback for Havok only.
- **Emulating the NV2A under the original XDK D3D library** (xboxrecomp's
  push-buffer path): an emulator's worth of work; the game uses D3D only
  through function calls, so replacing the API is enough.
- **A true 64-bit core**: retyping the sites counted above. Not needed while
  the wasm core works.
