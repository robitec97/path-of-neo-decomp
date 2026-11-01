# Havok shapes (0x001999B0-0x0019CD4F; src/havok/hkcollide/shape/)

Havok part 3, shapes sub-range. Files (one per class / object as far as the
.text and .rdata order show; declarations in `src/havok/hkcollide/hkShapes.h`):

| File | Functions |
|---|---|
| hkCollisionFilter.cpp | 0x001999B0 |
| hkShape.cpp | 0x001999C0, 0x001999D0, 0x001999E0, 0x00199F30, 0x00199F40 |
| hkBvTreeShape.cpp | 0x00199AB0 |
| hkShapeCollection.cpp | 0x00199AC0, 0x00199C10, 0x00199D10, 0x00199DE0, 0x00199F20 |
| hkConvexShape.cpp | 0x00199F50-0x0019A090 (6) |
| hkTriangleShape.cpp | 0x0019A0A0-0x0019A6F0 (15) |
| hkCapsuleShapeReflection.cpp | 0x0019A750-0x0019A810 (6; the capsule's code is part 1's shape/hkCapsuleShape.cpp) |
| hkConvexWelderShape.cpp | 0x0019A870-0x0019A980 (9) |
| hkSphereShape.cpp | 0x0019A9C0-0x0019AD00 (11) |
| hkBoxShape.cpp | 0x0019AD30-0x0019B130 (11, with the box AABB helper 0x0019AD60) |
| hkConvexVerticesShape.cpp | 0x0019B190-0x0019BFF0 (15) |
| hkListShape.cpp | 0x0019C090-0x0019C430, 0x0019CAB0-0x0019CBD0 (20) |
| hkTransformShape.cpp | 0x0019C460-0x0019CA20 (14) |
| hkSymmetricAgentCollectors.cpp | 0x0019CBE0, 0x0019CC00, 0x0019CC80 |
| hkNullAgent.cpp | 0x0019CD00-0x0019CD40 (5) |

## Observed

- Shape layouts: every shape has its user data at +8 (hkShape's reflection
  member "userData"); convex shapes their extra radius at +0xC ("radius",
  default 0.05 from 0x002E4784). Shapes are 0x10 (sphere, welder), 0x20 (box),
  0x30 (capsule), 0x38 (list: four children in place), 0x40 (triangle), 0x50
  (transform), 0xE0 (convex vertices: three transposed 4-vertex blocks in
  place, vertex count +0xD0, planes +0xD4).
- Virtual slots (from the RTTI vftables of hkShape / hkConvexShape /
  hkTriangleShape and the shapes' own tables): 5 type, 6 AABB, 7 maximum
  projection (x87 result, the convex ones unrounded), 8 ray cast, 9 ray cast
  with a body and a hit collector; convex 10 collision-sphere info, 11
  collision spheres, 12 supporting vertex (vertex id in w as
  `0x3F000000 | id`), 13 ids to vertices, 14 a first vertex, 15 sphere count;
  collections 10 child count, 11 first key, 12 next key, 13 child in a
  buffer, 14 filter info, 15 child.
- Reflection: each class object has its member descriptors, a function table
  (create from an info, construct an info in place, destroy an info (the
  folded empty 0x001D66A0 or the list's 0x0019CBD0), get the info, set from
  the info) and its name; the hkClass objects themselves (.bss 0x0037B220-
  0x0037B3B0) are built by the library's static initializers
  (0x0021A653-0x0021A84E). The tables are reachable only from those hkClass
  objects (serialization); they are reconstructed anyway (cheap).
- Shape type 20 (the welder) has no name in the type-name function.
- Linker folding: 0x0019A0B0 (`return 3`) is the triangle's sphere count and
  hkBvTreeShape's type; 0x0019CD00 (`*result = false`) is the agents' slot 6
  and hkStreamWriter's seekTellSupported default; 0x00199F60 is the convex
  and the welder's getCinfo; 0x00199F50 starts both the convex and the list
  infos; 0x0019A660 is the shared "set from info" table entry; 0x0019CD30 is
  three null-agent slots and a slot of 0x002B1E74.
- The transform shape's allocator records no size (0x0019C9C0 tests the
  allocation for NULL; its deleting destructor frees a constant 0x50).
- The list shape's destructor inlines ~hkSerializable (unregistering a named
  object); the convex vertices' and transform's call 0x000FF158.

## Inferred / hypotheses

- Class names: RTTI and reflection strings; sphere, box, convex vertices,
  list and transform also from the game's declarations (SX2Physics.cpp) and
  the type numbers. Slot and method names are descriptive.
- The game's `hkShellShapeCinfo` (0x0019A7E0, SX2LevitateSystemController.cpp)
  is the capsule's info (members vertexA/vertexB, the default segment (0,0,0)
  -(1,0,0)); the game's `hkShapeArrayLocal` (0x0019CB40) is the list's info.
  The reconstruction uses hkCapsuleShapeCinfo / hkListShapeCinfo; the game's
  references bind by address (symbols.d).
- 0x0019CBE0 / 0x0019CC00 / 0x0019CC80: slot 1 of the symmetric agents'
  flipping collectors (classes of part 1's agent/hkAgentLibB.h).

## Test notes

- Fake vftables use real slot functions of other shapes (stubbed) so that the
  harness knows their stack arguments (a fake address with no arguments got
  the caller's register saves compared as arguments). Fake addresses that are
  kept: config/stub_stack_bytes.d/hkShapes.tsv.
- A shape's own slot must not appear in its children's fake vftables (the
  harness runs a call to the function under test for real: endless recursion).
- hkBoxShape::castRay with a NaN coordinate can leave the normal unset (stack
  contents in the original): its test uses no NaN.
- hkTransformShape::castRayWithCollector copies the first 0x20 bytes of the
  body's motion into the child's motion; nothing the harness can observe reads
  them (not compared).
- Dead code: the constructors of the convex vertices shape release the
  planes' old storage only when the capacity word says "owned", which they
  have just set to 0x80000000 (dead=0x0019BE14-0x0019BE25, 0x0019BF2F-0x0019BF40).
- Skipped: 0x0019BD60 (hkArray<hkFourTransposedPoints>'s storage release),
  reached only from exception-unwind code.
