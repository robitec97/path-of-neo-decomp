## SG_VertexBuffer_Xbox (`0x00171087`–`0x001711DD`, `src/Matrix/xbox/Code/Graphics/SG_VertexBuffer_Xbox.cpp`)

- **observed** __FILE__ `Z:\M3\Code\Matrix\xbox\Code\Graphics\SG_VertexBuffer_Xbox.cpp` (line 45).
  RTTI sgVertexBuffer_Xbox (vftable `0x002AEA2C`, 0x38 bytes): D3D vertex buffer header +0x1C (by
  XBBufferAllocator::InitVertexBuffer), the device's declaration for the attributes +0x28 (device
  GetFVFDeclaration), the data address +0x2C (header data | 0x80000000; slot 2 is the folded getter
  `0x000F584B`), memory +0x30, locked flag +0x34.
- **observed** The constructor recomputes the stride after the base constructor. Without given memory
  it allocates count·stride + 1 bytes from heap 2 (tracked new), clears them and starts the vertices at
  the second byte ((memory & 0x7FFFFFFF) + 1 | 0x80000000): vertex data one byte off alignment
  (hypothesis: an off-by-one in the original). The header and declaration are set under the device
  lock.
- **original bug** The destructor only takes and drops the device lock: the allocated memory is never
  freed.
- **complete** 5 functions + 1 generated (`0x001711C2`) VALIDATED.
