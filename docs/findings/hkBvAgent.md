# hkBvAgent.cpp (0x00197DB0-0x00198DFC)

The bounding volume agent (Havok's names "LthkBvAgent", "TthkBvAgent",
"Stchild", "checkBvShape"), src/havok/hkcollide/agent/hkBvAgent.cpp.

## Observed
- A HK_SHAPE_BV shape holds a bounding volume shape (+0x0C) and a child
  (+0x10). The agent keeps an agent for the volume (+0x0C) and, while the
  volume's getPenetrations (or, for casts, linearCast) reports anything, one
  for the child (+0x10), made on demand through the dispatcher; it is cleaned
  up when the volume no longer touches.
- getPenetrations only tests the volume.
- The "anything reported" collectors are stack objects with vftables
  0x002B0F4C (pairs; slot 1 0x001A3E80) and 0x002B0F54 (points; slot 1
  0x001A3E90, FLT_MAX at +4 and +0x1C).
- Also here: the agents' shared deleting destructor 0x00198CF0 (calls the
  folded hkBaseObject vftable store 0x001835D0), the point collectors'
  deleting destructor 0x00198AC0 (written out by hand: the collector classes
  keep inline destructors for their stack objects), and 0x00198BF0 (`*result
  = true`, slot 6 of the symmetric agents and of the game's
  SX2BlendAnimationJoint vftable; linker-folded).
- 0x00198AA0 (symmetric slot 7) was missed by Ghidra: config/function_overrides.d.

## Harness notes
- The static symmetric wrappers call cdecl statics whose argument reads the
  harness does not follow; the extra words above the four arguments are masked
  with argmask (the collector words kept).
