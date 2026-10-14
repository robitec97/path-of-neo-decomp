# Louie\LouieFont.cpp (`0x0013C2B2`–`0x0013D0FF`; file name a hypothesis)

Source: `src/Louie/LouieFont.cpp`, `LouieFont.h`. 42 functions VALIDATED.

## Bounds

- **observed** Starts after LouieFile's scalar deleting destructor (`0x0013C296`); its .rdata starts with the
  button icon tables `0x002A8318` (25 joypad inputs -> icon page) and `0x002A8380` (16 game inputs -> page),
  then the MapNewButtonIcon messages, the glyph / page / font labels, "FontMapArray", "LouieFontSource",
  "louie_font_file" (`0x002A85D0`). LouieHooks.cpp's only string follows. The name LouieFont.cpp follows the
  alphabetical order of the Louie files (LouieFile, LouieFont, LouieHooks, LouieKeyframe, LouieManager);
  no `__FILE__` string confirms it.

## Classes

- **observed** LouieFont (0xBC): "Name" SUString, id (-1), glyph tree +0x08 (SUTree with a u16 key: Insert
  `0x0013C565`, FindNode `0x0013C6BA`; trivial 0x40-byte nodes allocated with plain `new[]` and the non-EH
  vector constructor iterator), "PointSize" +0x28, "NumFontPages" +0x2C, "Material Width/Height" +0x30 / +0x34,
  "MaxTextHeight" +0x38, page list +0x3C (SU_LinkList of 0x1C-byte pages: "Font Path", "Material Width/Height",
  "Platform", "CRC"), texture library +0x4C and its load index +0x50, "FontMapArray" +0x54 (the pages' CRCs),
  +0x58 the first 25 entries as loaded.
- **observed** LouieFontGlyph (0x2C; LouieRenderObject.h has the same struct as LouieGlyph, so the font header names it differently to allow including both): "ID" (character), "PreAdvance", "CharWidth" (= "PostAdvance" before version
  21), "PostAdvance", "SizeX/Y", the owning font +0x1C (set when read), "FontPage", "X/YCoord".
- **observed** LouieFontSource (0x24, the shared table `0x0030F93C`): fonts by id + version. A new font's id is
  the last (largest) id + 1. GetGlyph (`0x0013C944`) falls back to the first font and the first glyph.
- **observed** Button icons: RemapButtonIcons (`0x0013C5FE`, fonts with at least 19 pages) maps each of the 16
  game inputs to the icon page of the joypad input the controller configuration (`0x002FBE10`) assigns, by
  copying entries of the saved +0x58 copy into FontMapArray (MapNewButtonIcon `0x0013C32E`).

## Quirks (observed)

- MapNewButtonIcon's messages name the wrong variables ("nInputValue" for the joypad input, "nJoyInput" for the
  game input).
- BuildMaterialMap frees the old FontMapArray but leaves the pointer when there are no pages.
- Reading only keeps pages for platform 2 or -1 (Xbox, any).
- LouieFontSource::Serialise with an existing font (`existing` != 0) inserts the key as if it were the node when
  reading (the game always passes 0); LoadFile then stores an uninitialised load index.
- The bit depth is serialised from a local (32 when writing) and not kept.

## Tests

- IsReading / IsWriting run for real (execute=) on a poked serialiser so the mode stays the same within a run;
  the glyph tree key is u16 (callee_types rows for `0x0013C565`, `0x0013C6BA`, `0x0013C831`, `0x0013C944`).
