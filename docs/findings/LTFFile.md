# AnimEd LTFFile.cpp (`0x00066A8B`–`0x0006729C`)

Source: `src/AnimEd/LTFFile.cpp`, `LTFFile.h`. Kinds as in `docs/FINDINGS.md`.
16 functions + 2 compiler-generated deleting destructors, all VALIDATED.

## Translation unit

- **observed** `Z:\M3\Code\AnimEd\LTFFile.cpp` (`.rdata` `0x002856E0`) is the
  `__FILE__` of the allocations in `0x00066CB8`, `0x00066F88`, `0x000671DB`;
  `z:\m3\code\animed\LTFFile.h` (`0x0028565C`, lower case: the include
  spelling) that of `LTFCurve::Init` (`0x00066AC4`, lines 0x2F/0x30).
- **observed** The file starts at `0x00066A8B` (curve constructor) and
  `0x00066A98` (curve destructor), only used by this file's curve arrays
  (the constructor is folded with other three-word clears, also used by
  SX2Game.cpp and SF_Serialiser.cpp).
- **observed** `.data` starts at `0x002CFB48` with an unreferenced phoneme table
  (43 records of 0x40 bytes: name, 15 weights, "Iy" ... "Flap"; its strings
  `0x002855A4`–`0x00285656` are stored in reverse), then the RTTI type
  descriptors. `.bss` counters `0x002F3B04`–`0x002F3B18` (only written).
- **inferred** The file ends at `0x0006729C`: `0x0006729D`/`0x0006731F` use
  LipSync.cpp's index table (`0x002F3B20`) and `0x0006731F`'s `.data` word
  `0x002D063C` follows `0x000673FA`'s `0x002D0638`, so both lie in
  LipSync.cpp's object.
- **observed** Within a function MSVC placed the string literals in
  descending address order of first use, across functions ascending.

## Classes

- **observed** `LTFFile` (vftable `0x0028567C`: `Load`, deleting destructor),
  0x28 bytes: phoneme count/array (`+0x04`/`+0x0C`, 12-byte {id, start, end}),
  curve count/array (`+0x08`/`+0x10`, `new[]` with count cookie, 12-byte
  `LTFCurve` {count, times, values}), `m_pEvalResults` (`+0x14`), duration
  (`+0x18`, LTB only), flags loading / loaded / delete-pending
  (`+0x1C`/`+0x1D`/`+0x1E`), data size rounded to 64 (`+0x20`) and the data
  (`+0x24`, platform memalign(64)).
- **observed** `LTBFile : LTFFile` (vftable `0x00285748`) overrides `Load`
  with a binary format: s16 curve count, per curve s16 key count and
  (time, value) pairs, then the duration, all in 1/256 units.
- **observed** Text format: "Num. Phonemes" n, n x (id start end),
  "Num. Curves" m, "Curve 0" ...: per curve the key count and (milliseconds,
  value) pairs (times x 0.001).
- **observed** `Evaluate(t)`: per curve the key segment [t_i, t_i+1) holding
  t, smoothstep `(3f^2 - 2f^3)(v1 - v0) + v0`; 0 outside the keys (and at the
  last key time, which is never inside a segment).
- **observed** `RequestLoad(size, sound, request)` has the NP3 sound engine
  (`CNP3::loadLipsyncData`, `0x000CC592`) read the data (priority 10 when the
  request has an animation, else 7); `LoadDone` (`0x00066F0E`) parses it,
  frees it, deletes a file that was `Release`d meanwhile and lets the dialog
  request continue (`CDialogMan` `0x00148DA7`).

## Original quirks (reproduced)

- `RequestLoad` labels the 8-byte callback record, not the data buffer, with
  "ltf m_Data"; it leaves `+0x20`/`+0x24` unset when the size is 0 but passes
  them to the loader.
- `LoadDone` reads `param->file->m_deletePending` even when the file is NULL.
- `Release` tests `m_loading` twice. The failed-load cleanup of both `Load`s
  also frees the phoneme array.
- `LTFFile::Load` ignores its size argument; the text form never sets the
  duration.

## Tests

- Text parsers are stubbed with out-values; the curve fixture for `Evaluate`
  covers key boundaries (equal times), a single key, NaN times and values.
- `LoadDone` pokes address `0x1C` to 0 so a NULL file reads a zero
  delete-pending byte (random memory there would send both builds through a
  garbage vftable).
- `LTBFile::LTBFile` keeps `this` in EDX across the base constructor (/GL):
  the base constructor is executed.
- Mutations (boundaries in Init/Evaluate, constants, priority, rounding,
  offsets) all fail; survivors are equivalent rewrites.
