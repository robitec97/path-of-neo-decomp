# Havok constraints (0x001AD360-0x001AE7FF, 0x001AF810-0x001AFA7F)

Files (agent hk-rigidbody, 2026-11-02):
`src/havok/hkdynamics/constraint/{hkConstraints.h, hkConstraint.cpp,
hkRagdollConstraint.cpp, hkLimitedHingeConstraint.cpp, hkBallAndSocketConstraint.cpp}`.
Config: `config/{symbols,function_overrides,generated_functions,callee_types}.d/<File>.tsv`.

## Objects (observed: .text order and .rdata)

| object | code | .rdata |
|---|---|---|
| hkConstraint | 0x001AD360-0x001AD60F | 0x002B21E8 (+8 vftable), 0x002B21F8 (primary, slots 5-10 _purecall), FLT_EPSILON 0x002B2224 |
| hkRagdollConstraint | 0x001AD610-0x001ADFEF | pi 0x002B2228, vftables 0x002B222C / 0x002B223C, members 0x002B2268, cinfo funcs 0x002B2328, name 0x002B2400 |
| hkLimitedHingeConstraint | 0x001ADFF0-0x001AE7FF | pi 0x002B2414, vftables 0x002B2418 / 0x002B2428, members 0x002B2458, cinfo funcs 0x002B24F8, name 0x002B2570 |
| hkBallAndSocketConstraint | 0x001AF810-0x001AFA7F | members 0x002B2CDC, cinfo funcs 0x002B2CFC, name 0x002B2D14, vftables 0x002B2D30 / 0x002B2D40 |

The ragdoll / hinge objects begin with inline slots and end with their class
functions (getCinfo/updateFromCinfo funcs, getClassType, the cinfo constructor,
create / initCinfo funcs); the ball and socket object begins with them.

## hkConstraint (observed)

- Fields: +0x0C body A, +0x10 body B (each holds a reference and lists the
  constraint: hkEntity::addConstraint / removeConstraint), +0x14 the owner (the
  simulation island; its slot 1 removes the constraint), +0x18 user data (the
  cinfo member "userData"; the game stores its constraint descriptor there,
  SX2PhysicsLib.h hkConstraintDataRef). Construction info: bodyA, bodyB, userData
  (reflection 0x002B30BC).
- The game's names `hkConstraintCinfo_setBodyA_001AD460` / `setBodyB_001AD4B0`
  are methods of the constraint (`this` the constraint, not a cinfo):
  hkConstraint::setBodyA / setBodyB. `hkRagdollData_get/setCinfo` and
  `hkHingeData_get/setCinfo` likewise take the constraint.
- The hkEntityListener part's slot 2 (0x001AD390, shared by every constraint
  vftable): owner->removeConstraint(this) when there is an owner.
- ~hkEntityListener is inline (stores 0x002B1FCC): now defined inline in
  HavokLib.h; `??_7hkEntityListener@@6B@` bound in symbols.d/hkConstraint.tsv.

## Slots (observed)

| slot | ragdoll | hinge | ball and socket |
|---|---|---|---|
| 0 | 0x001AD980 (folded deleting dtor: game 0x00100BA4, then delete 0x27) | same | same |
| 3 getClassType | 0x001ADEE0 | 0x001AE700 | 0x001AF830 |
| 5 results | +0x98 | +0x90 | +0x40 |
| 6 count | 9 | 7 (0x001AD630) | 3 (0x0019A0B0) |
| 7 isValid(hkBool*) | 0x001AD790 | 0x001AE1D0 | true (0x00198BF0) |
| 8 type | 7 (0x001AD630) | 2 (0x001ACCA0) | 0 (0x001B60E0) |
| 9 build Jacobian (in, out) | 0x001ADBB0 | 0x001AE3F0 | 0x001AF9A0 |
| 10 constraint info | 0x001AD740 | 0x001AE100 | 0x001AF970 |

+8 slot 0 of all three: 0x001AFA40 (this - 8, jmp 0x001AD980); hkConstraint's own +8
slot 0 is 0x001AD450 (this - 8, jmp 0x001AD500). Both are written out as ordinary
PON_FUNCs (the port keeps no symbol for clang's adjustor thunks). Slot 10 writes
{0, Jacobian bytes, schema bytes, solver results}: ragdoll {0, 0xF0, 0x54, 6},
with friction {0, 0x150, 0x6C, 9}; hinge {0, 0x110, 0x44, 7}; ball and socket
{0, 0x90, 0x24, 3} (meanings inferred from the row sizes 0x30 / 0x20).

## Jacobians (observed)

- Ragdoll: pivots and axes to world space (motion transform +0x80, translation
  +0xB0); 0x001AD9D0: cone row about normalize(twistA x twistB) (x87 1/sqrt),
  limits {coneMin, 100}, value dot(twistA, twistB); plane row about
  normalize(twistA x planeB), {planeMin, planeMax}, dot(twistA, planeB) (no row
  when the cross product's length^2 < FLT_EPSILON). Twist: n = normalize3(twistB
  + twistA), c = n x planeB, angle = atan2approx(c . planeA, (c x n) . planeA),
  limits twistMin/Max. Then the three linear rows (0x0020F540) and, for friction
  > 0, three friction rows about A's rotation columns (results 6-8).
- Hinge: angular rows {perpA2, axleB, axis perpA1} and {perpA1, -axleB, axis
  perpA2} (0x0020EE80 reads three vectors); limit row about axleA with angle =
  atan2approx(perpB . perpA1, (perpB x axleB) . perpA1) kept within pi of the
  previous angle (+0xD4) by adding / subtracting 2 pi (x87, unrounded); linear
  rows; a friction row about axleA when friction != 0.
- isValid: unit axes (|len^2 - 1| < 1e-5, x87), ragdoll |cone| <= 1 and ordered
  plane / twist limits; hinge perpendicular pairs (|dot| < 1e-5) and the angle
  range (both limits <= 0: |min| + max, else max - min; x87) <= 2 pi. The hinge's
  setParameters calls slot 7 and drops the result (an assert).

## Construction info defaults (observed)

Ragdoll: cone 1.0, plane +-0.025, twist +-0.5236, no friction. Hinge: -pi / pi.
Ball and socket: pivots 0. All call 0x001B32F0 (bodies / user data cleared)
first. The ball and socket initCinfo func (0x001AF8C0) inlines the constructor
whose out-of-line copy is 0x001AF840.

## Shared headers changed

- `SX2Constraints.h`: hkConstraint gets its constructor, getCinfo /
  updateFromCinfo, setBodyA / setBodyB and the listener slot 2 override; slot 7
  `vf07()` became `isValid(hkBool*)`; hkRigidConstraint a forwarding
  constructor; hkRagdollConstraint / hkLimitedHingeConstraint their slot
  overrides. No layout change. The objects of SX2Constraints.cpp and
  SX2CharacterRigidBody.cpp keep identical code (only relocations of their
  unused, bound vftables changed).
- `HavokLib.h`: `inline hkEntityListener::~hkEntityListener() { ; }`.

## Harness notes

- The angular row builder 0x0020EE80 reads 0x30 bytes (two directions and the
  axis): deref 0x30, not 0x20 (a reconstruction without the axis passes a 0x20
  deref).
- The hinge's angle wrap needs atan2 stub values that are not floats and
  previous angles beyond +-pi (spec of 0x001AE3F0) to tell x87 from float.
