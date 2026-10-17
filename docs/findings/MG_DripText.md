# SG\MG_DripText.cpp (`0x0015C219`–`0x0015D306`)

Source: `src/SG/MG_DripText.cpp` + `MG_DripText.h`. 19 functions (18 PON_FUNC + the
compiler-generated deleting destructor), all VALIDATED. Config rows:
`config/{names.manual,symbols,generated_functions,callee_types}.d/MG_DripText.tsv`.

## Bounds and data

- **observed** `__FILE__` "Z:\M3\Code\SG\MG_DripText.cpp" only in the constructor `0x0015C59C`
  (tracked `new` of the drops, line 298). RTTI `mgDripText` (no base), vftable `0x002AD26C`:
  deleting destructor `0x0015C780`, `Update` `0x0015CF6B`, `Render` `0x0015D1AE`.
- **observed** Every function from `0x0015C219` to `0x0015D306` is unoptimised code (ebp frames,
  every value through the frame) reached only from this file, the vftable, MG_Display.cpp
  (`new mgDripText` 0xD30 bytes in `0x0015BAEA`, pointer `0x003126A0`; `Reset` from `0x001587CA`)
  or this file's dynamic initializers. The next function, `0x0015D307`, is optimised
  (mgBuildShadowRenderList, another file).
- **observed** .rdata `0x002AD230`–`0x002AD27F`: the path, "common\Fonts\Matrix.ftx", the vftable
  and two float constants 65/255, 90/255 (used by the initializer `0x00219E45`; `0x00171570`
  reads the same pooled constants). .data `0x002E1228`–`0x002E1287`: 16 tweakables (two never
  read: `0x002E1240` = 5.0, `0x002E1260` = -1), the type descriptor `0x002E1268`, and
  `0x002E1284` = 0.031 (the same value sits at `0x002E11DC` in MG_Display's data: hypothesis, a
  header-defined static). .bss `0x00312770`–`0x00326E07`.
- **observed** Dynamic initializers (unoptimised, in order): `0x00219DEB` header std::string
  `0x0031277C` (`DkString::_Tidy(false, 0)`, atexit `0x0021B6C1`), `0x00219E0C` 0x44 vertices
  `0x003267A8` (`0x0015D29C` each), `0x00219E45` the colour `0x00326798` = {90/255, 1, 65/255, 0},
  `0x00219E8A` the 0x1000 cells `0x00312798` = {0, 0, 1.0, 0, char 0} (inline, no constructor
  call). MG_Display.cpp's `0x00159734` also reads the colour `0x00326798`.

## Behaviour (Matrix code rain, interpretation)

- **observed** A 64x64 static grid of 0x14-byte cells (`[column][row]`, 32x32 used: tweakables
  `0x002E1244` columns, `0x002E1248` rows) holds a glyph index ('A'..'d'), life, max life, fade
  and brightness. `Update` (dt = 1/29.97 s, 0 while `0x0016FCEF` reports pause) ages each cell
  (`Init` again when its life is over), dims it by dt * fade (floored at 0) and with chance 0.031
  gives it a new character; then, per elapsed step of 1/37.5 s, walks the 30 drops: the first
  inactive drop starts and ends the round, active ones before it move.
- **observed** A drop (0x28 bytes) starts in a random column and a row in the upper third,
  speed 16..48 rows/s, glow 1..2.5 s; each row it passes dims the cell left behind to 30% and
  lights the next (`LightCell`: life = glow, brightness += 4, fade = brightness / life * 2).
- **observed** `Render` sets texture (font +0x83C), blend mode 1, depth range 0, the screen
  shader `0x002E2308`, then `DrawCell` per cell: a screen-space quad (cell size 1/columns x
  1/rows, z 0.1) textured with the glyph's rectangle (font glyph table, texel size from the font's
  width/height), colour = HSV(base hue/saturation from `0x00326798`, value = brightness) packed
  ARGB; four vertices into the 0x44-vertex buffer, drawn with device slot 61 (kind 5) whenever
  64 are queued and at the end. Slot 61 (`0x00161E8A`) maps kind 5 to
  `D3DDevice_DrawVerticesUP` with the quad list (8), the count rounded down to a multiple of 4,
  stride 0x18.
- **observed** Quirks kept: `Update` and `Reset` bound the first grid index by the rows and the
  second by the columns, `Render` the other way round (both 32); the drop's `+0x14` (6..13) and
  `+0x24` (true with probability 0.94) and the object's `+0xD20` are written but never read in
  this file; the destructor frees nothing (drops, font); the Perlin generator at `+0xC` is
  initialised (`Init(0x1F9)`) but not used here.

## Reconstruction notes

- Unoptimised MSVC calls this file's own copies of inline members (`0x0015C219`, `0x0015C7A7`,
  `0x0015C7B9`, `0x0015C812`, `0x0015C823`, `0x0015C834`, `0x0015CF43`, `0x0015D29C`); they are
  ordinary PON_FUNCs. Perlin's empty constructor is called out of line (`0x000FA33B`, folded),
  mapped through `mgDripPerlin` in `symbols.d`.
- The LCG steps are written out in the source (no call to `SXRandom::Range`); float -> unsigned
  conversions use `__ftol2` (`(u32)(s64)`), float -> int `cvttss2si`. The rows/3 division is x87
  (a float division would truncate the same way; that mutant is equivalent).
- x87: `CellHeight`/`CellWidth` return the unrounded quotient; the 0.94 and 0.031 chances are
  compared with `FloatRange`'s unrounded ST0 (`fcompi`), tested with values that round to the
  constant as floats.
- `out=0x0015CD7D:*0x00312778:0` lets the stubbed flush empty the buffer in `DrawCell` tests.

## Open questions

- What `+0x14`, `+0x24` of a drop and `+0xD20`, `0x00312774` were meant for (debug or removed code).
- `sgIsPaused` (`0x0016FCEF`) comes from `SG/SG_SceneNode.h` (was the local alias `sgIsPaused_0016FCEF`).
