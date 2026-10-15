# SG index buffers (`0x00162CCB`–`0x00162EAB`)

Source: `src/unknown/SG_IndexBuffer.{h,cpp}`; 10 functions incl. the generated deleting destructor
`0x00162E90`, all VALIDATED. Config: `config/{names.manual,generated_functions}.d/SG_IndexBuffer.tsv`.
Kinds as in `docs/FINDINGS.md`.

## Bounds and file name

- **observed** No `__FILE__`. The unit starts after SG_GraphicsDevice_Xbox.cpp's constructor
  (`0x00162C3E`, ends `0x00162CCA`) with suSharedObject's deleting destructor and ends with
  sgIndexBuffer_Xbox's (`0x00162E90`); sgMesh's constructor follows at `0x00162EAC`. .rdata
  `0x002AD99C`–`0x002AD9FF`: COLs and vftables of suSharedObject (`0x002AD9A0`), sgIndexBuffer
  (`0x002AD9A8`), the three serialiser labels, sgIndexBuffer_Xbox (`0x002AD9EC`).
- **hypothesis** `SG\SG_IndexBuffer.cpp` (class name; the SG files link in ASCII order, so it
  sorts between SG_GraphicsDevice_Xbox.cpp and SG_MeshDatabase.cpp). The Xbox class could come
  from an `SG_IndexBuffer_Xbox.cpp` of its own; nothing in the code separates them.
- **observed** .data holds 11 static std::string objects of SG headers between `0x002E1520` and
  `0x002E1900` (atexit thunks `0x0021B754`–`0x0021B80B`: `0x002E155C`, `0x002E15E4`, `0x002E1604`,
  `0x002E1640`, `0x002E16F4`, `0x002E1744`, `0x002E1780`, `0x002E17A0`, `0x002E1838`, `0x002E1858`,
  `0x002E18FC`), interleaved with the type descriptors (COMDAT) of this range's classes. The
  descriptor/string order does not fit one consistent per-file pattern, so it was not used to
  set bounds (code bounds come from calls, vftables and `__FILE__`).

## Behaviour

- **observed** suSharedObject (SU): vftable `0x002AD9A0` (one slot), `+4` a reference count
  (cleared by the inline constructor; sgMesh increments it, `0x001578F5` releases). Its deleting
  destructor `0x00162CCB` inlines the destructor (a vftable store) while every derived destructor
  calls the out-of-line copy `0x00162D05` (tail jump).
- **observed** sgIndexBuffer (0x10 bytes): `+8` index count, `+0xC` primitive type; slots 1–3 pure,
  slot 0 the folded deleting destructor `0x0017896E`. sgIndexBuffer_Xbox (0x24 bytes): `+0x10`
  a 12-byte D3D resource header filled by `XBBufferAllocator::InitIndexBuffer(count * 2, data, header)`,
  `+0x1C` the 16-bit indices, `+0x20` a locked byte (Lock sets it and returns the data, Unlock
  clears it, slot 3 returns it).
- **observed** `sgIndexBuffer::Serialise(s, buffer)` (`0x00162D0C`, called by `0x0016DAE6` and
  sgRenderObject slot 1): block "sgIndexBuffer", version 1, "Index Count: " (the buffer's count when
  writing), a 0x44-byte dummy block for the object (`0x001707ED`), "PrimitiveType: " (always 2 when
  writing), then skips the indices in the file (`Seek(Tell() + count * 2, 2)`) and builds the
  sgIndexBuffer_Xbox in place over the resource block (placement new, NULL when the block address
  is NULL), its data pointing at the indices in the block. When writing it only calls `Lock()`
  (result unused) — no index data is written (**inferred**: writing is not supported in this build).

## Reconstruction notes

- `0x00162CCB` is written as a free `__thiscall` function with an explicit vftable store:
  SG_Material.h declares `~suSharedObject` out of line, and a weak `PON_FUNC` destructor is never
  inlined by clang, while the original inlines it in this one place.
- Multiple `// PON_TEST:` lines form one spec; stub value lists are chosen per call and seed.
