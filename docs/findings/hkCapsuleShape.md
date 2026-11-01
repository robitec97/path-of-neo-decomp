# hkCapsuleShape.cpp (Havok, 0x00185730-0x00186225)

- Observed: vftable 0x002B0A00 (also referenced at 0x002B14C8 / 0x002B1610 as a deleting-destructor slot); 0x30 bytes, memory class 0x22. Both vertices carry the radius in w; slot 12 returns a vertex with its id (0 or 0x10, the byte offset from +0x10) ORed with 0x3F000000 in w, the encoding the shared slot 13 (0x0019A110) reads back.
- Observed: 0x00185850 / 0x00185A20 are thiscall members that ignore `this`; castRay calls them with the capsule in ECX.
- Observed: castRay builds a local hkSphereShape (0x0019ACA0) for the caps, calls its castRay (0x0019AAB0) directly and destroys it with ~hkSerializable (0x000FF158); the sub-cast's input sets only from/to and +0x24 (NULL filter), +0x20 is left as the stack held it. It also calls the game's out-of-line hkSimdReal(float) copy 0x000FA325.
- Observed: the info constructor 0x001861E0 is what the game calls hkShellShape (SX2LevitateSystemController.cpp): it stores the capsule vftable, so the levitation shell is a capsule.
- Harness: the mutation "(|ca| + b*b unrounded)" in closestPointsLineLine's parallel threshold is not detected (it only moves the threshold by an ulp); the other mutations tried fail as expected.
