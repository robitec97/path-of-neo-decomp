// SG_Shader_MotionVector.cpp - sgShader_MotionVector (motion blur vectors),
// 0x00174345-0x00174426.
//
// File name: hypothesis (the class, RTTI, and its program names
// "SG_Shader_MotionVector" / "SG_Shader_MotionSampler"). Its .data
// (0x002E2088-0x002E20A3: the programs, a changed flag and a constant) precedes
// its header-defined static string 0x002E20A4 and the type descriptor; it
// follows SG_Shader_Lit.cpp (hypothesis name) and precedes a data-only
// translation unit with the normal map pixel shader names (0x002E20E4) and the
// particle shaders. See docs/findings/SG_Shader_MotionVector.md.
//
// The vertex constants are one static block (0x003679A0, 14 registers): the
// current and previous transforms (two matrices, set by index), the object
// matrix, a scale vector and (0, 0, 0, 1).
#include "SU/SU_DataSet_Registration.h"

#include "SG/Shaders/SG_ShaderDevice.h"
#include "SG/Shaders/SG_ShaderUtility.h"
#include "unknown/VectorMath.h"

// ---- externals ----------------------------------------------------------------------
void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor);
PON_REF(0x00011087, &VectorConstructorIterator_00011087);
void EmptyCtor_000FA33B();
PON_REF(0x000FA33B, &EmptyCtor_000FA33B);

// ---- data -------------------------------------------------------------------------------
// The programs (registered by 0x00175846; names as in SG_ShaderRegistration.cpp).
PON_DATA(0x002E2088) u32 g_psId_MotionSampler = 0xFFFFB000u;
PON_DATA(0x002E208C) const char* g_psName_MotionSampler = "SG_Shader_MotionSampler";
PON_DATA(0x002E2090) u32 g_sgShader_MotionVector_id = 0xFFFFB000u;
PON_DATA(0x002E2094) const char* g_sgShader_MotionVector_name = "sgShader_MotionVector";
PON_DATA(0x002E2098) const char* g_sgShader_MotionVector_vs = "SG_Shader_MotionVector";
PON_DATA(0x002E209C) s32 g_sgMotionVectorChanged = 1;   // set by the matrix setters; read by no code
PON_DATA(0x002E20A0) f32 g_sgMotionVectorScale = 0.0625f;

// Two matrices (implicit constructor 0x001743FF; static initialiser 0x0021A298).
struct sgMat4x2 {
    Mat4 m[2];
    sgMat4x2();
};
PON_SIZE(sgMat4x2, 0x80);

// The constant block, vertex c0-c13 (plain arrays here; .bss).
struct sgMotionVectorConstants {
    f32 transforms[2][16];   // c0-c7 (0x003679A0)
    f32 object[16];          // c8-c11 (0x00367A20)
    f32 scale[4];            // c12 (0x00367A60): (0.0625, 0.0625, 1, 1)
    f32 unitW[4];            // c13 (0x00367A70): (0, 0, 0, 1)
};
PON_SIZE(sgMotionVectorConstants, 0xE0);
PON_DATA(0x003679A0) sgMotionVectorConstants g_sgMotionVectorConstants;

// ---- functions --------------------------------------------------------------------------

// Slot 2 (does not use `this`): completes the block and uploads it with the
// inline D3D call (14 registers from c0).
// PON_TEST: conv=thiscall ret=void seeds=64 poke=0x002E20A0:float
// PON_TEST: poke=0x002D6FE4:float poke=0x002D6FE8:float poke=0x002D6FEC:float poke=0x002D6FF0:float
// PON_TEST: poke=0x0022BE60:0x4C800000 poke=0x0022BE64:0x4C900000 execute=0x0021F4D0
// PON_TEST: poke=0x0022BE58:0x4CA00000 poke=0x4CA00000:0x4CB00000 poke=0x4CA00004:0x4CC00000
// PON_TEST: poke=0x4CA00784:0x4CD00000 poke=0x4CD00008:0x4CE00000
PON_FUNC(0x00174345) void sgShader_MotionVector::vf02() {
    sgMotionVectorConstants& c = g_sgMotionVectorConstants;
    c.scale[0] = g_sgMotionVectorScale;
    c.scale[1] = g_sgMotionVectorScale;
    c.scale[2] = 1.0f;
    c.scale[3] = 1.0f;
    c.unitW[0] = g_vec4UnitW_002D6FE4.x;
    c.unitW[1] = g_vec4UnitW_002D6FE4.y;
    c.unitW[2] = g_vec4UnitW_002D6FE4.z;
    c.unitW[3] = g_vec4UnitW_002D6FE4.w;
    D3D_SetVertexShaderConstant(0, &c, 14);
}

// Transform `index` (0: current, 1: previous; hypothesis) of the block.
// PON_TEST: args={0|1},ptr ret=void execute=0x001101ED
PON_FUNC(0x001743C5) void sgShader_MotionVector_SetTransform(int index, const Mat4* matrix) {
    *(Mat4*)g_sgMotionVectorConstants.transforms[index] = *matrix;
    g_sgMotionVectorChanged = 1;
}

// The object matrix of the block (called by SG_Material.cpp).
// PON_TEST: args=ptr ret=void execute=0x001101ED
PON_FUNC(0x001743E6) void sgShader_MotionVector_SetObjectMatrix(const Mat4* matrix) {
    *(Mat4*)g_sgMotionVectorConstants.object = *matrix;
    g_sgMotionVectorChanged = 1;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001743FF) sgMat4x2::sgMat4x2() {
    VectorConstructorIterator_00011087(m, 0x40, 2, (void*)&EmptyCtor_000FA33B);
}

// PON_TEST: conv=thiscall ret=ptr poke=0x002AF124:0x5A5A5A5A
PON_FUNC(0x00174415) sgShader_MotionVector::sgShader_MotionVector() {}
