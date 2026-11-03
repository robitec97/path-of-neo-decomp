# The Matrix: Path of Neo (Xbox, Europe): reconstruction and native Mac port

From-scratch reverse engineering of the original Xbox release, driven by
[REA](https://github.com/morluto/rea) on top of Ghidra. All of Shiny's game
code has been rebuilt as C++ that behaves like the original, and every
function has been checked against the original binary by differential
emulation. That source now runs **natively on Apple silicon Macs**: the
original data is read from the owner's own disc image at run time, and the
Xbox libraries are replaced by a platform layer on SDL3 and OpenGL. No game
data is redistributed; the repository is private and for personal use.

## Status (2026-11-03)

| Milestone | State |
|---|---|
| Shiny's game code (`.text` `0x00011000`-`0x0017BBAC`) | **8,491 / 8,491 functions VALIDATED (100%)** since 2026-10-17: every seed passes and every instruction of the original runs ([`docs/PROGRESS.md`](docs/PROGRESS.md)) |
| Boot test on the Xbox (xemu) | the rebuilt code linked into the original XBE plays the opening through to player control (2026-10-20, [`docs/BOOT_TEST.md`](docs/BOOT_TEST.md)) |
| Havok physics (library, reconstructed for the port) | every function the port reaches is reconstructed and VALIDATED against the original (`src/havok/`; `hkWorld.cpp` finished with mutation checks on 2026-11-03) |
| Native macOS port (Apple silicon) | **playable**: intro movies with sound, menus, NEW GAME / LOAD, Neo walking, running, fighting, shooting, collisions with walls and characters; 13 of the 15 levels tried so far (B1_Lobby_Dream to B5_Lobby) play at 30 fps without errors, B5_Ascent_Rooftop and B5_Helicopter open, B6-B13 not yet tried (docs/findings/port_levels.md); saves; 30 fps as on the Xbox, frame pacing locked to the display, fullscreen, a settings file, rendering at 2x (up to 4x) resolution. Keyboard or Xbox controller (SDL3; the owner played with a real Xbox controller on 2026-11-03) |
| Linux and Windows | builds from the Mac (`tools/build_port_cross.py`): linux-arm64 in a VM and windows-x64 under Wine reach player control in the first level; linux-x64 reaches the menus. Not yet run on real hardware |
| Port checks | scripted unattended runs (`tools/port_run.py`, `tools/port_scripts/`) and a differential replay tool that runs the original x86 code on the port's memory and compares (`tools/port_replay.py`) |
| Libraries replaced in the port | C runtime and zlib, files and saves, Direct3D 8 + XGRAPHICS on OpenGL 4.1, the 93 NV2A shaders translated to GLSL, DirectSound on a software mixer, CRI Sofdec movies on pl_mpeg, XInput on SDL3 gamepads and the keyboard |

Plans, decisions and the detailed status of the port: [`docs/PORTING.md`](docs/PORTING.md).

## How it works

1. **Analysis.** `default.xbe` is wrapped in a PE that REA/Ghidra accept, with
   every byte at its original address (below). Names come from XDK symbol
   signatures, RTTI and evidence-backed manual names.
2. **Reconstruction.** `src/` is compiled by clang for the i386 MSVC ABI.
   `tools/validate.py` runs each reconstructed function and the original
   side by side in an x86 emulator (unicorn), with the same inputs and stubbed
   callees, and compares every call, argument, memory write and result
   ([`docs/RECONSTRUCTION.md`](docs/RECONSTRUCTION.md)). The harness has its
   own tests: deliberately broken reconstructions must fail.
3. **Mac port.** The same source goes through clang's MSVC-ABI front end to
   LLVM IR. An LLVM pass (`tools/port/PonPort.cpp`) binds every function and
   global to its original address, and the IR is compiled to a 32-bit
   WebAssembly module, which `wasm2c` turns into C compiled natively for arm64.
   The game keeps its 32-bit Xbox layouts and addresses inside one 4 GB guest
   memory; function pointers equal the original addresses, so the original
   vtables and callback tables work unchanged. The host (`port/host`, C on
   SDL3) loads the XBE's data from the disc image and implements the Xbox
   libraries the game calls.

## Play the Mac port

Needs an Apple silicon Mac, Homebrew (`brew install llvm lld wabt sdl3
pkg-config`), the Python environment of `tools/requirements.txt`, and a disc
image of the European release (plain XISO or redump-style full image).

```sh
PY=~/tools/venv-pon/bin/python
$PY -I tools/build_port.py                  # -> ~/tools/pon-port/build/PathOfNeo and PathOfNeo.app
PON_ISO=/path/to/disc.iso ~/tools/pon-port/build/PathOfNeo
```

The build directory is `$PON_PORT_BUILD` (default `~/tools/pon-port/build`,
outside iCloud). The log and the save games go to
`~/Library/Application Support/PathOfNeo/` (`pon.log`, `U/`, `settings.ini`).

### Settings

`settings.ini` in that folder is created with the defaults and comments on the
first run; edit it while the game is not running. An environment variable
overrides a value for one run.

| Key | Default | Meaning | Environment |
|---|---|---|---|
| `fullscreen` | `false` | fullscreen (Cmd+F or Option+Enter toggles it; the last choice is kept) | `PON_FULLSCREEN` |
| `window_width`, `window_height` | `1280`, `960` | window size in points (the last size is kept) | |
| `render_scale` | `2` | internal resolution: the game's 640x480 picture and its effects at N times the size (1 = original, up to 4) | `PON_RENDER_SCALE` |
| `widescreen` | `false` | the game's 16:9 mode | `PON_WIDESCREEN=1` |
| `language` | `en` | `en`, `de`, `fr`, `es` or `it` | `PON_LANGUAGE` |
| `audio_volume` | `1.0` | master volume | `PON_AUDIO_VOLUME` |
| `disc_image` | empty (`~/tools/pon-xbox/pon.iso`) | the disc image | `PON_ISO`, `--iso PATH` |
| `mouse_look`, `mouse_sensitivity` | `false`, `1.0` | the mouse turns the camera (right stick); left button X, right button Y, middle button right stick click; the pointer is captured while the window is in front | `PON_MOUSE_LOOK=1` |

The picture keeps its shape (4:3, or 16:9 in widescreen mode) with black bars;
the mouse pointer is hidden in fullscreen. Cmd+Q quits.

| Keyboard | Xbox controller |
|---|---|
| Enter / Space | A |
| Backspace | B |
| E / R | X / Y |
| F / C | Black / White |
| Esc | START |
| Tab | BACK |
| Arrow keys | D-pad |
| W A S D | left stick |
| I J K L | right stick |
| Left Ctrl / Left Shift | left / right trigger |
| Q / V | left / right stick click |

An Xbox controller connected to the Mac is read through SDL3's gamepad API (the owner played with one on 2026-11-03: works).

## Target

| | |
|---|---|
| Disc image | `Matrix, The - Path of Neo (Europe) (En,Fr,De,Es,It).iso` (redump layout, XDVDFS game partition at `0x18300000`) |
| Executable | `/default.xbe`, 3,051,520 bytes, SHA-256 `7237512d0d2b8828d64b043a0ded9a056bae09f3595b46f1b3c68896ffc5a817` |
| Title | `The Matrix: PON`, title ID `0x4947007C`, retail XBE, XDK libraries 1.0.5849 |
| Build path | `Z:\M3\Code\Matrix\xbox\Project\Xbox_Submission_RESTOFWORLD\Default.exe` (from the XBE debug path) |

## Layout

```
tools/xdvdfs.py        read-only XDVDFS lister/extractor (plain XISO and redump images)
tools/xbe.py           XBE header/section/certificate/library/kernel-import parser
tools/xbe2pe.py        wraps the XBE in a PE32 that REA admits (see below)
tools/rtti.py          MSVC RTTI recovery: classes, bases, vftables
tools/build_names.py   merges name sources into config/names.tsv + config/function_seeds.tsv
tools/rea_session.py   runs a batch of REA MCP calls in ONE Ghidra session, applying names first
tools/refresh.py       full REA pass (inventory + decompile all game functions) until discovery converges
tools/find_missed_functions.py   code no function covers -> function seeds
tools/build_function_db.py       analysis/functions/function_db.csv + docs/PROGRESS.md
tools/overview.py      one line per function in a range (callees, strings, globals): find file boundaries
tools/fn.py            one function: metadata, REA pseudocode, annotated disassembly; --pick to choose work
tools/build.py         compiles src/ to i386 MSVC-ABI COFF objects (clang)
tools/validate.py      differential validation of reconstructed functions (tools/emu/)
tools/workqueue.py     address ranges and claims for parallel agents
tools/link_xbe.py      links the rebuilt objects into the original XBE (boot test)
tools/xemu_*.py        drive xemu: run, keys, screenshots, gdb, DirectSound traces
tools/platform_surface.py   what the rebuilt code calls outside itself (the port's to-do list)
tools/build_port.py    builds the Mac port: MSVC-ABI IR -> wasm32 -> wasm2c -> native (tools/port/PonPort.cpp)
src/                   reconstructed source: Shiny's code (Matrix/, SG/, SU/, ...) and Havok (havok/)
include/               shared headers: pon/ (annotations, CRT), xbox/ (kernel, XAPI)
port/host/             the Mac platform layer: runtime, threads, memory, disc image, files and saves,
                       d3d/ (Direct3D 8 on OpenGL 4.1, shaders), dsound/, movie/, input/
port/libc/             the C runtime compiled into the game core (zlib 1.1.4 inflate, tests)
port/third_party/      borrowed code with licences (README.md lists versions and licences)
tests/harness/         proves the harness rejects wrong reconstructions
config/                names.manual.tsv (hand-kept), names.tsv + function_seeds.tsv (generated),
                       xboxkrnl_exports.tsv (kernel ordinal -> name), callee_types.tsv, ...;
                       config/<table>.d/<File>.tsv extend a table per translation unit
                       (parallel work, see docs/RECONSTRUCTION.md)
analysis/disc/         disc_tree.csv: every file on the disc
analysis/binary/       pe_wrapper.json: address map of the PE wrapper
analysis/rea/          REA Evidence and snapshots
analysis/port/         platform_surface.json
extracted/             files carved from the image (default.xbe, the PE wrapper)
docs/                  setup, reconstruction rules, findings ledger, boot test, porting plan;
                       docs/findings/: per-file notes from parallel work
logs/                  tool logs
```

## Why a PE wrapper

REA 6.4.0 rejects XBE files ("unsupported binary format"). `tools/xbe2pe.py`
produces `extracted/pe/default.pe.exe`, a low-alignment PE32 where
`file offset = VA - 0xF000`:

- the XBE header and all 14 XBE sections sit at their **original virtual
  addresses with identical bytes** (the tool verifies this), so every address
  REA/Ghidra reports is a real Xbox address;
- the kernel thunk table at `0x0027E600` is used unchanged as the IAT of an
  `xboxkrnl.exe` import descriptor, so the 117 kernel imports get names;
- the only memory not in the original image is a small synthetic `.idata`
  section appended after the last XBE section;
- `.rdata`, `.data`, `DOLBY` and the inserted `$$X*IMAGE` sections are mapped
  as non-executable data (the XBE flags mark nearly everything executable).

## Names

REA's Ghidra renames last only for one session, so names live in files:

- `config/names.manual.tsv` — hand-kept names, each with an evidence comment.
- `config/names.tsv` — generated: manual + XDK library symbols
  (XbSymbolDatabase) + RTTI vftables/descriptors + virtual functions named
  `Class::vfNN` after the class that introduces them.
- `config/function_seeds.tsv` — generated: function starts exported by the PE
  wrapper so Ghidra creates functions it would otherwise miss (code reached
  only through pointers, like the main thread's start routine).

`tools/rea_session.py --names config/names.tsv` applies the names after
`open_binary`. Findings are logged in [`docs/FINDINGS.md`](docs/FINDINGS.md).

## Reproduce

```sh
ISO="Matrix, The - Path of Neo (Europe) (En,Fr,De,Es,It).iso"
python3 -I tools/xdvdfs.py "$ISO" --csv analysis/disc/disc_tree.csv
python3 -I tools/xdvdfs.py "$ISO" --extract /default.xbe --out extracted/disc
python3 -I tools/xbe.py extracted/disc/default.xbe
~/tools/ghidra_12.1.4_PUBLIC/Ghidra/Extensions/ghidra-xbe/os/mac_x86_64/XbSymbolDatabaseCLI \
    extracted/disc/default.xbe > analysis/symbols/xbsymboldb.txt
python3 -I tools/xbe2pe.py extracted/disc/default.xbe extracted/pe/default.pe.exe --manifest analysis/binary/pe_wrapper.json
python3 -I tools/rtti.py extracted/pe/default.pe.exe analysis/binary/pe_wrapper.json --out analysis/structures/rtti.json
python3 -I tools/build_names.py
python3 -I tools/xbe2pe.py extracted/disc/default.xbe extracted/pe/default.pe.exe \
    --manifest analysis/binary/pe_wrapper.json --exports config/function_seeds.tsv

# one Ghidra session for a whole batch of REA calls (see analysis/rea/*.calls.json)
python3 -I tools/rea_session.py analysis/rea/batch3.calls.json --names config/names.tsv --out analysis/rea/batch3.jsonl
```

`tools/rea_session.py` sets `GHIDRA_INSTALL_DIR`, `JAVA_HOME` and a 30-minute
`REA_GHIDRA_STARTUP_TIMEOUT_MS` if they are not already set.

Tool installation is described in [`docs/SETUP.md`](docs/SETUP.md).

## Reconstruct

Goal: behaviourally equivalent C++ for all of Shiny's code (`.text`
`0x00011000`-`0x0017BBAC`), each function proven against the original by
differential emulation (done: 100%). For the port, the Havok library is
reconstructed and validated the same way; in the Xbox build, the libraries
(XDK, CRT, Havok) stay the original code. Process, conventions and harness
semantics: [`docs/RECONSTRUCTION.md`](docs/RECONSTRUCTION.md). Status:
[`docs/PROGRESS.md`](docs/PROGRESS.md) (generated). Parallel agents follow
[`docs/AGENT_BRIEFING.md`](docs/AGENT_BRIEFING.md) and, for the port,
[`docs/PORT_AGENTS.md`](docs/PORT_AGENTS.md).

```sh
PY=~/tools/venv-pon/bin/python            # unicorn, capstone, pytest (tools/requirements.txt)
$PY -I tools/fn.py --pick 20               # smallest functions not reconstructed yet
$PY -I tools/fn.py 0x00046AC8              # pseudocode + annotated disassembly
$PY -I tools/validate.py -v 0x00046AC8     # build src/ and validate against the original
$PY -m pytest tests/harness -q             # harness self-test (mutants must fail)
$PY -I tools/refresh.py                    # re-run REA analysis after seeding/naming changes
```

## Documentation

| File | Contents |
|---|---|
| [`docs/SETUP.md`](docs/SETUP.md) | tool installation: Ghidra natives on Apple silicon, REA registration, git |
| [`docs/RECONSTRUCTION.md`](docs/RECONSTRUCTION.md) | how functions are reconstructed and validated; the harness options |
| [`docs/FINDINGS.md`](docs/FINDINGS.md), [`docs/findings/`](docs/findings/) | what was learned about the game, file by file |
| [`docs/PROGRESS.md`](docs/PROGRESS.md) | generated validation status |
| [`docs/BOOT_TEST.md`](docs/BOOT_TEST.md) | the rebuilt game in xemu |
| [`docs/PORTING.md`](docs/PORTING.md) | the port: decisions, how the core is built, guest memory, status, phases, risks |

## Credits

[REA](https://github.com/morluto/rea), [Ghidra](https://github.com/NationalSecurityAgency/ghidra),
[LLVM](https://llvm.org), [wabt](https://github.com/WebAssembly/wabt) (`wasm2c`),
[SDL3](https://github.com/libsdl-org/SDL), [unicorn](https://www.unicorn-engine.org) and
[capstone](https://www.capstone-engine.org); code borrowed by the port (Chupathingy's Xbox
texture code, pl_mpeg, stb_dxt, zlib, an ADPCM detail from OpenCE) is listed with its
licence in [`port/third_party/README.md`](port/third_party/README.md). The Matrix: Path of
Neo is by Shiny Entertainment (2005); this project contains no game data.
