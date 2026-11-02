# hkSolve (0x0020CC20-0x0020EE3F, plus 0x00211E60)

File: src/havok/hkconstraintsolver/hkSolve.cpp. Config: config/symbols.d/hkSolve.tsv (`_time`
0x00211E6B), config/names.manual.d/hkSolve.tsv.

## Status

| Address | Function | Status |
|---|---|---|
| 0x0020CC20 | hkJacobianAngularRow_0020CC20::next (this + n * 0x20) | VALIDATED |
| 0x0020CC30 | hkJacobianRow_0020CC30::next (this + n * 0x30) | VALIDATED |
| 0x0020CC40 | hkKeycode_hash_0020CC40 | VALIDATED |
| 0x0020CED0 | hkKeycode_check_0020CED0 | VALIDATED |
| 0x0020D040 | hkSolveConstraints_0020D040 (the solver, 7,511 bytes) | VALIDATED |
| 0x00211E60 | hkTime_00211E60 (`time(NULL)`) | VALIDATED |

0x00211E6B is LIBCMT `time` (bound by name; the port has port/libc/time.c). Nothing in the
range is reached only from exception funclets; nothing skipped.

## The licence keycode (observed)

- 0x0020CED0 (cdecl, no arguments; called by the solver while byte 0x00396A20 is 0).
  Key word 0x0029FE84 = 0x6F464AB9 (.data), key string pointer 0x002D6F3C -> 0x0029FE88
  "SHINYMATRIX2".
- Key word != 0 (the game): `flag = (word == hash(string))`, else error 0x002BA160 ("Havok
  client keycode is invalid", hkErrorReport 0x00182D00). **hash("SHINYMATRIX2") = 0x6F464AB9**
  (computed from the reconstruction's algorithm, scratch hash.py), so the game passes.
  `time()` is **not** called on this path; there is no date window.
- Key word == 0 (evaluation keys, never in this game): `now = time(NULL)`; the string must
  be `<anything>-<platform>-<8 letters>`; the platform text must be a prefix of "PC"
  (0x002BA0CC; the loop stops at the second dash, so "P" and "" pass too); the letters
  give the nibbles (`(c - 'A') << 4k`, OR, signed chars) of a time, XOR 0x0102F7FE
  (0x002BA0C8), rounded down to a whole day (signed `%`); valid if `expiry > now` and
  `expiry - now < 15552000` (180 days, signed). Else error 0x002BA0E8.
- Hash 0x0020CC40: both strings copied into zeroed 64-byte buffers (signed chars, at most
  64), weights {2,3,1,2,3,1,4,3,2,1,3,1,2,2,3,3} x 4, `x = (p[i] ^ k[i]) * 0x01010101`,
  `hash += (i even) ? x * w[i] : x / w[i]` (unsigned), and a rolling term
  `r = (r + r) ^ ((p[j] + k[j]) * 0x01010101)` added for every j < i (r starts 0xC18F77A2
  and is never reset).

**For the port (coordinator check):** the licensed path needs only the image's data: the word
0x0029FE84, the pointer 0x002D6F3C and its string, and "rigidbodysoftcloth" at 0x002BA0D0.
After the first solver call byte 0x00396A20 must be 1 and pon.log must show no "keycode"
error; the solver then returns 1 (the step 0x001B5D30 tests `eax == 1` before it writes the
results back to the bodies). The host clock does not matter.

## The solver 0x0020D040 (observed)

`int hkSolveConstraints_0020D040(info, schema, accumulators, impulses)`, cdecl, from the
solver step 0x001B5D30 (arguments: the step's own argument 1, the schema stream and the
accumulator list in the hkSolverBuffer, the impulse array the step zeroes). Returns 0 if
the keycode is not valid, else 1.

- info: +4 rhs factor, +8 velocity factor, +0xC rhs factor of friction rows (types 6-9),
  +0x10 factor of the right-hand sides written to the results, +0x1C iteration count
  (`<= 0`: only the results pass runs).
- Accumulator (0x80): +0 type (2 = body, 3 = end), +0x10 linear velocity, +0x20 angular
  velocity, +0x30 inverse inertia xyz / inverse mass w, +0x40 / +0x50 the velocities summed
  over the iterations (set in iteration 0, added later).
- Schema record: byte 0 type, byte 1 size, byte 2 category (for the right-hand-side pass).
  Type 1 header (0x18): +4 Jacobians, +8 results, +0xC body A, +0x10 body B, +0x14 result
  stride. The first record of the stream is treated as a header without a type test (all
  three passes).
- Rows (built by hkJacobianBuilder.cpp): linear + angular (0x30: linear, angular A, angular B;
  w lanes rhs +0xC, effective mass 1/D +0x1C, D = J M^-1 J^T +0x2C, replaced by the 2x2
  block inverse's diagonal for coupled rows) and angular (0x20: w lanes effective mass +0xC,
  rhs +0x1C).
- Per type (record size / Jacobian / impulses):
  2 (4 / 0x30 / 1) `r = rhs*f4 - v*f8; if r > 0: x = r*m`;
  3 (8 / 0x60 / 2) two coupled unilateral rows: `x0 = m00*r0f + r1*c`, `x1 = r0f*c + m11*r1`
  (rounded to float); both if both > 0, else row 1 alone with `r1*m1` if x0 <= 0 (taken for
  NaN), else / then row 0 alone with `r0f*m0` if > 0;
  4 (0x10 / 0x20 / 1) and 5 (0x10 / 0x30 / 1) `x = ((rhs - v) * m) * f4`, clamped to
  [+8, +4] as `x * (limit / x)`; type 5 steps with 0x0020CC30;
  6 (8 / 0x30 / 1) and 9 (8 / 0x20 / 1) friction: `x = (rhs*f12 - v*f8) * m`, if |x| > limit:
  `k = limit / |x|`, x and the row's rhs scaled by k;
  7 (0x14 / 0x60 / 2) two friction rows, circular limit: k = sqrt((f32)(max^2) / sum);
  8 (0x18 / 0x80 / 3) two friction rows + an angular one: k = max / sqrt(sum), the third
  impulse times record +0x14;
  10 (0x10 / 0x20 / 1) `lo = (rhs - s4) * s12 - v*f8` (compared unrounded, used rounded),
  else `hi = (rhs - s8) * s12 - v*f8` if < 0;
  11 (0xC / 0x30 / 1) both sides with the same v: `(rhs - s4)*f4 - v*f8 > 0` then
  `(rhs - s8)*f4 - v*f8 < 0`;
  12 (4 / 0x20 / 1) and 13 (4 / 0x30 / 1) bilateral: `x = (rhs*f4 - v*f8) * m`;
  14 callback `record[+4](jacobians, record + 8)` (cdecl), size from byte 1;
  15 (0xC) saves f4 / f8 and sets them from +4 / +8; 16 (4) restores them (the saved copies
  are reset from info at every iteration start);
  0 end of a pass: velocity sums, then the right-hand-side pass by category (1 header, 2 skip,
  3 one 0x30 row, 4 one 0x20 row, 5 two 0x30 rows, 6 two 0x30 rows + one 0x20 row, 0 end):
  `rhs = (f32)(rhs - v)`.
- Results pass (by type): rows' `{impulse (raw copy), (f32)(rhs * f16)}` at the header's
  result pointer with its stride; types 7 / 8 write to their own pointer (+4) and stride
  (+0x10); after type 8 the header's result pointer becomes 0 (a header always follows in
  real data); types 14-16 are skipped; 0 returns 1.
- Unknown types / categories make the original loop forever (compiled-out asserts):
  `hkSolve_hang` (the port traps instead).
- Velocity along a row: `z + (y + x)` of `(angA*jA + angB*jB) + (linA - linB)*lin` (SSE).
  Impulse: `imA = splat(x) * invA`, `linA += splat(imA.w) * lin`, `linB -= splat(imB.w) * lin`,
  `angA += imA * jA`, `angB += imB * jB` (that order). Scalars are x87 (53-bit), rounded at
  the original's stores; impulses are applied with the rounded value and accumulated with
  the unrounded one (`fadd [imp]; fstp [imp]`).
- Compares (0.0f at 0x0027ECCC): `test ah,0x41; jne` = skip unless `x > 0`; `test ah,0x41; jp`
  = taken for `x > 0` or NaN; `test ah,5; jp` = skip unless `x < 0`.
- Code layout (no behavioural effect): case 3 exists twice (the second copy falls into case
  8), the right-hand-side pass's pair case twice (the second falls into the triple case), and
  several cases jump straight to the header case when the next type is 1.

## Inferred / hypotheses

- The record types match a sequential-impulse (projected Gauss-Seidel) solver. Confirmed by
  the builders (hkJacobianBuilder.md): the contact builder 0x0020F740 writes 2 (0x00030402, one
  contact point), 3 (0x00050803, a point coupled with the previous one: the word after it is
  the 2x2 inverse's off-diagonal), 7 (0x00051407, friction pair: results pointer = runtime
  +4, coupling, friction limit, stride 8) and 8 (0x00061808, + the angular friction row and
  the radius); its header's results are the contact properties (stride 0x1C). 12 / 13 come
  from the angular / ball-socket builders (0x0004040C, 0x0003040D), 9 / 10 from 0x0020EFD0 /
  0x0020F160 (0x00040809, 0x0004100A). 4 / 5 / 6 / 11 have no builder in this range (other
  constraint types). Names of the types and info fields are hypotheses.
- The right-hand-side pass after each iteration turns velocity errors into position-like
  errors for the next iteration; its role is inferred only from the arithmetic.

## Harness notes

- One test drives the whole solver: four constraints over four accumulators (the fixed
  body's first), every record type, all case-to-case transitions of the duplicated code,
  rows sharing one Jacobian block at 0x40400000, iteration counts -1..3, a NaN coupling in the
  last constraint, and the keycode flag poked / set by the stubbed check
  (`out=0x0020CED0:*0x00396A20`). Fixture lines are generated (scratch gen.py).
- Inputs must keep the iteration stable (small inverse effective masses, unit-scale
  directions): with large values the velocities reach inf / NaN after one iteration and the
  later iterations compare nothing useful (a mutation of the `+=` velocity sum passed then).
- The accessors run for real (`execute=0x0020CC20,0x0020CC30`).
- Mutations that fail: NaN handling of the case-3 row-1 test, the float rounding of type 7's
  limit, compare-unrounded vs rounded in type 10, the clamp formula of type 4, the coupling
  term rounding in type 3, the second side's velocity in type 11, accumulating the rounded
  impulse in type 6, the horizontal-sum order. Mutations that pass (equivalent in practice):
  rounding type 8's limit to float before the compare, doing the right-hand-side update in
  float (double rounding differs only in rare cases), dropping `out = 0` after type 8 (a
  header follows in the test, as in real data).

## Port

- Port check (2026-11-02, `PON_PORT_BUILD=~/tools/pon-port/agents/hk-solver`, full build): all six
  functions (and the seven of hkJacobianBuilder.cpp) are in table.tsv; none in stubbed.txt or
  table_missing.txt.
- The solver has no rsqrtss; its x87 math (53-bit on the Xbox) is computed in double in the
  port (same precision; `hkFsqrt` is `sqrt`). Unknown record types trap in the port
  (`__builtin_trap`) instead of the original's endless loop (the port drops empty asm
  statements, which would leave a loop the optimiser may delete).
- `hkTime_00211E60` calls port/libc's `time()`. The first build with it failed in the host:
  port/host/crt/crt.c defined `w2c_pon_pon_crt_time` returning s32 where wasm2c declares u32
  (the import appeared only once a caller existed); crt.c was changed to u32 at 22:37 (not by
  this agent), after which the build succeeds. Only the evaluation-key path calls it.
