# hkMotions (0x001B3300-0x001B70FF): the motions and their neighbours

Agent hk-motions, 2026-11-02. The range 0x001B3300-0x001B70FF is split over
four files (every function VALIDATED, 100% coverage):

| file | functions | findings |
|---|---|---|
| src/havok/hkdynamics/motion/hkMotions.cpp (+ hkMotions.h) | 63 | this file |
| src/havok/hkdynamics/entity/hkRigidBodyDeactivators.cpp | 21 | hkRigidBodyDeactivators.md |
| src/havok/hkdynamics/constraint/contact/hkContactConstraint.cpp | 11 | hkContactConstraint.md |
| src/havok/hkdynamics/world/hkSolveStep.cpp | 1 (0x001B5D30) | hkSolveStep.md |

0x001B6710-0x001B70FC (21 functions) were already VALIDATED in
src/havok/hkmath/ (hkTransform / hkVector4 / hkQuaternion / hkMatrix3 /
hkMath / hkRotation .cpp); checked: each start is in validation_results.json.
0x001B6C00 is not a function (a branch target inside setFromRotation 0x001B6BA0).

Correction to the earlier inventory: 0x001B3A50 / 0x001B3A80 are not dead
(the spatial deactivator's cinfo table 0x002B34A0 reaches them through
0x001B6610 / 0x001B6620); 0x001B6470 is the contact constraint's constructor.
No function of the range is reached only from unwind funclets.

## Classes (names after the MotionType enum strings 0x002A2CEC-0x002A2DA0)

hkMotions.h declares the library's view: `hkRigidMotionSlots` (all 31 slots
of hkMotion's vftable 0x002B25A0 with their signatures, pure), `hkRigidMotion`
(the common fields and methods; the game's own `hkMotion` in HavokLib.h is the
same object seen through the slots the game calls), and hkKeyframedRigidMotion
(6, 0x002B3180, 0xD0 bytes), hkFixedRigidMotion (7, 0x002B3228),
hkSphereMotion (2, 0x002B2620, 0x100), hkStabilizedSphereMotion (3,
0x002B26A0), hkBoxMotion (4, 0x002B3328, 0x110), hkStabilizedBoxMotion (5,
0x002B32A8). Constructors are thiscall functions storing the original
vftables (PON_REF'd data); the base constructor 0x001AE8E0 and the sphere
constructors are part 2's.

Slots: 1 integrate(step), 2 integrateVelocity(step, gravity), 3
exportToSolver(step, gravity, block) -> next block, 4 importFromSolver(step,
f32 scale, block) -> next block, 5 block size (0x80), 6 getType, 7 setMass, 8
setMassInv, 9/10 inertia local/world, 11/12 setInertia / setInertiaInv
local, 13/14 inverse inertia local/world, 15 setCenterOfMassInLocal, 16
setPosition, 17 setRotation, 18 setPositionAndRotation, 19 setTransform,
20/21 set velocities, 22 getPointVelocity, 23 applyLinearImpulse, 24
applyPointImpulse, 25 applyAngularImpulse, 26 applyForceAtPoint, 27
applyForce, 28 applyTorque, 29 restep(a, b), 30 copy state (+0x30..+0xBF) into
another motion, 31 (keyframed / fixed) setStoredMotion.

| slot | base 2B25A0 | sphere 2B2620 / stab. 2B26A0 | keyframed 2B3180 | fixed 2B3228 | box 2B3328 / stab. 2B32A8 |
|---|---|---|---|---|---|
| 0 | 1AED30 | 1AED30 | 1AED30 | 1B4B40 | 1AED30 |
| 1 | pure | 1B4390 | 1B3600 | 1B60D0 | 1B5440 |
| 2 | pure | 1B40F0 | 1B4AD0 | 1B4AD0 | 1B55A0 |
| 3 | pure | 1B4210 | 1B3460 | 1B4BA0 | 1B56E0 |
| 4 | pure | 1B44F0 / 1B4920 | 1B34C0 | 1B4AC0 | 1B58A0 / 1B4CB0 |
| 5 | pure | 1B3320 | 1B3320 | 1B3320 | 1B3320 |
| 6 | pure | 1ACCA0 (2) / 19A0B0 (3) | 19AD30 (6) | 1AD630 (7) | 19A9D0 (4) / 19A0A0 (5) |
| 7 / 8 | 1B3730 / 1B3770 | base | base | base | 1B4E90 / 1B5060 |
| 9 / 10 | pure | 1B3E40 | 1B4B80 | 1B4B80 | 1B4EB0 / 1B5000 |
| 11 / 12 | pure | 1B3E70 / 1B3ED0 | 1B60D0 | 1B60D0 | 1B51D0 / 1B5220 |
| 13 / 14 | pure | 1B3F10 | 1B4B80 | 1B4B80 | 1B4F10 / 1B4F60 |
| 15-19 | 1B3780 1B37D0 1B3820 1B3870 1B39F0 | base | base | base | base |
| 20-23 | 1B38C0 1B38D0 1B38E0 1B3940 | base | 23: 1B60D0 | 23: 1B60D0 | base |
| 24 / 25 | pure | 1B3F40 / 1B3FD0 | 1B4AD0 / 1B60D0 | 1B4AD0 / 1B60D0 | 1B5250 / 1B5370 |
| 26 / 27 / 28 | pure | 1B4040 / 1B4010 / 1B40C0 | 1B4AD0 / 1B60D0 / 1B60D0 | same | 1B50B0 / 1B5080 / 1B5130 |
| 29 | pure | 1B46D0 | 1B4AD0 | 1B4AD0 | 1B5AE0 |
| 30 | 1B3980 | base | base | 1B4C20 | base |
| 31 | - | - | 1B4BE0 | 1B4BE0 | - |

## Layout (observed)

+0x08 the offset of the motion's block in the solver buffer (the solver step
0x001B5D30 writes it; the constructor clears it), +0x0C angular step factor
(1.0), +0x10 sphere inverse inertia (box -1, keyframed / fixed 0), +0x14 /
+0x18 damping, +0x20 centre of mass (w inverse mass), +0x30 rotation, +0x40 /
+0x50 velocities, +0x60 previous world CoM (w: angular distance of the step;
teleports add 1e6), +0x70 world CoM (w: time in the step), +0x80 transform.
Sphere +0xC0 force, +0xD0 torque (w flag), +0xE0/+0xF0 saved velocities. Box
+0xC0/+0xD0 saved velocities, +0xE0 diagonal inverse inertia (w = inverse
mass), +0xF0 force, +0x100 torque (+0x10C flag). Keyframed +0xC0 stored motion.

## Solver block (hkSolverBody, 0x80 bytes)

[0] type (2 body), [0xC] byte: 1 = identity matrix (sphere, keyframed), +0x10
linear velocity, +0x20 angular velocity (box: R^T w), +0x30 inverse inertia
(w inverse mass), +0x40 CoM, +0x50 R^T. Slot 4 reads +0x40 / +0x50 as the
velocities to integrate with (the solver's summed velocities) and +0x10 /
+0x20 as the final ones (plain variants; the stabilized ones keep the masked
scaled integration velocities). Fixed: all zero (flag byte not written).

## Float code (asm read; reproduced)

- 1 - dt*damping, dt*invMass, dt*invInertia: x87 at 53 bits, rounded on the
  store; damping clamp `if (0 > f) f = 0` (NaN kept).
- Angular distance: `(f32)((x87)factor * dt * len)` in integrate,
  `(f32)((x87)len * factor * t)` in restep (t, u kept unrounded on the x87
  stack); len = sqrtss of z + (y + x).
- Quaternion product 0x001B3330: SSE cross + w terms, stored after each step
  (aliasing visible), w = x87 w1*w2 - SSE dot.
- Box slot 2 calls 0x001B5370 directly with ECX and the x87 dt live across
  the call (LTCG): its tests execute 0x001B5370.

## Harness notes

- Integrations run quatmul / normalize (0x0010A923) / setFromQuaternion /
  setRotatedDir (0x00103875) for real (fixture `steppers`).
- Fixture values need inexact factors (angular factor 1.1 / 0.3, time 0.3) or
  the x87 association is not observable; poke lists are drawn independently
  per seed (rng.choice), so lists of coprime length help.

## Port

Port check (own build directory, 2026-11-02): every function of
0x001B3300-0x001B70FF is in the core's table at its address; the former
stubs HavokObject_Ctor_001B3310, hkSerializable_Dtor_001B3D10 and
hkFinishLoadedObjectCtor_001B6570 are no longer imports; the callees and
vftable targets outside the range (0x001AED30, 0x001ACCA0, 0x001AD630,
0x001AE8E0, 0x001B2FC0, 0x0020F740, 0x0020D040, ...) were in the table too.
