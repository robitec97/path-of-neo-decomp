// SG_ShaderRegistration.cpp - registers every shader program with the shader
// manager (0x00175846, one function).
//
// File: unknown. The function is the only code between SG_Shader_Reflection.cpp
// (its last function, mgReflectionScene's deleting destructor, ends at
// 0x00175845) and the screen shaders (0x001761C8). The .data of that stretch has
// a translation unit without data of its own between SG_Shader_Refraction.cpp's
// (0x002E22B0) and the screen shaders' (0x002E22FC): only its header-defined
// static string 0x002E22E0 (destroyed by 0x0021B978). Hypothesis: this function
// is that translation unit (it could also be the end of
// SG_Shader_Refraction.cpp, whose own program 0x002E22B0 it does not register).
// See docs/findings/SG_Shader_Screen.md.
#include "SG/Shaders/SG_ShaderPrograms.h"

// ---- externals ----------------------------------------------------------------------
// sgShaderManager (SG\Shaders\SG_Shader.cpp): the single manager 0x0036788C,
// constructed by 0x00172938, which calls this function last.
class sgShaderManager {
public:
    // RegisterShader(className, vertexShaderName, &id, pixelShaderName, group):
    // gives the program an id (stored through `id`, traced "%s has shader ID: %d"),
    // and files a record with the three names and the group. thiscall, ret 0x14.
    void RegisterShader_001729A3(const char* className, const char* vsName, u32* id, const char* psName,
                                 s32* group);
};
PON_REF(0x001729A3, &sgShaderManager::RegisterShader_001729A3);
extern sgShaderManager* g_sgShaderManager_0036788C;
PON_REF(0x0036788C, &g_sgShaderManager_0036788C);

// A stand-alone shader ("Stand-alone shader" record, group 0x002E1CC4): id and
// name; `pixel` picks the pixel shader name field (cdecl).
void sgShaderManager_RegisterStandalone_00172674(u32* id, const char* name, bool pixel);
PON_REF(0x00172674, &sgShaderManager_RegisterStandalone_00172674);

// ---- programs of other shader files (.data of SG\Shaders) ----------------------------
#define SG_EXTERN(addr, type, name) \
    extern type name;               \
    PON_REF(addr, &name);
// SG_Shader.cpp
SG_EXTERN(0x002E1CC4, s32, g_sgShaderGroup_002E1CC4)
// background shaders
SG_EXTERN(0x002E1DB0, s32, g_sgBackgroundShaderGroup)
SG_EXTERN(0x002E1DB4, u32, g_sgShader_Background_DOF_id)
SG_EXTERN(0x002E1DB8, const char*, g_sgShader_Background_DOF_name)
SG_EXTERN(0x002E1DBC, const char*, g_sgShader_Background_DOF_vs)
SG_EXTERN(0x002E1DC0, const char*, g_psName_DOF)
SG_EXTERN(0x002E1DC4, u32, g_sgShader_Background_DepthOnly_id)
SG_EXTERN(0x002E1DC8, const char*, g_sgShader_Background_DepthOnly_name)
SG_EXTERN(0x002E1DCC, const char*, g_sgShader_Background_DepthOnly_vs)
SG_EXTERN(0x002E1DD0, const char*, g_psName_DepthOnly)
SG_EXTERN(0x002E1DD4, u32, g_sgShader_Background_Lit_id)
SG_EXTERN(0x002E1DD8, const char*, g_sgShader_Background_Lit_name)
SG_EXTERN(0x002E1DDC, const char*, g_sgShader_Background_Lit_vs)
SG_EXTERN(0x002E1DE0, u32, g_sgShader_Background_NM_Pass0_id)
SG_EXTERN(0x002E1DE4, const char*, g_sgShader_Background_NM_Pass0_name)
SG_EXTERN(0x002E1DE8, const char*, g_sgShader_Background_NM_Pass0_vs)
SG_EXTERN(0x002E1DEC, u32, g_sgShader_Background_NM_Pass1_id)
SG_EXTERN(0x002E1DF0, const char*, g_sgShader_Background_NM_Pass1_name)
SG_EXTERN(0x002E1DF4, const char*, g_sgShader_Background_NM_Pass1_vs)
SG_EXTERN(0x002E1DF8, u32, g_sgShader_Background_NM_Specular_id)
SG_EXTERN(0x002E1DFC, const char*, g_sgShader_Background_NM_Specular_name)
SG_EXTERN(0x002E1E00, const char*, g_sgShader_Background_NM_Specular_vs)
SG_EXTERN(0x002E1E04, const char*, g_sgShader_Background_NM_Specular_ps)
SG_EXTERN(0x002E1E08, u32, g_sgShader_Background_Unlit_id)
SG_EXTERN(0x002E1E0C, const char*, g_sgShader_Background_Unlit_name)
SG_EXTERN(0x002E1E10, const char*, g_sgShader_Background_Unlit_vs)
SG_EXTERN(0x002E1E14, u32, g_sgShader_Background_ShadowCaster_id)
SG_EXTERN(0x002E1E18, const char*, g_sgShader_Background_ShadowCaster_name)
SG_EXTERN(0x002E1E1C, const char*, g_sgShader_Background_ShadowCaster_vs)
SG_EXTERN(0x002E1E20, u32, g_sgShader_Background_ShadowReceiver_id)
SG_EXTERN(0x002E1E24, const char*, g_sgShader_Background_ShadowReceiver_name)
SG_EXTERN(0x002E1E28, const char*, g_sgShader_Background_ShadowReceiver_vs)
SG_EXTERN(0x002E1E2C, u32, g_sgShader_BackgroundCodeVision_id)
SG_EXTERN(0x002E1E30, const char*, g_sgShader_BackgroundCodeVision_name)
SG_EXTERN(0x002E1E34, const char*, g_sgShader_BackgroundCodeVision_vs)
SG_EXTERN(0x002E1E3C, u32, g_sgShader_Background_ProjectedVertex_id)
SG_EXTERN(0x002E1E40, const char*, g_sgShader_Background_ProjectedVertex_name)
SG_EXTERN(0x002E1E44, const char*, g_sgShader_Background_ProjectedVertex_vs)
SG_EXTERN(0x002E1E48, u32, g_psId_Background)
SG_EXTERN(0x002E1E4C, u32, g_psId_BackgroundLit)
SG_EXTERN(0x002E1E50, u32, g_psId_Background_Add)
SG_EXTERN(0x002E1E54, u32, g_psId_Background_Multiply)
SG_EXTERN(0x002E1E58, u32, g_psId_CodeBlend)
SG_EXTERN(0x002E1E5C, const char*, g_psName_Background)
SG_EXTERN(0x002E1E60, const char*, g_psName_BackgroundLit)
SG_EXTERN(0x002E1E64, const char*, g_psName_Background_Add)
SG_EXTERN(0x002E1E68, const char*, g_psName_Background_Multiply)
SG_EXTERN(0x002E1E6C, const char*, g_psName_CodeBlend)
// lit / unlit shaders
SG_EXTERN(0x002E1FD8, u32, g_psId_Multiply4X)
SG_EXTERN(0x002E1FDC, const char*, g_psName_Multiply4X)
SG_EXTERN(0x002E1FE0, u32, g_psId_Subtract4X)
SG_EXTERN(0x002E1FE4, const char*, g_psName_Subtract4X)
SG_EXTERN(0x002E1FF4, const char*, g_psName_SX3LayerMaterial)
SG_EXTERN(0x002E2018, u32, g_sgShader_Unlit_id)
SG_EXTERN(0x002E201C, const char*, g_sgShader_Unlit_name)
SG_EXTERN(0x002E2020, const char*, g_sgShader_Unlit_vs)
SG_EXTERN(0x002E2024, u32, g_sgShader_Lit_id)
SG_EXTERN(0x002E2028, const char*, g_sgShader_Lit_name)
SG_EXTERN(0x002E202C, const char*, g_sgShader_Lit_vs)
// motion vector shader
SG_EXTERN(0x002E2088, u32, g_psId_MotionSampler)
SG_EXTERN(0x002E208C, const char*, g_psName_MotionSampler)
SG_EXTERN(0x002E2090, u32, g_sgShader_MotionVector_id)
SG_EXTERN(0x002E2094, const char*, g_sgShader_MotionVector_name)
SG_EXTERN(0x002E2098, const char*, g_sgShader_MotionVector_vs)
// normal map pixel shaders
SG_EXTERN(0x002E20E4, const char*, g_psName_NMap_Pass0_Diffuse)
SG_EXTERN(0x002E20E8, const char*, g_psName_NMap_Pass1_RefVector)
SG_EXTERN(0x002E20EC, const char*, g_psName_NMap_Pass2_Specular)
// particle shaders
SG_EXTERN(0x002E210C, u32, g_sgShader_Particle_id)
SG_EXTERN(0x002E2110, const char*, g_sgShader_Particle_name)
SG_EXTERN(0x002E2114, const char*, g_sgShader_Particle_vs)
SG_EXTERN(0x002E2118, s32, g_sgParticleShaderGroup)
SG_EXTERN(0x002E211C, u32, g_sgShader_ParticleCodevision_id)
SG_EXTERN(0x002E2120, const char*, g_sgShader_ParticleCodevision_name)
SG_EXTERN(0x002E2124, const char*, g_sgShader_ParticleCodevision_vs)
SG_EXTERN(0x002E2128, const char*, g_sgShader_ParticleCodevision_ps)
SG_EXTERN(0x002E212C, u32, g_sgShader_ParticleVolume_id)
SG_EXTERN(0x002E2130, const char*, g_sgShader_ParticleVolume_name)
SG_EXTERN(0x002E2134, const char*, g_sgShader_ParticleVolume_vs)
SG_EXTERN(0x002E2140, u32, g_sgShader_Particle_BulletTrail_id)
SG_EXTERN(0x002E2144, const char*, g_sgShader_Particle_BulletTrail_name)
SG_EXTERN(0x002E2148, const char*, g_sgShader_Particle_BulletTrail_vs)
SG_EXTERN(0x002E214C, const char*, g_sgShader_Particle_BulletTrail_ps)
// The screen and skeleton programs (SG_Shader_Screen.cpp, SG_Shader_Skeleton.cpp)
// are listed in SG_ShaderPrograms.h.
#define SG_PROGRAM_REF(addr, type, name, value) PON_REF(addr, &name);
SG_SCREEN_PROGRAMS(SG_PROGRAM_REF)
SG_SKELETON_PROGRAMS(SG_PROGRAM_REF)

// ---- the function ---------------------------------------------------------------------
#define SG_REGISTER(cls, vs, ps, group) \
    g_sgShaderManager_0036788C->RegisterShader_001729A3(g_##cls##_name, vs, &g_##cls##_id, ps, &group)

// Called last by the sgShaderManager constructor (0x00172938). The manager
// pointer is reloaded for every call (a global the callee could change).
// PON_TEST: conv=cdecl ret=void seeds=4 poke=0x0036788C:0x4F000100
PON_FUNC(0x00175846) void sgRegisterShaders() {
    SG_REGISTER(sgShader_Screen, g_sgShader_Screen_vs, g_psName_Screen, g_sgScreenShaderGroup);
    SG_REGISTER(sgShader_Screen4x, g_sgShader_Screen4x_vs, g_sgShader_Screen4x_ps, g_sgScreenShaderGroup);
    SG_REGISTER(sgShader_ScreenColorConvert, g_sgShader_ScreenColorConvert_vs, g_sgShader_ScreenColorConvert_ps,
                g_sgScreenShaderGroup);
    SG_REGISTER(sgShader_ScreenColorSaturation, g_sgShader_ScreenColorSaturation_vs,
                g_sgShader_ScreenColorSaturation_ps, g_sgScreenShaderGroup);
    SG_REGISTER(sgShader_Screen_NormalMap_Pass2, g_sgShader_Screen_NormalMap_Pass2_vs, g_psName_NMap_Pass2_Specular,
                g_sgScreenShaderGroup);
    SG_REGISTER(sgShader_Screen_SXColorControl, g_sgShader_Screen_SXColorControl_vs,
                g_sgShader_Screen_SXColorControl_ps, g_sgScreenShaderGroup);
    SG_REGISTER(sgShader_1BoneLit, g_sgShader_1BoneLit_vs, g_psName_CharacterLit, g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_2BoneLit, g_sgShader_2BoneLit_vs, g_psName_CharacterLit, g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_4BoneLit, g_sgShader_4BoneLit_vs, g_psName_CharacterLit, g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_1Bone_Ghosted, g_sgShader_1Bone_Ghosted_vs, g_psName_CharacterLit_Ghost,
                g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_2Bone_Ghosted, g_sgShader_2Bone_Ghosted_vs, g_psName_CharacterLit_Ghost,
                g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_4Bone_Ghosted, g_sgShader_4Bone_Ghosted_vs, g_psName_CharacterLit_Ghost,
                g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_1BoneUnlit, g_sgShader_1BoneUnlit_vs, g_psName_Screen, g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_2BoneUnlit, g_sgShader_2BoneUnlit_vs, g_psName_Screen, g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_4BoneUnlit, g_sgShader_4BoneUnlit_vs, g_psName_Screen, g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_1Bone_DepthOnly, g_sgShader_1Bone_DepthOnly_vs, g_psName_DepthOnly, g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_2Bone_DepthOnly, g_sgShader_2Bone_DepthOnly_vs, g_psName_DepthOnly, g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_4Bone_DepthOnly, g_sgShader_4Bone_DepthOnly_vs, g_psName_DepthOnly, g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_1Bone_ShadowReceiver, g_sgShader_1Bone_ShadowReceiver_vs, g_psName_Screen,
                g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_2Bone_ShadowReceiver, g_sgShader_2Bone_ShadowReceiver_vs, g_psName_Screen,
                g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_4Bone_ShadowReceiver, g_sgShader_4Bone_ShadowReceiver_vs, g_psName_Screen,
                g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_1Bone_DOF, g_sgShader_1Bone_DOF_vs, g_psName_DOF, g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_2Bone_DOF, g_sgShader_2Bone_DOF_vs, g_psName_DOF, g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_4Bone_DOF, g_sgShader_4Bone_DOF_vs, g_psName_DOF, g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_1Bone_Possession, g_sgShader_1Bone_Possession_vs, g_psName_SkeletonPossession,
                g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_2Bone_Possession, g_sgShader_2Bone_Possession_vs, g_psName_SkeletonPossession,
                g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_4Bone_Possession, g_sgShader_4Bone_Possession_vs, g_psName_SkeletonPossession,
                g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_1Bone_NM_Pass0, g_sgShader_1Bone_NM_Pass0_vs, g_psName_NMap_Pass0_Diffuse,
                g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_1Bone_NM_Pass1, g_sgShader_1Bone_NM_Pass1_vs, g_psName_NMap_Pass1_RefVector,
                g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_1Bone_NM_Pass2, g_sgShader_1Bone_NM_Pass2_vs, g_psName_NMap_Pass2_Specular,
                g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_2Bone_NM_Pass0, g_sgShader_2Bone_NM_Pass0_vs, g_psName_NMap_Pass0_Diffuse,
                g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_2Bone_NM_Pass1, g_sgShader_2Bone_NM_Pass1_vs, g_psName_NMap_Pass1_RefVector,
                g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_2Bone_NM_Pass2, g_sgShader_2Bone_NM_Pass2_vs, g_psName_NMap_Pass2_Specular,
                g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_4Bone_NM_Pass0, g_sgShader_4Bone_NM_Pass0_vs, g_psName_NMap_Pass0_Diffuse,
                g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_4Bone_NM_Pass1, g_sgShader_4Bone_NM_Pass1_vs, g_psName_NMap_Pass1_RefVector,
                g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_4Bone_NM_Pass2, g_sgShader_4Bone_NM_Pass2_vs, g_psName_NMap_Pass2_Specular,
                g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_1BoneCodevision, g_sgShader_1BoneCodevision_vs, g_psName_Codevision_Character,
                g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_2BoneCodevision, g_sgShader_2BoneCodevision_vs, g_psName_Codevision_Character,
                g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_4BoneCodevision, g_sgShader_4BoneCodevision_vs, g_psName_Codevision_Character,
                g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_SkeletonFast_Codevision, g_sgShader_SkeletonFast_Codevision_vs,
                g_psName_Codevision_Character, g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_1BoneCel, g_sgShader_1BoneCel_vs, g_psName_Screen, g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_2BoneCel, g_sgShader_2BoneCel_vs, g_psName_Screen, g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_4BoneCel, g_sgShader_4BoneCel_vs, g_psName_Screen, g_sgSkeletonShaderGroup);
    SG_REGISTER(sgShader_Background_Lit, g_sgShader_Background_Lit_vs, g_psName_BackgroundLit,
                g_sgBackgroundShaderGroup);
    SG_REGISTER(sgShader_Background_Unlit, g_sgShader_Background_Unlit_vs, g_psName_SX3LayerMaterial,
                g_sgBackgroundShaderGroup);
    SG_REGISTER(sgShader_BackgroundCodeVision, g_sgShader_BackgroundCodeVision_vs, g_psName_Background,
                g_sgBackgroundShaderGroup);
    SG_REGISTER(sgShader_Background_ShadowCaster, g_sgShader_Background_ShadowCaster_vs, g_psName_Background,
                g_sgBackgroundShaderGroup);
    SG_REGISTER(sgShader_Background_ShadowReceiver, g_sgShader_Background_ShadowReceiver_vs, g_psName_Background,
                g_sgBackgroundShaderGroup);
    SG_REGISTER(sgShader_Background_DepthOnly, g_sgShader_Background_DepthOnly_vs, g_psName_DepthOnly,
                g_sgBackgroundShaderGroup);
    SG_REGISTER(sgShader_Background_DOF, g_sgShader_Background_DOF_vs, g_psName_DOF, g_sgBackgroundShaderGroup);
    SG_REGISTER(sgShader_Background_ProjectedVertex, g_sgShader_Background_ProjectedVertex_vs, g_psName_Screen,
                g_sgBackgroundShaderGroup);
    SG_REGISTER(sgShader_Background_NM_Pass0, g_sgShader_Background_NM_Pass0_vs, g_psName_NMap_Pass0_Diffuse,
                g_sgBackgroundShaderGroup);
    SG_REGISTER(sgShader_Background_NM_Pass1, g_sgShader_Background_NM_Pass1_vs, g_psName_NMap_Pass1_RefVector,
                g_sgBackgroundShaderGroup);
    SG_REGISTER(sgShader_Background_NM_Specular, g_sgShader_Background_NM_Specular_vs,
                g_sgShader_Background_NM_Specular_ps, g_sgBackgroundShaderGroup);
    SG_REGISTER(sgShader_MotionVector, g_sgShader_MotionVector_vs, g_psName_Screen, g_sgShaderGroup_002E1CC4);
    SG_REGISTER(sgShader_Particle, g_sgShader_Particle_vs, g_psName_SX3LayerMaterial, g_sgParticleShaderGroup);
    SG_REGISTER(sgShader_ParticleCodevision, g_sgShader_ParticleCodevision_vs, g_sgShader_ParticleCodevision_ps,
                g_sgParticleShaderGroup);
    SG_REGISTER(sgShader_ParticleVolume, g_sgShader_ParticleVolume_vs, g_psName_Screen, g_sgParticleShaderGroup);
    SG_REGISTER(sgShader_Particle_BulletTrail, g_sgShader_Particle_BulletTrail_vs,
                g_sgShader_Particle_BulletTrail_ps, g_sgParticleShaderGroup);
    SG_REGISTER(sgShader_Unlit, g_sgShader_Unlit_vs, g_psName_Screen, g_sgShaderGroup_002E1CC4);
    SG_REGISTER(sgShader_Lit, g_sgShader_Lit_vs, g_psName_Screen, g_sgShaderGroup_002E1CC4);
    SG_REGISTER(sgShader_Filter, g_sgShader_Filter_vs, g_sgShader_Filter_ps, g_sgScreenShaderGroup);
    SG_REGISTER(sgShader_Screen_DOF, g_sgShader_Screen_DOF_vs, g_sgShader_Screen_DOF_ps, g_sgScreenShaderGroup);
    SG_REGISTER(sgShader_DepthMap, g_sgShader_DepthMap_vs, g_sgShader_DepthMap_ps, g_sgScreenShaderGroup);

    sgShaderManager_RegisterStandalone_00172674(&g_psId_Background, g_psName_Background, true);
    sgShaderManager_RegisterStandalone_00172674(&g_psId_BackgroundLit, g_psName_BackgroundLit, true);
    sgShaderManager_RegisterStandalone_00172674(&g_psId_Background_Add, g_psName_Background_Add, true);
    sgShaderManager_RegisterStandalone_00172674(&g_psId_Background_Multiply, g_psName_Background_Multiply, true);
    sgShaderManager_RegisterStandalone_00172674(&g_psId_Screen, g_psName_Screen, true);
    sgShaderManager_RegisterStandalone_00172674(&g_psId_Multiply4X, g_psName_Multiply4X, true);
    sgShaderManager_RegisterStandalone_00172674(&g_psId_Subtract4X, g_psName_Subtract4X, true);
    sgShaderManager_RegisterStandalone_00172674(&g_psId_MotionSampler, g_psName_MotionSampler, true);
    sgShaderManager_RegisterStandalone_00172674(&g_psId_CodeBlend, g_psName_CodeBlend, true);
}
