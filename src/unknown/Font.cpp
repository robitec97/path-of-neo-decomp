// Font.cpp - the bitmap font loader (0x0003AF8E-0x0003B088): a "Font" object
// (0x854 bytes) built from a font file, e.g. "common\Fonts\Matrix.ftx" loaded
// by mgDripText's constructor (0x0015C59C, SG\MG_DripText.cpp), its only caller.
//
// File name unknown (no __FILE__ or RTTI; the allocation name "Font" is the
// only string): descriptive. Bounds (observed): the pad file ends with
// Pad::Axis at 0x0003AF8D; 0x0003B089 (Inventory::GetItem) starts the
// inventory code of the next range. Its .rdata is "Font" (0x002829E4), right
// after the pad file's strings and three unreferenced float constants
// (FLT_EPSILON, FLT_MAX, pi at 0x002829D8). Whether the loader is a file of its
// own or the end of the pad file is not decided by the data (hypothesis: its
// own; it has nothing to do with the pads).
#include <pon/pon.h>

#include "unknown/SXAlloc.h"

// One character of the font (8 bytes, copied member by member): its place in
// the texture and its size (hypothesis from the layout).
struct FontGlyph {
    u16 x;
    u16 y;
    u8 width;
    u8 height;
    u8 m_06;
    u8 m_07;
};
PON_SIZE(FontGlyph, 8);

// The font file as loaded: texture size, 256 glyphs, the texels from +0x850.
struct FontFile {
    u8 m_00[0x40];
    u16 width;                  // 0x40: texture width
    u16 height;                 // 0x42: texture height
    u32 m_44;                   // 0x44
    u8 m_48[0x50 - 0x48];
    FontGlyph glyphs[256];      // 0x50
    u8 texels[4];               // 0x850: handed to the texture set-up
};
PON_OFFSET(FontFile, glyphs, 0x50);
PON_OFFSET(FontFile, texels, 0x850);

struct Font {
    FontGlyph glyphs[256];      // 0x000
    u8 m_800[0x818 - 0x800];
    u32 width;                  // 0x818
    u32 height;                 // 0x81C
    s32 m_820;                  // 0x820: 8 (the texture set-up stores 1)
    u8 m_824[4];
    s32 textureOffset;          // 0x828: the texture memory offset when loaded
    u8 m_82C[4];
    s32 m_830;
    s32 m_834;
    s32 m_838;
    u8 m_83C[0x850 - 0x83C];
    u32 m_850;                  // 0x850: the file's +0x44
};
PON_SIZE(Font, 0x854);
PON_OFFSET(Font, width, 0x818);
PON_OFFSET(Font, textureOffset, 0x828);

// Loads a file (another file; the second argument 1 = from the WAD,
// hypothesis; the third is passed through).
void* File_Load_001576CD(const char* name, s32 inWad, s32 a3);
PON_REF(0x001576CD, &File_Load_001576CD);
// Creates the font's texture from the texels (another file).
void Font_CreateTexture_0015F069(Font* font, const u8* texels);
PON_REF(0x0015F069, &Font_CreateTexture_0015F069);

// Texture memory used so far, in 64-texel units (SX2Game.cpp sets 0x3500 at
// level start).
extern s32 g_textureOffset_002EF3D0;
PON_REF(0x002EF3D0, &g_textureOffset_002EF3D0);

// The platform allocator: "Font" (0x854 bytes), freed again when the file
// cannot be loaded; the file is freed after use.
// PON_TEST: args=ptr,{0|1|0x100} ret=ptr seeds=128 poke=0x002EFB00:0x7C100000 poke=0x002EFB0C:0x7C110000
// PON_TEST: stub=0x7C100000:{0x40200000|0x40200000|0} stub=0x001576CD:{0x40300000|0x40300000|0}
// PON_TEST: poke=0x40300040:{0x100|0x80|0xFFFF} poke=0x40300042:{0x100|0x40|0xFFFF} poke=0x40300044:int
// PON_TEST: poke=0x002EF3D0:{0x3500|0|-1}
PON_FUNC(0x0003AF8E) Font* Font_Load(const char* name, s32 a2) {
    Font* font = (Font*)g_pfnAlloc(sizeof(Font), "Font");
    if (font == NULL)
        return NULL;
    FontFile* file = (FontFile*)File_Load_001576CD(name, 1, a2);
    if (file == NULL) {
        g_pfnFree(font);
        return NULL;
    }
    for (s32 i = 0; i < 256; i++) {
        FontGlyph* dst = &font->glyphs[i];
        const FontGlyph* src = &file->glyphs[i];
        dst->width = src->width;
        dst->height = src->height;
        dst->x = src->x;
        dst->y = src->y;
        dst->m_06 = src->m_06;
        dst->m_07 = src->m_07;
    }
    font->m_820 = 8;
    font->width = file->width;
    font->height = file->height;
    font->textureOffset = g_textureOffset_002EF3D0;
    font->m_830 = 0;
    font->m_838 = 0;
    font->m_834 = 0;
    font->m_850 = file->m_44;
    Font_CreateTexture_0015F069(font, file->texels);
    g_textureOffset_002EF3D0 += (s32)((u32)file->width * (u32)file->height) >> 6;
    g_pfnFree(file);
    return font;
}
