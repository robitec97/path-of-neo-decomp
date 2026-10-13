// SG_ShaderUtility.cpp - sgShaderUtility (Z:\M3\Code\SG\Shaders\SG_ShaderUtility.cpp,
// the __FILE__ of its allocation in 0x001733B2), 0x001732E8-0x001733F7.
//
// Linked after SG_ShaderManager_Xbox.cpp (hypothesis name, ends 0x001732E7) and
// before the background shaders (SG_Shader_Background.cpp, from 0x001733F8).
// The single instance (0x00367894) is created by the graphics device code
// (0x00160548) and updated from the viewport camera by 0x00157BCA; the
// background shaders read the camera position from it. See SG_ShaderUtility.h
// and docs/findings/SG_ShaderUtility.md.
#include "SG/Shaders/SG_ShaderUtility.h"

#include "Matrix/Shared/General/SXCamera.h"

#define SG_SHADERUTILITY_FILE "Z:\\M3\\Code\\SG\\Shaders\\SG_ShaderUtility.cpp"   // __FILE__ of the original

void* operator new(unsigned int size, const char* file, int line) throw();   // 0x00046D5B (SXAlloc.cpp)
void operator delete(void* p);                                               // 0x0004697B (SXAlloc.cpp)

extern SXViewport* g_viewport;   // the current viewport (SXCamera.cpp's name)
PON_REF(0x002EEC5C, &g_viewport);

PON_DATA(0x00367894) sgShaderUtility* sgShaderUtility::s_instance;

// The constants are poked with other values so that a wrong source differs.
// PON_TEST: conv=thiscall ret=ptr poke=0x002D6FBC:float poke=0x002D6FC0:float poke=0x002D6FC4:float
// PON_TEST: poke=0x0030BFC0:float poke=0x0030BFC4:float poke=0x0030BFC8:float
PON_FUNC(0x001732E8) sgShaderUtility::sgShaderUtility() : m_viewDir(g_vec3AxisX_002D6FBC), m_viewPos(g_vec3Zero_0030BFC0) {}

// The camera matrix and its inverse, the camera's z axis in world space (the
// inverse's rotation applied to (0, 0, 1)) and the camera position. The matrix
// helpers run for real (Invert of a random matrix, singular or not).
// PON_TEST: conv=thiscall ret=void seeds=64 poke=0x002EEC5C:{0x4C000000|0x4C100000}
// PON_TEST: poke=0x4C000238:0x3F800000 poke=0x4C00024C:0x3F800000 poke=0x4C000260:0x3F800000 poke=0x4C000274:0x3F800000
// PON_TEST: poke=0x4C000268:float poke=0x4C00026C:float poke=0x4C000270:float poke=0x4C00023C:float
// PON_TEST: poke=0x4C00027C:float poke=0x4C000280:float poke=0x4C000284:float
// PON_TEST: execute=0x001101ED,0x00110941,0x0002DFFA
PON_FUNC(0x0017333F) void sgShaderUtility::Update() {
    m_view = g_viewport->camera.matrix;
    m_invView = m_view;
    m_invView.Invert();
    Vec3 dir;
    m_viewDir = *m_invView.InvTransform_0002DFFA(&dir, &g_vec3AxisZ_002D6FD4);
    m_viewPos = g_viewport->camera.position;
}

// PON_TEST: ret=void stub=0x00046D5B:{0|0x4C000000}
PON_FUNC(0x001733B2) void sgShaderUtility::Create() {
    s_instance = new (SG_SHADERUTILITY_FILE, 0x1C) sgShaderUtility;
}

// 0x001733DB: sgShaderUtility's deleting destructor (compiler-generated,
// config/generated_functions.d/SG_ShaderUtility.tsv).
