# Port: Direct3D 8 (XDK 5849) on OpenGL 4.1 — d3d-core notes

Owner: d3d-core agent (`port/host/d3d/**`; since the d3d-shaders agent
finished, `port/host/d3d/shaders/**` too). The shader translators (NV2A vertex
microcode, register combiners; interface `shaders.h`, notes in
`port_d3d_shaders.md`) are integrated in `d3d_program.c`.

## Status (2026-11-01)

The intro movies, the loading screen, the legal screen, "Please press START",
the autosave notice, the title screen and the NEW GAME menu render like the
xemu screenshots (`~/tools/pon-xbox/orig_*.png`), as does the in-engine 3D of
the attract/intro scene (skinned characters, normal-mapped lighting, the motion
blur, colour correction and quarter-size depth/blur passes). Steady 30 fps (the
game's own pacing on a 60 Hz vertical blank). Evidence frames:
`~/tools/pon-port/agents/d3d-core/evidence/*.png`.

Beyond the legal screen this needs two fixes in `src/` (below, "Problems
found"); they were tried in a scratch copy only (`~/tools/pon-port/agents/
d3d-core-exp2`). Without them the title scene hangs in its first frame and the
pill on the title / autosave screens has no specular highlights.

## Files

| File | Contents |
|---|---|
| `port/host/d3d/d3d_internal.h` | shared state, XDK 5849 render-state / texture-stage / vertex-type numbering, resource layout |
| `d3d_device.c` | CreateDevice, Swap/present, vertical blank and swap callbacks, fences, tiles, gamma ramp, the GL context and renderer lock, frame dumps |
| `d3d_state.c` | render and texture stage states (ZBIAS expanded as the XDK does), vertex/pixel shader constants, LoadVertexShaderProgram / SelectVertexShaderDirect, CreatePixelShader, SetTexture, SetStreamSource, viewport, clip planes, SetRenderTarget |
| `d3d_resource.c` | D3DResource_*, D3DTexture_LockRect, D3DVertexBuffer_Lock2, the XGRAPHICS helpers (header setters, XGSwizzleRect, XGCompressRect on stb_dxt, XGBuffer) |
| `d3d_xg_import.c` | the import `XGSetTextureHeader`, defined without `game.h` (see "Problems found") |
| `d3d_texture.c` | render targets (GL textures + FBOs), aliasing between views of one memory, the texture cache, samplers, mip chains and cube maps drawn level by level / face by face |
| `d3d_draw.c` | GL state from the render states, vertex streams, primitives, Clear, the draw trace |
| `d3d_program.c` | program selection and the two uniform blocks through `shaders.h`; a trivial fallback (`PON_D3D_FALLBACK=1`) |
| `port/third_party/chupathingy/xbox_texels.[ch]` | texture formats, swizzling, texel conversion (adapted from Chupathingy, GPL-3) |
| `port/third_party/stb/stb_dxt.h` | DXT encoder for XGCompressRect (MIT / public domain) |

## Design

- **Resources stay in guest memory** in their Xbox layout; `Data` is physical
  after `D3DResource_Register` (`Data + base`, masked to 28 bits except push
  buffers, as 0x0021BF90 does), the CPU view is `Data | 0x80000000`.
- **Textures**: GL objects keyed by (physical address, Format word, Size word).
  While a texture is in use its guest memory is hashed once per frame and
  re-uploaded when it changed; `D3DTexture_LockRect` also marks every texture
  over the locked memory for a check at its next use (the game writes movie
  frames after LockRect and its unlock makes no D3D call). DXT goes to GL as
  S3TC; everything else is decoded to BGRA8. Linear textures address texels:
  the shaders get `texel_scale` = 1/size.
- **Render targets**: a surface drawn into is a GL texture (RGBA8 or
  DEPTH24_STENCIL8) keyed by (physical address, width, height, colour/depth),
  attached to cached FBOs. When the same memory is bound as a texture the
  target's GL texture is used — unless the guest memory hash changed since the
  target was bound (the CPU wrote it): then memory is uploaded into it again.
  Every draw advances a sequence number per target, so when two views of one
  memory exist the newest wins:
  - a depth target read through a colour header (the depth of field's
    remapped depth buffer, `DepthMap.xpu`; `sgSurface_CopyRemapped`) is
    converted by a pass into the D24S8 words' byte order (A = depth 23..16,
    R = 15..8, G = 7..0, B = stencil = 0);
  - depth memory drawn through a colour view and then used as a depth buffer
    (`DownsampleFramebufferQuarter` writes the quarter-size depth buffer that
    way) is converted back (`gl_FragDepth`);
  - a mipmapped texture whose levels were drawn as separate surfaces
    (`sgRenderSurface_Xbox` levels, `GenerateMipmaps`) and a cube map whose
    faces were drawn as separate surfaces (`sgTextureCube_Xbox`; the specular
    cube of the normal-map passes, redrawn every frame) are assembled from the
    level/face targets by blits, rebuilt when one of them was drawn into.
  `D3DTexture_LockRect` without NOOVERWRITE reads a drawn target back into
  guest memory (A8R8G8B8 / X8R8G8B8, linear or swizzled).
- **Orientation**: FBO row 0 = surface memory row 0 = top of the D3D screen;
  `glViewport` is the whole target (vertex programs write pixels), the D3D
  viewport is a scissor; presenting flips once. Culling: D3DCULL_CW =
  `glFrontFace(GL_CW)` + `glCullFace(GL_BACK)`, D3DCULL_CCW the same with
  GL_CCW (equivalent to the shaders module's statement).
- **Depth**: `glDepthRange(clip_near / zmax, clip_far / zmax)` from
  `SetDepthClipPlanes`; the game's `D3DZB_USEW` uses `PON_DEPTH_W` (exact
  w-buffer through gl_FragDepth; the fast mode is wrong for the game's ranges,
  `PON_DEPTH_FAST=1` still selects it for experiments). `D3DRS_ZBIAS` expands to
  the polygon-offset states as the XDK's handler does (0x0021DE80: slope
  -bias/4, units -bias, the three OFFSETENABLE states); in W mode the offset
  goes to the shader (`depth_bias`).
- **Shaders**: keys (`pon_vsh_key`, `pon_psh_key`) are recomputed only when the
  program, the pixel shader or the state that selects the code changes (the
  game loads the same vertex program before every draw); `pon_shader_program`
  caches the GL programs. Uniform blocks go into a streaming buffer and are only
  re-sent when their contents changed.
- **Vertex input**: register vN = attribute location N; D3DCOLOR as GL_BGRA
  normalized bytes; NORMPACKED3 raw (`glVertexAttribIPointer`, decoded by the
  generated shader); FLOAT2H converted; stride 0 = a constant
  (`glVertexAttrib4f`); unused registers take `SetVertexData4f` values. Each
  draw copies the vertices it uses (indexed: the index range) into a streaming
  buffer; quad lists become indexed triangles.
- **Streaming buffers** (vertices, indices, uniforms) are written through
  unsynchronized `glMapBufferRange` and orphaned when full. Apple's GL on Metal
  turns each `glBufferSubData` into a blit command buffer and stalls once its
  pool is exhausted: with `glBufferSubData` the title scene's thousands of
  small quads ran at a few frames per second.
- **Threads and locks**: one recursive renderer lock around every GL use; the
  CGL context is made current on the calling thread when it changes (the
  loading screen draws from its own thread). Swap releases the guest lock
  around `CGLFlushDrawable` (vsync) and drops the renderer lock before taking
  the guest lock back (lock order: guest, then renderer).
- **Vertical blank**: `sgVBlankCallback` only increments a counter that
  `SwapBackBuffer` spin-waits on while it holds the guest lock, so the callback
  runs as the Xbox's interrupt does: on a 60 Hz host thread (wasm2c thread
  state + its own shadow stack) without the guest lock. A locked call would
  deadlock against the spin. (The spin re-reads memory in the generated code.)
- **Swap** (0x00221020): 0 = COPY|FINISH; COPY/BYPASSCOPY make the front
  buffer (BufferSurfaces[1]) the target with no depth and bind the back buffer
  surface to stage 0 (COPY also blits); FINISH presents the front buffer
  (4:3, or 16:9 with the widescreen flag; through the gamma ramp), calls the
  swap callback and makes the back buffer the target again.
- **Fences / idle**: uploads copy guest memory at draw time, so fences pass at
  once and BlockUntilIdle returns immediately.
- `D3DDevice_Unknown_0021CFB0(colour)`: writes the colour to a RAMDAC register
  (0x68084C) when the display is an HDTV — the overscan/border colour; a no-op.

## Debugging

- `PON_DUMP_FRAMES=dir` saves the front buffer (640x480, as the Xbox shows it)
  as `frame_NNNNNN.png` every `PON_DUMP_EVERY` (30) frames from frame
  `PON_DUMP_FROM` (0), at most `PON_DUMP_MAX` (400).
- `PON_D3D_TRACE=N` logs every clear and draw of frame N: shader names (from
  the game's shader manager), targets, textures (address:format:size, `c` cube,
  `m` mipmapped), depth/blend/alpha-test/cull state.
- `PON_D3D_STATS=1` logs cache statistics every 60 frames.
- `PON_D3D_FALLBACK=1` draws only DrawVerticesUP draws with a trivial program.
- Driving the game without a pad: post key events to the process with
  `CGEventPostToPid` (Return = A, Escape = START in the input module); a
  10-line C tool is enough. `sample <pid>` shows where the guest code spends
  its time (the generated C keeps the game's function names).

## Problems found in the game build (for the coordinator)

- **XGSetTextureHeader's result is lost.** `SG_RenderSurface_Xbox.cpp`
  declares it `void`, `SG_Texture_Xbox.cpp` `u32` (the XDK function returns the
  texture's size). The import got the `void` type, so the calls in
  `sgTexture_Xbox::sgTexture_Xbox` and `sgTextureCube_Xbox::sgTextureCube_Xbox`
  are adapted to return 0: non-tiled textures allocate only `align` bytes and
  overlap the next allocation, and all six cube faces sit at offset 0 (the
  specular cube of the pill collapses into one face). Fix: declare it `u32` in
  `SG_RenderSurface_Xbox.cpp` too (the i386 code does not change there: the
  result is unused), under `#ifdef PON_PORT` if preferred. The host side
  (`d3d_xg_import.c`) already returns the size and works with either type.
  Checked in the scratch build: with the fix the pill has its highlights.
- **Vis_TraceSegment (0x00044F93) must return the sector.** `SX2Game.cpp`
  defines it `void`; five callers (`Actor_Update`, `Actor_SetOwner`,
  `Ss_Weapon_Shoot`, `Ss_Weapon_Fire`, `Ss_GatherAttractors`) use its result
  as the zone/sector the segment ends in (`adapted_calls.tsv`: `call ptr`, `def
  void`), so in the port they get 0. The x86 code keeps the `sector` argument in
  EAX (loaded at 0x00044F9A, never overwritten except by the recursive call,
  whose EAX passes through), i.e. `return sector;` on every exit and `return
  Vis_TraceSegment(...)` for the recursion (the declaration in `SX2Game.h`
  changes with it). With the result 0 the title scene's first frame never ends
  (the main thread spins in `Actors_UpdateAll` -> `Vis_TraceSegment`, seen with
  `sample`); with the fix (scratch build) the game runs on to the menus at 30 fps.

## Not done / approximate

- Fog, point sprites, line widths above 1, volume and palettized textures,
  multisampling: never used by the game (fog is logged if enabled).
- Read-back of 16-bit and depth targets into guest memory (only 32-bit colour).
- The stencil part of a depth buffer read as colour is 0 (GL 4.1 cannot sample
  stencil).
- Cube maps assembled from face targets have level 0 only.
- Vertex data is copied per draw (no cache of static vertex buffers); fine at
  the game's 30 fps on an M4.
