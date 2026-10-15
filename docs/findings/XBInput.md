# XBInput.cpp (hypothesis), `0x00155A94`–`0x001563F7`

Source: `src/unknown/XBInput.{h,cpp}` (file name and directory unknown; probably
`Matrix\xbox\Code\General`). All 16 functions VALIDATED; `XB_ReadTimeStamp` (`0x00155A94`,
`rdtsc; ret`) since the harness's deterministic rdtsc (2026-10-15).

## Bounds

- **observed** Starts after SF_MemoryCard_Xbox.cpp. Data: the double `0x002D8970` (1/733.3 MHz,
  read by XBRender's timer with this unit's rdtsc), state words `0x002D897C`–`0x002D8990`, header
  string `0x002D8994` (4th atexit thunk after MeshMender), `0x002D89B0`/`0x002D89B4`; BSS
  `0x0030FF68`–`0x0031019C`. Ends before `0x001563F8` (Initialize, the main unit with string
  `0x002D89B8`).

## Contents

- **observed** Four 0x68-byte port records (`0x0030FF68`: XINPUT_CAPABILITIES, a packed
  XINPUT_FEEDBACK at +0x19 with the motors at +0x5B/+0x5D, handle +0x60, inserted flag +0x64).
  Each update handles insertions/removals (XGetDeviceChanges), reads the state, zeroes thumb
  values within 0.48 × 32767, and adds it to `g_pads[i].next` (Pad.h) through a 25-entry identity
  button map: digital buttons give 255, analog buttons their value, thumb directions
  `((|v| / 128) - 100) * 255 / 155` (x87 conversion code).
- **observed** `siLockPlayerController_Xbox`: the first pad holding START (button 8, else button 1)
  becomes the player's port (`0x002D8984`), the first other connected one of ports 0–3 the debug
  port (`0x002D8988`); `g_xbPads` (`0x00310188`) point at them (the combined pad until locked).
  While locked, a removed player pad raises the "controller removed" prompt (LouieManager `+0x25`
  bit 4); pressing button 1 on the reinserted pad closes it and reopens the pause menu.
- **observed** A hidden combination on port 1 (both triggers > 200, white > 128, right thumb
  button) makes port 1 also drive pad 1 (`0x0031017C`).
- **observed** Quirks: `Pad::SetMotor` drives the motors of the player's port whatever pad it is
  called on (and tests the computed port record for NULL); `XBInput_PollControllers` clears the
  "inserted" flag of every port each update; `XBInput_ThumbValue` treats the range word as
  unsigned (MSVC's 2^32 fix-up).
- `Pad.h` gained `Pad::SetRumbleEnabled` and the field `m_158` (replacing padding).

## Harness notes

- `rdtsc` in Unicorn read the host clock, so the original and the reconstruction returned
  different counters; since 2026-10-15 the harness returns a per-seed counter and
  `0x00155A94` validates.
- `out=`/`stub=` values of one call draw from one random state: lists of equal length pick the same
  index. `XBInput_PollSecondPad`'s test uses that to build five aligned combinations, each failing
  one condition at its boundary (independent lists hid `>=` mutations).
- `XInitDevices` (`0x00277ED8`) is a `jmp`: its `ret 8` is given in `config/stub_stack_bytes.d`.
  `XBInput_MapState` has a /GL convention (state in ECX, pad index in EAX).
