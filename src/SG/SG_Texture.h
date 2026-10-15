// SG_Texture.h - textures of the SG library: sgTexture and the format helpers
// (Z:\M3\Code\SG\SG_Texture.cpp, 0x0016FD57-0x00170336), the procedural texture fill
// sgTextureProcedure with mgTextureProcedure_SpecularFalloff, and the cube texture
// interface sgTextureCube. The Xbox textures (sgTexture_Xbox, sgTextureCube_Xbox) are in
// Matrix/xbox/Code/Graphics/SG_Texture_Xbox.h.
//
// Class names are original (RTTI): sgTexture (base suNonCopyable, vftable 0x002AE78C),
// sgTextureCube (between sgTexture and sgTextureCube_Xbox; no vftable of its own),
// sgTextureProcedure (vftable 0x002AE7B8) and mgTextureProcedure_SpecularFalloff
// (vftable 0x002AE7C8). sgGetBitsPerPixel is named by its message; other method, field
// and function names are descriptive (hypotheses).
//
// Texture formats (sg format: D3D format swizzled / linear, bits per texel):
//   0: 0x06 / 0x12, 32    1: 0x3C / 0x41, 32    2: 0x38 / 0x3D, 16    3: 0x02 / 0x10, 16
//   4: 0x05 / 0x11, 16    5: 0x2A / 0x2E, 32    6: 0x2C / 0x30, 16    7: 0x0C, 4 (4x4 blocks)
//   8: 0x0F, 8 (4x4 blocks)   9: 0x01, 8   10: 0x00, 8
// Formats 11-16 have a bit count but no D3D format here.
#pragma once
#include <pon/pon.h>

#include "SG/SG_GraphicsDevice.h"   // ColourF, suNonCopyable

class sgRenderSurface;

// ---- format helpers (cdecl) ----------------------------------------------------------------------
// The sg format and flags (bit 0 swizzled) of a D3D format; the format is left alone
// (flags 0) for D3D formats without an sg format.
void sgTexture_FromD3DFormat(s32* format, u32* flags, u32 d3dFormat);   // 0x0016FD57
// The D3D format of an sg format (bit 0 of `flags`: swizzled).
u32 sgTexture_ToD3DFormat(u32 format, u32 flags);                      // 0x0016FE6B
u32 sgGetBitsPerPixel(u32 format);                                     // 0x0016FF23
// Bytes per row (for block formats: per row of 4x4 blocks).
s32 sgTexture_GetPitch(u32 format, s32 width);                         // 0x0016FF95

// ---- sgTexture -----------------------------------------------------------------------------------
class sgTexture : public suNonCopyable {
public:
    sgTexture();                                  // 0x00170059
    // Implicit in the original: suNonCopyable's, whose out-of-line copy 0x000A8D68 the
    // derived destructors call (config/symbols.d/SG_Texture.tsv). Deleting: 0x001700C8.
    virtual ~sgTexture();
    virtual void Bind(s32 stage) = 0;             // 1
    virtual u8* GetLevelData(s32 level) = 0;      // 2: the texel memory of a level
    virtual u8* Lock(s32 level);                  // 3: 0x00155454 (folded; NULL)
    virtual void Unlock(s32 level);               // 4: 0x0016F10B (folded; empty)
    virtual u8 vf05();                            // 5: 0x00018760 (folded; false)
    virtual void vf06();                          // 6: 0x00023ECD (folded; empty)
    virtual void vf07(s32 a, s32 b);              // 7: 0x0016F111 (folded; empty)
    virtual u32 vf08();                           // 8: 0x000187A3 (folded; 0)
    virtual u32 vf09();                           // 9: 0x000187A3 (folded; 0)

    s32 m_width;      // 0x04
    s32 m_height;     // 0x08
    s32 m_levels;     // 0x0C
    s32 m_pitch;      // 0x10: bytes per row
    u32 m_size;       // 0x14: bytes of texel memory
    s32 m_format;     // 0x18: sg format (1 at construction)
    u32 m_flags;      // 0x1C: bit 0 swizzled, bit 1 tiled
    u8* m_data;       // 0x20: level 0's texels
};
PON_SIZE(sgTexture, 0x24);

// Creates an Xbox texture with its own memory (`new` with SG_Texture.cpp's line 443).
sgTexture* sgTexture_Create(s32 width, s32 height, s32 levels, s32 format, u32 flags);   // 0x0017000B

// A cube texture: slots 10 and 11 give a face's texture and render surface.
class __declspec(novtable) sgTextureCube : public sgTexture {
public:
    virtual sgTexture* GetFaceTexture(s32 face) = 0;      // 10
    virtual sgRenderSurface* GetFaceSurface(s32 face) = 0; // 11
};

// ---- procedural textures -------------------------------------------------------------------------
// Fills a 32-bit texture texel by texel from a colour function (slot 1).
class sgTextureProcedure {
public:
    sgTextureProcedure(sgTexture* texture) : m_texture(texture) {}
    // Inline (the empty statement keeps the vftable store): the deleting destructor
    // 0x001700E4 inlines it; the out-of-line copy is 0x00170080.
    virtual ~sgTextureProcedure() { ; }
    virtual ColourF Evaluate(s32 x, s32 y) = 0;   // 1: the colour of texel (x, y)
    virtual void Generate();                      // 2: 0x00170101

    sgTexture* m_texture;   // 0x04
};
PON_SIZE(sgTextureProcedure, 8);

// The reflection shader's specular falloff: a radial falloff from the texture's centre,
// pow((1 - min(r, 1)) * scale, exponent) clamped to [0, 1], times a colour.
class mgTextureProcedure_SpecularFalloff : public sgTextureProcedure {
public:
    mgTextureProcedure_SpecularFalloff(sgTexture* texture);   // 0x00170087: 8, 1, 1, white
    virtual ~mgTextureProcedure_SpecularFalloff();          // 0: 0x00170080 (deleting 0x00170200)
    virtual ColourF Evaluate(s32 x, s32 y);       // 1: 0x0017021C

    f32 m_exponent;     // 0x08: 8
    f32 m_radius;       // 0x0C: 1 (the distance from the centre that maps to r = 1)
    f32 m_scale;        // 0x10: 1
    ColourF m_colour;   // 0x14: white
};
PON_SIZE(mgTextureProcedure_SpecularFalloff, 0x24);
