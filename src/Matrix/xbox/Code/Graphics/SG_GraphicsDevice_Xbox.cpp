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

// Viewport jitter (another file; hypothesis): whether it is on, and the offset it adds.
u8 sgViewportJitter_IsOn_0016FD01();
PON_REF(0x0016FD01, &sgViewportJitter_IsOn_0016FD01);
void sgViewportJitter_Apply_0016FD25(f32* scaleX, f32* scaleY, f32* offsetX, f32* offsetY);
PON_REF(0x0016FD25, &sgViewportJitter_Apply_0016FD25);

// The dirty-disc screen's textures and loaders (MG_Display.cpp).
extern sgTexture* g_mgDirtyDiscErrorTexture_00312698;
PON_REF(0x00312698, &g_mgDirtyDiscErrorTexture_00312698);
extern sgTexture* g_mgDirtyDiscRecoveredTexture_0031269C;
PON_REF(0x0031269C, &g_mgDirtyDiscRecoveredTexture_0031269C);
void mgLoadDirtyDiscErrorTexture();       // 0x00158E57
void mgLoadDirtyDiscRecoveredTexture();   // 0x00158EDB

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
// Not validated: the emulated rdtsc reads the host clock, so the two runs differ.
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
// PON_TEST: conv=thiscall args={0|2|5|7} ret=void use=cache poke=0x003282E4:{0|2|7} execute=0x00160A6F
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
// PON_TEST: conv=thiscall args={0x3F800000|0x3F000000|0x3F7FFFFF|0x3E4CCCCD|0x3B808081|0x3C808081|0xBF800000|0x40000000|0x4F000000} ret=void
PON_FUNC(0x00160B0A) void sgGraphicsDevice_Xbox::SetAlphaRef(f32 ref) {
    D3DDevice_SetRenderStateNotInline(0x3D, (u32)(s64)((x87)ref * 255.0f) & 0xFF);
}

// Slot 12: D3DRS_ALPHAFUNC (0x3A).
// PON_TEST: conv=thiscall args={0|3|6|9} ret=void execute=0x00160A6F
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
// PON_TEST: conv=thiscall args={0|1|5|7|8} ret=void execute=0x00160A6F
PON_FUNC(0x00160D03) void sgGraphicsDevice_Xbox::SetStencilFunc(int cmp) {
    D3DDevice_SetRenderStateNotInline(0x46, sgCmpToD3D(cmp));
}

// Slot 27: D3DRS_STENCILPASS (0x45).
// PON_TEST: conv=thiscall args={0|1|2|5|7|9} ret=void execute=0x00160C7C
PON_FUNC(0x00160D17) void sgGraphicsDevice_Xbox::SetStencilPassOp(int op) {
    D3DDevice_SetRenderStateNotInline(0x45, sgStencilOpToD3D(op));
}

// Slot 28: D3DRS_STENCILFAIL (0x91).
// PON_TEST: conv=thiscall args={0|1|3|6|-1} ret=void execute=0x00160C7C
PON_FUNC(0x00160D2B) void sgGraphicsDevice_Xbox::SetStencilFailOp(int op) {
    D3DDevice_SetRenderStateNotInline(0x91, sgStencilOpToD3D(op));
}

// Slot 31: D3DRS_STENCILZFAIL (0x44).
// PON_TEST: conv=thiscall args={0|2|4|7|8} ret=void execute=0x00160C7C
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
