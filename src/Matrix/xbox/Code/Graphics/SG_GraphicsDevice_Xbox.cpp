// SG_GraphicsDevice_Xbox.cpp - the Xbox graphics device and platform helpers
// (Z:\M3\Code\Matrix\xbox\Code\Graphics\SG_GraphicsDevice_Xbox.cpp, 0x00160881-0x00162CCA).
//
// Bounds: the __FILE__ is used by CreateRenderTarget (0x001611AB, line 0x651)
// and Init (0x0016218C, lines 0x7B8, 0x864). It starts after SG_GraphicsDevice.cpp's
// last function (sgGraphicsDevice::SetDepthRange, 0x00160861): the helpers from
// 0x00160881 use this file's .bss (0x0032C548-0x0032C564, between Init's
// 0x0032C544 and the device pointer 0x0032C568). Its .rdata runs from 0x002AD734
// over the SetPixelBlendMode warning, the __FILE__ and the "GPU: ..." labels to the
// sgGraphicsDevice_Xbox vftable (0x002AD89C, ends 0x002AD99B); the next file
// (suSharedObject::vf00 0x00162CCB, then sgIndexBuffer) starts at 0x00162CCB.
// Its .data is 0x002E148C-0x002E14FB, its .bss 0x003282E0-0x0032C5BB.
//
// In link order: platform memory helpers, the swap callback, the render-state
// setters (each skips the D3D call when state caching is on and the cached value
// is set again), shader constants, textures, depth ranges, the frame swap and
// default states, the FVF declaration builder, the dirty-disc screen, scene
// begin, clear/viewport/transforms, the draws, the null texture, Init and its
// helpers, the vector<sgShader*> instance and the constructor.
// See SG/SG_GraphicsDevice.h and docs/findings/SG_GraphicsDevice_Xbox.md.
#include "SG/SG_GraphicsDevice.h"
#include "SG/SG_SceneNode.h"   // the viewport jitter

#include "Matrix/Shared/Streaming/SX3ResourceManager.h"
#include "SG/Shaders/SG_ShaderPrograms.h"
#include "SU/DkStdexcept.h"
#include "unknown/RimTrace.h"

#define SG_GRAPHICSDEVICE_XBOX_FILE "Z:\\M3\\Code\\Matrix\\xbox\\Code\\Graphics\\SG_GraphicsDevice_Xbox.cpp"

void operator delete(void* p);   // 0x0004697B (SXAlloc.cpp)
extern "C" void* memset(void* dest, int value, unsigned int count);
extern "C" void* memmove(void* dest, const void* src, unsigned int count);
extern "C" int sprintf(char* buffer, const char* format, ...);

// Placement new (constructs in given storage; no allocation).
inline void* operator new(unsigned int, void* where) throw() {
    return where;
}

// `throw E(message)` as MSVC emits it (see SG_Shader.cpp).
template <class E>
__forceinline void sgDeviceThrow(const char* message, const DkThrowInfo* info) {
    alignas(4) char textStorage[sizeof(DkString)];
    alignas(4) char objectStorage[sizeof(E)];
    DkString* text = new (textStorage) DkString(message);
    E* object = new (objectStorage) E(*text);
    _CxxThrowException(object, info);
}

// ---- externals: XDK (D3D8, XAPI; symbols in config/symbols.d/SG_GraphicsDevice_Xbox.tsv) ----
extern "C" void __stdcall D3DDevice_SetRenderStateNotInline(u32 state, u32 value);
#ifdef PON_PORT
// Host (port/host/d3d/d3d_device.c): returns once *count is no longer `seen`
// (the next vertical blank), with the guest lock released meanwhile.
extern "C" void PonPort_WaitVBlank(volatile u32* count, u32 seen);
#endif
extern "C" void __stdcall D3DDevice_SetTextureStageStateNotInline(u32 stage, u32 state, u32 value);
extern "C" void __stdcall D3DDevice_SetPixelShader(u32 handle);
extern "C" void __stdcall D3DDevice_SetPixelShaderConstant(int reg, const void* data, u32 count);
extern "C" void __fastcall D3DDevice_SetVertexShaderConstant1(int reg, const void* data);
extern "C" void __fastcall D3DDevice_SetVertexShaderConstant1Fast(int reg, const void* data);
extern "C" void __fastcall D3DDevice_SetVertexShaderConstantNotInline(int reg, const void* data, u32 dwords);
extern "C" void __fastcall D3DDevice_SetVertexShaderConstantNotInlineFast(int reg, const void* data, u32 dwords);
extern "C" void __stdcall D3DDevice_SetDepthClipPlanes(f32 nearZ, f32 farZ, u32 flags);
extern "C" void __stdcall D3DDevice_KickPushBuffer();
extern "C" void __stdcall D3DDevice_BlockUntilIdle();
extern "C" void __stdcall D3DDevice_Swap(u32 flags);
extern "C" void __stdcall D3DDevice_SetVertexData4f(int reg, f32 a, f32 b, f32 c, f32 d);
extern "C" void __stdcall D3DDevice_SetShaderConstantMode(u32 mode);
extern "C" void __stdcall D3DDevice_Clear(u32 count, const void* rects, u32 flags, u32 colour, f32 z, u32 stencil);
extern "C" void __stdcall D3DDevice_SetViewport(const void* viewport);
extern "C" void __stdcall D3DDevice_LoadVertexShaderProgram(const void* function, u32 address);
extern "C" void __stdcall D3DDevice_SelectVertexShaderDirect(const void* declaration, u32 address);
extern "C" void* __stdcall D3DVertexBuffer_Lock2(void* buffer, u32 flags);
extern "C" void __stdcall D3DDevice_SetStreamSource(u32 stream, void* buffer, u32 stride);
extern "C" void __stdcall D3DDevice_DrawIndexedVertices(u32 type, u32 count, const void* indices);
extern "C" void __stdcall D3DDevice_DrawVerticesUP(u32 type, u32 count, const void* data, u32 stride);
extern "C" void __stdcall D3DDevice_DrawVertices(u32 type, u32 start, u32 count);
extern "C" void __stdcall D3DDevice_SetTexture(u32 stage, void* texture);
extern "C" void __stdcall D3DDevice_SetRenderTarget(void* target, void* depth);
extern "C" void __stdcall D3D_SetPushBufferSize(u32 size, u32 kickOff);
extern "C" long __stdcall Direct3D_CreateDevice(u32 adapter, u32 type, void* window, u32 flags, void* params,
                                                void** device);
extern "C" void __stdcall D3DDevice_SetTile(u32 index, const void* tile);
extern "C" void __stdcall D3DDevice_SetVerticalBlankCallback(void (*callback)(void* data));
extern "C" void __stdcall D3DDevice_SetSwapCallback(void (*callback)(void* data));
extern "C" void __stdcall D3DDevice_Unknown_0021CFB0(u32 colour);   // a 24-bit value into a RAMDAC register
extern "C" u32 __stdcall D3DDevice_Release();
extern "C" u32 __stdcall XPhysicalProtect(void* address, u32 size, u32 protect);
extern "C" DWORD __stdcall XGetVideoFlags(void);
extern "C" DWORD __stdcall XGetVideoStandard(void);

// D3D's render-state shadow (D3D__RenderState[D3DRS_FILLMODE], XbSymbolDatabase).
extern u32 D3DRS_FillMode_0022BDEC;
PON_REF(0x0022BDEC, &D3DRS_FillMode_0022BDEC);
// Vertices per primitive count, by D3D primitive type: count * mul + add.
struct sgPrimitiveVertexCount {
    u32 mul, add;
};
extern const sgPrimitiveVertexCount g_d3dPrimitiveVertexCount_0027EA58[];
PON_REF(0x0027EA58, &g_d3dPrimitiveVertexCount_0027EA58);

// ---- externals: game ------------------------------------------------------------------------
// SXAlloc.cpp.
void SXAlloc_SetThreadHeap(int heap, int flag);
PON_REF(0x0004655D, &SXAlloc_SetThreadHeap);
void* SXAlloc_Alloc(u32 size, const char* name, u32 a, u32 b, u32 c);
PON_REF(0x00046AC8, &SXAlloc_Alloc);

// The game pointers (0x002EEC54): flag 0x2000 = paused (no wait for the vertical blank).
struct sgGamePointersView {
    u32 flags;
};
extern sgGamePointersView* g_sgGamePointers_002EEC54;
PON_REF(0x002EEC54, &g_sgGamePointers_002EEC54);
// The platform interface's refresh rate (50.0 / 60.0, RenderPlatform.cpp).
extern f32 g_platformRefreshRate_002EECA8;
PON_REF(0x002EECA8, &g_platformRefreshRate_002EECA8);

extern const ColourF g_colourWhite_002D6F40;   // (1, 1, 1, 1)
PON_REF(0x002D6F40, &g_colourWhite_002D6F40);
extern const ColourF g_colourBlack_002D6F50;   // (0, 0, 0, 1)
PON_REF(0x002D6F50, &g_colourBlack_002D6F50);

// A texture (SG_Texture.cpp; RTTI sgTexture / sgTexture_Xbox, 0x3C bytes).
class sgTexture {
public:
    sgTexture(u32 width, u32 height, u32 mipLevels, int format, int formatFlags, void* data);   // 0x0017044B
    virtual void vf00();
    virtual void Bind(int stage);      // 1: D3DDevice_SetTexture(stage, +0x24) (0x0017037B)
    virtual void* Lock(int level);     // 2
    u32 m_width;                       // 0x04
    u32 m_height;                      // 0x08
    u32 m_0C;
    u32 m_pitch;                       // 0x10
    u32 m_size;                        // 0x14
    u8 m_18[0x3C - 0x18];
};
PON_SIZE(sgTexture, 0x3C);
// sgTexture_Create (SG_Texture.cpp): new sgTexture(width, height, mipLevels, format, formatFlags, NULL).
sgTexture* sgTexture_Create_0017000B(u32 width, u32 height, u32 mipLevels, int format, int formatFlags);
PON_REF(0x0017000B, &sgTexture_Create_0017000B);
// The D3D format and flags of an sg texture format (SG_Texture.cpp).
void sgTexture_FormatToD3D_0016FD57(u32* d3dFormat, u32* flags, int format);
PON_REF(0x0016FD57, &sgTexture_FormatToD3D_0016FD57);

// A render surface (SG_RenderSurface.cpp; RTTI sgRenderSurface / sgRenderSurface_Xbox).
class sgRenderSurface {
public:
    virtual void vf00();
    virtual void GetRect(sgRect* out);             // 1: 0, 0, width, height
    virtual sgTexture* GetTexture();               // 2
    virtual u32 GetPitch();                        // 3: the texture's +0x10
    virtual u32 GetSize();                         // 4: the texture's +0x14
    virtual u32 GetMemory();                       // 5: the texture's Lock(0)
    virtual u32 GetWidth();                        // 6
    virtual u32 GetHeight();                       // 7
    virtual void vf08();
    virtual void vf09();
    virtual void vf0A();
    virtual void vf0B();
    virtual sgRenderSurface* GetDepthBuffer();     // 12: +0x08
    virtual void SetDepthBuffer(sgRenderSurface* depth);   // 13
    // Out of line (another file): calls slot 12.
    sgRenderSurface* GetDepthBuffer_0016A9A0();
    sgTexture* m_texture;                          // 0x04
    sgRenderSurface* m_depth;                      // 0x08
    u8 m_0C[0x10];
    void** m_d3dSurface;                           // 0x1C
};
PON_REF(0x0016A9A0, &sgRenderSurface::GetDepthBuffer_0016A9A0);
// Wraps a texture into a new 0x2C-byte sgRenderSurface_Xbox (SG_RenderSurface.cpp).
sgRenderSurface* sgRenderSurface_Create_00169BDD(sgTexture* texture);
PON_REF(0x00169BDD, &sgRenderSurface_Create_00169BDD);

// The 0x10-byte depth surface view Init makes (RTTI; constructor in symbols.d).
class sgRemappedRenderSurface_Xbox {
public:
    sgRemappedRenderSurface_Xbox(sgRenderSurface* surface, int flag);   // 0x0016A635
    u8 m_00[0x10];
};

// A vertex buffer (SG_VertexBuffer.cpp; RTTI sgVertexBuffer_Xbox).
class sgVertexBuffer {
public:
    u8 m_00[8];
    int m_vertexCount;          // 0x08
    u32 m_stride;               // 0x0C
    u8 m_10[0x0C];
    u8 m_d3dBuffer[0x0C];       // 0x1C: the D3D vertex buffer (embedded)
    const void* m_declaration;  // 0x28: from GetFVFDeclaration
};

// An index buffer (SG_IndexBuffer.cpp; RTTI sgIndexBuffer_Xbox).
class sgIndexBuffer {
public:
    virtual void vf00();
    virtual const void* GetIndices();   // 1: +0x1C (0x00162E74)
    u8 m_04[4];
    int m_count;                // 0x08
    int m_type;                 // 0x0C: 0 fan, 1 list, else strip
};

// The vertex declaration element sgParseVertexDeclaration fills (16 per declaration,
// by vertex register; layout of SG_ShaderManager_Xbox.cpp's).
struct sgVertexElement {
    u32 stream;      // 0x00
    u32 offset;      // 0x04
    u32 type;        // 0x08: D3DVSDT_* (2 = unused)
    u8 m_0C;
    u8 m_0D;
    u8 m_0E[2];
};
PON_SIZE(sgVertexElement, 0x10);
void sgParseVertexDeclaration(sgVertexElement* elements, const u32* declaration);   // 0x00172B05
// The size of an FVF component (SG_VertexBuffer.cpp).
int sgFVFComponentSize_00170979(u32 flag);
PON_REF(0x00170979, &sgFVFComponentSize_00170979);

// Viewport jitter (SG/SG_SceneNode.h): whether it is on, and the offset it adds.

// The dirty-disc screen's textures and loaders (MG_Display.cpp).
extern sgTexture* g_mgDirtyDiscErrorTexture_00312698;
PON_REF(0x00312698, &g_mgDirtyDiscErrorTexture_00312698);
extern sgTexture* g_mgDirtyDiscRecoveredTexture_0031269C;
PON_REF(0x0031269C, &g_mgDirtyDiscRecoveredTexture_0031269C);
void mgLoadDirtyDiscErrorTexture();       // 0x00158E57
PON_REF(0x00158E57, &mgLoadDirtyDiscErrorTexture);
void mgLoadDirtyDiscRecoveredTexture();   // 0x00158EDB
PON_REF(0x00158EDB, &mgLoadDirtyDiscRecoveredTexture);

// Library instances shared with other files (identical-code folding).
PON_REF(0x0015E4FC, &sgShaderPtrVector::size);
PON_REF(0x00171A00, &sgShaderPtrVector::capacity);
PON_REF(0x00115E2E, &sgShaderPtrVector::_Ufill);
PON_REF(0x0011608C, &sgShaderPtrVector::_Tidy);
sgShader** sgShaderPtr_Uninitialized_copy(sgShader** first, sgShader** last, sgShader** dest,
                                          DkAllocator& al);   // 0x0016D56B
PON_REF(0x0016D56B, &sgShaderPtr_Uninitialized_copy);
sgShader** sgShaderPtr_copy_backward(sgShader** first, sgShader** last, sgShader** dest);   // 0x00171B63
PON_REF(0x00171B63, &sgShaderPtr_copy_backward);
sgShader** sgShaderPtr_Uninit_copy(sgShaderPtrConstIter first, sgShaderPtrConstIter last, sgShader** dest,
                                   DkAllocator& al, DkNonscalarPtrTag);   // 0x0015124C (MeshMender.cpp)
PON_REF(0x0015124C, &sgShaderPtr_Uninit_copy);
PON_REF(0x001FC09D, &_CxxThrowException);
PON_REF(0x002C61B4, &g_throwInfo_length_error);
// suSafeDelete for polymorphic types (one folded instance, 0x00114D44).
PON_REF(0x00114D44, static_cast<void (*)(sgShader*&)>(&suSafeDelete<sgShader>));
PON_REF(0x00114D44, static_cast<void (*)(sgRenderSurface*&)>(&suSafeDelete<sgRenderSurface>));
PON_REF(0x00114D44, static_cast<void (*)(sgRemappedRenderSurface_Xbox*&)>(&suSafeDelete<sgRemappedRenderSurface_Xbox>));

// The vertex buffer allocator (XBBufferAllocator.cpp).
class XBBufferAllocator {
public:
    XBBufferAllocator(u32 size);    // 0x00177C84
    ~XBBufferAllocator();           // 0x00177CBD
    u8 m_00[0x50];
};

// ---- .rdata ------------------------------------------------------------------------------------------
// The screen quad's vertex declaration: stream 0, v0 float3, v3 colour, v9 float2.
PON_RDATA(0x002AD738) extern const u32 g_sgScreenDeclarationTokens[5] = {
    0x20000000, 0x40320000, 0x40400003, 0x40220009, 0xFFFFFFFF,
};

// ---- .data ---------------------------------------------------------------------------------------------
PON_DATA(0x002E148C) u8 g_sgUseWBuffer = 1;            // z enable uses D3DZB_USEW
PON_DATA(0x002E148D) u8 g_sgWideBackBuffer = 1;        // back buffer 720 pixels wide (else 640)
PON_DATA(0x002E1494) u8 g_sgPixelShadersEnabled = 1;   // SetScreenShader's switch
PON_DATA(0x002E1498) u32 g_sgBackBufferFormat = 0x12;
PON_DATA(0x002E149C) u32 g_sgDepthBufferFormat = 0x2E;
PON_DATA(0x002E14A0) u32 g_sgMultiSampleType = 0x11;
PON_DATA(0x002E14A4) f32 g_sgFrameTime = __builtin_bit_cast(f32, 0x3D08AB86u);   // seconds of the last frame
// Vertex shader constants c-79..c-77 (D3D 17..19).
PON_DATA(0x002E14C4) f32 g_sgShaderConstants[12] = {
    0.5f, 1.0f, 2.0f, 3.14159274f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};
PON_DATA(0x002E14F4) f32 g_sgFarRangeZScale = 0.8f;    // depth range 1: viewport z scale factor
PON_DATA(0x002E14F8) f32 g_sgFarRangeClipNear = 270.0f;

// ---- .bss ------------------------------------------------------------------------------------------------
// Cached render states (used while state caching is on).
PON_DATA(0x003282E0) f32 g_sgDepthBiasState;
PON_DATA(0x003282E4) int g_sgZFuncState;
PON_DATA(0x003282E8) u8 g_sgZEnableState;
PON_DATA(0x003282E9) u8 g_sgZWriteState;
PON_DATA(0x003282EC) int g_sgBlendModeState;
PON_DATA(0x003282F0) u32 g_sgColourWriteState;
PON_DATA(0x003282F4) int g_sgCullModeState;
struct sgAddressState {
    int u, v;
};
PON_DATA(0x003282F8) sgAddressState g_sgTextureAddressState[4];
PON_DATA(0x00328318) int g_sgTextureFilterState[4];
PON_DATA(0x00328328) volatile u32 g_sgVBlankCount;
PON_DATA(0x00328330) sgVertexElement g_sgScreenDeclaration[16];
struct sgFVFDeclaration {
    u32 fvf;
    sgVertexElement elements[16];
};
PON_SIZE(sgFVFDeclaration, 0x104);
PON_DATA(0x00328430) sgFVFDeclaration g_sgFVFDeclarations[64];
PON_DATA(0x0032C530) int g_sgVerticesDrawn;
PON_DATA(0x0032C534) u32 g_sgLastSwapVBlank;
PON_DATA(0x0032C539) u8 g_sgSkipNextSwap;
PON_DATA(0x0032C53C) sgRemappedRenderSurface_Xbox* g_sgRemappedDepthBuffer;
PON_DATA(0x0032C540) u32 g_sgScreenShaderId;
PON_DATA(0x0032C544) XBBufferAllocator* g_sgBufferAllocator;
PON_DATA(0x0032C548) u32 g_sgResourceBase;
PON_DATA(0x0032C54C) u32 g_sgResourceEnd;
PON_DATA(0x0032C550) s64 g_sgSwapTimes[2];
PON_DATA(0x0032C560) int g_sgSwapTimeIndex;
PON_DATA(0x0032C564) u32 g_sgSwapInterval;
PON_DATA(0x0032C568) sgGraphicsDevice_Xbox* sgGraphicsDevice_Xbox::s_instance;
PON_DATA(0x0032C56C) int g_sgFVFDeclarationCount;
// The dirty-disc screen's function-local statics and their guard bits.
PON_DATA(0x0032C594) f32 g_sgDirtyDiscUv1[2];
PON_DATA(0x0032C59C) f32 g_sgDirtyDiscUv0[2];
PON_DATA(0x0032C5A4) f32 g_sgDirtyDiscPos[2];
PON_DATA(0x0032C5AC) f32 g_sgDirtyDiscSize[2];
PON_DATA(0x0032C5B4) u32 g_sgDirtyDiscGuard;
PON_DATA(0x0032C5B8) u32 g_sgLockStreams;   // lock vertex buffers before binding them

// ---- test fixtures ----------------------------------------------------------------------------------
// "dev": `this` (0x4F000100) has the Xbox vftable, so virtual calls reach the
// original slots (stubbed).
// PON_FIXTURE dev: poke=0x4F000100:0x002AD89C
// "cache": state caching on or off.
// PON_FIXTURE cache: poke=0x4F0003AD:{0|1|1|0x100}

// ==== platform helpers =================================================================================

// The address range of the resource block being loaded (texture and model
// libraries register it; resources store offsets into it).
// PON_TEST: args=int,int ret=void
PON_FUNC(0x00160881) void sgResourceBlock_Set(u32 base, u32 size) {
    g_sgResourceBase = base;
    g_sgResourceEnd = base + size;
}

// PON_TEST: args=int ret=int poke=0x0032C548:{0|0x83000000}
PON_FUNC(0x00160896) u32 sgResourceBlock_Address(u32 offset) {
    return offset + g_sgResourceBase;
}

// Pages read/write, or read/write + no-cache + write-combine (0x604).
// PON_TEST: args=int,int,{0|1|0x100|0xFF} ret=void
PON_FUNC(0x001608A3) void SetPhysicalWriteCombine(u32 address, u32 size, u8 writeCombine) {
    XPhysicalProtect((void*)address, size, writeCombine ? 0x604 : 4);
}

// PON_TEST: args=int ret=int
PON_FUNC(0x001608C1) u32 XBMem_ToPhysical(u32 address) {
    return address & 0x7FFFFFFF;
}

// PON_TEST: args=int ret=int
PON_FUNC(0x001608CB) u32 XBMem_ToVirtual(u32 address) {
    return address | 0x80000000;
}

// PON_TEST: args={0|0x7FFFFFFF|0x80000000|0xFFFFFFFF|0x83000000} ret=bool
PON_FUNC(0x001608D5) u8 XBMem_IsVirtual(u32 address) {
    return (address >> 31) & 1;
}

// D3D's swap callback: the time stamp in microseconds (733 MHz / 3 * 2200 ...
// rdtsc * 3 / 2200) of the last two swaps, and their distance.
// PON_TEST: args=ptr ret=void
PON_FUNC(0x001608DF) void sgSwapCallback(void* data) {
    g_sgSwapTimes[g_sgSwapTimeIndex] = (s64)__builtin_ia32_rdtsc() * 3 / 2200;
    g_sgSwapTimeIndex = 1 - g_sgSwapTimeIndex;
    g_sgSwapInterval = (u32)(g_sgSwapTimes[1 - g_sgSwapTimeIndex] - g_sgSwapTimes[g_sgSwapTimeIndex]);
}

// ==== sgGraphicsDevice_Xbox: render states ============================================================

// Slot 55.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0016094E) sgRenderSurface* sgGraphicsDevice_Xbox::GetRenderTarget() {
    return m_renderTarget;
}

// Slot 56: back to the back buffer.
// PON_TEST: conv=thiscall ret=void use=dev
PON_FUNC(0x00160955) void sgGraphicsDevice_Xbox::ResetRenderTarget() {
    SetRenderTarget(m_backBuffer);
}

// Unbinds the streams (0 and 1, four times) and the textures, with state
// caching off so that every call reaches D3D.
// PON_TEST: conv=thiscall ret=void use=dev
PON_FUNC(0x00160964) void sgGraphicsDevice_Xbox::ResetStreamsAndTextures() {
    SetStateCaching(0);
    for (int i = 4; i != 0; i--) {
        SetStreamSource(0, NULL);
        SetStreamSource(1, NULL);
    }
    for (int stage = 0; stage < 4; stage++)
        SetTexture(stage, NULL);
    m_vertexShaderId = 0xFFFFB000;
    m_C4 = 0;
    SetStateCaching(1);
}

// Slot 58.
// PON_TEST: conv=thiscall ret=void use=dev
PON_FUNC(0x001609C1) void sgGraphicsDevice_Xbox::EndScene() {
    ResetStreamsAndTextures();
    m_resetPending = 0;
    sgGraphicsDevice::EndScene();
}

// Slot 3: D3DRS_CULLMODE (0x93): none, cw (0x900), ccw (0x901).
// PON_TEST: conv=thiscall args={0|1|2|3|-1} ret=void use=cache poke=0x003282F4:{0|1|2}
PON_FUNC(0x001609D8) void sgGraphicsDevice_Xbox::SetCullMode(int mode) {
    if (m_stateCaching && mode == g_sgCullModeState)
        return;
    u32 value;
    switch (mode) {
    case 1: value = 0x900; break;
    case 2: value = 0x901; break;
    default: value = 0; break;
    }
    D3DDevice_SetRenderStateNotInline(0x93, value);
    g_sgCullModeState = mode;
}

// Slot 2: D3DRS_COLORWRITEENABLE (0x43); bits 0-3 red, green, blue, alpha.
// PON_TEST: conv=thiscall args={0|1|2|4|8|0xF|0xA|0xFFFFFFF5|0x1F} ret=void use=cache poke=0x003282F0:{0|0xF|0xA}
PON_FUNC(0x00160A21) void sgGraphicsDevice_Xbox::SetColourWriteMask(u32 mask) {
    if (m_stateCaching && mask == g_sgColourWriteState)
        return;
    u32 value = ((((mask & 8) << 5 | (mask & 1)) << 9 | (mask & 2)) << 7) | ((mask >> 2) & 1);
    D3DDevice_SetRenderStateNotInline(0x43, value);
    g_sgColourWriteState = mask;
}

// The comparison function's D3DCMP_* value (/GL: argument in EAX).
// PON_TEST: args={0|1|2|3|4|5|6|7|8|-1} ret=int
PON_FUNC(0x00160A6F) u32 sgCmpToD3D(int cmp) {
    switch (cmp) {
    case 0: return 0x200;   // never
    case 1: return 0x201;   // less
    case 2: return 0x203;   // less-equal
    case 3: return 0x202;   // equal
    case 4: return 0x205;   // not-equal
    case 6: return 0x204;   // greater
    case 7: return 0x207;   // always
    default: return 0x206;  // greater-equal
    }
}

// Slot 5: D3DRS_ZFUNC (0x39).
// PON_TEST: conv=thiscall args={0|2|5|7} ret=void use=cache poke=0x003282E4:{0|2|7}
PON_FUNC(0x00160ACB) void sgGraphicsDevice_Xbox::SetZFunc(int cmp) {
    if (m_stateCaching && cmp == g_sgZFuncState)
        return;
    D3DDevice_SetRenderStateNotInline(0x39, sgCmpToD3D(cmp));
    g_sgZFuncState = cmp;
}

// Slot 10: D3DRS_ALPHATESTENABLE (0x3C).
// PON_TEST: conv=thiscall args={0|1|0x101|0xFF} ret=void
PON_FUNC(0x00160AFA) void sgGraphicsDevice_Xbox::SetAlphaTestEnable(u8 enable) {
    D3DDevice_SetRenderStateNotInline(0x3C, enable);
}

// Slot 11: D3DRS_ALPHAREF (0x3D) = ref * 255 (x87, truncated), low byte.
// PON_TEST: conv=thiscall args={0x3F800000|0x3F000000|0x3F7FFFFF|0x3E4CCCCD|0x3B808081|0x3C808081|0xBF800000|0x40000000|0x4F000000|0x47808040|0x4B000001} ret=void
PON_FUNC(0x00160B0A) void sgGraphicsDevice_Xbox::SetAlphaRef(f32 ref) {
    D3DDevice_SetRenderStateNotInline(0x3D, (u32)(s64)((x87)ref * 255.0f) & 0xFF);
}

// Slot 12: D3DRS_ALPHAFUNC (0x3A).
// PON_TEST: conv=thiscall args={0|3|6|9} ret=void
PON_FUNC(0x00160B29) void sgGraphicsDevice_Xbox::SetAlphaFunc(int cmp) {
    D3DDevice_SetRenderStateNotInline(0x3A, sgCmpToD3D(cmp));
}

// Slot 9 ("SetPixelBlendMode"): source / destination blend (0x3E / 0x3F), alpha
// blending (0x3B), alpha test (0x3C) and blend operation (0x4A, add 0x8006 or
// reverse subtract 0x800B). 0 opaque, 1 alpha, 2 additive, 3 modulate (dest
// colour), 4 subtractive, 5 alpha-additive, 6 alpha reverse-subtract; others warn
// and fall back to opaque.
// PON_TEST: conv=thiscall args={0|1|2|3|4|5|6|7|-1} ret=void use=cache poke=0x003282EC:{0|1|6}
PON_FUNC(0x00160B3D) void sgGraphicsDevice_Xbox::SetBlendMode(int mode) {
    if (m_stateCaching && mode == g_sgBlendModeState)
        return;
    switch (mode) {
    default:
        RimTrace("sgGraphicsDevice_Xbox::SetPixelBlendMode() -- warning: unsupported pixel blend mode (%08x)\n", mode);
        // fall through
    case 0:
        D3DDevice_SetRenderStateNotInline(0x3E, 1);
        D3DDevice_SetRenderStateNotInline(0x3F, 1);
        D3DDevice_SetRenderStateNotInline(0x3B, 0);
        D3DDevice_SetRenderStateNotInline(0x3C, 0);
        break;
    case 1:
        D3DDevice_SetRenderStateNotInline(0x3E, 0x302);
        D3DDevice_SetRenderStateNotInline(0x3F, 0x303);
        D3DDevice_SetRenderStateNotInline(0x3B, 1);
        D3DDevice_SetRenderStateNotInline(0x3C, 1);
        D3DDevice_SetRenderStateNotInline(0x4A, 0x8006);
        break;
    case 2:
        D3DDevice_SetRenderStateNotInline(0x3E, 1);
        D3DDevice_SetRenderStateNotInline(0x3F, 1);
        D3DDevice_SetRenderStateNotInline(0x3B, 1);
        D3DDevice_SetRenderStateNotInline(0x3C, 0);
        D3DDevice_SetRenderStateNotInline(0x4A, 0x8006);
        break;
    case 3:
        D3DDevice_SetRenderStateNotInline(0x3E, 0x306);
        D3DDevice_SetRenderStateNotInline(0x3F, 0);
        D3DDevice_SetRenderStateNotInline(0x3B, 1);
        D3DDevice_SetRenderStateNotInline(0x3C, 0);
        D3DDevice_SetRenderStateNotInline(0x4A, 0x8006);
        break;
    case 4:
        D3DDevice_SetRenderStateNotInline(0x3E, 1);
        D3DDevice_SetRenderStateNotInline(0x3F, 1);
        D3DDevice_SetRenderStateNotInline(0x3B, 1);
        D3DDevice_SetRenderStateNotInline(0x3C, 0);
        D3DDevice_SetRenderStateNotInline(0x4A, 0x800B);
        break;
    case 5:
        D3DDevice_SetRenderStateNotInline(0x3E, 0x302);
        D3DDevice_SetRenderStateNotInline(0x3F, 1);
        D3DDevice_SetRenderStateNotInline(0x3B, 1);
        D3DDevice_SetRenderStateNotInline(0x3C, 0);
        D3DDevice_SetRenderStateNotInline(0x4A, 0x8006);
        break;
    case 6:
        D3DDevice_SetRenderStateNotInline(0x3E, 0x302);
        D3DDevice_SetRenderStateNotInline(0x3F, 0x303);
        D3DDevice_SetRenderStateNotInline(0x3B, 1);
        D3DDevice_SetRenderStateNotInline(0x3C, 0);
        D3DDevice_SetRenderStateNotInline(0x4A, 0x800B);
        break;
    }
    g_sgBlendModeState = mode;
}

// Slot 13: D3DRS_LINEWIDTH (0x9D), the float's bits.
// PON_TEST: conv=thiscall args=float ret=void
PON_FUNC(0x00160C5E) void sgGraphicsDevice_Xbox::SetLineWidth(f32 width) {
    D3DDevice_SetRenderStateNotInline(0x9D, __builtin_bit_cast(u32, width));
}

// Slot 23.
// PON_TEST: conv=thiscall args={0|1|0x100} ret=void
PON_FUNC(0x00160C6F) void sgGraphicsDevice_Xbox::SetStateCaching(u8 enable) {
    m_stateCaching = enable;
}

// The stencil operation's D3DSTENCILOP_* value (/GL: argument in ECX).
// PON_TEST: args={0|1|2|3|4|5|6|7|8|-1} ret=int
PON_FUNC(0x00160C7C) u32 sgStencilOpToD3D(int op) {
    switch (op) {
    case 1: return 0;        // zero
    case 2: return 0x1E01;   // replace
    case 3: return 0x1E02;   // incr-sat
    case 4: return 0x1E03;   // decr-sat
    case 5: return 0x150A;   // invert
    case 6: return 0x8507;   // incr
    case 7: return 0x8508;   // decr
    default: return 0x1E00;  // keep
    }
}

// Slot 24: D3DRS_STENCILENABLE (0x90).
// PON_TEST: conv=thiscall args={0|1|0x101} ret=void
PON_FUNC(0x00160CD4) void sgGraphicsDevice_Xbox::SetStencilEnable(u8 enable) {
    D3DDevice_SetRenderStateNotInline(0x90, enable);
}

// Slots 26 and 30: D3DRS_STENCILMASK (0x48). The write-mask slot has this body too
// (the original sets the read mask there; D3DRS_STENCILWRITEMASK is never set).
// PON_TEST: conv=thiscall args=int ret=void
PON_FUNC(0x00160CE7) void sgGraphicsDevice_Xbox::SetStencilMask(u32 mask) {
    D3DDevice_SetRenderStateNotInline(0x48, mask);
}

// Slot 29: D3DRS_STENCILREF (0x47).
// PON_TEST: conv=thiscall args=int ret=void
PON_FUNC(0x00160CF5) void sgGraphicsDevice_Xbox::SetStencilRef(u32 ref) {
    D3DDevice_SetRenderStateNotInline(0x47, ref);
}

// Slot 25: D3DRS_STENCILFUNC (0x46).
// PON_TEST: conv=thiscall args={0|1|5|7|8} ret=void
PON_FUNC(0x00160D03) void sgGraphicsDevice_Xbox::SetStencilFunc(int cmp) {
    D3DDevice_SetRenderStateNotInline(0x46, sgCmpToD3D(cmp));
}

// Slot 27: D3DRS_STENCILPASS (0x45).
// PON_TEST: conv=thiscall args={0|1|2|5|7|9} ret=void
PON_FUNC(0x00160D17) void sgGraphicsDevice_Xbox::SetStencilPassOp(int op) {
    D3DDevice_SetRenderStateNotInline(0x45, sgStencilOpToD3D(op));
}

// Slot 28: D3DRS_STENCILFAIL (0x91).
// PON_TEST: conv=thiscall args={0|1|3|6|-1} ret=void
PON_FUNC(0x00160D2B) void sgGraphicsDevice_Xbox::SetStencilFailOp(int op) {
    D3DDevice_SetRenderStateNotInline(0x91, sgStencilOpToD3D(op));
}

// Slot 31: D3DRS_STENCILZFAIL (0x44).
// PON_TEST: conv=thiscall args={0|2|4|7|8} ret=void
PON_FUNC(0x00160D42) void sgGraphicsDevice_Xbox::SetStencilZFailOp(int op) {
    D3DDevice_SetRenderStateNotInline(0x44, sgStencilOpToD3D(op));
}

// Slot 6: D3DRS_ZWRITEENABLE (0x40).
// PON_TEST: conv=thiscall args={0|1|0x100|0x101} ret=void use=cache poke=0x003282E8:{0|0x100|0x101|1}
PON_FUNC(0x00160D56) void sgGraphicsDevice_Xbox::SetZWriteEnable(u8 enable) {
    if (m_stateCaching && enable == g_sgZWriteState)
        return;
    D3DDevice_SetRenderStateNotInline(0x40, enable);
    g_sgZWriteState = enable;
}

// Slot 7: D3DRS_ZENABLE (0x8F): D3DZB_USEW (2) or D3DZB_TRUE (1) when on.
// PON_TEST: conv=thiscall args={0|1|0x100|0x101} ret=void use=cache poke=0x003282E8:{0|1|0x100}
// PON_TEST: poke=0x002E148C:{0|1|0x100}
PON_FUNC(0x00160D81) void sgGraphicsDevice_Xbox::SetZEnable(u8 enable) {
    if (m_stateCaching && enable == g_sgZEnableState)
        return;
    u32 on = (g_sgUseWBuffer != 0) + 1;
    D3DDevice_SetRenderStateNotInline(0x8F, enable ? on : 0);
    g_sgZEnableState = enable;
}

// Slot 8: D3DRS_FILLMODE (0x8B): point (0x1B00), line (0x1B01), solid (0x1B02).
// PON_TEST: conv=thiscall args={0|1|2|3|-1} ret=void
PON_FUNC(0x00160DC0) void sgGraphicsDevice_Xbox::SetFillMode(int mode) {
    u32 value;
    if (mode == 0)
        value = 0x1B00;
    else if (mode == 1)
        value = 0x1B01;
    else
        value = 0x1B02;
    D3DDevice_SetRenderStateNotInline(0x8B, value);
}

// Slot 17: from D3D's shadow of D3DRS_FILLMODE.
// PON_TEST: conv=thiscall ret=int poke=0x0022BDEC:{0x1B00|0x1B01|0x1B02|0|0x1AFF}
PON_FUNC(0x00160DED) int sgGraphicsDevice_Xbox::GetFillMode() {
    u32 mode = D3DRS_FillMode_0022BDEC;
    if (mode == 0x1B00)
        return 0;
    if (mode == 0x1B01)
        return 1;
    return 2;
}

// While pixel shaders are switched off (SetScreenShader(0)) only the cache is cleared.
// PON_TEST: conv=thiscall args={0|0x4C000000|0x4C000004} ret=void use=cache
// PON_TEST: poke=0x4F0001BC:{0|0x4C000000} poke=0x002E1494:{0|1|1|0x100}
PON_FUNC(0x00160E08) void sgGraphicsDevice_Xbox::SetPixelShader(u32 handle) {
    if (!g_sgPixelShadersEnabled) {
        m_pixelShader = 0;
        return;
    }
    if (m_pixelShader == handle && m_stateCaching)
        return;
    D3DDevice_SetPixelShader(handle);
    m_pixelShader = handle;
}

// Slot 35: the XDK's inline SetVertexShaderConstantFast (register + 96).
// PON_TEST: conv=thiscall args={-96|-94|0|95},ptr,{1|2|4|0} ret=void
PON_FUNC(0x00160E3F) void sgGraphicsDevice_Xbox::SetVertexShaderConstant(int reg, const void* data, int count) {
    if (count == 1)
        D3DDevice_SetVertexShaderConstant1Fast(reg + 96, data);
    else
        D3DDevice_SetVertexShaderConstantNotInlineFast(reg + 96, data, count * 4);
}

// Slot 36 (a tail jump).
// PON_TEST: conv=thiscall args=int,ptr,int ret=void
PON_FUNC(0x00160E67) void sgGraphicsDevice_Xbox::SetPixelShaderConstant(int reg, const void* data, int count) {
    D3DDevice_SetPixelShaderConstant(reg, data, count);
}

// Switches pixel shaders on or off; on binds sgShader_Screen.
// PON_TEST: conv=thiscall args={0|1|0x100|0x7F} ret=void use=dev
PON_FUNC(0x00160E6C) void sgGraphicsDevice_Xbox::SetScreenShader(u8 enable) {
    g_sgPixelShadersEnabled = enable;
    if (enable)
        SetShader(g_sgShader_Screen_id, 0);
}

// Slot 42: binds a texture (NULL: the null texture) through its slot 1.
// PON_TEST: conv=thiscall args={0|1|3},{0|0x4C000000} ret=void use=cache
// PON_TEST: poke=0x4F0001A0:0x4C000100 poke=0x4F000190:{0|0x4C000000|0x4C000100}
// PON_TEST: poke=0x4F000194:{0|0x4C000000|0x4C000100} poke=0x4F00019C:{0|0x4C000000|0x4C000100}
// PON_TEST: poke=0x4C000000:0x002AE7D8 poke=0x4C000100:0x002AE7D8
PON_FUNC(0x00160E8C) void sgGraphicsDevice_Xbox::SetTexture(int stage, sgTexture* texture) {
    if (texture == NULL)
        texture = m_nullTexture;
    sgTexture** slot = &m_textures[stage];
    if (texture == *slot && m_stateCaching)
        return;
    texture->Bind(stage);
    *slot = texture;
}

// Slot 43.
// PON_TEST: conv=thiscall args={0|1|3} ret=ptr
PON_FUNC(0x00160EC3) sgTexture* sgGraphicsDevice_Xbox::GetTexture(int stage) {
    return m_textures[stage];
}

// Slot 38: D3DTSS_ADDRESSU / V (clamp 3, mirror 2, wrap 1); W is always clamped.
// PON_TEST: conv=thiscall args={0|1|3},{0|1|2|3},{0|1|2|5} ret=void seeds=128 use=cache
// PON_TEST: poke=0x003282F8:{0|1|2} poke=0x003282FC:{0|1|2} poke=0x00328310:{0|2} poke=0x00328314:{0|2}
PON_FUNC(0x00160ED1) void sgGraphicsDevice_Xbox::SetTextureAddress(int stage, int u, int v) {
    if (m_stateCaching && u == g_sgTextureAddressState[stage].u && v == g_sgTextureAddressState[stage].v)
        return;
    u32 du = 1;
    if (u == 0)
        du = 3;
    else if (u == 1)
        du = 2;
    u32 dv = 1;
    if (v == 0)
        dv = 3;
    else if (v == 1)
        dv = 2;
    D3DDevice_SetTextureStageStateNotInline(stage, 0, du);
    D3DDevice_SetTextureStageStateNotInline(stage, 1, dv);
    D3DDevice_SetTextureStageStateNotInline(stage, 2, 3);
    g_sgTextureAddressState[stage].u = u;
    g_sgTextureAddressState[stage].v = v;
}

// Slot 39: mag, min and mip filter point (1) or linear (2); other modes are ignored.
// PON_TEST: conv=thiscall args={0|1|3},{0|1|2|-1} ret=void use=cache poke=0x00328318:{0|1|2} poke=0x00328324:{0|1}
PON_FUNC(0x00160F72) void sgGraphicsDevice_Xbox::SetTextureFilter(int stage, int mode) {
    if (m_stateCaching && mode == g_sgTextureFilterState[stage])
        return;
    u32 filter;
    if (mode == 0)
        filter = 1;
    else if (mode == 1)
        filter = 2;
    else
        return;
    D3DDevice_SetTextureStageStateNotInline(stage, 3, filter);
    D3DDevice_SetTextureStageStateNotInline(stage, 4, filter);
    D3DDevice_SetTextureStageStateNotInline(stage, 5, filter);
    g_sgTextureFilterState[stage] = mode;
}

// Slot 40: D3DTSS_MIPMAPLODBIAS (6), the float's bits.
// PON_TEST: conv=thiscall args=int,float ret=void
PON_FUNC(0x00160FC9) void sgGraphicsDevice_Xbox::SetMipMapLodBias(int stage, f32 bias) {
    D3DDevice_SetTextureStageStateNotInline(stage, 6, __builtin_bit_cast(u32, bias));
}

// Slot 41: D3DTSS_MAXMIPLEVEL (7).
// PON_TEST: conv=thiscall args=int,int ret=void
PON_FUNC(0x00160FDB) void sgGraphicsDevice_Xbox::SetMaxMipLevel(int stage, u32 level) {
    D3DDevice_SetTextureStageStateNotInline(stage, 7, level);
}

// ==== depth ranges ===================================================================================

// Programs the current depth range: the clip planes of its slice of the depth
// buffer and the viewport z scale / offset (vertex shader constants c-96 and
// c-95, with the viewport's x/y set by UpdateViewport). Range 1 (the far range)
// clips from 270 to the full depth instead and scales z by 0.8.
// PON_FIXTURE ranges: poke=0x4F000104:{0|0x3C23D70A|0x3DCCCCCD} poke=0x4F000108:{0x3C23D70A|0x461C4000|0x447A0000|0x3F9E0652}
// PON_FIXTURE ranges: poke=0x4F00010C:{0x3C23D70A|0x3F7D70A4|0x3E99999A} poke=0x4F000120:{0x3F7D70A4|0x3C23D70A|0}
// PON_FIXTURE ranges: poke=0x4F000118:{0x3C23D70A|0x3F800000} poke=0x4F00011C:{0x461C4000|0x42C80000}
// PON_FIXTURE ranges: poke=0x4F000134:{0|0x3DCCCCCD} poke=0x4F000148:{0|0x3E4CCCCD} poke=0x4F00015C:0
// PON_FIXTURE ranges: poke=0x4F00016C:{0x4B7FFFFF|0x477FFF00} poke=0x4F000170:{0|0x3C23D70A|0x3DCCCCCD|0x3F9E0652}
// PON_FIXTURE ranges: poke=0x4F000174:{0x3C23D70A|0x461C4000|0x447A0000|0x40490FDB}
// PON_TEST: conv=thiscall ret=void seeds=256 use=ranges poke=0x4F000168:{0|1|1|2}
// PON_TEST: execute=0x00160323,0x001603A7,0x0016FD01,0x0016FD25 poke=0x002E1B14:{0|1|1} poke=0x00367768:{0|1|0x100}
// PON_TEST: poke=0x0036775C:{0|0|1} poke=0x00367760:float poke=0x00367764:float
PON_FUNC(0x00160FED) void sgGraphicsDevice_Xbox::ApplyDepthRange() {
    int index = m_depthRange;
    f32 scale, offset;
    GetDepthRangeTransform(index, &scale, &offset);
    m_viewportOffset[2] = 0.0f;
    m_viewportOffset[3] = offset;
    m_viewportScale[2] = 1.0f;
    m_viewportScale[3] = 1.0f;
    f32 nearZ, farZ;
    GetClipRange(&nearZ, &farZ);
    f32 clipNear = (f32)((x87)nearZ * scale + offset);
    f32 clipFar = (f32)((x87)farZ * scale + offset);
    D3DDevice_SetDepthClipPlanes(clipNear, clipFar, 1);
    if (index == 1) {
        D3DDevice_SetDepthClipPlanes(g_sgFarRangeClipNear, m_depthScale, index);
        m_viewportOffset[3] = 0.0f;
        m_viewportScale[3] = g_sgFarRangeZScale * scale;
    }
    m_depthRanges[m_depthRange].m_clipNear = clipNear;
    m_depthRanges[m_depthRange].m_clipFar = clipFar;
    if (sgViewportJitter_IsOn()) {
        f32 scaleX = m_viewportScale[0];
        f32 scaleY = m_viewportScale[1];
        f32 offsetX = m_viewportOffset[0];
        f32 offsetY = m_viewportOffset[1];
        sgViewportJitter_Apply(&scaleX, &scaleY, &offsetX, &offsetY);
        m_viewportScale[0] = scaleX;
        m_viewportScale[1] = scaleY;
        m_viewportOffset[0] = offsetX;
        m_viewportOffset[1] = offsetY;
    }
    D3DDevice_SetVertexShaderConstant1(0, m_viewportScale);
    D3DDevice_SetVertexShaderConstant1(1, m_viewportOffset);
}

// Slot 53.
// PON_TEST: conv=thiscall args={0|1|4} ret=void
PON_FUNC(0x00161180) void sgGraphicsDevice_Xbox::SetDepthRange(int index) {
    sgGraphicsDevice::SetDepthRange(index);
    ApplyDepthRange();
}

// The world-view-projection matrix into c-94..c-91.
// PON_TEST: conv=thiscall ret=void use=dev
PON_FUNC(0x00161197) void sgGraphicsDevice_Xbox::UploadWorldViewProjection() {
    SetVertexShaderConstant(-94, &m_worldViewProj, 4);
}

// Slot 1: a texture (with the given D3D format and flags) wrapped in a render surface.
// PON_TEST: conv=thiscall args=int,int,int,int,int,ptr ret=ptr stub=0x00046D5B:{0|0x4C000000|0x4C000000}
PON_FUNC(0x001611AB) sgRenderSurface* sgGraphicsDevice_Xbox::CreateRenderTarget(u32 width, u32 height, u32 format,
                                                                             u32 formatFlags, u32 mipLevels,
                                                                             void* data) {
    sgTexture* texture =
        new (SG_GRAPHICSDEVICE_XBOX_FILE, 0x651) sgTexture(width, height, mipLevels, format, formatFlags, data);
    return sgRenderSurface_Create_00169BDD(texture);
}

// Presents the frame: kicks the push buffer, waits for the GPU and (unless
// paused) for at least two vertical blanks since the last swap but not three
// (a 30 Hz frame on a 60 Hz display; the elapsed blanks / refresh rate give
// the frame time), swaps, then copies the back buffer into the frame buffer
// with a screen quad (texel coordinates: linear textures) and swaps again.
// The vertical blank interrupt advances 0x00328328 during the wait: poll= gives
// successive reads successive counts (last swap at 3). Each sequence starts with
// the read for `elapsed`: elapsed 0, then 0 (== elapsed), 1 (< 2), 3 (== 3), 4
// (leaves); elapsed 2, then 2 (== elapsed), 3, 5; elapsed 0, then 2 at once;
// 2^31 (a signed compare: < 2 goes on), then 6; paused (0x2000): one more read.
// PON_TEST: conv=thiscall ret=void seeds=128 use=dev poke=0x0032C539:{0|1|0|0} poke=0x002EEC54:0x4E000000
// PON_TEST: poke=0x4E000000:{0x2000|0|0x2001|0} poke=0x0032C534:3 poll=0x00328328:3/3/4/6/7
// PON_TEST: poll=0x00328328:5/5/6/8 poll=0x00328328:3/5 poll=0x00328328:3/0x80000003/9 poll=0x00328328:4/9
// PON_TEST: poke=0x002EECA8:{0x42700000|0x42480000} poke=0x4F0002F8:0x4D000000 poke=0x4F0002FC:0x4D100000
// PON_TEST: poke=0x4D000000:0x002ADF0C poke=0x4D100000:0x002ADF0C stub=0x00162EFA:0x4C000000
// PON_TEST: poke=0x4C000004:{640|720|0x80000001|0xFFFFFFFF} poke=0x4C000008:{480|0x80000000|3}
// PON_TEST: deref=0x001606F6:0:8 deref=0x001606F6:1:8
PON_FUNC(0x00161208) void sgGraphicsDevice_Xbox::SwapBackBuffer() {
    if (g_sgSkipNextSwap) {
        g_sgSkipNextSwap = 0;
        return;
    }
    sgGpu_Marker(1, "SwapBackBuffer");
    D3DDevice_KickPushBuffer();
    if (!(g_sgGamePointers_002EEC54->flags & 0x2000))
        D3DDevice_BlockUntilIdle();
    u32 last = g_sgLastSwapVBlank;
    int elapsed = g_sgVBlankCount - last;
    int blanks;
    if (!(g_sgGamePointers_002EEC54->flags & 0x2000)) {
#ifdef PON_PORT
        // Port: sleep until the next blank instead of spinning with the guest lock
        // held (one core at 100%, the other guest threads blocked).
        for (;;) {
            blanks = g_sgVBlankCount - last;
            if (!(blanks == elapsed || blanks < 2 || blanks == 3))
                break;
            PonPort_WaitVBlank(&g_sgVBlankCount, last + (u32)blanks);
        }
#else
        do
            blanks = g_sgVBlankCount - last;
        while (blanks == elapsed || blanks < 2 || blanks == 3);
#endif
    } else {
        blanks = g_sgVBlankCount - last;
    }
    g_sgFrameTime = (f32)blanks / g_platformRefreshRate_002EECA8;
    g_sgLastSwapVBlank = last + blanks;
    D3DDevice_Swap(2);
    sgRect rect;
    m_frameBuffer->GetRect(&rect);
    SetViewport(&rect);
    SetCullMode(0);
    SetTextureAddress(0, 0, 0);
    SetBlendMode(0);
    SetZEnable(0);
    SetZWriteEnable(0);
    SetDepthBias(0.0f);
    SetShader(g_sgShader_Screen_id, 0);
    SetTexture(0, m_backBuffer->GetTexture());
    f32 width = (f32)m_backBuffer->GetTexture()->m_width;
    f32 height = (f32)m_backBuffer->GetTexture()->m_height;
    f32 a[2];
    f32 b[2];
    b[0] = 1.0f;
    b[1] = 1.0f;
    a[0] = 0.0f;
    a[1] = 0.0f;
    DrawQuad(a, b, &g_colourWhite_002D6F40, 0.0f, 0.0f, width, height);
    D3DDevice_Swap(4);
}

// D3D's vertical blank callback.
// PON_TEST: args=ptr ret=void poke=0x00328328:{0|5|0xFFFFFFFF}
PON_FUNC(0x001613BD) void sgVBlankCallback(void* data) {
    g_sgVBlankCount += 1;
}

// Every render state to its default, with state caching off.
// PON_TEST: conv=thiscall ret=void use=dev
PON_FUNC(0x001613C5) void sgGraphicsDevice_Xbox::SetDefaultStates() {
    SetStateCaching(0);
    SetColourWriteMask(0xF);
    SetCullMode(0);
    SetZFunc(2);
    SetDepthBias(0.0f);
    SetZEnable(1);
    SetZWriteEnable(1);
    SetFillMode(2);
    SetLineWidth(1.0f);
    SetBlendMode(0);
    for (int stage = 0; stage < 4; stage++) {
        SetTextureAddress(stage, 0, 0);
        SetTextureFilter(stage, 1);
        SetMipMapLodBias(stage, 0.0f);
        D3DDevice_SetTextureStageStateNotInline(stage, 0xB, 0);   // D3DTSS_ALPHAKILL off
        SetTexture(stage, NULL);
    }
    D3DDevice_SetRenderStateNotInline(0x67, 1);
    SetStencilEnable(0);
    SetStencilFunc(7);
    SetStencilMask(0xFFFFFFFF);
    SetStencilPassOp(0);
    SetStencilRef(0);
    SetStencilWriteMask(0xFFFFFFFF);
    SetStencilZFailOp(0);
    SetStateCaching(1);
}

// The constant registers c-79..c-77 and the default vertex attributes v0, v3 and v2.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001614C2) void sgGraphicsDevice_Xbox::SetDefaultShaderConstants() {
    D3DDevice_SetVertexShaderConstantNotInline(17, g_sgShaderConstants, 12);
    D3DDevice_SetVertexData4f(0, 0.0f, 0.0f, 0.0f, 1.0f);
    D3DDevice_SetVertexData4f(3, 1.0f, 1.0f, 1.0f, 1.0f);
    D3DDevice_SetVertexData4f(2, 0.0f, 0.0f, 0.0f, 0.0f);
}

// One vertex register of an FVF declaration in stream 0 at the running offset.
static inline void sgSetFVFElement(sgVertexElement* element, u32 type, u32* offset, u32 flag) {
    element->type = type;
    element->offset = *offset;
    element->stream = 0;
    *offset += sgFVFComponentSize_00170979(flag);
}

// A vertex declaration from sg FVF flags (bit -> register, type): 1 v0 float3,
// 2 v0 float4, 4 v2 float3, 8 v2 packed (0x16), 0x10 v3 float4, 0x20 v3 colour,
// 0x40/0x80/0x100/0x200 v9-v12 float2, 0x400 v1 float4, 0x800 v5 float4, 0x1000
// v12 float3, 0x2000 v7 float3, 0x4000 v8 float3, 0x8000/0x10000 v3 float4 /
// colour in stream 1, 0x20000 v12 packed, 0x40000 v7 packed, 0x80000 v8 packed,
// 0x100000 v0 0x31, 0x200000 v0 0x41, 0x400000 v9 0x21, 0x800000 v1 0x41,
// 0x1000000 v5 0x41.
// PON_TEST: args=0x40000100,{0x61|0x1|0x2|0x7F|0x3E0|0xFFFFFFFF|0x1FFFFFF|0x18C00|0x1C7000|0x1E00040} ret=void
// PON_TEST: seeds=128 execute=0x00170979
PON_FUNC(0x00161535) void sgBuildFVFDeclaration(sgVertexElement* elements, u32 fvf) {
    memset(elements, 0, 0x100);
    for (int i = 0; i < 16; i++)
        elements[i].type = 2;
    u32 offset1 = 0;
    u32 offset = 0;
    for (int index = 0; (1 << index) < 0x40000000; index++) {
        int flag = 1 << index;
        if (!(fvf & flag))
            continue;
        switch (flag) {
        case 0x1: sgSetFVFElement(&elements[0], 0x32, &offset, 1); break;
        case 0x2: sgSetFVFElement(&elements[0], 0x42, &offset, 2); break;
        case 0x4: sgSetFVFElement(&elements[2], 0x32, &offset, 4); break;
        case 0x8: sgSetFVFElement(&elements[2], 0x16, &offset, 8); break;
        case 0x10: sgSetFVFElement(&elements[3], 0x42, &offset, 0x10); break;
        case 0x20: sgSetFVFElement(&elements[3], 0x40, &offset, 0x20); break;
        case 0x40: sgSetFVFElement(&elements[9], 0x22, &offset, 0x40); break;
        case 0x80: sgSetFVFElement(&elements[10], 0x22, &offset, 0x80); break;
        case 0x100: sgSetFVFElement(&elements[11], 0x22, &offset, 0x100); break;
        case 0x200: sgSetFVFElement(&elements[12], 0x22, &offset, 0x200); break;
        case 0x400: sgSetFVFElement(&elements[1], 0x42, &offset, 0x400); break;
        case 0x800: sgSetFVFElement(&elements[5], 0x42, &offset, 0x800); break;
        case 0x1000: sgSetFVFElement(&elements[12], 0x32, &offset, 0x1000); break;
        case 0x2000: sgSetFVFElement(&elements[7], 0x32, &offset, 0x2000); break;
        case 0x4000: sgSetFVFElement(&elements[8], 0x32, &offset, 0x4000); break;
        case 0x8000:
        case 0x10000:
            elements[3].type = flag == 0x8000 ? 0x42 : 0x40;
            elements[3].offset = offset1;
            elements[3].stream = 1;
            offset1 += sgFVFComponentSize_00170979(flag);
            break;
        case 0x20000: sgSetFVFElement(&elements[12], 0x16, &offset, 0x20000); break;
        case 0x40000: sgSetFVFElement(&elements[7], 0x16, &offset, 0x40000); break;
        case 0x80000: sgSetFVFElement(&elements[8], 0x16, &offset, 0x80000); break;
        case 0x100000: sgSetFVFElement(&elements[0], 0x31, &offset, 0x100000); break;
        case 0x200000: sgSetFVFElement(&elements[0], 0x41, &offset, 0x200000); break;
        case 0x400000: sgSetFVFElement(&elements[9], 0x21, &offset, 0x400000); break;
        case 0x800000: sgSetFVFElement(&elements[1], 0x41, &offset, 0x800000); break;
        case 0x1000000: sgSetFVFElement(&elements[5], 0x41, &offset, 0x1000000); break;
        }
    }
}

// The dirty-disc message (error or recovered) on its own frame: both textures
// must be loaded. Drawn as a quad at (0.25, 0.35) of size (0.5, 0.25), the
// texture flipped vertically; the scene state is restored afterwards. The
// statics at 0x0032C594/0x0032C59C (1,1)/(0,0) are initialised but not used.
// PON_TEST: args={0|1|0x100} ret=void seeds=128 poke=0x00312698:{0|0x4C000000|0x4C000000} poke=0x0031269C:{0x4C100000|0}
// PON_TEST: poke=0x003282D8:0x4D000000 poke=0x4D000000:0x002AD89C poke=0x4D000078:{0|1|0x100}
// PON_TEST: poke=0x0032C5B4:{0|0|1|2|4|8|0xF|0xA} poke=0x0032C5AC:float poke=0x0032C5A4:float
// PON_TEST: deref=0x001606F6:1:8
PON_FUNC(0x00161854) void sgDrawDirtyDiscScreen(u8 recovered) {
    if (g_mgDirtyDiscErrorTexture_00312698 == NULL || g_mgDirtyDiscRecoveredTexture_0031269C == NULL)
        return;
    sgGraphicsDevice* device = sgGraphicsDevice::s_instance;
    u8 inScene = device->m_inScene;
    if (inScene)
        device->EndScene();
    device->BeginScene();
    device->Clear(&g_colourBlack_002D6F50, 1.0f, g_sgClearAll);
    device->SetShader(g_sgShader_Screen_id, 0);
    device->SetBlendMode(1);
    device->SetCullMode(0);
    device->SetAlphaTestEnable(0);
    device->SetZEnable(0);
    device->SetZWriteEnable(0);
    if (!(g_sgDirtyDiscGuard & 1)) {
        g_sgDirtyDiscGuard |= 1;
        g_sgDirtyDiscSize[0] = 0.5f;
        g_sgDirtyDiscSize[1] = 0.25f;
    }
    if (!(g_sgDirtyDiscGuard & 2)) {
        g_sgDirtyDiscGuard |= 2;
        g_sgDirtyDiscPos[0] = 0.25f;
        g_sgDirtyDiscPos[1] = 0.35f;
    }
    if (!(g_sgDirtyDiscGuard & 4)) {
        g_sgDirtyDiscGuard |= 4;
        g_sgDirtyDiscUv0[0] = 0.0f;
        g_sgDirtyDiscUv0[1] = 0.0f;
    }
    if (!(g_sgDirtyDiscGuard & 8)) {
        g_sgDirtyDiscGuard |= 8;
        g_sgDirtyDiscUv1[0] = 1.0f;
        g_sgDirtyDiscUv1[1] = 1.0f;
    }
    device->SetTexture(0, recovered ? g_mgDirtyDiscRecoveredTexture_0031269C : g_mgDirtyDiscErrorTexture_00312698);
    f32 end[2];
    end[0] = g_sgDirtyDiscSize[0] + g_sgDirtyDiscPos[0];
    end[1] = g_sgDirtyDiscSize[1] + g_sgDirtyDiscPos[1];
    device->DrawQuad(g_sgDirtyDiscPos, end, &g_colourWhite_002D6F40, 0.0f, 1.0f, 1.0f, 0.0f);
    device->EndScene();
    if (inScene)
        device->BeginScene();
}

// std::_Copy_opt for pointers (memmove; a library instance placed here).
// PON_TEST: args=0x40000100,{0x40000100|0x40000104|0x40000110},0x40100100,ptr ret=ptr
PON_FUNC(0x00161A29) sgShader** sgShaderPtr_Copy_opt(sgShader** first, sgShader** last, sgShader** dest,
                                                     DkNonscalarPtrTag) {
    s32 count = last - first;
    memmove(dest, first, count * sizeof(sgShader*));
    return dest + count;
}

// Slot 57: the frame starts by presenting the previous one (SwapBackBuffer) and
// resetting the device state, then renders into the back buffer.
// PON_TEST: conv=thiscall ret=void use=dev poke=0x4F0002F8:0x4D000000 poke=0x4F00034C:0x4D100000
// PON_TEST: poke=0x4D000000:0x002ADF0C poke=0x4D100000:0x002ADF0C
PON_FUNC(0x00161A4F) void sgGraphicsDevice_Xbox::BeginScene() {
    m_frameBuffer->GetWidth();
    m_frameBuffer->GetHeight();
    m_resetPending = 1;
    sgGraphicsDevice::BeginScene();
    SwapBackBuffer();
    ResetStreamsAndTextures();
    D3DDevice_SetRenderStateNotInline(0x4F, 0);    // D3DRS_POINTOFFSETENABLE
    D3DDevice_SetRenderStateNotInline(0x51, 0);    // D3DRS_SOLIDOFFSETENABLE
    D3DDevice_SetRenderStateNotInline(0x50, 0);    // D3DRS_WIREFRAMEOFFSETENABLE
    D3DDevice_SetRenderStateNotInline(0xA2, 1);    // D3DRS_STENCILCULLENABLE
    D3DDevice_SetShaderConstantMode(0x11);
    SetDefaultShaderConstants();
    SetZFunc(2);
    SetZEnable(1);
    SetZWriteEnable(1);
    SetCullMode(0);
    SetColourWriteMask(0xF);
    SetRenderTarget(m_backBuffer);
    sgRect rect;
    m_renderTarget->GetRect(&rect);
    SetViewport(&rect);
}

// Slot 4: D3DRS_ZBIAS (0x95) = bias * 16, clamped to 0..16.
// PON_TEST: conv=thiscall args={0|0x3F800000|0x3E000000|0x3DFFFFFF|0xBF800000|0x41000000|0x7FC00000|0x3C000000} ret=void
// PON_TEST: use=cache poke=0x003282E0:{0|0x3F800000|0x7FC00000|0x3E000000}
PON_FUNC(0x00161B1A) void sgGraphicsDevice_Xbox::SetDepthBias(f32 bias) {
    if (m_stateCaching && bias == g_sgDepthBiasState)
        return;
    int value = (int)(bias * 16.0f);
    if (value < 0)
        value = 0;
    else if (value > 16)
        value = 16;
    D3DDevice_SetRenderStateNotInline(0x95, value);
    g_sgDepthBiasState = bias;
}

// Slot 32: a program of the shader manager (0xFFEEFFEE: the default one); its
// pixel shader is set now, its vertex shader when drawing.
// PON_TEST: conv=thiscall args={0|3|0xFFEEFFEE},int ret=void use=cache poke=0x4F0001B4:{0|3|0xFFEEFFEE}
// PON_TEST: poke=0x0036788C:0x4E000000 poke=0x4E000000:0x002AEBE0
PON_FUNC(0x00161B74) void sgGraphicsDevice_Xbox::SetShader(u32 id, int unused) {
    if (m_shaderId == id && m_stateCaching)
        return;
    m_shaderId = id;
    u32 program = id;
    if (id == 0xFFEEFFEE)
        program = m_defaultShaderId;
    SetPixelShader(((sgShaderManager_Xbox*)sgShaderManager::s_instance)->GetPixelShader(program));
}

// Slot 47: flags 1 colour, 2 z, 4 stencil.
// PON_TEST: conv=thiscall args=ptr,float,{0|1|2|4|7|6|8} ret=void
PON_FUNC(0x00161BB8) void sgGraphicsDevice_Xbox::Clear(const ColourF* colour, f32 depth, u32 flags) {
    u32 d3dFlags = 0;
    if (flags & 1)
        d3dFlags = 0xF0;
    if (flags & 2)
        d3dFlags |= 1;
    if (flags & 4)
        d3dFlags |= 2;
    D3DDevice_Clear(0, NULL, d3dFlags, colour->PackARGB(), depth, 0);
}

// Slot 48.
// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00161C05) sgRect* sgGraphicsDevice_Xbox::GetViewport(sgRect* ret) {
    return (sgRect*)((Vec4*)ret)->Copy_00038C0C((const Vec4*)&m_viewport);
}

// D3D's viewport from the rectangle, and the viewport scale / offset constants
// (x/y from the render target's size).
// PON_TEST: conv=thiscall ret=void seeds=128 use=dev poke=0x4F00034C:0x4D000000 poke=0x4D000000:0x002ADF0C
// PON_TEST: poke=0x4D000004:0x4C000000 poke=0x4C000004:{640|720|0x80000000} poke=0x4C000008:{480|576|1}
// PON_TEST: execute=0x0016094E,0x00169C26 poke=0x4F0001A4:float poke=0x4F0001A8:float poke=0x4F0001AC:float poke=0x4F0001B0:float
// PON_TEST: deref=0x0021C760:0:24
PON_FUNC(0x00161C18) void sgGraphicsDevice_Xbox::UpdateViewport() {
    sgRect rect;
    GetRenderTarget()->GetRect(&rect);
    f32 width = m_viewport.right - m_viewport.left;
    f32 height = m_viewport.bottom - m_viewport.top;
    m_viewportOffset[0] = rect.right * 0.5f;
    m_viewportScale[0] = width * 0.5f;
    m_viewportOffset[1] = rect.bottom * 0.5f;
    m_viewportScale[1] = 0.0f - height * 0.5f;
    ApplyDepthRange();
    struct {
        u32 x, y, width, height;
        f32 minZ, maxZ;
    } viewport;
    viewport.x = (u32)(s64)(x87)m_viewport.left;
    viewport.y = (u32)(s64)(x87)m_viewport.top;
    viewport.width = (u32)(s64)(x87)width;
    viewport.height = (u32)(s64)(x87)height;
    viewport.minZ = 0.0f;
    viewport.maxZ = 1.0f;
    D3DDevice_SetViewport(&viewport);
}

// Slot 49.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x00161D01) void sgGraphicsDevice_Xbox::SetViewport(const sgRect* rect) {
    ((Vec4*)&m_viewport)->Copy_00038C0C((const Vec4*)rect);
    UpdateViewport();
}

// Slot 51.
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x00161D1E) void sgGraphicsDevice_Xbox::SetWorldViewProjection(const Mat4* m) {
    m_worldViewProj = *m;
    UploadWorldViewProjection();
}

// world * view * projection.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00161D3B) void sgGraphicsDevice_Xbox::UpdateWorldViewProjection() {
    Mat4 worldView;
    worldView.SetProduct(&m_transforms[0], &m_transforms[1]);
    m_worldViewProj.SetProduct(&worldView, &m_transforms[2]);
    UploadWorldViewProjection();
}

// The current program's vertex shader with a vertex declaration.
// PON_TEST: conv=thiscall args=ptr ret=void poke=0x4F0001B4:{0|3|0xFFEEFFEE} poke=0x4F0001B8:{5|0xFFEEFFEE}
// PON_TEST: poke=0x0036788C:0x4E000000 poke=0x4E000000:0x002AEBE0
PON_FUNC(0x00161D7A) void sgGraphicsDevice_Xbox::LoadVertexShader(const void* declaration) {
    u32 id = m_shaderId;
    if (id == 0xFFEEFFEE)
        id = m_defaultShaderId;
    void* program = ((sgShaderManager_Xbox*)sgShaderManager::s_instance)->GetVertexShader(id);
    D3DDevice_LoadVertexShaderProgram(program, 0);
    m_vertexShaderId = id;
    D3DDevice_SelectVertexShaderDirect(declaration, 0);
}

// Slot 37: the D3D buffer embedded at +0x1C with the buffer's stride.
// PON_TEST: conv=thiscall args={0|1|3},{0|0x4C000000} ret=void use=cache
// PON_TEST: poke=0x4F0001C8:{0|0x4C000000} poke=0x4F0001CC:{0|0x4C000000} poke=0x4F0001D4:{0|0x4C000000}
// PON_TEST: poke=0x0032C5B8:{0|1}
PON_FUNC(0x00161DBC) void sgGraphicsDevice_Xbox::SetStreamSource(int stream, sgVertexBuffer* buffer) {
    sgVertexBuffer** slot = &m_streams[stream];
    if (*slot == buffer && m_stateCaching)
        return;
    u32 stride = 0;
    void* d3dBuffer = NULL;
    if (buffer != NULL) {
        stride = buffer->m_stride;
        d3dBuffer = buffer->m_d3dBuffer;
    }
    if (g_sgLockStreams != 0)
        D3DVertexBuffer_Lock2(d3dBuffer, 0);
    D3DDevice_SetStreamSource(stream, d3dBuffer, stride);
    *slot = buffer;
}

// Slot 62: index types 0 fan (7), 1 list (5), else strip (6).
// PON_TEST: conv=thiscall args=0x4C000000,0x4C100000,int,int ret=void use=dev poke=0x4F0001B4:{2|0xFFEEFFEE}
// PON_TEST: poke=0x4F000184:0x4E000000 poke=0x4E000008:0x4B000000 poke=0x4B000000:0x002AF478
// PON_TEST: poke=0x4C100000:0x002AD9EC poke=0x4C10000C:{0|1|2|3|-1}
PON_FUNC(0x00161E13) void sgGraphicsDevice_Xbox::DrawIndexedPrimitive(sgVertexBuffer* buffer, sgIndexBuffer* indices,
                                                                      int a, int b) {
    SetStreamSource(0, buffer);
    GetShaderObject(m_shaderId)->vf02();
    LoadVertexShader(buffer->m_declaration);
    int count = indices->m_count;
    const void* data = indices->GetIndices();
    int type = indices->m_type;
    u32 d3dType;
    if (type == 0)
        d3dType = 7;
    else if (type == 1)
        d3dType = 5;
    else
        d3dType = 6;
    D3DDevice_DrawIndexedVertices(d3dType, count, data);
    SetStreamSource(1, NULL);
}

// Slot 61: screen-quad vertices (stride 0x18) in the screen declaration; the
// vertex count is rounded down to whole primitives; unknown types draw nothing.
// PON_TEST: conv=thiscall args={0|1|2|3|4|5|6|-1},ptr,{0|1|2|3|4|5|6|7|-1|-5},int ret=void seeds=128 use=dev
// PON_TEST: poke=0x4F0001B4:{2|0xFFEEFFEE} poke=0x4F000184:0x4E000000 poke=0x4E000008:0x4B000000
// PON_TEST: poke=0x4E000000:0x4B000000 poke=0x4B000000:0x002AF478
PON_FUNC(0x00161E8A) void sgGraphicsDevice_Xbox::DrawPrimitiveUP(int type, const void* vertices, int count,
                                                                 int stride) {
    GetShaderObject(m_shaderId)->vf02();
    LoadVertexShader(g_sgScreenDeclaration);
    switch (type) {
    case 0: D3DDevice_DrawVerticesUP(7, count, vertices, g_sgQuadVertexStride); break;
    case 1: D3DDevice_DrawVerticesUP(5, count / 3 * 3, vertices, g_sgQuadVertexStride); break;
    case 2: D3DDevice_DrawVerticesUP(6, count, vertices, g_sgQuadVertexStride); break;
    case 3: D3DDevice_DrawVerticesUP(2, (count >> 1) << 1, vertices, g_sgQuadVertexStride); break;
    case 4: D3DDevice_DrawVerticesUP(4, count, vertices, g_sgQuadVertexStride); break;
    case 5: D3DDevice_DrawVerticesUP(8, (count >> 2) << 2, vertices, g_sgQuadVertexStride); break;
    }
    g_sgVerticesDrawn += count;
}

// Slot 59: `count` primitives (0: as many as the buffer holds).
// PON_TEST: conv=thiscall args={0|1|2|3|4|5|6},0x4C000000,{0|1|7},int ret=void seeds=128 use=dev
// PON_TEST: poke=0x4F0001B4:{2|0xFFEEFFEE} poke=0x4F000184:0x4E000000 poke=0x4E000008:0x4B000000
// PON_TEST: poke=0x4B000000:0x002AF478 poke=0x4C000008:{0|1|5|9|12|-7}
PON_FUNC(0x00161F46) void sgGraphicsDevice_Xbox::DrawPrimitive(int type, sgVertexBuffer* buffer, int count,
                                                               int unused) {
    SetStreamSource(0, buffer);
    GetShaderObject(m_shaderId)->vf02();
    LoadVertexShader(buffer->m_declaration);
    int vertices = buffer->m_vertexCount;
    u32 d3dType = 6;
    int primitives = 0;
    switch (type) {
    case 1:
        d3dType = 5;
        primitives = vertices / 3;
        break;
    case 2:
        primitives = vertices - 2;
        break;
    case 3:
        d3dType = 2;
        primitives = vertices / 2;
        break;
    case 4:
        d3dType = 4;
        primitives = vertices - 1;
        break;
    case 5:
        d3dType = 8;
        primitives = vertices / 4;
        break;
    }
    if (count != 0)
        primitives = count;
    D3DDevice_DrawVertices(d3dType, 0,
                           g_d3dPrimitiveVertexCount_0027EA58[d3dType].mul * primitives +
                               g_d3dPrimitiveVertexCount_0027EA58[d3dType].add);
    SetStreamSource(1, NULL);
}

// A white 4x4 texture for stages without one.
// PON_TEST: conv=thiscall ret=void stub=0x0017000B:0x4C000000 poke=0x4C000000:0x002AE7D8
// PON_TEST: stub=0x001705D4:0x4B000000 poke=0x4C000010:{16|32|0}
PON_FUNC(0x00161FF9) void sgGraphicsDevice_Xbox::CreateNullTexture() {
    m_nullTexture = sgTexture_Create_0017000B(4, 4, 1, 0, 1);
    void* bits = m_nullTexture->Lock(0);
    memset(bits, 0xFF, m_nullTexture->m_pitch * 4);
}

// The vertex declaration of an FVF, built once and kept (no bound on the 64 entries).
// PON_TEST: conv=thiscall args={0x61|0x41|0x101} ret=ptr seeds=64 poke=0x0032C56C:{0|1|2|3}
// PON_TEST: poke=0x00328430:{0x61|0x41} poke=0x00328534:{0x41|0x101|7}
PON_FUNC(0x00162035) sgVertexElement* sgGraphicsDevice_Xbox::GetFVFDeclaration(u32 fvf) {
    int count = g_sgFVFDeclarationCount;
    for (int i = 0; i < count; i++)
        if (fvf == g_sgFVFDeclarations[i].fvf)
            return g_sgFVFDeclarations[i].elements;
    sgFVFDeclaration* entry = &g_sgFVFDeclarations[count];
    g_sgFVFDeclarationCount = count + 1;
    entry->fvf = fvf;
    sgBuildFVFDeclaration(entry->elements, fvf);
    return entry->elements;
}

// Unbinds every stage while holding resource lock 1 (textures are being freed).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00162090) void sgGraphicsDevice_Xbox::UnbindTextures() {
    SX3ResourceLock lock(1);
    for (int stage = 0; stage < 4; stage++) {
        m_textures[stage] = NULL;
        D3DDevice_SetTexture(stage, NULL);
    }
}

// PON_TEST: args=ptr ret=void poke=0x40000100:{0|0x4C000000}
template <> PON_FUNC(0x001620D0) void suSafeDelete<XBBufferAllocator>(XBBufferAllocator*& p) {
    if (p != NULL) {
        delete p;
        p = NULL;
    }
}

// Slot 54: the target's colour and depth surfaces, viewport = the whole target.
// PON_TEST: conv=thiscall args=0x4C000000 ret=void use=dev poke=0x4C00001C:0x4C000100 poke=0x4C000000:0x002ADF0C
// PON_TEST: stub=0x0016A9A0:{0|0x4B000000} poke=0x4B00001C:0x4B000100
PON_FUNC(0x001620F0) void sgGraphicsDevice_Xbox::SetRenderTarget(sgRenderSurface* target) {
    void* depth = NULL;
    m_renderTarget = target;
    void* surface = *target->m_d3dSurface;
    sgRenderSurface* depthBuffer = target->GetDepthBuffer_0016A9A0();
    if (depthBuffer != NULL)
        depth = *depthBuffer->m_d3dSurface;
    sgRect rect;
    target->GetRect(&rect);
    SetViewport(&rect);
    D3DDevice_SetRenderTarget(surface, depth);
    UpdateViewport();
}

// Slot 50: 0 world, 1 view, 2 projection; other types only recompute.
// PON_TEST: conv=thiscall args={0|1|2|3|-1},ptr ret=void
PON_FUNC(0x00162150) void sgGraphicsDevice_Xbox::SetTransform(int type, const Mat4* m) {
    if ((u32)type < 3)
        m_transforms[type] = *m;
    UpdateWorldViewProjection();
}

// ==== start-up and shut-down ===========================================================================

// The video heap (the regions plus 48 KB, 16 KB aligned, from SXAlloc heap 2),
// the buffer allocator, the D3D device (640x480 or 720x480 progressive; PAL at
// 50 or 60 Hz; widescreen from the dashboard, dropped if the device cannot be
// made with it) with the frame, back and depth buffers as tiled surfaces, the
// callbacks, the null texture, the two depth ranges, the default states and the
// dirty-disc textures.
// PON_TEST: conv=thiscall ret=void seeds=256 use=dev stub=0x0004655D:0 stub=0x00046AC8:{0x83001234|0x83000000}
// PON_TEST: stub=0x00046D5B:{0x4C000000|0x4C000000|0} stub=0x0017BBAD:{0|1|9|0x48|0x41} stub=0x0017BBF6:{3|1|3|2}
// PON_TEST: poke=0x002E148D:{0|1|0x100} poke=0x002E14A0:{0x11|0x1121|0x1222} execute=0x0016028D
// PON_TEST: stub=0x00221270:{0|-1|0|-1} stub=0x001611AB:{0x4D000000|0x4D100000|0x4D200000}
// PON_TEST: poke=0x4D000000:0x002ADF0C poke=0x4D100000:0x002ADF0C poke=0x4D200000:0x002ADF0C
// PON_TEST: poke=0x4D00001C:0x4D000100 poke=0x4D10001C:0x4D100100 poke=0x4D20001C:0x4D200100
// PON_TEST: out=0x0016FD57:0:{0x12|0x2E} out=0x0016FD57:1:{0|1|4}
PON_FUNC(0x0016218C) void sgGraphicsDevice_Xbox::Init() {
    u32 heapSize = sgGpu_GetRegionOffset(12) + 0xC000;
    SXAlloc_SetThreadHeap(2, 1);
    u32 heap = (u32)SXAlloc_Alloc(heapSize + 0x4000, "XBoxVideoHeap", 0, 0, 0);
    sgGpu_SetHeap((heap + 0x3FFF) & 0xFFFFC000, heapSize);
    SXAlloc_SetThreadHeap(-1, 0);
    g_sgBufferAllocator = new (SG_GRAPHICSDEVICE_XBOX_FILE, 0x7B8) XBBufferAllocator(0x3200000);
    memset(&m_present, 0, sizeof(m_present));
    XGetVideoFlags();
    m_widescreen = XGetVideoFlags() & 1;
    u32 wide = g_sgWideBackBuffer ? 0x2D0 : 0x280;
    u32 width = 0x280;
    u32 height = 0x1E0;
    u32 backWidth;
    u32 backHeight;
    if (XGetVideoStandard() == 3) {
        backHeight = 0x1E0;
        m_present.flags = 0x120;
        m_present.presentationInterval = 0x80000000;
        m_present.refreshRate = (XGetVideoFlags() & 0x40) ? 60 : 50;
        backWidth = wide;
    } else {
        backWidth = wide;
        backHeight = 0x1E0;
        m_present.flags = 0x120;
        m_present.presentationInterval = 0x80000000;
        if (XGetVideoFlags() & 8) {
            width = 0x2D0;
            backWidth = wide;
            backHeight = 0x1E0;
            m_present.flags = 0x40;
            m_present.presentationInterval = 0x80000000;
        }
        m_present.refreshRate = 60;
    }
    m_present.autoDepthStencilFormat = g_sgDepthBufferFormat;
    m_present.backBufferHeight = height;
    m_present.backBufferCount = 1;
    m_present.enableAutoDepthStencil = 0;
    m_present.swapEffect = 3;
    m_present.flags |= m_widescreen ? 0x10 : 0;
    u32 multiSample = g_sgMultiSampleType;
    m_present.backBufferWidth = width;
    m_present.backBufferFormat = g_sgBackBufferFormat;
    m_present.multiSampleType = multiSample;
    if (multiSample == 0x1121) {
        backWidth = wide * 2;
    } else if (multiSample == 0x1222) {
        backHeight = 0x3C0;
        backWidth = wide * 2;
    }
    u32 format;
    u32 formatFlags;
    sgTexture_FormatToD3D_0016FD57(&format, &formatFlags, g_sgBackBufferFormat);
    formatFlags |= 2;
    char label[0x200];
    sprintf(label, "GPU: FrameBuffer (%dx%d)", width, height);
    sgGpu_SetLabel(label, 0x83F);
    sgGpu_SetCategory(1);
    m_frameBuffer = CreateRenderTarget(width, height, format, formatFlags, 1, NULL);
    sprintf(label, "GPU: BackBuffer (%dx%d)", backWidth, backHeight);
    sgGpu_SetLabel(label, 0x849);
    sgGpu_SetCategory(2);
    m_backBuffer = CreateRenderTarget(backWidth, backHeight, format, formatFlags, 1, NULL);
    sprintf(label, "GPU: DepthBuffer (%dx%d)", backWidth, backHeight);
    sgGpu_SetLabel(label, 0x854);
    sgGpu_SetCategory(3);
    u32 depthFormat;
    u32 depthFlags;
    sgTexture_FormatToD3D_0016FD57(&depthFormat, &depthFlags, g_sgDepthBufferFormat);
    depthFlags |= 2;
    m_depthBuffer = CreateRenderTarget(backWidth, backHeight, depthFormat, depthFlags, 1, NULL);
    sgGpu_SetLabel("WTF - I don't know what this is", 0x861);
    g_sgRemappedDepthBuffer = new (SG_GRAPHICSDEVICE_XBOX_FILE, 0x864) sgRemappedRenderSurface_Xbox(m_depthBuffer, 0);
    sgGpu_ResetLabel();
    m_frameBuffer->SetDepthBuffer(m_depthBuffer);
    m_backBuffer->SetDepthBuffer(m_depthBuffer);
    m_depthScale = 16777215.0f;
    m_present.bufferSurfaces[0] = *m_backBuffer->m_d3dSurface;
    m_present.bufferSurfaces[1] = *m_frameBuffer->m_d3dSurface;
    m_present.bufferSurfaces[2] = NULL;
    m_present.depthStencilSurface = *m_depthBuffer->m_d3dSurface;
    D3D_SetPushBufferSize(0x100000, 0x10000);
    if (Direct3D_CreateDevice(0, 1, NULL, 0x40, &m_present, &m_d3dDevice) < 0) {
        m_present.flags &= ~0x10u;
        m_widescreen = 0;
        if (Direct3D_CreateDevice(0, 1, NULL, 0x40, &m_present, &m_d3dDevice) < 0)
            return;
    }
    u32 size = m_frameBuffer->GetSize();
    m_tiles[0].flags = 0;
    m_tiles[0].pitch = m_frameBuffer->GetPitch();
    m_tiles[0].size = size;
    m_tiles[0].memory = m_frameBuffer->GetMemory();
    m_tiles[0].zOffset = 0;
    m_tiles[0].zStartTag = 0;
    D3DDevice_SetTile(0, &m_tiles[0]);
    size = m_backBuffer->GetSize();
    m_tiles[1].flags = 0;
    m_tiles[1].pitch = m_backBuffer->GetPitch();
    m_tiles[1].size = size;
    m_tiles[1].memory = m_backBuffer->GetMemory();
    m_tiles[1].zOffset = 0;
    m_tiles[1].zStartTag = 0;
    D3DDevice_SetTile(1, &m_tiles[1]);
    size = m_depthBuffer->GetSize();
    m_tiles[2].flags = 0x84000001;   // a compressed z buffer
    m_tiles[2].pitch = m_depthBuffer->GetPitch();
    m_tiles[2].size = size;
    m_tiles[2].memory = m_depthBuffer->GetMemory();
    m_tiles[2].zOffset = 0;
    m_tiles[2].zStartTag = 0;
    D3DDevice_SetTile(2, &m_tiles[2]);
    D3DDevice_SetVerticalBlankCallback(sgVBlankCallback);
    D3DDevice_SetSwapCallback(sgSwapCallback);
    D3DDevice_SetShaderConstantMode(0x11);
    D3DDevice_Unknown_0021CFB0(0);
    m_renderTarget = m_backBuffer;
    sgGpu_SetLabel("GPU: NullTexture", 0x8DB);
    CreateNullTexture();
    sgGpu_ResetLabel();
    SetDepthRangeParams(0, 0.01f, 0.0f, 0.01f);
    SetDepthRangeParams(1, 0.99f, 0.01f, 10000.0f);
    SetDepthRange(1);
    SetDepthRange(0);
    SetDefaultStates();
    m_resetPending = 0;
    mgLoadDirtyDiscErrorTexture();
    mgLoadDirtyDiscRecoveredTexture();
}

// std::_Uninitialized_copy of the vector's const_iterators (a class: the element
// loop 0x0015124C rather than memmove; the iterator tag is never initialised).
// PON_TEST: args=0x40000100,0x40000110,0x40100100,ptr ret=ptr
PON_FUNC(0x00162774) sgShader** sgShaderPtr_Uninitialized_copy(sgShaderPtrConstIter first, sgShaderPtrConstIter last,
                                                               sgShader** dest, DkAllocator& al) {
    return sgShaderPtr_Uninit_copy(first, last, dest, al, DkNonscalarPtrTag());
}

// The sgShader objects of every program.
// PON_TEST: conv=thiscall ret=void poke=0x0036788C:0x4E000000 poke=0x4E000000:0x002AEBE0
// PON_TEST: stub=0x00171A49:{0|1|3|-1} poke=0x4F000184:0x4C000000
PON_FUNC(0x00162791) void sgGraphicsDevice_Xbox::ReleaseShaders() {
    int count = sgShaderManager::s_instance->GetShaderCount();
    for (int i = 0; i < count; i++)
        suSafeDelete(m_shaders.m_first[i]);
    m_shaders._Tidy();
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001627CC) void sgGraphicsDevice_Xbox::Shutdown() {
    suSafeDelete(m_frameBuffer);
    suSafeDelete(m_backBuffer);
    suSafeDelete(m_depthBuffer);
    suSafeDelete(g_sgRemappedDepthBuffer);
    D3DDevice_Release();
    ReleaseShaders();
    suSafeDelete(g_sgBufferAllocator);
}

// Slot 34.
// PON_TEST: conv=thiscall args={0|1|5} ret=ptr poke=0x4F000184:0x4C000000
PON_FUNC(0x00162819) sgShader* sgGraphicsDevice_Xbox::GetShaderObject(u32 id) {
    return m_shaders.m_first[id];
}

// PON_TEST: conv=thiscall ret=void poke=0x0032C568:{0|0x4F000100}
PON_FUNC(0x0016282B) sgGraphicsDevice_Xbox::~sgGraphicsDevice_Xbox() {
    Shutdown();
    s_instance = NULL;
}

// Slot 52.
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00162878) Mat4* sgGraphicsDevice_Xbox::GetWorldViewProjection() {
    return &m_worldViewProj;
}

// ==== vector<sgShader*> (members with an EH frame of their own) ========================================

// vector<T>::_Xlen(): throws length_error("vector<T> too long"); _CxxThrowException
// never returns (config/noreturn.tsv), the `int3` after it cannot run.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0016289B) void sgShaderPtrVector::_Xlen() const {
    sgDeviceThrow<std::length_error>("vector<T> too long", &g_throwInfo_length_error);
}

// vector<sgShader*>::_Insert_n(where, count, value) (as SG_Shader.cpp's twin).
// PON_TEST: conv=thiscall ret=void seeds=512 execute=0x0015E4FC,0x00171A00 stub=0x00046D72:0x4C000000
// PON_TEST: poke=0x4F000104:{0|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000004|0x4D00000C}
// PON_TEST: poke=0x4F00010C:{0x4D000008|0x4D000020|0x40000000}
// PON_TEST: args={0x4D000000|0x4D000004},{0|1|2|3|0xFFFFFFF0},ptr
PON_FUNC(0x001628DB) void sgShaderPtrVector::_Insert_n(sgShaderPtrIter where, u32 count, sgShader* const& value) {
    sgShader* tmp = value;
    u32 cap = capacity();
    if (count == 0)
        return;
    if (max_size() - size() < count)
        _Xlen();
    if (cap < size() + count) {
        cap = max_size() - cap / 2 < cap ? 0 : cap + cap / 2;   // grow by half if possible
        if (cap < size() + count)
            cap = size() + count;
        sgShader** newVec = (sgShader**)::operator new(cap * sizeof(sgShader*));
        sgShader** ptr = sgShaderPtr_Uninitialized_copy(m_first, where.m_ptr, newVec, m_alval);
        ptr = _Ufill(ptr, count, tmp);
        sgShaderPtr_Uninitialized_copy(where.m_ptr, m_last, ptr, m_alval);
        count += size();
        if (m_first != 0)
            ::operator delete(m_first);
        m_end = newVec + cap;
        m_last = newVec + count;
        m_first = newVec;
    } else if ((u32)(m_last - where.m_ptr) < count) {
        sgShaderPtr_Uninitialized_copy(where.m_ptr, m_last, where.m_ptr + count, m_alval);
        _Ufill(m_last, count - (m_last - where.m_ptr), tmp);
        m_last += count;
        sgShader** end = m_last - count;
        for (sgShader** p = where.m_ptr; p != end; ++p)
            *p = tmp;
    } else {
        sgShader** oldEnd = m_last;
        m_last = sgShaderPtr_Uninitialized_copy(oldEnd - count, oldEnd, oldEnd, m_alval);
        sgShaderPtr_copy_backward(where.m_ptr, oldEnd - count, oldEnd);
        sgShader** end = where.m_ptr + count;
        for (sgShader** p = where.m_ptr; p != end; ++p)
            *p = tmp;
    }
}

// vector<sgShader*>::reserve(count). Its catch block (0x00162AE1: frees the new
// array and rethrows) is EH code, not a function (config/not_functions.d).
// PON_TEST: conv=thiscall ret=void seeds=256 execute=0x0015E4FC,0x00171A00 stub=0x00046D72:0x4C000000
// PON_TEST: poke=0x4F000104:{0|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000008|0x4D000018}
// PON_TEST: poke=0x4F00010C:{0x4D000018|0x4D000040} args={0|1|3|5|8|0x20000000|0x40000000}
PON_FUNC(0x00162A55) void sgShaderPtrVector::reserve(u32 count) {
    if (max_size() < count)
        _Xlen();
    if (capacity() < count) {
        sgShader** ptr = (sgShader**)::operator new(count * sizeof(sgShader*));
        sgShaderPtrConstIter first = {m_first};
        sgShaderPtrConstIter last = {m_last};
        sgShaderPtr_Uninitialized_copy(first, last, ptr, m_alval);
        u32 n = size();
        if (m_first != 0)
            ::operator delete(m_first);
        m_end = ptr + count;
        m_last = ptr + n;
        m_first = ptr;
    }
}

// vector<sgShader*>::insert(where, value).
// PON_TEST: conv=thiscall args=ptr,{0x4D000000|0x4D000004|0x4D000010},ptr ret=ptr
// PON_TEST: poke=0x4F000104:{0|0x4D000000|0x4D000004} stub=0x0015E4FC:{0|1|3}
PON_FUNC(0x00162AF4) sgShaderPtrIter* sgShaderPtrVector::insert(sgShaderPtrIter* ret, sgShaderPtrIter where,
                                                               sgShader* const& value) {
    u32 off = size() == 0 ? 0 : where.m_ptr - m_first;
    _Insert_n(where, 1, value);
    ret->m_ptr = m_first + off;
    return ret;
}

// vector<sgShader*>::push_back.
// PON_TEST: conv=thiscall args=ptr ret=void seeds=128 execute=0x0015E4FC,0x00171A00,0x00115E2E
// PON_TEST: poke=0x4F000104:{0|0x4D000000|0x4D000000} poke=0x4F000108:{0x4D000000|0x4D000004|0x4D000008}
// PON_TEST: poke=0x4F00010C:{0x4D000004|0x4D000008|0x4D000010} poke=0x40000100:{0x4C000000|0x4C000100}
PON_FUNC(0x00162B31) void sgShaderPtrVector::push_back(sgShader* const& value) {
    if (size() < capacity()) {
        m_last = _Ufill(m_last, 1, value);
    } else {
        sgShaderPtrIter ignored;
        insert(&ignored, end(), value);
    }
}

// The shader objects by program id, the screen declaration and the default program.
// PON_TEST: conv=thiscall ret=void seeds=64 poke=0x0036788C:0x4E000000 poke=0x4E000000:0x002AEBE0
// PON_TEST: stub=0x00171A49:{0|1|3|-1} poke=0x002E2308:{0|5}
PON_FUNC(0x00162B71) void sgGraphicsDevice_Xbox::InitShaders() {
    m_defaultShaderId = g_sgShader_Screen_id;
    m_shaderId = g_sgShader_Screen_id;
    sgShaderManager* manager = sgShaderManager::s_instance;
    int count = manager->GetShaderCount();
    m_shaders.reserve(count);
    for (int i = 0; i < count; i++) {
        sgShader* shader = manager->GetShaderByID(i);
        m_shaders.push_back(shader);
    }
    sgParseVertexDeclaration(g_sgScreenDeclaration, g_sgScreenDeclarationTokens);
    g_sgScreenShaderId = manager->GetShaderID(g_sgShader_Screen_name);
}

// PON_TEST: conv=thiscall ret=void use=dev
PON_FUNC(0x00162BFE) void sgGraphicsDevice_Xbox::Initialise() {
    Init();
    InitShaders();
    BeginScene();
    EndScene();
    BeginScene();
    EndScene();
    m_resetPending = 1;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00162C3E) sgGraphicsDevice_Xbox::sgGraphicsDevice_Xbox() {
    m_nullTexture = NULL;
    m_shaderId = 0xFFEEFFEE;
    m_pixelShader = 0;
    m_d3dDevice = NULL;
    m_widescreen = 0;
    m_resetPending = 1;
    s_instance = this;
    m_stateCaching = 1;
    RtlInitializeCriticalSection(&m_lock);
    Initialise();
}
