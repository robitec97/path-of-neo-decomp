# hkTypedBroadPhaseDispatcher and pair sort (0x00206960-0x00206C7F)

src/havok/hkcollide/dispatch/hkTypedBroadPhaseDispatcher.cpp (includes Havok part 2's
hkdynamics.h for hkBroadPhaseListener, hkBroadPhaseHandlePair and the dispatcher class).

## Observed
- The world's dispatcher (0x104 bytes, class 0x22, world +0x138): listeners[8][8] indexed by
  the handles' types (handle +8 = hkCollidable::m_type), a null listener at +0x100
  (vftable 0x002B9FE4: deleting destructor 0x00206970, two `ret 4` slots 0x001B60D0).
- 0x00206B20 constructor, 0x00206960 destructor (only the member's inline destructor: stores
  0x002B1E48 at +0x100). hkdynamics.h's class declares neither, so both are thiscall free
  functions (hkTypedBroadPhaseDispatcher_construct/destruct_...); hkdynamics.h already refers to
  0x00206B20 as hkTypedBroadPhaseDispatcher_ctor_00206B20 (bound by address).
- 0x002069A0 addPairs: merge of the sorted new / removed pair lists (ids at handle +4,
  unsigned), equal pairs skipped, removed pairs to slot 2, new pairs through the filter's
  slot 0 (owners = handle - 0x10, NULL kept) to slot 1.
- 0x00206C30 is a sort (each pair ordered by id, then quicksort 0x00206B60), not a duplicate
  removal: hkdynamics.h's name hkBroadPhaseHandlePair_removeDuplicates_00206C30 is a misnomer.
- 0x00206970 is folded with the deleting destructor of the world listener 0x002B1E5C.

## Harness notes
- clang drops MSVC's NULL test of handle - 0x10 (the handle was read before / the result goes
  to a reference): empty asm barriers keep it.
- The comparison object of the quicksort is passed as one byte with stale upper bytes:
  argmask=0x00206B60:3:0xFF. Page 0 is poked so NULL handles read defined ids.

## Status
All six VALIDATED (0x00206970 as a generated function).
