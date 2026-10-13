# XBFont.cpp (`0x00177A32`–`0x00177C83`, file name unknown)

Source: `src/unknown/XBFont.cpp`; 6 functions, all VALIDATED. Config:
`config/names.manual.d/XBFont.tsv`.

- **observed** Translation units between the skeleton shaders and SG_Material.cpp, by their
  static strings and initialisers: `0x002E2750` (+ array init `0x0021A41F`), `0x002E276C`,
  `0x002E2788`, `0x002E27A4` (+ timer init `0x0021A473`: XBRender.cpp), `0x002E27C0`
  (XBTextureManager.cpp). The font code uses `0x002E274C` and `0x00368D98` (data of the first);
  the two D3D helpers before it have no data and no static string of their own.
- **inferred** One translation unit holds the helpers and the font; one of the two following units
  is the buffer allocator and the other has no code left.
- **observed** `XB_TilePitch` returns 0 for rows wider than 0xE000 bytes (sbb/and/add wraps);
  `XBFont::Create` stores the header fields before the version test; `~XBFont` is `jmp Destroy`.
- **open** The 0x804 records at `0x00368DA0` (24 bytes, -1 at +0xC) are never referenced directly.
