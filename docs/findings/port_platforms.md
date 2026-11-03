# The port on Linux and Windows (Phase 5, 2026-11-03)

How to build and test: docs/PORTING.md, "Building for Linux and Windows". These are
the notes behind it.

## What was run

| Target | Built | Run | Result |
|---|---|---|---|
| macOS arm64 | `tools/build_port.py` (unchanged) | `tools/port_run.py` + `to_menu.txt` | main menu, as before the changes (regression check of the shared files) |
| linux-arm64 | `tools/build_port_cross.py` (36 MB, glibc symbols up to 2.29) | Lima VM, Ubuntu 24.04, Xvfb + Mesa llvmpipe 25.2 (GL 4.5 core), SDL dummy audio | `to_menu.txt`: intro movies, autosave notice, main menu (screenshots identical in content to the Mac's). `to_gameplay.txt` with the owner's saves, `PON_RENDER_SCALE=1` and longer menu waits: LOAD GAME, `B1_Lobby_Dream` at 46 s, the intro, player control at 268 s, then 4 s of stick forward: Neo walks toward the elevators. With the Mac's waits the slower menus took other choices ("overwrite this save file?"), a timing matter of the script |
| linux-x64 | same (36 MB) | same VM through Rosetta for Linux (amd64 Mesa) | `to_menu.txt`: main menu (7 s longer start: Rosetta translates the binary once) |
| windows-x64 | same (12 MB exe + 41 MB PDB; imports only system DLLs and the UCRT API sets) | Wine 11.21 (Gcenx's macOS build) on the Mac: x86_64 through Rosetta 2, GL "4.1 Metal" through Wine's macOS driver, WASAPI | `to_menu.txt`: main menu (33 s). `to_gameplay.txt` unchanged, with the owner's saves (LOAD GAME, save files under `U:\` through the Windows file layer): player control at 170 s (as on the Mac), then 3 s of stick forward: Neo walks into the elevator cutscene |

The VM (2.7 GB plus a 2.5 GB image cache) and the unpacked Wine with its prefix (1.2 GB)
were deleted after the tests; tools/port_linux_vm.yaml and tools/port_wine_run.sh say how
to recreate them. Screenshots and logs: `~/tools/pon-port/cross/vm-share/runs/`.

The loading-screen thread takes the GL context over and gives it back in every run
(`d3d: GL context moved to another thread`), i.e. the context hand-over below works on
GLX/Mesa and on Wine's WGL. One Wine run hung in `SDL_GL_CreateContext` (0% CPU, before
the first frame) right after a previous Wine session ended; the same run repeated
worked: probably Wine's macOS driver while the old wineserver shut down.

## Toolchain decisions

- **zig cc** (zig 0.17.0, a 50 MB download, 420 MB unpacked, outside iCloud) as the
  cross compiler for all three targets: one clang with glibc stubs for any version
  (`-target aarch64-linux-gnu.2.31`), mingw-w64 with winpthreads and the UCRT, and
  lld. No sysroot for libc. Its cache (`zig-cache`, ~350 MB) holds the libc builds.
- **Windows ABI: mingw-w64 (GNU), not MSVC.** The host is POSIX C (pthreads, dirent,
  unistd, `open`/`pread`); mingw-w64 provides nearly all of it (winpthreads statically
  linked), cross-compiles from the Mac without the Windows SDK/CRT download and licence
  (`xwin`, ~1 GB+), and the game core is plain C, so no C++ ABI matters. SDL3 is built
  with the same compiler. The exe needs nothing but Windows 10/11 (UCRT built in).
- **glibc 2.31** as the floor (Ubuntu 20.04, Debian 11, Steam Deck); the binaries use
  symbols up to 2.29.
- **SDL3 3.4.14** (the Mac's Homebrew version) from source, static, per target. On
  Linux, SDL3's back ends are loaded at run time (X11, ALSA, PulseAudio, PipeWire, udev,
  D-Bus, libGL), so the build only needs their headers and library names: 39 Ubuntu
  24.04 packages (16 MB unpacked, `sysroot/linux-*`), checked against the archive's
  SHA-256 sums. **GL/glx.h is required**: without `libgl-dev`/`libglx-dev` SDL3
  configures without desktop OpenGL ("SDL not configured with OpenGL/GLX support").
- Wayland is off (it needs `wayland-scanner` on the build machine); SDL3 uses X11, which
  Wayland desktops provide through XWayland. KMSDRM is off.

## Platform differences in the host (port/host/os/)

| Topic | macOS | Linux | Windows |
|---|---|---|---|
| OpenGL | OpenGL.framework, linked | Khronos `glcorearb.h`; all 479 GL 1.0-4.1 functions as pointers `pon_glXxx` (`os/gl_funcs.h`, generated from the header), loaded with `SDL_GL_GetProcAddress` | same |
| GL context and threads | CGL: current on several threads; d3d_device.c moves it | one thread at a time (GLX): the context follows the guest lock | same (WGL) |
| Present | `CGLFlushDrawable` | `SDL_GL_SwapWindow` | same |
| Vertical blank | CoreVideo display link | 60 Hz timer | 60 Hz timer |
| Data folder | `~/Library/Application Support/PathOfNeo` | `$XDG_DATA_HOME/PathOfNeo` (`~/.local/share/PathOfNeo`) | `%APPDATA%\PathOfNeo` |
| Default disc image | `~/tools/pon-xbox/pon.iso` | `pon.iso` in the data folder | same |
| SHA-256 of default.xbe | CommonCrypto | `os/sha256.c` (checked against CommonCrypto, 0 of 400 lengths differ) | same |
| Backtraces | execinfo | execinfo (addresses; `addr2line -e PathOfNeo`) | `RtlCaptureStackBackTrace` + DbgHelp names from the PDB |
| POSIX gaps | - | `PTHREAD_RECURSIVE_MUTEX_INITIALIZER` (`os/linux/compat.h`) | `os/win32/compat.h` (force-included) and shim headers |
| `struct stat` times | `st_*timespec` | `st_*tim` (no birth time: ctime) | seconds |

Files changed outside port/host/os (each a small `#ifdef` or call):
`d3d/d3d_device.c` (CGL, CoreVideo, QoS under `__APPLE__`; `pon_gl_enter/leave` in
`d3d_enter/leave`; `SDL_GL_SwapWindow`), `d3d/d3d_internal.h` and
`d3d/shaders/shaders_gl.c` (`#include "os/gl.h"`), `main.c` (data folder, disc image,
`pon_gl_load`), `threads.c` (`pon_gl_on_block` where the guest lock is given up),
`xbe.c` (SHA-256), `files/files.h` + `xfile.c` + `savegame.c` (`PON_ST_*` time macros).

### The GL context follows the guest lock

GLX, EGL and WGL refuse to make a context current on a thread while it is current on
another, and the game draws from two guest threads (the main loop and the loading
screen, `SG_LoadingScreenThreadProc`); CGL allows it, which is what d3d_device.c relies
on. On Linux and Windows (`os/gl.c`):
- only a thread that holds the guest lock runs guest code, so only it can call D3D;
- a thread that gives the guest lock up (`pon_block_begin`, the last
  `pon_unlock_guest`, e.g. at thread exit) releases the context, unless it is inside a
  renderer section (`d3d_enter`..`d3d_leave`: only Swap blocks there, around the vsync
  wait), then at the section's end;
- `d3d_enter` makes the context current if this thread does not have it.
The cost is one release and one make-current per blocking call of the drawing thread
(a few per frame). If a driver still reports the context as busy, `pon_gl_enter`
retries for 200 ms and logs `gl: the context cannot be made current`.

### Windows details (os/win32/compat.h, os/os.c)

- `wasm-rt.h` includes `<windows.h>` on Windows, so every host file sees it:
  `WIN32_LEAN_AND_MEAN` (otherwise `winioctl.h`'s `BIN_COUNT` typedef collides with
  dsound's enum) and `-Wno-macro-redefined` (host files mirror Xbox values for
  `ERROR_SUCCESS`, `WAIT_OBJECT_0`, `MEM_COMMIT`, `S_OK`: the same numbers).
- Every CRT file is binary (`_set_fmode(_O_BINARY)` in a constructor), as on POSIX.
- `pread`/`pwrite` through `ReadFile`/`WriteFile` with an OVERLAPPED offset;
  `-D_FILE_OFFSET_BITS=64` (iso.c casts offsets to `off_t`; the image is 5.7 GB).
- `rename` replaces the target (`MoveFileExA`): settings.c saves through a temporary
  file, which the CRT's `rename` would refuse once settings.ini exists.
- `mkdir(path, mode)`, `lstat`, `O_CLOEXEC`, `setenv`, `EDQUOT`, `statvfs`
  (`GetDiskFreeSpaceExA`), `dlopen`/`dlsym` (`LoadLibrary`), `backtrace`.
- wasm2c's runtime on Windows counts call depth by default (500 calls, then a trap):
  `-DWASM_RT_NONCONFORMING_UNCHECKED_STACK_EXHAUSTION=1` instead (a stack overflow is
  then an ordinary crash). Its vectored exception handler turns *every* access
  violation in the process into a wasm trap (also first-chance ones a driver handles
  itself): built out (`-DWASM_RT_SKIP_SIGNAL_RECOVERY=1`); os.c's handler traps only
  faults inside the guest memory reservation (8 GB from `pon_mem`).
- GUI subsystem (no console window; `pon.log` in the data folder), 16 MB main-thread
  stack (wasm2c code recurses on the host stack; other guest threads get 16 MB too).
- The guest memory (4 GB) is committed with `VirtualAlloc(MEM_COMMIT)` by wasm2c's
  runtime: it counts against the commit limit (RAM + page file) though pages are only
  touched on use. Linux counts the same 4 GB against RAM + swap (`mprotect`); a machine
  or VM needs more than 4 GB of RAM + swap.

## Not done / open

- **No real Windows or Linux machine yet.** Wine runs the Windows code paths (UCRT,
  winpthreads, os.c's pread/pwrite/rename/statvfs, WGL hand-over) but not Windows'
  own GL drivers; the guest-fault handler (os.c) and backtraces were not exercised
  (no trap happened). Non-ASCII paths on Windows go through the ANSI code page.
- Wayland native, a display-synchronised vertical blank on Linux/Windows (the 60 Hz
  timer drifts against the display, as the Mac's timer fallback does), controllers and
  real audio devices on Linux (the VM has neither; SDL's dummy audio was used), HiDPI on
  Windows, an icon resource and version info in the exe, packaging (AppImage, zip).
- The intro movie order differed once in the VM (Atari first, THX logo not played)
  without input; the Mac played the THX logo first. Not investigated (timing of the
  first movie request vs loading on a slow software renderer?).
- linux-x64 under Rosetta and llvmpipe is slow (frames take far longer than on hardware):
  the VM proves function, not speed.
