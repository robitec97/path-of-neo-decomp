# SX2Constraints.cpp (`0x00100BA4`–`0x00100DAC`)

Breakable joints, `src/Matrix/Shared/havok/SX2Constraints.cpp/.h` (file name a hypothesis:
no `__FILE__`; alphabetical between SX2CollisionMesh and SX2ContactEventHandler). 11
functions, all VALIDATED.

- **observed** `.rdata` `0x0029F1AC`–`0x0029F23F`: the per-file Havok triple and the
  vftables of SX2BreakableBallSocket (base hkRagdollConstraint) and SX2BreakableHinge (base
  hkLimitedHingeConstraint), each with hkEntityListener at +8.
- **observed** Both are 0x100 bytes, memory class 0x27, created by `0x0010989A`: +0xE0 the
  SX2Physics, +0xE4 = 1, +0xE8 breaks left, +0xF0 the break impulse (set by the creator).
- **observed** Slot 9 runs the library's slot 9 first, then scans the solver results (slot 5:
  8-byte records, impulse first; slot 6: count): the first |impulse| >= threshold breaks the
  joint: while breaks are left (>= 0) the threshold is multiplied by 0.9 and one break is
  used, else `SX2Physics 0x00104370` removes the joint. NaN impulses never break.
- **observed** `0x00100BA4` (`jmp 0x001AD3B0`) is the out-of-line ~hkRagdollConstraint; the
  library's own hkRagdollConstraint deleting destructor (`0x001AD980`) calls this copy (the
  linker kept the game's COMDAT).
- Reconstruction: the out-of-line destructor and the +8 deleting-destructor thunks are
  written out (clang aliases empty inline destructors and inlines vector deleting
  destructors in its thunks); the joints' destructors keep an empty statement (MSVC restores
  both vftables).
