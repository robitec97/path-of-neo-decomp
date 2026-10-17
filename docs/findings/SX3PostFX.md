# Matrix\Shared\Rendering\SX3PostFX.cpp (`0x000A971B`–`0x000AB6C7`)

Source: `src/Matrix/Shared/Rendering/SX3PostFX.cpp` / `.h`. 47 functions: 46 VALIDATED,
`0x000A9A25` (fan mesh builder) since 2026-10-17 (see below): 47 VALIDATED. Class and member names are
descriptive (no RTTI, no strings besides the allocation tags).

## Bounds

- **observed** `__FILE__` "Z:\M3\Code\Matrix\Shared\Rendering\SX3PostFX.cpp" in seven allocations
  (lines 0x2B5, 0x30D, 0x368, 0x39B, 0x3B3, 0x4C1, 0x573). Its `.rdata` starts with "PS2DDraw1" right
  after SX3MaterialLibrary.cpp's "Platform: "; SX3Prim.cpp (`0x000AB6C8`) follows.
- **inferred** The four small functions before the first PS2DDraw builder (`0x000A971B` Vec4 copy,
  `0x000A9738` matrix * (v, 1), `0x000A97A3` ramp setter, `0x000A97E8` thunk to `0x0015D6BE`) are
  header/inline code first used here; `0x000A971B` is also called by SG\Shaders, `0x000A9738` by
  SX3WeatherSystem.cpp and SX3Prim-adjacent code.
- **observed** `.data` `0x002D0E70`/`74`/`78`: ripple colour base 96, scale 32, fan vertex mask 2.

## The object (viewport `+0x4BC`, 0xE8 bytes = SX2Game.h's SX2ViewExtras)

- `+0x00` five ramps {start, target, step, value, frames, elapsed} copied to viewport
  `+0x484..+0x494` each frame (`0x000A9D0D`); header `0.1, 0.1, 1, rest0, rest12, 0`.
- `+0x94` camera shake: a ramp from the amount to 0 and a random offset (`Random_Float(1, 0)` x
  amount, three times). `Start` (`0x000A9FDA`) also tints the screen (`0x000A9EBD`, colour / 255
  into the SG effect records at `0x00326E58`; record 2 copies record 1 and is re-armed) and, with a
  flash, sets ramps 1/2 to 15 f and ramp 0 to 100 f at once and back to the rest levels in twice the
  frames (`0x000A9E2A` always works on the current viewport's object, not `this`).
- `+0xBC` world ripple (runs with the viewport matrix), `+0xC0` screen ripple (runs with NULL),
  `+0xC4` a ripple kept alive by sources (trigger or actor hardpoint sources; "heat haze" after the
  RIM trigger file's name), `+0xD0` switches the global RIM scripts 0xE15A0B06 / 0x5D188C5D with the
  player's state byte `+0x178 -> +0x5D5` bit 0, `+0xDC` shock waves (0x48-byte list nodes, each a
  fan ripple growing with frame / frames).

## The ripple (0xF8 bytes)

- Meshes from the platform alloc callback: a grid (`PS2DDraw1` positions x, y|z, 1; `PS2DDraw2`
  uvs; `PS2DDraw3` index pairs) or a fan (`0x000A9A25` "DDfanpos"/"DDfanuvs", `0x000A9BE9` indices);
  colours "ripplecolor" reset to 0x80.
- Per frame (not while `0x002EED30` bit 0): time + 1, width/height/radius + their steps; past its
  duration (unless -1) it resets and deactivates.
- Screen space: positions scaled (every vertex with `index & 2` of a fan by `+0x90` too), then a
  wobble walks the vertices in a fixed 16-entry order {7,5,10,2,13,9,0,11,3,12,8,14,1,15,6,4} adding
  sine/cosine table values (`0x0030C028`, cosine = +0x100 entries) to uvs or positions; the phases
  advance per vertex and restart from the frame's phase + rate.
- World: positions scaled and moved to the centre, projected (optionally through the world matrix
  `+0xB8` relative to its translation) into uvs (screen-safe scale `0x002EF260/64`, v clamped to 2/3);
  vertices within the ring (|d - radius| < width) are lifted by `height (1 - |d - radius| / width)`,
  faded beyond `scale.x / 2 - 50`, and coloured `(1 - lift ratio * height / max) * 32 + 96`.

## Reconstruction notes

- MSVC computed several values on the x87 stack: the grid steps (u32 -> float with the 2^32 fix-up,
  division at 53 bits, rounded once), `radius - width` in the ring test (compared unrounded with the
  float distance), `fabs` of `(d - radius) / width` and the lift. Written with `x87`.
- `0x000A9FDA` keeps the viewport pointer in EDX across the tint call (/GL): the test executes it.
- The sine table is `.bss` (filled at run time): the ripple test pokes the entries it uses.
- `0x000AB440` reads a hardpoint matrix that the actor may not have filled (the original copies the
  uninitialised local); tests fill it with `out=`.

## Not validated

- **resolved** (2026-10-17) `0x000A9A25` VALIDATED: rings 2^31 + 1 with 4 segments (the vertex
  count wraps to 5) and positions 60 bytes below a `guard=` page: the run stops at ring 2's first
  write, after ring 1 (scale 2^-31; a signed conversion of the ring count makes it negative: the
  mutant fails). Counts over 32 segments with rings >= 1 read beyond the 40-float sine table
  (stack contents that differ between the builds): their huge vertex counts make the memsets
  stop at the guard or time out, never reaching the ring loop.

## Original quirks

- `PS2DDraw3` allocates (rows - 1) x cols pairs but writes (rows - 1) x rows.
- The fan builder ignores its 3rd, 4th and 8th arguments; the shock wave and haze sources keep a
  removed hardpoint's last (stale) matrix position.
- `0x000A9EBD` and `0x000A9E2A` ignore `this`.
