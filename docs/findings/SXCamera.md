# SXCamera.cpp (`0x0004B22B`–`0x0004CAB6`)

Source: `src/Matrix/Shared/General/SXCamera.cpp`, `SXCamera.h`. Kinds as in
`docs/FINDINGS.md`.

## Translation unit

- **observed** `Z:\M3\Code\Matrix\Shared\General\SXCamera.cpp` is the `__FILE__`
  of both allocations in `0x0004B22B` (lines 22 and 24: "CFightingCam",
  "CCamBlender"). It directly follows `Weapon_Fire`'s `ret` (`0x0004B22A`).
- **observed** Its data: `.rdata` "CCamBlender", "CFightingCam", the `__FILE__`
  string (`0x00284BB8`–`0x00284C02`) and float constants up to `0x00284C23`;
  `.data` `0x002CF27C` (10.0f, last near distance), `0x002CF280`–`0x002CF28B`
  (random state), `0x002CF290` (256-word hash table); `.bss` `0x002F3288`
  (clip vertex buffer, after SX3Player's `0x002F3200` object). The order of
  `.data` matches the order of the functions using it.
- **inferred** The file ends at `0x0004CAB6`. The next five functions belong to
  the AnimEd camera classes and are left to `AnimEd\Camera.cpp`:
  - `0x0004CAB7` releases a collider at `+0x310` when the owner flag `+0x314`
    is set: a `CFightingCam` method (the `CFightingCam` constructor `0x00054865`
    clears exactly these two fields and calls `0x0004F859`, which calls
    `0x0004CAB7`); also called from `0x00043505` and `0x000442BF`.
  - `0x0004CAD9`/`0x0004CB4D` are `CCameraTweaker`'s constructor and
    destructor, `0x0004CB80`/`0x0004CCB4` `CBaseCamera`'s (they store the
    vftables `0x00284C28`/`0x00284C3C`; both insert themselves into a list
    sorted by a float priority at `+4`, cameras at manager `+0/+4`, tweakers at
    `+0x18/+0x1C`).
  - Evidence: these classes' deleting destructors (`0x0004FA15`, `0x0004FA31`),
    `CBaseCamera` slots 3/6 (`0x0004CE57`, `0x0004FA4D`) and all derived camera
    classes are in Camera.cpp's range; their vftables sit in `.rdata` right
    before Camera.cpp's `__FILE__` string (`0x00284C5C`), as the first `.rdata`
    of that object would; `CCameraTweaker`'s derived class
    `CLiftNearEdgeTweaker` (`0x00023EEE`) calls the constructor out of line,
    so it is not an inline header function placed with its first user.
  - **hypothesis** Camera.cpp therefore starts at `0x0004CAB7` (or its first
    functions are header inlines of AnimEd camera headers). Not reconstructed
    here; they need the AnimEd class layouts.
- **hypothesis** `0x0004C8BE`–`0x0004CA81` (hash, text parsing, `pow`,
  `Vec3 ==`, `Mat4 * Vec3`) are header inline functions emitted out of line with
  this file: none is called from this file, their callers are elsewhere
  (LTFFile.cpp `0x00066CB8`, `0x0012C744`..., CFlightCam `0x00052A33`,
  CFollowCamera2 `0x00055471`, VectorMath `0x00112E7C`), and `0x0004CA2D` is
  MSVC's math.h `float pow(float, float)` (returns the double result in ST0
  unrounded). They could equally be the start of Camera.cpp's object; they are
  reconstructed here because the range was assigned with this file.
- **observed** `0x0004C4A1` (zero four floats at ECX, does not return `this`)
  has no caller and no pointer reference in the binary; the inlined zeroing of
  local 4-plane arrays in `0x0004BE58` and `0x0004C506` looks like the same
  code (hypothesis: a `Plane` default constructor or clear method).

## The camera and the viewport

- **observed** The "viewport" (0x4CC bytes, `0x000A7306`; current one at
  `0x002EEC5C`, also stored at `0x002EF590`) embeds the 0x7C-byte camera at
  `+0x234`: `0x000A7306` calls the platform callback `0x002EF2A0`
  (= `SXCamera_Init`, installed by `0x000A7AFB`) with `viewport + 0x234`. So
  the camera matrix is viewport `+0x238`, its position `+0x27C`, fov `+0x298`
  (0x00041F84 passes half of it to `Viewport_SetFov`), the CCamBlender `+0x2AC`.
- **observed** `SXCamera::Update` (`0x0004B2F8`, called twice by `0x00044A41`):
  target defaults to the player actor (gamepointers `+0x144`); unless platform
  flag `0x002EED30` bit 0 is set, the blender runs (`0x00054CF9` with the
  actor's `+0x178` and `&0x002EED68`); unless debugsettings `+0x2FC` is set, an
  override callback (`+0`) or the blender supplies the matrix: `0x0004CFA5`
  (also writes the fov) or, with the flag, the blender's `+0x48` matrix and
  `+0x88` fov; position from blender `+0x38`. The hook `0x002EF2A8`
  (`0x000187A3`) runs only when the camera was not taken from the blender, or
  when the override returned non-zero.
- **observed** Viewport fields: `+0x48/+0x4C` width/height (int), `+0x64/+0x68`
  centre (`size / 2 - 0.5`), `+0x70/+0x74` near/far (0.01/10000), `+0x84/+0x88`
  horizontal/vertical half angles in degrees, `+0x8C` focal length in pixels
  (`height / 2 * tan(90 - vfov)`), `+0x90` its inverse, `+0x94` projection
  matrix, `+0x00` view-projection (`0x00041F84`), planes: world `+0x114`,
  camera-space `+0x174`, screen-safe world `+0x1D4` (six each).
- **observed** Camera-space frustum (`Viewport_UpdateFrustum`): sides
  `(+-cos h, 0, -sin h, 0)`, `(0, -+cos v, -sin v, 0)`, near `(0, 0, -1, -near)`,
  far `(0, 0, 1, far)` (the camera looks down -z; inside is distance >= 0).
  World planes rotate the normals with `0x00111763` and take
  `d = -(n . position)`. The screen-safe set uses the half angles of
  `width * 0x002EF260 * 0x002EF270` and `height * 0x002EF264`.
- **observed** `Viewport_RectPlanes` (`0x0004C506`, used for portals by
  `0x00041F84`) builds the four planes through a screen rectangle with
  direction vectors at z = -1000 and negates the rotated normals with
  `mulss -1.0` (a NaN keeps its sign; written with an opaque constant so clang
  does not turn it into a sign flip).

## Clipping

- **observed** `Clip_Triangle`/`Clip_Quad` copy the 0x54-byte input vertices
  into a static buffer of 0x60-byte vertices (`0x002F3288`), clip against near,
  far, +x, -x, -y, +y and unlink the clipped vertices after each plane. New
  vertices come from the buffer after the inputs (index 3 or 4). The triangle
  version unpacks the ARGB colour into four floats before clipping and repacks
  it with `__ftol2` (truncation) after projecting (`rhw = focal / z`,
  `sx = x * rhw + centre`).
- **observed** `Clip_RemoveClipped` overwrites a clipped first vertex with the
  first unclipped one but then walks from that vertex, so the copy at the head
  keeps that vertex's old successor (original behaviour, reproduced).
- **observed** Clip_Polygon never uses its first argument (the viewport).

## Other functions

- **observed** `Random_Next` (`0x0004BDBB`): `s1 += s2 ^ s0; s2 -= s0 ^ s1;
  s0 += s2 + s1`, returns the signed high half of `s2`; `Random_Range` is used
  by about 50 functions (AI, actors). `Random_Float` uses CRT `rand()`.
- **observed** `Hash_Bytes`: `h = h << 8 ^ table[(byte ^ h >> 24) & 0xFF]`;
  the table is 256 random-looking words (entry 0 is 1; not a CRC table).
  The 16 bytes after it (`0x002CF690`) are not referenced.
- **observed** `Text_ParseInt` past a string without digits stores `-48` and
  reads past the terminator; `Text_ParseFloat` loses a sign in front of the
  number (it skips to the first digit or '.').

## Compiler observations

- **observed** Unsigned-to-float conversions of the colour bytes
  (`fild` + `jge` + `fadd 2^32`) contain twelve `fadd` instructions that can
  never run (the values are masked to 0..255): `Clip_Triangle` stays PARTIAL
  (95%), every reachable instruction is covered.
- **observed** Expressions passed to the CRT as double are computed on the
  x87 stack (`fld 90; fsub; fmul; fstp qword`), CRT results (`tan`, `atan`,
  `cos`, `pow`) are used unrounded; `0.0f - x` (subss) and `-x` (fchs) are
  both used in `Viewport_UpdateFrustum` and are kept apart.
- **observed** `0x0004BA67`/`0x0004B73E` clean up the stack of the
  `Clip_RemoveClipped` call together with the next `Clip_Polygon` call
  (`add esp, 0x14`).

- **observed** The `-x` (fchs) in the screen-safe planes of
  `Viewport_UpdateFrustum` cannot be told apart from `0.0f - x` by the harness:
  the operand is a CRT `cos` result, never +-0, and the only NaN source is
  `atan(NaN)`, whose CRT error path raises a math exception through XAPI that
  the emulator cannot follow (the test therefore uses no NaN focal length).

## Tests

Polygons, planes, frustum and vertex fixtures are built field by field; the
clip tests run `Clip_Polygon`/`Clip_RemoveClipped` for real, the frustum and
FOV tests the CRT `cos`/`tan`/`atan` and the matrix helpers. Mutants rejected
include: interpolation sign and `t` denominator, the `0 > d` classification,
the head copy in `Clip_RemoveClipped`, colour channel order and truncation,
viewport vs. current-viewport centre, the position of `*passedNearFar = TRUE`,
`-x` for `0 - x` in the camera-space planes, early float rounding of `v2`,
of the `cos` argument and of `hfov`, the association of plane `d`, the far
plane normal row, the `z != 0` NaN branch, signed `%` in `Random_Range`,
rounding `Random_Float`, `>=` for `>` in `Planes_ContainSphere`, a sign flip
for `* -1.0f`, the hash byte sign, the '-' handling and the '.' loop of the
parsers, the z compare of `Vec3_Equals`, the platform flag mask in `Update`.

## Status

27 functions: 26 VALIDATED, `Clip_Triangle` (`0x0004B73E`) PARTIAL 95% (dead
`fadd` code only). Not reconstructed (AnimEd\Camera.cpp, see above):
`0x0004CAB7`, `0x0004CAD9`, `0x0004CB4D`, `0x0004CB80`, `0x0004CCB4`.
