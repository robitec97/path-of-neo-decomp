// MG_Display.h - the game's display of Z:\M3\Code\SG\MG_Display.cpp (0x00157864-0x0015C218):
// mgDisplayGame (RTTI; derives from sgDisplay, SG_Display.cpp), the post effects
// it renders (depth of field, glow, motion blur, film grain, colour correction,
// normal-map passes, code vision) and its two render-list classes.
//
// Class names are original (RTTI); member and method names are descriptive
// (hypotheses) unless a RIMTRACE message names them ("mgDisplayGame::
// LoadLoadingText()", "DisableFullScreenEffectBuffer()", "RenderScene()", ...).
//
// The graphics device and the base classes are other files' classes; this
// header declares views of what MG_Display.cpp uses (virtual calls go through
// the original vftables, so only slot offsets matter).
#pragma once
#include <pon/pon.h>

#include "unknown/VectorMath.h"

// ---- the graphics device (SG_GraphicsDevice.cpp; *0x003282D8) --------------------------
// Slot names follow what sgGraphicsDevice_Xbox (vftable 0x002AD89C) does where
// known; vfNN otherwise.
// A surface / render target (SG surface classes, 0x00169xxx).
class mgRenderTarget {
public:
    virtual void vf00();
    virtual void vf01(void* out);               // 0x04
    virtual void* vf02();                       // 0x08: the D3D surface / texture
    virtual u32 vf03();                         // 0x0C: (D3DTILE pitch)
    virtual u32 vf04();                         // 0x10: (D3DTILE size)
    virtual u32 vf05();                         // 0x14: (D3DTILE memory)
    virtual u32 GetWidth();                     // 0x18
    virtual u32 GetHeight();                    // 0x1C
    virtual void vf08();
    virtual void vf09();
    virtual void Begin();                       // 0x28: render into it
    virtual void End();                         // 0x2C
    virtual void* GetDepthSurface();            // 0x30
    virtual void SetDepthSurface(void* depth);  // 0x34
    virtual void vf0E();                        // 0x38
};

struct mgRect {
    f32 left, top, right, bottom;
};

class mgDevice {
public:
    virtual void vf00();
    // A surface: width, height, depth format (0 none, 4/5 ...), colour format,
    // a flag, and a fixed video address (0 = allocate).
    virtual class mgRenderTarget* CreateSurface(int width, int height, int depth, int format, int flag,
                                                u32 address);   // 1 (0x04)
    virtual void SetColourWriteMask(u32 mask);                  // 2 (0x08): 0xF = all
    virtual void SetCullMode(int mode);                         // 3 (0x0C)
    virtual void SetDepthBias(f32 bias);                        // 4 (0x10)
    virtual void SetRenderState39(int value);                   // 5 (0x14): state 0x39 through 0x00160A6F
    virtual void SetZWriteEnable(u8 enable);                    // 6 (0x18)
    virtual void SetZEnable(u8 enable);                         // 7 (0x1C)
    virtual void SetFillMode(int mode);                         // 8 (0x20): 1 wireframe, 2 solid
    virtual void SetBlendMode(int mode);                        // 9 (0x24)
    virtual void SetRenderState3C(u8 value);                    // 10 (0x28): D3D render state 0x3C
    virtual void SetRenderState3D(f32 value);                   // 11 (0x2C): state 0x3D = value * 255
    virtual void SetRenderState3A(int value);                   // 12 (0x30): state 0x3A through 0x00160A6F
    virtual void vf0D();
    virtual void vf0E();
    virtual void vf0F();
    virtual void vf10();
    virtual void vf11();
    virtual void vf12();
    virtual void vf13();
    virtual void vf14();
    virtual void vf15();
    virtual void vf16();
    virtual void SetStateCaching(u8 on);                        // 23 (0x5C): +0x2AD
    virtual void SetStencilEnable(u8 value);                    // 24 (0x60): state 0x90
    virtual void SetRenderState46(int func);                    // 25 (0x64): state 0x46 through 0x00160A6F
    virtual void SetRenderState48(int value);                   // 26 (0x68): state 0x48
    virtual void SetRenderState45(int op);                      // 27 (0x6C): state 0x45 through 0x00160C7C
    virtual void SetRenderState91(int op);                      // 28 (0x70)
    virtual void SetRenderState47(int value);                   // 29 (0x74): state 0x47
    virtual void SetRenderState48b(int value);                  // 30 (0x78): = slot 26
    virtual void SetRenderState44(int op);                      // 31 (0x7C): state 0x44 through 0x00160C7C
    virtual void SetVertexShader(u32 handle, int constants);    // 32 (0x80)
    virtual void vf21();
    virtual void vf22();
    virtual void vf23();
    virtual void vf24();
    virtual void vf25();
    virtual void SetTextureAddress(int stage, int u, int v);   // 38 (0x98)
    virtual void SetTextureFilter(int stage, int mode);         // 39 (0x9C)
    virtual void SetTextureStageFloat(int stage, f32 value);    // 40 (0xA0): stage state 6
    virtual void vf29(int a, int b);                            // 41 (0xA4)
    virtual void SetTexture(int stage, void* texture);          // 42 (0xA8)
    virtual void vf2B();
    virtual void vf2C();
    virtual void vf2D();
    virtual void vf2E();
    virtual void Clear(const f32* colour, f32 depth, u32 flags);   // 47 (0xBC)
    virtual void vf30();
    virtual void SetViewport(const mgRect* rect);              // 49 (0xC4)
    virtual void vf32();
    virtual void SetTransform(const Mat4* matrix);              // 51 (0xCC)
    virtual void vf34();
    virtual void vf35(u8 on);                                   // 53 (0xD4)
    virtual void vf36();
    virtual mgRenderTarget* GetRenderTarget();                  // 55 (0xDC)
    virtual void vf38();
    virtual void BeginScene();                                  // 57 (0xE4)
    virtual void EndScene();                                    // 58 (0xE8)
    virtual void vf3B();
    virtual void vf3C();
    virtual void DrawVerticesUP(int type, const void* vertices, int count, int a4);   // 61 (0xF4)
};

extern mgDevice* g_mgDevice_003282D8;

// ---- render lists (sgRenderList: SG_RenderList code at 0x001687C0..) ---------------------
class sgRenderList {
public:
    sgRenderList(int capacity);                                 // 0x001687C0 (another file)
    virtual ~sgRenderList();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual int GetCount();                                     // 5 (0x14): +0xC
    u8 m_04[0x14 - 0x04];
};

class sgRenderList_Character : public sgRenderList {
public:
    sgRenderList_Character(int capacity);                       // 0x001578C5
    virtual ~sgRenderList_Character();                          // 0x00158F5F (deleting 0x00158F64)
};

class sgRenderList_Background : public sgRenderList {
public:
    sgRenderList_Background(int capacity);                      // 0x001578DD
};

// Render lists of the SG render-list file (RTTI names; constructors there).
class sgRenderList_DepthSorted : public sgRenderList {
public:
    sgRenderList_DepthSorted(int capacity, u8 flag);            // 0x00169B4A (vftable 0x002ADE80)
    u8 m_14[0x30 - 0x14];
};
PON_SIZE(sgRenderList_DepthSorted, 0x30);

class sgRenderList_ProjectedShadow : public sgRenderList {
public:
    sgRenderList_ProjectedShadow(int capacity);                 // 0x00168D60 (vftable 0x002ADE30)
    void SetShadowBuffer(class mgRenderTarget* buffer);         // 0x001689F6: +0x14
    void SetTempBuffer(class mgRenderTarget* buffer);           // 0x00168A00: +0x18
    u8 m_14[0x8124 - 0x14];
};
PON_SIZE(sgRenderList_ProjectedShadow, 0x8124);

// ---- the XDK's xgraphics.h Swizzler (an out-of-line copy of the inline constructor) ------
struct Swizzler {
    u32 m_width, m_height, m_depth;     // 0x00
    u32 m_maskU, m_maskV, m_maskW;      // 0x0C: the bits of each coordinate in a swizzled offset
    u32 m_u, m_v, m_w;                  // 0x18
    // (Not compiled as a constructor here: it returns the last bit, not this.)
    void Set(u32 width, u32 height, u32 depth);                 // 0x00157864
    // The xgraphics.h inline helpers.
    void SetU(u32 u) { m_u = u; }
    void SetV(u32 v) { m_v = v; }
    void IncU() { m_u = (m_u - m_maskU) & m_maskU; }
    void IncV() { m_v = (m_v - m_maskV) & m_maskV; }
    u32 Get2D() const { return m_u | m_v; }
};
PON_SIZE(Swizzler, 0x24);

// ---- a reference-counted object (suSharedObject; the release is an inline
// header function emitted here) ----------------------------------------------------------
class mgSharedObject {
public:
    virtual ~mgSharedObject();
    s32 m_refs;                         // 0x04
    s32 Release();                                              // 0x001578F5
};

// A texture as far as the film grain reads it.
struct mgGrainTexture {
    void* vptr;
    u32 width;                          // 0x04
};

// ---- sgDisplay (SG_Display.cpp) as seen from here ---------------------------------------
struct mgRenderListSlot {
    sgRenderList* list;                 // 0x00
    u8 enabled;                         // 0x04
    u8 m_05[3];
};

class sgDisplay {
public:
    sgDisplay();                                                // 0x0015F1D2
    virtual ~sgDisplay();                                       // 0x0015F3F0 (out of line)
    virtual void Update();                                      // 1: 0x0015F42B
    virtual void vf02();                                        // 2: 0x0015F2A0
    virtual void vf03();                                        // 3: 0x0015F298
    virtual void RenderScene();                                 // 4

    void SetRenderList(int type, sgRenderList* list);           // 0x0015F378
    void DrawRenderList(int type);                              // 0x0015F3B2
    sgRenderList* GetRenderList(int type);                      // 0x0015F39B

    mgRenderListSlot m_lists[0x19];     // 0x00004
    u8 m_000CC[0x2AED4 - 0xCC];
    Mat4 m_viewProj;                    // 0x2AED4: (hypothesis) the frame's view-projection
    u8 m_2AF14[0x2AF54 - 0x2AF14];
    void* m_camera;                     // 0x2AF54
};
PON_OFFSET(sgDisplay, m_viewProj, 0x2AED4);
PON_OFFSET(sgDisplay, m_camera, 0x2AF54);

// ---- mgDisplayGame (vftable 0x002ACDBC, 0x2B060 bytes) -----------------------------------
class mgDisplayGame : public sgDisplay {
public:
    mgDisplayGame();                                            // 0x0015BAEA
    virtual ~mgDisplayGame();                                   // 0x001592D2 (deleting 0x0015B274)
    virtual void Update();                                      // 1: 0x00157BCA
    virtual void vf03();                                        // 3: 0x00159438 (the frame)
    virtual void RenderScene();                                 // 4: 0x0015B7F1

    void SetViewport(u8 fullScreen);                            // 0x00157966
    void ResetDeviceState();                                    // 0x00157C1C
    void EnableFullScreenEffectBuffer();                        // 0x00157AF4
    void DisableFullScreenEffectBuffer();                       // 0x00157B98
    void* Get2AF60();                                           // 0x00157CF1
    void* GetNormalizationCube();                               // 0x00157CF8
    void BuildNormalizationCubeMap();                           // 0x00157D09
    void RenderNormalMapPasses();                               // 0x00157D19
    void DownsampleFramebufferQuarter();                        // 0x0015802C
    void ClearBuffer2AF9C();                                    // 0x0015875F
    void RestartLoadingScreen();                                // 0x001587C2
    void RenderLoadingScreen();                                 // 0x001587CA
    void ApplyColourCorrection();                               // 0x00158125
    void DrawLetterbox();                                       // 0x00158315
    void ApplyFilmGrain();                                      // 0x00158462
    void RestoreDeviceState();                                  // 0x00158709
    void* Get2AFB0Surface();                                    // 0x00158CC1
    void* Get2AFB4Surface();                                    // 0x00158CD8
    void LoadLoadingText();                                     // 0x00158DD3
    void CreateBuffers();                                       // 0x00159006
    void UpdateEffects();                                       // 0x001593E3
    void BuildDepthOfFieldTable();                              // 0x001594D0
    void RenderCodeVision();                                    // 0x00159734
    void ApplyDepthOfField();                                   // 0x00159B7E
    void ApplyGlow();                                           // 0x00159F33
    void DrawParticleVolumes(const Vec3* centre, int count);    // 0x0015A4A3
    void UpdateWeather();                                       // 0x0015A59B
    void ApplyFeedbackMotionBlur();                             // 0x0015A5AC
    void ApplyWarpEffect();                                     // 0x0015AAA7
    mgRenderTarget* LoadNormalMap(const char* name, int levels, u8 compress);   // 0x0015B108
    void LoadPossessionTexture();                               // 0x0015B77B
    void LoadBulletTrailTexture();                              // 0x0015B7B6
    void RenderMainScene();                                     // 0x0015B290
    void InitBulletTrails();                                    // 0x0015BA9F

    mgRenderTarget* m_feedback;         // 0x2AF58: the motion-blur feedback buffer (= m_motionBlur)
    mgRenderTarget* m_blurHalf;         // 0x2AF5C: "BlurBufferHalf"
    mgRenderTarget* m_2AF60;            // 0x2AF60: "BlurBufferHalf 32bit" (the frame buffer copy)
    mgRenderTarget* m_blurQuarter;      // 0x2AF64: "BlurBufferQuarter"
    void* m_2AF68;                      // 0x2AF68
    void* m_2AF6C;                      // 0x2AF6C: the frame buffer's depth surface (wrapped)
    mgRenderTarget* m_2AF70;            // 0x2AF70: "DepthBufferQuarter" (wrapped)
    u32 m_tile[6];                      // 0x2AF74: D3DTILE of the full-screen effect buffer
    u8 m_fullScreenEffect;              // 0x2AF8C: the full-screen effect buffer's tile is set
    u8 m_2AF8D[0x2AF90 - 0x2AF8D];
    struct mgDofTexture* m_dofTable;    // 0x2AF90: the depth -> blur lookup (a 1D texture)
    class sgNormalizationCubeMap* m_normalCube;   // 0x2AF94: "GPU: NormalizationCubeMap"
    mgRenderTarget* m_motionBlur;       // 0x2AF98: "MotionBlurBufferX" (half width, quarter height)
    mgRenderTarget* m_2AF9C;            // 0x2AF9C: "CodeBuffer" (256x256)
    mgRenderTarget* m_effectBuffer;     // 0x2AFA0
    class mgReflectionScene* m_reflection;   // 0x2AFA4 (SG_Shader_Reflection.cpp)
    mgRenderTarget* m_shadowBuffer;     // 0x2AFA8: "ShadowBuffer" (256x256, list 0x12)
    mgRenderTarget* m_tempShadowBuffer; // 0x2AFAC: "TempShadowBuffer"
    mgRenderTarget* m_2AFB0;            // 0x2AFB0: the bullet-trail normal map
    mgRenderTarget* m_2AFB4;            // 0x2AFB4: the possession normal map
    struct mgGrainTexture* m_grain[8];  // 0x2AFB8: the film grain textures (7 used)
    Mat4 m_viewProj1;                   // 0x2AFD8: this frame's (for the motion vectors)
    Mat4 m_viewProj0;                   // 0x2B018: last frame's
    u8 m_2B058[0x2B05C - 0x2B058];
    class mgTexture* m_loadingText;     // 0x2B05C: "xbox_loading_<language>.tga"

};
PON_OFFSET(mgDisplayGame, m_2AF60, 0x2AF60);
PON_OFFSET(mgDisplayGame, m_tile, 0x2AF74);
PON_OFFSET(mgDisplayGame, m_fullScreenEffect, 0x2AF8C);
PON_OFFSET(mgDisplayGame, m_effectBuffer, 0x2AFA0);
PON_OFFSET(mgDisplayGame, m_viewProj1, 0x2AFD8);
PON_OFFSET(mgDisplayGame, m_viewProj0, 0x2B018);
PON_SIZE(mgDisplayGame, 0x2B060);
