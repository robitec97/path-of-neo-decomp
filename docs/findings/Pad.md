# Pad.cpp (`0x0003A584`–`0x0003AF8D`)

Source: `src/unknown/Pad.cpp`, `Pad.h`. 25 functions (2,570 bytes) incl. the
compiler-generated CRIMovie deleting destructor, all VALIDATED.

## Translation unit

- **observed** `.rdata`: the CRIMovie vftable `0x00282928` (COL
  `0x002BA5DC`) right after ScripterCams.cpp's path, an unreferenced table of
  13 × 12-byte controller type names ("None", "Digital", "DShock1", "DShock2",
  "Joystick", "NeGcon", "Gun", "Hand Wheel" — PlayStation pad types), then
  "recordinput". `.data`: the Movie2 / CRIMovie type descriptors, a
  header-level static string `0x002CDC1C` (dynamic initializer `0x00218D68` →
  `0x0021AF51`) and the byte `0x002CDC38`. `.bss`: `0x002EB738`–`0x002EC59B`.
- **inferred** One header string per including file (see
  `LevelLoadGate.md`): the next one, `0x002CDC3C`, belongs to the following
  file (its `.data` continues with a METAL/WATER… name table), so the CRIMovie
  COMDATs, `0x002CDC38` and the pad code share one translation unit. Whether
  the flag set before it (`Flags128.md`) and the font loader after it
  (`Font.md`) belong to it as well is not decided by the data.
- **observed** CRIMovie (RTTI, base Movie2) is SG_MoviePlayer.cpp's movie
  (constructor `0x0016529C`); only its destructor `0x0003A584` and deleting
  destructor `0x0003A58F` are here.
- **hypothesis** The PlayStation names suggest pad code shared with the PS2
  version; the Xbox code that feeds it is at `0x00155A97`–`0x001563xx`.

## Contents

- **observed** Five pads of 0x2A4 bytes at `0x002EB870`: four ports (found by
  port/slot, `Pads_Find`) and the combined pad `0x002EC300` (port -1, type 9),
  whose queries ask the four ports. 25 button values (0–255) with previous and
  new copies, per-button thresholds `0x002EB738` and maxima `0x002EB808`;
  `Analog` = (value − threshold) / (max − threshold) on the x87 stack.
- **observed** Pads on the port `0x00156106` returns read as nothing pressed.
- **observed** `Pad_UpdateRepeat` keeps, per button, the updates the analog
  value rose (`+0x15C`, then -1 / -2) and its peak (`+0x1C0`), and up to five
  updates × three presses in `+0x224` while presses follow within 30 frames.
- **observed** Rumble: motor 4 (on/off, `+0x268` frames) and motor 5 (three
  requests `+0x26C`, the first with frames wins, optionally fading with the
  frames left); all off while the game is paused (`0x002EEC95 == 1`) or game
  flag 1 is set without `0x0030B941`. `Pad2_Rumble` stops both motors right
  after recording the request (quirk).
- **observed** `Pad::Record` appends 0x24-byte frames to `+0x2A0`, growing
  the buffer by 1000 frames with the platform realloc callback (4 arguments,
  "recordinput"); each frame holds the buttons of the record's mask as bytes
  (0–255) and the player actor's `+0xA0` / `+0xAC` at `+0x1C` / `+0x20`.
- **observed** `Pads_Init` resets only the four port pads and sets the
  combined pad's type to 9.

## Tests

- Fixtures fill the real pad array (port pads around the thresholds) and the
  arena pad; `Analog` runs for real under `Pad_UpdateRepeat` / `Axis`.
- Mutants that fail: `>=` for the peak test, combo index order, the 3-press
  limit, 30 → 31 frames, rounding the analog value, the sign in `Axis`, the
  pause test, the fade of request 1, the 0-value test of `IsPressed`, `<` in
  `IsReleased`, searching 4 pads in `Pads_Find`, the idle count, the fade
  byte. Equivalent mutant noted: `value < threshold` vs `<=` in `Analog`.
