// SG_Texture_Xbox.cpp - the Xbox textures sgTexture_Xbox and sgTextureCube_Xbox
// (Z:\M3\Code\Matrix\xbox\Code\Graphics\SG_Texture_Xbox.cpp, its __FILE__ in the cube's
// constructor; 0x00170337-0x001707EC).
//
// A texture registers a D3D texture header over its texel memory: given by the caller
// (render surfaces, movie textures, cube faces) or taken from the video heap region of
// the current category (sgGpu_*), else allocated from SXAlloc heap 2, cleared and
// aligned. Locking goes through the graphics device's lock. A cube texture keeps one
// level of six faces in one block and makes a 2D texture and a render surface per face.
//
// Bounds: follows SG_Texture.cpp; .rdata: the warning 0x002AE800, the file name
// 0x002AE844 and the vftables of sgTexture_Xbox (0x002AE7D8) and sgTextureCube_Xbox
// (0x002AE884). SG_VertexBuffer.cpp follows at 0x001707ED.
#include <pon/pon.h>

#include <pon/crt.h>

#include "Matrix/Shared/Streaming/SX3ResourceManager.h"   // suCriticalSection
#include "Matrix/xbox/Code/Graphics/SG_Texture_Xbox.h"
#include "SG/SG_GraphicsDevice.h"
#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"

// ---- XDK (D3D8 / XGraphics) ----------------------------------------------------------------------
extern "C" void __stdcall D3DDevice_SetTexture(u32 stage, void* texture);
extern "C" void __stdcall D3DTexture_LockRect(void* texture, u32 level, XBLockedRect* locked, const void* rect,
                                              u32 flags);
extern "C" void __stdcall D3DResource_Register(void* resource, u32 base);
extern "C" u32 __stdcall D3DResource_AddRef(void* resource);
extern "C" u32 __stdcall XGSetTextureHeader(u32 width, u32 height, u32 levels, u32 usage, u32 format, u32 pool,
                                            void* texture, u32 data, u32 pitch);
extern "C" u32 __stdcall XGSetCubeTextureHeader(u32 edgeLength, u32 levels, u32 usage, u32 format, u32 pool,
                                                void* texture, u32 data, u32 pitch);

// ---- other files' code ---------------------------------------------------------------------------
// The pitch of a tiled surface row (XBFont.cpp area).
u32 XB_TilePitch(u32 width, u32 bits);   // 0x00177A5F
// A render surface over a texture (SG_RenderSurface.cpp's sgRenderSurface::Create).
sgRenderSurface* sgRenderSurface_Create_00169BDD(sgTexture* texture);
PON_REF(0x00169BDD, &sgRenderSurface_Create_00169BDD);

// ---- sgTextureCube_Xbox (first part) -------------------------------------------------------------
// PON_TEST: conv=thiscall args=int ret=ptr
PON_FUNC(0x00170337) u8* sgTextureCube_Xbox::GetLevelData(s32 level) {
    return m_faceData;
}

// ---- sgTexture_Xbox ------------------------------------------------------------------------------
// The destructor only unbinds every texture (the D3D header and the memory are left).
// PON_TEST: conv=thiscall ret=void poke=0x0032C568:0x40700000
PON_FUNC(0x0017033D) sgTexture_Xbox::~sgTexture_Xbox() {
    sgGraphicsDevice_Xbox::s_instance->UnbindTextures();
}

// PON_TEST: conv=thiscall args=int ret=void
PON_FUNC(0x0017037B) void sgTexture_Xbox::Bind(s32 stage) {
    D3DDevice_SetTexture(stage, m_d3d);
}

// PON_TEST: conv=thiscall args=int,ptr,int ret=void poke=0x0032C568:0x40700000 shallow=0x0014A7A0
PON_FUNC(0x0017038B) void sgTexture_Xbox::LockRect(s32 level, XBLockedRect* out, u32 flags) {
    suCriticalSection lock(&sgGraphicsDevice_Xbox::s_instance->m_lock);
    D3DTexture_LockRect(m_d3d, level, out, NULL, flags);
}

// PON_TEST: conv=thiscall args=int ret=void poke=0x0032C568:0x40700000 shallow=0x0014A7A0
PON_FUNC(0x001703C8) void sgTexture_Xbox::UnlockRect(s32 level) {
    suCriticalSection lock(&sgGraphicsDevice_Xbox::s_instance->m_lock);
}

// PON_TEST: conv=thiscall args=int ret=ptr out=0x0017038B:1@4:{0|0x40500000}
PON_FUNC(0x001703ED) u8* sgTexture_Xbox::Lock(s32 level) {
    XBLockedRect locked;
    LockRect(level, &locked, 0);
    return (u8*)locked.pBits;
}

// PON_TEST: conv=thiscall args=int ret=void
PON_FUNC(0x00170407) void sgTexture_Xbox::Unlock(s32 level) {
    UnlockRect(level);
}

// ---- sgTextureCube_Xbox (second part) ------------------------------------------------------------
// PON_TEST: conv=thiscall args=int ret=void
PON_FUNC(0x0017040C) void sgTextureCube_Xbox::Bind(s32 stage) {
    D3DDevice_SetTexture(stage, m_d3d);
}

// PON_TEST: conv=thiscall args={0|1|5} ret=ptr
PON_FUNC(0x0017041C) sgTexture* sgTextureCube_Xbox::GetFaceTexture(s32 face) {
    return m_faces[face];
}

// PON_TEST: conv=thiscall args={0|1|5} ret=ptr
PON_FUNC(0x00170427) sgRenderSurface* sgTextureCube_Xbox::GetFaceSurface(s32 face) {
    return m_surfaces[face];
}

// PON_TEST: args=int,{1|2|4|0x80|0x4000|3} ret=int seeds=96
PON_FUNC(0x00170432) u32 AlignUpU32(u32 value, u32 align) {
    u32 remainder = value % align;
    if (remainder != 0)
        value = value - remainder + align;
    return value;
}

// The size warning compares unsigned (negative sizes warn too). The original also pushes
// the allocation size before sgGpu_GetCategory (an argument neither function reads).
// "dev": the device (its lock), the video heap's answer, SXAlloc's answer.
// PON_FIXTURE dev: poke=0x0032C568:0x40700000 stub=0x001602A6:{0|0x40800000} stub=0x00046AC8:{0x40900000}
// PON_FIXTURE dev: execute=0x0016FE6B,0x0016FF95,0x00170432
// PON_TEST: conv=thiscall args={0x40|0x400|0x3FF|-1},{0x20|0x400|8},int,{0|1|2|7|8},{0|1|2|3|0x101},{0|0|0x40600000}
// PON_TEST: ret=ptr seeds=128 use=dev stub=0x0022F364:{0x100|0x2000|0x2001}
// PON_TEST: stub=0x00177A5F:{0x100|0x200}
PON_FUNC(0x0017044B) sgTexture_Xbox::sgTexture_Xbox(s32 width, s32 height, s32 levels, s32 format, u32 flags,
                                                    u8* memory) {
    m_memory = memory;
    if ((u32)width >= 0x400 || (u32)height >= 0x400)
        RimTrace("\nSG PERFORMANCE WARNING: sgTexture_Xbox() texture size: (%dx%d).\n\n", width, height);
    m_width = width;
    m_height = height;
    m_levels = levels;
    m_format = format;
    m_flags = flags;
    u32 d3dFormat = sgTexture_ToD3DFormat(format, flags);
    u32 align = 0x80;
    u8 tiled = (u8)(flags >> 1) & 1;
    s32 pitch = sgTexture_GetPitch(format, width);
    if (tiled) {
        pitch = XB_TilePitch(width, 0x20);
        align = 0x4000;
    }
    m_pitch = pitch;
    u32 size = XGSetTextureHeader(width, height, levels, 0, d3dFormat, 0, m_d3d, 0, pitch);
    if (tiled)
        size = pitch * height;
    size = AlignUpU32(size, align);
    m_size = size;
    u8* data = m_memory;
    if (data == NULL) {
        u32 allocSize = size + align;
        SXAlloc_SetThreadHeap(2, 1);
        m_memory = (u8*)sgGpu_TakeRegionAddress(sgGpu_GetCategory());
        if (m_memory == NULL)
            m_memory = (u8*)SXAlloc_Alloc(allocSize, sgGpu_GetLabel(), 0, NULL, 0);
        SXAlloc_SetThreadHeap(-1, 0);
        memset(m_memory, 0, allocSize);
        data = (u8*)(((u32)m_memory + align - 1) & ~(align - 1));
    }
    D3DResource_Register(m_d3d, (u32)data);
    m_data = data;
    D3DResource_AddRef(m_d3d);
}

// Level 0's memory. For any other level the original never returns: it halves the size
// (at least 4 for the block formats) in a loop without an exit; the offset it was meant
// to add up was optimised away. The barrier keeps clang from removing the loop; such
// runs end with the same timeout in both builds.
// PON_TEST: conv=thiscall args={0|0|0|0|0|1|-1} ret=ptr seeds=24 poke=0x4F000118:{0|7|8} execute=0x0016FF23
PON_FUNC(0x001705D4) u8* sgTexture_Xbox::GetLevelData(s32 level) {
    if (level == 0)
        return m_data;
    s32 width = m_width;
    s32 height = m_height;
    s32 format = m_format;
    sgGetBitsPerPixel(format);
    for (;;) {
        width >>= 1;
        height >>= 1;
        if (format == 7 || format == 8) {
            if (width < 4)
                width = 4;
            if (height < 4)
                height = 4;
        }
        __asm__ volatile("" : "+r"(width), "+r"(height));
    }
}

// One level of six square faces; each face is also a 2D texture over its part of the
// memory, with a render surface. Format flags 9: swizzled, bit 3 (cube; hypothesis).
// PON_TEST: conv=thiscall args={8|0x40|0x100},{0|1|7},{0|0|0x40600000} ret=ptr seeds=96 use=dev
// PON_TEST: stub=0x0022F38E:{0x200|0x1000|0x1001} stub=0x0022F364:{0x80|0x400}
// PON_TEST: stub=0x00046D5B:{0x40A00000|0x40A00000|0} stub=0x00169BDD:{0x40B00000|0} shallow=0x0014A7A0
PON_FUNC(0x0017060F) sgTextureCube_Xbox::sgTextureCube_Xbox(s32 size, s32 format, u8* memory) {
    m_memory = memory;
    m_width = size;
    m_height = size;
    m_levels = 1;
    m_format = format;
    m_flags = 9;
    u32 d3dFormat = sgTexture_ToD3DFormat(format, 9);
    s32 pitch = sgTexture_GetPitch(format, size);
    m_pitch = pitch;
    u32 bytes = AlignUpU32(XGSetCubeTextureHeader(size, 1, 0, d3dFormat, 0, m_d3d, 0, pitch), 0x80);
    m_size = bytes;
    u8* data = m_memory;
    if (data == NULL) {
        u32 allocSize = bytes + 0x80;
        SXAlloc_SetThreadHeap(2, 1);
        m_memory = (u8*)sgGpu_TakeRegionAddress(sgGpu_GetCategory());
        if (m_memory == NULL)
            m_memory = (u8*)SXAlloc_Alloc(allocSize, sgGpu_GetLabel(), 0, NULL, 0);
        SXAlloc_SetThreadHeap(-1, 0);
        memset(m_memory, 0, allocSize);
        data = (u8*)(((u32)m_memory + 0x7F) & ~0x7Fu);
    }
    D3DResource_Register(m_d3d, (u32)data);
    m_faceData = data;
    {
        suCriticalSection lock(&sgGraphicsDevice_Xbox::s_instance->m_lock);
        D3DResource_AddRef(m_d3d);
    }
    u8 faceHeader[0x14];
    u32 faceBytes = XGSetTextureHeader(size, size, 1, 0, d3dFormat, 0, faceHeader, 0, pitch);
    u32 offset = 0;
    for (s32 face = 0; face < 6; face++) {
        u8* faceData = m_faceData + offset;
        sgTexture_Xbox* texture = new ("Z:\\M3\\Code\\Matrix\\xbox\\Code\\Graphics\\SG_Texture_Xbox.cpp", 0x178)
            sgTexture_Xbox(size, size, 1, format, 9, faceData);
        m_faces[face] = texture;
        m_surfaces[face] = sgRenderSurface_Create_00169BDD(texture);
        offset += faceBytes;
    }
}

// The destructor is empty: the faces' textures and surfaces are not freed.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x001707E8) sgTextureCube_Xbox::~sgTextureCube_Xbox() {}
