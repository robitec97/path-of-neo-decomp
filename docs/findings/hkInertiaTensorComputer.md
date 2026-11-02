# hkKeyFrameUtility / hkInertiaTensorComputer (0x001BD840-0x001BE80F)

Status (2026-11-02, agent hk-inertia): **done**, 8/8 VALIDATED.

| File | Functions |
|---|---|
| src/havok/hkutilities/hkKeyFrameUtility.cpp | 0x001BD840 |
| src/havok/hkutilities/hkInertiaTensorComputer.cpp | 0x001BD9A0, 0x001BD9F0, 0x001BDA80, 0x001BDB30, 0x001BDBD0, 0x001BDC70, 0x001BDE60 |

Not reconstructed: 0x001BDE30 (the local hkArray<hkMassElement>'s storage
free), reached only from the exception-unwind funclet 0x00218960 of
0x001BDE60's table 0x0021896B; the port has no exceptions.

Names are descriptive (hypotheses): no __FILE__ strings. The game's own
declarations bind three of them by address (SX2PhysicsLib.h:
computeSphere / computeBox / computeCylinderVolumeMassProperties, the last
one really a capsule; SX2KeyframeBodyAction.cpp:
hkKeyFrameUtility_applyHardKeyFrame_001BD840). The reconstruction defines
them under Havok-style names (`hkInertiaTensorComputer::...`,
`hkKeyFrameUtility::applyHardKeyFrame`) returning hkResult (0 / 1); the
game's declarations (void) stay as they are and bind by address.

## Observed

- **0x001BD840** applyHardKeyFrame(position, rotation, invDt, body), cdecl.
  Motion state fields (hkMotions.md): +0x20 centre of mass local, +0x30
  rotation, +0x70 centre of mass world. linVel = splat(invDt) * ((R(rot) *
  comLocal + pos) - comWorld) (the rotation is the game's copy 0x00103875);
  the inlined activateIfInIsland (isActive 0x001A61F0, island +0x44,
  activate 0x001A6210) before each of motion slots 20 / 21. q = rot *
  motionRot^-1 (0x0010A9A1), normalize (0x0010A923); angle = 2 *
  hkMath::acos(|q.w|) inline: `_CIacos` (0x001F9E50, argument and result in
  ST0) when |w| < 1, else 0 (the pi branch 0x001BD90C is dead: the argument
  is |w|; declared `dead=` with that proof). Below 0.001 (x87 compare of the
  unrounded double angle) the angular velocity is zero, else getAxis
  (0x0010AAA7) * (f32)((f32)angle * invDt).
- **0x001BD9A0** hkMassElement constructor (0x90 bytes: hkMassProperties
  0x50 + hkTransform): zeros (not the padding +0x08..+0x0F), identity rotation.
- **0x001BD9F0** sphere, **0x001BDA80** box: failure (1) for mass <= 0 (and
  radius <= 0 for the sphere); NaN goes on. x87 formulas (53-bit), e.g. box
  Izz from the float-rounded squares, the others unrounded.
- **0x001BDB30 / 0x001BDBD0** shift the inertia to / from the centre of mass
  (parallel axis): diagonal -/+ m (other squares), off-diagonal +/- m a b,
  the lower element read, both written.
- **0x001BDC70** combine(hkArray<hkMassElement>, result): x87 float sums,
  com = sum m * t(com) / M (setTransformedPos 0x001B69D0), inertia =
  sum shiftFromCom(changeBasis(I, R), t(com) - com) (0x001B6F50, 0x001B6DA0).
- **0x001BDE60** capsule(a, b, r, m, result): rotation z -> axis
  (hkMath::acos 0x0010A8DB, setAxisAngle 0x001B6B60, setFromQuaternion
  0x001B7020; identity for a zero axis or |cos| >= 0.99999 0x0029FEB8);
  masses by volume share (x87, unrounded sum); a local hkArray of three
  elements (cylinder; half spheres at +-h/2 with inertia sphere * 0.5 shifted
  by +-0.375 r), pushed with a member-wise copy (padding not copied);
  combine's result is ignored, 0 returned.

## Harness notes

- `_CIacos` is called with `__asm__("call __CIacos")` (ST0 in / out;
  config/symbols.d/hkKeyFrameUtility.tsv binds `__CIacos`, callee_types.d
  gives it ret=double). The test executes it (`execute=0x001F9E50`): the
  argument in ST0 is then checked through the result.
- The capsule test stubs reserveMore 0x00184D90 with `out=` (data
  0x40800100, capacity 1 / 2 / 4 / 0x80000004 per call) and stubs combine
  (deref of the array header); the elements are compared as memory.

## Port

`PON_PORT`: the inline asm is replaced by `acos((double)x)` (port/libc
math.c already defines `acos` through the host's libm), so nothing new is
needed from the coordinator for `_CIacos`. (A port/libc entry
`Crt_CIacos_001F9E50` is not needed: no other file declares 0x001F9E50.)
