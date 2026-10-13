// SG_ShaderPrograms.h - the shader program globals of the screen shaders
// (SG_Shader_Screen.cpp, .data 0x002E22FC-0x002E23E3) and the skeleton shaders
// (SG_Shader_Skeleton.cpp, .data 0x002E24B4-0x002E26AF), as X-macro lists
// X(address, type, name, initial value) in address order.
//
// Observed layout: each shader class has an id (0xFFFFB000 until
// sgRegisterShaders, 0x00175846, has the shader manager assign one), a pointer
// to its class name and pointers to its vertex / pixel shader names, defined
// one after the other (the order of the vs/ps names varies per class, e.g.
// Screen4x and SXColorControl have the pixel shader name first; the pixel shader
// name is often a shared global of the file instead). Each file starts with a
// group word (1; the registration passes its address; 0x001761C8/0x001761EC set
// the screen one to 1 again after changing the filter: hypothesis "rebuild").
// Unregistered programs are kept as they are (NeovisionScreenCopy,
// TechnicolorScreenCopy and PossessionTextureBlender are never registered; the
// latter's class name pointer is "sgShader_ScreenColorSaturation", a copy and
// paste slip of the original).
//
// Names are descriptive: g_<class>_id / _name / _vs / _ps, g_psName_<name> for
// pixel shader names used by several classes, g_psId_<name> for stand-alone
// pixel shader ids.
#pragma once
#include <pon/pon.h>

#define SG_SCREEN_PROGRAMS(X) \
    X(0x002E22FC, s32, g_sgScreenShaderGroup, 1) \
    X(0x002E2300, u32, g_psId_ScreenNoTexture, 0xFFFFB000u) \
    X(0x002E2304, const char*, g_psName_ScreenNoTexture, "SG_Shader_ScreenNoTexture") \
    X(0x002E2308, u32, g_sgShader_Screen_id, 0xFFFFB000u) \
    X(0x002E230C, const char*, g_sgShader_Screen_name, "sgShader_Screen") \
    X(0x002E2310, const char*, g_sgShader_Screen_vs, "SG_Shader_Screen") \
    X(0x002E2314, const char*, g_psName_Screen, "SG_Shader_Screen") \
    X(0x002E2318, u32, g_psId_Screen, 0xFFFFB000u) \
    X(0x002E231C, u32, g_sgShader_Screen4x_id, 0xFFFFB000u) \
    X(0x002E2320, const char*, g_sgShader_Screen4x_name, "sgShader_Screen4x") \
    X(0x002E2324, const char*, g_sgShader_Screen4x_ps, "SG_Shader_Multiply4x") \
    X(0x002E2328, const char*, g_sgShader_Screen4x_vs, "SG_Shader_Screen") \
    X(0x002E232C, u32, g_sgShader_NeovisionScreenCopy_id, 0xFFFFB000u) \
    X(0x002E2330, const char*, g_sgShader_NeovisionScreenCopy_name, "sgShader_NeovisionScreenCopy") \
    X(0x002E2334, const char*, g_sgShader_NeovisionScreenCopy_vs, "SG_Shader_NeovisionScreenCopy") \
    X(0x002E2338, const char*, g_sgShader_NeovisionScreenCopy_ps, "SG_Shader_NeovisionScreenCopy") \
    X(0x002E233C, u32, g_sgShader_NeovisionScreenCopy_psId, 0xFFFFB000u) \
    X(0x002E2340, u32, g_sgShader_Filter_id, 0xFFFFB000u) \
    X(0x002E2344, const char*, g_sgShader_Filter_name, "sgShader_Filter") \
    X(0x002E2348, const char*, g_sgShader_Filter_vs, "SG_Shader_Filter") \
    X(0x002E234C, const char*, g_sgShader_Filter_ps, "SG_Shader_Filter") \
    X(0x002E2360, u32, g_sgShader_ScreenColorConvert_id, 0xFFFFB000u) \
    X(0x002E2364, const char*, g_sgShader_ScreenColorConvert_name, "sgShader_ScreenColorConvert") \
    X(0x002E2368, const char*, g_sgShader_ScreenColorConvert_vs, "SG_Shader_Screen") \
    X(0x002E236C, const char*, g_sgShader_ScreenColorConvert_ps, "SG_Shader_ScreenColorConvert") \
    X(0x002E2370, u32, g_sgShader_ScreenColorSaturation_id, 0xFFFFB000u) \
    X(0x002E2374, const char*, g_sgShader_ScreenColorSaturation_name, "sgShader_ScreenColorSaturation") \
    X(0x002E2378, const char*, g_sgShader_ScreenColorSaturation_vs, "SG_Shader_Screen") \
    X(0x002E237C, const char*, g_sgShader_ScreenColorSaturation_ps, "SG_Shader_ScreenColorSaturation") \
    X(0x002E2384, u32, g_sgShader_Screen_DOF_id, 0xFFFFB000u) \
    X(0x002E2388, const char*, g_sgShader_Screen_DOF_name, "sgShader_Screen_DOF") \
    X(0x002E238C, const char*, g_sgShader_Screen_DOF_vs, "SG_Shader_Screen_DOF") \
    X(0x002E2390, const char*, g_sgShader_Screen_DOF_ps, "SG_Shader_Screen_DOF") \
    X(0x002E2394, u32, g_sgShader_Screen_NormalMap_Pass2_id, 0xFFFFB000u) \
    X(0x002E2398, const char*, g_sgShader_Screen_NormalMap_Pass2_name, "sgShader_Screen_NormalMap_Pass2") \
    X(0x002E239C, const char*, g_sgShader_Screen_NormalMap_Pass2_vs, "SG_Shader_Screen_NM_Pass2") \
    X(0x002E23A0, u32, g_sgShader_TechnicolorScreenCopy_id, 0xFFFFB000u) \
    X(0x002E23A4, const char*, g_sgShader_TechnicolorScreenCopy_name, "sgShader_TechnicolorScreenCopy") \
    X(0x002E23A8, const char*, g_sgShader_TechnicolorScreenCopy_vs, "SG_Shader_TechnicolorScreenCopy") \
    X(0x002E23AC, const char*, g_sgShader_TechnicolorScreenCopy_ps, "SG_Shader_TechnicolorScreenCopy") \
    X(0x002E23B0, u32, g_sgShader_TechnicolorScreenCopy_psId, 0xFFFFB000u) \
    X(0x002E23B4, u32, g_sgShader_DepthMap_id, 0xFFFFB000u) \
    X(0x002E23B8, const char*, g_sgShader_DepthMap_name, "sgShader_DepthMap") \
    X(0x002E23BC, const char*, g_sgShader_DepthMap_vs, "SG_Shader_Screen") \
    X(0x002E23C0, const char*, g_sgShader_DepthMap_ps, "SG_Shader_DepthMap") \
    X(0x002E23C4, u32, g_sgShader_Screen_SXColorControl_id, 0xFFFFB000u) \
    X(0x002E23C8, const char*, g_sgShader_Screen_SXColorControl_name, "sgShader_Screen_SXColorControl") \
    X(0x002E23CC, const char*, g_sgShader_Screen_SXColorControl_ps, "SG_Shader_Screen_SXColorControl") \
    X(0x002E23D0, const char*, g_sgShader_Screen_SXColorControl_vs, "SG_Shader_Screen") \
    X(0x002E23D4, u32, g_sgShader_Screen_PossessionTextureBlender_id, 0xFFFFB000u) \
    X(0x002E23D8, const char*, g_sgShader_Screen_PossessionTextureBlender_name, "sgShader_ScreenColorSaturation") \
    X(0x002E23DC, const char*, g_sgShader_Screen_PossessionTextureBlender_vs, "SG_Shader_PossessionTextureBlender") \
    X(0x002E23E0, const char*, g_sgShader_Screen_PossessionTextureBlender_ps, "SG_Shader_PossessionTextureBlender") \

#define SG_SKELETON_PROGRAMS(X) \
    X(0x002E24B4, s32, g_sgSkeletonShaderGroup, 1) \
    X(0x002E24B8, const char*, g_psName_CharacterLit, "SG_Shader_CharacterLit") \
    X(0x002E24BC, const char*, g_psName_CharacterLit_Ghost, "SG_Shader_CharacterLit_Ghost") \
    X(0x002E24C0, u32, g_sgShader_1Bone_DOF_id, 0xFFFFB000u) \
    X(0x002E24C4, const char*, g_sgShader_1Bone_DOF_name, "sgShader_1Bone_DOF") \
    X(0x002E24C8, const char*, g_sgShader_1Bone_DOF_vs, "SG_Shader_1Bone_DOF") \
    X(0x002E24CC, u32, g_sgShader_2Bone_DOF_id, 0xFFFFB000u) \
    X(0x002E24D0, const char*, g_sgShader_2Bone_DOF_name, "sgShader_2Bone_DOF") \
    X(0x002E24D4, const char*, g_sgShader_2Bone_DOF_vs, "SG_Shader_2Bone_DOF") \
    X(0x002E24D8, u32, g_sgShader_4Bone_DOF_id, 0xFFFFB000u) \
    X(0x002E24DC, const char*, g_sgShader_4Bone_DOF_name, "sgShader_4Bone_DOF") \
    X(0x002E24E0, const char*, g_sgShader_4Bone_DOF_vs, "SG_Shader_4Bone_DOF") \
    X(0x002E24E4, u32, g_sgShader_1Bone_DepthOnly_id, 0xFFFFB000u) \
    X(0x002E24E8, const char*, g_sgShader_1Bone_DepthOnly_name, "sgShader_1Bone_DepthOnly") \
    X(0x002E24EC, const char*, g_sgShader_1Bone_DepthOnly_vs, "SG_Shader_1Bone_DepthOnly") \
    X(0x002E24F0, u32, g_sgShader_2Bone_DepthOnly_id, 0xFFFFB000u) \
    X(0x002E24F4, const char*, g_sgShader_2Bone_DepthOnly_name, "sgShader_2Bone_DepthOnly") \
    X(0x002E24F8, const char*, g_sgShader_2Bone_DepthOnly_vs, "SG_Shader_2Bone_DepthOnly") \
    X(0x002E24FC, u32, g_sgShader_4Bone_DepthOnly_id, 0xFFFFB000u) \
    X(0x002E2500, const char*, g_sgShader_4Bone_DepthOnly_name, "sgShader_4Bone_DepthOnly") \
    X(0x002E2504, const char*, g_sgShader_4Bone_DepthOnly_vs, "SG_Shader_4Bone_DepthOnly") \
    X(0x002E2508, u32, g_sgShader_1BoneLit_id, 0xFFFFB000u) \
    X(0x002E250C, const char*, g_sgShader_1BoneLit_name, "sgShader_1BoneLit") \
    X(0x002E2510, const char*, g_sgShader_1BoneLit_vs, "SG_Shader_1BoneLit") \
    X(0x002E2514, u32, g_sgShader_2BoneLit_id, 0xFFFFB000u) \
    X(0x002E2518, const char*, g_sgShader_2BoneLit_name, "sgShader_2BoneLit") \
    X(0x002E251C, const char*, g_sgShader_2BoneLit_vs, "SG_Shader_2BoneLit") \
    X(0x002E2520, u32, g_sgShader_4BoneLit_id, 0xFFFFB000u) \
    X(0x002E2524, const char*, g_sgShader_4BoneLit_name, "sgShader_4BoneLit") \
    X(0x002E2528, const char*, g_sgShader_4BoneLit_vs, "SG_Shader_4BoneLit") \
    X(0x002E252C, u32, g_sgShader_1BoneLitMapped_id, 0xFFFFB000u) \
    X(0x002E2530, const char*, g_sgShader_1BoneLitMapped_name, "sgShader_1BoneLitMapped") \
    X(0x002E2534, const char*, g_sgShader_1BoneLitMapped_vs, "SG_Shader_1BoneLitMapped") \
    X(0x002E2538, u32, g_sgShader_2BoneLitMapped_id, 0xFFFFB000u) \
    X(0x002E253C, const char*, g_sgShader_2BoneLitMapped_name, "sgShader_2BoneLitMapped") \
    X(0x002E2540, const char*, g_sgShader_2BoneLitMapped_vs, "SG_Shader_2BoneLitMapped") \
    X(0x002E2544, u32, g_sgShader_4BoneLitMapped_id, 0xFFFFB000u) \
    X(0x002E2548, const char*, g_sgShader_4BoneLitMapped_name, "sgShader_4BoneLitMapped") \
    X(0x002E254C, const char*, g_sgShader_4BoneLitMapped_vs, "SG_Shader_4BoneLitMapped") \
    X(0x002E2550, u32, g_sgShader_1BoneUnlit_id, 0xFFFFB000u) \
    X(0x002E2554, const char*, g_sgShader_1BoneUnlit_name, "sgShader_1BoneUnlit") \
    X(0x002E2558, const char*, g_sgShader_1BoneUnlit_vs, "SG_Shader_1BoneUnlit") \
    X(0x002E255C, u32, g_sgShader_2BoneUnlit_id, 0xFFFFB000u) \
    X(0x002E2560, const char*, g_sgShader_2BoneUnlit_name, "sgShader_2BoneUnlit") \
    X(0x002E2564, const char*, g_sgShader_2BoneUnlit_vs, "SG_Shader_2BoneUnlit") \
    X(0x002E2568, u32, g_sgShader_4BoneUnlit_id, 0xFFFFB000u) \
    X(0x002E256C, const char*, g_sgShader_4BoneUnlit_name, "sgShader_4BoneUnlit") \
    X(0x002E2570, const char*, g_sgShader_4BoneUnlit_vs, "SG_Shader_4BoneUnlit") \
    X(0x002E2574, u32, g_sgShader_1Bone_ShadowReceiver_id, 0xFFFFB000u) \
    X(0x002E2578, const char*, g_sgShader_1Bone_ShadowReceiver_name, "sgShader_1Bone_ShadowReceiver") \
    X(0x002E257C, const char*, g_sgShader_1Bone_ShadowReceiver_vs, "SG_Shader_1Bone_ShadowReceiver") \
    X(0x002E2580, u32, g_sgShader_2Bone_ShadowReceiver_id, 0xFFFFB000u) \
    X(0x002E2584, const char*, g_sgShader_2Bone_ShadowReceiver_name, "sgShader_2Bone_ShadowReceiver") \
    X(0x002E2588, const char*, g_sgShader_2Bone_ShadowReceiver_vs, "SG_Shader_2Bone_ShadowReceiver") \
    X(0x002E258C, u32, g_sgShader_4Bone_ShadowReceiver_id, 0xFFFFB000u) \
    X(0x002E2590, const char*, g_sgShader_4Bone_ShadowReceiver_name, "sgShader_4Bone_ShadowReceiver") \
    X(0x002E2594, const char*, g_sgShader_4Bone_ShadowReceiver_vs, "SG_Shader_4Bone_ShadowReceiver") \
    X(0x002E2598, u32, g_sgShader_1BoneCodevision_id, 0xFFFFB000u) \
    X(0x002E259C, const char*, g_sgShader_1BoneCodevision_name, "sgShader_1BoneCodevision") \
    X(0x002E25A0, const char*, g_sgShader_1BoneCodevision_vs, "SG_Shader_1BoneCodevision") \
    X(0x002E25A4, const char*, g_psName_Codevision_Character, "SG_Shader_Codevision_Character") \
    X(0x002E25A8, u32, g_sgShader_2BoneCodevision_id, 0xFFFFB000u) \
    X(0x002E25AC, const char*, g_sgShader_2BoneCodevision_name, "sgShader_2BoneCodevision") \
    X(0x002E25B0, const char*, g_sgShader_2BoneCodevision_vs, "SG_Shader_2BoneCodevision") \
    X(0x002E25B4, u32, g_sgShader_4BoneCodevision_id, 0xFFFFB000u) \
    X(0x002E25B8, const char*, g_sgShader_4BoneCodevision_name, "sgShader_4BoneCodevision") \
    X(0x002E25BC, const char*, g_sgShader_4BoneCodevision_vs, "SG_Shader_4BoneCodevision") \
    X(0x002E25C0, u32, g_sgShader_1BoneCel_id, 0xFFFFB000u) \
    X(0x002E25C4, const char*, g_sgShader_1BoneCel_name, "sgShader_1BoneCel") \
    X(0x002E25C8, const char*, g_sgShader_1BoneCel_vs, "SG_Shader_1BoneCel") \
    X(0x002E25CC, u32, g_sgShader_2BoneCel_id, 0xFFFFB000u) \
    X(0x002E25D0, const char*, g_sgShader_2BoneCel_name, "sgShader_2BoneCel") \
    X(0x002E25D4, const char*, g_sgShader_2BoneCel_vs, "SG_Shader_2BoneCel") \
    X(0x002E25D8, u32, g_sgShader_4BoneCel_id, 0xFFFFB000u) \
    X(0x002E25DC, const char*, g_sgShader_4BoneCel_name, "sgShader_4BoneCel") \
    X(0x002E25E0, const char*, g_sgShader_4BoneCel_vs, "SG_Shader_4BoneCel") \
    X(0x002E25E4, u32, g_sgShader_1Bone_NM_Pass0_id, 0xFFFFB000u) \
    X(0x002E25E8, const char*, g_sgShader_1Bone_NM_Pass0_name, "sgShader_1Bone_NM_Pass0") \
    X(0x002E25EC, const char*, g_sgShader_1Bone_NM_Pass0_vs, "SG_Shader_1Bone_NM_Pass0") \
    X(0x002E25F0, u32, g_sgShader_2Bone_NM_Pass0_id, 0xFFFFB000u) \
    X(0x002E25F4, const char*, g_sgShader_2Bone_NM_Pass0_name, "sgShader_2Bone_NM_Pass0") \
    X(0x002E25F8, const char*, g_sgShader_2Bone_NM_Pass0_vs, "SG_Shader_2Bone_NM_Pass0") \
    X(0x002E25FC, u32, g_sgShader_4Bone_NM_Pass0_id, 0xFFFFB000u) \
    X(0x002E2600, const char*, g_sgShader_4Bone_NM_Pass0_name, "sgShader_4Bone_NM_Pass0") \
    X(0x002E2604, const char*, g_sgShader_4Bone_NM_Pass0_vs, "SG_Shader_4Bone_NM_Pass0") \
    X(0x002E2608, u32, g_sgShader_1Bone_NM_Pass1_id, 0xFFFFB000u) \
    X(0x002E260C, const char*, g_sgShader_1Bone_NM_Pass1_name, "sgShader_1Bone_NM_Pass1") \
    X(0x002E2610, const char*, g_sgShader_1Bone_NM_Pass1_vs, "SG_Shader_1Bone_NM_Pass1") \
    X(0x002E2614, u32, g_sgShader_2Bone_NM_Pass1_id, 0xFFFFB000u) \
    X(0x002E2618, const char*, g_sgShader_2Bone_NM_Pass1_name, "sgShader_2Bone_NM_Pass1") \
    X(0x002E261C, const char*, g_sgShader_2Bone_NM_Pass1_vs, "SG_Shader_2Bone_NM_Pass1") \
    X(0x002E2620, u32, g_sgShader_4Bone_NM_Pass1_id, 0xFFFFB000u) \
    X(0x002E2624, const char*, g_sgShader_4Bone_NM_Pass1_name, "sgShader_4Bone_NM_Pass1") \
    X(0x002E2628, const char*, g_sgShader_4Bone_NM_Pass1_vs, "SG_Shader_4Bone_NM_Pass1") \
    X(0x002E262C, u32, g_sgShader_1Bone_NM_Pass2_id, 0xFFFFB000u) \
    X(0x002E2630, const char*, g_sgShader_1Bone_NM_Pass2_name, "sgShader_1Bone_NM_Pass2") \
    X(0x002E2634, const char*, g_sgShader_1Bone_NM_Pass2_vs, "SG_Shader_1Bone_NM_Pass2") \
    X(0x002E2638, u32, g_sgShader_2Bone_NM_Pass2_id, 0xFFFFB000u) \
    X(0x002E263C, const char*, g_sgShader_2Bone_NM_Pass2_name, "sgShader_2Bone_NM_Pass2") \
    X(0x002E2640, const char*, g_sgShader_2Bone_NM_Pass2_vs, "SG_Shader_2Bone_NM_Pass2") \
    X(0x002E2644, u32, g_sgShader_4Bone_NM_Pass2_id, 0xFFFFB000u) \
    X(0x002E2648, const char*, g_sgShader_4Bone_NM_Pass2_name, "sgShader_4Bone_NM_Pass2") \
    X(0x002E264C, const char*, g_sgShader_4Bone_NM_Pass2_vs, "SG_Shader_4Bone_NM_Pass2") \
    X(0x002E2650, u32, g_sgShader_SkeletonFast_Codevision_id, 0xFFFFB000u) \
    X(0x002E2654, const char*, g_sgShader_SkeletonFast_Codevision_name, "sgShader_SkeletonFast_Codevision") \
    X(0x002E2658, const char*, g_sgShader_SkeletonFast_Codevision_vs, "SG_Shader_SkeletonFast_Codevision") \
    X(0x002E265C, u32, g_sgShader_1Bone_Ghosted_id, 0xFFFFB000u) \
    X(0x002E2660, const char*, g_sgShader_1Bone_Ghosted_name, "sgShader_1Bone_Ghosted") \
    X(0x002E2664, const char*, g_sgShader_1Bone_Ghosted_vs, "SG_Shader_1Bone_Ghosted") \
    X(0x002E266C, u32, g_sgShader_2Bone_Ghosted_id, 0xFFFFB000u) \
    X(0x002E2670, const char*, g_sgShader_2Bone_Ghosted_name, "sgShader_2Bone_Ghosted") \
    X(0x002E2674, const char*, g_sgShader_2Bone_Ghosted_vs, "SG_Shader_2Bone_Ghosted") \
    X(0x002E2678, u32, g_sgShader_4Bone_Ghosted_id, 0xFFFFB000u) \
    X(0x002E267C, const char*, g_sgShader_4Bone_Ghosted_name, "sgShader_4Bone_Ghosted") \
    X(0x002E2680, const char*, g_sgShader_4Bone_Ghosted_vs, "SG_Shader_4Bone_Ghosted") \
    X(0x002E2684, u32, g_sgShader_1Bone_Possession_id, 0xFFFFB000u) \
    X(0x002E2688, const char*, g_sgShader_1Bone_Possession_name, "sgShader_1Bone_Possession") \
    X(0x002E268C, const char*, g_sgShader_1Bone_Possession_vs, "SG_Shader_1Bone_Possession") \
    X(0x002E2690, const char*, g_psName_SkeletonPossession, "SG_Shader_SkeletonPossession") \
    X(0x002E2698, u32, g_sgShader_2Bone_Possession_id, 0xFFFFB000u) \
    X(0x002E269C, const char*, g_sgShader_2Bone_Possession_name, "sgShader_2Bone_Possession") \
    X(0x002E26A0, const char*, g_sgShader_2Bone_Possession_vs, "SG_Shader_2Bone_Possession") \
    X(0x002E26A4, u32, g_sgShader_4Bone_Possession_id, 0xFFFFB000u) \
    X(0x002E26A8, const char*, g_sgShader_4Bone_Possession_name, "sgShader_4Bone_Possession") \
    X(0x002E26AC, const char*, g_sgShader_4Bone_Possession_vs, "SG_Shader_4Bone_Possession") \

// Declarations (definitions are in the two shader files).
#define SG_PROGRAM_DECLARE(addr, type, name, value) extern type name;
SG_SCREEN_PROGRAMS(SG_PROGRAM_DECLARE)
SG_SKELETON_PROGRAMS(SG_PROGRAM_DECLARE)
