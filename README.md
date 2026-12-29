<div align="center">

# The Matrix: Path of Neo — Decompilation & Native Port

**The 2005 Xbox game, rebuilt function by function in C++ and running natively on Apple Silicon — no emulator.**

[![Functions validated: 10,398 / 10,398](https://img.shields.io/badge/functions_validated-10%2C398_%2F_10%2C398-00c853?style=flat-square)](docs/PROGRESS.md) [![macOS: playable end-to-end](https://img.shields.io/badge/macOS-playable_end--to--end-00c853?style=flat-square&logo=apple)](#quickstart-macos-apple-silicon) [![Linux and Windows: builds and boots](https://img.shields.io/badge/Linux_%7C_Windows-builds_%26_boots-ffb300?style=flat-square)](#quickstart-linux--windows) [![License: GPL-3.0 for port and tooling](https://img.shields.io/badge/license-GPL--3.0_(port_%26_tooling)-2962ff?style=flat-square)](#license--legal-disclaimer)

<a href="https://youtu.be/1A9TGHN7NAY"><img src="docs/media/video-banner.jpg" width="820" alt="Watch the video: The Matrix: Path of Neo decompiled and running natively on Mac"></a>

**[▶ Watch the 2-minute video](https://youtu.be/1A9TGHN7NAY)** — gameplay, and how the decompilation and port work

[**Play it on a Mac**](#quickstart-macos-apple-silicon) · [Linux & Windows](#quickstart-linux--windows) · [Set up with an AI agent](#fast-setup-with-an-ai-coding-agent) · [Controls](#controls) · [How it works](#how-it-works) · [Contribute](#for-contributors-reconstruction--validation)

</div>

A from-scratch reverse engineering, 100% behaviourally validated C++ reconstruction, and native cross-platform port of **The Matrix: Path of Neo** (Original Xbox, 2005, Shiny Entertainment). It runs on Apple Silicon Macs and cross-compiles to Linux (x64/arm64) and Windows (x64), using SDL3 and OpenGL 4.1.

> [!IMPORTANT]
> **Bring your own disc image.** This repository contains no game binaries, asset files, or disc data. To build and play, you must supply your own legally obtained `.iso` of the original Xbox game (**European PAL release**); the port reads everything from it at runtime.
>
> This is a strictly **non-commercial** research and preservation project. All rights to the original game belong to their respective owners — see [License & Legal Disclaimer](#license--legal-disclaimer), including takedown contact.

## Screenshots

All captured from the native macOS port.

<table>
  <tr>
    <td align="center" width="33%"><a href="docs/media/lobby-dream.jpg"><img src="docs/media/lobby-dream.jpg" alt="Lobby Dream"></a><br><sub>Lobby Dream</sub></td>
    <td align="center" width="33%"><a href="docs/media/bamboo-forest.jpg"><img src="docs/media/bamboo-forest.jpg" alt="Bamboo Forest"></a><br><sub>Bamboo Forest</sub></td>
    <td align="center" width="33%"><a href="docs/media/pause-code-vision.jpg"><img src="docs/media/pause-code-vision.jpg" alt="Pause menu"></a><br><sub>Pause menu</sub></td>
  </tr>
  <tr>
    <td align="center" width="33%"><a href="docs/media/chinese-market.jpg"><img src="docs/media/chinese-market.jpg" alt="Chinese Market"></a><br><sub>Chinese Market</sub></td>
    <td align="center" width="33%"><a href="docs/media/big-brawl.jpg"><img src="docs/media/big-brawl.jpg" alt="Big Brawl"></a><br><sub>Big Brawl</sub></td>
    <td align="center" width="33%"><a href="docs/media/great-hall.jpg"><img src="docs/media/great-hall.jpg" alt="Great Hall"></a><br><sub>Great Hall</sub></td>
  </tr>
  <tr>
    <td align="center" width="33%"><a href="docs/media/senate-floor.jpg"><img src="docs/media/senate-floor.jpg" alt="Senate Floor"></a><br><sub>Senate Floor</sub></td>
    <td align="center" width="33%"><a href="docs/media/sky.jpg"><img src="docs/media/sky.jpg" alt="Sky"></a><br><sub>Sky</sub></td>
    <td align="center" width="33%"><a href="docs/media/mega-smith.jpg"><img src="docs/media/mega-smith.jpg" alt="Mega Smith"></a><br><sub>Mega Smith</sub></td>
  </tr>
</table>

<details>
<summary><b>Table of contents</b></summary>

- [Project Status & Supported Platforms](#project-status--supported-platforms)
- [Required Game Disc (`.iso`)](#required-game-disc-iso)
- [Quickstart: macOS (Apple Silicon)](#quickstart-macos-apple-silicon)
- [Quickstart: Linux & Windows](#quickstart-linux--windows)
- [Fast Setup with an AI Coding Agent](#fast-setup-with-an-ai-coding-agent)
- [Settings & Save Data](#settings--save-data)
- [Controls](#controls)
- [How It Works](#how-it-works)
- [Roadmap & Future Work](#roadmap--future-work)
- [For Contributors: Reconstruction & Validation](#for-contributors-reconstruction--validation)
- [Repository Layout & Documentation](#repository-layout--documentation)
- [Credits & Third-Party Code](#credits--third-party-code)
- [License & Legal Disclaimer](#license--legal-disclaimer)

</details>

---

## Project Status & Supported Platforms

### Platform Support Matrix

| Platform | Architecture | Current Status | Notes |
|---|---|---|---|
| **macOS** | Apple Silicon (`arm64`) | **Playable end-to-end** | Full game playable from `B1_Lobby_Dream` through `B13_Mega_Smith` and Credits; chapter transitions, saves, upgrades, 30 fps vsync, up to 4× resolution, widescreen, keyboard/mouse & Xbox controller tested; ~3.5 h soak-tested with no memory leaks. |
| **Linux** | `x86_64`, `arm64` | **Builds & boots (VM-tested)** | Cross-compiled via `tools/build_port_cross.py` (single binary, glibc ≥ 2.31, X11/XWayland, OpenGL 4.1 GLX, ALSA/PulseAudio/PipeWire). Verified to reach gameplay (`linux-arm64` in a Lima VM) and main menu (`linux-x64`). *Not yet tested on bare-metal Linux PCs.* |
| **Windows** | `x86_64` | **Builds & boots (Wine-tested)** | Cross-compiled via `tools/build_port_cross.py` (`PathOfNeo.exe` + `.pdb`, Windows 10/11, OpenGL 4.1, system DLLs only). Verified to reach gameplay in `B1_Lobby_Dream` under Wine 11. *Not yet tested on bare-metal Windows PCs.* |
| **Original Xbox / xemu** | `i386` | **Boots to gameplay** | Reconstructed C++ links back into the original XBE (`tools/link_xbe.py`) and plays through to player control in xemu ([`docs/BOOT_TEST.md`](docs/BOOT_TEST.md)). |

### Engineering Milestones

| Area | Status |
|---|---|
| **Shiny's game code** (`.text` `0x00011000`–`0x0017BBAC`) | **8,491 / 8,491 functions VALIDATED (100%)** — 1,478,536 / 1,478,536 bytes proven equivalent via differential x86 emulation ([`docs/PROGRESS.md`](docs/PROGRESS.md)). |
| **Total validated functions** (incl. Havok physics, initializers, helpers) | **10,398 / 10,398 functions VALIDATED**, plus a full stack-fill sweep across all 10,398 functions ([`docs/findings/port_stackfill.md`](docs/findings/port_stackfill.md)). |
| **Replaced Xbox libraries** | Custom C runtime + zlib 1.1.4, virtual XDVDFS disc & save filesystem, Direct3D 8 + XGRAPHICS on OpenGL 4.1, all **93 NV2A shaders** translated to GLSL, DirectSound software mixer (PCM + Xbox ADPCM, 3D audio, I3DL2 reverb), CRI Sofdec (`.sfd`) MPEG-1 playback via `pl_mpeg`, and XInput via SDL3 gamepads + keyboard/mouse. |
| **Stability & regression testing** | Automated scripted regression tests (`tools/port_regress.py`), differential replay against the original x86 binary (`tools/port_replay.py`), and ~3.5 h soak tests (`tools/port_soak.py`, 36 level loads, 6 save/load cycles — zero leaks or slowdown). |

---

## Required Game Disc (`.iso`)

You must provide your own `.iso` image of the **Original Xbox European (PAL) release** of *The Matrix: Path of Neo*:

| Property | Expected Value |
|---|---|
| **Release** | `Matrix, The - Path of Neo (Europe) (En,Fr,De,Es,It).iso` (PAL) |
| **Image format** | Either a **plain XISO** or a **Redump-style full disc image** (XDVDFS game partition offset is auto-detected) |
| **Executable** | `/default.xbe` — 3,051,520 bytes, Title ID `0x4947007C`, retail XDK 5849 |
| **Required `default.xbe` SHA-256** | `7237512d0d2b8828d64b043a0ded9a056bae09f3595b46f1b3c68896ffc5a817` |

> **Note:** At startup, the port verifies the SHA-256 hash of `/default.xbe` inside your `.iso`. Patched XBEs or other regional releases (such as US/NTSC) have different memory layouts and are not supported yet (see [Roadmap](#roadmap--future-work)).

### Where to Put Your `.iso`

You can keep your `.iso` anywhere on your disk (just **never commit it** to git — `*.iso` is already in `.gitignore`). The port looks for your disc image in this order (first match wins):

1. **Command-line flag:** `PathOfNeo --iso /path/to/pon.iso`
2. **Environment variable:** `PON_ISO=/path/to/pon.iso`
3. **Config file (`settings.ini`):** `disc_image = /path/to/pon.iso`
4. **Platform default path:**
   - **macOS:** `~/tools/pon-xbox/pon.iso`
   - **Linux:** `~/.local/share/PathOfNeo/pon.iso` (or `$XDG_DATA_HOME/PathOfNeo/pon.iso`)
   - **Windows:** `%APPDATA%\PathOfNeo\pon.iso`

---

## Quickstart: macOS (Apple Silicon)

**You need:** an Apple Silicon Mac (macOS 13+), [Homebrew](https://brew.sh), Xcode Command Line Tools (`xcode-select --install`), and your [European `.iso`](#required-game-disc-iso).

Run these in one Terminal window, so that `ISO` stays set.

**1. Install the build tools**

```sh
brew install llvm lld wabt sdl3 pkg-config
```

**2. Get the code and a Python environment** (kept outside the repo)

```sh
git clone https://github.com/robitec97/path-of-neo-decomp.git
cd path-of-neo-decomp
python3 -m venv ~/venvs/pon
~/venvs/pon/bin/pip install -r tools/requirements.txt
```

**3. Extract the game's executable from your disc image** (change the path in the first line)

```sh
ISO="/path/to/pon.iso"
python3 -I tools/xdvdfs.py "$ISO" --extract /default.xbe --out extracted/disc
mkdir -p extracted/pe
python3 -I tools/xbe2pe.py extracted/disc/default.xbe extracted/pe/default.pe.exe \
    --exports config/function_seeds.tsv
```

**4. Build** (about 2–3 minutes the first time)

```sh
~/venvs/pon/bin/python -I tools/build_port.py
```

**5. Play!**

```sh
~/tools/pon-port/build/PathOfNeo --iso "$ISO"
```

A gamepad is recommended, but [keyboard and mouse](#controls) work too.

> [!TIP]
> Clone **outside iCloud-synced folders** (such as `~/Desktop` or `~/Documents` if their sync is on). macOS can evict files mid-build and stall compilation.

### More about the steps

- **Step 3** is a one-time setup. `default.xbe` is also used for the app icon, and `default.pe.exe` for symbol and section binding. Both are read-only extracts from your `.iso` and are gitignored. To check that you have the right release, run `shasum -a 256 extracted/disc/default.xbe` and compare the result with the [expected SHA-256](#required-game-disc-iso).
- **Step 4** writes to `~/tools/pon-port/build` (override with `PON_PORT_BUILD=/your/build/dir`):
  - `PathOfNeo` — standalone executable
  - `PathOfNeo.app` — self-contained, ad-hoc signed app bundle (includes `libSDL3` and the game's Finder/Dock icon)

### Launch it as a Mac app

1. Copy `~/tools/pon-port/build/PathOfNeo.app` to `/Applications/` (optional).
2. Either place (or symlink) your `.iso` at the default macOS path:
   ```sh
   mkdir -p ~/tools/pon-xbox
   ln -s "/path/to/pon.iso" ~/tools/pon-xbox/pon.iso
   ```
   **OR** edit `~/Library/Application Support/PathOfNeo/settings.ini` (created on first run) and set:
   ```ini
   disc_image = /path/to/pon.iso
   ```
3. Double-click `PathOfNeo.app` to play!

> **Note on Intel Macs (`x86_64`):** The Mac port has been developed and tested on Apple Silicon (`/opt/homebrew`). Intel Macs using `/usr/local` can override `PON_LLVM`, `PON_LLD`, and `PON_WABT_RT`, though Intel macOS builds are currently untested.

---

## Quickstart: Linux & Windows

Linux (`linux-x64`, `linux-arm64`) and Windows (`windows-x64`) binaries are cross-compiled from the portable C game core generated by `tools/build_port.py`.

> **Current build host requirement:** Today, `tools/build_port.py` generates the C game core on macOS, and `tools/build_port_cross.py` cross-compiles the Linux and Windows binaries using `zig cc` and static SDL3. Native self-hosted building directly on Linux/Windows machines is planned (see [Roadmap](#roadmap--future-work)).

### 1. Cross-Compile from macOS

First complete steps 1–4 of the [macOS Quickstart](#quickstart-macos-apple-silicon) so `$PON_PORT_BUILD` (`~/tools/pon-port/build`) has the generated C core, then install the extra cross-build tools:

```sh
brew install cmake ninja xz zstd
```

Build one or all targets (downloads and SHA-256-verifies Zig 0.17.0, SDL3 3.4.14, and Ubuntu 24.04 Linux headers automatically into `~/tools/pon-port/cross`, override with `PON_CROSS`):

```sh
~/venvs/pon/bin/python -I tools/build_port_cross.py --target linux-x64
~/venvs/pon/bin/python -I tools/build_port_cross.py --target linux-arm64
~/venvs/pon/bin/python -I tools/build_port_cross.py --target windows-x64

# Or build all three at once:
~/venvs/pon/bin/python -I tools/build_port_cross.py --target all
```

*(The first build per target takes ~4 minutes to compile SDL3 from source; subsequent builds take ~1 minute.)*

Build outputs are placed in `~/tools/pon-port/cross/out/<target>/`.

### 2. Run on Linux (`x86_64` or `arm64`)

**Requirements:** glibc ≥ 2.31 (Ubuntu 20.04+, Debian 11+, SteamOS/Steam Deck, etc.), X11 or XWayland, OpenGL 4.1 (GLX), ALSA/PulseAudio/PipeWire, and **> 4 GB RAM + swap** (for the 4 GB virtual guest address space).

1. Copy `PathOfNeo` and `names.tsv` from `out/linux-x64/` (or `out/linux-arm64/`) to your Linux machine.
2. Place your European `.iso` at `~/.local/share/PathOfNeo/pon.iso`, **or** pass `--iso`:
   ```sh
   chmod +x ./PathOfNeo
   ./PathOfNeo --iso /path/to/pon.iso
   ```

### 3. Run on Windows (`x86_64`)

**Requirements:** Windows 10 or 11 (64-bit), GPU driver supporting OpenGL 4.1 core profile, and **> 4 GB RAM + page file**. The executable links SDL3 statically and imports only standard Windows system DLLs (UCRT).

1. Copy `PathOfNeo.exe`, `PathOfNeo.pdb` (optional, for readable crash backtraces), and `names.tsv` from `out/windows-x64/` to your Windows PC.
2. Place your European `.iso` at `%APPDATA%\PathOfNeo\pon.iso` — **or** launch from PowerShell / Command Prompt:
   ```powershell
   .\PathOfNeo.exe --iso "C:\path\to\pon.iso"
   ```
   *(Because `PathOfNeo.exe` is a GUI app with no console window, logs are written to `%APPDATA%\PathOfNeo\pon.log`.)*

---

## Fast Setup with an AI Coding Agent

Want your favorite AI coding agent (**Claude Code**, **Antigravity**, **Cursor**, **Codex**, **Windsurf**, etc.) to install dependencies, verify your `.iso`, build the native port, and configure everything for you automatically?

### Before You Prompt

1. Clone this repository into a local folder **outside iCloud** (for example `~/Developer/path-of-neo-decomp`).
2. Put your legally obtained European Xbox `.iso` of *The Matrix: Path of Neo* somewhere on your machine (for example `~/tools/pon-xbox/pon.iso` on macOS, or `~/Games/pon.iso` — remember, `*.iso` is gitignored and must never be committed).
3. Open the cloned repository in your coding agent, replace `<PATH_TO_YOUR_ISO>` below, and paste this prompt:

<details>
<summary><b>Show the prompt</b></summary>

````text
Help me build and run the native port of The Matrix: Path of Neo from this repository.

My legally obtained European Xbox disc image (.iso) is located at:
<PATH_TO_YOUR_ISO>

Target platform(s): macOS Apple Silicon (change this if you also want linux-x64, linux-arm64, or windows-x64 via tools/build_port_cross.py)

Please follow these steps without modifying any game source code in src/ or port/:
1. Check prerequisites:
   - macOS: Xcode Command Line Tools (`clang++`), Homebrew packages (`llvm`, `lld`, `wabt`, `sdl3`, `pkg-config`; plus `cmake`, `ninja`, `xz`, `zstd` if cross-compiling Linux/Windows).
   - A Python 3 virtual environment outside this repo (e.g., `~/venvs/pon`) with `tools/requirements.txt` installed.
   Ask me before installing anything missing if needed.
2. Verify that my .iso is readable by `tools/xdvdfs.py` and extract `/default.xbe` into `extracted/disc/default.xbe`.
   Confirm its SHA-256 matches `7237512d0d2b8828d64b043a0ded9a056bae09f3595b46f1b3c68896ffc5a817` (European PAL release).
3. Run `mkdir -p extracted/pe` and generate the PE wrapper:
   `python3 -I tools/xbe2pe.py extracted/disc/default.xbe extracted/pe/default.pe.exe --exports config/function_seeds.tsv`
4. Build the port using the venv Python and a build directory outside iCloud (default `~/tools/pon-port/build` or `PON_PORT_BUILD`):
   `~/venvs/pon/bin/python -I tools/build_port.py`
   (If I also requested Linux or Windows targets, run `tools/build_port_cross.py --target <target>` afterward.)
5. Configure the disc image path so I can launch `PathOfNeo.app` directly (either symlink my .iso to `~/tools/pon-xbox/pon.iso` or set `disc_image = <PATH_TO_YOUR_ISO>` in `~/Library/Application Support/PathOfNeo/settings.ini`).
6. Keep `git status` clean (never commit `.iso` or `extracted/` files) and give me the exact command / app path to launch and play.
````

</details>

---

## Settings & Save Data

All user data — `settings.ini`, save games (`U/`), and logs (`pon.log`) — is stored in a per-OS data directory (override with `PON_DATA=/path/to/dir`):

| Platform | Data Directory |
|---|---|
| **macOS** | `~/Library/Application Support/PathOfNeo/` |
| **Linux** | `~/.local/share/PathOfNeo/` (or `$XDG_DATA_HOME/PathOfNeo/`) |
| **Windows** | `%APPDATA%\PathOfNeo\` |

`settings.ini` is created automatically with defaults and comments on the first run. Edit it while the game is closed; environment variables override individual settings for a single launch.

| `settings.ini` Key | Default | Description | Env Override |
|---|---|---|---|
| `fullscreen` | `false` | Start in fullscreen (toggle in-game with `Cmd+F` / `Option+Enter`; remembered on exit) | `PON_FULLSCREEN` |
| `window_width`, `window_height` | `1280`, `960` | Window size in points (automatically shrinks to fit smaller laptop screens; remembered on exit) | — |
| `render_scale` | `2` | Internal rendering resolution multiplier (`1` = native 640×480, `2` = 1280×960, up to `4`) | `PON_RENDER_SCALE` |
| `widescreen` | `false` | Enable the game's 16:9 widescreen mode | `PON_WIDESCREEN=1` |
| `language` | `en` | Game text & speech language: `en`, `de`, `fr`, `es`, or `it` | `PON_LANGUAGE` |
| `audio_volume` | `1.0` | Master volume (`0.0` = mute, `1.0` = normal, up to `4.0`) | `PON_AUDIO_VOLUME` |
| `disc_image` | *(platform default)* | Path to your `.iso` (`~/` is expanded) | `PON_ISO` (or `--iso PATH`) |
| `mouse_look` | `false` | Use mouse movement to control the camera (right stick); pointer is captured while focused | `PON_MOUSE_LOOK=1` |
| `mouse_sensitivity` | `1.0` | Camera speed multiplier when `mouse_look = true` (`0.1`–`10.0`) | — |

The viewport automatically preserves aspect ratio (4:3 or 16:9) with letterboxing/pillarboxing, and hides the cursor in fullscreen.

---

## Controls

### Gamepad (Recommended)

Any controller supported by **SDL3's Gamepad API** (Xbox Series X/S, Xbox One, DualSense, DualShock 4, etc.) works out of the box, including **rumble/haptics** and hot-plugging.

| Modern Controller | Original Xbox Mapping |
|---|---|
| `A` / `B` / `X` / `Y` (or PlayStation equivalents) | `A` / `B` / `X` / `Y` |
| `LB` / `RB` | `White` / `Black` |
| `LT` / `RT` | Left / Right Trigger (analog) |
| Left / Right Stick (+ clicks) | Left / Right Stick (+ clicks) |
| D-Pad | D-Pad |
| Menu / View | `START` / `BACK` |

### Keyboard & Optional Mouse Look

Port 0 merges keyboard input with the first connected gamepad so you can seamlessly switch between them.

| Keyboard | Xbox Controller |
|---|---|
| `W` `A` `S` `D` | Left stick (move) |
| `I` `J` `K` `L` | Right stick (camera) |
| Arrow keys | D-Pad |
| `Space` / `Enter` | `A` |
| `Backspace` | `B` |
| `E` / `R` | `X` / `Y` |
| `F` / `C` | `Black` / `White` |
| `Left Ctrl` / `Left Shift` | Left / Right trigger |
| `Q` / `V` | Left / Right stick click |
| `Esc` | `START` (pause / confirm) |
| `Tab` | `BACK` |
| `Cmd+F` or `Option+Enter` / `Alt+Enter` | Toggle fullscreen |
| `Cmd+Q` / Window close | Quit (saves settings cleanly) |

When **`mouse_look = true`** (or `PON_MOUSE_LOOK=1`): moving the mouse controls the right stick (camera), **Left Click** = `X` (attack), **Right Click** = `Y`, and **Middle Click** = Right stick click.

---

## How It Works

```mermaid
flowchart LR
    SRC["Reconstructed C++<br/>(src/)"] --> CLANG["Clang, 32-bit<br/>MSVC front end"]
    CLANG --> PASS["LLVM pass<br/>(PonPort.cpp)"]
    PASS --> WASM["wasm32<br/>module"]
    WASM --> W2C["Portable C<br/>(wasm2c)"]
    W2C --> APP["Native game<br/>arm64 / x86_64"]
    HOST["Host layer<br/>(port/host/)<br/>SDL3 + OpenGL 4.1"] --> APP
    ISO["Your .iso"] -. "read at runtime" .-> APP
```

The project combines three layers:

1. **Binary Analysis (`tools/xbe2pe.py`, `tools/rtti.py`, REA/Ghidra).**
   `default.xbe` is wrapped in a low-alignment PE32 (`extracted/pe/default.pe.exe`, `file offset = VA - 0xF000`) where the XBE header and all 14 sections sit at their exact original Xbox virtual addresses with identical bytes, and all 117 `xboxkrnl.exe` thunks are mapped to real names. Symbols are recovered from XDK signatures (`XbSymbolDatabase`), MSVC RTTI (`rtti.py`), and evidence-backed manual naming (`config/names.manual.tsv`).
2. **Behaviourally Validated C++ Reconstruction (`src/`, `tools/validate.py`).**
   Every reconstructed source file compiles with `clang++` targeting `i386-pc-windows-msvc` (matching MSVC 7.1's ABI, vtables, and struct layouts). `tools/validate.py` executes each reconstructed function side-by-side against the original Xbox machine code inside Unicorn (`tools/emu/`), with deterministic memory seeds and stubbed callees, verifying identical return values, memory writes, callee calls, arguments, and stack cleanup across every function.
3. **Portable 32-bit Native Core via `wasm2c` (`tools/build_port.py`, `port/`).**
   Because the original Xbox engine relies heavily on 32-bit pointers, raw field offsets, and original binary data tables loaded from `default.xbe`, compiling directly to 64-bit native code would break thousands of layout assumptions. Instead:
   - The reconstruction is compiled through clang's `i386-pc-windows-msvc` front end to LLVM IR (preserving exact MSVC ABI and vtables).
   - A custom LLVM pass (`tools/port/PonPort.cpp`) binds globals and functions to their original Xbox addresses, adapts mismatched call signatures, and inserts cooperative guest-thread preemption checks at loop back-edges.
   - The IR compiles to a 32-bit WebAssembly module (`wasm32`) whose function table places every function at its original Xbox virtual address, so original vtables and callbacks work unmodified.
   - `wasm2c` translates the module to portable C, which is compiled natively (`arm64` / `x86_64`) and linked with the native host platform layer (`port/host/`, C + SDL3 + OpenGL 4.1).
   - At runtime, the host allocates a single 4 GB guest address space, loads `default.xbe`'s data sections from your `.iso`, runs the original C++ static initializers, and enters `main()`.

---

## Roadmap & Future Work

Work already exists for cross-platform support (Linux and Windows already cross-compile and boot in VM/Wine), and the portable `wasm2c` + SDL3 architecture opens up several clear next steps:

### Platforms & Build System
- [ ] **Real-hardware Linux & Windows testing** — Verify OpenGL drivers (NVIDIA, AMD, Intel, Mesa), real gamepads, audio backends (PipeWire/PulseAudio/WASAPI), and crash reporting on physical Linux and Windows PCs.
- [ ] **Self-hosted builds on Linux & Windows** — Allow running the full `build_port.py` pipeline natively on Linux and Windows hosts without needing a Mac to generate the C game core.
- [ ] **Linux & Windows desktop polish** — Native Wayland support (currently X11/XWayland), display-synced VBlank on Linux/Windows (currently a 60 Hz timer), Windows HiDPI scaling, Unicode file paths on Windows, embedded Windows `.exe` icon/metadata, and release packaging (AppImage/Flatpak, Windows archive).
- [ ] **Intel macOS (`x86_64`)** — Auto-detect Homebrew prefix (`/opt/homebrew` vs `/usr/local`) and validate on Intel Macs.
- [ ] **Handhelds & additional targets** — Steam Deck / Linux handheld tuning (the glibc 2.31 target already matches SteamOS); exploring Android, iOS, or browser/WebGPU builds leveraging the existing `wasm32` core.

### Graphics, Audio & Gameplay Enhancements
- [ ] **Modern graphics backends (Metal / Vulkan / DX12)** — Replace OpenGL 4.1 (deprecated on macOS) for better long-term OS support, faster shader compilation, static vertex buffer caching, and stencil-as-color support.
- [ ] **60 FPS & framerate options** — Investigate unlocking or smoothing the game's native 30 fps simulation/render pacing.
- [ ] **Higher-fidelity audio** — Deeper I3DL2 / DSP effects fidelity, optional HRTF, and testing live audio-device switching and OS sleep/wake recovery.
- [ ] **Input & PC-style controls** — Remappable keyboard/mouse bindings and refined mouse camera feel.
- [ ] **Visual parity checks** — Side-by-side xemu comparisons for subtle scene details (e.g. `B9_Movie_Theatre` projector, `B12_Television_Superstore` intro lighting, shadow buffers at high `render_scale`).

### Broader Game Compatibility
- [ ] **Other regional releases (US / NTSC-U, etc.)** — Support additional `default.xbe` builds beyond the European PAL release.
- [ ] **Quality-of-life & modding hooks** — Optional in-game toggles (level select unlock, debug overlays), custom texture replacement, and save utilities.

---

## For Contributors: Reconstruction & Validation

If you want to inspect functions, modify reconstructed C++ in `src/`, validate changes against the original binary, or run automated port tests:

```sh
PY=~/venvs/pon/bin/python

# Inspect a function (metadata, Ghidra pseudocode, annotated disassembly)
$PY -I tools/fn.py 0x00046AC8

# Compile src/ (i386 MSVC COFF objects) and differentially validate a function
$PY -I tools/validate.py -v 0x00046AC8

# Run the validation harness self-tests (ensures deliberately broken code fails)
$PY -m pytest tests/harness -q

# Rebuild only the host layer after editing port/host/
$PY -I tools/build_port.py --from host

# Run automated scripted regression checks on the Mac port
$PY -I tools/port_regress.py
```

For full binary analysis reproduction (Ghidra 12.1.4 + REA 6.4.0 + `ghidra-xbe`), see [`docs/SETUP.md`](docs/SETUP.md) and [`docs/RECONSTRUCTION.md`](docs/RECONSTRUCTION.md).

---

## Repository Layout & Documentation

### Key Directories

| Path | Contents |
|---|---|
| `src/` | Reconstructed C++ source: Shiny's engine/game code (`Matrix/`, `SG/`, `SU/`, `NoisePilot3/`, `AnimEd/`, …) and Havok physics (`havok/`) |
| `include/` | Shared headers: `pon/` (annotations, CRT types), `xbox/` (kernel, XAPI) |
| `port/host/` | Native platform layer (SDL3 + OpenGL 4.1): runtime, threads, memory, XDVDFS ISO reader, files/saves, `d3d/` + NV2A shader translators, `dsound/` mixer, `movie/` player, `input/`, `os/` |
| `port/libc/` | Freestanding C runtime & zlib 1.1.4 compiled into the 32-bit core (+ unit tests) |
| `port/third_party/` | Third-party code with original licences (`port/third_party/README.md`) |
| `tools/` | Build pipeline (`build.py`, `build_port.py`, `build_port_cross.py`, `port/PonPort.cpp`), ISO/XBE/PE utilities (`xdvdfs.py`, `xbe.py`, `xbe2pe.py`), differential validator (`validate.py`, `emu/`), xemu helpers, and automated port test scripts (`port_run.py`, `port_level.py`, `port_regress.py`, `port_soak.py`, `port_replay.py`) |
| `config/` | Symbol tables, manual names (`names.manual.tsv`), generated names/seeds, kernel exports, calling convention overrides |
| `analysis/` | Disc file tree, PE wrapper manifest, RTTI recovery, function database, platform surface analysis |
| `tests/harness/` | Mutation tests proving the differential validation harness catches bad reconstructions |
| `docs/` | Detailed technical docs and per-module findings (`docs/media/`: README images) |

### Documentation Index

| Document | Topic |
|---|---|
| [`docs/PORTING.md`](docs/PORTING.md) | Port architecture, decisions, guest memory map, threading/preemption, cross-compilation details |
| [`docs/RECONSTRUCTION.md`](docs/RECONSTRUCTION.md) | Reconstruction methodology, `PON_*` annotations, differential validation harness |
| [`docs/PROGRESS.md`](docs/PROGRESS.md) | Generated per-function validation status (8,491 / 8,491 Shiny functions) |
| [`docs/BOOT_TEST.md`](docs/BOOT_TEST.md) | Linking reconstructed objects back into the original XBE & running in xemu |
| [`docs/SETUP.md`](docs/SETUP.md) | Reverse-engineering toolchain setup (Ghidra, REA, `ghidra-xbe`) |
| [`docs/FINDINGS.md`](docs/FINDINGS.md) & [`docs/findings/`](docs/findings/) | Technical reverse-engineering notes, renderer/audio/platform/soak/level-testing reports |

---

## Credits & Third-Party Code

- **Tooling:** [REA](https://github.com/morluto/rea), [Ghidra](https://github.com/NationalSecurityAgency/ghidra), [LLVM / Clang / LLD](https://llvm.org), [wabt (`wasm2c`)](https://github.com/WebAssembly/wabt), [Zig](https://ziglang.org), [SDL3](https://github.com/libsdl-org/SDL), [Unicorn](https://www.unicorn-engine.org), and [Capstone](https://www.capstone-engine.org).
- **Third-party code in `port/`:** Xbox texture swizzling/format helpers adapted from [Chupathingy](https://github.com/ChupathingyCE/chupathingyce) (`GPL-3.0`), NV2A vertex/pixel shader translation logic adapted from [xemu](https://github.com/xemu-project/xemu) (`port/host/d3d/shaders/vsh.c` and `psh.c`, `GPL-2.0-or-later`), [`pl_mpeg`](https://github.com/phoboslab/pl_mpeg) (`MIT`), [`stb_dxt`](https://github.com/nothings/stb) (`MIT` / public domain), [`zlib` 1.1.4](https://zlib.net) (`zlib`), Khronos OpenGL headers (`MIT`), and Xbox ADPCM layout details from [OpenCE](https://github.com/OpenCommunityEdition/OpenCE) (`CC0-1.0`). Full versions, commits, and licences are listed in [`port/third_party/README.md`](port/third_party/README.md).

---

## License & Legal Disclaimer

### Open-Source License (Port, Tooling & Documentation)

All original port, platform-layer, build/validation tooling, test, and documentation files in this repository (`port/`, `tools/`, `tests/`, `docs/`) are licensed under the **GNU General Public License v3.0 (GPL-3.0)** — see [`LICENSE`](LICENSE). Third-party components retain their respective original licences and copyright notices (see [`port/third_party/README.md`](port/third_party/README.md)).

### Original Game Rights, Non-Commercial Use & Takedown Contact

- **All rights belong to the original owners:** *The Matrix*, *The Matrix: Path of Neo*, and all related characters, trademarks, copyrights, and third-party middleware (including Havok) are the sole property of their respective original owners (Warner Bros. Entertainment Inc., Shiny Entertainment, Atari, Havok, and affiliated rights holders).
- **No credit and no profit:** This project is an independent, **100% non-commercial** software preservation and reverse-engineering research effort. The maintainer receives **no money, sponsorships, donations, or compensation of any kind** and takes **no credit** for the original game, its design, artwork, audio, story, or intellectual property.
- **No ownership claimed on reconstructed code & zero assets included:** No copyright or open-source license is claimed over reconstructed original game/middleware code in `src/`. No copyrighted game binaries, `.iso` images, textures, audio, videos, shaders, Xbox BIOS/keys, or Microsoft XDK files are included or distributed here (the screenshots and video banner in `docs/media/` only illustrate the port running) — users must provide their own legally owned disc image.
- **Takedown & policy compliance:** If you are a rights holder or representative and believe anything in this repository infringes your rights or violates any policy or rule unintentionally, **please contact the repository maintainer at any time** (via a GitHub issue or direct GitHub contact), and this repository or any affected content will be taken down promptly and without hesitation.
