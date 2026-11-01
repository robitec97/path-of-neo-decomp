# hkSolve (0x0020CC20-0x0020EE3F, plus 0x00211E60)

Planned file: src/havok/hkconstraintsolver/hkSolve.cpp. **Status: analysis only, no code
written yet** (session stopped by the coordinator before the first function was coded).
Nothing in this range is reconstructed; no config rows were added except names.

## Observed

### Accessors (callers: only the solver 0x0020D040)
- 0x0020CC20: thiscall, 1 arg, `ret 4`: `return this + index * 32`.
- 0x0020CC30: thiscall, 1 arg, `ret 4`: `return this + index * 48`.

### Key hash 0x0020CC40 (cdecl, 1 arg: key string; caller 0x0020CED0 only)
- Frame 0x184: `u32 hash` (+0x10), `u32 weights[64]` (+0x14), `char product[64]` (+0x114),
  `char key[64]` (+0x154). Both byte buffers zeroed (64 iterations, from the end).
- weights = {2,3,1,2,3,1,4,3,2,1,3,1,2,2,3,3} repeated 4 times (stored with movs).
- key copied: `for (i = 0; i < 64 && s[i]; i++) key[i] = s[i]`; product likewise from
  "rigidbodysoftcloth" (.rdata 0x002BA0D0, read by index).
- Hash (chars are signed, sums unsigned 32-bit):
  ```
  hash = 0; rolling = 0xC18F77A2; mul = 1;
  for i in 0..63:
      x = (u32)(product[i] ^ key[i]) * 0x01010101
      hash += mul ? x * weights[i] : x / weights[i]     // unsigned div
      mul = 1 - mul
      for j in 0..i-1:                                    // signed test i > 0
          rolling = (rolling + rolling) ^ ((u32)(product[j] + key[j]) * 0x01010101)
          hash += rolling
  return hash
  ```

### Key check 0x0020CED0 (cdecl, no args; caller: the solver, once, while flag 0x00396A20 is 0)
- Data: key word 0x0029FE84 = 0x6F464AB9 (non-zero: the game takes path 1); pointer
  0x002D6F3C -> 0x0029FE88 "SHINYMATRIX2"; .rdata 0x002BA0C8 = 0x0102F7FE (read from
  memory, not an immediate); .rdata 0x002BA0CC = "PC".
- Path 1 (key word != 0): `if (keyWord == hash(*0x002D6F3C)) flag = 1; else
  error(0x002BA160 "Havok client keycode is invalid ... keycode.cpp ...")`.
- Path 2 (key word == 0, evaluation key): `now = 0x00211E60()`; find the first '-' (string
  end -> error), then the next '-' (end -> error); the text between must equal "PC" char by
  char (`c == 0 || d == 0 || c != d` -> error, d read from 0x002BA0CC + index; loop skipped
  when empty); then 8 letters after the second '-': `code = sum((q[k] - 'A') << 4*(k-1))`,
  k = 1..8 (k=8 compiled as `(c << 28) - 0x10000000`), `code ^= *(u32*)0x002BA0C8`;
  `expiry = code - code % 86400` (signed idiv); valid if `expiry > now && expiry - now <
  15552000` (signed; 180 days), else error(0x002BA0E8 "Havok evaluation key has expired or
  is invalid ..."). Valid sets byte 0x00396A20 = 1.
- Error report: 0x00182D00 (cdecl, 1 arg, part 1's hkError.cpp).
- Three separate error call sites (0x0020D00D, 0x0020D01C, 0x0020D02C) differ only in which
  registers they pop; one call in C.

### time 0x00211E60 / 0x00211E6B
- 0x00211E60: `push 0; call 0x00211E6B; add esp, 4; ret` -> `return time(NULL)`.
- 0x00211E6B is LIBCMT `time` (KeQuerySystemTime, minus 116444736000000000, `__aulldiv` by
  10^7, store through the argument if non-NULL). **Planned binding (not yet added):**
  `extern "C" long time(long* timer);`, row `_time	0x00211E6B	...` in
  config/symbols.d/hkSolve.tsv; do not reconstruct 0x00211E6B (port/libc provides `time`).
  Inventory bounds of 0x00211E60 are correct (0x00211E60-0x00211E6A); no override needed.

### Solver 0x0020D040 (cdecl, 4 args, returns int 0/1; caller: solver step 0x001B5D30)
- Inventory bodies are correct: 0x20D040-0x20EAFB, 0x20EB00-0x20EC08, 0x20EC10-0x20EDA1. The
  three jump tables are data after the code and are not Ghidra functions (no not_functions
  row needed): 0x0020EDA4 (17 dwords, main schema switch, index = signed byte, `ja` to
  0x20D0B4 for > 16: the default re-dispatches the same byte, i.e. an infinite loop / compiled
  out assert), 0x0020EDE8 (7 dwords, switch at 0x20E7FB), 0x0020EE04 (8 dwords) with the byte
  index table 0x0020EE24 = 00 01 02 03 04 02 02 05 06 04 04 02 04 02 07 07 07 (switch at
  0x20EC1C). 0x0020EDA2 is `mov edi, edi` padding.
- Prologue: `and esp, -16; sub esp, 0xB4`. If byte 0x00396A20 == 0: call 0x0020CED0; if still
  0 return 0. Normal end (0x20ED96) returns 1.
- Arguments as the step 0x001B5D30 passes them: arg0 = solver info (its own arg1; +4, +8,
  +0xC, +0x10 floats (tau / damping-like factors), +0x1C iteration count, loop skipped to
  0x20EBF1 if <= 0); arg1 = schema stream in the hkSolverBuffer (instance 0x003969EC) region 3,
  terminated by the dword 0x400 the step writes (type byte 0); arg2 = buffer start
  (accumulators: type byte 2, a 0x80-byte zero accumulator for the fixed body, then one per
  motion built by motion slot 3, type byte 3 at the end); arg3 = the impulse array the step
  zeroes (info+0x18 dwords).
- Schema record header (0x18 bytes): +4 Jacobian pointer, +0xC accumulator A, +0x10
  accumulator B; the row records that follow are typed by their first byte.
- Accumulator layout (from the impulse code): +0x10 linear velocity, +0x20 angular velocity,
  +0x30 inverse mass (w) / inverse inertia (xyz).
- Jacobian row (0x30 bytes): +0 linear, +0x10 angular A, +0x20 angular B; w lanes: +0xC rhs,
  +0x1C / +0x2C effective-mass terms (2-row coupling uses +0x2C, +0x5C and schema +4).
- Velocity along a row: SSE `((linA - linB) * lin) + (angA * jA + angB * jB)` summed as
  `(v1 + v0) + v2` (shufps 0x55 / 0xAA, addss).
- Impulse application (SSE): `imA = splat(x) * accA.invMass`, `imB = splat(x) *
  accB.invMass`; `accA.lin += splat(imA.w) * lin`, `accB.lin -= splat(imB.w) * lin`,
  `accA.ang += imA * jA`, `accB.ang += imB * jB`.
- Impulse scalar math is x87 (53-bit): `r = rhs * info[4] - dot * info[8]` (or info[0xC]),
  times effective mass, stored rounded to float for the SSE splat, but the **unrounded** x87
  value is added into the impulse accumulator (`fadd [edi]; fstp [edi]`). Some cases round
  intermediates to float (`fstp [esp+k]`) and keep others on the stack: copy each exactly.
- Compares against 0.0f (0x0027ECCC): `test ah,0x41; jne skip` = `if (x > 0)`;
  `test ah,0x41; jp` = taken for `x > 0` **or NaN** (write `!(x <= 0)`).
- Cases read so far (by jump target): 1 -> 0x20D0A0 (next schema header); 3 -> 0x20D0C6
  (2-row coupled unilateral pair, loops while next type == 3, stride 0x60 Jacobian / 8 bytes
  impulse); 2 -> 0x20D697 (single unilateral row, loop while type == 2, stride 0x30 / 4); 8 ->
  0x20D8FB (two coupled rows plus an angular row, `fsqrt` friction-cone clamp against schema
  +0xC, scales the three stored rhs/w terms in place, stride 0x80 Jacobian / 0xC impulse /
  0x18 schema); 7 -> 0x20DC32 (started). Unread: 0 (0x20E7C0, end: the second phase with the
  7-way switch), 4 0x20E082, 5 0x20E63E, 6 0x20E33F, 9 0x20DE96, 10 0x20DF8E, 11 0x20E480, 12
  0x20E155, 13 0x20E221, 14 0x20E7A6, 15 0x20E768, 16 0x20E78D, and the final pass from
  0x20EBF1 (accumulator walk with the 8-way switch; calls 0x0020CC20 / 0x0020CC30 and
  writes per-body results).

## Inferred
- 0x0020CED0 is Havok's keycode check (string names keycode.cpp); 0x0020CC40 the keycode
  hash. The game ships a full licence key, so path 2 (evaluation expiry) never runs in game.
- 0x0020D040 is the iterative constraint solver (hkSolve-like): phase 1 iterates the schema
  stream info+0x1C times applying impulses, phase 2 writes the results back.

## Hypotheses
- The 0x18-byte schema header is a "goto next body pair" record; type 0 (dword 0x400) ends
  the stream. Names of the solver info floats are unknown.

## Remaining (all addresses)
0x0020CC20, 0x0020CC30, 0x0020CC40, 0x0020CED0, 0x0020D040, 0x00211E60 (and the
config/symbols.d/hkSolve.tsv row for `_time` 0x00211E6B). The disassembly dumps are in the
scratch area, subdirectory hkSolve/ (solver.asm, step.asm).
