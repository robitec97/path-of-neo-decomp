# SG\SG_FastInstanceDraw.cpp (`0x0015F4B9`–`0x00160212`)

Source: `src/SG/SG_FastInstanceDraw.{h,cpp}`. 17 functions (15 PON_FUNC + 2 compiler-generated
deleting destructors), all VALIDATED. Config rows:
`config/{names.manual,callee_types,custom_conventions,generated_functions,symbols}.d/SG_FastInstanceDraw.tsv`.
Kinds as in `docs/FINDINGS.md`.

## Bounds and data

- **observed** `__FILE__` "Z:\M3\Code\SG\SG_FastInstanceDraw.cpp" in `0x0015FBEC` (lines 0x22A,
  0x22F, 0x28A) and `0x0016019E` (0x104). `.rdata` `0x002AD3B8`–`0x002AD457`: the
  SX3FastInstanceDraw vftable (its COMDAT lands here: the base constructor is emitted in this
  file), the sgFastInstanceDraw vftable, "sgFastInstanceDraw VertexData", the path. `.data`:
  the vertex format `0x002E13B8` (0x49), the header string `0x002E13BC`, the two type descriptors;
  `.bss` `0x003272B8` (matrix count) and 64 bone matrices `0x003272C0`–`0x003282BF`.
- **observed** It starts with the base class's out-of-line inline functions (`0x0015F4B9`
  constructor, `0x0015F4CE` destructor, referenced only by the unwind funclet `0x00215A2C`,
  `0x0015F4D5` deleting destructor) and ends with slot 3 (`0x0016019E`); SG_GraphicsDevice.cpp
  (`.bss` `0x003282C0`...) follows at `0x00160213`.

## Classes

- **observed** SX3FastInstanceDraw (0x154 bytes): vptr, `+4` (unused here), `+8` actor type,
  `+0xC` SX3CritterAnimSet (constructor `0x000BBE27`); slots 1-9 `_purecall`.
  sgFastInstanceDraw (0x178 bytes): `+0x154` actor (not initialised), `+0x15C` frame meshes,
  `+0x160` frames added, `+0x164` capacity, `+0x168` memory block, `+0x16C` vertex data,
  `+0x170` block size, `+0x174` index data. Slots: 1 `0x000187A3` (empty), 2 AddFrame, 3 Begin,
  4 End, 5 Update, 6 SetAnim, 7 Draw, 8/9 the empty `ret 8` / `ret 0xC` functions folded with
  sgMaterial's (`0x0016F111`, `0x0016F108`).
- **observed** Begin(count, type): `new` count pointers (line 0x104, zeroed), creates an actor
  of `type` at the level start (gamepointers `+0x13C`: zone `+0x64`, position `+0x68`) with flag 4
  at `+0x88`, then AllocVertexData: one block of `align((capacity + 2) * frameBytes + capacity *
  indices * 2 + 0x1000, 0x1000)` bytes from the platform memalign callback (`0x002EFB04`, 64-byte
  alignment, "sgFastInstanceDraw VertexData") on heap 0 (`SXAlloc_SetThreadHeap(0, 1)` ... `(-1, 1)`),
  aligned by the resource manager's `0x0016AA02` and registered with `0x0016AC9B`;
  `frameBytes = align(vertexSize(0x49) * vertices, 1)`. Indices start after capacity + 2 frames.
- **observed** AddFrame(i) (slot 2, returns 0): for frame `i < capacity` builds an
  sgVertexBuffer_Xbox (0x38 bytes) over `vertexData + size * vertices * i` and an
  sgIndexBuffer_Xbox (0x24) over `indexData + indices * i * 2` (same primitive type as the
  source), transforms every source vertex (position with the bone index in w, normal or packed
  normal, else 0) either by `LoadBoneMatrices` + `SkinVertex` (up to four weighted bones from two
  weight streams) or by the single bone `g_fidMatrices[(w + 50) / 3]`, packs the normal, copies
  texture set 0 (8 bytes) and the 16-bit indices, and keeps a new sgMesh (0x1C) with the source
  mesh's material.
- **observed** Draw(frame, world) (slot 7): the frame is clamped as unsigned to `added - 1`;
  `world * display.viewProj`, transposed, goes into the current display's matrix table; the
  mesh's slot 2 (GetMaterial) is called and its result dropped; the mesh is filed with that
  matrix index into render list 5 and, when `0x0015D6C4` (the bullet-trail file) says so, list 6.
- **observed** Update (slot 5) clears two vectors of the actor's skeleton AI (`+0x208`, `+0x214`),
  calls `0x00080A50`, points `0x003069B8` at the actor's matrices and runs
  `SkAI_UpdateSkeleton(0, 100)`; SetAnim (slot 6) resets the unchained state and sets the action.
- **observed** LoadBoneMatrices(part): bone range of the model part's group (model `+0x3C` table,
  else the skeleton data's `+0x4C/+0x10`; first + skeleton `+0x6F4[group]`) when the skeleton's
  group mask (`+0x6F0`) has the group's bit, then the part's extra matrices; otherwise all bones
  (skeleton data `+0x4C/+4`, or 1) and false. Original quirk: the group test reads the mask
  through a NULL skeleton without a check (a later test does check it).
- **inferred** SkinVertex builds a matrix whose fourth column is 1.0 (not 0, 0, 0, 1): only the
  3x4 part is used by the point transform and the inverse rotation.

## Reconstruction notes

- Three /GL statics take register arguments (custom_conventions.d): SkinVertex (ESI, EBX, EDI),
  CopyMatrices (EAX, EDX), LoadBoneMatrices (ECX).
- `sgDisplay::AddMatrix` returns the index in AX; Draw passes the whole EAX on to
  `sgRenderList::Add`, which reads 16 bits (callee_types.d row for `0x00168829`).
- In LoadBoneMatrices an empty `asm` hides the unchecked skeleton dereference from clang, which
  otherwise dropped the later NULL test (the emulator maps low memory, so the original reads it).
- The mesh, buffer and anim set classes are local views (`Fid*`) whose constructors map to the
  original addresses in symbols.d; their sizes matter for the `new` calls.

## Harness limitation (reported)

- For a call to a /GL register-convention callee, `Differential._arg_words` caps the compared
  words by the callee's own stack reads without adding the register arguments, so only the first
  `reads` words of the normalised list (registers first) are compared: CopyMatrices' count and
  pointer and LoadBoneMatrices' actor were not compared (mutations passed). The tests compare them
  with `deref=` (normalised indices) instead, the matrix table numbered by pokes.
- Lazily filled memory repeats within a page: source matrices, texture coordinates, packed
  normals and the material behind pointers are poked with distinct values so that wrong
  offsets fail (several mutations passed before).
- A NULL argument against a pointer to an empty "string" in lazily filled memory compared
  equal (c-string relaxation): the material handed to sgMesh's constructor points at a poked
  vftable.

## Open questions

- What `0x0015D6C4` decides (MG_Display.h: code vision; SG_Material: shadow pass) and what render
  lists 5 and 6 are; the meaning of the actor fields used (`+0x144` chain, skeleton `+0x208/+0x214`).
