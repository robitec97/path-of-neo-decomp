# hkEntityCallbackUtil.cpp (0x001AFA90-0x001AFD4F, and 0x001AFAB0) and hkPhantomBroadPhaseListener.cpp (0x001AFD50-0x001AFE3F)

Agent hk-island, 2026-11-02. All functions VALIDATED (100% coverage, 64 seeds).

## src/havok/hkdynamics/entity/util/hkEntityCallbackUtil.cpp

- 0x001AFAB0 hkWorldObject's getClassType (slot 3 of 0x002B1E1C; Ghidra missed
  it): &hkClass "hkWorldObject" (0x0037B61C). hkEntity's (0x001AFA80, the
  object's first function) is in src/havok/hkdynamics/entity/hkEntityClass.cpp.
- 0x001AFAC0 hkWorldObjectCinfo::hkWorldObjectCinfo (filter info 0, shape NULL,
  broad phase type 1, empty properties array), 0x001AFA90
  hkEntityCinfo::hkEntityCinfo (the base's, then collisionResponse 1,
  processContactCallbackDelay 0xFFFF). Out-of-line copies of inline
  constructors; config/symbols.d/hkWorld.tsv already bound their names.
- 0x001AFAE0 fireEntityDeleted / 0x001AFB70 fireEntityRemoved (cdecl, entity):
  the entity listeners (+0x7C) last to first (size read once), slot 1 / 2 with
  the entity; then the constraints (+0x88) and actions (+0x94) first to last
  (size re-read), NULL entries skipped: slot 1 / 2 of their hkEntityListener
  part at +8.
- 0x001AFC00 / 0x001AFC70 / 0x001AFCE0 fireContactPointAdded / Removed /
  Process (entity, event): event +0x10 = the entity (the world's versions
  clear it: "callback fired from"), then slot 0 / 1 / 2 of the collision
  listeners (+0x60) last to first, then the NULL entries removed (ordered,
  size re-read in the shift loop). Callers: the contact managers
  (hkContactMgrs.cpp).

Test note: fake listener slots 0x5C1A0000-0x5C1A0008
(config/stub_stack_bytes.d/hkEntityCallbackUtil.tsv). Fake addresses must be
unique across the tree: 0x5A740000.. was already taken (popping 0 bytes),
which unbalanced the stack and failed every run.

## src/havok/hkdynamics/phantom/hkPhantomBroadPhaseListener.cpp

The world's default broad phase listener (hkWorld +0x13C, a 4-byte object
with vftable 0x002B1E5C: deleting destructor 0x00206970 outside this block,
0x001AFD50, 0x001AFDD0; Ghidra missed both: config/function_overrides.d).
Name hypothesis (behaviour).
- 0x001AFD50 addCollisionPair(pair): when handle A's type (+8, the
  collidable's m_type) is 2 (phantom), A's owner (phantom) slot 7
  addOverlappingCollidable(collidable B, hkBool 0); the same for B. The hkBool
  is built in the argument slot (`push ecx; mov byte [esp], 0`): upper bytes
  stale, compared on the low byte (callee_types row of 0x001AC770).
- 0x001AFDD0 removeCollisionPair(pair): slot 8 removeOverlappingCollidable;
  the second call is a tail jump.
- The collidable of each handle is NULL-tested even after the handle was read
  (`handle ? handle - 0x10 : 0`); the reconstruction keeps the test with an
  asm barrier on the handle; the tests read page 0 for NULL handles.
