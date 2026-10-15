## SG_Texture (`0x0016FD57`–`0x00170336`, `src/SG/SG_Texture.cpp`, __FILE__ `Z:\M3\Code\SG\SG_Texture.cpp`)

- **observed** Texture formats: sg format 0..10 ↔ D3D codes (swizzled / linear): 0 0x06/0x12,
  1 0x3C/0x41, 2 0x38/0x3D, 3 0x02/0x10, 4 0x05/0x11, 5 0x2A/0x2E, 6 0x2C/0x30 (only towards D3D),
  7 0x0C, 8 0x0F, 9 0x01, 10 0x00. `sgTexture_FromD3DFormat` (`0x0016FD57`) is the inverse with flag
  bit 0 = swizzled; unknown D3D codes leave the format untouched (flags 0). sgGetBitsPerPixel knows
  formats 0..16 except 12/13 (message); the pitch helper knows 0..11 (block formats per 4 texels).
- **observed** `sgTexture_ToD3DFormat` (`0x0016FE6B`) returns its second argument (the flags dword)
  for formats > 10: the original's uninitialised result shares that argument's stack slot.
- **observed** sgTexture (RTTI, base suNonCopyable, vftable `0x002AE78C`, 0x24 bytes): slots 1/2 pure
  (bind, level data), 3..9 folded defaults (Lock NULL, empty Unlock, false, empty, empty(2), 0, 0).
  Fields: size, levels, pitch, byte size, format (1 by default), flags (bit 0 swizzled, bit 1 tiled,
  9 for cube faces), level 0 data.
- **observed** sgTextureProcedure (`0x002AE7B8`) fills level 0 of a 32-bit texture texel by texel
  from slot 1 (x over the width, y over the height; linear index x·pitch/4 + y, i.e. x selects the
  row; swizzled textures use the XDK Swizzler with U stepped by x and V by y). Format 0 is packed
  0xAARRGGBB (ColourF::PackARGB), format 1 0xRRGGBBAA (0x000F6A4C); other formats write nothing.
  mgTextureProcedure_SpecularFalloff (exponent 8, radius 1, scale 1, white) is the reflection
  shader's 64×64 falloff: factor = clamp(pow((1 − min(r, 1))·scale, exponent), 0, 1) × colour.
- **observed** `0x00170080` is both ~mgTextureProcedure_SpecularFalloff and the out-of-line
  ~sgTextureProcedure (one vftable store; SG_Shader_Reflection's symbols map the latter there);
  sgTextureProcedure's deleting destructor `0x001700E4` inlines it. `0x001700C8` (sgTexture's
  deleting destructor) is folded with other suNonCopyable-only classes (e.g. sgRenderSurface).
- **reconstruction** The two deleting destructors of abstract classes (`0x001700C8`, `0x001700E4`) are
  written out as functions: clang emits a trap for an abstract class's deleting destructor.
  `??1sgTexture` maps to `0x000A8D68` (config/symbols.d/SG_Texture.tsv, with the XDK entry points the
  Xbox file uses). sgTextureCube (no vftable of its own) is `novtable`.
- **tests** Evaluate stubs the ST0 results of Vec2 length and SXPow (values around 1, NaN, a tiny
  negative power that rounds to −0 in float) and compares the Vec2 passed (`deref=`).
- **complete** 12 functions + 1 generated (`0x00170200`) VALIDATED.
