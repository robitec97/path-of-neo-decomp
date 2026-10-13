// SG_ShaderUtility.h - sgShaderUtility (Z:\M3\Code\SG\Shaders\SG_ShaderUtility.cpp):
// the camera values the shaders share, taken from the current viewport once per
// update. Class name original (RTTI); member names descriptive.
#pragma once
#include <pon/pon.h>

#include "unknown/VectorMath.h"

class sgShaderUtility {   // vftable 0x002AED00 (one slot: the deleting destructor 0x001733DB), 0x9C bytes
public:
    sgShaderUtility();                    // 0x001732E8
    virtual ~sgShaderUtility() { ; }      // implicit (the empty statement keeps the vptr store)
    void Update();                        // 0x0017333F

    static void Create();                 // 0x001733B2

    Vec3 m_viewDir;     // 0x04: the camera's z axis in world space ((1, 0, 0) at construction)
    Vec3 m_viewPos;     // 0x10: the camera position ((0, 0, 0) at construction)
    Mat4 m_view;        // 0x1C: world -> camera (the viewport camera's matrix)
    Mat4 m_invView;     // 0x5C: camera -> world

    static sgShaderUtility* s_instance;   // 0x00367894
};
PON_SIZE(sgShaderUtility, 0x9C);
PON_OFFSET(sgShaderUtility, m_viewDir, 0x04);
PON_OFFSET(sgShaderUtility, m_viewPos, 0x10);
PON_OFFSET(sgShaderUtility, m_view, 0x1C);
PON_OFFSET(sgShaderUtility, m_invView, 0x5C);

// Constant vectors of the math library (.data 0x002D6FBC..., used by several
// files; names descriptive).
extern const Vec3 g_vec3AxisX_002D6FBC;   // (1, 0, 0)
extern const Vec3 g_vec3AxisY_002D6FC8;   // (0, 1, 0)
extern const Vec3 g_vec3AxisZ_002D6FD4;   // (0, 0, 1)
extern const Vec4 g_vec4UnitW_002D6FE4;   // (0, 0, 0, 1)
extern const Vec3 g_vec3Zero_0030BFC0;    // (0, 0, 0), after the identity matrix 0x0030BF80
PON_REF(0x002D6FBC, &g_vec3AxisX_002D6FBC);
PON_REF(0x002D6FC8, &g_vec3AxisY_002D6FC8);
PON_REF(0x002D6FD4, &g_vec3AxisZ_002D6FD4);
PON_REF(0x002D6FE4, &g_vec4UnitW_002D6FE4);
PON_REF(0x0030BFC0, &g_vec3Zero_0030BFC0);
