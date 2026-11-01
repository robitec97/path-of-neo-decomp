# hkBvTreeAgent.cpp (0x001950E0-0x001975AC)

The bounding volume tree agent (timers "LtBvTree", "StNarrowPhase"),
src/havok/hkcollide/agent/hkBvTreeAgent.cpp and .h.

## Observed
- Registered for (all, bv tree) with the base agent (B is the tree) and
  (bv tree, all) with the symmetric one. Layout 0x40: partners (12 bytes: key,
  an unwritten word, agent) at +0x0C, the cached box of A in B's space at +0x20.
- The tree shape's slot 12 collects the keys of children overlapping a box;
  its +0x0C is the shape collection.
- prepareCollisionPartnersProcess (0x00195640): A's box in B's space grown by
  1.5 x the tolerance; with caching (0x002E4780, which the game clears through
  0x001950E0) nothing changes while every axis of both corners stays within
  half the tolerance of the cached box. Otherwise the cached box is replaced,
  the tree queried, and the partners updated: in place when 0x0037B21D is set
  (the hits in any order), else by sorting the hits (recursive quick sort
  0x001953A0) and merging into a temporary list in the memory manager's stack
  area (0x00195420 / 0x001954C0), which then replaces the partners. New
  children get an agent from the creation function argument (default
  0x00195130, the dispatcher's) or the null agent (0x0019CD10) when the
  input's filter refuses.
- prepareCollisionPartnersLinearCast (0x00195D30): the box grown along the
  cast path (0x00195180), always stored; hits always sorted first (and again
  in the sorted update). Its child bodies take A's motion and A as parent
  (the AABB variant: B's) - reproduced as in the original.
- getPenetrations (0x00196B10) and staticGetPenetrations (0x00196D30) were
  compiled without optimisation: they call the out-of-line hkBool constructor
  (0x000B4CE8), operator bool (0x000FA317), the collector's early-out getter
  (0x00192CE0), the collection getter (0x00117B81), hkVector4's constructor
  (0x000FA33B) and hkMemory::getInstance (0x000FA31F); written out as calls.
- The destructors and deleting destructors (0x00186620, 0x00186690,
  0x001866C0, 0x001880F0) and the base vftable 0x002B0A5C lie with an earlier
  object (Havok part 1's range), as do callers of 0x00195570 / 0x00195640.
- 0x00195130 and 0x00195620 were missed by Ghidra: config/function_overrides.d.

## Harness notes
- Fixtures give every pointer the original dereferences a stub vftable or
  real memory (a NULL agent pointer or a missing memory manager makes both
  builds call garbage addresses whose stack cleanup the harness can only guess).
