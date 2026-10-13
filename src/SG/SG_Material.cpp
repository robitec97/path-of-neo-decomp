// SG_Material.cpp - scene-graph materials (0x0017841E-0x0017A783).
// See SG_Material.h and docs/findings/SG_Material.md for what is known and
// what is hypothesis. The functions are in link order.
#include "SG_Material.h"

#include "unknown/GamePointers.h"

// Tracked allocation (SXAlloc.cpp, 0x00046D5B). MSVC 7.1 null-checks the result
// of every new-expression; `throw()` makes clang do the same.
void* operator new(unsigned int size, const char* file, int line) throw();

static const char kFile[] = "Z:\\M3\\Code\\SG\\SG_Material.cpp";

// =====================================================================================
// Externals
// =====================================================================================
PON_REF(0x000A896F, &SX3Material::GetLayer_000A896F);
PON_REF(0x000A8AE7, &SX3Material::HasLayerFlag_000A8AE7);
PON_REF(0x000A895E, &SX3Material::GetProp_000A895E);
PON_REF(0x000A8B99, &SX3Material::GetLayerTexture_000A8B99);
PON_REF(0x000A889C, &SX3MaterialProp::GetType_000A889C);
PON_REF(0x000A889F, &SX3MaterialProp::GetValue_000A889F);

// The graphics device (SG_GraphicsDevice.cpp; the object is an
// sgGraphicsDevice_Xbox, vftable 0x002AD89C). Slot names come from what the Xbox
// implementation does (render state / texture stage state numbers, XDK enum
// values: hypotheses); SetPixelBlendMode from its RimTrace message.
class sgGraphicsDevice {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void SetCullMode(int mode);                   // 0x0C: RS 0x93 = 0 / 0x900 / 0x901
    virtual void vf04();
    virtual void SetZFunc(int func);                      // 0x14: RS 0x39
    virtual void SetZWriteEnable(u8 enable);              // 0x18: RS 0x40
    virtual void SetZEnable(u8 enable);                   // 0x1C: RS 0x8F
    virtual void vf08();
    virtual void SetPixelBlendMode(int mode);             // 0x24
    virtual void SetAlphaTestEnable(u8 enable);           // 0x28: RS 0x3C
    virtual void SetAlphaRef(float ref);                  // 0x2C: RS 0x3D
    virtual void SetAlphaFunc(int func);                  // 0x30: RS 0x3A
    virtual void vf0D();
    virtual void vf0E();
    virtual void vf0F();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void vf14();
    virtual void vf15();
    virtual void vf16();
    virtual void vf17();
    virtual void vf18();
    virtual void vf19();
    virtual void vf1A();
    virtual void vf1B();
    virtual void vf1C();
    virtual void vf1D();
    virtual void vf1E();
    virtual void vf1F();
    virtual void SetVertexShader(u32 handle, int constants);   // 0x80 (second argument unused on Xbox)
    virtual void vf21();
    virtual void vf22();
    virtual void vf23();
    virtual void vf24();
    virtual void SetStreamSource(int stream, void* buffer);     // 0x94
    virtual void SetTextureAddress(int stage, int u, int v);   // 0x98: TSS 0, 1, 2
    virtual void SetTextureFilter(int stage, int filter);      // 0x9C: TSS 3, 4, 5
    virtual void SetMipLodBias(int stage, float bias);          // 0xA0: TSS 6
    virtual void SetMaxMipLevel(int stage, int level);          // 0xA4: TSS 7
    virtual void SetTexture(int stage, sgTexture* texture);     // 0xA8
    virtual void vf2B();
    virtual void vf2C();
    virtual void vf2D();
    virtual void vf2E();
    virtual void vf2F();
    virtual void vf30();
    virtual void vf31();
    virtual void vf32();
    virtual void vf33();
    virtual void vf34();
    virtual void vf35(int value);                         // 0xD4
};
extern sgGraphicsDevice* g_sgGraphicsDevice_003282D8;
PON_REF(0x003282D8, &g_sgGraphicsDevice_003282D8);

// sgRenderList (SG_RenderList.cpp, vftable 0x002ADDE8): slot 7 adds an entry.
class sgRenderList {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void Add(u32 key, u32 value, void* object);   // 0x00168829 (key: 16 bits)
};

// sgDisplay (SG_Display.cpp).
struct sgDisplayPassState {
    u8 m_00[4];
    u8 done;                   // 0x04
};
class sgDisplay {
public:
    sgRenderList* GetRenderList_0015F39B(int list);
    sgDisplayPassState* GetPassState_0015F3A6();
    int GetPass_0015F3AC();
};
PON_REF(0x0015F39B, &sgDisplay::GetRenderList_0015F39B);
PON_REF(0x0015F3A6, &sgDisplay::GetPassState_0015F3A6);
PON_REF(0x0015F3AC, &sgDisplay::GetPass_0015F3AC);
sgDisplay* sgGetDisplay_0015F1CC();
PON_REF(0x0015F1CC, &sgGetDisplay_0015F1CC);

// A render surface (slot 2 returns its texture) and the textures' size fields.
class sgRenderSurface {
public:
    virtual void vf00();
    virtual void vf01();
    virtual sgTexture* GetTexture();
};
struct sgTextureSize {
    void* vptr;
    u32 width;                 // 0x04
    u32 height;                // 0x08
};

// The display object at 0x003126A8 (MG_Display.cpp).
class mgDisplay {
public:
    sgRenderSurface* GetScreenSurface_00157CF1();         // +0x2AF60
    sgTexture* GetCubeMap_00157CF8();                     // +0x2AF94 ? its +4 : NULL
};
PON_REF(0x00157CF1, &mgDisplay::GetScreenSurface_00157CF1);
PON_REF(0x00157CF8, &mgDisplay::GetCubeMap_00157CF8);
extern mgDisplay* g_mgDisplay_003126A8;
PON_REF(0x003126A8, &g_mgDisplay_003126A8);

// The object at 0x00367D0C: its +0x14 is the specular texture.
class sgSpecularSource {
public:
    sgTexture* GetTexture_00162F13();
};
PON_REF(0x00162F13, &sgSpecularSource::GetTexture_00162F13);
extern sgSpecularSource* g_sgSpecularSource_00367D0C;
PON_REF(0x00367D0C, &g_sgSpecularSource_00367D0C);

// Render list state (SG_RenderList.cpp): skinning (+0x24 bones) and shadows.
struct sgSkinInfo {
    u8 m_00[0x24];
    s32 bones;                 // 0x24
    f32 m_28;                  // 0x28
};
sgSkinInfo* sgGetSkinInfo_001687B0();
PON_REF(0x001687B0, &sgGetSkinInfo_001687B0);
class sgShadowInfo {
public:
    u8 IsReceiver_00168C9C();                 // +0x1C == 0
    sgRenderSurface* GetSurface_00168C88();
    x87 GetIntensity_00168DDD();              // fld
};
PON_REF(0x00168C9C, &sgShadowInfo::IsReceiver_00168C9C);
PON_REF(0x00168C88, &sgShadowInfo::GetSurface_00168C88);
PON_REF(0x00168DDD, &sgShadowInfo::GetIntensity_00168DDD);
sgShadowInfo* sgGetShadowInfo_001689CE();
PON_REF(0x001689CE, &sgGetShadowInfo_001689CE);

// sgShaderManager_Xbox at 0x0036788C (vftable 0x002AEBE0); 0x00160E08 on the object
// at 0x0032C568 sets what slot 11 returns (as sgGraphicsDevice_Xbox::SetVertexShader does).
class sgShaderManager {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual void vf07();
    virtual void vf08();
    virtual void vf09();
    virtual void vf0A();
    virtual u32 GetVertexShader(u32 handle);   // 0x2C
};
extern sgShaderManager* g_sgShaderManager_0036788C;
PON_REF(0x0036788C, &g_sgShaderManager_0036788C);
class sgShaderTarget {
public:
    void SetVertexShader_00160E08(u32 shader);
};
PON_REF(0x00160E08, &sgShaderTarget::SetVertexShader_00160E08);
extern sgShaderTarget* g_sgShaderTarget_0032C568;
PON_REF(0x0032C568, &g_sgShaderTarget_0032C568);

// Shader utility functions (SG\Shaders): constants and per-object state.
void sgShader_SetConstant_0017355C(int reg, const f32* value);
PON_REF(0x0017355C, &sgShader_SetConstant_0017355C);
void sgShader_SetColour_0017358D(const f32* colour);
PON_REF(0x0017358D, &sgShader_SetColour_0017358D);
void sgShader_SetObject_001735D7(void* object);            // stores 0x0036789C
PON_REF(0x001735D7, &sgShader_SetObject_001735D7);
void sgShader_SetObject_001735E1(void* object);            // stores 0x00367898
PON_REF(0x001735E1, &sgShader_SetObject_001735E1);
void sgShader_SetMotionObject_001743E6(void* object);
PON_REF(0x001743E6, &sgShader_SetMotionObject_001743E6);
void sgShader_SetObjectMatrix_0017685F(void* matrix);      // copies and transposes into 0x00367DA0
PON_REF(0x0017685F, &sgShader_SetObjectMatrix_0017685F);
void sgShader_SetColourA_001767C4(const f32* colour);
PON_REF(0x001767C4, &sgShader_SetColourA_001767C4);
void sgShader_SetColourB_001767FC(const f32* colour);
PON_REF(0x001767FC, &sgShader_SetColourB_001767FC);
void sgShader_Update_001772A5();
PON_REF(0x001772A5, &sgShader_Update_001772A5);
void sgShader_SetFade_001768AD(float fade);
PON_REF(0x001768AD, &sgShader_SetFade_001768AD);
void sgShader_SetFadeB_0017689E(float value);
PON_REF(0x0017689E, &sgShader_SetFadeB_0017689E);

// SG_Display.cpp: tests of global state.
u8 sgIsShadowPass_0015D6C4();             // 0x00326F50 > 0x002E12A8
PON_REF(0x0015D6C4, &sgIsShadowPass_0015D6C4);
u8 sgIsShadowPass2_0015EB76();
PON_REF(0x0015EB76, &sgIsShadowPass2_0015EB76);
x87 sgGetTime_0015E5DD();                 // returns ST0 unrounded
PON_REF(0x0015E5DD, &sgGetTime_0015E5DD);
// SG_GraphicsDevice.cpp: a debug message (jmp to the folded empty function).
void sgDebugMessage_001604AE(int id, const char* text);
PON_REF(0x001604AE, &sgDebugMessage_001604AE);

// D3D8 (XDK, WINAPI).
extern "C" void __stdcall D3DDevice_SetVertexDataColor(int Register, u32 Color);
PON_REF(0x00220460, &D3DDevice_SetVertexDataColor);

// Colours (SU maths): RGB <-> HSV conversions returning through a hidden pointer.
struct sgColour {
    f32 r, g, b, a;
    sgColour& Assign_00038C0C(const sgColour& other);   // operator=
};
struct sgHSV {
    f32 h, s, v;
};
sgHSV* sgColour_ToHSV_0010FF00(sgHSV* result, sgColour colour);
PON_REF(0x0010FF00, &sgColour_ToHSV_0010FF00);
sgColour* sgColour_FromHSV_0010FDBD(sgColour* result, sgHSV hsv);
PON_REF(0x0010FDBD, &sgColour_FromHSV_0010FDBD);
PON_REF(0x00038C0C, &sgColour::Assign_00038C0C);
x87 sgWrap_00110024(float value, float range);          // value - floor(value / range) * range
PON_REF(0x00110024, &sgWrap_00110024);

// The actor fields read here (SX2Actor, ActorSystem).
struct sgMaterialActor {
    u8 IsPlayer_000AF083();                 // this == gamepointers->playerActor
    u8 m_000[0x8A];
    u8 m_08A;                  // 0x08A: bit 1 tested by IsGhosted
    u8 m_08B[0x130 - 0x8B];
    f32 m_130;                 // 0x130
    f32 m_134;                 // 0x134
    u8 m_138[4];
    f32 m_13C;                 // 0x13C
    u8 m_140[0x16C - 0x140];
    u8* m_16C;                 // 0x16C: brain; its byte 0xB1 bit 7 is tested
    u8 m_170[0x3C0 - 0x170];
    f32 health;                // 0x3C0 (hypothesis)
    f32 maxHealth;             // 0x3C4 (hypothesis)
    u8 m_3C8[0x4E8 - 0x3C8];
    u32 m_4E8;                 // 0x4E8: low 4 bits select the colour set
};
PON_REF(0x000AF083, &sgMaterialActor::IsPlayer_000AF083);
PON_OFFSET(sgMaterialActor, m_4E8, 0x4E8);

// An object filed by the background material: flags at +0x50.
struct sgRenderObjectView {
    u8 m_00[0x50];
    u32 flags;
};

// Shader programs of the SG shader classes (.data of SG\Shaders; filled in by
// 0x00175846): {handle (0xFFFFB000 until loaded), data set name, vertex shader
// name, ...}. Only the handle is used here; named after their data set.
struct sgShaderProgram {
    u32 handle;
};
#define SG_SHADER_PROGRAM(addr, name) \
    extern sgShaderProgram name;      \
    PON_REF(addr, &name);
SG_SHADER_PROGRAM(0x002E1DB4, g_sgsBackground_DOF)
SG_SHADER_PROGRAM(0x002E1DD4, g_sgsBackground_Lit)
SG_SHADER_PROGRAM(0x002E1DE0, g_sgsBackground_NM_Pass0)
SG_SHADER_PROGRAM(0x002E1DEC, g_sgsBackground_NM_Pass1)
SG_SHADER_PROGRAM(0x002E1DF8, g_sgsBackground_NM_Specular)
SG_SHADER_PROGRAM(0x002E1E08, g_sgsBackground_Unlit)
SG_SHADER_PROGRAM(0x002E1E14, g_sgsBackground_ShadowCaster)
SG_SHADER_PROGRAM(0x002E1E20, g_sgsBackground_ShadowReceiver)
SG_SHADER_PROGRAM(0x002E1FD8, g_sgsMultiply4X)
SG_SHADER_PROGRAM(0x002E2090, g_sgsMotionVector)
SG_SHADER_PROGRAM(0x002E210C, g_sgsParticle)
SG_SHADER_PROGRAM(0x002E2308, g_sgsScreen)
SG_SHADER_PROGRAM(0x002E24C0, g_sgs1Bone_DOF)
SG_SHADER_PROGRAM(0x002E24CC, g_sgs2Bone_DOF)
SG_SHADER_PROGRAM(0x002E24D8, g_sgs4Bone_DOF)
SG_SHADER_PROGRAM(0x002E2508, g_sgs1BoneLit)
SG_SHADER_PROGRAM(0x002E2514, g_sgs2BoneLit)
SG_SHADER_PROGRAM(0x002E2520, g_sgs4BoneLit)
SG_SHADER_PROGRAM(0x002E2550, g_sgs1BoneUnlit)
SG_SHADER_PROGRAM(0x002E255C, g_sgs2BoneUnlit)
SG_SHADER_PROGRAM(0x002E2568, g_sgs4BoneUnlit)
SG_SHADER_PROGRAM(0x002E2574, g_sgs1Bone_ShadowReceiver)
SG_SHADER_PROGRAM(0x002E2580, g_sgs2Bone_ShadowReceiver)
SG_SHADER_PROGRAM(0x002E258C, g_sgs4Bone_ShadowReceiver)
SG_SHADER_PROGRAM(0x002E2598, g_sgs1BoneCodevision)
SG_SHADER_PROGRAM(0x002E25A8, g_sgs2BoneCodevision)
SG_SHADER_PROGRAM(0x002E25B4, g_sgs4BoneCodevision)
SG_SHADER_PROGRAM(0x002E25E4, g_sgs1Bone_NM_Pass0)
SG_SHADER_PROGRAM(0x002E25F0, g_sgs2Bone_NM_Pass0)
SG_SHADER_PROGRAM(0x002E25FC, g_sgs4Bone_NM_Pass0)
SG_SHADER_PROGRAM(0x002E2608, g_sgs1Bone_NM_Pass1)
SG_SHADER_PROGRAM(0x002E2614, g_sgs2Bone_NM_Pass1)
SG_SHADER_PROGRAM(0x002E2620, g_sgs4Bone_NM_Pass1)
SG_SHADER_PROGRAM(0x002E262C, g_sgs1Bone_NM_Pass2)
SG_SHADER_PROGRAM(0x002E2638, g_sgs2Bone_NM_Pass2)
SG_SHADER_PROGRAM(0x002E2644, g_sgs4Bone_NM_Pass2)
SG_SHADER_PROGRAM(0x002E265C, g_sgs1Bone_Ghosted)
SG_SHADER_PROGRAM(0x002E266C, g_sgs2Bone_Ghosted)
SG_SHADER_PROGRAM(0x002E2678, g_sgs4Bone_Ghosted)
SG_SHADER_PROGRAM(0x002E2684, g_sgs1Bone_Possession)
SG_SHADER_PROGRAM(0x002E2698, g_sgs2Bone_Possession)
SG_SHADER_PROGRAM(0x002E26A4, g_sgs4Bone_Possession)

// Globals of other files.
extern f32 g_sgLodBias_0031267C;               // added to every layer's LOD bias
PON_REF(0x0031267C, &g_sgLodBias_0031267C);
extern u8 g_sgPass15Skip_00312686;             // pass 15: mark the pass done instead
PON_REF(0x00312686, &g_sgPass15Skip_00312686);
extern s32 g_sgNormalMapPass_003126AC;         // 0, 1, 2: normal map sub-pass
PON_REF(0x003126AC, &g_sgNormalMapPass_003126AC);
extern sgTexture* g_sgCodevisionTexture_00312674;
PON_REF(0x00312674, &g_sgCodevisionTexture_00312674);
extern f32 g_sgListFade_0033EA48;              // value for lists 0x0D / 0x13
PON_REF(0x0033EA48, &g_sgListFade_0033EA48);
extern s32 g_sgFlatPass_0034B1E8;              // while set, objects go to list 0x13 only
PON_REF(0x0034B1E8, &g_sgFlatPass_0034B1E8);
extern u8 g_sgNoShadowLists_0034B1EC;
PON_REF(0x0034B1EC, &g_sgNoShadowLists_0034B1EC);
extern void* g_sgCurrentObject_0036789C;       // set by sgShader_SetObject_001735D7
PON_REF(0x0036789C, &g_sgCurrentObject_0036789C);
extern f32 g_sgShaderColour_00367D90[4];       // a shader colour constant
PON_REF(0x00367D90, &g_sgShaderColour_00367D90);
extern const f32 g_sgWhite_002D6F40[4];        // (1, 1, 1, 1)
PON_REF(0x002D6F40, &g_sgWhite_002D6F40);
extern const f32 g_sgBlack_002D6F50[4];        // (0, 0, 0, 1)? only passed on
PON_REF(0x002D6F50, &g_sgBlack_002D6F50);
extern const f32 g_sgColour_002D6F80[4];       // (0, 0, 1, 1)
PON_REF(0x002D6F80, &g_sgColour_002D6F80);
extern u8 g_sgNormalMapNoSpecular_002E1098;
PON_REF(0x002E1098, &g_sgNormalMapNoSpecular_002E1098);
extern s32 g_sgParticleState_002E173C;         // reset to -1 by the particle material
PON_REF(0x002E173C, &g_sgParticleState_002E173C);

// =====================================================================================
// Data of this file
// =====================================================================================
// .data (initialised; values of the image)
PON_DATA(0x002E27DC) f32 g_sgSpecularDefaultC = 2.0f;
PON_DATA(0x002E27E0) f32 g_sgSpecularDefaultA = 0.15f;
PON_DATA(0x002E27E4) f32 g_sgSpecularDefaultB = 0.5f;
PON_DATA(0x002E2804) f32 g_sgMaterialAlphaRef = 0.0117647061f;   // 3/255
PON_DATA(0x002E2878) f32 g_sgColourPassScale = 1.0f;
PON_DATA(0x002E287C) f32 g_sgColourPassDim = 0.3f;
PON_DATA(0x002E2880) f32 g_sgFadeMin = 0.4f;
PON_DATA(0x002E28A8) u32 g_sgNoShadowListMask = 0x1A;
PON_DATA(0x002E2944) u8 g_sgMaterialColourPassFirst = 1;
// Actor colours by colour set (actor+0x4E8 & 0xF: 2, 3, other), bright / normal.
PON_DATA(0x002E2964) sgColour g_sgActorColour2Bright = {0.90196079f, 0.294117659f, 0.0980392173f, 1.0f};
PON_DATA(0x002E2974) sgColour g_sgActorColour3Bright = {0.2f, 0.85f, 0.6f, 1.0f};
PON_DATA(0x002E2984) sgColour g_sgActorColourBright = {0.7f, 0.5f, 0.4f, 1.0f};
PON_DATA(0x002E2994) sgColour g_sgActorColour2 = {0.90196079f, 0.294117659f, 0.0980392173f, 1.0f};
PON_DATA(0x002E29A4) sgColour g_sgActorColour3 = {0.4f, 0.8f, 0.75f, 1.0f};
PON_DATA(0x002E29B4) sgColour g_sgActorColour = {0.968627453f, 0.784313738f, 0.176470593f, 1.0f};
PON_DATA(0x002E29C4) f32 g_sgCodevisionScale = 0.44f;
PON_DATA(0x002E29C8) f32 g_sgSkinColourPassScale = 0.8f;
PON_DATA(0x002E29CC) f32 g_sgPlayerValueScale = 0.6f;
PON_DATA(0x002E29D0) f32 g_sgPlayerSaturation = 0.5f;
PON_DATA(0x002E29D4) f32 g_sgActorValueScale = 0.4f;
PON_DATA(0x002E29D8) f32 g_sgActorSaturation = 0.2f;
PON_DATA(0x002E29DC) f32 g_sgTeam1HueShift = 50.0f;
PON_DATA(0x002E29E0) f32 g_sgTeam1SaturationShift = 0.2f;
PON_DATA(0x002E2A06) u8 g_sgGhostZEnable = 1;
PON_DATA(0x002E2A08) s32 g_sgGhostBlendMode = 1;
PON_DATA(0x002E2A0C) f32 g_sgGhostAlphaRef = 0.1f;
PON_DATA(0x002E2A10) u8 g_sgGhostAlphaTest = 1;
PON_DATA(0x002E2A14) f32 g_sgCodevisionColourScale = 0.7f;
PON_DATA(0x002E2A18) f32 g_sgShadowMinFade = 0.0235294122f;   // 6/255
PON_DATA(0x002E2A1C) f32 g_sgSpecularMinA = 0.001f;
PON_DATA(0x002E2A20) f32 g_sgSpecularMinB = 0.001f;
PON_DATA(0x002E2A24) f32 g_sgPass9Scale = 0.8f;
// .bss
PON_DATA(0x00374E68) f32 g_sgMaterialTexOffset;
PON_DATA(0x00374E6C) f32 g_sgMaterialTexScale;
PON_DATA(0x00374E70) f32 g_sgSpecularC;
PON_DATA(0x00374E74) f32 g_sgSpecularB;
PON_DATA(0x00374E78) f32 g_sgSpecularA;
PON_DATA(0x00374E7C) s32 g_sgBackgroundVSConstants;            // never written here
PON_DATA(0x00374E80) f32 g_sgColourPassColour[4];               // function-local static of ApplyColourPass
PON_DATA(0x00374E90) u32 g_sgColourPassColourGuard;             // its initialisation guard
PON_DATA(0x00374E98) s32 g_sgSkeletonVSConstants;              // never written here
PON_DATA(0x00374E9C) u8 g_sgMaterialPossessionPass;
PON_DATA(0x00374EA0) sgMaterialActor* g_sgMaterialActor;
PON_DATA(0x00374EA4) u32 g_sgMaterialSkinA;
PON_DATA(0x00374EA8) u32 g_sgMaterialSkinB;
PON_DATA(0x00374EAC) s32 g_sgSkinnedObjectCount;
PON_DATA(0x00374EB0) sgSkinnedObject g_sgSkinnedObjects[1024];
PON_DATA(0x00377EB0) u8 g_sgGhostZWrite;

// Every program with three bone-count variants: 2 bones, 3 or 4 bones, else 1.
static inline u32 SelectByBones(int bones, const sgShaderProgram& one, const sgShaderProgram& two,
                                const sgShaderProgram& four) {
    if (bones == 2)
        return two.handle;
    if (bones > 2 && bones <= 4)
        return four.handle;
    return one.handle;
}

// =====================================================================================
// Test fixtures
// =====================================================================================
// "dev": the device pointer (0x003282D8) -> 0x4D000000 with the sgGraphicsDevice_Xbox
// vftable, so device calls reach the real slots (stubbed, with their `ret N`).
// PON_FIXTURE dev: poke=0x003282D8:0x4D000000 poke=0x4D000000:0x002AD89C use=shaders
// "shaders": distinct handles in every shader program used here (in the image
// they are all 0xFFFFB000 until the shaders are loaded).
// PON_FIXTURE shaders: poke=0x002E1DB4:0x5A2E1DB4 poke=0x002E1DD4:0x5A2E1DD4 poke=0x002E1DE0:0x5A2E1DE0 poke=0x002E1DEC:0x5A2E1DEC poke=0x002E1DF8:0x5A2E1DF8
// PON_FIXTURE shaders: poke=0x002E1E08:0x5A2E1E08 poke=0x002E1E14:0x5A2E1E14 poke=0x002E1E20:0x5A2E1E20 poke=0x002E1FD8:0x5A2E1FD8 poke=0x002E2090:0x5A2E2090
// PON_FIXTURE shaders: poke=0x002E210C:0x5A2E210C poke=0x002E2308:0x5A2E2308 poke=0x002E24C0:0x5A2E24C0 poke=0x002E24CC:0x5A2E24CC poke=0x002E24D8:0x5A2E24D8
// PON_FIXTURE shaders: poke=0x002E2508:0x5A2E2508 poke=0x002E2514:0x5A2E2514 poke=0x002E2520:0x5A2E2520 poke=0x002E2550:0x5A2E2550 poke=0x002E255C:0x5A2E255C
// PON_FIXTURE shaders: poke=0x002E2568:0x5A2E2568 poke=0x002E2574:0x5A2E2574 poke=0x002E2580:0x5A2E2580 poke=0x002E258C:0x5A2E258C poke=0x002E2598:0x5A2E2598
// PON_FIXTURE shaders: poke=0x002E25A8:0x5A2E25A8 poke=0x002E25B4:0x5A2E25B4 poke=0x002E25E4:0x5A2E25E4 poke=0x002E25F0:0x5A2E25F0 poke=0x002E25FC:0x5A2E25FC
// PON_FIXTURE shaders: poke=0x002E2608:0x5A2E2608 poke=0x002E2614:0x5A2E2614 poke=0x002E2620:0x5A2E2620 poke=0x002E262C:0x5A2E262C poke=0x002E2638:0x5A2E2638
// PON_FIXTURE shaders: poke=0x002E2644:0x5A2E2644 poke=0x002E265C:0x5A2E265C poke=0x002E266C:0x5A2E266C poke=0x002E2678:0x5A2E2678 poke=0x002E2684:0x5A2E2684
// PON_FIXTURE shaders: poke=0x002E2698:0x5A2E2698 poke=0x002E26A4:0x5A2E26A4
// "consts": the shader constant setters copy their vector into globals; they
// run for real so the values passed through local arrays are compared.
// PON_FIXTURE consts: execute=0x0017355C,0x0017358D,0x001733F8,0x001767C4,0x001767FC
// "fade": the drawn actor (0x4A100000) with fields giving fades of 0, 1/128, 1/64,
// 0.78, clamped 1, negative and NaN; sgMaterial_GetActorFade runs for real.
// PON_FIXTURE fade: poke=0x00374EA0:0x4A100000 poke=0x4A10013C:{0|0x3F800000|0x42C80000|0x7FC00000|0x3C000000|0x41000000}
// PON_FIXTURE fade: poke=0x4A100134:{0x3F800000|0x40000000|0x3E000000|0xBF800000} execute=0x001799B1
// "actorcolour": what the stub of sgMaterial_GetActorColour writes into the colour
// (one value per call and kind: the components get different kinds).
// PON_FIXTURE actorcolour: out=0x001797D6:1:float out=0x001797D6:1@4:{0x3F000000|0x3E800000|0x3F400000|0x3DCCCCCD}
// PON_FIXTURE actorcolour: out=0x001797D6:1@8:{0x3F800000|0x3F333333|0x3E4CCCCD} out=0x001797D6:1@12:{0x3F800000|0|0x3F000000}
// "sx3": `this` (0x4F000100) wraps the SX3Material at 0x4E000000 with 0-3 layers
// (0x4E100000...), each with per-seed flags (+0x20), mode (+0x40), texture (+0x5C).
// The accessors run for real.
// PON_FIXTURE sx3: poke=0x4F000108:0x4E000000 poke=0x4E000054:{0|1|2|3|3}
// PON_FIXTURE sx3: poke=0x4E0000C0:0x4E100000 poke=0x4E0000C4:0x4E200000 poke=0x4E0000C8:{0x4E300000|0}
// PON_FIXTURE sx3: poke=0x4E100020:{0|0x40|0x100|0x400|0x500|0x1000|0x80} poke=0x4E200020:{0|0x40|0x100|0x400|0x540}
// PON_FIXTURE sx3: poke=0x4E300020:{0|0x100|0x400|0x5C0}
// PON_FIXTURE sx3: poke=0x4E10005C:0x4B100000 poke=0x4E20005C:0x4B200000 poke=0x4E30005C:0x4B300000
// PON_FIXTURE sx3: execute=0x000A896F,0x000A8AE7,0x000A895E,0x000A8B99,0x000A889C,0x000A889F
// "display": the display's render lists all resolve to one list object (0x4C000000)
// with the sgRenderList vftable; the pass comes from the stub of 0x0015F3AC.
// PON_FIXTURE display: stub=0x0015F39B:0x4C000000 poke=0x4C000000:0x002ADDE8
// "props": property 0 of the material (type and values).
// PON_FIXTURE props: poke=0x4E0000D0:{0x21|0x21|0x22|0x24|0} poke=0x4E0000D4:{0x3F000000|0x3A000000|0|0xBF800000}
// PON_FIXTURE props: poke=0x4E0000D8:0x3E800000 poke=0x4E0000DC:{0x40000000|0x38D1B717} poke=0x4E0000E0:0x3F800000

// =====================================================================================
// Functions
// =====================================================================================

// Layer `layer`'s flags, mode bits and alpha; layer 0 takes its flags and
// alpha from the material and the low three mode bits from material->mode.
// PON_TEST: args=ptr,ptr,ptr,ptr,{0|0|1|2} ret=void stub=0x000A896F:{0|0x4E100000}
// PON_TEST: poke=0x4E100040:int poke=0x4E100020:int poke=0x4E100064:float poke=0x40300130:int
PON_FUNC(0x0017841E) void sgMaterial_GetLayerParams(u32* flags, u32* mode, f32* alpha, SX3Material* material,
                                                     int layer) {
    *flags = 0;
    *mode = 0;
    *alpha = 0.0f;
    SX3MaterialLayer* l = material->GetLayer_000A896F(layer);
    if (layer == 0) {
        *mode = ((l->mode ^ material->mode) & 7) ^ l->mode;
        *flags = material->flags;
        *alpha = material->alpha;
    } else {
        if (l == NULL)
            return;
        *mode = l->mode;
        *flags = l->flags;
        *alpha = l->alpha;
    }
}

// Flag 8: no depth writes.
// PON_TEST: args={0|8|9|0xFFFFFFF7|0xFFFFFFFF} ret=void use=dev
PON_FUNC(0x00178480) void sgMaterial_SetZWrite(u32 flags) {
    g_sgGraphicsDevice_003282D8->SetZWriteEnable((flags & 8) == 0);
}

// Resets the device and sets stage 0 up for one layer of the material: texture,
// LOD bias, depth writes, blending (mode 2: blend 5, mode 4: blend 1, flag 4:
// alpha test), texture offset/scale (mode 0x40: offset alpha or 1 - alpha,
// 0x80: mirrored), culling (flag 1).
// PON_TEST: args=ptr,{0|1|2} ret=void seeds=128 use=dev stub=0x000A896F:0x4E100000
// PON_TEST: poke=0x40000154:{0|0|1|3} poke=0x4E10005C:0x4B000000 poke=0x4E100060:{0|-3|7}
// PON_TEST: out=0x0017841E:0:{0|1|4|5|8|0xD} out=0x0017841E:1:{0|2|4|6|8|0xA|0x10|0x20|0x40|0xC0|0x80|0x48}
// PON_TEST: out=0x0017841E:2:float poke=0x0031267C:{0|0x3F000000|0xBE800000}
PON_FUNC(0x0017849C) void sgMaterial_SetupLayer(SX3Material* material, int layer) {
    sgGraphicsDevice* dev = g_sgGraphicsDevice_003282D8;
    dev->SetTexture(0, NULL);
    dev->SetTexture(1, NULL);
    dev->SetPixelBlendMode(0);
    dev->SetZEnable(1);
    dev->SetZWriteEnable(1);
    dev->SetCullMode(0);
    if (material->layerCount == 0) {
        dev->SetTexture(0, NULL);
        dev->SetPixelBlendMode(0);
        dev->SetZEnable(1);
        dev->SetZWriteEnable(1);
        return;
    }
    SX3MaterialLayer* l = material->GetLayer_000A896F(layer);
    dev->SetTexture(0, l->texture);
    dev->SetMipLodBias(0, (f32)l->m_60 + g_sgLodBias_0031267C);
    u32 flags;
    f32 alpha;
    u32 mode;
    sgMaterial_GetLayerParams(&flags, &mode, &alpha, material, layer);
    sgMaterial_SetZWrite(flags);
    dev->SetAlphaTestEnable(0);
    if (mode & 2) {
        dev->SetPixelBlendMode(5);
    } else if (mode & 4) {
        dev->SetPixelBlendMode(1);
    } else if (flags & 4) {
        dev->SetPixelBlendMode(1);
        dev->SetAlphaTestEnable(1);
        dev->SetAlphaRef(g_sgMaterialAlphaRef);
        dev->SetAlphaFunc(6);
    } else {
        dev->SetPixelBlendMode(0);
    }
    u8 mirror = (mode >> 7) & 1;
    g_sgMaterialTexOffset = 0.0f;
    g_sgMaterialTexScale = 1.0f;
    if ((mode & 8) && (mode & 2))
        g_sgMaterialTexScale = 1.0f;
    if (mode & 0x10) {
        g_sgMaterialTexOffset = 0.0f;
        g_sgMaterialTexScale = 1.0f;
    }
    if (mode & 0x20) {
        g_sgMaterialTexOffset = 0.0f;
        g_sgMaterialTexScale = 1.0f;
    }
    if (mode & 0x40) {
        g_sgMaterialTexScale = 0.0f;
        g_sgMaterialTexOffset = mirror ? 1.0f - alpha : alpha;
    }
    if (mirror)
        g_sgMaterialTexScale = g_sgMaterialTexScale * -1.0f;
    dev->SetCullMode((flags & 1) != 0);
    dev->SetTextureAddress(0, 2, 2);
}

// PON_TEST: conv=thiscall args={2|4|0x13},int,int,ptr ret=void use=display
PON_FUNC(0x001786B3) void sgMaterial_SX3LayerMaterial::AddToRenderList(int list, u32 key, u32 value,
                                                                        void* object) {
    sgGetDisplay_0015F1CC()->GetRenderList_0015F39B(list)->Add(key, value, object);
}

// PON_TEST: conv=thiscall ret=void stub=0x0015F3A6:ptr
PON_FUNC(0x001786D9) void sgMaterial_SX3LayerMaterial::MarkPassDone() {
    sgGetDisplay_0015F1CC()->GetPassState_0015F3A6()->done = 1;
}

// PON_TEST: args=float ret=void
PON_FUNC(0x001786EA) void sgMaterial_SetTexOffset(f32 offset) {
    g_sgMaterialTexOffset = offset;
}

// PON_TEST: args=float ret=void
PON_FUNC(0x001786F9) void sgMaterial_SetTexScale(f32 scale) {
    g_sgMaterialTexScale = scale;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00178708) sgMaterial_SX3LayerMaterial::sgMaterial_SX3LayerMaterial(SX3Material* material)
    : m_material(material) {
}

// The texture of the first layer with flag 0x400 (NULL if none).
// PON_TEST: conv=thiscall ret=ptr seeds=96 use=sx3
PON_FUNC(0x0017871E) sgTexture* sgMaterial_SX3LayerMaterial::GetTexture400() {
    SX3Material* material = m_material;
    int count = material->layerCount;
    for (int i = 0; i < count; i++) {
        SX3MaterialLayer* l = material->GetLayer_000A896F(i);
        if (l->flags & 0x400)
            return l->texture;
    }
    return NULL;
}

// The texture of the first layer with none of the flags 0x40, 0x80, 0x100, 0x400.
// PON_TEST: conv=thiscall ret=ptr seeds=96 use=sx3
PON_FUNC(0x0017874B) sgTexture* sgMaterial_SX3LayerMaterial::GetBaseTexture() {
    SX3Material* material = m_material;
    int count = material->layerCount;
    for (int i = 0; i < count; i++) {
        SX3MaterialLayer* l = material->GetLayer_000A896F(i);
        if ((l->flags & 0x5C0) == 0)
            return l->texture;
    }
    return NULL;
}

// The texture of the first layer with flag 0x100.
// PON_TEST: conv=thiscall ret=ptr seeds=96 use=sx3
PON_FUNC(0x0017877A) sgTexture* sgMaterial_SX3LayerMaterial::GetTexture100() {
    SX3Material* material = m_material;
    int count = material->layerCount;
    for (int i = 0; i < count; i++) {
        SX3MaterialLayer* l = material->GetLayer_000A896F(i);
        if (l->flags & 0x100)
            return l->texture;
    }
    return NULL;
}

// PON_TEST: args={0|1|2|3|4|-1},ptr ret=ptr seeds=64 stub=0x00046D5B:{0|0x4C000000|0x4C000000}
PON_FUNC(0x001787A7) sgMaterial_SX3LayerMaterial* sgMaterial_Create(int kind, SX3Material* material) {
    switch (kind) {
    case 0:
        return new (kFile, 0x247) sgMaterial_Skeleton(material);
    case 1:
        return new (kFile, 0x24A) sgMaterial_Background(material);
    case 2:
        return new (kFile, 0x24D) sgMaterial_Particle(material);
    case 3:
        return new (kFile, 0x250) sgMaterial_Louie(material);
    }
    return NULL;
}

// Sets the three specular parameters; all three below 0.0001 means "use the
// defaults" (looped: the defaults are tested the same way; hypothesis: the
// source called itself with the defaults and the tail call became a loop).
// PON_TEST: args={0|0x38000000|0x3F000000|0xBF800000|0x7FC00000},{0|0x38000000|0x40000000},{0|0x38000000|0x3F800000}
// The defaults are all small in some seeds: both versions then loop forever
// (inconclusive seeds), which tells `while` from `if`.
// PON_TEST: ret=void seeds=96 poke=0x002E27E0:{0x3E19999A|0|0x38000000} poke=0x002E27E4:{0x3F000000|0}
// PON_TEST: poke=0x002E27DC:{0x40000000|0x38000000}
PON_FUNC(0x00178895) void sgMaterial_SetSpecular(f32 a, f32 b, f32 c) {
    while (a < 0.0001f && b < 0.0001f && c < 0.0001f) {
        // The original loops forever when the defaults are all small too; the empty
        // asm keeps clang from assuming that this loop terminates.
        __asm__ volatile("");
        a = g_sgSpecularDefaultA;
        b = g_sgSpecularDefaultB;
        c = g_sgSpecularDefaultC;
    }
    g_sgSpecularA = a;
    g_sgSpecularB = b;
    g_sgSpecularC = c;
}

// PON_TEST: ret=void
PON_FUNC(0x001788F8) void sgMaterial_SetSpecularDefault() {
    sgMaterial_SetSpecular(g_sgSpecularDefaultA, g_sgSpecularDefaultB, g_sgSpecularDefaultC);
}

// PON_TEST: ret=void
PON_FUNC(0x00178921) void sgMaterial_ClearSpecular() {
    g_sgSpecularA = 0.0f;
    g_sgSpecularB = 0.0f;
    g_sgSpecularC = 0.0f;
}

// Read by the shaders (0x00173618, 0x00173B94, 0x00176BE5, 0x0017763A).
// PON_TEST: args=ptr,ptr,ptr ret=void
PON_FUNC(0x0017893D) void sgMaterial_GetSpecular(f32* a, f32* b, f32* c) {
    *a = g_sgSpecularA;
    *b = g_sgSpecularB;
    *c = g_sgSpecularC;
}

// Layers without the flags 0x40, 0x100, 0x400; at least 1.
// PON_TEST: conv=thiscall ret=int seeds=96 use=sx3
PON_FUNC(0x0017898A) int sgMaterial_SX3LayerMaterial::CountOpaqueLayers() {
    int count = m_material->layerCount;
    int opaque = 0;
    for (int i = 0; i < count; i++)
        if ((m_material->GetLayer_000A896F(i)->flags & 0x540) == 0)
            opaque++;
    if (opaque < 1)
        opaque = 1;
    return opaque;
}

// PON_TEST: conv=thiscall ret=bool seeds=64 poke=0x4F000108:0x4E000000 stub=0x000A8AE7:{0|1|2|0x100|-1}
PON_FUNC(0x001789C4) u8 sgMaterial_SX3LayerMaterial::HasLayerFlags100And400() {
    return m_material->HasLayerFlag_000A8AE7(0x100) && m_material->HasLayerFlag_000A8AE7(0x400);
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000108:0x4E000000
PON_FUNC(0x001789F1) u8 sgMaterial_SX3LayerMaterial::HasLayerFlag100() {
    return m_material->HasLayerFlag_000A8AE7(0x100);
}

// PON_TEST: conv=thiscall ret=int poke=0x4F000108:0x4E000000
PON_FUNC(0x001789FF) u8 sgMaterial_SX3LayerMaterial::HasLayerFlag40() {
    return m_material->HasLayerFlag_000A8AE7(0x40);
}

// Specular setup for stage 1: property 0 of type 0x21 gives the parameters,
// layers with flag 0x40 or 0x100 the defaults; else nothing (returns 0).
// PON_TEST: args=0x4F000100 ret=bool seeds=96 use=dev use=sx3 use=props
// PON_TEST: stub=0x000A8AE7:{0|0|1|0x100} stub=0x001789F1:{0|0|1|2}
PON_FUNC(0x00178A0A) u8 sgMaterial_SetupSpecular(sgMaterial_SX3LayerMaterial* material) {
    sgGraphicsDevice* dev = g_sgGraphicsDevice_003282D8;
    SX3MaterialProp* prop = material->m_material->GetProp_000A895E(0);
    if (prop->GetType_000A889C() == 0x21) {
        sgMaterial_SetSpecular((f32)prop->GetValue_000A889F(0), (f32)prop->GetValue_000A889F(1),
                               (f32)prop->GetValue_000A889F(2));
    } else {
        if (!material->m_material->HasLayerFlag_000A8AE7(0x40) && !material->HasLayerFlag100()) {
            g_sgSpecularA = 0.0f;
            g_sgSpecularB = 0.0f;
            g_sgSpecularC = 0.0f;
            dev->SetTexture(1, NULL);
            return 0;
        }
        sgMaterial_SetSpecularDefault();
    }
    dev->SetTexture(1, g_sgSpecularSource_00367D0C->GetTexture_00162F13());
    return 1;
}

// A bool: every caller (also 0x0016EE7C) tests AL only; the original
// materialises true as `xor eax, eax; inc eax`.
// PON_TEST: conv=thiscall ret=bool seeds=64 stub=0x001789F1:{0|1|2|0x100} stub=0x001789C4:{0|1|0x100|-1}
PON_FUNC(0x00178AC9) u8 sgMaterial_SX3LayerMaterial::HasLayerFlag100Combined() {
    return HasLayerFlag100() || HasLayerFlags100And400();
}

// Background, lit passes: layer setup, the screen texture for flag 0x800,
// colour (pass 15: property 0; layer 0: own colour or white, material alpha;
// other layers: white), specular, lit or unlit vertex shader.
// PON_TEST: conv=thiscall args=ptr,{0|0|1} ret=void seeds=128 use=dev use=sx3 use=props use=consts
// PON_TEST: stub=0x0015F3AC:{0xF|2|2} poke=0x4E000024:{0|0x40|0x800|0x840} poke=0x003126A8:0x4A000000
// PON_TEST: stub=0x00157CF1:0x49000000 poke=0x49000000:0x002ADF0C stub=0x00162EFA:0x48000000
// PON_TEST: poke=0x48000004:{0|1|0x80000000|0xFFFFFFFF|0x80000001} poke=0x48000008:{0|640|0xC0000000}
// PON_TEST: stub=0x0017874B:{0|0x4B000000} stub=0x00178AC9:{0|1|0x100} stub=0x001789F1:{0|1|0x100}
// PON_TEST: stub=0x00178A0A:{0|1|0x100} stub=0x001789FF:{0|0|1|0x200}
PON_FUNC(0x00178AE9) void sgMaterial_Background::ApplyLit(void* object, int pass) {
    sgGraphicsDevice* dev = g_sgGraphicsDevice_003282D8;
    dev->SetTexture(1, NULL);
    dev->SetTexture(2, NULL);
    dev->SetTexture(3, NULL);
    SX3Material* material = m_material;
    sgMaterial_SetupLayer(material, pass);
    if (material->flags & 0x800) {
        material->flags |= 0x800;
        sgTexture* screen = g_mgDisplay_003126A8->GetScreenSurface_00157CF1()->GetTexture();
        dev->SetTexture(0, screen);
        dev->SetPixelBlendMode(0);
        dev->SetTextureAddress(0, 0, 0);
        f32 size[4];
        size[0] = (f32)((sgTextureSize*)screen)->width;
        size[1] = (f32)((sgTextureSize*)screen)->height;
        size[2] = 0.0f;
        size[3] = 0.0f;
        sgShader_SetConstant_0017355C(0, size);
    }
    if (GetBaseTexture() == NULL)
        dev->SetTexture(0, GetTexture400());
    if (HasLayerFlag100Combined())
        dev->SetCullMode(0);
    f32 colour[4];
    const f32* c;
    if (sgGetDisplay_0015F1CC()->GetPass_0015F3AC() == 0xF) {
        SX3MaterialProp* prop = material->GetProp_000A895E(0);
        colour[0] = 0.0f;
        colour[1] = 0.0f;
        colour[2] = 0.0f;
        colour[3] = 0.0f;
        colour[0] = (f32)prop->GetValue_000A889F(0);
        colour[1] = (f32)prop->GetValue_000A889F(1);
        colour[2] = (f32)prop->GetValue_000A889F(2);
        colour[3] = (f32)prop->GetValue_000A889F(3);
        c = colour;
    } else if (pass == 0) {
        if (material->flags & 0x40) {
            colour[0] = material->colour[0];
            colour[1] = material->colour[1];
            colour[2] = material->colour[2];
        } else {
            colour[2] = 1.0f;
            colour[0] = 1.0f;
            colour[1] = 1.0f;
        }
        colour[3] = material->alpha;
        c = colour;
    } else {
        c = g_sgWhite_002D6F40;
    }
    sgShader_SetColour_0017358D(c);
    u8 specular = sgMaterial_SetupSpecular(this);
    if (HasLayerFlag100())
        sgMaterial_ClearSpecular();
    u32 shader;
    if (HasLayerFlag40() || specular)
        shader = g_sgsBackground_Lit.handle;
    else
        shader = g_sgsBackground_Unlit.handle;
    dev->SetVertexShader(shader, g_sgBackgroundVSConstants);
}

// Background, pass 6: object matrix, a fixed colour (initialised once), dimmed
// colour, time-scaled shader colour.
// PON_TEST: conv=thiscall ret=void seeds=64 poke=0x00374E90:{0|0|1|0x101} poke=0x00374E80:float use=consts
// PON_TEST: poke=0x00374E84:float poke=0x00374E88:float poke=0x002E287C:float poke=0x002E2878:float
PON_FUNC(0x00178D0C) void sgMaterial_Background::ApplyColourPass() {
    void* object = g_sgCurrentObject_0036789C;
    sgShader_SetObject_001735E1(object);
    sgShader_SetObjectMatrix_0017685F(object);
    if (!(g_sgColourPassColourGuard & 1)) {
        g_sgColourPassColourGuard |= 1;
        g_sgColourPassColour[0] = 0.8f;
        g_sgColourPassColour[1] = 0.6f;
        g_sgColourPassColour[2] = 0.2f;
        g_sgColourPassColour[3] = 1.0f;
    }
    sgShader_SetColourA_001767C4(g_sgColourPassColour);
    f32 dim[4];
    dim[0] = g_sgColourPassColour[0] * g_sgColourPassDim;
    dim[1] = g_sgColourPassColour[1] * g_sgColourPassDim;
    dim[2] = g_sgColourPassDim * g_sgColourPassColour[2];
    dim[3] = 1.0f;
    sgShader_SetColourB_001767FC(dim);
    f32 t = (f32)(sgGetTime_0015E5DD() * (x87)g_sgColourPassScale);
    g_sgShaderColour_00367D90[3] = t;
    g_sgShaderColour_00367D90[0] = g_sgColourPassColour[0] * t;
    g_sgShaderColour_00367D90[1] = g_sgColourPassColour[1] * t;
    g_sgShaderColour_00367D90[2] = g_sgColourPassColour[2] * t;
    sgShader_Update_001772A5();
    g_sgMaterialColourPassFirst = 1;
}

// Background, pass 11.
// PON_TEST: conv=thiscall ret=void use=dev
PON_FUNC(0x00178E34) void sgMaterial_Background::ApplyPass11() {
    g_sgGraphicsDevice_003282D8->SetVertexShader(g_sgsBackground_DOF.handle, 0);
}

// Background, pass 12 (depth): depth writes of the layer.
// PON_TEST: conv=thiscall args={0|1|2} ret=void use=dev poke=0x4F000108:0x4E000000 out=0x0017841E:0:int
PON_FUNC(0x00178E4B) void sgMaterial_Background::ApplyDepth(int layer) {
    sgGraphicsDevice* dev = g_sgGraphicsDevice_003282D8;
    dev->SetTexture(1, NULL);
    dev->SetPixelBlendMode(0);
    u32 flags, mode;
    f32 alpha;
    sgMaterial_GetLayerParams(&flags, &mode, &alpha, m_material, layer);
    sgMaterial_SetZWrite(flags);
    dev->SetVertexShader(g_sgsBackground_Unlit.handle, 0);
}

// Background, objects with flag 0x20 in a lit pass: alpha faded by the current
// object's byte 0x75 (0..128 -> g_sgFadeMin..1), blended, no depth writes.
// PON_TEST: conv=thiscall ret=void seeds=96 use=dev poke=0x4F000108:0x4E000000 use=consts
// PON_TEST: poke=0x0036789C:0x4A000000 poke=0x4A000074:{0|0x80000000|0x40000000|0xFF000000|0x7F000000}
// PON_TEST: poke=0x4E000024:{0|0x40} poke=0x4E00004C:float out=0x0017841E:1:{0|0x10|0x11|0x20}
PON_FUNC(0x00178EAC) void sgMaterial_Background::ApplyFaded() {
    SX3Material* material = m_material;
    f32 fade = (1.0f - g_sgFadeMin) * (f32)((u8*)g_sgCurrentObject_0036789C)[0x75] * 0.0078125f + g_sgFadeMin;
    f32 colour[4];
    colour[2] = 1.0f;
    if (material->flags & 0x40) {
        colour[0] = material->colour[0];
        colour[1] = material->colour[1];
        colour[2] = material->colour[2];
    } else {
        colour[0] = 1.0f;
        colour[1] = 1.0f;
    }
    colour[3] = material->alpha * fade;
    sgShader_SetColour_0017358D(colour);
    u32 flags, mode;
    f32 alpha;
    sgMaterial_GetLayerParams(&flags, &mode, &alpha, material, 0);
    if (mode & 0x10) {
        sgMaterial_SetTexOffset(0.0f);
        sgMaterial_SetTexScale(1.0f);
    } else {
        sgMaterial_SetTexOffset(fade);
        sgMaterial_SetTexScale(0.0f);
    }
    sgGraphicsDevice* dev = g_sgGraphicsDevice_003282D8;
    dev->SetTexture(0, GetBaseTexture());
    dev->SetZEnable(1);
    dev->SetZWriteEnable(0);
    dev->SetPixelBlendMode(1);
    dev->SetVertexShader(g_sgsBackground_Unlit.handle, 0);
}

// Background, pass 3 (motion vectors).
// PON_TEST: conv=thiscall args={0|0x40000100} ret=void use=dev
PON_FUNC(0x00178FD3) void sgMaterial_Background::ApplyMotion(void* object) {
    if (object)
        sgShader_SetMotionObject_001743E6(object);
    g_sgGraphicsDevice_003282D8->SetVertexShader(g_sgsMotionVector.handle, 0);
}

// Background, passes 16/17 (normal map): sub-pass 0 marks the pass done, 1 sets
// up the specular texture and the cube map, 2 the specular shader.
// PON_TEST: conv=thiscall ret=void seeds=64 use=dev poke=0x4F000108:0x4E000000
// PON_TEST: poke=0x003126AC:{0|1|2|2|3} poke=0x002E1098:{0|1} stub=0x000A896F:0x4E100000
// PON_TEST: poke=0x4E100060:{0|5|-2} poke=0x0031267C:{0|0x3F000000}
PON_FUNC(0x00178FFD) void sgMaterial_Background::ApplyNormalMap() {
    sgGraphicsDevice* dev = g_sgGraphicsDevice_003282D8;
    u32 shader = g_sgsBackground_NM_Pass0.handle;
    dev->SetCullMode(0);
    s32 bias = m_material->GetLayer_000A896F(0)->m_60;
    switch (g_sgNormalMapPass_003126AC) {
    case 0:
        MarkPassDone();
        break;
    case 1:
        sgMaterial_SetupSpecular(this);
        dev->SetTexture(0, GetTexture100());
        dev->SetTexture(3, g_mgDisplay_003126A8->GetCubeMap_00157CF8());
        dev->SetTextureFilter(0, 1);
        dev->SetTextureFilter(3, 0);
        dev->SetMaxMipLevel(0, 0);
        dev->SetZEnable(1);
        dev->SetZWriteEnable(0);
        dev->SetZFunc(2);
        dev->SetPixelBlendMode(0);
        dev->SetMipLodBias(0, (f32)bias + g_sgLodBias_0031267C);
        shader = g_sgsBackground_NM_Pass1.handle;
        break;
    case 2:
        if (g_sgNormalMapNoSpecular_002E1098)
            MarkPassDone();
        else
            shader = g_sgsBackground_NM_Specular.handle;
        break;
    }
    dev->SetVertexShader(shader, 0);
}

// Background, pass 18 (shadows): receivers get the shadow surface's texture,
// casters a grey of 1 - intensity.
// Test note: the push counter takes the original's `push edi` / `push ebx`
// (register saves right before a call) for arguments of 0x001689CE and
// 0x00168C88, which have none: argmask.
// PON_TEST: conv=thiscall ret=void seeds=64 use=dev stub=0x00168C9C:{0|1|2|0x100} use=consts
// PON_TEST: stub=0x00168C88:0x49000000 poke=0x49000000:0x002ADF0C argmask=0x001689CE:0:0
// PON_TEST: argmask=0x00168C88:0:0
PON_FUNC(0x00179112) void sgMaterial_Background::ApplyShadow() {
    sgGraphicsDevice* dev = g_sgGraphicsDevice_003282D8;
    sgShadowInfo* shadow = sgGetShadowInfo_001689CE();
    if (!shadow->IsReceiver_00168C9C()) {
        f32 intensity = (f32)shadow->GetIntensity_00168DDD();
        f32 colour[4];
        colour[0] = colour[1] = colour[2] = colour[3] = 1.0f - intensity;
        sgShader_SetColour_0017358D(colour);
        dev->SetTexture(0, NULL);
        dev->SetVertexShader(g_sgsBackground_ShadowCaster.handle, 0);
    } else {
        dev->SetTexture(0, shadow->GetSurface_00168C88()->GetTexture());
        sgShader_SetColour_0017358D(g_sgWhite_002D6F40);
        dev->SetVertexShader(g_sgsBackground_ShadowReceiver.handle, 0);
    }
}

// PON_TEST: conv=thiscall args={0|0x40000100|0x40000100},{0|1|2} ret=void seeds=128
// PON_TEST: stub=0x0015F3AC:{0|2|3|4|5|6|7|10|11|12|13|14|15|15|16|17|18|19|20|-1}
// PON_TEST: poke=0x40000150:{0|0x20|0xFFFFFFDF} poke=0x00312686:{0|1} use=consts
PON_FUNC(0x001791C4) void sgMaterial_Background::Apply(void* object, int pass) {
    f32 constant[4];
    constant[0] = 1.0f;
    constant[1] = 1.0f;
    constant[2] = 0.0f;
    constant[3] = 0.0f;
    sgShader_SetConstant_0017355C(0, constant);
    sgDisplay* display = sgGetDisplay_0015F1CC();
    display->GetPassState_0015F3A6();
    int p = display->GetPass_0015F3AC();
    sgShader_SetObject_001735D7(object);
    switch (p) {
    case 2:
    case 10:
    case 13:
    case 14:
    case 15:
    case 19:
        if (p == 15) {
            if (g_sgPass15Skip_00312686) {
                MarkPassDone();
                return;
            }
        } else if (object && (((sgRenderObjectView*)object)->flags & 0x20)) {
            ApplyFaded();
            return;
        }
        ApplyLit(object, pass);
        break;
    case 3:
        ApplyMotion(object);
        break;
    case 6:
        ApplyColourPass();
        break;
    case 11:
        ApplyPass11();
        break;
    case 12:
        ApplyDepth(pass);
        break;
    case 16:
    case 17:
        ApplyNormalMap();
        break;
    case 18:
        ApplyShadow();
        break;
    }
}

// Passes 11, 16 and 17 count one layer.
// PON_TEST: conv=thiscall ret=int stub=0x0015F3AC:{0|10|11|12|15|16|17|18|-1}
PON_FUNC(0x001792DE) int sgMaterial_Background::CountOpaqueLayers() {
    int p = sgGetDisplay_0015F1CC()->GetPass_0015F3AC();
    if (p == 11 || (p > 15 && p <= 17))
        return 1;
    return sgMaterial_SX3LayerMaterial::CountOpaqueLayers();
}

// PON_TEST: conv=thiscall args=int,int,ptr ret=void poke=0x4F000100:0x002AFA74
PON_FUNC(0x00179309) void sgMaterial_Background::AddToRenderLists(u32 key, u32 value, void* object) {
    AddToRenderListsFaded(key, value, object, 0.0f);
}

// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00179323) sgMaterial_Background::sgMaterial_Background(SX3Material* material)
    : sgMaterial_SX3LayerMaterial(material) {
}

// Files a background object: list 0x13 only while g_sgFlatPass is set, else
// opaque (0x0D) or alpha (2, and 0x11 for object flag 0x4000) lists, the shadow
// lists (10, 6, 7) in shadow passes, and list 0x0F for property type 0x22.
// PON_TEST: conv=thiscall args=int,int,0x40000100,float ret=void seeds=160 use=display
// PON_TEST: poke=0x4F000108:{0x4E000000|0x4E000000|0} poke=0x0034B1E8:{0|0|0|1}
// PON_TEST: poke=0x4E0000D0:{0|0x22|0x24} poke=0x4E000024:{0|0x1A|0x2}
// PON_TEST: poke=0x40000150:{0|0|0x80|0x200|0x400|0x4000|0x200000|0x800|0x10000|0x2000000|0x204000}
// PON_TEST: stub=0x0015D6C4:{0|1|0x100} stub=0x001789F1:{0|1|2|0x100} execute=0x000A889C,0x000A895E
PON_FUNC(0x0017933B) void sgMaterial_Background::AddToRenderListsFaded(u32 key, u32 value, void* object,
                                                                      float fade) {
    sgRenderObjectView* o = (sgRenderObjectView*)object;
    u8 shadowPass = sgIsShadowPass_0015D6C4();
    if (o->flags & 0x280)
        return;
    u8 alpha = HasLayerFlag100();
    if (g_sgFlatPass_0034B1E8 != 0) {
        if (m_material != NULL && m_material->props[0].GetType_000A889C() == 0x24)
            return;
        sgGetDisplay_0015F1CC()->GetRenderList_0015F39B(0x13);
        g_sgListFade_0033EA48 = fade;
        AddToRenderList(0x13, key, value, object);
        return;
    }
    if ((!shadowPass || !(o->flags & 0x200000)) && !(o->flags & 0x400)) {
        if (!alpha) {
            sgGetDisplay_0015F1CC()->GetRenderList_0015F39B(0xD);
            g_sgListFade_0033EA48 = fade;
            AddToRenderList(0xD, key, value, object);
        } else {
            AddToRenderList(2, key, value, object);
            u8 both = (u8)((o->flags >> 14) & 1);
            if (HasLayerFlag100() && both)
                AddToRenderList(0x11, key, value, object);
        }
    }
    if (shadowPass) {
        u32 flags = o->flags;
        if (flags & 0x200000)
            AddToRenderList(10, key, value, object);
        else if (flags & 0x10800)
            AddToRenderList(6, key, value, object);
        else if (!(m_material->flags & g_sgNoShadowListMask) && !(flags & 0x2000000))
            AddToRenderList(7, key, value, object);
    }
    if (m_material->GetProp_000A895E(0)->GetType_000A889C() == 0x22)
        AddToRenderList(0xF, key, value, object);
}

// PON_TEST: conv=thiscall args=int,int,ptr ret=void
PON_FUNC(0x001794B2) void sgMaterial_Louie::AddToRenderLists(u32 key, u32 value, void* object) {
    AddToRenderList(0x15, key, value, object);
}

// PON_TEST: conv=thiscall args=ptr,int ret=void use=dev poke=0x4F000108:0x4E000000
PON_FUNC(0x001794C8) void sgMaterial_Louie::Apply(void* object, int pass) {
    sgMaterial_SetupLayer(m_material, 0);
    sgGraphicsDevice* dev = g_sgGraphicsDevice_003282D8;
    dev->SetMipLodBias(0, 0.0f);
    dev->SetZEnable(1);
    dev->SetZWriteEnable(0);
    dev->vf35(1);
    dev->SetVertexShader(g_sgsScreen.handle, 0);
}

// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00179521) sgMaterial_Louie::sgMaterial_Louie(SX3Material* material)
    : sgMaterial_SX3LayerMaterial(material) {
}

// The destructor of the four kinds (identical code, kept once): only the base's.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00179539) sgMaterial_Background::~sgMaterial_Background() {
}

// Particles, pass 15.
// Test note: the original saves esi/edi with pushes after its first test; the
// push counter takes them for arguments 3 and 4 of 0x0017849C (it has two).
// PON_TEST: conv=thiscall args=ptr,{0|1} ret=void use=dev poke=0x4F000108:0x4E000000 poke=0x00312686:{0|1|0}
// PON_TEST: argmask=0x0017849C:2:0 argmask=0x0017849C:3:0
PON_FUNC(0x0017953E) void sgMaterial_Particle::ApplyPass15(void* object, int layer) {
    if (g_sgPass15Skip_00312686) {
        MarkPassDone();
        return;
    }
    SX3Material* material = m_material;
    sgMaterial_SetupLayer(material, layer);
    sgGraphicsDevice* dev = g_sgGraphicsDevice_003282D8;
    dev->SetTexture(0, material->GetLayerTexture_000A8B99(0));
    dev->SetVertexShader(g_sgsParticle.handle, 0);
    g_sgParticleState_002E173C = -1;
}

// Particles, other passes.
// Test note: a register save (push edi) counted as a third argument of 0x0017849C.
// PON_TEST: conv=thiscall args=ptr,{0|1} ret=void use=dev poke=0x4F000108:0x4E000000 argmask=0x0017849C:2:0
PON_FUNC(0x00179599) void sgMaterial_Particle::ApplyNormal(void* object, int layer) {
    sgGraphicsDevice* dev = g_sgGraphicsDevice_003282D8;
    SX3Material* material = m_material;
    sgMaterial_SetupLayer(material, layer);
    dev->SetZEnable(1);
    dev->SetTexture(0, material->GetLayerTexture_000A8B99(0));
    dev->SetMipLodBias(0, 0.0f);
    dev->SetVertexShader(g_sgsParticle.handle, 0);
    g_sgParticleState_002E173C = -1;
}

// PON_TEST: conv=thiscall args={0|1|2} ret=void stub=0x0015F3AC:{0|14|15|16}
PON_FUNC(0x001795FF) void sgMaterial_Particle::ApplyParticle(int layer) {
    if (sgGetDisplay_0015F1CC()->GetPass_0015F3AC() == 0xF)
        ApplyPass15(NULL, layer);
    else
        ApplyNormal(NULL, layer);
}

// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x0017962B) sgMaterial_Particle::sgMaterial_Particle(SX3Material* material)
    : sgMaterial_SX3LayerMaterial(material) {
}

// Skeleton, pass 5: white, stream 1 off, vertex colour register 3 white.
// Test note: register saves (push esi/edi) counted as arguments 3 and 4 of 0x0017849C.
// PON_TEST: conv=thiscall args=ptr ret=void use=dev poke=0x4F000108:0x4E000000 use=consts
// PON_TEST: argmask=0x0017849C:2:0 argmask=0x0017849C:3:0
PON_FUNC(0x00179643) void sgMaterial_Skeleton::ApplyPass5(void* object) {
    SX3Material* material = m_material;
    sgGraphicsDevice* dev = g_sgGraphicsDevice_003282D8;
    sgMaterial_SetupLayer(material, 0);
    dev->SetCullMode(0);
    dev->SetTexture(0, material->GetLayerTexture_000A8B99(0));
    f32 colour[4];
    colour[0] = 1.0f;
    colour[1] = 1.0f;
    colour[2] = 1.0f;
    colour[3] = 1.0f;
    sgShader_SetColour_0017358D(colour);
    sgShader_SetObject_001735E1(object);
    dev->SetStreamSource(1, NULL);
    D3DDevice_SetVertexDataColor(3, 0xFFFFFFFF);
    dev->SetVertexShader(g_sgsBackground_Unlit.handle, 0);
}

// Skeleton, pass 6: like the background's, once per frame (the first skeleton
// after a background colour pass).
// PON_TEST: conv=thiscall args=ptr ret=void seeds=64 poke=0x002E2944:{0|1|2} poke=0x002E29C8:float use=consts
PON_FUNC(0x001796D9) void sgMaterial_Skeleton::ApplyColourPass(void* object) {
    sgShader_SetObject_001735E1(object);
    sgShader_SetObjectMatrix_0017685F(object);
    if (g_sgMaterialColourPassFirst) {
        f32 colour[4];
        colour[0] = 0.588235319f;   // 150/255
        colour[1] = 0.784313738f;   // 200/255
        colour[2] = 0.196078435f;   // 50/255
        colour[3] = 1.0f;
        sgShader_SetColourA_001767C4(colour);
        sgShader_SetColourB_001767FC(g_sgBlack_002D6F50);
        x87 time = sgGetTime_0015E5DD() * (x87)g_sgSkinColourPassScale;
        f32 t = (f32)time;
        g_sgShaderColour_00367D90[0] = colour[0] * t;
        g_sgShaderColour_00367D90[3] = (f32)time;
        g_sgShaderColour_00367D90[1] = colour[1] * t;
        g_sgShaderColour_00367D90[2] = colour[2] * t;
        sgShader_Update_001772A5();
    }
    g_sgMaterialColourPassFirst = 0;
}

// PON_TEST: ret=void
PON_FUNC(0x001797A2) void sgMaterial_ResetSkinnedObjects() {
    g_sgSkinnedObjectCount = 0;
    g_sgMaterialSkinA = 0;
    g_sgMaterialActor = NULL;
}

// PON_TEST: args=ptr ret=int poke=0x00374EAC:{0|1|5|1023}
PON_FUNC(0x001797B4) int sgMaterial_AddSkinnedObject(const sgSkinnedObject* object) {
    int index = g_sgSkinnedObjectCount;
    g_sgSkinnedObjects[index] = *object;
    g_sgSkinnedObjectCount = index + 1;
    return index;
}

// The colour of an actor for the Codevision passes: a base colour by colour
// set, then in HSV: non-players get their saturation and value pulled towards
// fixed values by health (colour set 1 also hue-shifted and saturated), the
// player by an ease-out of health.
// Test note: the HSV triple goes to 0x0010FDBD by value (copied with movsd,
// which the push counter does not see), so the conversion back and the
// colour assignment run for real and the result is compared in memory; the
// RGB->HSV stub provides the HSV values.
// PON_TEST: args=0x4A000000,ptr,{0|1|0x100} ret=void seeds=160 stub=0x000AF083:{0|1|0x100}
// PON_TEST: poke=0x4A0004E8:{0|1|2|3|4|0x11|0x12|0x13|1} poke=0x4A0003C4:{0x3F800000|0x42C80000|0x42C80000|0x40400000|0x7FC00000}
// PON_TEST: poke=0x4A0003C0:{0|0x42480000|0x41C80000|0x3F800000|0x43480000|0xC0000000} out=0x0010FF00:0:float
// PON_TEST: out=0x0010FF00:0@4:{0|0x3F000000|0xBE800000|0xBF800000|0x7FC00000}
// PON_TEST: out=0x0010FF00:0@8:{0x3F800000|0x3F19999A|0x3E99999A|0} execute=0x0010FDBD,0x00038C0C
PON_FUNC(0x001797D6) void sgMaterial_GetActorColour(sgMaterialActor* actor, sgColour* colour, u8 bright) {
    u32 set = actor->m_4E8 & 0xF;
    const sgColour* base;
    if (set == 2)
        base = bright ? &g_sgActorColour2Bright : &g_sgActorColour2;
    else if (set == 3)
        base = bright ? &g_sgActorColour3Bright : &g_sgActorColour3;
    else
        base = bright ? &g_sgActorColourBright : &g_sgActorColour;
    colour->Assign_00038C0C(*base);
    u8 player = actor->IsPlayer_000AF083();
    sgHSV hsv;
    sgColour_ToHSV_0010FF00(&hsv, *colour);
    f32 maxHealth = 1.0f > actor->maxHealth ? 1.0f : actor->maxHealth;
    f32 ratio = 1.0f / maxHealth * actor->health;
    f32 health;
    if (0.0f > ratio) {
        health = 0.0f;
    } else {
        health = ratio;
        if (ratio > 1.0f)
            health = 1.0f;
    }
    f32 lost = 1.0f - health;
    f32 ease = 1.0f - lost * lost * lost;
    if (!player) {
        if (set == 1) {
            hsv.s = g_sgTeam1SaturationShift + hsv.s;
            if (!(hsv.s > 0.0f))
                hsv.s = 0.0f;
            hsv.h = (f32)sgWrap_00110024(g_sgTeam1HueShift + hsv.h, 360.0f);
        }
        hsv.s = (hsv.s - g_sgActorSaturation) * health + g_sgActorSaturation;
        f32 v = g_sgActorValueScale * hsv.v;
        hsv.v = (hsv.v - v) * health + v;
    } else {
        hsv.s = (hsv.s - g_sgPlayerSaturation) * ease + g_sgPlayerSaturation;
        f32 v = g_sgPlayerValueScale * hsv.v;
        hsv.v = (hsv.v - v) * ease + v;
    }
    sgColour rgb;
    colour->Assign_00038C0C(*sgColour_FromHSV_0010FDBD(&rgb, hsv));
}

// PON_TEST: args=ptr ret=double seeds=96 poke=0x4000023C:{0|0x3F800000|0x43000000|0xC3000000|0x7FC00000|0x44000000}
// PON_TEST: poke=0x40000234:{0x3F800000|0x3F000000|0x40000000|0xBF800000}
PON_FUNC(0x001799B1) x87 sgMaterial_GetActorFade(const sgMaterialActor* actor) {
    f32 fade = actor->m_13C * actor->m_134 * 0.0078125f;
    if (0.0f > fade)
        fade = 0.0f;
    else if (fade > 1.0f)
        fade = 1.0f;
    return fade;
}

// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x001799F3) sgMaterial_Skeleton::sgMaterial_Skeleton(SX3Material* material)
    : sgMaterial_SX3LayerMaterial(material) {
}

// The drawn actor is faded below 0.999 and the player's actor is in a state
// (flags tested: actor byte 0x8A bit 1, not gamepointers flag 0x10, brain byte
// 0xB1 bit 7 clear) - hypothesis: possession/ghost vision.
// PON_TEST: conv=thiscall ret=bool seeds=128 poke=0x002EEC54:0x4A000000 use=fade
// PON_TEST: poke=0x4A000000:{0|0x10|0xFFFFFFEF} poke=0x4A000144:0x49000000 poke=0x49000088:{0x20000|0x20000|0|0xFFFDFFFF}
// PON_TEST: poke=0x4900016C:0x48000000 poke=0x480000B0:{0|0x8000|0x4000|0xFFFF7FFF}
PON_FUNC(0x00179A27) u8 sgMaterial_Skeleton::IsGhosted() {
    if (sgMaterial_GetActorFade(g_sgMaterialActor) < 0.999f) {
        GamePointers* gp = g_gamePointers;
        sgMaterialActor* player = (sgMaterialActor*)gp->playerActor;
        if ((player->m_08A & 2) && !(gp->m_000 & 0x10) && !(player->m_16C[0xB1] & 0x80))
            return 1;
    }
    return 0;
}

// Skeleton, ghosted: blending from tweakable globals, fade from the actor,
// ghost shader; a fade of 0.01 or less skips the pass.
// PON_TEST: conv=thiscall args=int ret=void seeds=96 use=dev stub=0x001687B0:0x4A000000 use=fade
// PON_TEST: poke=0x4A000024:{0|1|2|3|4|5} poke=0x4A000028:float
// PON_TEST: stub=0x001789C4:{0|1|0x100} poke=0x00377EB0:{0|1|0x101} poke=0x002E2A06:{0|1|0x100}
PON_FUNC(0x00179A73) void sgMaterial_Skeleton::ApplyGhosted(int unused) {
    sgGraphicsDevice* dev = g_sgGraphicsDevice_003282D8;
    u32 shader = SelectByBones(sgGetSkinInfo_001687B0()->bones, g_sgs1Bone_Ghosted, g_sgs2Bone_Ghosted,
                               g_sgs4Bone_Ghosted);
    sgMaterial_SetupSpecular(this);
    dev->SetAlphaTestEnable(g_sgGhostAlphaTest);
    dev->SetAlphaRef(g_sgGhostAlphaRef);
    dev->SetPixelBlendMode(g_sgGhostBlendMode);
    dev->SetZWriteEnable(g_sgGhostZWrite);
    dev->SetZEnable(g_sgGhostZEnable);
    sgSkinInfo* skin = sgGetSkinInfo_001687B0();
    x87 fade = sgMaterial_GetActorFade(g_sgMaterialActor);
    if (!(0.01f >= fade)) {
        sgShader_SetFade_001768AD((f32)fade);
        sgShader_SetFadeB_0017689E(skin->m_28);
        dev->SetTexture(0, HasLayerFlags100And400() ? GetTexture400() : GetBaseTexture());
        dev->SetVertexShader(shader, 0);
    } else {
        MarkPassDone();
    }
}

// Skeleton, Codevision: the actor's colour, scaled by time.
// PON_TEST: conv=thiscall args={0|1|7} ret=void seeds=64 use=dev stub=0x001687B0:0x4A000000
// PON_TEST: poke=0x4A000024:{0|1|2|3|4|5} poke=0x00374EB4:ptr poke=0x00374EC0:ptr poke=0x00374F00:ptr
// PON_TEST: poke=0x002E2A14:float use=consts use=actorcolour
PON_FUNC(0x00179B7B) void sgMaterial_Skeleton::ApplyCodevision(int index) {
    int bones = sgGetSkinInfo_001687B0()->bones;
    sgColour colour;
    colour.r = 0.0f;
    colour.g = 0.0f;
    colour.b = 0.0f;
    colour.a = 0.0f;
    sgMaterial_GetActorColour(g_sgSkinnedObjects[index].actor, &colour, 0);
    sgShader_SetColourA_001767C4(&colour.r);
    x87 t = sgGetTime_0015E5DD() * (x87)g_sgCodevisionColourScale;
    g_sgShaderColour_00367D90[0] = (f32)t;
    g_sgShaderColour_00367D90[3] = 1.0f;
    g_sgShaderColour_00367D90[1] = (f32)t;
    g_sgShaderColour_00367D90[2] = (f32)t;
    g_sgGraphicsDevice_003282D8->SetVertexShader(
        SelectByBones(bones, g_sgs1BoneCodevision, g_sgs2BoneCodevision, g_sgs4BoneCodevision), 0);
}

// Skeleton, pass 11 (depth of field): 2 or 4 bones exactly, else 1.
// PON_TEST: conv=thiscall ret=void use=dev stub=0x001687B0:0x4A000000 poke=0x4A000024:{0|1|2|3|4|5}
PON_FUNC(0x00179C27) void sgMaterial_Skeleton::ApplyDOF() {
    int bones = sgGetSkinInfo_001687B0()->bones;
    u32 shader;
    if (bones == 2)
        shader = g_sgs2Bone_DOF.handle;
    else if (bones == 4)
        shader = g_sgs4Bone_DOF.handle;
    else
        shader = g_sgs1Bone_DOF.handle;
    g_sgGraphicsDevice_003282D8->SetVertexShader(shader, 0);
}

// Skeleton, pass 12 (depth).
// PON_TEST: conv=thiscall args={0|1|2} ret=void use=dev poke=0x4F000108:0x4E000000 stub=0x001687B0:0x4A000000
// PON_TEST: poke=0x4A000024:{0|1|2|3|4|5} out=0x0017841E:0:int
PON_FUNC(0x00179C5C) void sgMaterial_Skeleton::ApplyDepth(int layer) {
    sgGraphicsDevice* dev = g_sgGraphicsDevice_003282D8;
    u32 shader = SelectByBones(sgGetSkinInfo_001687B0()->bones, g_sgs1BoneUnlit, g_sgs2BoneUnlit,
                               g_sgs4BoneUnlit);
    dev->SetVertexShader(shader, g_sgSkeletonVSConstants);
    dev->SetTexture(1, NULL);
    u32 flags, mode;
    f32 alpha;
    sgMaterial_GetLayerParams(&flags, &mode, &alpha, m_material, layer);
    sgMaterial_SetZWrite(flags);
}

// Skeleton, pass 3.
// PON_TEST: conv=thiscall ret=void use=dev stub=0x001687B0:0x4A000000 poke=0x4A000024:{0|1|2|3|4|5}
PON_FUNC(0x00179CDA) void sgMaterial_Skeleton::ApplyPass3() {
    g_sgShaderColour_00367D90[0] = g_sgColour_002D6F80[0];
    g_sgShaderColour_00367D90[1] = g_sgColour_002D6F80[1];
    g_sgShaderColour_00367D90[2] = g_sgColour_002D6F80[2];
    g_sgShaderColour_00367D90[3] = g_sgColour_002D6F80[3];
    sgGraphicsDevice* dev = g_sgGraphicsDevice_003282D8;
    dev->SetTexture(0, NULL);
    dev->SetVertexShader(
        SelectByBones(sgGetSkinInfo_001687B0()->bones, g_sgs1BoneUnlit, g_sgs2BoneUnlit, g_sgs4BoneUnlit), 0);
}

// Skeleton, passes 16/17 (normal map), like the background's with three sub-passes.
// Test note: the four register saves before the first call are counted as its arguments.
// PON_TEST: conv=thiscall ret=void seeds=96 use=dev stub=0x001687B0:0x4A000000 poke=0x4A000024:{0|1|2|3|4|5}
// PON_TEST: poke=0x003126AC:{0|1|2|2|3} poke=0x002E1098:{0|1} poke=0x00374E98:int
// PON_TEST: argmask=0x001687B0:0:0 argmask=0x001687B0:1:0 argmask=0x001687B0:2:0 argmask=0x001687B0:3:0
PON_FUNC(0x00179D65) void sgMaterial_Skeleton::ApplyNormalMap() {
    u32 shader = g_sgs1Bone_NM_Pass0.handle;
    int bones = sgGetSkinInfo_001687B0()->bones;
    sgGraphicsDevice* dev = g_sgGraphicsDevice_003282D8;
    switch (g_sgNormalMapPass_003126AC) {
    case 0: {
        sgTexture* normal = GetTexture400();
        sgTexture* specular = GetTexture100();
        dev->SetTexture(0, normal);
        dev->SetTexture(1, specular);
        dev->SetTextureFilter(0, 1);
        dev->SetTextureFilter(1, 1);
        dev->SetZEnable(1);
        dev->SetZWriteEnable(1);
        dev->SetPixelBlendMode(0);
        if (bones == 2)
            shader = g_sgs2Bone_NM_Pass0.handle;
        else if (bones == 4)
            shader = g_sgs4Bone_NM_Pass0.handle;
        else
            shader = g_sgs1Bone_NM_Pass0.handle;
        break;
    }
    case 1:
        sgMaterial_SetupSpecular(this);
        dev->SetTexture(0, GetTexture100());
        dev->SetTexture(3, g_mgDisplay_003126A8->GetCubeMap_00157CF8());
        dev->SetTextureFilter(0, 1);
        dev->SetTextureFilter(3, 1);
        dev->SetMaxMipLevel(0, 0);
        dev->SetZEnable(1);
        dev->SetZFunc(2);
        dev->SetZEnable(1);
        dev->SetZWriteEnable(0);
        dev->SetZFunc(3);
        dev->SetPixelBlendMode(0);
        if (bones == 2)
            shader = g_sgs2Bone_NM_Pass1.handle;
        else if (bones == 4)
            shader = g_sgs4Bone_NM_Pass1.handle;
        else
            shader = g_sgs1Bone_NM_Pass1.handle;
        break;
    case 2:
        if (g_sgNormalMapNoSpecular_002E1098) {
            MarkPassDone();
        } else if (bones == 2) {
            shader = g_sgs2Bone_NM_Pass2.handle;
        } else if (bones == 4) {
            shader = g_sgs4Bone_NM_Pass2.handle;
        } else {
            shader = g_sgs1Bone_NM_Pass2.handle;
        }
        break;
    }
    dev->SetVertexShader(shader, g_sgSkeletonVSConstants + 0x32);
}

// Skeleton, pass 0 while g_sgMaterialPossessionPass is set.
// PON_TEST: conv=thiscall ret=void use=dev stub=0x001687B0:0x4A000000 poke=0x4A000024:{0|1|2|3|4|5}
PON_FUNC(0x00179F24) void sgMaterial_Skeleton::ApplyPossession() {
    int bones = sgGetSkinInfo_001687B0()->bones;
    g_sgShaderColour_00367D90[0] = g_sgWhite_002D6F40[0];
    g_sgShaderColour_00367D90[1] = g_sgWhite_002D6F40[1];
    g_sgShaderColour_00367D90[2] = g_sgWhite_002D6F40[2];
    g_sgShaderColour_00367D90[3] = g_sgWhite_002D6F40[3];
    g_sgGraphicsDevice_003282D8->SetVertexShader(
        SelectByBones(bones, g_sgs1Bone_Possession, g_sgs2Bone_Possession, g_sgs4Bone_Possession), 0);
}

// Skeleton, pass 18 (shadows): receivers like the background's; casters faded
// by the actor, skipped at a fade of g_sgShadowMinFade or less.
// PON_TEST: conv=thiscall ret=void seeds=96 use=dev stub=0x001687B0:0x4A000000 poke=0x4A000024:{0|1|2|3|4|5}
// PON_TEST: stub=0x00168C9C:{0|1|2|0x100} stub=0x00168C88:0x49000000 poke=0x49000000:0x002ADF0C
// PON_TEST: poke=0x002E2A18:{0x3CC0C0C1|0|0xBF800000} use=fade
PON_FUNC(0x00179F9D) void sgMaterial_Skeleton::ApplyShadow() {
    sgGraphicsDevice* dev = g_sgGraphicsDevice_003282D8;
    sgShadowInfo* shadow = sgGetShadowInfo_001689CE();
    int bones = sgGetSkinInfo_001687B0()->bones;
    u32 shader;
    if (shadow->IsReceiver_00168C9C()) {
        g_sgShaderColour_00367D90[0] = g_sgWhite_002D6F40[0];
        g_sgShaderColour_00367D90[1] = g_sgWhite_002D6F40[1];
        g_sgShaderColour_00367D90[2] = g_sgWhite_002D6F40[2];
        g_sgShaderColour_00367D90[3] = g_sgWhite_002D6F40[3];
        dev->SetTexture(0, shadow->GetSurface_00168C88()->GetTexture());
        shader = SelectByBones(bones, g_sgs1Bone_ShadowReceiver, g_sgs2Bone_ShadowReceiver,
                               g_sgs4Bone_ShadowReceiver);
    } else {
        x87 intensity = shadow->GetIntensity_00168DDD();
        f32 fade = (f32)(sgMaterial_GetActorFade(g_sgMaterialActor) * intensity);
        if (g_sgShadowMinFade >= fade) {
            MarkPassDone();
            return;
        }
        f32 grey = 1.0f - fade;
        g_sgShaderColour_00367D90[0] = grey;
        g_sgShaderColour_00367D90[1] = grey;
        g_sgShaderColour_00367D90[2] = grey;
        g_sgShaderColour_00367D90[3] = 1.0f;
        dev->SetTexture(0, NULL);
        shader = SelectByBones(bones, g_sgs1BoneUnlit, g_sgs2BoneUnlit, g_sgs4BoneUnlit);
    }
    dev->SetVertexShader(shader, 0);
}

// Files a skinned object (by index): list 0x13 only while g_sgFlatPass is set;
// shadow lists 9 and 0x0F (and 0x0C); ghosted lists 0x0C and 0x0E; opaque (4)
// or alpha (0x0D) lists; layers with flag 0x100: list 0x10, and 0x11 when
// specular (flag 0x40 or a bright property 0).
// PON_TEST: conv=thiscall args=int,int,{0|1|2} ret=void seeds=192 use=display use=props
// PON_TEST: poke=0x00374EB4:0x4A000000 poke=0x00374EC0:0x4A000000 poke=0x00374ECC:0x4A000000 poke=0x4A000130:float
// PON_TEST: poke=0x4F000108:{0x4E000000|0x4E000000|0} poke=0x0034B1E8:{0|0|0|1} poke=0x0034B1EC:{0|0|1}
// PON_TEST: stub=0x0015D6C4:{0|1|0x100} stub=0x0015EB76:{0|0|1} stub=0x00179A27:{0|0|0|1|0x100}
// PON_TEST: stub=0x001789F1:{0|1|0x100} stub=0x001789FF:{0|0|1|0x100} out=0x0017841E:1:{0|2|4|6|0xF9}
// PON_TEST: poke=0x002E2A20:{0x3A83126F|0x3F400000|0} execute=0x000A895E,0x000A889C,0x000A889F
// PON_TEST: poke=0x4E0000D4:{0x3F000000|0x3A83126F|0x3A83126F|0|0xBF800000}
// PON_TEST: argmask=0x000A889C:0:0 argmask=0x000A889C:1:0
// Test note: two register saves before the first call are counted as arguments of 0x000A889C.
PON_FUNC(0x0017A0F9) void sgMaterial_Skeleton::AddToRenderLists(u32 key, u32 value, void* object) {
    int index = (int)object;
    g_sgMaterialActor = g_sgSkinnedObjects[index].actor;
    f32 fade = g_sgMaterialActor->m_130;
    if (g_sgFlatPass_0034B1E8 != 0) {
        if (m_material != NULL && m_material->props[0].GetType_000A889C() == 0x24)
            return;
        sgGetDisplay_0015F1CC()->GetRenderList_0015F39B(0x13);
        g_sgListFade_0033EA48 = fade;
        AddToRenderList(0x13, key, value, object);
        return;
    }
    if (sgIsShadowPass_0015D6C4() && !g_sgNoShadowLists_0034B1EC) {
        AddToRenderList(9, key, value, object);
        AddToRenderList(0xF, key, value, object);
        if (sgIsShadowPass2_0015EB76()) {
            AddToRenderList(0xC, key, value, object);
            return;
        }
    }
    if (IsGhosted()) {
        AddToRenderList(0xC, key, value, object);
        AddToRenderList(0xE, key, value, object);
        return;
    }
    if (!HasLayerFlag100()) {
        u32 flags, mode;
        f32 alpha;
        sgMaterial_GetLayerParams(&flags, &mode, &alpha, m_material, 0);
        if (mode & 6) {
            sgGetDisplay_0015F1CC()->GetRenderList_0015F39B(0xD);
            g_sgListFade_0033EA48 = fade;
            AddToRenderList(0xD, key, value, object);
        } else {
            AddToRenderList(4, key, value, object);
        }
        return;
    }
    AddToRenderList(0x10, key, value, object);
    SX3MaterialProp* prop = m_material->GetProp_000A895E(0);
    u8 bright = 0;
    if (prop->GetType_000A889C() == 0x21 && prop->GetValue_000A889F(0) > g_sgSpecularMinB &&
        prop->GetValue_000A889F(0) > g_sgSpecularMinA)
        bright = 1;
    if (HasLayerFlag40() || bright)
        AddToRenderList(0x11, key, value, object);
}

// Skeleton, lit passes (0, 4, 13, 14, 19): ghosted actors go to ApplyGhosted
// except in pass 19 (normal map mirror test); else shader colour `colour`, lit
// (specular; cleared in pass 19) or unlit vertex shader.
// PON_TEST: conv=thiscall args=int,{0|1|0x100},ptr ret=void seeds=128 use=dev stub=0x001687B0:0x4A000000
// PON_TEST: poke=0x4A000024:{0|1|2|3|4|5} poke=0x4F000108:{0x4E000000|0x4E000000|0} poke=0x4E0000D0:{0|0x24}
// PON_TEST: stub=0x001789C4:{0|1|0x100} stub=0x0015F3AC:{0|19|19|4} stub=0x00178AC9:{0|1|0x100}
// PON_TEST: stub=0x00179A27:{0|1|0x100} execute=0x000A889C argmask=0x000A889C:0:0 argmask=0x000A889C:1:0
// Test note: two register saves before the first call are counted as arguments of 0x000A889C.
PON_FUNC(0x0017A2BD) void sgMaterial_Skeleton::ApplyLit(int index, u8 lit, const f32* colour) {
    sgGraphicsDevice* dev = g_sgGraphicsDevice_003282D8;
    SX3Material* material = m_material;
    if (material != NULL && material->props[0].GetType_000A889C() == 0x24)
        material->flags |= 0x800;
    sgMaterial_SetupLayer(material, 0);
    if (HasLayerFlags100And400())
        dev->SetTexture(0, GetTexture400());
    u8 mirrorTest = sgGetDisplay_0015F1CC()->GetPass_0015F3AC() == 0x13;
    if (mirrorTest) {
        if (HasLayerFlag100Combined()) {
            dev->SetTexture(0, GetTexture400());
            sgDebugMessage_001604AE(0x2775, "TEST NORMAL MAP MIRROR");
        }
        dev->SetZEnable(1);
        dev->SetZWriteEnable(1);
        dev->SetCullMode(0);
    }
    f32 c[4];
    c[0] = colour[0];
    c[1] = colour[1];
    c[2] = colour[2];
    c[3] = colour[3];
    if (IsGhosted() && !mirrorTest) {
        ApplyGhosted(index);
        return;
    }
    g_sgShaderColour_00367D90[0] = c[0];
    g_sgShaderColour_00367D90[1] = c[1];
    g_sgShaderColour_00367D90[2] = c[2];
    g_sgShaderColour_00367D90[3] = c[3];
    int bones = sgGetSkinInfo_001687B0()->bones;
    u32 shader;
    if (lit) {
        shader = SelectByBones(bones, g_sgs1BoneLit, g_sgs2BoneLit, g_sgs4BoneLit);
        if (!mirrorTest)
            sgMaterial_SetupSpecular(this);
        else
            sgMaterial_ClearSpecular();
    } else {
        shader = SelectByBones(bones, g_sgs1BoneUnlit, g_sgs2BoneUnlit, g_sgs4BoneUnlit);
        dev->SetTexture(1, NULL);
    }
    dev->SetVertexShader(shader, g_sgSkeletonVSConstants);
}

// Skeleton, pass 15: Codevision, then the bright actor colour scaled by time and
// the Multiply4X shader set directly.
// PON_TEST: conv=thiscall args={0|1|7} ret=void seeds=64 use=dev poke=0x00374EB4:ptr poke=0x00374EC0:ptr
// PON_TEST: poke=0x0036788C:0x4A000000 poke=0x4A000000:0x002AEBE0 poke=0x0032C568:ptr poke=0x002E29C4:float
// PON_TEST: use=consts use=actorcolour
PON_FUNC(0x0017A469) void sgMaterial_Skeleton::ApplyPass15(int index) {
    g_sgGraphicsDevice_003282D8->SetTexture(0, NULL);
    ApplyCodevision(index);
    sgColour colour;
    colour.r = 0.0f;
    colour.g = 0.0f;
    colour.b = 0.0f;
    colour.a = 0.0f;
    sgMaterial_GetActorColour(g_sgSkinnedObjects[index].actor, &colour, 1);
    sgShader_SetColourA_001767C4(&colour.r);
    sgColour scaled = colour;
    x87 k = sgGetTime_0015E5DD() * (x87)g_sgCodevisionScale;
    scaled.r = (f32)(scaled.r * k);
    scaled.g = (f32)(scaled.g * k);
    scaled.b = (f32)(scaled.b * k);
    scaled.a = (f32)k;
    colour = scaled;
    g_sgShaderColour_00367D90[0] = colour.r;
    g_sgShaderColour_00367D90[1] = colour.g;
    g_sgShaderColour_00367D90[2] = colour.b;
    g_sgShaderColour_00367D90[3] = colour.a;
    g_sgShaderTarget_0032C568->SetVertexShader_00160E08(
        g_sgShaderManager_0036788C->GetVertexShader(g_sgsMultiply4X.handle));
}

// PON_TEST: conv=thiscall args={0|1|2|0x40000100},{0|1|2} ret=void seeds=160 use=dev
// PON_TEST: stub=0x0015F3AC:{0|0|1|2|3|4|5|6|7|8|9|9|10|11|12|13|14|15|16|17|18|19|20|-1}
// PON_TEST: poke=0x00374E9C:{0|1|0x100} poke=0x00374EB0:int poke=0x00374EB4:ptr poke=0x00374EB8:int
// PON_TEST: poke=0x00374EBC:int poke=0x00374EC0:ptr poke=0x00374EC4:int poke=0x002E2A24:float use=actorcolour
PON_FUNC(0x0017A56D) void sgMaterial_Skeleton::Apply(void* object, int pass) {
    int p = sgGetDisplay_0015F1CC()->GetPass_0015F3AC();
    if (p == 5) {
        ApplyPass5(object);
        return;
    }
    if (p == 6) {
        ApplyColourPass(object);
        return;
    }
    int index = (int)object;
    g_sgMaterialActor = g_sgSkinnedObjects[index].actor;
    g_sgShaderColour_00367D90[0] = g_sgWhite_002D6F40[0];
    g_sgMaterialSkinA = g_sgSkinnedObjects[index].m_00;
    g_sgMaterialSkinB = g_sgSkinnedObjects[index].m_08;
    g_sgShaderColour_00367D90[1] = g_sgWhite_002D6F40[1];
    g_sgShaderColour_00367D90[2] = g_sgWhite_002D6F40[2];
    g_sgShaderColour_00367D90[3] = g_sgWhite_002D6F40[3];
    g_sgGraphicsDevice_003282D8->SetCullMode(0);
    switch (p) {
    case 0:
        if (g_sgMaterialPossessionPass) {
            ApplyPossession();
            return;
        }
        ApplyLit(index, 1, g_sgWhite_002D6F40);
        break;
    case 3:
        ApplyPass3();
        break;
    case 4:
    case 13:
    case 14:
    case 19:
        ApplyLit(index, 1, g_sgWhite_002D6F40);
        break;
    case 9: {
        g_sgGraphicsDevice_003282D8->SetTexture(0, g_sgCodevisionTexture_00312674);
        f32 t = (f32)(sgGetTime_0015E5DD() * (x87)g_sgPass9Scale);
        sgColour colour;
        colour.r = 0.0f;
        colour.g = 0.0f;
        colour.b = 0.0f;
        colour.a = 0.0f;
        sgMaterial_GetActorColour(g_sgMaterialActor, &colour, 0);
        g_sgShaderColour_00367D90[0] = colour.r * t;
        g_sgShaderColour_00367D90[1] = colour.g * t;
        g_sgShaderColour_00367D90[2] = colour.b * t;
        g_sgShaderColour_00367D90[3] = t;
        ApplyCodevision(index);
        break;
    }
    case 11:
        ApplyDOF();
        break;
    case 12:
        ApplyDepth(pass);
        break;
    case 15:
        ApplyPass15(index);
        break;
    case 16:
    case 17:
        ApplyNormalMap();
        break;
    case 18:
        ApplyShadow();
        break;
    }
}
