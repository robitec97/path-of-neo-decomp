# hkRigidBody, hkWorldCinfo, hkEntity's class slot (0x001AE800-0x001AF80F, 0x001AFA80)

Files (agent hk-rigidbody, 2026-11-02): `src/havok/hkdynamics/entity/hkRigidBody.cpp`,
`src/havok/hkdynamics/world/hkWorldCinfo.cpp`, `src/havok/hkdynamics/entity/hkEntityClass.cpp`.
Config: `config/{generated_functions,custom_conventions,callee_types,stub_stack_bytes,names.manual}.d/hkRigidBody.tsv`,
`function_overrides.d/{hkWorldCinfo,hkEntityClass}.tsv`. The motion classes come from the
motions agent's `src/havok/hkdynamics/motion/hkMotions.h` (hkRigidMotion and the derived classes).

## Objects (observed)

- hkRigidBody: code 0x001AE800-0x001AF69F; .rdata hkRigidBody's vftable 0x002B258C and the
  motions' base / sphere vftables 0x002B25A0 / 0x002B2620 / 0x002B26A0. It holds the motions'
  base constructor 0x001AE8E0, the sphere constructors 0x001AEC80 / 0x001AED10, the motion
  deleting destructor 0x001AED30 (slot 0 of every motion but the fixed one) and
  hkLocalArray<hkConstraint*> (0x001AF130 / 0x001AF1C0).
- hkWorldCinfo: code 0x001AF6A0-0x001AF80F (hkWorld's create / getCinfo / updateFromCinfo /
  initCinfo functions, hkWorld::getClassType, the cinfo constructor); .rdata 0x002B2720-0x002B2CDB.
- 0x001AFA80 (hkEntity::getClassType) starts the object of hkEntity's / hkWorldObject's reflection
  data (.rdata 0x002B2D6C-); its other functions (0x001AFA90-) are in hkEntityCallbackUtil.cpp
  (other agent), so 0x001AFA80 has a file of its own. 0x001AFAB0 (hkWorldObject::getClassType,
  vftable 0x002B1E1C slot 3) is in that object too and still missing.

## Semantics (observed)

- hkEntity +0x54 is the body's deactivator (reference counted; slot 7 its DeactivatorType). The
  game's `hkRigidBody_SetMotionMode_001AEAA0` is hkRigidBody::setDeactivator(type): 1 the shared
  hkFakeRigidBodyDeactivator 0x0037B70C, 2 a new hkSpatialRigidBodyDeactivator (0x60 bytes, memory
  class 0x26, constructor 0x001B3D20(body)); unchanged or other types: nothing. So SX2Physics'
  "freeze" (mode 2) gives the body a spatial deactivator, "release" (1) the never-deactivator.
- setMotionType (0x001AF260): see the comment in the source; keyframed / fixed motions keep the
  dynamic motion as their stored motion (+0xC0, read through 0x001A6870, folded with
  hkWorld::getC0). The world side: removeFixedEntity / moveEntityToFixedIsland before,
  moveEntityFromFixedIsland / reinsertEntity after.
- createMotion (0x001AED60, /GL: ECX rotation, EDI position): MOTION_DYNAMIC picks a sphere motion
  when (|a-b| + f32|a-c|) + f32|b-c| < f32((c+b)+a) * 0.1 (x87, the product unrounded) for the
  inertia diagonal, else a box motion; types other than 1-6 give a fixed motion; all but keyframed
  get inertia, centre of mass and mass (slots 11, 15, 7).
- The constructor: MOTION_FIXED gets a fixed motion and m_fixed = 1 only; others the motion,
  velocities (activating an inactive island first, inline), damping, the deactivator and
  0x001AEBA0: motion +0x0C = |AABB extent| / 2 + |AABB centre - centre of mass| (shape AABB with the
  identity transform 0x002E47C0; SSE sqrt, x87 sum).
- getCinfo: mass = 1 / inverse mass (0 stays 0), deactivator type 1 without a deactivator.
- hkWorldCinfo defaults: gravity (0, -9.8, 0), islands on, query size 1024, extent +-500, tau 0.6,
  damp 1, 4 iterations, backstep depth -0.03 / incremental 0.3, min divisible step 0.001, tolerance
  0.1, TIMs on, weld 0.05, drift 0.2, culling plane 0.01, acos 0.999, aggressive box-box on, linear
  cast 0.01 / 20, deactivation on, periods 0.2 / 10. createFunc passes version 0x4F4C.

## Not reconstructed

- 0x001AE8A0 / 0x001AE8C0: class operator deletes (memory classes 0x26 / 0x29) called only by
  exception-unwind funclets 0x002183A4, 0x00218734 and 0x002183C4-0x00218487.

## Harness notes

- 0x001B3730 (hkRigidMotion::setMass) ends with a jump to slot 8, so the harness cannot see its
  `ret 4`: config/stub_stack_bytes.d/hkRigidBody.tsv (without it, stubbed setMass calls left ESP
  off by 4 and both builds "returned" through garbage).
- A stub list `{a|b}` draws per call: getStoredMotion's stub is `{..}/0x40600100` so the later
  calls of one run agree with the first (else a NULL motion is dereferenced through address 0 and
  the two builds diverge in garbage).
