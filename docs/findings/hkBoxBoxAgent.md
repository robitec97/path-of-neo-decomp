# hkBoxBoxAgent.cpp (Havok, 0x00191650-0x00191D68)

- Observed: the box-box agent (timer "TtBoxBox", vftable 0x002B0CD8, 0x70 bytes: a contact manifold at +0x10, constructor 0x001A1600, eight 6-byte points with their ids, count at manifold+0x54); registered for (6, 6).
- Observed: every query builds a 0x110-byte stack object (constructor 0x00191690 here: bodies, input, manager, result, the two transforms, the boxes' half extents + radius and those plus the tolerance, 0.01 at +0x64); its methods are other files' (0x001A14F0 manifold, 0x001A13E0 closest points, 0x0019F850 / 0x0019F9D0 intersection).
- Observed: createBoxBoxAgent (0x00191720, missed by Ghidra) falls back to the GJK agent (0x00191E50) when a box's half-extent w lane times 1.999 is not above the tolerance.
- Port: the query object's size (0x110) is the room the original frames leave for it; the methods of the other files must not write beyond it.
