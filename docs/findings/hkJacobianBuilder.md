# hkJacobianBuilder (0x0020EE40-0x002103AD)

File: src/havok/hkconstraintsolver/hkJacobianBuilder.cpp (library code, no RTTI, no strings).

## Status

VALIDATED (7, all at 100% coverage):

| Address | Function | Seeds |
|---|---|---|
| 0x0020EE40 | hkJacobianSchema_writeHeader_0020EE40 (cdecl 4) | 64 |
| 0x0020EE80 | hkJacobianBuilder_angularRow_0020EE80 (cdecl 3) | 96 |
| 0x0020EFD0 | hkJacobianBuilder_angularRows_0020EFD0 (cdecl 3) | 96 |
| 0x0020F160 | hkJacobianBuilder_angularRowHalf_0020F160 (cdecl 3) | 96 |
| 0x0020F2C0 | hkJacobianBuilder_ballSocket_0020F2C0 (cdecl 6) | 96 |
| 0x0020F540 | hkJacobianBuilder_linear3_0020F540 (cdecl 4) | 96 |
| 0x0020F740 | hkJacobianBuilder_contact_0020F740 (cdecl 6) | 320 |

No function overrides needed (the inventory's bodies are right; 0x0020F740 runs to the
`ret` at 0x002103AD). Nothing skipped. No shared header changed (all declarations are local).

## Observed: common layouts

- **Accumulator** (`hkJbAccumulator`, 0x80 bytes, name hypothesis): +0x0C byte flag (non-zero:
  the body's rotation is not applied, the direction is stored as is), +0x30 inverse inertia xyz /
  inverse mass w, +0x40 centre of mass, +0x50/+0x60/+0x70 rotation columns, applied as
  `(c0*x + c1*y) + c2*z` (SSE, hkRotateDir order).
- **Input** (`hkJbInput`, the buildJacobian slots' first argument): +0 body A, +4 body B, +8 f32
  (0x0020EFD0 multiplies it with its data's +8 into the schema), +0xC tau (scales every right-hand
  side), +0x10 / +0x18 / +0x1C read by the contact builder only (see below).
- **Output** (`hkJbOutput`): +0 the next Jacobian row, +4 the next schema word; every builder
  advances both.
- **Linear row** (0x30): +0 direction (w: right-hand side), +0x10 angular part of A = M_A (rA x d)
  (w: effective mass = 1 / D), +0x20 angular part of B = M_B (d x rB) (w: D), where
  D = ((mA + mB) + 2^-23) + sum((angA*angA)*invA + (angB*angB)*invB) is summed on the x87 stack
  (53-bit) and rounded only at the two stores; the SSE lane sum is `z + (y + x)`. The ball-socket
  builders load mB first (`fld mB; fadd mA`): same value (x87 addition is commutative, NaN too).
- **Angular row** (0x20): +0 M_A axis (w: 1 / (sum + 2^-23)), +0x10 M_B (-axis) (w: right-hand
  side). The negation is `xorps` with the sign mask (hkQuadNeg).
- **Schema words**: byte 0 = the record's type (the solver's switch index), byte 1 = the record's
  size in bytes, byte 2 unknown. Header 0x00011801 (0x18 bytes: Jacobians, runtime data, body A,
  body B, runtime size), 0x00030402 contact row, 0x00050803 two coupled contact rows (+ one float),
  0x00051407 friction pair (0x14), 0x00061808 friction pair + angular friction row (0x18),
  0x0004040C one angular row, 0x00040809 angular row + float, 0x0004100A angular row + 3 floats,
  0x0003040D linear (ball-socket) row.

## Observed: the builders

- **0x0020EE40**(in, out, runtime, size): the schema header; callers pass size 8 (0x001ADBB0).
- **0x0020EE80**(data, in, out): data = {a (+0), b (+0x10), axis (+0x20)}; one angular row; B
  w = -(((b.z*a.z) + (b.y*a.y)) + (b.x*a.x)) * tau (x87, fchs last); schema 0x0004040C.
- **0x0020EFD0**(data, in, out): data = {axes, 8-byte targets (float at +4), f32 +8, count +0xC},
  count, axes and targets read once; per axis an angular row, schema {0x00040809,
  in+8 * data+8}, B w = target * tau.
- **0x0020F160**(data, in, out): data = {axis, f32 +0x10, +0x14, +0x18}; one angular row; with
  n = -tau (fchs of the loaded float): schema {0x0004100A, n*d10, n*d14, 0.5f}, B w = n*d18, then
  A w halved (`fld [row+0xC]; fmul 0.5`: the stored float).
- **0x0020F2C0**(transformA, transformB, pivotA, pivotB, in, out): world pivots
  `(c0*x + c1*y) + (c2*z + t)`, then three rows along the x, y, z rows of 0x002E47C0 (.data,
  read every row): rA = pA - comA, rB = pB - comB, w = ((pB - pA) . axis) * tau; schema 0x0003040D.
- **0x0020F540**(pointA, pointB, in, out): the same from world points (re-read for every row).

## Observed: the contact builder 0x0020F740

Arguments (from the caller 0x001B6260, slot 9 of vftable 0x002B33C4: `call 0x20F740` with
`this->m_34, this->m_38, this->m_90, &this->m_50, arg0, arg1`, `add esp, 0x18`):
points (hkContactPoint array, 0x20 each: position with the distance in w, normal), numPoints,
properties (hkArray data at +0x90, 0x1C bytes each), runtime (+0x50, 0x40 bytes), in, out.

1. invN = (f32)(1 / n) (fild, fdivr). Header {0x00011801, Jacobians, **properties**, A, B, 0x1C}.
2. Per point i: a linear row along the normal through the position. Two x87 sums run over the
   whole loop: S8 += props.m_08, S0 += props.m_00. Right-hand side (x87; f32 where the original
   stores):
   `d = f32(w - p14)`, `e = f32(-p04 - d)`, `t = p14 * -0.05` (unrounded, 0xBD4CCCD0),
   `s = t < in.m_10 ? f32(t) : in.m_10` (NaN: in.m_10), `u = f32(s + p14)`, `r = d - s`;
   if `(2s + 0.001) < e`: `u = f32(u - e)`, `r += e`; if `|r| < 1e-10`: r = 0;
   `props.m_14 = u < 0 ? u : 0`; row w = f32(-(r * tau)).
   Schema 0x00030402, or when props +0x18 (u16) is non-zero: the previous word becomes 0x00050803
   and this word holds the 2x2 inverse's off-diagonal: with k = sum of the rows' coupling
   ((angA_i*angA_p)*invA + (angB_i*angB_p)*invB + (mA*nn + mB*nn), lanes z + (y + x)),
   kq = k * in.m_18, det = Dp*Di - kq*kq, inv = 1/det (unrounded):
   prev D = f32(inv * Di), this D = f32(f32(inv) * Dp), word = f32(-(f32(inv) * kq)).
3. F = S0 * (S8 * invN). If !(F > 0): return (out = after the normal rows).
4. The friction normal N: points[0].normal if invN^2 * |sum normals|^2 > 0.9999; else the sum
   normalised (rsqrtss + one Newton step) if |sum|^2 > 0.1; else points[0].normal, replaced by
   (0, 1, 0, 0) with F = 0 when its length^2 < 0.9.
5. Tangents in the runtime data: t1 = t0 x N (runtime +0x30) until |t1|^2 > 0.001; otherwise
   F = 0 and t0 (+0x20) is rebuilt from N: s = the smallest |component| (|y| < |x| picks y,
   else x; z only when strictly smaller than that), (i0, i1) = (y, z) / (x, z) when s is x / y,
   and (x, y) or (y, x) when z replaced y or x: t0[s] = 0, t0[i0] = N[i1], t0[i1] = -N[i0]; loop. Then t1 normalised (rsqrtss + Newton),
   t0 = N x t1.
6. Two friction rows along t0, t1 through the mean position P = invN * sum positions (SSE);
   w = runtime.m_08 * tau / runtime.m_10 * tau. Their coupling k (as above, unscaled):
   F *= in.m_1C, det = D1*D0 - k*k, row0 D = f32(inv * D1), row1 D = f32(f32(inv) * D0);
   schema {0x00051407, &runtime.m_04, f32(-(f32(inv) * k)), f32(F), 8}. Return if n <= 1.
7. If runtime flags bit 2: radius = mean |position - P| (sqrtss per point, accumulated in the
   f32 at runtime +0x1C), the unrounded `invN * sum` is compared: < 1e-6 returns (type 7 record
   stays, flag kept); else the flag is cleared (`while` loop compiled with a re-test).
8. An angular row about N (A: M_A N, B: M_B (-N)); A w = f32(f32(1 / (sum + 2^-23)) * (1/r)),
   B w = runtime.m_18 * tau; the schema word becomes 0x00061808 and the radius is appended.

Constants: 0x002BA224 / 0x002BA21C 2^-23, 0x002BA22C -0.05000001, 0x0027F138 0.001,
0x002B3074 1e-10, 0x002BA230 0.9999, 0x0027EAE0 0.1, 0x002828EC 0.9, 0x0027F17C 1e-6.

## Inferred / hypotheses

- 0x0020F740 is the contact constraint's Jacobian builder: per-point non-penetration rows,
  2D friction (type 7) with an optional rolling/twist friction row (type 8). The friction limit
  F (mean of m_08 times the sum of m_00) suggests m_08 = friction coefficient and m_00 = the
  impulse applied in the last step (hypothesis). runtime +4 is where the solver keeps the
  friction state (the schema points to it).
- The names of the other builders (angular rows, limit "half", ball socket, linear3) describe
  their output only.

## Port notes

- rsqrtss (twice in 0x0020F740: the normal sum and t1) is written `__builtin_ia32_rsqrtss` with
  one Newton step; the port computes rsqrtss exactly (port/libc), the harness emulates the real
  instruction, so Mac tangents differ in the last bits from the Xbox.
- sqrtss (the radius) via `__builtin_ia32_sqrtss`; x87 expressions are double in the port.

## Harness notes

- Every pointer the code reads with `movaps` must be 16-byte aligned (points, runtime,
  accumulators, Jacobians): pokes build all structures at fixed aligned addresses.
- Consistent scenarios are chosen per argument: each argument is a `{...}` list of pre-poked
  structures (fixtures c_points, c_props, c_runtime, c_ins, c_bodies, c_outs, b_*), because
  independent pokes cannot keep the components of one vector together.
- Floats in pokes are hex bit patterns (an integer 1 is a denormal, not 1.0f).
- `hkJbNegate` (empty asm on the x87 value, dropped in the port) keeps clang from folding fchs
  into a multiply, which flips the sign of a NaN result (seen with NaN point data).
- The data covers the compare equalities (2s + 0.001 = e, |r| = 1e-10, u = -0.0), NaN in
  in.m_10 / tau / point data / tangent, ties in the rebuild, a mean radius whose f32 rounds up to
  1e-6 while the exact product is below (a = 0x35C9539B, three points), and a cancelling error
  (1 + 3*2^-55 - 1) for 0x0020EE80's summation order.
- Mutations that fail (--no-record): unrounded/rounded det inverse, lane-sum order, radius compare
  on the stored value, every `<`/`<=` swap, the negation barrier (0x0020EE80, 0x0020F740),
  r rounded early, F rounded before m_1C, header fields swapped, transform association, pA/pB
  swapped, masses rounded early, A w not halved, `-(tau*x)` for `(-tau)*x`.
  Equivalent for all finite inputs (not distinguishable): (mA + mB) + eps vs mA + (mB + eps)
  (exact in 53 bits for realistic exponents) and the operand order of the coupling products.

## For the solver (hkSolve) and 0x001B6260

- 0x001B6260 calls `hkJacobianBuilder_contact_0020F740(const hkJbContactPoint* points, int n,
  hkJbContactProperties* props, hkJbContactRuntime* runtime, const hkJbInput* in,
  hkJbOutput* out)` (cdecl; mangled name in the validation results).
- Per contact record the solver sees: header (6 words), n contact words (types 2/3), then
  optionally the friction record of type 7 (5 words) or 8 (6 words); Jacobians: n * 0x30, then
  2 * 0x30 (+ 0x20 for type 8).
