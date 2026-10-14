// FontTexture.cpp - the texture of a bitmap font (0x0015F069, one function).
//
// File name unknown (no __FILE__, RTTI or string): descriptive. Bounds and the
// reasons for a translation unit of its own are in docs/findings/SG_Display.md:
// it sits between the last MG file of the SG library (its last function
// 0x0015ED75 uses .data up to 0x002E130C) and the sgCamera code (0x0015F0A3), and
// the header-defined static std::strings (one per translation unit) give three
// units for the code 0x0015F069-0x0015F4B8 (0x002E1310, 0x002E1380, 0x002E139C).
// Its only caller is Font_Load (0x0003AF8E, src/unknown/Font.cpp), which builds
// the 0x854-byte "Font" and passes the font file's texels.
#include <pon/pon.h>

// The part of Font.cpp's 0x854-byte font that this function uses.
struct FontTextureFont {
    u8 m_000[0x818];
    u32 width;                  // 0x818: texture width
    u32 height;                 // 0x81C: texture height
    s32 m_820;                  // 0x820: 8 after loading, 1 once the texture exists
    u8 m_824[0x838 - 0x824];
    s32 m_838;                  // 0x838
    void* texture;              // 0x83C: the sgTexture
    u8 m_840[0x854 - 0x840];
};
PON_SIZE(FontTextureFont, 0x854);
PON_OFFSET(FontTextureFont, width, 0x818);
PON_OFFSET(FontTextureFont, texture, 0x83C);

// XBTextureManager.cpp: a texture with its mip chain from a linear image
// (format 1: 8 bits per texel; the font's source image is kept: keepSource 1).
class sgTexture;
sgTexture* XBTexture_CreateMipmapped(void* image, u32 width, u32 height, int format, u32 maxLevels,
                                     u8 keepSource);
PON_REF(0x001782BF, &XBTexture_CreateMipmapped);

// PON_TEST: args=ptr,ptr ret=void seeds=32
PON_FUNC(0x0015F069) void Font_CreateTexture(FontTextureFont* font, u8* texels) {
    font->m_838 = 0;
    font->texture = XBTexture_CreateMipmapped(texels, font->width, font->height, 1, 1, 1);
    font->m_820 = 1;
}
