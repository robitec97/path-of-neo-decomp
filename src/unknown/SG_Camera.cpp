// SG_Camera.cpp - sgCameraDataSet and sgCamera (0x0015F0A3-0x0015F1B3).
//
// File name a hypothesis (see SG_Camera.h and docs/findings/SG_Display.md):
// between the font texture unit (0x0015F069) and SG\SG_Display.cpp, whose
// first functions (0x0015F1B4, 0x0015F1C2) are the out-of-line constructors of
// its own arrays. .rdata 0x002AD360-0x002AD37F (0.5625, the two vftables);
// .data: the type descriptors of sgCameraDataSet, sgSceneNode and sgCamera
// (0x002E132C-0x002E137F) and the header string 0x002E1380 (hypothesis).
// The functions are in link order.
#include "unknown/SG_Camera.h"

#include "Matrix/Shared/General/SXCamera.h"
#include "SG/Shaders/SG_ShaderDevice.h"

extern SXViewport* g_viewport;   // the current viewport (SXCamera.cpp's name)
PON_REF(0x002EEC5C, &g_viewport);

PON_REF(0x0016FCAC, &sgSceneNode::Render_0016FCAC);

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0015F0A3) sgCameraDataSet::sgCameraDataSet()
    : m_aspect(0.5625f), m_0C(1.0f), m_18(0.0f), m_1C(0.0f), m_20(0.0f), m_24(0.0f), m_28(0),
      m_2C(1.0f) {}

// PON_TEST: conv=thiscall args=float ret=void
PON_FUNC(0x0015F0EF) void sgCameraDataSet::SetAspect(f32 aspect) {
    m_aspect = aspect;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0015F0FD) sgCamera::sgCamera() {}

// The four diagonal floats of the scale matrix (a frame local; SetIdentity is a
// stub, so only the stores made here are compared) are compared where it is
// passed; the device object is a fixed fake (only the pointer is passed).
// PON_TEST: args=ptr ret=void poke=0x002EEC5C:{0x4C000000|0x4C100000} poke=0x003282D8:{0x4D000000|0}
// PON_TEST: deref=0x00110252:1:4 deref=0x00110252:1@0x14:4 deref=0x00110252:1@0x28:4 deref=0x00110252:1@0x3C:4
PON_FUNC(0x0015F134) void sgCamera_GetProjection(Mat4* out) {
    f32 a, b;
    g_sgGraphicsDevice_003282D8->GetScale_00160323(1, &a, &b);
    Mat4 scale;
    scale.SetIdentity();
    scale.m[0] = 1.0f;
    scale.m[5] = 1.0f;
    scale.m[10] = 1.0f;
    scale.m[15] = 1.0f;
    out->SetProduct(&g_viewport->proj, &scale);
}

// 0x0015F18C: sgCamera's deleting destructor (compiler-generated,
// config/generated_functions.d/SG_Camera.tsv).

// sgCamera's destructor (implicit in the original; declared in the class and
// mapped to this address in config/symbols.d/SG_Camera.tsv, so that the
// deleting destructor calls it): the member's inline destructor stores
// suDataSet's vftable, the base destructor is a tail call. A free function
// because clang would also store sgCamera's own vftable (MSVC does not: the
// body is empty).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0015F1A8) void __thiscall sgCamera_Destruct(sgCamera* self) {
    self->m_data.~sgCameraDataSet();
    self->sgSceneNode::~sgSceneNode();
}
