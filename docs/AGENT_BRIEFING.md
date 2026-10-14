# Briefing for reconstruction agents

You reconstruct original C++ source for *The Matrix: Path of Neo* (Xbox,
Europe) in this directory: behaviourally equivalent C++ for Shiny's game
code, every function proven by differential emulation against the original
binary. Several agents work here in parallel, each on its own address range.

## Hard rules

- Never read or reuse anything from the owner's earlier projects
  (`~/Desktop/Projects/matrix-decompile`, `~/Desktop/Projects/matrix`, or
  their Claude memories). Derive everything from this project's binary
  (`extracted/pe/default.pe.exe`), the analysis caches in `analysis/`, and the
  project tools. Do not paste third-party source (STL, public libraries) from
  memory; reconstruct from the binary.
- Follow `docs/RECONSTRUCTION.md`, especially **Parallel work**: own files
  only; config rows only in `config/<table>.d/<YourFile>.tsv`; findings in
  `docs/findings/<YourFile>.md`; temporary files in a private subdirectory of
  the scratch area named after your file; no edits to `tools/`, `tests/`,
  `include/pon/pon.h`; only careful, additive edits to shared headers
  (re-read right before editing, replace padding, keep `PON_SIZE`, re-validate
  the other files that include it).
- No git, delete nothing you did not create, never touch the ISO or `extracted/`.
- You own the files whose **first function** lies in your assigned range. A
  file that starts in your range but runs past its end is still yours; code
  before the first file start in your range belongs to the previous range.

## Read first

`README.md`, `docs/RECONSTRUCTION.md` (all of it: spec options `stub=`,
`out=`, `argmask=`, `execute=`, `poke=`, `use=`/`PON_FIXTURE`),
`docs/FINDINGS.md`, and `docs/findings/*.md` of files near yours. Good
examples: `src/unknown/SX3Heap.cpp` (classes, fixtures, stub/out),
`src/unknown/SX3Collide.cpp` and `src/unknown/VectorMath.cpp` (float code),
`src/Matrix/Shared/General/SX3Player.cpp` (game objects, templates),
`src/SG/Stripper/` (library code), `src/SU/SU_DataSet.cpp` (STL mirrors).

## Tools (`PY=~/tools/venv-pon/bin/python`, always `-I`)

- `$PY -I tools/overview.py LO HI` — one line per function: callees, strings,
  globals. Use it to find file bounds.
- `$PY -I tools/fn.py 0xADDR` — metadata, Ghidra pseudocode, annotated
  disassembly (`--asm`). Ghidra is often wrong about argument counts,
  conventions, return types and float precision; trust the disassembly.
- `analysis/functions/decomp.json` — pseudocode of every function (grep for
  callers); `analysis/structures/rtti.json` — classes, bases, vftables.
- `$PY -I tools/validate.py -v 0xADDR ...` — build and validate. Target:
  VALIDATED (all seeds pass, 100% of the original's instructions executed).
  In zsh, pass address lists as arrays (`ADDRS=(${(f)"$(...)"})`).
  macOS has no `timeout`: for a run that may hang, use
  `perl -e 'alarm shift; exec @ARGV' 900 $PY -I tools/validate.py ...`.
- `$PY -m pytest tests/harness -q` — harness self-test (read-only for you).

## What the finished files taught (MSVC 7.1, /O2 /Ob1 /arch:SSE /GL)

- Only `inline` functions are inlined; `PON_FUNC` is weak, so calls between
  reconstructed functions stay calls, as in the original.
- Float math is SSE, except where a float returned in ST0 is used (MSVC goes
  on with x87, unrounded) and all `double` math (Pentium III: SSE1 only).
  Use the `x87` type (80-bit) for those expressions; declare functions that
  return an unrounded ST0 value as returning `x87`; add
  `config/callee_types.d` rows with `ret=double` where Ghidra misses a float
  return. Association order and rounding points differ per function: copy
  them exactly.
- MSVC's x87 `jb`/`jae` forms send NaN into the "true" branch of `<`: write
  `!(a >= b)` where the original does that. Check parity handling of every
  float compare.
- MSVC constructors return `this` (stubs of `??0` symbols return ECX; use
  `stub=ADDR:this` for others). MSVC tests `new`'s result for NULL before a
  constructor: declare the tracked `operator new` `throw()` (see
  `src/SG/Stripper/StripperAlloc.h`). Deleting destructors test `flags & 1`
  (clang: `flags != 0`), so their specs use flags 0/1.
- Class results are returned through a hidden pointer, which callers read
  back from EAX; mirror with an explicit first parameter when stubs are
  involved (see `src/SU/SU_DataSet.cpp`).
- bool/u8/u16 arguments are pushed with stale upper bits: declare the
  callee's argument types in `config/callee_types.d`. Bool tests are byte
  tests: use `u8` where clang would test one bit.
- Bits the original never initialises (e.g. unassigned bit-fields passed by
  value) are masked with `argmask=`; never imitate stale stack contents.
- Clang skips the vptr store in an empty destructor body (add an empty
  statement), may drop a NULL check after `new` when the result is used as
  `this` (see `KEEP_NULL_CHECK` in `src/SU/`), and may forward out-pointers
  into a return slot (copy field by field).
- Argument words a callee never reads are not compared (the harness caps the
  comparison by the callee's own argument reads), so register saves pushed
  before a call need no `argmask`.
- /GL gave some static functions custom register conventions
  (`config/custom_conventions.d`) and keeps registers across calls to callees
  known to preserve them; stubs clobber EAX/ECX/EDX, so run such pure callees
  with `execute=`.
- The emulated FPU starts like a game thread (x87 control word 0x027F,
  53-bit precision; MXCSR 0x1F80). Arguments stored with `mov`/`fstp [esp+k]`
  into a reused argument area are compared like pushed ones. Executed CRT
  math (`floor`, `sqrt`, `fabs`) with NaN/inf goes into XAPI error handling
  the harness cannot run: avoid NaN in tests that execute them, and check the
  original returned normally (two identical crashes count as a pass).
- Identical functions were folded by the linker (one body, several callers
  and vftables); one definition, mention the others in findings.

## Test quality

Give functions realistic inputs with fixtures and pokes (`this` =
`0x4F000100`; pointer args `0x40000100 + i*0x100000`; `str:a|b` strings),
poke real vftables into objects whose virtual methods are called, use
`stub=` to reach failure paths (`stub=callee:f{...}` for the ST0 value of a
float-returning callee), `out=` for out-parameters and for fields a stubbed
callee sets (`ecx@off`, `**0xADDR@off`), `execute=` for pure
callees whose effect matters (`shallow=` to run only the callee's own body,
its callees stubbed), `deref=callee:WHERE:bytes` for objects or buffers built
in the frame and passed by address to a stubbed callee, for `ecx`/`edx`
pointees and for fields set around a call (`*0xADDR`; only bytes the
function writes). Throws and thread exits end the run at the call
(`config/noreturn.tsv`); per-file additions in `config/noreturn.d/`. A test that passes only because memory is
random is not enough: every branch must run with meaningful values (for
float code: inputs whose sums round, cancellation, NaN where it branches).
Check that a few deliberate mutations of your code fail — run those with
`validate.py --no-record` so the shared results stay clean. Instructions that
provably cannot run may be excluded from coverage with `dead=A-B` (with the
proof in the comment).

## Names and records

Name things only with evidence (strings, RTTI, call patterns); mark
hypotheses in comments. Record names in `config/names.manual.d/<File>.tsv`
(columns: address, name, kind `function`|`data`; a `# evidence: ...` line
above each row). Externals without evidence get descriptive names with an
address suffix. Compiler-generated functions go into
`config/generated_functions.d/<File>.tsv` (address, mangled symbol, spec,
evidence); CRT symbols missing from `config/symbols.tsv` into
`config/symbols.d/<File>.tsv`. Mirror known `__FILE__` paths under `src/`;
otherwise `src/unknown/<Name>.cpp`.

## Finishing

Finish one file completely before starting the next. If a function cannot be
validated with the current harness, leave it out (or PARTIAL) and say
exactly what the harness lacks. Reply with a short report (under 400 words):
files created; functions per status with addresses; shared headers changed
and why; harness limitations; notable findings and open questions.
