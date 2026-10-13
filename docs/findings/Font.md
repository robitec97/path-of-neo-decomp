# Font.cpp (`0x0003AF8E`–`0x0003B088`)

Source: `src/unknown/Font.cpp`. One function (251 bytes), VALIDATED.

- **observed** `Font_Load(name, a2)` allocates a 0x854-byte "Font" with the
  platform allocator, loads the file (`0x001576CD(name, 1, a2)`; frees the font
  and returns NULL when that fails), copies 256 glyphs of 8 bytes from file
  `+0x50` (member by member: two words, four bytes), takes the texture size
  (`+0x40` / `+0x42`, u16) and `+0x44`, records the texture memory offset
  `0x002EF3D0` and advances it by `width · height >> 6` (arithmetic shift),
  creates the texture from file `+0x850` (`0x0015F069`) and frees the file.
- **observed** Only caller: mgDripText's constructor (`0x0015C59C`,
  SG\MG_DripText.cpp), with "common\Fonts\Matrix.ftx".
- **observed** Bounds: after Pad::Axis (`0x0003AF8D`); `0x0003B089`
  (Inventory::GetItem) starts the next range's inventory code. `.rdata`:
  "Font" `0x002829E4` after three unreferenced float constants
  (FLT_EPSILON, FLT_MAX, pi). Own file or the end of the pad file:
  **hypothesis** (own file).
