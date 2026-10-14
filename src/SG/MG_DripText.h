// MG_DripText.h - mgDripText of Z:\M3\Code\SG\MG_DripText.cpp (0x0015C219-0x0015D306):
// a grid of font characters drawn over the screen, lit by "drops" that run down
// the columns - the Matrix code rain (interpretation, hypothesis). Created by the
// game display (mgDisplayGame, 0x0015BAEA: new 0xD30 bytes; pointer at 0x003126A0).
//
// Class name and vftable from RTTI (0x002AD26C: deleting destructor, Update,
// Render; no base class). Member, method and helper names are descriptive.
// The whole file was compiled without optimisation (every value goes through
// the frame, inline member functions are called out of line from this file's
// own copies, e.g. 0x0015C219, 0x0015C812, 0x0015CF43).
#pragma once
#include <pon/pon.h>

#include "unknown/Perlin.h"

class mgDripText;

// SXRandom (0x00047C56, SX3Player.h) under a local name: one LCG word.
class mgDripRandom {
public:
    u32 m_seed;

    mgDripRandom(u32 seed) : m_seed(seed) {}
    x87 FloatRange_00047C7D(f32 lo, f32 hi);   // lo..hi, unrounded in ST0
};
PON_SIZE(mgDripRandom, 4);

// The noise generator with the empty constructor the original calls out of line
// (0x000FA33B, `mov eax, ecx; ret`, folded with other empty constructors).
struct mgDripPerlin : Perlin {
    mgDripPerlin();
};
PON_SIZE(mgDripPerlin, 0xD00);

// One glyph of the font: place and size in the texture (8 bytes, Font.cpp's FontGlyph).
struct mgDripGlyph {
    u16 x;
    u16 y;
    u8 width;
    u8 height;
    u8 m_06[2];
};
PON_SIZE(mgDripGlyph, 8);

// The font object of Font_Load (0x0003AF8E, src/unknown/Font.cpp), as far as this
// file uses it: the glyphs, the texture size and (hypothesis) the texture.
struct mgDripFontInfo {
    u8 m_00[0x18];
    s32 width;                  // 0x18 (font +0x818); converted as signed (cvtsi2ss)
    s32 height;                 // 0x1C (font +0x81C)
    u8 m_20[0x3C - 0x20];
    void* texture;              // 0x3C (font +0x83C): handed to the device's SetTexture
    u8 m_40[0x54 - 0x40];
};
struct mgDripFont {
    mgDripGlyph glyphs[256];    // 0x000
    mgDripFontInfo info;        // 0x800
};
PON_SIZE(mgDripFont, 0x854);

// One character cell of the grid (0x14 bytes; the grid g_dripCells[64][64] is a
// static array, of which [columns][rows] = 32 x 32 are used).
struct mgDripCell {
    f32 m_life;                 // 0x00: counts down; a new character when it runs out
    f32 m_maxLife;              // 0x04
    f32 m_fade;                 // 0x08: brightness lost per second
    f32 m_brightness;           // 0x0C: the HSV value of the character
    u8 m_char;                  // 0x10: glyph index ('A'..'d')
    u8 m_11[3];

    void Init(mgDripText* owner);   // 0x0015CE70
};
PON_SIZE(mgDripCell, 0x14);

// A drop running down one column (0x28 bytes, 30 of them).
struct mgDripDrop {
    mgDripText* m_owner;        // 0x00
    u32 m_column;               // 0x04
    u32 m_row;                  // 0x08
    f32 m_progress;             // 0x0C: fraction of the way to the next row
    f32 m_speed;                // 0x10: rows per second
    f32 m_14;                   // 0x14: 6..13, not read in this file
    f32 m_glow;                 // 0x18: life of the cells it lights
    f32 m_lifetime;             // 0x1C: seconds left
    u8 m_20[4];
    u8 m_24;                    // 0x24: set with probability 0.94, not read in this file
    u8 m_active;                // 0x25
    u8 m_26[2];

    mgDripDrop();                                // 0x0015C219
    void Start();                                // 0x0015C23A
    void LightCell(u32 column, u32 row);         // 0x0015C3D9
    void Update(f32 dt);                         // 0x0015C47C
};
PON_SIZE(mgDripDrop, 0x28);

// Screen-space vertex of the character quads (0x18 bytes).
struct mgDripVertex {
    f32 x, y, z;
    u32 colour;                 // 0xAARRGGBB
    f32 u, v;

    mgDripVertex();             // 0x0015D29C
};
PON_SIZE(mgDripVertex, 0x18);

struct mgDripHSV {
    f32 h, s, v;
};
struct mgDripColour {
    f32 r, g, b, a;
    u32 PackARGB_00117251() const;   // RimTrace.cpp's ColourF::PackARGB
};

class mgDripText {
public:
    mgDripText();                                            // 0x0015C59C
    virtual ~mgDripText();                                   // 0x0015C7A7 (deleting: 0x0015C780)
    virtual void Update();                                   // 0x0015CF6B
    virtual void Render();                                   // 0x0015D1AE

    void Reset();                                            // 0x0015CDB8
    u8 RandomChar();                                         // 0x0015C7B9
    x87 CellHeight();                                        // 0x0015C812
    x87 CellWidth();                                         // 0x0015C823
    f32 RandomFloat(f32 lo, f32 hi);                         // 0x0015C834
    void DrawCell(s32 column, s32 row, mgDripCell* cell);   // 0x0015C877
    static void FlushVertices();                             // 0x0015CD7D
    void* GetTexture();                                      // 0x0015CF43

    mgDripDrop* m_drops;        // 0x004: 30 drops
    mgDripRandom m_random;      // 0x008: seed 0x854B
    mgDripPerlin m_perlin;      // 0x00C: initialised, not used in this file
    u8 m_D0C[4];
    f32 m_time;                 // 0xD10: time not yet stepped
    mgDripFont* m_font;         // 0xD14: "common\Fonts\Matrix.ftx"
    f32 m_invTexWidth;          // 0xD18
    f32 m_invTexHeight;         // 0xD1C
    u8 m_D20;                   // 0xD20: set to 1, not read in this file
    u8 m_D21[3];
    mgDripHSV m_colour;         // 0xD24: hue, saturation (value per cell)
};
PON_SIZE(mgDripText, 0xD30);
PON_OFFSET(mgDripText, m_perlin, 0xC);
PON_OFFSET(mgDripText, m_time, 0xD10);
PON_OFFSET(mgDripText, m_colour, 0xD24);
