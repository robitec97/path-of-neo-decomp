# AnimEd Camera.cpp (`0x0004CAB7`–`0x00056CDA`)

Source: `src/AnimEd/Camera.cpp`, `Camera.h`. Kinds as in `docs/FINDINGS.md`.

## Translation unit

- **observed** `Z:\M3\Code\AnimEd\Camera.cpp` (`.rdata` `0x00284C5C`) is the
  `__FILE__` of the allocations in `CBaseCamera::CreateTweaker` (`0x0004CDCE`)
  and `CCamBlender::CreateCamera` (`0x0005498E`).
- **observed** The vftables right before that string: `CCameraTweaker`
  `0x00284C28`, `CBaseCamera` `0x00284C3C`, `CFollowCamera2` `0x00284C80`,
  `CTargetLockCamera` `0x00284CA8`, `CAnimScriptEventCamera` `0x00284CD0`,
  `CSpecialMoveCamLinkUp` `0x00284CFC`, `CFlightCam` `0x00284D20`, `CTurretCam`
  `0x00284D5C`, `CRimCamera` `0x00284D84` (RTTI names).
- **inferred** The file starts at `0x0004CAB7` (see `SXCamera.md`) and ends
  with `CFollowCamera2::Update` (`0x00055471`–`0x00056CDA`). `0x00056CDB` (a
  16-float copy, `Mat4` assignment) and `0x00056CF8` are called only from the
  fight code (`0x00057F17`, `0x000684EB`, ...), so they belong to the next
  object.
- **observed** Data: `.data` `0x002CF6A0`–`0x002CF9F0` (tunables, in the order
  of the functions that use them), `.bss` `0x002F3948`–`0x002F39CC`
  (`s_cameraDeleted`, tunables written by RIM commands and two function-local
  statics with MSVC guard words: `0x002F39B8/BC`, `0x002F39C0/CC`).
- **observed** The camera classes are byte-packed (Vec3s at odd offsets such
  as `CBaseCamera+0x29`, a Mat4 at `CSpecialMoveCamLinkUp+0x11D`).
- **observed** `0x002CF6AC` is set by the RIM command "CONSTRAINTSYSTEM: %d"
  (`0x00126453`); `0x002CF834`/`0x002CF838`/`0x002CF83C`/`0x002F39A8` by
  "CONSTRAINTSYSTEMCHANGE: %f, %f, %d, %f" (`0x001264DA`) and reset by
  "CONSTRAINTSYSTEMRESET" (`0x00126487`): the follow camera's KeepDistance is
  the "constraint system".

## Behaviour worth knowing (all reproduced)

- **observed** `CCamBlender::Blend` compares the eye's x with the target's x and
  z (not x/y/z) before moving coincident views apart.
- **observed** `CBaseCamera::ApplyTweakers` falls back to the last tweaker;
  `CCamBlender::CreateCamera` clears the blender's `+0xA0` request except for
  type 1.
- **observed** `CBaseCamera::ProbeView` ranks candidates by |from - (P + v)|
  but stores P - v, and reads an offset that is not set on every path (the
  stack slot held the last corner; reproduced by initializing it so).
- **observed** `CTargetLockCamera::Update` rotates the target offset with
  `Quat::SetAxisAngle` around an unnormalized axis (the vector is scaled) and
  compares the rotated relative y with the absolute goal height + 30.
- **observed** `CFlightCam::Update` takes the final target from the tie-up /
  `+0x570` actor without a NULL test.
- **observed** `CFollowCamera2::Update`:
  - when the stick turn runs, the `m_8E` branch clears the sticks, and `m_8D` is
    set, the second "turn or keep" test reads a vector that was never written
    (stack garbage in the game, zero in the emulator; the reconstruction uses
    zero);
  - the `swept` flag reaches `KeepDistance` as a stack word whose upper bytes
    are the previous stick value (`KeepDistance` reads the byte only);
  - `m_C0 += 1` behind a second test of AI flag `0x800` cannot run, so the
    "grow back after 10 updates" branch of the wall-hit path is dead;
  - the length of `m_A0 - pos` is computed twice and compared with 0 without
    using either result; `(n.z + n.x) * 0 + n.y` is the slope test of the
    ground normal.
- **observed** Several other discarded calls (`sin`, `Vec3` length, `acos`)
  are kept as calls.

## Tests

- Real vftables are poked where virtual calls happen; deleting destructors run
  for real in the list-deleting functions.
- Pure helpers (vector/matrix/quaternion functions, CRT `sqrt`/`sin`/`cos`) are
  executed where the caller reads results back from the stack.
- Fixture options are weighted by repetition (`{0|0|0|1}`) because every poke
  is drawn independently; deep paths of `CFollowCamera2::Update` and
  `CTargetLockCamera::Update` need 2048 / 1536 seeds.
- **observed** Harness limits: executing `CCamBlender::Sweep3` from the
  link-up camera trapped, so it is stubbed there (hit flag via `out=`); a NaN
  reaching the CRT `sqrt` enters its error path, which the emulator cannot run
  (both builds trap, with different stack garbage), so fixtures keep matrices
  orthogonal and lengths non-zero.

## Open questions

- Meaning of several byte flags of `CFollowCamera2` (`m_8D`, `m_92`, `m_95`)
  and of the pad words `+0x04`/`+0x24` (an angle in degrees, wrapped to
  0..360 by the follow camera); names are descriptive.
- `0x002F394C` (the follow camera's eye x on a reset) is never written: a
  tunable whose setter was compiled out (hypothesis).
