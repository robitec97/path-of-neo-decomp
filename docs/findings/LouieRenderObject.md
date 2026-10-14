## Louie render objects (`0x00145DF7`–`0x00147581`, `src/Louie/LouieRenderObject.cpp`)

- **observed** Bounds: `.rdata` from the LouieRenderObject vftable
  (`0x002A9530`, right after LouieManager.cpp's "00:00") through the Blit / Text
  vftables (`0x002A98C8`, `0x002A98D4`); the next string, "\force_subtitle_on"
  (`0x002A98DC`), is used by `0x0014761E` (text source code). The file name is a
  hypothesis after the classes (no `__FILE__`); RTTI types LouieRenderObject,
  ...Blit, ...Quad, ...Line, ...Text. The Quad's vftable and constructor are
  elsewhere (its vftable `0x002A8618` sits in LouieFile's `.rdata`); only its
  serialiser is here.
- **observed** Layout (constructors, copies, serialiser labels): +0x04 frame
  toggle, +0x08/+0x0C two prim buffers, +0x10 material list, +0x14 type (2 blit,
  3 text), +0x18 MaterialID, +0x1C CRC (file version > 27), +0x20 position,
  +0x2C size (clamped to >= 0 when read), +0x38 colour (RGBA, R in the top byte;
  BaseColorR/G/B/A), +0x3C a pending colour (TakeColour), +0x40 rotation
  (version > 7). Blit: +0x44 TexCoord2Y, +0x48 TexCoord0Y, +0x4C TexCoord0X,
  +0x50 TexCoord2X, +0x54 Flags; the other coordinates and the vertex colours
  are read into a dummy. Text (0xB4 bytes): text id / group / font, drop shadow,
  size (0.06), alignment (version > 21), two "%d#" values, an own 20-character
  text, paging state.
- **observed** Text layout (`Render` `0x00147023`): one local blit reused per
  glyph (plus a black shadow copy with the text's alpha), glyphs from the font
  list `0x0030F93C`, "\n" new line, "\s" space, other escapes dropped,
  characters 1..31 are icons (drawn at screen-pixel size, centred on taller
  lines), words that do not fit wrap (a word wider than a line wraps per
  character), glyphs above / below the screen are skipped, lines are aligned
  through the 150-entry list `0x0030FB88`. Paging: "\p<frames>" (up to 9 digits)
  ends a page; the text from the tag on is shown after <frames> frames.
- **observed** Float code: `GlyphWidth` returns its product in ST0 unrounded;
  `WouldWrap` accumulates word widths rounding to float after each glyph, but
  compares the single-glyph case on the x87 stack (tested with 5 * 0.1f, which
  is 0.50000000745 unrounded and 0.5 as a float).
- **observed** `CopyBlit` relies on `LouieRenderObject::CopyFrom` keeping ECX
  (/GL); the vftable slots of Blit / Text are 5-byte `jmp`s to the copy bodies;
  `0x00146173` (`return TRUE`, `ret 8`) is also slot 1 of the keyframe commands
  Quit / Stop. `~LouieRenderObject` is inline in the original (the renderer's
  locals reset the vptr and call FreePrims) with the out-of-line copy
  `0x00146F57`.
- **complete** 39 functions VALIDATED. Mutations (texture coordinate divisor,
  shadow direction, screen-skip comparison, advance scale, escape handling,
  x87 vs float compare, digit limit) fail as they should. `0x0013C3B1` (glyph
  constructor) is mapped in `config/symbols.d/LouieRenderObject.tsv`.
