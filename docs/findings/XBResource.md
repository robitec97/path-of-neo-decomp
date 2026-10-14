# Matrix\xbox\Code\General\XBResource.cpp (`0x00156D4B`–`0x00156E90`)

Source: `src/Matrix/xbox/Code/General/XBResource.{h,cpp}`. All 4 functions VALIDATED.

- **observed** `__FILE__` used by Create (`0x00156D5C`); `.rdata` "XBSysMemData" + `__FILE__`
  (`0x002AC788`–`0x002AC7CB`). The constructor `0x00156D4B` (called by XBMain.cpp's dynamic
  initializer for `0x00310308`) precedes it; the XB file layer starts at `0x00156E91`.
- **observed** `XBPackedResource` (0x14 bytes, the XDK samples' CXBPackedResource): Create opens
  the .xpr with `fopen(name, "rb")`, checks the "XPR0" magic (E_INVALIDARG otherwise; E_FAIL when
  the file cannot be opened), reads the resource headers into a tracked block ("XBSysMemData",
  line 0x5A) and the data into `D3D_AllocContiguousMemory(size, 0x80)`, then walks `count`
  resources: user-data blocks (type bit 31) are skipped by their size, the others registered with
  D3DResource_Register against the video block. Destroy frees both blocks.
- **harness** `D3D_AllocContiguousMemory` tail-jumps on both paths; its `ret 8` is given in
  `config/stub_stack_bytes.d/XBResource.tsv` (without it the stub popped nothing and the
  reconstruction's ESP-relative frame read a garbage count).
