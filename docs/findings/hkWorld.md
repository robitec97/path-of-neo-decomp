# hkWorld.cpp (Havok part 2) — 0x001A6080-0x001AB9CF

`src/havok/hkdynamics/world/hkWorld.cpp`, declarations in
`src/havok/hkdynamics/hkdynamics.h` and `src/Matrix/Shared/havok/HavokLib.h`.
Config: `config/{symbols,generated_functions,function_overrides,custom_conventions,callee_types}.d/hkWorld.tsv`.

## Object file

One object: hkWorld and the classes it defines inline (rigid body cinfo
functions 0x001A6080-0x001A61E0, hkEntity / hkWorldObject methods, the
backstepping listener, the null contact manager factory, hkNullCollisionFilter's
constructor / destructors, the island pair collector, the local arrays, the
island merge / split, motion type changes, the step, construction and
destruction). Its .rdata (vftables 0x002B1E1C-0x002B1FB8, timer strings
0x002B1EDC-0x002B1F40) bounds it; the next object (hkUnaryAction, 0x001AB9D0)
starts after 0x001AB9CF.

## Status (end of session)

119 functions (PON_FUNC + generated rows). All were VALIDATED in
individual runs during the session except:

- 0x001A8E30 splitSimulationIslands: no failures; the last run was PARTIAL
  (97 %: the target islands' constraint `reserveMore` and the dead agent
  `setSize` growth). The test was fixed (constraint sizes poked, the dead
  range 0x001A93AE-0x001A93C1 declared); re-validation was running at the
  end of the session.
- 0x001A8D10 removePhantom: PARTIAL 99 % with the old (wrong) broad phase
  vftable; the test now uses the "bpw" fixture; re-validation was running.
- Several batches were stopped before they recorded: a final recorded run of
  the whole file was started (`validate.py -j 4` over every address); check
  build/validation_results.json for its outcome.

Not reconstructed (EH-unwind-only, unreachable from code): operator deletes
0x001A6780 / 0x001A67A0 / 0x001A67F0 / 0x001A6840, array destructors
0x001A76F0 / 0x001A7720 / 0x001A7750 (the port's stubbed.txt lists
`hkArray_destruct_001A7750`: something in the port references it), and
0x001A6810 (the cast collector base's deleting destructor, never emitted).

## Folded functions and shared bodies

- 0x001A8060 / 0x001A7E90: hkLocalArray<hkWorldObject*> constructor /
  destructor, also hkLocalArray<int> (the island split's union-find arrays;
  bound in symbols.d).
- 0x001D66A0 (the library's empty function) is the union-find's destructor
  (called with ECX = the object; `hkUnionFind_destruct_001D66A0`).
- 0x001A7820 isCollisionEnabled serves two vftables of hkNullCollisionFilter
  (CC and ray / collidable).
- ~hkBacksteppingCollisionListener is the folded empty destructor 0x001835D0.
- hkBroadPhaseListener's slots 1 / 2 are _purecall (bound to 0x001FA474,
  declared non-pure: clang traps an abstract class's deleting destructor).
- 0x001A7870 (hkNullCollisionFilter's deleting destructor) and its thunks
  0x001A7850 / 0x001A7860 are generated rows (the Mac build trapped on 0x001A7870).

## Harness notes

- `this` is 0x4F000100: world fields are 0x4F000100 + offset. Several early
  tests poked 0x4F000000 + offset (fixed: m_entitiesToRemove, m_constraintsToRemove,
  m_entitiesToCleanUp, the world's dispatcher at +0x138 = 0x4F000238).
- Virtual calls need real vftables whose slots pop the right argument bytes:
  broad phase 0x002BA080 (slots 1 / 3 / 5 / 9), shapes 0x002B1610 (getAabb
  slot 6), phantoms 0x002B20D0, SX2CollisionFilter's CC vftable 0x0029EFCC
  (not 0x0029EFC0, the shape collection one), islands 0x002B2FDC, actions
  0x0029EAA8, constraints 0x002B2428 (slot 10 ret 4), motions 0x002B32A8
  (slot 5 returns 0x80), deactivators 0x002B3204 (slots 5 / 6 take two arguments).
- The dispatcher's addPairs is stubbed; its effect on the island pair
  collector (a local) is written with `out=0x002069A0:**0x40500124@...`
  (through the listener pointer the function stores at dispatcher + 0x24).
- `out=` stack indices count from 0 (getEntities' array is `0@`).
- NULL-handle tests in the original (`h ? h - 0x10 : 0` passed by reference)
  need an asm barrier (`hkHandleCollidable`, `hkOtherCollidable`), else
  clang drops the test.
- `&object->m_collidable` NULL tests (only for object 0xFFFFFFF4) are
  declared dead with that proof.

## Names and open questions

- World +0x250 (vftable 0x002B1E9C, `hkWorldObject250`): slot 1 (0x001B3220)
  answers true when either collidable's entity is fixed or keyframed (motion
  type 6); the island stores 0 / -1 in a new agent entry's +0x0C from it
  (backstep counter). Real name unknown.
- hkBroadPhaseCastCollector slot 1 (0x00206D10) takes (handle, cast index)
  and returns a float in ST0 (declaration corrected; not reconstructed).
- 0x00206C30 sorts pairs (renamed `hkBroadPhaseHandlePair_sort_00206C30`).
- hkMotion slot 5 returns a count (0x80 for the motions seen) that the island
  sums at +0x14; slots 1 / 2 are the integration steps (names hypotheses).

## Remaining in Havok part 2's range (0x001A0000-0x001AFFFF, plus hkSimulationIsland.cpp)

Not started (priority for the port: island, rigid body, phantoms, cinfo):
- hkSimulationIsland.cpp 0x001AFE40-0x001B1E5F: analysed, see hkSimulationIsland.md.
- 0x001AFD50 / 0x001AFDD0: the world's phantom broad phase listener (vftable
  0x002B1E5C), and hkEntityCallbackUtil 0x001AFAE0-0x001AFD4F; cinfo
  constructors 0x001AFA90 / 0x001AFAC0.
- 0x001AB9D0-0x001ABBBF hkUnaryAction; 0x001ABBC0-0x001AD35F phantoms
  (hkAabbPhantom, hkShapePhantom, hkSimpleShapePhantom, hkCachingShapePhantom);
  0x001AD360-0x001AE7FF constraints (ragdoll / limited hinge and their data
  cinfo functions); 0x001AE800-0x001AF69F hkRigidBody; 0x001AF6A0-0x001AFA8F
  hkWorldCinfo / class functions / constraint cinfo functions.
- 0x001A0000-0x001A607F: shape utilities (box-box manifold removePoint
  0x001A15D0 / addPoint 0x001A1650, declared in
  src/havok/hkcollide/hkBoxBoxCollisionDetection.h; the hit-flag collectors'
  slot 1 0x001A3E80 / 0x001A3E90; hkAabbUtil 0x001A4070, ...). The boundary
  with the object that starts before 0x001A0000 (0x001A0150-0x001A1650) is to
  be confirmed.
