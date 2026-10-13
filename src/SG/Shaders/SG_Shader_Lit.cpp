// SG_Shader_Lit.cpp - sgShader_Lit and sgShader_Unlit, 0x00174321-0x00174344
// (two constructors).
//
// File name: hypothesis (the classes, RTTI; the translation unit's first datum
// is the pixel shader name "SG_Shader_Lighting", so SG_Shader_Lighting.cpp is
// as likely). Its .data (0x002E2014-0x002E202F: that name and the two programs)
// precedes its header-defined static string 0x002E2030 and the two type
// descriptors; SG\Shaders files are linked in name order, after the background
// shaders (and a data-only translation unit with the 4X / ColorAlpha /
// SX3LayerMaterial pixel shader programs, 0x002E1FD8-0x002E1FF7) and before
// SG_Shader_MotionVector.cpp. Both classes keep sgShader's empty slot 2
// (0x00023ECD, config/symbols.d/SG_Shader_Lit.tsv). See
// docs/findings/SG_Shader_Lit.md.
#include "SU/SU_DataSet_Registration.h"

// ---- data -------------------------------------------------------------------------------
// The programs (registered by 0x00175846 with SG_Shader.cpp's group word
// 0x002E1CC4); names as in SG_ShaderRegistration.cpp.
PON_DATA(0x002E2014) const char* g_psName_Lighting = "SG_Shader_Lighting";   // never registered
PON_DATA(0x002E2018) u32 g_sgShader_Unlit_id = 0xFFFFB000u;
PON_DATA(0x002E201C) const char* g_sgShader_Unlit_name = "sgShader_Unlit";
PON_DATA(0x002E2020) const char* g_sgShader_Unlit_vs = "SG_Shader_Unlit";
PON_DATA(0x002E2024) u32 g_sgShader_Lit_id = 0xFFFFB000u;
PON_DATA(0x002E2028) const char* g_sgShader_Lit_name = "sgShader_Lit";
PON_DATA(0x002E202C) const char* g_sgShader_Lit_vs = "SG_Shader_Lit";

// ---- functions --------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr poke=0x002AF0D4:0x5A5A5A5A
PON_FUNC(0x00174321) sgShader_Lit::sgShader_Lit() {}

// PON_TEST: conv=thiscall ret=ptr poke=0x002AF0E4:0x5A5A5A5A
PON_FUNC(0x00174333) sgShader_Unlit::sgShader_Unlit() {}
