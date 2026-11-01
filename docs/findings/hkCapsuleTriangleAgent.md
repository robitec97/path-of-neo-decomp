# hkCapsuleTriangleAgent.cpp (Havok, 0x00189690-0x0018DA2C)

- Observed: the manifold 0x00189820 (out of line, welding flag from the caller) is inlined in processCollision (welding = 1, constant) and in getClosestPoints / getPenetrations (welding = 0); all six copies validate against one always-inline C++ body.
- Observed: getClosestPoints and getPenetrations look only at manifold points 0 and 1 (point 2 is ignored); processCollision keeps all three with contact point ids (agent +0x0C, +0x0E, +0x10) and moves a point whose normal faces away from the triangle's front (cross(v1 - v0, v2 - v1)) to that front at distance -0.2.
- Observed: the welding branch builds `hkVector4 seg[2]` with the MSVC vector constructor iterator (game 0x00011087, constructor 0x000FA33B), reproduced as an explicit call.
- Observed: the triangle cache is five floats (agent +0x14..+0x27; 0x0019DC80 writes them, 0x0019DE50 reads [0..4]); the static query functions build it on the stack.
- Observed: the swapped agent (vftable 0x002B0B80) wraps the queries with flipped collectors whose vftables are 0x002B0A54 (pairs), 0x002B0A44 (points), 0x002B0A4C (linear casts); their slot code (0x0019CBE0 / 0x0019CC00 / 0x0019CC80) is part 3's. MSVC lays these out from a base with only the vftable pointer and a 4-byte field (fields from +4, the path at +0x10), which the C++ mirrors with a base class.
- Observed: 0x00189690 is the agents' class operator delete, called only from exception-handler funclets; 0x001896F0 (`ret 0xC`) is slot 7 of most agent vftables.
