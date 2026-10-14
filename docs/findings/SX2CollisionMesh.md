# SX2CollisionMesh.cpp (`0x000FF84A`–`0x00100BA3`)

`Z:\M3\Code\Matrix\Shared\havok\SX2CollisionMesh.cpp` (string `0x0029F168`), reconstructed in
`src/Matrix/Shared/havok/SX2CollisionMesh.cpp/.h`: 27 functions.

## Bounds

- **observed** `.rdata` `0x0029EFE8`–`0x0029F1AB`: the per-file Havok triple, vftables of
  hkBvTreeShape, SX2CollisionMesh, SX2BvTreeShape, hkShape, hkConvexShape, hkTriangleShape,
  1e-6 / -1e-6, the `__FILE__` string, ".mop_%d", ".", -32767. The breakable constraint file's
  triple follows at `0x0029F1AC` (its code from `0x00100BA4`).
- **observed** `.bss` `0x0030BE20` (query masks {include, exclude}), `0x0030BE30` (character
  query flag), `0x0030BE38` (default surface material, built by `0x000FFAB3` from a dynamic
  initializer) belong here; SX2CharacterController.cpp writes the masks and the flag.

## Classes

- **observed** SX2CollisionMesh (0x34 bytes, shape type 11): +0x0C triangles, +0x10 indices,
  +0x14 vertices, +0x18 owns the arrays, +0x1C the file (freed by the destructor when the arrays
  point into it), +0x20 vertices (12-byte), +0x24 indices, +0x28 material word per triangle,
  +0x2C its SX2BvTreeShape, +0x30 a second word per triangle. It is SX2CharacterController.h's
  `SX2LevelMesh` (GamePointers+0x1BC -> +0x04).
- **observed** File "<level name up to the first '.'>.mop_63", unless the level object passed in
  already holds it (+0xE0, then taken over and cleared): index count, vertex count, materials,
  indices, vertices, materials 2, then the tree (scale, node count, 0x18-byte nodes: s16 box,
  material word with bit 31 "test", two children `(triangle << 2) | 1` or node index << 2).
  Child indices become pointers at load (also in place in a preloaded file).
- **observed** The destructor does not release the tree.
- **observed** Material words: `0x000AB993` returns the 0xF0-byte group record (GamePointers
  +0x13C -> +0x9C) and optionally a sub-material (default `0x0030BE38`); a triangle is skipped
  when group +0x50 & exclude, or sub-material +0x38 & include.
- **observed** SX2BvTreeShape: castRay (closest hit, triangles facing the ray only:
  normal·dir < -1e-6, the triangle built in a stack buffer and cast with its own slot 8),
  queryAabb (quantized box, floor and ±32767 clamps, nothing while `0x0030BE30` is set), getAabb
  forwards to the mesh with tolerance 0.
- **observed** `SX2CollisionMesh::CastRay` (`0x000FFB56`, SXCollisionWorld::Sweep's ray part):
  hkWorld::castRay with user data {maskA | 0x1000, maskB | 0x1000, hit object}; records the
  fraction always, normal, and for a mesh hit the material, sub-material, triangle, second word
  and normal again; for other objects the hit object's slot 12 ("loaded object"). Arguments 3
  and 4 are unused. The query is an SX3Collide (0x108 bytes).
- **observed** Original quirks: `getChildShapeInBuffer` writes the radius through a NULL result
  (address 0x0C); the clip test decides inside/outside on the integer bits of float differences
  (-0 counts as negative); the constructor's `strtok` result is unused (it cuts the name in
  place).
- **observed** `0x0010093A`–`0x0010094B` (an hkArray reserve) is dead: `and eax, 0x7FFFFFFF`
  clears SF and OF before a `jge`.

## Reconstruction notes

- HavokLib.h: hkShape gets memory class 0x22, an inline destructor and slot 8 `castRay`;
  hkShapeCollection slot 13 is `getChildShapeInBuffer` (not an overload: MSVC and clang group
  overloaded virtual functions in the vftable, which moved slot 15 before); hkAabb::overlaps.
- `0x000FF84A` / `0x000FFAE6` (hkShape's destructor and deleting destructor) are written out:
  clang replaces an empty inline destructor by its base's (no copy is emitted), while the
  original's deleting destructor calls the copy.
- Inside class members, `::operator new/delete` must be qualified (hkShape's class allocator
  hides the globals).
- An empty `asm` keeps the NULL test of the placement in getChildShapeInBuffer (clang drops it
  because of the store that follows).

## Harness limitations

- The ray user data built in CastRay's frame is reached only through a field of the input
  passed to the stubbed hkWorld::castRay; `deref=` cannot follow a pointer field, so the masks
  (`| 0x1000`) are not compared (mutating them passes).

## Status

All 27 functions VALIDATED (4 compiler-generated deleting destructors in
`generated_functions.d`); mutation checks fail except the masks above.
