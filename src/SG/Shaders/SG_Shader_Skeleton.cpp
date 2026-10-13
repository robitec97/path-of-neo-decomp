// SG_Shader_Skeleton.cpp - the skinned (character) shaders: sgShader_Skeleton
// and the 1/2/4-bone classes derived from it, 0x001766DE-0x00177A31.
//
// File name: hypothesis (base class sgShader_Skeleton, RTTI; SG\Shaders like
// SG_Shader_Reflection.cpp). The file starts with out-of-line copies of inline
// functions (0x001766DE, 0x001766F6) and of two implicit constructors
// (0x0017670E, 0x00176772): they are only used by SetupLighting (0x0017692E),
// which MSVC compiled without optimisation (locals and loop counters kept in
// memory, an unfolded inline D3D call), so nothing was inlined into it. See
// docs/findings/SG_Shader_Skeleton.md.
//
// Slot 2 (vf02) of each class calls Setup (0x001770B1) with its own program
// id - except that the 2- and 4-bone classes reuse the 1-bone function where
// they do not override it (the DOF, ghosted, possession, NM, codevision and cel
// families use the 1-bone program for all bone counts).
#include "SU/SU_DataSet_Registration.h"

#include "SG/Shaders/SG_ShaderDevice.h"
#include "SG/Shaders/SG_ShaderPrograms.h"
#include "unknown/VectorMath.h"

// ---- externals ----------------------------------------------------------------------
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
void EmptyCtor_000FA33B();
PON_REF(0x000FA33B, &EmptyCtor_000FA33B);

// Out-of-line vector helpers of other files (thiscall), on local mirrors of
// Vec3/Vec4 so that every call stays a call as in the original.
struct sgLVec3 {
    f32 x, y, z;
    sgLVec3* Construct_000FA33B();                                   // empty constructor (folded)
    sgLVec3* Copy_00011000(const sgLVec3* src);                       // copy, returns this
    void Assign_00011019(const sgLVec3* src);                         // copy
    sgLVec3* Sub_00019E01(sgLVec3* result, const sgLVec3* b) const;   // *result = this - b
    x87 Length_000BB519() const;                                      // sqrt(x*x + y*y + z*z)
    x87 Normalize_00023E46();                                         // returns the length
};
PON_REF(0x000FA33B, &sgLVec3::Construct_000FA33B);
PON_REF(0x00011000, &sgLVec3::Copy_00011000);
PON_REF(0x00011019, &sgLVec3::Assign_00011019);
PON_REF(0x00019E01, &sgLVec3::Sub_00019E01);
PON_REF(0x000BB519, &sgLVec3::Length_000BB519);
PON_REF(0x00023E46, &sgLVec3::Normalize_00023E46);

struct sgLVec4 {
    f32 x, y, z, w;
    sgLVec4* Construct_000FA33B();                                    // empty constructor (folded)
    void Assign_000A971B(const sgLVec4* src);                         // copy
    sgLVec4* Set_001100C5(f32 x, f32 y, f32 z, f32 w);                // constructor (x, y, z, w)
    sgLVec4* SetVec3_000BAED0(const sgLVec3* v, f32 w);               // constructor (v, w)
    void SetPoint_00135784(const sgLVec3* v);                          // (v, 1)
};
PON_REF(0x000FA33B, &sgLVec4::Construct_000FA33B);
PON_REF(0x000A971B, &sgLVec4::Assign_000A971B);
PON_REF(0x001100C5, &sgLVec4::Set_001100C5);
PON_REF(0x000BAED0, &sgLVec4::SetVec3_000BAED0);
PON_REF(0x00135784, &sgLVec4::SetPoint_00135784);

// min / max / clamp on floats, returned with fld (cdecl).
x87 sgMin_000AF568(f32 a, f32 b);              // b > a ? a : b
x87 sgMax_00086DCC(f32 a, f32 b);              // a > b ? a : b
x87 sgClamp_000223F8(f32 v, f32 lo, f32 hi);
PON_REF(0x000AF568, &sgMin_000AF568);
PON_REF(0x00086DCC, &sgMax_00086DCC);
PON_REF(0x000223F8, &sgClamp_000223F8);

// The current view (0x00367894, read through 0x00157908): +0x04 and +0x10 are
// vectors (hypothesis: direction and position of the camera).
struct sgView {
    u8 m_00[4];
    sgLVec3 m_04;                                           // 0x04
    sgLVec3 m_10;                                           // 0x10
    sgLVec3 GetVector04() const;                            // 0x001766DE (this file)
    sgLVec3* GetPosition_0015790E(sgLVec3* result) const;   // 0x0015790E: m_10 by value
};
PON_REF(0x0015790E, &sgView::GetPosition_0015790E);
PON_OFFSET(sgView, m_10, 0x10);
sgView* sgGetView_00157908();
PON_REF(0x00157908, &sgGetView_00157908);
extern sgView* g_sgView_00367894;
PON_REF(0x00367894, &g_sgView_00367894);

// A light (+0 flags: 0x100 = distance attenuation).
struct sgLight {
    u32 flags;
    u8 m_04[4];
    sgLVec3 position;          // 0x08
    u8 m_14[0x20 - 0x14];
    f32 nearDist;              // 0x20
    f32 farDist;               // 0x24
    u8 colour[3];              // 0x28: r, g, b
    u8 m_2B[0xF8 - 0x2B];
    sgLVec3 direction;         // 0xF8
};
PON_OFFSET(sgLight, direction, 0xF8);

// An actor's light slots (64 bytes from +0x1B8): slot 0's colour is the
// ambient colour; flags 0x10 directional, 0x0C positional.
struct sgActorLight {
    u32 flags;
    u8 m_04[0x28 - 0x04];
    f32 colour[3];             // 0x28
    u8 m_34[0x38 - 0x34];
    sgLight* light;            // 0x38
    u8 m_3C[4];
};
PON_SIZE(sgActorLight, 0x40);

// The skeleton instance of an actor (+0x178).
struct sgSkinRanges {
    u8 m_00[4];
    s32 count;                 // 0x04
    u8 m_08[8];
    s16* pairs;                // 0x10: (start, count) per bone
};
struct sgSkinData {
    u8 m_00[0x4C];
    sgSkinRanges* ranges;      // 0x4C
};
struct sgSkinInstance {
    u8 m_000[0x420];
    sgSkinData* data;          // 0x420
    u8 m_424[0x5F8 - 0x424];
    u32 flags;                 // 0x5F8: bit 14 set: keep the actor's position for lighting
    u8 m_5FC[0x6F0 - 0x5FC];
    u32 boneMask;              // 0x6F0
    s32 boneStart[27];         // 0x6F4
    sgLVec3 lightPosition;     // 0x760
};
PON_OFFSET(sgSkinInstance, boneMask, 0x6F0);
PON_OFFSET(sgSkinInstance, lightPosition, 0x760);

// The actor being drawn (g_sgMaterialActor of SG_Material.cpp).
struct sgSkinActor {
    u8 m_000[0xCC];
    sgLVec3 position;          // 0xCC
    u8 m_0D8[0x178 - 0xD8];
    sgSkinInstance* skin;      // 0x178
    Mat4* bones;               // 0x17C
    u8 m_180[0x1B8 - 0x180];
    sgActorLight lights[4];    // 0x1B8
    u8 m_2B8[0x3F4 - 0x2B8];
    sgSkinActor* lightSource;  // 0x3F4: lit like this actor instead, when set
};
PON_OFFSET(sgSkinActor, lights, 0x1B8);
PON_OFFSET(sgSkinActor, lightSource, 0x3F4);
extern sgSkinActor* g_sgMaterialActor_00374EA0;
PON_REF(0x00374EA0, &g_sgMaterialActor_00374EA0);

// Skinned mesh parts (SG_Material.cpp's 0x00374EA8) and the render list's
// current skin info (+0x20: part index).
struct sgSkinPart {
    u8 m_00[0x2C];
    s32 bone;                  // 0x2C
    s32 extraCount;            // 0x30
    u8 m_34[8];
    s32* extraBones;           // 0x3C
};
struct sgSkinPairs {
    u8 m_00[8];
    s16* pairs;                // 0x08
};
struct sgSkinSet {
    u8 m_00[0x3C];
    sgSkinPairs* ranges;       // 0x3C
    u8 m_40[0x10];
    sgSkinPart* parts[1];      // 0x50
};
PON_OFFSET(sgSkinSet, parts, 0x50);
extern sgSkinSet* g_sgSkinSet_00374EA8;
PON_REF(0x00374EA8, &g_sgSkinSet_00374EA8);
struct sgSkinInfo {
    u8 m_00[0x20];
    s32 part;                  // 0x20
};
sgSkinInfo* sgGetSkinInfo_001687B0();
PON_REF(0x001687B0, &sgGetSkinInfo_001687B0);

// Shadow state (SG_RenderList.cpp).
struct sgShadowLight {
    u8 m_00[0x38];
    f32 position[3];           // 0x38
    u8 m_44[0x50 - 0x44];
    f32 nearDist;              // 0x50
    f32 farDist;               // 0x54
};
class sgShadowInfo {
public:
    const Mat4* GetMatrix_00168C6E();
    sgShadowLight* GetLight_00168C68();
    s32 HasRange_00168C7E();
};
PON_REF(0x00168C6E, &sgShadowInfo::GetMatrix_00168C6E);
PON_REF(0x00168C68, &sgShadowInfo::GetLight_00168C68);
PON_REF(0x00168C7E, &sgShadowInfo::HasRange_00168C7E);
sgShadowInfo* sgGetShadowInfo_001689CE();
PON_REF(0x001689CE, &sgGetShadowInfo_001689CE);

// SG_Material.cpp: specular (a, b, c) through pointers (the callers pass a fourth
// argument, 1, that it does not read); the actor's fade; SG_Display.cpp: time.
void sgMaterial_GetSpecular_0017893D(f32* a, f32* b, f32* c, int unused);
PON_REF(0x0017893D, &sgMaterial_GetSpecular_0017893D);
x87 sgMaterial_GetActorFade_001799B1(const sgSkinActor* actor);
PON_REF(0x001799B1, &sgMaterial_GetActorFade_001799B1);
x87 sgGetTime_0015E5DD();
PON_REF(0x0015E5DD, &sgGetTime_0015E5DD);

// Globals of other files.
extern sgGraphicsDevice* g_sgGraphicsDevice_0032C568;   // another pointer to the device
PON_REF(0x0032C568, &g_sgGraphicsDevice_0032C568);
extern f32 g_sgDOFConstants_00326F74[4];
PON_REF(0x00326F74, &g_sgDOFConstants_00326F74);
extern f32 g_sgDOFConstants_00327250[4];
PON_REF(0x00327250, &g_sgDOFConstants_00327250);
extern const f32 g_sgWhite_002D6F40[4];                 // (1, 1, 1, 1)
PON_REF(0x002D6F40, &g_sgWhite_002D6F40);

// ---- data -----------------------------------------------------------------------------
#define SG_PROGRAM_DEFINE(addr, type, name, value) PON_DATA(addr) type name = value;
SG_SKELETON_PROGRAMS(SG_PROGRAM_DEFINE)

// .data
PON_DATA(0x002E2668) f32 g_sgGhostConstant = 1.0f;          // ghosted vertex constant 0x55 .w
PON_DATA(0x002E2694) f32 g_sgPossessionRange = 10.0f;
PON_DATA(0x002E26CC) f32 g_sgCodevisionColourA[4] = {0.4f, 0.8f, 0.75f, 1.0f};
PON_DATA(0x002E26DC) f32 g_sgCodevisionColourB[4] = {0.0f, 0.0f, 0.0f, 1.0f};
PON_DATA(0x002E26EC) s32 g_sgLightingOne = 1;                // converted to float
PON_DATA(0x002E26F0) f32 g_sgLightAttenuationScale = 1.32f;
PON_DATA(0x002E26F4) f32 g_sgAmbientScale = 0.5f;
PON_DATA(0x002E26F8) f32 g_sgSkinTexScaleV = -0.6f;
PON_DATA(0x002E26FC) f32 g_sgSkinTexScaleU = 0.6f;
PON_DATA(0x002E2700) f32 g_sgCodevisionPixelConstant = 0.65f;
PON_DATA(0x002E2704) f32 g_sgCodevisionTimeScale = 1.0f;
PON_DATA(0x002E2708) f32 g_sgGhostEdgeScale = 2.0f;
PON_DATA(0x002E270C) f32 g_sgGhostEdgeBias = -0.5f;
PON_DATA(0x002E2710) f32 g_sgGhostFadeScaleA = 5.0f;
PON_DATA(0x002E2714) f32 g_sgGhostFadeScaleB = 0.5f;
PON_DATA(0x002E2718) f32 g_sgGhostConstantX = 4.0f;
PON_DATA(0x002E271C) f32 g_sgPossessionScale = 300.0f;
PON_DATA(0x002E2720) f32 g_sgPossessionNear = 0.4f;
PON_DATA(0x002E2724) f32 g_sgPossessionFar = 5.0f;
PON_DATA(0x002E2728) f32 g_sgPossessionConstant = 5.0f;
// .bss
PON_DATA(0x00367D70) s32 g_sgBoneRegisters;          // 4-float registers of bone matrices in use
PON_DATA(0x00367D74) sgSkinPart* g_sgSkinPart;        // the part being drawn (also read by 0x0015F3E8)
PON_DATA(0x00367D78) f32 g_sgGhostFade;
PON_DATA(0x00367D7C) f32 g_sgPossessionValue;
PON_DATA(0x00367D80) f32 g_sgPossessionColour[4];
// Constructed as a copy of (1, 1, 1, 1) by the dynamic initialiser 0x0021A3BF;
// also written by SG_Material.cpp.
PON_DATA(0x00367D90) f32 g_sgSkinColour[4];
PON_DATA(0x00367DA0) Mat4 g_sgObjectMatrix;           // identity copy (dynamic initialiser 0x0021A403)
PON_DATA(0x00367DE0) f32 g_sgPossessionConstants[24]; // six registers
PON_DATA(0x00367E40) f32 g_sgSkinVector[3];           // copy of 0x0030BFC0 (0x0021A3D2); never read
PON_DATA(0x00367E50) u32 g_sgBoneConstants[64 * 12];  // per bone three rows (transposed 4x3)
// Function-local statics of SetupLighting and of the ghosted shader, with
// their guard words (written out as MSVC laid them out).
PON_DATA(0x00368A50) sgLVec4 g_sgLightingGrey;         // (0.3, 0.3, 0.3, 1)
PON_DATA(0x00368A60) sgLVec4 g_sgLightingBlack;        // (0, 0, 0, 1)
PON_DATA(0x00368A70) u32 g_sgLightingGuard;
PON_DATA(0x00368A74) f32 g_sgGhostColour[4];           // (0, 0.65, 1, 0.05)
PON_DATA(0x00368A84) u32 g_sgGhostColourGuard;
PON_DATA(0x00368A88) s32 g_sgGhostCullMode;            // never written: 0

// Constant blocks of SetupLighting: their constructors are the implicit
// ones (array constructor + out-of-line empty Vec4 constructor), written out.
struct sgVSLighting {        // vertex constants 75-84
    sgLVec4 direction[3];
    sgLVec4 colour[3];
    sgLVec4 ambient;
    sgLVec4 viewPosition;
    sgLVec4 viewVector;
    sgLVec4 specular;
    sgVSLighting();
};
PON_SIZE(sgVSLighting, 0xA0);
struct sgPSLighting {        // pixel constants 0-4
    sgLVec4 one;
    sgLVec4 colour[3];
    sgLVec4 ambient;
    sgPSLighting();
};
PON_SIZE(sgPSLighting, 0x50);

// ---- fixtures ---------------------------------------------------------------------------
// The device (sgGraphicsDevice_Xbox vftable) at 0x4D000000: stage textures with
// sizes >= 2^31 too (slot 43 runs), the render target (slot 55 runs; its size
// slots are stubs).
// PON_FIXTURE dev: poke=0x003282D8:0x4D000000 poke=0x4D000000:0x002AD89C poke=0x0032C568:0x4D000000
// PON_FIXTURE dev: poke=0x4D000090:0x4C100000 poke=0x4D00009C:0x4C200000 execute=0x00160EC3,0x0016094E
// PON_FIXTURE dev: poke=0x4C100004:{640|0x80000001|0xFFFFFFFF|3|0x7FFFFFC1} poke=0x4C100008:{480|0x80000000|1|7}
// PON_FIXTURE dev: poke=0x4C200004:{256|0x80000001|5} poke=0x4C200008:{0xFFFFFF81|128|3}
// PON_FIXTURE dev: poke=0x4D00024C:0x4C300000
// The D3D constant setters run for real (vertex constants land in the shadow
// table 0x0022ADA0 and the push buffer at 0x4C800000, pixel constants in the
// D3D device at 0x4CA00000).
// PON_FIXTURE d3d: poke=0x0022BE60:0x4C800000 poke=0x0022BE64:0x4C900000
// PON_FIXTURE d3d: execute=0x00160E3F,0x0021F2F0,0x0021F3F0,0x00160E67,0x0021D570,0x0021F290,0x0021F340,0x0021F4D0
// PON_FIXTURE d3d: poke=0x0022BE58:0x4CA00000 poke=0x4CA00000:0x4CB00000 poke=0x4CA00004:0x4CC00000
// PON_FIXTURE d3d: poke=0x4CA00784:0x4CD00000 poke=0x4CD00008:0x4CE00000
// Distinct program ids (all 0xFFFFB000 in the image).
// PON_FIXTURE ids: poke=0x002E24C0:0x5A2E24C0 poke=0x002E24CC:0x5A2E24CC poke=0x002E24E4:0x5A2E24E4
// PON_FIXTURE ids: poke=0x002E24F0:0x5A2E24F0 poke=0x002E24FC:0x5A2E24FC poke=0x002E2508:0x5A2E2508
// PON_FIXTURE ids: poke=0x002E2514:0x5A2E2514 poke=0x002E252C:0x5A2E252C poke=0x002E2550:0x5A2E2550
// PON_FIXTURE ids: poke=0x002E2574:0x5A2E2574 poke=0x002E2598:0x5A2E2598 poke=0x002E25C0:0x5A2E25C0
// PON_FIXTURE ids: poke=0x002E25E4:0x5A2E25E4 poke=0x002E2608:0x5A2E2608 poke=0x002E262C:0x5A2E262C
// PON_FIXTURE ids: poke=0x002E265C:0x5A2E265C poke=0x002E2684:0x5A2E2684
// The view at 0x4A700000 (defined floats).
// PON_FIXTURE view: poke=0x00367894:0x4A700000 poke=0x4A700004:float poke=0x4A700008:float
// PON_FIXTURE view: poke=0x4A70000C:float poke=0x4A700010:float poke=0x4A700014:float poke=0x4A700018:float
// The pure helpers run for real so that computed values reach the constants.
// PON_FIXTURE vec: execute=0x00011000,0x00011019,0x000A971B,0x001100C5,0x000BAED0,0x00135784,0x00019E01
// PON_FIXTURE vec: execute=0x000AF568,0x00086DCC,0x000223F8,0x0015790E,0x001766DE,0x00157908,0x001766F6
// PON_FIXTURE vec: execute=0x0017893D,0x001101ED

// ---- functions --------------------------------------------------------------------------

// Out-of-line copy of an inline accessor of the view (used by SetupLighting).
// The original copies the first float through the x87 stack (fld/fstp); the
// fixture gives defined floats.
// PON_TEST: conv=thiscall args=ptr ret=ptr use=view this=0x4A700000
PON_FUNC(0x001766DE) sgLVec3 sgView::GetVector04() const {
    return m_04;
}

// Out-of-line copy of an inline accessor (used by SetupLighting).
// PON_TEST: ret=ptr
PON_FUNC(0x001766F6) sgSkinActor* sgShader_GetMaterialActor() {
    return g_sgMaterialActor_00374EA0;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001766FC) sgShader_Skeleton::sgShader_Skeleton() {}

// Implicit constructor of the vertex lighting block (unoptimised in the original).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0017670E) sgVSLighting::sgVSLighting() {
    VectorConstructorIterator_00011087(direction, 16, 3, (void*)&EmptyCtor_000FA33B);
    VectorConstructorIterator_00011087(colour, 16, 3, (void*)&EmptyCtor_000FA33B);
    ambient.Construct_000FA33B();
    viewPosition.Construct_000FA33B();
    viewVector.Construct_000FA33B();
    specular.Construct_000FA33B();
}

// Implicit constructor of the pixel lighting block (unoptimised in the original).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00176772) sgPSLighting::sgPSLighting() {
    one.Construct_000FA33B();
    VectorConstructorIterator_00011087(colour, 16, 3, (void*)&EmptyCtor_000FA33B);
    ambient.Construct_000FA33B();
}

// Vertex constants from -50 (register 46) on: the bone matrices in use.
// PON_TEST: conv=thiscall args=int ret=void seeds=32 use=dev
// PON_TEST: poke=0x00367D70:{0|3|6|12}
PON_FUNC(0x001767A6) void sgShader_Skeleton::SetBoneConstants(int unused) {
    g_sgGraphicsDevice_003282D8->SetVertexShaderConstant(-50, g_sgBoneConstants, g_sgBoneRegisters);
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x001767C4) void sgShader_SetCodevisionColourA(const f32* colour) {
    g_sgCodevisionColourA[0] = colour[0];
    g_sgCodevisionColourA[1] = colour[1];
    g_sgCodevisionColourA[2] = colour[2];
    g_sgCodevisionColourA[3] = colour[3];
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x001767FC) void sgShader_SetCodevisionColourB(const f32* colour) {
    g_sgCodevisionColourB[0] = colour[0];
    g_sgCodevisionColourB[1] = colour[1];
    g_sgCodevisionColourB[2] = colour[2];
    g_sgCodevisionColourB[3] = colour[3];
}

// Called from 0x0016901A; the vector is never read.
// PON_TEST: args=ptr ret=void
PON_FUNC(0x00176834) void sgShader_SetSkinVector(const f32* v) {
    g_sgSkinVector[0] = v[0];
    g_sgSkinVector[1] = v[1];
    g_sgSkinVector[2] = v[2];
}

// The object matrix for the fast codevision shader, transposed.
// PON_TEST: args=ptr ret=void
PON_FUNC(0x0017685F) void sgShader_SetObjectMatrix(const Mat4* matrix) {
    g_sgObjectMatrix = *matrix;
    g_sgObjectMatrix.Transpose();
}

// No Setup: vertex constants 0-3 = the object matrix, 0x41 = the skin colour.
// PON_TEST: conv=thiscall ret=void seeds=32 use=dev use=d3d
// PON_TEST: poke=0x00367DA0:float poke=0x00367DDC:float poke=0x00367D90:float poke=0x00367D9C:float
PON_FUNC(0x00176878) void sgShader_SkeletonFast_Codevision::vf02() {
    g_sgGraphicsDevice_003282D8->SetVertexShaderConstant(0, &g_sgObjectMatrix, 4);
    D3D_SetVertexShaderConstant(0x41, g_sgSkinColour, 1);
}

// PON_TEST: args=float ret=void
PON_FUNC(0x0017689E) void sgShader_SetGhostConstant(float value) {
    g_sgGhostConstant = value;
}

// PON_TEST: args=float ret=void
PON_FUNC(0x001768AD) void sgShader_SetGhostFade(float fade) {
    g_sgGhostFade = fade;
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x001768BC) void sgShader_SetPossessionVector(const f32* v) {
    g_sgPossessionConstants[16] = v[0];
    g_sgPossessionConstants[17] = v[1];
    g_sgPossessionConstants[18] = v[2];
}

// PON_TEST: args=float ret=void
PON_FUNC(0x001768E7) void sgShader_SetPossessionValue(float value) {
    g_sgPossessionValue = value;
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x001768F6) void sgShader_SetPossessionColour(const f32* colour) {
    g_sgPossessionColour[0] = colour[0];
    g_sgPossessionColour[1] = colour[1];
    g_sgPossessionColour[2] = colour[2];
    g_sgPossessionColour[3] = colour[3];
}

// The light constants of the drawn actor (or of the actor it takes its light
// from): vertex constants 75-84 = three light directions (w 0), three light
// colours, the ambient colour, the view's position and vector (w 1), the
// specular (c, b - a, a, 0); pixel constants 0-4 = (1, 1, 1, 1), the three light
// colours, the ambient colour.
// Light colour = byte colour * f clamped to [0, 1], f = 1/255, times
// 1.32 * (1 - min(max(distance - near, 0) / (far - near), 1)) for lights with
// flag 0x100 (no attenuation when far <= near). Ambient = min((ambient + 1) *
// 0.5/255, 1).
//
// Compiled without optimisation in the original. Its exception frame has a
// try/catch around the light vector subtraction (the catch, 0x00176BDF, returns
// to the loop increment: `catch (...) { continue; }`); the reconstruction is
// built without exceptions and nothing throws there, so it is left out. The
// inline D3D constant call tests its constant count (10) at run time: the
// count 1 and 4 branches cannot run (dead, the count is `push 0xA; pop eax`).
// PON_TEST: conv=thiscall ret=void seeds=128 use=dev use=d3d use=view use=vec
// PON_TEST: dead=0x00176EFF-0x00176F10 dead=0x00176F1A-0x00176F2B
// PON_TEST: poke=0x00374EA0:0x4A000000 poke=0x4A000178:{0|0x4A100000} poke=0x4A1005F8:{0|0x4000}
// PON_TEST: poke=0x4A0003F4:{0|0|0x4A000000|0x4A600000} poke=0x4A0001E0:float poke=0x4A0001E8:float
// PON_TEST: poke=0x4A000230:{0x4A300000|0} poke=0x4A000270:{0x4A400000|0x4A300000|0} poke=0x4A0002B0:{0x4A500000|0}
// PON_TEST: poke=0x4A0001F8:{0|0x10|4|8|0x14} poke=0x4A000238:{0|0x10|4|0xC} poke=0x4A000278:{0x10|8|0}
// PON_TEST: poke=0x4A300000:{0|0x100|0x100} poke=0x4A400000:{0x100|0} poke=0x4A500000:{0x100|0x101}
// PON_TEST: poke=0x4A300020:{0x3F800000|0x41200000|0} poke=0x4A300024:{0x41200000|0x3F800000|0x42C80000|0x7FC00000}
// PON_TEST: poke=0x4A400020:float poke=0x4A400024:float poke=0x4A500024:{0x40000000|0}
// PON_TEST: poke=0x4A300028:int poke=0x4A400028:int poke=0x4A500028:int
// PON_TEST: poke=0x4A300008:float poke=0x4A30000C:float poke=0x4A300010:float poke=0x4A3000F8:float
// PON_TEST: poke=0x00374E78:float poke=0x00374E74:float poke=0x00374E70:float
PON_FUNC(0x0017692E) void sgShader_Skeleton::SetupLighting() {
    sgSkinActor* actor = sgShader_GetMaterialActor();
    sgVSLighting vs;
    f32 inv255 = 0.003921569f;
    if (!(g_sgLightingGuard & 1)) {
        g_sgLightingGuard |= 1;
        g_sgLightingBlack.Set_001100C5(0.0f, 0.0f, 0.0f, 1.0f);
    }
    if (!(g_sgLightingGuard & 2)) {
        g_sgLightingGuard |= 2;
        g_sgLightingGrey.Set_001100C5(0.3f, 0.3f, 0.3f, 1.0f);
    }
    sgLVec3 position;
    position.Copy_00011000(&actor->position);
    if (actor->skin != NULL && !(actor->skin->flags & 0x4000))
        position.Assign_00011019(&actor->skin->lightPosition);
    for (int i = 0; i < 3; i++)
        vs.colour[i].Assign_000A971B(&g_sgLightingBlack);
    vs.ambient.Assign_000A971B(&g_sgLightingGrey);
    f32 ambientScale = inv255 * g_sgAmbientScale;
    sgSkinActor* source = actor;
    if (actor->lightSource != NULL)
        source = actor->lightSource;
    f32 white[4];
    white[0] = g_sgWhite_002D6F40[0];
    white[1] = g_sgWhite_002D6F40[1];
    white[2] = g_sgWhite_002D6F40[2];
    white[3] = 1.0f;
    vs.ambient.x = (f32)sgMin_000AF568((source->lights[0].colour[0] + white[0]) * ambientScale, 1.0f);
    vs.ambient.y = (f32)sgMin_000AF568((source->lights[0].colour[1] + white[1]) * ambientScale, 1.0f);
    vs.ambient.z = (f32)sgMin_000AF568((source->lights[0].colour[2] + white[2]) * ambientScale, 1.0f);
    for (int i = 1; i < 4; i++) {
        if (source->lights[i].light == NULL)
            continue;
        sgLight* light = source->lights[i].light;
        sgLVec3 delta;
        delta.Construct_000FA33B();
        {
            sgLVec3 difference;
            delta.Assign_00011019(light->position.Sub_00019E01(&difference, &position));
        }
        f32 scale = inv255;
        if (light->flags & 0x100) {
            f32 distance = (f32)delta.Length_000BB519();
            f32 range = light->farDist - light->nearDist;
            f32 attenuation = 1.0f;
            if (range > 0.0f) {
                attenuation = (f32)(sgMax_00086DCC(distance - light->nearDist, 0.0f) / (x87)range);
                attenuation = (f32)((x87)1.0f - sgMin_000AF568(attenuation, 1.0f));
            }
            scale = attenuation * g_sgLightAttenuationScale * scale;
        }
        vs.colour[i - 1].x = (f32)sgClamp_000223F8((f32)light->colour[0] * scale, 0.0f, 1.0f);
        vs.colour[i - 1].y = (f32)sgClamp_000223F8((f32)light->colour[1] * scale, 0.0f, 1.0f);
        vs.colour[i - 1].z = (f32)sgClamp_000223F8((f32)light->colour[2] * scale, 0.0f, 1.0f);
        if (source->lights[i].flags & 0x10) {
            sgLVec4 direction;
            vs.direction[i - 1].Assign_000A971B(direction.SetVec3_000BAED0(&light->direction, 0.0f));
        } else if (source->lights[i].flags & 0xC) {
            sgLVec3 toLight;
            light->position.Sub_00019E01(&toLight, &position);
            toLight.Normalize_00023E46();
            sgLVec4 direction;
            vs.direction[i - 1].Assign_000A971B(direction.SetVec3_000BAED0(&toLight, 0.0f));
        }
    }
    sgView* view = sgGetView_00157908();
    sgLVec3 viewPosition;
    vs.viewPosition.SetPoint_00135784(view->GetPosition_0015790E(&viewPosition));
    sgLVec3 viewVector = view->GetVector04();
    vs.viewVector.SetPoint_00135784(&viewVector);
    f32 a, b, c;
    sgMaterial_GetSpecular_0017893D(&a, &b, &c, 1);
    vs.specular.x = c;
    vs.specular.y = b - a;
    vs.specular.z = a;
    vs.specular.w = 0.0f;
    D3D_SetVertexShaderConstant(75, &vs, 10);
    sgPSLighting ps;
    sgLVec4 one;
    ps.one.Assign_000A971B(one.Set_001100C5((f32)g_sgLightingOne, (f32)g_sgLightingOne, (f32)g_sgLightingOne,
                                            (f32)g_sgLightingOne));
    ps.colour[0].Assign_000A971B(&vs.colour[0]);
    ps.colour[1].Assign_000A971B(&vs.colour[1]);
    ps.colour[2].Assign_000A971B(&vs.colour[2]);
    ps.ambient.Assign_000A971B(&vs.ambient);
    D3DDevice_SetPixelShaderConstant(0, &ps, 5);
}

// Copies `count` bone matrices (transposed, three rows each) into the bone
// constants from bone `start` on and raises the register count to
// 3 * (start + count). /GL convention: start in EAX, count in ECX.
// PON_TEST: args={0|1|5},{0|1|2|3},ptr ret=void seeds=48 poke=0x00367D70:{0|3|9|30}
PON_FUNC(0x00176FFD) void sgShader_LoadBones(int start, int count, const Mat4* bones) {
    int end = start * 3 + count * 3;
    if (!(g_sgBoneRegisters > end))
        g_sgBoneRegisters = end;
    if (count > 0) {
        u32* d = &g_sgBoneConstants[start * 12];
        const u32* s = (const u32*)bones;
        do {
            d[0] = s[0];
            d[1] = s[4];
            d[2] = s[8];
            d[3] = s[12];
            d[4] = s[1];
            d[5] = s[5];
            d[6] = s[9];
            d[7] = s[13];
            d[8] = s[2];
            d[9] = s[6];
            d[10] = s[10];
            d[11] = s[14];
            d += 12;
            s += 16;
        } while (--count != 0);
    }
}

// Harness workaround: the harness records ECX for calls to 0x00176FFD (Ghidra
// takes it for thiscall), but there ECX is the /GL register argument `count`,
// already compared as a leading argument. The empty asm only makes ECX hold
// `count` at the call, as in the original; it changes no behaviour.
static inline __attribute__((always_inline)) void LoadBonesWithEcx(int start, int count, const Mat4* bones) {
    asm volatile("" : : "c"(count));
    sgShader_LoadBones(start, count, bones);
}

// Common setup of the skinned shaders: no culling; loads the bone matrices of
// the part being drawn (the render list's skin info selects it): all bones of
// the skeleton, or, when the part's bone is in the instance's mask, that bone's
// range plus the part's extra bones; sets the vertex shader `shaderId` only
// when the part's bone is valid and not in the mask; then the bone constants
// and vertex constants 0x41-0x42 = skin colour, (0.6 / texture width, -0.6 /
// texture height, 0, 0) of stage 0.
// PON_TEST: conv=thiscall args={0x5A000001|0x5A000002} ret=void seeds=128 use=dev use=d3d
// PON_TEST: execute=0x001687B0,0x001767A6 poke=0x0033EA3C:0x4B000000 poke=0x4B000020:{0|1|-1|0}
// PON_TEST: poke=0x00374EA0:0x4A000000 poke=0x4A000178:{0x4A100000|0x4A100000|0} poke=0x4A00017C:0x4A800000
// PON_TEST: poke=0x4A100420:{0x4A200000|0} poke=0x4A20004C:0x4A300000 poke=0x4A300004:{1|2|9}
// PON_TEST: poke=0x4A300010:0x4A400000 poke=0x4A400000:0x00020001 poke=0x4A400004:0x00010003
// PON_TEST: poke=0x4A400008:0x00030000 poke=0x4A1006F0:{0|2|1|0x80000000|0xFFFFFFFF} poke=0x4A1006F4:{0|4}
// PON_TEST: poke=0x4A1006F8:{1|2} poke=0x00374EA8:0x4B100000 poke=0x4B10003C:{0|0x4B400000}
// PON_TEST: poke=0x4B400008:0x4A400000 poke=0x4B100050:0x4B200000 poke=0x4B100054:0x4B200100
// PON_TEST: poke=0x4B20002C:{0|1|-1|2} poke=0x4B20012C:{1|0} poke=0x4B200030:{0|1|2} poke=0x4B200130:{2|0}
// PON_TEST: poke=0x4B20003C:0x4B300000 poke=0x4B20013C:0x4B300000 poke=0x4B300000:{0|1|2} poke=0x4B300004:{3|0}
PON_FUNC(0x001770B1) void sgShader_Skeleton::Setup(u32 shaderId) {
    sgGraphicsDevice* device = g_sgGraphicsDevice_003282D8;
    device->SetCullMode(0);
    sgSkinInfo* info = sgGetSkinInfo_001687B0();
    sgSkinActor* actor = g_sgMaterialActor_00374EA0;
    sgSkinInstance* skin = actor->skin;
    sgSkinData* data = NULL;
    if (skin != NULL)
        data = skin->data;
    int index = info->part;
    sgSkinSet* set = g_sgSkinSet_00374EA8;
    if (index < 0)
        return;
    sgSkinPart* part = set->parts[index];
    g_sgSkinPart = part;
    int bone = part->bone;
    g_sgBoneRegisters = 0;
    int start = 0;
    int count;
    if (bone >= 0 && (skin->boneMask & (1u << (bone & 31)))) {
        const s16* range = (set->ranges != NULL ? set->ranges->pairs : data->ranges->pairs) + bone * 2;
        start = range[0] + skin->boneStart[bone];
        count = range[1];
    } else if (bone >= 0) {
        count = data != NULL ? data->ranges->count : 1;
        g_sgGraphicsDevice_003282D8->SetVertexShader(shaderId, 0);
    } else {
        count = data != NULL ? data->ranges->count : 1;
    }
    LoadBonesWithEcx(0, count, actor->bones + start);
    if (skin != NULL && (skin->boneMask & (1u << (bone & 31)))) {
        for (int i = 0; i < part->extraCount; i++)
            LoadBonesWithEcx(count + i, 1, actor->bones + part->extraBones[i]);
    }
    SetBoneConstants(0);
    sgTextureInfo* texture = device->GetTexture(0);
    f32 c[8];
    c[0] = g_sgSkinColour[0];
    c[1] = g_sgSkinColour[1];
    c[2] = g_sgSkinColour[2];
    c[3] = g_sgSkinColour[3];
    c[4] = (f32)((x87)g_sgSkinTexScaleU / (x87)texture->width);
    c[5] = (f32)((x87)g_sgSkinTexScaleV / (x87)texture->height);
    c[6] = 0.0f;
    c[7] = 0.0f;
    D3D_SetVertexShaderConstant(0x41, c, 2);
}

// The codevision constants: vertex 75-76 = (view vector, 1), colour B; pixel
// 0-2 = (0, 1, 0, 0), colour A * time, (0.65, 0.65, 0.65, 0.65).
// Also called by SG_Material.cpp.
// PON_TEST: ret=void seeds=48 use=dev use=d3d use=view
// PON_TEST: poke=0x002E26CC:float poke=0x002E26D8:float poke=0x002E26DC:float poke=0x002E26E8:float
PON_FUNC(0x001772A5) void sgShader_SetupCodevision() {
    sgView* view = g_sgView_00367894;
    f32 v[8];
    v[0] = view->m_04.x;
    v[1] = view->m_04.y;
    v[2] = view->m_04.z;
    v[3] = 1.0f;
    v[4] = g_sgCodevisionColourB[0];
    v[5] = g_sgCodevisionColourB[1];
    v[6] = g_sgCodevisionColourB[2];
    v[7] = g_sgCodevisionColourB[3];
    D3D_SetVertexShaderConstant(75, v, 2);
    f32 p[12];
    p[0] = 0.0f;
    p[1] = 1.0f;
    p[2] = 0.0f;
    p[3] = 0.0f;
    p[4] = g_sgCodevisionColourA[0];
    p[5] = g_sgCodevisionColourA[1];
    p[6] = g_sgCodevisionColourA[2];
    p[7] = g_sgCodevisionColourA[3];
    f32 t = (f32)(sgGetTime_0015E5DD() * (x87)g_sgCodevisionTimeScale);
    p[4] = p[4] * t;
    p[5] = p[5] * t;
    p[6] = p[6] * t;
    p[7] = p[7] * t;
    p[8] = g_sgCodevisionPixelConstant;
    p[9] = g_sgCodevisionPixelConstant;
    p[10] = g_sgCodevisionPixelConstant;
    p[11] = g_sgCodevisionPixelConstant;
    D3DDevice_SetPixelShaderConstant(0, p, 3);
}

// Slot 2 of sgShader_1Bone_DOF, sgShader_2Bone_DOF and sgShader_4Bone_DOF (all
// with the 1-bone program): vertex constants 0x41-0x43 = the two DOF constant
// vectors (0x00326F74, 0x00327250), (view position, 0).
// PON_TEST: conv=thiscall ret=void seeds=32 use=dev use=d3d use=view use=ids
// PON_TEST: poke=0x00326F74:float poke=0x00326F80:float poke=0x00327250:float poke=0x0032725C:float
PON_FUNC(0x001773FE) void sgShader_1Bone_DOF::vf02() {
    Setup(g_sgShader_1Bone_DOF_id);
    sgView* view = g_sgView_00367894;
    sgGraphicsDevice* device = g_sgGraphicsDevice_003282D8;
    f32 c[12];
    c[0] = g_sgDOFConstants_00326F74[0];
    c[1] = g_sgDOFConstants_00326F74[1];
    c[2] = g_sgDOFConstants_00326F74[2];
    c[3] = g_sgDOFConstants_00326F74[3];
    c[4] = g_sgDOFConstants_00327250[0];
    c[5] = g_sgDOFConstants_00327250[1];
    c[6] = g_sgDOFConstants_00327250[2];
    c[7] = g_sgDOFConstants_00327250[3];
    c[8] = view->m_10.x;
    c[9] = view->m_10.y;
    c[10] = view->m_10.z;
    c[11] = 0.0f;
    device->SetVertexShaderConstant(0x41, c, 3);
}

// PON_TEST: conv=thiscall ret=void seeds=8 use=ids
PON_FUNC(0x001774BA) void sgShader_1Bone_DepthOnly::vf02() {
    Setup(g_sgShader_1Bone_DepthOnly_id);
}

// PON_TEST: conv=thiscall ret=void seeds=8 use=ids
PON_FUNC(0x001774C6) void sgShader_2Bone_DepthOnly::vf02() {
    Setup(g_sgShader_2Bone_DepthOnly_id);
}

// PON_TEST: conv=thiscall ret=void seeds=8 use=ids
PON_FUNC(0x001774D2) void sgShader_4Bone_DepthOnly::vf02() {
    Setup(g_sgShader_4Bone_DepthOnly_id);
}

// PON_TEST: conv=thiscall ret=void seeds=8 use=ids
PON_FUNC(0x001774DE) void sgShader_1BoneLit::vf02() {
    Setup(g_sgShader_1BoneLit_id);
    SetupLighting();
}

// Slot 2 of sgShader_2BoneLit and sgShader_4BoneLit (one folded body).
// PON_TEST: conv=thiscall ret=void seeds=8
PON_FUNC(0x001774F4) void sgShader_2BoneLit::vf02() {
    sgShader_1BoneLit::vf02();
}

// PON_TEST: conv=thiscall ret=void seeds=8 use=ids
PON_FUNC(0x001774F9) void sgShader_1BoneLitMapped::vf02() {
    Setup(g_sgShader_1BoneLitMapped_id);
    SetupLighting();
}

// Slot 2 of sgShader_2BoneLitMapped and sgShader_4BoneLitMapped (one folded body).
// PON_TEST: conv=thiscall ret=void seeds=8
PON_FUNC(0x0017750F) void sgShader_2BoneLitMapped::vf02() {
    sgShader_1BoneLitMapped::vf02();
}

// PON_TEST: conv=thiscall ret=void seeds=8 use=ids
PON_FUNC(0x00177514) void sgShader_1BoneUnlit::vf02() {
    Setup(g_sgShader_1BoneUnlit_id);
}

// Slot 2 of sgShader_2BoneUnlit and sgShader_4BoneUnlit (one folded body).
// PON_TEST: conv=thiscall ret=void seeds=8
PON_FUNC(0x00177520) void sgShader_2BoneUnlit::vf02() {
    sgShader_1BoneUnlit::vf02();
}

// Slot 2 of the 1/2/4-bone shadow receivers: vertex constants 75-81 = the
// shadow matrix, (light position, 0), (near, far, 1 / (far - near), 0) or
// (0, 0, 0, 1) without a range, the actor's fade in all four.
// PON_TEST: conv=thiscall ret=void seeds=64 use=dev use=d3d use=ids use=vec
// PON_TEST: execute=0x001689CE,0x00168C6E,0x00168C68,0x00168C7E,0x001799B1 poke=0x0033EA60:0x4B500000
// PON_TEST: poke=0x0033EA58:{0|1|2} poke=0x0033EA5C:0x4B600000 poke=0x0033EA54:{0|1}
// PON_TEST: poke=0x4B500020:{0|1} poke=0x4B500024:{1|0} poke=0x4B600050:float poke=0x4B600054:float
// PON_TEST: poke=0x4B600038:float poke=0x4B600040:float poke=0x4B5000A0:float poke=0x4B5000DC:float
// PON_TEST: poke=0x00374EA0:0x4A000000 poke=0x4A00013C:{0|0x3F800000|0x42C80000|0x3C000000}
// PON_TEST: poke=0x4A000134:{0x3F800000|0x40000000|0x3E000000}
PON_FUNC(0x00177525) void sgShader_1Bone_ShadowReceiver::vf02() {
    Setup(g_sgShader_1Bone_ShadowReceiver_id);
    sgShadowInfo* info = sgGetShadowInfo_001689CE();
    struct {
        Mat4 matrix;
        f32 v[12];
    } c;
    c.matrix = *info->GetMatrix_00168C6E();
    sgShadowLight* light = info->GetLight_00168C68();
    c.v[0] = light->position[0];
    c.v[1] = light->position[1];
    c.v[2] = light->position[2];
    c.v[3] = 0.0f;
    if (info->HasRange_00168C7E() != 0) {
        c.v[4] = light->nearDist;
        c.v[5] = light->farDist;
        c.v[6] = 1.0f / (light->farDist - light->nearDist);
        c.v[7] = 0.0f;
    } else {
        c.v[4] = 0.0f;
        c.v[5] = 0.0f;
        c.v[6] = 0.0f;
        c.v[7] = 1.0f;
    }
    f32 fade = (f32)sgMaterial_GetActorFade_001799B1(g_sgMaterialActor_00374EA0);
    c.v[8] = fade;
    c.v[9] = fade;
    c.v[10] = fade;
    c.v[11] = fade;
    g_sgGraphicsDevice_003282D8->SetVertexShaderConstant(75, &c, 7);
}

// Slot 2 of the 1/2/4-bone cel shaders.
// PON_TEST: conv=thiscall ret=void seeds=8 use=ids
PON_FUNC(0x0017760E) void sgShader_1BoneCel::vf02() {
    Setup(g_sgShader_1BoneCel_id);
    SetupLighting();
}

// Slot 2 of the 1/2/4-bone normal map pass 0 shaders.
// PON_TEST: conv=thiscall ret=void seeds=8 use=ids
PON_FUNC(0x00177624) void sgShader_1Bone_NM_Pass0::vf02() {
    Setup(g_sgShader_1Bone_NM_Pass0_id);
    SetupLighting();
}

// Slot 2 of the 1/2/4-bone normal map pass 1 shaders: vertex constants 75-76
// = (view position, 0), specular (c, b - a, a, 0).
// PON_TEST: conv=thiscall ret=void seeds=32 use=dev use=d3d use=ids use=view use=vec
// PON_TEST: poke=0x00374E78:float poke=0x00374E74:float poke=0x00374E70:float
PON_FUNC(0x0017763A) void sgShader_1Bone_NM_Pass1::vf02() {
    Setup(g_sgShader_1Bone_NM_Pass1_id);
    sgView* view = g_sgView_00367894;
    f32 v[8];
    v[0] = view->m_10.x;
    v[1] = view->m_10.y;
    v[2] = view->m_10.z;
    v[3] = 0.0f;
    f32 a, b, c;
    sgMaterial_GetSpecular_0017893D(&a, &b, &c, 1);
    v[4] = c;
    v[5] = b - a;
    v[6] = a;
    v[7] = 0.0f;
    g_sgGraphicsDevice_003282D8->SetVertexShaderConstant(75, v, 2);
}

// Slot 2 of the 1/2/4-bone normal map pass 2 shaders: vertex constant 75 =
// (stage 0 texture width, height, 0, 1).
// PON_TEST: conv=thiscall ret=void seeds=32 use=dev use=d3d use=ids
PON_FUNC(0x001776CE) void sgShader_1Bone_NM_Pass2::vf02() {
    Setup(g_sgShader_1Bone_NM_Pass2_id);
    sgGraphicsDevice* device = g_sgGraphicsDevice_003282D8;
    sgTextureInfo* texture = device->GetTexture(0);
    f32 c[4];
    c[0] = (f32)texture->width;
    c[1] = (f32)texture->height;
    c[2] = 0.0f;
    c[3] = 1.0f;
    device->SetVertexShaderConstant(75, c, 1);
}

// Slot 2 of the 1/2/4-bone ghosted shaders: lighting, cull mode, vertex
// constants 0x55-0x56 = (4, 5f - f/2, f/2, ghost constant), (0, 0.65, 1,
// clamp((f - 0.5) * 2, 0, 1)) with f = the ghost fade; pixel constant 0 =
// (0.5, 0.5, 0.5, 0). The clamp lets NaN through, as the original's compares.
// PON_TEST: conv=thiscall ret=void seeds=64 use=dev use=d3d use=ids
// PON_TEST: poke=0x00367D78:{0|0x3F800000|0x3F400000|0x3E800000|0x40000000|0xBF800000|0x7FC00000}
// PON_TEST: poke=0x00368A84:{0|1} poke=0x00368A88:{0|1} poke=0x002E2668:float
PON_FUNC(0x00177748) void sgShader_1Bone_Ghosted::vf02() {
    Setup(g_sgShader_1Bone_Ghosted_id);
    SetupLighting();
    g_sgGraphicsDevice_003282D8->SetCullMode(g_sgGhostCullMode);
    if (!(g_sgGhostColourGuard & 1)) {
        g_sgGhostColourGuard |= 1;
        g_sgGhostColour[0] = 0.0f;
        g_sgGhostColour[1] = 0.65f;
        g_sgGhostColour[2] = 1.0f;
        g_sgGhostColour[3] = 0.05f;
    }
    f32 fade = g_sgGhostFade;
    f32 c[8];
    c[0] = g_sgGhostConstantX;
    c[2] = g_sgGhostFadeScaleB * fade;
    c[1] = g_sgGhostFadeScaleA * fade - c[2];
    c[3] = g_sgGhostConstant;
    c[4] = g_sgGhostColour[0];
    c[5] = g_sgGhostColour[1];
    c[6] = g_sgGhostColour[2];
    f32 edge = (g_sgGhostEdgeBias + fade) * g_sgGhostEdgeScale;
    f32 clamped = 0.0f;
    if (!(0.0f > edge))
        clamped = edge > 1.0f ? 1.0f : edge;
    c[7] = clamped;
    D3D_SetVertexShaderConstant(0x55, c, 2);
    f32 p[4];
    p[0] = 0.5f;
    p[1] = 0.5f;
    p[2] = 0.5f;
    p[3] = 0.0f;
    D3DDevice_SetPixelShaderConstant(0, p, 1);
}

// Slot 2 of the 1/2/4-bone possession shaders: fills six registers at
// 0x00367DE0 (view position; (5, 5 - 0.4, 0.4, 0); stage 3 texture size / render
// target size; (300, 300); the vector of 0x001768BC; (value, 1 / max(range,
// 0.01))) and loads them as vertex constants 75-80; pixel constant 0 = the
// possession colour.
// PON_TEST: conv=thiscall ret=void seeds=64 use=dev use=d3d use=ids use=view
// PON_TEST: poke=0x4C300000:0x4C310000 poke=0x4C310018:0x4C320000 poke=0x4C31001C:0x4C320010
// PON_TEST: poke=0x002E2694:{0x41200000|0|0x3C000000|0xC1200000|0x7FC00000} poke=0x00367D7C:float
PON_FUNC(0x00177895) void sgShader_1Bone_Possession::vf02() {
    Setup(g_sgShader_1Bone_Possession_id);
    sgView* view = g_sgView_00367894;
    sgGraphicsDevice* device = g_sgGraphicsDevice_003282D8;
    g_sgPossessionConstants[0] = view->m_10.x;
    g_sgPossessionConstants[1] = view->m_10.y;
    g_sgPossessionConstants[2] = view->m_10.z;
    g_sgPossessionConstants[3] = 0.0f;
    g_sgPossessionConstants[4] = g_sgPossessionConstant;
    g_sgPossessionConstants[5] = g_sgPossessionFar - g_sgPossessionNear;
    g_sgPossessionConstants[6] = g_sgPossessionNear;
    g_sgPossessionConstants[7] = 0.0f;
    sgTextureInfo* texture = device->GetTexture(3);
    sgRenderTarget* target = g_sgGraphicsDevice_003282D8->GetRenderTarget();
    f32 width = (f32)texture->width;
    g_sgPossessionConstants[8] = (f32)((x87)width / (x87)target->GetWidth());
    f32 height = (f32)texture->height;
    g_sgPossessionConstants[9] = (f32)((x87)height / (x87)target->GetHeight());
    g_sgPossessionConstants[12] = g_sgPossessionScale;
    g_sgPossessionConstants[13] = g_sgPossessionScale;
    g_sgPossessionConstants[20] = g_sgPossessionValue;
    f32 range = g_sgPossessionRange;
    if (!(range > 0.01f))
        range = 0.01f;
    g_sgPossessionConstants[21] = 1.0f / range;
    g_sgGraphicsDevice_0032C568->SetVertexShaderConstant(75, g_sgPossessionConstants, 6);
    D3DDevice_SetPixelShaderConstant(0, g_sgPossessionColour, 1);
}

// Slot 2 of the 1/2/4-bone codevision shaders.
// PON_TEST: conv=thiscall ret=void seeds=8 use=ids
PON_FUNC(0x00177A22) void sgShader_1BoneCodevision::vf02() {
    Setup(g_sgShader_1BoneCodevision_id);
    sgShader_SetupCodevision();
}
