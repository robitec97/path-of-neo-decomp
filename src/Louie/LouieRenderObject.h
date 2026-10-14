// LouieRenderObject.h - Louie render objects (Louie\LouieRenderObject.cpp, file name
// from the class names): the base LouieRenderObject and the Blit / Quad / Line /
// Text kinds (RTTI).
//
// Layout from the constructors (base 0x00145E0A, Blit 0x00146E70, Text
// 0x00146EB6), the copies (slot 1) and the serialisers' labels (MaterialID,
// CRC, PositionX/Y/Z, SizeX/Y/Z, BaseColorR/G/B/A, Rotation; TexCoord0X/0Y,
// TexCoord2X/2Y, Flags; TextID, Text Group ID, FontID, DropShadowDistanceX/Y,
// TextSize, Text Alignment). Other names are descriptive.
#pragma once
#include <pon/pon.h>

class sfSerialiser;
class sfFileHeader;
class SUString;
class LouieFile;
struct LouieViewport;

// A colour as four floats R, G, B, A (0x0010FEA4 unpacks a packed RGBA value,
// R in the top byte; ToARGB packs it again). Same class as Overlays.h's HudColour.
struct HudColour {
    f32 m_c[4];

    HudColour() {}           // (locals filled field by field)
    HudColour(u32 rgba);     // 0x0010FEA4
    u32 ToARGB();            // 0x000F6A4C
};

// The material list behind a render object (+0x10): looked up by CRC
// (0x000A8F8A) or by index (0x000A8DD9, Overlays.h LouieMovieList::GetMovie).
struct LouieMaterial {
    u8 m_00[0x24];
    u32 m_flags;                         // 0x24: 0x400 full-screen, 0x84500 aspect-corrected
};
struct LouieMaterialList {
    LouieMaterial* FindByCrc(s32 crc, s32 a2);     // 0x000A8F8A
    LouieMaterial* GetAt(s32 index, s32 a2);       // 0x000A8DD9
};

// A primitive buffer (SX3Prim.cpp, created by 0x000AB6C8; deleted through slot 0).
struct LouiePrim {
    virtual ~LouiePrim();
};

class LouieRenderObject {
public:
    LouieRenderObject();                                  // 0x00145E0A
    // Inline in the original (the text renderer's locals); out-of-line copy 0x00146F57.
    inline ~LouieRenderObject() { FreePrims(); }
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header) = 0;   // 0 (pure in the base)
    virtual void CopyFrom(LouieRenderObject* other);      // 1: 0x00145EEF

    BOOL IsTransparent();                                 // 0x00145E5E: alpha == 0
    void FreePrims();                                     // 0x00145E8A
    LouieMaterial* GetMaterial();                         // 0x00145EB1
    void TakeColour(LouieRenderObject* other);            // 0x00145ED6
    void GetColour(f32* c0, f32* c1, f32* c2, f32* c3);   // 0x00145F36: unpacks m_colour
    void SetColour(f32 c0, f32 c1, f32 c2, f32 c3);       // 0x00146C9C: packs into m_pendingColour
    void SetBaseColour(f32 c0, f32 c1, f32 c2, f32 c3);   // 0x00146CDD: packs into m_colour
    BOOL SerialiseBase(sfSerialiser* s, sfFileHeader* header);   // 0x00146D1E
    void GetPosition(f32* x, f32* y, f32* z);             // 0x0013EF94 (z optional)
    void GetSize(f32* x, f32* y, f32* z);                 // 0x0013EFB6 (y, z optional)

    s32 m_frame;                         // 0x04: which prim buffer is drawn this frame
    LouiePrim* m_prims[2];               // 0x08
    LouieMaterialList* m_materials;      // 0x10
    s32 m_type;                          // 0x14: 2 blit, 3 text (2..4 serialise their own part)
    s32 m_materialIndex;                 // 0x18: "MaterialID", -1 = none
    s32 m_materialCrc;                   // 0x1C: "CRC" (file version > 27)
    f32 m_position[3];                   // 0x20
    f32 m_size[3];                       // 0x2C
    u32 m_colour;                        // 0x38: RGBA, -1 by default
    u32 m_pendingColour;                 // 0x3C: moved into m_colour by TakeColour
    f32 m_rotation;                      // 0x40 (file version > 7)
};
PON_OFFSET(LouieRenderObject, m_materials, 0x10);
PON_OFFSET(LouieRenderObject, m_position, 0x20);
PON_OFFSET(LouieRenderObject, m_colour, 0x38);
PON_SIZE(LouieRenderObject, 0x44);

// A textured rectangle: texture coordinates of two corners and flags.
class LouieRenderObjectBlit : public LouieRenderObject {
public:
    LouieRenderObjectBlit();                              // 0x00146E70
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);   // 0: 0x00145FAD
    virtual void CopyFrom(LouieRenderObject* other);      // 1: 0x00145FA8 (jmp CopyBlit)
    void CopyBlit(LouieRenderObjectBlit* other);          // 0x00145F7B

    f32 m_texBottom;                     // 0x44: "TexCoord2Y" (1)
    f32 m_texTop;                        // 0x48: "TexCoord0Y" (0)
    f32 m_texLeft;                       // 0x4C: "TexCoord0X" (0)
    f32 m_texRight;                      // 0x50: "TexCoord2X" (1)
    u32 m_flags;                         // 0x54: "Flags"
};
PON_SIZE(LouieRenderObjectBlit, 0x58);

// Same fields as the blit; its vftable (0x002A8618) and constructor are in
// another file, only the serialiser is here.
class LouieRenderObjectQuad : public LouieRenderObject {
public:
    LouieRenderObjectQuad();                              // 0x0013EFDC (LouieKeyframe.cpp; allocated with 0x84 bytes)
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);   // 0: 0x00146179

    f32 m_texBottom;                     // 0x44
    f32 m_texTop;                        // 0x48
    f32 m_texLeft;                       // 0x4C
    f32 m_texRight;                      // 0x50
};

class LouieRenderObjectLine : public LouieRenderObject {
public:
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);   // 0: 0x00146173 (returns TRUE)
    // Added for LouieKeyframe.cpp (constructor and copy; the fields have no labels).
    LouieRenderObjectLine();                              // 0x0013EFF5: size 0.02
    LouieRenderObjectLine* CopyLine(LouieRenderObjectLine* other);   // 0x0013F04E

    f32 m_44;                            // 0x44 (0)
    f32 m_48;                            // 0x48 (0)
    f32 m_4C;                            // 0x4C (0)
    s32 m_50;                            // 0x50 (0)
};
PON_SIZE(LouieRenderObjectLine, 0x54);

// A glyph of a Louie font (11 words, copied out of the font's table).
struct LouieGlyph {
    LouieGlyph();                        // 0x0013C3B1
    s32 m_00;
    s32 m_left;                          // 0x04: space before the glyph
    s32 m_width;                         // 0x08
    s32 m_right;                         // 0x0C: space after the glyph
    s32 m_cellWidth;                     // 0x10
    s32 m_cellHeight;                    // 0x14
    s32 m_18;
    s32 m_1C;
    s32 m_page;                          // 0x20: texture page (the font's 0x0013C38E gives its material)
    s32 m_texX;                          // 0x24
    s32 m_texY;                          // 0x28
};
PON_SIZE(LouieGlyph, 0x2C);

class LouieRenderObjectText : public LouieRenderObject {
public:
    LouieRenderObjectText();                              // 0x00146EB6
    virtual BOOL Serialise(sfSerialiser* s, sfFileHeader* header);   // 0: 0x00146ADF
    virtual void CopyFrom(LouieRenderObject* other);      // 1: 0x0014701E (jmp CopyText)

    BOOL IsBreak(s32 length, u16* text, s32 index);       // 0x00146315 (does not use `this`)
    x87 GlyphWidth(LouieGlyph* glyph, u16 c, f32 scale, f32 iconScale);  // 0x0014634D (does not use `this`)
    BOOL WouldWrap(f32* pos, s32 font, s32 length, u16* text, s32 index, f32* lineStart, f32 scale,
                   LouieFile* file, f32 iconScale);       // 0x00146380
    void AlignLine();                                     // 0x0014653C
    void SetupIcon(LouieRenderObjectBlit* blit, LouieGlyph* glyph, s32 width, s32 height, f32* pos);  // 0x00146630
    u16* FindValueTag(u16* text, s32 length, s32* index); // 0x001466D2 (does not use `this`)
    s32 WordLength(u16* text);                            // 0x0014671C (does not use `this`)
    void SetValues(s32 a, s32 b);                         // 0x00146740
    void ResetPaging();                                   // 0x00146751
    void Page(u16** text, s32* length);                   // 0x00146772
    u16* GetTextBuffer(SUString* text, s32* length);      // 0x0014693B
    void AddGlyph(LouieRenderObjectBlit* blit, LouieViewport* viewport);   // 0x00146AA9 (does not use `this`)
    void SetText(SUString* text);                         // 0x00146B82
    void SetTextId(s32 id);                               // 0x00146BD1
    void CopyText(LouieRenderObjectText* other);          // 0x00146BE5
    BOOL NewLine(f32* pos, f32* lineStart);               // 0x00146F62
    void UpdateText(s32 unused);                          // 0x00146FD2
    void Render(LouieFile* file, LouieViewport* viewport);   // 0x00147023

    s32 m_length;                        // 0x44: characters in m_buffer (-1 by the constructor)
    u16* m_buffer;                       // 0x48
    s32 m_wrapping;                      // 0x4C: inside a word too wide for a line
    s32 m_textId;                        // 0x50: "TextID", -1 = own text (m_text)
    s32 m_values[2];                     // 0x54: substituted for "%d#"
    u16 m_text[21];                      // 0x5C: own text (20 characters)
    s32 m_fontId;                        // 0x88: "FontID"
    f32 m_shadowX;                       // 0x8C: "DropShadowDistanceX"
    f32 m_shadowY;                       // 0x90: "DropShadowDistanceY"
    f32 m_textSize;                      // 0x94: "TextSize" (0.06)
    s32 m_groupId;                       // 0x98: "Text Group ID"
    s32 m_alignment;                     // 0x9C: "Text Alignment" (1 right, 2 centre)
    s16 m_pageDelay;                     // 0xA0: frames until the next page
    s16 m_pageStart;                     // 0xA2: where the next page starts (-1 none)
    s16 m_pageFrom;                      // 0xA4: first character shown
    s16 m_pageLength;                    // 0xA6: characters shown
    f32 m_A8;                            // 0xA8: -1.0
    f32 m_lineHeight;                    // 0xAC
    f32 m_maxIconHeight;                 // 0xB0: tallest icon on the current line
};
PON_OFFSET(LouieRenderObjectText, m_text, 0x5C);
PON_OFFSET(LouieRenderObjectText, m_fontId, 0x88);
PON_OFFSET(LouieRenderObjectText, m_pageDelay, 0xA0);
PON_SIZE(LouieRenderObjectText, 0xB4);

// The glyph blits of the line being laid out (0x0030FB88, 150 at most).
extern LouieRenderObject* g_louieLineObjects[150];   // 0x0030FB88
extern s32 g_louieLineObjectCount;                   // 0x0030FDE0
