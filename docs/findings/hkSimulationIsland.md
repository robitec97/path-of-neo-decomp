# hkSimulationIsland.cpp (Havok part 2) — 0x001AFE40-0x001B1E5F — NOT YET WRITTEN

Analysis only; no source file exists yet. The declaration is ready in
`src/Matrix/Shared/havok/HavokLib.h` (hkConstraintOwner + hkBroadPhaseListener
bases, all fields named, slots 1-5, listener overrides, every method with its
address). The file's first function is below 0x001B0000, so it stays with
Havok part 2's range.

## Layout (from the constructor 0x001B1030 / destructor 0x001B10F0)

- +0x00 vftable 0x002B2FDC (dtor 0x001B1E30 deleting, slots 1 removeConstraint
  0x001AFF40, 2 addConstraintInfo 0x001AFE40, 3 removeConstraintInfo
  0x001AFE90, 4 m_14 += n 0x001AFEC0, 5 m_14 -= n 0x001AFED0); +4 size (operator
  new); +8..+0x18 counts zeroed by the first base's constructor; no reference count.
- +0x1C hkBroadPhaseListener (0x002B1E48, then 0x002B2FD0: thunk 0x001B10E0,
  addCollisionPair 0x001B0C60, removeCollisionPair 0x001AFFD0).
- Destructor frees 0x8C, 0x80, 0x74 (8-byte), 0x68 (16), 0x58, 0x4C, 0x3C (4),
  then stores 0x002B1E48 at +0x1C and hkBaseObject's 0x0029EAFC at +0.

## Functions decoded (asm read; to reconstruct)

- 0x001AFEE0 removeEntity: swap-last from m_entities (index entity+0x58),
  entity island / index cleared, slot 5(-motion slot 5 count), m_28 = 1.
- 0x001AFF40 removeConstraint: ordered remove from m_constraints, slot 10
  info, own slot 3, m_28 = 1, constraint +0x14 = 0, reference released.
- 0x001B0880 removeAction (ordered remove, action +0x10 = 0, m_28 = 1);
  0x001B0B10 addPendingPair (m_74 push); 0x001B0B50 addEntity (slot 4 with
  the motion slot 5 count); 0x001B0BB0 addConstraint (slot 10 info, own slot
  2, reference, +0x14 = island); 0x001B0C20 addAction.
- 0x001B08E0 integrate(input): actions slot 5 (input + 0x10); without
  constraints: timer "TtIntegrate", each entity's motion slot 2 (step info,
  world + 0xE0 gravity) then slot 1; with constraints: cdecl solver
  0x001B5D30(input+0x10, input+0x20, input+0x50, gravity, island, entities,
  n, constraints, n).
- 0x001B09F0 shouldDeactivate(result, info): x87 timers m_34 / m_38 against
  world +0x30 / +0x34, entity deactivators (+0x54, hkEntityDeactivator slots
  5 / 6 with (hkBool*, entity)), high-frequency counter m_2C (s8, 5 passes).
- 0x001B0EF0 / 0x001B0F90: hkLocalArray<hkProcessCdPoint> (0x30 bytes) ctor / dtor.
- 0x001B1260 processPairs: sorts both lists (0x00206C30), local agent array
  (m_agents.size + numNew), cursors m_98 (input) / m_9C / m_A0 / m_A4,
  dispatcher listener = island + 0x1C, addPairs, copy the rest, copy back
  (exact reallocation, memory class 0x12).
- 0x001B0C60 addCollisionPair (listener this): merge by handle ids; activates
  the other island; uninitialised island (m_30 == 0): addPendingPair on it;
  island merge request unless either entity is fixed; contact manager from
  dispatcher m_qualityObjects[respA][respB] slot 1; agent from
  m_createFuncs[shapeTypeA][shapeTypeB] (cdecl); no agent or no manager: the
  manager's slot 4 (it deletes itself); entry +0x0C = -1 (both fixed or
  keyframed) or world+0x250 slot 1 ? 0 : -1.
- 0x001AFFD0 removeCollisionPair: found in the merge: copy up to it, agent
  slot 5 then manager slot 4, skip; else remove from either island's m_74
  (swap-last) or from the other island's agent list (ordered).
- 0x001B1450 collideBroadPhase: timers, two local pair arrays (world +0x238),
  stack buffers for handles / AABBs, getAabb with tolerance * 0.5, broad phase
  slot 5 (handles, aabbs, n, new, del), m_74 appended, processPairs, m_30 = 1.
- 0x001B17C0 / 0x001B1A70 narrow phase with / without backstepping (world
  +0x23E); agents slot 4 processCollision, manager slot 3; backstep counter
  entry +0x0C, times world +0x244 + n * +0x248, listener world+0x254 (+0x0C
  mode 2, +0x10 threshold, -1000.0f), 0x001B0280 (custom convention: EAX =
  output; min point distance, x87) and 0x001B0320 (bisection on the motions'
  time +0x7C through motion slot 29 (+0x74), step limit world +0x24C;
  0.5f constant 0x0027EADC).
- 0x001B1BA0 collide; 0x001B1BE0 getEdges (actions via hkInplaceArray<.., 10>,
  constraints, agents; entity index +0x58; fixed entities skipped).
