# Singletons 0x001BF500-0x001BF6F3

src/havok/hkbase/hkSingletons_001BF500.cpp. In the gap 0x001BF000-0x001BF86F, which is Havok
up to 0x001BF6F3 and CRI from 0x001BF700 (block_204500_scope.md, "Addition").

## Observed
- Node 0x002E4810 -> 0x001BF570 (missed by Ghidra): 0x14 bytes, class 0x0C, vftable 0x002B36D4,
  hkArray of 4-byte entries at +8; destructor 0x001BF500, deleting destructor 0x001BF5B0.
- Node 0x002E481C -> 0x001BF5E0 (missed by Ghidra): 0x18 bytes, class 0x13, vftable 0x002B36D8,
  a word at +8 (0) and an hkArray of 12-byte entries at +0xC whose first word is a
  reference-counted string (released through hkString's 0x001852F0); destructor 0x001BF650,
  deleting destructor 0x001BF620.
- No code reads the instances 0x0037B888 / 0x0037B88C: purpose unknown, names descriptive.

## Status
All six VALIDATED. Not reconstructed: 0x001BF1C0 (slot 4 of the collision agent vftable
0x002B3694, timer "TtConvexSweep"), which belongs to the object file of 0x001BEEC0 (part 2).
