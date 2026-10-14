# Controller schemes and the player's pad input (`0x00082091`–`0x00082F36`)

Source: `src/unknown/ControllerSettings.cpp` (name and directory are
hypotheses). 7 functions, all VALIDATED. Kinds as in `docs/FINDINGS.md`.

## Translation unit

- **observed** AnimEd\Skeleton.cpp's strings and floats end at `0x00285E50`
  (0.1, used by `0x00080A50`); `0x00285E54` is an unreferenced zero and this
  file's first string ("Warning, error trying to set controller config") sits
  at the 8-aligned `0x00285E58`, the same pattern as at the FightAI.cpp →
  FlightFight boundary (`0x002853F4` zero, next file at `0x002853F8`). After
  "common\misc\ControllerSettingsV2.bin" (`0x00285F24`) another unreferenced
  zero word precedes the next file's table at `0x00285F50`.
- **observed** `.data` `0x002D07A4`–`0x002D080F` (Skeleton's last word
  `0x002D07A0` is used by `0x00080A50`), `.bss` `0x002FBE04`–`0x002FBE27`
  (Skeleton's last bytes `0x002FBE01`/`0x002FBE02`).
- **inferred** So Skeleton.cpp ends at `0x00082090` and this file runs from
  `0x00082091` to `0x00082F36`; `0x00082F37` starts the AI file that ends
  before SX2AI.cpp (see `AIHelpers.md`).
- **observed** Callers: Louie's options code (`0x0013E5AD`) calls
  Set/IsNotCurrent/SetCameraReset/GetCameraReset; SX2Game.cpp calls the loader
  (`0x00043505`) and the pad update (`0x00040C5A`).

## Controller schemes

- **observed** "common\misc\ControllerSettingsV2.bin" is read whole into a
  0x40-aligned block named "ControllerSettings"; its records are 0x40 bytes
  (count = size >> 6). Scheme `index` is record `index + 3`; the current
  ("gCurrentControllerSettings", `0x002FBE10`) and previous (`0x002FBE14`)
  schemes start at record 3. The first ten words of a record are pad button
  numbers (defaults when no scheme is loaded: 10, 15, 9, 6, 7, 8, 14, 13, 11,
  12); word 1 is the camera-reset button: SetCameraReset stores 12 (on) or 15.
- **observed** Changing the scheme with debugsettings `+0x2E8` set refreshes
  the Louie UI (`0x00144F00`).
- **observed (original quirk)** `ControllerSettings_Set` checks `index` against
  the record count but uses record `index + 3`, so the last three indexes read
  past the file's records.
- **observed** When a scheme gives button 0 and the camera reset the same
  button, the pad update moves the reset to the other of 15/12 (and writes the
  scheme).

## Pad input (`CtlPadInput`, 0x134 bytes, `0x002EED68` per pad)

- **observed** `+0x00` this update's bits, `+0x08` the previous update's; the
  left stick's angle (`+0x28`, degrees from atan2), length (`+0x2C`) and an
  activity value (`+0x30`) that grows with turning and with changes of length
  (×1.5×30) and decays by 0.95 (capped at 320); heading relative to the camera
  (`+0x20`) and the actor (`+0x04`, -180..180), camera yaw − actor yaw
  (`+0x24`, 0..360). Bits 0x40 / 0x80 (run / walk: length above 0.66 / 0.33
  while the activity is below 150 / 250), one of four direction bits {2, 8, 1,
  4} by quadrant (table `0x002D07D4`), 0x100 when the direction changed, 0x10
  when the actor's message 0x26 (AI `+0x5F0`, `0x000B65AB`) returns more than
  5 in magnitude, and action bits from the scheme's buttons (0x800000 from
  button 0, held or toggled with option byte `0x002EF5E0`; button 6 likewise
  with `0x002EF5E1` once player flag 0x1B is set). `+0x18`/`+0x1C` are the
  second stick. Camera 9 (button 8) and camera 0xC (zeroes the stick headings)
  come from the viewport's camera blender.
- **observed** The lock-on part (only with an inventory) uses the actor's
  `+0x420`/`+0x42C`, the AI flags `+0x5D8 & 0xFE4000`, a lock delay
  (`0x002D07CC`, restarted from 15) and player fields `+0x1A0`/`+0x1A8`.
- **observed** Pad combos: the AI's `+0x420` holds a set (`+0x60` count, `+0x64`
  definitions of 0x18 bytes: `+0x10` steps, `+0x14` bit). `Combo_Update` steps
  every combo whose bit is set in actor `+0xB0`: even steps wait until
  `(buttons & mask) == value` (giving up after `maxWait` updates unless the
  buttons are still a subset of the value), odd steps hold for `holdTime`
  updates; value -1 completes the combo (bit to `+0xB8` and `+0xC0`). Progress
  and time live in the pad input (`+0x34`, `+0xB4`, 32 combos).
- **observed** `0x002FBE0B` is only ever cleared in this build, so its branch
  runs only when poked.

## Harness notes

- Clang dropped the original's NULL tests of the player's actor after a path
  that already used it (the `this` of `Actor::HasGun`); an empty `asm` with
  the pointer as operand (`CTL_OPAQUE`) keeps them.
- The loop that adds 360 to the direction angle cannot run (the heading was
  just normalised to -180..180, so 225 − heading ≥ 45): `dead=` with that
  proof.
- The angle constant is `0x42652EE0` (57.29577637), not the float nearest
  180/π (`0x42652EE1`).
