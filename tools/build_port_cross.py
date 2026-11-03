#!/usr/bin/env python3
"""Builds the port for Linux and Windows from a finished port build (docs/PORTING.md,
"Building for Linux and Windows").

  build_port_cross.py --target linux-x64|linux-arm64|windows-x64 [--build DIR] [--jobs N]
  build_port_cross.py --target all

The game core is the C that tools/build_port.py generates from the reconstruction and
the owner's XBE ($PON_PORT_BUILD or --build: c/*.c, c/game.h, names.tsv). This script
compiles it with the host layer (port/host, port/third_party) for another platform,
using zig cc (clang with glibc and mingw-w64 for every target) and SDL3 built from
source for that target. Downloads and builds live in $PON_CROSS (default
~/tools/pon-port/cross, outside iCloud):

  zig/                 zig, the C cross compiler (fetched once, checksummed)
  bin/                 compiler wrappers for CMake (zcc-<triple>, zcxx-<triple>, zar, zranlib)
  dl/                  downloads: zig, SDL3, Ubuntu packages
  src/SDL3-<version>/  SDL3's source
  sysroot/linux-*/     headers and library names SDL3 needs to support X11, ALSA,
                       PulseAudio, PipeWire, udev and D-Bus on Linux (Ubuntu 24.04
                       packages; none is linked: SDL3 loads them at run time)
  sdl/<target>/        SDL3 for the target (a static library)
  out/<target>/        PathOfNeo (Linux) or PathOfNeo.exe + PathOfNeo.pdb (Windows),
                       names.tsv; obj/ (incremental)

Targets:
  linux-x64, linux-arm64  glibc 2.31 or newer (Ubuntu 20.04, Debian 11, ...); X11 (also
                          XWayland), OpenGL 4.1 through GLX; ALSA/PulseAudio/PipeWire
  windows-x64             mingw-w64 with the UCRT (Windows 10/11): the GNU ABI, because
                          the host is POSIX C (winpthreads, dirent, unistd) and needs no
                          Windows SDK; the gaps are filled by port/host/os/win32/

Needs on the build machine: cmake, ninja, pkg-config, xz, zstd (Homebrew on the Mac).
"""
import argparse
import concurrent.futures
import glob
import hashlib
import io
import json
import os
import platform
import re
import shutil
import subprocess
import sys
import tarfile
import urllib.request

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import build_port  # noqa: E402  (generate_stubs, WABT_RT)

CROSS = os.path.expanduser(os.environ.get("PON_CROSS", "~/tools/pon-port/cross"))
BUILD = os.path.expanduser(os.environ.get("PON_PORT_BUILD", "~/tools/pon-port/build"))
WABT_RT = build_port.WABT_RT                                   # wasm-rt-impl.c & co.
WABT_INCLUDE = os.environ.get("PON_WABT_INCLUDE", os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(WABT_RT))), "include"))

ZIG_VERSION = "0.17.0"
ZIG_SHA256 = {"aarch64-macos": "b607e9b9234790a008116ae5bdb71c6243b84b9fb42a53a9e70fde41c06c536a"}
SDL_VERSION = "3.4.14"
SDL_SHA256 = "30d4aa2b3037718142b32dffd4e72f917ebb6cc5227150e7bb9c45efb2153aeb"
GLIBC = "2.31"

TARGETS = {
    "linux-x64": {"zig": f"x86_64-linux-gnu.{GLIBC}", "cpu": "x86_64", "deb": "amd64", "multiarch": "x86_64-linux-gnu",
                  "mirror": "https://archive.ubuntu.com/ubuntu", "exe": "PathOfNeo"},
    "linux-arm64": {"zig": f"aarch64-linux-gnu.{GLIBC}", "cpu": "aarch64", "deb": "arm64",
                    "multiarch": "aarch64-linux-gnu", "mirror": "https://ports.ubuntu.com/ubuntu-ports", "exe": "PathOfNeo"},
    "windows-x64": {"zig": "x86_64-windows-gnu", "cpu": "AMD64", "exe": "PathOfNeo.exe"},
}

# Ubuntu 24.04 packages for SDL3's Linux back ends: the -dev packages for headers and
# pkg-config files (GL/glx.h: SDL3 builds its GLX support only with it), the runtime
# packages for the library names (sonames) SDL3 loads.
DEBS = ("libgl-dev libglx-dev libegl-dev libx11-dev x11proto-dev libxext-dev libxrandr-dev libxrender-dev libxcursor-dev libxi-dev libxfixes-dev "
        "libxss-dev libxtst-dev libxcb1-dev libxau-dev libxdmcp-dev libasound2-dev libpulse-dev libpipewire-0.3-dev "
        "libspa-0.2-dev libudev-dev libdbus-1-dev "
        "libx11-6 libxext6 libxrandr2 libxrender1 libxcursor1 libxi6 libxfixes3 libxss1 libxtst6 libxcb1 libxau6 "
        "libxdmcp6 libasound2t64 libpulse0 libpipewire-0.3-0t64 libudev1 libdbus-1-3").split()

SDL_OPTIONS = ["-DCMAKE_BUILD_TYPE=Release", "-DSDL_SHARED=OFF", "-DSDL_STATIC=ON", "-DSDL_TESTS=OFF",
               "-DSDL_TEST_LIBRARY=OFF", "-DSDL_EXAMPLES=OFF"]
SDL_OPTIONS_LINUX = ["-DSDL_WAYLAND=OFF", "-DSDL_KMSDRM=OFF"]   # Wayland needs wayland-scanner on the build machine


def log(msg):
    print(msg, flush=True)


def run(cmd, **kw):
    res = subprocess.run(cmd, capture_output=True, text=True, **kw)
    if res.returncode:
        sys.stderr.write(" ".join(cmd) + "\n" + res.stdout[-4000:] + res.stderr[-8000:])
        raise SystemExit(f"failed: {os.path.basename(cmd[0])}")
    return res


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for b in iter(lambda: f.read(1 << 20), b""):
            h.update(b)
    return h.hexdigest()


def download(url, path, sha=None):
    if not os.path.exists(path) or (sha and sha256_file(path) != sha):
        os.makedirs(os.path.dirname(path), exist_ok=True)
        log(f"download {url}")
        urllib.request.urlretrieve(url, path + ".part")
        os.replace(path + ".part", path)
    if sha and sha256_file(path) != sha:
        raise SystemExit(f"{path}: SHA-256 mismatch")
    return path


# ---- toolchain ------------------------------------------------------------------------
def ensure_zig():
    zig = os.path.join(CROSS, "zig", "zig")
    if os.path.exists(zig):
        return zig
    cpu = {"arm64": "aarch64", "aarch64": "aarch64", "x86_64": "x86_64", "AMD64": "x86_64"}[platform.machine()]
    system = {"Darwin": "macos", "Linux": "linux"}[platform.system()]
    host = f"{cpu}-{system}"
    sha = ZIG_SHA256.get(host)
    if not sha:
        index = json.load(urllib.request.urlopen("https://ziglang.org/download/index.json"))
        sha = index[ZIG_VERSION][host]["shasum"]
    name = f"zig-{host}-{ZIG_VERSION}"
    tar = download(f"https://ziglang.org/download/{ZIG_VERSION}/{name}.tar.xz", os.path.join(CROSS, "dl", name + ".tar.xz"), sha)
    run(["tar", "xf", tar, "-C", CROSS])
    os.rename(os.path.join(CROSS, name), os.path.join(CROSS, "zig"))
    return zig


def wrappers(t):
    """Single-file compilers for CMake: bin/zcc-<triple>, zcxx-<triple>, zar, zranlib."""
    d = os.path.join(CROSS, "bin")
    os.makedirs(d, exist_ok=True)
    cache = os.path.join(CROSS, "zig-cache")
    zig = os.path.join(CROSS, "zig", "zig")
    out = {}
    for name, args in ((f"zcc-{t['zig']}", f"cc -target {t['zig']}"), (f"zcxx-{t['zig']}", f"c++ -target {t['zig']}"),
                       ("zar", "ar"), ("zranlib", "ranlib")):
        path = os.path.join(d, name)
        text = (f'#!/bin/sh\nexport ZIG_GLOBAL_CACHE_DIR="{cache}" ZIG_LOCAL_CACHE_DIR="{cache}"\n'
                f'exec "{zig}" {args} "$@"\n')
        if not os.path.exists(path) or open(path).read() != text:
            open(path, "w").write(text)
            os.chmod(path, 0o755)
        out[name.split("-")[0]] = path
    return out


def ensure_sysroot(target, t):
    """Headers, pkg-config files and library names from Ubuntu 24.04 packages."""
    root = os.path.join(CROSS, "sysroot", target)
    stamp = os.path.join(root, ".packages")
    if os.path.exists(stamp) and open(stamp).read() == " ".join(DEBS):
        return root
    dl = os.path.join(CROSS, "dl", "debs")
    pkgs = {}
    for comp in ("universe", "main"):   # (main last: it wins)
        idx = download(f"{t['mirror']}/dists/noble/{comp}/binary-{t['deb']}/Packages.xz",
                       os.path.join(dl, f"Packages-noble-{comp}-{t['deb']}.xz"))
        text = run(["xz", "-dc", idx]).stdout
        for stanza in text.split("\n\n"):
            f = dict(re.findall(r"^([\w-]+): (.*)$", stanza, re.M))
            if "Package" in f:
                pkgs[f["Package"]] = f
    shutil.rmtree(root, ignore_errors=True)
    for name in DEBS:
        f = pkgs[name]
        deb = download(f"{t['mirror']}/{f['Filename']}", os.path.join(dl, os.path.basename(f["Filename"])), f["SHA256"])
        data = open(deb, "rb").read()
        i = 8   # ar archive: "!<arch>\n", then 60-byte member headers
        while i < len(data):
            member, size = data[i:i + 16].decode().strip().rstrip("/"), int(data[i + 48:i + 58])
            body = data[i + 60:i + 60 + size]
            i += 60 + size + (size & 1)
            if not member.startswith("data.tar"):
                continue
            tool = {".zst": ["zstd", "-dc"], ".xz": ["xz", "-dc"], ".gz": ["gzip", "-dc"]}.get(os.path.splitext(member)[1])
            if tool:
                body = subprocess.run(tool, input=body, capture_output=True, check=True).stdout
            with tarfile.open(fileobj=io.BytesIO(body)) as tf:
                keep = [m for m in tf.getmembers()
                        if m.name.startswith(("./usr/include", "./usr/lib/", "./usr/share/pkgconfig", "./lib/"))
                        and not m.name.startswith("./usr/lib/python")]
                tf.extractall(root, members=keep, filter="data")
    open(stamp, "w").write(" ".join(DEBS))
    log(f"sysroot: {root} ({len(DEBS)} Ubuntu 24.04 packages)")
    return root


def ensure_sdl(target, t, tools, sysroot, jobs):
    prefix = os.path.join(CROSS, "sdl", target)
    lib = os.path.join(prefix, "lib", "libSDL3.a")
    opts = SDL_OPTIONS + (SDL_OPTIONS_LINUX if sysroot else [])
    key = f"{SDL_VERSION} {t['zig']} {' '.join(opts)}" + (f" sysroot: {' '.join(DEBS)}" if sysroot else "")
    stamp = os.path.join(prefix, ".stamp")
    if os.path.exists(lib) and os.path.exists(stamp) and open(stamp).read() == key:
        return prefix
    tar = download(f"https://github.com/libsdl-org/SDL/releases/download/release-{SDL_VERSION}/SDL3-{SDL_VERSION}.tar.gz",
                   os.path.join(CROSS, "dl", f"SDL3-{SDL_VERSION}.tar.gz"), SDL_SHA256)
    src = os.path.join(CROSS, "src", f"SDL3-{SDL_VERSION}")
    if not os.path.isdir(src):
        os.makedirs(os.path.dirname(src), exist_ok=True)
        run(["tar", "xzf", tar, "-C", os.path.dirname(src)])
    tc = [f"set(CMAKE_SYSTEM_NAME {'Windows' if not sysroot else 'Linux'})",
          f"set(CMAKE_SYSTEM_PROCESSOR {t['cpu']})",
          f"set(CMAKE_C_COMPILER {tools['zcc']})", f"set(CMAKE_CXX_COMPILER {tools['zcxx']})",
          f"set(CMAKE_AR {tools['zar']})", f"set(CMAKE_RANLIB {tools['zranlib']})",
          "set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)", "set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)",
          "set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)", "set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)"]
    env = dict(os.environ)
    if sysroot:
        tc += [f"set(CMAKE_FIND_ROOT_PATH {sysroot})", f"set(CMAKE_LIBRARY_ARCHITECTURE {t['multiarch']})",
               f'set(CMAKE_C_FLAGS_INIT "-isystem {sysroot}/usr/include")']
        env["PKG_CONFIG_LIBDIR"] = f"{sysroot}/usr/lib/{t['multiarch']}/pkgconfig:{sysroot}/usr/share/pkgconfig"
        env["PKG_CONFIG_SYSROOT_DIR"] = sysroot
    else:
        windres = shutil.which("llvm-windres") or os.path.join(build_port.LLVM, "llvm-windres")
        tc += [f"set(CMAKE_RC_COMPILER {windres})",
               f'set(CMAKE_RC_FLAGS "--target=x86_64-w64-mingw32 '
               f'--preprocessor-arg=-I{CROSS}/zig/lib/libc/include/any-windows-any")']
    bdir = os.path.join(CROSS, "sdl", f"build-{target}")
    shutil.rmtree(bdir, ignore_errors=True)
    os.makedirs(bdir)
    toolchain = os.path.join(bdir, "toolchain.cmake")
    open(toolchain, "w").write("\n".join(tc) + "\n")
    log(f"SDL3 {SDL_VERSION} for {target}: configuring (a few minutes: every check runs zig cc)")
    run(["cmake", "-S", src, "-B", bdir, "-G", "Ninja", f"-DCMAKE_TOOLCHAIN_FILE={toolchain}",
         f"-DCMAKE_INSTALL_PREFIX={prefix}", *opts], env=env)
    log(f"SDL3 {SDL_VERSION} for {target}: building")
    run(["ninja", "-C", bdir, f"-j{jobs}", "install"], env=env)
    open(stamp, "w").write(key)
    shutil.rmtree(bdir, ignore_errors=True)
    return prefix


def sdl_link_flags(prefix):
    """The static library and what it needs, from the installed sdl3.pc."""
    pc = open(os.path.join(prefix, "lib", "pkgconfig", "sdl3.pc")).read()
    flags = []
    for key in ("Libs", "Libs.private"):
        m = re.search(rf"^{re.escape(key)}:(.*)$", pc, re.M)
        if m:
            flags += m.group(1).split()
    out = [os.path.join(prefix, "lib", "libSDL3.a")]
    for f in flags:
        if f.startswith("-L") or f in ("-lSDL3", "-mwindows") or f in out:
            continue
        out.append(f)
    return out


# ---- the game -----------------------------------------------------------------------------
def compile_all(cc, items, jobs):
    """items: (src, obj, flags). Recompiles when the source, a header it included last
    time (the depfile) or the flags changed."""
    def key_of(src, obj, flags):
        h = hashlib.sha1((" ".join(flags) + "\0" + cc).encode())
        deps = [src]
        if os.path.exists(obj + ".d"):
            text = open(obj + ".d").read().replace("\\\n", " ")
            deps = sorted(set(text.split(":", 1)[1].split())) if ":" in text else deps
        for d in deps:
            try:
                with open(d, "rb") as f:
                    h.update(d.encode() + b"\0" + f.read())
            except OSError:
                h.update(b"missing " + d.encode())
        return h.hexdigest()

    def one(item):
        src, obj, flags = item
        os.makedirs(os.path.dirname(obj), exist_ok=True)
        if os.path.exists(obj) and os.path.exists(obj + ".key") and open(obj + ".key").read() == key_of(src, obj, flags):
            return None
        res = subprocess.run([cc, *flags, "-MD", "-MF", obj + ".d", "-c", src, "-o", obj], capture_output=True, text=True)
        if res.returncode:
            return f"{src}:\n{res.stderr}"
        open(obj + ".key", "w").write(key_of(src, obj, flags))
        warn = [l for l in res.stderr.splitlines() if "warning:" in l]
        return ("warn", src, warn) if warn else None

    errors, warnings = [], 0
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for r in ex.map(one, items):
            if isinstance(r, str):
                errors.append(r)
            elif r:
                warnings += len(r[2])
    if errors:
        sys.stderr.write("\n".join(errors))
        raise SystemExit(f"{len(errors)} files failed to compile")
    return warnings


def build_target(target, build_dir, jobs):
    t = TARGETS[target]
    linux = target.startswith("linux")
    ensure_zig()
    tools = wrappers(t)
    sysroot = ensure_sysroot(target, t) if linux else None
    sdl = ensure_sdl(target, t, tools, sysroot, jobs)
    cdir = os.path.join(build_dir, "c")
    if not os.path.exists(os.path.join(cdir, "game.h")):
        raise SystemExit(f"{cdir}/game.h missing: run tools/build_port.py first (PON_PORT_BUILD={build_dir})")
    out = os.path.join(CROSS, "out", target)
    obj = os.path.join(out, "obj")
    os.makedirs(obj, exist_ok=True)

    # The weak default of every import (as the Mac build makes it), into out/<target>/host.
    build_port.OUT = out
    stubs, _n = build_port.generate_stubs(cdir)

    common = ["-fno-sanitize=all", f"-I{WABT_RT}", f"-I{WABT_INCLUDE}"]
    plat = []
    if linux:
        plat = ["-D_GNU_SOURCE", "-include", os.path.join(ROOT, "port/host/os/linux/compat.h")]
    else:
        # 64-bit off_t, localtime_r; no call depth counting (wasm2c's default on Windows:
        # a trap 500 calls deep; the stack has a guard page); guest memory faults are
        # trapped by port/host/os/os.c instead of wasm2c's handler, which takes every
        # access violation in the process.
        plat = ["-D_FILE_OFFSET_BITS=64", "-D_POSIX_THREAD_SAFE_FUNCTIONS",
                "-DWASM_RT_NONCONFORMING_UNCHECKED_STACK_EXHAUSTION=1", "-DWASM_RT_SKIP_SIGNAL_RECOVERY=1",
                "-Wno-macro-redefined",
                "-include", os.path.join(ROOT, "port/host/os/win32/compat.h"), f"-I{ROOT}/port/host/os/win32"]
    items = []
    for src in sorted(glob.glob(os.path.join(cdir, "game_*.c"))):
        items.append((src, os.path.join(obj, "game", os.path.basename(src)[:-2] + ".o"),
                      ["-O2", "-gline-tables-only", "-w", *common, *plat, f"-I{cdir}"]))
    for src in ("wasm-rt-impl.c", "wasm-rt-mem-impl.c"):
        items.append((os.path.join(WABT_RT, src), os.path.join(obj, "rt", src[:-2] + ".o"),
                      ["-O2", "-g", "-std=gnu11", "-w", *common, *plat, "-DWASM_RT_TRAP_HANDLER=pon_trap_handler"]))
    host_flags = ["-O2", "-g", "-std=gnu11", "-Wall", "-Wno-unused-parameter", *common, *plat,
                  f"-I{ROOT}/port/host", f"-I{cdir}", f"-I{ROOT}/port/third_party", f"-I{ROOT}/port/third_party/khronos",
                  f"-I{sdl}/include"]
    host_srcs = sorted(glob.glob(os.path.join(ROOT, "port", "host", "**", "*.c"), recursive=True))
    host_srcs += sorted(glob.glob(os.path.join(ROOT, "port", "third_party", "**", "*.c"), recursive=True))
    host_srcs = [s for s in host_srcs if "/tests/" not in s]
    for src in [*host_srcs, stubs]:
        rel = os.path.relpath(src, ROOT) if src.startswith(ROOT) else os.path.basename(src)
        items.append((src, os.path.join(obj, "host", rel.replace(os.sep, "__")[:-2] + ".o"), host_flags))
    log(f"{target}: compiling {len(items)} files ({len(host_srcs)} host files) with zig cc -target {t['zig']}")
    warnings = compile_all(tools["zcc"], items, jobs)

    exe = os.path.join(out, t["exe"])
    link = [tools["zcc"], "-o", exe, *[o for _s, o, _f in items], *sdl_link_flags(sdl)]
    if linux:
        link += ["-lm", "-ldl", "-lpthread", "-lrt"]
    else:
        # a GUI program (no console window; the log is pon.log in the data folder), a
        # 16 MB main-thread stack (wasm2c code recurses on the host stack, as on the Mac)
        link += ["-lpthread", "-Wl,--subsystem,windows", "-Wl,--stack,16777216", "-g"]
    run(link)
    shutil.copy2(os.path.join(build_dir, "names.tsv"), os.path.join(out, "names.tsv"))
    log(f"{target}: {exe} ({os.path.getsize(exe) >> 20} MB; {warnings} compiler warnings){summary(exe, linux)}")
    return exe


def summary(exe, linux):
    """What the binary needs from the target system."""
    tool = shutil.which("llvm-readelf" if linux else "llvm-objdump") or os.path.join(
        build_port.LLVM, "llvm-readelf" if linux else "llvm-objdump")
    if not os.path.exists(tool):
        return ""
    if linux:
        text = run([tool, "--dynamic", "--version-info", exe]).stdout
        needed = re.findall(r"\(NEEDED\)\s+Shared library: \[([^\]]+)\]", text)
        vers = {tuple(int(x) for x in v.split(".")) for v in re.findall(r"GLIBC_([0-9.]+)", text)}
        newest = ".".join(map(str, max(vers))) if vers else "?"
        return f"\n  needs {', '.join(needed)}; glibc symbols up to {newest}"
    text = run([tool, "-p", exe]).stdout
    dlls = sorted(set(re.findall(r"DLL Name: (\S+)", text)), key=str.lower)
    return f"\n  imports {', '.join(dlls)}"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--target", required=True, choices=[*TARGETS, "all"])
    ap.add_argument("--build", default=BUILD, help="the port build with the generated C (default $PON_PORT_BUILD)")
    ap.add_argument("--jobs", type=int, default=os.cpu_count())
    a = ap.parse_args()
    for target in (TARGETS if a.target == "all" else [a.target]):
        build_target(target, os.path.abspath(os.path.expanduser(a.build)), a.jobs)


if __name__ == "__main__":
    main()
