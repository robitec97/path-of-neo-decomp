# hkSimulationIsland.cpp (Havok part 2) — 0x001AFE40-0x001B1E5F

Agent hk-island, 2026-11-02. Source: src/havok/hkdynamics/world/hkSimulationIsland.cpp.
The class is declared in src/Matrix/Shared/havok/HavokLib.h (unchanged).
Config: function_overrides.d, symbols.d (both vftables), generated_functions.d
(0x001B1E30 ??_G), custom_conventions.d and callee_types.d (0x001B0280),
stub_stack_bytes.d (fake test slots 0x5C1A1xxx). The listener's adjustor thunk
0x001B10E0 (this - 0x1C, jmp 0x001B1E30) is written out as an ordinary
PON_FUNC (clang emits no symbol for MSVC adjustor thunks, so the port had no
function there).

Status: all 38 functions VALIDATED (100% coverage; 64 seeds, more for
removeCollisionPair 160, the backstepping 256, its narrow phase 192).
Mutations checked (all fail): the motion count's sign, the 5-check counter,
the backstep flag of new agents, swap-last vs ordered removal of pending
pairs, the exact reallocation, the handle buffer's rounding, the bisection
direction, the count-down comparison, an edge's second index, a dropped
velocity integration.

## .rdata of the object (0x002B2FC0-0x002B3047)

FLT_MAX 0x002B2FC0, "TtIntegrate" 0x002B2FC4, listener vftable 0x002B2FD0
(thunk 0x001B10E0, addCollisionPair 0x001B0C60, removeCollisionPair 0x001AFFD0),
island vftable 0x002B2FDC (0x001B1E30, removeConstraint 0x001AFF40,
addConstraintInfo 0x001AFE40, removeConstraintInfo 0x001AFE90, 0x001AFEC0
m_14 += n, 0x001AFED0 m_14 -= n), "StExamine" 0x002B2FF4, "St3AxisSweep"
0x002B3000, "StCalcAabbs" 0x002B3010, "LtBroadPhase" 0x002B301C, "InitMem"
0x002B3029 (unused here), "TtNarrowPhase" 0x002B3034, FLT_EPSILON 0x002B3044.

## Functions (all thiscall unless noted)

- Constraint owner slots: 0x001AFE40 addConstraintInfo(c, info): m_08 =
  max(m_08, info[0], info[1]); m_0C += info[1]; m_10 += info[2]; m_18 += info[3].
  0x001AFE90 removeConstraintInfo: the three sums only. 0x001AFEC0 / 0x001AFED0:
  m_14 += / -= n (motion slot 5 counts).
- 0x001AFEE0 removeEntity: swap-last by the entity's index (+0x58), entity
  island / index cleared, then **slot 4 with the negated** motion count (not
  slot 5), m_28 = 1.
- 0x001AFF40 removeConstraint (slot 1): ordered removal, constraint slot 10
  info, own slot 3, m_28 = 1, constraint +0x14 = 0, reference released.
- 0x001B0880 removeAction (ordered; action +0x10 = 0; m_28 = 1),
  0x001B0B10 addPendingPair (m_74 push), 0x001B0B50 addEntity, 0x001B0BB0
  addConstraint, 0x001B0C20 addAction.
- 0x001B08E0 integrate(input = world + 0x140): actions slot 5 (input + 0x10,
  iterated begin..end with the end computed once); without constraints the
  timer "TtIntegrate" and the entities last to first: motion slot 2 (step,
  world gravity) then slot 1 (step), timer "Et"; with constraints the cdecl
  solver 0x001B5D30(input+0x10, input+0x20, input+0x50, &gravity, island,
  entities, n, constraints, n).
- 0x001B09F0 shouldDeactivate(result, info): m_34 += dt, m_38 += dt (x87
  sums of two floats: identical to float sums); high = m_34 > world+0x30,
  low = m_38 > world+0x34. High: m_34 -= period, every entity's deactivator
  (+0x54, NULL fails) slot 5 must agree (no early out); then m_2C < 5:
  m_2C++ and false, else m_2C = 0 and true. Else low: m_38 -= period, slot 6;
  all agree: true **without touching m_2C** (its store at 0x001B0A9F is
  skipped by the jump to 0x001B0AA3).
- 0x001B0C60 addCollisionPair (this = island + 0x1C): copies the old entries
  ordered before the pair (ids handle+4, A then B, unsigned) from m_9C to
  m_A4; returns if m_agents.m_size != 0 and the entry at m_9C is the pair
  (the early exit jumps into the epilogue at 0x001B0EDB, before `push ebp`);
  else the new entry at m_A4: handles re-derived from the collidables (NULL
  tested), other island activated if inactive and not fixed, an island with
  m_30 == 0 gets the pair (addPendingPair) and nothing else, merge request
  unless an entity is fixed; contact manager = dispatcher
  m_qualityObjects[(s8)respA][(s8)respB] slot 1 (bodyA, bodyB, input); agent
  = m_createFuncs[typeA][typeB] (cdecl: bodyA, bodyB, input, mgr); no agent
  or agent +8 NULL: entry agent = 0 and the manager's slot 4 (it deletes
  itself); else +0x0C = -1 when both are fixed or have motion type 6, else
  world+0x250 slot 1 (0x001B3220) ? 0 : -1. m_A4 += 0x10.
- 0x001AFFD0 removeCollisionPair: m_28 = 1; the pair found at the merge
  cursor: entries before it copied, its agent released (agent slot 5, then
  its manager's slot 4), m_9C++; else removed (swap-last) from the pending
  pairs of entity A's island, then B's; else from the other island's agent
  list (ordered removal, agent released).
- 0x001B0280 (/GL: EAX = output, result in ST0) the smallest point distance
  (w lane), FLT_MAX for none (unrolled by 4 in the original).
- 0x001B0320 backstep(input, entry, output, threshold) (thiscall, ret 0x10):
  times +0x7C of both motions; motion slot 29 (+0x74, 0x001B5AE0 for
  0x002B32A8) sets a time (time, step dt). Each probe: output count 0,
  listener (world+0x254) +0x0C = 2, +0x10 = threshold, agent slot 4,
  classified 0 (listener cleared +0x0C, or a point below the threshold),
  1 (points, none below), 2 (no points). Phase 1 (times differ): the later
  motion to the earlier time; 1 returns; 2 bisects between the times (half =
  |tA - tB| / 2, x87, until half <= world+0x24C); still penetrating: the later
  motion back to the earlier time, entry +0x0C = -3, processed with -1000.
  Phase 2 (equal times, phase 1 result 0, or no penetration after bisection):
  both motions bisect from half the earlier time; finally penetrating: entry
  -3, both motions back to the original times, threshold -1000 (+0x0C not
  reset), processed again.
- 0x001B0EF0 / 0x001B0F90 hkLocalArray<hkProcessCdPoint> constructor /
  destructor (storage (n * 0x30 + 15) & ~15 on the memory manager's stack).
- 0x001B1030 constructor, 0x001B10F0 destructor (arrays freed last member
  first, then hkBroadPhaseListener's and hkBaseObject's vftables), 0x001B1E30
  deleting destructor (memory class 0x2D), 0x001B10E0 the listener's thunk.
- 0x001B1260 processPairs(new, n, del, n) (ret 0x10): nothing for 0 / 0; both
  sorted (0x00206C30); local agent array (m_agents.m_size + numNew); cursors;
  m_98 = world->m_collisionInput; the dispatcher's listener = island + 0x1C
  for addPairs (filter + 8, NULL tested), then dispatcher + 0x100 again; the
  rest copied; m_agents = the local (exact reallocation, memory class 0x12).
- 0x001B1450 collideBroadPhase(broadPhase, input): timers "LtBroadPhase",
  "StCalcAabbs", "St3AxisSweep", "StExamine", "lt"; two local pair arrays
  (world +0x238 each); stack buffers (inline hkLocalBuffer) for AABBs (n*32)
  and handles (n*4, the handle NULL only for an entity at 0xFFFFFFF4: dead);
  shape slot 6 getAabb(motion +0x20, tolerance * 0.5); broad phase slot 5
  (handles, aabbs, n, new, del); pending pairs appended to the new ones
  (m_74 emptied); buffers freed (handles first); processPairs; m_30 = 1.
- 0x001B17C0 / 0x001B1A70 narrow phase with / without backstepping, see the
  source comments; both end with the "Et" timer after the local array's
  destructor. Without backstepping the manager's slot 3 runs only when there
  are points; with backstepping always.
- 0x001B1BA0 collide; 0x001B1BE0 getEdges (actions through an
  hkInplaceArray<hkEntity*, 10> and action slot 6; constraints +0x0C/+0x10;
  agents' owners; fixed entities skipped; edges via setSize(n + 1)).

## Harness notes

- The listener methods are tested with this = 0x4F00011C (island 0x4F000100).
- Fake agents / managers / factories / shapes with vftables 0x4A1A1xxx and
  slots 0x5C1A1xxx (stub_stack_bytes.d). Fake addresses must be unique across
  the tree (the 0x5A7xxxxx range was taken).
- Unpoked arrays of the island under test (`this` is lazily filled) made the
  removeCollisionPair test walk random sizes (minutes per seed): every array
  a function may search is poked.
- NULL broad phase handles (never passed in practice) read page 0 in the
  tests (pokes at 0, 4, 0x20).
- The narrow phases' points: the agent's processCollision stub replaces the
  output's array pointer (out= through argument 3) with a fixed array whose
  count it sets; the reconstruction reads the pointer back from the output
  as the original does.
