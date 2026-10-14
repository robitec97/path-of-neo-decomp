## Decals ("goo", `Goo.cpp`), `0x000F9BBC`–`0x000FA109` (leftovers pass, 2026-10-14)

Source: `src/unknown/Goo.cpp` (7 functions). Kinds as in `docs/FINDINGS.md`.

- **observed** Bounds. No `__FILE__` string. Overlays.cpp ends at `0x000F9BBB`
  (its `.rdata` at `0x0029EA13`); this file's `.rdata` is "gooptrs"
  (`0x0029EA14`), -2^-32 (`0x0029EA1C`, also used by `0x0012D36A`: MSVC shares
  float constants) and 4.4237822e-10 (`0x0029EA20`); SX2ActorBody.cpp's starts
  at `0x0029EA24` (Havok header constants) with its code at `0x000FA10A`. BSS:
  the sort list `0x0030B9D8`-`0x0030BBD7` (64 × 8 bytes; Overlays' last static
  is `0x0030B9D0`, SX2BaseSystem's first `0x0030BBD8`).
- **observed** `0x000FA10A`, `0x000FA134`, `0x000FA16F` (also in the coordinator's
  leftover list) were already VALIDATED in SX2ActorBody.cpp; nothing to do.
- **observed** A pool at GamePointers `+0x174` (0x14 bytes: next slot, -, capacity
  64, entries) holds 64 entries of 0x84 bytes, reused round robin. Goo_Init /
  Goo_Shutdown are installed as platform hooks `0x002EF3AC` / `0x002EF3B0` (by the
  code at `0x000A7CDF`); Goo_Draw(g_gamePointers) runs from the frame code at
  `0x0015B4DD`; Goo_AddFromCollision is called by `0x0002B739` (thiscall on an
  actor with an SX3Collide record at `+0x1B0`).
- **observed** An entry: flags, game clock (`GamePointers+4`), texture, particle
  id, texture frame (random in the particle definition's `firstFrame..lastFrame`,
  the same formula as `Pfx_GetTextureType`), half size (definition `+0x144`),
  position, normal, RGBA colour, four corners `(±s, ±s, 0)` rotated into the
  surface plane (`Mat4_FromDirectionTransposed` of the normal,
  `Mat4_InvRotateVector`) plus the position with w = 1, the hit object, the
  sector (NULL = unused) and a draw flag.
- **observed** Goo_Add moves the decal off the surface by `rand * 1.9 / 2^32 +
  0.1` along the normal; the colour is the light at the point (`0x000A6601`,
  range 100) scaled by `1 - actor[+0x3B8]` per channel, alpha 255.
- **observed** MSVC float detail copied: the offset is computed on the x87 stack;
  x uses it rounded to float (`fst` then SSE), y and z the unrounded value. The
  corner coordinates are `0.0f - size` (not `-size`: +0 for a zero size). The
  colour scale uses `__ftol2` (64-bit truncation, low byte kept).
- **observed** Goo_Draw: skips (and clears flag bit 2 of) unused entries; an entry
  is drawn when its sector has flag 1 and not 4, its signed distance to the
  viewport's near plane (`worldPlanes[4]`, `0x00023EAD`) is not above 3000 (NaN
  passes: `fcomi`/`ja`), `Vis_SphereVisible(sector, pos, 25)` holds, its particle
  definition exists (looked up for every used entry, even invisible ones) and it
  sticks to no object or to one with `+0x72 == -1` while its draw flag is set.
  The list is `qsort`ed by frame (`0x000F9F39`) and passed to `0x00167BAF`. The
  frame timer (`0x002EFB18`) is called before and after and its result dropped
  (profiling left in); with debug settings `+0x328` set the count goes to
  `0x002EF6B0`.
- **observed** Goo_AddFromCollision: texture = hit material (`+0xE8`) `+0x38` when
  non-zero, else the record's `+0xF4`; nothing when the hit object (`+0xE0`) has
  byte `+0x51` bit 0x20 or the record's `+0xF8` has bit 3; otherwise the entry gets
  the particle id and draw flag `!(material+0x38 & 8)`. Goo_Add's 6th argument is
  never read (callers pass 0).
- **hypothesis** "Goo" decals are blood or impact splats; the hit object is a
  sector object; actor `+0x3B8` is a fade value. All function names descriptive.
- **complete** 7 VALIDATED. Mutations fail: y/z offset rounded to float, x
  unrounded, `-size`, wrong colour channel, wrap at 63, a double 0.1, `>=` 3000,
  NaN treated as far, distance rounded to float before the compare (stub value
  3000.0001), missing draw-flag test, flag bit 2 vs 1, material bit 3 vs 2.
  (An equivalent rewrite passes, as it should: a 32-bit conversion for the
  frame's 64-bit `__ftol2`, whose values stay far below 2^31.)
