# Matrix, Perlin and Quaternion (`0x001100F5`–`0x00112C56`)

Sources: `src/unknown/Matrix.cpp` (45 functions), `src/unknown/Perlin.cpp` + `Perlin.h`
(2), `src/unknown/Quaternion.cpp` (6); types in `src/unknown/VectorMath.h`. All 53
functions VALIDATED. File names are descriptive; the directory is probably
`Z:\M3\Code\SU\sumath` (hypothesis, see VectorMath.md).

## Bounds

- **observed** `0x0010FDBD`–`0x001100F4` is not matrix code: HSV→RGB returning a
  (r, g, b, 1) colour by value (`0x0010FDBD`), a colour from packed `0xRRGGBBAA`-style
  bytes / 255 (`0x0010FEA4`, thiscall), RGB→HSV (`0x0010FF00`), a powf wrapper
  (`0x0011000B` → `0x0004CA2D`), a truncating fmod (`0x00110024`), a Gaussian with
  e = 2.71828 (`0x00110045`) and a 4-float constructor (`0x001100C5`). Their callers
  are SG/particle code; `0x001100C5` builds static (0, 0, 0, 1) and (0.3, 0.3, 0.3, 1)
  colours in `0x0017692E`. **inferred** a colour / scalar-math file (or two) between
  the SX2 rigid-body code (ends `0x0010FDBC`) and Matrix.cpp; not reconstructed here.
- **observed** Matrix.cpp starts with the row constructor `0x001100F5` and ends at
  `0x00112720`; Perlin `0x00112721`–`0x0011283C`; quaternions `0x0011283D`–`0x00112C56`
  (VectorMath.cpp follows). The `.rdata` constants used only by these files are in
  the same order: e (`0x0029FEBC`, colour file), 2π/4096, 1/4096, 4096 (`0x0029FEC0`–C8,
  Matrix), 2/32767 (`0x0029FECC`, Perlin), then VectorMath's sine-table double.
- **observed** `.bss`: the identity matrix `0x0030BF80` (`.CRT$XCU` slot `0x002CD158` →
  `0x00219217`, the slot before VectorMath's MatrixTransform `0x00219294`), then a
  12-byte value at `0x0030BFC0` that nothing writes (a zero Vec3 read by ~20
  functions, e.g. `0x000BB7AD`, `0x0015FBEC`), then VectorMath's `0x0030BFD0`.
  **open** which of Matrix/Perlin/Quaternion/VectorMath owns `0x0030BFC0`.
- **hypothesis** Perlin and Quaternion are separate files (Matrix < Perlin < Quaternion
  < Vector… alphabetical); they could also be one file.

## Mat4 (row-major, rows 0-2 = axes, row 3 = translation)

- **observed** Constructors (return this): rows `0x001100F5` (copies each row with the
  out-of-line Vec4 copy `0x00038C0C`), copy `0x0011012B`, (axis, degrees) `0x00112698`.
  `0x001101ED` copies 16 dwords and does **not** return this: it is the assignment
  (`void operator=`), used by 121 call sites (SX3Player, SXCamera). The default
  constructor is empty (inline).
- **observed** Two products with identical per-element association orders:
  member `SetProduct` (`0x00110252`, this = a·b) and free `Mat4_Multiply`
  (`0x00110F9A`); `Multiply`/`Concatenate` (`0x001105E4`/`0x0011209F`) copy this first
  and use one each. Orders differ per element (e.g. m[0] = ((a0·b0 + b8·a2) + a1·b4) +
  a3·b12); reproduced exactly (`MultiplyInto`).
- **observed** Several transforms have separate code for `in == out` with a different
  association order (`0x00110BEC`, `0x00110D22`, `0x00111D73`, `0x00111E88`); the other
  path re-reads `in` after each store (tests use aliasing and overlapping pointers).
- **observed** `SetTranslation` (`0x00110A64`) also sets m[15] = 0. `SetRigidInverse`
  (`0x0011068E`) writes the translation (0 − row·t) before transposing in place
  (an in-place call gives a wrong rotation: m[1] is overwritten before m[4] reads it).
- **observed** `SetInverse` (`0x00110783`): Gauss-Jordan with partial pivoting
  (`(float)fabs` via the CRT, `>` so the first largest wins), returns false when a pivot
  column is zero (this is then partly reduced); sets column 3 to (0, 0, 0, 1).
- **observed** Rotation senses differ: `Mat4_RotationX/Y/Z` (`0x001117EC`…) and the
  Euler builders `0x0011198B`/`0x00111B6F` (Rx·(Ry·Rz), radians or 1/4096 turns) put
  +s at m[6]/m[8]/m[1]; `SetAxisRotation` (`0x00110AD3`, axis letter, any case) and so
  `SetRotationDegrees`/`SetEulerDegrees` use the transposes. RotationY/Z negate with
  `-s` (fchs), RotationX and all inline matrices with `0 - s` (differs for s = +0).
- **observed** `SetRotationDegrees` (`0x0011253F`): degrees·(1/180)·π on the x87 stack;
  sin gets the unrounded value, cos the float-rounded one (as VectorMath's 0x00112E7C).
  `YawDegrees` (`0x00110A90`): atan2(m[8], m[10]) (`0x00027528`)·0.3183099·180, x87.
- **observed** `LookAt(eye, target, up)` (`0x00111F9D`): row 2 = unit(eye − target)
  (SetDirection is called as (target, eye)), row 0 = up × row 2 normalized, row 1 =
  row 2 × row 0, row 3 = eye.
- **observed** `NormalizeColumns` (`0x001121A1`): the third reciprocal stays on the x87
  stack (the first two are rounded to float). `Orthonormalize` (`0x00112280`) is what
  SX3Player calls on actor+0x40 (declared there as `ActorSub40_Reset_00112280`;
  **inferred** actor+0x40 is a Mat4).
- **observed** `Mat4Packed` (0x20 bytes): 9 shorts = 3x3 · 4096 (truncated with
  cvttss2si), 2 bytes not written, translation at +0x14 (`0x001123B0`/`0x00112487`).
- **observed** `MirrorZ` (`0x00112589`): this = F·this·F, F = diag(1, 1, −1, 1), each F
  built as identity then m[10] = −1 (**hypothesis**: handedness conversion).

## Perlin (0xD00 bytes)

- **observed** `SoGlo\particleMain.cpp`'s init (`0x00137D14`) allocates 0xD00 bytes,
  calls `Init(100)` and labels it "Perlin" (`0x00023ECD`, empty in this build);
  `0x0015C59C` calls `Init(0x1F9)` on an embedded one. `Init` ignores its argument:
  perm[i] = i, 256 rand-driven swaps, then three 256-float tables
  rand()·(2/32767) − 1 (interleaved per index).
- **observed** `Noise1` (`0x001127C4`) uses only the first gradient table and not the
  permutation: i = __ftol2(floor(x)), t = x − i (float), a = g[i&255]·t (float), then
  on the x87 stack a − (a − (t − 1)·g[(i+1)&255])·((3 − 2t)·t·t), returned unrounded.

## Quaternion (x, y, z, w)

- **observed** `SetAxisAngle(angle, axis)` (`0x0011283D`): half on the x87 stack, axis
  multiplied by sin's unrounded ST0; `Quat(axis, angle)` (`0x00112C3D`) swaps the
  arguments into it. `Quat(const s16*)` (`0x00112BEA`): shorts · 3.0518509e-5.
- **observed** `ToMatrix` (`0x00112885`) writes only the 3x3 part, s = 2/|q|² or 1 when
  |q|² == 0 (NaN takes 2/n); it differs from VectorMath's `Mat4_FromQuat` (`0x00113ECA`)
  in product operand orders and the zero case. `Multiply` (`0x001129D7`) reads all
  inputs before writing. `Rotate` (`0x00112AB9`) returns a Vec3 by value (q·v·q*).

## Reconstruction notes

- Clang vectorized `Quat::Multiply` and turned subtractions into additions of negated
  products, flipping NaN signs; empty `asm` statements keep the components scalar.
  Other vectorized code (SetInverse, LookAt, Orthonormalize) is lane-wise identical.
- `Perlin::Noise1` calls `__ftol2` through a small inline-asm helper (see harness notes).
- `Quaternion.cpp` declares the CRT sin as returning x87 (asm label `_sin`) because the
  original multiplies its unrounded ST0.
- Shared header changes: Mat4/Quat got their constructors, `operator=` and methods
  (renamed from VectorMath's address-suffixed declarations), `Mat4Packed`, the free
  functions and `g_mat4Identity`; VectorMath.cpp's four uses were renamed and its
  MatrixTransform constructor now constructs `matrix` with the row constructor. All 45
  VectorMath, 7 SX3Collide and 82 SX3Player functions re-validated; SX3Player now uses
  `Mat4` instead of its local `Matrix_001101ED`.

## Tests

- Fixtures mix ±2^35/±2^31 with small full-mantissa values so that sums cancel; plain
  "simple" values (0, ±1, 0.5, 8192, …) rarely expose association changes in sums of
  squares (simulated: 0.07 % per seed vs 12 % with values like 1.1, 1/3, 0.99999994).
- Mutants rejected: association order of products/transforms (one element per
  function), `0 - s` vs `-s`, x87 vs float rounding (NormalizeColumns, Noise1, the
  degree/half-angle chains), sin/cos argument rounding, pivot tie rule, aliasing order
  in SetRigidInverse and the overlapping Vec4 transform, wrong cross-product terms,
  SetDirection argument order. Survivors were exact equivalents only.

## Harness limitations hit

- **x87 control word**: Unicorn starts with FPCW = 0 (all exceptions unmasked, PC = 0)
  but computes at 64-bit precision until an `fldcw`. (1) The CRT `floor` sees the
  precision exception unmasked and raises STATUS_FLOAT_INEXACT_RESULT through XAPI, so
  it cannot be executed. (2) Clang's inline x87→integer conversion reloads the saved
  CW (0) and from then on the emulator rounds x87 arithmetic to 24 bits, while the
  original (which calls `__ftol2`, no `fldcw`) keeps 64 bits. Suggested fix: start
  every run with FPCW = 0x027F (the Xbox CRT's default) applied through `fldcw`.
- CRT `fabs`/`sqrt` with NaN or infinity go into `__handle_qnan1` → RaiseException,
  which the harness cannot run; tests that execute them avoid NaN. A run where both
  versions crash the same way counts as a pass, so the original's outcomes were
  checked separately (all normal returns).
- Call arguments stored into reused stack slots (`fstp qword [esp]` with no pushes,
  e.g. every sin/cos call after the first) are compared as 0 words; tests execute the
  CRT sin/cos instead (QEMU's fsin returns double-precision values, so x87-vs-double
  rounding of their results cannot be observed).
- `use=` is limited to 8 fixtures per spec ("fixtures nested too deeply" counts every
  use); repeated `PON_FIXTURE` lines with one name work around it.
