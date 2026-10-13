# SX3Ticker.cpp (`0x000495C8`–`0x0004968D`)

Source: `src/Matrix/Shared/General/SX3Ticker.cpp`, `SX3Ticker.h`. Kinds as in
`docs/FINDINGS.md`.

## Translation unit

- **observed** Class `CSX3Ticker` from RTTI (`.?AVCSX3Ticker@@`, vftable
  `0x00284AD0`, 2 slots) and the messages "CSX3Ticker::beginTracking():
  Requested double-tracking!" / "CSX3Ticker::endTracking(): Requested
  double-untracking!". 7 functions between SX3Player.cpp (ends `0x000495C7`)
  and the weapon code (`0x0004968E`, see WeaponStats.md). Its `.rdata` (COL
  pointer `0x00284ACC`, vftable, the two strings) follows SX3Player.cpp's
  strings directly.
- **inferred** File name by Shiny's convention (CSX3Player ↔ SX3Player.cpp);
  directory `Matrix\Shared\General` because the code lies between SX3Player.cpp
  and SXCamera.cpp, and the `Shared\General` files seen so far are linked in
  alphabetical order (MoviePlayer, SX2Game, …, SX3Player, SX3Ticker?, SX3W…?,
  SXCamera). **hypothesis** for both name and directory.

## Behaviour

- **observed** Layout (0x10 bytes): vptr, `+4` last tick, `+8` tracked
  milliseconds, `+0xC` tracking flag (compared with 1). `update()`
  (`0x000495C8`) reads XAPI `GetTickCount` (`0x0017C2D8`: `*KeTickCount`) and
  adds the difference to `+8` while tracking; every method calls it first.
  `reset`, `beginTracking`, `endTracking`, `getTrackedTime` return TRUE (32-bit
  1), except `getTrackedTime` which returns `+8`. The constructor clears the
  fields and calls `update()`. Only user of the class: `0x000673FA` (`new`
  0x10 bytes into actor-like `+0x4E0`) and `0x00073ACF`.
- **observed** NoisePilot3's `CTicker` (vftable `0x0029B9F8`) has the same
  layout and code: identical functions were folded by the linker, so CTicker's
  code calls `0x000495C8` (from `0x000F064A`, `0x000F0657`, …) and both
  vftables share slot 1, `0x000F062B` (copies `+4/+8/+C` unless the argument is
  `this`, returns `this`; **hypothesis** a virtual `operator=`). Slot 1 lies in
  CTicker's file and is not reconstructed here (declared through
  `config/symbols.d/SX3Ticker.tsv`).
- **inferred** Other methods of CSX3Ticker (e.g. "update and return `+4`", as
  CTicker's `0x000F064A`) may have been folded into CTicker's copies.

## Status

All 7 functions VALIDATED, including the compiler-generated deleting
destructor `0x00049671` (`config/generated_functions.d/SX3Ticker.tsv`).
Mutants (tracking test `!= 0`, update after setting the flag, clearing before
the update) are rejected.
