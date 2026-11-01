# hkNullCollisionFilter's class-description functions (0x00206EE0-0x00206F89)

src/havok/hkcollide/filter/hkNullCollisionFilter.cpp (class from Havok part 2's hkdynamics.h).

## Observed
- 0x00206EE0: vftable 0x002B1EBC slot 3 returns 0x003969F0, the hkClass "hkNullCollisionFilter"
  that the static initializer 0x0021AED0 builds with the function table 0x002B9FF4.
- Table 0x002B9FF4: 0x00206F30 create (allocateChunk(0x18, 0x22), inline constructor),
  0x00206EF0 loaded-object fix-up (placement construction: NULL test, then the store-free
  constructor 0x001B6570), then three empty 0x001D66A0.
- hkWorld.tsv binds `?getClassType@hkNullCollisionFilter@@UAEPBVhkClass@@XZ` to 0x00206EE0, so the
  definition here is a thiscall function with its own name (bound by address).

## Status
All three VALIDATED (functions missed by Ghidra: function_overrides.d). Only the class
description's table refers to 0x00206EF0 / 0x00206F30 (object creation by class, serialisation).
