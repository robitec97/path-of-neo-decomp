// SG_RenderSurface_Xbox.cpp - the Xbox render surfaces
// (Z:\M3\Code\Matrix\xbox\Code\Graphics\SG_RenderSurface_Xbox.cpp),
// 0x0016A3A9-0x0016A9DF: sgRenderSurface_Xbox (a texture's memory as render
// target, one D3D surface header per mip level) and sgRemappedRenderSurface_Xbox
// (another format's surface and texture headers over a surface's memory).
//
// Bounds (see docs/findings/SG_RenderSurface_Xbox.md): the __FILE__ (0x002ADF4C)
// is used by the constructors (0x0016A635, 0x0016A721); the file starts after
// the blur (SG_RenderSurface.cpp, 0x0016A2E6) and ends with
// sgRemappedRenderSurface_Xbox's deleting destructor (0x0016A9C4);
// SG_SX3ResourceManager.cpp follows at 0x0016A9E0. .rdata 0x002ADF0C-0x002ADF93
// (the two vftables, the __FILE__), .data 0x002E18CC (the last mip level's
// shade), .bss 0x0033EBD4-0x0033EBDF (ToTexCoord's half-texel static).
// The functions are in link order.
#include "SG/SG_RenderSurface.h"

#include "SG/Shaders/SG_ShaderPrograms.h"

#define SG_RENDERSURFACE_XBOX_FILE "Z:\\M3\\Code\\Matrix\\xbox\\Code\\Graphics\\SG_RenderSurface_Xbox.cpp"

// Tracked allocation (SXAlloc.cpp, 0x00046D5B); `throw()`: null-checked as MSVC does.
void* operator new(unsigned int size, const char* file, int line) throw();
void operator delete(void* p);   // 0x0004697B (SXAlloc.cpp)

// =====================================================================================
// Externals
// =====================================================================================
// The colour white (1, 1, 1, 1; SG_GraphicsDevice_Xbox.cpp's name).
extern const ColourF g_colourWhite_002D6F40;
PON_REF(0x002D6F40, &g_colourWhite_002D6F40);

// SG_Texture.cpp: an sg texture format's D3D format (with the format flags)
// and its bits per texel.
u32 sgTexture_FormatToD3D_0016FE6B(s32 format, u32 flags);
PON_REF(0x0016FE6B, &sgTexture_FormatToD3D_0016FE6B);
s32 sgTexture_FormatBits_0016FF23(s32 format);
PON_REF(0x0016FF23, &sgTexture_FormatBits_0016FF23);

// The XDK (XGraphics, D3D8; __stdcall; config/symbols.d/SG_RenderSurface_Xbox.tsv).
extern "C" void __stdcall XGSetSurfaceHeader(u32 width, u32 height, u32 format, sgD3DSurface* surface, u32 data,
                                             u32 pitch);
extern "C" void __stdcall XGSetTextureHeader(u32 width, u32 height, u32 levels, u32 usage, u32 format, u32 pool,
                                             sgD3DTexture* texture, u32 data, u32 pitch);
extern "C" void __stdcall D3DResource_Register(void* resource, u32 base);

// =====================================================================================
// Data
// =====================================================================================
PON_DATA(0x002E18CC) f32 g_sgMipmapLastShade = 0.6f;   // the colour the last mip level is copied with
PON_DATA(0x0033EBD4) sgSurfaceVec2 g_sgTexCoordHalf;   // function-local static of ToTexCoord
PON_DATA(0x0033EBDC) u32 g_sgTexCoordHalfGuard;        // its initialisation guard

// =====================================================================================
// sgRenderSurface_Xbox
// =====================================================================================
// Frees the level surface headers and their array, deletes the texture (a real
// sgTexture_Xbox: its deleting destructor, stubbed) and the level array (the
// level surfaces themselves are not deleted); then sgRenderSurface's implicit
// destructor (suNonCopyable's out-of-line copy). The headers are freed without
// NULL tests, the arrays as MSVC does (`delete` of plain pointers).
// PON_TEST: conv=thiscall ret=void poke=0x4F000114:0x40000000 poke=0x40000000:0x002AE7D8
// PON_TEST: poke=0x4000000C:{0|1|3} poke=0x4F00011C:{0x41000000|0} poke=0x4F000120:{0x42000000|0}
PON_FUNC(0x0016A3A9) sgRenderSurface_Xbox::~sgRenderSurface_Xbox() {
    s32 levels = m_xboxTexture->m_levels;
    for (s32 i = 0; i < levels; i++)
        operator delete(m_levelSurfaces[i]);
    operator delete(m_levelSurfaces);
    if (m_xboxTexture)
        delete m_xboxTexture;
    if (m_levels)
        operator delete(m_levels);
}

// Slot 9: texture coordinates of a point given in [0, 1]: scaled by the
// texture coordinate scale, plus half a texel (a function-local static,
// initialised once; divided by the size for swizzled textures, whose
// coordinates are normalized).
// The texture is a real sgTexture_Xbox; the size slots are stubbed.
// PON_TEST: conv=thiscall args=ptr,0x40100100 ret=ptr poke=0x4F000100:0x002ADF0C stub=0x00162EFA:0x40000000
// PON_TEST: poke=0x4000001C:{0|1|2|3} poke=0x0033EBDC:{0|0|1|3} poke=0x0033EBD4:{0x3F000000|0x3E800000}
// PON_TEST: poke=0x0033EBD8:0x3F000000 poke=0x4F00010C:{0x3F800000|0x44200000} poke=0x4F000110:float
// PON_TEST: poke=0x40100100:float poke=0x40100104:float stub=0x00169F58:{1|640|0x80000001|3}
// PON_TEST: stub=0x00154E95:{1|480|0xFFFFFFFF|7}
PON_FUNC(0x0016A420) sgSurfaceVec2* sgRenderSurface_Xbox::ToTexCoord(sgSurfaceVec2* out, const sgSurfaceVec2* in) {
    f32 scaleX = m_scaleX;
    f32 scaleY = m_scaleY;
    u8 swizzled = GetTexture()->m_flags & 1;
    if (!(g_sgTexCoordHalfGuard & 1)) {
        g_sgTexCoordHalfGuard |= 1;
        g_sgTexCoordHalf.x = 0.5f;
        g_sgTexCoordHalf.y = 0.5f;
    }
    sgSurfaceVec2 half = g_sgTexCoordHalf;
    if (swizzled) {
        half.x = (f32)((x87)half.x / (x87)(u32)GetWidth());
        half.y = (f32)((x87)half.y / (x87)(u32)GetHeight());
    }
    out->x = in->x * scaleX + half.x;
    out->y = in->y * scaleY + half.y;
    return out;
}

// Slot 10: draws into the surface (the device's target kept for End).
// PON_TEST: conv=thiscall ret=void poke=0x003282D8:0x45000000 poke=0x45000000:0x002AD89C
PON_FUNC(0x0016A4F8) void sgRenderSurface_Xbox::Begin() {
    sgGraphicsDevice* device = sgGraphicsDevice::s_instance;
    m_previousTarget = device->GetRenderTarget();
    device->SetRenderTarget(this);
}

// Slot 14: each level of a mipmapped surface drawn from the one above it
// (filtered, no z, no culling), the last one in grey (the shade 0.6: fades
// distant detail; hypothesis); mip filtering reset at the end.
// The levels are real surfaces; the device is the real one (slots stubbed).
// PON_TEST: conv=thiscall ret=void poke=0x003282D8:0x45000000 poke=0x45000000:0x002AD89C
// PON_TEST: poke=0x4F000114:0x40000000 poke=0x4000000C:{0|1|2|3|5} poke=0x4F000120:{0x41000000|0x41000000|0}
// PON_TEST: poke=0x002E18CC:{0x3F19999A|0x3F000000} deref=0x00169C6F:2:16
PON_FUNC(0x0016A51D) void sgRenderSurface_Xbox::GenerateMipmaps() {
    sgGraphicsDevice* device = sgGraphicsDevice::s_instance;
    s32 levels = m_xboxTexture->m_levels;
    if (levels > 1 && m_levels != NULL) {
        for (s32 i = 1; i < levels; i++) {
            sgRenderSurface_Xbox* above = m_levels[i - 1];
            device->SetZEnable(0);
            device->SetZWriteEnable(0);
            device->SetCullMode(0);
            device->SetMaxMipLevel(0, 1);
            device->SetTextureFilter(0, 1);
            device->SetShader(g_sgShader_Screen_id, 0);
            device->SetBlendMode(0);
            const ColourF* colour;
            ColourF shade;
            if (levels - 1 == i) {
                shade.r = g_sgMipmapLastShade;
                shade.g = g_sgMipmapLastShade;
                shade.b = g_sgMipmapLastShade;
                shade.a = 1.0f;
                colour = &shade;
            } else
                colour = &g_colourWhite_002D6F40;
            sgSurface_Copy(m_levels[i], above, colour);
        }
    }
    device->SetMaxMipLevel(0, 0);
}

// Slot 11: back to the target before Begin.
// PON_TEST: conv=thiscall ret=void poke=0x003282D8:0x45000000 poke=0x45000000:0x002AD89C
PON_FUNC(0x0016A61B) void sgRenderSurface_Xbox::End() {
    sgGraphicsDevice::s_instance->SetRenderTarget(m_previousTarget);
    m_previousTarget = NULL;
}

// =====================================================================================
// sgRemappedRenderSurface_Xbox
// =====================================================================================
// A surface header and a one-level texture header of another format over the
// surface's level 0 memory, with its size and pitch (lines 0x106, 0x10A); both
// registered with D3D. The surface's format is fetched and not used.
// The surface is a real sgRenderSurface_Xbox over a real sgTexture_Xbox (slots stubbed).
// PON_TEST: conv=thiscall args=0x40000000,{0|5|0x13} ret=ptr poke=0x40000000:0x002ADF0C
// PON_TEST: stub=0x00162EFA:0x41000000 poke=0x41000000:0x002AE7D8 poke=0x41000010:{0x100|0x280}
// PON_TEST: stub=0x00046D5B:{0x42000000|0x42100000}
PON_FUNC(0x0016A635) sgRemappedRenderSurface_Xbox::sgRemappedRenderSurface_Xbox(sgRenderSurface* surface, s32 format) {
    surface->GetFormat();
    m_source = surface;
    u32 width = surface->GetWidth();
    u32 height = surface->GetHeight();
    u32 d3dFormat = sgTexture_FormatToD3D_0016FE6B(format, 0);
    u32 data = surface->GetTexture()->GetLevelData(0);
    u32 pitch = surface->GetTexture()->m_pitch;
    m_surface = (sgD3DSurface*)operator new(sizeof(sgD3DSurface), SG_RENDERSURFACE_XBOX_FILE, 0x106);
    XGSetSurfaceHeader(width, height, d3dFormat, m_surface, 0, pitch);
    D3DResource_Register(m_surface, data);
    m_texture = (sgD3DTexture*)operator new(sizeof(sgD3DTexture), SG_RENDERSURFACE_XBOX_FILE, 0x10A);
    XGSetTextureHeader(width, height, 1, 0, d3dFormat, 0, m_texture, 0, pitch);
    D3DResource_Register(m_texture, data);
}

// suSafeDeleteArray: deletes and clears (the instances for both D3D header
// types, and sgRenderList's for its index array, are this one body).
// PON_TEST: args=0x40000100 ret=void poke=0x40000100:{0|0x41000000}
template <> PON_FUNC(0x0016A70A) void suSafeDeleteArray<sgD3DSurface>(sgD3DSurface*& p) {
    if (p) {
        operator delete(p);
        p = NULL;
    }
}
template <> void suSafeDeleteArray<sgD3DTexture>(sgD3DTexture*& p);
PON_REF(0x0016A70A, &suSafeDeleteArray<sgD3DTexture>);   // identical code folded

// A texture as a render target: a D3D surface header for each level over the
// texture's memory (the pitch only for linear textures, sizes at least 4), for
// mipmapped textures also a texture and a surface per level (lines 0x5A,
// 0x61; the recursion builds single-level surfaces); linear textures address
// texels (the coordinate scale is the size).
// Every allocation returns a block of its own (stub kind ptr); the level
// texture's constructor runs its own body (shallow=, its callees stubbed), so a
// level surface's texture has one level and the recursion stops there (two
// allocations). Allocations 15 and 16 fail: with 4 levels they are level 2's
// texture and surface (0x0016A8A7, 0x0016A8D7), with 3 levels its surface; a
// NULL texture is always followed by a NULL surface (a surface built over a
// NULL texture would read its virtual table from page 0).
// PON_TEST: conv=thiscall args=0x40000100 ret=ptr seeds=128
// PON_TEST: stub=0x00046D5B:ptr/ptr/ptr/ptr/ptr/ptr/ptr/ptr/ptr/ptr/ptr/ptr/ptr/ptr/0/0/ptr
// PON_TEST: poke=0x40000104:{0x100|0x40|2|0x80000000} poke=0x40000108:{0x80|0x200|1|0x80000040}
// PON_TEST: poke=0x4000010C:{0|1|2|3|4} poke=0x40000110:{0x100|0x400} poke=0x40000118:{0|0x13}
// PON_TEST: poke=0x4000011C:{0|1|4|5} poke=0x40000100:0x002AE7D8 stub=0x0016FF23:{32|16|8|4}
// PON_TEST: shallow=0x0017044B
PON_FUNC(0x0016A721) sgRenderSurface_Xbox::sgRenderSurface_Xbox(sgSurfaceTexture* texture)
    : sgRenderSurface(texture), m_d3dTexture(NULL), m_levelSurfaces(NULL), m_levels(NULL), m_previousTarget(NULL),
      m_28(0) {
    m_xboxTexture = texture;
    u32 flags = texture->m_flags;
    s32 pitch = texture->m_pitch;
    s32 levels = texture->m_levels;
    u32 width = texture->m_width;
    u32 height = texture->m_height;
    s32 format = texture->m_format;
    u32 d3dFormat = sgTexture_FormatToD3D_0016FE6B(format, flags);
    s32 rowPitch = (u32)pitch != width ? pitch : 0;
    m_levelSurfaces = (sgD3DSurface**)operator new(levels * sizeof(sgD3DSurface*), SG_RENDERSURFACE_XBOX_FILE, 0x41);
    for (s32 i = 0; i < levels; i++)
        m_levelSurfaces[i] = (sgD3DSurface*)operator new(sizeof(sgD3DSurface), SG_RENDERSURFACE_XBOX_FILE, 0x43);
    u32 data = texture->GetLevelData(0);
    s32 bytesPerTexel = sgTexture_FormatBits_0016FF23(format) / 8;
    if (levels > 1)
        m_levels = (sgRenderSurface_Xbox**)operator new(levels * sizeof(sgRenderSurface_Xbox*),
                                                       SG_RENDERSURFACE_XBOX_FILE, 0x4C);
    for (s32 i = 0; i < levels; i++) {
        s32 w = width >> i;
        if (w <= 4)
            w = 4;
        s32 h = height >> i;
        if (h <= 4)
            h = 4;
        XGSetSurfaceHeader(w, h, d3dFormat, m_levelSurfaces[i], 0, rowPitch);
        D3DResource_Register(m_levelSurfaces[i], data);
        if (m_levels != NULL) {
            sgSurfaceTexture* level =
                new (SG_RENDERSURFACE_XBOX_FILE, 0x5A) sgSurfaceTextureXbox(w, h, 1, format, flags, data);
            m_levels[i] = new (SG_RENDERSURFACE_XBOX_FILE, 0x61) sgRenderSurface_Xbox(level);
        }
        data += h * w * bytesPerTexel;
    }
    m_d3dTexture = texture->m_d3d;
    if (!(flags & 1)) {
        m_scaleX = (f32)width;
        m_scaleY = (f32)height;
    }
}

// 0x0016A94F: the deleting destructor (compiler-generated).

// Slot 15: a point in [0, 1] scaled to the surface's size (its rectangle,
// slot 1, stubbed and filled by out=).
// PON_TEST: conv=thiscall args=ptr,0x40100100 ret=ptr poke=0x4F000100:0x002ADF0C
// PON_TEST: out=0x00169C26:0@8:float out=0x00169C26:0@12:float poke=0x40100100:float poke=0x40100104:float
PON_FUNC(0x0016A96B) sgSurfaceVec2* sgRenderSurface_Xbox::ScaleToSize(sgSurfaceVec2* out, const sgSurfaceVec2* in) {
    sgRect rect;
    GetRect(&rect);
    out->x = in->x * rect.right;
    out->y = in->y * rect.bottom;
    return out;
}

// Slot 12 through a jump.
// PON_TEST: conv=thiscall ret=ptr poke=0x4F000100:0x002ADF0C
PON_FUNC(0x0016A9A0) sgRenderSurface* sgRenderSurface::QueryDepthBuffer() {
    return GetDepthBuffer();
}

// Frees both headers (not unregistered from D3D).
// PON_TEST: conv=thiscall ret=void poke=0x4F000104:{0|0x41000000} poke=0x4F000108:{0|0x42000000}
PON_FUNC(0x0016A9A5) sgRemappedRenderSurface_Xbox::~sgRemappedRenderSurface_Xbox() {
    suSafeDeleteArray(m_surface);
    suSafeDeleteArray(m_texture);
}

// 0x0016A9C4: the deleting destructor (compiler-generated).
