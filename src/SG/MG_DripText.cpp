// MG_DripText.cpp - Z:\M3\Code\SG\MG_DripText.cpp (0x0015C219-0x0015D306): mgDripText.
//
// Bounds (observed): the file's __FILE__ is used by the constructor
// (0x0015C59C); its first function 0x0015C219 (the drop constructor) and every
// function up to 0x0015D306 (the vertex constructor run by the dynamic
// initializer 0x00219E0C) is unoptimised code reached only from this file, the
// vftable or its initializers. mgBuildShadowRenderList (0x0015D307) starts the
// next file. Data: .rdata 0x002AD230-0x002AD27F (path, font name, vftable,
// 65/255 and 90/255), .data 0x002E1228-0x002E1287 (tweakables and the RTTI
// type descriptor), .bss 0x00312770-0x00326E07 (counters, the header string
// 0x0031277C, the cell grid, the base colour, the vertex buffer). See
// docs/findings/MG_DripText.md.
//
// Unoptimised code: values pass through the frame; only the behaviour is
// reconstructed. Inline member functions of the original were emitted out of
// line in this file and are reconstructed as ordinary (called) functions.
#include <pon/pon.h>

#include "SG/MG_DripText.h"

static inline f32 Bits(u32 v) {
    return __builtin_bit_cast(f32, v);
}

// ---- externals -------------------------------------------------------------------------
PON_REF(0x00047C7D, &mgDripRandom::FloatRange_00047C7D);
PON_REF(0x00112721, &Perlin::Init);
PON_REF(0x00117251, &mgDripColour::PackARGB_00117251);
// mgDripPerlin::mgDripPerlin -> 0x000FA33B (config/symbols.d/MG_DripText.tsv)

void* operator new(unsigned int size, const char* file, int line) throw();   // 0x00046D5B

mgDripFont* Font_Load_0003AF8E(const char* name, s32 a2);
PON_REF(0x0003AF8E, &Font_Load_0003AF8E);
mgDripHSV mgDrip_ToHSV_0010FF00(mgDripColour c);
PON_REF(0x0010FF00, &mgDrip_ToHSV_0010FF00);
mgDripColour mgDrip_FromHSV_0010FDBD(mgDripHSV hsv);
PON_REF(0x0010FDBD, &mgDrip_FromHSV_0010FDBD);
// Byte 0x00367768 | byte 0x00367769 (the game is paused, hypothesis).
u8 sgIsPaused_0016FCEF();
PON_REF(0x0016FCEF, &sgIsPaused_0016FCEF);

extern u32 g_sgShader_Screen_id;                         // 0x002E2308
PON_REF(0x002E2308, &g_sgShader_Screen_id);

// The graphics device (sgGraphicsDevice_Xbox, vftable 0x002AD89C): only the
// slots this file calls are named (offsets matter, the names are hypotheses).
class mgDripDevice {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06(); virtual void vf07();
    virtual void vf08();
    virtual void SetBlendMode(int mode);                           // 0x24
    virtual void vf0A(); virtual void vf0B(); virtual void vf0C(); virtual void vf0D();
    virtual void vf0E(); virtual void vf0F(); virtual void vf10(); virtual void vf11();
    virtual void vf12(); virtual void vf13(); virtual void vf14(); virtual void vf15();
    virtual void vf16(); virtual void vf17(); virtual void vf18(); virtual void vf19();
    virtual void vf1A(); virtual void vf1B(); virtual void vf1C(); virtual void vf1D();
    virtual void vf1E(); virtual void vf1F();
    virtual void SetVertexShader(u32 handle, int constants);       // 0x80
    virtual void vf21(); virtual void vf22(); virtual void vf23(); virtual void vf24();
    virtual void vf25(); virtual void vf26(); virtual void vf27(); virtual void vf28();
    virtual void vf29();
    virtual void SetTexture(int stage, void* texture);             // 0xA8
    virtual void vf2B(); virtual void vf2C(); virtual void vf2D(); virtual void vf2E();
    virtual void vf2F(); virtual void vf30(); virtual void vf31(); virtual void vf32();
    virtual void vf33(); virtual void vf34();
    virtual void SetDepthRange(int index);                         // 0xD4 (0x00161180: depth clip planes of range `index`)
    virtual void vf36(); virtual void vf37(); virtual void vf38(); virtual void vf39();
    virtual void vf3A(); virtual void vf3B(); virtual void vf3C();
    // 0xF4 (0x00161E8A): D3DDevice_DrawVerticesUP; kind 5 = quad list (count rounded to 4), stride 0x18
    virtual void DrawPrimitiveUP(int kind, const void* vertices, int count, int a4);
};
extern mgDripDevice* g_mgDripDevice_003282D8;
PON_REF(0x003282D8, &g_mgDripDevice_003282D8);

// ---- data ------------------------------------------------------------------------------
// Tweakables (.data, in this order; 0x002E1240 and 0x002E1260 are not read by any code).
PON_DATA(0x002E1228) f32 g_dripStep = 0.0266666673f;       // seconds per drop step (1/37.5)
PON_DATA(0x002E122C) f32 g_dripLengthMin = 6.0f;           // drop +0x14 range (hypothesis: length)
PON_DATA(0x002E1230) f32 g_dripLengthMax = 13.0f;
PON_DATA(0x002E1234) f32 g_dripSpeedMin = 16.0f;
PON_DATA(0x002E1238) f32 g_dripSpeedMax = 48.0f;
PON_DATA(0x002E123C) f32 g_dripFlagChance = 0.94f;         // drop +0x24
PON_DATA(0x002E1240) f32 g_drip_002E1240 = 5.0f;
PON_DATA(0x002E1244) f32 g_dripColumns = 32.0f;
PON_DATA(0x002E1248) f32 g_dripRows = 32.0f;
PON_DATA(0x002E124C) f32 g_dripCellLifeMin = 1.0f;
PON_DATA(0x002E1250) f32 g_dripCellLifeMax = 4.0f;
PON_DATA(0x002E1254) f32 g_dripCellBrightness = 0.35f;
PON_DATA(0x002E1258) f32 g_dripGlowMin = 1.0f;
PON_DATA(0x002E125C) f32 g_dripGlowMax = 2.5f;
PON_DATA(0x002E1260) s32 g_drip_002E1260 = -1;
PON_DATA(0x002E1264) f32 g_dripFadeScale = 2.0f;
// (0x002E1268: RTTI type descriptor of mgDripText)
PON_DATA(0x002E1284) f32 g_dripGlitchChance = 0.031f;      // per cell and frame: a new character

PON_DATA(0x00312770) s32 g_dripQuadCount;                  // quads drawn this frame
PON_DATA(0x00312774) s32 g_drip_00312774;                  // cleared by Render, nothing else uses it
PON_DATA(0x00312778) s32 g_dripVertexCount;
// 0x0031277C: the per-file header std::string static (0x1C bytes; constructed
// by 0x00219DEB with DkString::_Tidy(false, 0), destroyed by 0x0021B6C1).
// Set to {0, 0, 1.0, 0} cells by the dynamic initializer 0x00219E8A.
PON_DATA(0x00312798) mgDripCell g_dripCells[64][64];
// {90/255, 1.0, 65/255, 0} by the dynamic initializer 0x00219E45 (also read by
// MG_Display.cpp, 0x00159734).
PON_DATA(0x00326798) mgDripColour g_dripColour;
// Constructed by the dynamic initializer 0x00219E0C (0x0015D29C each).
extern mgDripVertex g_dripVertices[0x44];
PON_REF(0x003267A8, &g_dripVertices);

// ---- mgDripDrop ------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0015C219) mgDripDrop::mgDripDrop() {
    m_24 = 1;
    m_active = 0;
    m_active = 0;
}

// Picks a column (of g_dripColumns) and a row in the upper third (of
// g_dripRows / 3), speed, glow and lifetime; the drop becomes active. The
// LCG steps are written out (the SXRandom word is advanced in place); the float
// to unsigned conversions go through __ftol2 (64-bit truncation).
// PON_FIXTURE start: poke=0x4F000100:0x4E000000 poke=0x4E000008:int
// PON_FIXTURE start: poke=0x002E1244:{0x42000000|0x40E00000|0x41980000|0x3FC00000|0x42800000}
// PON_FIXTURE start: poke=0x002E1248:{0x42000000|0x41100000|0x40400000|0x42800000|0x41A00000}
// PON_FIXTURE start: poke=0x002E122C:float poke=0x002E1230:float poke=0x002E1234:float poke=0x002E1238:float
// PON_FIXTURE start: poke=0x002E123C:{0x3F70A3D7|0x3F000000|0x7FC00000} poke=0x002E1258:float poke=0x002E125C:float
// PON_TEST: conv=thiscall ret=void seeds=96 use=start
// PON_TEST: stub=0x00047C7D:f{0|0.5|0.94|0.9399999976158142|0.93999999|0.49999999|0.95|1|-1|nan}
// PON_TEST: stub=0x0015C834:f{0|1.5|2.5000000001|16.25|-3|nan}
PON_FUNC(0x0015C23A) void mgDripDrop::Start() {
    mgDripRandom* random = &m_owner->m_random;
    u32 columns = (u32)(s64)(x87)g_dripColumns;
    random->m_seed = random->m_seed * 1664525 + 1013904223;
    u32 r = random->m_seed >> 16;
    r = r % columns;
    m_column = r;
    u32 rows = (u32)(s64)((x87)g_dripRows / (x87)3.0f);
    random->m_seed = random->m_seed * 1664525 + 1013904223;
    r = random->m_seed >> 16;
    r = r % rows;
    m_row = r;
    m_speed = m_owner->RandomFloat(g_dripSpeedMin, g_dripSpeedMax);
    m_14 = m_owner->RandomFloat(g_dripLengthMin, g_dripLengthMax);
    m_24 = (x87)g_dripFlagChance > random->FloatRange_00047C7D(0.0f, 1.0f) ? 1 : 0;
    m_glow = m_owner->RandomFloat(g_dripGlowMin, g_dripGlowMax);
    m_lifetime = m_glow;
    m_progress = 0.0f;
    m_active = 1;
}

// Lights the cell the drop has reached: full life (the drop's glow), the
// brightness raised by 4, a new character, and a fade of brightness / life * 2
// (g_dripFadeScale) per second.
// PON_FIXTURE light: poke=0x4F000100:0x4E000000 poke=0x4F000118:{0x3F800000|0x40200000|0|0xBF800000|0x7FC00000|0x40533333}
// PON_FIXTURE light: poke=0x003127A4:float poke=0x003127CC:float poke=0x00312C90:float poke=0x00312CA4:float
// PON_FIXTURE light: poke=0x00312CCC:float poke=0x00313190:float poke=0x003262A4:float poke=0x003262CC:float
// PON_FIXTURE light: poke=0x00326790:float poke=0x002E1264:{0x40000000|0x40400000|0x3F000000}
// PON_TEST: conv=thiscall args={0|1|63},{0|2|63} ret=void seeds=96 use=light stub=0x0015C7B9:int
PON_FUNC(0x0015C3D9) void mgDripDrop::LightCell(u32 column, u32 row) {
    mgDripCell* cell = &g_dripCells[column][row];
    f32 glow = m_glow;
    cell->m_life = glow;
    cell->m_maxLife = glow;
    cell->m_brightness = cell->m_life / cell->m_maxLife * 4.0f + cell->m_brightness;
    cell->m_char = m_owner->RandomChar();
    cell->m_fade = cell->m_brightness / cell->m_maxLife * g_dripFadeScale;
}

// Runs the lifetime down (inactive when it is over), then moves down one row
// (wrapping) for every whole step of progress: the cell left behind dims to 30%
// (brightness and fade), the new one is lit.
// PON_FIXTURE drop: poke=0x4F000100:0x4E000000 poke=0x4F000125:{1|1|1|1|0|2}
// PON_FIXTURE drop: poke=0x4F00011C:{0x3F800000|0x3D000000|0x3D088889|0|0xBF800000|0x7FC00000|0x41200000}
// PON_FIXTURE drop: poke=0x4F00010C:{0|0x3F000000|0x3F7D70A4|0x3FC00000|0x404CCCCD|0x7FC00000|0xBF800000}
// PON_FIXTURE drop: poke=0x4F000110:{0x3F800000|0x41800000|0x42400000|0|0x7FC00000}
// PON_FIXTURE drop: poke=0x4F000104:{0|1|31|63} poke=0x4F000108:{0|5|30|31|63}
// PON_FIXTURE drop: poke=0x002E1248:{0x42000000|0x42000000|0x41F80000|0x40400000|0x42800000}
// PON_FIXTURE drop: poke=0x00312CA0:float poke=0x00312CA4:float poke=0x00312CB4:float poke=0x00312CB8:float
// PON_FIXTURE drop: poke=0x00312D04:float poke=0x00312D08:float poke=0x00312D18:float poke=0x00312D1C:float
// PON_FIXTURE drop: poke=0x00312D2C:float poke=0x00312D30:float poke=0x00312F0C:float poke=0x00312F10:float
// PON_TEST: conv=thiscall args={0x3D08AB86|0x3DCCCCCD|0|0xBF000000|0x3F800000|0x7FC00000} ret=void seeds=128 use=drop
PON_FUNC(0x0015C47C) void mgDripDrop::Update(f32 dt) {
    if (!m_active)
        return;
    m_lifetime -= dt;
    if (0.0f >= m_lifetime) {
        m_active = 0;
        return;
    }
    m_progress += dt * m_speed;
    while (m_progress > 1.0f) {
        mgDripCell* cell = &g_dripCells[m_column][m_row];
        cell->m_brightness *= 0.3f;
        cell->m_fade *= 0.3f;
        m_row = (m_row + 1) % (s32)g_dripRows;
        m_progress -= 1.0f;
        LightCell(m_column, m_row);
    }
}

// ---- mgDripText ------------------------------------------------------------------------
// The base colour's hue and saturation, 30 drops (tracked new, line 298), the
// font and its texel size, the noise generator, then Reset.
// PON_FIXTURE ctor: stub=0x00046D5B:{0x4C000000|0x4C000000|0x4C000000|0} stub=0x0003AF8E:0x4B000000
// PON_FIXTURE ctor: poke=0x4B000818:{256|512|0|0xFFFFFFFF|3|0x7FFFFFFF} poke=0x4B00081C:{128|64|7|0x80000000|0}
// PON_FIXTURE ctor: poke=0x00326798:{0x3EB4B4B5|0x3F800000|0|0x3F000000} poke=0x0032679C:{0x3F800000|0x3E800000|0}
// PON_FIXTURE ctor: poke=0x003267A0:{0x3E828283|0x3F800000|0x3F400000} poke=0x003267A4:{0|0x3F800000}
// PON_TEST: conv=thiscall ret=ptr seeds=64 use=ctor execute=0x0010FF00
PON_FUNC(0x0015C59C) mgDripText::mgDripText() : m_random(0x854B) {
    m_D20 = 1;
    m_colour.h = 0.0f;
    m_colour.s = 0.0f;
    m_colour.v = 1.0f;
    const char* fontName = "common\\Fonts\\Matrix.ftx";
    m_colour = mgDrip_ToHSV_0010FF00(g_dripColour);
    m_drops = new ("Z:\\M3\\Code\\SG\\MG_DripText.cpp", 0x12A) mgDripDrop[30];
    m_font = Font_Load_0003AF8E(fontName, 0);
    f32 width = (f32)m_font->info.width;
    f32 height = (f32)m_font->info.height;
    m_invTexWidth = 1.0f / width;
    m_invTexHeight = 1.0f / height;
    m_perlin.Init(0x1F9);
    for (s32 i = 0; i < 30; i++) {
        mgDripDrop* drop = &m_drops[i];
        drop->m_owner = this;
    }
    Reset();
}

// The destructor only resets the vptr (nothing is freed).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0015C7A7) mgDripText::~mgDripText() {
    ;
}

// A random character 'A' + 0..35 from the object's LCG.
// PON_TEST: conv=thiscall ret=bool poke=0x4F000108:int
PON_FUNC(0x0015C7B9) u8 mgDripText::RandomChar() {
    mgDripRandom* random = &m_random;
    u32 range = 'e' - 'A';
    random->m_seed = random->m_seed * 1664525 + 1013904223;
    u32 r = random->m_seed >> 16;
    r = r % range + 'A';
    u8 c = (u8)r;
    return c;
}

// Height and width of a cell on the screen (x87, unrounded).
// PON_TEST: conv=thiscall ret=double poke=0x002E1248:{0x42000000|0x40400000|0|0x7FC00000|0x41980000|0xC0E00000}
PON_FUNC(0x0015C812) x87 mgDripText::CellHeight() {
    return (x87)1.0f / (x87)g_dripRows;
}

// PON_TEST: conv=thiscall ret=double poke=0x002E1244:{0x42000000|0x40400000|0|0x7FC00000|0x41980000|0xC0E00000}
PON_FUNC(0x0015C823) x87 mgDripText::CellWidth() {
    return (x87)1.0f / (x87)g_dripColumns;
}

// lo + (hi - lo) * a random fraction (rounded to float first).
// PON_TEST: conv=thiscall args=float,float ret=double seeds=96
// PON_TEST: stub=0x00047C7D:f{0|0.5|0.3333333333333|1|0.99999999|-1|nan}
PON_FUNC(0x0015C834) f32 mgDripText::RandomFloat(f32 lo, f32 hi) {
    f32 r = (f32)m_random.FloatRange_00047C7D(0.0f, 1.0f);
    r = (hi - lo) * r + lo;
    return r;
}

// Appends one vertex to the buffer, drawing the buffer first when it holds 64.
static inline void AddVertex(f32 x, f32 y, f32 z, u32 colour, f32 u, f32 v) {
    if (g_dripVertexCount >= 0x40)
        mgDripText::FlushVertices();
    mgDripVertex* vertex = &g_dripVertices[g_dripVertexCount++];
    vertex->x = x;
    vertex->y = y;
    vertex->z = z;
    vertex->colour = colour;
    vertex->u = u;
    vertex->v = v;
}

// One character quad: the cell's screen rectangle (0..1), its glyph's texture
// rectangle, at depth 0.1, in the base colour with the cell's brightness as
// value.
// PON_FIXTURE draw: poke=0x4F000E14:0x4B000000 poke=0x4F000E18:{0x3B800000|0x3C000000|0x3A800000|0x7FC00000}
// PON_FIXTURE draw: poke=0x4F000E1C:{0x3C000000|0x3B800000|0x3D4CCCCD} poke=0x4F000E24:{0x42F00000|0|0x43B3FFFF|0x42200000}
// PON_FIXTURE draw: poke=0x4F000E28:{0x3F800000|0x3F000000|0} poke=0x4F000E2C:float
// PON_FIXTURE draw: poke=0x40200110:{0|0x41|0x42|0x64|0xFF} poke=0x4020010C:{0x3F800000|0x3F000000|0x40400000|0|0xBF800000|0x3E99999A}
// PON_FIXTURE draw: poke=0x4B000208:int poke=0x4B00020C:int poke=0x4B000210:int poke=0x4B000214:int poke=0x4B000320:int poke=0x4B000324:int
// PON_FIXTURE draw: poke=0x4B000000:int poke=0x4B000004:int poke=0x4B0007F8:int poke=0x4B0007FC:int
// PON_FIXTURE draw: poke=0x00312778:{0|1|60|61|62|63|64|0x40} out=0x0015CD7D:*0x00312778:0
// PON_FIXTURE draw: stub=0x0015C812:f{0.03125|0.0333333333333|0|nan|0.1} stub=0x0015C823:f{0.03125|0.0526315789|1|0.3333333333}
// PON_FIXTURE draw: execute=0x0010FDBD,0x00117251
// PON_TEST: conv=thiscall args={0|1|31|5|0xFFFFFFFF|0x10000},{0|5|63|31|0x80000000},ptr ret=void seeds=128 use=draw
PON_FUNC(0x0015C877) void mgDripText::DrawCell(s32 column, s32 row, mgDripCell* cell) {
    f32 cellHeight = (f32)CellHeight();
    f32 cellWidth = (f32)CellWidth();
    f32 x0 = (f32)column * cellWidth;
    f32 y0 = (f32)row * cellHeight;
    f32 y1 = y0 + cellHeight;
    f32 x1 = x0 + cellWidth;
    mgDripGlyph* glyph = &m_font->glyphs[cell->m_char];
    f32 u0 = (f32)glyph->x;
    f32 v0 = (f32)glyph->y;
    f32 v1 = (f32)glyph->height + v0;
    f32 u1 = (f32)glyph->width + u0;
    f32 invWidth = m_invTexWidth;
    f32 invHeight = m_invTexHeight;
    u0 *= invWidth;
    v0 *= invHeight;
    u1 *= invWidth;
    v1 *= invHeight;
    f32 z = 0.1f;
    mgDripHSV hsv = m_colour;
    hsv.v = cell->m_brightness;
    mgDripColour colour = mgDrip_FromHSV_0010FDBD(hsv);
    u32 argb = colour.PackARGB_00117251();
    AddVertex(x0, y0, z, argb, u0, v0);
    AddVertex(x1, y0, z, argb, u1, v0);
    AddVertex(x1, y1, z, argb, u1, v1);
    AddVertex(x0, y1, z, argb, u0, v1);
    g_dripQuadCount++;
}

// Draws the buffered vertices as quads (device slot 61, kind 5) and empties the buffer.
// PON_TEST: ret=void poke=0x003282D8:0x4D000000 poke=0x4D000000:0x002AD89C poke=0x00312778:{0|1|64|0xFFFFFFFF|0x44}
PON_FUNC(0x0015CD7D) void mgDripText::FlushVertices() {
    if (g_dripVertexCount > 0) {
        mgDripDevice* device = g_mgDripDevice_003282D8;
        device->DrawPrimitiveUP(5, g_dripVertices, g_dripVertexCount, 0);
        g_dripVertexCount = 0;
    }
}

// All drops inactive, a full step pending, every cell restarted. (The loops
// bound the first index by the rows and the second by the columns, the other
// way round from Render; the tweakables are equal.)
// PON_FIXTURE grid: poke=0x002E1244:{0x40000000|0x40200000|0x3F800000|0|0x7FC00000|0x40000000}
// PON_FIXTURE grid: poke=0x002E1248:{0x40000000|0x3F800000|0x40400000|0xBF800000|0x40000000}
// PON_TEST: conv=thiscall ret=void seeds=64 use=grid poke=0x4F000104:0x4C000000 poke=0x002E1228:float
PON_FUNC(0x0015CDB8) void mgDripText::Reset() {
    for (s32 i = 0; i < 30; i++) {
        mgDripDrop* drop = &m_drops[i];
        drop->m_active = 0;
    }
    m_time = g_dripStep;
    for (s32 i = 0; (f32)i < g_dripRows; i++)
        for (s32 j = 0; (f32)j < g_dripColumns; j++) {
            mgDripCell* cell = &g_dripCells[i][j];
            cell->Init(this);
        }
}

// A fresh cell: life 1..4 seconds, a random character, brightness 0.45..1 of
// 0.35, fading by 0.08 over its life (the life at least 0.01).
// PON_FIXTURE cell: stub=0x00047C7D:f{0|0.005|0.01|1|3.5|2.4999999999|-1|nan|0.0099999999}
// PON_FIXTURE cell: poke=0x002E124C:{0x3F800000|0|0x7FC00000} poke=0x002E1254:{0x3EB33333|0|0xBF800000|0x7FC00000}
// PON_FIXTURE cell: poke=0x002E1250:{0x40800000|0x40000000}
// PON_TEST: conv=thiscall args=ptr ret=void seeds=96 use=cell stub=0x0015C7B9:int
PON_FUNC(0x0015CE70) void mgDripCell::Init(mgDripText* owner) {
    mgDripRandom* random = &owner->m_random;
    f32 life = (f32)random->FloatRange_00047C7D(g_dripCellLifeMin, g_dripCellLifeMax);
    m_life = life;
    m_maxLife = life;
    m_char = owner->RandomChar();
    m_brightness = (f32)random->FloatRange_00047C7D(0.45f * g_dripCellBrightness, g_dripCellBrightness);
    f32 maxLife = m_maxLife;
    f32 t = 0.01f > maxLife ? 0.01f : maxLife;
    m_fade = 0.08f / t;
}

// PON_TEST: conv=thiscall ret=ptr poke=0x4F000E14:0x4B000000 poke=0x4B00083C:int
PON_FUNC(0x0015CF43) void* mgDripText::GetTexture() {
    mgDripFontInfo* info = &m_font->info;
    void* texture = info->texture;
    return texture;
}

// Per frame (1/29.97 s, nothing while paused): every cell ages (a new one when
// its life is over), dims, and with a small chance changes its character; then
// one round over the drops per whole step of time: the first inactive drop
// starts (and ends the round), the active ones before it move.
// PON_FIXTURE update: poke=0x4F000104:0x4C000000 poke=0x4C000025:{1|1|0} poke=0x4C00004D:{1|0|1|1}
// PON_FIXTURE update: poke=0x4C000075:{1|1|0} poke=0x4C00009D:{0|1}
// PON_FIXTURE update: poke=0x4F000E10:{0|0x3CF5C28F|0x3DCCCCCD|0xBF800000|0x7FC00000|0x3CDA740E|0x3E4CCCCD}
// PON_FIXTURE update: poke=0x002E1228:{0x3CDA740E|0x3CDA740E|0|0xBF800000|0x3D4CCCCD|0x7FC00000}
// PON_FIXTURE update: poke=0x002E1244:{0x40000000|0x40000000|0x3F800000|0|0x7FC00000}
// PON_FIXTURE update: poke=0x002E1248:{0x40000000|0x40000000|0x40400000|0x3F800000|0xBF800000}
// PON_FIXTURE update: poke=0x00312798:{0x3F800000|0x3D000000|0|0x7FC00000|0x40400000} poke=0x003127A0:float
// PON_FIXTURE update: poke=0x003127A4:{0x80000000|0|0x3F000000|0x3C000000|0xBF800000}
// PON_FIXTURE update: poke=0x003127AC:{0x3F800000|0x3D000000|0x3D08AB86|0x3D08AB87} poke=0x003127B4:float poke=0x003127B8:float
// PON_FIXTURE update: poke=0x00312C98:{0x3F800000|0x3E800000|0xBF800000} poke=0x00312CA0:float poke=0x00312CA4:float
// PON_FIXTURE update: poke=0x00312CAC:{0x40000000|0x3D000000} poke=0x00312CB4:float poke=0x00312CB8:float
// PON_FIXTURE update: poke=0x003127C0:{0x3F800000|0} poke=0x003127C8:float poke=0x003127CC:float
// PON_FIXTURE update: poke=0x00313198:{0x3F800000|0x3E000000|0} poke=0x003131A0:float poke=0x003131A4:float
// PON_FIXTURE update: poke=0x003131AC:{0x3F800000|0} poke=0x003131B4:float poke=0x003131B8:float
// PON_TEST: conv=thiscall ret=void seeds=128 use=update stub=0x0016FCEF:{0|0|1|0x100} stub=0x0015C7B9:int
// PON_TEST: stub=0x00047C7D:f{0|0.5|0.031|0.0309999995|0.03|1|nan} poke=0x002E1284:{0x3CFDF3B6|0x3F000000|0}
PON_FUNC(0x0015CF6B) void mgDripText::Update() {
    f32 dt = sgIsPaused_0016FCEF() ? 0.0f : 1.0f / 29.97f;
    m_time += dt;
    mgDripRandom* random = &m_random;
    for (s32 i = 0; (f32)i < g_dripRows; i++)
        for (s32 j = 0; (f32)j < g_dripColumns; j++) {
            mgDripCell* cell = &g_dripCells[i][j];
            cell->m_life -= dt;
            if (0.0f >= cell->m_life) {
                cell->Init(this);
            } else {
                cell->m_brightness -= dt * cell->m_fade;
                f32 b = cell->m_brightness;
                cell->m_brightness = 0.0f > b ? 0.0f : b;
                if ((x87)g_dripGlitchChance > random->FloatRange_00047C7D(0.0f, 1.0f))
                    cell->m_char = RandomChar();
            }
        }
    s32 steps = 0;
    while (m_time > g_dripStep && g_dripStep > 0.0f) {
        for (s32 i = 0; i < 30; i++) {
            if (!m_drops[i].m_active) {
                m_drops[i].Start();
                break;
            }
            m_drops[i].Update(dt);
        }
        steps++;
        m_time -= g_dripStep;
    }
}

// Texture, alpha blending, depth range 0, the screen shader; every cell's quad
// (column-major), the rest of the buffer; depth range 1; counters cleared.
// PON_FIXTURE render: poke=0x003282D8:0x4D000000 poke=0x4D000000:0x002AD89C poke=0x002E2308:0x5A2E2308
// PON_FIXTURE render: poke=0x002E1244:{0x40000000|0x40200000|0x3F800000|0|0x7FC00000|0x40400000}
// PON_FIXTURE render: poke=0x002E1248:{0x40000000|0x3F800000|0x40400000|0xBF800000|0x40000000}
// PON_TEST: conv=thiscall ret=void seeds=64 use=render stub=0x0015CF43:ptr
PON_FUNC(0x0015D1AE) void mgDripText::Render() {
    mgDripDevice* device = g_mgDripDevice_003282D8;
    device->SetTexture(0, GetTexture());
    device->SetBlendMode(1);
    device->SetDepthRange(0);
    device->SetVertexShader(g_sgShader_Screen_id, 0);
    for (s32 i = 0; (f32)i < g_dripColumns; i++)
        for (s32 j = 0; (f32)j < g_dripRows; j++) {
            mgDripCell* cell = &g_dripCells[i][j];
            DrawCell(i, j, cell);
        }
    FlushVertices();
    device->SetDepthRange(1);
    g_drip_00312774 = 0;
    g_dripQuadCount = 0;
}

// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0015D29C) mgDripVertex::mgDripVertex() {
    x = 0.0f;
    y = 0.0f;
    z = 0.0f;
    colour = 0xFFFFFFFF;
    u = 0.0f;
    v = 0.0f;
}
