# SX2LevitateSystemController.cpp (`0x001017D9`–`0x00102E24`)

Levitation (the actor lifts and throws level objects): `src/Matrix/Shared/havok/
SX2LevitateSystemController.cpp/.h` (file name after the base controller, hypothesis; no
`__FILE__`). 33 functions (4 compiler-generated deleting destructors), all VALIDATED. The
action it drives is SX2LevitateLaunchAction (`SX2LevitateLaunchAction.cpp/.h`, see
SX2ContactEventHandler.md).

## Bounds

- **observed** `.rdata` `0x0029F338` (per-file triple) to `0x0029F427`: vftables of
  SX2LevitateShellRigidBody, SX2LevitateContinuousAddRegion, SX2LevitateSystemController,
  SX2LevitateLaunchController, the message "The phantom should be gone at this stage!!",
  1/sqrt(3). SX2Physics.cpp's triple follows (`0x0029F428`, code from `0x00102E25`).

## Behaviour

- **observed** SX2LevitateSystemController (hkWorldPostSimulationListener): +4 actor (its +0x470
  points back), +8 range × 0.01, +0x0C SX2Physics, +0x10 hkArray of SX2LevitateLaunchAction*,
  +0x1C timer. Slot 3 creates an action (strength 30, mode 0, target = the body's position);
  slot 2 drops it. `AddBodiesInSphere` queries the broad phase (world +0xC4 slot 9) with the
  sphere's box, skips keyframed / fixed motions (types 7 / 6), held types 3 / 4 unless allowed,
  bodies outside the sphere and, with the cone, those with cos(angle) > dot.
- **observed** SX2LevitateLaunchController (0x98 bytes, global new): points 0-2 (+0x30/+0x50/+0x70,
  each with a changed flag), state +0x84 (0 gather, 1 lift, 2 hold, 3 launched), step counter
  +0x88, pickup region +0x8C, shell body +0x90, launched +0x94; the actor's +0x474 is set while
  it exists. Lifting moves the targets towards the range height over the remaining time; holding
  bobs them (cos(timer) × 0.2) or, with "orbit", follows points 0/1; launching marks the bodies
  (+0xD8 = 1 player / 2 other, the physics manager's +0xF4 filter value the first time, brain
  value as property 0x8B070F) and finally gives each a velocity 30 × unit(point 2 − bottom) plus
  distance / 30 × 5 upwards.
- **observed** The shell (SX2LevitateShellRigidBody, type 5, motion type 7, tag property 0x13B41 =
  0x22 player / 0x23 other) is a shape from (0,0,0) to (0, scale × 0.01 + 0.8, 0) of radius
  scale × 0.03 at the actor's position. The pickup region (an AABB phantom on layer 11) hands
  bodies entering its sphere / cone to the controller; grenades held by actors are flagged
  (bit 3 of their +0x60) on pickup and released on launch (actor +0x94 added to +0x90).
- **observed** Original quirks: after two steps in state 0 the controller deletes itself in its
  own post-step callback and goes on with the freed object (also after launching); the hold
  state's second update loop reuses the first loop's iterator (point 1 changes are dropped when
  point 0 changed too); the sphere query's cone test compares with the direction scaled by the
  radius; region and controller normalize directions with `rsqrtss` without refinement.

## Reconstruction notes

- `SX2LevitateLaunchController` declares a class operator delete: it is 16-byte aligned and
  clang would otherwise call the C++17 aligned delete in its deleting destructor.
- `0x0010257E`–`0x00102591` (a second storage release in ~SX2LevitateSystemController) is dead:
  the capacity word was just set to 0x80000000.
- Reads through a possibly NULL collidable are kept with an empty `asm` (clang would otherwise use
  the undefined behaviour); seed-specific garbage diffs came from that.
- Allocations in tests: the pool allocator's slot 4 is `0x00182EE0`, slot 5 `0x001830A0`.
