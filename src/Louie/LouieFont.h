// LouieFont.h - Louie fonts (Louie\LouieFont.cpp, 0x0013C2B2-0x0013D0FF; file name after the
// alphabetical order of the Louie files, a hypothesis): glyphs in a tree keyed by character
// (u16), font pages (one material each), the button icon remapping and the shared font table
// ("LouieFontSource" files, version 28) at 0x0030F93C.
//
// The serialiser labels name the fields; class and method names are descriptive.
#pragma once
#include <pon/pon.h>

#include "Louie/LouieTree.h"
#include "SF_FileSystem/SF_Serialiser.h"
#include "SU/SUString.h"
#include "SU/SU_LinkList.h"

class MovieTexture;

// The texture library of a file or font (MoviePlayer.h's MovieTexture records).
struct LouieMaterialLib {
    virtual void Delete(u32 flags);                   // slot 0: deleting destructor
    u8 m_04[0x74 - 0x04];
    s32 m_count;                  // 0x74
    MovieTexture* FindByCrc(s32 crc, s32 a2);        // 0x000A8F8A
    MovieTexture* GetAt(s32 index, s32 a2);          // 0x000A8DD9
};

// SUString (SU/SUString.h) where the Louie code calls the out-of-line constructor and
// destructor (0x00117671 / 0x00117479; config/symbols.d/LouieFile.tsv maps the view's).
class LouieFileString {
public:
    LouieFileString();                     // 0x00117671
    ~LouieFileString();                    // 0x00117479
    SUString* Str() { return (SUString*)this; }
    char* m_str;
};
PON_SIZE(LouieFileString, 4);

// A glyph (payload of a glyph node; LouieRenderObject.h has its own view).
struct LouieFontGlyph {
    LouieFontGlyph();                                     // 0x0013C3B1
    void Serialise(sfSerialiser* s, sfFileHeader* header);   // 0x0013C3E3

    s32 m_id;                     // 0x00: "ID" (the character; the tree key is its low 16 bits)
    s32 m_preAdvance;             // 0x04: "PreAdvance"
    s32 m_charWidth;              // 0x08: "CharWidth" (PostAdvance before version 21)
    s32 m_postAdvance;            // 0x0C: "PostAdvance"
    s32 m_sizeX;                  // 0x10: "SizeX"
    s32 m_sizeY;                  // 0x14: "SizeY"
    s32 m_18;
    class LouieFont* m_font;      // 0x1C: set when read
    s32 m_page;                   // 0x20: "FontPage"
    s32 m_x;                      // 0x24: "XCoord"
    s32 m_y;                      // 0x28: "YCoord"
};
PON_SIZE(LouieFontGlyph, 0x2C);

// The glyph tree: the SUTree.h template with a u16 key (trivial nodes, plain new[]).
struct LouieGlyphTree : public LouieTree<LouieFontGlyph> {
    void Insert(Node* node, u16 key);                 // 0x0013C565
    Node* FindNode(u16 key);                          // 0x0013C6BA
    LouieTextIter* Find(LouieTextIter* result, u16 key);   // 0x0013C831
};
PON_SIZE(LouieTreeNode<LouieFontGlyph>, 0x40);

// A font page ("Font Path", one material).
struct LouieFontPage {
    LouieFontPage();                                  // 0x0013C490
    LouieFontPage& operator=(const LouieFontPage& other);   // 0x0013C2BA
    void Serialise(sfSerialiser* s, sfFileHeader* header);  // 0x0013C4B6
    BOOL IsForThisPlatform();                         // 0x0013C54C: platform 2 or any (-1)

    s32 m_00;                     // 0x00: -1
    s32 m_width;                  // 0x04: "Material Width"
    s32 m_height;                 // 0x08: "Material Height"
    s32 m_platform;               // 0x0C: "Platform" (version > 27)
    LouieFileString m_path;       // 0x10: "Font Path"
    s32 m_14;                     // 0x14: 0
    s32 m_crc;                    // 0x18: "CRC" (version > 27): the page's material
};
PON_SIZE(LouieFontPage, 0x1C);
typedef SU_LinkList<LouieFontPage> LouieFontPageList;

class LouieFont {
public:
    LouieFont();                                      // 0x0013CA41
    ~LouieFont();                                     // 0x0013C9E3
    s32 GetPageMaterialChecked(s32 page);             // 0x0013C2F7: pages 0..21, else 0
    s32 GetPageMaterial(s32 page);                    // 0x0013C38E
    void ReleaseMaterials();                          // 0x0013C3A3
    void RemapButtonIcons();                          // 0x0013C5FE
    void BuildMaterialMap();                          // 0x0013C63B
    s32 Serialise(sfSerialiser* s, sfFileHeader* header);   // 0x0013CAAA: returns m_id

    LouieFileString m_name;       // 0x00: "Name"
    s32 m_id;                     // 0x04: -1
    LouieGlyphTree m_glyphs;      // 0x08: "NumChrs"
    s32 m_pointSize;              // 0x28: "PointSize"
    s32 m_numPages;               // 0x2C: "NumFontPages"
    s32 m_materialWidth;          // 0x30: "Material Width"
    s32 m_materialHeight;         // 0x34: "Material Height"
    s32 m_maxTextHeight;          // 0x38: "MaxTextHeight" (version > 20)
    LouieFontPageList m_pages;    // 0x3C: "Font Pages" (count +0x44: "Num Font LMTs")
    LouieMaterialLib* m_materials;   // 0x4C: the font's texture library
    s32 m_materialIndex;          // 0x50: its load index (-1)
    s32* m_materialMap;           // 0x54: "FontMapArray": the pages' material CRCs, icons remapped
    s32 m_iconMaterials[25];      // 0x58: the first 25 entries as loaded
};
PON_SIZE(LouieFont, 0xBC);

typedef LouieTree<LouieFont> LouieFontTree;
PON_SIZE(LouieTreeNode<LouieFont>, 0xD0);

// The shared font table (0x0030F93C).
class LouieFontSource {
public:
    LouieFontSource();                                // 0x0013CDF8
    s32 Serialise(sfSerialiser* s, s32 existing, s32 key, LouieFont** font);   // 0x0013CEF0
    s32 LoadFile(const char* name, s32 existing, s32 key, LouieFont** font);   // 0x0013CFE5
    s32 LoadFile(SUString* name, s32 existing, s32 key, LouieFont** font);     // 0x0013D0DA
    LouieFontGlyph* GetGlyph(s32 font, u16 c);            // 0x0013C944: falls back to the first font / glyph

    LouieFontTree m_fonts;        // 0x00
    s32 m_version;                // 0x20: of the last file read
};
PON_SIZE(LouieFontSource, 0x24);

// Remaps a button icon: map[slot of `input`] = original[icon of `joyInput`] (cdecl).
void MapNewButtonIcon(s32 input, s32 joyInput, s32* original, s32* map);   // 0x0013C32E
s32 LouieFont_GetInputIconSlot(s32 input);         // 0x0013C315
