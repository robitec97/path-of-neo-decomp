// SG_Shader_Screen.cpp - the full-screen shaders (sgShader_Screen and the
// classes derived from it), 0x001761C8-0x001766DD.
//
// File name: hypothesis. SG\Shaders has SG_Shader.cpp, SG_ShaderUtility.cpp and
// SG_Shader_Reflection.cpp (__FILE__ strings); this file's classes are the
// sgShader_Screen family (RTTI) and its programs use the data set
// "SG_Shader_Screen", hence SG\Shaders\SG_Shader_Screen.cpp. See
// docs/findings/SG_Shader_Screen.md.
//
// Slot 2 of every shader (declared vf02 in SU_DataSet_Registration.h) sets the
// device up for drawing with that shader: shader constants, cull mode.
#include "SU/SU_DataSet_Registration.h"

#include "SG/Shaders/SG_ShaderDevice.h"
#include "SG/Shaders/SG_ShaderPrograms.h"

// ---- externals ----------------------------------------------------------------------
// The compiler's array constructor helper (`eh vector constructor iterator`,
// __stdcall) and the folded empty constructor it is given (`mov eax, ecx`).
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
void EmptyCtor_000FA33B();
PON_REF(0x000FA33B, &EmptyCtor_000FA33B);

// ---- data -----------------------------------------------------------------------------
// .data: the programs (SG_ShaderPrograms.h) ...
#define SG_PROGRAM_DEFINE(addr, type, name, value) PON_DATA(addr) type name = value;
SG_SCREEN_PROGRAMS(SG_PROGRAM_DEFINE)

// ... and the constants of the filter / colour shaders.
struct sgVec2 {
    f32 x, y;
};
PON_DATA(0x002E2350) f32 g_sgFilterWeights[4] = {0.25f, 0.25f, 0.25f, 0.25f};
PON_DATA(0x002E2380) f32 g_sgScreenSaturation = 1.0f;
PON_DATA(0x002E2400) sgVec2 g_sgFilterOffsets[4] = {{-0.5f, -0.5f}, {0.5f, -0.5f}, {-0.5f, 0.5f}, {0.5f, 0.5f}};
PON_DATA(0x002E2420) f32 g_sgColourConvertConstant[4] = {1.0f, 1.0f, 1.0f, 1.0f};
PON_DATA(0x002E2430) f32 g_sgLuminanceWeights[3] = {0.299f, 0.587f, 0.114f};   // also read by 0x00159908
// .bss: the two colours of the SX colour control shader.
PON_DATA(0x00367D50) f32 g_sgSXColourA[4];
PON_DATA(0x00367D60) f32 g_sgSXColourB[4];

// A 4x4 block of shader constants (four 4-float registers). Its constructor runs
// the compiler's array constructor on four Vec4s whose (empty) constructor is
// out of line; hypothesis: the implicit constructor of a struct of four Vec4.
struct sgShaderConstants4 {
    f32 m[16];
    sgShaderConstants4();
};

// ---- fixtures ---------------------------------------------------------------------------
// The device (sgGraphicsDevice_Xbox vftable) at 0x4D000000: its viewport
// (+0xA4, slot 48 runs for real), its stage textures (+0x90, slot 43 runs) with
// sizes including ones >= 2^31 (unsigned conversions).
// PON_FIXTURE dev: poke=0x003282D8:0x4D000000 poke=0x4D000000:0x002AD89C
// PON_FIXTURE dev: poke=0x4D0000A4:float poke=0x4D0000A8:float poke=0x4D0000AC:float poke=0x4D0000B0:float
// PON_FIXTURE dev: poke=0x4D000094:0x4C100000 poke=0x4C100004:{640|0x80000001|0xFFFFFFFF|3|0x7FFFFFC1}
// PON_FIXTURE dev: poke=0x4C100008:{480|0x80000000|1|0xFFFFFF81|0x01000001}
// PON_FIXTURE dev: execute=0x00161C05,0x00038C0C,0x00160EC3
// D3D push buffer and constant tables: the constant setters run for real, so the
// constants are compared where they land (push buffer at 0x4C800000, the vertex
// constant shadow 0x0022ADA0, the D3D device at 0x4CA00000).
// PON_FIXTURE d3d: poke=0x0022BE60:0x4C800000 poke=0x0022BE64:0x4C900000
// PON_FIXTURE d3d: execute=0x00160E3F,0x0021F2F0,0x0021F3F0,0x00160E67,0x0021D570
// PON_FIXTURE d3d: poke=0x0022BE58:0x4CA00000 poke=0x4CA00000:0x4CB00000 poke=0x4CA00004:0x4CC00000
// PON_FIXTURE d3d: poke=0x4CA00784:0x4CD00000 poke=0x4CD00008:0x4CE00000

// ---- functions --------------------------------------------------------------------------

// The filter kernel: offset i (texels) of the four taps; marks the screen
// shaders' group changed.
// PON_TEST: args={0|1|2|3},ptr ret=void
PON_FUNC(0x001761C8) void sgShader_Filter_SetOffset(int i, const sgVec2* offset) {
    g_sgFilterOffsets[i] = *offset;
    g_sgScreenShaderGroup = 1;
}

// PON_TEST: args={0|1|2|3},float ret=void
PON_FUNC(0x001761EC) void sgShader_Filter_SetWeight(int i, float weight) {
    g_sgFilterWeights[i] = weight;
    g_sgScreenShaderGroup = 1;
}

// PON_TEST: args=float ret=void
PON_FUNC(0x0017620A) void sgShader_ScreenColorSaturation_SetSaturation(float saturation) {
    g_sgScreenSaturation = saturation;
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x00176219) void sgShader_Screen_SXColorControl_SetColourA(const f32* colour) {
    g_sgSXColourA[0] = colour[0];
    g_sgSXColourA[1] = colour[1];
    g_sgSXColourA[2] = colour[2];
    g_sgSXColourA[3] = colour[3];
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x00176251) void sgShader_Screen_SXColorControl_SetColourB(const f32* colour) {
    g_sgSXColourB[0] = colour[0];
    g_sgSXColourB[1] = colour[1];
    g_sgSXColourB[2] = colour[2];
    g_sgSXColourB[3] = colour[3];
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00176289) sgShader_Screen::sgShader_Screen() {}

// No culling; vertex constants 0-1 = (1, 0, 0, 0), (viewport right, bottom, 0, 0).
// The two values of GetScale_00160323 are not used.
// PON_TEST: conv=thiscall ret=void seeds=48 use=dev use=d3d
PON_FUNC(0x0017629B) void sgShader_Screen::vf02() {
    sgGraphicsDevice* device = g_sgGraphicsDevice_003282D8;
    device->SetCullMode(0);
    f32 scaleA, scaleB;
    device->GetScale_00160323(0, &scaleA, &scaleB);
    f32 c[8];
    c[0] = 1.0f;
    c[1] = 0.0f;
    c[2] = 0.0f;
    c[3] = 0.0f;
    sgRect viewport = device->GetViewport();
    c[4] = viewport.right;
    c[5] = viewport.bottom;
    c[6] = 0.0f;
    c[7] = 0.0f;
    device->SetVertexShaderConstant(0, c, 2);
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00176325) sgShader_NeovisionScreenCopy::sgShader_NeovisionScreenCopy() {}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00176337) sgShaderConstants4::sgShaderConstants4() {
    VectorConstructorIterator_00011087(m, 16, 4, (void*)&EmptyCtor_000FA33B);
}

// Pixel constant 0 = (1, 1, 1, 1).
// PON_TEST: conv=thiscall ret=void seeds=32 use=dev use=d3d
PON_FUNC(0x0017634D) void sgShader_ScreenColorConvert::vf02() {
    sgShader_Screen::vf02();
    g_sgGraphicsDevice_003282D8->SetPixelShaderConstant(0, g_sgColourConvertConstant, 1);
}

// Pixel constant 0 = (luminance weights, saturation).
// PON_TEST: conv=thiscall ret=void seeds=32 use=dev use=d3d poke=0x002E2380:float
PON_FUNC(0x0017636A) void sgShader_ScreenColorSaturation::vf02() {
    sgShader_Screen::vf02();
    f32 c[4];
    c[0] = g_sgLuminanceWeights[0];
    c[1] = g_sgLuminanceWeights[1];
    c[2] = g_sgLuminanceWeights[2];
    c[3] = g_sgScreenSaturation;
    g_sgGraphicsDevice_003282D8->SetPixelShaderConstant(0, c, 1);
}

// Vertex constants 2-3 = (viewport right, bottom, 1, 1), (stage 1 texture
// width, height, 1, 1).
// PON_TEST: conv=thiscall ret=void seeds=48 use=dev use=d3d
PON_FUNC(0x001763C1) void sgShader_Screen_DOF::vf02() {
    sgShader_Screen::vf02();
    sgGraphicsDevice* device = g_sgGraphicsDevice_003282D8;
    sgRect viewport = device->GetViewport();
    f32 c[8];
    c[0] = viewport.right;
    c[1] = viewport.bottom;
    c[2] = 1.0f;
    c[3] = 1.0f;
    sgTextureInfo* texture = device->GetTexture(1);
    c[4] = (f32)texture->width;
    c[5] = (f32)texture->height;
    c[6] = 1.0f;
    c[7] = 1.0f;
    device->SetVertexShaderConstant(2, c, 2);
}

// Slot 2 of sgShader_DepthMap, sgShader_Screen_NormalMap_Pass2 and
// sgShader_TechnicolorScreenCopy (one folded body): the screen setup only.
// PON_TEST: conv=thiscall ret=void seeds=8
PON_FUNC(0x00176463) void sgShader_DepthMap::vf02() {
    sgShader_Screen::vf02();
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00176468) sgShader_TechnicolorScreenCopy::sgShader_TechnicolorScreenCopy() {}

// Pixel constants 0-2 from the two colours A and B:
//   d = A - B / 2 per channel (RGB);
//   0: max(d, 0), 0;  1: -min(d, 0), 0;  2: (B + 1) / 4, 0.
// (max/min as `d > 0 ? d : 0` / `0 > d ? d : 0`: NaN gives 0.)
// PON_TEST: conv=thiscall ret=void seeds=96 use=dev use=d3d
// PON_TEST: poke=0x00367D50:float poke=0x00367D54:float poke=0x00367D58:{0x7FC00000|0x3F000000|0xBF000000}
// PON_TEST: poke=0x00367D60:float poke=0x00367D64:float poke=0x00367D68:float
PON_FUNC(0x0017647A) void sgShader_Screen_SXColorControl::vf02() {
    sgShader_Screen::vf02();
    f32 a[4], b[4];
    a[0] = g_sgSXColourA[0];
    a[1] = g_sgSXColourA[1];
    a[2] = g_sgSXColourA[2];
    a[3] = g_sgSXColourA[3];
    b[0] = g_sgSXColourB[0];
    b[1] = g_sgSXColourB[1];
    b[2] = g_sgSXColourB[2];
    b[3] = g_sgSXColourB[3];
    f32 dr = a[0] - b[0] * 0.5f;
    f32 dg = a[1] - b[1] * 0.5f;
    f32 db = a[2] - b[2] * 0.5f;
    f32 c[12];
    c[0] = dr > 0.0f ? dr : 0.0f;
    c[1] = dg > 0.0f ? dg : 0.0f;
    c[2] = db > 0.0f ? db : 0.0f;
    c[3] = 0.0f;
    c[4] = 0.0f - (0.0f > dr ? dr : 0.0f);
    c[5] = 0.0f - (0.0f > dg ? dg : 0.0f);
    c[6] = 0.0f - (0.0f > db ? db : 0.0f);
    c[7] = 0.0f;
    c[8] = (b[0] + 1.0f) * 0.25f;
    c[9] = (b[1] + 1.0f) * 0.25f;
    c[10] = (b[2] + 1.0f) * 0.25f;
    c[11] = 0.0f;
    g_sgGraphicsDevice_003282D8->SetPixelShaderConstant(0, c, 3);
}

// Vertex constants 2-5 = the four tap offsets (x, y, 0, 0); pixel constants 0-3
// = the four weights, each replicated to all four channels.
// PON_TEST: conv=thiscall ret=void seeds=48 use=dev use=d3d
// PON_TEST: poke=0x002E2400:float poke=0x002E2414:float poke=0x002E2418:float poke=0x002E241C:float
// PON_TEST: poke=0x002E2350:float poke=0x002E235C:float
PON_FUNC(0x001765D2) void sgShader_Filter::vf02() {
    sgShader_Screen::vf02();
    sgShaderConstants4 offsets;
    sgGraphicsDevice* device = g_sgGraphicsDevice_003282D8;
    offsets.m[0] = g_sgFilterOffsets[0].x;
    offsets.m[1] = g_sgFilterOffsets[0].y;
    offsets.m[2] = 0.0f;
    offsets.m[3] = 0.0f;
    offsets.m[4] = g_sgFilterOffsets[1].x;
    offsets.m[5] = g_sgFilterOffsets[1].y;
    offsets.m[6] = 0.0f;
    offsets.m[7] = 0.0f;
    offsets.m[8] = g_sgFilterOffsets[2].x;
    offsets.m[9] = g_sgFilterOffsets[2].y;
    offsets.m[10] = 0.0f;
    offsets.m[11] = 0.0f;
    offsets.m[12] = g_sgFilterOffsets[3].x;
    offsets.m[13] = g_sgFilterOffsets[3].y;
    offsets.m[14] = 0.0f;
    offsets.m[15] = 0.0f;
    device->SetVertexShaderConstant(2, offsets.m, 4);
    sgShaderConstants4 weights;
    for (int i = 0; i < 4; i++) {
        f32 w = g_sgFilterWeights[i];
        weights.m[i * 4 + 0] = w;
        weights.m[i * 4 + 1] = w;
        weights.m[i * 4 + 2] = w;
        weights.m[i * 4 + 3] = w;
    }
    device->SetPixelShaderConstant(0, weights.m, 4);
}
