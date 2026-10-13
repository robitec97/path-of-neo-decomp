// ParticleEffect_part3.cpp - part 3 of ParticleEffect.cpp (0x001326BC-0x00135783),
// kept apart while three agents work on the TU; merged into ParticleEffect.cpp.
//
// The emitter creator, child emission, the particle collisions against the
// emitter's planes and the level, the two per-particle updates and the
// effect update (ParticleEffect's vftable slot 0).
#include "ParticleEffect.h"

#include "unknown/SXAlloc.h"
#include "unknown/RimTrace.h"
#include "unknown/VectorMath.h"
#include "unknown/GamePointers.h"
#include <pon/crt.h>

// ---- externals -------------------------------------------------------------------------
PON_REF(0x0012D4BA, &Pfx_Rand);
PON_REF(0x0030F894, &g_particleEffect_0030F894);
PON_REF(0x0012FDB2, &PfxEmitter::SetPlanes);
// The blend type of a texture (ParticleEngine.cpp).
s32 Pfx_GetTextureType(s32 kind, u32 id);
PON_REF(0x0012D2B7, &Pfx_GetTextureType);
// Clamps the four components to 0..max (SX2Game.cpp), copies a Vec4 (thiscall).
void __thiscall Pfx3_ColourClamp_0003F9F6(f32* colour, f32 max);
PON_REF(0x0003F9F6, &Pfx3_ColourClamp_0003F9F6);
void __thiscall Pfx3_Vec4Copy_00038C0C(f32* dst, const f32* src);
PON_REF(0x00038C0C, &Pfx3_Vec4Copy_00038C0C);
PON_REF(0x00110192, &Mat4::SetIdentity);
PON_REF(0x00111909, &Mat4_RotationZ);
PON_REF(0x00132327, &Pfx_PlaySound);
// The navigation mesh (FightTriangle.h's NavMesh at 0x00300830): the polygon
// of a team's area containing a position, its triangle there and the
// triangle's plane normal.
struct PfxVec3 {
    f32 x, y, z;
};
struct PfxNavTri {
    u8 m_00[0x14];
    u16 vertex;                   // 0x14
    u8 m_16[0x20 - 0x16];
    f32* vertices;                // 0x20: 3 floats each
    void Normal_000A02EC(f32* out);
};
struct PfxNavPoly {
    u8 m_00[4];
    PfxNavTri* tris;              // 0x04: 0x24 bytes each
    s32 FindTri_000A0A75(PfxVec3 pos, s32 a2);
};
struct PfxNavMesh {
    s32 m_00;                     // 0x00: 0 = no mesh
    PfxNavPoly* FindPoly_000A29C1(s32 team, PfxVec3 pos, s32 a3, s32 a4);
};
extern PfxNavMesh g_pfxNavMesh_00300830;
extern s32 g_pfxNavTri_00303AFC;   // a fixed triangle index (< 1: search)
PON_REF(0x00300830, &g_pfxNavMesh_00300830);
PON_REF(0x00303AFC, &g_pfxNavTri_00303AFC);
PON_REF(0x000A29C1, &PfxNavMesh::FindPoly_000A29C1);
PON_REF(0x000A0A75, &PfxNavPoly::FindTri_000A0A75);
PON_REF(0x000A02EC, &PfxNavTri::Normal_000A02EC);
// Creates a light (gameRimExeGlobal.cpp's Fn_000A5B28): position, range,
// colour 0..255, -1, flags 0x48000.
s32 Pfx3_AddLight_000A5B28(GamePointers* gp, s32 sector, const f32* pos, s32 a4, f32 range, f32 a6, s32 r, s32 g,
                           s32 b, s32 a10, s32 flags);
PON_REF(0x000A5B28, &Pfx3_AddLight_000A5B28);
// Two values of an angle (1024 per turn), cdecl (ParticleEffect.cpp's declaration).
void Pfx_SinCos_00067607(s32 angle, f32* a, f32* b);
PON_REF(0x00067607, &Pfx_SinCos_00067607);
// SX3Collide.cpp: the default collider and the sweep (13 words are pushed;
// the sweep reads 9: start, end, radius, 0, 0, iterations 0, collider NULL
// (the default one), 0xF000, 0x1000).
struct PfxCollider {
    u8 m_00[0x64];
    f32 hitPos[3];                // 0x64: SX3Collide::firstHitPos
    f32 hitNormal[3];             // 0x70: SX3Collide::firstHitNormal
    u8 m_7C[0xBC - 0x7C];
    u32 flags;                    // 0xBC: 1 = hit
};
PfxCollider* Pfx3_ColliderDefault_00046D8A();
void* Pfx3_Sweep_00047263(PfxVec3* start, PfxVec3* end, f32 radius, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8, s32 a9,
                         s32 a10, s32 a11, s32 a12, s32 a13);
PON_REF(0x00046D8A, &Pfx3_ColliderDefault_00046D8A);
PON_REF(0x00047263, &Pfx3_Sweep_00047263);
// The team / sector of the player's area: GamePointers +0x144 (the player's
// actor) +0x1A0 +4.
struct PfxTeam {
    u8 m_00[4];
    s32 id;                       // 0x04
};
struct PfxPlayerActor {
    u8 m_000[0x1A0];
    PfxTeam* team;                // 0x1A0
};

// A seed pair for each of 80 effects (the TU's .data at 0x002D7D50).
extern u32 g_pfxSeedTable_002D7D50[0x50];
PON_REF(0x002D7D50, &g_pfxSeedTable_002D7D50);

// MSVC's float-to-int conversion (__ftol2): the low 32 bits of the 64-bit truncation.
static inline s32 Pfx3_Ftol(x87 value) {
    return (s32)(s64)value;
}

// ---- test fixtures ---------------------------------------------------------------------
// "def": the definition 0x40000100 (first argument of CreateEmitter): flag words,
// limits, frames, and key data at +0x270: a range, then 27 key lists of one
// key whose words are all 1 (so lists after a longer one still read count 1),
// some with 2 or 3 keys; or no key data (+0x268).
// PON_FIXTURE def: poke=0x40000104:{0|0x00300000|0x00300008|0x00800000|0x00F00008}
// PON_FIXTURE def: poke=0x40000108:{0|0x08000000|0x10000000|0x00000004|0x0C000000}
// PON_FIXTURE def: poke=0x4000010C:{0|0x00020000|0x02000000|8|0x00800002}
// PON_FIXTURE def: poke=0x40000110:{0|0|0x00080000|0x00480800|0x00040200|0x00200000|0x000A0000}
// PON_FIXTURE def: poke=0x400001C8:{0x8000|5} poke=0x40000264:{0x00030001|0x000D0000|0xFFF90001|0x0007FFFF|0x0000000A}
// PON_FIXTURE def: poke=0x40000184:{0|1} poke=0x40000188:{0|0x10000|0|1}
// PON_FIXTURE def: poke=0x400002A0:{0|0x3F800000|0|0x7FC00000} poke=0x400002A4:{0|0|0x40000000} poke=0x400002A8:{0|0xC0000000}
// PON_FIXTURE def: poke=0x400002E0:{0x00010002|0x00020001|0x00000000} poke=0x40000368:{0|0|1}
// PON_FIXTURE def: poke=0x40000388:1 poke=0x4000038C:1 poke=0x40000390:1 poke=0x40000394:1 poke=0x40000398:1 poke=0x4000039C:1
// PON_FIXTURE def: poke=0x400003A0:1 poke=0x400003A4:1 poke=0x400003A8:1 poke=0x400003AC:1 poke=0x400003B0:1 poke=0x400003B4:1
// PON_FIXTURE def: poke=0x400003B8:1 poke=0x400003BC:1 poke=0x400003C0:1 poke=0x400003C4:1 poke=0x400003C8:1 poke=0x400003CC:1
// PON_FIXTURE def: poke=0x400003D0:1 poke=0x400003D4:1 poke=0x400003D8:1 poke=0x400003DC:1 poke=0x400003E0:1 poke=0x400003E4:1
// PON_FIXTURE def: poke=0x400003E8:1 poke=0x400003EC:1 poke=0x400003F0:1 poke=0x400003F4:1 poke=0x400003F8:1 poke=0x400003FC:1
// PON_FIXTURE def: poke=0x40000400:1 poke=0x40000404:1 poke=0x40000408:1 poke=0x4000040C:1 poke=0x40000410:1 poke=0x40000414:1
// PON_FIXTURE def: poke=0x40000418:1 poke=0x4000041C:1 poke=0x40000420:1 poke=0x40000424:1 poke=0x40000428:1 poke=0x4000042C:1
// PON_FIXTURE def: poke=0x40000430:1 poke=0x40000434:1 poke=0x40000438:1 poke=0x4000043C:1 poke=0x40000440:1 poke=0x40000444:1
// PON_FIXTURE def: poke=0x40000448:1 poke=0x4000044C:1 poke=0x40000450:1 poke=0x40000454:1 poke=0x40000458:1 poke=0x4000045C:1
// PON_FIXTURE def: poke=0x40000460:1 poke=0x40000464:1 poke=0x40000468:1 poke=0x4000046C:1 poke=0x40000470:1 poke=0x40000474:1
// PON_FIXTURE def: poke=0x40000478:1 poke=0x4000047C:1 poke=0x40000480:1 poke=0x40000484:1 poke=0x40000488:1 poke=0x4000048C:1
// PON_FIXTURE def: poke=0x40000490:1 poke=0x40000494:1 poke=0x40000498:1 poke=0x4000049C:1 poke=0x400004A0:1 poke=0x400004A4:1
// PON_FIXTURE def: poke=0x400004A8:1 poke=0x400004AC:1 poke=0x400004B0:1 poke=0x400004B4:1 poke=0x400004B8:1 poke=0x400004BC:1
// PON_FIXTURE def: poke=0x400004C0:1 poke=0x400004C4:1 poke=0x400004C8:1 poke=0x400004CC:1 poke=0x400004D0:1 poke=0x400004D4:1
// PON_FIXTURE def: poke=0x400004D8:1 poke=0x400004DC:1 poke=0x400004E0:1 poke=0x400004E4:1 poke=0x400004E8:1 poke=0x400004EC:1
// PON_FIXTURE def: poke=0x400004F0:1 poke=0x400004F4:1 poke=0x400004F8:1 poke=0x400004FC:1
// PON_FIXTURE def: poke=0x40000388:{1|2|1} poke=0x400003B8:{1|1|2} poke=0x40000400:{1|2|1} poke=0x40000448:{1|1|3}
// PON_FIXTURE def: poke=0x40000490:{1|2|1} poke=0x400004C0:{1|1|2} poke=0x400003DC:{1|1|2} poke=0x40000424:{1|2|1}
// PON_FIXTURE def: poke=0x4000046C:{1|1|2} poke=0x400004A8:{1|2|1}
// "nav": the navigation mesh (0x00300830, empty or not), its polygon 0x40800000
// with triangles 0x40810000 (vertex indices, vertices 0x40820000), the fixed
// triangle index 0x00303AFC, the sector argument 0x40900000 and the player's team.
// PON_FIXTURE nav: poke=0x00300830:{0|1|1} stub=0x000A29C1:{0|0x40800000|0x40800000} stub=0x000A0A75:{0|1|3}
// PON_FIXTURE nav: poke=0x00303AFC:{0|0|2} poke=0x40800004:0x40810000 poke=0x40810038:{0|1} poke=0x40810044:0x40820000
// PON_FIXTURE nav: poke=0x4081005C:2 poke=0x40810068:0x40820000 poke=0x40810080:0 poke=0x4081008C:0x40820000
// PON_FIXTURE nav: poke=0x40900004:int poke=0x002EEC54:0x40980000 poke=0x40980144:0x40990000
// PON_FIXTURE nav: poke=0x40990000:0 poke=0x409901A0:0x409A0000 poke=0x409A0004:int
// PON_FIXTURE nav: out=0x000A02EC:0 deref=0x0012FDB2:0:4 deref=0x0012FDB2:1:12

// "spawn": the emitter 0x4F000100 (definition 0x40100000: child rate 1, 2.5,
// 0.5, -1 or NaN, children 0-3, child definition or none) and the particle
// 0x40000100 (children left, timer); the creator returns an emitter or NULL.
// PON_FIXTURE spawn: poke=0x4F000214:0x40100000 poke=0x4010011C:{3|1|0}
// PON_FIXTURE spawn: poke=0x40100118:{0x3F800000|0x40200000|0x3F000000|0xBF800000|0x7FC00000}
// PON_FIXTURE spawn: poke=0x40100128:{0|0x40110000|0x40110000} poke=0x4F00023C:{0x00000000|0x00020000|0x00030000}
// PON_FIXTURE spawn: poke=0x4F000224:{0|0x40000000|0x60000000} poke=0x4F000230:{0|0x01000000} poke=0x4F000264:int
// PON_FIXTURE spawn: poke=0x4000016C:{0x00020000|0x00010000|0x00000000|0xFFFF0000}
// PON_FIXTURE spawn: poke=0x40000188:{0|0x3F000000|0x3F7FFFFF} poke=0x0030F894:0x40700000
// PON_FIXTURE spawn: stub=0x001326BC:{0|0x40600000|0x40600000} poke=0x40600130:int
// "collide": the effect's test count (0x4F000128), the emitter 0x40000100
// (flags, definition 0x40500000, planes), the particle 0x40100100 (position,
// velocity, spin angles and speeds near the snapping limits, bounce) and the
// movement 0x40200100. Plane 0 is y = 0 or tilted, plane 1 y = 1.
// PON_FIXTURE collide: poke=0x4F000128:{0|0x43960000|0x43968000|0x41C80000|0x41D00000|0x3F800000}
// PON_FIXTURE collide: poke=0x40000228:{0|0x02000000} poke=0x40000224:{0|1|0x00200000|0x08000001|0x08200000}
// PON_FIXTURE collide: poke=0x4000022C:{0|0x00100000} poke=0x40000214:0x40500000 poke=0x4050000C:{0|2}
// PON_FIXTURE collide: poke=0x405000C0:{0x3E800000|0x3F000000} stub=0x001333F7:0
// PON_FIXTURE collide: poke=0x40000284:{0|0x3F3504F3} poke=0x40000288:{0x3F800000|0x3F3504F3} poke=0x4000028C:{0|0x3F800000}
// PON_FIXTURE collide: poke=0x40000290:{0|0xBF800000|0xC0000000} poke=0x40000294:0 poke=0x40000298:0x3F800000
// PON_FIXTURE collide: poke=0x4000029C:0 poke=0x400002A0:0xBF800000
// PON_FIXTURE collide: poke=0x40100104:0x3F000000 poke=0x40100108:{0xBE800000|0x3F800000|0xC0000000|0x3F000000|0xCCBEBC20}
// PON_FIXTURE collide: poke=0x4010010C:{0x40400000|0x4CBEBC20} poke=0x40100110:{0x3F800000|0} poke=0x40100114:{0xC0000000|0x3F000000}
// PON_FIXTURE collide: poke=0x40100118:0x3E800000 poke=0x40100164:0x41200000
// PON_FIXTURE collide: poke=0x40100174:{0x00100010|0xFFF00100|0x00000300|0x8000FFE0|0x00200421}
// PON_FIXTURE collide: poke=0x4010019C:{0x00100100|0xFFF000E0|0x00000121|0xFFFF04DF|0x00000000}
// PON_FIXTURE collide: poke=0x401001A0:{0x00100010|0x00000400|0xFFFF0021|0x0000FFE0}
// PON_FIXTURE collide: poke=0x401001D4:{0|0x3727C5AC|0x3F000000|0x3F800000|0x3727C5AD}
// PON_FIXTURE collide: poke=0x40200100:{0|0x3F800000} poke=0x40200104:{0xBF800000|0x3F800000|0x3F000000} poke=0x40200108:0x3E800000
// "level": the default collider 0x40800000 (hit or not, its first hit's plane)
// and the sectors (the emitter's, the player's team).
// PON_FIXTURE level: stub=0x00046D8A:0x40800000 poke=0x408000BC:{0|1|1|3} poke=0x40800064:{0|0x3F800000}
// PON_FIXTURE level: poke=0x40800068:{0|0x3F000000} poke=0x4080006C:{0|0x3F800000} poke=0x40800070:{0|0x3F3504F3|0x3F800000}
// PON_FIXTURE level: poke=0x40800074:{0x3F800000|0x3F3504F3|0x3F800000} poke=0x40800078:{0|0x3F000000|0x3F800000}
// PON_FIXTURE level: poke=0x40000264:{0|0x40900000} poke=0x002EEC54:0x40980000 poke=0x40980144:0x40990000
// PON_FIXTURE level: poke=0x409901A0:{0|0x409A0000|0x409A0000} poke=0x40100190:int poke=0x40100194:int
// PON_FIXTURE level: deref=0x00047263:0:12 deref=0x00047263:1:12

// "update": the emitter 0x40000100 (flags, fade state, matrix, drag, the
// definition 0x40500000), the particle 0x40100100 (owned by it: position,
// velocity, colour and rates, sizes, age / life, damping, wobble) and the
// viewport 0x40700000. The key, spin, wobble, frame and collision functions
// are stubs (the collisions return "at rest" or not).
// PON_FIXTURE update: poke=0x40000224:{0|0x04000000|0x00300000|0x03005000|0x04070000|0x00300008|0x07371000}
// PON_FIXTURE update: poke=0x40000228:{0|4|0x04000000|0x03000000|0x08000004|0x0C000000}
// PON_FIXTURE update: poke=0x4000022C:{0|0x01000000|0x00800000|0x30400000|0x20000000|0x10400000|0x00204000|0x04000000|0x0FE04000}
// PON_FIXTURE update: poke=0x40000230:{0|0x800} poke=0x40000220:{0|0|0x01000000|0x02000000|0x03000000}
// PON_FIXTURE update: poke=0x40000274:{1|1|3} poke=0x40000190:{0|0x40600000} poke=0x40000214:0x40500000
// PON_FIXTURE update: poke=0x40000170:{0x3F000000|0xBF800000} poke=0x40000174:{0x3F000000|0} poke=0x40000178:{0x3F3504F3|0x3F800000}
// PON_FIXTURE update: poke=0x40600020:{0|0x3F800000} poke=0x40600024:0x3F000000 poke=0x40600028:{0xBF800000|0x3E800000}
// PON_FIXTURE update: poke=0x40000130:{0x3F800000|0x3F4CCCCD|0x3FFFFFFF} poke=0x40000118:{0x3E800000|0} poke=0x4000011C:0x3F000000 poke=0x40000120:{0x3E800000|0x40000000}
// PON_FIXTURE update: poke=0x40500154:{0x00050000|0x00000003} poke=0x4050015C:{8|0} poke=0x40500144:0x40400000 poke=0x4050014C:{0x40A00000|0x3F7FFFFF}
// PON_FIXTURE update: poke=0x40500094:{0x00020000|0x00010000|0x00000000}
// PON_FIXTURE update: poke=0x40100100:0x40000100 poke=0x40100104:0x3F800000 poke=0x40100108:0x40000000 poke=0x4010010C:0xC0400000
// PON_FIXTURE update: poke=0x40100110:{0x3F800000|0xBF000000|0} poke=0x40100114:{0x3E800000|0xC0000000} poke=0x40100118:{0xBF800000|0x3F000000}
// PON_FIXTURE update: poke=0x4010011C:0x3F000000 poke=0x40100120:0x3F400000 poke=0x40100124:0x3F800000 poke=0x40100128:{0x3F000000|0x3F7FFFFF|0x3E800000}
// PON_FIXTURE update: poke=0x4010012C:0x3C23D70A poke=0x40100130:0xBC23D70A poke=0x40100134:0x3D4CCCCD poke=0x40100138:0x3C23D70A
// PON_FIXTURE update: poke=0x4010013C:{0x3D4CCCCD|0xBD4CCCCD} poke=0x40100140:{0x3F000000|0x3F800000|0x3E800000}
// PON_FIXTURE update: poke=0x40100144:0x3F800000 poke=0x40100148:0x3DCCCCCD poke=0x4010014C:0x3D4CCCCD poke=0x40100150:0x40000000
// PON_FIXTURE update: poke=0x40100154:0x3DCCCCCD poke=0x40100158:0x3D4CCCCD poke=0x4010015C:{0x00040002|0x00000006|0x00030000|0}
// PON_FIXTURE update: poke=0x40100160:{0x40400000|0x40200000|0x40A00000|0x40B00000} poke=0x40100164:{0x40000000|0x41000000}
// PON_FIXTURE update: poke=0x40100170:{0|0x00320000|0x00320004|0x01320000|0x00FF0000}
// PON_FIXTURE update: poke=0x401001B4:{0|0x3E800000} poke=0x401001B8:0x3E000000 poke=0x401001BC:{0|0xBE800000}
// PON_FIXTURE update: poke=0x401001D0:{0x00000000|0x00010000|0xFFFF0000} poke=0x40100190:int poke=0x40100198:int
// PON_FIXTURE update: poke=0x002EEC5C:0x40700000 poke=0x40700240:{0|0x3F000000} poke=0x40700250:{0x3F800000|0xBF3504F3}
// PON_FIXTURE update: poke=0x40700260:{0xBF800000|0x3F800000|0x3E800000|0xBF7FFFFD|0xBF555555} poke=0x40700248:0x3F800000 poke=0x4070024C:{0|0x3F800000|0xBF000000}
// PON_FIXTURE update: poke=0x40700258:0x3F800000 poke=0x4070025C:{0x3F800000|0x40000000}
// PON_FIXTURE update: stub=0x00133533:{0|1|0|0} stub=0x0013388C:{0|1|0|0} deref=0x00133533:2:12 deref=0x0013388C:2:12

// ---- the emitter creator ---------------------------------------------------------------
// PON_TEST: conv=thiscall
// PON_TEST: args=ptr,{0x40100100|0x40100100|0},{0|0x40300100},{0|0x40400100},{0|0x40500100},{0|0x40000000|0x58C00008},{0|0x40900000}
// PON_TEST: ret=ptr seeds=256 use=def use=nav poke=0x002EFB00:0x00046B8A stub=0x00046B8A:{0x40600000|0x40700000}
// PON_TEST: stub=0x0012D2B7:{0|2|3} stub=0x0012D4BA:{0|1|0x80000000|0xFFFFFFFF|0x12345679|0xFFFFFF7F}
// The position (1, 1e8, 1e8) and a matrix whose rows cancel (+-1) expose the
// summation order of the light position; random values pick the frame and
// the x87 rounding of +0x140.
// PON_TEST: poke=0x40100100:0x3F800000 poke=0x40100104:{0x4CBEBC20|0x4CBEBC20|0x3F800000} poke=0x40100108:0x4CBEBC20
// PON_TEST: poke=0x40500100:0x3F800000 poke=0x40500104:0x3F800000 poke=0x40500108:0x3F800000
// PON_TEST: poke=0x40500110:0xBF800000 poke=0x40500114:{0xBF800000|0x3F800000} poke=0x40500118:0xBF800000
// PON_TEST: poke=0x40500120:0x3F800000 poke=0x40500124:0x3F800000 poke=0x40500128:0x3F800000
// PON_TEST: poke=0x40500130:0 poke=0x40500134:{0|0x3F000000} poke=0x40500138:0 deref=0x000A5B28:2:12
PON_FUNC(0x001326BC) PfxEmitter* ParticleEffect::CreateEmitter(PfxEmitterDef* defIn, const f32* pos, const f32* dir,
                                                              PfxEmitter* parent, const f32* matrix, u32 flags,
                                                              s32 sector) {
    PfxEmitterDef* def = defIn;
    // The key table is built in a local first; parts of it that are never
    // assigned are copied to the heap as they are (stale stack in the original).
    // The other locals are declared here so that they never share its stack.
    PfxKeyTable keys;
    f32 point[3];
    f32 normal[3];
    f32 at[3];
    m_10[1] += sizeof(PfxEmitter);
    PfxEmitter* e = (PfxEmitter*)g_pfnAlloc(sizeof(PfxEmitter), "ParticleEffect");
    e->next = m_emitters;
    m_emitters = e;
    m_lastEmitter = e;
    e->def = def;
    if (def->life < 0)
        def->life = 0x7FFF;
    if (def->m_164 < 0)
        def->m_164 = 0x7FFF;
    e->particles = NULL;
    e->spawnedBy = NULL;
    e->m_123 = 0;
    e->m_1AC = 0;
    e->m_164 = sector;
    e->owner = NULL;
    e->m_174 = 1;
    e->parent = parent;
    e->m_11A = 1;
    if (parent != NULL)
        e->parent->m_11A = 1;
    e->flags124 = (flags & 0xC00000) | def->flags04;
    e->flags128 = (flags & 0x18000000) | def->flags08;
    e->flags12C = (flags & 0xC0000008) | def->Flags0C();
    e->flags130 = def->Flags10();
    e->time = 0.0f;
    e->m_14C = 1.0f;
    e->emitRate = 0.0f;
    e->m_11B = 1;
    e->m_11D = 0;
    e->seed[0] = 0x1F123BB5;
    e->seed[1] = 0x159A55E5;
    if (pos != NULL) {
        ((u32*)e->pos)[0] = ((const u32*)pos)[0];
        ((u32*)e->pos)[1] = ((const u32*)pos)[1];
        ((u32*)e->pos)[2] = ((const u32*)pos)[2];
        if ((flags & 0x40000000) && !(e->flags124 & 0x00800000)) {
            e->pos[0] = def->offset188[0] + e->pos[0];
            e->pos[1] = def->offset188[1] + e->pos[1];
            e->pos[2] = e->pos[2] - def->offset188[2];
        }
    } else {
        ((u32*)e->pos)[0] = ((u32*)def->offset188)[0];
        ((u32*)e->pos)[1] = ((u32*)def->offset188)[1];
        ((u32*)e->pos)[2] = ((u32*)def->offset188)[2];
    }
    if (dir != NULL) {
        ((u32*)e->dir)[0] = ((const u32*)dir)[0];
        ((u32*)e->dir)[1] = ((const u32*)dir)[1];
        ((u32*)e->dir)[2] = ((const u32*)dir)[2];
    } else {
        ((u32*)e->dir)[0] = ((u32*)def->dir)[0];
        ((u32*)e->dir)[1] = ((u32*)def->dir)[1];
        ((u32*)e->dir)[2] = ((u32*)def->dir)[2];
    }
    e->m_140 = (f32)def->m_164;
    if (def->m_166 != 0)
        e->m_140 = (f32)((x87)Pfx_Rand() * (s32)def->m_166 * (x87)2.3283064e-10f + e->m_140);
    if (e->flags128 & 0x10000000)
        e->emitCount = 0.0f;
    else
        *(u32*)&e->emitCount = def->emitCount;
    e->m_13C = def->m_0CC;
    e->numChildren = 0;
    e->spinLimit[0] = def->spinLimit[0];
    e->spinLimit[1] = def->spinLimit[1];
    e->spinLimit[2] = def->spinLimit[2];
    e->spinSpeedInit[0] = def->spinSpeedInit[0];
    e->spinSpeedInit[1] = def->spinSpeedInit[1];
    e->spinSpeedInit[2] = def->spinSpeedInit[2];
    if (e->spinSpeedInit[0] != 0 || e->spinSpeedInit[1] != 0 || e->spinSpeedInit[2] != 0 || (def->Flags10() & 0x800))
        e->flags128 |= 0x04000000;
    ((Mat4*)e->matrix)->SetIdentity();
    ((Mat4*)e->prevMatrix)->SetIdentity();
    ((u32*)e->prevMatrix)[12] = ((u32*)e->pos)[0];
    ((u32*)e->matrix)[12] = ((u32*)e->prevMatrix)[12];
    ((u32*)e->prevMatrix)[13] = ((u32*)e->pos)[1];
    ((u32*)e->matrix)[13] = ((u32*)e->prevMatrix)[13];
    ((u32*)e->prevMatrix)[14] = ((u32*)e->pos)[2];
    ((u32*)e->matrix)[14] = ((u32*)e->prevMatrix)[14];
    if (e->flags128 & 0x08000000) {
        if (matrix != NULL) {
            memcpy(e->matrix, matrix, 0x40);
            memcpy(e->prevMatrix, matrix, 0x40);
        } else {
            RimTrace("This particle effect demands a matrix and you did not pass it one\n");
        }
        e->matrixPtr = NULL;
    } else {
        e->matrixPtr = (f32*)matrix;
        if (matrix != NULL)
            memcpy(e->prevMatrix, matrix, 0x40);
    }
    e->firstFrame = def->frameRangeStart;
    e->numFrames = def->frameRangeEnd;
    e->m_154 = def->m_144;
    e->m_158 = def->m_14C;
    Pfx3_Vec4Copy_00038C0C(e->colour, def->colour);
    Pfx3_Vec4Copy_00038C0C(e->colour2, def->colour2);
    if (def->drag[0] == 0.0f && def->drag[1] == 0.0f && def->drag[2] == 0.0f) {
        e->drag[0] = 0.0f;
        e->drag[1] = 0.0f;
        e->drag[2] = 0.0f;
        e->flags128 &= ~4u;
    } else {
        e->drag[0] = def->drag[0] * 0.2725f;
        e->drag[1] = def->drag[1] * 0.2725f;
        e->drag[2] = def->drag[2] * 0.2725f;
        e->flags128 |= 4;
    }
    ((u32*)e->drift)[0] = ((u32*)def->drift)[0];
    ((u32*)e->drift)[1] = ((u32*)def->drift)[1];
    ((u32*)e->drift)[2] = ((u32*)def->drift)[2];
    e->offset[0] = 0.0f;
    e->offset[1] = 0.0f;
    e->offset[2] = 0.0f;
    e->attached = NULL;
    e->sound = -1;
    e->actor = NULL;
    e->boneIndex = -1;
    e->flags1A8 = 0;
    u32 frame = def->frameMode > 1 ? 0 : e->firstFrame;
    if (Pfx_GetTextureType(2, def->frames[frame]) & 2) {
        Pfx3_ColourClamp_0003F9F6(e->colour, 1.0f);
        if (e->flags12C & 0x00020000)
            Pfx3_ColourClamp_0003F9F6(e->colour2, 1.0f);
    }
    if (e->flags130 & 0x00200000) {
        e->seed[0] = g_pfxSeedTable_002D7D50[Pfx3_Ftol((x87)Pfx_Rand() * (x87)1.8393621e-08f)];
        e->seed[1] = g_pfxSeedTable_002D7D50[Pfx3_Ftol((x87)Pfx_Rand() * (x87)1.8393621e-08f)];
        return e;
    }
    if (e->flags124 & 0x00300000) {
        e->flags128 &= ~0x03000000u;
        PfxNavPoly* poly = NULL;
        if (g_pfxNavMesh_00300830.m_00 != 0) {
            PfxVec3 at;
            if (e->m_164 != 0) {
                at.x = e->pos[0];
                at.y = e->pos[1];
                at.z = e->pos[2];
                poly = g_pfxNavMesh_00300830.FindPoly_000A29C1(((PfxTeam*)e->m_164)->id, at, 0, 1);
            }
            if (poly == NULL) {
                at.x = e->pos[0];
                at.y = e->pos[1];
                at.z = e->pos[2];
                PfxPlayerActor* player = (PfxPlayerActor*)g_gamePointers->playerActor;
                poly = g_pfxNavMesh_00300830.FindPoly_000A29C1(player->team->id, at, 0, 1);
            }
            if (poly != NULL) {
                s32 tri = g_pfxNavTri_00303AFC;
                if (tri < 1) {
                    at.x = e->pos[0];
                    at.y = e->pos[1];
                    at.z = e->pos[2];
                    tri = poly->FindTri_000A0A75(at, 1);
                }
                if (tri >= 1) {
                    PfxNavTri* t = &poly->tris[tri];
                    f32* v = &t->vertices[t->vertex * 3];
                    point[0] = v[0];
                    point[1] = v[1];
                    point[2] = v[2];
                    t->Normal_000A02EC(normal);
                    e->SetPlanes(normal, point, NULL, NULL);
                }
            }
        }
        if (poly == NULL)
            e->flags124 &= ~0x00300000u;
    }
    e->keyTable = &keys;
    if (def->noKeys != 0)
        return e;
    e->keyTable->numRanges = 1;
    u8* data = def->keyData;
    for (s32 i = 0; i < e->keyTable->numRanges; i++) {
        e->keyTable->ranges = (PfxKeyRange*)data;
        data += 0x18;
        for (s32 j = 0; j < 27; j++) {
            (&e->keyTable->colourKeys[0])[j] = (PfxKeyList*)data;
            data += 4 + (&e->keyTable->colourKeys[0])[j]->count * 8;
        }
    }
    PfxKeyTable* k = e->keyTable;
    if (k->colourKeys[0]->count != 1 || k->colourKeys[1]->count != 1 || k->colourKeys[2]->count != 1 ||
        k->colourKeys[3]->count != 1)
        e->flags12C |= 0x00800000;
    k = e->keyTable;
    if (k->velKeys[0]->count != 1 || k->velKeys[1]->count != 1 || k->velKeys[2]->count != 1)
        e->flags12C |= 0x01000000;
    k = e->keyTable;
    if (k->posKeys[0]->count != 1 || k->posKeys[1]->count != 1 || k->posKeys[2]->count != 1)
        e->flags12C |= 0x02000000;
    k = e->keyTable;
    if (k->sizeKeys[0]->count != 1 || k->sizeKeys[1]->count != 1)
        e->flags12C |= 0x04000000;
    if (e->keyTable->emitKeys->count != 1) {
        e->emitKey = 0;
        e->flags12C |= 0x08000000;
    }
    k = e->keyTable;
    if (k->spinKeys[0]->count != 1 || k->spinKeys[1]->count != 1 || k->spinKeys[2]->count != 1)
        e->flags12C |= 0x00200000;
    k = e->keyTable;
    if (k->velSpreadKeys[0]->count != 1 || k->velSpreadKeys[1]->count != 1 || k->velSpreadKeys[2]->count != 1)
        e->flags12C |= 0x01000000;
    k = e->keyTable;
    if (k->driftKeys[0]->count != 1 || k->driftKeys[1]->count != 1 || k->driftKeys[2]->count != 1)
        e->flags12C |= 0x02000000;
    k = e->keyTable;
    if (k->spinSpreadKeys[0]->count != 1 || k->spinSpreadKeys[1]->count != 1 || k->spinSpreadKeys[2]->count != 1)
        e->flags12C |= 0x00200000;
    k = e->keyTable;
    if (k->size2Keys[0]->count != 1 || k->size2Keys[1]->count != 1)
        e->flags12C |= 0x04000000;
    if (e->flags12C & 0x0FA00000) {
        e->keyTable = (PfxKeyTable*)g_pfnAlloc(sizeof(PfxKeyTable), "EmitKF");
        memcpy(e->keyTable, &keys, sizeof(PfxKeyTable));
        if (e->flags12C & 0x02000000) {
            e->keyTable->posKey[0] = 0;
            e->keyTable->posKey[1] = 0;
            e->keyTable->posKey[2] = 0;
            e->keyTable->driftKey[0] = 0;
            e->keyTable->driftKey[1] = 0;
            e->keyTable->driftKey[2] = 0;
            e->keyTable->driftRate[0] = 0.0f;
            e->keyTable->driftRate[1] = 0.0f;
            e->keyTable->driftRate[2] = 0.0f;
            e->keyTable->posRate[0] = 0.0f;
            e->keyTable->posRate[1] = 0.0f;
            e->keyTable->posRate[2] = 0.0f;
        }
    } else {
        e->keyTable = NULL;
    }
    if (e->def->Flags10() & 0x00080000) {
        at[0] = pos[0] + e->def->lightOffset[0];
        at[1] = e->def->lightOffset[1] + pos[1];
        at[2] = e->def->lightOffset[2] + pos[2];
        const f32* m = NULL;
        if (e->flags128 & 0x08000000)
            m = e->matrix;
        else if (e->matrixPtr != NULL)
            m = e->matrixPtr;
        if (m != NULL && !(e->flags12C & 8)) {
            f32 dx = e->pos[0] - m[12];
            f32 dy = e->pos[1] - m[13];
            f32 dz = e->pos[2] - m[14];
            if (!(e->def->Flags10() & 0x00020000)) {
                at[0] = m[8] * dz + m[4] * dy + m[0] * dx + m[12];
                at[1] = m[9] * dz + m[5] * dy + m[1] * dx + m[13];
                at[2] = m[10] * dz + m[6] * dy + m[2] * dx + m[14];
            } else {
                at[0] = m[2] * dz + m[1] * dy + m[0] * dx + m[12];
                at[1] = m[6] * dz + m[5] * dy + m[4] * dx + m[13];
                at[2] = m[10] * dz + m[9] * dy + m[8] * dx + m[14];
            }
        }
        e->attached = (u8*)Pfx3_AddLight_000A5B28(g_gamePointers, sector, at, 0, (f32)def->lightRange, 0.0f,
                                          (s32)(def->lightColour[0] * 255.0f), (s32)(def->lightColour[1] * 255.0f),
                                          (s32)(def->lightColour[2] * 255.0f), -1, 0x48000);
    }
    if ((e->def->Flags10() & 0x00400000) && !(e->def->Flags0C() & 2))
        Pfx_PlaySound(e, e->dir, e->pos);
    if ((e->flags124 & 8) && (e->flags130 & 0x40200))
        Mat4_RotationZ(1.5707964f, (Mat4*)e->rotMatrix);
    return e;
}

// ---- child emitters and collisions ---------------------------------------------------------
// Spawns child emitters (definition +0x128) from a particle: the particle's
// timer advances by the definition's rate per whole step of that rate, each
// time it reaches 1 one child is created (at the particle's position /
// velocity with flags124 0x40000000 / 0x20000000) while the particle and the
// emitter still allow children.
// PON_TEST: conv=thiscall args=ptr,float ret=void seeds=128 use=spawn
PON_FUNC(0x001333F7) void PfxEmitter::SpawnChildren(PfxParticle* particle, f32) {
    PfxEmitter* e = this;
    PfxParticle* p = particle;
    PfxEmitterDef* def = e->def;
    if (e->numChildren >= def->maxChildren || p->m_6E <= 0)
        return;
    f32 rate = def->childRate;
    f32 n = rate;
    if (!(rate > 0.0f))
        return;
    do {
        p->m_88 = p->m_88 + rate;
        if (p->m_88 >= 1.0f && p->m_6E > 0 && e->numChildren < def->maxChildren) {
            p->m_88 = 0.0f;
            e->numChildren++;
            p->m_6E--;
            const f32* pos = (e->flags124 & 0x40000000) ? p->pos : NULL;
            const f32* vel = (e->flags124 & 0x20000000) ? p->vel : NULL;
            if (def->child != NULL) {
                PfxEmitter* c = g_particleEffect_0030F894->CreateEmitter(def->child, pos, vel, this, NULL, 0x40000000,
                                                                         e->m_164);
                if (c != NULL && (e->flags130 & 0x01000000)) {
                    c->flags130 |= 0x01000000;
                    c->spawnedBy = particle;
                }
            }
        }
        n = n - 1.0f;
    } while (n > 0.0f);
}

// The spin after a bounce: angles kept within a turn, speeds +-0x20, and an
// angle near rest (or tilt0 near half a turn) snaps to it.
static inline void Pfx3_SettleSpin(PfxParticle* p) {
    p->spin &= 0x3FF;
    s16 spin = p->spin;
    p->spinSpeed = p->spinSpeed >= 0 ? 0x20 : -0x20;
    if (spin >= -0x20 && spin <= 0x20) {
        p->spin = 0;
        p->spinSpeed = 0;
        Pfx_SinCos_00067607(0, &p->spinSin, &p->spinCos);
    }
}

// Bounces a particle off the emitter's plane(s) (flags128 0x02000000: two).
// Each test counts in m_28 (none after 300 a frame). Flags124 0x00200000:
// the particle dies on the plane instead.
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,float ret=int seeds=192 use=collide
PON_FUNC(0x00133533) s32 ParticleEffect::CollidePlanes(PfxEmitter* emitter, PfxParticle* particle, const f32* move,
                                                       f32 dt) {
    PfxEmitter* e = emitter;
    PfxParticle* p = particle;
    s32 rested = 0;
    if (m_28 > 300.0f)
        return 0;
    s32 n = (e->flags128 & 0x02000000) ? 2 : 1;
    const f32* plane = e->plane0;
    for (; n > 0; n--, plane += 4) {
        m_28 = m_28 + 1.0f;
        f32 nx = plane[0];
        f32 ny = plane[1];
        f32 nz = plane[2];
        f32 dist = p->pos[2] * nz + p->pos[1] * ny + p->pos[0] * nx + plane[3];
        if (!(0.0f > dist))
            continue;
        if (e->flags124 & 0x00200000) {
            if (e->def->Flags0C() & 2)
                Pfx_PlaySound(emitter, p->vel, p->pos);
            p->life = 0.0f;
        } else {
            p->pos[0] = p->pos[0] - dist * nx;
            p->pos[1] = p->pos[1] - dist * ny;
            p->pos[2] = p->pos[2] - dist * nz;
            f32 v = move[2] * nz + move[1] * ny + move[0] * nx;
            if (0.0f > v) {
                if (p->m_D4 - 1e-05f > 0.0f) {
                    f32 k = (0.0f - (p->m_D4 + 1.0f) * v) / dt;
                    p->vel[0] = k * nx + p->vel[0];
                    p->vel[1] = k * ny + p->vel[1];
                    p->vel[2] = k * nz + p->vel[2];
                    p->m_D4 = (1.0f - e->def->bounceLoss) * p->m_D4;
                    if (e->def->Flags0C() & 2)
                        Pfx_PlaySound(emitter, p->vel, p->pos);
                } else {
                    p->vel[0] = 0.0f;
                    p->vel[1] = 0.0f;
                    p->vel[2] = 0.0f;
                    rested = 1;
                    p->wobbleSpeed0 = 0;
                    p->wobbleSpeed1 = 0;
                    p->wobbleSpeed2 = 0;
                }
                if (e->flags124 & 1) {
                    p->tilt0 &= 0x3FF;
                    p->tilt1 &= 0x3FF;
                    s32 tilt0 = p->tilt0;
                    p->tilt0Speed = p->tilt0Speed >= 0 ? 0x20 : -0x20;
                    if (tilt0 >= 0xE0 && tilt0 <= 0x120) {
                        p->tilt0 = 0x100;
                        p->tilt0Speed = 0;
                        Pfx_SinCos_00067607(0x100, &p->tiltSin[0], &p->tiltCos[0]);
                    }
                    p->tilt1Speed = p->tilt1Speed >= 0 ? 0x20 : -0x20;
                    s16 tilt1 = p->tilt1;
                    if (tilt1 >= -0x20 && tilt1 <= 0x20) {
                        p->tilt1 = 0;
                        p->tilt1Speed = 0;
                        Pfx_SinCos_00067607(0, &p->tiltSin[1], &p->tiltCos[1]);
                    }
                }
                Pfx3_SettleSpin(p);
            }
        }
        if ((e->flags124 & 0x08000000) && (e->flags12C & 0x00100000))
            emitter->SpawnChildren(particle, dt);
    }
    return rested;
}

// Bounces a particle off the level: sweeps from its previous to its current
// position (default collider) and uses the first hit's plane. Each sweep
// counts in m_28 (none after 25 a frame); needs a sector (the emitter's or the
// player's).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr,float ret=int seeds=192 use=collide use=level
PON_FUNC(0x0013388C) s32 ParticleEffect::CollideLevel(PfxEmitter* emitter, PfxParticle* particle, const f32* move,
                                                      f32 dt) {
    PfxEmitter* e = emitter;
    PfxParticle* p = particle;
    s32 rested = 0;
    if (m_28 > 25.0f)
        return 0;
    if (e->m_164 == 0 && ((PfxPlayerActor*)g_gamePointers->playerActor)->team == NULL)
        return 0;
    PfxVec3 from;
    PfxVec3 to;
    from.x = p->startPos[0];
    from.y = p->startPos[1];
    from.z = p->startPos[2];
    to.x = p->pos[0];
    to.y = p->pos[1];
    to.z = p->pos[2];
    Pfx3_Sweep_00047263(&from, &to, 0.0f, 0, 0, 0, 0, 0xF000, 0x1000, 0, 0, 0, 0);
    m_28 = m_28 + 1.0f;
    if (!(Pfx3_ColliderDefault_00046D8A()->flags & 1))
        return rested;
    f32 nx = Pfx3_ColliderDefault_00046D8A()->hitNormal[0];
    f32 ny = Pfx3_ColliderDefault_00046D8A()->hitNormal[1];
    f32 nz = Pfx3_ColliderDefault_00046D8A()->hitNormal[2];
    f32 d = 0.0f - Pfx3_ColliderDefault_00046D8A()->hitPos[0] * nx;
    d = d - Pfx3_ColliderDefault_00046D8A()->hitPos[1] * ny;
    d = d - Pfx3_ColliderDefault_00046D8A()->hitPos[2] * nz;
    f32 dist = p->pos[2] * nz + p->pos[1] * ny + p->pos[0] * nx + d;
    if (!(0.0f > dist))
        return rested;
    if (e->flags124 & 0x00200000) {
        p->life = 0.0f;
        if (e->def->Flags0C() & 2)
            Pfx_PlaySound(emitter, p->vel, p->pos);
    } else {
        p->pos[0] = p->pos[0] - dist * nx;
        p->pos[1] = p->pos[1] - dist * ny;
        p->pos[2] = p->pos[2] - dist * nz;
        f32 v = move[2] * nz + move[1] * ny + move[0] * nx;
        if (0.0f > v) {
            if (p->m_D4 - 1e-05f > 0.0f) {
                f32 k = (0.0f - (p->m_D4 + 1.0f) * v) / dt;
                p->vel[0] = k * nx + p->vel[0];
                p->vel[1] = k * ny + p->vel[1];
                p->vel[2] = k * nz + p->vel[2];
                p->m_D4 = (1.0f - e->def->bounceLoss) * p->m_D4;
                if (e->def->Flags0C() & 2)
                    Pfx_PlaySound(emitter, p->vel, p->pos);
            } else {
                p->vel[0] = 0.0f;
                p->vel[1] = 0.0f;
                p->vel[2] = 0.0f;
                rested = 1;
                p->wobbleSpeed0 = 0;
                p->wobbleSpeed1 = 0;
                p->wobbleSpeed2 = 0;
            }
            p->spin &= 0x3FF;
            p->tilt0 &= 0x3FF;
            p->tilt1 &= 0x3FF;
            s16 spin = p->spin;
            p->spinSpeed = p->spinSpeed >= 0 ? 0x20 : -0x20;
            if (spin >= -0x20 && spin <= 0x20) {
                p->spin = 0;
                p->spinSpeed = 0;
                Pfx_SinCos_00067607(0, &p->spinSin, &p->spinCos);
            }
            if (0.0f > (f32)p->tilt0Speed)
                p->tilt0Speed = -0x20;
            else
                p->tilt0Speed = 0x20;
            s32 tilt0 = p->tilt0;
            if (tilt0 >= 0xE0 && tilt0 <= 0x120) {
                p->tilt0 = 0x100;
                p->tilt0Speed = 0;
                Pfx_SinCos_00067607(0x100, &p->tiltSin[0], &p->tiltCos[0]);
            }
            p->tilt1Speed = p->tilt1Speed >= 0 ? 0x20 : -0x20;
            s16 tilt1 = p->tilt1;
            if (tilt1 >= -0x20 && tilt1 <= 0x20) {
                p->tilt1 = 0;
                p->tilt1Speed = 0;
                Pfx_SinCos_00067607(0, &p->tiltSin[1], &p->tiltCos[1]);
            }
        }
    }
    if ((e->flags124 & 0x08000000) && (e->flags12C & 0x00100000))
        emitter->SpawnChildren(particle, dt);
    return rested;
}

// ---- the particle updates ------------------------------------------------------------------
// The current viewport's camera axes (SXCamera.h's viewport, 0x002EEC5C): the
// x87 view direction column at +0x240 / +0x250 / +0x260 and the facing tilt.
struct PfxViewport {
    u8 m_000[0x240];
    f32 m_240;                    // 0x240
    u8 m_244[0x248 - 0x244];
    f32 m_248;                    // 0x248
    f32 m_24C;                    // 0x24C
    f32 m_250;                    // 0x250
    u8 m_254[0x258 - 0x254];
    f32 m_258;                    // 0x258
    f32 m_25C;                    // 0x25C
    f32 m_260;                    // 0x260
};
extern PfxViewport* g_pfxViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_pfxViewport_002EEC5C);
// The CRT atan through its thunk (SXCamera.cpp's Crt_atan_001FA81C): result in ST0.
x87 Crt_atan_001FA81C(double x);
PON_REF(0x001FA81C, &Crt_atan_001FA81C);
PON_REF(0x0012DE22, &ParticleEffect::KeyVelocity);
PON_REF(0x0012E14E, &ParticleEffect::KeyVelocitySpread);
PON_REF(0x0012E8AB, &ParticleEffect::KeySpin);
PON_REF(0x0012EB9A, &ParticleEffect::KeySpinSpread);
PON_REF(0x0012F08E, &ParticleEffect::KeyColour);
PON_REF(0x0012F48F, &ParticleEffect::KeySize);
PON_REF(0x0012F67B, &ParticleEffect::KeySize2);
PON_REF(0x0012D994, &ParticleEffect::Spin);
PON_REF(0x0012DB1C, &ParticleEffect::SpinOnly);
PON_REF(0x0012D7EB, &ParticleEffect::Wobble);
PON_REF(0x0012DB9A, &ParticleEffect::AnimateFrame);
PON_REF(0x001322BD, &Pfx_StopSound);

// The matrix an emitter follows: its own (flags128 0x08000000) or the one
// it was given (NULL: none).
static inline const f32* Pfx3_Matrix(PfxEmitter* e) {
    if (e->flags128 & 0x08000000)
        return e->matrix;
    return e->matrixPtr != NULL ? e->matrixPtr : NULL;
}

// How much the emitter's z axis faces the camera (0..1, clamped).
static inline f32 Pfx3_Facing(PfxEmitter* e) {
    const f32* m = Pfx3_Matrix(e);
    PfxViewport* vp = g_pfxViewport_002EEC5C;
    f32 vx = vp->m_240;
    f32 vy = vp->m_250;
    f32 vz = vp->m_260;
    f32 mx = 0.0f;
    f32 my = 0.0f;
    f32 mz = 1.0f;
    if (m != NULL) {
        mx = m[8];
        my = m[9];
        mz = m[10];
    }
    f32 facing = 0.0f - (mz * vz + my * vy + mx * vx);
    if (0.0f > facing)
        facing = 0.0f;
    if (facing > 1.0f)
        facing = 1.0f;
    return facing;
}

// The alpha fade of the emitter's fade in / out (m_123 bit 1: up to fadeRate1,
// bit 0: down to it) and the colour fades of the particle (rates per frame,
// flags12C 0x10000000 / 0x00400000 alpha fades over def->m_156 / m_15C frames
// at the start / end, 0x20000000 a constant one).
static inline void Pfx3_Fade(PfxEmitter* e, PfxParticle* p, s32 age, f32 dt) {
    if (e->m_123 & 3) {
        f32 a = p->fadeRate0 * dt + p->colour[3];
        p->colour[3] = a;
        if (e->m_123 & 2) {
            if (a >= p->fadeRate1) {
                *(u32*)&p->colour[3] = *(u32*)&p->fadeRate1;
                e->m_123 &= ~2;
            }
        } else if (p->fadeRate1 >= a) {
            *(u32*)&p->colour[3] = *(u32*)&p->fadeRate1;
            e->m_123 &= ~1;
        }
        return;
    }
    if (!(e->flags12C & 0x30400000))
        return;
    p->colour[0] = p->colour[0] - p->colourRate[0] * dt;
    p->colour[1] = p->colour[1] - p->colourRate[1] * dt;
    p->colour[2] = p->colour[2] - p->colourRate[2] * dt;
    if (e->flags12C & 0x20000000) {
        p->colour[3] = p->colour[3] - p->colourRate[3] * dt;
    } else {
        if ((e->flags12C & 0x10000000) && age < e->def->m_156)
            p->colour[3] = p->fadeRate0 * dt + p->colour[3];
        if ((e->flags12C & 0x00400000) && (f32)age >= p->life + p->age - (f32)e->def->m_15C)
            p->colour[3] = p->colour[3] - p->fadeRate1 * dt;
    }
    Pfx3_ColourClamp_0003F9F6(p->colour, 1.0f);
}

// The size fade-in (until sizeFadeIn frames) and fade (from sizeStart frames).
static inline void Pfx3_Size(PfxParticle* p, s32 age, f32 dt) {
    if (p->sizeFadeIn != 0 && age <= p->sizeFadeIn) {
        p->m_44 = p->sizeXRate * dt + p->m_44;
        p->m_50 = p->sizeYRate * dt + p->m_50;
    }
    if (p->sizeStart != 0 && age >= p->sizeStart) {
        p->m_44 = p->m_44 - p->sizeX2Rate * dt;
        p->m_50 = p->m_50 - p->sizeY2Rate * dt;
    }
}

// The drag of the emitter: x and z towards 0, y down.
static inline void Pfx3_Drag(PfxEmitter* e, PfxParticle* p, f32 dt) {
    f32 k = e->drag[0] * dt;
    if (0.0f > p->vel[0])
        p->vel[0] = k + p->vel[0];
    else
        p->vel[0] = p->vel[0] - k;
    p->vel[1] = p->vel[1] - e->drag[1] * dt;
    k = e->drag[2] * dt;
    if (0.0f > p->vel[2])
        p->vel[2] = k + p->vel[2];
    else
        p->vel[2] = p->vel[2] - k;
}

// The particle's damping (m_72 percent per frame, less for steps below one
// frame) unless flags70 0x04 skips it once.
static inline void Pfx3_Damp(PfxParticle* p, f32 dt) {
    if (p->m_72 != 0 && !(p->flags70 & 4)) {
        f32 f = (f32)p->m_72 * 0.01f;
        if (1.0f >= dt)
            f = f * dt;
        f32 dx = p->vel[0] * f;
        f32 dy = p->vel[1] * f;
        f32 dz = p->vel[2] * f;
        p->vel[0] = p->vel[0] - dx;
        p->vel[1] = p->vel[1] - dy;
        p->vel[2] = p->vel[2] - dz;
    }
    p->flags70 &= ~4;
}

// Updates a particle of an emitter with keys, spin, wobble, drag and
// collisions (the effect update's full path).
// PON_TEST: conv=thiscall args=ptr,ptr,float ret=void seeds=256 use=update
PON_FUNC(0x00133CCC) void ParticleEffect::UpdateParticle(PfxEmitter* e, PfxParticle* p, f32 dt) {
    s32 age = (s32)(p->age + 0.5f);
    PfxEmitterDef* def = e->def;
    if ((e->flags12C & 0x01000000) && p->m_73 == 0) {
        KeyVelocitySpread(def, p, dt);
        KeyVelocity(def, p, dt);
    }
    if ((e->flags12C & 0x00800000) && p->m_73 == 0)
        KeyColour(def, p, dt);
    else
        Pfx3_Fade(e, p, age, dt);
    if (e->flags124 & 0x04000000) {
        f32 facing = Pfx3_Facing(e);
        double a = fabs((double)facing);
        f32 af = (f32)a;
        p->colour[3] = (f32)((x87)a * (x87)e->colour[3]);
        f32 scale = af * 0.5f + 0.5f;
        p->m_44 = e->def->m_144 * scale;
        p->m_50 = e->def->m_14C * scale;
    }
    if ((e->flags12C & 0x00200000) && p->m_73 == 0) {
        KeySpinSpread(def, p, dt);
        KeySpin(def, p, dt);
        Spin(e, p, dt);
    } else if (e->flags128 & 0x04000000) {
        if (e->flags130 & 0x00000800) {
            PfxViewport* vp = g_pfxViewport_002EEC5C;
            f32 x = (vp->m_250 + vp->m_248) * 0.0f + vp->m_24C;
            f32 y = (vp->m_260 + vp->m_258) * 0.0f + vp->m_25C;
            if (x == 0.0f)
                x = 1e-05f;
            p->tilt0 = (s16)Pfx3_Ftol(Crt_atan_001FA81C((double)((x87)y / (x87)x)) * (x87)162.97466f);
        }
        Spin(e, p, dt);
    }
    if ((e->flags12C & 0x00004000) && p->m_73 == 0 && (e->flags124 & 0x00070000))
        Wobble(e, p, dt);
    if ((e->flags12C & 0x04000000) && p->m_73 == 0) {
        KeySize(def, p, dt);
        KeySize2(def, p, dt);
    } else {
        Pfx3_Size(p, age, dt);
    }
    if ((e->flags128 & 4) && p->m_73 == 0) {
        p->vel[0] = p->wobble[0] + p->vel[0];
        p->vel[1] = p->wobble[1] + p->vel[1];
        p->vel[2] = p->wobble[2] + p->vel[2];
        Pfx3_Drag(e, p, dt);
        p->vel[0] = p->vel[0] - p->wobble[0];
        p->vel[1] = p->vel[1] - p->wobble[1];
        p->vel[2] = p->vel[2] - p->wobble[2];
    }
    Pfx3_Damp(p, dt);
    f32 move[3];
    move[0] = p->wobble[0] + p->vel[0] * dt;
    move[1] = p->wobble[1] + p->vel[1] * dt;
    move[2] = p->wobble[2] + p->vel[2] * dt;
    p->pos[0] = p->pos[0] + move[0];
    p->pos[1] = p->pos[1] + move[1];
    p->pos[2] = p->pos[2] + move[2];
    if (p->m_73 == 0 && e->m_174 < 3) {
        s32 rested;
        if (e->flags128 & 0x03000000) {
            rested = CollidePlanes(e, p, move, dt);
        } else {
            if (!(e->flags124 & 0x00300000))
                goto frames;
            p->m_D2++;
            if (p->m_D2 >= def->collideEvery)
                p->m_D2 = 0;
            if (p->m_D2 != 0)
                goto frames;
            rested = CollideLevel(e, p, move, dt);
            if (!(p->owner->flags124 & 8)) {
                ((u32*)p->startPos)[0] = ((u32*)p->pos)[0];
                ((u32*)p->startPos)[1] = ((u32*)p->pos)[1];
                ((u32*)p->startPos)[2] = ((u32*)p->pos)[2];
            }
        }
        if (rested != 0) {
            Pfx_StopSound(e);
            return;
        }
    }
frames:
    if (e->flags124 & 0x03005000)
        AnimateFrame(e, p, dt);
}

// Updates a particle of a simple emitter: fades, facing, spin, size, drag and
// the planes only (the effect update's other path). The previous position is
// kept for the level collision.
// PON_TEST: conv=thiscall args=ptr,ptr,float ret=void seeds=256 use=update
PON_FUNC(0x001343FB) void ParticleEffect::UpdateParticle2(PfxEmitter* e, PfxParticle* p, f32 dt) {
    ((u32*)p->startPos)[0] = ((u32*)p->pos)[0];
    ((u32*)p->startPos)[1] = ((u32*)p->pos)[1];
    ((u32*)p->startPos)[2] = ((u32*)p->pos)[2];
    s32 age = (s32)(p->age + 0.5f);
    Pfx3_Fade(e, p, age, dt);
    if (e->flags124 & 0x04000000) {
        f32 facing = Pfx3_Facing(e);
        x87 a = fabs((double)facing);
        x87 scale = a * (x87)0.5f + (x87)0.5f;
        p->colour[3] = (f32)(scale * (x87)e->colour[3]);
        p->m_44 = (f32)(scale * (x87)e->def->m_144);
        p->m_50 = (f32)(scale * (x87)e->def->m_14C);
    }
    if (e->flags128 & 0x04000000)
        SpinOnly(e, p, dt);
    Pfx3_Size(p, age, dt);
    if (e->flags128 & 4)
        Pfx3_Drag(e, p, dt);
    Pfx3_Damp(p, dt);
    f32 move[3];
    move[0] = p->vel[0] * dt;
    move[1] = p->vel[1] * dt;
    move[2] = p->vel[2] * dt;
    p->pos[0] = p->pos[0] + move[0];
    p->pos[1] = p->pos[1] + move[1];
    p->pos[2] = p->pos[2] + move[2];
    if ((e->flags128 & 0x03000000) && e->m_174 < 3 && CollidePlanes(e, p, move, dt) != 0) {
        Pfx_StopSound(e);
        return;
    }
    if (e->flags124 & 0x03005000)
        AnimateFrame(e, p, dt);
}
