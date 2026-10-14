# SoGlo\ParticleEngine\SpaceWarps.cpp (`0x00135784`–`0x00137CFC`)

Source: `src/SoGlo/ParticleEngine/SpaceWarps.cpp`, `SpaceWarps.h` (path from `__FILE__`). 13 functions, all
VALIDATED. Class name `SpaceWarpEffect` from RTTI; everything else is descriptive.

## Bounds

- **observed** `.rdata` `0x002A7838`–`0x002A78CF`: the FLT_EPSILON / FLT_MAX / pi triplet, the SpaceWarpEffect
  locator / vftable (`0x002A7848`), "newwarp", `__FILE__`, "Invalid fall off (farRange > nearRange) for space warp.".
  particleMain.cpp's strings follow at `0x002A78D0` (without a float triplet).
- **observed** First function `0x00135784` (a Vec4 set to (point, 1), called only by the SG skeleton shader:
  a COMDAT the linker put here), last SpaceWarpEffect's slot 0 (`0x00136DB2`–`0x00137CFC`). The two accessors of
  the engine's free particle list that follow (`0x00137CFD` / `0x00137D06`, called by ParticleEffect.cpp) are
  given to particleMain.cpp (inferred: C API on its globals).

## Objects

- **observed** `SpaceWarpEffect` (0x14 bytes, one instance in `0x0030F88C` / `0x0030F890`): `+8` the frame time
  of the last update, `+0xC` the warp list, `+0x10` warps active. Slots 1–4 are folded empty / `return 0`
  functions (`0x00023ECD`, `0x000187A3` twice, `0x0016F10B`).
- **observed** A warp (0xB4 bytes, "newwarp"): owner handle `+0`, position `+4`, matrix pointer `+0x10` (its own
  `+0x14` or the definition's `+0x60`), life `+0x58`, strength `+0x5C`, age `+0x60`, definition `+0x64`, the
  creator's state word `+0x68` (bit 2 set or bit 0 clear disables it for the frame), next `+0x6C`, Perlin
  frequencies (-1..1) / phase / time / speed / amplitude `+0x70`–`+0x88`, far / near range `+0x98` / `+0x9C`, size
  `+0xA0`, flags `+0xAC`, physics phantom `+0xB0`.
- **observed** Definition (WAD record): flags `+0x24` (shape 1 box / 2 sphere / 4 cylinder, 0x20 kill, 0x80 acts
  on particles, 0x2100 phantom), strength / spread, far / near range, life, size, matrix, noise speed / amplitude,
  life spread (int), delay `+0xB0` (frames), particle mode `+0xC0` (copied to the pushed particles' `+0x72`).

## Behaviour

- **observed** Shapes: the box pushes along the matrix's -z inside x/y ±size/2 and z from -depth to 0; the sphere
  pushes radially with full strength inside farRange fading to 0 at nearRange; the cylinder pushes away from its
  y axis within ±height/2 with the sphere's fall-off. A negative strength pulls.
- **observed** `Apply` (cloth wind, `0x00136580` or's it over all warps) eases the velocity 1% per frame towards
  the push (`v += (push - v) * 0.01 * dt`); `GetForce` (phantom bodies) returns push * 100 without easing; the
  per-frame update pushes the particles of emitters near a flag-0x80 warp (emitter definition `+0x34`: signed
  percent scale, `+0x160` * 100: radius for the proximity test) and counts warps / tests / pushes / noise samples
  in ParticleEffect `+0x30`–`+0x40`. Every application advances the warp's noise time.
- **observed** Expired persistent warps (flag 0x40) get a new life and are processed again in the same update;
  others are unlinked, their owner handle cleared, and deleted.

## Original quirks (reproduced)

- The fall-off clamps to [0, 1] cannot trigger (the ratio is only computed inside the band); excluded with
  `dead=` in three functions.
- The emitter-near-cylinder test measures the distance to the caps inside the height instead of outside.
- `SetPos` writes the translation into the matrix the warp uses, which is the definition's own matrix (shared WAD
  data) when the creator gave none.
- Each copy of the shape transforms adds its products in a different order; reproduced per copy.
- `GetForce`'s box measures the fall-off in 1/100 of the depth (`z * -100 / depth`), Apply's box has no fall-off.

## Tests

- Fixtures with inexact matrix entries / positions (and one infinite entry), executed Normalize / Mat4 helpers,
  float-returning Perlin stubs (`f{}` values that are not floats), 400–2000 seeds. Mutants that fail: summation
  order of the transforms, x87 noise instead of the rounded float, `>` for `>=` at the box's back face, the
  random-frequency conversion, the cap test, the noise counter, the sides test, the easing association, the
  noise scale. Survivors are equivalent (dropping `m * 0` terms whose other factor is a zero, commuted sums,
  `-(x)` for `x * -1` without NaNs) or threshold-only changes these inputs do not reach (one squared distance
  term of the emitter box test, the -0.0001 tolerance).
