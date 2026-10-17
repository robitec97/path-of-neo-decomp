# MG_Display.cpp, `0x00157864`–`0x0015C218`

Source: `src/SG/MG_Display.{h,cpp}` (`Z:\M3\Code\SG\MG_Display.cpp`, `__FILE__` at `0x002ACA7C`).
54 functions (52 in the source, among them the split-off `0x00158315`, and the two generated
scalar deleting destructors), all VALIDATED.

## Bounds

- **observed** Starts after the XB file layer (`0x00157863`); ends with the constructor's `ret`
  at `0x0015C218`; MG_DripText.cpp (unoptimised code) starts at `0x0015C219`. `.rdata` starts with
  the two render-list vftables (`0x002AC950` sgRenderList_Character, `0x002AC978`
  sgRenderList_Background) and runs through the messages, effect names and "GPU: ..." buffer
  names to "GPU: DepthOfFieldMap (%dx%d)" (`0x002AD210`), before MG_DripText.cpp's `__FILE__`.
- **observed** Ghidra merged `0x00158315` into RenderScene (`0x0015B7F1`), which tail-jumps to
  it; the bodies are split in `config/function_overrides.d/MG_Display.tsv` and the start is a
  manual name (a function seed after the next names build). Until a REA refresh,
  `function_db.csv` shows RenderScene with the merged size.

## Contents

- **observed** mgDisplayGame (RTTI, vftable `0x002ACDBC`, 0x2B060 bytes) derives from sgDisplay
  (SG_Display.cpp). Slots: 0 deleting destructor `0x0015B274`, 1 Update `0x00157BCA`, 2
  sgDisplay's `0x0015F2A0`, 3 the frame `0x00159438`, 4 RenderScene `0x0015B7F1`.
- **observed** The constructor creates 16 render lists (types 0, 2, 4–7, 9, 0xA, 0xC–0x13;
  sgRenderList, _Character, _Background, _DepthSorted for 0xD/0x13, _ProjectedShadow for
  0x12), the buffers (CreateBuffers, the 1x512 depth-of-field table, sgNormalizationCubeMap of
  size 64, the motion-blur, code and two shadow buffers placed in the 32-bit half blur buffer's
  memory), the reflection scene, the drip text (`0x003126A0`), the streak buffer
  (`0x003126A4`, CreateStreaks(400)), the bullet trails (`0x00326F48`) and the possession
  texture; `0x003126A8` = the display.
- **observed** RenderScene: device reset and clear (the scene background colour, viewport
  +0x47C → +0x13C → +0x8C, else `0x002EFAE8`); nothing more while viewport +0x4C0 counts down,
  outside game state 2 or with game-pointer bit 0x2000; the UI alone when the world is not
  visible; otherwise drip text, reflection, the main scene (only if lists 2, 0x11, 7, 9, 0xD,
  0xE or `0x0016F7E7` have anything; fill mode 1 when debug settings +0x1C4), depth of field,
  weather, downsample, glow, feedback blur, film grain, warp, colour correction, UI (unless
  `0x0016FCEF`) and the letterbox.
- **observed** Letterbox (`0x00158315`): bars of (1 − v) / 2 with v = 0.75 (viewport +0x4C8,
  16:9) or (4/3) / 2.35 = 0.567376 (viewport +0x4C4, 2.35:1; set by RIM "letterbox reset");
  `SetViewport` uses the band 1/8..7/8 for +0x4C8.
- **observed** Loading screen (`0x001587CA`, called by the resource manager's loading loop
  between BeginScene and EndScene; `0x001587C2` makes it reset the drip text first): the drip
  text rendered into the code buffer and tiled in grey (0.585; tiles 0.6 x 0.65), the frame
  blurred through the 32-bit half buffer (12 passes) and added back twice, black bars of 0.1 at
  the top and bottom, and the loading text at (0.7, 0.7)-(0.9, 0.9) whose alpha runs between 0.3
  and 1 in steps of 0.05. A function-local static matrix (`0x003126F8`, identity) is reset with
  the drip text but never used.
- **inferred** `0x00157C1C`, `0x00158125`, `0x00158709`, `0x0015A59B` are mgDisplayGame members
  that do not use `this`: their only caller (RenderScene) loads ECX with the display.
- **observed** Quirks: EnableFullScreenEffectBuffer's "already" message names
  DisableFullScreenEffectBuffer; LoadPossessionTexture reuses LoadBulletTrailTexture's message;
  buffer names print wrong sizes (the 32-bit half buffer is 512x256 but prints 256x256,
  FullScreenEffectBuffer prints the width twice, MotionBlurBufferX is created with half its
  printed height, MotionBlurBufferY is only a name — the feedback buffer is the X buffer);
  DrawParticleVolumes loops for ever when the streak buffer holds fewer than 2 particles (batch
  0); ~mgDisplayGame frees 8 grain textures though 7 are loaded; the constructor fetches the
  render target's rectangle and drops it.
- **observed** The original's `new (file, line)` expressions have unwind funclets calling the
  placement delete (`0x0004697B` with file and line, `0x0021580A`..); the reconstruction is built
  without exceptions, so none exist there.

## Harness notes

- Fixtures in the source (`dev`, `buf`, `rtf`, `surf`, `rt`): the device keeps its real
  vftable (slots are stubbed calls), surfaces are fake objects whose slots point at known
  short functions (`0x00157CF1` ret 0, `0x0015F39B` ret 4, `0x00157908`) so stubs return chosen
  values; `deref=` checks colour and vector arguments of Clear, DrawQuad and the colour-control
  setters.
- Constructor test: `new` returns one address or NULL and the constructor stubs return that
  address (the original stores the constructor's EAX); CreateSurface returns one of three
  objects sharing the fixture's vftable, so swapped buffers are seen. The store
  `m_reflection = NULL` just before `m_reflection = new ...` is in the original but no test
  can observe it (mutation survives by construction).
- Mutations checked (all detected): thresholds and constants of the loading screen and the
  letterbox, call order and count test of RenderScene, its skip counter, list capacities,
  surface sizes and addresses, and the shadow list's buffers in the constructor.
- Function-local statics (guards `0x003126E0`, `0x00312738`, `0x00312760`) are PON_DATA words
  poked both ways.
- `config/stub_stack_bytes.d/MG_Display.tsv`: `0x0021CC50` (8), `0x00169EE2` (0);
  `config/callee_types.d/MG_Display.tsv`: three effect-fade callees return double.
- `UpdateWeather` calls `SX3WeatherSystem_UpdateAll(f32)` and the passes test `sgIsPaused()`
  through the headers (`Matrix/Shared/Rendering/SX3WeatherSystem.h`, `SG/SG_SceneNode.h`); the local
  aliases `SX3WeatherSystem_UpdateAll_000AB91F` / `sgFn_0016FCEF` are gone.
