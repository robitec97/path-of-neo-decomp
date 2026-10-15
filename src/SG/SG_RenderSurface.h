// SG_RenderSurface.h - render surfaces: sgRenderSurface (Z:\M3\Code\SG\SG_RenderSurface.cpp,
// 0x00169B8A-0x0016A3A8) and its Xbox implementations sgRenderSurface_Xbox and
// sgRemappedRenderSurface_Xbox (Z:\M3\Code\Matrix\xbox\Code\Graphics\SG_RenderSurface_Xbox.cpp,
// 0x0016A3A9-0x0016A9DF).
//
// Class names and the hierarchy are RTTI (sgRenderSurface : suNonCopyable, vftable
// 0x002ADECC; sgRenderSurface_Xbox : sgRenderSurface, 0x002ADF0C;
// sgRemappedRenderSurface_Xbox, no base, 0x002ADF90). Method and field names are
// descriptive hypotheses from what the code does.
//
// A surface wraps a texture (SG_Texture.cpp's sgTexture_Xbox) as a render
// target: one D3D surface header per mip level over the texture's memory
// (sub-surfaces per level for mipmapped textures), a texel scale for
// non-swizzled textures (texture coordinates in texels) and the render target
// to restore after drawing into it.
#pragma once
#include <pon/pon.h>

#include "SG/SG_GraphicsDevice.h"   // ColourF, sgRect
#include "SG/Shaders/SG_Shader.h"   // suNonCopyable

// A texture as the surfaces use it (sgTexture_Xbox, SG_Texture.cpp; 0x3C bytes).
class sgSurfaceTexture {
public:
    virtual ~sgSurfaceTexture();
    virtual void Bind(s32 stage);            // 1
    virtual u32 GetLevelData(s32 level);     // 2: the texel memory of a level
    virtual void* Lock(s32 level);           // 3
    virtual void Unlock(s32 level);          // 4

    s32 m_width;           // 0x04
    s32 m_height;          // 0x08
    s32 m_levels;          // 0x0C
    s32 m_pitch;           // 0x10: bytes per row (= width for swizzled textures)
    s32 m_14;
    s32 m_format;          // 0x18
    u32 m_flags;           // 0x1C: bit 0 swizzled, bit 2 render target
    u32 m_20;
    u8 m_d3d[0x3C - 0x24]; // 0x24: the D3D texture header
};
PON_SIZE(sgSurfaceTexture, 0x3C);
PON_OFFSET(sgSurfaceTexture, m_flags, 0x1C);

// sgTexture_Xbox's constructor over given memory (SG_Texture.cpp, 0x0017044B,
// mapped in config/symbols.d/SG_RenderSurface_Xbox.tsv): width, height, levels,
// format, format flags, texel memory.
class sgSurfaceTextureXbox : public sgSurfaceTexture {
public:
    sgSurfaceTextureXbox(s32 width, s32 height, s32 levels, s32 format, u32 flags, u32 data);
};

// A 2-vector of the texture coordinate helpers.
struct sgSurfaceVec2 {
    f32 x, y;
};

class sgRenderSurface : public suNonCopyable {
public:
    sgRenderSurface(sgSurfaceTexture* texture);          // 0x00169F17
    // 0: the deleting destructor is the folded 0x001700C8. The destructor is
    // implicit in the original (suNonCopyable's, whose out-of-line copy
    // 0x000A8D68 ~sgRenderSurface_Xbox calls); declared here and mapped to that
    // copy (config/symbols.d/SG_RenderSurface.tsv) so that clang calls it too.
    virtual ~sgRenderSurface();
    virtual sgRect* GetRect(sgRect* out);                // 1: 0x00169C26: (0, 0, width, height)
    virtual sgSurfaceTexture* GetTexture();              // 2: 0x00162EFA (folded getter, +4)
    virtual s32 GetPitch();                              // 3: 0x00169F3F
    virtual s32 GetTexture14();                          // 4: 0x00169F46
    virtual u32 GetData();                               // 5: 0x00169F4D: level 0's memory
    virtual s32 GetWidth();                              // 6: 0x00169F58
    virtual s32 GetHeight();                             // 7: 0x00154E95 (folded)
    virtual s32 GetFormat();                             // 8: 0x00169F5F
    // 9-11 are pure (_purecall): texture coordinates of a point, begin and end drawing into it.
    virtual sgSurfaceVec2* ToTexCoord(sgSurfaceVec2* out, const sgSurfaceVec2* in) = 0;   // 9
    virtual void Begin() = 0;                            // 10
    virtual void End() = 0;                              // 11
    virtual sgRenderSurface* GetDepthBuffer();           // 12: 0x00162F17 (folded getter, +8)
    virtual void SetDepthBuffer(sgRenderSurface* depth); // 13: 0x00169F66
    virtual void GenerateMipmaps();                      // 14: 0x00023ECD (empty)

    // Non-virtual (SG_RenderSurface.cpp).
    sgSurfaceVec2* GetTexelSize(sgSurfaceVec2* out);     // 0x00169B8A: (1 / width, 1 / height)
    static sgRenderSurface* Create(sgSurfaceTexture* texture);   // 0x00169BDD
    // SG_RenderSurface_Xbox.cpp: slot 12 through a jump (SG_GraphicsDevice_Xbox.cpp's caller).
    sgRenderSurface* QueryDepthBuffer();                 // 0x0016A9A0

    sgSurfaceTexture* m_texture;     // 0x04
    sgRenderSurface* m_depthBuffer;  // 0x08
    f32 m_scaleX;                    // 0x0C: texture coordinate scale (1, or the width for linear textures)
    f32 m_scaleY;                    // 0x10
};
PON_SIZE(sgRenderSurface, 0x14);

// A D3D surface header (0x18 bytes; XGSetSurfaceHeader fills it).
struct sgD3DSurface {
    u32 m_00[6];
};
// A D3D texture header (0x14 bytes).
struct sgD3DTexture {
    u32 m_00[5];
};

class sgRenderSurface_Xbox : public sgRenderSurface {
public:
    sgRenderSurface_Xbox(sgSurfaceTexture* texture);     // 0x0016A721
    virtual ~sgRenderSurface_Xbox();                     // 0: 0x0016A3A9 (deleting 0x0016A94F)
    virtual sgSurfaceVec2* ToTexCoord(sgSurfaceVec2* out, const sgSurfaceVec2* in);   // 9: 0x0016A420
    virtual void Begin();                                // 10: 0x0016A4F8
    virtual void End();                                  // 11: 0x0016A61B
    virtual void GenerateMipmaps();                      // 14: 0x0016A51D
    virtual sgSurfaceVec2* ScaleToSize(sgSurfaceVec2* out, const sgSurfaceVec2* in);  // 15: 0x0016A96B

    sgSurfaceTexture* m_xboxTexture;     // 0x14: the texture (deleted with the surface)
    void* m_d3dTexture;                  // 0x18: its D3D header (+0x24)
    sgD3DSurface** m_levelSurfaces;      // 0x1C: one D3D surface header per level
    sgRenderSurface_Xbox** m_levels;     // 0x20: a surface per level (mipmapped textures; not deleted)
    sgRenderSurface* m_previousTarget;   // 0x24: restored by End
    u8 m_28;                             // 0x28: cleared by the constructor (not read here)
    u8 m_29[3];
};
PON_SIZE(sgRenderSurface_Xbox, 0x2C);
PON_OFFSET(sgRenderSurface_Xbox, m_xboxTexture, 0x14);
PON_OFFSET(sgRenderSurface_Xbox, m_previousTarget, 0x24);

// Another format's view of a surface's memory (the remapped depth buffer).
class sgRemappedRenderSurface_Xbox {
public:
    sgRemappedRenderSurface_Xbox(sgRenderSurface* surface, s32 format);   // 0x0016A635
    virtual ~sgRemappedRenderSurface_Xbox();             // 0: 0x0016A9A5 (deleting 0x0016A9C4)

    sgD3DSurface* m_surface;             // 0x04: a surface header over the source's memory
    sgD3DTexture* m_texture;             // 0x08: a texture header over it
    sgRenderSurface* m_source;           // 0x0C
};
PON_SIZE(sgRemappedRenderSurface_Xbox, 0x10);

// Deletes an array and clears the pointer (template instances folded into
// 0x0016A70A, SG_RenderSurface_Xbox.cpp; also sgRenderList's index array).
template <class T> void suSafeDeleteArray(T*& p);

// ---- the drawing helpers (SG_RenderSurface.cpp, cdecl) ------------------------------------------
// Draws `src` over all of `dst` with a colour (texture coordinates from src's slot 9).
void sgSurface_Copy(sgRenderSurface* dst, sgRenderSurface* src, const ColourF* colour);   // 0x00169C6F
// The blur's Gaussian weights for `taps` (/GL: `taps` in ESI).
void sgSurface_SetBlurWeights(s32 taps);                                                 // 0x00169D67
// Draws a remapped surface's texture over another remapped surface's memory.
void sgSurface_CopyRemapped(sgRemappedRenderSurface_Xbox* dst, sgRemappedRenderSurface_Xbox* src);   // 0x00169E11
// Clears a surface to a colour and depth (colour by value).
void sgSurface_Fill(sgRenderSurface* surface, ColourF colour, f32 depth);               // 0x00169EE2
// Draws `src` into `dst` over (0, 0)-corner, texture coordinates from a texel
// shift and a size (in texels).
void sgSurface_DrawTo(sgRenderSurface* dst, sgRenderSurface* src, const sgSurfaceVec2* corner,
                      const sgSurfaceVec2* texel, const ColourF* colour, const sgSurfaceVec2* size);   // 0x00169F70
// One direction of the blur (/GL: `src` in EAX).
void sgSurface_BlurPass(sgRenderSurface* src, s32 vertical, s32 taps, f32 spread, sgRenderSurface* dst);   // 0x0016A0FE
// The separable Gaussian blur (mode 0 horizontal, 1 vertical, else both).
void sgSurface_BlurGaussian(sgRenderSurface* dst, sgRenderSurface* src, const sgSurfaceVec2* scale, s32 taps,
                            s32 mode, f32 total);                                        // 0x0016A2E6
