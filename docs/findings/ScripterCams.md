# ScripterCams.cpp (`0x00038AF6`–`0x0003A3E0`)

Source: `src/Matrix/Scripts/ScripterCams.cpp`, `ScripterCams.h`; the camera
classes are in `src/AnimEd/Camera.h` (CTrackTriggerCamera and CRimCamera filled
in there). Kinds as in `docs/FINDINGS.md`. 25 functions (6,379 bytes) incl. one
compiler-generated deleting destructor, all VALIDATED.

## Translation unit

- **observed** `Z:\M3\Code\Matrix\Scripts\ScripterCams.cpp` (`0x002828F8`) is
  the `__FILE__` of `new (0x4EC, file, 54)` in `CTrackTriggerCamera::SetActor`
  (`0x0003A379`). Its `.rdata` is the CTrackTriggerCamera vftable `0x002828BC`
  (COL `0x002BA57C`), float constants `0x002828DC`–`0x002828F4` and the path;
  its `.data` the CBaseCamera / CTrackTriggerCamera type descriptors and seven
  tunables `0x002CDBD0`–`0x002CDBE8`; its `.bss` `0x002EB734` (just before the
  pad file's `0x002EB738`).
- **observed** Start: before `0x00038AF6` are the 64-byte "ActorLocalVar"
  script thunks of the previous script file (`WeaponScript.cpp`'s path is the
  string before this file's `.rdata`; that range is not assigned). `0x00038AF6`
  (Mat4 × Vec3 by value) is called only from other files (AnimEd camera, SG,
  fight code): an out-of-line inline/COMDAT, kept here because it opens the
  range (**hypothesis**: emitted with this file).
- **observed** End: `0x0003A3E0` (end of `SetActor`); `0x0003A3E1` starts the
  128-bit flag set (`Flags128.md`).
- **observed** Compiler-generated members are called out of line (MSVC 7.1
  `/Ob1` inlines only functions marked inline): the 16-byte `Vec4` copy
  `0x00038C0C` (also used by `Mat4`'s row constructor and SG code), the actor's
  implicit constructor `0x0003967B` (vector constructor iterator over 8
  elements, element constructor `0x00038BF2`) and copy assignment `0x00039697`
  with the element copy `0x00038C2B`. They are written out member by member
  with the original member widths (padding bytes are not copied).

## CTrackTriggerCamera (camera 2, vftable `0x002828BC`, 0xA4 bytes)

- **observed** Run by the cutscene code (`0x0002C458`): it finds camera 2,
  sets its trigger (`+0x90`, through `0x000BB86C`), its actor
  (`SetActor`: a **copy** of the actor, allocated once and kept in `+0x94`,
  deleted by the destructor) and releases it (`Release(-1)` / `Release(20)`).
- **observed** `Update`: the path time is `start + (end - start) · t` with
  `t = |d_end| / (|d_start| + |d_end|)` of the tracked actor (or the player) to
  the trigger's two planes (`+0x5C` → `+0x30` / `+0x50`); the eye follows the
  level camera path `*trigger+0x7C` (curves 0–2, z negated, plus the
  cutscene's integer offset), the target 140 above the player (moving only when
  more than 1 away) or 100 above the actor copy, both a fifth of the way per
  update unless the trigger's `+0x28` is set. Paths with flag 0x40 give the
  spring (`+0xB4`, else 0.1).
- **observed** Level 12, load point 2: the target is the weighted average
  (player 2 : other 1) of the player's and the first type-5 actor's focus
  points at height 600, the eye moved along the eye–target direction to
  `clamp(distance / 300 · 400, 500, 1400)`; a `.bss` fov `0x002EB734` replaces
  the fov when above 1 (nothing writes it).
- **observed** Quirks kept: a direction from the eye goal to the actor is
  normalized and never used; `Release` writes the cutscene's `+0x18` without a
  NULL test.
- **inferred** `GetActor` returns the copy's address, which the cutscene code
  compares with the actor it passes to `SetActor`: equal only when both are
  NULL (an original slip, hypothesis).

## CRimCamera methods (camera 11, vftable `0x00284D84`)

- **observed** The shown object is a camera path (`ScriptCamPath` view of
  `CamPath`): `+0x20` flags (0x40: blended, not exclusive), `+0x28` / `+0x2C`
  eye / target nodes, curves 0–7 = eye xyz, target xyz, roll, fov (z and roll
  negated: `z * -1.0` with `mulss`, roll `0 - roll`), `+0xB0` group, `+0xB4`
  blend (a float: fade-out frames in `Release`, spring for the track camera).
  Camera.h's "curve 8" is therefore not a curve.
- **observed** `Show(path, actor, flag)` starts at time 0 and remembers the
  placement the path moves with: the actor's matrix, else the nodes' matrices
  (`+0xE0` / `+0x120`). `Update` re-applies the node (or actor `+0x98`)
  movement since then; with the Show actor (`+0x9C`) it uses the actor's
  current matrix only when `debugsettings+0x314 == 4` (the level type),
  otherwise the matrix copied at Show.
- **observed** Quirk: with an actor from `SetActor`, the target goal is moved
  with the **eye** frame (`+0xE0`), not the target frame.
- **observed** `BlendPaths(to, from, frames)` only tests `from` for NULL;
  `Update` blends the goals towards `to` at time 0 over `frames` updates, then
  `Show(to)`.

## Shared header changes

- `src/AnimEd/Camera.h`: CTrackTriggerCamera gained its virtual methods and
  fields (padding replaced); CRimCamera's fields typed and named (`m_8C`,
  `m_98`, `m_9C` became pointers, names kept; new names in former padding) and
  its methods declared. Camera.cpp, gameRimExeCamera.cpp, RpgInterface.cpp and
  every other includer re-validated unchanged.

## Tests

- Real values flow through the curves with `out=0x0005312C:2:{...}` (NaN
  included, so the `mulss` by -1 / `0 - x` forms are checked: mutants using a
  sign flip fail). Plane distances and `fabs` run for real; a point exactly on
  the start plane and an infinite end distance reach the `t` clamp.
- Mutants that fail: 0.2 → 0.25, swapped plane distances, +140, `<=` → `<` in
  the clamp, the target-frame quirk, the debug test, the fov interpolation,
  the frame step, the anim-state test, `-1/frames` sign, `>=` in SetTime.
