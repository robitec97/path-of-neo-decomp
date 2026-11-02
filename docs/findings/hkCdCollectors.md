# hkCdCollectors.cpp (Havok, 0x001A3E80 / 0x001A3E90)

- Observed: slot 1 of the pair collector vftable 0x002B0F4C (slot 0 0x00186480) sets the byte at +4
  (`ret 8`, the bodies are not read); slot 1 of the point collector vftable 0x002B0F54 (slot 0
  0x00198AC0) replaces the kept contact point (+0x10, 0x20 bytes: position with the distance in w,
  normal) when none is kept (+8 == 0) or the new distance is smaller (x87 compare; NaN never
  replaces), sets +8 and copies the distance into the early-out distance (+4).
- Ghidra missed both (vftable slots): config/function_overrides.d/hkCdCollectors.tsv. Defined as
  non-virtual methods of layout structs (hkFlagCdBodyPairCollectorSlots,
  hkClosestCdPointCollectorSlots) because hkBvAgent.cpp / hkIterativeLinearCastAgent.cpp declare the
  classes locally under their own names; the vftables stay the original's. Both VALIDATED.
