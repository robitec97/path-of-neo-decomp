# hkSphereSphereAgent (hkcollide), 0x00190F20-0x00191649

src/havok/hkcollide/agent/hkSphereSphereAgent.cpp; the shared collision
declarations are in src/havok/hkcollide/hkcollide.h (created with this file;
used by the other agent files of parts 1 and 3).

## Observed

- Timer "TtSphereSphere" (0x002B0CC8) / "Et" (0x002B0B44): Havok's monitor
  stream (current 0x003969DC, end 0x003969E0): entries of three words, the
  timer name and the low word of `rdtsc`.
- vftable 0x002B0CA8: slot 0 the agents' shared deleting destructor
  0x00198CF0, 3 the generic linear cast 0x0019E730, 6 0x0019CD00, 7 the empty
  0x001896F0. Registered for (4, 4) with the static functions and the
  closest-points-based linear cast 0x0019E350.
- The creation function 0x00190F50 (missed by Ghidra) sets no reference
  count: the agents keep the size word at +4 but are not reference counted.
- The scalar distance arithmetic is x87 (53-bit precision under the game's
  control word): maxDist = tolerance + rB + rA; the contact point lies at
  0.5 * dist + rB from B along the normal (processCollision) or on B's
  surface (getClosestPoints); coincident centres use the x axis (0x002E47C0).
- hkContactPoint keeps the distance in the w lane of the position (not of
  the normal).
