// MG_Display.cpp - Z:\M3\Code\SG\MG_Display.cpp (0x00157864-0x0015C218): mgDisplayGame.
// See MG_Display.h.
//
// Placement (observed): the code follows the XB file layer (0x00157863) and ends
// before MG_DripText.cpp's first function (0x0015C219, unoptimised code its
// constructor calls). The unit's .rdata starts with the two render-list
// vftables (0x002AC950 sgRenderList_Character, 0x002AC978 sgRenderList_Background)
// and runs through the messages, the effect names and the "GPU: ..." buffer
// names to "GPU: DepthOfFieldMap (%dx%d)", before MG_DripText.cpp's __FILE__.
#include "SG/MG_Display.h"

#include <pon/crt.h>

#include "SG/Shaders/SG_ShaderUtility.h"
#include "Matrix/Shared/General/SX3Player.h"
#include "SF_FileSystem/SF_Serialiser.h"
#include "unknown/RimTrace.h"
#include "SG/MG_DripText.h"

#define MG_DISPLAY_FILE "Z:\\M3\\Code\\SG\\MG_Display.cpp"   // __FILE__

extern "C" {
// D3D8 (config/symbols.d/SF_File_SXSystem.tsv).
void __stdcall D3DDevice_BlockUntilIdle(void);
void __stdcall D3DDevice_GetTile(u32 index, void* tile);
void __stdcall D3DDevice_SetTile(u32 index, const void* tile);
}

void* operator new(unsigned int size, const char* file, int line) throw();   // 0x00046D5B (SXAlloc.cpp)
void operator delete(void* p);                                                // 0x0004697B

// ---- externals ---------------------------------------------------------------------------
PON_REF(0x003282D8, &g_mgDevice_003282D8);
PON_REF(0x0015F378, &sgDisplay::SetRenderList);
PON_REF(0x0015F39B, &sgDisplay::GetRenderList);

// suTimer (RimTrace.cpp) as seen from here.
class mgTimer {
public:
    void Start();                       // 0x00117419
    void Stop();                        // 0x00117441
    u8 m_00[0xC];
    u8 running;                         // 0x0C
};
PON_REF(0x00117419, &mgTimer::Start);
PON_REF(0x00117441, &mgTimer::Stop);
extern mgTimer g_mgFrameTimer_003126BC;
PON_REF(0x003126BC, &g_mgFrameTimer_003126BC);
extern f32 g_mgFrameTime_002E14A4;     // the last frame's time (seconds)
PON_REF(0x002E14A4, &g_mgFrameTime_002E14A4);
extern f32 g_mgFrameRate_002EECCC;     // 1 / frame time
PON_REF(0x002EECCC, &g_mgFrameRate_002EECCC);
extern u8 g_mgTilingEnabled_002E109F;  // the effect buffer may get a tile
PON_REF(0x002E109F, &g_mgTilingEnabled_002E109F);

// The viewport (SXCamera.cpp) as RenderScene and the letterbox read it.
struct mgSceneBackground {
    u8 m_00[0x8C];
    f32 colour[4];                      // 0x8C: the clear colour
};
struct mgViewportScene {
    u8 m_000[0x13C];
    mgSceneBackground* background;      // 0x13C
};
struct mgViewport {
    u8 m_000[0x47C];
    mgViewportScene* scene;             // 0x47C
    u8 m_480[0x4C0 - 0x480];
    s32 skipFrames;                     // 0x4C0: frames still drawn without the scene (pause, resume)
    s32 cinemascope;                    // 0x4C4: 2.35:1 bars (RIM "letterbox reset" sets it)
    s32 letterbox;                      // 0x4C8: 16:9 bars
};
extern mgViewport* g_mgViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_mgViewport_002EEC5C);

PON_REF(0x00367894, &sgShaderUtility::s_instance);
PON_REF(0x0017333F, &sgShaderUtility::Update);
void sgShader_MotionVector_SetTransform(int index, const Mat4* matrix);   // 0x001743C5
PON_REF(0x001743C5, &sgShader_MotionVector_SetTransform);
void mgDisplay_Fn_0015E50F();          // after the frame's update (the bullet-trail file)
PON_REF(0x0015E50F, &mgDisplay_Fn_0015E50F);

// =====================================================================================
// Small helpers
// =====================================================================================
// The masks of a swizzled texture: the bits of u, v and w interleave from the
// lowest, while each coordinate still has bits.
// PON_TEST: conv=thiscall args={1|2|64|256|0x1000},{1|4|64|512},{1|1|8|0} ret=void
PON_FUNC(0x00157864) void Swizzler::Set(u32 width, u32 height, u32 depth) {
    m_width = width;
    m_height = height;
    m_depth = depth;
    m_maskU = 0;
    m_maskV = 0;
    m_maskW = 0;
    m_u = 0;
    m_v = 0;
    m_w = 0;
    u32 bit = 1;
    u32 i = 1;
    u32 more;
    do {
        more = 0;
        if (i < width) {
            m_maskU |= bit;
            bit <<= 1;
            more = bit;
        }
        if (i < height) {
            m_maskV |= bit;
            bit <<= 1;
            more = bit;
        }
        if (i < depth) {
            m_maskW |= bit;
            bit <<= 1;
            more = bit;
        }
        i <<= 1;
    } while (more != 0);
}

// PON_TEST: conv=thiscall args=int ret=ptr
PON_FUNC(0x001578C5) sgRenderList_Character::sgRenderList_Character(int capacity) : sgRenderList(capacity) {}

// PON_TEST: conv=thiscall args=int ret=ptr
PON_FUNC(0x001578DD) sgRenderList_Background::sgRenderList_Background(int capacity) : sgRenderList(capacity) {}

// Drops a reference; at 0 the object deletes itself (returns 0).
// PON_TEST: conv=thiscall ret=int poke=0x4F000100:0x002AC950 poke=0x4F000104:{0|1|2|-3}
PON_FUNC(0x001578F5) s32 mgSharedObject::Release() {
    m_refs--;
    if (m_refs > 0) return m_refs;
    delete this;
    return 0;
}

// The shader utility singleton.
// PON_TEST: conv=cdecl ret=ptr
PON_FUNC(0x00157908) sgShaderUtility* mgGetShaderUtility() {
    return sgShaderUtility::s_instance;
}

// A position copied out of an object (+0x10; shared code, also SX3Critter slot 9).
struct mgPositioned {
    u8 m_00[0x10];
    Vec3 pos;                           // 0x10
    void GetPosition(Vec3* out);                                // 0x0015790E
};
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x0015790E) void mgPositioned::GetPosition(Vec3* out) {
    out->x = (f32)(x87)pos.x;   // through the x87 stack (fld / fstp)
    out->y = pos.y;
    out->z = pos.z;
}

// PON_TEST: conv=cdecl ret=void poke=0x003282D8:0x40000000 poke=0x40000000:0x002AD89C
PON_FUNC(0x00157926) void mgClearTextures() {
    mgDevice* device = g_mgDevice_003282D8;
    device->SetTexture(0, NULL);
    device->SetTexture(1, NULL);
    device->SetTexture(2, NULL);
    device->SetTexture(3, NULL);
}

// The viewport: the full render target, or with the letterbox flag (and not
// `fullScreen`) its band from 1/8 to 7/8 of the height.
// The device's and the render target's slots point at known functions so the
// stubs can return a render target and its sizes.
// PON_FIXTURE rt: poke=0x003282D8:0x40000000 poke=0x40000000:0x40100000
// PON_FIXTURE rt: poke=0x401000DC:0x00157908 stub=0x00157908:0x40300000 poke=0x401000C4:0x0015F39B
// PON_FIXTURE rt: poke=0x40300000:0x40400000 poke=0x40400018:0x00157CF1 poke=0x4040001C:0x00157CF1
// PON_FIXTURE rt: stub=0x00157CF1:{640|480|0x80000001|7}
// PON_TEST: conv=thiscall args={0|1|0x100} ret=void use=rt poke=0x002EEC5C:0x40200000 poke=0x402004C8:{0|1|1}
// PON_TEST: deref=0x0015F39B:0:16
PON_FUNC(0x00157966) void mgDisplayGame::SetViewport(u8 fullScreen) {
    mgDevice* device = g_mgDevice_003282D8;
    mgRect rect;
    if (g_mgViewport_002EEC5C->letterbox != 0 && !fullScreen) {
        mgRenderTarget* a = device->GetRenderTarget();
        mgRenderTarget* b = device->GetRenderTarget();
        f32 top = (f32)((x87)a->GetHeight() * (x87)0.125f);
        rect.left = (f32)((x87)b->GetWidth() * (x87)0.0f);
        rect.top = top;
        a = device->GetRenderTarget();
        b = device->GetRenderTarget();
        f32 bottom = (f32)((x87)a->GetHeight() * (x87)0.875f);
        rect.right = (f32)(x87)b->GetWidth();
        rect.bottom = bottom;
    } else {
        rect.left = 0.0f;
        rect.top = 0.0f;
        mgRenderTarget* a = device->GetRenderTarget();
        mgRenderTarget* b = device->GetRenderTarget();
        f32 bottom = (f32)(x87)a->GetHeight();
        rect.right = (f32)(x87)b->GetWidth();
        rect.bottom = bottom;
    }
    device->SetViewport(&rect);
}

// Frame timing: the frame rate from the last frame's time (1/30 s when it is
// not positive), then the timer restarts.
// PON_TEST: conv=cdecl ret=void poke=0x003126C8:{0|1} poke=0x002E14A4:{0x3D088889|0|0xBF800000|0x7FC00000|0x3F000000}
PON_FUNC(0x00157AAA) void mgUpdateFrameRate() {
    mgTimer* timer = &g_mgFrameTimer_003126BC;
    if (timer->running) timer->Stop();
    f32 t = g_mgFrameTime_002E14A4;
    if (t <= 0.0f) t = 0.0333333351f;
    g_mgFrameRate_002EECCC = 1.0f / t;
    timer->Start();
}

// Sets the effect buffer as tile 3 (when tiling is enabled). The message names
// the other function.
// PON_TEST: conv=thiscall ret=void poke=0x4F02B08C:{0|1|0x100} poke=0x002E109F:{0|1}
// PON_TEST: poke=0x4F02B0A0:0x40300000 poke=0x40300000:0x40400000 poke=0x4040000C:0x00157CF1
// PON_TEST: poke=0x40400010:0x00157CF1 poke=0x40400014:0x00157CF1 stub=0x00157CF1:{0x1000|0x2000|0x48000000|0x200}
// PON_TEST: deref=0x0021CC50:1:24
PON_FUNC(0x00157AF4) void mgDisplayGame::EnableFullScreenEffectBuffer() {
    if (m_fullScreenEffect == 1) {
        RimTrace("mgDisplayGame::DisableFullScreenEffectBuffer() - is already disabled\n");
        return;
    }
    D3DDevice_BlockUntilIdle();
    if (!m_fullScreenEffect && g_mgTilingEnabled_002E109F) {
        memset(m_tile, 0, sizeof(m_tile));
        D3DDevice_GetTile(3, m_tile);
        u32 size = m_effectBuffer->vf04();
        m_tile[0] = 0;
        m_tile[3] = m_effectBuffer->vf03();
        m_tile[2] = size;
        m_tile[1] = m_effectBuffer->vf05();
        m_tile[5] = 0;
        m_tile[4] = 0;
        D3DDevice_SetTile(3, m_tile);
    }
    m_fullScreenEffect = 1;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F02B08C:{0|1|0x100} poke=0x002E109F:{0|1}
PON_FUNC(0x00157B98) void mgDisplayGame::DisableFullScreenEffectBuffer() {
    if (!m_fullScreenEffect) {
        RimTrace("mgDisplayGame::DisableFullScreenEffectBuffer() - is already disabled\n");
        return;
    }
    m_fullScreenEffect = 0;
    D3DDevice_BlockUntilIdle();
    if (g_mgTilingEnabled_002E109F) D3DDevice_SetTile(3, NULL);
}

// The base update, the shader utility, and the motion-vector transforms of this
// and the last frame.
// PON_TEST: conv=thiscall ret=void execute=0x001101ED
PON_FUNC(0x00157BCA) void mgDisplayGame::Update() {
    sgDisplay::Update();
    sgShaderUtility::s_instance->Update();
    m_viewProj0 = m_viewProj1;
    m_viewProj1 = m_viewProj;
    sgShader_MotionVector_SetTransform(0, &m_viewProj1);
    sgShader_MotionVector_SetTransform(1, &m_viewProj0);
    mgDisplay_Fn_0015E50F();
}

// Default device state (state caching off while it is set).
// PON_TEST: conv=thiscall ret=void poke=0x003282D8:0x40000000 poke=0x40000000:0x002AD89C
PON_FUNC(0x00157C1C) void mgDisplayGame::ResetDeviceState() {
    mgDevice* device = g_mgDevice_003282D8;
    device->SetStateCaching(0);
    device->SetBlendMode(0);
    device->SetCullMode(0);
    device->SetZEnable(0);
    device->SetZWriteEnable(0);
    device->SetDepthBias(0.0f);
    device->SetRenderState3C(0);
    device->SetRenderState3D(0.0f);
    device->SetStencilEnable(0);
    device->SetTexture(0, NULL);
    device->SetTexture(1, NULL);
    device->SetTexture(2, NULL);
    device->SetTexture(3, NULL);
    device->SetTextureAddress(0, 2, 2);
    device->SetTextureAddress(1, 2, 2);
    device->SetTextureAddress(2, 2, 2);
    device->SetTextureAddress(3, 2, 2);
    device->SetStateCaching(1);
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00157CF1) void* mgDisplayGame::Get2AF60() {
    return m_2AF60;
}

// The normalization cube map (RTTI sgNormalizationCubeMap, vftable 0x002ADCC8;
// 8 bytes, its code at 0x00166011-0x0016612A): +4 the cube texture.
class sgNormalizationCubeMap {
public:
    sgNormalizationCubeMap(u32 size);                           // 0x001660ED
    void Build();                                               // 0x00166011: fills the six faces
    void* m_00;                                                 // (vftable)
    void* m_cube;                                               // 0x04
};
PON_SIZE(sgNormalizationCubeMap, 8);
PON_REF(0x00166011, &sgNormalizationCubeMap::Build);

// PON_TEST: conv=thiscall ret=ptr poke=0x4F02B094:{0|0x40000000}
PON_FUNC(0x00157CF8) void* mgDisplayGame::GetNormalizationCube() {
    return m_normalCube ? m_normalCube->m_cube : NULL;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F02B094:{0|0x40000000}
PON_FUNC(0x00157D09) void mgDisplayGame::BuildNormalizationCubeMap() {
    if (m_normalCube) m_normalCube->Build();
}

// ---- render passes ------------------------------------------------------------------------
PON_REF(0x0015F3B2, &sgDisplay::DrawRenderList);
void sgDebugMessage_001604AE(int id, const char* name);   // the folded empty function
PON_REF(0x001604AE, &sgDebugMessage_001604AE);
x87 mgEffectFade_0015E590();                             // unrounded ST0 (config/callee_types.d)
PON_REF(0x0015E590, &mgEffectFade_0015E590);
void sgSurface_Copy_00169C6F(mgRenderTarget* dst, mgRenderTarget* src, const f32* colour);   // sgSurface_Copy (SG_RenderSurface.cpp)
PON_REF(0x00169C6F, &sgSurface_Copy_00169C6F);
// sgSurface_CopyRemapped (SG_RenderSurface.cpp): copies one remapped surface into another.
void sgSurface_CopyRemapped_00169E11(mgRenderTarget* dst, void* src);
PON_REF(0x00169E11, &sgSurface_CopyRemapped_00169E11);
class mgReflectionSource {               // mgReflectionScene (SG_Shader_Reflection.cpp)
public:
    void* GetTexture_00162F13();
};
PON_REF(0x00162F13, &mgReflectionSource::GetTexture_00162F13);
extern mgReflectionSource* g_mgReflection_00367D0C;
PON_REF(0x00367D0C, &g_mgReflection_00367D0C);
extern mgDisplayGame* g_mgDisplay_003126A8;
PON_REF(0x003126A8, &g_mgDisplay_003126A8);
extern const f32 g_mgWhite_002D6F40[4];                 // colour (1, 1, 1, 1) (hypothesis)
PON_REF(0x002D6F40, &g_mgWhite_002D6F40);
extern const f32 g_mgClearColour_002D6F50[4];
PON_REF(0x002D6F50, &g_mgClearColour_002D6F50);
extern u32 g_mgClearFlags_002AD45C;
PON_REF(0x002AD45C, &g_mgClearFlags_002AD45C);
extern u32 g_sgShader_Screen_id;                         // 0x002E2308
PON_REF(0x002E2308, &g_sgShader_Screen_id);
extern u32 g_mgShader_002E2394;
PON_REF(0x002E2394, &g_mgShader_002E2394);
extern void* g_sgRemappedDepthBuffer_0032C53C;   // g_sgRemappedDepthBuffer (SG_GraphicsDevice_Xbox.cpp)
PON_REF(0x0032C53C, &g_sgRemappedDepthBuffer_0032C53C);
extern f32 g_mgNormalMapFade_002E1140;
PON_REF(0x002E1140, &g_mgNormalMapFade_002E1140);
extern u8 g_mgNormalMapPass2_002E109A;
PON_REF(0x002E109A, &g_mgNormalMapPass2_002E109A);
extern u8 g_mgNormalMapCopy_002E1098;
PON_REF(0x002E1098, &g_mgNormalMapCopy_002E1098);
extern u8 g_mg_002E10B4;
PON_REF(0x002E10B4, &g_mg_002E10B4);
extern mgDripText* g_mgDripText_003126A0;   // created by the constructor
PON_REF(0x003126A0, &g_mgDripText_003126A0);

PON_DATA(0x003126AC) s32 g_mgNormalMapPass;   // the normal-map pass being drawn (0, 1, 2)
PON_DATA(0x003126D0) u8 g_mgStencilPasses;    // the passes use the stencil buffer
PON_DATA(0x00312674) void* g_mgBuffer2AF9CSurface;
PON_DATA(0x0031268D) u8 g_mg_0031268D;
PON_DATA(0x0036775C) u8 g_mg_0036775C;

static inline void mgStencil(mgDevice* d, u8 enable, int func, int writeMask, int op) {
    d->SetStencilEnable(enable);
    d->SetRenderState46(func);
    d->SetRenderState48(-1);
    d->SetRenderState47(writeMask);
    d->SetRenderState45(op);
    d->SetRenderState44(0);
    d->SetRenderState48b(-1);
}

// The device's fixtures: the Xbox vftable (slots stubbed); the render target
// returned by GetRenderTarget is random memory with the effect buffer's
// vftable poked into the display.
// PON_FIXTURE dev: poke=0x003282D8:0x40000000 poke=0x40000000:0x002AD89C
// PON_FIXTURE buf: poke=0x4F02B0A0:0x40300000 poke=0x40300000:0x002AC950 poke=0x4F02B060:0x40400000
// PON_FIXTURE buf: poke=0x40400000:0x002AC950 poke=0x4F02B070:0x40500000 poke=0x40500000:0x002AC950
// PON_FIXTURE buf: poke=0x4F02B09C:0x40600000 poke=0x40600000:0x002AC950
// "rt": GetRenderTarget returns 0x40300000 whose slots 1 (fills a rectangle:
// out= on 0x0015F39B), 2, Begin and End point at known functions.
// PON_FIXTURE rtf: stub=0x0016094E:0x40300000 poke=0x40300000:0x40310000 poke=0x40310004:0x0015F39B
// PON_FIXTURE rtf: poke=0x40310008:0x00157908 poke=0x40310028:0x00157CF1 poke=0x4031002C:0x00157CF1
// "surf": every surface is that object; all its slots point at known functions
// (0x00157CF1 ret 0, 0x0015F39B ret 4), CreateSurface returns it too.
// PON_FIXTURE surf: use=rtf stub=0x001611AB:0x40300000 poke=0x4031000C:0x00157CF1 poke=0x40310010:0x00157CF1
// PON_FIXTURE surf: poke=0x40310014:0x00157CF1 poke=0x40310018:0x00157CF1 poke=0x4031001C:0x00157CF1
// PON_FIXTURE surf: poke=0x40310030:0x00157CF1 poke=0x40310034:0x0015F39B poke=0x40310038:0x00157CF1

// Draws render lists 0x10 and 0x11 into the effect buffer (pass 0 and 1), and
// pass 2 (the reflection) when it is on, through the stencil buffer when
// 0x003126D0 is set. Nothing after pass 0 once the effect has faded out.
// PON_TEST: conv=thiscall ret=void use=dev use=buf poke=0x003126D0:{0|1}
// PON_TEST: poke=0x002E1098:{0|0x10000|0x10001|1} poke=0x003126A8:0x4F000100 stub=0x0015E590:f{0|0.5|2|nan}
// PON_TEST: poke=0x002E1140:{0x3F800000|0} deref=0x00161BB8:0:16
PON_FUNC(0x00157D19) void mgDisplayGame::RenderNormalMapPasses() {
    mgDevice* d = g_mgDevice_003282D8;
    g_mgNormalMapPass = 0;
    mgClearTextures();
    sgDebugMessage_001604AE(0x65, "NormalMapPass0 Render");
    DrawRenderList(0x10);
    x87 fade = mgEffectFade_0015E590();
    if (fade >= (x87)g_mgNormalMapFade_002E1140) return;
    mgClearTextures();
    mgRenderTarget* buffer = m_effectBuffer;
    buffer->Begin();
    f32 colour[4];
    colour[0] = 0.0f;
    colour[1] = 0.0f;
    colour[2] = 0.0f;
    colour[3] = 0.0f;
    d->Clear(colour, 1.0f, 1);
    SetViewport(0);
    g_mgNormalMapPass = 1;
    if (g_mgStencilPasses) mgStencil(d, 1, 7, 0xFF, 2);
    d->SetTextureStageFloat(1, 0.0f);
    d->SetBlendMode(0);
    d->SetColourWriteMask(0xF);
    sgDebugMessage_001604AE(0x66, "NormalMapPass1 Render");
    DrawRenderList(0x11);
    d->SetRenderState39(2);
    d->SetDepthBias(0.0f);
    buffer->End();
    SetViewport(0);
    if (!g_mgNormalMapPass2_002E109A) return;
    g_mgNormalMapPass = 2;
    mgClearTextures();
    if (g_mgStencilPasses) mgStencil(d, 1, 3, 0xFF, 0);
    d->SetZEnable(0);
    d->SetZWriteEnable(0);
    mgRenderTarget* effect = g_mgDisplay_003126A8->m_effectBuffer;
    void* reflection = g_mgReflection_00367D0C->GetTexture_00162F13();
    d->SetTexture(0, effect->vf02());
    d->SetTexture(3, reflection);
    d->SetTextureFilter(0, 0);
    d->SetTextureFilter(3, 1);
    d->SetTextureAddress(0, 0, 0);
    d->SetBlendMode(2);
    sgDebugMessage_001604AE(0x67, "NormalMapPass2 Render");
    if (g_mgNormalMapCopy_002E1098) {
        d->vf35(0);
        d->SetVertexShader(g_mgShader_002E2394, 0);
        sgSurface_Copy_00169C6F(d->GetRenderTarget(), buffer, g_mgWhite_002D6F40);
        d->SetVertexShader(g_sgShader_Screen_id, 0);
        d->vf35(1);
    } else {
        d->SetZEnable(1);
        d->SetZWriteEnable(0);
        d->SetCullMode(0);
        DrawRenderList(0x11);
    }
    d->SetTextureFilter(0, 1);
    if (g_mgStencilPasses) mgStencil(d, 0, 7, 0, 0);
}

// The frame buffer at quarter size into 0x2AF60 (and 0x2AF70 filled).
// PON_TEST: conv=thiscall ret=void use=dev use=buf
PON_FUNC(0x0015802C) void mgDisplayGame::DownsampleFramebufferQuarter() {
    sgDebugMessage_001604AE(0x6F, "DownsampleFramebufferQuarter");
    mgDevice* d = g_mgDevice_003282D8;
    mgRenderTarget* target = d->GetRenderTarget();
    d->SetZEnable(0);
    d->SetZWriteEnable(0);
    d->SetCullMode(0);
    d->SetBlendMode(0);
    d->SetTextureFilter(0, 1);
    d->SetVertexShader(g_sgShader_Screen_id, 0);
    sgSurface_Copy_00169C6F(m_2AF60, target, g_mgWhite_002D6F40);
    d->SetTextureFilter(0, 0);
    d->SetZEnable(0);
    d->SetZWriteEnable(0);
    d->SetVertexShader(g_sgShader_Screen_id, 0);
    d->SetBlendMode(0);
    d->SetColourWriteMask(0xF);
    m_2AF60->Begin();
    sgSurface_CopyRemapped_00169E11(m_2AF70, g_sgRemappedDepthBuffer_0032C53C);
    d->SetTextureFilter(0, 1);
    m_2AF60->End();
    g_mg_0036775C = 0;
}

// Restores some device state when 0x0031268D is set (the render target's slot 1
// fills a rectangle that is not used).
// PON_TEST: conv=thiscall ret=void use=dev use=rtf poke=0x0031268D:{0|1}
PON_FUNC(0x00158709) void mgDisplayGame::RestoreDeviceState() {
    if (!g_mg_0031268D) return;
    mgDevice* d = g_mgDevice_003282D8;
    mgRect rect;
    d->GetRenderTarget()->vf01(&rect);
    d->SetBlendMode(0);
    d->SetZEnable(0);
    d->SetZWriteEnable(0);
    d->SetTextureAddress(0, 0, 0);
}

// PON_TEST: conv=thiscall ret=void use=dev use=buf poke=0x003126A0:0x40700000 poke=0x40700000:0x002AC950
// PON_TEST: deref=0x00161BB8:0:16
PON_FUNC(0x0015875F) void mgDisplayGame::ClearBuffer2AF9C() {
    mgDevice* d = g_mgDevice_003282D8;
    m_2AF9C->Begin();
    d->Clear(g_mgClearColour_002D6F50, 1.0f, g_mgClearFlags_002AD45C);
    g_mgDripText_003126A0->Render();
    g_mgBuffer2AF9CSurface = m_2AF9C->vf02();
    m_2AF9C->End();
    m_2AF9C->vf0E();
}

// The loading screen starts again: the next RenderLoadingScreen resets the drip
// text (the resource manager's loading loop tail-jumps here with ECX = the display).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001587C2) void mgDisplayGame::RestartLoadingScreen() {
    g_mg_002E10B4 = 1;
}

// The device's quad (SG_GraphicsDevice.cpp): corners a and b in 0..1, a colour,
// texture corners by value.
struct mgVec2 {
    f32 x, y;
};
class mgQuadDevice : public mgDevice {
public:
    void DrawQuad_001606F6(const mgVec2* a, const mgVec2* b, const f32* colour, mgVec2 uv0, mgVec2 uv1);
};
PON_REF(0x001606F6, &mgQuadDevice::DrawQuad_001606F6);

void sgShader_Screen_SXColorControl_SetColourA(const f32* colour);   // 0x00176219
PON_REF(0x00176219, &sgShader_Screen_SXColorControl_SetColourA);
void sgShader_Screen_SXColorControl_SetColourB(const f32* colour);   // 0x00176251
PON_REF(0x00176251, &sgShader_Screen_SXColorControl_SetColourB);
extern u8 g_mgColourCorrection_002E1099;
PON_REF(0x002E1099, &g_mgColourCorrection_002E1099);
extern f32 g_mgColourShift_002E1144;
PON_REF(0x002E1144, &g_mgColourShift_002E1144);
extern f32 g_mgBrightness_002EF5CC;          // an option (settings +0x90, hypothesis)
PON_REF(0x002EF5CC, &g_mgBrightness_002EF5CC);
struct mgColourPair {
    f32 a;                                   // colour A component (shifted)
    f32 b;                                   // colour B component
};
extern mgColourPair g_mgColourControl_00326EB0[3];
PON_REF(0x00326EB0, &g_mgColourControl_00326EB0);
extern u32 g_mgShader_002E23C4;
PON_REF(0x002E23C4, &g_mgShader_002E23C4);

// The colour-control screen shader over the whole frame: colour A shifted by
// shift * (brightness - 1).
// PON_TEST: conv=thiscall ret=void poke=0x003282D8:0x40000000 poke=0x40000000:0x002AD89C
// PON_TEST: poke=0x002E1099:{0|1|1} poke=0x002E1144:{0x3F000000|0x3DCCCCCD} poke=0x002EF5CC:{0x3F800000|0x3FC00000|0x3F333333}
// PON_TEST: poke=0x00326EB0:0x3E800000 poke=0x00326EB4:0x3F000000 poke=0x00326EB8:0x3F400000
// PON_TEST: poke=0x00326EBC:0x3DCCCCCD poke=0x00326EC0:0x3F99999A poke=0x00326EC4:0x3C23D70A
// PON_TEST: use=rtf out=0x0015F39B:0@8:{0x44200000|0x43200000}
// PON_TEST: out=0x0015F39B:0@12:{0x43F00000|0x42F00000} deref=0x00176219:0:16 deref=0x00176251:0:16
// PON_TEST: deref=0x001606F6:0:8 deref=0x001606F6:1:8
PON_FUNC(0x00158125) void mgDisplayGame::ApplyColourCorrection() {
    if (!g_mgColourCorrection_002E1099) return;
    f32 shift = g_mgColourShift_002E1144;
    f32 adjust = shift * g_mgBrightness_002EF5CC - shift;
    f32 colourA[4];
    f32 colourB[4];
    colourA[1] = g_mgColourControl_00326EB0[1].a + adjust;
    colourA[2] = g_mgColourControl_00326EB0[2].a + adjust;
    colourA[3] = 0.0f;
    colourA[0] = g_mgColourControl_00326EB0[0].a + adjust;
    colourB[0] = g_mgColourControl_00326EB0[0].b;
    colourB[1] = g_mgColourControl_00326EB0[1].b;
    colourB[2] = g_mgColourControl_00326EB0[2].b;
    colourB[3] = 0.0f;
    sgShader_Screen_SXColorControl_SetColourA(colourA);
    sgShader_Screen_SXColorControl_SetColourB(colourB);
    mgDevice* d = g_mgDevice_003282D8;
    d->SetZEnable(0);
    d->SetZWriteEnable(0);
    d->SetTextureFilter(0, 0);
    d->SetTextureAddress(0, 0, 0);
    d->SetBlendMode(0);
    d->vf35(0);
    d->SetVertexShader(g_mgShader_002E23C4, 0);
    d->SetVertexShader(g_sgShader_Screen_id, 0);
    d->SetVertexShader(g_mgShader_002E23C4, 0);
    sgDebugMessage_001604AE(0x6F, "Color Correction");
    mgRenderTarget* target = d->GetRenderTarget();
    target->Begin();
    f32 rect[4];
    target->vf01(rect);
    d->SetTexture(0, target->vf02());
    mgVec2 a = {0.0f, 0.0f};
    mgVec2 b = {1.0f, 1.0f};
    mgVec2 uv0 = {0.0f, 0.0f};
    mgVec2 uv1 = {rect[2], rect[3]};
    ((mgQuadDevice*)d)->DrawQuad_001606F6(&a, &b, g_mgWhite_002D6F40, uv0, uv1);
    target->End();
    d->SetTextureFilter(0, 1);
    d->SetVertexShader(g_sgShader_Screen_id, 0);
    d->vf35(1);
}

// ---- letterbox ----------------------------------------------------------------------------
PON_DATA(0x003126D4) f32 g_mgLetterboxBar;   // the height of each bar (fraction of the screen)

// The black bars over the top and bottom of the frame: none, 16:9 (0.75 of the
// height visible) or 2.35:1 (4/3 / 2.35 visible) by the viewport's flags. The
// end of RenderScene, which tail-jumps here (Ghidra merged the two functions;
// body in config/function_overrides.d/MG_Display.tsv).
// PON_TEST: conv=thiscall ret=void use=dev poke=0x002EEC5C:{0|0x40200000|0x40200000|0x40200000}
// PON_TEST: poke=0x402004C8:{0|1|0|1} poke=0x402004C4:{0|0|1|1}
// PON_TEST: deref=0x001606F6:0:8 deref=0x001606F6:1:8 deref=0x001606F6:2:16
PON_FUNC(0x00158315) void mgDisplayGame::DrawLetterbox() {
    f32 visible = 1.0f;
    mgViewport* vp = g_mgViewport_002EEC5C;
    if (vp != NULL) {
        if (vp->letterbox != 0)
            visible = 0.75f;
        else if (vp->cinemascope != 0)
            visible = 0.5673759f;   // (4 / 3) / 2.35
    }
    mgDevice* d = g_mgDevice_003282D8;
    g_mgLetterboxBar = (1.0f - visible) * 0.5f;
    d->SetZEnable(0);
    d->SetZWriteEnable(0);
    d->SetBlendMode(0);
    d->SetRenderState3C(0);
    d->SetStencilEnable(0);
    d->SetTexture(0, NULL);
    d->SetVertexShader(g_sgShader_Screen_id, 0);
    mgVec2 a = {0.0f, 0.0f};
    mgVec2 b = {1.0f, g_mgLetterboxBar};
    mgVec2 uv0 = {0.0f, 0.0f};
    mgVec2 uv1 = {1.0f, 1.0f};
    ((mgQuadDevice*)d)->DrawQuad_001606F6(&a, &b, g_mgClearColour_002D6F50, uv0, uv1);
    a.x = 0.0f;
    a.y = 1.0f - g_mgLetterboxBar;
    b.x = 1.0f;
    b.y = 1.0f;
    ((mgQuadDevice*)d)->DrawQuad_001606F6(&a, &b, g_mgClearColour_002D6F50, uv0, uv1);
}

// ---- film grain ---------------------------------------------------------------------------
extern u8 g_mgFilmGrain_0031268E;
PON_REF(0x0031268E, &g_mgFilmGrain_0031268E);
extern f32 g_mgGrainBright_002E1148;
PON_REF(0x002E1148, &g_mgGrainBright_002E1148);
extern f32 g_mgGrainDark_002E114C;
PON_REF(0x002E114C, &g_mgGrainDark_002E114C);
extern u32 g_mgShader_002E2340;
PON_REF(0x002E2340, &g_mgShader_002E2340);
// The function-local static random state (an SXRandom-style LCG, seeded once).
PON_DATA(0x003126DC) u32 g_mgGrainSeed;
PON_DATA(0x003126E0) u32 g_mgGrainSeedGuard;
PON_DATA(0x003126D8) u32 g_mgGrainTexture;

// Tiles the screen with grain textures (one of seven per tile, random), shaded
// between the dark and bright grain colours by the effect fade.
// PON_TEST: conv=thiscall ret=void use=dev poke=0x0031268E:{0|1|1|1} poke=0x003126E0:{0|1} poke=0x003126DC:{0x1477E9|0x12345678}
// PON_TEST: poke=0x4F02B0B8:0x40500000 poke=0x40500004:{64|128|0x80000040} use=rtf
// PON_TEST: out=0x0015F39B:0@8:{0x43800000|0x43200000|0x42800000|0}
// PON_TEST: out=0x0015F39B:0@12:{0x43400000|0x43000000|0x42800000|0x42800000} stub=0x0015E590:f{0|0.5|1}
// PON_TEST: poke=0x002E1148:0x3F800000 poke=0x002E114C:0x3E800000 deref=0x001606F6:0:8 deref=0x001606F6:1:8
// PON_TEST: deref=0x001606F6:2:16
PON_FUNC(0x00158462) void mgDisplayGame::ApplyFilmGrain() {
    if (!g_mgFilmGrain_0031268E) return;
    sgDebugMessage_001604AE(0x6E, "ApplyFilmGrain");
    if (!(g_mgGrainSeedGuard & 1)) {
        g_mgGrainSeedGuard |= 1;
        g_mgGrainSeed = 0x1477E9;
    }
    mgDevice* d = g_mgDevice_003282D8;
    f32 rect[4];
    d->GetRenderTarget()->vf01(rect);
    d->SetZEnable(0);
    d->SetZWriteEnable(0);
    d->SetBlendMode(4);
    d->SetTextureAddress(0, 2, 1);
    d->SetVertexShader(g_sgShader_Screen_id, 0);
    d->SetVertexShader(g_mgShader_002E2340, 0);
    d->SetVertexShader(g_sgShader_Screen_id, 0);
    d->SetTexture(1, NULL);
    d->SetTexture(2, NULL);
    d->SetTexture(3, NULL);
    f32 size = (f32)(x87)m_grain[0]->width;
    f32 inv = 1.0f / size;
    f32 rows = inv * rect[3];
    f32 cols = inv * rect[2];
    f32 stepY = 1.0f / rows;
    f32 stepX = 1.0f / cols;
    f32 fade = (f32)mgEffectFade_0015E590();
    f32 grey = (g_mgGrainBright_002E1148 - g_mgGrainDark_002E114C) * fade + g_mgGrainDark_002E114C;
    f32 colour[4];
    colour[0] = grey;
    colour[1] = grey;
    colour[2] = grey;
    colour[3] = 1.0f;
    int x = 0;
    if (!(cols > 0.0f)) return;
    f32 fx = 0.0f;
    do {
        if (rows > 0.0f) {
            f32 u0 = fx * stepX;
            f32 u1 = (f32)(x + 1) * stepX;
            f32 fy = 0.0f;
            int y = 0;
            do {
                g_mgGrainSeed = g_mgGrainSeed * 0x19660D + 0x3C6EF35F;
                u32 index = (u16)(g_mgGrainSeed >> 16) % 7;
                g_mgGrainTexture = index;
                d->SetTexture(0, m_grain[index]);
                mgVec2 uv1 = {1.0f, 1.0f};
                mgVec2 uv0 = {0.0f, 0.0f};
                mgVec2 b;
                b.x = u1;
                y++;
                b.y = (f32)y * stepY;
                mgVec2 a;
                a.x = u0;
                a.y = fy * stepY;
                ((mgQuadDevice*)d)->DrawQuad_001606F6(&a, &b, colour, uv0, uv1);
                fy = (f32)y;
            } while (rows > fy);
        }
        x++;
        fx = (f32)x;
    } while (cols > fx);
}

// ---- the loading screen ------------------------------------------------------------------
inline void* operator new(unsigned int, void* where) throw() {
    return where;
}
extern u8 g_mgLoadingDrip_002E116C;          // 1: the drip text runs behind the loading screen
PON_REF(0x002E116C, &g_mgLoadingDrip_002E116C);
extern f32 g_mgLoadingGrey_002E1168;         // 0.585
PON_REF(0x002E1168, &g_mgLoadingGrey_002E1168);
extern f32 g_mgLoadingTileW_002E1164;        // 0.6
PON_REF(0x002E1164, &g_mgLoadingTileW_002E1164);
extern f32 g_mgLoadingTileH_002E1160;        // 0.65
PON_REF(0x002E1160, &g_mgLoadingTileH_002E1160);
extern f32 g_mgLoadingBlur_002E115C;         // 0.1
PON_REF(0x002E115C, &g_mgLoadingBlur_002E115C);
extern f32 g_mgLoadingBar_002E1158;          // 0.1: the black bars' height
PON_REF(0x002E1158, &g_mgLoadingBar_002E1158);
extern f32 g_mgLoadingFadeDir_002E1154;      // 1 or -1
PON_REF(0x002E1154, &g_mgLoadingFadeDir_002E1154);
extern f32 g_mgLoadingFadeStep_002E1150;     // 0.05 per frame
PON_REF(0x002E1150, &g_mgLoadingFadeStep_002E1150);
PON_REF(0x0015CDB8, &mgDripText::Reset);
void sgSurface_BlurGaussian_0016A2E6(mgRenderTarget* dst, mgRenderTarget* src, const f32* scale, int passes,
                                     int a5, f32 a6);   // (PON_REF below)
// Function-local statics: a matrix (identity, reset with the drip text, otherwise
// unused) and the loading text's colour (white; its alpha pulses).
PON_DATA(0x003126F8) Mat4 g_mgLoadingMatrix;
PON_DATA(0x003126E4) f32 g_mgLoadingColour[4];
PON_DATA(0x00312738) u32 g_mgLoadingStatics;  // guard bits 1 (matrix) and 2 (colour)
struct mgColour4 {
    f32 c[4];
};

// The loading screen: the drip text (reset after RestartLoadingScreen) drawn in
// grey tiles from the code buffer, blurred through the 32-bit half buffer and
// added back twice, black bars at the top and bottom, and the loading text whose
// alpha runs between 0.3 and 1. Uses the display at 0x003126A8 for the buffers.
// PON_TEST: conv=thiscall ret=void use=dev use=surf seeds=96 poke=0x003126A8:0x4F000100 poke=0x4F02B060:0x40300000
// PON_TEST: poke=0x4F02B05C:0x40300000 poke=0x4F02B09C:0x40300000 poke=0x003126A0:0x40700000 poke=0x40700000:0x002AD26C
// PON_TEST: poke=0x002E116C:{0|1|1} poke=0x002E10B4:{0|1} poke=0x00312738:{0|1|2|3}
// PON_TEST: poke=0x4F02B15C:{0|0x40800000|0x40800000|0x40800000|0x40800000}
// PON_TEST: poke=0x003126F0:{0x3F800000|0x3E800000|0x3F000000|0x3F99999A|0x3E99999A|0x3EA8F5C3}
// PON_TEST: poke=0x002E1154:{0x3F800000|0xBF800000} execute=0x001101ED,0x0011012B
// PON_TEST: deref=0x001606F6:0:8 deref=0x001606F6:1:8 deref=0x001606F6:2:16 deref=0x0016A2E6:2:8
PON_FUNC(0x001587CA) void mgDisplayGame::RenderLoadingScreen() {
    if (!(g_mgLoadingStatics & 1)) {
        g_mgLoadingStatics |= 1;
        new (&g_mgLoadingMatrix) Mat4(g_mat4Identity);
    }
    if (g_mgLoadingDrip_002E116C) {
        if (g_mg_002E10B4) {
            g_mgDripText_003126A0->Reset();
            g_mgLoadingMatrix = g_mat4Identity;
            g_mg_002E10B4 = 0;
        }
        g_mgDripText_003126A0->Update();
        ClearBuffer2AF9C();
    }
    mgDevice* d = g_mgDevice_003282D8;
    d->SetZEnable(0);
    d->SetZWriteEnable(0);
    d->SetRenderState3C(0);
    d->SetBlendMode(0);
    d->SetVertexShader(g_sgShader_Screen_id, 0);
    for (int i = 0; i < 4; i++) d->SetTextureStageFloat(i, -12.0f);
    mgDisplayGame* display = g_mgDisplay_003126A8;
    f32 colour[4];
    colour[0] = g_mgLoadingGrey_002E1168;
    colour[1] = g_mgLoadingGrey_002E1168;
    colour[2] = g_mgLoadingGrey_002E1168;
    colour[3] = 1.0f;
    d->SetTexture(0, m_2AF9C->vf02());
    d->SetBlendMode(0);
    d->SetVertexShader(g_sgShader_Screen_id, 0);
    for (f32 x = 0.0f; x <= 1.0f; x += g_mgLoadingTileW_002E1164) {
        for (f32 y = 0.0f; y <= 1.0f; y += g_mgLoadingTileH_002E1160) {
            mgVec2 uv1 = {1.0f, 1.0f};
            mgVec2 uv0 = {0.0f, 0.0f};
            mgVec2 b = {g_mgLoadingTileW_002E1164 + x, g_mgLoadingTileH_002E1160 + y};
            mgVec2 a = {x, y};
            ((mgQuadDevice*)d)->DrawQuad_001606F6(&a, &b, colour, uv0, uv1);
        }
    }
    d->SetZEnable(0);
    d->SetZWriteEnable(0);
    mgRenderTarget* target = d->GetRenderTarget();
    mgRenderTarget* copy = display->m_2AF60;
    mgRenderTarget* half = display->m_blurHalf;
    d->SetBlendMode(0);
    sgSurface_Copy_00169C6F(copy, target, g_mgWhite_002D6F40);
    f32 scale[2];
    scale[0] = g_mgLoadingBlur_002E115C * 0.3f;
    scale[1] = g_mgLoadingBlur_002E115C;
    sgSurface_BlurGaussian_0016A2E6(half, copy, scale, 0xC, 2, 1.0f);
    f32 rect[4];
    target->vf01(rect);
    f32 rect2[4];
    half->vf01(rect2);
    d->SetBlendMode(2);
    sgSurface_Copy_00169C6F(target, half, g_mgWhite_002D6F40);
    sgSurface_Copy_00169C6F(target, half, g_mgWhite_002D6F40);
    for (int i = 0; i < 4; i++) d->SetTextureStageFloat(i, 0.0f);
    d->SetTexture(0, NULL);
    d->SetBlendMode(0);
    {
        mgVec2 uv1 = {1.0f, 1.0f};
        mgVec2 uv0 = {0.0f, 0.0f};
        mgVec2 b = {1.0f, g_mgLoadingBar_002E1158};
        mgVec2 a = {0.0f, 0.0f};
        ((mgQuadDevice*)d)->DrawQuad_001606F6(&a, &b, g_mgClearColour_002D6F50, uv0, uv1);
    }
    {
        mgVec2 uv1 = {1.0f, 1.0f};
        mgVec2 uv0 = {0.0f, 0.0f};
        mgVec2 b = {1.0f, 1.0f};
        mgVec2 a = {0.0f, 1.0f - g_mgLoadingBar_002E1158};
        ((mgQuadDevice*)d)->DrawQuad_001606F6(&a, &b, g_mgClearColour_002D6F50, uv0, uv1);
    }
    if (m_loadingText == NULL) return;
    d->SetVertexShader(g_sgShader_Screen_id, 0);
    d->SetBlendMode(1);
    d->SetCullMode(0);
    d->SetRenderState3C(0);
    d->SetTexture(0, m_loadingText);
    d->SetZEnable(0);
    d->SetZWriteEnable(0);
    mgVec2 pos = {0.7f, 0.7f};
    if (!(g_mgLoadingStatics & 2)) {
        g_mgLoadingStatics |= 2;
        *(mgColour4*)g_mgLoadingColour = *(const mgColour4*)g_mgWhite_002D6F40;
    }
    f32 alpha = g_mgLoadingColour[3];
    if (alpha >= 1.0f)
        g_mgLoadingFadeDir_002E1154 = -1.0f;
    else if (0.3f >= alpha)
        g_mgLoadingFadeDir_002E1154 = 1.0f;
    g_mgLoadingColour[3] = g_mgLoadingFadeStep_002E1150 * g_mgLoadingFadeDir_002E1154 + alpha;
    mgVec2 uv1 = {1.0f, 0.0f};
    mgVec2 uv0 = {0.0f, 1.0f};
    mgVec2 end = {pos.x + 0.2f, pos.y + 0.2f};
    ((mgQuadDevice*)d)->DrawQuad_001606F6(&pos, &end, g_mgLoadingColour, uv0, uv1);
}

// ---- textures ------------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr poke=0x4F02B0B0:{0|0x40300000} use=rtf
PON_FUNC(0x00158CC1) void* mgDisplayGame::Get2AFB0Surface() {
    if (m_2AFB0 == NULL) return NULL;
    return m_2AFB0->vf02();
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F02B0B4:{0|0x40300000} use=rtf
PON_FUNC(0x00158CD8) void* mgDisplayGame::Get2AFB4Surface() {
    if (m_2AFB4 == NULL) return NULL;
    return m_2AFB4->vf02();
}

// A texture as created by SG_Texture.cpp: slot 3 locks a level (its bits), 4 unlocks.
class mgTexture {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void* Lock(int level);              // 0x0C
    virtual void Unlock(int level);             // 0x10
};
mgTexture* mgTexture_Create_0017000B(u32 width, u32 height, u32 levels, u32 format, u32 extra);
PON_REF(0x0017000B, &mgTexture_Create_0017000B);
extern "C" long __stdcall XGCompressRect(void* pDestBuf, u32 DestFormat, u32 dwDestPitch, u32 dwWidth,
                                         u32 dwHeight, const void* pSrcData, u32 SrcFormat, u32 dwSrcPitch,
                                         float fAlphaRef, u32 dwFlags);
PON_REF(0x0022E7C4, &XGCompressRect);
extern const int g_sfOpenModeRead_002A0B30;
PON_REF(0x002A0B30, &g_sfOpenModeRead_002A0B30);
extern "C" int sprintf(char* buffer, const char* format, ...);   // 0x001FA2C8
extern s32 g_mgLanguage_002EF59C;
PON_REF(0x002EF59C, &g_mgLanguage_002EF59C);
void SetXboxLanguage();                                         // 0x00156CF7 (XBMemory.cpp)
PON_REF(0x00156CF7, &SetXboxLanguage);
PON_DATA(0x00312698) mgTexture* g_mgDirtyDiscErrorTexture;
PON_DATA(0x0031269C) mgTexture* g_mgDirtyDiscRecoveredTexture;

// Loads a 32-bit TGA (18-byte header: width +0xC, height +0xE; no checks) into
// a new texture (format 8), converting with XGCompressRect.
// PON_TEST: conv=cdecl args=str:D:\\common\\Louie\\x.tga ret=ptr stub=0x0017000B:0x4A000000
// PON_TEST: poke=0x4A000000:0x4A100000 poke=0x4A10000C:0x0015F39B poke=0x4A100010:0x0015F39B
// PON_TEST: out=0x00154E08:0@12:{0x01000200|0x00800040|0x00010001} stub=0x00046D5B:0x4C000000
// PON_TEST: deref=0x00154D61:ecx:8
PON_FUNC(0x00158CEF) mgTexture* mgLoadTexture(const char* name) {
    sfFile_SXSystem file;
    file.Open(name, g_sfOpenModeRead_002A0B30);
    u8 header[0x12];
    memset(header, 0, sizeof(header));
    file.Read(header, sizeof(header));
    u32 height = *(u16*)(header + 0xE);
    u32 width = *(u16*)(header + 0xC);
    mgTexture* texture = mgTexture_Create_0017000B(width, height, 1, 8, 0);
    u32 size = height * width * 4;
    void* pixels = operator new(size + 0x10, MG_DISPLAY_FILE, 0x1174);
    file.Read(pixels, size);
    XGCompressRect(texture->Lock(0), 0xF, 0, width, height, pixels, 0x12, width * 4, 0.0f, 0);
    texture->Unlock(0);
    operator delete(pixels);
    return texture;
}

static inline const char* mgLanguageName(const char* english, const char* french, const char* spanish,
                                         const char* german, const char* italian) {
    switch (g_mgLanguage_002EF59C) {
    case 1: return french;
    case 3: return spanish;
    case 4: return german;
    case 5: return italian;
    default: return english;
    }
}

// PON_TEST: conv=thiscall ret=void poke=0x4F02B15C:{0|0|7} poke=0x002EF59C:{0|1|2|3|4|5|6}
PON_FUNC(0x00158DD3) void mgDisplayGame::LoadLoadingText() {
    char path[0x400];
    if (m_loadingText != NULL) {
        RimTrace("mgDisplayGame::LoadLoadingText() - Loading texture already loaded\n");
        return;
    }
    sprintf(path, "D:\\common\\Louie\\%s",
            mgLanguageName("xbox_loading_english.tga", "xbox_loading_french.tga", "xbox_loading_spanish.tga",
                           "xbox_loading_german.tga", "xbox_loading_italian.tga"));
    m_loadingText = mgLoadTexture(path);
}

// PON_TEST: conv=cdecl ret=void poke=0x00312698:{0|0|7} poke=0x002EF59C:{0|1|2|3|4|5|6}
PON_FUNC(0x00158E57) void mgLoadDirtyDiscErrorTexture() {
    char path[0x400];
    if (g_mgDirtyDiscErrorTexture != NULL) {
        RimTrace("mgDisplayGame::LoadDirtyDiscErrorTexture() - Loading texture already loaded\n");
        return;
    }
    SetXboxLanguage();
    sprintf(path, "D:\\common\\Louie\\%s",
            mgLanguageName("baddisk_English.tga", "baddisk_French.tga", "baddisk_Spanish.tga", "baddisk_German.tga",
                           "baddisk_Italian.tga"));
    g_mgDirtyDiscErrorTexture = mgLoadTexture(path);
}

// PON_TEST: conv=cdecl ret=void poke=0x0031269C:{0|0|7} poke=0x002EF59C:{0|1|2|3|4|5|6}
PON_FUNC(0x00158EDB) void mgLoadDirtyDiscRecoveredTexture() {
    char path[0x400];
    if (g_mgDirtyDiscRecoveredTexture != NULL) {
        RimTrace("mgDisplayGame::LoadDirtyDiscRecoveredTexture() - Loading texture already loaded\n");
        return;
    }
    SetXboxLanguage();
    sprintf(path, "D:\\common\\Louie\\%s",
            mgLanguageName("baddisk_English_prompt.tga", "baddisk_French_prompt.tga", "baddisk_Spanish_prompt.tga",
                           "baddisk_German_prompt.tga", "baddisk_Italian_prompt.tga"));
    g_mgDirtyDiscRecoveredTexture = mgLoadTexture(path);
}

// Both render lists' destructors (identical code folded): only the base destructor.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00158F5F) sgRenderList_Character::~sgRenderList_Character() {}

// The gamma ramp from the brightness option: i * brightness, clamped to 0..255,
// for all three channels.
extern "C" void __stdcall D3DDevice_SetGammaRamp(u32 flags, const void* ramp);
PON_REF(0x0021C090, &D3DDevice_SetGammaRamp);
// PON_TEST: conv=cdecl ret=void poke=0x002EF5CC:{0x3F800000|0x3FC00000|0x3F000000|0xBF800000|0x7FC00000}
// PON_TEST: deref=0x0021C090:1:768
PON_FUNC(0x00158F80) void mgSetGammaRamp() {
    u8 ramp[3][0x100];
    f32 brightness = g_mgBrightness_002EF5CC;
    for (int i = 0; i < 0x100; i++) {
        int v = (int)((f32)i * brightness);
        ramp[0][i] = (u8)(v < 0 ? 0 : (v > 0xFF ? 0xFF : v));
        ramp[1][i] = (u8)(v < 0 ? 0 : (v > 0xFF ? 0xFF : v));
        ramp[2][i] = (u8)(v < 0 ? 0 : (v > 0xFF ? 0xFF : v));
    }
    D3DDevice_SetGammaRamp(2, ramp);
}

// ---- buffers, destruction, the frame ---------------------------------------------------------
void sgGpu_SetLabel_00160231(const char* name, int line);   // SG_GraphicsDevice.cpp (records the next allocation)
PON_REF(0x00160231, &sgGpu_SetLabel_00160231);
void sgGpu_SetCategory_0016025C(int category);
PON_REF(0x0016025C, &sgGpu_SetCategory_0016025C);
s32 SX3Heap_AlignUp(s32 value, s32 align);                  // 0x00047495
PON_REF(0x00047495, &SX3Heap_AlignUp);
// A depth surface wrapper (0x10 bytes; SG surface file, constructor 0x0016A635).
class mgSurfaceWrapper {
public:
    mgSurfaceWrapper(void* surface, int flag);
    u8 m_00[0x10];
};

// The effect buffers, sized from the render target: the 32-bit half blur buffer
// (512x256, its name prints 256x256), its quarter depth buffer, the full-screen
// effect buffer (its name prints the width twice), and the half and quarter
// blur buffers placed in the depth buffer's memory.
// PON_TEST: conv=thiscall ret=void use=dev use=surf stub=0x00157CF1:{640|480|0x1000|0x40000}
// PON_TEST: stub=0x00046D5B:{0|0x4C000000} poke=0x4F02B08C:{0|1}
PON_FUNC(0x00159006) void mgDisplayGame::CreateBuffers() {
    char name[0x200];
    mgDevice* d = g_mgDevice_003282D8;
    mgRenderTarget* target = d->GetRenderTarget();
    u32 width = target->GetWidth();
    u32 height = target->GetHeight();
    int w = 1;
    do w <<= 1; while (w < 0x140);
    int halfW = w / 2;
    int fullW = halfW * 2;
    int h = 1;
    do h <<= 1; while (h < 0xE0);
    int quarterW = halfW / 2;
    int quarterH = h / 2;
    sprintf(name, "GPU: BlurBufferHalf 32bit (%dx%d)", halfW, h);
    sgGpu_SetLabel_00160231(name, 0x290);
    sgGpu_SetCategory_0016025C(5);
    m_2AF60 = d->CreateSurface(fullW, h, 0, 4, 1, 0);
    void* depth = d->GetRenderTarget()->GetDepthSurface();
    m_2AF6C = new (MG_DISPLAY_FILE, 0x2A5) mgSurfaceWrapper(depth, 0);
    sprintf(name, "GPU: DepthBufferQuarter (%dx%d)", fullW, halfW);
    sgGpu_SetLabel_00160231(name, 0x2A8);
    sgGpu_SetCategory_0016025C(6);
    mgRenderTarget* depthQuarter = d->CreateSurface(fullW, h, 5, 0, 1, 0);
    m_2AF70 = (mgRenderTarget*)new (MG_DISPLAY_FILE, 0x2B3) mgSurfaceWrapper(depthQuarter, 0);
    m_2AF60->SetDepthSurface(depthQuarter);
    sprintf(name, "GPU: FullScreenEffectBuffer (%dx%d)", width, width);
    sgGpu_SetLabel_00160231(name, 0x2B7);
    sgGpu_SetCategory_0016025C(4);
    m_effectBuffer = d->CreateSurface(width, height, 0, 2, 1, 0);
    m_effectBuffer->SetDepthSurface(target->GetDepthSurface());
    EnableFullScreenEffectBuffer();
    u32 base = depthQuarter->vf05();
    sprintf(name, "GPU: BlurBufferHalf (%dx%d)", halfW, h);
    sgGpu_SetLabel_00160231(name, 0x2D6);
    m_blurHalf = d->CreateSurface(halfW, h, 0, 5, 1, base);
    u32 size = SX3Heap_AlignUp(m_blurHalf->vf04(), 0x80);
    sprintf(name, "GPU: BlurBufferQuarter (%dx%d)", quarterW, quarterH);
    sgGpu_SetLabel_00160231(name, 0x2E6);
    m_2AF68 = NULL;
    m_blurQuarter = d->CreateSurface(quarterW, quarterH, 4, 5, 1, size + base);
}

void mgSafeDelete_00114D44(void* pointerRef);   // suSafeDelete: deletes through the virtual destructor, clears
PON_REF(0x00114D44, &mgSafeDelete_00114D44);
extern mgSharedObject* g_mgShared_003126A4;
PON_REF(0x003126A4, &g_mgShared_003126A4);

// PON_TEST: conv=thiscall ret=void poke=0x003126A4:{0|0x40300000} poke=0x40300000:0x002AC950
// PON_TEST: poke=0x4F02B0A4:{0|7} poke=0x4F02B064:{0|7}
PON_FUNC(0x001592D2) mgDisplayGame::~mgDisplayGame() {
    mgSafeDelete_00114D44(&m_normalCube);
    mgSafeDelete_00114D44(&m_dofTable);
    for (int i = 0; i < 8; i++) mgSafeDelete_00114D44(&m_grain[i]);
    if (m_reflection) mgSafeDelete_00114D44(&m_reflection);
    mgSafeDelete_00114D44(&m_blurHalf);
    mgSafeDelete_00114D44(&m_2AF60);
    if (m_blurQuarter) mgSafeDelete_00114D44(&m_blurQuarter);
    mgSafeDelete_00114D44(&m_2AF68);
    mgSafeDelete_00114D44(&m_shadowBuffer);
    mgSafeDelete_00114D44(&m_tempShadowBuffer);
    mgSafeDelete_00114D44(&m_2AF9C);
    mgSafeDelete_00114D44(&m_motionBlur);
    mgSafeDelete_00114D44(&m_effectBuffer);
    if (g_mgShared_003126A4) g_mgShared_003126A4->Release();
    g_mgShared_003126A4 = NULL;
    g_mgDisplay_003126A8 = NULL;
}

// The camera's update with the frame time, effects, the viewport's post effects.
struct mgCameraBlend {
    void Update_0015F0EF(f32 dt);               // (SG_Display.cpp)
};
PON_REF(0x0015F0EF, &mgCameraBlend::Update_0015F0EF);
void mgEffects_Update_001661D3();
PON_REF(0x001661D3, &mgEffects_Update_001661D3);
class mgPostFX {
public:
    void Update();                              // 0x000AB5CC (SX3PostFX::Update)
};
PON_REF(0x000AB5CC, &mgPostFX::Update);
struct mgViewportFX {
    u8 m_000[0x4BC];
    mgPostFX* postFX;                           // 0x4BC
};
extern f32 g_mgFrameTime_002EF270;
PON_REF(0x002EF270, &g_mgFrameTime_002EF270);
extern f32 g_mg_0031267C;
PON_REF(0x0031267C, &g_mg_0031267C);
extern u8 g_mg_0031273C;
PON_REF(0x0031273C, &g_mg_0031273C);
void mgDebugHook_00023ECD(int a);
PON_REF(0x00023ECD, &mgDebugHook_00023ECD);

// PON_TEST: conv=thiscall ret=void poke=0x4F02B054:0x40300000 poke=0x002EEC5C:0x40200000
// PON_TEST: poke=0x402004BC:{0|0x40400000} poke=0x0031273C:{0|1}
PON_FUNC(0x001593E3) void mgDisplayGame::UpdateEffects() {
    ((mgCameraBlend*)((u8*)m_camera + 0x14))->Update_0015F0EF(g_mgFrameTime_002EF270);
    mgEffects_Update_001661D3();
    g_mg_0031267C = 0.0f;
    mgPostFX* fx = ((mgViewportFX*)g_mgViewport_002EEC5C)->postFX;
    if (fx) fx->Update();
    if (g_mg_0031273C) {
        mgDebugHook_00023ECD(1);
        g_mg_0031273C = 0;
    }
}

// The resource manager's lock (SG_SX3ResourceManager).
class mgResourceManager {
public:
    u8 Lock_0016AACE(int a);
    void Unlock_0016AB06(int a);
};
PON_REF(0x0016AACE, &mgResourceManager::Lock_0016AACE);
PON_REF(0x0016AB06, &mgResourceManager::Unlock_0016AB06);
extern mgResourceManager* g_mgResources_0030FDE8;
PON_REF(0x0030FDE8, &g_mgResources_0030FDE8);
extern u8* g_mgGamePointers_002EEC54;
PON_REF(0x002EEC54, &g_mgGamePointers_002EEC54);
extern u8 g_mg_00312684;
PON_REF(0x00312684, &g_mg_00312684);
extern u8 g_mg_00312685;
PON_REF(0x00312685, &g_mg_00312685);
void mgFn_0016F7ED();
PON_REF(0x0016F7ED, &mgFn_0016F7ED);
void sgMaterial_ResetSkinnedObjects();      // 0x001797A2 (SG_Material.cpp)
PON_REF(0x001797A2, &sgMaterial_ResetSkinnedObjects);

// The frame: under the resource lock the effects update and the scene renders
// (unless gamepointers +1 bit 0x20), then the gamma ramp, the base slot 3,
// skinned objects and the frame rate.
// PON_TEST: conv=thiscall ret=void use=dev poke=0x4F000100:0x002ACDBC stub=0x0016AACE:{0|1|1}
// PON_TEST: poke=0x002EEC54:{0|0x40500000|0x40500000} poke=0x40500000:{0|0x2000} poke=0x00312684:{0|1}
// PON_TEST: poke=0x4F02B054:0x40300000 poke=0x002EEC5C:0x40200000 poke=0x402004BC:0
PON_FUNC(0x00159438) void mgDisplayGame::vf03() {
    mgResourceManager* resources = g_mgResources_0030FDE8;
    u8 locked = resources->Lock_0016AACE(1);
    if (locked) {
        mgDevice* d = g_mgDevice_003282D8;
        UpdateEffects();
        if (g_mgGamePointers_002EEC54 != NULL && !(g_mgGamePointers_002EEC54[1] & 0x20)) {
            d->BeginScene();
            RenderScene();
            d->EndScene();
        }
    }
    if (g_mg_00312684) {
        g_mg_00312684 = 0;
        g_mg_00312685 = 0;
    }
    mgFn_0016F7ED();
    mgSetGammaRamp();
    sgDisplay::vf03();
    sgMaterial_ResetSkinnedObjects();
    mgUpdateFrameRate();
    if (locked) resources->Unlock_0016AB06(1);
}

// ---- depth of field --------------------------------------------------------------------------
// The DOF lookup texture: slot 2 locks a level (its bytes), +8 its width.
struct mgDofTexture {
    virtual void vf00();
    virtual void vf01();
    virtual u8* Lock(int level);                // 0x08
    s32 m_04;
    s32 width;                                  // 0x08
};
class mgDepthDevice {                           // sgGraphicsDevice's depth range (non-virtual)
public:
    void GetDepthRange_001603A7(f32* nearZ, f32* farZ);
    void SetDepthRangeParams_001602F5(int index, f32 allocation, f32 nearZ, f32 farZ);
};
PON_REF(0x001602F5, &mgDepthDevice::SetDepthRangeParams_001602F5);
PON_REF(0x001603A7, &mgDepthDevice::GetDepthRange_001603A7);
struct mgMat4 {
    void TransformPoint_00038AF6(Vec3* out, const Vec3* in);
};
PON_REF(0x00038AF6, &mgMat4::TransformPoint_00038AF6);
x87 __thiscall Vec3_Length_00019E36(const Vec3* v);
PON_REF(0x00019E36, &Vec3_Length_00019E36);
x87 SXPow(f32 x, f32 y);                        // 0x0011000B (ShinyMath.cpp)
PON_REF(0x0011000B, &SXPow);
struct mgViewportCamera {
    u8 m_000[0x238];
    mgMat4 view;                                // 0x238: world -> camera
};
extern Vec3 g_mgFocusPoint_00327120;
PON_REF(0x00327120, &g_mgFocusPoint_00327120);
extern f32 g_mgFocusRange_00327110;
PON_REF(0x00327110, &g_mgFocusRange_00327110);
extern f32 g_mgFocusRangeScale_002E11AC;      // 8
PON_REF(0x002E11AC, &g_mgFocusRangeScale_002E11AC);
extern f32 g_mgFocusOffset_002E11A8;          // -100
PON_REF(0x002E11A8, &g_mgFocusOffset_002E11A8);
extern f32 g_mgDofPower_002E11A4;             // 4
PON_REF(0x002E11A4, &g_mgDofPower_002E11A4);

// One blur byte per depth step: 0 at the focus distance (the focus point's
// distance from the camera, clamped into the device's depth range, plus an
// offset), rising linearly to 1 at focus -/+ range, shaped by (1 - w)^power.
// PON_TEST: conv=thiscall ret=void poke=0x003282D8:0x40000000 poke=0x4F02B090:0x40500000
// PON_TEST: poke=0x40500000:0x40510000 poke=0x40510008:0x0015F39B stub=0x0015F39B:0x40600000
// PON_TEST: poke=0x40500008:{0|1|16|64} out=0x001603A7:0:{0x3F800000|0x41200000|0} out=0x001603A7:1:{0x461C4000|0x49742400|0x41200000|0x4A742400}
// PON_TEST: poke=0x00327110:{0x42C80000|0|0x43480000|0x7FC00000} poke=0x002EEC5C:0x40200000 stub=0x00019E36:f{0|50|500|5000|nan|2000|1000}
// PON_TEST: stub=0x0011000B:f{0|0.25|1|2|-1|nan} seeds=128
PON_FUNC(0x001594D0) void mgDisplayGame::BuildDepthOfFieldTable() {
    f32 nearZ, farZ;
    ((mgDepthDevice*)g_mgDevice_003282D8)->GetDepthRange_001603A7(&nearZ, &farZ);
    f32 range = farZ - nearZ;
    f32 lo = range * 0x1.fe0002p-17f + nearZ;
    f32 hi = range * 0x1.fffe02p-9f + nearZ;
    u8* table = m_dofTable->Lock(0);
    int count = m_dofTable->width;
    Vec3 point = g_mgFocusPoint_00327120;
    f32 focusRange = g_mgFocusRange_00327110 * g_mgFocusRangeScale_002E11AC;
    Vec3 camera;
    ((mgViewportCamera*)g_mgViewport_002EEC5C)->view.TransformPoint_00038AF6(&camera, &point);
    f32 d = (f32)Vec3_Length_00019E36(&camera);
    if (lo > d) d = lo;
    if (d > hi) d = hi;
    f32 focus = d + g_mgFocusOffset_002E11A8;
    f32 nearF = focus - focusRange;
    if (!(nearF > lo)) nearF = lo;
    f32 farF = focus + focusRange;
    if (!(hi > farF)) farF = hi;
    f32 a = focus - nearF;
    if (!(a > 0.1f)) a = 0.1f;
    f32 invNear = 1.0f / a;
    f32 b = farF - focus;
    if (!(b > 0.1f)) b = 0.1f;
    f32 invFar = 1.0f / b;
    if (count <= 0) return;
    f32 fcount = (f32)count;
    for (int i = 0; i < count; i++) {
        f32 z = ((f32)i * 255.0f / fcount + 1.0f) * 256.0f * 0x1.000002p-24f * range + nearZ;
        f32 w;
        if (focus > z)
            w = (z - nearF) * invNear;
        else
            w = (farF - z) * invFar;
        f32 c;
        if (0.0f > w) {
            c = 0.0f;
        } else {
            c = w;
            if (w > 1.0f) c = 1.0f;
        }
        x87 p = SXPow(1.0f - c, g_mgDofPower_002E11A4);
        f32 v;
        if ((x87)0.0f > p) {
            v = 0.0f;
        } else {
            v = (f32)p;
            if (v > 1.0f) v = 1.0f;
        }
        table[i] = (u8)(s32)((x87)v * 255.0f);
    }
}

// ---- code vision -----------------------------------------------------------------------------
class mgPixelShaderOverride {             // sgPixelShaderOverride (SG_Shader.cpp; RAII)
public:
    mgPixelShaderOverride(u32 id);        // 0x00171A57
    ~mgPixelShaderOverride();             // 0x001719AE
    void* m_vptr;
};
u8 sgCodeVisionOn_0015D6C4();             // (the bullet-trail file)
PON_REF(0x0015D6C4, &sgCodeVisionOn_0015D6C4);
u8 sgDepthOnlyPass_0015EB76();
PON_REF(0x0015EB76, &sgDepthOnlyPass_0015EB76);
x87 sgCodeVisionTime_0015E5DD();          // unrounded ST0 (config/callee_types.d)
PON_REF(0x0015E5DD, &sgCodeVisionTime_0015E5DD);
x87 sgCodeVisionTime2_0015E5FF();
PON_REF(0x0015E5FF, &sgCodeVisionTime2_0015E5FF);
extern "C" void __stdcall D3DDevice_SetPixelShaderConstant(int reg, const void* data, u32 count);
PON_REF(0x0021D570, &D3DDevice_SetPixelShaderConstant);
extern f32 g_sgLuminanceWeights[3];       // 0x002E2430 (SG_Shader_Screen.cpp)
PON_REF(0x002E2430, &g_sgLuminanceWeights);
extern u8 g_mgCodeZEnable_00312748;
PON_REF(0x00312748, &g_mgCodeZEnable_00312748);
extern u8 g_mgCode_002E11C0;
PON_REF(0x002E11C0, &g_mgCode_002E11C0);
extern f32 g_mgCode_002E11BC;
PON_REF(0x002E11BC, &g_mgCode_002E11BC);
extern s32 g_mgCode_002E11B8;
PON_REF(0x002E11B8, &g_mgCode_002E11B8);
extern f32 g_mgCodeStage_002E2854;
PON_REF(0x002E2854, &g_mgCodeStage_002E2854);
extern u32 g_mgCodeShader_002E1E2C;
PON_REF(0x002E1E2C, &g_mgCodeShader_002E1E2C);
extern s32 g_mgCodeBlend_002E11B4;
PON_REF(0x002E11B4, &g_mgCodeBlend_002E11B4);
extern f32 g_mgCodeBias_00312744;
PON_REF(0x00312744, &g_mgCodeBias_00312744);
extern u32 g_mgCodePixelShader_002E1E58;
PON_REF(0x002E1E58, &g_mgCodePixelShader_002E1E58);
extern f32 g_mgCodeColour_00326798[3];
PON_REF(0x00326798, &g_mgCodeColour_00326798);
extern f32 g_mgCodeGrey_002E11B0;
PON_REF(0x002E11B0, &g_mgCodeGrey_002E11B0);
extern f32 g_mgCode_00312740;
PON_REF(0x00312740, &g_mgCode_00312740);
extern const f32 g_mgClearWhite_002D6F60[4];
PON_REF(0x002D6F60, &g_mgClearWhite_002D6F60);
extern u32 g_mgClearFlags_002AD460;
PON_REF(0x002AD460, &g_mgClearFlags_002AD460);
extern u32 g_mgFlockShader_002E2650;
PON_REF(0x002E2650, &g_mgFlockShader_002E2650);
extern u8 g_mgFlock_002E2944;
PON_REF(0x002E2944, &g_mgFlock_002E2944);

// Code vision: the background (lists 7/8) into the effect buffer, the code
// pixel shader over the frame, then the characters (12 depth only, 9, the flock
// 6); always the normal list 0xA last.
// PON_TEST: conv=thiscall ret=void use=dev use=surf poke=0x4F02B0A0:0x40300000 stub=0x0015D6C4:{0|1|1|1}
// PON_TEST: stub=0x0015EB76:{0|1} stub=0x0015E5DD:f{0.5|2} stub=0x0015E5FF:f{0.25|3}
// PON_TEST: poke=0x00312748:{0|1|0x100} deref=0x0021D570:1:16 deref=0x00161BB8:0:16
PON_FUNC(0x00159734) void mgDisplayGame::RenderCodeVision() {
    mgDevice* d = g_mgDevice_003282D8;
    if (sgCodeVisionOn_0015D6C4()) {
        sgDebugMessage_001604AE(0x195, "RenderCodeTexture()");
        ClearBuffer2AF9C();
        sgDebugMessage_001604AE(5, "Codevision Background");
        mgRenderTarget* buffer = m_effectBuffer;
        buffer->Begin();
        d->Clear(g_mgClearColour_002D6F50, 1.0f, 1);
        SetViewport(0);
        d->SetRenderState39(2);
        d->SetZEnable(g_mgCodeZEnable_00312748);
        d->SetZWriteEnable(0);
        d->SetRenderState3C(g_mgCode_002E11C0);
        d->SetRenderState3D(g_mgCode_002E11BC);
        d->SetRenderState3A(g_mgCode_002E11B8);
        if (sgCodeVisionOn_0015D6C4()) {
            d->SetTexture(0, g_mgBuffer2AF9CSurface);
            d->SetTextureStageFloat(0, g_mgCodeStage_002E2854);
            d->SetTextureAddress(0, 2, 2);
            d->SetVertexShader(g_mgCodeShader_002E1E2C, 0);
            d->SetBlendMode(g_mgCodeBlend_002E11B4);
            d->SetDepthBias(g_mgCodeBias_00312744);
            sgDebugMessage_001604AE(5, "CodeBackground Render");
            DrawRenderList(7);
        }
        d->SetBlendMode(5);
        DrawRenderList(8);
        d->SetRenderState3C(0);
        buffer->End();
        SetViewport(0);
        {
            mgPixelShaderOverride shader(g_mgCodePixelShader_002E1E58);
            f32 c0[4];
            c0[3] = (f32)sgCodeVisionTime_0015E5DD();
            c0[2] = g_mgCodeColour_00326798[2];
            c0[1] = g_mgCodeColour_00326798[1];
            c0[0] = g_mgCodeColour_00326798[0];
            D3DDevice_SetPixelShaderConstant(0, c0, 1);
            f32 c1[4];
            c1[3] = (f32)sgCodeVisionTime2_0015E5FF();
            c1[0] = g_sgLuminanceWeights[0];
            c1[1] = g_sgLuminanceWeights[1];
            c1[2] = g_sgLuminanceWeights[2];
            D3DDevice_SetPixelShaderConstant(1, c1, 1);
            f32 c2[4];
            c2[0] = g_mgCodeGrey_002E11B0;
            c2[1] = g_mgCodeGrey_002E11B0;
            c2[2] = g_mgCodeGrey_002E11B0;
            c2[3] = g_mgCode_00312740;
            D3DDevice_SetPixelShaderConstant(2, c2, 1);
            d->SetTextureFilter(0, 0);
            d->SetBlendMode(0);
            d->SetTextureAddress(1, 0, 0);
            d->SetTexture(1, buffer->vf02());
            mgRenderTarget* target = d->GetRenderTarget();
            d->SetVertexShader(g_sgShader_Screen_id, 0);
            sgSurface_Copy_00169C6F(target, target, g_mgWhite_002D6F40);
            d->SetTextureFilter(0, 1);
            d->SetTexture(0, NULL);
            d->SetTexture(1, NULL);
        }
        if (sgCodeVisionOn_0015D6C4()) {
            d->SetBlendMode(1);
            d->SetZEnable(1);
            d->SetZWriteEnable(0);
            SetViewport(0);
            if (sgDepthOnlyPass_0015EB76()) {
                sgDebugMessage_001604AE(0xC8, "DrawRenderList() DepthOnly");
                d->SetTexture(0, NULL);
                d->SetTexture(1, NULL);
                d->SetColourWriteMask(0);
                d->Clear(g_mgClearWhite_002D6F60, 1.0f, g_mgClearFlags_002AD460);
                d->SetZWriteEnable(1);
                d->SetZEnable(1);
                DrawRenderList(0xC);
                d->SetColourWriteMask(0xF);
            }
            sgDebugMessage_001604AE(7, "CodeCharacter Render");
            DrawRenderList(9);
            d->SetCullMode(0);
            sgDebugMessage_001604AE(0x209, "CodeCharacter FLOCK Render");
            d->SetVertexShader(g_mgFlockShader_002E2650, 0);
            g_mgFlock_002E2944 = 1;
            d->SetTextureAddress(0, 2, 2);
            DrawRenderList(6);
        }
    }
    d->SetTexture(1, NULL);
    d->SetTextureAddress(0, 2, 2);
    d->SetTextureAddress(1, 2, 2);
    d->SetZEnable(1);
    d->SetZWriteEnable(0);
    d->SetBlendMode(1);
    sgDebugMessage_001604AE(4, "CodeNormal");
    DrawRenderList(0xA);
}

// ---- depth of field ----------------------------------------------------------------------
extern mgDevice* g_mgDevice2_0032C568;     // the device again (another global, SG_Shader.cpp's name)
PON_REF(0x0032C568, &g_mgDevice2_0032C568);
extern "C" void __stdcall D3DDevice_SetTexture(u32 stage, void* texture);
PON_REF(0x0021C990, &D3DDevice_SetTexture);
struct mgFillTexture {
    u8 m_00[8];
    void* texture;                         // 0x08
};
extern mgFillTexture* g_mgFill_0032C53C;   // g_sgRemappedDepthBuffer (SG_GraphicsDevice_Xbox.cpp): its texture
PON_REF(0x0032C53C, &g_mgFill_0032C53C);
u8 sgFn_0016FCEF();
PON_REF(0x0016FCEF, &sgFn_0016FCEF);
void sgSurface_BlurGaussian_0016A2E6(mgRenderTarget* dst, mgRenderTarget* src, const f32* scale, int passes,
                                     int a5, f32 a6);
PON_REF(0x0016A2E6, &sgSurface_BlurGaussian_0016A2E6);
extern u8 g_mgDof_002E109B;
PON_REF(0x002E109B, &g_mgDof_002E109B);
extern u8 g_mgDofOff_0031268C;
PON_REF(0x0031268C, &g_mgDofOff_0031268C);
extern s32 g_mgDof_003270F8;
PON_REF(0x003270F8, &g_mgDof_003270F8);
extern u32 g_mgDofShader_002E23B4;
PON_REF(0x002E23B4, &g_mgDofShader_002E23B4);
extern u8 g_mgDofFullScreen_002E11CC;
PON_REF(0x002E11CC, &g_mgDofFullScreen_002E11CC);
extern s32 g_mgDofPasses_002E11C4;
PON_REF(0x002E11C4, &g_mgDofPasses_002E11C4);
extern f32 g_mgDofBlur_002E11C8;
PON_REF(0x002E11C8, &g_mgDofBlur_002E11C8);
extern u32 g_mgDofCombineShader_002E2384;
PON_REF(0x002E2384, &g_mgDofCombineShader_002E2384);

// The depth-of-field: the DOF map (depth through the lookup table) into the
// frame's alpha, the frame blurred into the effect buffer, then both combined.
// PON_TEST: conv=thiscall ret=void use=dev use=surf poke=0x0032C568:0x40000000 poke=0x002E109B:{0|1|1|1|1}
// PON_TEST: poke=0x0031268C:{0|0|1} poke=0x003270F8:{0|1|1|1} poke=0x002EEC54:0x40500000 poke=0x40500000:{0|0x10|0x10}
// PON_TEST: poke=0x4F02B090:0x40300000 poke=0x4F02B060:0x40300000 poke=0x4F02B0A0:0x40300000
// PON_TEST: poke=0x0032C53C:0x40700000 stub=0x0016FCEF:{0|1} out=0x0015F39B:0@8:{0x44200000|0x43200000}
// PON_TEST: out=0x0015F39B:0:{0x41200000|0x3F000000} out=0x0015F39B:0@4:{0x41A00000|0x3E800000}
// PON_TEST: out=0x0015F39B:0@12:{0x43F00000|0x42F00000} stub=0x00157CF1:{0|1|16}
// PON_TEST: deref=0x001606F6:0:8 deref=0x001606F6:1:8 deref=0x0016A2E6:2:8
PON_FUNC(0x00159B7E) void mgDisplayGame::ApplyDepthOfField() {
    if (!g_mgDof_002E109B) return;
    if (g_mgDofOff_0031268C) return;
    if (g_mgDof_003270F8 == 0) return;
    u8 on = (u8)((*(u32*)g_mgGamePointers_002EEC54 >> 4) & 1);
    if (!on) return;
    BuildDepthOfFieldTable();
    mgDevice* d2 = g_mgDevice2_0032C568;
    d2->SetTexture(0, d2->GetRenderTarget()->vf02());
    D3DDevice_SetTexture(0, g_mgFill_0032C53C->texture);
    d2->SetTexture(1, m_dofTable);
    d2->SetZEnable(0);
    d2->SetZWriteEnable(0);
    d2->SetBlendMode(0);
    d2->SetTextureAddress(0, 0, 0);
    d2->SetTextureAddress(1, 0, 0);
    d2->SetTextureFilter(0, 0);
    d2->SetTextureFilter(1, 1);
    d2->SetVertexShader(g_mgDofShader_002E23B4, 0);
    d2->SetColourWriteMask(8);
    SetViewport(g_mgDofFullScreen_002E11CC);
    f32 rect[4];
    d2->GetRenderTarget()->vf01(rect);
    sgDebugMessage_001604AE(0x9DD4, "DOF Map");
    {
        mgVec2 a = {0.0f, 0.125f};
        mgVec2 b = {1.0f, 0.875f};
        mgVec2 uv0 = {rect[0], rect[3] * 0.125f};
        mgVec2 uv1 = {rect[2], rect[3] * 0.875f};
        ((mgQuadDevice*)d2)->DrawQuad_001606F6(&a, &b, g_mgWhite_002D6F40, uv0, uv1);
    }
    sgDebugMessage_001604AE(0, "BLANK");
    d2->SetTextureFilter(0, 1);
    d2->SetColourWriteMask(7);
    d2->SetTexture(0, NULL);
    d2->SetTexture(0, m_dofTable);
    d2->SetTexture(0, NULL);
    d2->SetVertexShader(g_sgShader_Screen_id, 0);
    mgDevice* d = g_mgDevice_003282D8;
    d->SetVertexShader(g_mgShader_002E2340, 0);
    d->SetVertexShader(g_sgShader_Screen_id, 0);
    mgRenderTarget* target = d->GetRenderTarget();
    d->SetVertexShader(g_sgShader_Screen_id, 0);
    sgDebugMessage_001604AE(0x3A, "ApplyDepthOfField() - Copy frameBuffer");
    mgRenderTarget* copy = m_2AF60;
    sgSurface_Copy_00169C6F(copy, target, g_mgWhite_002D6F40);
    d->SetTextureFilter(0, 1);
    f32 blur[2];
    blur[0] = g_mgDofBlur_002E11C8 * 0.05f;
    blur[1] = blur[0];
    int passes = g_mgDofPasses_002E11C4;
    if (sgFn_0016FCEF()) passes *= 5;
    sgDebugMessage_001604AE(0x3A, "ApplyDepthOfField() - BlurGaussian");
    mgRenderTarget* effect = m_effectBuffer;
    sgSurface_BlurGaussian_0016A2E6(effect, copy, blur, passes, 2, 1.0f);
    void* blurred = effect->vf02();
    d->SetTexture(0, target->vf02());
    d->SetTexture(1, blurred);
    d->SetTextureFilter(0, 0);
    d->SetTextureFilter(1, 1);
    d->SetZEnable(0);
    d->SetZWriteEnable(0);
    d->SetBlendMode(0);
    d->SetVertexShader(g_mgDofCombineShader_002E2384, 0);
    {
        mgVec2 a = {0.0f, 0.0f};
        mgVec2 b = {1.0f, 1.0f};
        mgVec2 uv0 = {0.0f, 0.0f};
        mgVec2 uv1 = {1.0f, 1.0f};
        ((mgQuadDevice*)d)->DrawQuad_001606F6(&a, &b, g_mgWhite_002D6F40, uv0, uv1);
    }
    d->SetTextureFilter(0, 1);
    d->SetVertexShader(g_sgShader_Screen_id, 0);
}

// ---- glow ----------------------------------------------------------------------------------------
void sgShader_ScreenColorSaturation_SetSaturation(f32 saturation);   // 0x0017620A
PON_REF(0x0017620A, &sgShader_ScreenColorSaturation_SetSaturation);
void sgSurface_DrawTo_00169F70(mgRenderTarget* dst, mgRenderTarget* src, const f32* a, const f32* b,
                               const f32* colour, const f32* c);
PON_REF(0x00169F70, &sgSurface_DrawTo_00169F70);
extern u8 g_mgGlow_002E109D;
PON_REF(0x002E109D, &g_mgGlow_002E109D);
extern u8 g_mgGlowColour_00326E34[3];
PON_REF(0x00326E34, &g_mgGlowColour_00326E34);
extern f32 g_mgGlow_0031274C;
PON_REF(0x0031274C, &g_mgGlow_0031274C);
extern f32 g_mgGlow_002E11E4;
PON_REF(0x002E11E4, &g_mgGlow_002E11E4);
extern f32 g_mgSaturation_002E11E0;
PON_REF(0x002E11E0, &g_mgSaturation_002E11E0);
extern u32 g_mgSaturationShader_002E2370;
PON_REF(0x002E2370, &g_mgSaturationShader_002E2370);
extern u8 g_mgGlowStencil_00312749;
PON_REF(0x00312749, &g_mgGlowStencil_00312749);
extern u8 g_mg_00312686;
PON_REF(0x00312686, &g_mg_00312686);
extern f32 g_mgGlowBlur_00326E4C;
PON_REF(0x00326E4C, &g_mgGlowBlur_00326E4C);
extern f32 g_mgGlowBlurScale_002E11DC;
PON_REF(0x002E11DC, &g_mgGlowBlurScale_002E11DC);
extern s32 g_mgGlowPasses_002E11D8;
PON_REF(0x002E11D8, &g_mgGlowPasses_002E11D8);
extern f32 g_mgGlowBlurWeight_002E11D4;
PON_REF(0x002E11D4, &g_mgGlowBlurWeight_002E11D4);
extern f32 g_mgGlowStrength_002E11D0;
PON_REF(0x002E11D0, &g_mgGlowStrength_002E11D0);
extern u32 g_mgGlowLevel_00326E38;
PON_REF(0x00326E38, &g_mgGlowLevel_00326E38);
extern u32 g_mgGlowShader_002E231C;
PON_REF(0x002E231C, &g_mgGlowShader_002E231C);

// Glow: the glow colour into the frame copy, optional desaturation, the glow
// render lists (a second character pass through the stencil buffer), the
// blurred result added over the frame.
// PON_TEST: conv=thiscall ret=void use=dev use=surf poke=0x4F02B060:0x40300000 poke=0x4F02B05C:0x40300000
// PON_TEST: poke=0x002E109D:{0|1|1|1} poke=0x00326E34:{0x00FF8040|0x00010203} poke=0x0031274C:{0|0x3F000000}
// PON_TEST: poke=0x002E11E0:{0x3F800000|0x3F000000|0x3F75C28F|0x7FC00000} poke=0x00312749:{0|1}
// PON_TEST: poke=0x00326E4C:{0|0x3F000000|0x40000000|0xBF800000|0x7FC00000} stub=0x0016FCEF:{0|1}
// PON_TEST: poke=0x00326E38:{0|1|100|0x80000000} poke=0x002E11D0:{0x3FE66666|0xBF800000}
// PON_TEST: deref=0x001606F6:0:8 deref=0x001606F6:1:8 deref=0x001606F6:2:16 deref=0x0016A2E6:2:8
// PON_TEST: deref=0x00169F70:2:8 deref=0x00169F70:3:8 deref=0x00169F70:4:16 deref=0x00169F70:5:8
PON_FUNC(0x00159F33) void mgDisplayGame::ApplyGlow() {
    if (!g_mgGlow_002E109D) return;
    g_mg_0036775C = 1;
    sgDebugMessage_001604AE(0x3C, "ApplyGlow()");
    mgDevice* d = g_mgDevice_003282D8;
    d->SetVertexShader(g_sgShader_Screen_id, 0);
    f32 k = (g_mgGlow_0031274C + g_mgGlow_002E11E4) * 0.00392156886f;
    f32 colour[4];
    colour[2] = (f32)g_mgGlowColour_00326E34[2] * k;
    colour[1] = (f32)g_mgGlowColour_00326E34[1] * k;
    colour[0] = (f32)g_mgGlowColour_00326E34[0] * k;
    colour[3] = 1.0f;
    d->SetZEnable(0);
    d->SetZWriteEnable(0);
    d->SetColourWriteMask(7);
    d->SetVertexShader(g_sgShader_Screen_id, 0);
    d->SetTexture(0, NULL);
    d->SetTextureFilter(0, 0);
    d->SetCullMode(0);
    d->SetTextureAddress(0, 0, 0);
    m_2AF60->Begin();
    d->SetBlendMode(3);
    {
        mgVec2 a = {0.0f, 0.0f};
        mgVec2 b = {1.0f, 1.0f};
        mgVec2 uv0 = {0.0f, 0.0f};
        mgVec2 uv1 = {1.0f, 1.0f};
        ((mgQuadDevice*)d)->DrawQuad_001606F6(&a, &b, colour, uv0, uv1);
    }
    m_2AF60->End();
    d->SetTextureFilter(0, 1);
    if (0.959999979f > g_mgSaturation_002E11E0) {
        sgShader_ScreenColorSaturation_SetSaturation(g_mgSaturation_002E11E0);
        d->SetVertexShader(g_mgSaturationShader_002E2370, 0);
        d->SetBlendMode(0);
        d->SetTextureFilter(0, 0);
        sgSurface_Copy_00169C6F(m_2AF60, m_2AF60, g_mgWhite_002D6F40);
        d->SetTextureFilter(0, 1);
    }
    d->SetVertexShader(g_sgShader_Screen_id, 0);
    d->SetBlendMode(0);
    if (g_mgGlowStencil_00312749) mgStencil(d, 1, 7, 0xF0, 2);
    g_mg_0036775C = 0;
    m_2AF60->Begin();
    SetViewport(0);
    d->SetZEnable(1);
    d->SetZWriteEnable(0);
    d->SetRenderState39(2);
    d->SetTexture(0, NULL);
    sgDebugMessage_001604AE(0x3C, "ApplyGlow() - sgRenderListType_Glow");
    DrawRenderList(0xF);
    m_2AF60->End();
    g_mg_0036775C = 1;
    g_mg_00312686 = 1;
    if (g_mgGlowStencil_00312749) {
        d->SetStencilEnable(1);
        d->SetRenderState46(3);
        d->SetRenderState48(-1);
        d->SetRenderState47(0xF0);
        d->SetRenderState45(0);
        d->SetRenderState91(2);
        d->SetRenderState44(0);
        d->SetRenderState48b(-1);
        m_2AF60->Begin();
        d->SetZEnable(0);
        d->SetZWriteEnable(0);
        d->SetTexture(0, NULL);
        sgDebugMessage_001604AE(0x2A8, "ApplyGlow() - sgRenderListType_Glow Character only pass");
        DrawRenderList(0xF);
        m_2AF60->End();
        d->SetStencilEnable(0);
        d->SetRenderState46(7);
        d->SetRenderState48(-1);
        d->SetRenderState47(0);
        d->SetRenderState45(0);
        d->SetRenderState91(0);
        d->SetRenderState44(0);
        d->SetRenderState48b(-1);
    }
    g_mg_00312686 = 0;
    d->SetZEnable(0);
    d->SetVertexShader(g_sgShader_Screen_id, 0);
    mgRenderTarget* half = m_blurHalf;
    d->SetBlendMode(0);
    sgSurface_Copy_00169C6F(half, m_2AF60, g_mgWhite_002D6F40);
    mgRenderTarget* glow = m_2AF60;
    f32 v = g_mgGlowBlur_00326E4C;
    if (0.0f > v)
        v = 0.0f;
    else if (v > 1.0f)
        v = 1.0f;
    f32 blur[2];
    blur[0] = v * g_mgGlowBlurScale_002E11DC;
    blur[1] = blur[0];
    int passes = g_mgGlowPasses_002E11D8;
    if (sgFn_0016FCEF()) passes <<= 2;
    sgDebugMessage_001604AE(0x3D, "ApplyGlow() - BlurGaussian");
    sgSurface_BlurGaussian_0016A2E6(glow, half, blur, passes, 2, g_mgGlowBlurWeight_002E11D4);
    x87 strength = (x87)g_mgGlowStrength_002E11D0 * (x87)0.015625f * (x87)g_mgGlowLevel_00326E38;
    f32 alpha;
    if ((x87)0.0f > strength) {
        alpha = 0.0f;
    } else {
        alpha = (f32)strength;
        if (alpha > 1.0f) alpha = 1.0f;
    }
    f32 add[4];
    add[0] = alpha;
    add[1] = alpha;
    add[2] = alpha;
    add[3] = 1.0f;
    mgRenderTarget* target = d->GetRenderTarget();
    d->SetVertexShader(g_sgShader_Screen_id, 0);
    d->SetBlendMode(2);
    d->SetTexture(0, glow->vf02());
    sgDebugMessage_001604AE(0x3E, "ApplyGlow() - Glow Passes");
    d->SetVertexShader(g_mgGlowShader_002E231C, 0);
    f32 one[2] = {1.0f, 1.0f};
    f32 zero[2] = {0.0f, 0.0f};
    f32 scale[2] = {1.0f, 1.0f};
    sgSurface_DrawTo_00169F70(target, glow, one, zero, add, scale);
    d->SetTextureAddress(0, 2, 2);
    g_mg_0036775C = 0;
}

// ---- particle volumes, weather ---------------------------------------------------------------
void sgShader_ParticleVolume_SetCentre(const Vec3* centre);          // 0x0017464E (SG_Shader_Particle.cpp)
PON_REF(0x0017464E, &sgShader_ParticleVolume_SetCentre);
void sgShader_ParticleVolume_SetMatrix(int index, const Mat4* matrix);   // 0x00174547
PON_REF(0x00174547, &sgShader_ParticleVolume_SetMatrix);
void sgShader_ParticleVolume_SetOffset(const Vec3* offset);          // 0x00174568
PON_REF(0x00174568, &sgShader_ParticleVolume_SetOffset);
void sgShader_ParticleVolume_Draw_00174E2F(void* buffer);
PON_REF(0x00174E2F, &sgShader_ParticleVolume_Draw_00174E2F);
PON_REF(0x00047C7D, &SXRandom::FloatRange);
struct mgParticleBuffer {
    u8 m_00[8];
    s32 count;                              // 0x08: particles in the volume buffer
};

// Draws `count` particles as volume batches (half the buffer each), every batch
// at a random offset from a fixed seed sequence.
// PON_TEST: conv=thiscall args=ptr,{0|1|5|17|100} ret=void poke=0x003126A4:{0|0x40700000|0x40700000}
// PON_TEST: poke=0x40700008:{8|10|33|2} deref=0x00174568:0:12
PON_FUNC(0x0015A4A3) void mgDisplayGame::DrawParticleVolumes(const Vec3* centre, int count) {
    if (g_mgShared_003126A4 == NULL) return;
    sgShader_ParticleVolume_SetCentre(centre);
    sgShader_ParticleVolume_SetMatrix(0, &m_viewProj1);
    sgShader_ParticleVolume_SetMatrix(1, &m_viewProj0);
    int batch = ((mgParticleBuffer*)g_mgShared_003126A4)->count / 2;
    u32 seed = 0xEDDE9;
    while (count > 0) {
        int n = count < batch ? count : batch;
        seed = seed * 0x19660D + 0x3C6EF35F;
        SXRandom random;
        random.m_seed = (seed >> 16) % 0x7BF3;
        Vec3 offset;
        f32 x = (f32)random.FloatRange(0.0f, 1.0f);
        offset.y = (f32)random.FloatRange(0.0f, 1.0f);
        offset.x = x;
        offset.z = (f32)random.FloatRange(0.0f, 1.0f);
        sgShader_ParticleVolume_SetOffset(&offset);
        sgShader_ParticleVolume_Draw_00174E2F(g_mgShared_003126A4);
        count -= n;
    }
}

void SX3WeatherSystem_UpdateAll_000AB91F(f32 step);   // passes the frame step (SX3WeatherSystem.cpp)
PON_REF(0x000AB91F, &SX3WeatherSystem_UpdateAll_000AB91F);
extern f32 g_rimFrameStep_002EECC4;
PON_REF(0x002EECC4, &g_rimFrameStep_002EECC4);

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0015A59B) void mgDisplayGame::UpdateWeather() {
    SX3WeatherSystem_UpdateAll_000AB91F(g_rimFrameStep_002EECC4);
}

// ---- feedback motion blur ------------------------------------------------------------------
struct mgColour {
    f32 c[4];
};
void sgSurface_Fill_00169EE2(mgRenderTarget* surface, mgColour colour, f32 depth);
PON_REF(0x00169EE2, &sgSurface_Fill_00169EE2);
struct mgViewportMotion {
    u8 m_000[0x484];
    f32 motion;                             // 0x484: blur amount (camera speed, hypothesis)
    f32 shiftX;                             // 0x488
    f32 shiftY;                             // 0x48C
    f32 offsetX;                            // 0x490
    f32 offsetY;                            // 0x494
    u8 m_498[0x4BC - 0x498];
    void* postFX;                           // 0x4BC
};
extern f32 g_mgMotionScale_002E11F4;
PON_REF(0x002E11F4, &g_mgMotionScale_002E11F4);
extern f32 g_mgMotionMax_002E11F0;
PON_REF(0x002E11F0, &g_mgMotionMax_002E11F0);
extern f32 g_mgMotionShift_002E11EC;
PON_REF(0x002E11EC, &g_mgMotionShift_002E11EC);
extern s32 g_mgMotionOffset_002E11E8;
PON_REF(0x002E11E8, &g_mgMotionOffset_002E11E8);
extern u8 g_mgFeedbackCleared_00312750;
PON_REF(0x00312750, &g_mgFeedbackCleared_00312750);

static inline f32 mgClamp(f32 v, f32 lo, f32 hi) {
    if (lo > v) return lo;
    if (v > hi) return hi;
    return v;
}

// The frame blended with the shifted feedback buffer (weight `a` from the
// camera's motion), and the result kept as the next feedback; without motion
// the feedback buffer is cleared once.
// PON_TEST: conv=thiscall ret=void use=dev use=surf poke=0x4F02B058:0x40300000 poke=0x002EEC5C:0x40200000
// PON_TEST: poke=0x402004BC:{0|1|1|1} poke=0x40200484:{0|0x41200000|0x42C80000|0xC1200000|0x7FC00000|0x447A0000}
// PON_TEST: poke=0x40200488:{0x42C80000|0x44FA0000|0xC4FA0000|0x7FC00000} poke=0x4020048C:{0x41200000|0x45000000|0xC5000000}
// PON_TEST: poke=0x40200490:{0x41A00000|0x43200000|0xC3200000|0x7FC00000} poke=0x40200494:{0x40A00000|0x42F00000|0xC2F00000}
// PON_TEST: poke=0x00312750:{0|1} out=0x0015F39B:0:{0|0x41200000} out=0x0015F39B:0@4:{0|0x40A00000}
// PON_TEST: out=0x0015F39B:0@8:{0x44200000|0x43200000} out=0x0015F39B:0@12:{0x43F00000|0x42F00000}
// PON_TEST: deref=0x001606F6:0:8 deref=0x001606F6:1:8 deref=0x001606F6:2:16
PON_FUNC(0x0015A5AC) void mgDisplayGame::ApplyFeedbackMotionBlur() {
    sgDebugMessage_001604AE(0x533, "ApplyFeedbackMotionBlur");
    mgViewportMotion* vp = (mgViewportMotion*)g_mgViewport_002EEC5C;
    if (vp->postFX == NULL) return;
    f32 amount = vp->motion * g_mgMotionScale_002E11F4 * 0.0078125f;
    f32 a = 0.0f > amount ? 0.0f : amount;
    if (a > g_mgMotionMax_002E11F0) a = g_mgMotionMax_002E11F0;
    if (0.015625f >= a && !g_mgFeedbackCleared_00312750) {
        mgColour black;
        black.c[0] = 0.0f;
        black.c[1] = 0.0f;
        black.c[2] = 0.0f;
        black.c[3] = 1.0f;
        sgSurface_Fill_00169EE2(m_feedback, black, 1.0f);
        g_mgFeedbackCleared_00312750 = 1;
        return;
    }
    f32 shiftX = mgClamp(vp->shiftX * g_mgMotionShift_002E11EC, -500.0f, 500.0f);
    f32 shiftY = mgClamp(g_mgMotionShift_002E11EC * vp->shiftY, -500.0f, 500.0f);
    f32 f = (f32)g_mgMotionOffset_002E11E8;
    f32 offsetX = mgClamp(f * vp->offsetX, -100.0f, 100.0f);
    f32 offsetY = mgClamp(f * vp->offsetY, -100.0f, 100.0f);
    mgDevice* d = g_mgDevice_003282D8;
    mgRenderTarget* target = d->GetRenderTarget();
    f32 r[4];
    target->vf01(r);
    f32 fb[4];
    m_feedback->vf01(fb);
    d->vf35(0);
    d->SetVertexShader(g_sgShader_Screen_id, 0);
    d->SetVertexShader(g_mgShader_002E2340, 0);
    d->SetVertexShader(g_sgShader_Screen_id, 0);
    d->SetZEnable(0);
    d->SetZWriteEnable(0);
    d->SetCullMode(0);
    d->SetRenderState3C(0);
    d->SetTextureAddress(0, 0, 0);
    d->SetColourWriteMask(7);
    target->Begin();
    f32 invW = 1.0f / (r[2] - r[0]);
    f32 invH = 1.0f / (r[3] - r[1]);
    f32 ox = offsetX * invW;
    f32 oy = offsetY * invH;
    f32 hy = (shiftY * invW + 1.0f) * 0.5f;
    f32 hx = (shiftX * invW + 1.0f) * 0.5f;
    mgVec2 shiftedUV0;
    mgVec2 shiftedUV1;
    shiftedUV0.x = (0.5f - hx) * fb[2] + ox;
    shiftedUV0.y = (0.5f - hy) * fb[3] + oy;
    shiftedUV1.x = (hx + 0.5f) * fb[2] + ox;
    shiftedUV1.y = (hy + 0.5f) * fb[3] + oy;
    d->SetTexture(0, NULL);
    d->SetBlendMode(3);
    {
        f32 keep[4] = {1.0f - a, 1.0f - a, 1.0f - a, 1.0f};
        mgVec2 p0 = {0.0f, 0.0f};
        mgVec2 p1 = {1.0f, 1.0f};
        mgVec2 uv0 = {0.0f, 0.0f};
        mgVec2 uv1 = {1.0f, 1.0f};
        ((mgQuadDevice*)d)->DrawQuad_001606F6(&p0, &p1, keep, uv0, uv1);
    }
    {
        f32 add[4] = {a, a, a, 1.0f};
        d->SetTexture(0, m_feedback->vf02());
        d->SetBlendMode(2);
        mgVec2 p0 = {0.0f, 0.0f};
        mgVec2 p1 = {1.0f, 1.0f};
        ((mgQuadDevice*)d)->DrawQuad_001606F6(&p0, &p1, add, shiftedUV0, shiftedUV1);
    }
    target->End();
    m_feedback->Begin();
    d->SetBlendMode(0);
    d->SetTexture(0, target->vf02());
    {
        mgVec2 p0 = {0.0f, 0.0f};
        mgVec2 p1 = {1.0f, 1.0f};
        mgVec2 uv0 = {r[0], r[1]};
        mgVec2 uv1 = {r[2], r[3]};
        ((mgQuadDevice*)d)->DrawQuad_001606F6(&p0, &p1, g_mgWhite_002D6F40, uv0, uv1);
    }
    m_feedback->End();
    d->SetColourWriteMask(0xF);
    sgDebugMessage_001604AE(0, "BLANK");
    d->vf35(1);
}

// ---- the spinning double image ---------------------------------------------------------------
x87 SXWrap(f32 value, f32 range);                       // 0x00110024 (ShinyMath.cpp)
PON_REF(0x00110024, &SXWrap);
void Critter_SinCos(f32 angle, f32* s, f32* c);        // 0x000BB51E (SX3Critters.cpp)
PON_REF(0x000BB51E, &Critter_SinCos);
struct mgColourF {
    f32 r, g, b, a;
    u32 PackARGB_00117251() const;                      // ColourF::PackARGB (RimTrace.cpp)
};
PON_REF(0x00117251, &mgColourF::PackARGB_00117251);
extern f32 g_mgWarpAngle_002E1208;
PON_REF(0x002E1208, &g_mgWarpAngle_002E1208);
extern f32 g_mgWarpSpin_00312764;
PON_REF(0x00312764, &g_mgWarpSpin_00312764);
extern f32 g_mgWarpZoom_002E1200;
PON_REF(0x002E1200, &g_mgWarpZoom_002E1200);
extern f32 g_mgWarpZoomStep_002E1204;
PON_REF(0x002E1204, &g_mgWarpZoomStep_002E1204);
extern f32 g_mgWarpJumpChance_00312758;
PON_REF(0x00312758, &g_mgWarpJumpChance_00312758);
extern f32 g_mgWarpJump_002E11FC;
PON_REF(0x002E11FC, &g_mgWarpJump_002E11FC);
extern f32 g_mgWarpAlpha_002E11F8;
PON_REF(0x002E11F8, &g_mgWarpAlpha_002E11F8);
PON_DATA(0x00312754) s32 g_mgWarpFrame;
PON_DATA(0x0031275C) SXRandom g_mgWarpRandom;          // a function-local static (seeded once)
PON_DATA(0x00312760) u32 g_mgWarpRandomGuard;

// A pre-transformed vertex: position, z, colour, texture coordinates.
struct mgWarpVertex {
    f32 x, y, z;
    u32 colour;
    f32 u, v;
};

// With 0x0031268D: the frame drawn as two rotated, zoomed copies into the effect
// buffer (angle and zoom drift each frame, the zoom jumps at random), every
// other frame faded, then copied back over the frame.
// PON_TEST: conv=thiscall ret=void use=dev use=surf poke=0x4F02B0A0:0x40300000 poke=0x0031268D:{0|1|1|1}
// PON_TEST: poke=0x00312760:{0|1} poke=0x00312758:{0|0x3F000000|0x3F800000} poke=0x00312754:{0|1|7}
// PON_TEST: poke=0x00312764:{0|0x3DCCCCCD} poke=0x002E1200:{0x3E99999A|0x40A00000|0xC0000000}
// PON_TEST: out=0x0015F39B:0@8:{0x44200000|0x43200000} out=0x0015F39B:0@12:{0x43F00000|0x42F00000}
// PON_TEST: stub=0x00110024:f{0.5|-0.25|3} stub=0x00047C7D:f{0.9|0.1|4.5|0} out=0x000BB51E:1:{0x3F000000|0xBF5DB3D7}
// PON_TEST: out=0x000BB51E:2:{0x3F5DB3D7|0x3F000000} deref=0x00161E8A:1:96 deref=0x00117251:ecx:16
PON_FUNC(0x0015AAA7) void mgDisplayGame::ApplyWarpEffect() {
    if (!g_mg_0031268D) return;
    g_mgWarpAngle_002E1208 = (f32)SXWrap(g_mgWarpSpin_00312764 + g_mgWarpAngle_002E1208, 6.28318548f);
    if (!(g_mgWarpRandomGuard & 1)) {
        g_mgWarpRandomGuard |= 1;
        g_mgWarpRandom.m_seed = 0xB3C39;
    }
    g_mgWarpZoom_002E1200 = g_mgWarpZoomStep_002E1204 + g_mgWarpZoom_002E1200;
    f32 zoom;
    if (g_mgWarpRandom.FloatRange(0.0f, 1.0f) > (x87)1.0f - (x87)g_mgWarpJumpChance_00312758) {
        int jumps = (int)g_mgWarpRandom.FloatRange(0.0f, 5.0f);
        zoom = g_mgWarpZoom_002E1200 - (f32)jumps * g_mgWarpJump_002E11FC;
        g_mgWarpZoom_002E1200 = zoom;
    } else {
        zoom = g_mgWarpZoom_002E1200;
    }
    g_mgWarpZoom_002E1200 = (f32)SXWrap(zoom + 10.0f, 1.0f);
    int frame = g_mgWarpFrame++;
    f32 alpha = 1.0f;
    if (frame % 2 == 0) alpha = g_mgWarpAlpha_002E11F8;
    mgDevice* d = g_mgDevice_003282D8;
    mgRenderTarget* target = d->GetRenderTarget();
    f32 r[4];
    target->vf01(r);
    mgRenderTarget* effect = m_effectBuffer;
    effect->Begin();
    d->SetBlendMode(0);
    d->SetZEnable(0);
    d->SetZWriteEnable(0);
    d->SetTextureAddress(0, 0, 0);
    d->Clear(g_mgClearColour_002D6F50, 1.0f, g_mgClearFlags_002AD45C);
    SetViewport(0);
    f32 e[4];
    effect->vf01(e);
    f32 w = r[2];
    f32 h = r[3];
    f32 scale = 1.0f - g_mgWarpZoom_002E1200 * 2.0f;
    f32 s, c;
    Critter_SinCos(g_mgWarpAngle_002E1208, &s, &c);
    const f32 K = -0.800000012f;
    const f32 M = 0.800000012f;
    const f32 D = 2.20000005f;
    f32 cs = c * scale;
    f32 ck = c * K;
    f32 ss = s * scale;
    f32 sk = s * K;
    f32 p0y = (sk + cs + 1.0f) * 0.5f * e[3];
    f32 p0x = (ck - ss + 1.0f) * 0.5f * e[2];
    f32 cm = c * M;
    f32 p1x = (cm - ss + 1.0f) * 0.5f * e[2];
    f32 sm = s * M;
    f32 p1y = (sm + cs + 1.0f) * 0.5f * e[3];
    f32 sd = scale + D;
    f32 p2y = (sd * c + sk + 1.0f) * 0.5f * e[3];
    f32 p2x = (ck - sd * s + 1.0f) * 0.5f * e[2];
    f32 p3y_ = sd * c + sm;
    f32 p3x = (cm - sd * s + 1.0f) * 0.5f * e[2];
    f32 smd = scale - D;
    f32 p3y = (p3y_ + 1.0f) * 0.5f * e[3];
    f32 p4x = (ck - smd * s + 1.0f) * 0.5f * e[2];
    f32 p4y = (smd * c + sk + 1.0f) * 0.5f * e[3];
    f32 p5x = (cm - smd * s + 1.0f) * 0.5f * e[2];
    f32 p5y = (smd * c + sm + 1.0f) * 0.5f * e[3];
    mgColourF colour = {alpha, alpha, alpha, 1.0f};
    u32 packed = colour.PackARGB_00117251();
    mgWarpVertex v[4];
    v[0].x = p2x;
    v[0].y = p2y;
    v[1].x = p3x;
    v[1].y = p3y;
    v[2].x = p0x;
    v[2].y = p0y;
    v[3].x = p1x;
    v[3].y = p1y;
    for (int i = 0; i < 4; i++) {
        v[i].z = 0.1f;
        v[i].colour = packed;
    }
    v[0].u = 0.0f;
    v[0].v = h;
    v[1].u = w;
    v[1].v = h;
    v[2].u = 0.0f;
    v[2].v = 0.0f;
    v[3].u = w;
    v[3].v = 0.0f;
    d->SetTexture(0, target->vf02());
    d->vf35(0);
    d->SetVertexShader(g_sgShader_Screen_id, 0);
    d->DrawVerticesUP(2, v, 4, 0);
    d->vf35(1);
    v[0].x = p0x;
    v[0].y = p0y;
    v[1].x = p1x;
    v[1].y = p1y;
    v[2].x = p4x;
    v[2].y = p4y;
    v[3].x = p5x;
    v[3].y = p5y;
    d->SetTexture(0, target->vf02());
    d->vf35(0);
    d->SetVertexShader(g_sgShader_Screen_id, 0);
    d->DrawVerticesUP(2, v, 4, 0);
    d->vf35(1);
    effect->End();
    d->SetVertexShader(g_sgShader_Screen_id, 0);
    sgSurface_Copy_00169C6F(target, effect, g_mgWhite_002D6F40);
}

// ---- normal-map textures -------------------------------------------------------------------
// Loads a 32-bit TGA into a new surface: compressed (format 8, XGCompressRect)
// or swizzled by hand. More than one level is never compressed.
// PON_TEST: conv=thiscall args=str:D:\\Shaders\\x.tga,{1|4},{0|1|0x100} ret=ptr use=dev use=surf
// PON_TEST: stub=0x00154D61:{0|1|1} out=0x00154E08:0@12:{0x00040004|0x00020008|0x00010001} stub=0x00046D5B:0x4C000000
// PON_TEST: poke=0x4C000000:0x11111111 poke=0x4C000004:0x22222222 poke=0x4C000008:0x33333333 poke=0x4C00000C:0x44444444
// PON_TEST: poke=0x4C000010:0x55555555 poke=0x4C00001C:0x66666666 poke=0x4C00003C:0x77777777 stub=0x00157CF1:0x4D000000
// PON_TEST: execute=0x00157864
PON_FUNC(0x0015B108) mgRenderTarget* mgDisplayGame::LoadNormalMap(const char* name, int levels, u8 compress) {
    if (levels > 1) compress = 0;
    sfFile_SXSystem file;
    mgRenderTarget* texture = NULL;
    if (file.Open(name, g_sfOpenModeRead_002A0B30)) {
        u8 header[0x12];
        memset(header, 0, sizeof(header));
        file.Read(header, sizeof(header));
        u32 height = *(u16*)(header + 0xE);
        u32 width = *(u16*)(header + 0xC);
        texture = g_mgDevice_003282D8->CreateSurface(width, height, compress ? 8 : 0, compress == 0, levels, 0);
        u32 size = height * width * 4;
        u32* pixels = (u32*)operator new(size + 0x10, MG_DISPLAY_FILE, 0x1121);
        file.Read(pixels, size);
        u32* bits = (u32*)texture->vf05();
        if (compress) {
            XGCompressRect(bits, 0xF, 0, width, height, pixels, 0x12, width * 4, 0.0f, 0);
        } else {
            Swizzler swizzler;
            swizzler.Set(width, height, 0);
            swizzler.SetV(0);
            u32* row = pixels;
            for (int y = height; y > 0; y--) {
                swizzler.SetU(0);
                u32* src = row;
                for (int x = width; x > 0; x--) {
                    u32 pixel = *src++;
                    u32 index = swizzler.Get2D();
                    swizzler.IncU();
                    bits[index] = pixel;
                }
                row += width;
                swizzler.IncV();
            }
        }
        operator delete(pixels);
    }
    return texture;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F02B0B4:{0|0|7} stub=0x0015B108:{0|0x40300000} poke=0x40300000:0x40310000
// PON_TEST: poke=0x40310038:0x00157CF1
PON_FUNC(0x0015B77B) void mgDisplayGame::LoadPossessionTexture() {
    if (m_2AFB4 != NULL) {
        RimTrace("mgDisplayGame::LoadBulletTrailTexture() - Bullettrail texture already loaded\n");
        return;
    }
    m_2AFB4 = LoadNormalMap("D:\\Shaders\\PossesionBubbles_NMap_OceanRipple_128.tga", 1, 1);
    if (m_2AFB4) m_2AFB4->vf0E();
}

// PON_TEST: conv=thiscall ret=void poke=0x4F02B0B0:{0|0|7} stub=0x0015B108:{0|0x40300000} poke=0x40300000:0x40310000
// PON_TEST: poke=0x40310038:0x00157CF1
PON_FUNC(0x0015B7B6) void mgDisplayGame::LoadBulletTrailTexture() {
    if (m_2AFB0 != NULL) {
        RimTrace("mgDisplayGame::LoadBulletTrailTexture() - Bullettrail texture already loaded\n");
        return;
    }
    m_2AFB0 = LoadNormalMap("D:\\Shaders\\BulletTrail_NMap_128_ring3.tga", 4, 0);
    if (m_2AFB0) m_2AFB0->vf0E();
}

// ---- the main scene --------------------------------------------------------------------------
void mgBuildShadowRenderList_0015D307();
PON_REF(0x0015D307, &mgBuildShadowRenderList_0015D307);
void Goo_Draw_000F9F57(void* gamePointers);
PON_REF(0x000F9F57, &Goo_Draw_000F9F57);
void mgFn_00166215();
PON_REF(0x00166215, &mgFn_00166215);
void SX2Game_UpdateSwooshes();          // 0x00041D82 (SX2Game.cpp)
PON_REF(0x00041D82, &SX2Game_UpdateSwooshes);
extern f32 g_mgFadeStart_002E1220;
PON_REF(0x002E1220, &g_mgFadeStart_002E1220);
extern f32 g_mgFadeScale_002E121C;
PON_REF(0x002E121C, &g_mgFadeScale_002E121C);
extern f32 g_mgDepthBg_002E1218;
PON_REF(0x002E1218, &g_mgDepthBg_002E1218);
extern f32 g_mgDepthChar_002E1214;
PON_REF(0x002E1214, &g_mgDepthChar_002E1214);
extern u8 g_mgDepthSorted_002E1210;
PON_REF(0x002E1210, &g_mgDepthSorted_002E1210);
extern f32 g_mgDepthSort_00312768;
PON_REF(0x00312768, &g_mgDepthSort_00312768);
extern f32 g_mgDepthAdd_002E120C;
PON_REF(0x002E120C, &g_mgDepthAdd_002E120C);
extern u8 g_mgCharZWrite_00312670;
PON_REF(0x00312670, &g_mgCharZWrite_00312670);
extern f32 g_mgFadeExtra_00312680;
PON_REF(0x00312680, &g_mgFadeExtra_00312680);

// The scene's render lists in order: background (2), characters (4, 5), the
// normal-map passes, goo, the mirror (0x13, into the frame copy), depth-sorted
// (0xD), depth only (0xC), projected shadows (0x12), alpha-additive (0xE), code
// vision, 0x14. 0x0031267C is the depth offset the lists draw with.
// PON_TEST: conv=thiscall ret=void use=dev use=surf poke=0x4F02B060:0x40300000 poke=0x4F02B08C:{0|1}
// PON_TEST: stub=0x0015E590:f{0|0.75|1|nan} poke=0x00312670:{0|1|0x100} poke=0x002E1210:{0|1}
// PON_TEST: stub=0x0015F39B:0x40800000 poke=0x40800000:0x40810000 poke=0x40810014:0x00157CF1
// PON_TEST: stub=0x00157CF1:{0|1|-1} deref=0x00161D1E:0:64
PON_FUNC(0x0015B290) void mgDisplayGame::RenderMainScene() {
    if (!m_fullScreenEffect) EnableFullScreenEffectBuffer();
    mgBuildShadowRenderList_0015D307();
    mgDevice* d = g_mgDevice_003282D8;
    d->SetZEnable(0);
    d->SetZWriteEnable(0);
    d->SetColourWriteMask(0xF);
    SetViewport(0);
    ((mgDepthDevice*)d)->SetDepthRangeParams_001602F5(1, 0.99000001f, 10.0f, 1000000.0f);
    d->SetRenderState39(2);
    d->SetTextureAddress(0, 2, 2);
    d->SetTextureAddress(1, 2, 2);
    f32 fade = (f32)mgEffectFade_0015E590();
    f32 extra;
    if (fade > g_mgFadeStart_002E1220)
        extra = (fade - g_mgFadeStart_002E1220) / (1.0f - g_mgFadeStart_002E1220) * g_mgFadeScale_002E121C;
    else
        extra = 0.0f;
    g_mgFadeExtra_00312680 = extra;
    g_mg_0031267C = g_mgDepthBg_002E1218 + extra;
    d->vf29(0, 0);
    d->SetZEnable(1);
    d->SetZWriteEnable(g_mgCharZWrite_00312670 == 0);
    d->SetBlendMode(0);
    sgDebugMessage_001604AE(2, "Background Render");
    DrawRenderList(2);
    d->SetRenderState3C(0);
    d->SetDepthBias(0.0f);
    g_mg_0031267C = g_mgDepthChar_002E1214 + g_mgFadeExtra_00312680;
    mgClearTextures();
    d->SetZEnable(1);
    d->SetZWriteEnable(g_mgCharZWrite_00312670);
    d->SetBlendMode(0);
    sgDebugMessage_001604AE(1, "Character Render");
    DrawRenderList(4);
    d->SetRenderState3C(0);
    d->SetDepthBias(0.0f);
    mgClearTextures();
    sgDebugMessage_001604AE(0x1D37, "Fast Character Render");
    d->SetCullMode(0);
    DrawRenderList(5);
    d->SetRenderState3C(0);
    d->SetDepthBias(0.0f);
    RenderNormalMapPasses();
    SetViewport(0);
    sgDebugMessage_001604AE(0x37, "SX2UpdateGoo()");
    Mat4 transform(m_viewProj);
    transform.Transpose();
    d->SetTransform(&transform);
    d->SetDepthBias(1.0f);
    Goo_Draw_000F9F57(g_mgGamePointers_002EEC54);
    mgFn_00166215();
    d->SetDepthBias(0.0f);
    d->SetRenderState3C(0);
    d->SetDepthBias(0.0f);
    if (GetRenderList(0x13)->GetCount() > 0) {
        sgDebugMessage_001604AE(0x14D, "Mirror Render");
        d->vf29(0, 0);
        d->SetZEnable(1);
        d->SetZWriteEnable(g_mgCharZWrite_00312670 == 0);
        d->SetBlendMode(0);
        mgRenderTarget* copy = m_2AF60;
        copy->Begin();
        d->Clear(g_mgClearColour_002D6F50, 1.0f, g_mgClearFlags_002AD45C);
        DrawRenderList(0x13);
        copy->End();
        SetViewport(0);
    }
    if (g_mgDepthSorted_002E1210) {
        f32 saved = g_mg_0031267C;
        g_mg_0031267C = g_mgDepthSort_00312768 + g_mgFadeExtra_00312680;
        d->SetTextureAddress(0, 2, 2);
        d->SetTextureAddress(1, 2, 2);
        d->SetZEnable(1);
        d->SetZWriteEnable(0);
        d->SetBlendMode(1);
        sgDebugMessage_001604AE(4, "DepthSorted Render");
        DrawRenderList(0xD);
        SX2Game_UpdateSwooshes();
        g_mg_0031267C = saved;
    }
    sgDebugMessage_001604AE(0xC8, "DrawRenderList() DepthOnly");
    d->SetTexture(0, NULL);
    d->SetTexture(1, NULL);
    d->SetColourWriteMask(0);
    d->SetZWriteEnable(1);
    d->SetZEnable(1);
    DrawRenderList(0xC);
    d->SetColourWriteMask(0xF);
    SetViewport(0);
    sgDebugMessage_001604AE(3, "ProjectedShadow Render");
    DrawRenderList(0x12);
    SetViewport(0);
    d->SetTextureAddress(0, 2, 2);
    f32 saved = g_mg_0031267C;
    g_mg_0031267C = g_mgDepthAdd_002E120C + g_mgFadeExtra_00312680;
    d->SetRenderState39(2);
    d->SetCullMode(0);
    sgDebugMessage_001604AE(0x2A, "AlphaAdditive Render");
    DrawRenderList(0xE);
    d->SetDepthBias(0.0f);
    g_mg_0031267C = saved;
    RenderCodeVision();
    DrawRenderList(0x14);
    d->SetZEnable(0);
    d->SetTexture(0, NULL);
    d->SetTexture(1, NULL);
    d->SetTextureAddress(0, 2, 2);
    d->SetTextureAddress(1, 2, 2);
}

// ---- RenderScene, the bullet trails, the constructor ---------------------------------------
extern s32 g_mgGameState_002EF238;              // 2 = in game (SX2Game.cpp)
PON_REF(0x002EF238, &g_mgGameState_002EF238);
extern f32 g_mgDefaultClear_002EFAE8[4];        // the clear colour without a scene background
PON_REF(0x002EFAE8, &g_mgDefaultClear_002EFAE8);
struct mgDebugSettings {
    u8 m_000[0x1C4];
    s32 wireframe;                              // 0x1C4: the scene is drawn with fill mode 1
};
extern mgDebugSettings* g_mgDebugSettings_002EF594;
PON_REF(0x002EF594, &g_mgDebugSettings_002EF594);
u8 Render_WorldVisible();                       // 0x000A7F44 (RenderFrame.cpp)
PON_REF(0x000A7F44, &Render_WorldVisible);
void mgUserInterface_Render_0016F8C2();         // "UserInterface Render"
PON_REF(0x0016F8C2, &mgUserInterface_Render_0016F8C2);
int mgCount_0016F7E7();                         // returns the word at 0x00353B2C (0x0016F7ED clears it)
PON_REF(0x0016F7E7, &mgCount_0016F7E7);
void Possession_Render();                       // 0x0015ED75 (DisplayEffects.cpp)
PON_REF(0x0015ED75, &Possession_Render);
void BulletTrails_RenderAll();                  // 0x0015EB8F (DisplayEffects.cpp)
PON_REF(0x0015EB8F, &BulletTrails_RenderAll);
void mgEmptyHook_00023ECD();                    // the empty function, called without arguments
PON_REF(0x00023ECD, &mgEmptyHook_00023ECD);
void mgNameObject_00023ECD(void* object, const char* name);   // the same empty function
PON_REF(0x00023ECD, &mgNameObject_00023ECD);

// mgReflectionScene (SG_Shader_Reflection.cpp) as far as this file uses it.
class mgReflectionScene {
public:
    mgReflectionScene();                        // 0x0017573A
    void Render();                              // 0x00175135
    u8 m_00[0x24];
};
PON_SIZE(mgReflectionScene, 0x24);

// The g_mgShared_003126A4 object (sgShader_ParticleVolume_CreateStreaks, SG_Shader_Particle.cpp).
mgSharedObject* mgCreateStreaks_00174E85(int count);
PON_REF(0x00174E85, &mgCreateStreaks_00174E85);
void sgGpu_ResetLabel_00160244();               // "GPU: Unknown" (SG_GraphicsDevice.cpp)
PON_REF(0x00160244, &sgGpu_ResetLabel_00160244);
PON_REF(0x001689F6, &sgRenderList_ProjectedShadow::SetShadowBuffer);
PON_REF(0x00168A00, &sgRenderList_ProjectedShadow::SetTempBuffer);
PON_REF(0x0030BF80, &g_mat4Identity);
extern u32 g_mgNormalCubeSize_002E1224;         // 64
PON_REF(0x002E1224, &g_mgNormalCubeSize_002E1224);

// The bullet trails' object (0xA1C bytes; DisplayEffects.cpp, constructor 0x0015EB9F).
class mgBulletTrails {
public:
    mgBulletTrails();
    u8 m_00[0xA1C];
};
extern mgBulletTrails* g_mgBulletTrails_00326F48;
PON_REF(0x00326F48, &g_mgBulletTrails_00326F48);

// The frame's drawing (vftable slot 4): the device state reset and the clear
// (the scene's background colour), then nothing more while the viewport skips
// frames, outside the game (state 2) or with game pointers bit 0x2000. Without
// a visible world only the user interface; otherwise the drip text update, the
// reflection, the main scene (when the lists 2, 0x11, 7, 9, 0xD, 0xE and
// 0x0016F7E7 have anything), the post effects, the user interface (unless
// 0x0016FCEF), and the letterbox (a tail jump: 0x00158315).
// PON_TEST: conv=thiscall ret=void use=dev seeds=96 poke=0x002EEC5C:{0|0x40200000|0x40200000}
// PON_TEST: poke=0x4020047C:0x40210000 poke=0x4021013C:{0|0x40220000} poke=0x402004C0:{0|0|0|0|3}
// PON_TEST: poke=0x002EF238:{2|2|2|2|2|1} poke=0x002EEC54:0x40500000 poke=0x40500000:{0|0|0|0|0|0|0x2000}
// PON_TEST: stub=0x000A7F44:{1|1|0|1} poke=0x003126A0:0x40700000 poke=0x40700000:0x002AD26C
// PON_TEST: poke=0x4F02B0A4:{0|0x40600000} stub=0x0015F39B:0x40800000 poke=0x40800000:0x40810000
// PON_TEST: poke=0x40810014:0x00157CF1 stub=0x00157CF1:{0|1|-1} stub=0x0016F7E7:{0|2|-9}
// PON_TEST: poke=0x002EF594:0x40900000 poke=0x409001C4:{0|1|1|0|1} stub=0x0016FCEF:{0|1|0}
// PON_TEST: deref=0x00161BB8:0:16
PON_FUNC(0x0015B7F1) void mgDisplayGame::RenderScene() {
    mgDevice* d = g_mgDevice_003282D8;
    g_mg_0031267C = 0.0f;
    sgDebugMessage_001604AE(0x46, "mgDisplayGame::RenderScene()");
    ResetDeviceState();
    mgViewport* vp = g_mgViewport_002EEC5C;
    const f32* colour = g_mgDefaultClear_002EFAE8;
    if (vp != NULL && vp->scene->background != NULL) colour = vp->scene->background->colour;
    d->Clear(colour, 1.0f, g_mgClearFlags_002AD45C);
    SetViewport(0);
    vp = g_mgViewport_002EEC5C;
    if (vp != NULL && vp->skipFrames != 0) {
        vp->skipFrames--;
        return;
    }
    if (g_mgGameState_002EF238 != 2) return;
    if (g_mgGamePointers_002EEC54[1] & 0x20) return;
    if (!Render_WorldVisible()) {
        d->SetZEnable(0);
        d->SetZWriteEnable(0);
        d->SetTextureAddress(0, 0, 0);
        d->SetTextureAddress(1, 0, 0);
        sgDebugMessage_001604AE(0x7D4, "UserInterface Render");
        mgUserInterface_Render_0016F8C2();
        return;
    }
    sgDebugMessage_001604AE(0x52, "Update Drip Text");
    g_mgDripText_003126A0->Update();
    if (m_reflection != NULL) m_reflection->Render();
    sgRenderList* background = GetRenderList(2);
    sgRenderList* list11 = GetRenderList(0x11);
    sgRenderList* list7 = GetRenderList(7);
    sgRenderList* list9 = GetRenderList(9);
    sgRenderList* depthSorted = GetRenderList(0xD);
    sgRenderList* additive = GetRenderList(0xE);
    int count = depthSorted->GetCount();
    count += list9->GetCount();
    count += list7->GetCount();
    count += additive->GetCount();
    count += list11->GetCount();
    count += background->GetCount();
    count += mgCount_0016F7E7();
    d->SetFillMode(g_mgDebugSettings_002EF594->wireframe != 0 ? 1 : 2);
    if (count > 0) RenderMainScene();
    d->SetRenderState3C(0);
    d->SetFillMode(2);
    g_mg_0036775C = 1;
    ApplyDepthOfField();
    g_mg_0036775C = 0;
    UpdateWeather();
    DownsampleFramebufferQuarter();
    Possession_Render();
    mgEmptyHook_00023ECD();
    BulletTrails_RenderAll();
    ApplyGlow();
    ApplyFeedbackMotionBlur();
    ApplyFilmGrain();
    RestoreDeviceState();
    ApplyWarpEffect();
    ApplyColourCorrection();
    mgClearTextures();
    if (!sgFn_0016FCEF()) {
        d->SetZEnable(1);
        d->SetZWriteEnable(0);
        d->SetTextureAddress(0, 0, 0);
        d->SetTextureAddress(1, 0, 0);
        sgDebugMessage_001604AE(0x7D4, "UserInterface Render");
        mgUserInterface_Render_0016F8C2();
    }
    sgDebugMessage_001604AE(0x196, "Blit.Draw() Render");
    DrawLetterbox();
}

// The bullet-trail normal map and the trails' object (line 0x1089).
// PON_TEST: conv=thiscall ret=void stub=0x00046D5B:{0|0x40A00000} stub=0x0015EB9F:0x40A00000
PON_FUNC(0x0015BA9F) void mgDisplayGame::InitBulletTrails() {
    LoadBulletTrailTexture();
    g_mgBulletTrails_00326F48 = new (MG_DISPLAY_FILE, 0x1089) mgBulletTrails;
}

// The render lists by type, the buffers (CreateBuffers, then the depth-of-field
// table, the normalization cube map, the motion blur, code and shadow buffers;
// the code and shadow buffers share the 32-bit half blur buffer's memory), the
// reflection, the drip text, the motion-vector matrices, the streaks, the
// bullet trails and the possession texture; the display becomes 0x003126A8.
// Every allocation names line 0x176.. of this file. The names print the sizes
// the buffers would have at 640x448 (MotionBlurBufferX is created with half its
// printed height; MotionBlurBufferY is only a name: the feedback buffer is X).
// The surfaces: the "surf" fixture's object and two more with its vftable, so
// CreateSurface returns different ones.
// PON_TEST: conv=thiscall ret=ptr use=rtf use=dev execute=0x001101ED poke=0x4F02B060:0x40300000
// PON_TEST: stub=0x001611AB:{0x40300000|0x40320000|0x40330000} poke=0x40320000:0x40310000 poke=0x40330000:0x40310000
// PON_TEST: poke=0x4031000C:0x00157CF1 poke=0x40310010:0x00157CF1 poke=0x40310014:0x00157CF1
// PON_TEST: poke=0x40310018:0x00157CF1 poke=0x4031001C:0x00157CF1 poke=0x40310030:0x00157CF1
// PON_TEST: stub=0x00046D5B:{0x40A00000|0x40A00000|0} stub=0x001578DD:0x40A00000 stub=0x00169B4A:0x40A00000
// PON_TEST: stub=0x001687C0:0x40A00000 stub=0x001578C5:0x40A00000 stub=0x00168D60:0x40A00000
// PON_TEST: stub=0x001660ED:0x40A00000 stub=0x0017573A:0x40A00000 stub=0x0015C59C:0x40A00000
// PON_TEST: stub=0x00174E85:0x40B00000 stub=0x0015F39B:0x40C00000 stub=0x00157CF1:{0|0x1000|0x40000}
PON_FUNC(0x0015BAEA) mgDisplayGame::mgDisplayGame() {
    m_fullScreenEffect = 0;
    m_2AFB0 = NULL;
    m_2AFB4 = NULL;
    m_loadingText = NULL;
    SetRenderList(2, new (MG_DISPLAY_FILE, 0x176) sgRenderList_Background(3000));
    SetRenderList(0xD, new (MG_DISPLAY_FILE, 0x177) sgRenderList_DepthSorted(3000, 1));
    SetRenderList(0xE, new (MG_DISPLAY_FILE, 0x178) sgRenderList(800));
    SetRenderList(4, new (MG_DISPLAY_FILE, 0x179) sgRenderList_Character(700));
    SetRenderList(5, new (MG_DISPLAY_FILE, 0x17A) sgRenderList(1400));
    SetRenderList(6, new (MG_DISPLAY_FILE, 0x17B) sgRenderList(1400));
    SetRenderList(7, new (MG_DISPLAY_FILE, 0x17C) sgRenderList(3000));
    SetRenderList(9, new (MG_DISPLAY_FILE, 0x17D) sgRenderList_Character(700));
    SetRenderList(0xC, new (MG_DISPLAY_FILE, 0x17E) sgRenderList(3700));
    SetRenderList(0, new (MG_DISPLAY_FILE, 0x17F) sgRenderList(100));
    SetRenderList(0xF, new (MG_DISPLAY_FILE, 0x180) sgRenderList(200));
    SetRenderList(0x10, new (MG_DISPLAY_FILE, 0x181) sgRenderList(3000));
    SetRenderList(0x11, new (MG_DISPLAY_FILE, 0x182) sgRenderList(3000));
    SetRenderList(0x13, new (MG_DISPLAY_FILE, 0x183) sgRenderList_DepthSorted(500, 1));
    SetRenderList(0x12, new (MG_DISPLAY_FILE, 0x184) sgRenderList_ProjectedShadow(3000));
    SetRenderList(0xA, new (MG_DISPLAY_FILE, 0x185) sgRenderList(200));

    mgDevice* d = g_mgDevice_003282D8;
    mgRect rect;
    d->GetRenderTarget()->vf01(&rect);
    CreateBuffers();
    int w = 1;
    do w <<= 1; while (w < 0x140);
    int halfW = w / 2;
    int h = 1;
    do h <<= 1; while (h < 0xE0);
    char name[0x200];
    sprintf(name, "GPU: DepthOfFieldMap (%dx%d)", 1, 0x200);
    sgGpu_SetLabel_00160231(name, 0x1B2);
    m_dofTable = (mgDofTexture*)mgTexture_Create_0017000B(1, 0x200, 1, 9, 0);
    sgGpu_SetLabel_00160231("GPU: NormalizationCubeMap", 0x1B9);
    sgGpu_SetCategory_0016025C(9);
    m_normalCube = new (MG_DISPLAY_FILE, 0x1BB) sgNormalizationCubeMap(g_mgNormalCubeSize_002E1224);
    sprintf(name, "GPU: MotionBlurBufferX (%dx%d)", halfW, h);
    sgGpu_SetLabel_00160231(name, 0x1C8);
    sgGpu_SetCategory_0016025C(7);
    m_motionBlur = d->CreateSurface(halfW, h / 2, 0, 0, 1, 0);
    sprintf(name, "GPU: MotionBlurBufferY (%dx%d)", halfW, h);
    sgGpu_SetLabel_00160231(name, 0x1D7);
    m_feedback = m_motionBlur;
    u32 address = m_2AF60->vf05();
    sprintf(name, "GPU: CodeBuffer (%dx%d)", 0x100, 0x100);
    sgGpu_SetLabel_00160231(name, 0x210);
    m_2AF9C = d->CreateSurface(0x100, 0x100, 4, 1, 3, address);
    address += SX3Heap_AlignUp(m_2AF9C->vf04(), 0x80);
    sprintf(name, "GPU: ShadowBuffer (%dx%d)", 0x100, 0x100);
    sgGpu_SetLabel_00160231(name, 0x21D);
    m_shadowBuffer = d->CreateSurface(0x100, 0x100, 4, 1, 1, address);
    sprintf(name, "GPU: TempShadowBuffer (%dx%d)", 0x100, 0x100);
    sgGpu_SetLabel_00160231(name, 0x227);
    m_tempShadowBuffer = d->CreateSurface(0x100, 0x100, 4, 1, 1,
                                          address + SX3Heap_AlignUp(m_shadowBuffer->vf04(), 0x80));
    sgGpu_ResetLabel_00160244();
    sgRenderList_ProjectedShadow* shadows = (sgRenderList_ProjectedShadow*)GetRenderList(0x12);
    shadows->SetShadowBuffer(m_shadowBuffer);
    shadows->SetTempBuffer(m_tempShadowBuffer);
    m_reflection = NULL;
    m_reflection = new (MG_DISPLAY_FILE, 0x242) mgReflectionScene;
    sgGpu_ResetLabel_00160244();
    g_mgDripText_003126A0 = new (MG_DISPLAY_FILE, 0x247) mgDripText;
    mgNameObject_00023ECD(g_mgDripText_003126A0, "mgDripText");
    m_viewProj0 = g_mat4Identity;
    m_viewProj1 = g_mat4Identity;
    g_mgShared_003126A4 = mgCreateStreaks_00174E85(400);
    g_mgShared_003126A4->m_refs++;
    InitBulletTrails();
    LoadPossessionTexture();
    g_mgDisplay_003126A8 = this;
}
