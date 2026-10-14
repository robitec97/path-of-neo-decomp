// SG_GraphicsDevice.h - the graphics device of Z:\M3\Code\SG\SG_GraphicsDevice.cpp
// (0x00160213-0x00160880) and its Xbox implementation
// Z:\M3\Code\Matrix\xbox\Code\Graphics\SG_GraphicsDevice_Xbox.cpp (0x00160881-0x00162CCA).
//
// Class names are original (RTTI): sgGraphicsDevice (base suNonCopyable, vftable
// 0x002AD634, 64 slots, 0x80 bytes) and sgGraphicsDevice_Xbox (vftable
// 0x002AD89C, 0x2CC bytes: `new` in sgGraphicsDevice::Create). The only method
// name with evidence is TraceDiagnostics (its RIMTRACE text) and
// SetPixelBlendMode (the Xbox warning text); every other slot, field and
// function name is descriptive, from what the Xbox implementation does
// (hypotheses). Slots without code of their own in the base are _purecall
// (0x001FA474) or folded tiny bodies of other files (noted per slot).
//
// Do not include this header together with SG/Shaders/SG_ShaderDevice.h (an
// older partial view of the same class used by the shader files).
#pragma once
#include <pon/pon.h>

#include <xbox/xboxkrnl.h>

#include "SG/Shaders/SG_Shader.h"
#include "unknown/VectorMath.h"

class sgTexture;
class sgRenderSurface;
struct sgVertexElement;
class sgVertexBuffer;
class sgIndexBuffer;
// An RGBA colour of floats (RimTrace.cpp's ColourF; PackARGB 0x00117251 clamps
// and packs it as 0xAARRGGBB).
struct ColourF {
    f32 r, g, b, a;
    u32 PackARGB() const;
};

// A rectangle (left, top, right, bottom), e.g. the viewport (device +0xA4).
struct sgRect {
    f32 left, top, right, bottom;
};
PON_SIZE(sgRect, 0x10);

// ---- the device's depth ranges (5 at +0x04) ----------------------------------------------
// Each range is a slice of the depth buffer: `allocation` is its share, near
// and far its view-space planes; the clip values are what the Xbox device last
// gave D3DDevice_SetDepthClipPlanes for it (TraceDiagnostics prints them all).
// Its constructor (0x00160213, all zero) is passed to the vector constructor
// iterator, so it is written as a free __thiscall function.
struct sgDepthRange {
    f32 m_near;              // 0x00
    f32 m_far;               // 0x04
    f32 m_allocation;        // 0x08
    f32 m_clipNear;          // 0x0C
    f32 m_clipFar;           // 0x10
};
PON_SIZE(sgDepthRange, 0x14);
sgDepthRange* __thiscall sgDepthRange_Construct(sgDepthRange* self);   // 0x00160213

// ---- sgGraphicsDevice ---------------------------------------------------------------------
// Primitive types of the draw slots: 0 fan, 1 triangle list, 2 strip, 3 line
// list, 4 line strip, 5 quad list. Comparison functions: 0 never, 1 less,
// 2 less-equal, 3 equal, 4 not-equal, 5 greater-equal, 6 greater, 7 always.
// Stencil operations: 0 keep, 1 zero, 2 replace, 3 incr-sat, 4 decr-sat,
// 5 invert, 6 incr, 7 decr.
class sgGraphicsDevice : public suNonCopyable {
public:
    sgGraphicsDevice();                                                  // 0x001604B3
    // 0x001602CC; deleting destructor 0x0016052C.
    virtual ~sgGraphicsDevice();                                         // 0
    // Slots 1-7, 9-12, 24-43, 47-50, 52, 54, 55, 59 and 62 are pure in the base
    // (_purecall). They are declared non-pure (and never defined): clang turns the
    // deleting destructor of an abstract class into a trap.
    virtual sgRenderSurface* CreateRenderTarget(u32 width, u32 height, u32 format, u32 formatFlags,
                                                u32 mipLevels, void* data);   // 1
    virtual void SetColourWriteMask(u32 mask);                           // 2: bits 0-3 red, green, blue, alpha
    virtual void SetCullMode(int mode);                                  // 3: 0 none, 1 cw, 2 ccw
    virtual void SetDepthBias(f32 bias);                                 // 4
    virtual void SetZFunc(int cmp);                                      // 5
    virtual void SetZWriteEnable(u8 enable);                             // 6
    virtual void SetZEnable(u8 enable);                                  // 7
    virtual void SetFillMode(int mode) {}                                // 8: base 0x0016F10B (empty); 0 point, 1 line, 2 solid
    virtual void SetBlendMode(int mode);                                 // 9 ("SetPixelBlendMode")
    virtual void SetAlphaTestEnable(u8 enable);                          // 10
    virtual void SetAlphaRef(f32 ref);                                   // 11: 0..1
    virtual void SetAlphaFunc(int cmp);                                  // 12
    virtual void SetLineWidth(f32 width) {}                              // 13: base 0x0016F10B (empty)
    // Slots 14-22: getters with constant results in the base (hypothesis: in the
    // order blend mode, colour write mask, cull mode, fill mode, depth bias, z
    // function, z write, z enable, line width; only the fill mode is overridden).
    virtual int GetBlendMode() { return 0; }                             // 14: 0x000187A3 (folded)
    virtual u32 GetColourWriteMask();                                    // 15: 0x001604A3 (0xF)
    virtual int GetCullMode() { return 0; }                              // 16: 0x000187A3 (folded)
    virtual int GetFillMode() { return 2; }                              // 17: base 0x000D778F (folded)
    virtual f32 GetDepthBias();                                          // 18: 0x001604A7 (0.0)
    virtual int GetZFunc() { return 2; }                                 // 19: 0x000D778F (folded)
    virtual u8 GetZWriteEnable() { return 0; }                           // 20: 0x00018760 (folded)
    virtual u8 GetZEnable() { return 0; }                                // 21: 0x00018760 (folded)
    virtual f32 GetLineWidth() { return 1.0f; }                          // 22: 0x0004F809 (folded)
    virtual void SetStateCaching(u8 enable) {}                           // 23: base 0x0016F10B (empty)
    virtual void SetStencilEnable(u8 enable);                            // 24
    virtual void SetStencilFunc(int cmp);                                // 25
    virtual void SetStencilMask(u32 mask);                               // 26
    virtual void SetStencilPassOp(int op);                               // 27
    virtual void SetStencilFailOp(int op);                               // 28
    virtual void SetStencilRef(u32 ref);                                 // 29
    virtual void SetStencilWriteMask(u32 mask);                          // 30 (the Xbox body is slot 26's)
    virtual void SetStencilZFailOp(int op);                              // 31
    virtual void SetShader(u32 id, int unused);                          // 32: a program of the shader manager
    virtual u32 GetShader();                                             // 33: Xbox 0x0010CFA7 (folded: +0xB4)
    virtual sgShader* GetShaderObject(u32 id);                           // 34
    // `count` 4-float registers; register numbers as the XDK's (-96..95).
    virtual void SetVertexShaderConstant(int reg, const void* data, int count);   // 35
    virtual void SetPixelShaderConstant(int reg, const void* data, int count);    // 36
    virtual void SetStreamSource(int stream, sgVertexBuffer* buffer);    // 37
    virtual void SetTextureAddress(int stage, int u, int v);            // 38: 0 clamp, 1 mirror, else wrap
    virtual void SetTextureFilter(int stage, int mode);                  // 39: 0 point, 1 linear
    virtual void SetMipMapLodBias(int stage, f32 bias);                  // 40
    virtual void SetMaxMipLevel(int stage, u32 level);                   // 41
    virtual void SetTexture(int stage, sgTexture* texture);              // 42: NULL = the null texture
    virtual sgTexture* GetTexture(int stage);                            // 43
    virtual void GetTextureAddress(int stage, int* u, int* v) {}         // 44: 0x0016F108 (empty; hypothesis)
    virtual int GetTextureFilter(int stage);                             // 45: 0x00160494 (1; hypothesis)
    virtual f32 GetMipMapLodBias(int stage);                             // 46: 0x0016049A (0.0; hypothesis)
    virtual void Clear(const ColourF* colour, f32 depth, u32 flags);    // 47: 1 colour, 2 depth, 4 stencil
    // Returns the rectangle by value: the hidden result pointer is explicit here
    // (the Xbox body passes it to an out-of-line Vec4 copy).
    virtual sgRect* GetViewport(sgRect* ret);                            // 48
    virtual void SetViewport(const sgRect* rect);                        // 49
    virtual void SetTransform(int type, const Mat4* m);                  // 50: 0 world, 1 view, 2 projection
    virtual void SetWorldViewProjection(const Mat4* m) {}                // 51: base 0x0016F10B (empty)
    virtual Mat4* GetWorldViewProjection();                              // 52
    virtual void SetDepthRange(int index);                               // 53: 0x00160861
    virtual void SetRenderTarget(sgRenderSurface* target);               // 54
    virtual sgRenderSurface* GetRenderTarget();                          // 55
    virtual void ResetRenderTarget() {}                                  // 56: base 0x00023ECD (empty)
    virtual void BeginScene();                                           // 57: 0x001602DA
    virtual void EndScene();                                             // 58: 0x001602F0
    virtual void DrawPrimitive(int type, sgVertexBuffer* buffer, int count, int unused);   // 59
    virtual void vf3C(int a, int b, int c, int d) {}                     // 60: 0x0016F10E (empty)
    virtual void DrawPrimitiveUP(int type, const void* vertices, int count, int stride) {}  // 61: base 0x0016F10E
    virtual void DrawIndexedPrimitive(sgVertexBuffer* buffer, sgIndexBuffer* indices, int a, int b);   // 62
    virtual void TraceDiagnostics();                                     // 63: 0x001603BC

    // Non-virtual (SG_GraphicsDevice.cpp).
    static void Create();                                                // 0x00160548
    void SetDepthRangeParams(int index, f32 allocation, f32 nearZ, f32 farZ);   // 0x001602F5
    void GetDepthRangeTransform(int index, f32* scale, f32* offset);     // 0x00160323
    void GetClipRange(f32* nearZ, f32* farZ);                            // 0x001603A7
    void DrawQuad(const f32* a, const f32* b, const ColourF* colour, f32 u0, f32 v0, f32 u1,
                  f32 v1);                                                // 0x001606F6
    static void DrawFullScreenTriangle(const f32* a, const f32* b, const ColourF* colour, f32 u0, f32 v0,
                                       f32 u1, f32 v1);                  // 0x001605FD

    sgDepthRange m_depthRanges[5];   // 0x04
    int m_depthRange;                // 0x68: current range
    f32 m_depthScale;                // 0x6C: 16777215.0 (24-bit depth)
    f32 m_near;                      // 0x70: current range's near / far
    f32 m_far;                       // 0x74
    u8 m_inScene;                    // 0x78: between BeginScene and EndScene
    u8 m_79;                         // 0x79: set to 1 by the constructor (not read here)
    u8 m_7A[2];
    int m_quadStride;                // 0x7C: DrawQuad's last DrawPrimitiveUP argument (0; hypothesis)

    static u8 s_traceDiagnostics;    // 0x003282C0: BeginScene runs TraceDiagnostics once
    static sgGraphicsDevice* s_instance;   // 0x003282D8
};
PON_SIZE(sgGraphicsDevice, 0x80);
PON_OFFSET(sgGraphicsDevice, m_depthRanges, 0x04);
PON_OFFSET(sgGraphicsDevice, m_depthRange, 0x68);
PON_OFFSET(sgGraphicsDevice, m_inScene, 0x78);
PON_OFFSET(sgGraphicsDevice, m_quadStride, 0x7C);

// The quad vertex of DrawQuad (DrawPrimitiveUP stride 0x18).
struct sgQuadVertex {
    f32 x, y, z;
    u32 colour;
    f32 u, v;
};
PON_SIZE(sgQuadVertex, 0x18);

// ---- GPU memory bookkeeping (SG_GraphicsDevice.cpp, cdecl) ---------------------------------
// A label (and source line) for the next video-memory allocation, a region of
// the video heap ("category": 1 frame buffer, 2 back buffer, 3 depth buffer;
// sizes at 0x002E1420) and the heap itself. Texture creation (0x0017044B) reads them.
void sgGpu_SetLabel(const char* label, int line);                       // 0x00160231
void sgGpu_ResetLabel();                                                 // 0x00160244: "GPU: Unknown"
const char* sgGpu_GetLabel();                                            // 0x00160256
void sgGpu_SetCategory(int category);                                    // 0x0016025C
int sgGpu_GetCategory();                                                 // 0x00160266
void sgGpu_SetHeap(u32 base, u32 size);                                  // 0x0016026C
u32 sgGpu_GetHeapEnd();                                                  // 0x0016027F
u32 sgGpu_GetRegionOffset(int region);                                   // 0x0016028D
u32 sgGpu_TakeRegionAddress(int region);                                 // 0x001602A6
// Constants of SG_GraphicsDevice.cpp read by the Xbox file (.rdata 0x002AD458-0x002AD467).
extern const u32 g_sgQuadVertexFormat;   // 0x61: position, colour, one texture coordinate (not read; hypothesis)
extern const u32 g_sgClearAll;           // 7: colour, z and stencil
extern const u32 g_sgClearDepthStencil;  // 6: z and stencil (MG_Display.cpp)
extern const u32 g_sgQuadVertexStride;   // 0x18

// A forwarder to the folded empty function 0x00023ECD (a debug marker; it takes
// (int, const char*) at its call sites, e.g. (1, "SwapBackBuffer")).
void sgGpu_Marker(int id, const char* text);                             // 0x001604AE

// ---- sgGraphicsDevice_Xbox ----------------------------------------------------------------------
// std::vector<sgShader*> (Dinkumware VC7.1 layout, as SG_Shader.h's
// ShaderRecordVector; members without an EH frame are the folded shared instances).
struct sgShaderPtrIter {
    sgShader** m_ptr;
};
struct sgShaderPtrConstIter {
    sgShader* const* m_ptr;
};
struct sgShaderPtrVector {
    DkAllocator m_alval;
    sgShader** m_first;    // 0x04
    sgShader** m_last;     // 0x08
    sgShader** m_end;      // 0x0C
    sgShaderPtrVector() : m_first(0), m_last(0), m_end(0) {}
    ~sgShaderPtrVector() { _Tidy(); }
    static u32 max_size() { return 0x3FFFFFFF; }
    sgShaderPtrIter end() { sgShaderPtrIter it = {m_last}; return it; }
    u32 size() const;                                                    // 0x0015E4FC (shared instance)
    u32 capacity() const;                                                // 0x00171A00 (shared instance)
    void reserve(u32 count);                                             // 0x00162A55
    void push_back(sgShader* const& value);                              // 0x00162B31
    sgShaderPtrIter* insert(sgShaderPtrIter* ret, sgShaderPtrIter where, sgShader* const& value);   // 0x00162AF4
    void _Insert_n(sgShaderPtrIter where, u32 count, sgShader* const& value);   // 0x001628DB
    sgShader** _Ufill(sgShader** ptr, u32 count, sgShader* const& value);     // 0x00115E2E (shared)
    void _Tidy();                                                        // 0x0011608C (shared)
    void _Xlen() const;                                                  // 0x0016289B
};
PON_SIZE(sgShaderPtrVector, 0x10);

// D3DTILE (XDK).
struct sgD3DTile {
    u32 flags;             // 0x00
    u32 memory;            // 0x04
    u32 size;              // 0x08
    u32 pitch;             // 0x0C
    u32 zStartTag;         // 0x10
    u32 zOffset;           // 0x14
};
PON_SIZE(sgD3DTile, 0x18);

// D3DPRESENT_PARAMETERS (XDK).
struct sgD3DPresentParameters {
    u32 backBufferWidth;           // 0x00
    u32 backBufferHeight;          // 0x04
    u32 backBufferFormat;          // 0x08
    u32 backBufferCount;           // 0x0C
    u32 multiSampleType;           // 0x10
    u32 swapEffect;                // 0x14
    void* deviceWindow;            // 0x18
    u32 windowed;                  // 0x1C
    u32 enableAutoDepthStencil;    // 0x20
    u32 autoDepthStencilFormat;    // 0x24
    u32 flags;                     // 0x28
    u32 refreshRate;               // 0x2C
    u32 presentationInterval;      // 0x30
    void* bufferSurfaces[3];       // 0x34
    void* depthStencilSurface;     // 0x40
};
PON_SIZE(sgD3DPresentParameters, 0x44);

class sgGraphicsDevice_Xbox : public sgGraphicsDevice {
public:
    sgGraphicsDevice_Xbox();                                             // 0x00162C3E
    virtual ~sgGraphicsDevice_Xbox();                                    // 0: 0x0016282B (deleting 0x0016287F)
    virtual sgRenderSurface* CreateRenderTarget(u32 width, u32 height, u32 format, u32 formatFlags,
                                                u32 mipLevels, void* data) override;   // 1: 0x001611AB
    virtual void SetColourWriteMask(u32 mask) override;                           // 2: 0x00160A21
    virtual void SetCullMode(int mode) override;                                  // 3: 0x001609D8
    virtual void SetDepthBias(f32 bias) override;                                 // 4: 0x00161B1A
    virtual void SetZFunc(int cmp) override;                                      // 5: 0x00160ACB
    virtual void SetZWriteEnable(u8 enable) override;                             // 6: 0x00160D56
    virtual void SetZEnable(u8 enable) override;                                  // 7: 0x00160D81
    virtual void SetFillMode(int mode) override;                                  // 8: 0x00160DC0
    virtual void SetBlendMode(int mode) override;                                 // 9: 0x00160B3D
    virtual void SetAlphaTestEnable(u8 enable) override;                          // 10: 0x00160AFA
    virtual void SetAlphaRef(f32 ref) override;                                   // 11: 0x00160B0A
    virtual void SetAlphaFunc(int cmp) override;                                  // 12: 0x00160B29
    virtual void SetLineWidth(f32 width) override;                                // 13: 0x00160C5E
    virtual int GetFillMode() override;                                           // 17: 0x00160DED
    virtual void SetStateCaching(u8 enable) override;                             // 23: 0x00160C6F
    virtual void SetStencilEnable(u8 enable) override;                            // 24: 0x00160CD4
    virtual void SetStencilFunc(int cmp) override;                                // 25: 0x00160D03
    virtual void SetStencilMask(u32 mask) override;                               // 26 and 30: 0x00160CE7
    virtual void SetStencilPassOp(int op) override;                               // 27: 0x00160D17
    virtual void SetStencilFailOp(int op) override;                               // 28: 0x00160D2B
    virtual void SetStencilRef(u32 ref) override;                                 // 29: 0x00160CF5
    virtual void SetStencilZFailOp(int op) override;                              // 31: 0x00160D42
    virtual void SetShader(u32 id, int unused) override;                          // 32: 0x00161B74
    virtual u32 GetShader() override { return m_shaderId; }                       // 33: 0x0010CFA7 (folded)
    virtual sgShader* GetShaderObject(u32 id) override;                           // 34: 0x00162819
    virtual void SetVertexShaderConstant(int reg, const void* data, int count) override;   // 35: 0x00160E3F
    virtual void SetPixelShaderConstant(int reg, const void* data, int count) override;    // 36: 0x00160E67
    virtual void SetStreamSource(int stream, sgVertexBuffer* buffer) override;    // 37: 0x00161DBC
    virtual void SetTextureAddress(int stage, int u, int v) override;            // 38: 0x00160ED1
    virtual void SetTextureFilter(int stage, int mode) override;                  // 39: 0x00160F72
    virtual void SetMipMapLodBias(int stage, f32 bias) override;                  // 40: 0x00160FC9
    virtual void SetMaxMipLevel(int stage, u32 level) override;                   // 41: 0x00160FDB
    virtual void SetTexture(int stage, sgTexture* texture) override;              // 42: 0x00160E8C
    virtual sgTexture* GetTexture(int stage) override;                            // 43: 0x00160EC3
    virtual void Clear(const ColourF* colour, f32 depth, u32 flags) override;    // 47: 0x00161BB8
    virtual sgRect* GetViewport(sgRect* ret) override;                            // 48: 0x00161C05
    virtual void SetViewport(const sgRect* rect) override;                        // 49: 0x00161D01
    virtual void SetTransform(int type, const Mat4* m) override;                  // 50: 0x00162150
    virtual void SetWorldViewProjection(const Mat4* m) override;                  // 51: 0x00161D1E
    virtual Mat4* GetWorldViewProjection() override;                              // 52: 0x00162878
    virtual void SetDepthRange(int index) override;                               // 53: 0x00161180
    virtual void SetRenderTarget(sgRenderSurface* target) override;               // 54: 0x001620F0
    virtual sgRenderSurface* GetRenderTarget() override;                          // 55: 0x0016094E
    virtual void ResetRenderTarget() override;                                    // 56: 0x00160955
    virtual void BeginScene() override;                                           // 57: 0x00161A4F
    virtual void EndScene() override;                                             // 58: 0x001609C1
    virtual void DrawPrimitive(int type, sgVertexBuffer* buffer, int count, int unused) override;   // 59: 0x00161F46
    virtual void DrawPrimitiveUP(int type, const void* vertices, int count, int stride) override;   // 61: 0x00161E8A
    virtual void DrawIndexedPrimitive(sgVertexBuffer* buffer, sgIndexBuffer* indices, int a, int b) override;   // 62: 0x00161E13

    // Non-virtual.
    void Initialise();                                       // 0x00162BFE
    void Init();                                             // 0x0016218C: video heap, D3D device, buffers
    void InitShaders();                                      // 0x00162B71
    void Shutdown();                                         // 0x001627CC
    void ReleaseShaders();                                   // 0x00162791
    void SetDefaultStates();                                 // 0x001613C5
    void SetDefaultShaderConstants();                        // 0x001614C2
    void ResetStreamsAndTextures();                          // 0x00160964
    void ApplyDepthRange();                                  // 0x00160FED
    void UpdateViewport();                                   // 0x00161C18
    void UpdateWorldViewProjection();                        // 0x00161D3B
    void UploadWorldViewProjection();                        // 0x00161197
    void SetPixelShader(u32 handle);                         // 0x00160E08
    void SetScreenShader(u8 enable);                         // 0x00160E6C
    void LoadVertexShader(const void* declaration);         // 0x00161D7A
    void SwapBackBuffer();                                   // 0x00161208
    sgVertexElement* GetFVFDeclaration(u32 fvf);             // 0x00162035 (does not use `this`)
    void CreateNullTexture();                                // 0x00161FF9
    void UnbindTextures();                                   // 0x00162090

    sgShaderPtrVector m_shaders;     // 0x80: sgShader objects by program id
    sgTexture* m_textures[4];        // 0x90: bound per stage
    sgTexture* m_nullTexture;        // 0xA0: 4x4 white
    sgRect m_viewport;               // 0xA4
    u32 m_shaderId;                  // 0xB4: 0xFFEEFFEE = none (the default program)
    u32 m_defaultShaderId;           // 0xB8: sgShader_Screen's
    u32 m_pixelShader;               // 0xBC: D3D handle last set
    u32 m_vertexShaderId;            // 0xC0: program whose vertex shader is loaded (0xFFFFB000 none)
    u32 m_C4;                        // 0xC4: cleared with the streams (not read here)
    sgVertexBuffer* m_streams[4];    // 0xC8
    Mat4 m_worldViewProj;            // 0xD8: register -94..-91 (D3D 2..5)
    Mat4 m_transforms[3];            // 0x118: world, view, projection
    f32 m_viewportScale[4];          // 0x1D8: register -96 (D3D 0)
    f32 m_viewportOffset[4];         // 0x1E8: register -95 (D3D 1)
    sgRenderSurface* m_frameBuffer;  // 0x1F8
    sgRenderSurface* m_backBuffer;   // 0x1FC
    sgRenderSurface* m_depthBuffer;  // 0x200
    sgD3DTile m_tiles[3];            // 0x204: frame, back and depth buffer
    sgRenderSurface* m_renderTarget; // 0x24C
    sgD3DPresentParameters m_present;   // 0x250
    void* m_d3dDevice;               // 0x294: Direct3D_CreateDevice's result
    u8 m_widescreen;                 // 0x298
    u8 m_resetPending;               // 0x299: set by the constructor, BeginScene and Initialise; cleared by Init and EndScene (not read here)
    u8 m_29A[0x13];
    u8 m_stateCaching;               // 0x2AD: skip D3D calls that set the cached value again
    u8 m_2AE[2];
    RTL_CRITICAL_SECTION m_lock;     // 0x2B0 (not used here)

    static sgGraphicsDevice_Xbox* s_instance;   // 0x0032C568
};
PON_SIZE(sgGraphicsDevice_Xbox, 0x2CC);
PON_OFFSET(sgGraphicsDevice_Xbox, m_shaders, 0x80);
PON_OFFSET(sgGraphicsDevice_Xbox, m_nullTexture, 0xA0);
PON_OFFSET(sgGraphicsDevice_Xbox, m_shaderId, 0xB4);
PON_OFFSET(sgGraphicsDevice_Xbox, m_streams, 0xC8);
PON_OFFSET(sgGraphicsDevice_Xbox, m_worldViewProj, 0xD8);
PON_OFFSET(sgGraphicsDevice_Xbox, m_transforms, 0x118);
PON_OFFSET(sgGraphicsDevice_Xbox, m_viewportScale, 0x1D8);
PON_OFFSET(sgGraphicsDevice_Xbox, m_frameBuffer, 0x1F8);
PON_OFFSET(sgGraphicsDevice_Xbox, m_tiles, 0x204);
PON_OFFSET(sgGraphicsDevice_Xbox, m_renderTarget, 0x24C);
PON_OFFSET(sgGraphicsDevice_Xbox, m_present, 0x250);
PON_OFFSET(sgGraphicsDevice_Xbox, m_d3dDevice, 0x294);
PON_OFFSET(sgGraphicsDevice_Xbox, m_stateCaching, 0x2AD);
PON_OFFSET(sgGraphicsDevice_Xbox, m_lock, 0x2B0);
