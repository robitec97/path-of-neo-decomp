// SG_Shader_Reflection.cpp - mgReflectionScene (Z:\M3\Code\SG\Shaders\SG_Shader_Reflection.cpp,
// the __FILE__ of the allocation in its constructor), 0x00174F79-0x00175845.
//
// The reflection scene renders the six faces of a 64-texel environment cube
// as soft coloured gradients (a 64x64 specular falloff texture drawn as a quad
// per face), and can cross-fade the cube from another one. Its single
// instance (0x00367D0C, 0x24 bytes) is created by SG\MG_Display.cpp
// (0x0015BAEA) and rendered from 0x0015B7F1. The file also holds the
// sgShader_Reflection program (0x002E2250: never registered, never read).
// Linked after the particle shaders (SG_Shader_Particle.cpp ends 0x00174F78)
// and before SG_ShaderRegistration.cpp (0x00175846). See
// docs/findings/SG_Shader_Reflection.md.
#include <pon/pon.h>

#include "SG/Shaders/SG_ShaderDevice.h"
#include "SG/Shaders/SG_ShaderPrograms.h"

#define SG_SHADER_REFLECTION_FILE "Z:\\M3\\Code\\SG\\Shaders\\SG_Shader_Reflection.cpp"   // __FILE__ of the original

void* operator new(unsigned int size, const char* file, int line) throw();   // 0x00046D5B (SXAlloc.cpp)
void operator delete(void* p);                                               // 0x0004697B (SXAlloc.cpp)

// ---- externals ----------------------------------------------------------------------
// Constant colours of the math library (.data): (1, 1, 1, 1) and (0, 0, 0, 1).
extern const f32 g_sgWhite_002D6F40[4];
PON_REF(0x002D6F40, &g_sgWhite_002D6F40);
extern const f32 g_sgBlack_002D6F50[4];
PON_REF(0x002D6F50, &g_sgBlack_002D6F50);

// The screen shader's program id (SG_Shader_Screen.cpp).
PON_REF(0x002E2308, &g_sgShader_Screen_id);

// The frame time (SX2Game.cpp's .data).
extern f32 g_sgFrameTime_002EED2C;
PON_REF(0x002EED2C, &g_sgFrameTime_002EED2C);

// GPU memory bookkeeping of SG_GraphicsDevice.cpp: the label (name, line) and
// category of the allocations that follow (names descriptive).
void sgGpu_SetLabel_00160231(const char* name, int line);
PON_REF(0x00160231, &sgGpu_SetLabel_00160231);
void sgGpu_SetCategory_0016025C(int category);
PON_REF(0x0016025C, &sgGpu_SetCategory_0016025C);

// A 2-float value passed by value (texture coordinates).
struct sgVec2 {
    f32 x, y;
};

// The device's quad drawing (SG_GraphicsDevice.cpp, thiscall, ret 0x1C):
// corners a and b in 0..1 screen space, colour, texture corners by value.
class sgReflectionDevice : public sgGraphicsDevice {
public:
    void DrawQuad_001606F6(const sgVec2* a, const sgVec2* b, const f32* colour, sgVec2 uv0, sgVec2 uv1);
};
PON_REF(0x001606F6, &sgReflectionDevice::DrawQuad_001606F6);

// A render target of a cube face (slots 10/11: begin / end rendering into it).
class sgRenderSurface {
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
    virtual void Begin();          // 0x28
    virtual void End();            // 0x2C
};

// Copies a surface into another with a colour (another file, cdecl).
void sgSurface_Copy_00169C6F(sgRenderSurface* target, sgRenderSurface* source, const f32* colour);
PON_REF(0x00169C6F, &sgSurface_Copy_00169C6F);

// Textures (SG\SG_Texture.cpp): a 2D texture, its procedural fill and the
// Xbox cube texture (slot 11: the render surface of a face).
class sgTexture;
sgTexture* sgTexture_Create_0017000B(int width, int height, int levels, int format, int usage);
PON_REF(0x0017000B, &sgTexture_Create_0017000B);

class sgTextureProcedure {                 // vftable 0x002AE7B8 (RTTI)
public:
    virtual ~sgTextureProcedure();         // 0x00170080 (config/symbols.d/SG_Shader_Reflection.tsv)
    virtual void vf01() = 0;
    virtual void Generate();               // slot 2: 0x00170101, fills m_texture
    sgTexture* m_texture;                  // 0x04
};
class mgTextureProcedure_SpecularFalloff : public sgTextureProcedure {   // vftable 0x002AE7C8 (RTTI)
public:
    mgTextureProcedure_SpecularFalloff(sgTexture* texture);   // 0x00170087: exponent 8, 1, 1, white
    virtual void vf01();
    f32 m_exponent;                        // 0x08
    f32 m_0C;
    f32 m_10;
    f32 m_colour[4];                       // 0x14
};
PON_SIZE(mgTextureProcedure_SpecularFalloff, 0x24);

class sgTextureCube_Xbox {                 // vftable 0x002AE884 (RTTI), 0x70 bytes
public:
    sgTextureCube_Xbox(int size, int levels, int format);   // 0x0017060F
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
    virtual sgRenderSurface* GetFace(int face);   // 0x2C (0x00170427)
    u8 m_04[0x70 - 4];
};

// ---- the class --------------------------------------------------------------------------
class mgReflectionScene {                  // vftable 0x002AF26C (RTTI), 0x24 bytes
public:
    mgReflectionScene();                   // 0x0017573A
    virtual ~mgReflectionScene() { s_instance = NULL; }   // inline; deleting destructor 0x00175822
    void Blend(f32 t);                     // 0x00174F79
    void Fade();                           // 0x00175100
    void Render();                         // 0x00175135

    sgTexture* m_falloff;                  // 0x04: 64x64 specular falloff texture
    u32 m_08;
    f32 m_fadeTime;                        // 0x0C: 1 (seconds of a cross-fade)
    f32 m_fade;                            // 0x10: remaining cross-fade time
    sgTextureCube_Xbox* m_cube;            // 0x14: the reflection cube
    sgTextureCube_Xbox* m_cubeB;           // 0x18: read but unused by Blend
    sgTextureCube_Xbox* m_cubeFrom;        // 0x1C: the cube faded from
    u32 m_20;

    static mgReflectionScene* s_instance;  // 0x00367D0C
};
PON_SIZE(mgReflectionScene, 0x24);
PON_OFFSET(mgReflectionScene, m_cube, 0x14);

// ---- data -------------------------------------------------------------------------------
PON_DATA(0x002E2250) u32 g_sgShader_Reflection_id = 0xFFFFB000u;
PON_DATA(0x002E2254) const char* g_sgShader_Reflection_name = "sgShader_Reflection";
PON_DATA(0x002E2258) const char* g_sgShader_Reflection_vs = "SG_Shader_Reflection";
// The half sizes (* 0.5) of the falloff quad per cube face, in face order 5..0.
PON_DATA(0x002E2298) f32 g_sgReflectionFaceScale[6] = {0.5f, 0.46f, 0.55f, 0.75f, 0.65f, 0.65f};
PON_DATA(0x00367D08) u8 g_sgReflectionGrey;       // grey face colours (set by 0x0015D307)
PON_DATA(0x00367D09) u8 g_sgReflectionDisabled;
PON_DATA(0x00367D0C) mgReflectionScene* mgReflectionScene::s_instance;

// ---- fixtures ---------------------------------------------------------------------------
// The device (sgGraphicsDevice_Xbox vftable; every slot is a stub) at 0x4D000000,
// `this` with three cubes whose faces (stubbed slot 11) are the surfaces
// 0x4B800000 / 0x4B900000 / 0x4BA00000 with fake vftables whose slots 10/11
// are stand-ins with the same `ret` (0x00171A49, stubbed).
// PON_FIXTURE dev: poke=0x003282D8:0x4D000000 poke=0x4D000000:0x002AD89C
// PON_FIXTURE scene: poke=0x4F000104:0x4A000000 poke=0x4F000114:0x4B000000 poke=0x4F000118:0x4B100000
// PON_FIXTURE scene: poke=0x4F00011C:0x4B200000 poke=0x4B000000:0x002AE884 poke=0x4B100000:0x002AE884
// PON_FIXTURE scene: poke=0x4B200000:0x002AE884
// PON_FIXTURE scene: stub=0x00170427:{0x4B800000|0x4B900000|0x4BA00000}
// PON_FIXTURE scene: poke=0x4B800000:0x4B810000 poke=0x4B900000:0x4B810000 poke=0x4BA00000:0x4B810000
// PON_FIXTURE scene: poke=0x4B810028:0x00171A49 poke=0x4B81002C:0x00171A49

// ---- functions --------------------------------------------------------------------------

// Cross-fades every face of the cube: the face is overwritten with the old
// cube's face (opaque copy), then a full quad in (1 - t) and an additive one
// in t (the screen vertex shader, no depth, clamped texture addressing).
// PON_TEST: conv=thiscall args=float ret=void seeds=48 use=dev use=scene
PON_FUNC(0x00174F79) void mgReflectionScene::Blend(f32 t) {
    sgReflectionDevice* device = (sgReflectionDevice*)g_sgGraphicsDevice_003282D8;
    device->SetVertexShader(g_sgShader_Screen_id, 0);
    device->SetZEnable(0);
    device->SetZWriteEnable(0);
    device->SetRenderState3C(0);
    device->SetTextureAddress(0, 0, 0);
    f32 old[4], now[4];
    old[0] = 1.0f - t;
    old[1] = 1.0f - t;
    old[2] = 1.0f - t;
    old[3] = 1.0f;
    now[0] = t;
    now[1] = t;
    now[2] = t;
    now[3] = 1.0f;
    for (int face = 0; face < 6; face++) {
        sgRenderSurface* target = m_cube->GetFace(face);
        m_cubeB->GetFace(face);
        sgRenderSurface* source = m_cubeFrom->GetFace(face);
        target->Begin();
        device->SetBlendMode(0);
        sgSurface_Copy_00169C6F(target, source, g_sgWhite_002D6F40);
        sgVec2 a0 = {0.0f, 0.0f};
        sgVec2 b0 = {1.0f, 1.0f};
        sgVec2 uv0 = {0.0f, 0.0f};
        sgVec2 uv1 = {1.0f, 1.0f};
        device->DrawQuad_001606F6(&a0, &b0, old, uv0, uv1);
        device->SetBlendMode(2);
        sgVec2 a1 = {0.0f, 0.0f};
        sgVec2 b1 = {1.0f, 1.0f};
        device->DrawQuad_001606F6(&a1, &b1, now, uv0, uv1);
        target->End();
    }
}

// While a cross-fade runs: blend by the remaining share, count the frame off.
// PON_TEST: conv=thiscall ret=void seeds=64 poke=0x4F000110:{0x3F000000|0|0xBF800000|0x7FC00000}
// PON_TEST: poke=0x4F00010C:{0x3F800000|0x40000000} poke=0x002EED2C:float stub=0x00174F79:0
PON_FUNC(0x00175100) void mgReflectionScene::Fade() {
    if (m_fade > 0.0f) {
        Blend(m_fade / m_fadeTime);
        m_fade = m_fade - g_sgFrameTime_002EED2C;
    }
}

// One face: cleared to black, additive falloff quad of half size `scale` / 2
// around the centre in `colour`.
static __forceinline void mgReflectionScene_DrawFace(sgReflectionDevice* device, mgReflectionScene* scene,
                                                     int face, const f32* colour, f32 scale) {
    sgRenderSurface* surface = scene->m_cube->GetFace(face);
    surface->Begin();
    device->Clear(g_sgBlack_002D6F50, 1.0f, 1);
    device->SetBlendMode(2);
    device->SetTexture(0, scene->m_falloff);
    f32 c[4];
    c[0] = colour[0];
    c[1] = colour[1];
    c[2] = colour[2];
    c[3] = colour[3];
    f32 k = scale * 0.5f;
    sgVec2 a, b;
    a.x = 0.5f - k;
    a.y = 0.5f - k;
    b.x = k + 0.5f;
    b.y = k + 0.5f;
    sgVec2 uv0 = {0.0f, 0.0f};
    sgVec2 uv1 = {1.0f, 1.0f};
    device->DrawQuad_001606F6(&a, &b, c, uv0, uv1);
    surface->End();
}

// Renders the cube (after the cross-fade step) unless disabled: per face a
// colour (grey variants with 0x00367D08 set) and size.
// PON_TEST: conv=thiscall ret=void seeds=64 use=dev use=scene poke=0x00367D08:{0|1|0x100}
// PON_TEST: poke=0x00367D09:{0|0|1} stub=0x00175100:0
// PON_TEST: poke=0x002E2298:float poke=0x002E229C:float poke=0x002E22A0:float poke=0x002E22A4:float
// PON_TEST: poke=0x002E22A8:float poke=0x002E22AC:{0x3F266666|0x7FC00000|0xBF000000}
PON_FUNC(0x00175135) void mgReflectionScene::Render() {
    Fade();
    if (g_sgReflectionDisabled)
        return;
    u8 grey = g_sgReflectionGrey;
    sgReflectionDevice* device = (sgReflectionDevice*)g_sgGraphicsDevice_003282D8;
    f32 colour[4];
    // face 0
    if (grey) {
        colour[0] = 0.7f;
        colour[1] = 0.7f;
        colour[2] = 0.7f;
    } else {
        colour[0] = 0.8f;
        colour[1] = 0.7f;
        colour[2] = 0.5f;
    }
    colour[3] = 1.0f;
    mgReflectionScene_DrawFace(device, this, 0, colour, g_sgReflectionFaceScale[5]);
    // face 1
    colour[0] = 1.0f;
    colour[1] = 1.0f;
    colour[2] = grey ? 1.0f : 0.9f;
    colour[3] = 1.0f;
    mgReflectionScene_DrawFace(device, this, 1, colour, g_sgReflectionFaceScale[4]);
    // face 2
    colour[0] = 0.85f;
    colour[1] = 1.0f;
    colour[2] = 0.9f;
    colour[3] = 1.0f;
    mgReflectionScene_DrawFace(device, this, 2, colour, g_sgReflectionFaceScale[3]);
    // face 3
    if (grey) {
        colour[0] = 0.78f;
        colour[1] = 0.78f;
        colour[2] = 0.78f;
    } else {
        colour[0] = 0.64f;
        colour[1] = 0.78f;
        colour[2] = 0.89f;
    }
    colour[3] = 1.0f;
    mgReflectionScene_DrawFace(device, this, 3, colour, g_sgReflectionFaceScale[2]);
    // face 4
    if (grey) {
        colour[0] = 0.98f;
        colour[1] = 0.98f;
        colour[2] = 0.98f;
    } else {
        colour[0] = 1.0f;
        colour[1] = 0.98f;
        colour[2] = 0.76f;
    }
    colour[3] = 1.0f;
    mgReflectionScene_DrawFace(device, this, 4, colour, g_sgReflectionFaceScale[1]);
    // face 5
    mgReflectionScene_DrawFace(device, this, 5, g_sgWhite_002D6F40, g_sgReflectionFaceScale[0]);
}

// Fade time 1, no fade; the instance; a 64x64 texture filled with a specular
// falloff (exponent 2) and the 64-texel cube (4 levels) of this file.
// PON_TEST: conv=thiscall ret=ptr seeds=64 stub=0x0017000B:{0|0x4A000000} stub=0x00046D5B:{0|0x4C000000}
// PON_TEST: poke=0x002AF26C:0x5A5A5A5A
PON_FUNC(0x0017573A) mgReflectionScene::mgReflectionScene() {
    m_fadeTime = 1.0f;
    m_fade = 0.0f;
    s_instance = this;
    sgGpu_SetLabel_00160231("GPU: ReflectionScene 1", 0x75);
    m_falloff = sgTexture_Create_0017000B(0x40, 0x40, 1, 0, 1);
    {
        mgTextureProcedure_SpecularFalloff falloff(m_falloff);
        falloff.m_exponent = 2.0f;
        falloff.m_0C = 1.0f;
        falloff.Generate();
    }
    sgGpu_SetLabel_00160231("GPU: ReflectionSceneCube", 0xA2);
    sgGpu_SetCategory_0016025C(8);
    m_cube = new (SG_SHADER_REFLECTION_FILE, 0xA4) sgTextureCube_Xbox(0x40, 4, 0);
}

// 0x00175822: mgReflectionScene's deleting destructor (compiler-generated,
// config/generated_functions.d/SG_Shader_Reflection.tsv).
