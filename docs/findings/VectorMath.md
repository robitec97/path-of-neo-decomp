## Vector math (Vec3 helpers), `0x00112C57`–`0x00114856`

- **observed** One run of 45 functions (7,168 bytes, no gaps between Ghidra
  bodies) of free and member vector functions: angles in degrees (acos via
  `0x00023F1D`, 57.2957763671875f), Vec3 lerp / unit lerp, add/sub/scale,
  x87 dot / length² / distance², cross, segment distance, plane–segment
  intersection, Vec2/Vec3 normalize, look-at matrices from a direction,
  quaternion → matrix, sphere / cone / segment / triangle tests, 2D line
  intersection, a 1280-entry sine table and a "matrix + rotation" transform
  (constructor + update). Reconstructed in `src/unknown/VectorMath.cpp`
  (types in `VectorMath.h`, Vec2/Vec3 in `Vec3.h`).
- **observed** Preceded by thiscall quaternion methods on a 16-byte (x, y, z, w)
  (`0x0011283D` axis-angle with sin/cos of angle·0.5, `0x00112885` → 3x4
  matrix, `0x001129D7` product, `0x00112AB9` rotate vector, `0x00112BEA` from
  shorts / 32767, `0x00112C3D` constructor), which follow Perlin-noise code
  (`0x00112721` permutation table from rand, `0x001127C4` 1D noise with floor)
  and the 4x4 matrix methods (`0x001100F5`…`0x001126B2`). Followed at
  `0x00114857` by SU_DataSet code (string compare for the data-set map,
  `0x00114872` `suDataSet::vf00`, `SU_DataSet_Registration.h` from `0x001148B5`).
- **inferred** File bounds: `0x00112C57` (first function after the quaternion
  methods; a static helper only called by `0x00112D1D`) to `0x00114856` (last
  byte before SU_DataSet). The order matrix → noise → quaternion → vectors
  matches alphabetical object order (M, N/P, Q, V…), and both globals of the
  run sit last in .bss before SU_DataSet's (`0x0030D428`): the MatrixTransform
  at `0x0030BFD0` (dynamic initializer `0x00219294`: `mov ecx, 0x30BFD0; jmp
  0x00113512`, right after the initializer of the identity matrix `0x0030BF80`
  and before SU_DataSet's) and the sine table at `0x0030C028`, in the same
  order as their functions. Splitting the run into several files cannot be
  excluded (the transform class sits in the middle).
- **hypothesis** The directory is `Z:\M3\Code\SU\sumath\` (other files refer to
  `z:\m3\code\su\sumath\..\SU_CommonFunctions.h`); the file name is unknown,
  hence `src/unknown/VectorMath.cpp`.
- **observed** Return conventions: `0x00113018` (`Vec3::XZ`), `0x0011302D`,
  `0x0011308C` and `0x001134DC` return a vector by value (hidden result
  pointer, returned in EAX; callers read through EAX). `0x00114096` and
  `0x0011473F` take Vec3/Vec2 structs by value.
- **observed** Float details reproduced: `0x001132C5`, `0x001132E8`,
  `0x00113376`, `0x00113E24` compute on the x87 stack; the three-term sums use
  different association orders per function (e.g. dot = (z + y) + x; the three
  edge tests of `0x0011432F` use (x+y)+z, (y+x)+z and (z+y)+x).
  `0x00112E7C` passes the unrounded radians to sin but the float-rounded value
  to cos. `0x00113E41` rounds the dot to double for sqrt, adds 1e-8f on the x87
  stack and divides by the float-rounded length. `0x0011308C` takes 0.5 when
  1 - y² is not > 0 (NaN included, MSVC `ja` skip). `0x001135B8` re-reads the
  scale m[7] while scaling rows 0-2, so m[7] becomes s² and row 2 is scaled by
  s² (as in the original). `0x00113512` sets the rotation to (1, 0, 0, 0),
  which `0x00110961` reads as x = 1 (a 180° turn about X), not identity.
- **observed** `0x00017DC0` is an identical copy of `0x001132E8`, and
  `0x000832F9` the XZ twin of `0x00112C57`; `0x0004CA81`/`0x0002DFFA` have the
  same shape as `0x001134DC` (matrix method returning a Vec3 by value).
- **complete** All 45 functions VALIDATED, re-validated after the harness fix
  that compares ST0 (see below); mutants for association order, x87-vs-SSE
  rounding, NaN branches and the sin/cos rounding are rejected. SX3Collide's 7
  functions (callers of the Vec3 helpers) still VALIDATED.

## Harness notes from this file

- **fixed (by coordinator)** `Machine.fp_top()` read Unicorn's `FP0`, the
  physical register R0, not ST0 (= R[TOP]); float/double return values were
  not compared before the fix.
- **observed** Float stubs never return NaN or infinity, so a comparison that
  differs only for a NaN callee result (e.g. `dist <= 0` vs `!(dist > 0)` after
  sqrt in `0x00114221`) cannot be distinguished. Running the CRT `sqrt`
  (`execute=0x001F91A8`) did not reach the positive-result path in emulation.
- **observed** LLVM forwards a callee's out-pointer to the sret slot
  ("call slot" optimization) for `Vec3 r = tmp; return r;`; copying field by
  field keeps the local as the original does (`0x001134DC`).
- **observed** All agents of one coordinator session share the same scratchpad
  directory; generic file names there (e.g. `addrs.txt`) get overwritten by
  other agents. Use a per-file subdirectory.
