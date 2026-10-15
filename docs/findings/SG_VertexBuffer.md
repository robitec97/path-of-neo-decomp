## SG_VertexBuffer (`0x001707ED`–`0x00171086`, `src/SG/SG_VertexBuffer.cpp`, __FILE__ `Z:\M3\Code\SG\SG_VertexBuffer.cpp`)

- **observed** Vertex format: attribute bits in bit order, sizes (bit: bytes) 0x1 12, 0x2 16, 0x4 12,
  0x8 4, 0x10 16, 0x20 4, 0x40–0x200 8 (four texture coordinate sets), 0x400/0x800 16, 0x1000–0x4000 12,
  0x8000 16, 0x10000 4, 0x20000–0x80000 4, 0x100000 6, 0x200000 8, 0x400000 4, 0x800000 8, 0x1000000 8;
  other bits count 0. GetVertexAttributeOffset searches bits 0..29 and traces when the attribute is
  missing. The size and offset loops rely on /GL knowing that GetAttributeSize keeps EDX (the tests run
  it).
- **observed** sgVertexBuffer (RTTI, base suSharedObject, vftable `0x002AE97C`: the folded deleting
  destructor `0x0017896E`, GetAttributeOffset, four pure slots: data, lock, unlock, is-locked). Fields:
  count +8, stride +0xC, attributes +0x10, the data offset written to resource files +0x18 (not set by
  this code). The 13 element locks (`0x00170C5B`–`0x0017103D`) fill (stride, data + offset, count, 0)
  after locking; the packed texture coordinate lock takes a set it does not use.
- **observed** Packing helpers: normals 11:11:10 (x87 products by 1023/1023/511 truncated by __ftol2;
  unpack ×1/1023, ×1/511), texture coordinates ×65535 to shorts, and sgPackPosition, which returns
  three zero shorts whatever the position (unimplemented in this build).
- **observed** SG_ReserveBlock (`0x001707ED`, no __FILE__; its strings precede this file's, so it is
  placed here) writes the size and that many zero bytes ("DummyWriteBlockSize: ", "DUMMY DATA") and
  returns the file position of the bytes: the resource block offset where the object is built at load
  time. Reading reads the stored size into a 2 KB stack buffer (no bound check).
- **observed** Serialise writes version 1, count, attributes, stride and the data offset (0 when
  reading), reserves 0x3C bytes and builds an sgVertexBuffer_Xbox in the resource block over the data
  (NULL when the block address is NULL). MSVC keeps the reserve's output in the `buffer` argument slot.
- **complete** 25 functions VALIDATED.
