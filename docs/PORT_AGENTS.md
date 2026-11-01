# Briefing for port agents

The reconstruction (`src/`, 8,491 functions, each validated against the
original) is being ported to run natively on the owner's Mac (Apple M4,
macOS 26), with an Xbox controller. Read `docs/PORTING.md` first, especially
"How the core is built" and "Guest memory and threads". Several agents work
in this directory at the same time, each on its own module.

## Hard rules

- Never read or reuse anything from the owner's earlier projects
  (`~/Desktop/Projects/matrix-decompile`, `~/Desktop/Projects/matrix`, or
  their Claude memories).
- Own files only (your assignment lists them). Do not edit files of another
  module, the coordinator's files (`port/host/{runtime.h,threads.h,platform.h,
  core.c,main.c,memory.c,threads.c,sysmem.c,iso.c,iso.h,xbe.c}`,
  `tools/build_port.py`, `tools/port/PonPort.cpp`, `include/pon/pon.h`), or
  generated files. If you need a change there, do it in your module if you can
  and describe the request in your report.
- No git. Delete nothing you did not create. Never touch the disc images,
  `extracted/`, or `~/tools/pon-xbox/sys`.
- Third-party code goes under `port/third_party/<name>/` (host side) or
  `port/libc/<name>/` (compiled into the game core), with its licence file and
  a line in `port/third_party/README.md` (name, version/commit, URL, licence).
  GPL/AGPL is acceptable (personal use, private repo). Download with `curl`
  into a scratch directory first and read what you copy.
- Keep your files compiling: other agents build the whole tree. If the build
  breaks in a file you do not own, wait a few minutes and retry; do not fix it.
- The validated i386 build must not change. Port-only variants in `src/` go
  under `#ifdef PON_PORT`; afterwards compare objects as described in
  `docs/PORTING.md` ("The i386 objects stay byte-identical").

## Build and run

```sh
PY=~/tools/venv-pon/bin/python
export PON_PORT_BUILD=~/tools/pon-port/agents/<your-module>   # your own build directory
$PY -I tools/build_port.py                 # everything (about 2 minutes the first time)
$PY -I tools/build_port.py --from ld       # after changing port/libc
$PY -I tools/build_port.py --from host     # after changing port/host or port/third_party
cd $PON_PORT_BUILD && perl -e 'alarm shift; exec @ARGV' 30 ./PathOfNeo > run.log 2>&1
```

`PathOfNeo` reads the disc image `~/tools/pon-xbox/pon.iso` (override:
`PON_ISO`), opens a window, and logs to stderr and
`~/Library/Application Support/PathOfNeo/pon.log`. Always run it with a time
limit (the `perl alarm` line); it opens a window and plays sound, so keep runs
short. Useful build outputs in `$PON_PORT_BUILD`: `imports.tsv` (every host
function the core imports, with its wasm signature), `c/game.h` (the exact C
prototypes), `report.txt`, `table.tsv` (functions at original addresses),
`adapted_calls.tsv`, `names.tsv`.

## Writing host functions

- Every library function the game calls is a wasm import `pon.NAME`. Implement
  it by defining the prototype from `c/game.h` exactly, e.g.
  `u32 w2c_pon_ReadFile(struct w2c_pon* ctx, u32 h, u32 buf, u32 n, u32 nread, u32 ov)`.
  Names with characters outside `[A-Za-z0-9_]` are escaped by wasm2c (`0x5F`
  for a leading `_`). `stubs.c` (generated) holds a weak default for each
  import; your definition replaces it.
- Arguments are guest values: pointers are `u32` guest addresses. Use
  `port/host/runtime.h`: `gptr`, `rd32`/`wr32`/`rdf32`, `gstr`; structures in
  guest memory have their Xbox layout (32-bit pointers, MSVC alignment).
  Declare them with explicit offsets or `#pragma pack` and `_Static_assert`
  their sizes; the reconstruction's headers in `src/` and the XDK 5849 layouts
  are the reference.
- Calling guest code (callbacks, thread entry points, vtable methods):
  `pon_call1(addr, arg)` etc. A guest function pointer is the function's
  original address.
- The guest lock (`port/host/threads.h`): only one guest thread runs guest
  code at a time. A host function that can block (waits, sleeps, long I/O,
  presenting, fences) must release it with `pon_block_begin()` /
  `pon_block_end()`. Never call guest code without holding it.
- Host threads you create yourself (audio callback, decoders) never run guest
  code; they may read guest memory (e.g. sound buffers) without the lock.
- Log with `pon_log("mod", ...)`; `pon_log_once(key, ...)` for things that
  repeat. Unknown arguments and unsupported paths are logged once, not
  silently ignored.
- Behaviour follows the XDK 5849 library the game linked (its code is in the
  XBE: `$PY -I tools/fn.py 0xADDR --asm` disassembles it, addresses in
  `config/symbols.tsv` and `imports.tsv`'s report). xemu and Cxbx-Reloaded
  (GPL) document much of it; OpenCE, Chupathingy and xboxrecomp (see
  `docs/PORTING.md` "Code to reuse") have reusable implementations.
- Compare with the original game in xemu only if your assignment says so
  (it opens a window and steals focus); screenshots of the original are in
  `~/tools/pon-xbox/*.png`.

## Finishing

Reply with a short report (under 500 words): what works (with evidence from
runs), files created, what is stubbed or approximate and why, requests for
coordinator files, open problems. Write longer notes to
`docs/findings/port_<module>.md`.
