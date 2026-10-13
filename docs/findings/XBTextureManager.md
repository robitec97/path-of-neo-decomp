# Matrix\xbox\Code\Graphics\XBTextureManager.cpp (`0x0017811B`–`0x0017841D`)

Source: `src/Matrix/xbox/Code/Graphics/XBTextureManager.cpp` + `.h`. 4 functions, all VALIDATED.

## Bounds

- **observed** `__FILE__` "Z:\M3\Code\Matrix\xbox\Code\Graphics\XBTextureManager.cpp" is used by
  `0x0017811B` (line 0x2A6, "XBMipData") and `0x001781F0` (line 0x30B, "XBMipData8").
- **observed** The function before, `0x00177EEF` (556 bytes, ends at `0x0017811A`), uses
  "...\Graphics\XBRender.cpp": XBRender.cpp ends there and belongs to the previous range.
- **inferred** `0x001782A2` and `0x001782BF` belong to this file: they are only used by each other
  and `0x001782BF` calls the two allocating functions; the next function, `0x0017841E`, is only
  called by SG_Material.cpp code (that file starts there).
- **inferred** Only these four functions of the file were linked (the rest of the texture manager
  is not in the image, or lives elsewhere); `0x001782BF` is called from `0x0015F069`.

## Behaviour

- **observed** `XBTexture_CreateMipmapped(image, width, height, format, maxLevels, keepSource)`:
  levels = smallest n >= 1 with `16 << n > min(width, height)`, at most 9, at most `maxLevels` when
  that is non-zero; game format -> D3D format through `0x0016FD57`; `0x0017000B` creates the
  texture (SG_Texture.cpp); for each level: LockRect (`0x0017038B`, flags 0x20), then
  `XGCompressRect` for formats 0x0C (DXT flags 10), 0x0E/0x0F (flags 0), a swizzle (`XGSwizzleRect`,
  1 byte per texel) for format 1, nothing for other formats; then the next level's image is
  built with the 8-bit (format 1) or 32-bit down-sampler, and the current image is freed unless it
  is the caller's (level 0) and bit 0 of `keepSource` is set; UnlockRect (`0x001703C8`).
- **observed** The down-samplers take a fourth argument (the level) they never read; a source
  width below 2 with a height of 2 or more makes the MMX loop run 2^32 times (its counter is
  tested after the decrement).
- **observed** `0x0017811B` averages 2x2 blocks per byte with MMX (`punpcklbw`, `paddw`, `psrlw 2`,
  `packuswb`) and ends with `emms`; register use and the `lea ecx, [ecx]` filler show an `__asm`
  block inside a C loop. Reconstructed the same way (MSVC-style `__asm` in clang).

## Validation notes

- Mutants rejected: `psrlw 2` -> 1, wrong 8-bit sample, the free condition `||` -> `&&`, the level
  count `>` -> `>=`.
