## SG_SXPrim (`0x0016F101`–`0x0016FAE8`, `src/SG/SG_SXPrim.cpp`, file name a hypothesis)

- **observed** RTTI: SX3Primitive (vftable `0x002AE5D4`, 17 slots, most of them the folded empty
  bodies `0x0016F108`/`0x0016F10B`/`0x0016F10E`/`0x0016F111`, which many vftables share) and SG_SXPrim
  (bases SX3Primitive and sgRenderElement; vftables `0x002AE634` and, for the +0x48 part, `0x002AE61C`;
  0xAC bytes, SX3Prim.cpp's "SX3Primitive" allocation). SX3Prim.cpp's `??0SX3Primitive` is this
  constructor (`0x0016F1B0`).
- **observed** SG_SXPrim builds triangle strips vertex by vertex into a static buffer (`0x0034B300`,
  0x7800 bytes; its end at `0x002E1A9C`) with the current normal / colour (doubled, saturated, stored
  b, g, r, a) / texture coordinate; the format (1 position, 4 normal, 0x20 colour, 0x40 uv) is fixed
  by what was set before the first vertex. Freeze copies the buffer into the primitive's own vertex
  buffer; the element part draws it as one strip. A rotation (degrees, `0x00353B28`) about a centre
  (`0x00353B44`) applies to vertices and to the queued quads' texture coordinates.
- **observed** The same state block queues textured screen quads (`0x00353B50`, 0x400 × 0x4C bytes,
  list `0x00352B08`); SGPrim_DrawQuads sorts them by depth (qsort) and draws each as a 4-vertex strip;
  a movie texture that waits for its movie (flag 0x800) pauses the game sounds once and stops the
  drawing with the queue kept.
- **original bug** SG_SXPrim::Vertex's room checks for the strip joint are inverted: the joining copies
  are made only when fewer than two vertices are in the buffer and fewer than two fit after them,
  otherwise "No verts in buffer" / "No room in buffer" is printed; the write pointer is never advanced
  over the copies. SGPrim_AddQuad writes the list entry before checking for room (index 0x3FF..).
- **reconstruction** Plain structures with hand-set vftable pointers (the harness maps only primary
  vftables, so SG_SXPrim's second one cannot be named by a C++ class); the adjustor thunk `0x0016F7F5`
  is an explicit function. SGPrim_RotatePoint takes the point in EDI / ESI (config/custom_conventions.d).
- **complete** 32 functions VALIDATED.
