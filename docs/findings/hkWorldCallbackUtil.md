# hkWorldCallbackUtil and the contact managers (Havok part 3, 0x001B1E60-0x001B32FF)

Part of the assignment Havok 0x001B0000-0x001BEFFF. Split: 0x001B0000-0x001B1E5F is
hkSimulationIsland (Havok part 2's file, its object starts at ~0x001AFE40);
0x001B1E60-0x001B32FF this file and the contact managers (me); forks: 0x001B3300-0x001B66FF
(dynamics classes), 0x001B7100-0x001BD83F (geometry utility), 0x001BD840-0x001BEFFF
(keyframe/inertia/grenade/agent register utilities); 0x001B6710-0x001B7020 is hkmath (not ours).

## Done (VALIDATED, 100% coverage, 64 seeds)

src/havok/hkdynamics/world/util/hkWorldCallbackUtil.cpp, 18 functions:
0x001B1E60 fireActionAdded, 0x001B1ED0 fireActionRemoved, 0x001B1F40 fireEntityAdded,
0x001B1FB0 fireEntityRemoved, 0x001B2020 firePhantomAdded, 0x001B2090 firePhantomRemoved,
0x001B2100 fireConstraintAdded, 0x001B2170 fireConstraintRemoved, 0x001B21E0
fireContactPointAdded, 0x001B2270 fireContactPointRemoved, 0x001B2300 fireContactProcess
(not data-referenced before; reached from 0x001B2890/0x001B2E40), 0x001B2390 fireWorldDeleted,
0x001B2400 fireIslandActivated, 0x001B24E0 fireIslandDeactivated, 0x001B25C0 firePostSimulate,
0x001B2660 firePostCollide, 0x001B26F0 fireIslandPostIntegrate, 0x001B2780 fireIslandPostCollide.

Pattern: call slot N of every non-NULL listener, last to first (size read once, data
reloaded), then remove the NULL entries (removed listeners), shifting the rest down.
fireIslandActivated/Deactivated then do the same for the activation listeners (entity +0x70)
of each of the island's entities (island +0x3C), re-reading the entity for every call.
firePostSimulate also calls slot 1 of hkWorld::getC0() (0x001A6870) if not NULL.

Listener slots (hkCollisionListener 0x0029F260 has three): 0 contact point added, 1 removed,
2 process. Part 2's hkdynamics.h calls slot 1 "confirmed" and slot 2 "removed": the
contact managers show slot 1 fires on removal (0x001B2820, 0x001B2CF0) and slot 2 when the
entities' process-callback delay (entity +0x5C, u16) runs out (0x001B2890, 0x001B2E40).
Event of removal/process: {u16 id; contact mgr; entity A; entity B; +0x10 cleared by fire}.

Fixtures: config/stub_stack_bytes.d/hkWorldCallbackUtil.tsv (fake slots 0x5A700000-0x5A70000C,
0x5A710004).

## Remaining (analysed, not written; stopped at the owner's wrap-up)

Report contact manager (vftable 0x002B304C: 0x1B2F30 ??_G, 0x1B2920, 0x1B2820, 0x1B2890,
0x1B30F0, 0x1B2810, 0x1B2810, 0x1B60D0), 0x18 bytes {vptr; u16 memSize +4; world +8;
entity A +0xC; entity B +0x10; skip count +0x14}:
- 0x001B2810 `return 0` (ret 4); 0x001B2820 removeContactPoint(u16 id): event, fire 0x1B2270,
  0x1AFC70 for each entity with collision listeners (+0x64); 0x001B2890 process (ret 0x10):
  --count, at 0 count = min(entA+0x5C, entB+0x5C)+1, fire 0x1B2300 + 0x1AFCE0;
  0x001B2920 addContactPoint(bodyA, bodyB, input, cp) (ret 0x10): point velocities (motion
  slot 0x58), projected velocity ((d.y+d.x)+d.z of (velB-velA)*normal), added event
  {u16 id 0, this, bodyA, bodyB, +0x14 cp, +0x18 props(local), +0x1C projVel, +0x20 status 0},
  fire 0x1B21E0 + 0x1AFC00, returns 0.
- Factory2 ctor 0x001B2A20, create 0x001B2A40 (alloc 0x18 class 0x1D); Factory1 ctor
  0x001B2F10, create 0x001B31B0 (alloc 0x120, ctor 0x1B3100(world, entA, entB));
  shared ??_G 0x001B2F30 (0x1835D0 then deallocate memSize class 0x1D).

Simple constraint contact manager (vftable 0x002B3080: 0x1B3180, 0x1B2AA0, 0x1B2CF0,
0x1B2E40, 0x1B30F0, 0x1B2DC0, 0x1B2DA0, 0x1B2E30); constraint embedded at +0x10 (point
count +0xA4):
- 0x001B2AA0 addContactPoint: >250 points -> 0xFFFF; first point -> world->addConstraint;
  id = 0x1B62F0(&cp,&props) (full EAX pushed to slot 2: argmask needed); friction
  fsqrt(fB*fA) -> props+8, restitution fsqrt(rB*rA) -> props+0xC (x87); cp copy (w via x87);
  status 1 -> slot 2(id), 0xFFFF; else x87 props+4/+0x14/+0 with constants 0x283CE4,
  0x2B3074, 0x27ECD0, 0x2828DC.
- 0x001B2CF0 removeContactPoint (event uses constraint entities +0x1C/+0x20; 0x1B6100;
  last point -> world->removeConstraint with m_locked +0x12C saved/cleared/restored);
  0x001B2DA0, 0x001B2DC0 (point / properties by id); 0x001B2DE0 (ids != 0xFF into
  hkArray<u16>), 0x001B2E30 (thunk +0x30); 0x001B2E40 (copy result points, process count
  +0xC); 0x001B2FC0 constraint dtor (EH frame); 0x001B3080 dtor; 0x001B30F0 `if (p)
  p->slot0(1)`; 0x001B3100 ctor; 0x001B3180 ??_G.
- 0x001B3220 (hkBool*, bodyA, bodyB): true if an entity is fixed (+0x40) or its motion type
  (slot 0x18) is 6; 0x001B3270, 0x001B3280/0x001B3290/0x001B32B0 (class type getters
  0x37B66C/0x37B694/0x37B6BC), 0x001B32A0, 0x001B32C0, 0x001B32F0 (small ctors).
- Not needed: 0x001B2F60, 0x001B2F90 (array destructors used only by EH unwinding).
