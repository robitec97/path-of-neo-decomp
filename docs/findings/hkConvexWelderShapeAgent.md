# hkConvexWelderShapeAgent.cpp (0x00198E00-0x001997BC)

## Observed
- Registered for (all, 20) and (20, all); 20 is hkConvexWelderShape's type
  (getType 0x0019A880 returns 20; the type-name function has no name for 20).
- Every query forwards to one child agent for the welder's +0x0C shape (its
  class description calls the member "compoundShapeToBeWelded"); the child
  body keeps the welder body's key and motion with the welder body as parent.
- The base agent's query slots are inline: the symmetric slots repeat them
  with swapped bodies; the static symmetric functions call the base statics.
- The statics ask B's type before the welded shape's.
- No strings; the class name is a hypothesis. A more specific agent for
  (convex, 20) ("TtConvexWelder", 0x001896B0-0x00189690) is registered later
  by the game.
- 0x001991C0 (slot 7) was missed by Ghidra: config/function_overrides.d.
