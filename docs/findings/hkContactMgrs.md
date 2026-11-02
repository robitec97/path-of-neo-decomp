# hkContactMgrs.cpp — 0x001B2810-0x001B32FF

Agent hk-island, 2026-11-02. Source: src/havok/hkdynamics/collide/hkContactMgrs.cpp
(new file: the contact managers, their factories and the small out-of-line
functions after them; the earlier analysis is in hkWorldCallbackUtil.md
"Remaining"). Config: function_overrides.d (13 functions Ghidra missed),
symbols.d (4 vftables, folded slots), generated_functions.d (0x001B2F30,
0x001B3180). All 32 VALIDATED (100%, 64 seeds). Mutations checked (all fail):
the properties' distance term, the rejection status, the delay + 1, the projected
velocity's sum, the id in the event, the keyframed test of 0x001B3220.

## The report contact manager (quality 2; vftable 0x002B304C; 0x18 bytes)

{vptr; u16 size +4; world +8; entity A +0xC; entity B +0x10; process delay +0x14}.
Laid out like an hkReferencedObject whose count is never set; memory class
0x1D (operator new writes the size, no NULL test at the new-expression).

- 0x001B2810 slots 5 / 6 (folded): `return 0` (no points kept).
- 0x001B2820 removeContactPoint(id): event {u16 id; mgr; entity A; entity B;
  +0x10 set by the callees}: world 0x001B2270, then 0x001AFC70 for each entity
  with collision listeners (+0x64).
- 0x001B2890 processContact(bodyA, bodyB, input, output): --delay; at 0 the
  delay restarts at min(A +0x5C, B +0x5C) + 1 (u16, owners of the bodies) and
  the process event {mgr; bodyA; bodyB; output} goes to 0x001B2300 and
  0x001AFCE0.
- 0x001B2920 addContactPoint(bodyA, bodyB, input, point): point velocities of
  both entities' motions (slot 22), projected velocity z + (y + x) of
  (vB - vA) * normal (SSE), the point copied to a local, added event {u16 0;
  mgr; bodyA; bodyB; +0x14 the copy; +0x18 NULL; +0x1C velocity; +0x20 not
  set}; returns 0 (`xor ax, ax`).
- Slot 4 is 0x001B30F0 (shared), slot 7 0x001B60D0 (`ret 4`,
  hkContactConstraint.cpp). Destructor: the folded empty one (0x001835D0);
  deleting destructor 0x001B2F30 is also slot 0 of both factories and of the
  null contact manager (0x002B1E68).
- Factory (vftable 0x002B306C): 0x001B2A20 constructor (reference count 1,
  world +8), 0x001B2A40 createContactMgr.

## The simple constraint contact manager (quality 1; vftable 0x002B3080; 0x120 bytes)

{vptr; size; world +8; process delay +0xC; contact constraint +0x10 (0x10C
bytes, hkContactConstraint.cpp; entities +0x1C / +0x20; id map +0x30; points
+0x44; properties +0xA0, their count +0xA4 = the number of points)}.

- 0x001B2AA0 addContactPoint: more than 250 points: 0xFFFF. The entities of
  the bodies' root collidables (parent chain +0xC). The first point adds the
  constraint to the world (0x001A78D0). 0x001B62F0 gives the id and the point
  / properties slots (the id is the full EAX, pushed whole to slot 2 later).
  Properties: friction sqrt(fB * fA), restitution sqrt(rB * rA) (x87 fsqrt,
  entity +0x4C / +0x50). The point copied (w through x87). Added event {id;
  mgr; bodyA; bodyB; +0x14 point; +0x18 properties; +0x1C projected velocity;
  +0x20 status 0}. Status 1 after the callbacks: own slot 2 with the id, then
  0xFFFF. Else (x87): v = restitution * input+0x30 * velocity * 1.3f;
  props +4 = v, +0x14 = v + point distance (w); props +0 = 1 / (imB + imA +
  1e-10f) * (restitution + 1) * velocity * 0.2f (inverse masses: motion
  +0x2C). Returns the id (AX).
- 0x001B2CF0 removeContactPoint: the removal event (constraint's entities),
  0x001B6100(id), then without points world->removeConstraint with the world's
  lock byte (+0x12C) saved, cleared, restored.
- 0x001B2DA0 getContactPoint(id) = points + map[id] * 0x20; 0x001B2DC0
  getContactPointProperties(id) = properties + map[id] * 0x1C;
  0x001B2DE0 (thiscall on the id map): the ids whose entry is not 0xFF, pushed
  as u16; 0x001B2E30 slot 7: `add ecx, 0x30; jmp 0x001B2DE0`.
- 0x001B2E40 processContact: the agent's points (0x30 bytes, id at +0x20)
  copied into the constraint's points by id; then the process event as the
  report manager's (delay at +0xC).
- 0x001B2FC0 the contact constraint's destructor (thiscall, no vftable store):
  frees properties, points, id map; calls ~hkConstraint (0x001AD3B0).
- 0x001B3080 destructor (constraint leaves the world if it has points),
  0x001B3100 constructor(world, entity A, entity B) (0x001B6470, setBodyA /
  setBodyB, delay 1), 0x001B3180 deleting destructor.
- 0x001B30F0 slot 4 of both managers: `if (this) delete this` (the reconstruction
  keeps the NULL test with an asm barrier).
- Factory (vftable 0x002B3078): 0x001B2F10 constructor, 0x001B31B0
  createContactMgr (0x120 bytes, class 0x1D, no NULL test).

## Other functions of the block

- 0x001B3220: slot 1 of the world's +0x250 object (vftable 0x002B1E9C):
  (hkBool* result, collidable A, collidable B): 1 when either owner is fixed
  (+0x40) or either motion's type (slot 6) is 6, else 0. hkSimulationIsland's
  addCollisionPair sets an agent entry's backstep count to 0 for such pairs,
  -1 otherwise (name hypothesis: needsBackstepping).
- Inline constructors emitted here: 0x001B3270 hkConstraintCinfo (bodies and
  user data 0), 0x001B32F0 the rigid constraints' cinfo (calls 0x001B3270;
  the ragdoll / limited hinge cinfo constructors call it), 0x001B32A0
  hkPhantomCinfo (hkWorldObjectCinfo's), 0x001B32C0 hkShapePhantomCinfo
  (0x001B32A0, then the identity transform at +0x20).
- getClassType of the abstract classes: 0x001B3280 hkConstraint (vftable
  0x002B21F8 -> 0x0037B66C), 0x001B3290 hkPhantom (0x002B2030 -> 0x0037B694),
  0x001B32B0 hkShapePhantom (0x002B2110 -> 0x0037B6BC).
- Skipped (exception-unwind only): 0x001B2F60 (hkArray<u8> destructor; called
  only from the unwind funclets at 0x0021864E and 0x00218AF3) and 0x001B2F90
  (hkArray of 0x20-byte points; funclets 0x00217A22, 0x00218659, 0x002187F3,
  0x00218933).

## Harness notes

- The events are locals: compared with deref= at each callback, only the bytes
  the function writes (+0x10 is written by the callees).
- The point copy of the report manager's added event lives in the frame; its
  contents cannot be compared (deref has no second indirection).
- The listeners' status (+0x20) is written by the world callback's stub
  (out= through argument 1).
