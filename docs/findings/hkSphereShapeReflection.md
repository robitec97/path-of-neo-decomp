# hkSphereShapeReflection.cpp (Havok, 0x001A3ED0-0x001A3F8C; with hkBoxShapeReflection.cpp 0x001A3F90-0x001A4066 and hkConvexVerticesShapeReflection.cpp 0x001A4160-0x001A42D8)

- Observed: the reflection function tables (create, construct the info, destroy the info, get the
  info, set from the info): sphere 0x002B1914 (0x001A3EF0, 0x001A3F50, 0x001D66A0, 0x001A3ED0,
  0x0019A660; name "hkSphereShape"), box 0x002B194C (0x001A3FB0, 0x001A4010, 0x001D66A0, 0x001A3F90,
  0x0019A660; member "halfExtents", name "hkBoxShape"), convex vertices 0x002B199C (0x001A4180,
  0x001A41E0, 0x001A42D0, 0x001A4160, 0x0019A660; member "planeEquations"). Slot 3 of each shape's
  vftable returns its class description: 0x001A3EE0 (0x0037B3E4), 0x001A3FA0 (0x0037B40C),
  0x001A4170 (0x0037B434).
- create: memory class 0x22 through the shape allocator (size stored at +4), then the info
  constructor (0x0019AD00 / 0x0019B130 / 0x0019BEA0) without a NULL test. construct: placement
  convex info (0x0019A070), box half extents (1, 1, 1, 0), convex vertices two empty arrays
  (capacity 0x80000000). The convex vertices info has an out-of-line destructor 0x001A4240 (frees
  the planes' then the vertices' owned storage, memory class 0x12); the table's destroy entry
  0x001A42D0 jumps to it.
- Ghidra missed the get-info entries, the slot-3 functions and 0x001A42D0
  (config/function_overrides.d/*Reflection.tsv). All 14 VALIDATED. getClassType and the destructor
  are free __thiscall functions (hkShapes.h declares no such members; no shared header changed).
