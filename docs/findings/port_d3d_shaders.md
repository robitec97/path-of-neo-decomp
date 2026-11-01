# Port: the game's Xbox shaders as GLSL 4.10 — d3d-shaders notes

Owner: d3d-shaders agent (`port/host/d3d/shaders/**`). Integrated by d3d-core
(`port/host/d3d/`, notes in `port_d3d.md`; `d3d_program.c` already uses the
interface below, 2026-11-01).

## Files

| File | What |
|---|---|
| `port/host/d3d/shaders/shaders.h` | the interface (conventions, uniform layouts, API) |
| `vsh.c` | NV2A vertex program microcode -> GLSL vertex shader; disassembler; key |
| `psh.c` | D3DPIXELSHADERDEF register combiners -> GLSL fragment shader; XDK constant handling; fixed-function default; disassembler; key |
| `shaders_gl.c` | compile/link (binds the uniform blocks and samplers), program cache |
| `xgassemble.c` | `XGAssembleShader` import (E_FAIL; never reached, see below) |
| `shaders_internal.h` | string builder, FNV hash (internal) |
| `tests/shadertest.c`, `tests/build.sh` | stand-alone checker (not linked into PathOfNeo: the file is empty unless `PON_SHADERS_TEST`) |

vsh.c and psh.c follow xemu's generators (`hw/xbox/nv2a/pgraph/glsl/vsh-prog.c`,
`vsh.c`, `psh.c`, commit dc10b4ce, GPL-2.0-or-later / LGPL-2.1-or-later): the
instruction field table, the NV2A arithmetic helpers (MUL's 0 * inf = 0, RCC
clamp, EXP/LOG/LIT, ARL's +0.001), the combiner input/output mappings, dot
mappings, cube remaps and the screen-to-clip conversion. The code is a rewrite
(no qemu types; each instruction reads all inputs before writing; one block per
combiner stage), with the attribution and licence in the file headers; nothing
was copied into `port/third_party/`.

## What the game uses (evidence)

- **Vertex programs only.** `D3DDevice_SetVertexShader` is not imported; every
  draw goes through `sgGraphicsDevice_Xbox::LoadVertexShader` (0x00161D7A):
  `LoadVertexShaderProgram(program, 0)` + `SelectVertexShaderDirect(decl, 0)`.
  XDK 5849 `LoadVertexShaderProgram` (0x0021F600) reads the instruction count
  from the u16 at +2 and copies count*4 dwords from +4 to program slot
  `address` (method 0x1E9C); `SelectVertexShaderDirect` (0x0021F250 ->
  0x0021F670) copies the 0x100-byte attribute format and sets the start
  (method 0x1EA0). The `.xvu` file is exactly what is uploaded: header
  `0x2078` ("x ", regular vertex shader) + count, then 16-byte instructions;
  all 60 end with FINAL on their last instruction (checked by the tool).
- **Constants:** `SetShaderConstantMode(0x11)` (0x0021F710): 0x10 sets device
  flag 0x200 (no reserved constants), mode 1 = 192 constants; nothing else is
  pushed. With flag 0x200 the lazy viewport code (0x0021E440) does **not**
  write NV097_SET_VIEWPORT_OFFSET/SCALE (which alias constant slots 58/59 in
  the NV2A's transform context), so all 192 slots are the game's. The game's
  programs do the screen-space transform themselves: `c0` = viewport scale
  (w/2, -h/2, 1, z-range scale), `c1` = offset (rt_w/2, rt_h/2, 0, z-range
  offset), `c2..c5` the projection rows, `rcc r1.x, r12.w` / `mul oPos.xyz` /
  `mul oPos.xyw, c0` / `add oPos.xyw, c1` / `mov oPos.z, r12.w`. No 0.5-pixel
  offset is applied by the XDK for programs in this mode (the -0.5 /
  ScreenSpaceOffset adjustment at 0x0021E580 is the fixed-function branch).
- **W-buffer:** `g_sgUseWBuffer` = 1 (`SG_GraphicsDevice_Xbox.cpp`), so
  `D3DRS_ZENABLE` = D3DZB_USEW; the programs write `oPos.z = oPos.w = w*s + o`
  (depth units). Depth ranges (`sgGraphicsDevice::GetDepthRangeTransform`)
  make `o = start*depthScale - s*near`, i.e. range 0 puts w' = 0 at the near
  plane, so the clip near passed to `SetDepthClipPlanes` is often 0.
- **Pixel shaders:** 33 `.xpu` = "PSB0" + D3DPIXELSHADERDEF (0xF0). All set
  `PS_GLOBALFLAGS_TEXMODE_ADJUST` (0x100 in PSFinalCombinerConstants) and
  flags 0x111 (MUX_MSB, unique C0, unique C1). Texture modes used: PROJECT2D,
  PASSTHRU, DOTPRODUCT + DOT_STR_3D (normal maps with the normalization cube
  map, adjusted to DOT_STR_CUBE), DPNDNT_AR (DepthMap). Two use the final
  combiner (CharacterLit_Ghost, NMap_Pass0_Diffuse); the others get D3D's
  default final combiner.
- **XDK pixel shader behaviour** (read in the XBE):
  - `CreatePixelShader` (0x0021D320): 0xFC-byte object {refcount 1, flags 1,
    pointer to def (= +0xC), def copy}; the handle is the object.
  - `SetPixelShader` (0x0021D370) pushes the def's PSConstant0/1 (stage
    factors) and final constants **every time**: constants set before are
    lost. Texture modes are applied lazily (dirty 0x4000, 0x00225B46) with
    TEXMODE_ADJUST: no texture -> NONE (except PASSTHRU, CLIPPLANE, DOT_ZW,
    DOTPRODUCT); PROJECT2D/3D/CUBEMAP follow the texture (cube -> CUBEMAP,
    3D -> PROJECT3D, else PROJECT2D); DOT_STR_3D/CUBE follow cube-or-not.
  - `SetPixelShaderConstant` (0x0021D570): per register, `minps 1.0`,
    `maxps 0`, `* 255`, `cvtss2si` (round half even) -> ARGB; written to each
    stage whose PSC0Mapping / PSC1Mapping nibble equals the register and to
    the final combiner per PSFinalCombinerConstants nibbles 0/1; register 0
    also sets NV097_SET_EYE_VECTOR (raw floats).
  - Default final combiner when the def has none (or SetPixelShader(0)),
    0x00226092 / 0x002260FE: fog off: `D = r0` (`v1 + r0`, clamped, if
    D3DRS_SPECULARENABLE), `G = r0.a`; fog on: `A = fog.a, B = r0 (v1+r0),
    C = fog.rgb`. The game sets SPECULARENABLE = 1 at start-up, so v1 is
    added: programs that leave oD1 unwritten give v1 = (0,0,0,1).
  - NV097_SET_SPECULAR_ENABLE for vertex programs = D3DRS_SPECULARENABLE
    (0x002269AA): when 0 the hardware passes v1 = (0,0,0,1).
- **Never used by the game** (not emulated in detail): fog (FOGENABLE never
  set), point sprites/oPts, two-sided lighting (oB0/oB1 are written but not
  selected), colour keys, D3DTSS_COLORSIGN, texture borders, convolution,
  BRDF / DOT_ZW / BUMPENV (bump implemented, untested by the game data).
  Fixed-function pixel processing keeps D3D's default texture-stage states
  (the game only sets addressing, filters, LOD bias, max mip level and
  ALPHAKILL: `SG_GraphicsDevice_Xbox.cpp`), so `pon_psh_def_fixed_function`
  is stage 0 `t0 * v0`, alpha `t0.a`, with the default final combiner.

## XGAssembleShader

The only caller is `sgShaderManager_Xbox::LoadShaderFile` (0x00172F80): it
assembles `.vsh`/`.psh` sources only when `s_assembleSources` (0x00367890) is
set. That byte is in .bss (zero) and only read (three code references, all in
the shader manager; no writes), the sources are not on the disc (so
`File_GetSize` returns 0 before the call even with the flag), and the XBE
contains no shader source text (only the assembler's own strings
"xvs.1.1", "// Xbox Shader Assembler %s"). The retail game always loads the
precompiled `.xvu`/`.xpu`. `xgassemble.c` therefore returns E_FAIL with the
output pointers cleared — the failure path the caller handles ("Failed to
compile %s", NULL shader) — and logs once if it is ever reached.

## Conventions (see shaders.h)

- Attributes v0..v15 = locations 0..15; NORMPACKED3 either converted on the
  CPU or passed as one int (`PonVshInfo.packed_attrs`, decoded 11:11:10 signed
  as the NV2A does; d3d-core uses the latter).
- Position: xy snapped to 1/16 pixel, `|w|` clamped to [2^-64, 2^64],
  `ndc = 2 * xy / surface - 1` with **no y flip** (Xbox row r = GL row r, as
  d3d-core proposed), z mapped so GL clips against the NV2A clip range,
  `gl_Position = (ndc * w, zc, w)`. Present with a flipped blit. The numeric
  winding of window coordinates is unchanged, so D3DCULL_CCW =
  `glFrontFace(GL_CCW)` + `glCullFace(GL_BACK)` (please check against the
  flip d3d-core does: none is needed with this convention).
- Depth: always `glDepthRange(near / zscale, far / zscale)` (d3d-core does).
  `PON_DEPTH_W` (exact w-buffer: perspective-correct `w` in `pon_Depth`,
  `gl_FragDepth = (w + depth_bias) / zscale`) is the right mode for this game;
  `PON_DEPTH_W_FAST` (hyperbolic, no gl_FragDepth) needs a clip near > 0,
  which range 0 does not have (falls back to an approximation).
- ZBIAS: XDK `SetRenderState_ZBias` (0x0021DE90) sets POLYGONOFFSETZOFFSET =
  -zbias (depth units), ZSLOPESCALE = -zbias * k, and the three offset
  enables. In PON_DEPTH_W, GL polygon offset does not reach gl_FragDepth, so
  the constant part goes through `PonPshUniforms.depth_bias.x` (d3d-core
  does this); the slope part is not emulated there.
- Pixel constants: `pon_psh_uniforms_from_def` on SetPixelShader,
  `pon_psh_set_constant` per register on SetPixelShaderConstant (d3d-core does).

## Checking (2026-11-01)

`PON_PORT_BUILD=... sh port/host/d3d/shaders/tests/build.sh && $PON_PORT_BUILD/shadertest`
reads the 93 shader files from the disc image (port/host/iso.c), on the M4
(OpenGL 4.1 Metal - 90.5, GLSL 4.10), in about 18 s (`--quick`: 3 s;
`--dump NAME` prints the disassembly and the GLSL of one file):

| Check | Result |
|---|---|
| files | 60 `.xvu` (header 0x2078, size = 4 + 16n, FINAL at n) + 33 `.xpu` ("PSB0", 244 bytes): 0 bad |
| vertex shaders compiled | 420 (60 x {Z, W, W_FAST} x specular on/off + packed attributes): 0 failures |
| pixel shaders compiled | 1321 (33 x 40 states: depth modes, alpha test functions, fog, texture types 2D/3D/cube/none, rect, alphakill, shadow compare; + fixed function): 0 failures |
| programs linked | 1980 (every vertex program with every pixel program): 0 failures |
| vertex programs vs a CPU interpreter | all 60, plain and with packed v2, 256 random vertices each (30,720 vertices), every varying and gl_Position read back with transform feedback: 0 differences |
| pixel programs vs a CPU combiner model | all 33, 64 random states each (colours, 8 random D3D constants through the XDK packing, fog, 1x1 2D textures and 6-face cube maps for DOT_STR_CUBE): 0 differences (worst 0.5/255) |
| rendering | Screen.xvu/.xpu: Xbox top-left = texel row 0, colours exact; Background_Unlit in W mode: stored depth = perspective-correct w / zscale (max error 6e-8), W_FAST monotonic mapping (4e-8); ScreenColorSaturation with the game's constant: D3DCOLOR 0x804C961D, result within 1/255 |
| fuzzing | 5,000 random vertex programs + 5,000 random combiner programs/states (`--fuzz 5000`): all translate and compile (invalid registers, outputs and modes are logged once and read as 0 / ignored) |
| cache | `pon_shader_program` returns the cached program |

Mutation checks: changing DPH in the interpreter or the mux order /
comparison in psh.c makes the comparisons fail (they detect real changes).
The in-game path was not exercised yet: on 2026-11-01 the game does not reach
its first draw in the port (it stops after CreateDevice for other reasons).

## Suggestions for d3d-core

- `d3d_program.c` hashes the program (`pon_vsh_key`) on every draw; the key
  only changes on LoadVertexShaderProgram / packed-attribute or depth-mode
  changes, so it can be cached (same for `pon_psh_key` per SetPixelShader +
  state change).
- `PON_DEPTH_W` (the current default) is the right mode: the game's depth
  range 0 has its clip near at w' = 0, where `PON_DEPTH_W_FAST` degrades.
- The combiner programs only need 2D and cube samplers (no volume textures
  in the game data); a stage whose mode samples but has no texture reads
  (0,0,0,1) (D3D's TEXMODE_ADJUST makes it NONE).

## Open points

- The xemu semantics are the reference, not hardware tests: e.g. r0.a = t0.a
  at the start, MUL's zero rule, LSB mux rounding. No game shader uses the LSB
  mux, HALFBIAS_NEGATE, BUMPENV, BRDF, DOT_ZW, DOT_RFLCT_*, CLIPPLANE.
- DepthMap reads the depth buffer as A8R8G8B8 (DPNDNT_AR lookup on its two
  high bytes): d3d-core must provide that view (depth / zscale with
  PON_DEPTH_W matches the Xbox's stored w).
- Fog code exists (xemu formulas, `pon_fog.xy`) but is unused and untested.
- Shader compile/link happens on first use (a hitch per new pair; 2000
  pairs link in ~3 s on the M4 if a warm-up is wanted).

## Interface changes

- 2026-11-01: `PonPshUniforms.depth_bias` added at the end (W-mode depth
  bias); `PON_DEPTH_W_FAST` falls back to the linear mapping when the clip near
  is <= 0 (was: z = 0).
