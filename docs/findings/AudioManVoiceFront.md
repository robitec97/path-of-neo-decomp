## CAudioManVoiceFront (`AudioManVoiceFront.cpp`), `0x000EBFC6`–`0x000ED3FB`

### Bounds and contents
- **observed** Between CAudioManPlayStateFront's unit and CAudioManWaveFront's
  (`0x000ED3FC`). 28 functions: 27 PON_FUNCs (with CAudioManVector's `+` / `-`,
  emitted here) plus the generated scalar deleting destructor `0x000EC98F`.
- **observed** CAudioManVoiceFront (`0xC8` bytes, base CAudioManVoice, vftable
  `0x0029A4E0`, 8 slots) keeps the voice's gain, pitch, pan, reverb wetness, 3D
  position, distances, Doppler factor and channel gains with dirty bits and sends
  the changes once per update. Bank commands (type 1), each with the voice's
  handle: 6 gain, 7 pitch (cents), 8 pan (two halfwords), 9 reverb,
  10 position, 11 min/max distance, 12 velocity, 13 channel gains; gains in
  hundredths of a decibel.
- **observed** `commit3D()`: when the listener, gain, position or distances
  changed, the gain is attenuated by distance (1 inside the minimum, 0.0001
  beyond the maximum, else ((max - d) / (max - min))^4) and by the listener space
  gain of the voice's direction (angle around the listener's up axis, degrees);
  the velocity is the mean of the last six position steps per second times the
  Doppler factor. 3D voices recompute this every fourth frame (staggered by
  handle) or right after setup.

### Original slips (reproduced)
- **observed** `setMinMaxDistance` raises the minimum to 0.01 and then stores
  the given value anyway: the clamp has no effect (the maximum is limited to 1e9).
- **observed** NaN passes the setters' clamps and always counts as a change.

### Reconstruction notes
- Float-to-integer conversions are MSVC's `__ftol2`: `(s32)(s64)x` (NaN and
  out-of-range give 0). `config/symbols.d/AudioManVoiceFront.tsv` binds
  `CAudioManVector::operator=` to `0x000F062B`.
- `commit3D` (`0x000ECACC`): `dead=0x000ECC02-0x000ECC04` (the distance ratio is
  only computed for min <= d <= max, so its [0, 1] clamp cannot fire) and
  `dead=0x000ECD5C-0x000ECD5D` (the angle is at most 270 degrees, so the
  "subtract 360" arm cannot run); proofs in the source comment.

### Status
- **complete** all 28 VALIDATED.
