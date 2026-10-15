# SG\SG_MoviePlayer.cpp (`0x0016529C`–`0x00165EB5`)

Source: `src/SG/SG_MoviePlayer.cpp` (CRIMoviePlayer / sgMoviePlayer_CRI declared in
`src/Matrix/Shared/General/MoviePlayer.h`); 25 functions incl. the generated deleting
destructors `0x001658F3`, `0x001659BD`, `0x00165A7D`, all VALIDATED. Config:
`config/{names.manual,generated_functions,custom_conventions,callee_types,symbols}.d/SG_MoviePlayer.tsv`.
Kinds as in `docs/FINDINGS.md`.

## Bounds

- **observed** `__FILE__` "Z:\M3\Code\SG\SG_MoviePlayer.cpp" in `0x001653DC`, `0x00165666`,
  `0x00165A00`, `0x00165CAE`. Starts with CRIMovie's out-of-line constructor after the mesh
  database's tangent builder, ends with sgMoviePlayer_CRI::Play; SG_NormalizationCubeMap.cpp
  follows. .rdata `0x002ADB00`–`0x002ADCC3`, .data `0x002E16F0` (240), .bss
  `0x0032C6AC`–`0x0032C6BB`. CRIMovie's destructor was emitted with Pad.cpp (`0x0003A584`).

## Classes

- **observed** sgMoviePlayer_CRI : CRIMoviePlayer : MoviePlayer (RTTI). The constructor sets up
  the CRI Sofdec library (path "d:\Movies", error callback `0x001652FE`, 50 or 59.94 fps by the
  PAL-50 setting). Slots: 1 Play (an existing movie of that name, or a new sgMovie_CRI: sound
  loaded first, the file started, the library run until it plays, at most `0x002E16F0` = 240
  times, then left paused for the first update), 2 UpdateMovies (returns 1: status per movie, a
  finished movie with a listener or a failed one ends the update; new frames copied (swizzled
  for swizzled textures) into the texture frame's movie texture, made on first use), 3 StopAll.
  CRIMoviePlayer's inline destructor is out of line at `0x0016561B` (only unwind data refers
  to it).
- **observed** sgMovie_CRI (0xD8 bytes): a CRI handle (`+0xC0`, a C function table), a work buffer
  (exclusive movies: from GPU region 4 at `0x0032C6B8`, 16 KB granular, the screen-effects
  buffer given up meanwhile; else the front end's heap at level 0x13 or the current one) and the
  decoded frame (`+0xD0`). 512x256 exclusive, 256x128 in a texture. The destructor frees all,
  gives the effects buffer back and rebuilds the normalization cube map (its memory was used).
- **observed** sgTexture_Movie (0x40 bytes, sgTexture): two sgTexture_Xbox (`0x0017044B`), one
  shown while the other is filled (Lock waits on the shown one's fence; Unlock swaps), over GPU
  memory (exclusive) or 0x80-aligned heap memory; both cleared row by row (`0x0016530F`).

## Reconstruction notes

- `0x001652C4` (/GL: size in EAX, result pointer in EDI) is a custom convention; out= cannot
  target such register pointers, so the texture constructor's exclusive path reuses its dead
  parameter slot as the out slot (as MSVC does) so both builds read the same word.
- The thunk `0x001BF890` has no known argument count (argmask on the register saves).
- MoviePlayer.h: the sgMoviePlayer_CRI stub replaced by CRIMoviePlayer (0x18 bytes) and the
  class above; MoviePlayer.cpp and Pad.cpp re-validated.
- Base destructors called out of line (`0x000A8D68`) through the sgMovieTextureBase view
  (symbols.d).
