// LouieRenderObject.cpp - Louie render objects (0x00145DF7-0x00147581): the base
// LouieRenderObject, the blit, the quad / line serialisers and the text object
// with its layout (word wrap, "\n", "\s", "\p<frames>" paging, "%d#" values,
// icon glyphs, drop shadows). File name from the class names (no __FILE__);
// see LouieRenderObject.h.
//
// Bounds: LouieManager.cpp's strings end with "00:00" (0x002A9524); this file's
// .rdata starts with the LouieRenderObject vftable (0x002A9530), then the
// serialiser labels and messages, and ends with the Blit / Text vftables
// (0x002A98C8, 0x002A98D4). "\force_subtitle_on" (0x002A98DC) belongs to the
// text source code that follows (0x00147582).
#include "Louie/LouieRenderObject.h"

#include <pon/crt.h>

#include "SF_FileSystem/SF_Serialiser.h"
#include "SU/SUString.h"
#include "unknown/RimTrace.h"

extern "C" {
int sprintf(char* buffer, const char* format, ...);
int isdigit(int c);
void* memmove(void* dst, const void* src, unsigned int size);
}

// ---- externals ----------------------------------------------------------------------------------
PON_REF(0x0013EF94, &LouieRenderObject::GetPosition);
PON_REF(0x0013EFB6, &LouieRenderObject::GetSize);
PON_REF(0x000A8F8A, &LouieMaterialList::FindByCrc);
PON_REF(0x000A8DD9, &LouieMaterialList::GetAt);
// LouieGlyph's constructor (0x0013C3B1) is in config/symbols.d/LouieRenderObject.tsv.

// CRT atol behind a jmp (0x001FC51F -> _atol 0x001FC4C7).
long Atol_001FC51F(const char* s);
PON_REF(0x001FC51F, &Atol_001FC51F);

// A Louie font (payload of a node of the font list, node + 0x14).
struct LouieFont {
    u8 m_00[0x30];
    s32 m_texWidth;                    // 0x30
    s32 m_texHeight;                   // 0x34
    s32 m_lineHeight;                  // 0x38
    u8 m_3C[0x4C - 0x3C];
    LouieMaterialList* m_materials;    // 0x4C

    s32 GetPageMaterial(s32 page);     // 0x0013C38E: material CRC of a texture page
};
PON_REF(0x0013C38E, &LouieFont::GetPageMaterial);
struct LouieFontNode {
    u8 m_00[0x14];
    LouieFont m_font;                  // 0x14
};
struct LouieFontIter {
    LouieFontNode* m_node;
    void* m_tree;
};
// The font list (0x0030F93C): fonts by id (the tree map Overlays.h calls LouieMap).
struct LouieFontList {
    LouieGlyph* GetGlyph(s32 font, s32 c);                     // 0x0013C944
    LouieFontIter* Find(LouieFontIter* result, s32 font);      // 0x000F7E2F
};
PON_REF(0x0013C944, &LouieFontList::GetGlyph);
PON_REF(0x000F7E2F, &LouieFontList::Find);
extern LouieFontList g_louieFonts_0030F93C;
PON_REF(0x0030F93C, &g_louieFonts_0030F93C);
// The text source (0x0030F914, LouieTextSource.cpp).
struct LouieTextSourceView {
    SUString* GetText(s32 id, s32 group);                      // 0x001478AD
    s32 GetFontId(s32 group);                                  // 0x00147759
};
PON_REF(0x001478AD, &LouieTextSourceView::GetText);
PON_REF(0x00147759, &LouieTextSourceView::GetFontId);
extern LouieTextSourceView g_louieTextSource_0030F914;
PON_REF(0x0030F914, &g_louieTextSource_0030F914);
// The viewport adds a copy of a render object (LouieViewport.cpp).
struct LouieViewportView {
    LouieRenderObject* AddObject(LouieRenderObject* object, s32 a2, s32 a3, s32 a4);   // 0x00148589
};
PON_REF(0x00148589, &LouieViewportView::AddObject);
// The file's screen size in pixels (LouieFile +0x250 / +0x254).
struct LouieFileView {
    u8 m_000[0x250];
    s32 m_width;                       // 0x250
    s32 m_height;                      // 0x254
};

// Set when a text object is loaded (bit 0).
extern u32 g_louieTextLoaded_0030F8EC;
PON_REF(0x0030F8EC, &g_louieTextLoaded_0030F8EC);
// The formatted text of GetTextBuffer (256 characters and a terminator).
PON_DATA(0x0030F988) u16 g_louieTextBuffer[0x101];
PON_DATA(0x0030FB88) LouieRenderObject* g_louieLineObjects[150];
PON_DATA(0x0030FDE0) s32 g_louieLineObjectCount;

// ---- test fixtures ------------------------------------------------------------------------------
// `this` = 0x4F000100. "fonts": GetGlyph returns one of two poked glyphs.
// PON_FIXTURE fonts: stub=0x0013C944:{0x4D000000|0x4D000100}
// PON_FIXTURE fonts: poke=0x4D000004:{0|2|-1} poke=0x4D000008:{8|12|0} poke=0x4D00000C:{1|3}
// PON_FIXTURE fonts: poke=0x4D000010:{16|9} poke=0x4D000014:{20|7} poke=0x4D000020:{0|1}
// PON_FIXTURE fonts: poke=0x4D000024:{64|3} poke=0x4D000028:{32|5}
// PON_FIXTURE fonts: poke=0x4D000104:{1|0} poke=0x4D000108:{5|30} poke=0x4D00010C:{2|0}
// PON_FIXTURE fonts: poke=0x4D000110:{24|12} poke=0x4D000114:{24|40} poke=0x4D000120:{2|3}
// PON_FIXTURE fonts: poke=0x4D000124:{100|7} poke=0x4D000128:{10|50}

// ==== LouieRenderObject ===========================================================================

// Characters 1..31 are icons (button pictures) in Louie fonts.
// PON_TEST: args={0|1|5|0x1F|0x20|0x41|0x10005|0xFFFF} ret=int
PON_FUNC(0x00145DF7) BOOL LouieText_IsIconChar(u16 c) {
    BOOL icon = FALSE;
    if (c != 0 && c < 0x20)
        icon = TRUE;
    return icon;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00145E0A) LouieRenderObject::LouieRenderObject() {
    m_colour = 0xFFFFFFFF;
    m_materialIndex = -1;
    m_materialCrc = 0;
    m_pendingColour = 0;
    m_rotation = 0.0f;
    m_type = 0;
    m_position[2] = 0.0f;
    m_position[1] = 0.0f;
    m_position[0] = 0.0f;
    memset(m_size, 0, sizeof(m_size));
    m_materials = NULL;
    m_frame = 0;
    m_prims[1] = NULL;
    m_prims[0] = NULL;
}

// PON_TEST: conv=thiscall ret=int execute=0x0010FEA4 poke=0x4F000138:{0|0xFFFFFF00|0x000000FF|0x12345600|0x80}
PON_FUNC(0x00145E5E) BOOL LouieRenderObject::IsTransparent() {
    HudColour colour(m_colour);
    if (colour.m_c[3] == 0.0f)
        return TRUE;
    return FALSE;
}

// The prims have SX3Prim's vftable (0x00288FB0 is not needed: slot 0 is stubbed).
// PON_TEST: conv=thiscall ret=void poke=0x4F000108:{0|0x4D000000} poke=0x4F00010C:{0|0x4D000100}
// PON_TEST: poke=0x4D000000:0x002AE634 poke=0x4D000100:0x002AE634
PON_FUNC(0x00145E8A) void LouieRenderObject::FreePrims() {
    if (m_prims[0] != NULL) {
        delete m_prims[0];
        m_prims[0] = NULL;
    }
    if (m_prims[1] != NULL) {
        delete m_prims[1];
        m_prims[1] = NULL;
    }
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F000110:{0|0x4D000000|0x4D000000} poke=0x4F00011C:{0|0x1234}
PON_FUNC(0x00145EB1) LouieMaterial* LouieRenderObject::GetMaterial() {
    if (m_materials == NULL)
        return NULL;
    if (m_materialCrc != 0)
        return m_materials->FindByCrc(m_materialCrc, 1);
    return m_materials->GetAt(m_materialIndex, 1);
}

// PON_TEST: conv=thiscall args={0|0x40000100} ret=void poke=0x4000013C:{0|0x11223344}
PON_FUNC(0x00145ED6) void LouieRenderObject::TakeColour(LouieRenderObject* other) {
    if (other != NULL && other->m_pendingColour != 0) {
        m_colour = other->m_pendingColour;
        other->m_pendingColour = 0;
    }
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x00145EEF) void LouieRenderObject::CopyFrom(LouieRenderObject* other) {
    m_type = other->m_type;
    m_materialIndex = other->m_materialIndex;
    m_position[0] = other->m_position[0];
    m_position[1] = other->m_position[1];
    m_position[2] = other->m_position[2];
    m_size[0] = other->m_size[0];
    m_size[1] = other->m_size[1];
    m_size[2] = other->m_size[2];
    m_materialCrc = other->m_materialCrc;
    m_materials = other->m_materials;
    m_rotation = other->m_rotation;
    m_colour = other->m_colour;
    m_pendingColour = other->m_pendingColour;
}

// PON_TEST: conv=thiscall args=ptr,ptr,ptr,ptr ret=void execute=0x0010FEA4 poke=0x4F000138:int
PON_FUNC(0x00145F36) void LouieRenderObject::GetColour(f32* c0, f32* c1, f32* c2, f32* c3) {
    HudColour colour(m_colour);
    *c0 = colour.m_c[0];
    *c1 = colour.m_c[1];
    *c2 = colour.m_c[2];
    *c3 = colour.m_c[3];
}

// ==== LouieRenderObjectBlit =======================================================================

// The original relies on the base copy keeping ECX (`this`): it is executed.
// PON_TEST: conv=thiscall args=ptr ret=void execute=0x00145EEF
PON_FUNC(0x00145F7B) void LouieRenderObjectBlit::CopyBlit(LouieRenderObjectBlit* other) {
    LouieRenderObject::CopyFrom(other);
    m_texBottom = other->m_texBottom;
    m_texTop = other->m_texTop;
    m_texLeft = other->m_texLeft;
    m_texRight = other->m_texRight;
    m_flags = other->m_flags;
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x00145FA8) void LouieRenderObjectBlit::CopyFrom(LouieRenderObject* other) {
    CopyBlit((LouieRenderObjectBlit*)other);
}

// The material name is read and dropped; only two texture corners and the
// flags are kept (the other coordinates and vertex colours go to a dummy).
// PON_TEST: conv=thiscall args=ptr,ptr ret=int out=0x001184D9:0:{0|5|16}
PON_FUNC(0x00145FAD) BOOL LouieRenderObjectBlit::Serialise(sfSerialiser* s, sfFileHeader* header) {
    s32 nameLength;
    char name[1024];
    s->Serialise(&nameLength, "MaterialNameLength:\t");
    s->Serialise(name, nameLength, "MaterialNameLength:\t");
    f32 unused = 0.0f;
    s->Serialise(&m_texLeft, "TexCoord0X:\t");
    s->Serialise(&m_texTop, "TexCoord0Y:\t");
    s->Serialise((s32*)&m_flags, "Flags:\t");
    s->Serialise(&unused, "TexCoord1Y:\t");
    s->Serialise(&m_texRight, "TexCoord2X:\t");
    s->Serialise(&m_texBottom, "TexCoord2Y:\t");
    s->Serialise(&unused, "TexCoord3X:\t");
    s->Serialise(&unused, "TexCoord3Y:\t");
    s->Serialise(&unused, "VertColor0R:\t");
    s->Serialise(&unused, "VertColor0G:\t");
    s->Serialise(&unused, "VertColor0B:\t");
    s->Serialise(&unused, "VertColor0A:\t");
    s->Serialise(&unused, "VertColor1R:\t");
    s->Serialise(&unused, "VertColor1G:\t");
    s->Serialise(&unused, "VertColor1B:\t");
    s->Serialise(&unused, "VertColor1A:\t");
    s->Serialise(&unused, "VertColor2R:\t");
    s->Serialise(&unused, "VertColor2G:\t");
    s->Serialise(&unused, "VertColor2B:\t");
    s->Serialise(&unused, "VertColor2A:\t");
    s->Serialise(&unused, "VertColor3R:\t");
    s->Serialise(&unused, "VertColor3G:\t");
    s->Serialise(&unused, "VertColor3B:\t");
    s->Serialise(&unused, "VertColor3A:\t");
    return TRUE;
}

// Also slot 1 of the keyframe commands Quit and Stop (identical code folded).
// PON_TEST: conv=thiscall args=ptr,ptr ret=int
PON_FUNC(0x00146173) BOOL LouieRenderObjectLine::Serialise(sfSerialiser* s, sfFileHeader* header) {
    return TRUE;
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=int
PON_FUNC(0x00146179) BOOL LouieRenderObjectQuad::Serialise(sfSerialiser* s, sfFileHeader* header) {
    f32 unused = 0.0f;
    s->Serialise(&m_texLeft, "TexCoord0X:\t");
    s->Serialise(&m_texTop, "TexCoord0Y:\t");
    s->Serialise(&unused, "TexCoord1X:\t");
    s->Serialise(&unused, "TexCoord1Y:\t");
    s->Serialise(&m_texRight, "TexCoord2X:\t");
    s->Serialise(&m_texBottom, "TexCoord2Y:\t");
    s->Serialise(&unused, "TexCoord3X:\t");
    s->Serialise(&unused, "TexCoord3Y:\t");
    s->Serialise(&unused, "VertColor0R:\t");
    s->Serialise(&unused, "VertColor0G:\t");
    s->Serialise(&unused, "VertColor0B:\t");
    s->Serialise(&unused, "VertColor0A:\t");
    s->Serialise(&unused, "VertColor1R:\t");
    s->Serialise(&unused, "VertColor1G:\t");
    s->Serialise(&unused, "VertColor1B:\t");
    s->Serialise(&unused, "VertColor1A:\t");
    s->Serialise(&unused, "VertColor2R:\t");
    s->Serialise(&unused, "VertColor2G:\t");
    s->Serialise(&unused, "VertColor2B:\t");
    s->Serialise(&unused, "VertColor2A:\t");
    s->Serialise(&unused, "VertColor3R:\t");
    s->Serialise(&unused, "VertColor3G:\t");
    s->Serialise(&unused, "VertColor3B:\t");
    s->Serialise(&unused, "VertColor3A:\t");
    return TRUE;
}

// ==== LouieRenderObjectText: layout helpers =========================================================

// A line may break at a space or a "\n".
// PON_TEST: conv=thiscall args={0|1|2|3|5},ptr,{0|1|2|4} ret=int
// PON_TEST: poke=0x40100100:{0x006E005C|0x00200041|0x005C0020|0x00410041} poke=0x40100104:{0x006E005C|0x00200041|0}
PON_FUNC(0x00146315) BOOL LouieRenderObjectText::IsBreak(s32 length, u16* text, s32 index) {
    if ((index < length && text[index] == ' ') ||
        (index + 1 < length && text[index] == '\\' && text[index + 1] == 'n'))
        return TRUE;
    return FALSE;
}

// The advance of a glyph (left + width + right) times the text scale, or the
// icon scale for icon characters. Returned in ST0, unrounded.
// PON_TEST: conv=thiscall args=ptr,{0|5|0x20|0x41},float,float ret=double
// PON_TEST: poke=0x40000104:{0|3|-2} poke=0x40000108:{10|7} poke=0x4000010C:{1|0x7FFFFFFF}
PON_FUNC(0x0014634D) x87 LouieRenderObjectText::GlyphWidth(LouieGlyph* glyph, u16 c, f32 scale, f32 iconScale) {
    if (LouieText_IsIconChar(c))
        scale = iconScale;
    s32 advance = glyph->m_right + glyph->m_width + glyph->m_left;
    return (x87)advance * (x87)scale;
}

// Whether drawing the character at `index` would cross the right edge: at the
// start of a word the whole word is measured (a word wider than a line is
// then laid out character by character), else the single character.
// 5 * 0.1f is 0.50000000745 in x87 but 0.5 as a float: with a 0.5-wide box the
// unrounded comparison decides.
// PON_TEST: conv=thiscall args=ptr,int,{4|6},ptr,{0|1|2|3|4},ptr,{0x3DCCCCCD|0x3F800000|0x3E99999A},ptr,{0x3DCCCCCD|0x3F000000}
// PON_TEST: ret=int seeds=512 use=fonts
// PON_TEST: poke=0x4F00014C:{0|0|1} poke=0x4F00012C:{0x41200000|0x40000000|0x3F000000|0x7FC00000}
// PON_TEST: poke=0x40000100:{0|0x40A00000|0x41000000} poke=0x40500100:{0|0x3F800000}
// PON_TEST: poke=0x40300100:{0x00420041|0x006E005C|0x00200041|0x0073005C|0x005C0020}
// PON_TEST: poke=0x40300104:{0x00440043|0x0073005C|0x006E005C|0x00200041}
// PON_TEST: poke=0x40300108:{0x00460045|0x00200041|0x0041005C}
// PON_TEST: execute=0x00146315,0x0014634D,0x00145DF7
PON_FUNC(0x00146380) BOOL LouieRenderObjectText::WouldWrap(f32* pos, s32 font, s32 length, u16* text, s32 index,
                                                           f32* lineStart, f32 scale, LouieFile* file, f32 iconScale) {
    LouieGlyph glyph;
    f32 limit = *lineStart + m_size[0];
    if (m_wrapping != 0) {
        if (!IsBreak(length, text, index))
            goto single;
        m_wrapping = 0;
    } else if (index != 0) {
        if (!(index > 0 && text[index - 1] == ' ')) {
            if (index <= 1)
                return FALSE;
            if (text[index - 1] != 'n')
                return FALSE;
            if (text[index - 2] != '\\')
                return FALSE;
        }
    }
    {
        BOOL escape = FALSE;
        f32 width = 0.0f;
        for (s32 i = index; i < length; i++) {
            if (IsBreak(length, text, i))
                break;
            u16 c = text[i];
            if (c == '\\') {
                escape = TRUE;
                continue;
            }
            if (escape) {
                escape = FALSE;
                if (c == 's')
                    c = ' ';
            }
            glyph = *g_louieFonts_0030F93C.GetGlyph(font, c);
            width = (f32)(GlyphWidth(&glyph, text[i], scale, iconScale) + (x87)width);
        }
        if (!(width > m_size[0]))
            return *pos + width > limit;
        m_wrapping = 1;
    }
single:
    glyph = *g_louieFonts_0030F93C.GetGlyph(font, text[index]);
    return GlyphWidth(&glyph, text[index], scale, iconScale) + (x87)*pos > (x87)limit;
}

// Moves the glyphs of the finished line right (alignment 1) or to the centre (2).
// PON_TEST: conv=thiscall ret=void poke=0x4F00019C:{0|1|2|2} poke=0x0030FDE0:{0|1|2|2}
// PON_TEST: poke=0x0030FB88:0x4D000000 poke=0x0030FB8C:0x4D000100 poke=0x4F00012C:{0x41200000|0x3F800000}
// PON_TEST: out=0x0013EF94:0:{0|0x3F000000|0x40400000} out=0x0013EF94:1:{0x3F800000|0x40000000|0}
// PON_TEST: out=0x0013EF94:2:{0x3F800000|0x40000000} out=0x0013EFB6:0:{0x3F800000|0x3E800000|0x40A00000}
PON_FUNC(0x0014653C) void LouieRenderObjectText::AlignLine() {
    s32 alignment = m_alignment;
    if (alignment == 0)
        return;
    s32 count = g_louieLineObjectCount;
    if (count == 0)
        return;
    f32 x0, y0, z0;
    g_louieLineObjects[0]->GetPosition(&x0, &y0, &z0);
    LouieRenderObject* last = g_louieLineObjects[count - 1];
    f32 x1, y1, z1;
    last->GetPosition(&x1, &y1, &z1);
    f32 w, h, d;
    last->GetSize(&w, &h, &d);
    f32 offset = m_size[0] - ((w + x1) - x0);
    if (alignment == 2)
        offset *= 0.5f;
    for (s32 i = 0; i < g_louieLineObjectCount; i++) {
        LouieRenderObject* object = g_louieLineObjects[i];
        f32 x, y, z;
        object->GetPosition(&x, &y, &z);
        x = offset + x;
        object->m_position[0] = x;
        object->m_position[1] = y;
        object->m_position[2] = z;
    }
}

// An icon glyph covers its whole texture; its size is the glyph cell in screen
// pixels. An icon taller than the line is centred on it (from the cursor).
// PON_TEST: conv=thiscall args=ptr,ptr,{640|512},{480|448},ptr ret=void
// PON_TEST: poke=0x40100110:{16|33|0} poke=0x40100114:{24|60|0} poke=0x4F0001AC:{0|0x3D000000|0x3E000000|0x7FC00000}
// PON_TEST: poke=0x4F0001B0:{0|0x3D800000|0x3F800000}
PON_FUNC(0x00146630) void LouieRenderObjectText::SetupIcon(LouieRenderObjectBlit* blit, LouieGlyph* glyph, s32 width,
                                                          s32 height, f32* pos) {
    blit->m_texTop = 0.0f;
    blit->m_texLeft = 0.0f;
    blit->m_texBottom = 1.0f;
    blit->m_texRight = 1.0f;
    f32 h = (f32)glyph->m_cellHeight / (f32)height;
    blit->m_size[0] = (f32)glyph->m_cellWidth / (f32)width;
    blit->m_size[1] = h;
    blit->m_size[2] = 1.0f;
    if (h > m_lineHeight) {
        f32 y = pos[1];
        f32 z = pos[2];
        blit->m_position[0] = pos[0];
        blit->m_position[1] = y - (h - m_lineHeight) * 0.5f;
        blit->m_position[2] = z;
    }
    if (h > m_maxIconHeight)
        m_maxIconHeight = h;
}

// The next "%d#" at or after *index (the scan stops at a terminator, not at `length`).
// PON_TEST: conv=thiscall args=ptr,{2|4|8|9},ptr ret=ptr poke=0x40200100:{0|1|3}
// PON_TEST: poke=0x40000100:{0x00250041|0x00640025|0x00250025} poke=0x40000104:{0x00230064|0x00410023|0x00640025}
// PON_TEST: poke=0x40000108:{0x00000023|0x00230064|0x00410041} poke=0x4000010C:{0|0x00230041}
PON_FUNC(0x001466D2) u16* LouieRenderObjectText::FindValueTag(u16* text, s32 length, s32* index) {
    if (*index + 2 < length && text[*index + 2] != 0) {
        s32 i;
        do {
            i = *index;
            if (text[i] == '%' && text[i + 1] == 'd' && text[i + 2] == '#')
                return &text[*index];
            *index = i + 1;
        } while (text[i + 3] != 0);
    }
    return NULL;
}

// PON_TEST: conv=thiscall args=ptr ret=int poke=0x40000100:{0x00410041|0x00200041|0|0x00410020}
// PON_TEST: poke=0x40000104:{0x00410041|0x00200041|0}
PON_FUNC(0x0014671C) s32 LouieRenderObjectText::WordLength(u16* text) {
    u16* p = text;
    while (*p != 0 && *p != ' ')
        p++;
    return p - text;
}

// PON_TEST: conv=thiscall args=int,int ret=void
PON_FUNC(0x00146740) void LouieRenderObjectText::SetValues(s32 a, s32 b) {
    m_values[0] = a;
    m_values[1] = b;
}

// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00146751) void LouieRenderObjectText::ResetPaging() {
    m_pageDelay = 0;
    m_pageStart = 0;
    m_pageFrom = -1;
    m_pageLength = -1;
}

// Text paging: "\p<frames>" ends a page that is shown for <frames> frames
// before the text from the tag on is shown. Narrows *text / *length to the
// current page.
// Texts (0x40300000 + 0x40 * k): "ab\p12cd\p3x", "\p7", "abc", "a\p123456789012b".
// PON_TEST: conv=thiscall args=ptr,ptr ret=void seeds=256 execute=0x001FC51F
// PON_TEST: poke=0x40000100:{0x40300000|0x40300040|0x40300080|0x403000C0} poke=0x40100100:{2|4|12|16|20}
// PON_TEST: poke=0x4F0001A0:{0|0|0|2|-1} poke=0x4F0001A2:{0|0|2|4|-1|7} poke=0x4F0001A4:{0|-1|3}
// PON_TEST: poke=0x4F0001A6:{0|-1|5}
// PON_TEST: poke=0x40300000:0x00620061 poke=0x40300004:0x0070005C poke=0x40300008:0x00320031
// PON_TEST: poke=0x4030000C:0x00640063 poke=0x40300010:0x0070005C poke=0x40300014:0x00780033 poke=0x40300018:0
// PON_TEST: poke=0x40300040:0x0070005C poke=0x40300044:0x00000037
// PON_TEST: poke=0x40300080:0x00620061 poke=0x40300084:0x00000063
// PON_TEST: poke=0x403000C0:0x005C0061 poke=0x403000C4:0x00310070 poke=0x403000C8:0x00330032 poke=0x403000CC:0x00350034
// PON_TEST: poke=0x403000D0:0x00370036 poke=0x403000D4:0x00390038 poke=0x403000D8:0x00310030 poke=0x403000DC:0x00620032
// PON_TEST: poke=0x403000E0:0
PON_FUNC(0x00146772) void LouieRenderObjectText::Page(u16** text, s32* length) {
    if (m_pageDelay > 0) {
        m_pageDelay--;
    } else if (m_pageStart >= 0) {
        s32 i = m_pageStart;
        if (i < *length - 1) {
            s32 state = 0;
            s8 digits = 0;
            BOOL found = FALSE;
            char buffer[12];
            if ((*text)[i] != 0) {
                do {
                    u16* p = &(*text)[i];
                    u16 c = *p;
                    if (c == '\\' && p[1] == 'p') {
                        s32 pageLength = i - m_pageStart;
                        *length = pageLength;
                        m_pageLength = (s16)pageLength;
                        state = 2;
                    } else if (state > 1) {
                        state--;
                    } else if (state == 1) {
                        if (!isdigit(c) || digits >= 9) {
                            buffer[digits] = 0;
                            m_pageDelay = (s16)Atol_001FC51F(buffer);
                            found = TRUE;
                            break;
                        }
                        buffer[digits++] = (char)(*text)[i];
                    }
                    i++;
                } while ((*text)[i] != 0);
                if (state == 1) {
                    if (found) {
                        m_pageFrom = m_pageStart;
                        m_pageStart = (s16)i;
                        RimTrace("Paging text from char %d to char %d, waiting %d frames.\n", (s32)m_pageFrom,
                                 (s32)(s16)i, (s32)m_pageDelay);
                    } else {
                        buffer[digits] = 0;
                        s16 frames = (s16)Atol_001FC51F(buffer);
                        s16 from = m_pageStart;
                        m_pageStart = -1;
                        m_pageDelay = frames;
                        m_pageFrom = from;
                        RimTrace("Last text page from char %d to %d, waiting %d frames.\n", (s32)from, i,
                                 (s32)frames);
                    }
                    goto done;
                }
            }
            if (m_pageStart > 0)
                RimTrace("No more \\p tags found.\n");
            m_pageStart = -1;
        }
    }
done:
    if (m_pageFrom > 0)
        *text += m_pageFrom;
    if (m_pageLength > 0)
        *length = m_pageLength;
}

// The text to draw: the current page, with up to two "%d#" replaced by
// m_values (formatted into g_louieTextBuffer, at most 256 characters). A
// number longer than its tag is cut to the tag's word length.
// Texts: "a%d# b" (0x40300000), "%d# %d#" (0x40300040), "plain" (0x40300080).
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr seeds=128 stub=0x0011764F:{0x40300000|0x40300040|0x40300080}
// PON_TEST: stub=0x001175CE:{7|7|6|300} poke=0x4F000154:{0|7|-12|123456} poke=0x4F000158:{0|99|5}
// PON_TEST: poke=0x40300000:0x00250061 poke=0x40300004:0x00230064 poke=0x40300008:0x00620020 poke=0x4030000C:0
// PON_TEST: poke=0x40300040:0x00640025 poke=0x40300044:0x00200023 poke=0x40300048:0x00640025 poke=0x4030004C:0x00000023
// PON_TEST: poke=0x40300080:0x006C0070 poke=0x40300084:0x00690061 poke=0x40300088:0x0000006E
// PON_TEST: execute=0x001466D2,0x0014671C,0x001FA2C8
PON_FUNC(0x0014693B) u16* LouieRenderObjectText::GetTextBuffer(SUString* text, s32* length) {
    u16* buffer = text->GetBufferW(0);
    *length = text->GetLengthW();
    Page(&buffer, length);
    s32 total = *length;
    s32 index = 0;
    u16* tag = FindValueTag(buffer, total, &index);
    if (tag != NULL) {
        if (total > 0x100) {
            RimTrace("LouieRenderObjectText::GetTextBuffer - Warning, formatted text exceeds %d characters\n", 0x100);
            *length = 0x100;
        }
        memcpy(g_louieTextBuffer, buffer, *length * 2);
        s32* value = m_values;
        buffer = g_louieTextBuffer;
        for (s32 n = 0; n < 2; n++) {
            s32 wordLength = WordLength(tag);
            char digits[16];
            sprintf(digits, "%d", *value);
            s32 numberLength = strlen(digits);
            s32 copy = numberLength;
            if (numberLength >= wordLength)
                copy = wordLength;
            for (s32 k = 0; k < copy; k++)
                g_louieTextBuffer[index + k] = (u16)(s16)digits[k];
            if (numberLength < wordLength) {
                memmove(&g_louieTextBuffer[index + numberLength], &g_louieTextBuffer[wordLength + index],
                        ((*length - wordLength) - index) * 2 + 2);
                *length += numberLength - wordLength;
            }
            value++;
            tag = FindValueTag(g_louieTextBuffer, *length, &index);
            if (tag == NULL)
                break;
        }
    }
    return buffer;
}

// Adds a copy of a glyph blit to the viewport and to the current line.
// PON_TEST: conv=thiscall args=ptr,ptr ret=void stub=0x00148589:{0|0x4D000000} poke=0x0030FDE0:{0|5|149|150}
PON_FUNC(0x00146AA9) void LouieRenderObjectText::AddGlyph(LouieRenderObjectBlit* blit, LouieViewport* viewport) {
    LouieRenderObject* object = ((LouieViewportView*)viewport)->AddObject(blit, 0, 0, 0);
    if (object != NULL && g_louieLineObjectCount < 150) {
        g_louieLineObjects[g_louieLineObjectCount] = object;
        g_louieLineObjectCount++;
    }
}

// PON_TEST: conv=thiscall args=ptr,ptr ret=int poke=0x40100134:{7|0x15|0x16|0x1C}
PON_FUNC(0x00146ADF) BOOL LouieRenderObjectText::Serialise(sfSerialiser* s, sfFileHeader* header) {
    g_louieTextLoaded_0030F8EC |= 1;
    s->Serialise(&m_textId, "TextID:\t\t");
    s->Serialise(&m_groupId, "Text Group ID:\t\t");
    s->Serialise(&m_fontId, "FontID:\t");
    s->Serialise(&m_shadowX, "DropShadowDistanceX:\t");
    s->Serialise(&m_shadowY, "DropShadowDistanceY:\t");
    s->Serialise(&m_textSize, "TextSize:\t");
    if (header->m_version > 0x15)
        s->Serialise(&m_alignment, "Text Alignment:\t");
    return TRUE;
}

// The object's own text (20 characters at most, characters sign-extended).
// PON_TEST: conv=thiscall args=ptr ret=void stub=0x001175C5:{0|3|20|25} stub=0x001175AD:{0x41|0xE9|0x7F}
PON_FUNC(0x00146B82) void LouieRenderObjectText::SetText(SUString* text) {
    m_textId = -1;
    s32 length = text->GetLength();
    if (length > 20)
        length = 20;
    memset(m_text, 0, sizeof(m_text));
    for (s32 i = 0; i < length; i++)
        m_text[i] = (u16)(s16)text->GetAt(i);
}

// PON_TEST: conv=thiscall args={-1|0|0x1234} ret=void
PON_FUNC(0x00146BD1) void LouieRenderObjectText::SetTextId(s32 id) {
    m_textId = id;
    if (id == -1)
        m_text[0] = 0;
}

// PON_TEST: conv=thiscall args=ptr ret=void poke=0x40000150:{-1|5}
PON_FUNC(0x00146BE5) void LouieRenderObjectText::CopyText(LouieRenderObjectText* other) {
    LouieRenderObject::CopyFrom(other);
    m_textSize = other->m_textSize;
    m_textId = other->m_textId;
    m_fontId = other->m_fontId;
    m_groupId = other->m_groupId;
    m_alignment = other->m_alignment;
    memcpy(m_values, other->m_values, sizeof(m_values));
    m_pageDelay = other->m_pageDelay;
    m_pageStart = other->m_pageStart;
    m_pageFrom = other->m_pageFrom;
    m_pageLength = other->m_pageLength;
    m_length = other->m_length;
    m_buffer = other->m_buffer;
    if (m_textId == -1)
        memcpy(m_text, other->m_text, sizeof(m_text));
}

// ==== colours and serialisation ======================================================================

// PON_TEST: conv=thiscall args=float,float,float,float ret=void execute=0x000F6A4C
PON_FUNC(0x00146C9C) void LouieRenderObject::SetColour(f32 c0, f32 c1, f32 c2, f32 c3) {
    HudColour colour;
    colour.m_c[0] = c0;
    colour.m_c[1] = c1;
    colour.m_c[2] = c2;
    colour.m_c[3] = c3;
    m_pendingColour = colour.ToARGB();
}

// PON_TEST: conv=thiscall args=float,float,float,float ret=void execute=0x000F6A4C
PON_FUNC(0x00146CDD) void LouieRenderObject::SetBaseColour(f32 c0, f32 c1, f32 c2, f32 c3) {
    HudColour colour;
    colour.m_c[0] = c0;
    colour.m_c[1] = c1;
    colour.m_c[2] = c2;
    colour.m_c[3] = c3;
    m_colour = colour.ToARGB();
}

// The common part of a render object's file data; sizes read negative are
// clamped to 0; blits, texts and type 4 then read their own part (slot 0).
// PON_TEST: conv=thiscall args=ptr,ptr ret=int seeds=128 poke=0x40100134:{7|8|0x1B|0x1C}
// PON_TEST: stub=0x0011818F:{0|1} poke=0x4F000114:{0|1|2|3|4|5} poke=0x4F000100:0x002A98C8
// PON_TEST: poke=0x4F00012C:{0|0xBF800000|0x3F800000|0x7FC00000} poke=0x4F000130:{0|0xBF800000|0x3F800000}
// PON_TEST: poke=0x4F000134:{0|0xBF800000|0x3F800000|0x80000000} execute=0x0010FEA4,0x000F6A4C
PON_FUNC(0x00146D1E) BOOL LouieRenderObject::SerialiseBase(sfSerialiser* s, sfFileHeader* header) {
    if (header->m_version > 0x1B)
        s->Serialise(&m_materialCrc, "CRC:\t");
    s->Serialise(&m_materialIndex, "MaterialID:\t");
    s->Serialise(&m_position[0], "PositionX:\t");
    s->Serialise(&m_position[1], "PositionY:\t");
    s->Serialise(&m_position[2], "PositionZ:\t");
    s->Serialise(&m_size[0], "SizeX:\t\t");
    s->Serialise(&m_size[1], "SizeY:\t\t");
    s->Serialise(&m_size[2], "SizeZ:\t\t");
    if (s->IsReading()) {
        if (0.0f > m_size[0])
            m_size[0] = 0.0f;
        if (0.0f > m_size[1])
            m_size[1] = 0.0f;
        if (0.0f > m_size[2])
            m_size[2] = 0.0f;
    }
    HudColour colour(m_colour);
    s->Serialise(&colour.m_c[0], "BaseColorR:\t");
    s->Serialise(&colour.m_c[1], "BaseColorG:\t");
    s->Serialise(&colour.m_c[2], "BaseColorB:\t");
    s->Serialise(&colour.m_c[3], "BaseColorA:\t");
    m_colour = colour.ToARGB();
    if (header->m_version > 7)
        s->Serialise(&m_rotation, "Rotation:\t");
    if (m_type == 2 || m_type == 3 || m_type == 4)
        Serialise(s, header);
    return TRUE;
}

// ==== construction ====================================================================================

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00146E70) LouieRenderObjectBlit::LouieRenderObjectBlit() {
    m_flags = 0;
    m_size[0] = 0.0f;
    m_size[1] = 0.0f;
    m_texTop = 0.0f;
    m_texLeft = 0.0f;
    m_type = 2;
    m_texBottom = 1.0f;
    m_texRight = 1.0f;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00146EB6) LouieRenderObjectText::LouieRenderObjectText() {
    m_length = -1;
    m_groupId = -1;
    m_pageFrom = -1;
    m_pageLength = -1;
    m_buffer = NULL;
    m_wrapping = 0;
    m_alignment = 0;
    m_pageDelay = 0;
    m_pageStart = 0;
    m_A8 = -1.0f;
    m_lineHeight = 0.0f;
    memset(m_values, 0, sizeof(m_values));
    m_textId = -1;
    m_shadowY = 0.0f;
    m_shadowX = 0.0f;
    m_type = 3;
    m_textSize = 0.06f;
}

// The out-of-line copy of the inline ~LouieRenderObject.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00146F57) void __thiscall LouieRenderObject_Destruct(LouieRenderObject* self) {
    self->LouieRenderObject::~LouieRenderObject();
}

// Starts a new line under the current one (the line height, or the tallest
// icon on it); FALSE when it would leave the object's box.
// PON_TEST: conv=thiscall args=ptr,ptr ret=int poke=0x4F0001AC:{0x3D000000|0x3E000000} poke=0x4F0001B0:{0|0x3D800000|0x3E800000}
// PON_TEST: poke=0x4F000130:{0x3F800000|0x3E000000|0x3D000000} poke=0x40000104:{0|0x3F000000|0x3F400000}
// PON_TEST: poke=0x40100104:{0|0x3E800000} poke=0x40100100:0x3DCCCCCD
PON_FUNC(0x00146F62) BOOL LouieRenderObjectText::NewLine(f32* pos, f32* lineStart) {
    f32 height = m_maxIconHeight > m_lineHeight ? m_maxIconHeight : m_lineHeight;
    f32 y = pos[1] + height;
    if (y > (m_size[1] + lineStart[1]) - height)
        return FALSE;
    pos[0] = lineStart[0];
    pos[1] = y;
    AlignLine();
    g_louieLineObjectCount = 0;
    m_maxIconHeight = 0.0f;
    return TRUE;
}

// Fetches the text (own text, or text id / group from the text source).
// PON_TEST: conv=thiscall args=int ret=void poke=0x4F000150:{-1|-1|7} poke=0x4F00015C:{0|0x41|0x00410041}
// PON_TEST: poke=0x4F000160:0x00410041 poke=0x4F000164:0x00410041 poke=0x4F000168:0x00410041
// PON_TEST: poke=0x4F00016C:0x00410041 poke=0x4F000170:0x00410041 poke=0x4F000174:0x00410041
// PON_TEST: poke=0x4F000178:0x00410041 poke=0x4F00017C:0x00410041 poke=0x4F000180:{0|0x00410041}
// PON_TEST: poke=0x4F000184:{0x00410041|0x41}
PON_FUNC(0x00146FD2) void LouieRenderObjectText::UpdateText(s32 unused) {
    if (m_textId == -1) {
        m_length = 0;
        u16* p = m_text;
        m_buffer = p;
        while (*p != 0) {
            p++;
            m_length++;
            if (m_length > 20)
                break;
        }
    } else {
        m_buffer = GetTextBuffer(g_louieTextSource_0030F914.GetText(m_textId, m_groupId), &m_length);
    }
}

// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x0014701E) void LouieRenderObjectText::CopyFrom(LouieRenderObject* other) {
    CopyText((LouieRenderObjectText*)other);
}

// ==== drawing =========================================================================================

// Lays the text out as glyph blits added to the viewport: one blit is reused
// for every glyph (a copy, moved by the drop shadow distance and drawn black
// with the text's alpha, goes first when there is a shadow). Glyphs are skipped
// while the cursor is above or below the screen; "\n" starts a new line, "\s"
// is a space, other escaped characters are dropped.
// Texts: "A B\nC" (0x40300000), "\sX<icon 5>\ZY" (0x40300040). The local blits'
// constructors run, so AddGlyph's argument is compared whole (deref).
// PON_TEST: conv=thiscall args=ptr,ptr ret=void seeds=256 use=fonts
// PON_TEST: poke=0x4F000144:{0|3|6|7|7} poke=0x4F000148:{0x40300000|0x40300040|0x40300040|0}
// PON_TEST: poke=0x40300000:0x00200041 poke=0x40300004:0x005C0042 poke=0x40300008:0x0043006E poke=0x4030000C:0
// PON_TEST: poke=0x40300040:0x0073005C poke=0x40300044:0x00050058 poke=0x40300048:0x005A005C poke=0x4030004C:0x59
// PON_TEST: poke=0x4F000194:{0x3D75C28F|0x3F800000} poke=0x4F00018C:{0|0|0x3C23D70A|0x7FC00000}
// PON_TEST: poke=0x4F000190:{0|0x3C23D70A|0|0x3C23D70A|0x3C23D70A}
// PON_TEST: out=0x0013EF94:0:{0|0x3F000000} out=0x0013EF94:1:{0|0x3F000000|0x3FC00000|0xBF800000|0x3E800000}
// PON_TEST: out=0x0013EF94:2:{0x3F800000|0} out=0x00145F36:0:0x3F800000 out=0x00145F36:3:{0x3F000000|0x3F800000}
// PON_TEST: out=0x000F7E2F:0:0x4D200000 poke=0x4D200044:{256|128} poke=0x4D200048:{256|64}
// PON_TEST: poke=0x4D20004C:{16|0|-4|30} poke=0x4D200060:0x4D300000
// PON_TEST: poke=0x40000350:{640|512} poke=0x40000354:{480|448}
// PON_TEST: stub=0x00146380:{0|0|1} stub=0x00146F62:{1|0|1|1}
// PON_TEST: execute=0x00146E70,0x00145E0A,0x00145E8A,0x00145DF7
// PON_TEST: deref=0x00146AA9:0:0x58 deref=0x00146380:0:12 deref=0x00146380:5:12 deref=0x00146F62:0:12
// PON_TEST: deref=0x00146F62:1:12 deref=0x00146630:1:0x2C deref=0x00146630:4:12 deref=0x00145F7B:0:0x58
PON_FUNC(0x00147023) void LouieRenderObjectText::Render(LouieFile* file, LouieViewport* viewport) {
    if (m_length <= 0 || m_buffer == NULL)
        return;
    LouieRenderObjectBlit glyphBlit;
    f32 cursor[3];
    GetPosition(&cursor[0], &cursor[1], &cursor[2]);
    f32 lineStart[3];
    lineStart[0] = cursor[0];
    lineStart[1] = cursor[1];
    lineStart[2] = cursor[2];
    f32 advanceScale = m_textSize;
    f32 c0, c1, c2, c3;
    GetColour(&c0, &c1, &c2, &c3);
    glyphBlit.SetBaseColour(c0, c1, c2, c3);
    s32 length = m_length;
    glyphBlit.m_position[0] = cursor[0];
    glyphBlit.m_position[1] = cursor[1];
    glyphBlit.m_position[2] = cursor[2];
    u16* text = m_buffer;
    s32 font = g_louieTextSource_0030F914.GetFontId(m_groupId);
    LouieFontIter it;
    g_louieFonts_0030F93C.Find(&it, font);
    LouieFontNode* node = it.m_node;
    s32 texWidth = node->m_font.m_texWidth;
    LouieFont* fontRecord = &node->m_font;
    s32 texHeight = fontRecord->m_texHeight;
    LouieFileView* screen = (LouieFileView*)file;
    s32 screenWidth = screen->m_width;
    s32 screenHeight = screen->m_height;
    f32 pixel = 1.0f / (f32)screenWidth;
    f32 scaleX = pixel * advanceScale;
    f32 scaleY = advanceScale / (f32)screenHeight;
    m_lineHeight = (f32)fontRecord->m_lineHeight * scaleY;
    g_louieLineObjectCount = 0;
    BOOL escape = FALSE;
    m_maxIconHeight = 0.0f;
    f32 margin = 0.0f > m_lineHeight ? 0.0f : m_lineHeight;
    LouieGlyph space = *g_louieFonts_0030F93C.GetGlyph(font, ' ');
    for (s32 i = 0; i < length; i++) {
        u16 c = text[i];
        if (c == '\\') {
            escape = TRUE;
            continue;
        }
        if (escape) {
            escape = FALSE;
            if (c == 'n') {
                if (!NewLine(cursor, lineStart))
                    break;
                continue;
            }
            if (c != 's')
                continue;
        } else {
            if (cursor[1] - margin * 2.0f > 1.0f)
                continue;
            if (0.0f > margin * 2.0f + cursor[1])
                continue;
            if (WouldWrap(cursor, font, length, text, i, lineStart, scaleX, file, pixel) &&
                !NewLine(cursor, lineStart))
                break;
            if (c != ' ') {
                LouieGlyph glyph = *g_louieFonts_0030F93C.GetGlyph(font, c);
                BOOL icon = LouieText_IsIconChar(c);
                glyphBlit.m_materialCrc = fontRecord->GetPageMaterial(glyph.m_page);
                glyphBlit.m_materials = fontRecord->m_materials;
                f32 xs = scaleX;
                cursor[0] = (f32)glyph.m_left * xs + cursor[0];
                glyphBlit.m_position[0] = cursor[0];
                glyphBlit.m_position[1] = cursor[1];
                glyphBlit.m_position[2] = cursor[2];
                advanceScale = xs;
                if (icon) {
                    SetupIcon(&glyphBlit, &glyph, screenWidth, screenHeight, cursor);
                    advanceScale = pixel;
                } else {
                    s32 width = glyph.m_cellWidth - glyph.m_left;
                    f32 w = (f32)width;
                    f32 h = (f32)glyph.m_cellHeight;
                    glyphBlit.m_size[0] = w * xs;
                    glyphBlit.m_size[1] = h * scaleY;
                    glyphBlit.m_size[2] = 1.0f;
                    f32 th = (f32)texHeight;
                    f32 tw = (f32)texWidth;
                    f32 du = w / tw;
                    f32 dv = h / th;
                    glyphBlit.m_texLeft = (f32)(glyph.m_texX + glyph.m_left) / tw;
                    glyphBlit.m_texTop = (f32)glyph.m_texY / th;
                    glyphBlit.m_texRight = glyphBlit.m_texLeft + du;
                    glyphBlit.m_texBottom = glyphBlit.m_texTop + dv;
                }
                f32 shadowX = m_shadowX;
                f32 shadowY = m_shadowY;
                if (shadowX != 0.0f || shadowY != 0.0f) {
                    LouieRenderObjectBlit shadow;
                    shadow.CopyBlit(&glyphBlit);
                    shadow.m_position[1] = shadow.m_position[1] - shadowY;
                    shadow.m_position[0] = shadow.m_position[0] + shadowX;
                    shadow.SetBaseColour(0.0f, 0.0f, 0.0f, c3);
                    AddGlyph(&shadow, viewport);
                }
                AddGlyph(&glyphBlit, viewport);
                cursor[0] = (f32)(glyph.m_right + glyph.m_width) * advanceScale + cursor[0];
                continue;
            }
        }
        cursor[0] = (f32)(space.m_width + space.m_right + space.m_left) * scaleX + cursor[0];
    }
    AlignLine();
    g_louieLineObjectCount = 0;
}
