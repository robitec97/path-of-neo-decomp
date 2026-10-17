# Display effects (`0x0015D663`–`0x0015F068`)

Source: `src/unknown/DisplayEffects.cpp` (file name and place are hypotheses). 36 functions, all
VALIDATED; `0x0015E48A` (catch block) and `0x0015E4A7` (its resume point) are not functions
(`not_functions.d`, body fix in `function_overrides.d`). Config: `config/{names.manual,
callee_types,function_overrides,not_functions}.d/DisplayEffects.tsv`.

## Bounds and data

- **observed** No `__FILE__`/RTTI. One unit: .data `0x002E12A8`–`0x002E130F` (tweakables around the
  per-file header std::string `0x002E12B0`, atexit `0x0021B6E6` registered by `0x00219F0D`),
  .bss `0x00326E08`–`0x003272A7` in one block (effect states, then `g_bulletTrails`
  `0x00326F48` and the codevision state between them, then function-local statics), and two
  dynamic initializers (`0x00219F19`: `0x0015D6DB` on `0x00326FD0`; `0x00219F23`: `0x0015E230`
  on `0x003271D0`) right after the header string's registration. .rdata `0x002AD308`–`0x002AD353`
  (48, 64, 1/16, "Bullet Trails", the six trail widths, "Possession Actor", 0.18) precedes the next
  unit's 0.01/0.5/1.5 triple (`0x002AD354`); `0x0015F069` (font texture set-up) is another unit.
- **inferred** One unit, not several: the trails pointer and the codevision words lie inside the
  effect-state .bss block, and the codevision tweakables sit on both sides of the header string
  (`0x002E12A8`/`AC` before it, `0x002E12D0`–`DC` after it, followed by the trail and possession
  tweakables).

## Behaviour

- **observed** Codevision: `Codevision_Enable(on, -, keep)` counts on/off requests (state byte on the
  0 <-> 1 edges); `Codevision_Update` (per frame, MG_Display) moves the blend by 0.05 towards the
  state; `Codevision_Amount` = clamp((blend - 0.01) / (1 - blend)); `PowA` = pow(amount * 0.95, 0.6),
  `PowB` = pow(1 - amount * 0.95, 0.9), returned unrounded in ST0 (shader colour scales);
  `IsStrong` = PowA > 0.5. The old names `Sound_SetState_0015D663` (SX2Game.cpp) and
  `sgIsShadowPass_0015D6C4` (SG_Material.cpp) refer to these.
- **observed** Three screen effects, each with a current state, a start state (holding the step
  counters) and two targets (layer 0, layer 1 while the player's actor `+0x178`, byte `+0x5D5`
  bit 0, is set): blur (0x44 bytes: focus on an actor's `+0xCC` or the camera `viewport+0x27C`,
  parameters * 100 and * 48), tint (0x28: three colour bytes, parameter * 64 and * 4) and fade
  (0x28: from/to colours, factor). RIM sets them (0x05/0x0A, 0x06/0x0B, 0x0F/0x11); a duration of
  10 frames during the game's first 10 frames is immediate; fade's -1 = 15 frames with a shortcut
  (factor 0 when `from` <= -0.98 in all components, 1 when both colours are 0). `Effects_Update`
  blends linearly over the duration; on layer 1 the start is reset every frame (an exponential
  approach). `Effects_SaveTargets` keeps/restores the six targets for NIM mode.
- **observed** Bullet trails (`mgBulletTrails`, 0xA1C bytes, 40 slots of 0x40): a trail follows its
  bullet actor's matrix origin: the first move fixes speed and direction, the trail grows by the
  speed per frame up to its maximum (2000), life 80 frames; at most 26 counted trails unless the
  player fired. Render: alpha follows the player state or game flag 0x400 (rate 0.12, snap
  within 0.05); each trail is drawn as segments of a shared 128-quad mesh (device slot 59, kind
  5), fewer for short trails, skipped past fade-far + 1.2 of the maximum.
- **observed** Possession pass: for the possessed actors of the scene list (`viewport+0x4BC`
  `+0xDC`), the patch model's elements are drawn with the possession shader constants and
  `g_sgMaterialPossessionPass` (`0x00374E9C`) set around each element's material set-up.
- **observed** Quirks kept: `Possession_Render` computes the first node index and never uses it,
  and looks materials up by crc only to discard the result; with a NULL patch model and
  `0x0016E35B` true it reads NULL+0x4C; `Fx_DebugSizes` only initialises three static pairs (debug
  drawing compiled out); `mgBulletTrails::Reset` ignores its argument; `Codevision_Enable` ignores
  its second argument.

## Reconstruction notes

- The original's implicit constructors (`0x0015D6DB`, `0x0015E230`), the blur state's
  out-of-line copy assignment (`0x0015D93F`) and the function-local statics (guards
  `0x00327278`, `0x0032728C`, `0x003272A0`) are written out explicitly.
- `0x0015E4FC` is the folded `std::vector<T*>::size` (Dinkumware: allocator word, first, last,
  end) that many units call; this unit's copy was kept by the linker.
- `mgBulletTrails::Update` has `try { TransformPoint } catch (...) { actor = NULL; life = 0;
  continue; }`; no exceptions in the reconstruction, the resume block `0x0015E4A7`–`0x0015E4A9`
  is `dead=` (only the catch funclet returns its address).
- x87: the tint blend keeps the fraction unrounded on the x87 stack for the byte components and
  rounds it for the float one; counts are converted as unsigned (`fild` + 2^32).

## Test notes

- Random vtables in lazily mapped memory make both builds call unknown addresses whose stack
  cleanup the stub cannot know; the EBP-framed originals survive, the ESP-relative
  reconstructions diverge. Fixtures therefore give every object reached through a vtable a real
  vftable (sgRenderSurface_Xbox `0x002ADF0C`, sgActorElement `0x002AE4E0`,
  sgMaterial_SX3LayerMaterial `0x002AFA34`, sgVertexBuffer_Xbox `0x002AEA2C`).
- The shader setters, `Vec3Equals`, `FindFree`, matrix copies and transposes run for real.
- `sgIsPaused` (`0x0016FCEF`) comes from `SG/SG_SceneNode.h` (was the local alias `sgIsPaused_0016FCEF`).
