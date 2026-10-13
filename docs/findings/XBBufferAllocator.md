# XBBufferAllocator.cpp (`0x00177C84`–`0x00177D70`, file and class names unknown)

Source: `src/unknown/XBBufferAllocator.cpp`; 4 functions, all VALIDATED. Config:
`config/{names.manual,symbols}.d/XBBufferAllocator.tsv`.

- **observed** New'd (0x50 bytes) by SG_GraphicsDevice_Xbox.cpp (line 0x7B8) with 0x3200000,
  which the constructor ignores; instance pointer `0x00374E00`; two 0x20-byte block pools (another
  file: `0x00156B87`/`0x00156BAE`/`0x00156C37`).
- **observed** `0x00177CF2` fills a 12-byte header {0x10001, address & 0x7FFFFFFF, 0} (index
  buffers, `0x00162E1A`); `0x00177D10` takes one from pool 1 unless given and fills {1, address
  & 0x7FFFFFFF, 0}; without an address it returns NULL and loses the pooled header.
- **hypothesis** D3D resource headers (Common/Data/Lock) of vertex and index buffers.
