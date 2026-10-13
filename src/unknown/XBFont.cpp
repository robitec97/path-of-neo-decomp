// XBFont.cpp - a bitmap font object (its message: "XBFont: Incorrect version
// number on font file!") and two D3D helpers, 0x00177A32-0x00177C83.
//
// File: unknown (no __FILE__). Translation unit bounds (see
// docs/findings/XBFont.md): it follows the skeleton shaders and precedes the
// buffer allocator / XBRender.cpp. Its .data/.bss (0x002E274C, the
// header-defined static string 0x002E2750, 0x00368D98 and an array of 0x804
// 24-byte records at 0x00368DA0 built by the dynamic initialiser 0x0021A41F)
// come right after the skeleton shaders' data, so the two helpers before the
// font code (no data of their own) are taken to be part of it. Names are
// descriptive; the class name XBFont is a hypothesis from the message.
#include <pon/pon.h>

// ---- externals ----------------------------------------------------------------------
// D3D8 / XAPI (XDK, WINAPI).
extern "C" u32 __stdcall D3DResource_GetType(void* resource);
PON_REF(0x0021BF00, &D3DResource_GetType);
extern "C" u32 __stdcall D3DResource_Release(void* resource);
PON_REF(0x0021BEB0, &D3DResource_Release);
extern "C" void __stdcall OutputDebugStringA(const char* text);
PON_REF(0x0017E4CC, &OutputDebugStringA);

void operator delete(void* p);   // SXAlloc.cpp (0x0004697B)

// ---- data -----------------------------------------------------------------------------
// Added to the height read from the font file.
PON_DATA(0x002E274C) u32 g_XBFont_ExtraHeight = 4;
// Cleared by the font constructor (nothing else uses it).
PON_DATA(0x00368D98) u32 g_XBFont_00368D98;

// ---- D3D helpers ------------------------------------------------------------------------

// Size of the D3D resource header of `resource` by its type: 0x18 for type 1,
// 0x14 for 3-5, 0xC for 6 and 9, else 0 (hypothesis from the XDK numbering:
// surface; textures; vertex buffer, palette).
// PON_TEST: args=ptr ret=int seeds=48 stub=0x0021BF00:{0|1|2|3|4|5|6|7|8|9|10|0xFFFFFFFF}
PON_FUNC(0x00177A32) u32 XB_ResourceHeaderSize(void* resource) {
    switch (D3DResource_GetType(resource)) {
    case 1:
        return 0x18;
    case 3:
    case 4:
    case 5:
        return 0x14;
    case 6:
    case 9:
        return 0xC;
    }
    return 0;
}

// The smallest tile pitch (0x200 ... 0xE000 bytes, in the hardware's steps)
// that holds a row of `width` texels of `bits` bits; 0 when none does. Called from
// SG_Texture_Xbox.cpp with 32 bits.
// PON_TEST: args={128|192|256|320|384|448|512|640|768|896|1024|1280|1536|1792|2048|2560|3072|3584|4096|5120|6144|7168|8192|10240|12288|14336|129|321|513|897|1537|2561|4097|7169|12289|1|1073741824|16385},{32|32|32|8} ret=int seeds=256
PON_FUNC(0x00177A5F) u32 XB_TilePitch(u32 width, u32 bits) {
    u32 bytes = width * bits >> 3;
    if (bytes <= 0x200) return 0x200;
    if (bytes <= 0x300) return 0x300;
    if (bytes <= 0x400) return 0x400;
    if (bytes <= 0x500) return 0x500;
    if (bytes <= 0x600) return 0x600;
    if (bytes <= 0x700) return 0x700;
    if (bytes <= 0x800) return 0x800;
    if (bytes <= 0xA00) return 0xA00;
    if (bytes <= 0xC00) return 0xC00;
    if (bytes <= 0xE00) return 0xE00;
    if (bytes <= 0x1000) return 0x1000;
    if (bytes <= 0x1400) return 0x1400;
    if (bytes <= 0x1800) return 0x1800;
    if (bytes <= 0x1C00) return 0x1C00;
    if (bytes <= 0x2000) return 0x2000;
    if (bytes <= 0x2800) return 0x2800;
    if (bytes <= 0x3000) return 0x3000;
    if (bytes <= 0x3800) return 0x3800;
    if (bytes <= 0x4000) return 0x4000;
    if (bytes <= 0x5000) return 0x5000;
    if (bytes <= 0x6000) return 0x6000;
    if (bytes <= 0x7000) return 0x7000;
    if (bytes <= 0x8000) return 0x8000;
    if (bytes <= 0xA000) return 0xA000;
    if (bytes <= 0xC000) return 0xC000;
    return bytes <= 0xE000 ? 0xE000 : 0;   // too wide: 0
}

// ---- the font ---------------------------------------------------------------------------
// The font file (inside a resource's data): version 4, height, two more words,
// a fifth word, then two 16-bit values and, 8 bytes on, the glyph table.
struct XBFontFile {
    u32 version;
    u32 height;
    u32 m_08;
    u32 m_0C;
    u32 m_10;
    u16 m_14;
    u16 m_16;
    u32 m_18;
    u8 glyphs[1];              // 0x1C
};

// A resource block: +4 is its data.
struct XBResourceBlock {
    u32 m_00;
    u8* data;
};

class XBFont {
public:
    XBFont();                                                        // 0x00177B8F
    ~XBFont();                                                       // 0x00177C7F
    s32 Create(const XBResourceBlock* block, u32 textureOffset, u32 fontOffset);   // 0x00177BC6
    s32 Destroy();                                                   // 0x00177C2D

    u32 m_height;              // 0x00: file height + g_XBFont_ExtraHeight (0x24 when empty)
    u32 m_04;                  // 0x04 (0x40 when empty)
    u32 m_08;                  // 0x08 (0x40 when empty)
    u16 m_0C;                  // 0x0C
    u16 m_0E;                  // 0x0E
    u32 m_10;                  // 0x10
    void* m_glyphs;            // 0x14: freed by Destroy when m_owned
    void* m_texture;           // 0x18: a D3D resource, released by Destroy when m_owned
    u32 m_1C;                  // 0x1C
    u32 m_20;                  // 0x20
    u32 m_owned;               // 0x24
    u8 m_28;                   // 0x28
};
PON_OFFSET(XBFont, m_owned, 0x24);

// The two fonts are globals constructed by dynamic initialisers (0x00219D7B,
// 0x00219D91).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00177B8F) XBFont::XBFont() {
    m_texture = NULL;
    m_owned = 0;
    m_1C = 0;
    m_20 = 0;
    m_height = 0x24;
    m_04 = 0x40;
    m_08 = 0x40;
    m_0C = 0;
    m_0E = 0;
    m_10 = 0;
    m_glyphs = NULL;
    g_XBFont_00368D98 = 0;
    m_28 = 0;
}

// Takes the font from a loaded resource block: the texture at
// data + textureOffset, the file at data + fontOffset + 8. The header fields
// are taken before the version is checked; E_FAIL (0x80004005) for another
// version than 4. Called from 0x001563F8 for the two global fonts.
// PON_TEST: conv=thiscall args=ptr,int,{0|0x100} ret=int seeds=48
// PON_TEST: poke=0x40000104:0x48000000 poke=0x48000008:{4|4|3|0} poke=0x48000108:{4|5}
PON_FUNC(0x00177BC6) s32 XBFont::Create(const XBResourceBlock* block, u32 textureOffset, u32 fontOffset) {
    m_texture = block->data + textureOffset;
    const XBFontFile* file = (const XBFontFile*)(block->data + fontOffset + 8);
    u32 version = file->version;
    m_height = file->height + g_XBFont_ExtraHeight;
    m_04 = file->m_08;
    m_08 = file->m_0C;
    if (version != 4) {
        OutputDebugStringA("XBFont: Incorrect version number on font file!\n");
        return (s32)0x80004005;
    }
    m_0C = file->m_14;
    m_0E = file->m_16;
    m_glyphs = (void*)file->glyphs;
    return 0;
}

// Releases what the font owns and resets it (not m_28, not the global).
// PON_TEST: conv=thiscall ret=int seeds=48 poke=0x4F000124:{0|1|1} poke=0x4F000118:{0|0x48000000}
PON_FUNC(0x00177C2D) s32 XBFont::Destroy() {
    if (m_owned != 0) {
        if (m_texture != NULL) {
            D3DResource_Release(m_texture);
            m_texture = NULL;
        }
        operator delete(m_glyphs);
    }
    m_texture = NULL;
    m_owned = 0;
    m_1C = 0;
    m_20 = 0;
    m_0C = 0;
    m_0E = 0;
    m_10 = 0;
    m_glyphs = NULL;
    m_04 = 0x40;
    m_08 = 0x40;
    m_height = 0x24;
    return 0;
}

// `jmp Destroy` (used by the fonts' atexit destructors 0x0021B680/0x0021B68A).
// PON_TEST: conv=thiscall ret=void seeds=8
PON_FUNC(0x00177C7F) XBFont::~XBFont() {
    Destroy();
}
