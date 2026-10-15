// SG_Texture.cpp - texture formats, sgTexture and procedural textures
// (Z:\M3\Code\SG\SG_Texture.cpp, its __FILE__ in sgTexture_Create; 0x0016FD57-0x00170336).
//
// The format helpers map the sg texture formats (SG_Texture.h) to D3D formats and back
// and give bits per texel and row pitches. sgTexture_Create makes the platform texture
// (sgTexture_Xbox). sgTextureProcedure fills a 32-bit texture from a colour function;
// its only subclass here is the reflection shader's specular falloff.
//
// Bounds: follows the scene graph node's file (0x0016FD56); .rdata: the message
// 0x002AE734, the file name 0x002AE768 and the vftables of sgTexture (0x002AE78C),
// sgTextureProcedure (0x002AE7B8) and mgTextureProcedure_SpecularFalloff (0x002AE7C8).
// SG_Texture_Xbox.cpp follows at 0x00170337.
#include <pon/pon.h>

#include "Matrix/xbox/Code/Graphics/SG_Texture_Xbox.h"
#include "SG/SG_Texture.h"
#include "unknown/RimTrace.h"
#include "unknown/Vec3.h"

// ---- other files' code and data ------------------------------------------------------------------
// The XDK's swizzle helper (layout as in MG_Display.h; Set is MG_Display.cpp's out-of-line
// copy 0x00157864).
struct Swizzler {
    u32 m_width, m_height, m_depth;
    u32 m_maskU, m_maskV, m_maskW;
    u32 m_u, m_v, m_w;
    void Set(u32 width, u32 height, u32 depth);   // 0x00157864
    void IncU() { m_u = (m_u - m_maskU) & m_maskU; }
    void IncV() { m_v = (m_v - m_maskV) & m_maskV; }
    u32 Get2D() const { return m_u | m_v; }
};
PON_SIZE(Swizzler, 0x24);
PON_REF(0x00157864, &Swizzler::Set);

PON_REF(0x00117251, &ColourF::PackARGB);
// Packs a colour as 0xRRGGBBAA, clamped (Louie's HudColour::ToARGB, thiscall).
u32 __thiscall sgColour_PackRGBA_000F6A4C(const ColourF* colour);
PON_REF(0x000F6A4C, &sgColour_PackRGBA_000F6A4C);

x87 __thiscall Vec2_Length_000226E1(const Vec2* v);   // in ST0
PON_REF(0x000226E1, &Vec2_Length_000226E1);
x87 SXPow(f32 x, f32 y);                              // 0x0011000B (ShinyMath.cpp), in ST0
PON_REF(0x0011000B, &SXPow);

extern const ColourF g_colourWhite_002D6F40;
PON_REF(0x002D6F40, &g_colourWhite_002D6F40);

// ---- formats -------------------------------------------------------------------------------------
// PON_TEST: args=0x40000100,0x40100100,{0|1|2|3|5|6|7|0xC|0xF|0x10|0x11|0x12|0x13|0x2A|0x2C|0x2E|0x38|0x3C|0x3D|0x41|0x42}
// PON_TEST: ret=void seeds=200
PON_FUNC(0x0016FD57) void sgTexture_FromD3DFormat(s32* format, u32* flags, u32 d3dFormat) {
    *flags = 0;
    switch (d3dFormat) {
    case 0x00: *format = 10; break;
    case 0x01: *format = 9; break;
    case 0x02: *format = 3; *flags |= 1; break;
    case 0x05: *format = 4; *flags |= 1; break;
    case 0x06: *format = 0; *flags |= 1; break;
    case 0x0C: *format = 7; break;
    case 0x0F: *format = 8; break;
    case 0x10: *format = 3; break;
    case 0x11: *format = 4; break;
    case 0x12: *format = 0; break;
    case 0x2A: *format = 5; *flags |= 1; break;
    case 0x2E: *format = 5; break;
    case 0x38: *format = 2; *flags |= 1; break;
    case 0x3C: *format = 1; *flags |= 1; break;
    case 0x3D: *format = 2; break;
    case 0x41: *format = 1; break;
    }
}

// Formats without a D3D format return `flags`: the original returns an uninitialised
// result variable that shares the argument's stack slot.
// PON_TEST: args={0|1|2|3|4|5|6|7|8|9|10|11|0x40},{0|1|0x100|0xFFFFFFFE|3} seeds=160
PON_FUNC(0x0016FE6B) u32 sgTexture_ToD3DFormat(u32 format, u32 flags) {
    bool swizzled = (u8)flags & 1;
    switch (format) {
    case 0: return swizzled ? 0x06 : 0x12;
    case 1: return swizzled ? 0x3C : 0x41;
    case 2: return swizzled ? 0x38 : 0x3D;
    case 3: return swizzled ? 0x02 : 0x10;
    case 4: return swizzled ? 0x05 : 0x11;
    case 5: return swizzled ? 0x2A : 0x2E;
    case 6: return swizzled ? 0x2C : 0x30;
    case 7: return 0x0C;
    case 8: return 0x0F;
    case 9: return 0x01;
    case 10: return 0x00;
    }
    return flags;
}

// PON_TEST: args={0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16|17|0x80000000} seeds=128
PON_FUNC(0x0016FF23) u32 sgGetBitsPerPixel(u32 format) {
    switch (format) {
    case 0: case 1: case 5: case 11:
        return 32;
    case 2: case 3: case 4: case 6: case 16:
        return 16;
    case 7: case 14:
        return 4;
    case 8: case 9: case 10: case 15:
        return 8;
    }
    RimTrace("sgGetBitsPerPixel() - Unsupported pixel format %d", format);
    return 0;
}

// PON_TEST: args={0|1|2|3|4|5|6|7|8|9|10|11|12|0xFFFFFFFF},{0|-5|-4|-3|7|640|0x7FFFFFFF} seeds=160
PON_FUNC(0x0016FF95) s32 sgTexture_GetPitch(u32 format, s32 width) {
    switch (format) {
    case 0: case 1: case 5: case 11:
        return width * 4;
    case 2: case 3: case 4: case 6:
        return width * 2;
    case 7:
        return width / 4 * 8;
    case 8:
        return width / 4 * 16;
    case 9: case 10:
        return width;
    }
    return 0;
}

// ---- sgTexture -----------------------------------------------------------------------------------
// PON_TEST: args=int,int,int,int,int ret=ptr stub=0x00046D5B:{0|0x40300000|0x40300000}
PON_FUNC(0x0017000B) sgTexture* sgTexture_Create(s32 width, s32 height, s32 levels, s32 format, u32 flags) {
    return new ("Z:\\M3\\Code\\SG\\SG_Texture.cpp", 0x1BB) sgTexture_Xbox(width, height, levels, format, flags, NULL);
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00170059) sgTexture::sgTexture() {
    m_width = 0;
    m_height = 0;
    m_levels = 0;
    m_pitch = 0;
    m_size = 0;
    m_format = 1;
    m_flags = 0;
    m_data = NULL;
}

// sgTexture's deleting destructor (slot 0; folded with other classes whose destructor
// is suNonCopyable's, e.g. sgRenderSurface). Written out: clang emits a trap for the
// deleting destructor of an abstract class.
// PON_TEST: conv=thiscall args={0|1|2|0x101} ret=ptr
PON_FUNC(0x001700C8) sgTexture* __thiscall sgTexture_DeletingDestructor(sgTexture* self, u32 flags) {
    self->sgTexture::~sgTexture();
    if (flags & 1)
        ::operator delete(self);
    return self;
}

// ---- procedural textures -------------------------------------------------------------------------
// sgTextureProcedure's deleting destructor (slot 0), with the destructor inlined.
// Written out: clang emits a trap for the deleting destructor of an abstract class.
// PON_TEST: conv=thiscall args={0|1|2|0x101} ret=ptr
PON_FUNC(0x001700E4) sgTextureProcedure* __thiscall sgTextureProcedure_DeletingDestructor(sgTextureProcedure* self,
                                                                                       u32 flags) {
    self->sgTextureProcedure::~sgTextureProcedure();
    if (flags & 1)
        ::operator delete(self);
    return self;
}

// The falloff's destructor: only sgTextureProcedure's (a vftable store). The same body
// is sgTextureProcedure's out-of-line destructor (config/symbols.d/SG_Shader_Reflection.tsv
// maps it there); sgTextureProcedure's own deleting destructor (0x001700E4) inlines it.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00170080) mgTextureProcedure_SpecularFalloff::~mgTextureProcedure_SpecularFalloff() {}

// PON_TEST: conv=thiscall args=ptr ret=ptr
PON_FUNC(0x00170087) mgTextureProcedure_SpecularFalloff::mgTextureProcedure_SpecularFalloff(sgTexture* texture)
    : sgTextureProcedure(texture) {
    m_exponent = 8.0f;
    m_radius = 1.0f;
    m_scale = 1.0f;
    m_colour = g_colourWhite_002D6F40;
}

// Fills level 0 texel by texel: x runs over the width (rows of the linear layout: x
// steps the row by pitch / 4), y over the height; swizzled textures take the
// Swizzler's index. Only formats 0 (0xAARRGGBB) and 1 (0xRRGGBBAA) are written.
// The texture (0x40100000) is an sgTexture_Xbox whose level data is 0x40400000.
// PON_TEST: conv=thiscall ret=void seeds=96 poke=0x4F000100:0x002AE7C8 poke=0x4F000104:0x40100000
// PON_TEST: poke=0x40100000:0x002AE7D8 stub=0x001705D4:{0x40400000} poke=0x40100004:{0|1|3|4}
// PON_TEST: poke=0x40100008:{0|2|4} poke=0x40100010:{16|64} poke=0x4010001C:{0|1|3|0x100}
// PON_TEST: poke=0x40100018:{0|1|2} execute=0x0016FF23,0x00157864
PON_FUNC(0x00170101) void sgTextureProcedure::Generate() {
    s32 width = m_texture->m_width;
    s32 height = m_texture->m_height;
    u8* data = m_texture->GetLevelData(0);
    s32 format = m_texture->m_format;
    u32 bytesPerTexel = sgGetBitsPerPixel(format) >> 3;
    u32 rowStep = (u32)m_texture->m_pitch >> 2;
    u8 swizzled = (u8)m_texture->m_flags & 1;
    Swizzler swizzler;
    swizzler.Set(width, height, 1);
    u32 row = 0;
    for (s32 x = 0; x < width; x++) {
        for (s32 y = 0; y < height; y++) {
            ColourF colour = Evaluate(x, y);
            u32 index = swizzled ? swizzler.Get2D() : row + y;
            u32* texel = (u32*)(data + index * bytesPerTexel);
            switch (format) {
            case 0: *texel = colour.PackARGB(); break;
            case 1: *texel = sgColour_PackRGBA_000F6A4C(&colour); break;
            }
            swizzler.IncV();
        }
        swizzler.IncU();
        row += rowStep;
    }
}

// The colour of texel (x, y): the distance r of the texel from the centre in units of
// the radius (0 .. 1), then pow((1 - r) * scale, exponent) clamped to [0, 1] scales
// the colour. The compares use the unrounded x87 results (NaN: r = 1, kept factor; a
// tiny negative power gives +0, not the -0 its float rounding would give).
// PON_TEST: conv=thiscall args=0x40000100,{0|1|16|32|63|-3},{0|31|64} ret=ptr seeds=128
// PON_TEST: poke=0x4F000104:0x40100000 poke=0x40100004:{64|32|0} poke=0x40100008:{64|16}
// PON_TEST: poke=0x4F000108:float poke=0x4F00010C:{0x3F800000|0x3F000000|0x40400000|0}
// PON_TEST: poke=0x4F000110:{0x3F800000|0x40000000|0xBF800000} poke=0x4F000114:float
// PON_TEST: poke=0x4F000118:float poke=0x4F00011C:float poke=0x4F000120:float
// PON_TEST: stub=0x000226E1:f{0|0.5|0.99999999|1|1.00000001|2|nan}
// PON_TEST: stub=0x0011000B:f{-1|-1e-50|0|0.25|1|1.00000001|3|nan} deref=0x000226E1:ecx:8
PON_FUNC(0x0017021C) ColourF mgTextureProcedure_SpecularFalloff::Evaluate(s32 x, s32 y) {
    f32 inverseRadius = 1.0f / m_radius;
    Vec2 p;
    p.x = inverseRadius * ((f32)x / (f32)m_texture->m_width * 2.0f - 1.0f);
    p.y = inverseRadius * ((f32)y / (f32)m_texture->m_height * 2.0f - 1.0f);
    x87 length = Vec2_Length_000226E1(&p);
    f32 r = (f32)length;
    if (!((x87)1.0 > length))
        r = 1.0f;
    x87 power = SXPow((1.0f - r) * m_scale, m_exponent);
    f32 factor;
    if ((x87)0.0 > power) {
        factor = 0.0f;
    } else {
        factor = (f32)power;
        if (factor > 1.0f)
            factor = 1.0f;
    }
    ColourF colour = m_colour;
    colour.r = factor * colour.r;
    colour.g = factor * colour.g;
    colour.b = factor * colour.b;
    colour.a = factor * colour.a;
    return colour;
}
