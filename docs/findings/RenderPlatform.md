# Render platform, frame render and SX3FastInstanceDraw.cpp (`0x000A5501`–`0x000A888A`)

Sources: `src/unknown/RenderPlatform.cpp` (`0x000A5501`–`0x000A7E6B`, 44 functions),
`src/unknown/RenderFrame.cpp` (`0x000A7E6C`–`0x000A884C`, 8 functions), the shared header
`src/unknown/RenderPlatform.h`, and `src/Matrix/Shared/Rendering/SX3FastInstanceDraw.cpp`
(`0x000A884D`, 1 function). All 53 VALIDATED. Config rows:
`config/{names.manual,callee_types}.d/{RenderPlatform,RenderFrame}.tsv`,
`config/{names.manual,symbols}.d/SX3FastInstanceDraw.tsv`. Kinds as in `docs/FINDINGS.md`.

## Bounds and file names

- **observed** `.rdata` after SX3Scheduler.cpp's "AI_ScheduledEvent" holds, in function
  order and without a FLT_EPSILON/FLT_MAX/pi triple: "ModelBRPS", "Cloth", "DCPatchObject",
  "DCtristrips", "DCjointpositions", "DCjointoffsets", "DCPatchModel", ".DCS MODEL
  AVAILABLE...", ".dcs_%d", "rtlight", "lightmod", the shadow pool names, "NrShadowLights",
  "NrShadowReceivers", "viewport", the aspect constants 1.777/1.2121/1.3333, "gamepointers",
  "debugsettings". The triple at `0x00288AB0` is followed by the SX3FastInstanceDraw.cpp
  path, so it opens that file's `.rdata`. There is no triple for the platform init.
- **observed** The dynamic initializers between SX3Scheduler.cpp's and SX3Material.cpp's are,
  in order: atexit for a static empty `std::string` at `0x002D0D80`, the same for one at
  `0x002D0D9C`, the constructor `0x000A68D0` over eight 0x4CC-byte viewports at
  `0x00303E28`, and the same constructor for one more at `0x00306488`. SX3Material.cpp and
  SX3MaterialLibrary.cpp each have one such string; the AI files and SX3PostFX/Prim/Weather
  have none (**inferred**: a header with a `static std::string` that some files include).
- **observed** `.bss`: `0x00303DF8` is used only by `0x000A5F52`; `0x00303E00`, the slots
  `0x00303E04`, the viewports and the flags `0x00306954/58/5C` only by `0x000A7E6C`-`0x000A8647`.
  The functions from `0x000A7E6C` on call nothing before them except the viewport
  constructor (global) and form a closed group under `0x000A8647` (called by SX2Game,
  `0x00044A41`); the platform init `0x000A7D58` tail-jumps into `0x000A7A6C` and installs
  the otherwise unreferenced `0x000A7A55`, so it stays with the code before it.
- **inferred** Two files: `0x000A5501`–`0x000A7E6B` (static string `0x002D0D80`, `.bss`
  `0x00303DF8`) and `0x000A7E6C`–`0x000A884C` (string `0x002D0D9C`, `.bss`
  `0x00303E00`–`0x0030695F`). A third file without its own data cannot be excluded.
- **hypothesis** Both are `Matrix\Shared\Rendering` files: they sit between AI\SX3Scheduler.cpp
  and Rendering\SX3FastInstanceDraw.cpp, and the Rendering files are in alphabetical link
  order (FastInstanceDraw, Material, MaterialLibrary, PostFX, Prim, WeatherSystem), so their
  names would sort before "SX3FastInstanceDraw". No string gives the names; the files are in
  `src/unknown/` with descriptive names.
- **observed** SX3FastInstanceDraw.cpp is one function: `new sgFastInstanceDraw` (0x178
  bytes, line 0x47, constructor `0x0015F4F2`), returned to `0x000BF3B3`, which keeps it at
  `+0x1E8`. RTTI: `SX3FastInstanceDraw` is an abstract base (slots 1-9 `_purecall`),
  `sgFastInstanceDraw` its only derived class.

## The platform interface (`0x002EEC88`, 0xED4 bytes)

- **observed** `Platform_Init` (`0x000A7D58`, called by `main` with 1 and stored in slot
  `0x002EFAF8`) clears the whole interface, sets `+0xC4` to -1, stores its argument at
  `0x002EF238` (the frame draw requires 2), installs the SXAlloc callbacks and three frame
  time functions (`0x0004F809`, folded with `CTurretCam::GetDamping`), allocates
  "debugsettings" with a direct call to `SXAlloc_AllocNamed` but "gamepointers" (0x9E4,
  `+0x11C` = 10000, flag 0x2000) through the callback, then sets the frame rate
  (`0x000A7A6C`: 50 Hz frame time 2.4 / refresh 50 / 25 fps / variable step, else 2.0 / 60
  / 30 / fixed step).
- **observed** The render part (`0x002EF240`, 0x1A8 bytes, `RenderCallbacks`) is filled by
  `Render_Init` (`0x000A7AFB`: screen 400 x 100 unless set, safe scale 1, 4:3 aspect over
  the screen ratio, 37 callbacks) and then copied whole to `0x002EF3E8` by the generated
  `operator=` `0x000A7616`. `main` stores `Render_Init` in the copy's init slot
  (`0x002EF424`) and `XBRender_Init` in the live one: the Xbox init calls the shared one
  first through the copy (a hand-made "base class" table).
- **observed** Callbacks of this file: clip a screen triangle (`0x000A6DC8`, rejects
  triangles wholly off one side, in front of z = 1 or one pixel wide/high, else
  `Clip_Triangle` and returns the fan's triangle count), clip a quad as two triangles,
  file an object into the viewport's 2000 depth buckets (`0x000A6EFF`: -1 = shadow
  receiver, -2 = first, else depth x 0.1 clamped to 2..1999 or 1990 + a fixed order) and
  draw them back to front (`0x000A6FDE`), viewport create/aspect/rect, end frame and wait
  for the frame time (`0x000A7167`: 1.3 frame times at 30 fps or less, 3.3 in a debug
  mode or after a long frame).

## Models, lights and shadows

- **observed** `.dcs` patch models (`0x000A5532`): with the resource manager (`0x0030FDE8`)
  the ".dcs_11" file is handed to its slot 9 (`return 0` in this build); otherwise a WAD
  file "<name>_11" (or a ".dcs_11" that exists) is split into "DCPatchModel" (0x50-byte
  header + object table), joint offsets/positions (12 bytes each) and 0x24-byte joint
  records, objects (0x40-byte header + data words), one strip block, "Cloth" (0x18 header,
  words, 0x80-byte records with four arrays) and "ModelBRPS" (0x94 bytes each, hardpoints).
  Version 11 only; the texture library "<name>_11" is loaded with the model as its id.
- **observed** Real-time lights ("rtlight", 0x1DC bytes) hang off the game pointers
  (`+0x1A8` count, `+0x1AC` list, `+0x1B4` modifiers, `+0x1B8` shadow header). A light
  has position, target and direction, inner/outer range (1, intensity x 100), cosines of
  its inner and outer cone (spot) or 0.9 (omni), shadow projection/view matrices, six
  frustum planes, a life in frames and a sector. Modifiers ("lightmod", at most five per
  light) fade the colour over a number of frames.
- **observed** Shadows: a 0xA44-byte header with four 0x214-byte records (fade, light, a
  copy of the light, caster bounding sphere, caster list) and a pool of 0x400 sorted nodes.
  Each frame (`0x000A6A1B`) the four nearest shadow lights (flags 0x10 and 4, not 0x1000)
  around a point 300 units behind the camera are assigned; each record fades by the
  player's position in the cone and range (smoothed 0.536 / 0.67), collects background
  objects and actors inside the light frustum, and when there are actors aims the light at
  their bounding sphere and narrows its cone to `cos(atan(1 / (distance / radius)))`.
- **observed** `Light_ColourAt` (`0x000A6601`) lights a point from the sector's ambient
  colour and up to three lights by angle; it hides the dynamic lights from the gather by
  zeroing the light count meanwhile.

## The frame (RenderFrame.cpp)

- **observed** `Render_Frame` (`0x000A8647`): material times (+0.4, wrap at 60), the
  animated material cameras (`0x000A83C9`: each copies the current viewport into one of
  the eight extra viewports, files it in slot `+0xB0` of `0x00303E04[7]` and sets its
  camera from eight curves: position and target with z negated, roll + 180, fov; 256 x 192),
  then (debug setting 0x2B8) each target viewport drawn with the display's matrices
  (`display +0x2AED4/+0x2AF14`) replaced and restored, then the main view, the Louie UI,
  the post effects and the frame end.
- **observed** The three flags after the viewports (`0x00306954` no main draw,
  `0x00306958`, `0x0030695C`) are never written by code in this range.

## Original quirks (reproduced)

- `DCPatchModel_Free` frees only the BRPS block (and the texture library); the objects,
  joints, strips and cloth leak. The second "DCjointpositions" allocation holds the
  0x24-byte joint records (copy-paste name).
- `DCPatchModel_Load` counts an object's first strip block in the layout pass but copies
  it only when `+0x24` is set, so such a file would be read out of step.
- `Shadow_FreeViewportLists` frees the shadow list of the ninth RenderFrame viewport eight
  times (only the first pass finds anything).
- `RtLights_Update`: an expired light with flag 0x8000 is kept but not made the previous
  node, so removing the next light also unlinks it.
- `Shadow_AddBgObjects` ignores its sector argument, returns 0, scales the first sphere by
  0.75 and grows by 0.375 instead of 0.5 (the actor version uses 0.5).
- `Render_ClearViewFade` ignores its three arguments; `Viewport_Create` returns nothing
  (callers get EAX from the camera init).
- The generated `RenderViewport::operator=` skips the padding bytes `+0x2D6/+0x2D7`; copies
  made by the material cameras keep the source viewport's list link and shadow list.

## Reconstruction and harness notes

- The four compiler-generated copy operators (`0x000A63B1` RtLight, `0x000A7616`
  RenderCallbacks, `0x000A7ED1` camera, `0x000A7F79` viewport) are written out as member
  functions (memcpy for the plain ranges, `Mat4::operator=` calls where the original calls
  them).
- `RtLightMods_Update` relies on `RtLight_SetColour` keeping EDX (/GL): its test executes
  it. Functions that free through the platform callback are run with `shallow=` (with
  `execute=` the real SXAlloc free runs).
- Float code: x87 where the original uses ST0 values (`Vec3_DirLength` + radius compared
  unrounded, `Plane_Dist`, `1 / ratio` for `atan`, roll + 180); the frame-time waits compare
  the unrounded x87 timer value.
- The depth-bucket walk (2000 lists) is slow when the bucket array is in pointer-rich lazily
  mapped memory (random chains); its test points the array at zero `.bss` (`0x00480000`).
- Mutation checks fail as expected (constants, comparison forms, x87 vs float compare,
  fade weights, padding copy, loop bounds); survivors are equivalent mutants
  (`count >= max` clamp, `visibleCount >= 1`, width vs height both 0x100, float vs x87
  `roll + 180`, `cone == 0` vs `!(cone != 0)`).
