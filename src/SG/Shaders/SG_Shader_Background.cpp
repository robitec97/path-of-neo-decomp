// SG_Shader_Background.cpp - the background (level geometry) shaders:
// sgShader_Background and its derived classes, 0x001733F8-0x00174320.
//
// File name: hypothesis. The classes are the sgShader_Background family (RTTI),
// their programs use the data set "SG_Shader_Background" and the slot 2 trace
// names the class (sgShader_Background::UploadDataSet). SG\Shaders files are
// linked in name order (SG_Shader.cpp, SG_ShaderManager_Xbox.cpp,
// SG_ShaderUtility.cpp, then the SG_Shader_*.cpp files), and this one follows
// SG_ShaderUtility.cpp (ends 0x001733F7). sgShader_BackgroundCodeVision and
// sgShader_Background_ProjectedVertex are in the same translation unit (one
// header-defined static string, 0x002E1E70, for all of it). See
// docs/findings/SG_Shader_Background.md.
//
// Slot 2 (vf02; the trace calls it UploadDataSet) sets the device up for
// drawing the current object (0x0036789C, set by sgShader_Background_SetObject):
// vertex stream 1, vertex constants 0-2, pixel constant 0; the derived classes
// add their constants from register 3 on.
#include "SU/SU_DataSet_Registration.h"

#include "SG/Shaders/SG_ShaderDevice.h"
#include "SG/Shaders/SG_ShaderUtility.h"
#include "unknown/RimTrace.h"
#include "unknown/VectorMath.h"

// ---- externals ----------------------------------------------------------------------
extern "C" {
double sin(double x);   // 0x001FA0A4
double cos(double x);   // 0x001F9FF4
}

// The compiler's array constructor helper and the folded empty Vec4 constructor.
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
void EmptyCtor_000FA33B();
PON_REF(0x000FA33B, &EmptyCtor_000FA33B);

// SG_Material.cpp: texture offset / scale of the material and its specular values.
extern f32 g_sgMaterialTexOffset;   // 0x00374E68
extern f32 g_sgMaterialTexScale;    // 0x00374E6C
PON_REF(0x00374E68, &g_sgMaterialTexOffset);
PON_REF(0x00374E6C, &g_sgMaterialTexScale);
void sgMaterial_GetSpecular(f32* a, f32* b, f32* c);   // 0x0017893D (the callers push a fourth word, 0)
PON_REF(0x0017893D, &sgMaterial_GetSpecular);

// Out-of-line vector helpers of other files whose callers read the Vec3 result
// through the returned pointer (thiscall, hidden result pointer first).
struct sgBgMat4 : Mat4 {
    sgBgMat4() {}
    sgBgMat4(const Mat4& m) : Mat4(m) {}                                 // the out-of-line copy constructor
    Vec3* InvTransformed_001134DC(Vec3* result, const Vec3* v) const;   // R^T (v - t) (VectorMath.cpp)
    Vec3* Transform_00038AF6(Vec3* result, const Vec3* v) const;        // TransformPoint (another file)
};
PON_REF(0x001134DC, &sgBgMat4::InvTransformed_001134DC);
PON_REF(0x00038AF6, &sgBgMat4::Transform_00038AF6);
struct sgBgQuat : Quat {
    sgBgQuat(const Vec3* axis, f32 angle) : Quat(axis, angle) {}         // the out-of-line constructor
    Vec3* Rotate_00112AB9(Vec3* result, const Vec3* v) const;           // q v q* (Quaternion.cpp)
};
PON_REF(0x00112AB9, &sgBgQuat::Rotate_00112AB9);

// The render pass (0x0015F1CC returns the renderer, 0x0015F3AC its current pass).
struct sgRenderer_0015F1CC {
    int GetPass_0015F3AC();
};
PON_REF(0x0015F3AC, &sgRenderer_0015F1CC::GetPass_0015F3AC);
sgRenderer_0015F1CC* sgRenderer_Get_0015F1CC();
PON_REF(0x0015F1CC, &sgRenderer_Get_0015F1CC);

// The shadow system (another file): the shadow manager, its current light-space
// matrix, shadow map and light. Names descriptive.
struct sgShadowMap_00168C88 {
    virtual void vf00();
    virtual void vf01(void* arg);   // called with the address of an unused local
};
struct sgShadowLight_00168C68 {
    u8 m_00[0x38];
    Vec3 position;                  // 0x38
    u8 m_44[0x50 - 0x44];
    f32 nearDist;                   // 0x50
    f32 farDist;                    // 0x54
};
PON_OFFSET(sgShadowLight_00168C68, position, 0x38);
PON_OFFSET(sgShadowLight_00168C68, nearDist, 0x50);
struct sgShadowManager_001689CE {
    Mat4* GetMatrix_00168C6E();              // this + 0xA0 + 0x40 * [0x0033EA58]
    sgShadowMap_00168C88* GetMap_00168C88();
    int IsActive_00168C7E();                 // this->m_20[[0x0033EA54]]
};
PON_REF(0x00168C6E, &sgShadowManager_001689CE::GetMatrix_00168C6E);
PON_REF(0x00168C88, &sgShadowManager_001689CE::GetMap_00168C88);
PON_REF(0x00168C7E, &sgShadowManager_001689CE::IsActive_00168C7E);
sgShadowManager_001689CE* sgShadow_GetManager_001689CE();
PON_REF(0x001689CE, &sgShadow_GetManager_001689CE);
sgShadowLight_00168C68* sgShadow_GetLight_00168C68();
PON_REF(0x00168C68, &sgShadow_GetLight_00168C68);

// A time value returned unrounded in ST0 (another file; codevision animation).
x87 sgCodevision_GetTime_0015E5DD();
PON_REF(0x0015E5DD, &sgCodevision_GetTime_0015E5DD);

// A light intensity of the level (another file's .data).
extern f32 g_sgLightIntensity_002EF5E4;
PON_REF(0x002EF5E4, &g_sgLightIntensity_002EF5E4);

// ---- the object being drawn --------------------------------------------------------------
// Layouts from what the shaders read (names descriptive).
struct sgBgObjectHeader {
    u32 m_00;
    void* vertexBuffer;            // 0x04: bound to stream 1
};
struct sgBgLightParams {
    u8 m_00[0x20];
    f32 nearDist;                  // 0x20: attenuation start
    f32 farDist;                   // 0x24: attenuation end
    u8 m_28[4];
    u8 colour[3];                  // 0x2C: r, g, b
};
PON_OFFSET(sgBgLightParams, colour, 0x2C);
struct sgBgLight {
    u8 m_00[0x50];
    Vec3 position;                 // 0x50
    u8 m_5C[0x78 - 0x5C];
    sgBgLightParams* params;       // 0x78
};
PON_OFFSET(sgBgLight, params, 0x78);
struct sgBgLightLink {
    u8 m_00[0x50];
    sgBgLight* light;              // 0x50
};
struct sgBgObject {
    sgBgMat4 world;                // 0x00: object -> world
    u8 m_40[0x64 - 0x40];
    sgBgLightLink* lights;         // 0x64
    u8 m_68[0x7C - 0x68];
    sgBgObjectHeader* header;      // 0x7C
};
PON_OFFSET(sgBgObject, lights, 0x64);
PON_OFFSET(sgBgObject, header, 0x7C);

// ---- types of this file -----------------------------------------------------------------
// The math library's 4-float vector as the shaders use it (its inline members
// are only visible as out-of-line copies; name hypothesis).
struct sgVec4 {
    f32 x, y, z, w;
    bool operator!=(const sgVec4& other) const;   // 0x001733F8
};
PON_SIZE(sgVec4, 0x10);

// Implicit constructors of constant blocks (the compiler's array constructor on
// their sgVec4 arrays; hypotheses).
struct sgBgVertexConstants {        // the three vertex constants of slot 2 (0x00367914)
    sgVec4 c[2];
    f32 colour[4];                  // c2 (a plain array: not constructed)
    sgBgVertexConstants();          // 0x00173440 (static initialiser 0x0021A209)
};
struct sgBgPixelConstants {         // the five pixel constants of the lit shader
    f32 m_00[4];
    sgVec4 lights[3];
    f32 m_40[4];
    sgBgPixelConstants();           // 0x00173456
};
struct sgVec4x3 {                   // three registers (the codevision block)
    sgVec4 c[3];
    sgVec4x3();                     // 0x001735F0
};
PON_SIZE(sgBgVertexConstants, 0x30);
PON_SIZE(sgBgPixelConstants, 0x50);

// The lit shader's vertex constants c3-c11: three light directions and colours
// (a struct of another file: its implicit constructor 0x0016D406 runs the array
// constructor on both arrays; config/symbols.d/SG_Shader_Background.tsv), then
// the ambient colour, the camera position and the specular values.
struct sgBgLightSet {
    sgVec4 dir[3];
    sgVec4 colour[3];
    sgBgLightSet();                 // 0x0016D406 (another file)
};
struct sgBgLightConstants {
    sgBgLightSet lights;
    f32 ambient[4];
    f32 view[4];
    f32 specular[4];
};
PON_SIZE(sgBgLightConstants, 0x90);

// ---- data -------------------------------------------------------------------------------
// .data: the group word and the programs (id 0xFFFFB000 until registered by
// 0x00175846, class name, vertex shader name, then a pixel shader name for some),
// names as in SG_ShaderRegistration.cpp.
PON_DATA(0x002E1DB0) s32 g_sgBackgroundShaderGroup = 1;
PON_DATA(0x002E1DB4) u32 g_sgShader_Background_DOF_id = 0xFFFFB000u;
PON_DATA(0x002E1DB8) const char* g_sgShader_Background_DOF_name = "sgShader_Background_DOF";
PON_DATA(0x002E1DBC) const char* g_sgShader_Background_DOF_vs = "SG_Shader_Background_DOF";
PON_DATA(0x002E1DC0) const char* g_psName_DOF = "SG_Shader_DOF";
PON_DATA(0x002E1DC4) u32 g_sgShader_Background_DepthOnly_id = 0xFFFFB000u;
PON_DATA(0x002E1DC8) const char* g_sgShader_Background_DepthOnly_name = "sgShader_Background_DepthOnly";
PON_DATA(0x002E1DCC) const char* g_sgShader_Background_DepthOnly_vs = "SG_Shader_Background_DepthOnly";
PON_DATA(0x002E1DD0) const char* g_psName_DepthOnly = "SG_Shader_DepthOnly";
PON_DATA(0x002E1DD4) u32 g_sgShader_Background_Lit_id = 0xFFFFB000u;
PON_DATA(0x002E1DD8) const char* g_sgShader_Background_Lit_name = "sgShader_Background_Lit";
PON_DATA(0x002E1DDC) const char* g_sgShader_Background_Lit_vs = "SG_Shader_Background_Lit";
PON_DATA(0x002E1DE0) u32 g_sgShader_Background_NM_Pass0_id = 0xFFFFB000u;
PON_DATA(0x002E1DE4) const char* g_sgShader_Background_NM_Pass0_name = "sgShader_Background_NM_Pass0";
PON_DATA(0x002E1DE8) const char* g_sgShader_Background_NM_Pass0_vs = "SG_Shader_Background_NM_Pass0";
PON_DATA(0x002E1DEC) u32 g_sgShader_Background_NM_Pass1_id = 0xFFFFB000u;
PON_DATA(0x002E1DF0) const char* g_sgShader_Background_NM_Pass1_name = "sgShader_Background_NM_Pass1";
PON_DATA(0x002E1DF4) const char* g_sgShader_Background_NM_Pass1_vs = "SG_Shader_Background_NM_Pass1";
PON_DATA(0x002E1DF8) u32 g_sgShader_Background_NM_Specular_id = 0xFFFFB000u;
PON_DATA(0x002E1DFC) const char* g_sgShader_Background_NM_Specular_name = "sgShader_Background_NM_Specular";
PON_DATA(0x002E1E00) const char* g_sgShader_Background_NM_Specular_vs = "SG_Shader_Background_NM_Specular";
PON_DATA(0x002E1E04) const char* g_sgShader_Background_NM_Specular_ps = "SG_Shader_NMap_Background_Specular";
PON_DATA(0x002E1E08) u32 g_sgShader_Background_Unlit_id = 0xFFFFB000u;
PON_DATA(0x002E1E0C) const char* g_sgShader_Background_Unlit_name = "sgShader_Background_Unlit";
PON_DATA(0x002E1E10) const char* g_sgShader_Background_Unlit_vs = "SG_Shader_Background_Unlit";
PON_DATA(0x002E1E14) u32 g_sgShader_Background_ShadowCaster_id = 0xFFFFB000u;
PON_DATA(0x002E1E18) const char* g_sgShader_Background_ShadowCaster_name = "sgShader_Background_ShadowCaster";
PON_DATA(0x002E1E1C) const char* g_sgShader_Background_ShadowCaster_vs = "SG_Shader_Background_ShadowCaster";
PON_DATA(0x002E1E20) u32 g_sgShader_Background_ShadowReceiver_id = 0xFFFFB000u;
PON_DATA(0x002E1E24) const char* g_sgShader_Background_ShadowReceiver_name = "sgShader_Background_ShadowReceiver";
PON_DATA(0x002E1E28) const char* g_sgShader_Background_ShadowReceiver_vs = "SG_Shader_Background_ShadowReceiver";
PON_DATA(0x002E1E2C) u32 g_sgShader_BackgroundCodeVision_id = 0xFFFFB000u;
PON_DATA(0x002E1E30) const char* g_sgShader_BackgroundCodeVision_name = "sgShader_BackgroundCodeVision";
PON_DATA(0x002E1E34) const char* g_sgShader_BackgroundCodeVision_vs = "SG_Shader_BackgroundCodeVision";
PON_DATA(0x002E1E38) const char* g_psName_Codevision_Background = "SG_Shader_Codevision_Background";   // never registered
PON_DATA(0x002E1E3C) u32 g_sgShader_Background_ProjectedVertex_id = 0xFFFFB000u;
PON_DATA(0x002E1E40) const char* g_sgShader_Background_ProjectedVertex_name = "sgShader_Background_ProjectedVertex";
PON_DATA(0x002E1E44) const char* g_sgShader_Background_ProjectedVertex_vs = "SG_Shader_Background_ProjectedVertex";
PON_DATA(0x002E1E48) u32 g_psId_Background = 0xFFFFB000u;
PON_DATA(0x002E1E4C) u32 g_psId_BackgroundLit = 0xFFFFB000u;
PON_DATA(0x002E1E50) u32 g_psId_Background_Add = 0xFFFFB000u;
PON_DATA(0x002E1E54) u32 g_psId_Background_Multiply = 0xFFFFB000u;
PON_DATA(0x002E1E58) u32 g_psId_CodeBlend = 0xFFFFB000u;
PON_DATA(0x002E1E5C) const char* g_psName_Background = "SG_Shader_Background";
PON_DATA(0x002E1E60) const char* g_psName_BackgroundLit = "SG_Shader_BackgroundLit";
PON_DATA(0x002E1E64) const char* g_psName_Background_Add = "SG_Shader_Background_Add";
PON_DATA(0x002E1E68) const char* g_psName_Background_Multiply = "SG_Shader_Background_Multiply";
PON_DATA(0x002E1E6C) const char* g_psName_CodeBlend = "SG_Shader_CodeBlend";
// ... and the constants (after the file's static string 0x002E1E70).
PON_DATA(0x002E1E8C) f32 g_sgBgTexelScaleY = -0.6f;        // vertex c1.y = this / texture height
PON_DATA(0x002E1E90) f32 g_sgBgTexelScaleX = 0.6f;         // vertex c1.x = this / texture width
PON_DATA(0x002E1E94) f32 g_sgBgLitPixelW = 0x1.f5f5f6p-2f; // 125/255: pixel c4.w of the lit shader
PON_DATA(0x002E1E98) f32 g_sgBgLitPixelC0 = 1.0f;          // pixel c0 (all four) of the lit shader
PON_DATA(0x002E1E9C) f32 g_sgBgLightAngleB = 1.0f;         // light direction angles (radians)
PON_DATA(0x002E1EA0) f32 g_sgBgLightDistance = 10000.0f;
PON_DATA(0x002E1EA4) f32 g_sgBgLightAngleA = 0.5f;
PON_DATA(0x002E1ED0) f32 g_sgBgNMPass1Constant = 0.31f;    // c3.z of NM_Pass1
PON_DATA(0x002E1ED4) f32 g_sgBgNMSpecularConstant = 0.4f;  // c2.z of NM_Specular
PON_DATA(0x002E1F90) f32 g_sgBgCodevisionScale = 0.01f;
PON_DATA(0x002E1FC8) f32 g_sgBgProjectedC1Y = 2.0f;
PON_DATA(0x002E1FCC) f32 g_sgBgProjectedC1X = 500.0f;
PON_DATA(0x002E1FD0) f32 g_sgBgProjectedSpin = 0x1.12843ep-10f;   // radians per update (0.06 degrees)
PON_DATA(0x002E1FD4) f32 g_sgBgProjectedScale = 1000.0f;

// .bss
PON_DATA(0x00367898) sgBgObject* g_sgBgAltObject;          // used instead of the object in render pass 5
PON_DATA(0x0036789C) sgBgObject* g_sgBgObject;             // the object being drawn
PON_DATA(0x003678A0) f32 g_sgBgCodevisionA;                // codevision c1.x (no writer in the code)
PON_DATA(0x003678A4) f32 g_sgBgCodevisionB;                // codevision c1.y
PON_DATA(0x003678F0) Vec3 g_sgBgCodevisionAxisA;           // (1, 0, 0) (static initialiser 0x0021A213)
PON_DATA(0x003678FC) Vec3 g_sgBgCodevisionAxisB;           // (0, 1, 0)
PON_DATA(0x00367914) f32 g_sgBgVertexConstants[3][4];      // vertex c0-c2 of slot 2 (sgBgVertexConstants)
// SetupLighting's function-local statics (guard bits in 0x00367984).
PON_DATA(0x00367944) f32 g_sgBgAmbient[4];                 // (1, 1, 1, 1)
PON_DATA(0x00367954) f32 g_sgBgLightColour2[4];            // (0, 0, 0, 1)
PON_DATA(0x00367964) f32 g_sgBgLightColour1[4];            // (0, 0, 0, 1)
PON_DATA(0x00367974) f32 g_sgBgLightColour0[4];            // (0, 0, 0, 1)
PON_DATA(0x00367984) u32 g_sgBgLightStaticsGuard;
// ProjectedVertex: the two spin angles and a function-local static (guard 0x0036799C).
PON_DATA(0x00367988) f32 g_sgBgProjectedAngleY;
PON_DATA(0x0036798C) f32 g_sgBgProjectedAngleX;
PON_DATA(0x00367990) f32 g_sgBgProjectedPoint[3];          // (-100, 100, 100)
PON_DATA(0x0036799C) u32 g_sgBgProjectedGuard;

// ---- fixtures ---------------------------------------------------------------------------
// The device (sgGraphicsDevice_Xbox vftable) at 0x4D000000 with stage textures 0
// (0x4C100000) and 1 (0x4C200000), sizes including ones >= 2^31; texture lookups
// run for real.
// PON_FIXTURE dev: poke=0x003282D8:0x4D000000 poke=0x4D000000:0x002AD89C
// PON_FIXTURE dev: poke=0x4D000090:0x4C100000 poke=0x4D000094:0x4C200000 execute=0x00160EC3
// PON_FIXTURE dev: poke=0x4C100004:{640|0x80000001|0xFFFFFFFF|3|0x7FFFFFC1} poke=0x4C100008:{480|0x80000000|1|7}
// PON_FIXTURE dev: poke=0x4C200004:{256|0x80000001|5} poke=0x4C200008:{0xFFFFFF81|128|3}
// D3D push buffer and constant tables: the constant setters run for real, so the
// constants are compared where they land (as in SG_Shader_Skeleton.cpp).
// PON_FIXTURE d3d: poke=0x0022BE60:0x4C800000 poke=0x0022BE64:0x4C900000
// PON_FIXTURE d3d: execute=0x00160E3F,0x0021F2F0,0x0021F3F0,0x00160E67,0x0021D570,0x0021F290,0x0021F340,0x0021F4D0
// PON_FIXTURE d3d: poke=0x0022BE58:0x4CA00000 poke=0x4CA00000:0x4CB00000 poke=0x4CA00004:0x4CC00000
// PON_FIXTURE d3d: poke=0x4CA00784:0x4CD00000 poke=0x4CD00008:0x4CE00000
// The object (0x4B000000): its matrix, header (vertex buffer) and light.
// PON_FIXTURE obj: poke=0x0036789C:0x4B000000 poke=0x4B00007C:0x4B100000 poke=0x4B100004:0x4B200000
// PON_FIXTURE obj: poke=0x4B000064:{0x4B300000|0x4B300000|0x4B300000|0} poke=0x4B300050:0x4B400000
// PON_FIXTURE obj: poke=0x4B400078:{0x4B500000|0x4B500000|0} poke=0x4B400050:float poke=0x4B400054:float
// PON_FIXTURE obj: poke=0x4B400058:float poke=0x4B500020:float poke=0x4B500024:float
// PON_FIXTURE obj: poke=0x4B50002C:{0xFF8040|0x00FFFF|0x123456}
// PON_FIXTURE obj: poke=0x4B000000:float poke=0x4B000014:float poke=0x4B000028:float poke=0x4B00003C:0x3F800000
// PON_FIXTURE obj: poke=0x4B000004:float poke=0x4B000030:float poke=0x4B000034:float poke=0x4B000038:float
// The stack below the entry ESP (0x7F0F0000) cleared: a run otherwise starts with
// what the previous run left there, and the uploads below read words of their
// frames that the original never sets (they then read zero in both runs).
// PON_FIXTURE clean: poke=0x7F0EFC00:0 poke=0x7F0EFC04:0 poke=0x7F0EFC08:0 poke=0x7F0EFC0C:0 poke=0x7F0EFC10:0 poke=0x7F0EFC14:0 poke=0x7F0EFC18:0 poke=0x7F0EFC1C:0 poke=0x7F0EFC20:0 poke=0x7F0EFC24:0 poke=0x7F0EFC28:0 poke=0x7F0EFC2C:0
// PON_FIXTURE clean: poke=0x7F0EFC30:0 poke=0x7F0EFC34:0 poke=0x7F0EFC38:0 poke=0x7F0EFC3C:0 poke=0x7F0EFC40:0 poke=0x7F0EFC44:0 poke=0x7F0EFC48:0 poke=0x7F0EFC4C:0 poke=0x7F0EFC50:0 poke=0x7F0EFC54:0 poke=0x7F0EFC58:0 poke=0x7F0EFC5C:0
// PON_FIXTURE clean: poke=0x7F0EFC60:0 poke=0x7F0EFC64:0 poke=0x7F0EFC68:0 poke=0x7F0EFC6C:0 poke=0x7F0EFC70:0 poke=0x7F0EFC74:0 poke=0x7F0EFC78:0 poke=0x7F0EFC7C:0 poke=0x7F0EFC80:0 poke=0x7F0EFC84:0 poke=0x7F0EFC88:0 poke=0x7F0EFC8C:0
// PON_FIXTURE clean: poke=0x7F0EFC90:0 poke=0x7F0EFC94:0 poke=0x7F0EFC98:0 poke=0x7F0EFC9C:0 poke=0x7F0EFCA0:0 poke=0x7F0EFCA4:0 poke=0x7F0EFCA8:0 poke=0x7F0EFCAC:0 poke=0x7F0EFCB0:0 poke=0x7F0EFCB4:0 poke=0x7F0EFCB8:0 poke=0x7F0EFCBC:0
// PON_FIXTURE clean: poke=0x7F0EFCC0:0 poke=0x7F0EFCC4:0 poke=0x7F0EFCC8:0 poke=0x7F0EFCCC:0 poke=0x7F0EFCD0:0 poke=0x7F0EFCD4:0 poke=0x7F0EFCD8:0 poke=0x7F0EFCDC:0 poke=0x7F0EFCE0:0 poke=0x7F0EFCE4:0 poke=0x7F0EFCE8:0 poke=0x7F0EFCEC:0
// PON_FIXTURE clean: poke=0x7F0EFCF0:0 poke=0x7F0EFCF4:0 poke=0x7F0EFCF8:0 poke=0x7F0EFCFC:0 poke=0x7F0EFD00:0 poke=0x7F0EFD04:0 poke=0x7F0EFD08:0 poke=0x7F0EFD0C:0 poke=0x7F0EFD10:0 poke=0x7F0EFD14:0 poke=0x7F0EFD18:0 poke=0x7F0EFD1C:0
// PON_FIXTURE clean: poke=0x7F0EFD20:0 poke=0x7F0EFD24:0 poke=0x7F0EFD28:0 poke=0x7F0EFD2C:0 poke=0x7F0EFD30:0 poke=0x7F0EFD34:0 poke=0x7F0EFD38:0 poke=0x7F0EFD3C:0 poke=0x7F0EFD40:0 poke=0x7F0EFD44:0 poke=0x7F0EFD48:0 poke=0x7F0EFD4C:0
// PON_FIXTURE clean: poke=0x7F0EFD50:0 poke=0x7F0EFD54:0 poke=0x7F0EFD58:0 poke=0x7F0EFD5C:0 poke=0x7F0EFD60:0 poke=0x7F0EFD64:0 poke=0x7F0EFD68:0 poke=0x7F0EFD6C:0 poke=0x7F0EFD70:0 poke=0x7F0EFD74:0 poke=0x7F0EFD78:0 poke=0x7F0EFD7C:0
// PON_FIXTURE clean: poke=0x7F0EFD80:0 poke=0x7F0EFD84:0 poke=0x7F0EFD88:0 poke=0x7F0EFD8C:0 poke=0x7F0EFD90:0 poke=0x7F0EFD94:0 poke=0x7F0EFD98:0 poke=0x7F0EFD9C:0 poke=0x7F0EFDA0:0 poke=0x7F0EFDA4:0 poke=0x7F0EFDA8:0 poke=0x7F0EFDAC:0
// PON_FIXTURE clean: poke=0x7F0EFDB0:0 poke=0x7F0EFDB4:0 poke=0x7F0EFDB8:0 poke=0x7F0EFDBC:0 poke=0x7F0EFDC0:0 poke=0x7F0EFDC4:0 poke=0x7F0EFDC8:0 poke=0x7F0EFDCC:0 poke=0x7F0EFDD0:0 poke=0x7F0EFDD4:0 poke=0x7F0EFDD8:0 poke=0x7F0EFDDC:0
// PON_FIXTURE clean: poke=0x7F0EFDE0:0 poke=0x7F0EFDE4:0 poke=0x7F0EFDE8:0 poke=0x7F0EFDEC:0 poke=0x7F0EFDF0:0 poke=0x7F0EFDF4:0 poke=0x7F0EFDF8:0 poke=0x7F0EFDFC:0 poke=0x7F0EFE00:0 poke=0x7F0EFE04:0 poke=0x7F0EFE08:0 poke=0x7F0EFE0C:0
// PON_FIXTURE clean: poke=0x7F0EFE10:0 poke=0x7F0EFE14:0 poke=0x7F0EFE18:0 poke=0x7F0EFE1C:0 poke=0x7F0EFE20:0 poke=0x7F0EFE24:0 poke=0x7F0EFE28:0 poke=0x7F0EFE2C:0 poke=0x7F0EFE30:0 poke=0x7F0EFE34:0 poke=0x7F0EFE38:0 poke=0x7F0EFE3C:0
// PON_FIXTURE clean: poke=0x7F0EFE40:0 poke=0x7F0EFE44:0 poke=0x7F0EFE48:0 poke=0x7F0EFE4C:0 poke=0x7F0EFE50:0 poke=0x7F0EFE54:0 poke=0x7F0EFE58:0 poke=0x7F0EFE5C:0 poke=0x7F0EFE60:0 poke=0x7F0EFE64:0 poke=0x7F0EFE68:0 poke=0x7F0EFE6C:0
// PON_FIXTURE clean: poke=0x7F0EFE70:0 poke=0x7F0EFE74:0 poke=0x7F0EFE78:0 poke=0x7F0EFE7C:0 poke=0x7F0EFE80:0 poke=0x7F0EFE84:0 poke=0x7F0EFE88:0 poke=0x7F0EFE8C:0 poke=0x7F0EFE90:0 poke=0x7F0EFE94:0 poke=0x7F0EFE98:0 poke=0x7F0EFE9C:0
// PON_FIXTURE clean: poke=0x7F0EFEA0:0 poke=0x7F0EFEA4:0 poke=0x7F0EFEA8:0 poke=0x7F0EFEAC:0 poke=0x7F0EFEB0:0 poke=0x7F0EFEB4:0 poke=0x7F0EFEB8:0 poke=0x7F0EFEBC:0 poke=0x7F0EFEC0:0 poke=0x7F0EFEC4:0 poke=0x7F0EFEC8:0 poke=0x7F0EFECC:0
// PON_FIXTURE clean: poke=0x7F0EFED0:0 poke=0x7F0EFED4:0 poke=0x7F0EFED8:0 poke=0x7F0EFEDC:0 poke=0x7F0EFEE0:0 poke=0x7F0EFEE4:0 poke=0x7F0EFEE8:0 poke=0x7F0EFEEC:0 poke=0x7F0EFEF0:0 poke=0x7F0EFEF4:0 poke=0x7F0EFEF8:0 poke=0x7F0EFEFC:0
// PON_FIXTURE clean: poke=0x7F0EFF00:0 poke=0x7F0EFF04:0 poke=0x7F0EFF08:0 poke=0x7F0EFF0C:0 poke=0x7F0EFF10:0 poke=0x7F0EFF14:0 poke=0x7F0EFF18:0 poke=0x7F0EFF1C:0 poke=0x7F0EFF20:0 poke=0x7F0EFF24:0 poke=0x7F0EFF28:0 poke=0x7F0EFF2C:0
// PON_FIXTURE clean: poke=0x7F0EFF30:0 poke=0x7F0EFF34:0 poke=0x7F0EFF38:0 poke=0x7F0EFF3C:0 poke=0x7F0EFF40:0 poke=0x7F0EFF44:0 poke=0x7F0EFF48:0 poke=0x7F0EFF4C:0 poke=0x7F0EFF50:0 poke=0x7F0EFF54:0 poke=0x7F0EFF58:0 poke=0x7F0EFF5C:0
// PON_FIXTURE clean: poke=0x7F0EFF60:0 poke=0x7F0EFF64:0 poke=0x7F0EFF68:0 poke=0x7F0EFF6C:0 poke=0x7F0EFF70:0 poke=0x7F0EFF74:0 poke=0x7F0EFF78:0 poke=0x7F0EFF7C:0 poke=0x7F0EFF80:0 poke=0x7F0EFF84:0 poke=0x7F0EFF88:0 poke=0x7F0EFF8C:0
// PON_FIXTURE clean: poke=0x7F0EFF90:0 poke=0x7F0EFF94:0 poke=0x7F0EFF98:0 poke=0x7F0EFF9C:0 poke=0x7F0EFFA0:0 poke=0x7F0EFFA4:0 poke=0x7F0EFFA8:0 poke=0x7F0EFFAC:0 poke=0x7F0EFFB0:0 poke=0x7F0EFFB4:0 poke=0x7F0EFFB8:0 poke=0x7F0EFFBC:0
// PON_FIXTURE clean: poke=0x7F0EFFC0:0 poke=0x7F0EFFC4:0 poke=0x7F0EFFC8:0 poke=0x7F0EFFCC:0 poke=0x7F0EFFD0:0 poke=0x7F0EFFD4:0 poke=0x7F0EFFD8:0 poke=0x7F0EFFDC:0 poke=0x7F0EFFE0:0 poke=0x7F0EFFE4:0 poke=0x7F0EFFE8:0 poke=0x7F0EFFEC:0
// PON_FIXTURE clean: poke=0x7F0EFFF0:0 poke=0x7F0EFFF4:0 poke=0x7F0EFFF8:0 poke=0x7F0EFFFC:0
// The shader utility (view position).
// PON_FIXTURE view: poke=0x00367894:0x4A700000 poke=0x4A700010:float poke=0x4A700014:float poke=0x4A700018:float

// ---- functions --------------------------------------------------------------------------

// Out-of-line Vec4 inequality: true unless all four components compare equal
// (a NaN makes them unequal).
// PON_TEST: conv=thiscall args=ptr ret=bool seeds=128
// PON_TEST: poke=0x4F000100:{0x3F800000|0|0x7FC00000} poke=0x40000100:{0x3F800000|0x80000000|0x7FC00000}
// PON_TEST: poke=0x4F000104:{2|3} poke=0x40000104:{2|3} poke=0x4F000108:{4|0x80000000} poke=0x40000108:{4|0}
// PON_TEST: poke=0x4F00010C:{5|6} poke=0x4000010C:{5|6}
PON_FUNC(0x001733F8) bool sgVec4::operator!=(const sgVec4& other) const {
    if (x == other.x && y == other.y && z == other.z && w == other.w)
        return false;
    return true;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00173440) sgBgVertexConstants::sgBgVertexConstants() {
    VectorConstructorIterator_00011087(c, 16, 2, (void*)&EmptyCtor_000FA33B);
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00173456) sgBgPixelConstants::sgBgPixelConstants() {
    VectorConstructorIterator_00011087(lights, 16, 3, (void*)&EmptyCtor_000FA33B);
}

// Slot 2 ("UploadDataSet"): stream 1 = the object's vertex buffer (none without
// an object; an object without header is reported and nothing is set);
// vertex c1 = (0.6 / texture 0 width, -0.6 / height, 0, 0) (x87 divisions of the
// unsigned sizes), vertex c0-c2 uploaded; pixel c0 = (offset, offset, offset,
// scale) of the material's texture coordinates.
// PON_TEST: conv=thiscall ret=void seeds=96 use=dev use=d3d use=obj
// PON_TEST: poke=0x0036789C:{0x4B000000|0x4B000000|0x4B000000|0} poke=0x4B00007C:{0x4B100000|0x4B100000|0}
// PON_TEST: poke=0x00374E68:float poke=0x00374E6C:float stub=0x00161DBC:0
PON_FUNC(0x0017346F) void sgShader_Background::vf02() {
    void* buffer = NULL;
    if (g_sgBgObject != NULL) {
        sgBgObjectHeader* header = g_sgBgObject->header;
        if (header == NULL) {
            RimTrace("sgShader_Background::UploadDataSet() - No SG object header found\n");
            return;
        }
        buffer = header->vertexBuffer;
    }
    sgGraphicsDevice* device = g_sgGraphicsDevice_003282D8;
    device->SetStreamSource(1, buffer);
    sgTextureInfo* texture = device->GetTexture(0);
    g_sgBgVertexConstants[1][0] = 0.0f;
    g_sgBgVertexConstants[1][1] = 0.0f;
    g_sgBgVertexConstants[1][2] = 0.0f;
    g_sgBgVertexConstants[1][3] = 0.0f;
    g_sgBgVertexConstants[1][0] = (f32)((x87)g_sgBgTexelScaleX / (x87)texture->width);
    g_sgBgVertexConstants[1][1] = (f32)((x87)g_sgBgTexelScaleY / (x87)texture->height);
    f32 c[4];
    c[0] = g_sgMaterialTexOffset;
    c[1] = g_sgMaterialTexOffset;
    c[2] = g_sgMaterialTexOffset;
    c[3] = g_sgMaterialTexScale;
    device->SetVertexShaderConstant(0, g_sgBgVertexConstants, 3);
    D3DDevice_SetPixelShaderConstant(0, c, 1);
}

// Vertex constant `index` of slot 2 (0-2); marks the background programs changed.
// PON_TEST: args={0|1|2},ptr ret=void
PON_FUNC(0x0017355C) void sgShader_Background_SetConstant(int index, const f32* value) {
    u32* dst = (u32*)g_sgBgVertexConstants[index];
    const u32* src = (const u32*)value;
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
    g_sgBackgroundShaderGroup = 1;
}

// Vertex c2 = colour, unless it is already that (the comparison runs for real).
// PON_TEST: args=ptr ret=void seeds=96 execute=0x001733F8
// PON_TEST: poke=0x00367934:{0x3F800000|0x7FC00000|0x3F000000} poke=0x40000100:{0x3F800000|0x7FC00000|0x3F000000}
// PON_TEST: poke=0x00367938:{0|7} poke=0x40000104:{0|7} poke=0x0036793C:0x40000000 poke=0x40000108:0x40000000
// PON_TEST: poke=0x00367940:{1|2} poke=0x4000010C:{1|2}
PON_FUNC(0x0017358D) void sgShader_Background_SetColour(const sgVec4* colour) {
    sgVec4* c2 = (sgVec4*)g_sgBgVertexConstants[2];
    if (*colour != *c2) {
        c2->x = colour->x;
        c2->y = colour->y;
        c2->z = colour->z;
        c2->w = colour->w;
    }
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x001735D7) void sgShader_Background_SetObject(sgBgObject* object) {
    g_sgBgObject = object;
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x001735E1) void sgShader_Background_SetAltObject(sgBgObject* object) {
    g_sgBgAltObject = object;
}

// Slot 2 of sgShader_Background_Unlit and sgShader_Background_ShadowCaster (one
// folded body, config/symbols.d/SG_Shader_Background.tsv): the base setup only.
// PON_TEST: conv=thiscall ret=void seeds=8
PON_FUNC(0x001735EB) void sgShader_Background_Unlit::vf02() {
    sgShader_Background::vf02();
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001735F0) sgVec4x3::sgVec4x3() {
    VectorConstructorIterator_00011087(c, 16, 3, (void*)&EmptyCtor_000FA33B);
}

// PON_TEST: conv=thiscall ret=ptr poke=0x002AEFC8:0x5A5A5A5A
PON_FUNC(0x00173606) sgShader_Background::sgShader_Background() {}

// The lit shader's lights: three directional lights at distance R in fixed
// directions (angles a = 0.5, b = 1.0: (cos a, sin a, 0) R, (0, cos b, sin a) R,
// (cos b, 0, sin b) R; cos rounded to float, sin kept on the x87 stack) brought
// into object space with the inverse object matrix (the alternative object in
// render pass 5), their colours (statics, black), the ambient colour (white),
// the camera position in object space (w = 1) and the material's specular
// (c, b - a, a, 0) (zero in pass 5) as vertex c3-c11; pixel c0 = 1, c1-c3 the
// light colours, c4 = (ambient rgb, 125/255).
// PON_TEST: conv=thiscall ret=void seeds=96 use=dev use=d3d use=obj use=view
// PON_TEST: stub=0x0015F3AC:{5|5|0|1} poke=0x00367898:{0x4B000000|0} poke=0x00367984:{0|15|5}
// PON_TEST: poke=0x00367944:float poke=0x00367958:float poke=0x00367968:float poke=0x0036797C:float
// PON_TEST: execute=0x001101ED,0x00110941,0x00110BEC,0x0016D406,0x00173456,0x0017893D
// PON_TEST: poke=0x00374E70:float poke=0x00374E74:float poke=0x00374E78:float
// PON_TEST: poke=0x002E1EA0:{0x461C4000|0xC61C4000|0x7F800000|0x3F800000}
PON_FUNC(0x00173618) void sgShader_Background_Lit::SetupLighting() {
    bool pass5 = sgRenderer_Get_0015F1CC()->GetPass_0015F3AC() == 5;
    Mat4 inv;
    inv = *(pass5 && g_sgBgAltObject != NULL ? &g_sgBgAltObject->world : &g_sgBgObject->world);
    inv.Invert();
    sgBgLightConstants c;
    if (!(g_sgBgLightStaticsGuard & 1)) {
        g_sgBgLightStaticsGuard |= 1;
        g_sgBgLightColour0[0] = 0.0f;
        g_sgBgLightColour0[1] = 0.0f;
        g_sgBgLightColour0[2] = 0.0f;
        g_sgBgLightColour0[3] = 1.0f;
    }
    if (!(g_sgBgLightStaticsGuard & 2)) {
        g_sgBgLightStaticsGuard |= 2;
        g_sgBgLightColour1[0] = 0.0f;
        g_sgBgLightColour1[1] = 0.0f;
        g_sgBgLightColour1[2] = 0.0f;
        g_sgBgLightColour1[3] = 1.0f;
    }
    if (!(g_sgBgLightStaticsGuard & 4)) {
        g_sgBgLightStaticsGuard |= 4;
        g_sgBgLightColour2[0] = 0.0f;
        g_sgBgLightColour2[1] = 0.0f;
        g_sgBgLightColour2[2] = 0.0f;
        g_sgBgLightColour2[3] = 1.0f;
    }
    if (!(g_sgBgLightStaticsGuard & 8)) {
        g_sgBgLightStaticsGuard |= 8;
        g_sgBgAmbient[0] = 1.0f;
        g_sgBgAmbient[1] = 1.0f;
        g_sgBgAmbient[2] = 1.0f;
        g_sgBgAmbient[3] = 1.0f;
    }
    Vec3 dir, out;
    // light 0: (cos a, sin a, 0) R
    f32 a = g_sgBgLightAngleA;
    f32 cs = (f32)cos(a);
    x87 sn = sin(a);
    dir.x = (f32)((x87)cs * (x87)g_sgBgLightDistance);
    dir.y = (f32)(sn * (x87)g_sgBgLightDistance);
    dir.z = g_sgBgLightDistance * 0.0f;
    inv.TransformPoint(&dir, &out);
    c.lights.dir[0].x = out.x;
    c.lights.dir[0].y = out.y;
    c.lights.dir[0].z = out.z;
    c.lights.dir[0].w = 0.0f;
    c.lights.colour[0].x = g_sgBgLightColour0[0];
    c.lights.colour[0].y = g_sgBgLightColour0[1];
    c.lights.colour[0].z = g_sgBgLightColour0[2];
    c.lights.colour[0].w = g_sgBgLightColour0[3];
    // light 1: (0, cos b, sin a) R
    a = g_sgBgLightAngleA;
    cs = (f32)cos(g_sgBgLightAngleB);
    sn = sin(a);
    dir.y = (f32)((x87)cs * (x87)g_sgBgLightDistance);
    dir.x = g_sgBgLightDistance * 0.0f;
    dir.z = (f32)(sn * (x87)g_sgBgLightDistance);
    inv.TransformPoint(&dir, &out);
    c.lights.dir[1].x = out.x;
    c.lights.dir[1].y = out.y;
    c.lights.dir[1].z = out.z;
    c.lights.dir[1].w = 0.0f;
    c.lights.colour[1].x = g_sgBgLightColour1[0];
    c.lights.colour[1].y = g_sgBgLightColour1[1];
    c.lights.colour[1].z = g_sgBgLightColour1[2];
    c.lights.colour[1].w = g_sgBgLightColour1[3];
    // light 2: (cos b, 0, sin b) R
    f32 b = g_sgBgLightAngleB;
    cs = (f32)cos(b);
    sn = sin(b);
    dir.x = (f32)((x87)cs * (x87)g_sgBgLightDistance);
    dir.z = (f32)(sn * (x87)g_sgBgLightDistance);
    dir.y = g_sgBgLightDistance * 0.0f;
    inv.TransformPoint(&dir, &out);
    c.lights.dir[2].x = out.x;
    c.lights.dir[2].y = out.y;
    c.lights.dir[2].z = out.z;
    c.lights.dir[2].w = 0.0f;
    c.lights.colour[2].x = g_sgBgLightColour2[0];
    c.lights.colour[2].y = g_sgBgLightColour2[1];
    c.lights.colour[2].z = g_sgBgLightColour2[2];
    c.lights.colour[2].w = g_sgBgLightColour2[3];
    c.ambient[0] = g_sgBgAmbient[0];
    c.ambient[1] = g_sgBgAmbient[1];
    c.ambient[2] = g_sgBgAmbient[2];
    c.ambient[3] = g_sgBgAmbient[3];
    // the camera in object space
    Vec3 view = sgShaderUtility::s_instance->m_viewPos;
    inv.TransformPoint(&view, &out);
    c.view[0] = out.x;
    c.view[1] = out.y;
    c.view[2] = out.z;
    c.view[3] = 1.0f;
    f32 specA, specB, specC;
    if (!pass5) {
        sgMaterial_GetSpecular(&specA, &specB, &specC);
    } else {
        specC = 0.0f;
        specA = 0.0f;
        specB = 0.0f;
    }
    c.specular[0] = specC;
    c.specular[1] = specB - specA;
    c.specular[2] = specA;
    c.specular[3] = 0.0f;
    sgBgPixelConstants p;
    p.m_00[0] = g_sgBgLitPixelC0;
    p.m_00[1] = g_sgBgLitPixelC0;
    p.m_00[2] = g_sgBgLitPixelC0;
    p.m_00[3] = g_sgBgLitPixelC0;
    for (int i = 0; i < 3; i++) {
        p.lights[i].x = c.lights.colour[i].x;
        p.lights[i].y = c.lights.colour[i].y;
        p.lights[i].z = c.lights.colour[i].z;
        p.lights[i].w = c.lights.colour[i].w;
    }
    p.m_40[0] = c.ambient[0];
    p.m_40[1] = c.ambient[1];
    p.m_40[2] = c.ambient[2];
    p.m_40[3] = g_sgBgLitPixelW;
    g_sgGraphicsDevice_003282D8->SetVertexShaderConstant(3, &c, 9);
    D3DDevice_SetPixelShaderConstant(0, &p, 5);
}

// PON_TEST: conv=thiscall ret=ptr poke=0x002AEFD8:0x5A5A5A5A
PON_FUNC(0x00173B72) sgShader_Background_Lit::sgShader_Background_Lit() {}

// Slot 2 of sgShader_Background_Lit and sgShader_Background_NM_Pass0 (one
// body, config/symbols.d/SG_Shader_Background.tsv).
// PON_TEST: conv=thiscall ret=void seeds=8
PON_FUNC(0x00173B84) void sgShader_Background_Lit::vf02() {
    sgShader_Background::vf02();
    SetupLighting();
}

// Normal map pass 1: vertex c3 = (camera position, 0), c4 = specular (c, b - a,
// a, 0), with a light: c5 = (light position, 1), c6.xy = attenuation
// (-1 / (far - near), near / (far - near) + 1); c6.z = 0.31; c7-c10 = the
// object matrix. Without a light c5 and c6.xy stay unset (as c6.w always).
// PON_TEST: conv=thiscall ret=void seeds=96 use=dev use=d3d use=obj use=view use=clean
// PON_TEST: execute=0x0017893D poke=0x00374E70:float poke=0x00374E74:float poke=0x00374E78:float
PON_FUNC(0x00173B94) void sgShader_Background_NM_Pass1::vf02() {
    sgShader_Background::vf02();
    const Vec3& view = sgShaderUtility::s_instance->m_viewPos;
    f32 c[8][4];
    c[0][0] = view.x;
    c[0][1] = view.y;
    c[0][2] = view.z;
    c[0][3] = 0.0f;
    sgBgObject* object = g_sgBgObject;
    f32 specA, specB, specC;
    sgMaterial_GetSpecular(&specA, &specB, &specC);
    c[1][0] = specC;
    c[1][1] = specB - specA;
    c[1][2] = specA;
    c[1][3] = 0.0f;
    if (object->lights != NULL) {
        sgBgLight* light = object->lights->light;
        if (light->params != NULL) {
            sgBgLightParams* params = light->params;
            c[2][0] = light->position.x;
            c[2][1] = light->position.y;
            c[2][2] = light->position.z;
            c[2][3] = 1.0f;
            c[3][0] = 0.0f - 1.0f / (params->farDist - params->nearDist);
            c[3][1] = params->nearDist / (params->farDist - params->nearDist) + 1.0f;
        }
    }
    c[3][2] = g_sgBgNMPass1Constant;
    for (int i = 0; i < 16; i++)
        c[4 + i / 4][i % 4] = object->world.m[i];
    g_sgGraphicsDevice_003282D8->SetVertexShaderConstant(3, c, 8);
}

// Normal map specular (does not call the base setup): vertex c0 = (0, 0, 0, 1),
// c1 = (1, 1, 1, 1), c2 = (texture 0 width, height, 0.4, 0); with a light:
// c0 = (light position in object space, 1), c1 = (light colour bytes *
// min(intensity, 1) / 765, 1), c3.xy = attenuation. c3.zw are never set.
// PON_TEST: conv=thiscall ret=void seeds=96 use=dev use=d3d use=obj use=clean execute=0x001134DC,0x00110EFC
// PON_TEST: poke=0x002EF5E4:{0x3F000000|0x40000000|0x7FC00000|0x3F800000}
PON_FUNC(0x00173D52) void sgShader_Background_NM_Specular::vf02() {
    f32 c[4][4];
    c[0][0] = g_vec4UnitW_002D6FE4.x;
    c[0][1] = g_vec4UnitW_002D6FE4.y;
    c[0][2] = g_vec4UnitW_002D6FE4.z;
    c[0][3] = g_vec4UnitW_002D6FE4.w;
    sgGraphicsDevice* device = g_sgGraphicsDevice_003282D8;
    c[1][0] = 1.0f;
    c[1][1] = 1.0f;
    c[1][2] = 1.0f;
    c[1][3] = 1.0f;
    sgTextureInfo* texture = device->GetTexture(0);
    c[2][0] = (f32)texture->width;
    c[2][1] = (f32)texture->height;
    c[2][2] = g_sgBgNMSpecularConstant;
    c[2][3] = 0.0f;
    sgBgObject* object = g_sgBgObject;
    if (object->lights != NULL) {
        sgBgLight* light = object->lights->light;
        if (light->params != NULL) {
            sgBgLightParams* params = light->params;
            Vec3 local;
            Vec3* p = object->world.InvTransformed_001134DC(&local, &light->position);
            c[0][0] = p->x;
            c[0][1] = p->y;
            c[0][2] = p->z;
            c[0][3] = 1.0f;
            c[3][0] = 0.0f - 1.0f / (params->farDist - params->nearDist);
            c[3][1] = params->nearDist / (params->farDist - params->nearDist) + 1.0f;
            f32 intensity = 1.0f > g_sgLightIntensity_002EF5E4 ? g_sgLightIntensity_002EF5E4 : 1.0f;
            const f32 k = 0x1.56ac02p-10f;   // 1 / 765
            c[1][0] = (f32)params->colour[0] * intensity * k;
            c[1][1] = (f32)params->colour[1] * intensity * k;
            c[1][2] = (f32)params->colour[2] * intensity * k;
            c[1][3] = 1.0f;
        }
    }
    device->SetVertexShaderConstant(0, c, 4);
}

// PON_TEST: conv=thiscall ret=ptr poke=0x002AEFEC:0x5A5A5A5A
PON_FUNC(0x00173F02) sgShader_Background_Unlit::sgShader_Background_Unlit() {}

// PON_TEST: conv=thiscall ret=ptr poke=0x002AEFFC:0x5A5A5A5A
PON_FUNC(0x00173F14) sgShader_Background_ShadowCaster::sgShader_Background_ShadowCaster() {}

// PON_TEST: conv=thiscall ret=ptr poke=0x002AF00C:0x5A5A5A5A
PON_FUNC(0x00173F26) sgShader_Background_ShadowReceiver::sgShader_Background_ShadowReceiver() {}

// Shadow receiver: vertex c3-c6 = the shadow manager's light-space matrix,
// c7 = (shadow light position in object space, 50000), c8 = (near, far,
// 1 / (far - near), 0) while the shadow is active, else (0, 0, 0, 1).
// PON_TEST: conv=thiscall ret=void seeds=96 use=dev use=d3d use=obj
// PON_TEST: stub=0x001689CE:0x4A000000 stub=0x00168C6E:0x4A100000 stub=0x00168C88:0x4A200000
// The shadow map's slot 1 is a stand-in with the same `ret 4` (0x00171C92, stubbed).
// PON_TEST: poke=0x4A200000:0x4A300000 poke=0x4A300004:0x00171C92 stub=0x00168C68:0x4A400000 stub=0x00168C7E:{0|1|5}
// PON_TEST: poke=0x4A400050:float poke=0x4A400054:float execute=0x001101ED,0x0011012B,0x00110941,0x00038AF6
PON_FUNC(0x00173F38) void sgShader_Background_ShadowReceiver::vf02() {
    sgShader_Background::vf02();
    sgShadowManager_001689CE* shadows = sgShadow_GetManager_001689CE();
    struct {
        Mat4 matrix;
        f32 position[4];
        f32 range[4];
    } c;
    c.matrix = *shadows->GetMatrix_00168C6E();
    u32 unused;
    shadows->GetMap_00168C88()->vf01(&unused);
    sgShadowLight_00168C68* light = sgShadow_GetLight_00168C68();
    sgBgMat4 inv(g_sgBgObject->world);
    inv.Invert();
    Vec3 p;
    inv.Transform_00038AF6(&p, &light->position);
    c.position[0] = p.x;
    c.position[1] = p.y;
    c.position[2] = p.z;
    c.position[3] = 50000.0f;
    if (shadows->IsActive_00168C7E()) {
        c.range[0] = light->nearDist;
        c.range[1] = light->farDist;
        c.range[2] = 1.0f / (light->farDist - light->nearDist);
        c.range[3] = 0.0f;
    } else {
        c.range[0] = 0.0f;
        c.range[1] = 0.0f;
        c.range[2] = 0.0f;
        c.range[3] = 1.0f;
    }
    g_sgGraphicsDevice_003282D8->SetVertexShaderConstant(3, &c, 6);
}

// PON_TEST: conv=thiscall ret=ptr poke=0x002AF01C:0x5A5A5A5A
PON_FUNC(0x00174048) sgShader_BackgroundCodeVision::sgShader_BackgroundCodeVision() {}

// Codevision: vertex c3 = (axis A * 0.01, 0.01), c4 = (axis B * 0.01, 0.01),
// c5 = (A, B, time, 0) - uploaded with the inline D3D call for nine registers
// although the block has three: the six after it are unset stack of the
// original's frame (modelled as an unset tail of the local, so the D3D copy can
// run for real on a cleared stack, fixture `clean`); texture stage 0 addressing
// (2, 2); stream 1 unbound.
// PON_TEST: conv=thiscall ret=void seeds=64 use=dev use=d3d use=clean
// PON_TEST: poke=0x003678A0:float poke=0x003678A4:float poke=0x003678F0:float poke=0x003678F4:float
// PON_TEST: poke=0x003678F8:float poke=0x003678FC:float poke=0x00367900:float poke=0x00367904:float
// PON_TEST: poke=0x002E1F90:{0x3C23D70A|0x7FC00000|0x40000000}
PON_FUNC(0x0017405A) void sgShader_BackgroundCodeVision::vf02() {
    sgShader_Background::vf02();
    f32 time = (f32)sgCodevision_GetTime_0015E5DD();
    struct {
        sgVec4x3 block;
        f32 unset[6][4];   // never written: the rest of what the upload reads
    } frame;
    sgVec4x3& c = frame.block;
    f32 k = g_sgBgCodevisionScale;
    c.c[0].x = k * g_sgBgCodevisionAxisA.x;
    c.c[0].y = k * g_sgBgCodevisionAxisA.y;
    c.c[0].z = g_sgBgCodevisionAxisA.z * k;
    c.c[0].w = k;
    c.c[1].x = k * g_sgBgCodevisionAxisB.x;
    c.c[1].y = g_sgBgCodevisionAxisB.y * k;
    c.c[1].z = g_sgBgCodevisionAxisB.z * k;
    c.c[1].w = k;
    c.c[2].x = g_sgBgCodevisionA;
    c.c[2].y = g_sgBgCodevisionB;
    c.c[2].z = time;
    c.c[2].w = 0.0f;
    D3D_SetVertexShaderConstant(3, &frame, 9);
    sgGraphicsDevice* device = g_sgGraphicsDevice_003282D8;
    device->SetTextureAddress(0, 2, 2);
    device->SetStreamSource(1, NULL);
}

// PON_TEST: conv=thiscall ret=ptr poke=0x002AF02C:0x5A5A5A5A
PON_FUNC(0x0017415B) sgShader_Background_ProjectedVertex::sgShader_Background_ProjectedVertex() {}

// Projected vertex: a point ((-100, 100, 100) * 1000, a function-local static)
// brought into object space, rotated by two spinning angles (about x, then y;
// quaternions), as vertex c3 (w = 0); c4 = (500, 2, 0, 0); both angles advance
// by 0.06 degrees per call.
// PON_TEST: conv=thiscall ret=void seeds=96 use=dev use=d3d use=obj poke=0x0036799C:{0|1|3}
// PON_TEST: poke=0x00367990:float poke=0x00367994:float poke=0x00367998:float
// PON_TEST: poke=0x00367988:float poke=0x0036798C:float
// PON_TEST: execute=0x0011012B,0x00110941,0x00110BEC,0x00112C3D,0x0011283D,0x001129D7,0x00112AB9
PON_FUNC(0x0017416D) void sgShader_Background_ProjectedVertex::vf02() {
    sgShader_Background::vf02();
    sgBgMat4 inv(g_sgBgObject->world);
    inv.Invert();
    if (!(g_sgBgProjectedGuard & 1)) {
        g_sgBgProjectedGuard |= 1;
        g_sgBgProjectedPoint[0] = -100.0f;
        g_sgBgProjectedPoint[1] = 100.0f;
        g_sgBgProjectedPoint[2] = 100.0f;
    }
    f32 scale = g_sgBgProjectedScale;
    Vec3 p;
    p.x = g_sgBgProjectedPoint[0] * scale;
    p.y = g_sgBgProjectedPoint[1] * scale;
    p.z = g_sgBgProjectedPoint[2] * scale;
    Vec3 t;
    inv.TransformPoint(&p, &t);
    Vec3 v = t;
    sgBgQuat qx(&g_vec3AxisX_002D6FBC, g_sgBgProjectedAngleX);
    sgBgQuat qy(&g_vec3AxisY_002D6FC8, g_sgBgProjectedAngleY);
    qy.Multiply(&qx);
    Vec3 r;
    Vec3* rotated = qy.Rotate_00112AB9(&r, &v);
    f32 c[2][4];
    c[0][0] = rotated->x;
    c[0][1] = rotated->y;
    c[0][2] = rotated->z;
    c[0][3] = 0.0f;
    f32 spin = g_sgBgProjectedSpin;
    g_sgBgProjectedAngleY = spin + g_sgBgProjectedAngleY;
    g_sgBgProjectedAngleX = spin + g_sgBgProjectedAngleX;
    c[1][0] = g_sgBgProjectedC1X;
    c[1][1] = g_sgBgProjectedC1Y;
    c[1][2] = 0.0f;
    c[1][3] = 0.0f;
    g_sgGraphicsDevice_003282D8->SetVertexShaderConstant(3, c, 2);
}
