// shaders.h - the game's Xbox shaders as GLSL 4.10 (OpenGL 4.1 core, macOS).
//
// Owner: the d3d-shaders module (port/host/d3d/shaders/**); the renderer
// (d3d-core, port/host/d3d/) integrates it. Notes, evidence and the change log of
// this interface: docs/findings/port_d3d_shaders.md. This interface is kept
// stable; additions are recorded there.
//
// What the game uses (XDK 5849, checked against src/ and the D3D code in the XBE):
//
// * Vertex programs only (no fixed-function vertex path: D3DDevice_SetVertexShader
//   is not imported). D3DDevice_LoadVertexShaderProgram(function, address) copies
//   NumInst = ((u16*)function)[1] instructions of 4 dwords from function + 4 into
//   the 136-slot program memory at `address` (the .xvu file as loaded, header
//   0x2078 "x " = regular vertex shader); SelectVertexShaderDirect(vaf, address)
//   starts the program at `address`. The program runs to the instruction with the
//   FINAL bit. The game always uses address 0.
// * D3DDevice_SetShaderConstantMode(0x11) = 192 constants, no reserved ones: the
//   game owns all 192 slots and does the screen-space transform in the microcode
//   (its viewport scale/offset are in c[0]/c[1], the projection in c[2..5]).
//   Slot = D3D register + 96 (the *Fast entry points already receive slot numbers).
// * Pixel shaders: D3DPIXELSHADERDEF (the .xpu file from offset 4, magic "PSB0"),
//   register combiners. All 33 .xpu set PS_GLOBALFLAGS_TEXMODE_ADJUST (texture
//   modes follow the bound texture's type). Fixed-function pixel processing
//   (SetPixelShader(0)) keeps D3D's default texture-stage states (the game never
//   sets D3DTSS_COLOROP & co.): see pon_psh_def_fixed_function.
// * Never used by the game (so not emulated): fog (D3DRS_FOGENABLE is never set),
//   point sprites, two-sided lighting (oB0/oB1 are written but not selected),
//   colour keys, signed textures, texture borders, convolution filters.
// * D3DRS_ZENABLE = D3DZB_USEW (w-buffer): the game's programs write
//   oPos.z = oPos.w = w * zscale + zoffset (depth-buffer units).
#pragma once
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// =====================================================================================
// Conventions shared by both stages
// =====================================================================================
//
// Vertex attributes: Xbox register v0..v15 = GL attribute location 0..15
// (`layout(location = i) in vec4 v<i>`). A location bound to no array takes GL's
// current attribute value (glVertexAttrib4f = D3DDevice_SetVertexData4f). The
// generated shader declares every location, read or not.
//   D3DVSDT_NORMPACKED3 (0x16, 11:11:10 signed): set the bit in
//   PonVshInfo.packed_attrs and bind the dword with
//   glVertexAttribIPointer(i, 1, GL_INT, stride, off); the shader declares
//   `layout(location = i) in int v<i>_packed` and decodes it like the NV2A.
//   D3DVSDT_D3DCOLOR (0x40) is BGRA in memory: glVertexAttribPointer(i, GL_BGRA,
//   GL_UNSIGNED_BYTE, GL_TRUE, ...) gives the shader the right order.
//
// Position (vertex shader output). NV2A programs write oPos in screen space:
// x, y in pixels of the render target, z in depth-buffer units, w = the value the
// rasterizer uses for perspective correction (the game's w-buffer: z = w). The
// generated shader converts like xemu (hw/xbox/nv2a/pgraph/glsl/vsh*.c):
//   xy = trunc(xy * 16) / 16                  (the NV2A's 4-bit sub-pixel precision)
//   w  = clamp |w| to [2^-64, 2^64], keeping the sign
//   x_ndc = 2 * (x + surface.z) / surface.x - 1
//   y_ndc = 2 * (y + surface.w) / surface.y - 1    (no flip, see below)
//   z_ndc = 2 * (z_d - zclip.x) / (zclip.y - zclip.x) - 1, z_d = z (Z mode) or
//           w (W modes, NV2A z-perspective); 0 when zclip.y <= zclip.x
//   gl_Position = vec4(xyz_ndc * w, w)
// so GL clips z against the NV2A's depth clip range like the hardware does.
//
// ORIENTATION: Xbox pixel row r is GL framebuffer row r (y is not flipped), so a
// render target's memory row 0 is GL texture row 0 and a texture coordinate means
// the same thing in render-to-texture and in textures uploaded from guest memory.
// Consequences for the renderer: present the back buffer with a vertical flip;
// gl_FragCoord.y / glViewport / glScissor use Xbox rows directly; winding is
// unchanged numerically, so D3DCULL_CCW (cull triangles that are counter-clockwise
// on the Xbox screen) = glFrontFace(GL_CCW) + glCullFace(GL_BACK), D3DCULL_CW =
// glCullFace(GL_FRONT) (same front face). glViewport covers the whole render
// target (the program already maps to pixels; D3D's viewport rectangle is not a
// transform for vertex programs): glViewport(0, 0, rt_w * scale, rt_h * scale).
//
// Depth: the renderer always sets glDepthRange(zclip.x / zclip.z, zclip.y / zclip.z)
// (the clip planes of D3DDevice_SetDepthClipPlanes over the depth-buffer maximum),
// whatever the depth mode; then
//   PON_DEPTH_Z       stored depth = oPos.z / zscale (exact NV2A value, no gl_FragDepth)
//   PON_DEPTH_W       stored depth = w / zscale, w interpolated perspective-correctly
//                     (exact w-buffer; the fragment shader writes gl_FragDepth, so it
//                     costs early-z). Use this when depth buffers are read back as
//                     textures (the game's DOF reads depth as A8R8G8B8: DepthMap.xpu).
//   PON_DEPTH_W_FAST  stored depth = zclip.x/zscale + (zclip.y-zclip.x)/zscale *
//                     (1 - zclip.x/w)/(1 - zclip.x/zclip.y): monotonic in w, so depth
//                     tests and equal-depth multipass give the same results as the
//                     w-buffer, without gl_FragDepth; stored values differ from the
//                     Xbox's. Needs zclip.x > 0 (else z is linear in w, interpolated
//                     in screen space: an approximation that can mis-sort large
//                     polygons).
// The vertex and pixel shader of one program must use the same depth mode.
enum {
    PON_DEPTH_Z = 0,        // D3DZB_TRUE
    PON_DEPTH_W = 1,        // D3DZB_USEW, exact
    PON_DEPTH_W_FAST = 2,   // D3DZB_USEW, hyperbolic (see above)
};

// Varyings (vertex out = fragment in), all `smooth`:
//   vec4 pon_D0, pon_D1   oD0 / oD1 clamped to [0,1] (pon_D1 = (0,0,0,1) unless
//                         specular is enabled, as NV097_SET_SPECULAR_ENABLE does)
//   vec4 pon_T0..pon_T3   oT0..oT3
//   float pon_Fog         the fog factor (1.0 when fog is off)
//   float pon_Depth       w or z in depth units (used by PON_DEPTH_W)
// Fragment output: `layout(location = 0) out vec4 pon_Color` (clamped to [0,1]).
//
// Uniform blocks (std140; GLSL 4.10 has no binding qualifier, so the program's
// block indices are bound with glUniformBlockBinding; pon_shader_link does it):
#define PON_UBO_VERTEX 0   // block "PonVertex" = PonVshUniforms
#define PON_UBO_PIXEL 1    // block "PonPixel"  = PonPshUniforms
// Samplers: `uniform <type> pon_tex0..pon_tex3`, texture unit i = texture stage i
// (pon_shader_link sets them). The type follows the stage's texture mode and
// PonPshState.tex_type: sampler2D, sampler3D or samplerCube.

#define PON_VSH_SLOTS 136        // NV2A program memory (instructions)
#define PON_VSH_CONSTANTS 192    // constant slots

typedef struct PonVshUniforms {   // = GLSL block PonVertex
    float c[PON_VSH_CONSTANTS][4];  // constant slot i (D3D register i - 96), as set
    float surface[4];   // x, y: render-target size in Xbox pixels (the units of oPos.xy);
                        // z, w: pixel offset added to oPos.xy (0, 0 = xemu)
    float zclip[4];     // x, y: depth clip near / far in depth units
                        // (D3DDevice_SetDepthClipPlanes; D3D default 0 / zscale);
                        // z: depth-buffer maximum (16777215 for D24S8, 65535 for D16);
                        // w: 1 / z
    float fog[4];       // x, y: NV2A fog parameters (unused: the game never enables fog)
    float reserved[4];
} PonVshUniforms;
_Static_assert(sizeof(PonVshUniforms) == 192 * 16 + 64, "PonVshUniforms layout");

// =====================================================================================
// Vertex programs
// =====================================================================================
typedef struct PonVshInfo {
    uint16_t packed_attrs;     // bit i: v<i> is D3DVSDT_NORMPACKED3 (see above)
    uint8_t depth_mode;        // PON_DEPTH_*
    uint8_t specular_enable;   // D3DRS_SPECULARENABLE: 0 -> pon_D1 = (0,0,0,1)
    uint8_t fog_mode;          // 0 = off (the game); 1 linear, 2 exp, 3 exp2 (+4: abs)
    uint8_t reserved[3];       // zero
} PonVshInfo;

// The number of instructions from `program` up to and including the one with the
// FINAL bit (at most `max`), or 0 if there is none within `max`.
uint32_t pon_vsh_length(const uint32_t* program, uint32_t max);

// GLSL vertex shader for the program at `program` (4 dwords per instruction;
// translation stops at the FINAL bit or after `ninstr`). malloc'd; NULL on error
// (logged). `name` (may be NULL) goes into a comment.
char* pon_vsh_to_glsl(const uint32_t* program, uint32_t ninstr, const PonVshInfo* info, const char* name);

// Cache key: everything that changes the generated code (program up to FINAL + info).
uint64_t pon_vsh_key(const uint32_t* program, uint32_t ninstr, const PonVshInfo* info);

// One line of NV2A assembly per instruction (debugging). malloc'd.
char* pon_vsh_disassemble(const uint32_t* program, uint32_t ninstr);

// =====================================================================================
// Pixel shaders (register combiners)
// =====================================================================================

// D3DPIXELSHADERDEF (XDK 5849), 0xF0 bytes, as in guest memory (the argument of
// D3DDevice_CreatePixelShader; the D3D object keeps a copy at handle + 0xC, its
// pointer at handle + 8).
typedef struct PonPshDef {
    uint32_t alpha_inputs[8];   // 0x00 PSAlphaInputs
    uint32_t final_abcd;        // 0x20 PSFinalCombinerInputsABCD
    uint32_t final_efg;         // 0x24 PSFinalCombinerInputsEFG (low byte: flags)
    uint32_t constant0[8];      // 0x28 PSConstant0 (D3DCOLOR ARGB per stage)
    uint32_t constant1[8];      // 0x48 PSConstant1
    uint32_t alpha_outputs[8];  // 0x68 PSAlphaOutputs
    uint32_t rgb_inputs[8];     // 0x88 PSRGBInputs
    uint32_t compare_mode;      // 0xA8 PSCompareMode (CLIPPLANE texture mode)
    uint32_t final_constant0;   // 0xAC PSFinalCombinerConstant0
    uint32_t final_constant1;   // 0xB0 PSFinalCombinerConstant1
    uint32_t rgb_outputs[8];    // 0xB4 PSRGBOutputs
    uint32_t combiner_count;    // 0xD4 PSCombinerCount (low byte: stages; flags 0x100/0x10000/0x1000000 >> 8)
    uint32_t texture_modes;     // 0xD8 PSTextureModes (5 bits per stage)
    uint32_t dot_mapping;       // 0xDC PSDotMapping (stages 1-3, 4 bits each)
    uint32_t input_texture;     // 0xE0 PSInputTexture (stage 2: bits 16-19, stage 3: bits 20-23)
    uint32_t c0_mapping;        // 0xE4 PSC0Mapping: nibble per stage = D3D constant (0xF none)
    uint32_t c1_mapping;        // 0xE8 PSC1Mapping
    uint32_t final_constants;   // 0xEC PSFinalCombinerConstants: C0 nibble 0, C1 nibble 1,
                                //      0x100 = PS_GLOBALFLAGS_TEXMODE_ADJUST
} PonPshDef;
_Static_assert(sizeof(PonPshDef) == 0xF0, "PonPshDef layout");

// What is bound at a texture stage (selects the sampler type and, with
// TEXMODE_ADJUST, the texture mode).
enum { PON_TEX_NONE = 0, PON_TEX_2D = 1, PON_TEX_3D = 2, PON_TEX_CUBE = 3 };
// Per-stage flags.
enum {
    PON_TEXF_RECT = 1,        // linear (non-swizzled) format: coordinates are texels,
                              // multiplied by PonPshUniforms.texel_scale[stage]
    PON_TEXF_ALPHAKILL = 2,   // D3DTSS_ALPHAKILL: discard when the texel's alpha is 0
    PON_TEXF_DEPTH16 = 4,     // a D16 depth format: shadow compare (D3DRS_SHADOWFUNC)
    PON_TEXF_DEPTH24 = 8,     // a D24S8 depth format: shadow compare
};

typedef struct PonPshState {
    uint8_t tex_type[4];       // PON_TEX_* bound at stage i
    uint8_t tex_flags[4];      // PON_TEXF_*
    uint8_t alpha_test;        // D3DRS_ALPHATESTENABLE
    uint8_t alpha_func;        // D3DRS_ALPHAFUNC & 7 (D3DCMP_NEVER 0x200 -> 0 ... ALWAYS 0x207 -> 7)
    uint8_t fog_enable;        // D3DRS_FOGENABLE (only the default final combiner uses it)
    uint8_t specular_enable;   // D3DRS_SPECULARENABLE (the default final combiner adds v1)
    uint8_t depth_mode;        // PON_DEPTH_* (same as the vertex shader's)
    uint8_t shadow_func;       // D3DRS_SHADOWFUNC & 7
    uint8_t reserved[2];       // zero
} PonPshState;
_Static_assert(sizeof(PonPshState) == 16, "PonPshState layout");

typedef struct PonPshUniforms {   // = GLSL block PonPixel
    float c0[9][4];           // combiner C0 of stage 0-7, [8] = final combiner C0 (RGBA, 0..1)
    float c1[9][4];           // combiner C1 likewise
    float fog_color[4];       // D3DRS_FOGCOLOR as RGBA 0..1
    float alpha_ref[4];       // x = D3DRS_ALPHAREF (0..255)
    float bump_mat[4][4];     // [stage] = D3DTSS_BUMPENVMAT00, 01, 10, 11 (stages 1-3)
    float bump_lum[4][4];     // [stage] x = D3DTSS_BUMPENVLSCALE, y = BUMPENVLOFFSET
    float texel_scale[4][4];  // [stage] 1/width, 1/height, 1/depth of the Xbox texture
                              // (PON_TEXF_RECT stages; resolution-independent)
    float zclip[4];           // = PonVshUniforms.zclip
    float eye[4];             // eye vector (DOT_RFLCT_SPEC_CONST): set by pixel constant 0
    float depth_bias[4];      // x: added to the depth (depth units) in PON_DEPTH_W, where
                              // the shader writes gl_FragDepth and glPolygonOffset does not
                              // apply (D3DRS_ZBIAS / polygon offset); 0 otherwise
} PonPshUniforms;
_Static_assert(sizeof(PonPshUniforms) == 18 * 16 + 2 * 16 + 12 * 16 + 3 * 16, "PonPshUniforms layout");

// GLSL fragment shader for a combiner program. def NULL = the fixed-function
// default (pon_psh_def_fixed_function). malloc'd; NULL on error (logged).
char* pon_psh_to_glsl(const PonPshDef* def, const PonPshState* state, const char* name);

// Cache key: the combiner program (not its constant values) + the state.
uint64_t pon_psh_key(const PonPshDef* def, const PonPshState* state);

// The texture modes the program uses with this state (5 bits per stage, after
// TEXMODE_ADJUST), e.g. to know which stages sample: mode 0 = none.
uint32_t pon_psh_texture_modes(const PonPshDef* def, const PonPshState* state);

// Readable dump of a combiner program (debugging). malloc'd.
char* pon_psh_disassemble(const PonPshDef* def);

// D3D's combiner program for the default texture-stage states (what
// SetPixelShader(0) runs in this game): stage 0 colour = texture * diffuse,
// alpha = texture alpha; the default final combiner.
void pon_psh_def_fixed_function(PonPshDef* out);

// ---- pixel shader constants, exactly as XDK 5849 handles them ----
// D3DDevice_SetPixelShader(handle): the def's own constants become the combiner
// registers (stage C0/C1 = PSConstant0/1, final = PSFinalCombinerConstant0/1).
void pon_psh_uniforms_from_def(PonPshUniforms* u, const PonPshDef* def);
// D3DDevice_SetPixelShaderConstant(reg, v, 1): v is clamped to [0,1], rounded to
// 8 bits (D3DCOLOR) and written to every stage whose PSC0Mapping/PSC1Mapping
// nibble is reg, and to the final combiner's C0/C1 per PSFinalCombinerConstants;
// reg 0 also sets the eye vector (unclamped). For count > 1 call it per register.
void pon_psh_set_constant(PonPshUniforms* u, const PonPshDef* def, uint32_t reg, const float v[4]);
// The XDK's float -> D3DCOLOR conversion (min 1, max 0, * 255, round to nearest).
uint32_t pon_d3dcolor_from_float4(const float v[4]);
void pon_float4_from_d3dcolor(uint32_t argb, float out[4]);

// =====================================================================================
// OpenGL (shaders_gl.c; needs a current GL 4.1 core context)
// =====================================================================================

// Compiles and links; binds the uniform blocks to PON_UBO_VERTEX / PON_UBO_PIXEL
// and pon_tex<i> to texture unit i. 0 on failure (the GLSL and the info log are
// logged). Leaves the previous program bound.
unsigned pon_shader_link(const char* vs_glsl, const char* fs_glsl, const char* name);

// A cached program for (vertex program, pixel program): generates and links on
// the first use. Keys from pon_vsh_key / pon_psh_key (the renderer can compute
// them once per Load/Select/SetPixelShader/state change). def NULL = fixed
// function. 0 on failure (logged once per key pair).
unsigned pon_shader_program(uint64_t vkey, const uint32_t* program, uint32_t ninstr, const PonVshInfo* vinfo,
                            uint64_t pkey, const PonPshDef* def, const PonPshState* pstate);
// Deletes every cached program (context loss).
void pon_shader_cache_clear(void);
// The cache's sizes: vertex shaders, fragment shaders, programs (port/host/soak).
void pon_shader_cache_counts(unsigned* vs, unsigned* fs, unsigned* programs);

#ifdef __cplusplus
}
#endif
