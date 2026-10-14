// Goo.cpp - "goo" decals (allocation name "gooptrs"): up to 64 textured quads left
// at collision points (blood or other splats, hypothesis), placed along the hit
// surface's normal, lit once when made and drawn sorted by their texture frame
// (functions 0x000F9BBC-0x000FA109, between the HUD overlay file and
// Matrix\Shared\havok\SX2ActorBody.cpp).
//
// Bounds (observed): Overlays.cpp ends at 0x000F9BBB and its .rdata at
// 0x0029EA13; this file's .rdata is "gooptrs" (0x0029EA14) and two float
// constants (0x0029EA1C -2^-32, 0x0029EA20); SX2ActorBody.cpp's .rdata starts
// with the Havok header constants at 0x0029EA24 and its code with
// HavokTransformToMat4 0x000FA10A. BSS: the sort list 0x0030B9D8-0x0030BBD7
// (the Overlays statics end before it, SX2BaseSystem's start at 0x0030BBD8).
// No __FILE__ string: the file name and every function name are descriptive.
//
// Callers: Goo_Init / Goo_Shutdown are the platform hooks 0x002EF3AC / 0x002EF3B0
// (set at 0x000A7CDF); Goo_Draw is called with the game pointers by the frame
// code at 0x0015B4DD; Goo_AddFromCollision by 0x0002B739 (an actor method).
#include <pon/crt.h>

#include "Matrix/Shared/General/SX2Game.h"
#include "SoGlo/ParticleEngine/ParticleEngine.h"
#include "unknown/SXAlloc.h"
#include "unknown/Vec3.h"
#include "unknown/VectorMath.h"

extern "C" void qsort(void* base, u32 count, u32 size, int (*compare)(const void*, const void*));   // CRT 0x001FADC0

// ---- the decals ----------------------------------------------------------------------------
// The object a decal sticks to (SX3Collide firstHit[0]; hypothesis: a sector
// object). Only the fields read here.
struct GooObject {
    u8 m_00[0x51];
    u8 flags51;           // 0x51: 0x20 = takes no decals
    u8 m_52[0x72 - 0x52];
    s16 m_72;             // 0x72: decals on it are drawn only while -1 (hypothesis: not moving)
};
PON_OFFSET(GooObject, flags51, 0x51);
PON_OFFSET(GooObject, m_72, 0x72);

struct GooEntry {
    u32 flags;            // 0x00: bit 2 cleared while unused
    s32 clock;            // 0x04: game clock when made (GamePointers +4)
    u32 texture;          // 0x08
    s32 particle;         // 0x0C: particle definition (size and texture frames)
    s32 frame;            // 0x10: texture frame (random in the definition's range); sort key
    f32 size;             // 0x14: half the quad's width (the definition's +0x144)
    u32 m_18;
    Vec3 pos;             // 0x1C
    Vec3 normal;          // 0x28
    u8 color[4];          // 0x34: light at the point (RGBA), darkened by the actor's +0x3B8
    Vec4 corners[4];      // 0x38: (-s,-s) (s,-s) (-s,s) (s,s) around pos in the surface plane, w = 1
    GooObject* object;    // 0x78
    SX2Sector* sector;    // 0x7C: NULL = unused slot
    u8 m_80;              // 0x80: 1 unless the material's +0x38 has bit 3
    u8 m_81[3];
};
PON_SIZE(GooEntry, 0x84);
PON_OFFSET(GooEntry, corners, 0x38);

#define GOO_COUNT 64

// GamePointers +0x174 (0x14 bytes, "gooptrs").
struct GooPool {
    s32 next;             // 0x00: the slot the next decal takes (round robin)
    u32 m_04;
    s32 capacity;         // 0x08: 64 (not read here)
    GooEntry* entries;    // 0x0C: 64 entries ("gooptrs")
    u32 m_10;
};
PON_SIZE(GooPool, 0x14);

// The game pointers as this file sees them (GamePointers.h has no name for +0x174).
struct GooGamePointers {
    u8 m_000[4];
    s32 clock;            // 0x004
    u8 m_008[0x174 - 0x008];
    GooPool* goo;         // 0x174
};
PON_OFFSET(GooGamePointers, goo, 0x174);
extern GooGamePointers* g_gooGamePointers_002EEC54;
PON_REF(0x002EEC54, &g_gooGamePointers_002EEC54);

// The debug settings' +0x328: while set, the number of decals drawn is kept in
// 0x002EF6B0 (another file's .data).
struct GooDebugSettings {
    u8 m_000[0x328];
    s32 countDecals;      // 0x328
};
extern GooDebugSettings* g_gooDebugSettings_002EF594;
PON_REF(0x002EF594, &g_gooDebugSettings_002EF594);
extern s32 g_gooDrawnCount_002EF6B0;
PON_REF(0x002EF6B0, &g_gooDrawnCount_002EF6B0);
extern SX2Viewport* g_gooViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_gooViewport_002EEC5C);

// The actor that made the decal (SX2Actor; only the fields read here).
struct GooActor {
    u8 m_000[0x1A0];
    SX2Sector* sector;    // 0x1A0
    u8 m_1A4[0x3B8 - 0x1A4];
    f32 m_3B8;            // 0x3B8: the decal's colour is scaled by 1 - this (hypothesis: fade)
};
PON_OFFSET(GooActor, m_3B8, 0x3B8);

// The collision record a decal is made from (SX3Collide, fields past
// SX3Collide.h's names: +0xE0/+0xE8 are its firstHit[0]/[2]).
struct GooMaterial {
    u8 m_00[0x38];
    u32 decal;            // 0x38: decal texture (0 = use the record's), bit 3 also clears GooEntry::m_80
};
struct GooHit {
    u8 m_000[0x64];
    Vec3 pos;             // 0x64: first hit position
    u8 m_070[0xE0 - 0x70];
    GooObject* object;    // 0xE0
    u32 m_E4;
    GooMaterial* material;   // 0xE8
    u8 m_0EC[0xF4 - 0xEC];
    u32 texture;          // 0xF4: decal texture when the material has none
    u32 flags;            // 0xF8: bit 3 = no decal
    Vec3 normal;          // 0xFC
};
PON_OFFSET(GooHit, object, 0xE0);
PON_OFFSET(GooHit, normal, 0xFC);

// The visible decals, sorted by frame before drawing.
struct GooSortItem {
    s32 frame;            // 0x00
    GooEntry* entry;      // 0x04
};
PON_SIZE(GooSortItem, 8);
PON_DATA(0x0030B9D8) GooSortItem g_gooSort[GOO_COUNT];

// ---- other translation units -------------------------------------------------------------
// The particle generator's random numbers (ParticleEffect.cpp).
u32 Pfx_Rand_0012D4BA();
PON_REF(0x0012D4BA, &Pfx_Rand_0012D4BA);
// p . n + d, returned unrounded in ST0 (SXCamera.cpp's declaration).
x87 Plane_Distance_00023EAD(const Vec3* point, const Plane* plane);
PON_REF(0x00023EAD, &Plane_Distance_00023EAD);
// The light colour (RGBA) at a point of a sector, for a surface normal within
// `range`; the actor's own light may replace the sector's ambient (AI region,
// not reconstructed; descriptive).
void Light_ColorAt_000A6601(SX2Sector* sector, const Vec3* pos, const Vec3* normal, f32 range, u8* color,
                            GooActor* actor);
PON_REF(0x000A6601, &Light_ColorAt_000A6601);
// Draws the sorted decals (count, list; graphics code, descriptive).
void Goo_Render_00167BAF(s32 count, GooSortItem* list);
PON_REF(0x00167BAF, &Goo_Render_00167BAF);
// Platform slot 0x002EFB18: the frame timer (XBRender_GetFrameTime); Goo_Draw
// calls it before and after its work and drops the result (profiling left over).
extern x87 (*g_gooFrameTime_002EFB18)();
PON_REF(0x002EFB18, &g_gooFrameTime_002EFB18);

// MSVC's float-to-int conversion (__ftol2): the low 32 bits of the 64-bit truncation.
inline s32 Goo_Ftol(x87 value) {
    return (s32)(s64)value;
}

// The particle definition's decal size (+0x144; ParticleEngine.h has no name).
inline f32 Goo_PfxSize(const PfxDef* def) {
    return *(const f32*)((const u8*)def + 0x144);
}

// ---- set-up ------------------------------------------------------------------------------
// The pool and its 64 entries, zeroed (once).
// PON_TEST: args=ptr ret=void poke=0x40000274:{0|0|0x40500000} poke=0x002EFB00:0x7C100000
// PON_TEST: stub=0x7C100000:{0x40600000|0x40700000}
PON_FUNC(0x000F9BBC) void Goo_Init(GooGamePointers* gp) {
    if (gp->goo == NULL) {
        gp->goo = (GooPool*)g_pfnAlloc(sizeof(GooPool), "gooptrs");
        memset(gp->goo, 0, sizeof(GooPool));
        gp->goo->capacity = GOO_COUNT;
        gp->goo->entries = (GooEntry*)g_pfnAlloc(GOO_COUNT * sizeof(GooEntry), "gooptrs");
        memset(gp->goo->entries, 0, GOO_COUNT * sizeof(GooEntry));
    }
}

// Frees the entries and the pool (no check that the pool exists).
// PON_TEST: args=ptr ret=void poke=0x40000274:0x40500000 poke=0x4050000C:{0|0x40600000} poke=0x002EFB0C:0x7C110000
PON_FUNC(0x000F9C23) void Goo_Shutdown(GooGamePointers* gp) {
    g_pfnFree(gp->goo->entries);
    g_pfnFree(gp->goo);
    gp->goo = NULL;
}

// ---- making a decal ----------------------------------------------------------------------
// Size and a random texture frame from the particle definition; false (frame -1)
// when there is none.
// PON_TEST: args=ptr,ptr,int ret=bool seeds=128 stub=0x0012CEFC:{0|0x40700000|0x40700000}
// PON_TEST: stub=0x0012D4BA:{0|1|0x80000000|0xFFFFFFFF|0x7FFFFFFF|0xAAAAAAAA}
// PON_TEST: poke=0x40700144:{0x41200000|0x3F000000|0} poke=0x407001DC:{0x00000007|0x00000003|0x0000FFF0}
// PON_TEST: poke=0x407001E0:{0x00000002|0x00000003|0x00008000}
PON_FUNC(0x000F9C48) bool Goo_SetParticle(GooGamePointers* gp, GooEntry* e, s32 particle) {
    PfxDef* def = Pfx_FindParticle(particle);
    if (def == NULL) {
        e->frame = -1;
        return false;
    }
    e->size = Goo_PfxSize(def);
    s32 first = def->firstFrame;
    u32 r = Pfx_Rand_0012D4BA();
    e->frame = first - Goo_Ftol((x87)r * (s32)(def->lastFrame - first) * (x87)-2.3283064e-10f);
    return true;
}

// Takes the next slot (round robin, overwriting the oldest decal): position and
// normal (when given), then size and frame from the particle definition (a missing
// definition leaves the slot unused), moves the decal 0.1-2.0 units off the
// surface (random), builds its corners in the surface plane, and lights it.
// The offset is computed on the x87 stack: the x component uses it rounded to
// float (SSE), y and z the unrounded value (MSVC's code; copied).
// "add": the pool 0x40900000 (next slot 0, 5 or 63; entries 0x40A00000), the
// position and normal, the sizes of those slots, the actor's +0x3B8 and the light
// colour written by 0x000A6601.
// PON_FIXTURE add: poke=0x40000274:0x40900000 poke=0x40900000:{0|5|63|63} poke=0x4090000C:0x40A00000
// PON_FIXTURE add: poke=0x40300100:{0x42C80000|0xC1200000|0x3DCCCCCD} poke=0x40300104:{0x3F800000|0x449A5000}
// PON_FIXTURE add: poke=0x40300108:{0xC2480000|0x3E800000}
// PON_FIXTURE add: poke=0x40400100:{0x3F800000|0|0x3F3504F3} poke=0x40400104:{0|0x3F3504F3|0xBF800000}
// PON_FIXTURE add: poke=0x40400108:{0|0x3F3504F3|0x3E99999A}
// PON_FIXTURE add: poke=0x40A00014:{0x40000000|0|0x80000000|0x3E800000} poke=0x40A002A8:{0x40000000|0x3F400000}
// PON_FIXTURE add: poke=0x40A02090:{0x41200000|0x80000000}
// PON_FIXTURE add: poke=0x408004B8:{0|0x3E800000|0x3F800000|0x3F000000|0xBF800000|0x3F7FFFFF}
// PON_FIXTURE add: out=0x000A6601:4:{0x80FF4020|0xFFFFFFFF|0x00000000|0x12345678}
// PON_TEST: args=ptr,int,ptr,{0|0x40300100|0x40300100},{0|0x40400100|0x40400100},int,ptr,int,ptr ret=ptr
// PON_TEST: seeds=256 use=add stub=0x000F9C48:{0|1|1|1}
// PON_TEST: stub=0x0012D4BA:{0|1|0x80000000|0xFFFFFFFF|0x7FFFFFFF|0xAAAAAAAA|0x12345678}
// PON_TEST: deref=0x00111763:0:12
PON_FUNC(0x000F9CB7) GooEntry* Goo_Add(GooGamePointers* gp, u32 texture, SX2Sector* sector, const Vec3* pos,
                                       const Vec3* normal, s32 unused, GooObject* object, s32 particle,
                                       GooActor* actor) {
    GooPool* pool = gp->goo;
    GooEntry* e = &pool->entries[pool->next];
    e->texture = texture;
    e->sector = sector;
    if (pos != NULL) {
        e->pos.x = pos->x;
        e->pos.y = pos->y;
        e->pos.z = pos->z;
    }
    if (normal != NULL) {
        e->normal.x = normal->x;
        e->normal.y = normal->y;
        e->normal.z = normal->z;
    }
    e->object = object;
    e->clock = gp->clock;
    if (!Goo_SetParticle(gp, e, particle)) {
        e->sector = NULL;
        return e;
    }
    f32 size = e->size;
    Mat4 m;
    Mat4_FromDirectionTransposed(&e->normal, &m);
    x87 offset = (x87)Pfx_Rand_0012D4BA() * (x87)0x1.e66666p-32f + (x87)0.1f;
    f32 offsetF = (f32)offset;
    e->pos.x = e->normal.x * offsetF + e->pos.x;
    e->pos.y = (f32)(offset * e->normal.y + e->pos.y);
    e->pos.z = (f32)(offset * e->normal.z + e->pos.z);
    f32 neg = 0.0f - size;
    Vec3 corner;
    corner.x = neg;
    corner.y = neg;
    corner.z = 0.0f;
    Mat4_InvRotateVector(&corner, (Vec3*)&e->corners[0], &m);
    corner.x = size;
    corner.y = neg;
    corner.z = 0.0f;
    Mat4_InvRotateVector(&corner, (Vec3*)&e->corners[1], &m);
    corner.x = neg;
    corner.y = size;
    corner.z = 0.0f;
    Mat4_InvRotateVector(&corner, (Vec3*)&e->corners[2], &m);
    corner.x = size;
    corner.y = size;
    corner.z = 0.0f;
    Mat4_InvRotateVector(&corner, (Vec3*)&e->corners[3], &m);
    Vec3_Add((Vec3*)&e->corners[0], &e->pos);
    Vec3_Add((Vec3*)&e->corners[1], &e->pos);
    Vec3_Add((Vec3*)&e->corners[2], &e->pos);
    Vec3_Add((Vec3*)&e->corners[3], &e->pos);
    e->corners[0].w = 1.0f;
    e->corners[1].w = 1.0f;
    e->corners[2].w = 1.0f;
    e->corners[3].w = 1.0f;
    Light_ColorAt_000A6601(sector, pos, &e->normal, 100.0f, e->color, actor);
    e->color[0] = (u8)Goo_Ftol(((x87)1 - actor->m_3B8) * (s32)e->color[0]);
    e->color[1] = (u8)Goo_Ftol(((x87)1 - actor->m_3B8) * (s32)e->color[1]);
    e->color[2] = (u8)Goo_Ftol(((x87)1 - actor->m_3B8) * (s32)e->color[2]);
    e->color[3] = 0xFF;
    pool->next++;
    if (pool->next == GOO_COUNT)
        pool->next = 0;
    return e;
}

// ---- drawing -----------------------------------------------------------------------------
// qsort order of the sort list: by frame.
// PON_TEST: args=ptr,ptr ret=int poke=0x40000100:{0|1|-1|0x7FFFFFFF|0x80000000} poke=0x40100100:{0|1|-1|0x7FFFFFFF|0x80000000}
PON_FUNC(0x000F9F39) int Goo_CompareFrames(const void* a, const void* b) {
    s32 fa = ((const GooSortItem*)a)->frame;
    s32 fb = ((const GooSortItem*)b)->frame;
    if (fa < fb)
        return -1;
    return fa > fb;
}

// Collects the decals to draw: in a visible, unhidden sector, within 3000 of the
// near plane (NaN counts as near) and in the view, with a particle definition,
// and stuck to no object or to one whose +0x72 is -1 (with m_80 set). Sorts them
// by frame and hands them to the renderer; unused slots get flag bit 2 cleared.
// "draw": the pool 0x40900000 (entries 0x40A00000: every slot's sector, object and
// m_80 set by "entries"), sectors 0x40B00000-0x40B00300 with flags visible /
// hidden / not visible, objects 0x40C00000 (+0x72 -1) and 0x40C00100 (3).
// (3000.0001 is above 3000 only before rounding to float.)
// PON_FIXTURE draw: poke=0x40000274:{0|0x40900000|0x40900000|0x40900000} poke=0x4090000C:0x40A00000
// PON_FIXTURE draw: poke=0x40B00000:{1|5|0|0x101} poke=0x40B00100:1 poke=0x40B00200:5 poke=0x40B00300:0
// PON_FIXTURE draw: poke=0x40C00070:0xFFFF0000 poke=0x40C00170:0x00030000
// PON_FIXTURE draw: poke=0x002EFB18:0x00177DD3 poke=0x002EEC5C:0x40E00000
// PON_FIXTURE draw: poke=0x002EF594:0x40D00000 poke=0x40D00328:{0|1}
// PON_FIXTURE draw: stub=0x00023EAD:f{0|2999|3000|3001|nan|-5000|100|3000.0001|2999.9999}
// PON_FIXTURE draw: stub=0x00045180:{0|1|1} stub=0x0012CEFC:{0|0x40700000|0x40700000}
// "entries": slots 0-15 vary everything, slots 16-63 are mostly visible.
// PON_FIXTURE entries: poke=0x40A0007C:{0|0x40B00000|0x40B00100|0x40B00200|0x40B00300} poke=0x40A00078:{0|0|0x40C00000|0x40C00100} poke=0x40A00080:{0|1} poke=0x40A00100:{0|0x40B00000|0x40B00100|0x40B00200|0x40B00300} poke=0x40A000FC:{0|0|0x40C00000|0x40C00100} poke=0x40A00104:{0|1}
// PON_FIXTURE entries: poke=0x40A00184:{0|0x40B00000|0x40B00100|0x40B00200|0x40B00300} poke=0x40A00180:{0|0|0x40C00000|0x40C00100} poke=0x40A00188:{0|1} poke=0x40A00208:{0|0x40B00000|0x40B00100|0x40B00200|0x40B00300} poke=0x40A00204:{0|0|0x40C00000|0x40C00100} poke=0x40A0020C:{0|1}
// PON_FIXTURE entries: poke=0x40A0028C:{0|0x40B00000|0x40B00100|0x40B00200|0x40B00300} poke=0x40A00288:{0|0|0x40C00000|0x40C00100} poke=0x40A00290:{0|1} poke=0x40A00310:{0|0x40B00000|0x40B00100|0x40B00200|0x40B00300} poke=0x40A0030C:{0|0|0x40C00000|0x40C00100} poke=0x40A00314:{0|1}
// PON_FIXTURE entries: poke=0x40A00394:{0|0x40B00000|0x40B00100|0x40B00200|0x40B00300} poke=0x40A00390:{0|0|0x40C00000|0x40C00100} poke=0x40A00398:{0|1} poke=0x40A00418:{0|0x40B00000|0x40B00100|0x40B00200|0x40B00300} poke=0x40A00414:{0|0|0x40C00000|0x40C00100} poke=0x40A0041C:{0|1}
// PON_FIXTURE entries: poke=0x40A0049C:{0|0x40B00000|0x40B00100|0x40B00200|0x40B00300} poke=0x40A00498:{0|0|0x40C00000|0x40C00100} poke=0x40A004A0:{0|1} poke=0x40A00520:{0|0x40B00000|0x40B00100|0x40B00200|0x40B00300} poke=0x40A0051C:{0|0|0x40C00000|0x40C00100} poke=0x40A00524:{0|1}
// PON_FIXTURE entries: poke=0x40A005A4:{0|0x40B00000|0x40B00100|0x40B00200|0x40B00300} poke=0x40A005A0:{0|0|0x40C00000|0x40C00100} poke=0x40A005A8:{0|1} poke=0x40A00628:{0|0x40B00000|0x40B00100|0x40B00200|0x40B00300} poke=0x40A00624:{0|0|0x40C00000|0x40C00100} poke=0x40A0062C:{0|1}
// PON_FIXTURE entries: poke=0x40A006AC:{0|0x40B00000|0x40B00100|0x40B00200|0x40B00300} poke=0x40A006A8:{0|0|0x40C00000|0x40C00100} poke=0x40A006B0:{0|1} poke=0x40A00730:{0|0x40B00000|0x40B00100|0x40B00200|0x40B00300} poke=0x40A0072C:{0|0|0x40C00000|0x40C00100} poke=0x40A00734:{0|1}
// PON_FIXTURE entries: poke=0x40A007B4:{0|0x40B00000|0x40B00100|0x40B00200|0x40B00300} poke=0x40A007B0:{0|0|0x40C00000|0x40C00100} poke=0x40A007B8:{0|1} poke=0x40A00838:{0|0x40B00000|0x40B00100|0x40B00200|0x40B00300} poke=0x40A00834:{0|0|0x40C00000|0x40C00100} poke=0x40A0083C:{0|1}
// PON_FIXTURE entries: poke=0x40A008BC:{0|0x40B00100|0x40B00100} poke=0x40A008B8:{0|0x40C00000} poke=0x40A008C0:1 poke=0x40A00940:{0|0x40B00100|0x40B00100} poke=0x40A0093C:{0|0x40C00000} poke=0x40A00944:1
// PON_FIXTURE entries: poke=0x40A009C4:{0|0x40B00100|0x40B00100} poke=0x40A009C0:{0|0x40C00000} poke=0x40A009C8:1 poke=0x40A00A48:{0|0x40B00100|0x40B00100} poke=0x40A00A44:{0|0x40C00000} poke=0x40A00A4C:1
// PON_FIXTURE entries: poke=0x40A00ACC:{0|0x40B00100|0x40B00100} poke=0x40A00AC8:{0|0x40C00000} poke=0x40A00AD0:1 poke=0x40A00B50:{0|0x40B00100|0x40B00100} poke=0x40A00B4C:{0|0x40C00000} poke=0x40A00B54:1
// PON_FIXTURE entries: poke=0x40A00BD4:{0|0x40B00100|0x40B00100} poke=0x40A00BD0:{0|0x40C00000} poke=0x40A00BD8:1 poke=0x40A00C58:{0|0x40B00100|0x40B00100} poke=0x40A00C54:{0|0x40C00000} poke=0x40A00C5C:1
// PON_FIXTURE entries: poke=0x40A00CDC:{0|0x40B00100|0x40B00100} poke=0x40A00CD8:{0|0x40C00000} poke=0x40A00CE0:1 poke=0x40A00D60:{0|0x40B00100|0x40B00100} poke=0x40A00D5C:{0|0x40C00000} poke=0x40A00D64:1
// PON_FIXTURE entries: poke=0x40A00DE4:{0|0x40B00100|0x40B00100} poke=0x40A00DE0:{0|0x40C00000} poke=0x40A00DE8:1 poke=0x40A00E68:{0|0x40B00100|0x40B00100} poke=0x40A00E64:{0|0x40C00000} poke=0x40A00E6C:1
// PON_FIXTURE entries: poke=0x40A00EEC:{0|0x40B00100|0x40B00100} poke=0x40A00EE8:{0|0x40C00000} poke=0x40A00EF0:1 poke=0x40A00F70:{0|0x40B00100|0x40B00100} poke=0x40A00F6C:{0|0x40C00000} poke=0x40A00F74:1
// PON_FIXTURE entries: poke=0x40A00FF4:{0|0x40B00100|0x40B00100} poke=0x40A00FF0:{0|0x40C00000} poke=0x40A00FF8:1 poke=0x40A01078:{0|0x40B00100|0x40B00100} poke=0x40A01074:{0|0x40C00000} poke=0x40A0107C:1
// PON_FIXTURE entries: poke=0x40A010FC:{0|0x40B00100|0x40B00100} poke=0x40A010F8:{0|0x40C00000} poke=0x40A01100:1 poke=0x40A01180:{0|0x40B00100|0x40B00100} poke=0x40A0117C:{0|0x40C00000} poke=0x40A01184:1
// PON_FIXTURE entries: poke=0x40A01204:{0|0x40B00100|0x40B00100} poke=0x40A01200:{0|0x40C00000} poke=0x40A01208:1 poke=0x40A01288:{0|0x40B00100|0x40B00100} poke=0x40A01284:{0|0x40C00000} poke=0x40A0128C:1
// PON_FIXTURE entries: poke=0x40A0130C:{0|0x40B00100|0x40B00100} poke=0x40A01308:{0|0x40C00000} poke=0x40A01310:1 poke=0x40A01390:{0|0x40B00100|0x40B00100} poke=0x40A0138C:{0|0x40C00000} poke=0x40A01394:1
// PON_FIXTURE entries: poke=0x40A01414:{0|0x40B00100|0x40B00100} poke=0x40A01410:{0|0x40C00000} poke=0x40A01418:1 poke=0x40A01498:{0|0x40B00100|0x40B00100} poke=0x40A01494:{0|0x40C00000} poke=0x40A0149C:1
// PON_FIXTURE entries: poke=0x40A0151C:{0|0x40B00100|0x40B00100} poke=0x40A01518:{0|0x40C00000} poke=0x40A01520:1 poke=0x40A015A0:{0|0x40B00100|0x40B00100} poke=0x40A0159C:{0|0x40C00000} poke=0x40A015A4:1
// PON_FIXTURE entries: poke=0x40A01624:{0|0x40B00100|0x40B00100} poke=0x40A01620:{0|0x40C00000} poke=0x40A01628:1 poke=0x40A016A8:{0|0x40B00100|0x40B00100} poke=0x40A016A4:{0|0x40C00000} poke=0x40A016AC:1
// PON_FIXTURE entries: poke=0x40A0172C:{0|0x40B00100|0x40B00100} poke=0x40A01728:{0|0x40C00000} poke=0x40A01730:1 poke=0x40A017B0:{0|0x40B00100|0x40B00100} poke=0x40A017AC:{0|0x40C00000} poke=0x40A017B4:1
// PON_FIXTURE entries: poke=0x40A01834:{0|0x40B00100|0x40B00100} poke=0x40A01830:{0|0x40C00000} poke=0x40A01838:1 poke=0x40A018B8:{0|0x40B00100|0x40B00100} poke=0x40A018B4:{0|0x40C00000} poke=0x40A018BC:1
// PON_FIXTURE entries: poke=0x40A0193C:{0|0x40B00100|0x40B00100} poke=0x40A01938:{0|0x40C00000} poke=0x40A01940:1 poke=0x40A019C0:{0|0x40B00100|0x40B00100} poke=0x40A019BC:{0|0x40C00000} poke=0x40A019C4:1
// PON_FIXTURE entries: poke=0x40A01A44:{0|0x40B00100|0x40B00100} poke=0x40A01A40:{0|0x40C00000} poke=0x40A01A48:1 poke=0x40A01AC8:{0|0x40B00100|0x40B00100} poke=0x40A01AC4:{0|0x40C00000} poke=0x40A01ACC:1
// PON_FIXTURE entries: poke=0x40A01B4C:{0|0x40B00100|0x40B00100} poke=0x40A01B48:{0|0x40C00000} poke=0x40A01B50:1 poke=0x40A01BD0:{0|0x40B00100|0x40B00100} poke=0x40A01BCC:{0|0x40C00000} poke=0x40A01BD4:1
// PON_FIXTURE entries: poke=0x40A01C54:{0|0x40B00100|0x40B00100} poke=0x40A01C50:{0|0x40C00000} poke=0x40A01C58:1 poke=0x40A01CD8:{0|0x40B00100|0x40B00100} poke=0x40A01CD4:{0|0x40C00000} poke=0x40A01CDC:1
// PON_FIXTURE entries: poke=0x40A01D5C:{0|0x40B00100|0x40B00100} poke=0x40A01D58:{0|0x40C00000} poke=0x40A01D60:1 poke=0x40A01DE0:{0|0x40B00100|0x40B00100} poke=0x40A01DDC:{0|0x40C00000} poke=0x40A01DE4:1
// PON_FIXTURE entries: poke=0x40A01E64:{0|0x40B00100|0x40B00100} poke=0x40A01E60:{0|0x40C00000} poke=0x40A01E68:1 poke=0x40A01EE8:{0|0x40B00100|0x40B00100} poke=0x40A01EE4:{0|0x40C00000} poke=0x40A01EEC:1
// PON_FIXTURE entries: poke=0x40A01F6C:{0|0x40B00100|0x40B00100} poke=0x40A01F68:{0|0x40C00000} poke=0x40A01F70:1 poke=0x40A01FF0:{0|0x40B00100|0x40B00100} poke=0x40A01FEC:{0|0x40C00000} poke=0x40A01FF4:1
// PON_FIXTURE entries: poke=0x40A02074:{0|0x40B00100|0x40B00100} poke=0x40A02070:{0|0x40C00000} poke=0x40A02078:1 poke=0x40A020F8:{0|0x40B00100|0x40B00100} poke=0x40A020F4:{0|0x40C00000} poke=0x40A020FC:1
// PON_TEST: args=ptr ret=void seeds=128 use=draw use=entries
PON_FUNC(0x000F9F57) void Goo_Draw(GooGamePointers* gp) {
    GooPool* pool = gp->goo;
    if (pool == NULL)
        return;
    s32 count = 0;
    GooEntry* e = pool->entries;
    g_gooFrameTime_002EFB18();
    for (s32 n = GOO_COUNT; n != 0; n--, e++) {
        SX2Sector* sector = e->sector;
        if (sector == NULL) {
            e->flags &= ~4u;
            continue;
        }
        BOOL visible = TRUE;
        if ((sector->m_flags & 4) || !(sector->m_flags & 1) ||
            Plane_Distance_00023EAD(&e->pos, &g_gooViewport_002EEC5C->worldPlanes[4]) > (x87)3000.0f ||
            !Vis_SphereVisible(sector, &e->pos, 25.0f, g_gooViewport_002EEC5C))
            visible = FALSE;
        if (Pfx_FindParticle(e->particle) != NULL && visible &&
            (e->object == NULL || (e->object->m_72 == -1 && e->m_80))) {
            g_gooSort[count].frame = e->frame;
            g_gooSort[count].entry = e;
            count++;
        }
    }
    qsort(g_gooSort, count, sizeof(GooSortItem), Goo_CompareFrames);
    Goo_Render_00167BAF(count, g_gooSort);
    g_gooFrameTime_002EFB18();
    if (g_gooDebugSettings_002EF594->countDecals)
        g_gooDrawnCount_002EF6B0 = count;
}

// A decal where a collision record hit (texture from the hit material, else the
// record's), unless the hit object takes none or the record says so. The new
// entry gets the particle id and m_80 (cleared by the material's bit 3).
// PON_TEST: args=ptr,ptr,int ret=bool seeds=128 stub=0x000F9CB7:0x40500100
// PON_TEST: poke=0x401001E0:{0|0x40200000|0x40200000} poke=0x40200050:{0|0x2000|0xDF00}
// PON_TEST: poke=0x401001E8:{0|0x40300000|0x40300000} poke=0x40300038:{0|5|8|0xC}
// PON_TEST: poke=0x401001F8:{0|8|0|0xF7}
PON_FUNC(0x000FA07F) bool Goo_AddFromCollision(GooActor* actor, GooHit* hit, s32 particle) {
    GooObject* object = hit->object;
    GooMaterial* material = hit->material;
    u32 texture;
    if (material == NULL || (texture = material->decal) == 0)
        texture = hit->texture;
    if ((object != NULL && (object->flags51 & 0x20)) || (hit->flags & 8))
        return false;
    GooEntry* e = Goo_Add(g_gooGamePointers_002EEC54, texture, actor->sector, &hit->pos, &hit->normal, 0, object,
                          particle, actor);
    e->particle = particle;
    if (material == NULL || !(material->decal & 8))
        e->m_80 = 1;
    else
        e->m_80 = 0;
    return true;
}
