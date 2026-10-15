#!/usr/bin/env python3
"""Compile every reconstructed source file to a 32-bit x86 MSVC-ABI COFF object.

  build.py            incremental build of src/**/*.cpp -> build/obj/**/*.obj
  build.py --clean    rebuild everything

The objects are not linked into an executable yet; the validation harness
(tools/validate.py) loads them next to the original image.
"""
import argparse
import glob
import hashlib
import json
import os
import re
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
OBJ_DIR = os.path.join(ROOT, "build", "obj_dev_harness")   # DEV ONLY: revert to "obj" when applying

# Xbox CPU is a Pentium III: SSE1 only. The original uses scalar SSE for
# float math (MSVC /arch:SSE) and x87 for double.
CXXFLAGS = [
    "-target", "i386-pc-windows-msvc", "-march=pentium3", "-mfpmath=sse",
    # `long double` is the x87 80-bit type (pon.h: x87): MSVC finishes expressions
    # that start from a float returned in ST0 on the x87 stack, unrounded.
    "-mlong-double-80",
    "-std=c++17", "-O2", "-fms-extensions", "-fms-compatibility",
    # The original inlines only functions declared inline (MSVC /Ob1): tiny helpers
    # in the same file are still called out of line.
    "-finline-hint-functions",
    "-fno-exceptions", "-fno-rtti", "-fno-threadsafe-statics", "-fno-stack-protector",
    "-fno-sized-deallocation",  # MSVC 7.1 has no sized operator delete
    # The original never calls __chkstk (its frames over 4 KiB, e.g. 0x2970 bytes in
    # LoadSaveManager, are a plain `sub esp`): no stack probes below 1 MiB. (Unlike
    # -mno-stack-arg-probe, this changes no other code: an inalloca argument area is
    # still reserved with `push eax; sub esp, N`.)
    "-mstack-probe-size=1048576",
    "-ffreestanding", "-nostdinc", "-fno-builtin",
    "-Wall", "-Wno-section", "-Wno-invalid-offsetof", "-Wno-unused-private-field", "-Wno-unused-const-variable",
    "-I", os.path.join(ROOT, "include"), "-I", os.path.join(ROOT, "src"),
]


# iCloud (the project lives on an iCloud-synced Desktop) sometimes leaves conflict
# copies such as "gameRimExeTrigger 2.cpp"; they duplicate every PON_FUNC of the
# original, so they are skipped (with a warning) instead of breaking all builds.
def is_icloud_copy(path):
    return re.search(r" \d+$", os.path.splitext(os.path.basename(path))[0]) is not None


def sources():
    out = []
    for src in sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)):
        if is_icloud_copy(src):
            print(f"warning: skipping iCloud conflict copy {os.path.relpath(src, ROOT)}", file=sys.stderr)
            continue
        out.append(src)
    return out


def obj_path(src):
    rel = os.path.relpath(src, os.path.join(ROOT, "src"))
    return os.path.join(OBJ_DIR, os.path.splitext(rel)[0] + ".obj")


def _digest(paths):
    """Hash of the compiler flags and the contents of `paths` (None if one is missing)."""
    h = hashlib.sha1("\0".join(CXXFLAGS).encode())
    for p in paths:
        try:
            with open(p, "rb") as f:
                data = f.read()
        except OSError:
            return None
        h.update(p.encode() + b"\0" + data + b"\0")
    return h.hexdigest()


def _deps(dep_file, src):
    """Headers listed in a clang -MD dependency file (the source itself first)."""
    text = open(dep_file).read().replace("\\\n", " ")
    items = text.split(":", 1)[1].split() if ":" in text else []
    out = [src]
    for item in items:
        path = os.path.abspath(item)
        if path != src and path not in out:
            out.append(path)
    return out


def up_to_date(src, obj):
    """An object is reused only if the source and every header it included still
    have the contents it was compiled from (timestamps are not trusted: a file
    restored after a mutation experiment can carry an older time)."""
    meta = obj + ".key"
    if not (os.path.exists(obj) and os.path.exists(meta)):
        return False
    try:
        info = json.load(open(meta))
    except (OSError, ValueError):
        return False
    return info.get("key") is not None and _digest(info.get("deps", [])) == info["key"]


def build(clean=False, quiet=False):
    """Returns (list of object paths, list of failed sources)."""
    objs, failed = [], []
    for src in sources():
        obj = obj_path(src)
        if clean or not up_to_date(src, obj):
            os.makedirs(os.path.dirname(obj), exist_ok=True)
            # Compile to a private file and rename: parallel builds never see a half-written object.
            tmp = f"{obj}.{os.getpid()}.tmp"
            dep = f"{obj}.{os.getpid()}.d"
            before = _digest([src])
            res = subprocess.run(["clang++", *CXXFLAGS, "-MD", "-MF", dep, "-c", src, "-o", tmp],
                                 capture_output=True, text=True)
            if res.returncode != 0:
                failed.append(src)
                print(res.stderr, file=sys.stderr)
                for p in (tmp, obj, dep, obj + ".key"):
                    if os.path.exists(p):
                        os.remove(p)
                continue
            deps = _deps(dep, src)
            os.remove(dep)
            os.replace(tmp, obj)
            # Record what was compiled; if the source changed during the compile, record
            # nothing, so the next build compiles again.
            key = _digest(deps) if _digest([src]) == before else None
            meta_tmp = f"{obj}.key.{os.getpid()}.tmp"
            with open(meta_tmp, "w") as f:
                json.dump({"key": key, "deps": deps}, f)
            os.replace(meta_tmp, obj + ".key")
            if res.stderr and not quiet:
                print(res.stderr, file=sys.stderr)
            if not quiet:
                print(f"compiled {os.path.relpath(src, ROOT)}", file=sys.stderr)
        objs.append(obj)
    return objs, failed


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--clean", action="store_true")
    args = ap.parse_args()
    objs, failed = build(args.clean)
    print(f"{len(objs)} objects, {len(failed)} failed")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
