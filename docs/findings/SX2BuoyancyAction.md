# SX2BuoyancyAction.cpp (`0x000FB6FA`–`0x000FC686`)

Source: `src/Matrix/Shared/havok/SX2BuoyancyAction.cpp/.h` (name after the
class, hypothesis). 13 functions, all VALIDATED. See SX2ActorBody.md for the
file-boundary method.

## Translation unit

- **observed** `.rdata` `0x0029ED74`–`0x0029EDD3`: the per-file Havok constants,
  the two vftables (`0x0029ED98`, at +8 `0x0029ED84`), then 1/24, -1/12, -1/6,
  1e-8, -1e-5, 0.025, -0.025, 0.992. `.data` `0x002D63B0`–`0x002D660F`: a box as
  24 half-edges `{visit mark, end corner, next, prev, twin}` (6 faces of 4)
  and the 8 corner sign vectors. `.bss` `0x0030BBE4`–`0x0030BC33`: integration
  state (projection integrals P1/Pa/Pb/Paa/Pab/Pbb, face integrals
  Fa/Fb/Fc/Faa/Fbb/Fcc, axes A/B/C, T0, T1[3], the walk counter).
- **observed** The file starts with the out-of-line hkRigidBody
  setLinearVelocity / setAngularVelocity (`0x000FB6FA`/`0x000FB70B`: activate
  if needed, then motion slot 20/21), inlined in this file and called by
  SX2CharacterRigidBody. SX2CharacterController.cpp starts at `0x000FC687`.
- **observed** The deleting destructor `0x000FBDE9` and its thunk `0x000FBDE1`
  are shared (folded) with SX2FlagMovedAction and SX2KeyframeBodyAction;
  ~SX2BuoyancyAction is a `jmp` to ~hkUnaryAction (`0x000FBE11`).

## Behaviour

- **observed** Constructor (`0x000FB71C`, called by `0x0010CF1E`): adds itself to
  the body's world (dropping its own reference), then stores 1 / volume at
  `+0x30`, the volume being 8 × the product of the AABB maxima (half extents)
  of each child of a collection shape (type 10, AABB in the inverse of the
  child's transform at child `+0x10`) or of the single shape (identity).
  `+0x20` (the water plane) is set by the creator.
- **observed** Each step (`applyAction` → `0x000FC535`): every box gets
  `applyBuoyancyToBox` (`0x000FC350`): corners = signs × AABB maxima (w = 1),
  the plane taken into box space, `computeSubmergedVolume` (`0x000FBE16`), then
  a force at the submerged centroid (transformed to world space):
  x/z = -0.025 × mass × point velocity, y = (submerged volume × 1/volume ×
  fabs(-10.0) × 1.1 − 0.025 × velocity.y) × mass, computed on the x87 stack.
  Afterwards linear and angular velocity are multiplied by 0.992.
- **observed** `computeSubmergedVolume`: corner distances (|d| ≤ 1e-5 counts as
  0); all above → 0, all below → (0, 0, 0, full volume); else each face is
  clipped by walking its half-edges (visit marks against a counter), each
  clipped polygon with a usable normal (|n|² > 1e-6) is added with
  `addFace`, and the cut is closed by walking the crossing edges (at most 32
  vertices, else the result is 0) and added with the plane as its normal.
  T0 is clamped to ≥ 1e-4; result = (T1 × 0.5 / T0, T0).
- **inferred** The integrals are the polyhedral mass-property algorithm
  (projection → face → volume integrals, first moments only); names after it
  are hypotheses. The per-face methods are thiscall members that never use
  `this` (all state is static).
- **observed** Original quirk: the cap walk cannot close when the plane passes
  exactly through corners in some patterns (e.g. plane (1, 2, 2, -3) on the
  unit box); it runs to the 32-vertex limit and returns 0 (no buoyancy that
  step).

## Reconstruction notes

- SSE lane arithmetic is written with clang vector types in the original's
  operand and association order (dot3 = (m1 + m0) + m2, the 4-lane dot =
  (m2 + m0) + (m3 + m1), the shuffle-based cross product).
- The 32-vertex overflow (`count == 31` instead of 32) is not observable: the
  result is 0 either way.
- Tests run the integral steps for real (`execute=`); the sqrt call's extra
  compared words are register saves (argmask). Shape iteration loops in tests
  need stubbed `-1` keys: a stub that never returns -1 makes the original loop
  forever (seen with the mesh vftable's unstubbed slots).
