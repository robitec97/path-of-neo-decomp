# hkShapeCollectionAgent.cpp (0x00194290-0x001950DC)

## Observed
- One agent per child the input's filter (input +4, slot 0, hidden hkBool
  result; arguments: input, other body, collection body, collection, key)
  accepts; key/agent pairs in an array with room for four in the object.
- The constructor reserves the child count (doubling the capacity at least);
  slot 7 asks the filter again for every child and adds, updates (child's
  slot 7) or removes (cleanup, last pair moved into the gap) agents.
- linearCast (0x00194590) never advances its pair pointer: the first pair's
  agent casts once per pair, with that pair's child shape. Reproduced as is.
- getPenetrations stops at the collector's early-out flag (+4).
- The symmetric statics are template copies in an earlier object
  (0x00192FF0, 0x00193050, 0x001930B0; Havok part 1's range); declared in
  hkShapeCollectionAgent.h and referenced by address.
- 0x00194E20 (symmetric slot 7) was missed by Ghidra: config/function_overrides.d.
