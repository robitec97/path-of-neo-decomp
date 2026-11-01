# hkMotions (0x001B3300-0x001B66FF): analysis only, nothing reconstructed yet

Status at wrap-up: **no function in this range is reconstructed or validated**;
no source, header or config rows were written. This file records the analysis
so the work can resume. Names are hypotheses unless a string is cited.

## Remaining (all 96 entries)

- Needed, retained (R): 0x1B3330 0x1B33F0 0x1B3460 0x1B34C0 0x1B3600 0x1B3770
  0x1B3780 0x1B3820 0x1B3870 0x1B38E0 0x1B3940 0x1B3AB0 0x1B3B80 0x1B3C50
  0x1B3CE0 0x1B3D10 0x1B3D20 0x1B3DD0 0x1B3E40 0x1B3F10 0x1B3F40 0x1B3FD0
  0x1B4010 0x1B4040 0x1B40C0 0x1B40F0 0x1B4210 0x1B4390 0x1B44F0 0x1B46D0
  0x1B4920 0x1B4AE0 0x1B4B40 0x1B4B70 0x1B4B80 0x1B4BA0 0x1B4C20 0x1B4C90
  0x1B4CB0 0x1B4EB0 0x1B4F10 0x1B4F60 0x1B5000 0x1B5080 0x1B50B0 0x1B5130
  0x1B5160 0x1B5250 0x1B5370 0x1B5440 0x1B55A0 0x1B56E0 0x1B58A0 0x1B5AE0
  0x1B5D30 0x1B60D0 0x1B60E0 0x1B6100 0x1B6290 0x1B62F0 0x1B6540 0x1B6570
  0x1B6580 0x1B65A0 0x1B6640 0x1B66A0
- Ghidra-missed, vftable targets (M, need config/function_overrides.d rows):
  0x1B3300 0x1B3320 0x1B3730 0x1B37D0 0x1B38C0 0x1B38D0 0x1B3980 0x1B39F0
  0x1B3E70 0x1B3ED0 0x1B4AC0 0x1B4AD0 0x1B4BE0 0x1B4E90 0x1B5060 0x1B51D0
  0x1B5220 0x1B60F0 0x1B6200 0x1B6260 0x1B6530 0x1B6590 0x1B65E0 0x1B6610
  0x1B6620 0x1B6630
- '-' entries: 0x1B3310 is needed (HavokStaticInitializers.cpp calls it:
  refcount word +6 = 1, vftable 0x2B314C). 0x1B3A50 / 0x1B3A80 (copy
  +8,+0x50..+0x5C to/from a 0x14-byte struct) have no callers or table
  references: skip. 0x1B6470 stores vftables 0x2B33B4 / 0x2B33C4; check callers.

## Motion vftables (slot: function)

| slot | base 2B25A0 | sphere 2B2620 / stab. 2B26A0 | keyframed 2B3180 | fixed 2B3228 | box 2B3328 / stab. 2B32A8 |
|---|---|---|---|---|---|
| 0 dtor | 1AED30 | 1AED30 | 1AED30 | 1B4B40 | 1AED30 |
| 1 integrate(step*) | pure | 1B4390 | 1B3600 | 1B60D0 | 1B5440 |
| 2 (step*, gravity) | pure | 1B40F0 | 1B4AD0 | 1B4AD0 | 1B55A0 |
| 3 export solver block | pure | 1B4210 | 1B3460 | 1B4BA0 | 1B56E0 |
| 4 import solver block | pure | 1B44F0 / 1B4920 | 1B34C0 | 1B4AC0 | 1B58A0 / 1B4CB0 |
| 5 solver block size (0x80) | pure | 1B3320 | 1B3320 | 1B3320 | 1B3320 |
| 6 getType | pure | 1ACCA0 (2) / 19A0B0 (3) | 19AD30 (6) | 1AD630 (7) | 19A9D0 (4) / 19A0A0 (5) |
| 7 setMass | 1B3730 | base | base | base | 1B4E90 |
| 8 setMassInv | 1B3770 | base | base | base | 1B5060 |
| 9/10 getInertia local/world | pure | 1B3E40 | 1B4B80 | 1B4B80 | 1B4EB0 / 1B5000 |
| 11/12 setInertia / setInertiaInv local | pure | 1B3E70 / 1B3ED0 | 1B60D0 | 1B60D0 | 1B51D0 / 1B5220 |
| 13/14 getInertiaInv local/world | pure | 1B3F10 | 1B4B80 | 1B4B80 | 1B4F10 / 1B4F60 |
| 15-19 setCoM local, setPosition, setRotation, setPosAndRot, setTransform | 1B3780 1B37D0 1B3820 1B3870 1B39F0 | base | base | base | base |
| 20-23 setLinVel, setAngVel, getPointVelocity, applyLinearImpulse | 1B38C0 1B38D0 1B38E0 1B3940 | base | 23: 1B60D0 | 23: 1B60D0 | base |
| 24 applyPointImpulse(imp, p) | pure | 1B3F40 | 1B4AD0 | 1B4AD0 | 1B5250 |
| 25 applyAngularImpulse | pure | 1B3FD0 | 1B60D0 | 1B60D0 | 1B5370 |
| 26 applyForceAtPoint(f, p) | pure | 1B4040 | 1B4AD0 | 1B4AD0 | 1B50B0 |
| 27 applyForce / 28 applyTorque | pure | 1B4010 / 1B40C0 | 1B60D0 | 1B60D0 | 1B5080 / 1B5130 |
| 29 (f32 a, f32 b) re-step | pure | 1B46D0 | 1B4AD0 | 1B4AD0 | 1B5AE0 |
| 30 copy state to | 1B3980 | base | base | 1B4C20 | base |
| 31 setStoredMotion | - | - | 1B4BE0 | 1B4BE0 | - |

Constructors: base 0x1AE8E0 (part 2), keyframed 0x1B33F0, fixed 0x1B4AE0
(calls the keyframed one), box 0x1B5160, stabilized box 0x1B4C90; sphere ones
are in part 2 (0x1AEC98, 0x1AED26). 0x1B4B70 is `jmp 0x1835D0` (empty dtor).

## Layout

+0x0C angular-term factor (x87: `+0x6C = +0x0C * dt * |angVel|`), +0x10
sphere inverse inertia scalar (box: -1.0), +0x14 / +0x18 linear / angular
damping (factor `1 - dt*d`, clamped `if (d < 0) d = 0`, NaN not clamped),
+0x20 centre of mass local (w +0x2C inverse mass), +0x30 rotation quaternion,
+0x40 linear velocity, +0x50 angular velocity, +0x60 previous CoM world (w
+0x6C), +0x70 CoM world (w +0x7C time: 0 after a teleport, 1.0 after
integrate), +0x80 hkTransform. Teleports add 1000000.0f (0x27F148) to +0x6C.
Sphere: +0xC0 force, +0xD0 torque (w = "has torque" 1.0), +0xE0 / +0xF0
saved velocities. Box: +0xC0 / +0xD0 saved velocities, +0xE0 inverse inertia
diagonal (w = inverse mass, kept in step by setMassInv), +0xF0 force, +0x100
torque (+0x10C flag). Keyframed: +0xC0 stored motion pointer. Mask 0x2B3170 =
(~0, ~0, ~0, 0).

## Decoded semantics (asm read)

- 0x1B3330 quaternion product this = q1*q2 (SSE xyz, x87 w); 0x1B3300
  `*result = 0; ret 8`; 0x1B3320 `return 0x80`; 0x1B60D0 `ret 4`; 0x1B60E0
  `return 0`; 0x1B60F0 `return 0xB`; 0x1B4AD0 `ret 8`; 0x1B4AC0 returns
  arg3+0x80.
- integrate (1B3600/1B34C0/1B4390/1B5440): save velocities (sphere/box), +0x60
  = +0x70, +0x70 += dt*linVel, +0x6C = x87(+0x0C*dt*sqrtss(dot3 angVel)),
  dq = quatmul((0.5*angVel)&mask, rot), rot += dt*dq, normalize (0x10A923),
  rotation (0x1B7020), +0xB0 = +0x70 - R*com (inline hkRotateDir in
  sphere/box; out-of-line 0x103875 quaternion rotate in keyframed and in the
  stabilized variants), +0x7C = 1.0.
- slot 4 (import): velocities = s * block+0x40 / +0x50 (box: R * block+0x50),
  stabilized variants mask them first; integrate; plain variants then set
  velocities = block+0x10 / +0x20 (box: R*) masked. Returns block+0x80.
- slot 3 (export, box 1B56E0): slot 2's work, then block: [0]=2 (byte),
  +0x30 inverse inertia, +0x10 linVel, +0x40 CoM, +0x50 = R^T (0x1B6CC0),
  +0x20 = R^T*angVel, [0xC]=0. Keyframed 1B3460: +0x30 = 0, +0x50 identity,
  [0xC]=1. Fixed 1B4BA0: [0]=2, the rest zero.
- slot 2 (box 1B55A0): linVel += (f32)(dt*mInv)*force; linVel += dt*gravity;
  damping; force = 0; `if (torque.w != 0)` applyAngularImpulse(dt*torque)
  (direct call 0x1B5370), torque = 0; angular damping. The x87 dt stays live
  across that call (LTCG); harmless for the harness.
- slot 29 (1B46D0 = 1B5AE0 with box offsets): t = -(b * +0x7C) (x87), step
  back by t with the saved velocities, then forward by a*b; +0x7C = a.
- 0x2B3204 class = hkSpatialRigidBodyDeactivator (reflection 0x2B3450:
  radiusSqrd, min{High,Low}Frequency{Translation,Rotation} = 0.01, 0.005, 0.1,
  0.2 at +0x50..+0x5C; radiusSqrd +8). Ctors 0x1B3D20(body) / 0x1B3DD0(cinfo);
  0x1B3C50 radiusSqrd from the shape's AABB (vcall slot 6 with transform
  0x2E47C0), -1.0 without a shape; 0x1B3AB0 / 0x1B3B80 high/low frequency
  checks (hkBool*, body): moved distance^2 vs threshold*radius, reset samples.
- 0x1B6100 / 0x1B6200 / 0x1B6260 / 0x1B62F0: an object with an entry array at
  +0x90 (0x1C-byte entries, count +0x94) and a byte index map at +0x20;
  0x1B6260 forwards to 0x20F740. Not analysed further.

Tools used: scratchpad dis.py / dumprd.py (session scratchpad havok3/).
