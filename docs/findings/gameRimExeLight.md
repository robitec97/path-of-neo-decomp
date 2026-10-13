# CGameRimExeLight file (`0x001280C5`–`0x001282A7`)

Source: `src/unknown/gameRimExeLight.cpp`, `src/unknown/gameRimExeLight.h` (file name a hypothesis).
8 functions, all VALIDATED: the constructor, a light search helper, 5 command handlers and
`RegisterFunctions`.

- **observed** Bounds: constructor `0x001280C5` ("LIGHT", 6 slots, vftable `0x002A5AA0`) to RegisterFunctions
  `0x0012825D`-`0x001282A7` (ids 1-5); `0x001282A8` is the CGameRimExeParticle constructor. Created as
  "RimExeLight" (GamePointers +0x438). No strings besides the name.
- **observed** Lights are 0x1DC-byte records in the zones (`RimZone` +0x44 count, +0x70 array): +0 flags
  (bit 0 set / cleared by commands 1 / 2), +4 handle, +0x104 the CRC of a type-0x20 resource whose +8 is a
  movie texture (command 5 starts / stops it with the BgObj file's `Texture_StartMovie` / `StopMovie`).
- **observed** `0x001280E3` (`Rim_FindLight`) searches all zones for a light handle; every handler calls it
  with params[0] when the script gives no light and ignores the result (a left-over, hypothesis: a debug
  message compiled out).
- **observed** Commands 3 / 4 forward to `0x000A5F23` (intensity params[1] over params[2] frames: light
  state +8, +0xC, mode +0x14 = 1) and `0x000A5EFB` (colour from the low bytes of params[1..4] passed as one
  dword, over params[5] frames: +4, +0xC, mode 0); the state record comes from `0x000A5D88`.
- Mutants that fail: colour byte order, the movie switch parameter, stopping the search after two lights.
