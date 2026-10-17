# Reconstruction guide

## Goal and scope

- **Fidelity: behavioural equivalence.** Reconstructed C++ must do what the
  original machine code does: same return values, same memory writes, same
  calls with the same arguments, same stack cleanup. It does not have to
  compile to identical bytes (the original compiler is not available).
- **Scope: Shiny's code only** — `.text` `0x00011000`–`0x0017BBAC`, about
  8,400 functions, 1.47 MB (the region ends with `SG\Stripper\Striper.cpp`;
  XAPI code follows from `0x0017BBAD`). XDK libraries (XAPI, D3D8, DSOUND, XGRAPHC, XPP),
  the C runtime and Havok are external: they are declared and linked to their
  original addresses, never rewritten.
- The source tree mirrors the original `Z:\M3\Code\` layout when a function's
  file is known (from `__FILE__` strings, class names, link order);
  otherwise code lives in `src/unknown/` until its file is established.

## Per-function workflow

1. Pick a function: `tools/fn.py --pick 20` (smallest unreconstructed) or by module.
2. Read it: `tools/fn.py 0xADDR` — metadata, REA (Ghidra) pseudocode, annotated
   disassembly. Use REA for xrefs/callers when needed
   (`tools/rea_session.py` batches, or the REA MCP tools after a Claude Code restart).
3. Write the C++ in the right file with `PON_FUNC(0xADDR)` and a `PON_TEST` spec.
4. `~/tools/venv-pon/bin/python -I tools/validate.py -v 0xADDR` until VALIDATED.
5. Record any name or type you inferred in `config/names.manual.tsv` with its
   evidence; keep hypotheses marked as such in comments.

## Annotations (`include/pon/pon.h`)

| Macro | Meaning |
|---|---|
| `PON_FUNC(0xADDR)` | this definition reconstructs the original function at ADDR (COFF section `.text$PON_0xADDR`; `weak`, see below) |
| `PON_DATA(0xADDR)` / `PON_RDATA` | this variable is the original global at ADDR (`used`, see below) |
| `PON_REF(0xADDR, &sym)` | `sym` (not reconstructed yet, or owned by another file) lives at ADDR |
| `PON_SIZE(T, n)`, `PON_OFFSET(T, f, n)` | compile-time layout checks against the original |
| `// PON_TEST: ...` | test spec, in the comment block directly above `PON_FUNC` |

Library symbols (CRT, XAPI) are in `config/symbols.tsv`; kernel imports are
generated from `config/kernel_signatures.tsv` (`__imp__Name@N` → thunk slot).
Anything else that cannot be expressed with `PON_REF` (e.g. a virtual method
called non-virtually) goes into `config/symbols.tsv` by mangled name.

### PON_TEST spec

```
// PON_TEST: conv=thiscall this=ptr args=ptr,int,{-1|0|4} ret=bool seeds=64 execute=0x0004648D poke=0x002F2D58:ptr
```

- `conv` cdecl | stdcall | thiscall | fastcall; `ret` void | int | ptr | bool | int16 | int64 | float | double.
- Argument kinds: `ptr` (fresh lazily-filled object), `int`, `small` (0–7), `bool`,
  `float`, `null`, a number, or `{a|b|c}` (one of the listed values).
- `execute`: callees run for real (still recorded); `poke`: globals set before each run.
  A kernel import reached below an executed callee stops the run there (alike in
  both builds) unless the spec names it in `stub=` (e.g. the critical sections of
  an executed allocator); then it is stubbed, not recorded. A /GL
  custom-convention callee (`config/custom_conventions`) called by the reconstruction
  gets its leading stack words in its registers, as the original passes them.
  Pokes may target arena memory too: `this` is `0x4F000100`, so a structure
  for a method can be built field by field (see `src/unknown/SX3Heap.cpp`).
- `stub=callee:kind`: that callee's stub returns values of `kind` (e.g.
  `{0|1|1|1}`) to reach failure paths on purpose; `stub=callee:this` returns
  ECX. Stubs of constructors declared in C++ (`??0` symbols) return ECX
  automatically, as MSVC constructors return `this`. For a callee returning
  float/double (Ghidra's signature or a `config/callee_types.d` row),
  `stub=callee:f{0|0.5|-1|nan}` chooses the ST0 value per call instead of
  the harness's own choice (a callee not known to return float is an error).
  A transparent helper (`fabs`, `memcmp`, `strcmp`, ...) named in `stub=` is
  stubbed in that test (and recorded) instead of running. `stub=callee:k1/k2/...`
  gives that callee's n-th call a value of kind kn (the last kind stays), to fail
  particular calls: `ptr/ptr/0/0/ptr` fails the third and fourth allocation
  (`src/Matrix/xbox/Code/Graphics/SG_RenderSurface_Xbox.cpp`).
- `shallow=callee`: the callee's own body runs for real (like `execute=`) but
  every call it makes is stubbed and recorded again, so a callee whose effect
  matters can run without its whole call tree (`execute=` runs everything
  below it unrecorded). Its body comes from the inventory
  (`function_overrides` win); a jump out of that body counts as a call.
- `dead=A-B`: instructions of the original that provably cannot run (e.g. an
  unsigned-to-float fix-up after a mask to 0..255); excluded from coverage.
  The comment above the test must give the proof.
- `poll=0xADDR:v1/v2/...`: successive reads of the dword at ADDR see v1, v2, ...
  (the last value stays), e.g. a counter an interrupt advances while a loop with
  no call in it waits (`SwapBackBuffer`'s vertical blank wait). Several `poll=`
  for one address: one sequence per seed. Both builds must read the dword as
  often (its final value is compared).
- `guard=0xADDR[-0xEND]`: the pages of that range are write-protected; the first
  write into them stops the run (a trap, alike in both builds, before the write):
  calls and memory up to there are compared, as at a call that never returns.
  Use it to end a loop that would run 2^31 times (`SX3PostFX_Fan`'s rings) after
  the iterations that matter.
- `validate.py --no-record` runs without writing the shared results: use it
  for mutation experiments.
- `argmask=callee:index:mask`: compare only the `mask` bits of that stack
  argument. For bits the original never initialises (e.g. unassigned fields of
  a bit-field struct passed by value): the reconstruction sets only what the
  original assigns and must not imitate stale stack contents.
- `out=callee:WHERE[@offset][:kind]`: the stub writes a value (of `kind`, else a
  stub value) at a field offset through the callee's argument `index`,
  through `ecx`/`edx` (a field of the callee's object: `ecx@0x10`), through a
  pointer stored at a fixed address (`**0xADDR@offset`), or at a fixed
  address (`*0xADDR`). For a /GL custom-convention callee, WHERE may name one
  of its argument registers: `out=0x000BB581:esi@4:float` writes through the
  result pointer the original passes in ESI (the reconstruction, using a
  normal convention, passes it as its first stack word); its argument indices
  count the register arguments first, as the compared call does. Random kinds
  (`float`, `int`, ...) are drawn per entry (the x, y, z of one result differ);
  `{a|b}` lists of one call share the draw, so lists of equal length give
  aligned tuples.
- `deref=callee:WHERE:bytes`: compare `bytes` of memory at WHERE as they are
  when a call to that callee is made. WHERE is a stack argument index (the
  pointer it holds), `ecx` or `edx` (the register at the call), each with an
  optional `@offset` into the pointee (`2@0x10`, `ecx@8`; a custom-convention
  callee's argument register as for `out=`, e.g. `esi@0`), or `*0xADDR`, a
  fixed address. Use it for objects and buffers built in the function's own
  frame and passed by address to a stubbed callee (otherwise only the pointer
  is compared, and pointers into the frame are relaxed), and for fields that
  are set around a call and restored after it (final memory does not show
  them; e.g. `deref=0x...:*0x4F000140:4` for `this->m_40`). Only cover bytes
  the function itself writes: other bytes are stale stack and differ between
  the builds. `config/deref.tsv` applies entries to every test (e.g. the
  thrown object's vftable of `_CxxThrowException`).
- A spec may continue over several `// PON_TEST:` lines. Keys that hold one
  value (`conv`, `this`, `args`, `ret`, `seeds`) may appear only once (a
  repeat is an error); `execute`, `shallow`, `poke`, `out`, `stub`, `deref`,
  `argmask`, `dead` and `use` accumulate. Reusable spec text is
  defined once per file with `// PON_FIXTURE name: ...` (repeated lines
  append) and included with `use=name`.

## Compiler settings and why (`tools/build.py`)

| Flag | Reason (evidence) |
|---|---|
| `-target i386-pc-windows-msvc` | MSVC ABI: `__thiscall`, name mangling, struct layout, `ret N` |
| `-march=pentium3 -mfpmath=sse` | the original uses scalar SSE for float (≈55k SSE vs 12k x87 instructions in the game region) |
| `-mlong-double-80` | `x87` (`long double`) is the 80-bit FPU type: MSVC finishes an expression that starts from a float returned in ST0 on the x87 stack and rounds once when storing (e.g. `SX3Collide_Step`); such callees are declared to return `x87` |
| `-finline-hint-functions` | MSVC `/Ob1`: tiny same-file helpers (e.g. `SXAlloc_ThreadSlot`) are called, not inlined |
| `-fno-builtin` | calls to CRT functions stay calls |
| `-fno-exceptions` | no exception is thrown; the original's `__EH_prolog` frames are plumbing (helper is transparent) |
| `-fno-sized-deallocation` | MSVC 7.1 has no sized `operator delete` |
| `-mstack-probe-size=1048576` | the original never calls `__chkstk` (frames over 4 KiB are a plain `sub esp`, e.g. LoadSaveManager's 0x2970 bytes); unlike `-mno-stack-arg-probe` it changes no other code |
| `PON_FUNC` is `weak` | stops callers specialising on a reconstructed body (clang otherwise skips storing an argument the reconstruction ignores, though the original callee may read it) |
| `PON_DATA` is `used` | other, not yet reconstructed code reads/writes these globals, so stores must not be dropped or loads folded |

## The differential harness (`tools/emu/`)

For every seed, the original function and its reconstruction run in Unicorn
from identical state, with the original image mapped at its real addresses.

- **Memory.** Any address outside the image is mapped lazily with
  deterministic content (seed modes: zero, small values, pointer-rich, random).
  Arguments of kind `ptr` point into such memory.
- **Calls.** Execution is confined to the function under test. Any other
  target is a call: recorded (target, ECX/EDX if the callee uses them, stack
  arguments) and answered by a stub returning deterministic values (including
  0, 1, -1) after popping the callee's `ret N` bytes. Kernel imports are stubbed
  using `config/kernel_signatures.tsv`.
- **Callees that never return** (`config/noreturn.tsv`: `_CxxThrowException`,
  `ExitThread`, kernel thread exit / bug check): the call is recorded and ends the
  run; calls and memory up to it are compared (as for a trap), the SEH chain head
  `fs:[0]` is ignored there (the original's exception frame is still linked), the
  arguments compared are the words the callee reads, and the original's code
  after such a call up to the next jump target (the compiler's `int3`) is
  excluded from coverage.
- **Transparent helpers** (`config/transparent.tsv`: `__EH_prolog`, `memset`,
  `memcpy`, `strlen`, 64-bit arithmetic, ...) execute for real and are not
  recorded; their effects are still compared.
- **Compiler-generated functions** listed in `config/generated_functions` are
  bound to their original addresses like `PON_FUNC`s: a call or jump to one
  from other reconstructed code goes to the original (e.g. an adjustor thunk's
  `jmp` to the deleting destructor is a call in both builds).
- **/GL register conventions** (`config/custom_conventions`: address, then
  `registers[->xmm0]`): the listed registers carry the leading arguments in
  the original (general registers, or `xmm0`-`xmm7` for floats, their low 32
  bits); `->xmm0` marks a float result in XMM0. The reconstruction uses a
  normal convention (cdecl, float results in ST0). The harness loads a tested
  function's registers from those leading arguments, compares an XMM0 result
  with the reconstruction's ST0 (which must hold exactly that float), compares
  a call's register arguments as its leading words, returns a stub's float in
  XMM0 (and ST0 for the reconstruction), and translates the reconstruction's
  calls of such a callee under `execute=`/`shallow=`.
- **Compared:** outcome, return value (by `ret`), ESP after return,
  callee-saved registers, every byte of the image and lazily mapped memory,
  the caller's stack frame, and the ordered call list (a /GL custom-convention callee's register
  arguments are compared as its leading arguments). Argument counts for a
  call come from the callee's `ret N`, else the caller's cleanup after the
  call combined with the pushes before it in the original, else the
  signature, capped by the number of argument words the callee's own body
  reads (words it never reads cannot change its behaviour; unknown for
  varargs, address-taken arguments and tail calls, then no cap). Narrow arguments (`bool`, `u8`, `u16`) of callees listed in
  `config/callee_types.tsv` are compared on their low bits only; the same
  file corrects return kinds Ghidra got wrong (e.g. an unrounded x87 value).
- **Relaxations (counted as `relaxed`):** pointers to identical C strings
  (string literals live in the reconstructed object), the two copies of the
  function under test, and two pointers into the callee's own stack frame or
  argument slots (addresses of locals depend on stack layout; MSVC reuses
  argument slots as locals).
- **Status:** VALIDATED = all seeds pass and every instruction of the original
  was executed; PARTIAL = passes with incomplete coverage (`-v` lists the
  uncovered instructions); FAILED otherwise.
- `tests/harness/` proves the harness rejects wrong code (mutants: wrong field,
  return, call argument, string, stack cleanup, extra call, write to `.rdata`).

### Known limits

- Callees are stubs: behaviour that depends on what a callee does to memory is
  only covered when the callee is listed in `execute`.
- At most 8192 pages (32 MB) are mapped lazily per run; a seed that reaches the
  limit in both builds (a walk through lazily filled memory that never ends)
  is inconclusive, like a timeout in both (and takes minutes: Unicorn's
  `mem_map` slows down with the number of regions).
- `execute=` runs everything below the callee; with random memory that can
  include calls through garbage pointers into lazily filled data, which then
  runs as code. Prefer `shallow=` for callees with deep call trees
  (allocators, containers).
- Globals start from the image's static values; use `poke` to reach paths
  that need other global state.
- Floating-point results are compared bit-exactly. Float-returning stubs
  return exact small values and values with more precision than a float, so
  code that rounds an x87 result too early fails.
- Signalling NaNs are not generated as inputs: MSVC sometimes moves a float
  argument through the x87 stack (`fld`/`fstp`), which would quiet one.
- Ghidra's function bounds are trusted unless corrected in
  `config/function_overrides.tsv`.
- `build.py` reuses an object only if the source and every header it included
  have the contents it was compiled from (`build/obj/**/*.obj.key`), so a file
  restored after a mutation experiment is always recompiled. iCloud conflict
  copies (`Name 2.cpp`, `Name 2.tsv`) are skipped with a warning.

## Parallel work (several agents, one translation unit each)

Several agents may work in this directory at once, each on its own address
range. The tools are safe for that (atomic object writes, locked merge of
`build/validation_results.json`, a failing *other* file does not stop a
validation). To stay out of each other's way:

- **Own files only.** Create your translation unit's `.cpp`/`.h`; when the
  original path is known from a `__FILE__` string, mirror it under `src/`
  (e.g. `Z:\M3\Code\Matrix\Shared\General\SX3Player.cpp` →
  `src/Matrix/Shared/General/SX3Player.cpp`, including shared headers as
  `"unknown/GamePointers.h"`), else `src/unknown/<Name>.cpp`.
- **Config tables per file.** Never edit the top-level `config/*.tsv`; put
  rows in `config/<table>.d/<YourFile>.tsv` (same columns): `names.manual.d`,
  `callee_types.d`, `generated_functions.d`, `symbols.d`,
  `custom_conventions.d`, `function_overrides.d`, `transparent.d`,
  `stub_stack_bytes.d` (callee address, bytes its `ret N` pops, when the
  harness cannot see it, e.g. a callee that is a `jmp`), `not_functions.d`
  (Ghidra "functions" that are jump tables or EH catch funclets, with the
  parent function and evidence; they leave the reconstruction scope).
- **Findings per file** in `docs/findings/<YourFile>.md` (same style as
  `docs/FINDINGS.md`: observed / inferred / hypothesis); the coordinator
  merges them.
- **Shared headers** (`include/`, `src/unknown/{SXAlloc,SX3Heap,SX3Collide,Vec3,GamePointers,RimTrace}.h`):
  prefer local declarations. If one must change (e.g. naming a
  `GamePointers` field), re-read it right before editing, change only what
  you need (replace padding, keep `PON_SIZE`), and re-validate the files
  that include it.
- **Unique global names.** Without evidence for a real name, give externals
  you declare a descriptive name with the address (`Actor_IsFlagSet_0003A4B6`)
  so two files never declare one name for different addresses.
- **Do not change** `tools/`, `tests/` or `include/pon/pon.h`; report
  harness limitations instead.
- Validate your own functions by address (`validate.py -v 0x... 0x...`).
- Temporary files go in a private subdirectory of the scratch area named
  after your file (agents share one scratch directory).
