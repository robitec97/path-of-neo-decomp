# SG\SG_RenderSurface.cpp (`0x00169B8A`–`0x0016A3A8`)

Source: `src/SG/SG_RenderSurface.{h,cpp}` (the header also declares the Xbox classes of
SG_RenderSurface_Xbox.cpp); 17 functions. Config: `config/{names.manual,custom_conventions,
symbols}.d/SG_RenderSurface.tsv`. Kinds as in `docs/FINDINGS.md`.

## Bounds

- **observed** `__FILE__` "Z:\M3\Code\SG\SG_RenderSurface.cpp" (`0x002ADEA4`) in Create
  `0x00169BDD` (line 0x33). Starts after SG_RenderList.cpp's last function (`0x00169B85`), ends
  with the blur `0x0016A2E6`; the Xbox file follows at `0x0016A3A9`. .rdata `0x002ADEA4`–
  `0x002ADF08` (`__FILE__`, sgRenderSurface's vftable `0x002ADECC`), .data `0x002E1854` (blur
  total, 1.0), `0x002E1884` (spread, 2.5), .bss `0x0033EAB0`–`0x0033EBD3`.

## sgRenderSurface (0x14 bytes, suNonCopyable)

- **observed** `+4` texture (sgTexture_Xbox, SG_Texture.cpp), `+8` depth buffer (slots 12/13),
  `+0xC`/`+0x10` texture coordinate scale (1, or the size for linear textures: they address
  texels). Slots: 1 rectangle (0, 0, width, height), 2 texture, 3 pitch (`+0x10` of the
  texture), 4 texture `+0x14`, 5 level 0's memory, 6/7 width/height, 8 format, 9–11 pure
  (texture coordinates of a point, Begin, End), 12/13 depth buffer, 14 empty (mipmaps).
  The destructor is implicit (suNonCopyable's out-of-line copy `0x000A8D68`, mapped in
  symbols.d so that ~sgRenderSurface_Xbox calls it as the original does); the deleting
  destructor is the folded `0x001700C8`.
- **observed** GetTexelSize (1/width, 1/height) is computed in x87 from the unsigned sizes and
  rounded to float once (the height first). Create sets the texture's flag 4 and wraps it into
  an sgRenderSurface_Xbox.

## The drawing helpers

- **observed** sgSurface_Copy(dst, src, colour): src's texture coordinates of (0, 0) and (1, 1)
  (slot 9), a quad over all of dst, clamped (src's rectangle is fetched and unused).
  sgSurface_Fill(surface, colour by value, depth): Begin, device Clear (flags 7), End.
- **observed** `0x00169E11` takes two sgRemappedRenderSurface_Xbox (MG_Display.cpp's
  `sgSurface_Fill_00169E11(m_2AF70, g_mgFillColour_0032C53C)` passes the remapped depth buffer
  `0x0032C53C`, SG_GraphicsDevice_Xbox.cpp's): D3D render target = dst's surface header, D3D
  texture = src's texture header, a white quad with texture coordinates up to src's scale, then
  the device's texture 0 reset with state caching off. So it copies (the remapped) depth into
  the quarter target; MG_Display.cpp's names for the arguments are hypotheses of that file.
- **observed** sgSurface_DrawTo(dst, src, corner, texel, colour, size) (MG_Display.cpp's
  `0x00169F70`): quad (0, 0)–corner, texture coordinates from `(texel - 0.5) * texelSize` (the
  -0.5 a function-local static, guard `0x0033EBD0`) to `(size + that) * src scale` (the near
  end unscaled, as coded); src's slot 9 is called twice and its results unused.
- **observed** The blur: `0x00169D67` (/GL: tap count in ESI) samples SXGaussian(x, 1) at
  x = (t - 0.5) * 2 * 2.5 for t = i / (taps - 1) into `0x0033EAB0` (each rounded to float, the sum
  over the unrounded x87 values) and scales them to the total `0x002E1854`; `0x0016A0FE` (/GL:
  source in EAX) draws taps / 4 passes of the 4-tap filter shader (weights and offsets
  `(t - 0.5) * spread * scale` along one axis; first pass replaces, the others add);
  `0x0016A2E6` sets the total, z off, the weights, then mode 0 horizontal, 1 vertical, else
  vertical into dst, dst copied back into src, horizontal into dst.

## Reconstruction notes

- Function-local statics are emulated with their guard words (PON_DATA).
- The weights' x87 arithmetic is written with `x87` (long double) to keep the rounding points.
