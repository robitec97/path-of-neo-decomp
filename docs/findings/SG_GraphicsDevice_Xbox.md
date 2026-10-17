# Matrix\xbox\Code\Graphics\SG_GraphicsDevice_Xbox.cpp (`0x00160881`–`0x00162CCA`)

Source: `src/Matrix/xbox/Code/Graphics/SG_GraphicsDevice_Xbox.cpp`, classes in
`src/SG/SG_GraphicsDevice.h`; 90 functions incl. the generated deleting destructor `0x0016287F`:
89 VALIDATED (`SwapBackBuffer` `0x00161208` since `poll=`, 2026-10-17), `sgSwapCallback` (`0x001608DF`)
VALIDATED since the harness's deterministic rdtsc (2026-10-15). `0x00162AE1` is reserve's catch block (`config/not_functions.d`).
Config: `config/{names.manual,symbols,custom_conventions,stub_stack_bytes,not_functions,
generated_functions}.d/SG_GraphicsDevice_Xbox.tsv`. Kinds as in `docs/FINDINGS.md`.

## Bounds

- **observed** `__FILE__` "Z:\M3\Code\Matrix\xbox\Code\Graphics\SG_GraphicsDevice_Xbox.cpp"
  (`0x002AD7B0`) in CreateRenderTarget (`0x001611AB`, line 0x651) and Init (`0x0016218C`, lines
  0x7B8, 0x864). .rdata `0x002AD734`–`0x002AD99B` (screen declaration, blend warning,
  `__FILE__`, "GPU: ..." labels, vftable `0x002AD89C`), .data `0x002E148C`–`0x002E14FB`, .bss
  `0x003282E0`–`0x0032C5BB`. `0x00162CCB` (suSharedObject's slot 0, then sgIndexBuffer's
  .rdata `0x002AD9A0`) belongs to the next file.
- **observed** The helpers `0x00160881`–`0x001608DF` use .bss `0x0032C548`–`0x0032C564`,
  inside this file's .bss, so they are this file's (not SG_GraphicsDevice.cpp's).
- **observed** Two library instances are placed here: `std::_Copy_opt` for pointers
  (`0x00161A29`) and `_Uninitialized_copy` of const_iterators (`0x00162774`), plus the
  vector<sgShader*> members with EH frames of their own (`0x0016289B`–`0x00162B31`).

## The device (0x2CC bytes, `s_instance` `0x0032C568`)

- **observed** Layout: +0x80 vector<sgShader*> (shader objects by program id), +0x90 bound
  textures [4], +0xA0 null texture (4x4 white), +0xA4 viewport rect, +0xB4 current program
  (0xFFEEFFEE = default +0xB8 = sgShader_Screen), +0xBC pixel shader, +0xC0 program whose
  vertex shader is loaded, +0xC8 streams [4], +0xD8 world-view-projection (c-94), +0x118 /
  +0x158 / +0x198 world / view / projection, +0x1D8 / +0x1E8 viewport scale / offset (c-96 /
  c-95), +0x1F8 / +0x1FC / +0x200 frame / back / depth buffer (render surfaces), +0x204 three
  D3DTILEs, +0x24C render target, +0x250 D3DPRESENT_PARAMETERS, +0x294 the D3D device, +0x298
  widescreen, +0x299 (set by the constructor, BeginScene and the end of Initialise, cleared
  by Init and EndScene; not read here), +0x2AD state caching, +0x2B0 a critical section
  (initialised, not used here).
- **observed** State caching: every cached setter skips D3D when +0x2AD is set and the value
  equals the cache (globals `0x003282E0`–`0x00328327`, textures/streams in the object);
  `ResetStreamsAndTextures` and `SetDefaultStates` switch caching off around their calls.
- **observed** Render states set (Xbox D3DRS numbering, from the XbSymbolDatabase shadow
  addresses): cull 0x93, z bias 0x95 (bias × 16 clamped 0..16), z func 0x39, z write 0x40, z
  enable 0x8F (D3DZB_USEW while `0x002E148C`), fill 0x8B, blend 0x3E/0x3F/0x3B/0x3C/0x4A,
  alpha test/ref/func 0x3C/0x3D/0x3A, line width 0x9D, stencil 0x90/0x46/0x48/0x45/0x91/0x47/
  0x44, colour write 0x43 (sg bits r, g, b, a → D3D 1<<16, 1<<8, 1, 1<<24).
- **observed** Blend modes ("SetPixelBlendMode"): 0 opaque, 1 alpha (with alpha test), 2
  additive, 3 modulate (dest colour × src), 4 subtractive (reverse subtract), 5 alpha-additive,
  6 alpha reverse-subtract; others RIMTRACE a warning and fall back to 0.
- **observed** Depth ranges: `ApplyDepthRange` sets D3DDevice_SetDepthClipPlanes to the
  range's slice (x87 products) and the viewport z constants; range 1 (far) uses clip planes
  (270, 16777215) and z scale 0.8 × scale instead. A viewport jitter (`0x0016FD01`/`0x0016FD25`,
  another file) may offset x/y.
- **observed** Frame: BeginScene presents the previous frame (`SwapBackBuffer`: kick the push
  buffer, wait for the GPU and — unless paused, game pointers flag 0x2000 — for two vertical
  blanks but not three since the last swap, frame time = blanks / refresh rate into
  `0x002E14A4`, swap, copy the back buffer into the frame buffer with a DrawQuad in texel
  coordinates, swap again), then resets the states and renders into the back buffer.
- **observed** Init: video heap = regions (0x798000) + 48 KB from SXAlloc heap 2, 16 KB
  aligned; XBBufferAllocator(0x3200000); 640x480 (720 for 480p), back buffer 720 or 640 wide
  (`0x002E148D`), doubled for 2x/4x multisampling (`0x002E14A0` = 0x1121 / 0x1222); PAL at 50
  or 60 Hz; widescreen from XGetVideoFlags, retried without it when Direct3D_CreateDevice
  fails (a second failure returns at once). Buffers are created through slot 1 with the
  "GPU: ..." labels and categories 1–3; tiles 0/1/2 (the depth tile compressed, 0x84000001).
- **observed** `GetFVFDeclaration` keeps up to 64 FVF declarations (`0x00328430`) with no
  bound check; vertex buffers store the result at +0x28.
- **observed** `sgDrawDirtyDiscScreen(recovered)` (SX2Game's 0x00043246 calls it 4 times)
  draws MG_Display's dirty-disc texture on its own frame at (0.25, 0.35)–(0.75, 0.6), flipped
  vertically.

## Original quirks

- `SetStencilWriteMask` (slot 30) sets D3DRS_STENCILMASK (0x48) like slot 26: one folded body;
  D3DRS_STENCILWRITEMASK is never set.
- `ResetStreamsAndTextures` unbinds streams 0 and 1 four times (a loop over 4 that never uses
  its index).
- `DrawPrimitive` and `DrawIndexedPrimitive` end with SetStreamSource(1, NULL), not stream 0.
- The dirty-disc screen initialises two static texture-coordinate pairs it never uses.
- `XGetVideoFlags` is called once with its result discarded before the widescreen test.
- Init's labels point into its own stack buffer (sgGpu_SetLabel keeps the pointer).

## Validation notes and harness limitations

- `0x00160A6F` (EAX) and `0x00160C7C` (ECX) have custom conventions; executing them from the
  reconstruction does not work (the original body reads the register, the reconstruction
  pushes), so their callers' tests stub them.
- `SelectVertexShaderDirect` tail-jumps: `stub_stack_bytes.d` gives its 8 bytes.
- **resolved** (2026-10-17) `SwapBackBuffer` VALIDATED (100%): the harness's `poll=` gives
  successive reads of `0x00328328` successive counts (last swap at 3; sequences for elapsed 0
  and 2, an immediate exit, 2^31 (the signed `< 2` test) and the paused path). Mutants
  without the `== 3` test or with an unsigned `< 2` fail (`tests/harness`). Earlier notes:
- `SwapBackBuffer` was PARTIAL: the vertical-blank wait loop ends only when the interrupt
  callback advances `0x00328328`; seeds that are not paused time out alike in both builds
  (inconclusive) and the loop's exit tests `0x00161271`–`0x0016127B` stay uncovered.
  Re-examined 2026-10-15 (**observed**): the wait loop (`0x00161265`–`0x0016127B`) makes no
  call; it re-reads the global `0x00328328`, and its first read always equals the value read
  just before it (`elapsed`, `0x0016124E`), so it ends only when another thread (the
  vertical-blank interrupt, `sgVBlankCallback` `0x001613BD`) changes that memory. No spec
  option can do that during a run: `poke=` acts before it, `out=` only at a call, and the
  three calls before the loop (`sgGpu_Marker`, `KickPushBuffer`, `BlockUntilIdle`) come
  before both reads. `dead=` does not apply (the code runs in the game), and the unpaused
  seeds must stay (their inconclusive runs cover the loop body). Needed in the harness: an
  asynchronous writer, e.g. `poll=0xADDR:v1,v2,...` (successive reads of ADDR by the function
  under test return successive values; both builds read the counter once before the loop and
  once per iteration, the reconstruction's `g_sgVBlankCount` is `volatile`). With `last` =
  `0x0032C534`, reads `last, last, last+1, last+3, last+4` leave the loop through every test
  (equal to `elapsed`, below 2, equal to 3, exit).
- `sgSwapCallback` failed only on the time stamps while the emulated rdtsc read the host
  clock; the harness now returns a per-seed counter (2026-10-15) and it validates (a mutant
  dividing by 2201 fails).
- `0x0016A635` is mapped by name in both MG_Display.tsv (mgSurfaceWrapper) and this file's
  symbols (sgRemappedRenderSurface_Xbox: the RTTI vftable it stores).
- The viewport jitter functions (`sgViewportJitter_IsOn` `0x0016FD01`, `sgViewportJitter_Apply`
  `0x0016FD25`) come from `SG/SG_SceneNode.h` (were local `_0016FD01` / `_0016FD25` aliases).
