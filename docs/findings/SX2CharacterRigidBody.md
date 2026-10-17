# SX2CharacterRigidBody.cpp (`0x0010A8DB`–`0x0010CE78`; the character ragdoll)

Source: `src/Matrix/Shared/havok/SX2CharacterRigidBody.cpp` / `.h`. 43 functions: 38 written and 3
compiler-generated deleting destructors VALIDATED; the two adjustor thunks `0x0010B38D` /
`0x0010B653` (`this -= 8; jmp` to the joints' deleting destructors, slot 0 of the joints'
hkEntityListener vftables `0x0029F9D8` / `0x0029FA1C`) are VALIDATED as generated functions
(clang's `??_E...@@W7AEPAXI@Z`; added 2026-10-15 by the harness agent). Class names from RTTI: SX2CharacterRigidBody, SX2BlendAnimationJoint,
SX2RagDollJoint (+ hkBallAndSocketConstraint). SX2CharacterRagdoll / SX2RagdollNode / SX2JointLimits
and all method names are descriptive.

## Bounds

- **observed** `0x0010A8DB` reads pi from the constant triple at `0x0029F944` (each Havok-using file
  has its own triple), so this file starts there; the previous file (HavokConvert.cpp) ends at
  `0x0010A8DA`. `.rdata`: the bone-name literals `0x0029F884`–`0x0029F943` precede the triple, then
  the vftables and the limit constants (`0x0029FA5C`–`0x0029FA84`); the next triple `0x0029FA88`
  starts SX2RigidBody's file (code `0x0010CE79`).
- **observed** `.data`: the bone table `0x002D6D50` (16 × {type, name, end name}) and the hit
  scale `0x002D6EA4` (1e6), around this file's type descriptors.
- `0x0010CE39`–`0x0010CE78` is the constructor's switch jump table.

## The ragdoll (0x318 bytes, SX2CharacterController +0x40)

- `+0` actor, `+4` SX2Physics, `+8` in the world, `+0xC` 1/dt, `+0x10` the pose's bone matrices
  (only during Update), `+0x14` 1 = bodies follow the animation, 0 = simulated, `+0x18` 32 nodes
  {index, skeleton bone, child, parent, next sibling, body}: the skeleton's first 16 bones under
  their parents, then end nodes for leaves that are in the bone table.
- Bodies (`SX2CharacterRigidBody`, 0x130, body type 2, motion type 5) by bone-table type: boxes
  45 × 60 (pelvis / root), 45 × 75 (stomach), 30 × 45 (chest), 30 × 30 or 27 × 27 capsules for
  limbs and head; mass 15 … 3.75; length from the end bone (else 15). Root, stomach and chest
  bodies get property 0xC9 = 1. Each body is joined to its parent's body by a ball and socket
  (`SX2BlendAnimationJoint`) while animated; `Remove` replaces them by ragdoll constraints
  (`SX2RagDollJoint`) with the body's limits (`+0xD4`: cone min/max, twist, plane, strength).
- Driven (`+0x14` = 1): every body is keyframed to the pose with the velocities that reach it in
  one step (`0x0010B6AB`, rotations below 0.001 rad give no spin). Simulated: the bodies write the
  pose back and a pending hit of the actor (`+0x114`, × 1e6, x and z × 2) is applied to the body of
  part 0 while the actor is down (`ai +0x250 < 0`).

## Original quirks (reproduced)

- `Drive` sets the root node's body keyframed for every bone (not the bone's body) and computes
  each body's current matrix without using it.
- `Reset` leaves the ragdoll's matrix pointer at a 4 KiB local array of its own frame (64
  matrices at `ebp-0x1190` in a 0x1188-byte frame, though node indices stay below 32).
- The joint limits store the plane angles as given while the cone half-range goes through
  SX2Physics.cpp's `setConeAngularLimit` (cosine of a negated angle, see SX2Physics.md).

## Harness limitations

- Adjustor thunks (fixed 2026-10-15): generated functions with a known address are now bound to
  the original, so both thunks' `jmp` to the deleting destructor is a call; `stub=...:this` makes
  the stub return the adjusted ECX, compared through EAX.
- Frames over 4 KiB no longer get a `__chkstk` probe (`tools/build.py`, 2026-10-15): `Reset`
  has the original's 64-matrix array again (2026-10-17, re-validated). The array's size is not
  observable (`ReadBack` is stubbed, and a stack pointer stored into the ragdoll is compared
  relaxed: `pose + 1` passes, a missing store fails).
- Quaternion helpers run with `execute=`; the CRT `acos` / `sqrt` then run for real (three seeds of
  `0x0010B6AB` time out there; the function is VALIDATED on the rest).
