// SX2Actor.cpp - Z:\M3\Code\Matrix\Shared\ActorSystem\SX2Actor.cpp (__FILE__ of
// the allocations in 0x000ADCE8, 0x000ADF9E, 0x000B1110, 0x000B1E81), functions
// from 0x000AB993. See SX2Actor.h and docs/findings/SX2Actor.md.
//
// Bounds: SX3WeatherSystem.cpp ends with 0x000AB960; this file's .rdata starts
// with its FLT_EPSILON / FLT_MAX / pi triple (0x00289044) and its .bss after the
// weather systems (0x003069B8). Its last string is used by 0x000B4160; the
// weapon helpers up to 0x000B64FA are kept here (no file-local data marks the
// end before SX2AnimPlayerCallback.cpp's 0x000B65AB).
#include "Matrix/Shared/ActorSystem/SX2Actor.h"

#include <pon/crt.h>

#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"

extern "C" char* strstr(const char* s, const char* find);

// ---- externals -------------------------------------------------------------------------------
// The level's collision material groups (gamepointers +0x13C -> +0x9C, 0xF0 bytes
// each) and the default material (an SX3Material constructed at start-up).
struct SX2ActorMaterialTable {
    u8 m_00[0xB4];
    u32 m_count;               // 0xB4: highest sub-material index
    u8* m_entries;             // 0xB8: 0x24 bytes each, the material at +4
};
struct SX2ActorMaterialEntry {     // 0x90 bytes
    u8 m_00[0x6C];
    SX2ActorMaterialTable* m_table;    // 0x6C
    u8 m_70[0x90 - 0x70];
};
struct SX2ActorMaterialGroup {     // 0xF0 bytes
    u8 m_00[2];
    u8 m_flags;                // 0x02: bit 0 has sub-materials
    u8 m_03[0x68 - 3];
    SX2ActorMaterialEntry* m_entries;  // 0x68
    u8 m_6C[0xF0 - 0x6C];
};
struct SX2ActorLevelGeometry {
    u8 m_00[0x9C];
    SX2ActorMaterialGroup* m_groups;   // 0x9C
};
extern SX2ActorMaterial g_sx2DefaultMaterial_0030BE38;
PON_REF(0x0030BE38, &g_sx2DefaultMaterial_0030BE38);

// The game pointers (unknown/GamePointers.h) as far as this file uses them.
struct SX2ActorTieUp {             // gamepointers +0x444
    u8 m_000[0x40];
    Vec3 m_40;                 // 0x484
    Mat4 m_4C;                 // 0x490
    u8 m_08C[0xD8 - 0x8C];
    SX2Actor* m_actor;         // 0x51C
    u32 m_flags;               // 0x520
    u8 m_0E0[0x110 - 0xE0];
    f32 m_110;                 // 0x554
    u8 m_114[0x12C - 0x114];
    u32 m_active;              // 0x570
    u32 m_130;                 // 0x574
    u8 m_134[0x164 - 0x134];
    f32 m_164;                 // 0x5A8
    u8 m_168[0x174 - 0x168];
    u32 m_174, m_178, m_17C;   // 0x5B8
};
PON_OFFSET(SX2ActorTieUp, m_actor, 0xD8);
PON_OFFSET(SX2ActorTieUp, m_active, 0x12C);
// SX2CharacterController.h's SX2CharacterMoveResult (0x38 bytes).
struct SX2ActorMoveResult {
    u8 m_hitWall;              // 0x00
    u8 m_onGround;             // 0x01
    u8 m_02[2];
    u32 m_floorMaterial;       // 0x04
    u32 m_wallMaterial;        // 0x08
    u32 m_floorMaterial2;      // 0x0C
    u32 m_wallMaterial2;       // 0x10
    Vec3 m_wallNormal;         // 0x14
    Vec3 m_floorNormal;        // 0x20
    Vec3 m_wallPosition;       // 0x2C
};
PON_SIZE(SX2ActorMoveResult, 0x38);
class SX2ActorCollisionWorld {
public:
    void RemoveActor(SX2Actor* actor);     // 0x00105000 (SX2Physics.cpp)
    SX2ActorMoveResult* MoveCharacter(SX2ActorMoveResult* result, SX2Actor* actor, Mat4* matrix);   // 0x000FED4C
};
PON_REF(0x00105000, &SX2ActorCollisionWorld::RemoveActor);
struct SX2ActorFlyEntry {              // gamepointers +0x5D8 (0x14 bytes each, count +0x5D4)
    SX2Actor* m_actor;
    u8 m_04[0x14 - 4];
};
struct SX2ActorGamePointers {
    u32 m_flags;               // 0x000: bit 4 selects the 0x800 lights over the 0x400 ones
    s32 m_frame;               // 0x004: frames played (0x000B19EC); dropped weapons fall from frame 2 on
    f32 m_time;                // 0x008: time played (viewport dt / frame time per frame)
    u8 m_00C[0x10C - 0xC];
    s32 m_actorCount;          // 0x10C
    s32 m_headerCount;         // 0x110
    u8 m_114[0x11C - 0x114];
    s32 m_nextActorId;         // 0x11C: ids handed out by the creator
    s32 m_level;               // 0x120: level number (the fall-out trace is quiet in some sections)
    s32 m_section;             // 0x124
    u8 m_128[0x138 - 0x128];
    SX2Actor* m_scriptActor;   // 0x138: a copy of the player for the level script (0x003069F0)
    SX2ActorLevelGeometry* m_geometry;     // 0x13C
    u8 m_140[0x144 - 0x140];
    SX2Actor* m_player;        // 0x144
    SX2Actor* m_148;           // 0x148: an actor reference cleared when it is freed
    SX2Actor* m_actors;        // 0x14C
    SX2Actor* m_actors2;       // 0x150: second list, linked through +0x80 only
    SX2ActorHeader* m_headers; // 0x154: "ActorHeaders", m_headerCount records
    u8 m_158[0x160 - 0x158];
    void* m_160;               // 0x160: the skeleton library (SkLib)
    struct SX2ActorGP164 {
        u8 m_00[0x40];
        u32 m_40;
    }* m_164;                  // 0x164: while set with +0x40, actors are lit with the LOD bias 5
    u8 m_168[0x17C - 0x168];
    void (*m_levelTick)(SX2ActorGamePointers* gp, SX2Actor* scriptActor);   // 0x17C: the level script, per frame
    u8 m_180[0x1A0 - 0x180];
    s32 m_routineCount;        // 0x1A0
    void (**m_routines)(SX2ActorGamePointers* gp, SX2Actor* actor, SX2ActorTrigger* trigger);   // 0x1A4
    s32 m_dynamicLightCount;   // 0x1A8
    struct SX2Light* m_dynamicLights;  // 0x1AC: linked through +0x1C8
    u8 m_1B0[0x1BC - 0x1B0];
    SX2ActorCollisionWorld* m_collisionWorld;  // 0x1BC
    u8 m_1C0[0x1D0 - 0x1C0];
    u32 m_1D0;                 // 0x1D0: 0x800 resets the player's health every frame
    u8 m_1D4[0x444 - 0x1D4];
    SX2ActorTieUp m_tieUp;     // 0x444
    u8 m_5C4[0x5D4 - 0x5C4];
    s32 m_flyCount;            // 0x5D4: flight list (debug flight mode)
    SX2ActorFlyEntry m_fly[10];    // 0x5D8
    u8 m_6A0[0x6B0 - 0x6A0];
    s32 m_timeWhole;           // 0x6B0: (s32)m_time
};
PON_OFFSET(SX2ActorGamePointers, m_tieUp, 0x444);
PON_OFFSET(SX2ActorGamePointers, m_timeWhole, 0x6B0);
PON_OFFSET(SX2ActorGamePointers, m_levelTick, 0x17C);
extern SX2ActorGamePointers* g_actorGamePointers_002EEC54;
PON_REF(0x002EEC54, &g_actorGamePointers_002EEC54);

// The resource manager (SX3ResourceManager, 0x0030FDE8) as far as used here.
struct SX2ActorResources {
    u8 m_00[0x2C];
    s32 m_loadMode;            // 0x2C: 4 while an actor's models load
    u8 m_30[0x74 - 0x30];
    s32 m_74;                  // 0x74
};
extern SX2ActorResources* g_actorResources_0030FDE8;
PON_REF(0x0030FDE8, &g_actorResources_0030FDE8);
// Non-zero once the game's resources may be loaded (SX2Game.cpp area).
extern u32 g_actorLoadEnabled_002EEC64;
PON_REF(0x002EEC64, &g_actorLoadEnabled_002EEC64);

// Model loading (another file, cdecl).
SX2ActorModelData* Model_Load_000A5532(SX2ActorModelFile* file, s32 a2, s32 a3, s32 a4, void* a5);
PON_REF(0x000A5532, &Model_Load_000A5532);
void Model_Free_000A5501(SX2ActorModelData* model, u8 dcs);
PON_REF(0x000A5501, &Model_Free_000A5501);
void Header_LoadResources_0014DD0F(SX2ActorHeader* header, s32 a2);
PON_REF(0x0014DD0F, &Header_LoadResources_0014DD0F);
void Header_FreeResources_0014A8F5(SX2ActorHeader* header);
PON_REF(0x0014A8F5, &Header_FreeResources_0014A8F5);
void AI_CreateAimData_00085E89(SX2Actor* actor);
PON_REF(0x00085E89, &AI_CreateAimData_00085E89);
// The sector of the segment's end (SX2Game.cpp's visibility walk).
SX2ActorZone* Actor_TraceZone_00044F93(const Vec3* from, const Vec3* to, SX2ActorZone* zone, s32 depth);
PON_REF(0x00044F93, &Actor_TraceZone_00044F93);
void Actor_RegisterProjectile_00049BDA(SX2Actor* actor, s32 type);
PON_REF(0x00049BDA, &Actor_RegisterProjectile_00049BDA);
PON_REF(0x0003B089, &SX2ActorInventory::GetItem);
PON_REF(0x0003B4D0, &SX2ActorInventory::RemoveItem);
PON_REF(0x0008016C, &SX2ActorAI::SetAction);
PON_REF(0x0008000B, &SX2ActorAI::PlayAction);
PON_REF(0x00080A50, &SX2ActorAI::StartAction);
void Weapon_SetupStats_00049EA1(SX2Actor* weapon, s32* outProjectile, s32* outClass);
PON_REF(0x00049EA1, &Weapon_SetupStats_00049EA1);
u8 Weapon_IsThrowable_0004994A(s32 type);
PON_REF(0x0004994A, &Weapon_IsThrowable_0004994A);
void Actor_Holster(SX2Actor* actor, u8 leftOnly);   // 0x000B58D2 (below)
PON_REF(0x000FCF5A, &SX2ActorController::SetPositionFromActor);
void ClampMin3_00056D97(s32* v);
PON_REF(0x00056D97, &ClampMin3_00056D97);
x87 __thiscall Vec3_HeadingXDegrees_000680A4(const Mat4* self);
PON_REF(0x000680A4, &Vec3_HeadingXDegrees_000680A4);
void __thiscall SkAI_TurnDegrees_0006ACDD(SX2ActorAI* self, f32 degrees);
PON_REF(0x0006ACDD, &SkAI_TurnDegrees_0006ACDD);
void Mat4_RotationY_0011187B(f32 radians, Mat4* out);
PON_REF(0x0011187B, &Mat4_RotationY_0011187B);
void Mat4_Multiply3x3_0011132E(const Mat4* a, const Mat4* b, Mat4* out);
PON_REF(0x0011132E, &Mat4_Multiply3x3_0011132E);
void SX2Game_UpdatePadInput_00040C5A(SX2Actor* actor, s32 pad);
PON_REF(0x00040C5A, &SX2Game_UpdatePadInput_00040C5A);
extern SX2ActorPadInput g_actorPadInput_002EED68[4];
PON_REF(0x002EED68, &g_actorPadInput_002EED68);
// The debug settings (unknown/GamePointers.h) as far as used here.
struct SX2ActorDebugSettings {
    u8 m_000[0xB0];
    s32 m_B0;                  // 0x0B0: reset the player's health every frame
    s32 m_B4;                  // 0x0B4: set while +0x1CC is
    u8 m_0B8[0xD4 - 0xB8];
    s32 m_D4;                  // 0x0D4: cleared around the fall damage
    u8 m_0D8[0x120 - 0xD8];
    s32 m_120;                 // 0x120: actors follow their AI placement only (no controller move)
    s32 m_124;                 // 0x124: physics updates on
    s32 m_128;                 // 0x128: actors are prepared for drawing (else their ragdolls are deactivated)
    s32 m_12C;                 // 0x12C: children are sorted with their owner
    u8 m_130[0x150 - 0x130];
    s32 m_150;                 // 0x150: actors on reflecting floors get a reflection matrix
    u8 m_154[0x158 - 0x154];
    s32 m_158;                 // 0x158: bullets (category 0xF) keep their detail flags
    s32 m_15C;                 // 0x15C: draw the trace points of scripted actors
    u8 m_160[0x184 - 0x160];
    s32 m_184;                 // 0x184: draw bullet paths
    u8 m_188[0x1A8 - 0x188];
    s32 m_1A8;                 // 0x1A8: distance / fade alpha for drawing
    u8 m_1AC[0x1B0 - 0x1AC];
    s32 m_1B0;                 // 0x1B0: hide the active actors other than the player
    u8 m_1B4[0x1CC - 0x1B4];
    s32 m_1CC;                 // 0x1CC: the player's first target reads its own pad
    u8 m_1D0[0x214 - 0x1D0];
    s32 m_214;                 // 0x214: trace bullet hits on objects
    u8 m_218[0x298 - 0x218];
    s32 m_298;                 // 0x298: 1 enables the hold below
    s32 m_29C;                 // 0x29C: seconds of the hold
    u8 m_2A0[0x2A8 - 0x2A0];
    s32 m_2A8;                 // 0x2A8: riot shields do not stop bullets
    u8 m_2AC[0x2C8 - 0x2AC];
    s32 m_2C8;                 // 0x2C8: cleared around the fall damage
    u8 m_2CC[0x314 - 0x2CC];
    s32 m_314;                 // 0x314: 4: actors follow their AI placement only
    u8 m_318[0x328 - 0x318];
    s32 m_328;                 // 0x328: count the prepared actors
    u8 m_32C[0x344 - 0x32C];
    s32 m_344;                 // 0x344: the player starts with the effects 0x71F/0x784/0x788 on hardpoints
};
PON_OFFSET(SX2ActorDebugSettings, m_214, 0x214);
PON_OFFSET(SX2ActorDebugSettings, m_314, 0x314);
PON_OFFSET(SX2ActorDebugSettings, m_328, 0x328);
extern SX2ActorDebugSettings* g_actorDebugSettings_002EF594;
PON_REF(0x002EF594, &g_actorDebugSettings_002EF594);
// Particle emitters (SoGlo\ParticleEngine\ParticleEffect.cpp) as far as used here.
struct SX2ActorEmitterDef {
    u8 m_000[0x1D6];
    s16 m_1D6;                 // 0x1D6
};
class SX2ActorEmitter {
public:
    void Stop(s32 force);                      // 0x0013054B
    u8 m_000[0x114];
    SX2ActorEmitterDef* m_def;     // 0x114
    u8 m_118[0x170 - 0x118];
    SX2ActorEmitter* m_next;       // 0x170
    u8 m_174[0x180 - 0x174];
    void* m_owner;                 // 0x180
    u8 m_184[0x1A8 - 0x184];
    u16 m_flags1A8;                // 0x1A8: 0x200 for effects that do not follow their hardpoint
    s16 m_id;                      // 0x1AA
};
PON_OFFSET(SX2ActorEmitter, m_id, 0x1AA);
class SX2ActorParticleEffect {
public:
    SX2ActorEmitter* FirstEmitter();           // 0x001305F3
};
PON_REF(0x0013054B, &SX2ActorEmitter::Stop);
PON_REF(0x001305F3, &SX2ActorParticleEffect::FirstEmitter);
extern SX2ActorParticleEffect* g_actorParticleEffect_0030F894;
PON_REF(0x0030F894, &g_actorParticleEffect_0030F894);
extern "C" double fabs(double x);
void Vec3_SubTo_Actor_0011319D(Vec3* out, const Vec3* a, const Vec3* b);
PON_REF(0x0011319D, &Vec3_SubTo_Actor_0011319D);
void PR_TriggerInteract_0002D387(SX2ActorTrigger* trigger);
PON_REF(0x0002D387, &PR_TriggerInteract_0002D387);
x87 Vec3_LengthSq_Actor_001132C5(const Vec3* a);
PON_REF(0x001132C5, &Vec3_LengthSq_Actor_001132C5);
x87 Vec3_Length_Actor_00114040(const Vec3* a);
PON_REF(0x00114040, &Vec3_Length_Actor_00114040);
x87 Vec3_Dot_Actor_00113E24(const Vec3* a, const Vec3* b);
PON_REF(0x00113E24, &Vec3_Dot_Actor_00113E24);
extern "C" double sqrt(double x);
u8 Planes_ContainSphere_Actor_0004C4B8(const Plane* planes, const Vec4* sphere, s32 count, u8 inside);
PON_REF(0x0004C4B8, &Planes_ContainSphere_Actor_0004C4B8);
void Void_Actor_Fn_000A5E1C(SX2ActorGamePointers* gp, struct SX2Light* light);
PON_REF(0x000A5E1C, &Void_Actor_Fn_000A5E1C);
extern "C" size_t strlen(const char* s);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" int _stricmp(const char* a, const char* b);
void* operator new(unsigned int size, const char* file, int line) throw();
void operator delete(void* p);   // 0x0004697B (SXAlloc.cpp)
// The empty debug hook that names an allocation (0x00023ECD, folded).
void Actor_DebugName_00023ECD(void* p, const char* name);
PON_REF(0x00023ECD, &Actor_DebugName_00023ECD);
u32 File_GetSize_Actor_001572E0(const char* name, s32 inWad);
PON_REF(0x001572E0, &File_GetSize_Actor_001572E0);
void* File_Load_Actor_001576CD(const char* name, s32 inWad, s32 a3);
PON_REF(0x001576CD, &File_Load_Actor_001576CD);
void Actor_HeadersLoaded_00027565(SX2ActorGamePointers* gp);
PON_REF(0x00027565, &Actor_HeadersLoaded_00027565);
void __thiscall Vec3_Normalize_Actor_00056D17(Vec3* v);
PON_REF(0x00056D17, &Vec3_Normalize_Actor_00056D17);
x87 __thiscall Vec3_LengthSq_Actor_00056CF8(const Vec3* v);
PON_REF(0x00056CF8, &Vec3_LengthSq_Actor_00056CF8);
class SX2ActorRimRunTime {
public:
    void AddActorRim(u32 hash, SX2Actor* actor, s32 a3);      // 0x0012CC6A
};
PON_REF(0x0012CC6A, &SX2ActorRimRunTime::AddActorRim);
extern SX2ActorRimRunTime g_actorRimRunTime_0030F7B4;
PON_REF(0x0030F7B4, &g_actorRimRunTime_0030F7B4);
// The platform interface's frame counter (0x002EEC8C).
extern s32 g_actorFrameCount_002EEC8C;
PON_REF(0x002EEC8C, &g_actorFrameCount_002EEC8C);
void Actor_UpdateInventory(SX2Actor* actor);   // 0x000B5780 (this file)
PON_REF(0x000B5780, &Actor_UpdateInventory);

// ---- collision materials ------------------------------------------------------------------------
// Decodes a triangle's material word: group = word >> 23, index = word >> 10 &
// 0x1FFF; returns the group's entry and, when asked, the sub-material
// (word & 0x3FF) or the default material.
// PON_TEST: args={0x00800C05|0x01001405|0x007FFFFF},ptr,ptr,{0|0x40300100} ret=ptr
// PON_TEST: poke=0x002EEC54:0x4C000000 poke=0x4C00013C:0x4C100000 poke=0x4C10009C:0x4C200000
// PON_TEST: poke=0x4C2000F2:{0|1} poke=0x4C2001E2:{1|0} poke=0x4C200158:0x4C300000 poke=0x4C200248:0x4C300000
// PON_TEST: poke=0x4C3001BC:0x4C400000 poke=0x4C30024C:0x4C400000 poke=0x4C4000B4:{2|5|0}
// PON_TEST: poke=0x4C4000B8:0x4C500000 poke=0x4C5000B8:{0|0x4C600000} poke=0x4C5000DC:{0x4C700000|0}
PON_FUNC(0x000AB993) SX2ActorMaterialEntry* SX2DecodeMaterial(u32 code, u32* group, u32* index,
                                                              SX2ActorMaterial** material) {
    *group = code >> 23;
    u32 i = (code >> 10) & 0x1FFF;
    *index = i;
    SX2ActorMaterialGroup* g = &g_actorGamePointers_002EEC54->m_geometry->m_groups[*group];
    SX2ActorMaterialEntry* entry = &g->m_entries[i];
    if (material != NULL) {
        if (g->m_flags & 1) {
            SX2ActorMaterialTable* table = entry->m_table;
            u32 k = code & 0x3FF;
            if (k <= table->m_count) {
                SX2ActorMaterial* m = *(SX2ActorMaterial**)(table->m_entries + k * 0x24 + 4);
                if (m == NULL)
                    m = &g_sx2DefaultMaterial_0030BE38;
                *material = m;
                return entry;
            }
        }
        *material = &g_sx2DefaultMaterial_0030BE38;
    }
    return entry;
}

// ---- actor lists ------------------------------------------------------------------------------------
// Whether the actor's zone is active (no zone, or zone flags 1 or 4).
// PON_TEST: args=ptr ret=int poke=0x400002A0:{0|0x4C000000|0x4C000000} poke=0x4C000000:{0|1|4|2|0x105}
PON_FUNC(0x000ABA1B) BOOL Actor_ZoneActive(SX2Actor* actor) {
    SX2ActorZone* zone = actor->m_zone;
    if (zone != NULL && !(zone->m_flags & 5))
        return FALSE;
    return TRUE;
}

// The next actor after `actor` (the first when NULL) that is active.
// PON_TEST: args={0|0x4C000000} ret=ptr poke=0x002EEC54:0x4D000000 poke=0x4D00014C:{0|0x4C000000}
// PON_TEST: poke=0x4C000080:{0|0x4C000100} poke=0x4C000498:{0|1} poke=0x4C000180:{0|0x4C000200} poke=0x4C000598:{0|1}
// PON_TEST: poke=0x4C000280:0 poke=0x4C000698:{0|1}
PON_FUNC(0x000ABA35) SX2Actor* Actor_NextActive(SX2Actor* actor) {
    SX2Actor* a;
    if (actor == NULL)
        a = g_actorGamePointers_002EEC54->m_actors;
    else
        a = actor->m_next;
    while (a != NULL && !a->m_active)
        a = a->m_next;
    return a;
}

// PON_TEST: args={0|0x4C000000} ret=ptr poke=0x002EEC54:0x4D000000
PON_FUNC(0x000ABA5E) SX2Actor* Actor_Next(SX2Actor* actor) {
    if (actor == NULL)
        return g_actorGamePointers_002EEC54->m_actors;
    return actor->m_next;
}

// ---- actor header records (models) ---------------------------------------------------------------
// PON_TEST: args=ptr,ptr ret=void poke=0x40000144:{0|1|2} poke=0x40000140:{0|0x4C000000|0} stub=0x000A5532:{0x4D000000}
PON_FUNC(0x000ABA79) void ActorModel_Load(SX2ActorModelFile* file, void* a2) {
    if (!(file->m_flags & 1) && file->m_model == NULL) {
        RimTrace("Initializing model-File %s\n", file);
        file->m_model = Model_Load_000A5532(file, 0, 0, 0, a2);
    }
}

// Loads a record's three model files (the 2nd/3rd only when not loaded yet) with
// the resource manager in load mode 4, then the record's other resources unless
// loading is enabled; always true.
// PON_TEST: args=ptr,int ret=bool poke=0x0030FDE8:{0|0x4E000000|0x4E000000} poke=0x4E000074:{0|1}
// PON_TEST: poke=0x40000148:{0|0x4C000000} poke=0x4000014C:{0|0x4C100000} poke=0x40000150:{0|0x4C200000}
// PON_TEST: poke=0x4C100040:{0|1} poke=0x4C200040:{0|1} poke=0x002EEC64:{0|1}
PON_FUNC(0x000ABAAD) u8 ActorHeader_LoadModels(SX2ActorHeader* header, s32) {
    s32 savedMode = -1;
    if (g_actorResources_0030FDE8 != NULL && g_actorResources_0030FDE8->m_74 != 0) {
        savedMode = g_actorResources_0030FDE8->m_loadMode;
        g_actorResources_0030FDE8->m_loadMode = 4;
    }
    SX2ActorModelFile* file = header->m_model2;
    if (file != NULL && file->m_model == NULL)
        ActorModel_Load(file, &file->m_model);
    file = header->m_model3;
    if (file != NULL && file->m_model == NULL)
        ActorModel_Load(file, &file->m_model);
    if (header->m_model != NULL)
        ActorModel_Load(header->m_model, &header->m_model->m_model);
    if (g_actorLoadEnabled_002EEC64 == 0)
        Header_LoadResources_0014DD0F(header, 0);
    if (g_actorResources_0030FDE8 != NULL && g_actorResources_0030FDE8->m_74 != 0)
        g_actorResources_0030FDE8->m_loadMode = savedMode;
    return 1;
}

// PON_TEST: args={0|0x40000100} ret=void poke=0x40000140:{0|0x4C000000} poke=0x40000144:{3|0x13}
// PON_TEST: poke=0x40000100:{0x6D2E6C61|0x73636D2E} poke=0x40000104:{0x0073636D|0|0x73636400}
PON_FUNC(0x000ABB55) void ActorModel_Free(SX2ActorModelFile* file) {
    if (file != NULL) {
        file->m_flags &= ~3u;
        u8 dcs = 0;
        if (strstr(file->m_name, ".dcs") != NULL)
            dcs = 1;
        if (file->m_model != NULL)
            Model_Free_000A5501(file->m_model, dcs);
        file->m_model = NULL;
    }
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x000ABB96) void ActorHeader_FreeModels(SX2ActorHeader* header) {
    Header_FreeResources_0014A8F5(header);
    ActorModel_Free(header->m_model);
    ActorModel_Free(header->m_model2);
    ActorModel_Free(header->m_model3);
}

// The actor with entity id `id`.
// PON_TEST: args={5|6|7} ret=ptr poke=0x002EEC54:{0|0x4D000000|0x4D000000} poke=0x4D00014C:{0|0x4C000000}
// PON_TEST: poke=0x4C00014C:{5|6} poke=0x4C000080:{0|0x4C000100} poke=0x4C00024C:6 poke=0x4C000180:0
PON_FUNC(0x000ABBBE) SX2Actor* Actor_FindById(s32 id) {
    if (g_actorGamePointers_002EEC54 == NULL)
        return NULL;
    for (SX2Actor* a = g_actorGamePointers_002EEC54->m_actors; a != NULL; a = a->m_next) {
        if (a->m_id == id)
            return a;
    }
    return NULL;
}

// Starts a flight "tie-up" (gamepointers +0x444) with the player unless one runs.
// PON_TEST: args=int ret=void poke=0x002EEC54:0x4D000000 poke=0x4D000570:{0|1|0} poke=0x4D00051C:{0|0x4C000000}
// PON_TEST: poke=0x4D000144:0x4C100000 poke=0x4C0003E8:{0|0x4E000000} poke=0x4C1003E8:{0|0x4E100000}
PON_FUNC(0x000ABBE8) void Actor_StartTieUp(u32 arg) {
    SX2ActorTieUp* t = &g_actorGamePointers_002EEC54->m_tieUp;
    if (t->m_active != 0)
        return;
    t->m_40.x = 0.0f;
    t->m_40.y = 0.0f;
    t->m_40.z = 0.0f;
    t->m_4C.SetIdentity();
    if (t->m_actor == NULL)
        t->m_actor = g_actorGamePointers_002EEC54->m_player;
    t->m_active = arg;
    t->m_110 = -1.0f;
    t->m_164 = -1.0f;
    t->m_flags = 0;
    t->m_130 = 0;
    t->m_174 = 0;
    t->m_178 = 0;
    t->m_17C = 0;
    AI_CreateAimData_00085E89(t->m_actor);
    SX2Actor* actor = t->m_actor;
    if (actor->m_lockStore != NULL) {
        actor->m_lock = actor->m_lockStore;
        t->m_actor->m_lock->m_6C = arg;
    }
}

// ---- bone matrices ----------------------------------------------------------------------------------
// PON_TEST: args=ptr ret=void poke=0x40000280:{0|0x4C000040|0x4C000000} poke=0x40000284:{0x4C000000|0x4C000040} poke=0x002EFB0C:0x7C200000
PON_FUNC(0x000ABCAD) void Actor_FreeMatrices(SX2Actor* actor) {
    if (actor->m_matrixBuffer != NULL) {
        g_pfnFree(actor->m_matrixBuffer < actor->m_matrixBuffer2 ? actor->m_matrixBuffer : actor->m_matrixBuffer2);
        actor->m_matrixBuffer = NULL;
        actor->m_matrixBuffer2 = NULL;
    }
}

// Two sets of bone matrices: per the AI's counts (+0x6EC: [0] when some bone of
// the model has an index >= 0, plus the model's extra count; else [1]), or two
// single matrices for unskinned actors.
// PON_TEST: args=ptr ret=void poke=0x40000280:{0|0|0|0x4C000000} poke=0x40000244:0x4C100000 poke=0x4C100000:{1|1|0}
// PON_TEST: poke=0x4C100048:0x4C200000 poke=0x4C200040:{0|0x4C300000|0x4C300000} poke=0x4C30003C:{0|0x4C400000}
// PON_TEST: poke=0x4C400000:3 poke=0x4C300048:{0|1|3} poke=0x4C300050:0x4C500000 poke=0x4C300054:0x4C500100
// PON_TEST: poke=0x4C300058:0x4C500200 poke=0x4C50002C:{-1|0} poke=0x4C50012C:-1 poke=0x4C50022C:{-1|2}
// PON_TEST: poke=0x40000278:0x4C600000 poke=0x4C6006EC:0x4C700000 poke=0x4C700000:{2|5} poke=0x4C700004:{1|4}
// PON_TEST: poke=0x002EFB00:0x7C100000 stub=0x7C100000:{0x4D000000}
PON_FUNC(0x000ABCE1) void Actor_AllocMatrices(SX2Actor* actor) {
    if (actor->m_matrixBuffer != NULL)
        return;
    SXAlloc_SetThreadHeap(2, 0);
    if (actor->m_header->m_flags & 1) {
        SX2ActorModelData* model = actor->m_header->m_model->m_model;
        u32* counts = actor->m_ai->m_matrixCounts;
        u32 count = counts[0];
        u8 hasBones = 0;
        if (model != NULL) {
            if (model->m_3C != NULL)
                count += *model->m_3C;
            if (model->m_boneCount > 0) {
                s32 n = actor->m_header->m_model->m_model->m_boneCount;
                SX2ActorBone** bone = model->m_bones;
                do {
                    if ((*bone)->m_2C >= 0)
                        hasBones = 1;
                    bone++;
                } while (--n != 0);
            }
            if (hasBones) {
                actor->m_singleMatrixSet = 0;
                goto alloc;
            }
        }
        count = counts[1];
        actor->m_singleMatrixSet = 1;
    alloc:
        Mat4* buffer = (Mat4*)g_pfnAlloc(count << 7, "actormatrices");
        actor->m_matrixBuffer2 = (Mat4*)((u8*)buffer + (count << 6));
        actor->m_matrixBuffer = buffer;
    } else {
        Mat4* buffer = (Mat4*)g_pfnAlloc(0x80, "actormatrices");
        actor->m_matrixBuffer = buffer;
        actor->m_matrixBuffer2 = buffer + 1;
    }
    SXAlloc_SetThreadHeap(-1, 1);
    actor->m_matrices = actor->m_matrixBuffer;
}

// ---- owners ------------------------------------------------------------------------------------------
// Moves an actor (a weapon) between owners: out of the old owner's child list
// (clearing the owner's references to it, taking its zone and position) or out
// of the world lists, then into the new owner's child list (after `after`, else
// at the head) or the world list.
// "own": the actor (0x40000100) in the world list or owned by 0x4C000000 (with
// references), the new owner 0x40100100 / after 0x40200100.
// PON_FIXTURE own: poke=0x002EEC54:0x4D000000 poke=0x4D00014C:{0x40000100|0x4C500000} poke=0x4D000150:{0|0x4C600000|0x40000100}
// PON_FIXTURE own: poke=0x4C600080:{0x40000100|0} poke=0x4C500084:0 poke=0x40000180:{0|0x4C700000} poke=0x40000184:{0|0x4C800000}
// PON_FIXTURE own: poke=0x400004F4:{0|0x4C000000|0x4C000000} poke=0x4C00041C:{0x40000100|0} poke=0x4C000420:{0x40000100|0}
// PON_FIXTURE own: poke=0x4C000424:{0x40000100|0} poke=0x4C000430:{0x40000100|0} poke=0x4C000428:{0x40000100|0}
// PON_FIXTURE own: poke=0x4C00042C:{0x40000100|0} poke=0x40000278:{0|0x4CA00000} poke=0x4CA002E8:float
// PON_FIXTURE own: poke=0x40000194:{-1|0|5} poke=0x40000244:0x4CB00000
// PON_FIXTURE own: poke=0x40200180:{0|0x4C900000}
// PON_TEST: args=ptr,{0|0x40100100},{0|0x40200100} ret=void seeds=128 use=own
PON_FUNC(0x000ABDDA) void Actor_SetOwner(SX2Actor* actor, SX2Actor* owner, SX2Actor* after) {
    if (actor->m_owner == NULL && owner != NULL)
        g_actorGamePointers_002EEC54->m_collisionWorld->RemoveActor(actor);
    SX2Actor* oldOwner = actor->m_owner;
    SX2ActorGamePointers* gp = g_actorGamePointers_002EEC54;
    if (oldOwner != NULL) {
        actor->m_zone = oldOwner->m_zone;
        oldOwner->m_lock = NULL;
        actor->m_owner->m_lock2 = NULL;
        if (actor->m_owner->m_heldLeft == actor) {
            actor->m_owner->m_flags &= ~0x400u;
            actor->m_owner->m_heldLeft = NULL;
        }
        if (actor->m_owner->m_heldRight == actor) {
            actor->m_owner->m_flags &= ~0x400u;
            actor->m_owner->m_heldRight = NULL;
        }
        if (actor->m_owner->m_424 == actor)
            actor->m_owner->m_424 = NULL;
        if (actor->m_owner->m_430 == actor)
            actor->m_owner->m_430 = NULL;
        if (actor->m_owner->m_428 == actor)
            actor->m_owner->m_428 = NULL;
        if (actor->m_owner->m_42C == actor) {
            actor->m_owner->m_42C = NULL;
            actor->m_owner->m_428 = NULL;
        }
        actor->m_zone = actor->m_owner->m_zone;
        if (actor->m_next != NULL)
            actor->m_next->m_prev = actor->m_prev;
        else
            actor->m_owner->m_childTail = actor->m_prev;
        if (actor->m_prev != NULL)
            actor->m_prev->m_next = actor->m_next;
        else
            actor->m_owner->m_childHead = actor->m_next;
        if (actor->m_ai == NULL) {
            actor->m_pos.x = actor->m_world.m[12];
            actor->m_pos.y = actor->m_world.m[13];
            actor->m_pos.z = actor->m_world.m[14];
            actor->m_world.SetIdentity();
            actor->m_world.m[12] = actor->m_pos.x;
            actor->m_world.m[13] = actor->m_pos.y;
            actor->m_world.m[14] = actor->m_pos.z;
        } else {
            Vec3* p = &actor->m_owner->m_pos;
            actor->m_pos.x = p->x;
            actor->m_pos.y = p->y;
            actor->m_pos.z = p->z;
        }
        actor->m_D8.x = actor->m_pos.x;
        actor->m_D8.y = actor->m_pos.y;
        actor->m_D8.z = actor->m_pos.z;
        actor->m_108.x = actor->m_pos.x;
        actor->m_108.y = actor->m_pos.y;
        actor->m_108.z = actor->m_pos.z;
        actor->m_F0.x = actor->m_pos.x;
        actor->m_F0.y = actor->m_pos.y;
        actor->m_F0.z = actor->m_pos.z;
        if (actor->m_ai != NULL) {
            actor->m_F0.y = actor->m_ai->m_height + actor->m_F0.y + 1.1f;
            actor->m_FC.x = actor->m_F0.x;
            actor->m_FC.y = actor->m_F0.y;
            actor->m_FC.z = actor->m_F0.z;
        }
        actor->m_zone = Actor_TraceZone_00044F93(&actor->m_owner->m_D8, &actor->m_F0, actor->m_owner->m_zone, 0);
        if (actor->m_ai == NULL) {
            actor->m_E4.x = actor->m_world.m[12];
            actor->m_E4.y = actor->m_world.m[13];
            actor->m_E4.z = actor->m_world.m[14];
        }
    } else {
        gp->m_actorCount--;
        SX2Actor* prev = actor->m_prev;
        if (prev == NULL && gp->m_actors != actor)
            actor->m_flags |= 8;
        else
            actor->m_flags &= ~8u;
        if (!(actor->m_flags & 8)) {
            if (prev == NULL) {
                SX2Actor* next = actor->m_next;
                gp->m_actors = next;
                next->m_prev = NULL;
            } else {
                prev->m_next = actor->m_next;
            }
            if (actor->m_next != NULL)
                actor->m_next->m_prev = actor->m_prev;
        } else {
            SX2Actor* a = gp->m_actors2;
            SX2Actor* before = NULL;
            if (a != NULL) {
                while (a != actor) {
                    before = a;
                    a = a->m_next;
                    if (a == NULL)
                        break;
                }
            }
            if (before == NULL)
                gp->m_actors2 = actor->m_next;
            else
                before->m_next = actor->m_next;
        }
    }
    actor->m_flags &= 0xE5FF7FF7;
    actor->m_owner = owner;
    if (owner != NULL) {
        if (after != NULL) {
            SX2Actor* next = after->m_next;
            if (next != NULL) {
                actor->m_next = next;
                next->m_prev = actor;
            } else {
                actor->m_next = NULL;
                owner->m_childTail = actor;
            }
            after->m_next = actor;
            actor->m_prev = after;
        } else {
            actor->m_next = owner->m_childHead;
            actor->m_prev = NULL;
            if (owner->m_childHead != NULL)
                owner->m_childHead->m_prev = actor;
            else
                owner->m_childTail = actor;
            owner->m_childHead = actor;
        }
        actor->m_zone = NULL;
    } else {
        if (gp->m_actors != NULL)
            gp->m_actors->m_prev = actor;
        actor->m_next = gp->m_actors;
        actor->m_prev = NULL;
        gp->m_actorCount++;
        gp->m_actors = actor;
    }
    if (owner != NULL)
        Actor_UpdateInventory(owner);
    if (oldOwner != NULL) {
        Actor_UpdateInventory(oldOwner);
        if (actor->m_owner == NULL && actor->m_94 != -1)
            Actor_RegisterProjectile_00049BDA(actor, actor->m_header->m_type);
    }
    if (actor->m_94 > 0)
        actor->m_94 = 100;
    actor->m_4AC = 0;
    actor->m_4B0 = 0;
    actor->m_4B4 = 0;
    actor->m_4B8 = 0;
    actor->m_floorFlags = 0;
    actor->m_floorMaterial2 = 0;
}

// ---- inventory and weapons ---------------------------------------------------------------------------
// Sends event 0x23 to the AI, re-equips, and drops every item of the four
// slots except category 0x1E.
// PON_TEST: args=ptr ret=void poke=0x40000278:0x4C000000 poke=0x4C0005F0:0x0004BE19 poke=0x40000540:0x4C100000
// PON_TEST: stub=0x0003B089:{0|0x4C200000|0x4C300000} poke=0x4C200144:0x4C400000 poke=0x4C300144:0x4C500000
// PON_TEST: poke=0x4C400028:{0x1E|3} poke=0x4C500028:{3|0x1E} stub=0x0004BE19:f{0}
PON_FUNC(0x000AC248) void Actor_PurgeInventory(SX2Actor* actor) {
    SX2ActorAI* ai = actor->m_ai;
    SX2ActorInventory* inventory = actor->m_inventory;
    ai->m_event(0x23, ai, 0);
    Actor_Holster(actor, 0);
    for (s32 slot = 0; slot < 4; slot++) {
        SX2Actor* item = inventory->GetItem(NULL, slot, 1);
        if (item != NULL && item->m_header->m_category != 0x1E)
            inventory->RemoveItem(actor, item, 0, 1, 0);
    }
}

// Per category: bullets get a "bulletFX", weapons a "weaponFX" (aim data
// created, stats set up, ammo and the counters initialised).
// PON_TEST: args=ptr ret=void seeds=128 poke=0x40000244:0x4C000000
// PON_TEST: poke=0x4C000028:{0xF|0x12|0x1C|0x1D|3|0x13|0x14|0xD|0x17|0x18|0x19|0x11|1|2|5|0} poke=0x4C00002C:{0xB2|0xB7|0xB0|7}
// PON_TEST: poke=0x002EFB00:0x7C100000 stub=0x7C100000:{0x4D000000|0x4D100000}
// PON_TEST: poke=0x4D00012C:{0|0x4D200000} poke=0x4D100128:{0|0x4D300000} poke=0x4D10012C:{0|0x4D400000}
// PON_TEST: poke=0x4D000128:{0x4D300000|0} poke=0x4D30002C:7 poke=0x4D300030:9 poke=0x4D3000CC:12 poke=0x4D200024:5 poke=0x4D400024:6
// PON_TEST: stub=0x0004994A:{0|1|0x100} out=0x00049EA1:**0x4000053C@0x12C:{0|0x4D200000|0x4D200000}
// PON_TEST: out=0x00049EA1:**0x4000053C@0x128:{0x4D300000|0x4D300000|0}
PON_FUNC(0x000AC2A9) void Actor_CreateWeaponFX(SX2Actor* actor) {
    actor->m_bulletFX = NULL;
    actor->m_weaponFX = NULL;
    s32 category = actor->m_header->m_category;
    if (category == 0xF || category == 0x12) {
        actor->m_bulletFX = (SX2ActorBulletFX*)g_pfnAlloc(0x74, "bulletFX");
        memset(actor->m_bulletFX, 0, 0x74);
        actor->m_bulletFX->m_10 = -1;
    }
    category = actor->m_header->m_category;
    if (category == 0x1C || category == 0x1D || category == 3) {
        actor->m_weaponFX = (SX2ActorWeaponFX*)g_pfnAlloc(0x17C, "weaponFX");
        AI_CreateAimData_00085E89(actor);
        memset(actor->m_weaponFX, 0, 0x17C);
        actor->m_weaponFX->m_effects[0] = -1;
    }
    SX2ActorHeader* header = actor->m_header;
    category = header->m_category;
    if (category == 0x13 || category == 0x14 || category == 0xD || category == 0x17 || category == 0x18 ||
        category == 0x19 || category == 0x11 || header->m_type == 0xB2 || header->m_type == 0xB7 || category == 1 ||
        category == 2) {
        actor->m_weaponFX = (SX2ActorWeaponFX*)g_pfnAlloc(0x17C, "weaponFX");
        AI_CreateAimData_00085E89(actor);
        memset(actor->m_weaponFX, 0, 0x17C);
        Weapon_SetupStats_00049EA1(actor, NULL, NULL);
        if (actor->m_weaponFX->m_grenadeStats != NULL) {
            if (Weapon_IsThrowable_0004994A(actor->m_header->m_type) && actor->m_header->m_type != 0xB0)
                actor->m_weaponFX->m_weaponStats->m_2C = 3;
            else
                actor->m_weaponFX->m_weaponStats->m_2C = 1;
            actor->m_weaponFX->m_9E = (s16)actor->m_weaponFX->m_weaponStats->m_2C;
            actor->m_weaponFX->m_weaponStats->m_30 = actor->m_weaponFX->m_grenadeStats->m_24;
        }
        SX2ActorWeaponFX* fx = actor->m_weaponFX;
        if (fx->m_weaponStats != NULL) {
            fx->m_126 = fx->m_weaponStats->m_CC;
            actor->m_weaponFX->m_9E = (s16)actor->m_weaponFX->m_weaponStats->m_2C;
            actor->m_weaponFX->m_ammo = (s16)actor->m_weaponFX->m_weaponStats->m_30;
        }
        actor->m_weaponFX->m_0C = -1;
        actor->m_weaponFX->m_0E = -1;
        actor->m_weaponFX->m_4A = -1;
        actor->m_weaponFX->m_4C = -1;
        actor->m_weaponFX->m_4E = -1;
        actor->m_weaponFX->m_50 = -1;
        actor->m_weaponFX->m_5E = -1;
        actor->m_weaponFX->m_54 = -1;
        actor->m_weaponFX->m_56 = -1;
        actor->m_weaponFX->m_58 = -1;
        actor->m_weaponFX->m_5A = -1;
        actor->m_weaponFX->m_60 = -1;
        actor->m_weaponFX->m_effects[0] = -1;
        actor->m_weaponFX->m_5C = -1;
        actor->m_weaponFX->m_A0 = -1.0f;
        actor->m_weaponFX->m_11C = 0;
        actor->m_weaponFX->m_11E = 1;
        actor->m_weaponFX->m_120 = 1;
    }
}

// Sets an action and, with `start`, starts it at once.
// PON_TEST: args=ptr,int,{0|1|0x100} ret=void poke=0x40000278:{0|0x4C000000|0x4C000000}
PON_FUNC(0x000AC56D) void Actor_SetActionStart(SX2Actor* actor, s32 action, u8 start) {
    if (actor->m_ai != NULL) {
        actor->m_ai->SetAction(action, -1, 1, 0);
        if (start)
            actor->m_ai->StartAction();
    }
}

// PON_TEST: args=ptr,int,int ret=bool poke=0x40000278:{0|0x4C000000|0x4C000000} stub=0x0008000B:{0|1|0x100}
PON_FUNC(0x000AC5A0) u8 Actor_PlayAction(SX2Actor* actor, s32 a2, s32 a3) {
    if (actor->m_ai == NULL)
        return 0;
    return actor->m_ai->PlayAction(a2, 1, a3, 1);
}

// PON_TEST: args=ptr,int,int ret=bool stub=0x0008016C:{0|1|0x100}
PON_FUNC(0x000AC5C3) u8 Actor_SetAction(SX2Actor* actor, s32 action, s32 flag) {
    return actor->m_ai->SetAction(action, -1, 1, flag);
}

// ---- position -------------------------------------------------------------------------------------
// Moves an actor with AI and everything that moves with it (inline in the original).
static __forceinline void Actor_MoveBy(SX2Actor* actor, f32 dx, f32 dy, f32 dz) {
    SX2ActorAI* ai = actor->m_ai;
    ai->m_pos.x = ai->m_pos.x + dx;
    ai->m_pos.y = dy + ai->m_pos.y;
    ai->m_pos.z = dz + ai->m_pos.z;
    ai = actor->m_ai;
    ai->m_target.x = ai->m_target.x + dx;
    ai->m_target.y = dy + ai->m_target.y;
    ai->m_target.z = dz + ai->m_target.z;
    ai = actor->m_ai;
    ai->m_30.x = ai->m_30.x + dx;
    ai->m_30.y = dy + ai->m_30.y;
    ai->m_30.z = dz + ai->m_30.z;
    for (s32 i = 0; i < 14; i++) {
        Vec3* v = &actor->m_ai->m_bones[i];
        v->x = v->x + dx;
        v->y = v->y + dy;
        v->z = v->z + dz;
    }
    ai = actor->m_ai;
    ai->m_73C.x = dx + ai->m_73C.x;
    ai->m_73C.y = ai->m_73C.y + dy;
    ai->m_73C.z = ai->m_73C.z + dz;
    actor->m_pos.x = actor->m_pos.x + dx;
    actor->m_pos.y = dy + actor->m_pos.y;
    actor->m_pos.z = dz + actor->m_pos.z;
    actor->m_F0.x = actor->m_F0.x + dx;
    actor->m_F0.y = dy + actor->m_F0.y;
    actor->m_F0.z = dz + actor->m_F0.z;
    actor->m_FC.x = actor->m_F0.x;
    actor->m_FC.y = actor->m_F0.y;
    actor->m_FC.z = actor->m_F0.z;
}

// Moves an actor to (absolute) or by a point. An actor with AI moves its AI
// chain along (forwards, then up the parents unless they move on their own);
// the last actor moved gets the controller update and the clamp.
// "chain": the actor 0x40000100 with AI 0x4C000000, chained to 0x4C100000 (actor 0x4D100000)
// and parent 0x4C200000 (actor 0x4D200000); 0x4D100000/0x4D200000 have AIs 0x4C100000/0x4C200000.
// PON_FIXTURE chain: poke=0x40000278:{0|0x4C000000|0x4C000000} poke=0x40000270:{0|1}
// PON_FIXTURE chain: poke=0x4C000680:{0|0x4C100000} poke=0x4C1005DB:{0|0x40} poke=0x4C10041C:0x4D100000
// PON_FIXTURE chain: poke=0x4D100178:0x4C100000 poke=0x4C100680:0 poke=0x4C000684:{0|0x4C200000}
// PON_FIXTURE chain: poke=0x4C2005DB:{0|0x40|0} poke=0x4C20041C:0x4D200000 poke=0x4D200178:0x4C200000 poke=0x4C200684:0
// PON_TEST: args=ptr,ptr,{0|1|0x100},{0|1},{0|1} ret=void seeds=128 use=chain
PON_FUNC(0x000AC5DF) void Actor_SetPosition(SX2Actor* actor, const Vec3* p, u8 absolute, u8 clamp, u8 controller) {
    if (actor->m_ai == NULL) {
        if (!absolute) {
            actor->m_E4.x = p->x + actor->m_E4.x;
            actor->m_E4.y = p->y + actor->m_E4.y;
            actor->m_E4.z = p->z + actor->m_E4.z;
        } else {
            actor->m_E4.x = p->x;
            actor->m_E4.y = p->y;
            actor->m_E4.z = p->z;
            if (actor->m_170 != NULL) {
                actor->m_pos.x = actor->m_E4.x;
                actor->m_pos.y = actor->m_E4.y;
                actor->m_pos.z = actor->m_E4.z;
                actor->m_world.m[12] = actor->m_E4.x;
                actor->m_world.m[13] = actor->m_E4.y;
                actor->m_world.m[14] = actor->m_E4.z;
            }
        }
    } else {
        f32 dx = p->x;
        f32 dy = p->y;
        f32 dz = p->z;
        if (absolute) {
            SX2ActorAI* ai = actor->m_ai;
            dx = dx - ai->m_pos.x;
            dy = dy - ai->m_pos.y;
            dz = dz - ai->m_pos.z;
        }
        SX2Actor* a = actor;
        for (;;) {
            Actor_MoveBy(a, dx, dy, dz);
            SX2ActorAI* next = a->m_ai->m_chainNext;
            if (next == NULL || (next->m_flags5D8 & 0x40000000))
                break;
            a = next->m_actor;
        }
        a = actor;
        for (;;) {
            SX2ActorAI* parent = a->m_ai->m_chainParent;
            if (parent == NULL || (parent->m_flags5D8 & 0x40000000))
                break;
            a = parent->m_actor;
            Actor_MoveBy(a, dx, dy, dz);
        }
        actor = a;
        if (controller)
            actor->m_controller->SetPositionFromActor();
    }
    if (clamp)
        ClampMin3_00056D97(actor->m_ai->m_608);
}

// Turns an actor to a heading (degrees; `absolute`: minus its current heading).
// Actors with AI turn through it and take its matrix; others get a y rotation
// (replacing the matrix, or applied to its 3x3 part keeping the position).
// PON_TEST: args=ptr,float,{0|1|0x100},{0|1} ret=void poke=0x40000278:{0|0x4C000000|0x4C000000}
// PON_TEST: stub=0x000680A4:f{0|45.5|-90.25|1e-3} execute=0x0011187B,0x0011132E deref=0x001101ED:0:12
// PON_TEST: deref=0x001101ED:0@0x10:12 deref=0x001101ED:0@0x20:12 deref=0x001101ED:0@0x30:12
PON_FUNC(0x000ACA6C) void Actor_SetHeading(SX2Actor* actor, f32 degrees, u8 absolute, u8 clamp) {
    SX2ActorAI* ai = actor->m_ai;
    if (ai != NULL) {
        if (absolute)
            degrees = (f32)((x87)degrees - Vec3_HeadingXDegrees_000680A4((const Mat4*)&ai->m_000[0x40]));
        SkAI_TurnDegrees_0006ACDD(actor->m_ai, degrees);
        actor->m_world = *(Mat4*)&actor->m_ai->m_000[0x40];
    } else {
        f32 radians = degrees * 0.0174532924f;
        if (absolute) {
            Mat4_RotationY_0011187B(radians, &actor->m_world);
        } else {
            Mat4 rotation;
            Mat4_RotationY_0011187B(radians, &rotation);
            Mat4 m;
            Mat4_Multiply3x3_0011132E(&rotation, &actor->m_world, &m);
            m.m[12] = actor->m_world.m[12];
            m.m[13] = actor->m_world.m[13];
            m.m[14] = actor->m_world.m[14];
            actor->m_world = m;
        }
    }
    if (clamp)
        ClampMin3_00056D97(actor->m_ai->m_608);
}

// The actor's frame input; with `update` the pad is read first (and a debug
// hold sets button 0x800000 for some seconds after the player pressed
// 0x40000). Actors whose aiheader byte +0xB1 has 0x80 get no buttons.
PON_DATA(0x00307120) s32 g_actorPadHold = 0;
extern s32 g_actorPadHoldEnable_002D4B14;
PON_REF(0x002D4B14, &g_actorPadHoldEnable_002D4B14);
// PON_TEST: args=ptr,{0|1|0},{0|1|1} ret=void poke=0x002EF594:0x4D000000 poke=0x4D000298:{1|0} poke=0x4D00029C:{2|0}
// PON_TEST: poke=0x002D4B14:{0|1|1} poke=0x002EEC54:0x4D100000 poke=0x4D100244:0x4C000000 poke=0x4C0000A2:{0|4}
// PON_TEST: poke=0x00307120:{0|3|0} poke=0x4000026C:0x4C100000 poke=0x4C1000B1:{0|0x80|0}
// PON_TEST: poke=0x40000244:0x4C200000 poke=0x4C20002C:{0xB2|0|1} poke=0x40000520:{0|0x4C300000}
// PON_TEST: poke=0x4C300244:0x4C400000 poke=0x4C400000:{0|4} poke=0x002EED72:{0|4} poke=0x002EEEA6:{4|0}
PON_FUNC(0x000ACB4C) void Actor_UpdatePad(SX2Actor* actor, s32 pad, s32 update) {
    if (update != 0) {
        SX2Game_UpdatePadInput_00040C5A(actor, pad);
        if (g_actorDebugSettings_002EF594->m_298 == 1 && g_actorPadHoldEnable_002D4B14 != 0) {
            SX2Actor* player = g_actorGamePointers_002EEC54->m_player;
            s32 hold;
            if (((u8*)&player->m_buttons)[2] & 4) {
                hold = g_actorDebugSettings_002EF594->m_29C * 30;
                g_actorPadHold = hold;
            } else {
                hold = g_actorPadHold;
            }
            if (hold != 0) {
                if (player != NULL)
                    ((u8*)&g_actorPadInput_002EED68[pad].m_buttons)[2] |= 0x80;
                g_actorPadHold = hold - 1;
            }
        }
    }
    actor->m_prevButtons = actor->m_buttons;
    if (((u8*)actor->m_aiHeader)[0xB1] & 0x80) {
        actor->m_buttons = 0;
        u32 w = g_actorPadInput_002EED68[pad].m_04;
        actor->m_pad = NULL;
        actor->m_B0 = 0;
        actor->m_B8 = 0;
        actor->m_B4 = 0;
        actor->m_BC = 0;
        actor->m_C0 = 0;
        actor->m_C4 = 0;
        actor->m_padAC = w;
    } else {
        SX2ActorPadInput* in = &g_actorPadInput_002EED68[pad];
        u32 buttons = in->m_buttons;
        actor->m_buttons = buttons;
        if (actor->m_header->m_type == 0xB2) {
            actor->m_buttons = buttons & ~0x01000000u;
        } else {
            SX2Actor* weapon = actor->m_heldRight;
            if (!(weapon != NULL && (weapon->m_header->m_flags & 4)) && (in->m_0A & 4))
                actor->m_buttons = buttons & ~0x40000u;
        }
        u32 w = in->m_04;
        actor->m_pad = in;
        actor->m_padAC = w;
    }
}

// The world matrix becomes the first matrix of the current set (the camera matrix,
// passed by 0x000AF5B3, is not used).
// PON_TEST: args=ptr,ptr ret=void poke=0x4000027C:0x4C000000
PON_FUNC(0x000ACC8C) void Actor_StoreWorldMatrix(SX2Actor* actor, const Mat4* camera) {
    memcpy((void*)actor->m_matrices, (const void*)&actor->m_world, sizeof(Mat4));
}

// ---- draw sort lists ---------------------------------------------------------------------------------
// A list of 16-byte items {key, data, same-key chain, next} sorted by key.
struct SX2SortItem {
    u32 m_key;
    void* m_data;
    SX2SortItem* m_same;
    SX2SortItem* m_next;
};
struct SX2SortList {
    s32 m_count;               // 0x00
    s32 m_capacity;            // 0x04
    SX2SortItem* m_items;      // 0x08
    SX2SortItem* m_free;       // 0x0C: next free item
    SX2SortItem* m_head;       // 0x10
};
PON_SIZE(SX2SortList, 0x14);

// PON_TEST: args={0|4|100} ret=ptr poke=0x002EFB00:0x7C100000 stub=0x7C100000:{0x4C000000|0x4C100000}
PON_FUNC(0x000ACCA5) SX2SortList* SX2SortList_Create(s32 capacity) {
    SX2SortList* list = (SX2SortList*)g_pfnAlloc(0x14, "sortheader");
    memset(list, 0, 0x14);
    SX2SortItem* items = (SX2SortItem*)g_pfnAlloc(capacity << 4, "sortitems");
    list->m_capacity = capacity;
    list->m_items = items;
    return list;
}

PON_DATA(0x003069EC) SX2SortList* g_sx2SortList = NULL;
// PON_TEST: ret=void poke=0x003069EC:{0|0x4C000000} poke=0x4C000008:{0|0x4C100000} poke=0x002EFB0C:0x7C200000
PON_FUNC(0x000ACCE3) void SX2SortList_FreeGlobal() {
    SX2SortList* list = g_sx2SortList;
    if (list != NULL) {
        if (list->m_items != NULL)
            g_pfnFree(list->m_items);
        g_pfnFree(list);
    }
    g_sx2SortList = NULL;
}

// Inserts at the place of an item with the same key (chaining it), else at the
// head, or with `append` after the last item.
// PON_TEST: args=ptr,ptr,{5|6|7},{0|1|0x100} ret=void poke=0x40000100:{0|1|2} poke=0x4000010C:0x4C000000
// PON_TEST: poke=0x40000110:{0|0x4C100000|0x4C100000} poke=0x4C100000:{5|6} poke=0x4C10000C:{0|0x4C200000}
// PON_TEST: poke=0x4C200000:{6|7} poke=0x4C20000C:0
PON_FUNC(0x000ACD0E) void SX2SortList_Insert(SX2SortList* list, void* data, u32 key, u8 append) {
    SX2SortItem* item = list->m_free;
    item->m_data = data;
    item->m_key = key;
    SX2SortItem* head = list->m_head;
    SX2SortItem* prev = NULL;
    SX2SortItem* cur = head;
    while (cur != NULL) {
        if (cur->m_key == key)
            break;
        prev = cur;
        cur = cur->m_next;
    }
    if (cur != NULL) {
        item->m_same = cur;
        item->m_next = cur->m_next;
        if (prev != NULL)
            prev->m_next = item;
        else
            list->m_head = item;
    } else if (list->m_count == 0) {
        list->m_head = item;
        item->m_next = NULL;
        item->m_same = NULL;
    } else if (append) {
        prev->m_next = item;
        item->m_next = NULL;
        item->m_same = NULL;
    } else {
        item->m_next = head;
        list->m_head = item;
        item->m_same = NULL;
    }
    list->m_free++;
    list->m_count++;
}

// Adds an actor (keyed by its model) and, with the debug switch, its visible
// children; returns the number added.
// PON_TEST: args=ptr,ptr ret=int poke=0x40100244:0x4C000000 poke=0x4C000028:{1|0xD|0x11|0x17|0x18|0x19|5}
// PON_TEST: poke=0x002EF594:0x4D000000 poke=0x4D00012C:{0|1|1} poke=0x401004EC:{0|0x4C100000}
// PON_TEST: poke=0x4C100088:{0|4} poke=0x4C100244:0x4C200000 poke=0x4C200048:0x4C300000 poke=0x4C300040:{0|1}
// PON_TEST: poke=0x4C100080:{0|0x4C400000} poke=0x4C400088:0 poke=0x4C400244:0x4C200000 poke=0x4C400080:0
PON_FUNC(0x000ACD85) s32 SX2SortList_AddActor(SX2SortList* list, SX2Actor* actor) {
    s32 count = 0;
    u8 append = 0;
    s32 category = actor->m_header->m_category;
    if (category == 1 || category == 0xD || category == 0x11 || category == 0x17 || category == 0x18 ||
        category == 0x19)
        append = 1;
    SX2SortList_Insert(list, actor, (u32)actor->m_header->m_model, append);
    if (g_actorDebugSettings_002EF594->m_12C != 0) {
        for (SX2Actor* child = actor->m_childHead; child != NULL; child = child->m_next) {
            if (!(child->m_flags & 4) && child->m_header->m_model->m_model != NULL) {
                SX2SortList_Insert(list, child, (u32)child->m_header->m_model, 1);
                count++;
            }
        }
    }
    return count + 1;
}

// ---- particle effects ---------------------------------------------------------------------------------
// Stops the emitters attached to `owner`: with an emitter type, the one of that
// type and id; else the one with that id, or all of them for id -1.
// "emitters": three emitters 0x4C000000/100/200 linked through +0x170.
// PON_FIXTURE emitters: poke=0x0030F894:0x4D000000 stub=0x001305F3:{0|0x4C000000|0x4C000000|0x4C000000}
// PON_FIXTURE emitters: poke=0x4C000170:0x4C000100 poke=0x4C000270:0x4C000200 poke=0x4C000370:0
// PON_FIXTURE emitters: poke=0x4C000180:{7|8} poke=0x4C000280:7 poke=0x4C000380:{7|9}
// PON_FIXTURE emitters: poke=0x4C0002AA:{0|3} poke=0x4C0003AA:3 poke=0x4C0004AA:{3|0xFFFF}
// PON_FIXTURE emitters: poke=0x4C000114:0x4C800000 poke=0x4C000214:0x4C800100 poke=0x4C000314:0x4C800000
// PON_FIXTURE emitters: poke=0x4C8001D6:{2|5} poke=0x4C8002D6:{5|2}
// PON_TEST: args={0|7|8},{-1|0|3},{-1|-1|2|5} ret=void use=emitters
PON_FUNC(0x000ACE20) void Actor_StopEffects(void* owner, s32 id, s32 type) {
    if (owner == NULL)
        return;
    SX2ActorEmitter* e = g_actorParticleEffect_0030F894->FirstEmitter();
    while (e != NULL) {
        SX2ActorEmitter* next = e->m_next;
        if (e->m_owner == owner) {
            if (type != -1) {
                if (e->m_def->m_1D6 == type && e->m_id == id) {
                    e->m_owner = NULL;
                    e->m_id = -1;
                    e->Stop(1);
                    return;
                }
            } else if (id == -1 || e->m_id == id) {
                e->m_owner = NULL;
                e->m_id = -1;
                e->Stop(1);
                if (id != -1)
                    return;
            }
        }
        e = next;
    }
}

// ---- triggers ------------------------------------------------------------------------------------------
// Tests the actor (categories 0xA and 0x1A) against its zone's triggers: spheres,
// boxes (6 planes) and planes (crossed since the last frame, 4 side planes),
// optionally only when facing along the trigger's direction. A hit marks the
// trigger (and the actor's button 0x8000000 / byte +0xA3); inside triggers run
// their routine and the player's interaction.
// "triggers": two trigger records at 0x4C000000 (zone 0x4D000000), the actor's
// AI 0x4E000000, positions and radius chosen per seed.
// PON_FIXTURE triggers: poke=0x40000244:0x4E100000 poke=0x4E100028:{0xA|0x1A|0xA|3} poke=0x40000278:0x4E000000
// PON_FIXTURE triggers: poke=0x4E0005D4:{0|0x200} poke=0x400002A0:{0x4D000000|0x4D000000|0}
// PON_FIXTURE triggers: poke=0x4D000034:{2|1|0} poke=0x4D00006C:{0x4C000000|0x4C000000|0}
// PON_FIXTURE triggers: poke=0x400001CC:float poke=0x400001D0:float poke=0x400001D4:float
// PON_FIXTURE triggers: poke=0x400001F0:{0|0x3F800000|0x40400000} poke=0x400001F4:{0|0x3F800000|0x40000000}
// PON_FIXTURE triggers: poke=0x400001F8:{0|0xBF800000|0x40000000} poke=0x400002AC:{0x3F800000|0x40000000|0}
// PON_FIXTURE triggers: poke=0x400001D8:{0|0x40400000} poke=0x400001DC:{0|0xC0000000|0x40800000} poke=0x400001E0:{0|0x3F800000}
// PON_FIXTURE triggers: poke=0x40000148:float poke=0x40000158:float poke=0x40000168:float
// PON_FIXTURE triggers: poke=0x4C000030:{0x1|0x2|0x4|0x14|0x12|0x804|0x844|0x11|0x1C001|0x1C801|0x40000000|0x200|0x400002|0x40001|0x440001|0x440002|0x44004|0x804|0x804|0x814}
// PON_FIXTURE triggers: poke=0x4C000064:{0xE|0|0xE} poke=0x4C000066:{0|1|2|0x100} poke=0x4C000076:{0|1}
// PON_FIXTURE triggers: poke=0x4C000038:{0|0x3F800000} poke=0x4C00003C:{0x3F800000|0} poke=0x4C000040:{0|0xBF800000}
// PON_FIXTURE triggers: poke=0x4C000044:{0|0xBF800000|0x3F800000} poke=0x4C000048:float poke=0x4C00004C:float poke=0x4C000050:float
// PON_FIXTURE triggers: poke=0x4C000054:{0x40000000|0x40A00000|0x3F800000} poke=0x4C00005C:0x4C100000
// PON_FIXTURE triggers: poke=0x4C0000B8:{0x2|0x4|0x1|0x14} poke=0x4C0000EC:{0x3F800000|0x40000000} poke=0x4C0000E4:0x4C100000 poke=0x4C0000EE:0
// PON_FIXTURE triggers: poke=0x4C100000:{0|0|0x3F800000} poke=0x4C100004:0 poke=0x4C100008:0 poke=0x4C10000C:{0xC0000000|0xC1200000|0xC1200000|0x3F800000|0xC1200000|0x40400000} poke=0x4C100010:0 poke=0x4C100014:0
// PON_FIXTURE triggers: poke=0x4C100018:0 poke=0x4C10001C:{0xC0000000|0xC1200000|0xC1200000|0x3F800000|0xC1200000|0x40400000} poke=0x4C100020:0 poke=0x4C100024:0 poke=0x4C100028:0 poke=0x4C10002C:{0xC0000000|0xC1200000|0xC1200000|0x3F800000|0xC1200000|0x40400000}
// PON_FIXTURE triggers: poke=0x4C100030:0 poke=0x4C100034:0 poke=0x4C100038:0 poke=0x4C10003C:{0xC0000000|0xC1200000|0xC1200000|0x3F800000|0xC1200000|0x40400000} poke=0x4C100040:0 poke=0x4C100044:0
// PON_FIXTURE triggers: poke=0x4C100048:0 poke=0x4C10004C:{0xC0000000|0xC1200000|0xC1200000|0x3F800000|0xC1200000|0x40400000} poke=0x4C100050:0 poke=0x4C100054:0 poke=0x4C100058:0 poke=0x4C10005C:{0xC0000000|0xC1200000|0xC1200000|0x3F800000|0xC1200000|0x40400000}
// PON_FIXTURE triggers: poke=0x002EEC54:0x4D100000 poke=0x4D100144:{0x40000100|0} poke=0x4D1001A0:{0|1|2} poke=0x4D1001A4:0x4D200000
// PON_FIXTURE triggers: poke=0x4D200000:0x000ABA1B poke=0x4D200004:0x000ABA1B execute=0x0011319D
// PON_TEST: args=ptr ret=void seeds=1024 use=triggers
PON_FUNC(0x000ACEC0) void Actor_TestTriggers(SX2Actor* actor) {
    s32 category = actor->m_header->m_category;
    if (category != 0xA && category != 0x1A)
        return;
    if (actor->m_ai != NULL)
        ((u8*)&actor->m_ai->m_flags5D8)[3] &= ~2;
    SX2ActorZone* zone = actor->m_zone;
    if (zone == NULL)
        return;
    Vec3* at = (actor->m_ai->m_flags5D4 & 0x400200) ? &actor->m_pos : &actor->m_F0;
    Vec3 p;
    p.x = at->x;
    p.y = at->y;
    p.z = at->z;
    s32 count = zone->m_triggerCount;
    if (count == 0)
        return;
    SX2ActorTrigger* t = zone->m_triggers;
    if (t == NULL || count <= 0)
        return;
    do {
        *(u16*)&t->m_flags &= 0xEFBF;
        u32 flags = t->m_flags;
        if (flags & 0x40000000)
            return;
        if (flags & 0x200)
            goto next;
        if ((flags & 0x400000) && t->m_type == 0xC)
            goto next;
        if ((flags & 0x1C000) && !(flags & 0x100)) {
            f32 facing = (t->m_dir.y * actor->m_world.m[6] + t->m_dir.x * actor->m_world.m[2]) -
                         t->m_dir.z * actor->m_world.m[10];
            if (flags & 0x800)
                facing = (f32)fabs((double)facing);
            if (0.9f > facing)
                goto next;
        }
        flags = t->m_flags;
        switch (flags & 0xF) {
        case 1: {
            Vec3 d;
            Vec3_SubTo_Actor_0011319D(&d, &p, (const Vec3*)&t->m_plane);
            f32 distSq = (d.z * d.z + d.y * d.y) + d.x * d.x;
            flags = t->m_flags;
            u32 grow = flags & 0x10;
            f32 r = grow ? actor->m_radius + t->m_radius : t->m_radius - actor->m_radius;
            if (r * r > distSq) {
                flags |= 0x800440;
                t->m_flags = flags;
                if (actor != g_actorGamePointers_002EEC54->m_player)
                    goto hit;
                flags |= 0x1000000;
                goto store;
            }
            if (t->m_type != 0xE)
                break;
            r = t->m_radius * 2.0f;
            r = grow ? r + actor->m_radius : r - actor->m_radius;
            if (!(r * r > distSq))
                break;
            goto near;
        }
        case 2: {
            u32 grow = flags & 0x10;
            f32 side = grow ? actor->m_radius : 0.0f - actor->m_radius;
            Plane* planes = t->m_planes;
            Plane* pl = planes;
            for (s32 i = 6; i > 0; i--, pl++) {
                if ((pl->n.z * p.z + pl->n.y * p.y) + pl->n.x * p.x + pl->d > side)
                    goto outside;
            }
            flags |= 0x800440;
            t->m_flags = flags;
            if (actor == g_actorGamePointers_002EEC54->m_player)
                t->m_flags = flags | 0x1000000;
            ((u8*)&actor->m_buttons)[3] |= 8;
            break;
        outside:
            if (t->m_type != 0xE)
                break;
            side = grow ? actor->m_radius * 4.0f : actor->m_radius * -4.0f;
            pl = planes;
            for (s32 i = 6; i > 0; i--, pl++) {
                if ((pl->n.z * p.z + pl->n.y * p.y) + pl->n.x * p.x + pl->d > side)
                    goto inside;
            }
            goto near;
        }
        case 4: {
            f32 side = (flags & 0x10) ? actor->m_radius : 0.0f;
            f32 dist = (t->m_plane.n.x * p.x + t->m_plane.n.z * p.z) + t->m_plane.n.y * p.y + t->m_plane.d;
            if (dist > side) {
                Vec3* last = &actor->m_D8;
                f32 lastDist = ((t->m_plane.n.y * (actor->m_radius + last->y) + t->m_plane.n.z * last->z) +
                                t->m_plane.n.x * last->x) +
                               t->m_plane.d;
                if (!(side > lastDist))
                    break;
                Plane* pl = t->m_planes;
                for (s32 i = 4; i > 0; i--, pl++) {
                    if ((pl->n.z * p.z + pl->n.y * p.y) + pl->n.x * p.x + pl->d > side)
                        goto inside;
                }
                flags |= 0x440;
                goto store;
            }
            if (!(flags & 0x800) || (flags & 0x40))
                break;
            {
                Vec3* last = &actor->m_D8;
                f32 lastDist = ((t->m_plane.n.y * (actor->m_radius + last->y) + t->m_plane.n.z * last->z) +
                                t->m_plane.n.x * last->x) +
                               t->m_plane.d;
                if (!(lastDist > side))
                    break;
                Plane* pl = t->m_planes;
                for (s32 i = 4; i > 0; i--, pl++) {
                    if ((pl->n.z * p.z + pl->n.y * p.y) + pl->n.x * p.x + pl->d > side)
                        goto inside;
                }
                flags |= 0x1440;
                goto store;
            }
        }
        }
        goto inside;
    store:
        t->m_flags = flags;
    hit:
        actor->m_buttons |= 0x8000000;
        goto inside;
    near:
        flags |= 0x800000;
        t->m_flags = flags;
        if (actor == g_actorGamePointers_002EEC54->m_player)
            t->m_flags = flags | 0x1000000;
    inside:
        flags = t->m_flags;
        if (flags & 0x40) {
            if (t->m_type != 0 && (flags & 0xC0240) == 0x40040)
                ((u8*)&actor->m_ai->m_flags5D8)[3] |= 2;
            if (((u8*)&t->m_flags)[2] & 0x40) {
                s16 routine = t->m_routine;
                if (routine != 0) {
                    SX2ActorGamePointers* gp = g_actorGamePointers_002EEC54;
                    if (routine <= gp->m_routineCount && routine < 0x100)
                        gp->m_routines[routine - 1](gp, actor, t);
                }
            }
            if (t->m_interact != 0 && actor == g_actorGamePointers_002EEC54->m_player)
                PR_TriggerInteract_0002D387(t);
        }
    next:
        t++;
    } while (--count > 0);
}

// ---- lights ----------------------------------------------------------------------------------------------
// A light of a sector (0x1DC bytes) or a dynamic light.
struct SX2Light {
    u32 m_flags;               // 0x00: 1 on; 0xE kind (2 directional, 4 spot, 8 point); 0x10 shadows;
                               //       0x100 ranged; 0x400 / 0x800 by gamepointers flag 4; 0x4000 shadow
                               //       volume check; 0x20060 lights actors
    s32 m_id;                  // 0x04: shadow lights are unique by it
    Vec3 m_pos;                // 0x08
    u8 m_14[0x20 - 0x14];
    f32 m_fadeStart;           // 0x20
    f32 m_range;               // 0x24
    u8 m_colour[4];            // 0x28
    u8 m_2C[0x30 - 0x2C];
    f32 m_coneInner;           // 0x30: cosines
    f32 m_coneOuter;           // 0x34
    u8 m_38[0xF8 - 0x38];
    Vec3 m_dir;                // 0xF8
    u8 m_104[0x10C - 0x104];
    s32 m_10C;                 // 0x10C: > 0 calls 0x000A5E1C first
    u8 m_110[0x1C4 - 0x110];
    void* m_sector;            // 0x1C4: dynamic lights: NULL or the sector they are in
    SX2Light* m_next;          // 0x1C8: dynamic lights
    u8 m_1CC[0x1DC - 0x1CC];
};
PON_SIZE(SX2Light, 0x1DC);
PON_OFFSET(SX2Light, m_dir, 0xF8);
struct SX2LightSector {
    u8 m_00[0x44];
    s32 m_lightCount;          // 0x44
    u8 m_48[0x64 - 0x48];
    const Plane* m_planes;     // 0x64
    u8 m_68[0x70 - 0x68];
    SX2Light* m_lights;        // 0x70
};
// SX2LightSlot (one slot of a light set-up) is in SX2Actor.h (the actor holds eight at +0x1B8).
struct SX2LightPick {
    SX2Light* m_light;
    u32 m_04;
    f32 m_dist;
};
// The viewport's visible sectors (SXCamera.h's viewport).
struct SX2ActorViewport {
    u8 m_000[0x2D4];
    u8 m_2D4;                  // 0x2D4: cleared when the player is created
    u8 m_2D5[0x2E4 - 0x2D5];
    s32 m_sectorCount;         // 0x2E4
    u8 m_2E8[0x2EC - 0x2E8];
    SX2LightSector* m_sectors[1];  // 0x2EC
};
extern SX2ActorViewport* g_actorViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_actorViewport_002EEC5C);

// Inserts at the first entry farther than `dist` (inline in the original).
static __forceinline s32 SX2LightPick_Find(SX2LightPick* picks, f32 dist) {
    s32 i;
    for (i = 0; i < 4; i++) {
        if (picks[i].m_dist > dist)
            break;
    }
    return i;
}
static __forceinline void SX2LightPick_Insert(SX2LightPick* picks, s32 i, SX2Light* light, f32 dist) {
    if (i < 3) {
        for (s32 k = 3; k > i; k--) {
            picks[k].m_light = picks[k - 1].m_light;
            picks[k].m_04 = picks[k - 1].m_04;
            picks[k].m_dist = picks[k - 1].m_dist;
        }
    }
    picks[i].m_light = light;
    picks[i].m_dist = dist;
}

// Picks the four nearest lights that light actors (and the four nearest shadow
// lights) for a sphere, from one sector or all visible ones and the dynamic
// lights, and fills the set-up's slots: ambient, then directional / spot /
// point lights with their faded colours. Returns 1 + the lights filled.
// PON_FIXTURE lights: poke=0x002EEC54:0x4D000000 poke=0x4D000000:{0|0x10} poke=0x4D0001A8:{0|1|1} poke=0x4D0001AC:{0|0x4C800000|0x4C800000}
// PON_FIXTURE lights: poke=0x002EEC5C:0x4D100000 poke=0x4D1002E4:{0|1|2} poke=0x4D1002EC:0x4E000000 poke=0x4D1002F0:0x4E000000
// PON_FIXTURE lights: poke=0x4E000044:{0|1|2|3|4|5} poke=0x4E000070:0x4C000000 poke=0x4E000064:0x4E100000
// PON_FIXTURE lights: poke=0x4C000000:{0|1|0x31|0x15|0x11|0x109|0x21|0x4011|0x405|0x805|0x103|0x45|0x25|0x65|0x125|0x35} poke=0x4C000004:{1|2}
// PON_FIXTURE lights: poke=0x4C000008:float poke=0x4C00000C:float poke=0x4C000010:float poke=0x4C000020:{0|0x40A00000}
// PON_FIXTURE lights: poke=0x4C000024:{0x41200000|0x42C80000|0x3F800000} poke=0x4C000028:{0|0x80|0xFF} poke=0x4C000029:{0|0x40}
// PON_FIXTURE lights: poke=0x4C00002A:{0|0x10} poke=0x4C000030:{0x3F000000|0x3F7D70A4} poke=0x4C000034:{0|0x3E800000|0xBF800000}
// PON_FIXTURE lights: poke=0x4C0000F8:{0|0x3F800000} poke=0x4C0000FC:{0x3F800000|0} poke=0x4C000100:0 poke=0x4C00010C:{0|1}
// PON_FIXTURE lights: poke=0x4C0001DC:{0x21|0x111|0x31|0x29|0x23|0x4031|0x25|0x135|0x23|0x123|0x129|0x125} poke=0x4C0001E0:{1|3} poke=0x4C0001E4:float poke=0x4C0001E8:float
// PON_FIXTURE lights: poke=0x4C0001EC:float poke=0x4C0001FC:{0|0x40000000} poke=0x4C000200:{0x41200000|0x42C80000|0x3F800000} poke=0x4C000204:{0x80|0xFF00}
// PON_FIXTURE lights: poke=0x4C00020C:0x3F000000 poke=0x4C000210:{0x3E800000|0xBF800000} poke=0x4C0002D4:0x3F800000 poke=0x4C0002D8:0 poke=0x4C0002DC:0
// PON_FIXTURE lights: poke=0x4C0002E8:0 poke=0x4C0003B8:{0x31|0x15|0x29} poke=0x4C0003BC:{2|1} poke=0x4C0003FC:{0x42C80000|0x40000000}
// PON_FIXTURE lights: poke=0x4C000404:{0x80|0} poke=0x4C0004C4:0 poke=0x4C000594:{0x31|0x35} poke=0x4C000598:{4|1} poke=0x4C0005D8:0x42C80000 poke=0x4C000770:{0x11|0x31} poke=0x4C000774:5 poke=0x4C0007B4:0x42C80000 poke=0x4C000604:{0x80|0}
// PON_FIXTURE lights: poke=0x4C800000:{0x11|0x15|0x1|0x29} poke=0x4C800008:float poke=0x4C80000C:float poke=0x4C800010:float
// PON_FIXTURE lights: poke=0x4C800024:{0x41200000|0x3F800000} poke=0x4C8001C4:{0|0x4E000000|0x4F000000} poke=0x4C8001C8:{0|0x4C900000}
// PON_FIXTURE lights: poke=0x4C900000:0x11 poke=0x4C900024:0x42C80000 poke=0x4C9001C4:0 poke=0x4C9001C8:0
// PON_FIXTURE lights: execute=0x0011319D,0x001132C5,0x00113E24,0x00114040 stub=0x001F91A8:f{2|0.5|1.4142135623730951|0|-1}
// PON_FIXTURE lights: stub=0x0004C4B8:{0|1|1} poke=0x40300100:{0x80|0xFF} poke=0x40300101:0x40 poke=0x40300102:0x20 poke=0x40300103:0xFF
// PON_TEST: args={0|0x4E000000|0x4E000000},ptr,float,{0x40200100|0x40200100|0},{1|3|5},{0|0x10|0x20|0x31},{0|0x40300100},{0|1},{0|1|0},{0|1}
// PON_TEST: ret=int seeds=2048 use=lights
PON_FUNC(0x000AD412) s32 SX2Light_Gather(SX2LightSector* sector, const Vec3* pos, f32 radius, SX2LightSlot* setup,
                                         s32 maxLights, u32 mask, const u8* ambient, u8 noColour, u8 noDirectional,
                                         u8 allSectors) {
    SX2ActorGamePointers* gp = g_actorGamePointers_002EEC54;
    SX2LightSlot* shadowSlots = setup + 4;
    u8 found = 0;
    if (setup == NULL)
        return 0;
    if (ambient != NULL) {
        setup->m_colour[0] = (f32)ambient[0];
        setup->m_colour[1] = (f32)ambient[1];
        setup->m_colour[2] = (f32)ambient[2];
        setup->m_colour[3] = (f32)ambient[3];
    } else {
        setup->m_colour[2] = 0.0f;
        setup->m_colour[1] = 0.0f;
        setup->m_colour[0] = 0.0f;
    }
    setup->m_light = NULL;
    setup->m_type = 3;
    for (s32 i = 1; i < 8; i++) {
        setup[i].m_light = NULL;
        setup[i].m_colour[0] = 0.0f;
        setup[i].m_colour[1] = 0.0f;
        setup[i].m_colour[2] = 0.0f;
        setup[i].m_colour[3] = 0.0f;
    }
    SX2LightSlot* slot = setup + 1;
    s32 count = 1;
    if (sector == NULL)
        return count;
    SX2LightPick best[4];
    SX2LightPick shadows[4];
    for (s32 i = 0; i < 4; i++) {
        best[i].m_light = NULL;
        best[i].m_04 = 0;
        best[i].m_dist = 1e14f;
    }
    for (s32 i = 0; i < 4; i++) {
        shadows[i].m_light = NULL;
        shadows[i].m_04 = 0;
        shadows[i].m_dist = 1e14f;
    }
    u8 alternate = (u8)((gp->m_flags >> 4) & 1);
    SX2LightSector** sectors;
    u32 sectorCount;
    SX2LightSector* one;
    if (allSectors) {
        sectorCount = g_actorViewport_002EEC5C->m_sectorCount;
        sectors = g_actorViewport_002EEC5C->m_sectors;
    } else {
        one = sector;
        sectors = &one;
        sectorCount = 1;
    }
    Vec3* d = &slot->m_dir;
    f32 distSq;
    for (; sectorCount != 0; sectorCount--) {
        sector = *sectors++;
        SX2Light* light = sector->m_lights;
        for (s32 n = sector->m_lightCount; n > 0; n--, light++) {
            if (mask != 0 && !(light->m_flags & mask))
                continue;
            if (!(light->m_flags & 1))
                continue;
            if (light->m_10C > 0)
                Void_Actor_Fn_000A5E1C(g_actorGamePointers_002EEC54, light);
            u32 flags = light->m_flags;
            if ((flags & 0x400) && !alternate)
                continue;
            if ((flags & 0x800) && alternate)
                continue;
            Vec3_SubTo_Actor_0011319D(d, pos, &light->m_pos);
            distSq = (f32)Vec3_LengthSq_Actor_001132C5(d);
            flags = light->m_flags;
            if (!(flags & 0x100) || (light->m_range + radius) * (light->m_range + radius) > distSq) {
                if (!noDirectional && (flags & 0xE) == 4 && !(flags & 0x4000)) {
                    x87 inv = (x87)1.0f / (x87)sqrt((double)distSq);
                    d->x = (f32)(inv * (x87)d->x);
                    slot->m_dir.y = (f32)(inv * (x87)slot->m_dir.y);
                    slot->m_dir.z = (f32)(inv * (x87)slot->m_dir.z);
                    x87 dot = Vec3_Dot_Actor_00113E24(d, &light->m_dir);
                    if ((x87)light->m_coneOuter > dot)
                        continue;
                }
                flags = light->m_flags;
                if ((flags & 0x20060) && (light->m_colour[0] != 0 || light->m_colour[1] != 0 || light->m_colour[2] != 0)) {
                    s32 i = SX2LightPick_Find(best, distSq);
                    if (i < 4) {
                        SX2LightPick_Insert(best, i, light, distSq);
                        found = 1;
                    }
                }
            }
            if ((mask & 0x10) && (flags & 0x10)) {
                u32 volume = flags & 0x4000;
                if (!volume && (flags & 0x100) && !((light->m_range + radius) * (light->m_range + radius) > distSq))
                    continue;
                u8 ok = 1;
                if (volume) {
                    Vec4 sphere;
                    sphere.x = light->m_pos.x;
                    sphere.y = light->m_pos.y;
                    sphere.z = light->m_pos.z;
                    sphere.w = light->m_range;
                    if (!Planes_ContainSphere_Actor_0004C4B8(sector->m_planes, &sphere, 6, 0))
                        ok = 0;
                    distSq = (f32)sqrt((double)distSq);
                    if (!ok)
                        continue;
                }
                s32 i = SX2LightPick_Find(shadows, distSq);
                if (i == 4)
                    continue;
                for (s32 j = 0; j < 4; j++) {
                    if (shadows[j].m_light != NULL && shadows[j].m_light->m_id == light->m_id) {
                        ok = 0;
                        break;
                    }
                }
                if (!ok)
                    continue;
                SX2LightPick_Insert(shadows, i, light, distSq);
                found = 1;
            }
        }
    }
    if (gp->m_dynamicLightCount != 0) {
        SX2Light* light = gp->m_dynamicLights;
        SX2Light* nearest = NULL;
        f32 nearestDist = 1e14f;
        u8 any = 0;
        for (; light != NULL; light = light->m_next) {
            if (light->m_sector != NULL && light->m_sector != sector)
                continue;
            Vec3_SubTo_Actor_0011319D(d, pos, &light->m_pos);
            distSq = (f32)Vec3_LengthSq_Actor_001132C5(d);
            f32 dist;
            if ((x87)distSq == (x87)0.0f) {
                d->x = 0.0f;
                slot->m_dir.y = 1.0f;
                slot->m_dir.z = 0.0f;
                dist = 1.0f;
            } else {
                dist = distSq;
            }
            if (!((light->m_range + radius) * (light->m_range + radius) > dist))
                continue;
            if (nearestDist > dist) {
                nearest = light;
                nearestDist = dist;
                found = 1;
                any = 1;
            }
            if ((mask & 0x10) && (light->m_flags & 0x10)) {
                s32 i = SX2LightPick_Find(shadows, dist);
                if (i < 4) {
                    SX2LightPick_Insert(shadows, i, light, dist);
                    found = 1;
                    any = 1;
                }
            }
        }
        if (any) {
            s32 i = SX2LightPick_Find(best, nearestDist);
            if (i < 4) {
                SX2LightPick_Insert(best, i, nearest, nearestDist);
                found = 1;
            }
        }
    }
    if (!found)
        return 1;
    if (!noDirectional) {
        for (s32 k = 0; k < 4; k++, slot++) {
            SX2Light* light = best[k].m_light;
            if (light == NULL) {
                slot->m_type = 0;
                slot->m_dir.z = 0.0f;
                slot->m_dir.y = 0.0f;
                slot->m_dir.x = 0.0f;
                slot->m_colour[2] = 0.0f;
                slot->m_colour[1] = 0.0f;
                slot->m_colour[0] = 0.0f;
            } else {
                Vec3* dir = &slot->m_dir;
                Vec3_SubTo_Actor_0011319D(dir, pos, &light->m_pos);
                slot->m_light = light;
                Vec3_Length_Actor_00114040(dir);
                f32 dist = (dir->x * dir->x + slot->m_dir.y * slot->m_dir.y) + slot->m_dir.z * slot->m_dir.z;
                if (dist == 0.0f)
                    goto unit;
                dist = (f32)sqrt((double)dist);
                if ((x87)dist == (x87)0.0f) {
                unit:
                    dir->x = 0.0f;
                    slot->m_dir.y = 1.0f;
                    slot->m_dir.z = 0.0f;
                    dist = 1.0f;
                }
                slot->m_type = 1;
                if (!noColour) {
                    slot->m_pos.x = light->m_pos.x;
                    slot->m_pos.y = light->m_pos.y;
                    slot->m_pos.z = light->m_pos.z;
                    switch (light->m_flags & 0xE) {
                    case 2:
                        slot->m_type |= 0x10;
                        dir->x = light->m_dir.x;
                        slot->m_dir.y = light->m_dir.y;
                        slot->m_dir.z = light->m_dir.z;
                        goto colour;
                    case 4: {
                        slot->m_type |= 8;
                        f32 inv = 1.0f / dist;
                        dir->x = dir->x * inv;
                        slot->m_dir.y = slot->m_dir.y * inv;
                        slot->m_dir.z = slot->m_dir.z * inv;
                        f32 dot = (f32)Vec3_Dot_Actor_00113E24(dir, &light->m_dir);
                        if (dot > light->m_coneInner) {
                            slot->m_colour[0] = (f32)light->m_colour[0];
                            slot->m_colour[1] = (f32)light->m_colour[1];
                            slot->m_colour[2] = (f32)light->m_colour[2];
                        } else {
                            f32 t = (dot - light->m_coneOuter) / (light->m_coneInner - light->m_coneOuter);
                            if (0.0f > t)
                                t = 0.0f;
                            slot->m_colour[0] = (f32)light->m_colour[0] * t;
                            slot->m_colour[1] = (f32)light->m_colour[1] * t;
                            slot->m_colour[2] = (f32)light->m_colour[2] * t;
                        }
                        break;
                    }
                    case 8: {
                        slot->m_type |= 4;
                        f32 inv = 1.0f / dist;
                        if (0.0f > inv)
                            inv = 0.0f;
                        dir->x = dir->x * inv;
                        slot->m_dir.y = slot->m_dir.y * inv;
                        slot->m_dir.z = slot->m_dir.z * inv;
                    colour:
                        slot->m_colour[0] = (f32)light->m_colour[0];
                        slot->m_colour[1] = (f32)light->m_colour[1];
                        slot->m_colour[2] = (f32)light->m_colour[2];
                        break;
                    }
                    }
                    if ((light->m_flags & 0x100) && dist > light->m_fadeStart) {
                        f32 t = 1.0f - (dist - light->m_fadeStart) / (light->m_range - light->m_fadeStart);
                        if (0.0f > t) {
                            slot->m_colour[0] = 0.0f;
                            slot->m_colour[1] = 0.0f;
                            slot->m_colour[2] = 0.0f;
                        } else {
                            slot->m_colour[0] = slot->m_colour[0] * t;
                            slot->m_colour[1] = slot->m_colour[1] * t;
                            slot->m_colour[2] = slot->m_colour[2] * t;
                        }
                    }
                }
                count++;
            }
            if (count >= maxLights)
                break;
        }
    }
    for (s32 k = 0; k < 4; k++)
        shadowSlots[k].m_light = shadows[k].m_light;
    return count;
}

// ---- actor headers and model files ------------------------------------------------------------------
#define SX2ACTOR_FILE "Z:\\M3\\Code\\Matrix\\Shared\\ActorSystem\\SX2Actor.cpp"

// Finds or adds a model file name (longer than 7 characters) among the first
// *count entries of the work table (inline in the original, three times).
static __forceinline SX2ActorModelFile* SX2ActorModelFile_Intern(SX2ActorModelFile* table, s32* count,
                                                                 const char* name) {
    s32 i = 0;
    SX2ActorModelFile* entry;
    if (*count > 0) {
        entry = table;
        do {
            if (_stricmp(entry->m_name, name) == 0)
                break;
            entry++;
            i++;
        } while (i < *count);
    }
    entry = &table[i];
    if (i == *count) {
        strcpy(entry->m_name, name);
        entry->m_flags = 0;
        entry->m_model = NULL;
        (*count)++;
    }
    return entry;
}

// One model file record per distinct name of the headers' three model names
// ("ModelHeaders"); the headers point into it. Returns the table.
// PON_TEST: args=ptr,ptr,ptr ret=ptr poke=0x40000254:{0|0x4C000000|0x4C000000} poke=0x40000210:{0|1|3}
// PON_TEST: stub=0x00046D5B:{0x4D000000|0x4D800000} poke=0x40100100:{0x6C65646F|0|0x4C45444F} poke=0x40100104:{0x6D2E3130|0x31}
// PON_TEST: poke=0x40100108:0 poke=0x40100140:{0x6C65646F|0} poke=0x40100144:{0x6D2E3130|0x6D2E3230} poke=0x40100148:0
// PON_TEST: poke=0x40100180:{0x6C65646F|0} poke=0x40100184:0x6D2E3230 poke=0x40100188:0
// PON_TEST: poke=0x40100240:{0x6C65646F|0} poke=0x40100244:{0x6D2E3130|0x6D2E3330} poke=0x40100248:0 poke=0x40100280:0
// PON_TEST: poke=0x401002C0:{0x6C65646F|0} poke=0x401002C4:0x6D2E3330 poke=0x401002C8:0
// PON_TEST: poke=0x40100380:0x6C65646F poke=0x40100384:{0x6D2E3130|0x6D2E3430} poke=0x40100388:0 poke=0x401003C0:0 poke=0x40100400:0
PON_FUNC(0x000ADCE8) SX2ActorModelFile* SX2ActorHeaders_BuildModelFiles(SX2ActorGamePointers* gp,
                                                                        SX2ActorHeaderFileRecord* records, s32* count) {
    if (gp->m_headers == NULL)
        return NULL;
    *count = 0;
    SX2ActorModelFile* table = (SX2ActorModelFile*)operator new(0x34BC0, SX2ACTOR_FILE, 0x1776);
    for (s32 i = 0; i < gp->m_headerCount; i++) {
        const char* name = records[i].m_models[0];
        if (name != NULL && strlen(name) > 7)
            gp->m_headers[i].m_model = SX2ActorModelFile_Intern(table, count, name);
        else
            gp->m_headers[i].m_model = NULL;
        name = records[i].m_models[1];
        if (name != NULL && strlen(name) > 7)
            gp->m_headers[i].m_model2 = SX2ActorModelFile_Intern(table, count, name);
        else
            gp->m_headers[i].m_model2 = NULL;
        name = records[i].m_models[2];
        if (name != NULL && strlen(name) > 7)
            gp->m_headers[i].m_model3 = SX2ActorModelFile_Intern(table, count, name);
        else
            gp->m_headers[i].m_model3 = NULL;
    }
    SX2ActorModelFile* files = (SX2ActorModelFile*)operator new(*count * sizeof(SX2ActorModelFile), SX2ACTOR_FILE, 0x17C2);
    Actor_DebugName_00023ECD(files, "ModelHeaders");
    memcpy(files, table, *count * sizeof(SX2ActorModelFile));
    for (s32 i = 0; i < gp->m_headerCount; i++) {
        if (gp->m_headers[i].m_model != NULL)
            *(u8**)&gp->m_headers[i].m_model += (u8*)files - (u8*)table;
        if (gp->m_headers[i].m_model2 != NULL)
            *(u8**)&gp->m_headers[i].m_model2 += (u8*)files - (u8*)table;
        if (gp->m_headers[i].m_model3 != NULL)
            *(u8**)&gp->m_headers[i].m_model3 += (u8*)files - (u8*)table;
    }
    operator delete(table);
    return files;
}

// Loads "common\misc\ActorHeadersV11.Bin" (0x140-byte records) into the
// 0x64-byte "ActorHeaders" records once, then the model file table.
// PON_TEST: args=ptr ret=void poke=0x40000254:{0|0|0x4C000000} stub=0x001572E0:{0x140|0x280|0} stub=0x00046D5B:{0x4D000000}
// PON_TEST: stub=0x001576CD:{0x4C100000} poke=0x4C1000C4:{0x41|0} poke=0x4C1000C5:0 poke=0x4C100204:0x42 poke=0x4C100205:0
// PON_TEST: poke=0x4C1000C0:{0|0xFFFFFFFF|0x7FF1|0x5A5A} poke=0x4C100200:{0x1234|0} poke=0x4D000000:{0|0xFFFFFFFF|0x5A5}
// PON_TEST: poke=0x4D000064:{0|0xFFFFFFFF} poke=0x002EFB0C:0x7C200000
PON_FUNC(0x000ADF9E) void SX2ActorHeaders_Load(SX2ActorGamePointers* gp) {
    if (gp->m_headers != NULL)
        return;
    gp->m_headerCount = File_GetSize_Actor_001572E0("common\\misc\\ActorHeadersV11.Bin", 1) / 0x140;
    gp->m_headers = (SX2ActorHeader*)operator new(gp->m_headerCount * 0x64, SX2ACTOR_FILE, 0x185D);
    Actor_DebugName_00023ECD(gp->m_headers, "ActorHeaders");
    SX2ActorHeaderFileRecord* records =
        (SX2ActorHeaderFileRecord*)File_Load_Actor_001576CD("common\\misc\\ActorHeadersV11.Bin", 1, 0);
    for (s32 i = 0; i < gp->m_headerCount; i++) {
        SX2ActorHeaderFileRecord* r = &records[i];
        strcpy(gp->m_headers[i].m_name, r->m_name);
        u32* flags = &gp->m_headers[i].m_flags;
        *flags ^= (*flags ^ r->m_flags) & 1;
        flags = &gp->m_headers[i].m_flags;
        *flags ^= ((r->m_flags >> 5) ^ *flags) & 0x20;
        flags = &gp->m_headers[i].m_flags;
        *flags ^= ((r->m_flags >> 5) ^ *flags) & 0x40;
        flags = &gp->m_headers[i].m_flags;
        *flags ^= ((r->m_flags >> 3) ^ *flags) & 2;
        flags = &gp->m_headers[i].m_flags;
        *flags ^= ((r->m_flags >> 3) ^ *flags) & 8;
        flags = &gp->m_headers[i].m_flags;
        *flags ^= ((r->m_flags >> 4) ^ *flags) & 0x10;
        flags = &gp->m_headers[i].m_flags;
        *flags ^= ((r->m_flags >> 3) ^ *flags) & 4;
        flags = &gp->m_headers[i].m_flags;
        *flags ^= ((r->m_flags >> 5) ^ *flags) & 0x80;
        flags = &gp->m_headers[i].m_flags;
        *flags ^= ((r->m_flags >> 5) ^ *flags) & 0x100;
        flags = &gp->m_headers[i].m_flags;
        *flags ^= ((r->m_flags >> 5) ^ *flags) & 0x200;
        gp->m_headers[i].m_onCreate = NULL;
        gp->m_headers[i].m_category = r->m_category;
        gp->m_headers[i].m_type = r->m_type;
        gp->m_headers[i].m_30 = r->m_F4;
        gp->m_headers[i].m_34 = r->m_F8;
        gp->m_headers[i].m_38 = r->m_FC;
        gp->m_headers[i].m_3C = r->m_100;
        gp->m_headers[i].m_40 = r->m_108;
        gp->m_headers[i].m_44 = r->m_114;
        gp->m_headers[i].m_54 = r->m_128;
        gp->m_headers[i].m_58 = r->m_130;
        gp->m_headers[i].m_5C = r->m_134;
        gp->m_headers[i].m_60 = r->m_138;
    }
    s32 count = 0;
    SX2ActorHeaders_BuildModelFiles(gp, records, &count);
    g_pfnFree(records);
    Actor_HeadersLoaded_00027565(gp);
}

// Compiler-generated member-wise copy in the original (the name and the last
// three words copied in loops).
// PON_TEST: conv=thiscall args=ptr ret=ptr execute=0x001101ED
PON_FUNC(0x000AE1F8) SX2ActorMarker& SX2ActorMarker::operator=(const SX2ActorMarker& other) {
    m_pos.x = other.m_pos.x;
    m_pos.y = other.m_pos.y;
    m_pos.z = other.m_pos.z;
    m_matrix = other.m_matrix;
    m_type = other.m_type;
    m_zone = other.m_zone;
    m_52 = other.m_52;
    m_flags = other.m_flags;
    m_id = other.m_id;
    m_route = other.m_route;
    m_60 = other.m_60;
    m_64 = other.m_64;
    for (s32 i = 0; i < 0x14; i++)
        m_name[i] = other.m_name[i];
    m_handle = other.m_handle;
    m_squad = other.m_squad;
    m_faction = other.m_faction;
    for (s32 i = 0; i < 3; i++)
        m_88[i] = other.m_88[i];
    return *this;
}

// ---- event times -----------------------------------------------------------------------------------------
// PON_TEST: args={0|0x4C000000},{1|2|3} ret=int poke=0x4C000000:{1|2} poke=0x4C000004:int poke=0x4C000008:{0|0x4C000100}
// PON_TEST: poke=0x4C000100:{2|3} poke=0x4C000104:int poke=0x4C000108:0
PON_FUNC(0x000AE29E) s32 SX2ActorEventTime_Find(SX2ActorEventTime* list, s32 id) {
    SX2ActorEventTime* e = list;
    if (e == NULL)
        return -1;
    while (e->m_id != id) {
        e = e->m_next;
        if (e == NULL)
            break;
    }
    if (e == NULL)
        return -1;
    return e->m_time;
}

// PON_TEST: args=ptr,{1|2|3},int ret=void poke=0x40000268:{0|0x4C000000} poke=0x4C000000:{1|2} poke=0x4C000008:{0|0x4C000100}
// PON_TEST: poke=0x4C000100:{2|3} poke=0x4C000108:0 poke=0x002EFB00:0x7C100000 stub=0x7C100000:{0x4D000000}
PON_FUNC(0x000AE2C0) void Actor_SetEventTime(SX2Actor* actor, s32 id, s32 time) {
    SX2ActorEventTime* e = actor->m_eventTimes;
    if (e != NULL) {
        while (id != e->m_id) {
            e = e->m_next;
            if (e == NULL)
                break;
        }
    }
    if (e == NULL) {
        e = (SX2ActorEventTime*)g_pfnAlloc(0xC, "EventTime");
        e->m_next = actor->m_eventTimes;
        actor->m_eventTimes = e;
    }
    e->m_id = id;
    e->m_time = time;
}

// ---- body hit tests ----------------------------------------------------------------------------------------
// The hit capsule (two ends and a radius) of body part 0 (head) .. 9 from the
// AI's body points; other parts leave everything unchanged.
// PON_FIXTURE bones: poke=0x4E000760:float poke=0x4E000764:float poke=0x4E000768:float poke=0x4E00076C:float
// PON_FIXTURE bones: poke=0x4E000770:float poke=0x4E000774:float poke=0x4E000778:float poke=0x4E00077C:float
// PON_FIXTURE bones: poke=0x4E000780:float poke=0x4E000784:float poke=0x4E000788:float poke=0x4E00078C:float
// PON_FIXTURE bones: poke=0x4E000790:float poke=0x4E000794:float poke=0x4E000798:float poke=0x4E00079C:float
// PON_FIXTURE bones: poke=0x4E0007A0:float poke=0x4E0007A4:float poke=0x4E0007A8:float poke=0x4E0007AC:float
// PON_FIXTURE bones: poke=0x4E0007B0:float poke=0x4E0007B4:float poke=0x4E0007B8:float poke=0x4E0007BC:float
// PON_FIXTURE bones: poke=0x4E0007C0:float poke=0x4E0007C4:float poke=0x4E0007C8:float poke=0x4E0007CC:float
// PON_FIXTURE bones: poke=0x4E0007D0:float poke=0x4E0007D4:float poke=0x4E0007D8:float poke=0x4E0007DC:float
// PON_FIXTURE bones: poke=0x4E0007E0:float poke=0x4E0007E4:float poke=0x4E0007E8:float poke=0x4E0007EC:float
// PON_FIXTURE bones: poke=0x4E0007F0:float poke=0x4E0007F4:float poke=0x4E0007F8:float
// PON_TEST: args=0x4E000000,{0|1|2|3|4|5|6|7|8|9|10},ptr,ptr,ptr ret=void use=bones
PON_FUNC(0x000AE30D) void SX2ActorAI_GetBodyPart(SX2ActorAI* ai, s32 part, Vec3* a, Vec3* b, f32* radius) {
    f32 r;
    const Vec3* to;
    switch (part) {
    case 0: {
        b->y = (ai->m_bones[3].y + ai->m_bones[2].y) * 0.5f;
        b->x = (ai->m_bones[3].x + ai->m_bones[2].x) * 0.5f;
        b->z = (ai->m_bones[3].z + ai->m_bones[2].z) * 0.5f;
        a->x = ai->m_bones[1].x * 2.0f - b->x;
        a->y = ai->m_bones[1].y * 2.0f - b->y;
        a->z = ai->m_bones[1].z * 2.0f - b->z;
        b->x = ai->m_bones[1].x;
        b->y = ai->m_bones[1].y;
        b->z = ai->m_bones[1].z;
        a->y = a->y + 12.0f;
        b->y = b->y + 12.0f;
        *radius = 20.0f;
        return;
    }
    case 1:
        a->x = (ai->m_bones[3].x + ai->m_bones[2].x) * 0.5f;
        a->y = (ai->m_bones[3].y + ai->m_bones[2].y) * 0.5f;
        a->z = (ai->m_bones[3].z + ai->m_bones[2].z) * 0.5f;
        b->x = (ai->m_bones[8].x + ai->m_bones[9].x) * 0.5f;
        b->y = (ai->m_bones[9].y + ai->m_bones[8].y) * 0.5f;
        b->z = (ai->m_bones[9].z + ai->m_bones[8].z) * 0.5f;
        *radius = 25.0f;
        return;
    case 2:
        *a = ai->m_bones[8];
        to = &ai->m_bones[10];
        r = 15.0f;
        break;
    case 3:
        *a = ai->m_bones[10];
        to = &ai->m_bones[12];
        r = 10.0f;
        break;
    case 4:
        *a = ai->m_bones[9];
        to = &ai->m_bones[11];
        r = 15.0f;
        break;
    case 5:
        *a = ai->m_bones[11];
        to = &ai->m_bones[13];
        r = 10.0f;
        break;
    case 6:
        *a = ai->m_bones[2];
        to = &ai->m_bones[6];
        r = 12.0f;
        break;
    case 7:
        *a = ai->m_bones[6];
        to = &ai->m_bones[4];
        r = 11.0f;
        break;
    case 8:
        *a = ai->m_bones[3];
        to = &ai->m_bones[7];
        r = 12.0f;
        break;
    case 9:
        *a = ai->m_bones[7];
        to = &ai->m_bones[5];
        r = 11.0f;
        break;
    default:
        return;
    }
    *b = *to;
    *radius = r;
}

// A ray (origin, direction) against the infinite cylinder through `base`
// along the unit `axis`; the entry / exit parameters (the entry clamped to the
// exit when behind). The parallel case compares the axis distance with r*r.
// PON_TEST: args=ptr,ptr,ptr,ptr,{0x41200000|0x3F800000|0},ptr,ptr ret=bool seeds=128 execute=0x00056D17
// PON_TEST: stub=0x001F91A8:f{1|2|0.5|4|0.1} poke=0x40100100:{0|0x3F800000|0x3F800000} poke=0x40100104:{0|0x3F800000|0}
// PON_TEST: poke=0x40100108:{0|0|0x3F800000} poke=0x40300100:{0|0x3F800000} poke=0x40300104:{0x3F800000|0|0x3F800000}
// PON_TEST: poke=0x40300108:{0|0x3F800000|0}
PON_FUNC(0x000AE638) u8 SX2Ray_Cylinder(const Vec3* origin, const Vec3* dir, const Vec3* base, const Vec3* axis,
                                       f32 radius, f32* tIn, f32* tOut) {
    Vec3 rc;
    rc.x = origin->x - base->x;
    rc.y = origin->y - base->y;
    rc.z = origin->z - base->z;
    Vec3 n;
    n.x = dir->y * axis->z - axis->y * dir->z;
    n.y = dir->z * axis->x - dir->x * axis->z;
    n.z = axis->y * dir->x - dir->y * axis->x;
    f32 ln = (n.z * n.z + n.y * n.y) + n.x * n.x;
    if (1e-6f > ln) {
        f32 d = (axis->y * rc.y + axis->x * rc.x) + rc.z * axis->z;
        *tIn = -1e30f;
        *tOut = 1e30f;
        return radius * radius >= d ? 1 : 0;
    }
    Vec3_Normalize_Actor_00056D17(&n);
    f32 dist = (f32)fabs((double)(((x87)n.z * rc.z + (x87)n.y * rc.y) + (x87)n.x * rc.x));
    if (dist >= radius)
        return 0;
    Vec3 o;
    o.x = (f32)((x87)rc.y * axis->z - (x87)rc.z * axis->y);
    o.y = (f32)((x87)rc.z * axis->x - (x87)rc.x * axis->z);
    o.z = (f32)((x87)rc.x * axis->y - (x87)rc.y * axis->x);
    x87 inv = (x87)-1.0f / (x87)sqrt((double)ln);
    Vec3 m;
    m.x = n.y * axis->z - axis->y * n.z;
    m.y = axis->x * n.z - n.x * axis->z;
    m.z = axis->y * n.x - axis->x * n.y;
    f32 t = (f32)((((x87)o.z * n.z + (x87)o.y * n.y) + (x87)o.x * n.x) * inv);
    Vec3_Normalize_Actor_00056D17(&m);
    x87 rr = (x87)radius * radius - (x87)dist * dist;
    f32 den = (dir->x * m.x + dir->z * m.z) + dir->y * m.y;
    f32 h = (f32)fabs((double)((x87)sqrt((double)rr) / (x87)den));
    f32 t0 = t - h;
    f32 t1 = (f32)((x87)h + (x87)t);
    if (0.0f > t0 && 0.0f > t1)
        return 0;
    if (t1 > t0) {
        *tIn = t0;
        *tOut = t1;
    } else {
        *tIn = t1;
        *tOut = t0;
    }
    if (0.0f > *tIn)
        *(u32*)tIn = *(u32*)tOut;
    return 1;
}

// A ray (origin, direction) against a sphere; the entry / exit parameters.
// PON_TEST: args=ptr,ptr,ptr,{0x41200000|0x3F800000|0},ptr,ptr ret=bool seeds=128 execute=0x00056CF8
// PON_TEST: stub=0x001F91A8:f{1|2|0.5|4|0} poke=0x40100100:{0|0x3F800000} poke=0x40100104:{0|0x3F800000} poke=0x40100108:{0x3F800000|0}
PON_FUNC(0x000AE8EE) u8 SX2Ray_Sphere(const Vec3* origin, const Vec3* dir, const Vec3* centre, f32 radius, f32* tIn,
                                     f32* tOut) {
    Vec3 m;
    m.x = origin->x - centre->x;
    m.y = origin->y - centre->y;
    m.z = origin->z - centre->z;
    f32 a = (f32)Vec3_LengthSq_Actor_00056CF8(dir);
    f32 b = (dir->z * m.z + dir->y * m.y) + dir->x * m.x;
    f32 c = (((m.x * m.x + m.z * m.z) + m.y * m.y) - radius * radius) * a;
    f32 disc = b * b - c;
    if (0.0f > disc)
        return 0;
    if (disc > 0.0f) {
        f32 s = (f32)sqrt((double)disc);
        f32 inv = 1.0f / a;
        f32 t0 = ((0.0f - b) - s) * inv;
        f32 t1 = (s - b) * inv;
        if (0.0f > t0 && 0.0f > t1)
            return 0;
        if (t1 > t0) {
            *tIn = t0;
            *tOut = t1;
        } else {
            *tIn = t1;
            *tOut = t0;
        }
        if (0.0f > *tIn)
            *(u32*)tIn = *(u32*)tOut;
        return 1;
    }
    f32 t = 0.0f - b / a;
    if (!(t >= 0.0f))
        return 0;
    *tOut = t;
    *tIn = t;
    return 1;
}

// A ray against a capsule (cylinder between `a` and `b` plus end spheres): the
// nearest parameter in *t (1e30 when the cylinder misses).
// PON_TEST: args=ptr,ptr,ptr,ptr,{0x41200000|0x3F800000},ptr ret=bool seeds=128
// PON_TEST: stub=0x000AE638:{0|1|1} stub=0x000AE8EE:{0|1} out=0x000AE638:5:float out=0x000AE638:6:float
// PON_TEST: out=0x000AE8EE:4:float
PON_FUNC(0x000AEA4D) u8 SX2Ray_Capsule(const Vec3* origin, const Vec3* dir, const Vec3* a, const Vec3* b, f32 radius,
                                      f32* t) {
    f32 ts[3];
    ts[0] = b->x - a->x;
    ts[1] = b->y - a->y;
    ts[2] = b->z - a->z;
    Vec3 n;
    n.x = ts[0];
    n.y = ts[1];
    n.z = ts[2];
    u8 hit = 0;
    Vec3_Normalize_Actor_00056D17(&n);
    f32 lenSq = (ts[2] * ts[2] + ts[0] * ts[0]) + ts[1] * ts[1];
    if (SX2Ray_Cylinder(origin, dir, a, &n, radius, &ts[1], &ts[2])) {
        for (s32 i = 0; i < 2; i++) {
            f32 ti = ts[1 + i];
            f32 yd = (ti * dir->y + origin->y) - a->y;
            f32 zd = (ti * dir->z + origin->z) - a->z;
            f32 xd = (origin->x + ti * dir->x) - a->x;
            f32 proj = (n.z * zd + n.y * yd) + xd * n.x;
            if (0.0f > proj)
                continue;
            if (!(proj * proj > lenSq)) {
                *t = ts[1 + i];
                hit = 1;
                goto spheres;
            }
        }
    }
    *t = 1e30f;
spheres:
    if (SX2Ray_Sphere(origin, dir, a, radius, &ts[1], &ts[2]) && *t > ts[1]) {
        *t = ts[1];
        hit = 1;
    }
    if (SX2Ray_Sphere(origin, dir, b, radius, &ts[1], &ts[2]) && *t > ts[1]) {
        *t = ts[1];
        hit = 1;
    }
    return hit;
}

// The first body part (0-9) a segment hits, with the hit point; 0xFF for none.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=int stub=0x000AEA4D:{0|0|0|1} out=0x000AEA4D:5:float out=0x000AE30D:4:float
// PON_TEST: deref=0x000AEA4D:0:12 deref=0x000AEA4D:1:12
PON_FUNC(0x000AEC07) s32 Actor_HitBodyPart(SX2Actor* actor, const Vec3* from, const Vec3* to, Vec3* hit) {
    SX2ActorAI* ai = actor->m_ai;
    Vec3 dir;
    dir.x = to->x - from->x;
    dir.y = to->y - from->y;
    dir.z = to->z - from->z;
    Vec3_Normalize_Actor_00056D17(&dir);
    Vec3 o = *from;
    for (s32 part = 0; part < 10; part++) {
        Vec3 a, b;
        f32 radius;
        SX2ActorAI_GetBodyPart(ai, part, &a, &b, &radius);
        f32 t;
        if (SX2Ray_Capsule(&o, &dir, &a, &b, radius, &t)) {
            hit->x = dir.x * t + o.x;
            hit->y = dir.y * t + o.y;
            hit->z = dir.z * t + o.z;
            return part;
        }
    }
    return 0xFF;
}

// ---- actor flushing ------------------------------------------------------------------------------------------
// Set to stop the flushing below (.bss of this file).
PON_DATA(0x00307124) u8 g_actorNoFlush = 0;

static __forceinline void Actor_Flush(SX2Actor* actor, const char* message) {
    RimTrace(message, actor->m_header->m_name);
    actor->m_94 = -1;
    actor->m_98 = -1.0f;
}

// One visible sector per frame (round robin): when it holds too many skinned
// actors (its byte +0xD8), one is flushed (killed through a RIM script when it
// cannot just be removed); with more than four controlled ones, the farthest;
// more than three weapons, the one with most ammo; else the first skinned actor
// of the second list.
// "flush": four actors 0x4C000000.. (skinned or weapons) in the sector 0x4E000000.
// PON_FIXTURE flush: poke=0x002EEC5C:0x4D100000 poke=0x4D1002E4:{0|1|2} poke=0x4D1002EC:0x4E000000 poke=0x4D1002F0:0x4E000000
// PON_FIXTURE flush: poke=0x002EEC8C:{0|1|5} poke=0x4E0000D8:{0|2|4|1} poke=0x00307124:{0|0|0|1}
// PON_FIXTURE flush: poke=0x4000024C:{0|0x4C000000|0x4C000000} poke=0x002EEC54:0x40000100 poke=0x40000244:{0|0x4C200000}
// PON_FIXTURE flush: poke=0x40000250:{0|0x4C300000} poke=0x4C300144:0x4C700000 poke=0x4C700000:{1|0} poke=0x4C300088:{0x10|0} poke=0x4C300080:0
// PON_FIXTURE flush: poke=0x4C000080:0x4C100000 poke=0x4C100080:0x4C200000 poke=0x4C200080:0x4C300000 poke=0x4C300080:{0|0x4C040000|0x4C040000}
// PON_FIXTURE flush: poke=0x4C040080:0x4C050000 poke=0x4C050080:{0|0x4C060000|0x4C060000} poke=0x4C040094:6 poke=0x4C050094:{-1|6} poke=0x4C0404C9:0 poke=0x4C0504C9:0
// PON_FIXTURE flush: poke=0x4C0401A0:0x4E000000 poke=0x4C0501A0:0x4E000000 poke=0x4C040144:0x4CE00000 poke=0x4C050144:0x4CE00000 poke=0x4CE00000:1
// PON_FIXTURE flush: poke=0x4C040088:{0x10|0x40010} poke=0x4C050088:{0x40010|0x10} poke=0x4C04016C:0x4CB00000 poke=0x4C05016C:0x4CB00000
// PON_FIXTURE flush: poke=0x4C060080:0x4C070000 poke=0x4C060094:3 poke=0x4C0604C9:0 poke=0x4C0601A0:0x4E000000 poke=0x4C060144:0x4CE00000
// PON_FIXTURE flush: poke=0x4C060088:{0x10|0x40010} poke=0x4C06016C:0x4CB00000 poke=0x4C060178:0x4C500000 poke=0x4C060468:0x4CC00000
// PON_FIXTURE flush: poke=0x4C070080:0x4C080000 poke=0x4C070094:4 poke=0x4C0704C9:0 poke=0x4C0701A0:0x4E000000 poke=0x4C070144:0x4CE00000
// PON_FIXTURE flush: poke=0x4C070088:{0x10|0x40010} poke=0x4C07016C:0x4CB00000 poke=0x4C070178:0x4C500000 poke=0x4C070468:0x4CC00000
// PON_FIXTURE flush: poke=0x4C080080:0x00000000 poke=0x4C080094:5 poke=0x4C0804C9:0 poke=0x4C0801A0:0x4E000000 poke=0x4C080144:0x4CE00000
// PON_FIXTURE flush: poke=0x4C080088:{0x10|0x40010} poke=0x4C08016C:0x4CB00000 poke=0x4C080178:0x4C500000 poke=0x4C080468:0x4CC00000
// PON_FIXTURE flush: poke=0x4C040178:0x4C500000 poke=0x4C050178:0x4C600000 poke=0x4C040468:0x4CC00000 poke=0x4C050468:0x4CC00000
// PON_FIXTURE flush: poke=0x4C000094:{5|-1|7} poke=0x4C100094:{3|9} poke=0x4C200094:{2|8} poke=0x4C300094:{1|-1|4}
// PON_FIXTURE flush: poke=0x4C0004C9:{0|2|0} poke=0x4C1004C9:0 poke=0x4C2004C9:{0|2} poke=0x4C3004C9:0
// PON_FIXTURE flush: poke=0x4C0001A0:0x4E000000 poke=0x4C1001A0:{0x4E000000|0} poke=0x4C2001A0:0x4E000000 poke=0x4C3001A0:0x4E000000
// PON_FIXTURE flush: poke=0x4C000144:0x4C800000 poke=0x4C100144:{0x4C800000|0x4C900000} poke=0x4C200144:0x4C900000 poke=0x4C300144:{0x4C800000|0x4C900000}
// PON_FIXTURE flush: poke=0x4C800000:{1|1|0} poke=0x4C800028:{0x11|0xD|0x17|0x18|0x19|3} poke=0x4C900000:{1|0} poke=0x4C900028:{0x11|0x19|5}
// PON_FIXTURE flush: poke=0x4C000088:{0x10|0x40010|0} poke=0x4C100088:{0x10|0x40010} poke=0x4C200088:{0x40010|0x10} poke=0x4C300088:0x10
// PON_FIXTURE flush: poke=0x4C00016C:0x4CA00000 poke=0x4C10016C:0x4CA00000 poke=0x4C20016C:0x4CA00000 poke=0x4C30016C:0x4CB00000
// PON_FIXTURE flush: poke=0x4CA002D6:{0|0|8} poke=0x4CB002D6:0
// PON_FIXTURE flush: poke=0x4C000178:0x4C400000 poke=0x4C100178:0x4C500000 poke=0x4C200178:0x4C600000 poke=0x4C300178:0x4C400000
// PON_FIXTURE flush: poke=0x4C400684:{0|1|0} poke=0x4C400680:0 poke=0x4C500684:0 poke=0x4C500680:0 poke=0x4C600684:0 poke=0x4C600680:{0|1}
// PON_FIXTURE flush: poke=0x4C4002BC:{0x42C80000|0x44960000|0x43C80000|0x41200000} poke=0x4C5002BC:{0x447A0000|0x42480000|0x43FA0000}
// PON_FIXTURE flush: poke=0x4C6002BC:{0x44FA0000|0x42C80000|0x43960001}
// PON_FIXTURE flush: poke=0x4C000468:0x4CC00000 poke=0x4C100468:0x4CC00000 poke=0x4C200468:{0x4CC00000|0x4CD00000} poke=0x4C300468:0x4CC00000
// PON_FIXTURE flush: poke=0x4CC00040:{1|1|0} poke=0x4CD00040:0
// The RimTrace call sites share one tail (aef61) reached by jumps, so the harness cannot
// count its two pushed words; the words above them (stale stack) are masked.
// PON_TEST: args=0x40000100 ret=void seeds=512 use=flush argmask=0x00117227:2:0 argmask=0x00117227:3:0 argmask=0x00117227:4:0
PON_FUNC(0x000AED23) void Actor_FlushSector(SX2ActorGamePointers* gp) {
    if (g_actorNoFlush)
        return;
    s32 sectorCount = g_actorViewport_002EEC5C->m_sectorCount;
    if (sectorCount == 0)
        return;
    SX2LightSector* sector = g_actorViewport_002EEC5C->m_sectors[g_actorFrameCount_002EEC8C % sectorCount];
    SX2Actor* farthest = NULL;
    s32 listCount = 0;
    s32 weapons = 0;
    s32 controlled = 0;
    s32 bestAmmo = 0;
    SX2Actor* bestWeapon = NULL;
    f32 farthestDist = 0.0f;
    f32 freeDist = 0.0f;
    SX2Actor* freeActor = NULL;
    s32 skinned = 0;
    SX2Actor* list[16];
    for (SX2Actor* a = gp->m_actors; a != NULL; a = a->m_next) {
        s32 ammo = a->m_94;
        if (ammo == -1 || (a->m_flags4C8 & 0x200) || (void*)a->m_zone != (void*)sector)
            continue;
        if (a->m_header->m_flags & 1) {
            u32 flags = a->m_flags;
            skinned++;
            if (!(flags & 0x10))
                continue;
            if (((u8*)a->m_aiHeader)[0x2D6] & 8)
                continue;
            if (g_actorGamePointers_002EEC54->m_player == a)
                continue;
            SX2ActorAI* ai = a->m_ai;
            if (ai->m_chainParent != NULL || ai->m_chainNext != NULL)
                continue;
            if (a->m_controller->m_40 != NULL) {
                controlled++;
                if (farthest == NULL || ai->m_2BC >= farthestDist ||
                    (!(flags & 0x40000) && (farthest->m_flags & 0x40000))) {
                    farthestDist = ai->m_2BC;
                    farthest = a;
                }
            }
            if (listCount >= 16)
                continue;
            f32 dist = ai->m_2BC;
            if (!(dist > 50.0f))
                continue;
            list[listCount++] = a;
            if (flags & 0x40000)
                continue;
            if (!(dist > 600.0f) || !(dist >= freeDist))
                continue;
            freeDist = dist;
            freeActor = a;
        } else {
            s32 category = a->m_header->m_category;
            if (category != 0x11 && category != 0xD && category != 0x17 && category != 0x18 && category != 0x19)
                continue;
            if (((u8*)a->m_aiHeader)[0x2D6] & 8)
                continue;
            weapons++;
            if (ammo > bestAmmo) {
                bestWeapon = a;
                bestAmmo = ammo;
            }
        }
    }
    if (controlled > 4) {
        if (!(((u8*)&farthest->m_flags)[2] & 4)) {
            Actor_Flush(farthest, "Flush2 actor %s\n");
            return;
        }
        farthest->m_flags4C8 |= 0x200;
        g_actorRimRunTime_0030F7B4.AddActorRim(0xEBF92C49, farthest, -1);
        return;
    }
    s32 limit = ((u8*)sector)[0xD8];
    if (skinned > limit - 2 && freeActor != NULL) {
        Actor_Flush(freeActor, "Flushing actor %s\n");
        return;
    }
    if (skinned > limit) {
        for (s32 i = 0; i < listCount; i++) {
            if (!(((u8*)&list[i]->m_flags)[2] & 4)) {
                Actor_Flush(list[i], "Flush2 actor %s\n");
                return;
            }
        }
        for (s32 i = 0; i < listCount; i++) {
            SX2Actor* a = list[i];
            if (a->m_ai->m_2BC > 300.0f) {
                RimTrace("Flush3 actor %s\n", a->m_header->m_name);
                a->m_flags4C8 |= 0x200;
                g_actorRimRunTime_0030F7B4.AddActorRim(0xEBF92C49, a, -1);
                return;
            }
        }
    }
    if (weapons > 3 && bestWeapon != NULL)
        Actor_Flush(bestWeapon, "Flushing weapon %s\n");
    for (SX2Actor* a = g_actorGamePointers_002EEC54->m_actors2; a != NULL; a = a->m_next) {
        if ((a->m_header->m_flags & 1) && (a->m_flags & 0x10)) {
            a->m_94 = -1;
            a->m_98 = -1.0f;
            return;
        }
    }
}

// ---- sound callbacks -----------------------------------------------------------------------------------------
// The sound engine (0x002EA6D8) calls these with event 9 when a sound ends.

// One playing actor sound (0x000B3C83; 48 of them at 0x00306EE0).
struct SX2ActorSoundSlot {
    u32 m_sound;               // 0x00: 0xFFFF free
    s32 m_handle;              // 0x04: -1
    SX2Actor* m_actor;         // 0x08
    SX2ActorSoundSlot();       // 0x000AF589
};
struct SX2ActorSoundUser60 {       // a weapon script's record (WeaponScript.cpp's WS_ShotEffects)
    u8 m_00[0x60];
    s32 m_handle;              // 0x60
};

// PON_TEST: args={9|8|0},int,int,ptr ret=void
PON_FUNC(0x000AECE9) void SX2ActorSound_Callback(s32 event, s32, s32, SX2ActorSoundSlot* slot) {
    if (event == 9) {
        slot->m_handle = -1;
        slot->m_actor = NULL;
        slot->m_sound = 0xFFFF;
    }
}

// PON_TEST: args={9|8|0},int,int,ptr ret=void
PON_FUNC(0x000AED03) void SX2ActorSound_Callback60(s32 event, s32, s32, SX2ActorSoundUser60* user) {
    if (event == 9)
        user->m_handle = -1;
}

// PON_TEST: args={9|8|0},int,int,ptr ret=void
PON_FUNC(0x000AED13) void SX2ActorSound_BulletCallback(s32 event, s32, s32, SX2ActorBulletFX* fx) {
    if (event == 9)
        fx->m_10 = -1;
}

// ---- small actor queries ------------------------------------------------------------------------------------
// PON_TEST: conv=thiscall this=0x40000000 ret=u8 poke=0x002EEC54:0x40000100 poke=0x40000244:{0x40000000|0}
PON_FUNC(0x000AF083) u8 SX2Actor::IsPlayer() {
    return this == g_actorGamePointers_002EEC54->m_player;
}

// PON_TEST: conv=thiscall this=0x40000000 ret=int poke=0x400000A0:{0|0x100000|0xFFFFFFFF|0xFFEFFFFF}
PON_FUNC(0x000AF095) u32 SX2Actor::Button20() {
    return (m_buttons >> 20) & 1;
}

// PON_TEST: conv=thiscall this=0x40000000 ret=u8 poke=0x40000178:{0x4C000000|0} poke=0x4000016C:{0x4D000000|0}
// PON_TEST: poke=0x4D00005C:{0x4E000000|0} poke=0x4C0005D5:{1|0|0xFF} poke=0x4E00033C:{0|1|0x80}
PON_FUNC(0x000AF0A2) u8 SX2Actor::BrainFlag33C() {
    SX2ActorAI* ai = m_ai;
    if (ai == NULL || m_aiHeader == NULL)
        return 0;
    SX2ActorBrain* brain = m_aiHeader->m_brain;
    if (brain == NULL || !(((u8*)&ai->m_flags5D4)[1] & 1))
        return 0;
    return brain->m_33C != 0;
}

// Time since the player's focus ran out (0x000B0F7D zeroes it, 0x000B20BA advances it).
PON_DATA(0x003069E8) f32 g_actorFocusEmptyTime = 0.0f;

// PON_TEST: ret=void
PON_FUNC(0x000AF0D4) void Actor_ResetFocusEmptyTime() {
    g_actorFocusEmptyTime = 100000.0f;
}

// PON_TEST: conv=thiscall this=0x40000000 ret=void poke=0x400003D4:float
PON_FUNC(0x000AF0E5) void SX2Actor::RefillFocus() {
    m_focus = m_focusMax;
    g_actorFocusEmptyTime = 100000.0f;
}

// PON_TEST: conv=thiscall this=0x40000000 ret=ptr poke=0x40000178:0x4C000000 poke=0x4C000864:0x4D000000
PON_FUNC(0x000AF102) SX2ActorFightStats* SX2Actor::FightStats() {
    return &m_ai->m_fightAI->m_stats;
}

static __forceinline s32 Actor_FindHardpointIndex(SX2ActorModelData* model, s32 id) {
    s32 count = model->m_hardpointCount;
    SX2ActorHardpoint* hp = model->m_hardpoints;
    s32 i;
    for (i = 0; i < count; i++, hp++) {
        if (hp->m_id == id)
            break;
    }
    return i;
}

// "hp": a model with three hardpoints (ids 4, 7, 9) at 0x4D000000.
// PON_FIXTURE hp: poke=0x40000144:0x4B000000 poke=0x4B000048:0x4B100000 poke=0x4B100040:{0x4D000000|0x4D000000|0}
// PON_FIXTURE hp: poke=0x4D000040:{3|0|2|1} poke=0x4D000044:{0x4D100000|0x4D100000|0} poke=0x4D100000:4 poke=0x4D100094:7 poke=0x4D100128:9
// PON_TEST: conv=thiscall this=0x40000000 args={4|7|9|5|0} ret=ptr use=hp
PON_FUNC(0x000AF112) SX2ActorHardpoint* SX2Actor::FindHardpoint(s32 id) {
    SX2ActorModelData* model = m_header->m_model->m_model;
    if (model == NULL || model->m_hardpoints == NULL)
        return NULL;
    SX2ActorHardpoint* hp = model->m_hardpoints;
    for (s32 i = 0; i < model->m_hardpointCount; i++, hp++) {
        if (hp->m_id == id)
            return hp;
    }
    return NULL;
}

PON_REF(0x0006FBDE, &SX2ActorAI::GetHardpointMatrix);
PON_REF(0x0006FD17, &SX2ActorAI::GetHardpointPos);

// The hardpoint `id`'s matrix in world space: through the AI when there is
// one (flag 2 is dropped), else from the model's hardpoints: flag 1 keeps only
// the translation, moved to the actor's position.
// PON_FIXTURE hpm: poke=0x40000144:0x4B000000 poke=0x4B000048:0x4B100000 poke=0x4B100040:{0x4D000000|0x4D000000|0}
// PON_FIXTURE hpm: poke=0x4D000040:{3|0|2|1} poke=0x4D000044:0x4D100000 poke=0x4D100000:4 poke=0x4D100094:7 poke=0x4D100128:9
// PON_FIXTURE hpm: poke=0x4D100008:float poke=0x4D10000C:float poke=0x4D100010:float poke=0x4D100018:float poke=0x4D10001C:float
// PON_FIXTURE hpm: poke=0x4D100030:float poke=0x4D100038:float poke=0x4D10003C:float poke=0x4D100040:float
// PON_FIXTURE hpm: poke=0x4D10009C:float poke=0x4D1000A0:float poke=0x4D1000C4:float poke=0x4D1000C8:float poke=0x4D1000CC:float
// PON_FIXTURE hpm: poke=0x4D100130:float poke=0x4D100140:float poke=0x4D100150:float poke=0x4D100160:float poke=0x4D100164:float
// PON_FIXTURE hpm: poke=0x400000CC:float poke=0x400000D0:float poke=0x400000D4:float
// PON_FIXTURE hpm: poke=0x40000040:float poke=0x40000044:float poke=0x40000054:float poke=0x40000064:float poke=0x40000070:float poke=0x40000078:float
// PON_FIXTURE hpm: poke=0x40000178:{0|0|0|0x4C000000} stub=0x0006FBDE:{0|1|0x100}
// PON_FIXTURE hpm: execute=0x001101ED,0x001121A1,0x00110AB3,0x00110192,0x00110A64,0x0011209F
// PON_TEST: conv=thiscall this=0x40000000 args={4|7|9|5|-1},{0x4E000000|0x4E000000|0},{0|1|2|0x101} ret=u8 use=hpm seeds=96
PON_FUNC(0x000AF14C) u8 SX2Actor::GetHardpointMatrix(s32 id, Mat4* out, s32 flags) {
    if (id < 0 || out == NULL)
        return 0;
    SX2ActorAI* ai = m_ai;
    if (ai != NULL) {
        if (flags & 2)
            flags = 0;
        if (!ai->GetHardpointMatrix(id, out, flags))
            return 0;
        return 1;
    }
    SX2ActorModelData* model = m_header->m_model->m_model;
    if (model == NULL)
        return 0;
    s32 i = Actor_FindHardpointIndex(model, id);
    if (i >= model->m_hardpointCount)
        return 0;
    const Mat4* src = &model->m_hardpoints[i].m_matrix;
    Mat4 m;
    m = *src;
    m.NormalizeColumns();
    if (flags & 1) {
        Vec3 t = src->GetTranslation();
        Vec3 p;
        p.x = m_pos.x + t.x;
        p.y = m_pos.y + t.y;
        p.z = m_pos.z + t.z;
        m.SetIdentity();
        m.SetTranslation(&p);
    } else {
        m.Concatenate(&m_world);
    }
    *out = m;
    return 1;
}

// As GetHardpointMatrix, giving the translation only (the model is not checked for NULL here).
// PON_TEST: conv=thiscall this=0x40000000 args={4|7|9|5|-1},{0x4E000000|0x4E000000|0},{0|1|2|0x101} ret=u8 use=hpm seeds=96 stub=0x0006FD17:{0|1|0x100}
PON_FUNC(0x000AF258) u8 SX2Actor::GetHardpointPos(s32 id, Vec3* out, s32 flags) {
    if (id < 0 || out == NULL)
        return 0;
    SX2ActorAI* ai = m_ai;
    if (ai != NULL) {
        if (flags & 2)
            flags = 0;
        if (!ai->GetHardpointPos(id, out, flags))
            return 0;
        return 1;
    }
    SX2ActorModelData* model = m_header->m_model->m_model;
    s32 i = Actor_FindHardpointIndex(model, id);
    if (i >= model->m_hardpointCount)
        return 0;
    const Mat4* src = &model->m_hardpoints[i].m_matrix;
    Mat4 m;
    m = *src;
    m.NormalizeColumns();
    if (flags & 1) {
        Vec3 t = src->GetTranslation();
        Vec3 p;
        p.x = m_pos.x + t.x;
        p.y = m_pos.y + t.y;
        p.z = m_pos.z + t.z;
        m.SetIdentity();
        m.SetTranslation(&p);
    } else {
        m.Concatenate(&m_world);
    }
    out->x = m.m[12];
    out->y = m.m[13];
    out->z = m.m[14];
    return 1;
}

u8 Actor_HasGun_0004999B(SX2Actor* actor);
PON_REF(0x0004999B, &Actor_HasGun_0004999B);

// PON_TEST: conv=thiscall this=0x40000000 ret=u8 stub=0x0004999B:{0|1|0x100}
PON_FUNC(0x000AF374) u8 SX2Actor::HasGun() {
    return Actor_HasGun_0004999B(this);
}

// "find": actors 0x4C000000.. in both lists with ids 1-3.
// PON_FIXTURE find: poke=0x002EEC54:0x40000100 poke=0x4000024C:{0x4C000000|0} poke=0x40000250:{0x4C200000|0}
// PON_FIXTURE find: poke=0x4C000080:0x4C100000 poke=0x4C100080:0 poke=0x4C200080:0x4C300000 poke=0x4C300080:0
// PON_FIXTURE find: poke=0x4C00014C:{1|2} poke=0x4C10014C:{2|3} poke=0x4C20014C:{1|3} poke=0x4C30014C:{2|1}
// PON_FIXTURE find: poke=0x4C000498:{0|1} poke=0x4C100498:{1|0} poke=0x4C200498:{0|1|2} poke=0x4C300498:{1|0}
// PON_TEST: args={1|2|3|4} ret=ptr use=find seeds=64
PON_FUNC(0x000AF37C) SX2Actor* Actor_FindActiveById(s32 id) {
    for (SX2Actor* a = g_actorGamePointers_002EEC54->m_actors; a != NULL; a = a->m_next) {
        if (a->m_id == id && a->m_active)
            return a;
    }
    for (SX2Actor* a = g_actorGamePointers_002EEC54->m_actors2; a != NULL; a = a->m_next) {
        if (a->m_id == id && a->m_active)
            return a;
    }
    return NULL;
}

// PON_TEST: args={1|2|3|4} ret=ptr use=find seeds=64
PON_FUNC(0x000AF3CD) SX2Actor* Actor_FindInactiveById(s32 id) {
    for (SX2Actor* a = g_actorGamePointers_002EEC54->m_actors; a != NULL; a = a->m_next) {
        if (a->m_id == id && !a->m_active)
            return a;
    }
    for (SX2Actor* a = g_actorGamePointers_002EEC54->m_actors2; a != NULL; a = a->m_next) {
        if (a->m_id == id && !a->m_active)
            return a;
    }
    return NULL;
}

// PON_TEST: args={1|2|3|4} ret=ptr use=find seeds=64
PON_FUNC(0x000AF41E) SX2Actor* Actor_FindByIdAll(s32 id) {
    for (SX2Actor* a = g_actorGamePointers_002EEC54->m_actors; a != NULL; a = a->m_next) {
        if (a->m_id == id)
            return a;
    }
    for (SX2Actor* a = g_actorGamePointers_002EEC54->m_actors2; a != NULL; a = a->m_next) {
        if (a->m_id == id)
            return a;
    }
    return NULL;
}

struct SX2ActorZoneName {          // the zone as the trace below reads it
    u32 m_00;
    s32 m_section;             // 0x04
    u8 m_08[0x10 - 0x08];
    char m_name[1];            // 0x10
};

// PON_TEST: args=0x40000000 ret=void poke=0x40000144:0x4B000000 poke=0x4000014C:int poke=0x400001A0:0x4D000000
// PON_TEST: poke=0x4D000004:int poke=0x400000CC:{0x42C80000|0xC3480000} poke=0x400000D0:0x40490FDB poke=0x400000D4:{0x461C4000|0xBF000000}
PON_FUNC(0x000AF45D) void Actor_TraceInfo(SX2Actor* actor) {
    SX2ActorZoneName* zone = (SX2ActorZoneName*)actor->m_zone;
    RimTrace("%s (%i), Section %i (%s), Pos:(%i,%i,%i)", actor->m_header->m_name, actor->m_id, zone->m_section,
             zone->m_name, (s32)actor->m_pos.x, (s32)actor->m_pos.y, (s32)actor->m_pos.z);
}

PON_REF(0x00066BA6, &SX2ActorLTF::Release);

// PON_TEST: conv=thiscall this=0x40000000 args=ptr ret=void poke=0x400004DC:{0|0x4D000000}
PON_FUNC(0x000AF4A7) void SX2Actor::SetLTF(SX2ActorLTF* ltf) {
    if (m_ltf != NULL)
        m_ltf->Release();
    m_ltf = ltf;
}

// PON_TEST: conv=thiscall this=0x40000000 args={0|3|0xB},float ret=u8 poke=0x40000178:0x4C000000 poke=0x4C000414:{0|3|7}
PON_FUNC(0x000AF4C3) u8 SX2Actor::RequestAnimTask(s32 task, f32 time) {
    s32 old = m_ai->m_animTask;
    if (old != 0 && old != task)
        RimTrace("AI requested anim to play animation task %i, when old task %i was not yet run\n"
                 " Discarding old anim request\n",
                 task, old);
    m_ai->m_animTask = task;
    m_ai->m_animTaskTime = time;
    return 1;
}

PON_REF(0x0009C312, &SX2ActorBrain::IsCloseAlly);

// PON_TEST: conv=thiscall this=0x40000000 args={0x4C000000|0} ret=u8 poke=0x4000016C:{0x4D000000|0} poke=0x4D00005C:{0x4E000000|0}
// PON_TEST: poke=0x4C00016C:{0x4D100000|0} poke=0x4D10005C:{0x4E100000|0} stub=0x0009C312:{0|1|0x100}
PON_FUNC(0x000AF515) u8 SX2Actor::IsCloseAlly(SX2Actor* other) {
    if (m_aiHeader == NULL || m_aiHeader->m_brain == NULL || other == NULL || other->m_aiHeader == NULL ||
        other->m_aiHeader->m_brain == NULL)
        return 0;
    return m_aiHeader->m_brain->IsCloseAlly(other->m_aiHeader->m_brain);
}

PON_REF(0x0005A932, &SX2ActorFightAI::ApplyMood);

// PON_TEST: conv=thiscall this=0x40000000 ret=void poke=0x40000178:{0x4C000000|0} poke=0x4C000864:{0x4D000000|0}
PON_FUNC(0x000AF54C) void SX2Actor::ApplyMood() {
    if (m_ai != NULL && m_ai->m_fightAI != NULL)
        m_ai->m_fightAI->ApplyMood();
}

// The smaller of two floats (an inline helper emitted here; `b > a ? a : b`).
// PON_TEST: args=float,float ret=float
// PON_TEST: args={0x3F800000|0xBF800000|0|0x80000000|0x7FC00000},{0x3F800000|0x40000000|0x80000000|0|0x7FC00000} ret=float
PON_FUNC(0x000AF568) x87 Actor_MinF(f32 a, f32 b) {
    return b > a ? a : b;
}

// The sound slot constructor (the slots at 0x00306EE0 are built by the static
// initializer 0x002190A1 with the empty destructor 0x00023ECD).
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x000AF589) SX2ActorSoundSlot::SX2ActorSoundSlot() {
    m_handle = -1;
    m_actor = NULL;
    m_sound = 0xFFFF;
}

void Ss_BuildLevelLists_00028CB8(SX2ActorGamePointers* gp);
PON_REF(0x00028CB8, &Ss_BuildLevelLists_00028CB8);

// Loads the actor headers, then builds the level lists (ScriptSetup.cpp).
// PON_TEST: ret=void poke=0x002EEC54:ptr
PON_FUNC(0x000AF59A) void SX2ActorHeaders_LoadAndBuildLists() {
    SX2ActorHeaders_Load(g_actorGamePointers_002EEC54);
    Ss_BuildLevelLists_00028CB8(g_actorGamePointers_002EEC54);
}

// ---- per-frame draw preparation -----------------------------------------------------------------------------
// The viewport being drawn (RenderFrame.cpp's RenderViewport) as far as used here.
struct SX2ActorCameraMode {
    u8 m_000[0x2D4];
    s32 m_mode;                // 0x2D4: 4 uses the actor's m_lodNear as its depth (hypothesis: orthographic)
};
struct SX2ActorRenderView {
    u8 m_000[0x238];
    Mat4 m_camera;             // 0x238
    u8 m_278[0x288 - 0x278];
    SX2ActorCameraMode* m_288; // 0x288
    u8 m_28C[0x2B0 - 0x28C];
    f32 m_dt;                  // 0x2B0
};
PON_OFFSET(SX2ActorRenderView, m_288, 0x288);
PON_OFFSET(SX2ActorRenderView, m_dt, 0x2B0);
SX2ActorRenderView* Render_CurrentView_000A7E6C();
PON_REF(0x000A7E6C, &Render_CurrentView_000A7E6C);
void Mat4_TransformPoint_Actor_001115A2(const Vec3* in, Vec3* out, const Mat4* m);
PON_REF(0x001115A2, &Mat4_TransformPoint_Actor_001115A2);
// Adds the actor to the draw lists (SX3 rendering, another file).
void Actor_Submit_0016E413(SX2Actor* actor, s32 lod);
PON_REF(0x0016E413, &Actor_Submit_0016E413);
PON_REF(0x0006FA58, &SX2ActorAI::Reset);
PON_REF(0x000760AD, &SX2ActorAI::UpdateSkeleton);
extern u8 g_actorGameFlags_002EED30;           // bit 0: paused
PON_REF(0x002EED30, &g_actorGameFlags_002EED30);
extern f32 g_actorFrameTime_002EECA4;
PON_REF(0x002EECA4, &g_actorFrameTime_002EECA4);
extern u32 g_actorFrame_002EEC88;
PON_REF(0x002EEC88, &g_actorFrame_002EEC88);
extern f32 g_actorLodBias_002EED1C;            // scales the LOD distances (5 while gamepointers +0x164 is set)
PON_REF(0x002EED1C, &g_actorLodBias_002EED1C);
extern s32 g_actorDebugPrepared_002EF690;      // actors prepared (debug counts)
PON_REF(0x002EF690, &g_actorDebugPrepared_002EF690);
extern s32 g_actorDebugPreparedHeld_002EF69C;
PON_REF(0x002EF69C, &g_actorDebugPreparedHeld_002EF69C);
// The distance fade: inside 120 the fade drops by 0.125 per frame to 0.5 (.data of another file).
extern f32 g_actorFadeDistance_002D4B20;
PON_REF(0x002D4B20, &g_actorFadeDistance_002D4B20);
extern f32 g_actorFadeStep_002D4B1C;
PON_REF(0x002D4B1C, &g_actorFadeStep_002D4B1C);
extern f32 g_actorFadeMin_002D4B18;
PON_REF(0x002D4B18, &g_actorFadeMin_002D4B18);

// The bone matrices of the skeleton being updated (read by SkAI_UpdateSkeleton).
PON_DATA(0x003069B8) Mat4* g_actorBoneBuffer = NULL;
// Set: actors on detail 2 update their skeleton every other frame (by id parity).
PON_DATA(0x00307128) s32 g_actorHalfRateSkeletons = 0;

static __forceinline void Actor_PrepareSkeleton(SX2Actor* actor, u8 held, u8 lodBias, SX2ActorRenderView* view) {
    SX2ActorHeader* header = actor->m_header;
    Mat4* m = actor->m_matrixBuffer;
    actor->m_matrixBuffer = actor->m_matrixBuffer2;
    actor->m_matrixBuffer2 = m;
    actor->m_matrices = m;
    if (held) {
        if (header->m_model->m_model == NULL)
            return;
        g_actorBoneBuffer = m;
        actor->m_drawFlags &= ~0x204;
        SX2Actor* owner = actor->m_owner;
        actor->m_lod = 0.0f;
        actor->m_drawFlags |= owner->m_drawFlags & 0x200;
        actor->m_3B8 = owner->m_3B8;
        __asm__("" : "+r"(owner));   // the original tests the owner after using it
        if (owner != NULL)
            actor->m_viewDepth = owner->m_viewDepth;
        else
            actor->m_viewDepth = 100000000.0f;
        if (actor->m_ai != NULL)
            actor->m_ai->UpdateSkeleton(1, 100);
        else
            Actor_StoreWorldMatrix(actor, &view->m_camera);
        return;
    }
    if (header->m_model->m_model == NULL)
        return;
    SX2ActorZone* zone = actor->m_zone;
    Vec3 p;
    p.x = actor->m_centre.x;
    p.y = actor->m_centre.y + 20.0f;
    p.z = actor->m_centre.z;
    if (zone->m_flags & 0x4000) {
        if (header->m_category == 0xF) {
            actor->m_ambient[0] = 0x80;
            actor->m_ambient[1] = 0x80;
            actor->m_ambient[2] = 0x80;
            actor->m_ambient[3] = 0xFF;
        } else if (!(actor->m_drawFlags & 0x40)) {
            *(u32*)actor->m_ambient = zone->m_ambient;
        }
    }
    if (header->m_type != 4) {
        SX2Light_Gather((SX2LightSector*)zone, &p, 100.0f, actor->m_lights, 4, 0x20, actor->m_ambient, 0, 0, 0);
    } else {
        actor->m_lights[0].m_colour[0] = 128.0f;
        actor->m_lights[0].m_colour[1] = 128.0f;
        actor->m_lights[0].m_colour[2] = 128.0f;
        actor->m_lights[0].m_colour[3] = 255.0f;
    }
    if (lodBias)
        g_actorLodBias_002EED1C = 5.0f;
    Vec3 t;
    Mat4_TransformPoint_Actor_001115A2(&actor->m_centre, &t, &view->m_camera);
    f32 depth = 0.0f - t.z;
    actor->m_viewDepth = depth;
    if (view->m_288->m_mode == 4)
        depth = actor->m_lodNear;
    f32 nearD = actor->m_lodNear * 0.5f;
    f32 farD = actor->m_lodFar * 0.5f;
    f32 lo = g_actorLodBias_002EED1C * nearD + nearD;
    f32 hi = g_actorLodBias_002EED1C * farD + farD;
    if (lo > depth)
        depth = lo;
    if (depth > hi)
        depth = hi;
    actor->m_lod = (depth - lo) / (hi - lo) * 2.0f;
    if (actor->m_lodMin > actor->m_lod)
        actor->m_lod = actor->m_lodMin;
    if (actor->m_lod > actor->m_lodMax)
        actor->m_lod = actor->m_lodMax;
    header = actor->m_header;
    if (header->m_type != 0x5F && (g_actorGamePointers_002EEC54->m_flags & 0x30))
        actor->m_lod = 0.0f;
    if (!(1.0f > actor->m_lod) && !lodBias && !(actor->m_lodMin >= actor->m_lodMax)) {
        actor->m_drawFlags = (actor->m_drawFlags & ~4) | 2;
    } else {
        actor->m_drawFlags = (actor->m_drawFlags & ~2) | 4;
    }
    if (!lodBias) {
        SX2ActorAI* ai = actor->m_ai;
        if (ai != NULL) {
            SX2Actor* player = g_actorGamePointers_002EEC54->m_player;
            if (actor == player || ai->m_chainParent == player->m_ai || ai->m_chainNext == player->m_ai ||
                header->m_type == 0x5F)
                actor->m_drawFlags = (actor->m_drawFlags & ~2) | 4;
        }
    }
    if (actor->m_singleMatrixSet)
        actor->m_drawFlags = (actor->m_drawFlags & ~4) | 2;
    if (actor->m_ai == NULL)
        actor->m_drawFlags &= ~4;
    if (header->m_category == 0xF) {
        if (actor->m_148 == 0xB9)
            actor->m_12C = 50.0f;
        if (g_actorDebugSettings_002EF594->m_158 != 0) {
            if (view->m_dt == g_actorFrameTime_002EECA4 && !(g_actorGameFlags_002EED30 & 1))
                actor->m_12C = 5.0f;
        } else {
            actor->m_drawFlags &= ~6;
            actor->m_12C = 10.0f;
        }
    }
    g_actorBoneBuffer = actor->m_matrices;
    if (actor->m_ai != NULL) {
        if (g_actorHalfRateSkeletons != 0 && (actor->m_drawFlags & 2) && !((actor->m_id ^ g_actorFrame_002EEC88) & 1))
            actor->m_ai->Reset();
        else
            actor->m_ai->UpdateSkeleton((u8)((actor->m_drawFlags >> 2) & 1), 100);
    } else {
        Actor_StoreWorldMatrix(actor, &view->m_camera);
    }
}

// Prepares an actor for drawing once per frame (again while paused): swaps its
// matrix sets, gathers its lights, picks its detail from the camera depth and
// updates the skeleton; then, unless faded out, submits it with its LOD.
// `held`: the actor has an owner (lights, depth and flag 0x200 come from it).
// "prep": gamepointers 0x40000100 (also the global), the actor 0x40100000 (header 0x4B000000, zone
// 0x4E000000, AI 0x4C000000), its owner / the player 0x40200000, the view 0x4A100000, debug 0x4A300000.
// PON_FIXTURE prep: poke=0x002EEC54:0x40000100 poke=0x40000100:{0|0x10|0x100|0x20} poke=0x40000264:{0|0x4A000000} poke=0x4A000040:{0|1}
// PON_FIXTURE prep: poke=0x40000244:{0x40100000|0x40200000|0x40200000} poke=0x40200178:0x4C100000
// PON_FIXTURE prep: poke=0x4010008C:{0|0x20|0x100|0x40|0x420|0x246|0x24} poke=0x40100178:{0|0x4C000000|0x4C000000}
// PON_FIXTURE prep: poke=0x4C0005F8:{0|0|0|0x8000} poke=0x4C000680:{0|0|0x4C100000} poke=0x4C000684:{0|0|0x4C100000}
// PON_FIXTURE prep: poke=0x40100144:0x4B000000 poke=0x4B000028:{0xF|1|0xF} poke=0x4B00002C:{4|0x5F|1|1} poke=0x4B000048:0x4B100000
// PON_FIXTURE prep: poke=0x4B100040:{0x4D000000|0x4D000000|0x4D000000|0} poke=0x401001A0:0x4E000000 poke=0x4E000000:{0|0x4000} poke=0x4E0000E0:int
// PON_FIXTURE prep: poke=0x40100120:float poke=0x40100124:float poke=0x40100128:float
// PON_FIXTURE prep: stub=0x000A7E6C:{0x4A100000} poke=0x4A100288:0x4A200000 poke=0x4A2002D4:{4|0|1}
// PON_FIXTURE prep: poke=0x4A1002B0:{0x3D088889|0x3F800000} poke=0x002EECA4:{0x3D088889|0x3F800000}
// PON_FIXTURE prep: poke=0x4A100258:float poke=0x4A10025C:float poke=0x4A100260:float poke=0x4A100268:float poke=0x4A100270:float
// PON_FIXTURE prep: execute=0x001115A2 poke=0x002EED1C:{0|0x3F800000|0x40000000}
// PON_FIXTURE prep: poke=0x40100150:{0x42C80000|0x447A0000|0x41200000} poke=0x40100154:{0x447A0000|0x44FA0000|0x42C80000}
// PON_FIXTURE prep: poke=0x4010015C:{0|0x3F800000|0x40000000} poke=0x40100160:{0x40000000|0|0x3F800000|0x40000000}
// PON_FIXTURE prep: poke=0x401004CC:{0|1|0|0} poke=0x40100148:{0xB9|0} poke=0x002EF594:0x4A300000
// PON_FIXTURE prep: poke=0x4A300158:{0|1} poke=0x4A3001A8:{0|1|1} poke=0x4A300328:{0|1} poke=0x002EED30:{0|1|0}
// PON_FIXTURE prep: poke=0x00307128:{0|1} poke=0x4010014C:int poke=0x002EEC88:int
// PON_FIXTURE prep: poke=0x401003F4:{0x40200000|0x40200000|0} poke=0x4020008C:int poke=0x402003B8:int poke=0x40200130:float
// PON_FIXTURE prep: poke=0x40100130:float poke=0x40100134:{0x3F800000|0x3F000000|0x3F400000|0x3F7FFFFF}
// PON_FIXTURE prep: poke=0x40100138:{0|0|0x40000000|0x3F000000|0x3F800000}
// PON_FIXTURE prep: poke=0x4010013C:{0x40000000|0x42800000|0x43800000|0x3F800000|0x40400000|0xC0000000}
// PON_FIXTURE prep: poke=0x40100140:{0x40000000|0x42800000|0x43800000|0x40C00000}
// PON_TEST: args=0x40000100,0x40100000,{0|1|0},int ret=void use=prep seeds=1024 deref=0x000AD412:1:12
PON_FUNC(0x000AF5B3) void Actor_PrepareDraw(SX2ActorGamePointers* gp, SX2Actor* actor, u8 held, s32 unused) {
    if (actor->m_drawFlags & 0x100)
        return;
    if (actor->m_ai != NULL && (actor->m_ai->m_flags5F8 & 0x8000)) {
        g_actorBoneBuffer = actor->m_matrices;
        actor->m_ai->UpdateSkeleton(0, 100);
        return;
    }
    u8 lodBias = gp->m_164 != NULL && gp->m_164->m_40 != 0;
    SX2ActorRenderView* view = Render_CurrentView_000A7E6C();
    u32 flags = actor->m_drawFlags;
    if (!(flags & 0x20) || (g_actorGameFlags_002EED30 & 1)) {
        actor->m_drawFlags = flags | 0x20;
        if (g_actorDebugSettings_002EF594->m_328 != 0) {
            if (!held)
                g_actorDebugPrepared_002EF690++;
            else
                g_actorDebugPreparedHeld_002EF69C++;
        }
        Actor_PrepareSkeleton(actor, held, lodBias, view);
    }
    u32 saved = actor->m_drawFlags;
    if (actor->m_header->m_type != 0x5F && (g_actorGamePointers_002EEC54->m_flags & 0x30))
        actor->m_lod = 0.0f;
    if (g_actorDebugSettings_002EF594->m_1A8 != 0) {
        if (g_actorGamePointers_002EEC54->m_flags & 0x100) {
            actor->m_distanceFade = 1.0f;
        } else if (!(g_actorGameFlags_002EED30 & 1)) {
            if (g_actorFadeDistance_002D4B20 > actor->m_viewDepth) {
                actor->m_distanceFade = actor->m_distanceFade - g_actorFadeStep_002D4B1C;
                if (g_actorFadeMin_002D4B18 > actor->m_distanceFade)
                    actor->m_distanceFade = g_actorFadeMin_002D4B18;
            } else {
                actor->m_distanceFade = actor->m_distanceFade + g_actorFadeStep_002D4B1C;
                if (actor->m_distanceFade > 1.0f)
                    actor->m_distanceFade = 1.0f;
            }
        }
        if (actor->m_fadeFrames != 0.0f) {
            if (!(g_actorGameFlags_002EED30 & 1)) {
                actor->m_fade = (actor->m_fadeTarget - actor->m_fade) * (1.0f / actor->m_fadeFrames) + actor->m_fade;
                actor->m_fadeFrames = actor->m_fadeFrames - 1.0f;
                if (0.0f > actor->m_fadeFrames) {
                    actor->m_fadeFrames = 0.0f;
                    actor->m_fade = actor->m_fadeTarget;
                }
            }
        } else {
            actor->m_fade = actor->m_fadeTarget;
            actor->m_drawFlags = saved & ~0x400;
        }
        f32 alpha = actor->m_fade * actor->m_distanceFade;
        if (128.0f > alpha && alpha >= 0.0f) {
            u8 a = (u8)(s32)alpha;
            if (a > 0x80 || a <= 2) {
                actor->m_drawFlags = saved;
                return;
            }
        }
    }
    Actor_Submit_0016E413(actor, (s32)actor->m_lod);
    actor->m_drawFlags = saved;
}

// ---- effects and reactions ----------------------------------------------------------------------------------
// particleEngineCreateEffect (0x00138049) through the platform slot 0x002EF3E0.
extern SX2ActorEmitter* (*g_actorCreateEffect_002EF3E0)(s32 id, const Vec3* pos, const Vec3* dir, SX2ActorEmitter* parent,
                                                        const Mat4* matrix, u32 flags, void* sector,
                                                        SX2ActorEmitter** handle);
PON_REF(0x002EF3E0, &g_actorCreateEffect_002EF3E0);

// Starts particle effect `id` at the actor's hardpoint (following it when
// `follow`); nothing when *handle already holds an effect (returned instead).
// PON_FIXTURE fx: poke=0x40000144:0x4B000000 poke=0x4B000048:0x4B100000 poke=0x4B100040:0x4D000000
// PON_FIXTURE fx: poke=0x4D000040:{1|1|0} poke=0x4D000044:0x4D100000 poke=0x4D100000:{4|7} poke=0x40000178:0 poke=0x400001A0:int
// PON_FIXTURE fx: poke=0x4D100008:float poke=0x4D100018:float poke=0x4D100028:float poke=0x4D100038:float poke=0x4D10003C:float poke=0x4D100040:float
// PON_FIXTURE fx: execute=0x000AF14C,0x001101ED,0x001121A1,0x00110AB3,0x00110192,0x00110A64,0x0011209F
// PON_FIXTURE fx: poke=0x002EF3E0:0x7C100000 stub=0x7C100000:{0|0x4E000000|0x4E000000} poke=0x4E100000:{0|0|0x4E200000}
// PON_TEST: args={0x40000000|0x40000000|0},{0x11|-1|3},{4|7|4},{0|1},{0x4E100000|0x4E100000|0} ret=ptr use=fx seeds=256
// PON_TEST: deref=0x7C100000:1:12 deref=0x7C100000:4:64
PON_FUNC(0x000AFC62) SX2ActorEmitter* Actor_StartEffect(SX2Actor* actor, s32 id, s32 hardpoint, u8 follow,
                                                       SX2ActorEmitter** handle) {
    if (actor == NULL || id == -1)
        return NULL;
    if (handle != NULL && *handle != NULL)
        return *handle;
    Mat4 m;
    if (!actor->GetHardpointMatrix(hardpoint, &m, 0))
        return NULL;
    Vec3 pos;
    pos.x = m.m[12];
    pos.y = m.m[13];
    pos.z = m.m[14];
    SX2ActorEmitter* e;
    if (follow)
        e = g_actorCreateEffect_002EF3E0(id, &pos, NULL, NULL, &m, 0x48400000, actor->m_zone, handle);
    else
        e = g_actorCreateEffect_002EF3E0(id, &pos, NULL, NULL, NULL, 0x40400000, actor->m_zone, handle);
    if (e == NULL)
        return NULL;
    if (!follow)
        e->m_flags1A8 = 0x200;
    e->m_owner = actor;
    e->m_id = (s16)hardpoint;
    return e;
}

PON_REF(0x00091BCD, &SX2ActorAIHeader::OnHurt);
PON_REF(0x0008D61F, &SX2ActorAIHeader::OnAttacked);
PON_REF(0x0009C298, &SX2ActorBrain::IsAlly);
PON_REF(0x00080328, &SX2ActorAI::PlayEffect);
Vec2* Actor_Facing_00022DA9(Vec2* out, const SX2Actor* actor);   // CharacterScripts.cpp's Cs_Fn_00022DA9
PON_REF(0x00022DA9, &Actor_Facing_00022DA9);
u8 Weapon_IsBullet_00049764(s32 type, s32 withPistolBullets);
PON_REF(0x00049764, &Weapon_IsBullet_00049764);

// A projectile passed the actor (`distSq` its squared distance): within 350 the
// actor's AI is told (OnHurt with -1) about its shooter unless they are allies;
// an alert AI with brain flag 0x4000 also turns to face along the shooter's
// facing (effect 0xCE5) unless the projectile is a bullet.
// PON_FIXTURE near: poke=0x40000498:{1|1|0} poke=0x401003F8:{0x40200000|0x40200000|0x40000000|0}
// PON_FIXTURE near: poke=0x4000016C:0x4A000000 poke=0x4A00005C:0x4A100000 poke=0x4020016C:0x4A200000 poke=0x4A20005C:0x4A300000
// PON_FIXTURE near: stub=0x0009C298:{0|1|0} poke=0x40000178:{0x4C000000|0x4C000000|0}
// PON_FIXTURE near: poke=0x4A100098:{3|3|1} poke=0x4A100330:{0x4000|0x4000|0xFFFFBFFF} poke=0x40100144:0x4B000000 poke=0x4B00002C:int
// PON_FIXTURE near: stub=0x00049764:{0|1|0} stub=0x00112CEF:f{0|90|-45.5}
// PON_FIXTURE near: out=0x00022DA9:0:float out=0x00022DA9:0@4:float
// PON_TEST: args=0x40000000,{0x47EF4100|0x47EF4200|0|0x7FC00000|0x42C80000},int,0x40100000 ret=void use=near seeds=256
PON_FUNC(0x000AFD1F) void Actor_OnProjectileNear(SX2Actor* actor, f32 distSq, f32 radius, SX2Actor* projectile) {
    if (!actor->m_active)
        return;
    if (actor == projectile->m_shooter || !(122500.0f > distSq))
        return;
    actor->m_aiHeader->OnHurt(projectile->m_shooter, -1, 2);
    if (projectile->m_shooter == NULL)
        return;
    if (projectile->m_shooter->m_aiHeader->m_brain->IsAlly(actor->m_aiHeader->m_brain))
        return;
    actor->m_aiHeader->OnAttacked(projectile->m_shooter, 2);
    if (actor->m_ai == NULL)
        return;
    SX2ActorBrain* brain = actor->m_aiHeader->m_brain;
    if (brain->m_98 != 3 || !((brain->m_330 >> 14) & 1))
        return;
    Vec2 d;
    Actor_Facing_00022DA9(&d, projectile);
    d.x = d.x * -1.0f;
    d.y = d.y * -1.0f;
    if (Weapon_IsBullet_00049764(projectile->m_header->m_type, 1))
        return;
    actor->m_ai->PlayEffect(0xCE5, 20.0f, (f32)d.HeadingDegreesUnit());
}

// The player's (FightAI) speed factor: stats +0x4A / 100, times stats +0x4C / 100
// while the AI flag 0x100 is set (hypothesis: focus).
// PON_TEST: ret=float poke=0x002EEC54:0x40000000 poke=0x40000144:0x40100000 poke=0x40100178:{0x4C000000|0}
// PON_TEST: poke=0x4C000864:0x4D000000 poke=0x4D00005A:int poke=0x4C0005D5:{0|1|0xFF} poke=0x4D00005C:int
PON_FUNC(0x000AFE45) f32 Actor_PlayerSpeedFactor() {
    SX2ActorAI* ai = g_actorGamePointers_002EEC54->m_player->m_ai;
    SX2ActorFightStats* stats = &ai->m_fightAI->m_stats;
    f32 v = (f32)stats->m_4A * 0.01f;
    __asm__("" : "+r"(ai));   // the original tests the AI after using it
    if (ai != NULL && (((u8*)&ai->m_flags5D4)[1] & 1))
        v = (f32)stats->m_4C * 0.01f * v;
    return v;
}

// ---- physics update -----------------------------------------------------------------------------------------
// SX3Collide (unknown/SX3Collide.cpp) as far as used here.
struct SX2ActorHitObject {         // a breakable object (gameRimExeBgObj)
    u8 m_00[0x30];
    Vec3 m_pos;                // 0x30
    u8 m_3C[0x6C - 0x3C];
    struct SX2ActorHitObjectInfo {
        u32 m_00;
        char m_name[1];        // 0x04
    }* m_info;                 // 0x6C
    s16 m_health;              // 0x70
};
PON_OFFSET(SX2ActorHitObject, m_health, 0x70);
struct SX2ActorCollide {
    u8 m_00[0xBC];
    u32 m_flags;               // 0xBC: 1 hit an object, 2 hit the level
    u8 m_C0[0xD0 - 0xC0];
    SX2ActorHitObject* m_object;   // 0xD0
    u8 m_D4[0xE8 - 0xD4];
    struct SX2ActorHitMaterial {
        u32 m_00;
        char m_name[1];        // 0x04
    }* m_material;             // 0xE8
};
PON_OFFSET(SX2ActorCollide, m_material, 0xE8);
// SX3Collide_Sweep (0x00047263): the callers here push four more zero words.
SX2ActorCollide* SX3Collide_Sweep_Actor_00047263(Vec3* start, Vec3* end, f32 radius, s32 a4, s32 a5, s32 maxIterations,
                                                 SX2ActorCollide* c, u32 a8, u32 a9, s32 a10, s32 a11, s32 a12,
                                                 s32 a13);
PON_REF(0x00047263, &SX3Collide_Sweep_Actor_00047263);
// The folded empty function (a debug draw hook here).
void Actor_DebugDraw_00023ECD(s32 a1, s32 a2, const Vec3* p, f32 radius, f32 a5, f32 a6, s32 a7, s32 a8, f32 a9);
PON_REF(0x00023ECD, &Actor_DebugDraw_00023ECD);
PON_REF(0x000FC9BB, &SX2ActorController::IsRagdollIdle);
PON_REF(0x000FD6C0, &SX2ActorController::GetRagdollPosition);
PON_REF(0x000FED4C, &SX2ActorCollisionWorld::MoveCharacter);
PON_REF(0x0006AFF0, &SX2ActorAI::MoveBy);
PON_REF(0x000697FE, &SX2ActorAI::TakeHit);
x87 Acos_Actor_00023F1D(f32 x);
PON_REF(0x00023F1D, &Acos_Actor_00023F1D);
u8 Weapon_IsMelee_00049901(s32 type);
PON_REF(0x00049901, &Weapon_IsMelee_00049901);
u8 Weapon_IsTypeA8_00049697(s32 type);
PON_REF(0x00049697, &Weapon_IsTypeA8_00049697);
u8 Weapon_IsTypeAE_000496B6(s32 type);
PON_REF(0x000496B6, &Weapon_IsTypeAE_000496B6);
// Hurts an AI (SX2AnimPlayerCallback.cpp, 0x000B65AB) by *amount.
f32 Actor_Hurt_000B65AB(s32 type, SX2ActorAI* ai, s32* amount);
PON_REF(0x000B65AB, &Actor_Hurt_000B65AB);
extern s32 g_actorHurtType_002D0668;
PON_REF(0x002D0668, &g_actorHurtType_002D0668);
// Damages breakable objects (another file).
void BgObj_Damage_000C3549(SX2ActorGamePointers* gp, SX2ActorHitObject** objects, s32 count, f32 damage,
                           const Vec3* pos, f32 force, s32 a7, s32 a8);
PON_REF(0x000C3549, &BgObj_Damage_000C3549);
// The nav mesh manager (SX3NavMesh.h, 0x00300830): mesh count and lowest vertex.
extern s32 g_actorNavMeshCount_00303AF0;
PON_REF(0x00303AF0, &g_actorNavMeshCount_00303AF0);
extern f32 g_actorNavMinY_00303B00;
PON_REF(0x00303B00, &g_actorNavMinY_00303B00);
// The action kinds (Skeleton.cpp's g_skActionKinds, 12 bytes each).
struct SX2ActorActionKind {
    u8 m_flag;
    u8 m_01[3];
    s32 m_04, m_08;
};
extern const SX2ActorActionKind g_actorActionKinds_002858D0[];
PON_REF(0x002858D0, &g_actorActionKinds_002858D0);
extern "C" int sprintf(char* buffer, const char* format, ...);
extern "C" char* strcat(char* dst, const char* src);

static __forceinline void Actor_FollowPlacement(SX2Actor* actor) {
    SX2ActorAI* ai = actor->m_ai;
    actor->m_pos = ai->m_pos;
    actor->m_pos.x = actor->m_pos.x + actor->m_ai->m_2C4.x;
    actor->m_pos.y = actor->m_ai->m_2C4.y + actor->m_pos.y;
    actor->m_pos.z = actor->m_ai->m_2C4.z + actor->m_pos.z;
    actor->m_pos.y = actor->m_pos.y - 42.5f;
}

static __forceinline void Actor_TracePoints(SX2Actor* actor) {
    actor->m_F0 = actor->m_ai->m_2C4;
    actor->m_FC = actor->m_ai->m_2D0;
    actor->m_ai->m_matrix.TransformPoint(&actor->m_F0, &actor->m_F0);
    actor->m_ai->m_matrix.TransformPoint(&actor->m_FC, &actor->m_FC);
}

static __forceinline void Actor_BodyCentre(SX2Actor* actor) {
    actor->m_centre = actor->m_pos;
    SX2ActorAI* ai = actor->m_ai;
    actor->m_centre.y = (ai->m_bones[0].y - (ai->m_bones[13].y + ai->m_bones[12].y) * 0.5f) * 0.5f + actor->m_F0.y;
}

// The controller moved the actor: the floor, slopes, walls, then the actor
// follows its AI placement and takes fall damage.
static __forceinline void Actor_UpdateController(SX2Actor* actor) {
    actor->m_flags &= ~0x100;
    u32 flags = actor->m_flags;
    if (g_actorDebugSettings_002EF594->m_314 == 4) {
        Actor_TracePoints(actor);
        actor->m_pos = actor->m_ai->m_pos;
        actor->m_world = actor->m_ai->m_matrix;
        Actor_BodyCentre(actor);
        if (actor->m_flags & 1) {
            actor->m_ai->m_flags5D8 |= 0x10000;
            actor->m_ai->m_flags5D8 &= ~0x8000;
        }
    } else if (!(flags & 1) && g_actorDebugSettings_002EF594->m_120 == 0) {
        SX2ActorAI* ai = actor->m_ai;
        if ((ai->m_flags5D8 & 0x10000) && ai->m_chainParent == NULL && ai->m_chainNext == NULL &&
            g_actorActionKinds_002858D0[ai->m_380].m_flag == 0 && 0.98f > actor->m_floorNormal.y) {
            // Standing on a steep slope: pushed out along the floor normal.
            f32 dz = ai->m_pos.z - actor->m_pos.z;
            f32 dx = ai->m_pos.x - actor->m_pos.x;
            f32 d = actor->m_floorNormal.z * dz + actor->m_floorNormal.x * dx + actor->m_floorNormal.y * 0.0f;
            if (d > 0.0f) {
                f32 s = 0.0f - d * 1.1f;
                Vec3 v;
                v.x = actor->m_floorNormal.x * s;
                v.y = actor->m_floorNormal.y * s;
                v.z = actor->m_floorNormal.z * s;
                ai->MoveBy(&v);
            }
        }
        Mat4 m;
        m = actor->m_ai->m_matrix;
        SX2ActorMoveResult res;
        g_actorGamePointers_002EEC54->m_collisionWorld->MoveCharacter(&res, actor, &m);
        Vec3 d;
        ai = actor->m_ai;
        d.x = m.m[12] - ai->m_pos.x;
        d.y = m.m[13] - ai->m_pos.y;
        d.z = m.m[14] - ai->m_pos.z;
        Actor_SetPosition(actor, &d, 0, 0, 0);
        actor->m_flags &= ~0x200;
        actor->m_ai->m_flags5D8 &= ~0x8000;
        if (res.m_onGround) {
            u32 group, index;
            actor->m_floorEntry = SX2DecodeMaterial(res.m_floorMaterial, &group, &index, &actor->m_floorMaterial);
            u32 floor = res.m_floorMaterial2;
            actor->m_floorFlags = ((s32)floor >> 16) & 0xFFFF;
            actor->m_floorMaterial2 = floor;
            actor->m_floorNormal = res.m_floorNormal;
            if (actor->m_floorMaterial2 & 0x40) {
                actor->m_ai->m_flags5D8 &= ~0x10000;
                actor->m_flags |= 0x100;
                Vec3 dir = actor->m_ai->m_208;
                if (dir.z * dir.z + dir.y * dir.y + dir.x * dir.x > 0.001f) {
                    // Tilts the AI's +0x208 direction to run along the slope.
                    dir.Normalize_00023E46();
                    f32 c = actor->m_floorNormal.z * dir.z + actor->m_floorNormal.y * dir.y +
                            actor->m_floorNormal.x * dir.x;
                    f32 angle = (f32)(((x87)90.0f - Acos_Actor_00023F1D(c) * (x87)57.2957763671875f) * (x87)0.9f);
                    Vec3 axis;
                    axis.x = actor->m_floorNormal.z * dir.y - dir.z * actor->m_floorNormal.y;
                    axis.y = actor->m_floorNormal.x * dir.z - actor->m_floorNormal.z * dir.x;
                    axis.z = dir.x * actor->m_floorNormal.y - actor->m_floorNormal.x * dir.y;
                    axis.Normalize_00023E46();
                    actor->m_ai->m_208.RotateAboutAxis(&axis, angle);
                }
            } else {
                actor->m_ai->m_flags5D8 |= 0x10000;
                actor->m_flags |= 0x200;
            }
        } else {
            actor->m_ai->m_flags5D8 &= ~0x10000;
            actor->m_floorEntry = NULL;
            actor->m_floorMaterial = NULL;
            ai = actor->m_ai;
            SX2ActorFightAI* f = ai->m_fightAI;
            if (f != NULL)
                f->m_stats.m_fallStart = ai->m_35C;
        }
        ai = actor->m_ai;
        if (res.m_hitWall) {
            ai->m_flags5D8 |= 0x8000;
            actor->m_ai->m_wallNormal = res.m_wallNormal;
            actor->m_ai->m_wallPosition = res.m_wallPosition;
            actor->m_ai->m_flags5F8 &= ~0x400;
        } else {
            ai->m_flags5F8 &= ~0x2000;
        }
        Actor_TracePoints(actor);
    } else {
        actor->m_ai->m_flags5D8 |= 0x10000;
        actor->m_ai->m_flags5D8 &= ~0x8000;
        actor->m_ai->m_flags5F8 &= ~0x2000;
        actor->m_controller->SetPositionFromActor();
    }
    Actor_FollowPlacement(actor);
    actor->m_world = actor->m_ai->m_matrix;
    Actor_BodyCentre(actor);
    if (g_actorDebugSettings_002EF594->m_314 == 4 || actor->m_94 == -1)
        return;
    SX2ActorAI* ai = actor->m_ai;
    if (ai->m_flags5D4 & 0x400000)
        return;
    SX2ActorFightAI* f = ai->m_fightAI;
    f32 fall = ai->m_35C - ai->m_pos.y;
    f32 deadly = (f32)f->m_stats.m_deadlyFall;
    f32 safe = (f32)f->m_stats.m_safeFall;
    if (fall > deadly) {
        s32 amount = 100000;
        s32 saved2C8 = g_actorDebugSettings_002EF594->m_2C8;
        s32 savedD4 = g_actorDebugSettings_002EF594->m_D4;
        g_actorDebugSettings_002EF594->m_D4 = 0;
        g_actorDebugSettings_002EF594->m_2C8 = 0;
        Actor_Hurt_000B65AB(g_actorHurtType_002D0668, actor->m_ai, &amount);
        g_actorDebugSettings_002EF594->m_D4 = savedD4;
        g_actorDebugSettings_002EF594->m_2C8 = saved2C8;
        return;
    }
    if (f->m_stats.m_fallStart == 0.0f || !(ai->m_flags5D8 & 0x10000))
        return;
    f32 drop = ai->m_fightAI->m_stats.m_fallStart - ai->m_pos.y;
    ai->m_fightAI->m_stats.m_fallStart = 0.0f;
    if (drop > safe)
        actor->m_ai->TakeHit((drop - safe) / (deadly - safe) * (f32)f->m_stats.m_maxHealth, NULL, 0);
}

// Actors without a controller: dropped weapons fall onto the level; anything
// that falls 10000 below the nav meshes is removed; bullets sweep for hits.
static __forceinline void Actor_UpdateFree(SX2Actor* actor) {
    u32 zoneFlags = actor->m_zone->m_flags;
    if ((zoneFlags & 0x10003) == 0x10003 && !(zoneFlags & 4)) {
        SX2ActorHeader* header = actor->m_header;
        s32 type = header->m_type;
        if (header->m_category == 3 || type == 0xB1 || Weapon_IsMelee_00049901(type) ||
            Weapon_IsThrowable_0004994A(type) || Weapon_IsTypeA8_00049697(type) || Weapon_IsTypeAE_000496B6(type)) {
            // The original leaves `drop` uninitialised (stale stack) before frame 2.
            f32 drop = 0.0f;
            if (g_actorGamePointers_002EEC54->m_frame > 1)
                drop = -15.0f;
            actor->m_flags &= ~0x200;
            actor->m_pos.y = drop + actor->m_pos.y;
            actor->m_world.m[12] = actor->m_pos.x;
            actor->m_world.m[13] = actor->m_pos.y;
            actor->m_world.m[14] = actor->m_pos.z;
            Vec3 from = actor->m_D8;
            Vec3 to = actor->m_pos;
            from.y = actor->m_header->m_54 * 0.125f + from.y;
            to.y = to.y - actor->m_header->m_54 * 0.125f;
            if (from.y == 0.0f)
                from.y = 0.1f;
            if (to.y == 0.0f)
                to.y = 0.1f;
            SX3Collide_Sweep_Actor_00047263(&from, &to, 0.0f, 0, 0, 0, actor->m_collide, 0x1000, 0x1000, 0, 0, 0, 0);
            if (actor->m_collide->m_flags & 2) {
                actor->m_D8 = from;
                actor->m_D8.y = actor->m_header->m_54 * 0.125f + actor->m_D8.y;
                actor->m_pos = actor->m_D8;
                actor->m_flags |= 0x200;
                actor->m_world.m[12] = actor->m_D8.x;
                actor->m_world.m[13] = actor->m_D8.y;
                actor->m_world.m[14] = actor->m_D8.z;
            }
        }
        s32 ammo;
        if (actor->m_weaponFX != NULL && (ammo = actor->m_94) != -1 && g_actorNavMeshCount_00303AF0 != 0 &&
            g_actorNavMinY_00303B00 - 10000.0f > actor->m_world.m[13]) {
            SX2ActorGamePointers* gp = g_actorGamePointers_002EEC54;
            u8 quiet = 1;
            switch (gp->m_level) {
            case 4:
            case 7:
            case 14:
                if (gp->m_section == 1)
                    quiet = 0;
                break;
            case 5: {
                s32 section = gp->m_section;
                if (section == 3)
                    quiet = 0;
                if (section == 1)
                    quiet = 0;
                if (section == 5)
                    quiet = 0;
                if (section == 0)
                    quiet = 0;
                break;
            }
            case 6:
                if (gp->m_section == 2)
                    quiet = 0;
                break;
            case 10: {
                s32 section = gp->m_section;
                if (section == 5)
                    quiet = 0;
                if (section == 1)
                    quiet = 0;
                break;
            }
            }
            char buf[128];
            sprintf(buf,
                    actor->m_46C != 0 ? "PHYSICS ACTOR (%s) (POS=%.1f,%.1f,%.1f) (TIME=%d) hit deep fryer\n"
                                      : "ACTOR (%s) (POS=%.1f,%.1f,%.1f) (TIME=%d) hit deep fryer\n",
                    actor->m_header->m_name, (f64)actor->m_108.x, (f64)actor->m_108.y, (f64)actor->m_108.z, ammo);
            if (g_actorNavMinY_00303B00 > actor->m_108.y) {
                strcat(buf, " *** BECAUSE IT WAS SPAWNED IN THE FRYER ***");
                quiet = 0;
            }
            if (!quiet)
                RimTrace(buf);
            actor->m_94 = -1;
            actor->m_98 = -1.0f;
            actor->m_weaponFX->m_ammo = 0;
            actor->m_weaponFX->m_9E = 0;
            actor->m_weaponFX->m_98 = 300.0f;
        }
    }
    if (actor->m_header->m_category == 0xF) {
        SX3Collide_Sweep_Actor_00047263(&actor->m_D8, &actor->m_pos, 0.0f, 0, 0, 0, actor->m_collide, 0xF102,
                                        0x20001000, 0, 0, 0, 0);
        if (actor->m_collide->m_flags & 1) {
            actor->m_pos = actor->m_D8;
            actor->m_flags |= 0x200;
            actor->m_world.m[12] = actor->m_D8.x;
            actor->m_world.m[13] = actor->m_D8.y;
            actor->m_world.m[14] = actor->m_D8.z;
            SX2ActorHitObject* hit = actor->m_collide->m_object;
            BgObj_Damage_000C3549(g_actorGamePointers_002EEC54, &hit, 1, 40.0f, &actor->m_pos, 3.5f, 0, 0);
            if (g_actorDebugSettings_002EF594->m_214 != 0) {
                RimTrace("Bullet hit object %s, new health=%d, address 0x%x, position(%.1f,%.1f,%.1f), \n",
                         hit->m_info->m_name, (s32)hit->m_health, hit, (f64)hit->m_pos.x, (f64)hit->m_pos.y,
                         (f64)hit->m_pos.z);
                if (actor->m_collide->m_material != NULL)
                    RimTrace("FROM material %s,\n", actor->m_collide->m_material->m_name);
            }
        }
    }
    actor->m_centre = actor->m_pos;
}

// The per-frame physics of an actor (the actor comes in EAX: /GL convention).
// "phys": the actor 0x40000000 (AI 0x4C000000, FightAI 0x4E000000, header 0x4B000000, zone 0x4E100000,
// sweep record 0x4E200000), gamepointers 0x40100000, debug settings 0x4A300000.
// PON_FIXTURE phys: poke=0x40000170:{0|0|0|0|0x4A000000} poke=0x40000178:{0x4C000000|0x4C000000|0x4C000000|0x4C000000|0}
// PON_FIXTURE phys: poke=0x002EED30:{0|0|0|0|1} poke=0x002EF594:0x4A300000 poke=0x4A300124:{1|1|1|1|0} poke=0x4A30015C:{0|1}
// PON_FIXTURE phys: poke=0x4A300314:{0|0|0|0|4} poke=0x4A300120:{0|0|0|0|1} poke=0x4A3000D4:int poke=0x4A3002C8:int poke=0x4A300214:{0|1}
// PON_FIXTURE phys: poke=0x40000468:{0x4D000000|0x4D000000|0} stub=0x000FC9BB:{0|0|0|1}
// PON_FIXTURE phys: poke=0x4C000250:{-5|-6|-20|0|-100} out=0x000FD6C0:0:float out=0x000FD6C0:0@4:float out=0x000FD6C0:0@8:float
// PON_FIXTURE phys: poke=0x4C000214:float poke=0x4C000218:float poke=0x4C00021C:float poke=0x4C0002C4:float poke=0x4C0002C8:float
// PON_FIXTURE phys: poke=0x4C0002CC:float poke=0x4C0002D0:float poke=0x4C0002D4:float poke=0x4C0002D8:float
// PON_FIXTURE phys: poke=0x4C000040:float poke=0x4C000044:float poke=0x4C000050:float poke=0x4C000054:float poke=0x4C000060:float
// PON_FIXTURE phys: poke=0x4C000068:float poke=0x4C000070:float poke=0x4C000074:{0|0x42C80000|0xC3480000} poke=0x4C000078:float
// PON_FIXTURE phys: execute=0x00110BEC,0x00023E46 poke=0x4C000758:float poke=0x4C0007E8:float poke=0x4C0007F4:float
// PON_FIXTURE phys: poke=0x40000088:{0|1|0x100|0x201|0} poke=0x4C0005D8:{0|0x10000|0x18000|0x10000}
// PON_FIXTURE phys: poke=0x4C000680:{0|0|0|0x4C100000} poke=0x4C000684:{0|0|0|0x4C100000} poke=0x4C000380:{0|2|4|6}
// PON_FIXTURE phys: poke=0x4000040C:float poke=0x40000410:{0x3F000000|0x3F800000|0x3F7D70A4} poke=0x40000414:float
// PON_FIXTURE phys: poke=0x400000CC:float poke=0x400000D0:float poke=0x400000D4:float
// PON_FIXTURE phys: poke=0x40100000:0 poke=0x002EEC54:0x40100000 poke=0x401001BC:0x4E700000
// PON_FIXTURE phys: out=0x000FED4C:0:{0|1|0x100|0x101} out=0x000FED4C:0@4:int out=0x000FED4C:0@0xC:{0|0x40|0x12340040|0x10000}
// PON_FIXTURE phys: out=0x000FED4C:0@0x14:float out=0x000FED4C:0@0x18:float out=0x000FED4C:0@0x1C:float
// PON_FIXTURE phys: out=0x000FED4C:0@0x20:float out=0x000FED4C:0@0x24:float out=0x000FED4C:0@0x28:float
// PON_FIXTURE phys: out=0x000FED4C:0@0x2C:float out=0x000FED4C:0@0x30:float out=0x000FED4C:0@0x34:float
// PON_FIXTURE phys: out=0x000FED4C:2@0x30:float out=0x000FED4C:2@0x34:float out=0x000FED4C:2@0x38:float
// PON_FIXTURE phys: poke=0x4C000208:{0|0x3F800000|0x3F000000} poke=0x4C00020C:float poke=0x4C000210:{0|0x3F800000}
// PON_FIXTURE phys: stub=0x00023F1D:f{0|1|1.5} deref=0x00112E7C:0:12 deref=0x0006AFF0:0:12
// PON_FIXTURE phys: poke=0x4C000864:{0x4E000000|0x4E000000|0} poke=0x4E000424:{0|0x447A0000|0x43C80000} poke=0x4C00035C:{0x447A0000|0x43C80000|0|0x42C80000}
// PON_FIXTURE phys: poke=0x4C0005D4:{0|0|0x400000} poke=0x40000094:{0|-1|5} poke=0x4E000038:100 poke=0x4E00003C:{100|300} poke=0x4E000040:{500|1000}
// PON_FIXTURE phys: stub=0x000B65AB:f{0} stub=0x000697FE:f{0}
// PON_FIXTURE phys: poke=0x400001A0:0x4E100000 poke=0x4E100000:{0x10003|0x10007|3|0x10003} poke=0x40000144:0x4B000000
// PON_FIXTURE phys: poke=0x4B000028:{3|0xF|1|0x11} poke=0x4B00002C:{0xB1|5|0x20} stub=0x00049901:{0|1|0} stub=0x0004994A:{0|1|0}
// PON_FIXTURE phys: stub=0x00049697:{0|1|0} stub=0x000496B6:{0|1|0} poke=0x40100004:{0|1|2|5} poke=0x4B000054:float
// PON_FIXTURE phys: poke=0x400000D8:float poke=0x400000DC:{0|0x3F800000|0xC1700000} poke=0x400000E0:float poke=0x400001B0:0x4E200000
// PON_FIXTURE phys: poke=0x4E2000BC:{0|1|2|3} deref=0x00047263:0:12 deref=0x00047263:1:12
// PON_FIXTURE phys: poke=0x4000043C:{0|0x4E300000|0x4E300000} poke=0x00303AF0:{0|1|1} poke=0x00303B00:{0|0x461C4000|0x47C35000}
// PON_FIXTURE phys: poke=0x40000074:{0|0xC61C4000|0xC7C35000} poke=0x40100120:{4|5|6|7|10|14|3} poke=0x40100124:{0|1|2|3|5}
// PON_FIXTURE phys: poke=0x4000046C:{0|1} poke=0x40000108:float poke=0x4000010C:{0|0x47C35000|0xC7C35000} poke=0x40000110:float
// PON_FIXTURE phys: poke=0x4E2000D0:0x4E400000 poke=0x4E40006C:0x4E500000 poke=0x4E400070:int poke=0x4E400030:float
// PON_FIXTURE phys: poke=0x4E400034:float poke=0x4E400038:float poke=0x4E2000E8:{0|0x4E600000}
// PON_TEST: args=0x40000000 ret=void use=phys seeds=2048
PON_FUNC(0x000AFEA3) void Actor_UpdatePhysics(SX2Actor* actor) {
    if (actor->m_170 != NULL) {
        // Scripted: follows the AI placement.
        if (actor->m_ai != NULL) {
            Actor_TracePoints(actor);
            Actor_FollowPlacement(actor);
            actor->m_world = actor->m_ai->m_matrix;
        }
        actor->m_centre = actor->m_pos;
        if (g_actorDebugSettings_002EF594->m_15C != 0) {
            Actor_DebugDraw_00023ECD(1, 0, &actor->m_F0, actor->m_radius, 0.0f, 0.0f, 0, 0, 5.0f);
            Actor_DebugDraw_00023ECD(1, 0, &actor->m_FC, actor->m_radius, 0.0f, 0.0f, 0, 0, 5.0f);
        }
        return;
    }
    if ((g_actorGameFlags_002EED30 & 1) || g_actorDebugSettings_002EF594->m_124 == 0)
        return;
    SX2ActorController* controller = actor->m_controller;
    if (controller == NULL) {
        Actor_UpdateFree(actor);
        return;
    }
    if (!controller->IsRagdollIdle()) {
        Actor_UpdateController(actor);
        return;
    }
    // A ragdoll at rest: blend the AI back to it over five frames.
    if (actor->m_ai->m_250 > -5)
        return;
    f32 t = (f32)(-5 - actor->m_ai->m_250) * 0.1f;
    if (t > 1.0f)
        t = 1.0f;
    Vec3 p;
    actor->m_controller->GetRagdollPosition(&p);
    SX2ActorAI* ai = actor->m_ai;
    ai->m_target.x = (p.x - ai->m_target.x) * t + ai->m_target.x;
    ai->m_target.y = (p.y - ai->m_target.y) * t + ai->m_target.y;
    ai->m_target.z = (p.z - ai->m_target.z) * t + ai->m_target.z;
    actor->m_ai->m_pos = actor->m_ai->m_target;
    actor->m_pos = actor->m_ai->m_target;
    actor->m_pos.x = actor->m_pos.x + actor->m_ai->m_2C4.x;
    actor->m_pos.y = actor->m_ai->m_2C4.y + actor->m_pos.y;
    actor->m_pos.z = actor->m_ai->m_2C4.z + actor->m_pos.z;
    actor->m_pos.y = actor->m_pos.y - 42.5f;
    actor->m_centre = actor->m_pos;
    actor->m_world.m[12] = actor->m_pos.x;
    actor->m_world.m[13] = actor->m_pos.y;
    actor->m_world.m[14] = actor->m_pos.z;
}

// ---- health and focus ---------------------------------------------------------------------------------------
// PON_TEST: conv=thiscall this=0x40000000 ret=void poke=0x40000178:0x4C000000 poke=0x4C000864:0x4D000000 poke=0x4D000028:int
PON_FUNC(0x000B0F00) void SX2Actor::ResetHealth() {
    m_health = (f32)m_ai->m_fightAI->m_stats.m_maxHealth;
    m_healthCap = (f32)m_ai->m_fightAI->m_stats.m_maxHealth;
}

// PON_TEST: conv=thiscall this=0x40000000 args={0x41200000|0xC1200000|0x7FC00000|0} ret=void
// PON_TEST: poke=0x40000178:0x4C000000 poke=0x4C000864:0x4D000000 poke=0x4D000028:{100|50|0|-1}
// PON_TEST: poke=0x400003C0:{0x42C80000|0x42480000|0x7FC00000} poke=0x400003C4:{0x42C80000|0x42B40000|0x7FC00000}
PON_FUNC(0x000B0F2A) void SX2Actor::AddHealth(f32 amount) {
    f32 max = (f32)m_ai->m_fightAI->m_stats.m_maxHealth;
    f32 cap = m_healthCap + amount;
    cap = max > cap ? cap : max;
    m_healthCap = cap;
    f32 health = m_health + amount;
    m_health = cap > health ? health : cap;
}

// PON_TEST: conv=thiscall this=0x40000000 args={0x41200000|0xC1200000|0x7FC00000|0|0x42C80000} ret=void
// PON_TEST: poke=0x400003D0:{0x42C80000|0x41200000|0x7FC00000|0} poke=0x400003D4:{0x42C80000|0x42480000|0x7FC00000|0}
PON_FUNC(0x000B0F7D) void SX2Actor::UseFocus(f32 amount) {
    f32 v = m_focus - amount;
    if (0.0f > v)
        v = 0.0f;
    if (v > m_focusMax)
        v = m_focusMax;
    m_focus = v;
    if (v == 0.0f)
        g_actorFocusEmptyTime = 0.0f;
}

extern f32 g_actorFrameScale_002EED2C;
PON_REF(0x002EED2C, &g_actorFrameScale_002EED2C);
PON_REF(0x000B0F7D, &SX2Actor::UseFocus);

// The player's focus drains while the AI flag 0x100 is set, by a rate of the
// FightAI stats chosen by what the AI is doing.
// PON_TEST: conv=thiscall this=0x40000000 ret=void poke=0x002EEC54:0x40100000 poke=0x40100144:{0x40000000|0x40000000|0x40000000|0}
// PON_TEST: poke=0x40000178:{0x4C000000|0x4C000000|0x4C000000|0} poke=0x4C0005D4:{0x100|0x400300|0x200|0x1000100|0x900|0x4100|0x400000}
// PON_TEST: poke=0x4C000864:0x4D000000 poke=0x4C0006D4:{0|0x4E000000} poke=0x4E000034:0x4E100000 poke=0x4E100002:{0x1E89|0x1E81|0x1E76|0x1E77}
// PON_TEST: poke=0x4D0000BE:int poke=0x4D0000C2:int poke=0x002EED2C:{0x3F800000|0x3F000000} poke=0x4C000684:{0|0x4C100000}
// PON_TEST: poke=0x002EF594:0x4A300000 poke=0x4A300314:{4|0} poke=0x400003D0:float poke=0x400003D4:float
PON_FUNC(0x000B0FC2) void SX2Actor::DrainFocus() {
    if (this != g_actorGamePointers_002EEC54->m_player)
        return;
    SX2ActorAI* ai = m_ai;
    if (ai == NULL)
        return;
    u32 flags = ai->m_flags5D4;
    if (flags & 0x400200) {
        m_focus = 0.0f;
        m_focusMax = 0.0f;
    }
    if (!(flags & 0x100))
        return;
    SX2ActorFightStats* stats = &ai->m_fightAI->m_stats;
    s32 rate;
    SX2ActorAnimState* anim = ai->m_6D4;
    u16 id;
    if (anim != NULL && ((id = anim->m_info->m_id) == 0x1E89 || id == 0x1E81 || id == 0x1E76))
        rate = stats->m_focusDrainAnim;
    else if (flags & 0x1000000)
        rate = stats->m_focusDrain1000000;
    else if (flags & 0x800)
        rate = stats->m_focusDrain800;
    else if (flags & 0x4000)
        rate = stats->m_focusDrain4000;
    else
        rate = stats->m_focusDrain;
    f32 amount = (f32)stats->m_focusDrainScale * ((f32)rate * 0.01f) * g_actorFrameScale_002EED2C;
    if (ai->m_chainParent == NULL || g_actorDebugSettings_002EF594->m_314 == 4)
        UseFocus(amount);
}

// While the focus recovers after running out (until the time since then passes the cost).
// PON_TEST: conv=thiscall this=0x40000000 ret=u8 poke=0x002EEC54:0x40100000 poke=0x40100144:{0x40000000|0}
// PON_TEST: poke=0x40000178:0x4C000000 poke=0x4C000864:0x4D000000 poke=0x4D0000B8:{1000|500|-1|0}
// PON_TEST: poke=0x003069E8:{0|0x3F800000|0x3F000000|0x47C35000}
PON_FUNC(0x000B10D5) u8 SX2Actor::IsFocusRecovering() {
    if (this != g_actorGamePointers_002EEC54->m_player)
        return 0;
    return (f32)m_ai->m_fightAI->m_stats.m_focusCost * 0.001f > g_actorFocusEmptyTime;
}

// ---- creation -----------------------------------------------------------------------------------------------
void* operator new(unsigned int size, const char* file, int line) throw();   // 0x00046D5B (SXAlloc.cpp)
// FightCom (AnimEd\FightAI.cpp, 0x200 bytes).
struct SX2ActorFightCom {
    SX2ActorFightCom(SX2Actor* actor);         // 0x0005E854
    u8 m_000[0x200];
};
// The player state (SX3Player.h CSX3Player, through g_pPlayer) as far as used here.
class SX2ActorPlayer {
public:
    void CreateInventory();                    // 0x00048295
    void AddToInventory(SX2Actor* item);       // 0x000482CF
    void SetFlagACFor(s32 key);                // 0x000485C8
    u8 m_000[0x1C];
    s32 m_actorId;             // 0x1C
    u8 m_020[0xD8 - 0x20];
    SX2ActorInventory* m_inventory;    // 0xD8
    u8 m_0DC[0x120 - 0xDC];
    s32 m_120;                 // 0x120: 5 while a weapon is traded in (0x000B5B63)
};
PON_REF(0x00048295, &SX2ActorPlayer::CreateInventory);
PON_REF(0x000482CF, &SX2ActorPlayer::AddToInventory);
PON_REF(0x000485C8, &SX2ActorPlayer::SetFlagACFor);
extern SX2ActorPlayer* g_actorPlayer_002CF220;
PON_REF(0x002CF220, &g_actorPlayer_002CF220);
extern s32 g_actorCutscene_002EB6AC;
PON_REF(0x002EB6AC, &g_actorCutscene_002EB6AC);
class SX2ActorSkeletonLib {
public:
    void* FindSkeleton(const char* name);      // 0x0006EE26 (SkLib_FindSkeleton)
};
PON_REF(0x0006EE26, &SX2ActorSkeletonLib::FindSkeleton);
PON_REF(0x0005E7DF, &SX2ActorAI::SetFightMoodForClass);
class SX2ActorInventoryInit {
public:
    void Init();                               // 0x0003B26F (Inventory::Init)
};
PON_REF(0x0003B26F, &SX2ActorInventoryInit::Init);
const char* Identity_Actor_00040344(const char* s);
PON_REF(0x00040344, &Identity_Actor_00040344);
void __thiscall Mat4_SetIdentity_Actor_00068257(Mat4* m);
PON_REF(0x00068257, &Mat4_SetIdentity_Actor_00068257);
u8 Weapon_IsType4A_0004968E(s32 type);
PON_REF(0x0004968E, &Weapon_IsType4A_0004968E);
u8 Weapon_IsGun_00049856(s32 type, s32 withPistols);
PON_REF(0x00049856, &Weapon_IsGun_00049856);
SX2ActorCollide* SX3Collide_Create_Actor_00046D90(f32 value);
PON_REF(0x00046D90, &SX3Collide_Create_Actor_00046D90);
void AI_CreateHeader_00089B8B(SX2Actor* actor, u8 noBrain);
PON_REF(0x00089B8B, &AI_CreateHeader_00089B8B);
void __thiscall SX2Physics_CreateController_000FF05F(SX2ActorCollisionWorld* self, SX2Actor* actor);
PON_REF(0x000FF05F, &SX2Physics_CreateController_000FF05F);
void Actor_Fn_000BADBB();                      // stored in every new actor (+0x418)
PON_REF(0x000BADBB, &Actor_Fn_000BADBB);
extern "C" char* strncpy(char* dst, const char* src, u32 n);
PON_REF(0x000AFC62, &Actor_StartEffect);
PON_REF(0x000B0F00, &SX2Actor::ResetHealth);

// The last player actor created: its id and name (.bss of this file).
PON_DATA(0x003069BC) s32 g_actorLastPlayerId = 0;
PON_DATA(0x003069C0) char g_actorLastPlayerName[16] = {0};

// Creates an actor of `type` (an "ActorHeaders" record) in zone `zone` at
// `placement`: weapons are lifted (75, or 15 for guns), skinned actors get the
// animation player (AI), a character controller and an inventory; bullets go
// to the end of the actor list, everything else to its front.
// "make": gamepointers 0x40100000 (headers 0x4B000000, zones 0x4E000000), the new actor 0x40000000, its AI 0x4C000000.
// PON_FIXTURE make: poke=0x002EEC54:0x40100000 poke=0x40100154:0x4B000000 poke=0x4010014C:{0|0x40200000|0x40200000}
// PON_FIXTURE make: poke=0x40200080:{0|0x40300000} poke=0x40300080:0 poke=0x4010013C:0x4A000000 poke=0x4A00009C:0x4E000000
// PON_FIXTURE make: poke=0x4B000000:{1|0|0x41|0x301|0x101|0x40} poke=0x4B000028:{0xF|1|0x11|0x1E|5|0x1D} poke=0x4B000030:int
// PON_FIXTURE make: poke=0x4B000044:int poke=0x4B000054:float poke=0x4B000048:0x4B100000 poke=0x4B100040:0x4D000000
// PON_FIXTURE make: poke=0x4B000024:{0|0|0|0x7C200000}
// PON_FIXTURE make: poke=0x002EFB00:0x7C100000 stub=0x7C100000:{0x40000000|0x4A500000|0x40000000}
// PON_FIXTURE make: stub=0x00046D5B:{0x4C000000|0|0x4C000000}
// PON_FIXTURE make: stub=0x0006EE26:{0x4A700000} execute=0x00040344,0x001F9DF0
// PON_FIXTURE make: poke=0x002EF594:0x4A300000 poke=0x4A300314:{0|3|4} poke=0x4A300344:{0|1}
// PON_FIXTURE make: poke=0x40100160:0x4A800000 poke=0x401001BC:0x4A900000 poke=0x4010011C:int
// PON_FIXTURE make: stub=0x0004968E:{0|1|0} stub=0x00049856:{0|1|0} stub=0x00046D90:{0x4AA00000} out=0x00089B8B:0@0x16C:{0|0x4A900000}
// PON_FIXTURE make: poke=0x002CF220:0x4AB00000 poke=0x4AB000D8:int poke=0x002EEC5C:0x4AC00000
// PON_FIXTURE make: poke=0x4C0005B8:{0|0x4AD00000} poke=0x4AD00020:0x4AE00000 poke=0x4C000420:0x4AF00000
// PON_FIXTURE make: poke=0x4AF00070:{0|1|2} poke=0x4AF00074:{1|0} poke=0x4AF00078:2 poke=0x4AF0007C:{3|0} poke=0x4AF00080:1
// PON_FIXTURE make: poke=0x4AF00084:0 poke=0x4AF00088:2 poke=0x4AF0008C:1 poke=0x4AF00090:0 poke=0x4AF00094:3
// PON_FIXTURE make: poke=0x4AF00098:1 poke=0x4AF0009C:2 poke=0x4AF000A0:0 poke=0x4AF000A4:1
// PON_FIXTURE make: poke=0x4AE00004:float poke=0x4AE00010:float poke=0x4AE0001C:float poke=0x4AE00028:float
// PON_FIXTURE make: poke=0x4C0006EC:0x4A400000 poke=0x4A40001C:float poke=0x4A400098:float poke=0x4A400114:float
// PON_FIXTURE make: poke=0x4A400190:float poke=0x4A40020C:float poke=0x4A400288:float poke=0x4A400304:float
// PON_FIXTURE make: poke=0x4C0002E8:float poke=0x4C000864:{0|0x4A100000} poke=0x4000016C:{0|0x4A200000}
// PON_FIXTURE make: poke=0x4A120000:0 poke=0x4A100028:int
// PON_FIXTURE make: poke=0x4F000100:float poke=0x4F000130:float poke=0x4F000134:{0|0x42C80000} poke=0x4F000138:float
// PON_TEST: args={1|0xB2|5},{0|2},0x4F000100,{0|1|0},{0|1},int,{0|0x40400000},{0|1} ret=ptr use=make seeds=160
PON_FUNC(0x000B1110) SX2Actor* Actor_Create(s32 type, s32 zone, const Mat4* placement, u8 isPlayer, u8 noLift,
                                            s32 unused, SX2Actor* shooter, u8 noBrain) {
    SX2ActorGamePointers* gp = g_actorGamePointers_002EEC54;
    SX2ActorHeader* header = &gp->m_headers[type];
    f32 lift = 0.0f;
    switch (header->m_category) {
    case 1:
    case 2:
    case 3:
    case 0xD:
    case 0x11:
    case 0x13:
    case 0x14:
    case 0x17:
    case 0x18:
    case 0x19:
    case 0x1C:
    case 0x1D:
    case 0x1E:
        lift = (Weapon_IsType4A_0004968E(type) || Weapon_IsGun_00049856(type, 1)) ? 15.0f : 75.0f;
        break;
    }
    ActorHeader_LoadModels(header, 0);
    gp->m_actorCount++;
    if (header->m_category != 0xF)
        SXAlloc_SetThreadHeap(0, 0);
    SX2Actor* a = (SX2Actor*)g_pfnAlloc(0x4EC, "SX2Actor");
    SXAlloc_SetThreadHeap(-1, 1);
    memset(a, 0, 0x4EC);
    a->m_4E8 = 1;
    if (header->m_flags & 0x100)
        a->m_4E8 = 2;
    if (header->m_flags & 0x200)
        a->m_4E8 = 3;
    if (shooter != NULL)
        a->m_shooter = shooter;
    SX2Actor* head = gp->m_actors;
    SX2Actor* last = head;
    if (last != NULL) {
        while (last->m_next != NULL)
            last = last->m_next;
    }
    if (header->m_category == 0xF && head != NULL) {
        last->m_next = a;
        a->m_prev = last;
    } else {
        if (header->m_category != 0xF) {
            if (head != NULL)
                head->m_prev = a;
            a->m_next = gp->m_actors;
        }
        gp->m_actors = a;
    }
    Mat4_SetIdentity_Actor_00068257(&a->m_world);
    if (isPlayer) {
        gp->m_player = a;
        gp->m_tieUp.m_actor = a;
        g_actorPlayer_002CF220->m_actorId = a->m_id;
    }
    a->m_444 = 0;
    a->m_header = header;
    a->m_zone = a->m_homeZone = (SX2ActorZone*)&gp->m_geometry->m_groups[zone];
    a->m_12C = header->m_54;
    a->m_focus = 0.0f;
    a->m_focusMax = 0.0f;
    a->m_world = *placement;
    f32 y = a->m_world.m[13] + lift;
    a->m_world.m[13] = y;
    a->m_pos.y = y;
    a->m_pos.x = a->m_world.m[12];
    a->m_1A8 = 0.0f;
    a->m_pos.z = a->m_world.m[14];
    a->m_1A4 = 0;
    a->m_radius = 42.5f;
    a->m_F0 = a->m_pos;
    a->m_ambient[3] = 0xFF;
    if (a->m_header->m_category == 0xF) {
        a->m_ambient[0] = 0x80;
        a->m_ambient[1] = 0x80;
        a->m_ambient[2] = 0x80;
    } else {
        a->m_ambient[0] = 0x40;
        a->m_ambient[1] = 0x40;
        a->m_ambient[2] = 0x40;
    }
    a->m_fightCom = NULL;
    if (g_actorDebugSettings_002EF594->m_314 != 4 && (header->m_flags & 0x40)) {
        a->m_fightCom = new (SX2ACTOR_FILE, 0x373) SX2ActorFightCom(a);
        Actor_DebugName_00023ECD(a->m_fightCom, "FightCom");
    }
    a->m_470 = NULL;
    a->m_474 = 0;
    if (header->m_flags & 1) {
        if (!noLift) {
            a->m_pos.y = a->m_pos.y + 0.1f;
            a->m_F0.y = a->m_F0.y + 0.1f;
            a->m_world.m[13] = a->m_world.m[13] + 0.1f;
        }
        SXAlloc_SetThreadHeap(0, 0);
        a->m_ai = new (SX2ACTOR_FILE, 0x388) SX2ActorAI(
            ((SX2ActorSkeletonLib*)gp->m_160)->FindSkeleton(Identity_Actor_00040344("chicken2")), header->m_name,
            header->m_model->m_model, noLift);
        SXAlloc_SetThreadHeap(-1, 1);
        Actor_DebugName_00023ECD(a->m_ai, "AnimPlayer");
        if (isPlayer)
            a->m_ai->m_flags5D8 |= 0x4000000;
        if (g_actorDebugSettings_002EF594->m_314 == 3)
            a->m_ai->m_flags5D8 |= 0x4000000;
        if (type == 0xB2)
            a->m_ai->m_flags5D8 |= 0x4000000;
        a->m_ai->m_actor = a;
        a->m_ai->m_5E8 = header->m_30;
        a->m_ai->m_target = a->m_pos;
        for (s32 i = 0; i < 14; i++) {
            SX2ActorAI* ai = a->m_ai;
            ai->m_bones[i] = a->m_pos;
            f32 h;
            if (ai->m_5B8 != NULL)
                h = ai->m_5B8->m_points[ai->m_boneMap->m_points[i]].y;
            else
                h = *(f32*)((u8*)ai->m_matrixCounts + i * 0x7C + 0x1C);
            ai->m_bones[i].y = h + ai->m_bones[i].y;
        }
        a->m_ai->m_event = (x87(*)(s32, SX2ActorAI*, s32))&Actor_Hurt_000B65AB;
        a->m_ai->m_matrix = a->m_world;
        a->m_F0.y = a->m_ai->m_height + a->m_F0.y + 1.1f;
        a->m_FC = a->m_F0;
        SX2Physics_CreateController_000FF05F(g_actorGamePointers_002EEC54->m_collisionWorld, a);
    } else {
        a->m_E4 = a->m_pos;
    }
    Actor_AllocMatrices(a);
    a->m_D8 = a->m_pos;
    a->m_108 = a->m_pos;
    Actor_CreateWeaponFX(a);
    Actor_RegisterProjectile_00049BDA(a, type);
    if (!isPlayer && a->m_ai != NULL) {
        a->m_inventory = (SX2ActorInventory*)g_pfnAlloc(0x34, "Inventory");
        ((SX2ActorInventoryInit*)a->m_inventory)->Init();
    }
    a->m_lod = 0.0f;
    a->m_lodMin = 0.0f;
    a->m_lodMax = 2.0f;
    a->m_148 = type;
    a->m_lodFar = 2500.0f;
    a->m_lodNear = 800.0f;
    a->m_418 = (void*)&Actor_Fn_000BADBB;
    a->m_id = gp->m_nextActorId++;
    if (!(header->m_flags & 1)) {
        a->m_lodFar = 30.0f;
        a->m_lodNear = 10.0f;
    }
    a->m_collide = SX3Collide_Create_Actor_00046D90(1.3f);
    if (a->m_header->m_category != 0xF)
        AI_CreateHeader_00089B8B(a, noBrain);
    if (a->m_ai != NULL && a->m_ai->m_fightAI != NULL)
        a->m_ai->SetFightMoodForClass(header->m_44);
    if (noLift && a->m_aiHeader != NULL)
        a->m_aiHeader->m_B0 |= 1;
    if (a->m_header->m_onCreate != NULL) {
        a->m_94 = -1;
        a->m_98 = -1.0f;
        a->m_header->m_onCreate(gp, a);
    }
    a->m_flags |= 0x20000000;
    a->m_464 = 0.0f;
    a->m_3BE = 0;
    if (isPlayer) {
        g_actorPlayer_002CF220->CreateInventory();
        a->m_inventory = g_actorPlayer_002CF220->m_inventory;
        g_actorCutscene_002EB6AC = 0;
        g_actorViewport_002EEC5C->m_2D4 = 0;
        if (g_actorDebugSettings_002EF594->m_344 != 0) {
            Actor_StartEffect(a, 0x71F, 7, 1, NULL);
            Actor_StartEffect(a, 0x71F, 9, 1, NULL);
            Actor_StartEffect(a, 0x71F, 6, 1, NULL);
            Actor_StartEffect(a, 0x71F, 8, 1, NULL);
            Actor_StartEffect(a, 0x788, 0x13, 1, NULL);
            Actor_StartEffect(a, 0x788, 0x11, 1, NULL);
            Actor_StartEffect(a, 0x788, 0xF, 1, NULL);
            Actor_StartEffect(a, 0x788, 0xE, 1, NULL);
            Actor_StartEffect(a, 0x788, 0x12, 1, NULL);
            Actor_StartEffect(a, 0x784, 0xD, 1, NULL);
            Actor_StartEffect(a, 0x784, 0xD, 1, NULL);
            Actor_StartEffect(a, 0x784, 0x10, 1, NULL);
        }
        g_actorLastPlayerId = a->m_id;
        strncpy(g_actorLastPlayerName, a->m_header->m_name, 15);
        g_actorLastPlayerName[15] = 0;
    }
    a->m_4A0 = -1;
    a->m_4A4 = -1;
    a->m_distanceFade = 1.0f;
    a->m_fadeTarget = 128.0f;
    a->m_fade = 128.0f;
    if (a->m_ai != NULL && a->m_ai->m_fightAI != NULL) {
        a->ResetHealth();
    } else {
        a->m_healthCap = 99.0f;
        a->m_health = 99.0f;
    }
    a->m_4E4 = 1.0f;
    return a;
}

// ---- the frame tick -----------------------------------------------------------------------------------------
// The level script's copy of the player (gamepointers +0x138). The original is
// built by the static initializer 0x002190C5 with the actor constructor
// 0x0003967B (ScripterCams.cpp's ScriptActor).
PON_DATA(0x003069F0) SX2Actor g_actorScriptActor;
PON_REF(0x00039697, &SX2Actor::operator=);
extern u8 g_actorSpawning_002EEC50;
PON_REF(0x002EEC50, &g_actorSpawning_002EEC50);
class SX2ActorPlayerUpdate {
public:
    void Update();                             // 0x00048741 (CSX3Player::Update)
};
PON_REF(0x00048741, &SX2ActorPlayerUpdate::Update);
struct SX2ActorViewportTime {
    u8 m_000[0x2B0];
    f32 m_dt;                  // 0x2B0
};

// Once per frame (SX2GameMain): runs the level script with a fresh copy of the
// player, counts the frame and the time, then updates the player state.
// PON_TEST: ret=void poke=0x002EEC54:0x40100000 poke=0x4010017C:{0|0x7C100000|0x7C100000} poke=0x40100138:{0|0x4C000000}
// PON_TEST: poke=0x40100144:{0|0x4C100000} poke=0x4C000164:int poke=0x40100104:int poke=0x40100108:float poke=0x002EEC50:{0|1}
// PON_TEST: poke=0x002EEC5C:0x4A000000 poke=0x4A0002B0:float poke=0x002EECA4:{0x3D088889|0x3F800000} execute=0x001F9DF0
PON_FUNC(0x000B19EC) void SX2Actor_FrameTick() {
    SX2ActorGamePointers* gp = g_actorGamePointers_002EEC54;
    if (gp->m_levelTick != NULL) {
        if (gp->m_scriptActor == NULL) {
            gp->m_scriptActor = &g_actorScriptActor;
            memset(&g_actorScriptActor, 0, 0x4EC);
        }
        if (gp->m_player != NULL) {
            s32 kept = gp->m_scriptActor->m_164;
            *gp->m_scriptActor = *gp->m_player;
            gp->m_scriptActor->m_164 = kept;
        }
        gp->m_scriptActor->m_94 = gp->m_frame;
        gp->m_scriptActor->m_98 = gp->m_time;
        if (g_actorSpawning_002EEC50)
            gp->m_levelTick(gp, gp->m_scriptActor);
    }
    g_actorGamePointers_002EEC54->m_frame++;
    g_actorGamePointers_002EEC54->m_time =
        ((SX2ActorViewportTime*)g_actorViewport_002EEC5C)->m_dt / g_actorFrameTime_002EECA4 +
        g_actorGamePointers_002EEC54->m_time;
    g_actorGamePointers_002EEC54->m_timeWhole = (s32)g_actorGamePointers_002EEC54->m_time;
    ((SX2ActorPlayerUpdate*)g_actorPlayer_002CF220)->Update();
}

// ---- spawning from markers ----------------------------------------------------------------------------------
// The AI overlord (SX3AIOverlord.cpp, 0x002FBEA8) as far as used here.
class SX2ActorOverlord {
public:
    void* GetSquad(s32 number, s32 faction);                       // 0x0009D393
    void AddBrain(SX2ActorBrain* brain, s32 faction, void* squad); // 0x0009CBDB
    void RemoveBrain(SX2ActorBrain* brain);                        // 0x0009D42B
};
PON_REF(0x0009D393, &SX2ActorOverlord::GetSquad);
PON_REF(0x0009CBDB, &SX2ActorOverlord::AddBrain);
PON_REF(0x0009D42B, &SX2ActorOverlord::RemoveBrain);
extern SX2ActorOverlord g_actorOverlord_002FBEA8;
PON_REF(0x002FBEA8, &g_actorOverlord_002FBEA8);
void AI_PlanRoute_00085B6C(SX2Actor* actor, s32 route, s32 team);
PON_REF(0x00085B6C, &AI_PlanRoute_00085B6C);
PON_REF(0x000AC56D, &Actor_SetActionStart);
PON_REF(0x000AC5C3, &Actor_SetAction);
PON_REF(0x000B1110, &Actor_Create);

// Spawns the actor of a level marker (unless the marker is script-only and
// not forced): a fresh actor at the marker's placement (made upright for
// category 0xA), wired to the AI overlord's squads, started with its first action.
// PON_FIXTURE spawn: poke=0x002EEC54:0x40100000 poke=0x40100154:0x4B000000 poke=0x4B00002C:{1|0x138|0x154|0x170|0x153}
// PON_FIXTURE spawn: poke=0x4B000028:{1|0xA} poke=0x4000004C:0 poke=0x40000054:{0|1|8|9} poke=0x40000050:{0|0xFFFF|3}
// PON_FIXTURE spawn: poke=0x4000000C:float poke=0x40000014:float poke=0x40000058:int poke=0x4000005C:{-1|0|5}
// PON_FIXTURE spawn: poke=0x40000068:{0|0x41} poke=0x40000060:int poke=0x40000064:{0|0x4000} poke=0x4000007C:int
// PON_FIXTURE spawn: poke=0x40000080:{-1|2} poke=0x40000084:int execute=0x00023E46
// PON_FIXTURE spawn: stub=0x000B1110:{0x4C000000|0x4C000000|0} poke=0x4C00016C:{0|0x4D000000} poke=0x4D00005C:int
// PON_FIXTURE spawn: poke=0x4C000498:{0|1} poke=0x4C000144:0x4B100000 poke=0x4B10002C:{0x5F|1} poke=0x4B100024:{0|0x7C200000}
// PON_FIXTURE spawn: poke=0x002EF594:0x4A300000 poke=0x4A300314:{0|4} poke=0x40100120:{0x13|0x13|1} poke=0x40100124:{1|0}
// PON_FIXTURE spawn: poke=0x4C000094:int poke=0x4C000098:float poke=0x002EEC5C:0x4A000000 poke=0x4A0002B0:float
// PON_FIXTURE spawn: stub=0x0009D393:{0x4E000000}
// PON_TEST: args=0x40000000,{0|1} ret=ptr use=spawn seeds=512
PON_FUNC(0x000B1ACD) SX2Actor* Actor_SpawnMarker(SX2ActorMarker* m, s32 force) {
    SX2ActorHeader* header = &g_actorGamePointers_002EEC54->m_headers[m->m_type];
    s32 type = header->m_type;
    SX2Actor* a = NULL;
    if (type == 0x138 || (type > 0x153 && type <= 0x16F))
        return NULL;
    if (!force && (m->m_flags & 1))
        return a;
    if (header->m_category == 0xA) {
        // Upright: row 1 = (0, 1, 0), row 0 flattened and normalized, row 2 = row 0 x row 1.
        Vec3* x = (Vec3*)&m->m_matrix.m[0];
        m->m_matrix.m[4] = 0.0f;
        m->m_matrix.m[5] = 1.0f;
        m->m_matrix.m[6] = 0.0f;
        m->m_matrix.m[1] = 0.0f;
        x->Normalize_00023E46();
        m->m_matrix.m[8] = m->m_matrix.m[6] * x->y - m->m_matrix.m[5] * x->z;
        m->m_matrix.m[9] = x->z * m->m_matrix.m[4] - m->m_matrix.m[6] * x->x;
        m->m_matrix.m[10] = m->m_matrix.m[5] * x->x - x->y * m->m_matrix.m[4];
    }
    a = Actor_Create(m->m_type, m->m_zone, &m->m_matrix, 0, 0, 0, NULL, 0);
    if (a == NULL)
        return a;
    a->m_markerHandle = m->m_handle;
    m->m_flags |= 4;
    if (a->m_aiHeader != NULL) {
        a->m_aiHeader->m_2D4 = m->m_60;
        a->m_aiHeader->m_2D8 = m->m_64;
        a->m_475 = 0;
        a->m_478 = 0;
        a->m_47C = 0;
        a->m_480 = 0;
        a->m_484 = 0;
        a->m_488 = 0;
        a->m_48C = 0;
    }
    a->m_90 = 0;
    if (m->m_name[0] != 0)
        a->m_id = m->m_id;
    if (a->m_active) {
        void* squad = NULL;
        if (m->m_squad != -1)
            squad = g_actorOverlord_002FBEA8.GetSquad(m->m_squad, m->m_faction);
        g_actorOverlord_002FBEA8.AddBrain(a->m_aiHeader->m_brain, m->m_faction, squad);
        if (m->m_flags & 8)
            g_actorOverlord_002FBEA8.RemoveBrain(a->m_aiHeader->m_brain);
    } else if (a->m_aiHeader != NULL) {
        a->m_aiHeader->m_2D4 |= 0x80000;
    }
    s32 action;
    if (g_actorDebugSettings_002EF594->m_314 == 4)
        action = a->m_header->m_type == 0x5F ? 0x30C2 : 0x2B7D;
    else if (g_actorGamePointers_002EEC54->m_level == 0x13 && g_actorGamePointers_002EEC54->m_section == 1)
        action = 0x3B5D;
    else
        action = 1;
    Actor_SetActionStart(a, action, 1);
    if (a->m_header->m_onCreate != NULL)
        a->m_header->m_onCreate(g_actorGamePointers_002EEC54, a);
    a->m_94++;
    a->m_98 = ((SX2ActorViewportTime*)g_actorViewport_002EEC5C)->m_dt / g_actorFrameTime_002EECA4 + a->m_98;
    if (m->m_name[0] != 0 && m->m_route >= 0)
        AI_PlanRoute_00085B6C(a, m->m_route, -1);
    if (a->m_active) {
        g_actorLastPlayerId = a->m_id;
        strncpy(g_actorLastPlayerName, a->m_header->m_name, 15);
        g_actorLastPlayerName[15] = 0;
        if (m->m_64 & 0x4000)
            Actor_SetAction(a, 0x4048, 0);
    }
    a->m_170 = NULL;
    a->m_linkedObject = NULL;
    return a;
}

// A level's markers (the RIM level data) as far as used here.
struct SX2ActorMarkerSet {
    u8 m_00[0x60];
    s32 m_count;               // 0x60
    u8 m_64[0xB0 - 0x64];
    SX2ActorMarker* m_markers; // 0xB0
};
// Gives `item` to `owner` (0x000B64FA).
void Actor_GiveItem_000B64FA(SX2Actor* owner, SX2Actor* item, u8 a3);
PON_REF(0x000B64FA, &Actor_GiveItem_000B64FA);
PON_REF(0x000B1ACD, &Actor_SpawnMarker);

// "mk": three markers at 0x4C000000 (ids 5, 6, 5; the last two flagged 2 = held items).
// PON_FIXTURE mk: poke=0x40000060:{3|2|0|1} poke=0x400000B0:{0x4C000000|0x4C000000|0}
// PON_FIXTURE mk: poke=0x4C000058:{5|6} poke=0x4C000068:{0x41|0} poke=0x4C000050:{0|2} poke=0x4C000054:{0|2}
// PON_FIXTURE mk: poke=0x4C0000EC:{6|5} poke=0x4C0000FC:{0x41|0} poke=0x4C0000E4:{0|2} poke=0x4C0000E8:{2|0|2}
// PON_FIXTURE mk: poke=0x4C000180:{5|7} poke=0x4C000190:{0x41|0} poke=0x4C000178:{0|3} poke=0x4C00017C:{2|0}
// PON_FIXTURE mk: stub=0x000B1ACD:{0x4D000000|0x4D100000|0} poke=0x4D000494:int poke=0x4D000178:{0|0x4E000000}
// PON_FIXTURE mk: poke=0x00000494:int poke=0x00000178:{0|1}
// PON_TEST: args={0x40000000|0x40000000|0},{5|6|7},{-1|0|2} ret=ptr use=mk seeds=256
PON_FUNC(0x000B1DB7) SX2Actor* Level_SpawnMarkerById(SX2ActorMarkerSet* set, s32 id, s32 zone) {
    if (set == NULL || set->m_markers == NULL)
        return NULL;
    SX2Actor* actor = NULL;
    s32 i = 0;
    SX2ActorMarker* m = set->m_markers;
    s32 count = set->m_count;
    for (; i < count; i++, m++) {
        if (m->m_id == id && m->m_name[0] != 0 && (zone == -1 || m->m_zone == zone)) {
            actor = Actor_SpawnMarker(m, 1);
            break;
        }
    }
    i++;
    m++;
    // The original reads the handle even when nothing was spawned (actor NULL).
    s32 handle = actor->m_markerHandle + 1;
    for (; i < set->m_count; i++, m++) {
        if (!(m->m_flags & 2))
            break;
        SX2Actor* item = Actor_SpawnMarker(m, 1);
        item->m_markerHandle = handle++;
        if (actor->m_ai != NULL)
            Actor_GiveItem_000B64FA(actor, item, 1);
    }
    return actor;
}

void operator delete(void* p);                                               // 0x0004697B (SXAlloc.cpp)
PON_REF(0x000AE1F8, &SX2ActorMarker::operator=);

// Spawns the marker `id` at the placement of the marker `atId` (actors with
// that id lose it first), with the held items that follow the marker.
// PON_FIXTURE mk2: poke=0x002EEC54:0x40100000 poke=0x4010014C:{0|0x4A000000} poke=0x4A00014C:{5|1} poke=0x4A000080:0
// PON_FIXTURE mk2: stub=0x00046D5B:{0x4F800000} execute=0x000AE1F8,0x001101ED
// PON_FIXTURE mk2: poke=0x4C000000:float poke=0x4C00000C:float poke=0x4C000040:float poke=0x4C000094:float poke=0x4C0000A0:float
// PON_TEST: args=0x40000000,{5|6|-1|0},{6|5|7|-1} ret=ptr use=mk use=mk2 seeds=256
PON_FUNC(0x000B1E81) SX2Actor* Level_SpawnMarkerAt(SX2ActorMarkerSet* set, s32 id, s32 atId) {
    if (id == -1 || atId == -1)
        return NULL;
    for (SX2Actor* a = g_actorGamePointers_002EEC54->m_actors; a != NULL; a = a->m_next) {
        if (a->m_id == id)
            a->m_id = -1;
    }
    SX2ActorMarker* copy = NULL;
    SX2ActorMarker* m = set->m_markers;
    SX2ActorMarker* found = NULL;
    for (s32 i = 0; i < set->m_count; i++, m++) {
        if (m->m_id != id)
            continue;
        found = m;
        if (copy != NULL)
            operator delete(copy);
        copy = (SX2ActorMarker*)operator new(0x94, SX2ACTOR_FILE, 0x19B4);
        *copy = *m;
        // The search below reuses the outer cursor (the outer loop then runs past it).
        m = set->m_markers;
        for (s32 j = 0; j < set->m_count; j++, m++) {
            if (m->m_id != atId)
                continue;
            copy->m_pos.x = m->m_pos.x;
            copy->m_pos.y = m->m_pos.y;
            copy->m_pos.z = m->m_pos.z;
            copy->m_matrix = m->m_matrix;
            SX2Actor* actor = Actor_SpawnMarker(copy, 1);
            operator delete(copy);
            if (actor == NULL || actor->m_ai == NULL)
                return actor;
            s32 handle = actor->m_markerHandle + 1;
            i++;
            SX2ActorMarker* p = found + 1;
            for (; i < set->m_count; i++, p++) {
                if (!(p->m_flags & 2))
                    break;
                SX2Actor* item = Actor_SpawnMarker(p, 1);
                item->m_markerHandle = handle++;
                Actor_GiveItem_000B64FA(actor, item, 1);
            }
            return actor;
        }
    }
    if (copy != NULL)
        operator delete(copy);
    return NULL;
}

// Spawns every named marker of the level (not forced), each followed by its held items.
// PON_TEST: args={0x40000000|0x40000000|0} ret=void use=mk seeds=256
PON_FUNC(0x000B1FE4) void Level_SpawnMarkers(SX2ActorMarkerSet* set) {
    if (set == NULL)
        return;
    SX2ActorMarker* m = set->m_markers;
    if (m == NULL)
        return;
    SX2Actor* last = NULL;
    for (s32 n = set->m_count; n > 0; n--, m++) {
        if (m->m_name[0] != 0) {
            last = Actor_SpawnMarker(m, 0);
        } else if (last != NULL && last->m_ai != NULL) {
            SX2Actor* item = Actor_SpawnMarker(m, 1);
            Actor_GiveItem_000B64FA(last, item, 1);
        }
    }
}

// ---- focus gain ---------------------------------------------------------------------------------------------
x87 Cs_Stat_Actor_00021E6B(SX2ActorAIHeader* aiHeader, s32 index);    // CharacterScripts.cpp's Cs_Stat
PON_REF(0x00021E6B, &Cs_Stat_Actor_00021E6B);
PON_REF(0x000B10D5, &SX2Actor::IsFocusRecovering);

// Adds focus scaled by the AI stat 7 (a negative amount uses focus); nothing while it recovers.
// PON_TEST: conv=thiscall this=0x40000000 args={0x41200000|0xC1200000|0|0x7FC00000} ret=void stub=0x00021E6B:f{1|0.5|2}
// PON_TEST: stub=0x000B10D5:{0|0|1} poke=0x400003D0:{0x42C80000|0x41200000|0x7FC00000|0} poke=0x400003D4:{0x42C80000|0x42480000|0}
PON_FUNC(0x000B2046) void SX2Actor::AddFocus(f32 amount) {
    f32 a = (f32)(Cs_Stat_Actor_00021E6B(m_aiHeader, 7) * (x87)amount);
    if (IsFocusRecovering())
        return;
    if (0.0f > a)
        UseFocus(0.0f - a);
    f32 v = m_focus + a;
    if (0.0f > v)
        v = 0.0f;
    if (v > m_focusMax)
        v = m_focusMax;
    m_focus = v;
}

PON_REF(0x000B2046, &SX2Actor::AddFocus);

// The player's focus regenerates (FightAI stats +0xAB per frame) while below the stats' +0xAA;
// while recovering, the time since it ran out advances instead.
// PON_TEST: conv=thiscall this=0x40000000 ret=void poke=0x002EEC54:0x40100000 poke=0x40100144:{0x40000000|0x40000000|0}
// PON_TEST: stub=0x000B10D5:{0|1|0} poke=0x002EED2C:{0x3F800000|0x3F000000} poke=0x003069E8:float
// PON_TEST: poke=0x40000178:0x4C000000 poke=0x4C000864:0x4D000000 poke=0x4D0000BA:int poke=0x400003D0:{0|0x42C80000|0xC2C80000}
PON_FUNC(0x000B20BA) void SX2Actor::RegenFocus() {
    if (this != g_actorGamePointers_002EEC54->m_player)
        return;
    if (IsFocusRecovering()) {
        g_actorFocusEmptyTime = g_actorFrameScale_002EED2C + g_actorFocusEmptyTime;
        return;
    }
    SX2ActorFightStats* stats = &m_ai->m_fightAI->m_stats;
    if ((f32)stats->m_focusRegenBelow > m_focus)
        AddFocus((f32)stats->m_focusRegen * g_actorFrameScale_002EED2C);
}

// Actor_Create for a projectile: `shooter` fired it.
// PON_TEST: args=ptr,int,int,ptr,{0|1},{0|1},int ret=ptr stub=0x000B1110:{0x4C000000}
PON_FUNC(0x000B2128) SX2Actor* Actor_CreateFired(SX2Actor* shooter, s32 type, s32 zone, const Mat4* placement,
                                                 u8 isPlayer, u8 noLift, s32 unused) {
    SX2Actor* a = Actor_Create(type, zone, placement, isPlayer, noLift, unused, shooter, 0);
    a->m_shooter = shooter;
    return a;
}

// Actor_Create at a position (an identity placement moved there).
// PON_TEST: args=int,int,0x40200100,{0|1},{0|1},int,ptr,{0|1} ret=ptr deref=0x000B1110:2:64 execute=0x00068257
// PON_TEST: poke=0x40200100:float poke=0x40200104:float poke=0x40200108:float
PON_FUNC(0x000B2155) SX2Actor* Actor_CreateAt(s32 type, s32 zone, const Vec3* pos, u8 isPlayer, u8 noLift, s32 unused,
                                              SX2Actor* shooter, u8 noBrain) {
    Mat4 m;
    Mat4_SetIdentity_Actor_00068257(&m);
    m.m[12] = pos->x;
    m.m[13] = pos->y;
    m.m[14] = pos->z;
    return Actor_Create(type, zone, &m, isPlayer, noLift, unused, shooter, noBrain);
}

// ---- releasing effects --------------------------------------------------------------------------------------
void particleEngineStopActorEffects_Actor_00138114(void* actor);
PON_REF(0x00138114, &particleEngineStopActorEffects_Actor_00138114);
u8 Weapon_IsGrenade_000496D5(s32 type);
PON_REF(0x000496D5, &Weapon_IsGrenade_000496D5);
class SX2ActorOverlordForget {
public:
    void ForgetActor(SX2Actor* actor);         // 0x0009CD91 (SX3AIOverlord::ForgetActor)
};
PON_REF(0x0009CD91, &SX2ActorOverlordForget::ForgetActor);
// The sound engine (0x002EA6D8, created on demand by 0x00022E10) as far as used here.
class SX2ActorSoundEngine {
public:
    s32 Stop(s32 handle, s32 kind, s32 a3, s32 a4, s32 a5);   // 0x000CB2B9
    s32 Release(s32 handle, s32 kind);                         // 0x000CABF9
};
PON_REF(0x000CB2B9, &SX2ActorSoundEngine::Stop);
PON_REF(0x000CABF9, &SX2ActorSoundEngine::Release);
extern SX2ActorSoundEngine* g_actorSoundEngine_002EA6D8;
PON_REF(0x002EA6D8, &g_actorSoundEngine_002EA6D8);
void NP3_EnsureSoundEngine_Actor_00022E10();
PON_REF(0x00022E10, &NP3_EnsureSoundEngine_Actor_00022E10);
void Actor_Fn_0015EAAA_Actor(SX2Actor* actor);
PON_REF(0x0015EAAA, &Actor_Fn_0015EAAA_Actor);

static __forceinline void Actor_StopEmitter(SX2ActorEmitter** e, s32 force) {
    if (*e != NULL) {
        (*e)->Stop(force);
        *e = NULL;
    }
}

// Stops an actor's sounds and particle effects (bullet and weapon FX; with
// `free` also those following it) and, with `free`, an actor that is gone
// (+0x94 == -1) loses its FX records.
// PON_FIXTURE rel: poke=0x40000438:{0|0x4C000000|0x4C000000} poke=0x40000144:0x4B000000 poke=0x4B00002C:int
// PON_FIXTURE rel: poke=0x4B000028:{0xF|0x12|1} stub=0x000496D5:{0|1} poke=0x4C000010:{-1|5} poke=0x4C000000:{0|0x4E000000}
// PON_FIXTURE rel: poke=0x4C000004:{0|0x4E000000} poke=0x4C000008:{0|0x4E000000} poke=0x4C00000C:{0x4E000000|0}
// PON_FIXTURE rel: poke=0x4C000070:{0|0x4E100000} poke=0x40000094:{-1|-1|0} poke=0x002EA6D8:0x4A000000
// PON_FIXTURE rel: poke=0x002EFB0C:0x7C100000 poke=0x4000043C:{0|0x4D000000|0x4D000000}
// PON_FIXTURE rel: poke=0x4D000064:{0|0x4E000000} poke=0x4D000070:{0x4E000000|0} poke=0x4D000090:0x4E000000
// PON_FIXTURE rel: poke=0x4D000174:{0|0x4E000000} poke=0x4D000178:{0x4E000000|0} poke=0x4D000060:{-1|7|7}
// PON_FIXTURE rel: poke=0x4D000094:{8|0xC|0|4} poke=0x4D000018:{-1|3|3} poke=0x4D00001A:{-1|4} poke=0x4D00001C:-1
// PON_FIXTURE rel: poke=0x4D0000A8:{0|0x4E000000} poke=0x4D0000AC:{0x4E000000|0} poke=0x4D000108:{0|0x4E000000}
// PON_FIXTURE rel: poke=0x4D000114:{0x4E000000|0} poke=0x4D000130:{0|0x4E100000}
// PON_TEST: args=0x40000000,{0|1} ret=void use=rel seeds=512
PON_FUNC(0x000B21A6) void Actor_ReleaseFX(SX2Actor* actor, s32 free) {
    if (free)
        particleEngineStopActorEffects_Actor_00138114(actor);
    if (actor->m_bulletFX != NULL) {
        if (Weapon_IsGrenade_000496D5(actor->m_header->m_type))
            ((SX2ActorOverlordForget*)&g_actorOverlord_002FBEA8)->ForgetActor(actor);
        if (actor->m_bulletFX->m_10 != -1) {
            NP3_EnsureSoundEngine_Actor_00022E10();
            g_actorSoundEngine_002EA6D8->Stop(actor->m_bulletFX->m_10, 2, 0, 0, 0);
            NP3_EnsureSoundEngine_Actor_00022E10();
            g_actorSoundEngine_002EA6D8->Release(actor->m_bulletFX->m_10, 2);
            actor->m_bulletFX->m_10 = -1;
        }
        Actor_StopEmitter(&actor->m_bulletFX->m_trail[0], 1);
        Actor_StopEmitter(&actor->m_bulletFX->m_trail[1], 1);
        Actor_StopEmitter(&actor->m_bulletFX->m_glow[0], 0);
        Actor_StopEmitter(&actor->m_bulletFX->m_glow[1], 0);
        if (actor->m_bulletFX->m_70 != NULL)
            actor->m_bulletFX->m_70->m_0C = -1;
        if (actor->m_94 == -1 && free) {
            if (actor->m_bulletFX->m_70 != NULL) {
                g_pfnFree(actor->m_bulletFX->m_70);
                actor->m_bulletFX->m_70 = NULL;
            }
            g_pfnFree(actor->m_bulletFX);
            actor->m_bulletFX = NULL;
        }
        Actor_Fn_0015EAAA_Actor(actor);
    }
    s32 category = actor->m_header->m_category;
    if (category == 0xF || category == 0x12) {
        actor->m_94 = -1;
        actor->m_98 = -1.0f;
    }
    if (actor->m_weaponFX == NULL)
        return;
    for (s32 i = 0; i < 12; i++)
        Actor_StopEmitter(&actor->m_weaponFX->m_emitters[i], 1);
    Actor_StopEmitter(&actor->m_weaponFX->m_174, 1);
    Actor_StopEmitter(&actor->m_weaponFX->m_178, 1);
    if (actor->m_weaponFX->m_60 != -1) {
        u16 flags = actor->m_weaponFX->m_soundFlags;
        if (flags & 8) {
            s32 kind = (flags & 4) ? 2 : 1;
            NP3_EnsureSoundEngine_Actor_00022E10();
            g_actorSoundEngine_002EA6D8->Stop(actor->m_weaponFX->m_60, kind, 0, 0, 0);
            NP3_EnsureSoundEngine_Actor_00022E10();
            g_actorSoundEngine_002EA6D8->Release(actor->m_weaponFX->m_60, kind);
            actor->m_weaponFX->m_60 = -1;
        }
    }
    if (actor->m_weaponFX->m_effects[0] != -1) {
        s32 i = 0;
        do {
            Actor_StopEmitter(&actor->m_weaponFX->m_effectEmitters[i], 1);
            i++;
        } while (actor->m_weaponFX->m_effects[i] != -1);
    }
    for (s32 i = 0; i < 4; i++)
        Actor_StopEmitter(&actor->m_weaponFX->m_emitters108[i], 1);
    if (actor->m_weaponFX->m_130 != NULL)
        actor->m_weaponFX->m_130->m_0C = -1;
    if (actor->m_94 == -1 && free) {
        if (actor->m_weaponFX->m_130 != NULL) {
            g_pfnFree(actor->m_weaponFX->m_130);
            actor->m_weaponFX->m_130 = NULL;
        }
        g_pfnFree(actor->m_weaponFX);
        actor->m_weaponFX = NULL;
    }
}

// ---- the actor update ---------------------------------------------------------------------------------------
class SX2ActorPad {
public:
    void Record();                             // 0x0003AAFC (Pad::Record)
    u8 m_000[0x2A0];
    s32 m_recording;           // 0x2A0
};
PON_REF(0x0003AAFC, &SX2ActorPad::Record);
extern SX2ActorPad* g_actorPad_00310188;
PON_REF(0x00310188, &g_actorPad_00310188);
class SX2ActorPlayerFlags {
public:
    u8 m_000[0x1A8];
    s32 m_1A8;                 // 0x1A8: holds the actor's button 0x800000 down
};
class SX2ActorFightAIUpdate {
public:
    void CountDown428();                       // 0x0005E5A2 (FightAI)
    void DecayDamageAdapt();                   // 0x00060739 (FightAI)
};
PON_REF(0x0005E5A2, &SX2ActorFightAIUpdate::CountDown428);
PON_REF(0x00060739, &SX2ActorFightAIUpdate::DecayDamageAdapt);
class SX2ActorAIUpdate {
public:
    void UpdateFlight();                       // 0x000668D6 (FlyActorAI::UpdateFlight)
    x87 ChainMax238();                         // 0x0002E04A (WsAI::ChainMax238)
};
PON_REF(0x000668D6, &SX2ActorAIUpdate::UpdateFlight);
PON_REF(0x0002E04A, &SX2ActorAIUpdate::ChainMax238);
void Fn_000C32C0_Actor(s32 a1, s32 a2);
PON_REF(0x000C32C0, &Fn_000C32C0_Actor);
PON_REF(0x000ABA1B, &Actor_ZoneActive);
PON_REF(0x000ACB4C, &Actor_UpdatePad);
PON_REF(0x000ACEC0, &Actor_TestTriggers);
PON_REF(0x000B21A6, &Actor_ReleaseFX);
PON_REF(0x000AC5DF, &Actor_SetPosition);
PON_REF(0x00080A50, &SX2ActorAI::StartAction);

static __forceinline void Actor_DropDeadTarget(SX2ActorAI** slot) {
    SX2ActorAI* other = *slot;
    if (other != NULL && (other->m_actor->m_flags & 4))
        *slot = NULL;
}

// One actor's frame: forgets AIs of dead actors, then with `full` counts down
// +0x44C, keeps actors in inactive zones asleep (their effects released), reads
// the pad, traces the zone; triggers; the per-actor callbacks of the header
// (also for the held items); with `fly` the flight AI and the held items' clocks;
// the FightAI's decay; the counters +0x480 / +0x488; scripted placement; the
// health of a linked object (+0x4C4).
// "upd": the actor 0x40000000 (AI 0x4C000000, aiheader 0x4D000000, header 0x4B000000), gamepointers 0x40100000.
// PON_FIXTURE upd: poke=0x40000178:{0x4C000000|0x4C000000|0} poke=0x4C000660:{0|0x4C100000} poke=0x4C000664:{0x4C100000|0}
// PON_FIXTURE upd: poke=0x4C000668:{0|0x4C200000} poke=0x4C000674:{0x4C200000|0} poke=0x4C10041C:0x40200000 poke=0x4C20041C:0x40300000
// PON_FIXTURE upd: poke=0x40200088:{0|4} poke=0x40300088:{4|0} poke=0x002EED30:{0|0|0|1} poke=0x002EF594:0x4A300000
// PON_FIXTURE upd: poke=0x4A300124:{1|1|1|0} poke=0x002EEC54:0x40100000 poke=0x40000450:{0|1} poke=0x4000044C:float
// PON_FIXTURE upd: poke=0x002EEC5C:0x4A000000 poke=0x4A0002B0:float poke=0x002EECA4:{0x3D088889|0x3F800000}
// PON_FIXTURE upd: poke=0x40100144:{0x40000000|0x40400000|0x40400000} poke=0x40000088:{0x20000000|0x20020000|0|0x20000004}
// PON_FIXTURE upd: execute=0x000ABA1B poke=0x40100164:{0|0x4A100000} poke=0x002CF220:0x4A200000 poke=0x4A2001A8:{0|1}
// PON_FIXTURE upd: poke=0x400001A0:{0|0x4E100000|0x4E100000} poke=0x4E100000:{0|1|2|4}
// PON_FIXTURE upd: poke=0x00310188:0x4A400000 poke=0x4A4002A0:{0|1} poke=0x4C000864:{0x4E000000|0} poke=0x40000144:0x4B000000
// PON_FIXTURE upd: poke=0x4B000028:{0xA|1} stub=0x00044F93:{0x4A500000} poke=0x4000016C:{0|0x4D000000|0x4D000000}
// PON_FIXTURE upd: poke=0x4D0000B8:{0|0x10|0} poke=0x4D0000B0:{0|0x2000} poke=0x40000094:{0|-1|5} poke=0x4B000024:{0|0x7C200000}
// PON_FIXTURE upd: poke=0x4C0005F8:{0|2} poke=0x4A300314:{4|0} poke=0x4A3001CC:{0|1} poke=0x40400178:{0|0x4C300000}
// PON_FIXTURE upd: poke=0x4C300660:{0x4C000000|0} poke=0x400003EC:{0|0x40500000} poke=0x40500080:{0|0x40600000}
// PON_FIXTURE upd: poke=0x40600080:0 poke=0x40500094:{0|-1} poke=0x40600094:{5|-1} poke=0x40500144:{0x4B000000|0}
// PON_FIXTURE upd: poke=0x40600144:0x4B000000 poke=0x40500178:{0|0x4C400000} poke=0x40600178:0 poke=0x4050016C:0x4D100000
// PON_FIXTURE upd: poke=0x4060016C:0x4D200000 stub=0x0002E04A:f{0|0.5|2} poke=0x4D100050:float poke=0x4D100048:float
// PON_FIXTURE upd: poke=0x4D200050:float poke=0x4D200048:{0x3F800000|0x40000000|0} poke=0x40100000:{0|0|0x10}
// PON_FIXTURE upd: poke=0x40000498:{0|1} poke=0x40000484:{0|1} poke=0x4000047C:{1|0} poke=0x40000170:{0|0x4A600000}
// PON_FIXTURE upd: poke=0x400004C4:{0|0x4A700000} poke=0x4A700070:int poke=0x400003C4:float poke=0x4E000028:int
// PON_TEST: args=0x40000000,{0|1|1},{0|1} ret=void use=upd seeds=1024
PON_FUNC(0x000B24D9) void Actor_Update(SX2Actor* a, u8 full, u8 fly) {
    a->m_drawFlags &= ~0x20;
    if (a->m_ai != NULL) {
        Actor_DropDeadTarget(&a->m_ai->m_660);
        Actor_DropDeadTarget(&a->m_ai->m_664);
        Actor_DropDeadTarget(&a->m_ai->m_668);
        Actor_DropDeadTarget(&a->m_ai->m_674);
    }
    if ((g_actorGameFlags_002EED30 & 1) || g_actorDebugSettings_002EF594->m_124 == 0)
        return;
    SX2ActorGamePointers* gp = g_actorGamePointers_002EEC54;
    if (full) {
        if (a->m_450 == 0) {
            f32 t = a->m_44C - ((SX2ActorViewportTime*)g_actorViewport_002EEC5C)->m_dt / g_actorFrameTime_002EECA4;
            a->m_44C = t;
            if (45.0f > t)
                a->m_44C = 0.0f;
        } else {
            a->m_450 = 0;
        }
        if (a != gp->m_player) {
            // Asleep (flag 0x20000000 clear), or falling asleep outside the active zones.
            u8 awake = 0;
            if (a->m_flags & 0x20000000) {
                if (a == gp->m_player || Actor_ZoneActive(a) || gp->m_164 != NULL)
                    awake = 1;
                else
                    a->m_flags &= ~0x20000000;
            }
            if (!awake) {
                Actor_ReleaseFX(a, 0);
                return;
            }
        }
        u32 buttons = a->m_buttons;
        a->m_drawFlags &= ~0x20;
        a->m_9C = buttons;
        a->m_buttons = buttons & ~0x8000000;
        u32 flags = (a->m_flags & 0xFDFFFFFF) | 0x20000000;
        a->m_flags = flags;
        if (a == gp->m_player) {
            Actor_UpdatePad(a, 0, 1);
            if (((SX2ActorPlayerFlags*)g_actorPlayer_002CF220)->m_1A8 != 0)
                a->m_buttons |= 0x800000;
            if (g_actorPad_00310188->m_recording != 0)
                g_actorPad_00310188->Record();
            ((SX2ActorFightAIUpdate*)a->m_ai->m_fightAI)->CountDown428();
        } else if (flags & 0x20000) {
            Actor_UpdatePad(a, 1, 1);
        }
        if (gp->m_164 == NULL)
            a->m_zone = Actor_TraceZone_00044F93(&a->m_D8, a->m_header->m_category == 0xA ? &a->m_F0 : &a->m_pos,
                                                 a->m_zone, 0);
    }
    a->m_flags4C8 &= ~0x20;
    if (a == g_actorGamePointers_002EEC54->m_player)
        Fn_000C32C0_Actor(0, 0);
    SX2ActorAIHeader* h = a->m_aiHeader;
    if (h != NULL && !(h->m_B8 & 0x80010)) {
        if (!(h->m_B0 & 0x2000))
            Actor_TestTriggers(a);
        else if (a->m_ai != NULL)
            a->m_ai->m_flags5D8 &= 0xFDFFFFFF;
    }
    if (full) {
        a->m_3B8 = 0.0f;
        if (a->m_header->m_category != 0xA)
            a->m_D8 = a->m_pos;
        s32 t = a->m_94;
        if (t >= 0) {
            if (a->m_header != NULL && a->m_header->m_onCreate != NULL)
                a->m_header->m_onCreate(gp, a);
            if (a->m_ai != NULL && (a->m_ai->m_flags5F8 & 2))
                a->m_94 = t;
        }
    }
    if (fly && a->m_ai != NULL && g_actorDebugSettings_002EF594->m_314 == 4)
        ((SX2ActorAIUpdate*)a->m_ai)->UpdateFlight();
    if (full) {
        if (g_actorDebugSettings_002EF594->m_1CC != 0) {
            g_actorDebugSettings_002EF594->m_B4 = 1;
            SX2Actor* p = gp->m_player;
            if (p != NULL && p->m_ai != NULL && p->m_ai->m_660 != NULL && p->m_ai->m_660 == a->m_ai)
                Actor_UpdatePad(a, 1, 1);
        }
        if (a->m_header->m_category == 0xA)
            a->m_D8 = a->m_F0;
        if (a->m_94 < 0)
            goto tail;
        if (a->m_ai != NULL) {
            a->m_ai->m_buttons = a->m_buttons;
            a->m_ai->m_padWord = a->m_padAC;
        }
        if (a->m_94 < 0)
            goto tail;
        for (SX2Actor* c = a->m_childHead; c != NULL;) {
            c->m_drawFlags &= ~0x20;
            SX2Actor* next = c->m_next;
            if (c->m_94 >= 0 && c->m_header != NULL && c->m_header->m_onCreate != NULL)
                c->m_header->m_onCreate(gp, c);
            c = next;
        }
    }
    if (a->m_94 < 0)
        goto tail;
    if (fly) {
        for (SX2Actor* c = a->m_childHead; c != NULL;) {
            SX2Actor* next = c->m_next;
            s32 t = c->m_94;
            if (t >= 0) {
                c->m_94 = t + 1;
                c->m_98 = ((SX2ActorViewportTime*)g_actorViewport_002EEC5C)->m_dt / g_actorFrameTime_002EECA4 + c->m_98;
                if (c->m_ai != NULL)
                    c->m_ai->StartAction();
                if (a->m_ai != NULL) {
                    SX2ActorAIHeader* ch = c->m_aiHeader;
                    ch->m_48 = (f32)(((SX2ActorAIUpdate*)a->m_ai)->ChainMax238() * (x87)ch->m_50 *
                                         (x87)((SX2ActorViewportTime*)g_actorViewport_002EEC5C)->m_dt +
                                     (x87)ch->m_48);
                    ch = c->m_aiHeader;
                    if (ch->m_48 > 1.0f)
                        ch->m_48 = 1.0f;
                }
            }
            c = next;
        }
        s32 t = a->m_94;
        if (t >= 0) {
            a->m_94 = t + 1;
            a->m_98 = ((SX2ActorViewportTime*)g_actorViewport_002EEC5C)->m_dt / g_actorFrameTime_002EECA4 + a->m_98;
        }
    }
    if (!(g_actorGamePointers_002EEC54->m_flags & 0x10) && a->m_ai != NULL && a->m_ai->m_fightAI != NULL)
        ((SX2ActorFightAIUpdate*)a->m_ai->m_fightAI)->DecayDamageAdapt();
tail:
    if (!(g_actorGameFlags_002EED30 & 1)) {
        u8 active = a->m_active;
        if (active && a->m_484)
            a->m_488++;
        else
            a->m_488 = 0;
        if (active && a->m_47C)
            a->m_480++;
        else
            a->m_480 = 0;
    }
    if (a->m_170 != NULL)
        Actor_SetPosition(a, (const Vec3*)((u8*)a->m_170 + 0x30), 1, 0, 1);
    if (a->m_linkedObject != NULL) {
        f32 health = (f32)a->m_linkedObject->m_health;
        a->m_health = health;
        if (health > a->m_healthCap) {
            a->m_healthCap = health;
            if (a->m_ai != NULL && a->m_ai->m_fightAI != NULL &&
                a->m_health > (f32)a->m_ai->m_fightAI->m_stats.m_maxHealth)
                a->m_ai->m_fightAI->m_stats.m_maxHealth = (s32)a->m_health;
        }
    }
}

// ---- visibility ---------------------------------------------------------------------------------------------
struct SX2ActorCameraState {
    u8 m_000[0x2D4];
    s32 m_mode;                // 0x2D4
    s32 m_nextMode;            // 0x2D8
    u8 m_2DC[0x2EC - 0x2DC];
    f32 m_blend;               // 0x2EC
};
struct SX2ActorVisView {           // SXCamera.h's viewport as far as used here
    u8 m_000[0x1D4];
    Plane m_safePlanes[6];     // 0x1D4
    u8 m_234[0x288 - 0x234];
    SX2ActorCameraState* m_camera;     // 0x288
};
PON_OFFSET(SX2ActorVisView, m_camera, 0x288);
u8 Vis_SphereVisible_Actor_00045180(void* sector, const Vec3* centre, f32 radius, void* viewport);
PON_REF(0x00045180, &Vis_SphereVisible_Actor_00045180);
extern s32 g_actorCutscene_0030ABAC;
PON_REF(0x0030ABAC, &g_actorCutscene_0030ABAC);

static __forceinline u8 Actor_CameraMode346(s32 mode) {
    return mode == 4 || mode == 3 || mode == 6;
}

// Whether the actor is drawn this frame (sets its flag 0x40000; drawFlags 0x200
// when its bounding sphere leaves the safe planes). Gone actors no; hidden ones
// (flag 4) release their effects; sleeping or invisible ones reset their skeleton;
// the player inside first-person camera modes only updates the skeleton.
// "vis": gamepointers 0x40100000, the actor 0x40000000, the viewport 0x4A000000 (camera 0x4A100000).
// PON_FIXTURE vis: poke=0x40000088:{0|4|0x40000|0x40004} poke=0x40000094:{0|-1|0|0} poke=0x002EF594:0x4A300000
// PON_FIXTURE vis: poke=0x4A3001B0:{0|1} poke=0x40000498:{0|1} poke=0x40100144:{0x40000000|0x40200000|0x40000000}
// PON_FIXTURE vis: poke=0x40000178:{0x4C000000|0} poke=0x002EEC5C:0x4A000000 poke=0x4A000288:0x4A100000
// PON_FIXTURE vis: poke=0x0030ABAC:{0|0|1} poke=0x4A1002D4:{4|3|6|1} poke=0x4A1002D8:{1|4|3|6|0}
// PON_FIXTURE vis: poke=0x4A1002EC:{0x3F000000|0x3F333333|0x3E4CCCCD} poke=0x400001A0:0x4E000000 poke=0x4E000000:{0|4|1|5}
// PON_FIXTURE vis: execute=0x000ABA1B poke=0x40100164:{0|0|0x4A200000} poke=0x4000012C:float poke=0x40100000:{0|0|0x10}
// PON_FIXTURE vis: stub=0x00045180:{0|1|1} stub=0x0004C4B8:{0|1} poke=0x4000017C:int
// PON_TEST: args=0x40100000,0x40000000 ret=u8 use=vis seeds=512 deref=0x0004C4B8:1:16
PON_FUNC(0x000B2AD7) u8 Actor_CheckVisible(SX2ActorGamePointers* gp, SX2Actor* a) {
    a->m_flags &= ~0x40000;
    u32 flags = a->m_flags;
    if (a->m_94 == -1)
        return 0;
    if (g_actorDebugSettings_002EF594->m_1B0 != 0 && a->m_active && a != gp->m_player)
        return 0;
    a->m_drawFlags &= ~0x200;
    if (flags & 4) {
        if (a->m_ai != NULL)
            a->m_ai->Reset();
        Actor_ReleaseFX(a, 0);
        return 0;
    }
    SX2Actor* player = gp->m_player;
    SX2ActorVisView* vp = (SX2ActorVisView*)g_actorViewport_002EEC5C;
    if (a == player) {
        if (g_actorCutscene_0030ABAC == 0) {
            s32 mode = vp->m_camera->m_mode;
            s32 next = vp->m_camera->m_nextMode;
            u8 skeletonOnly;
            if (Actor_CameraMode346(mode))
                skeletonOnly = vp->m_camera->m_blend >= 0.6f || Actor_CameraMode346(next);
            else
                skeletonOnly = Actor_CameraMode346(next) && 0.4f > vp->m_camera->m_blend;
            if (skeletonOnly) {
                g_actorBoneBuffer = a->m_matrices;
                if (a->m_ai != NULL)
                    a->m_ai->UpdateSkeleton(0, 100);
                return 0;
            }
        }
    } else if ((a->m_zone->m_flags & 4) || !Actor_ZoneActive(a)) {
        goto reset;
    }
    {
        f32 radius = a->m_12C;
        if (gp->m_164 != NULL) {
            if (!Vis_SphereVisible_Actor_00045180(NULL, &a->m_centre, radius, g_actorViewport_002EEC5C))
                goto reset;
        } else if (a != player && !(g_actorGamePointers_002EEC54->m_flags & 0x10)) {
            if (!Vis_SphereVisible_Actor_00045180(a->m_zone, &a->m_centre, radius, g_actorViewport_002EEC5C))
                goto reset;
        }
        if (!Planes_ContainSphere_Actor_0004C4B8(((SX2ActorVisView*)g_actorViewport_002EEC5C)->m_safePlanes,
                                                 (const Vec4*)&a->m_centre, 6, 1))
            a->m_drawFlags |= 0x200;
        a->m_flags |= 0x40000;
        return 1;
    }
reset:
    if (a->m_ai != NULL)
        a->m_ai->Reset();
    return 0;
}

// ---- the frame's draw preparation ---------------------------------------------------------------------------
void Fn_000C008A_Actor();
PON_REF(0x000C008A, &Fn_000C008A_Actor);
void Actor_EmptyHook_00023ECD();               // the folded empty function
PON_REF(0x00023ECD, &Actor_EmptyHook_00023ECD);
void __thiscall SX2Physics_DeactivateRagdoll_Actor_000FC900(SX2ActorCollisionWorld* self, SX2Actor* actor);
PON_REF(0x000FC900, &SX2Physics_DeactivateRagdoll_Actor_000FC900);
// Platform hooks around the actor pass (SX2Game.cpp area): (1, pass).
extern void (*g_actorPreDrawHook_002EF33C)(s32 a1, u8 pass);
PON_REF(0x002EF33C, &g_actorPreDrawHook_002EF33C);
extern void (*g_actorPostDrawHook_002EF340)(s32 a1, u8 pass);
PON_REF(0x002EF340, &g_actorPostDrawHook_002EF340);
extern s32 g_actorDebugActive_002EF694;        // active actors (debug counts)
PON_REF(0x002EF694, &g_actorDebugActive_002EF694);
extern s32 g_actorDebugScripted_002EF698;      // active actors with AI flags 0x400200
PON_REF(0x002EF698, &g_actorDebugScripted_002EF698);
struct SX2ActorFloorEntry {        // SX2ActorMaterialEntry as the reflection test reads it
    u8 m_00[0x34];
    f32 m_height;              // 0x34: reflecting floor height
    u8 m_38[0x52 - 0x38];
    u8 m_flags52;              // 0x52: 0x10 reflects
};
PON_REF(0x000ACD85, &SX2SortList_AddActor);
PON_REF(0x000ACCA5, &SX2SortList_Create);
PON_REF(0x000B2AD7, &Actor_CheckVisible);
PON_REF(0x000AF5B3, &Actor_PrepareDraw);

// Once per frame (`pass` 0) or per extra pass (only actors with drawFlags 8):
// checks every actor's visibility and sorts the visible ones by model (others
// still update a running skeleton), then prepares them in sorted order, with a
// floor reflection matrix (actor +0x00) for reflecting floors when +0x150 is set.
// PON_FIXTURE frame: poke=0x002EF594:0x4A300000 poke=0x4A300150:{0|1} poke=0x4A300128:{1|1|1|0} poke=0x4A300328:{0|1}
// PON_FIXTURE frame: poke=0x002EEC54:0x40100000 poke=0x4010014C:{0x40000000|0x40000000|0} poke=0x40000080:{0|0x40200000}
// PON_FIXTURE frame: poke=0x40200080:0 poke=0x40000468:{0|0x4E000000} poke=0x40200468:{0x4E000000|0} poke=0x401001BC:0x4E100000
// PON_FIXTURE frame: poke=0x002EF33C:{0|0x7C300000} poke=0x002EF340:{0|0x7C400000} poke=0x003069EC:{0|0x4A400000|0x4A400000}
// PON_FIXTURE frame: stub=0x000ACCA5:{0x4A500000} poke=0x4A400008:0x4A700000 poke=0x4A500008:0x4A700000
// PON_FIXTURE frame: execute=0x000ACD85,0x000ACD0E poke=0x4A30012C:0 poke=0x40000144:0x4B200000 poke=0x40200144:0x4B300000
// PON_FIXTURE frame: poke=0x4B200028:{1|5} poke=0x4B300028:{0x11|2} poke=0x4B200048:{0x4B400000|0x4B500000} poke=0x4B300048:{0x4B400000|0x4B500000}
// PON_FIXTURE frame: poke=0x40000498:{0|1} poke=0x40200498:{1|0} poke=0x40000178:{0|0x4C000000} poke=0x40200178:{0x4C000000|0}
// PON_FIXTURE frame: poke=0x4C0005D4:{0|0x200} poke=0x4C000250:{0|-1} poke=0x4000008C:{0|8} poke=0x4020008C:{8|0}
// PON_FIXTURE frame: stub=0x000B2AD7:{0|1|0} poke=0x40000408:{0|0x4B000000} poke=0x40200408:{0x4B000000|0}
// PON_FIXTURE frame: poke=0x4B000052:{0|0x10} poke=0x4B000034:float poke=0x400000D0:float poke=0x402000D0:float
// PON_FIXTURE frame: poke=0x400003F4:{0|0x40200000} poke=0x402003F4:0 poke=0x4000017C:int poke=0x4020017C:int
// PON_TEST: args={0|1} ret=void use=frame seeds=512
PON_FUNC(0x000B2CD0) void Actors_PrepareFrame(u8 pass) {
    if (!pass) {
        Fn_000C008A_Actor();
        Actor_EmptyHook_00023ECD();
    }
    u8 reflections = g_actorDebugSettings_002EF594->m_150 != 0;
    SX2ActorGamePointers* gp = g_actorGamePointers_002EEC54;
    u32 mask = 0;
    if (pass)
        mask = 8;
    if (g_actorDebugSettings_002EF594->m_128 == 0) {
        for (SX2Actor* a = gp->m_actors; a != NULL;) {
            SX2Actor* next = a->m_next;
            if (a->m_controller != NULL)
                SX2Physics_DeactivateRagdoll_Actor_000FC900(g_actorGamePointers_002EEC54->m_collisionWorld, a);
            a = next;
        }
        return;
    }
    if (g_actorPreDrawHook_002EF33C != NULL)
        g_actorPreDrawHook_002EF33C(1, pass);
    SX2SortList* list = g_sx2SortList;
    if (list == NULL)
        g_sx2SortList = list = SX2SortList_Create(200);
    list->m_free = list->m_items;
    list->m_count = 0;
    list->m_head = NULL;
    for (SX2Actor* a = gp->m_actors; a != NULL;) {
        a->m_flags &= ~8;
        SX2Actor* next = a->m_next;
        if (g_actorDebugSettings_002EF594->m_328 != 0 && a->m_active) {
            if (a->m_ai != NULL && (a->m_ai->m_flags5D4 & 0x400200))
                g_actorDebugScripted_002EF698++;
            else
                g_actorDebugActive_002EF694++;
        }
        if ((mask == 0 || (a->m_drawFlags & mask)) && Actor_CheckVisible(gp, a)) {
            SX2SortList_AddActor(g_sx2SortList, a);
        } else if (a->m_ai != NULL && a->m_ai->m_250 >= 0) {
            g_actorBoneBuffer = a->m_matrices;
            a->m_ai->UpdateSkeleton(0, 100);
        }
        a = next;
    }
    for (SX2SortItem* item = g_sx2SortList->m_head; item != NULL; item = item->m_next) {
        for (SX2SortItem* s = item; s != NULL; s = s->m_same) {
            SX2Actor* a = (SX2Actor*)s->m_data;
            if (reflections) {
                SX2ActorFloorEntry* e = (SX2ActorFloorEntry*)a->m_floorEntry;
                if (e != NULL && (e->m_flags52 & 0x10)) {
                    f32 h = e->m_height;
                    if (h > a->m_pos.y)
                        h = a->m_pos.y;
                    a->m_drawFlags |= 1;
                    a->m_reflection.m[0] = 1.0f;
                    a->m_reflection.m[1] = 0.0f;
                    a->m_reflection.m[2] = 0.0f;
                    a->m_reflection.m[3] = 0.0f;
                    a->m_reflection.m[4] = 0.0f;
                    a->m_reflection.m[5] = -1.0f;
                    a->m_reflection.m[6] = 0.0f;
                    a->m_reflection.m[7] = 0.0f;
                    a->m_reflection.m[8] = 0.0f;
                    a->m_reflection.m[9] = 0.0f;
                    a->m_reflection.m[10] = 1.0f;
                    a->m_reflection.m[11] = 0.0f;
                    a->m_reflection.m[12] = 0.0f;
                    a->m_reflection.m[13] = h * 2.0f;
                    a->m_reflection.m[14] = 0.0f;
                    a->m_reflection.m[15] = 1.0f;
                } else {
                    a->m_drawFlags &= ~1;
                }
            }
            Actor_PrepareDraw(gp, a, a->m_owner != NULL, pass);
        }
    }
    if (g_actorPostDrawHook_002EF340 != NULL)
        g_actorPostDrawHook_002EF340(1, pass);
}

// ---- bullet fly-by sounds -----------------------------------------------------------------------------------
// The weapon sound table (0x7C bytes per weapon; loaded by another file into this file's .bss).
struct SX2ActorWeaponSound {
    s16 m_weapon;              // 0x00: weapon stats index
    u8 m_02[0x70 - 0x02];
    s16 m_flyBy;               // 0x70: fly-by sound (-1 / 0x2C3 none)
    s16 m_flyByFocus;          // 0x72: ... while the player focuses
    f32 m_flyByRange;          // 0x74
    u8 m_78[0x7C - 0x78];
};
PON_SIZE(SX2ActorWeaponSound, 0x7C);
PON_DATA(0x003069D0) SX2ActorWeaponSound* g_actorWeaponSounds = NULL;
PON_DATA(0x003069D4) u32 g_actorWeaponSoundCount = 0;
class SX2ActorSoundSystem {        // the CSingleton created by 0x0002CD82 (0x002EB708)
public:
    u8 m_000[0x134];
    s32 m_134;                 // 0x134: 1 mutes the fly-by sounds
};
void CSingleton_Create_Actor_0002CD82();
PON_REF(0x0002CD82, &CSingleton_Create_Actor_0002CD82);
extern SX2ActorSoundSystem* g_actorSoundSystem_002EB708;
PON_REF(0x002EB708, &g_actorSoundSystem_002EB708);
extern u8* g_actorWeaponStats_002EB714;        // WeaponStats.h's table, 0xF4 bytes per weapon
PON_REF(0x002EB714, &g_actorWeaponStats_002EB714);
class SX2ActorSoundPlay {
public:
    s32 Play(s32 sound, s32 kind, void (*callback)(s32, s32, s32, SX2ActorBulletFX*), SX2ActorBulletFX* user, s32 a5,
             s32* handle);                                     // 0x000CB7B3
    void SetPosition(s32 handle, s32 kind, f32 x, f32 y, f32 z);   // 0x000CAF7C
};
PON_REF(0x000CB7B3, &SX2ActorSoundPlay::Play);
PON_REF(0x000CAF7C, &SX2ActorSoundPlay::SetPosition);
struct SX2ActorCameraPos {         // the viewport's camera (+0x2AC) as far as used here
    u8 m_00[0x38];
    Vec3 m_pos;                // 0x38
};
struct SX2ActorViewportCamera {
    u8 m_000[0x2AC];
    SX2ActorCameraPos* m_camera;   // 0x2AC
};

// When a bullet (not the player's) crosses the camera's plane (normal: the
// bullet's direction) this frame, close enough to the camera, its weapon's
// fly-by sound plays where it crossed.
// "fly": the bullet 0x40000000 (bulletFX 0x4C000000), its shooter 0x40200000, the sound table 0x4A000000.
// PON_FIXTURE fly: poke=0x40000438:{0x4C000000|0x4C000000|0} poke=0x002EB708:0x4A100000 poke=0x4A100134:{0|0|1}
// PON_FIXTURE fly: poke=0x400003F8:{0|0x40200000} poke=0x40200144:{0x4B000000|0} poke=0x4B00002C:{1|0xB2}
// PON_FIXTURE fly: poke=0x002EEC54:0x40100000 poke=0x40100144:{0x40300000|0x40200000} poke=0x4C000010:{-1|-1|3}
// PON_FIXTURE fly: poke=0x400003FC:{0|0x40400000} poke=0x4040043C:0x4D000000 poke=0x4D000128:{0x4E0000F4|0x4E0001E8}
// PON_FIXTURE fly: poke=0x4C000068:{0x4E0000F4|0x4E0001E8} poke=0x002EB714:0x4E000000 poke=0x003069D0:0x4A000000
// PON_FIXTURE fly: poke=0x003069D4:{2|1|0} poke=0x4A000000:{2|1} poke=0x4A00007C:{1|2} poke=0x4A000070:{5|-1|0x2C3} poke=0x4A000072:{6|-1}
// PON_FIXTURE fly: poke=0x4A0000EC:{7|-1} poke=0x4A0000EE:{8|0x2C3} poke=0x4A000074:{0x447A0000|0x42C80000} poke=0x4A0000F0:0x447A0000
// PON_FIXTURE fly: poke=0x40300178:{0|0x4C100000} poke=0x4C1005D5:{0|1} poke=0x40000144:0x4B100000 poke=0x4B100054:float
// PON_FIXTURE fly: poke=0x002EEC5C:0x4A200000 poke=0x4A2002AC:0x4A300000 poke=0x4A300038:float poke=0x4A30003C:float poke=0x4A300040:float
// PON_FIXTURE fly: poke=0x40000060:{0x3F800000|0|0x3F3504F3} poke=0x40000064:{0|0x3F800000} poke=0x40000068:{0|0x3F3504F3}
// PON_FIXTURE fly: poke=0x400000E4:float poke=0x400000E8:float poke=0x400000EC:float poke=0x400000CC:float poke=0x400000D0:float
// PON_FIXTURE fly: poke=0x400000D4:float stub=0x000CB7B3:{1|0} poke=0x002EA6D8:0x4A400000
// PON_TEST: args=0x40000000 ret=u8 use=fly seeds=1024
PON_FUNC(0x000B2F4F) u8 Bullet_PlayFlyBy(SX2Actor* b) {
    if (b->m_bulletFX == NULL)
        return 0;
    CSingleton_Create_Actor_0002CD82();
    if (g_actorSoundSystem_002EB708->m_134 == 1)
        return 1;
    SX2Actor* shooter = b->m_shooter;
    SX2ActorGamePointers* gp = g_actorGamePointers_002EEC54;
    if (shooter != NULL && shooter->m_header != NULL &&
        (shooter == gp->m_player || shooter->m_header->m_type == 0xB2))
        return 1;
    if (b->m_bulletFX->m_10 != -1)
        return 1;
    u8* stats;
    if (b->m_weapon != NULL)
        stats = (u8*)b->m_weapon->m_weaponFX->m_weaponStats;
    else
        stats = b->m_bulletFX->m_stats;
    s32 weapon = (s32)(stats - g_actorWeaponStats_002EB714) / 0xF4;
    u32 i;
    for (i = 0; i < g_actorWeaponSoundCount; i++) {
        if (g_actorWeaponSounds[i].m_weapon == weapon)
            break;
    }
    if (i >= g_actorWeaponSoundCount)
        return 1;
    // The original tests the record's address for NULL (integer arithmetic keeps the test).
    u32 recAddr = i * 0x7C + (u32)g_actorWeaponSounds;
    if (recAddr == 0)
        return 1;
    SX2ActorWeaponSound* rec = (SX2ActorWeaponSound*)recAddr;
    s32 sound = rec->m_flyBy;
    SX2Actor* player = gp->m_player;
    if (player != NULL && player->m_ai != NULL && (((u8*)&player->m_ai->m_flags5D4)[1] & 1))
        sound = rec->m_flyByFocus;
    if (sound == -1 || sound == 0x2C3)
        return 1;
    f32 range = rec->m_flyByRange;
    f32 half = b->m_header->m_54;
    const Vec3* cam = &((SX2ActorViewportCamera*)g_actorViewport_002EEC5C)->m_camera->m_pos;
    f32 nx = b->m_world.m[8];
    f32 ny = b->m_world.m[9];
    f32 nz = b->m_world.m[10];
    f32 d = 0.0f - cam->x * nx - cam->y * ny - cam->z * nz;
    f32 s0 = b->m_E4.z * nz + b->m_E4.y * ny + b->m_E4.x * nx + d;
    f32 reach = range + half;
    if (!(s0 > 0.0f - reach))
        return 1;
    f32 s1 = b->m_pos.z * nz + b->m_pos.y * ny + nx * b->m_pos.x + d;
    if (!(reach > s1))
        return 1;
    f32 t = s0 / (s0 - s1);
    f32 u = 1.0f - t;
    Vec3 p;
    p.x = b->m_E4.x * u + t * b->m_pos.x;
    p.y = b->m_pos.y * t + b->m_E4.y * u;
    p.z = b->m_pos.z * t + b->m_E4.z * u;
    f32 dz = cam->z - p.z;
    f32 dy = cam->y - p.y;
    f32 dx = cam->x - p.x;
    if (!(range * range > dz * dz + dy * dy + dx * dx))
        return 1;
    NP3_EnsureSoundEngine_Actor_00022E10();
    SX2ActorSoundPlay* snd = (SX2ActorSoundPlay*)g_actorSoundEngine_002EA6D8;
    if (snd->Play(sound, 2, SX2ActorSound_BulletCallback, b->m_bulletFX, 0, &b->m_bulletFX->m_10) == 1)
        snd->SetPosition(b->m_bulletFX->m_10, 2, p.x, p.y, p.z);
    return 1;
}

// ---- bullet hits --------------------------------------------------------------------------------------------
class SX2ActorPlayerState {        // CSX3Player (g_pPlayer) as far as used here
public:
    u8 IsState3Or4();                          // 0x00047DE6
    u8 IsFlag74Or94Set();                      // 0x00047DF9
    u8 IsActor8C(SX2Actor* actor);             // 0x00047E11
    u8 IsPlayerFlag5D5();                      // 0x00048399
};
PON_REF(0x00047DE6, &SX2ActorPlayerState::IsState3Or4);
PON_REF(0x00047DF9, &SX2ActorPlayerState::IsFlag74Or94Set);
PON_REF(0x00047E11, &SX2ActorPlayerState::IsActor8C);
PON_REF(0x00048399, &SX2ActorPlayerState::IsPlayerFlag5D5);
x87 Vec3_DistanceSq_Actor_00017DC0(const Vec3* a, const Vec3* b);
PON_REF(0x00017DC0, &Vec3_DistanceSq_Actor_00017DC0);
s32 Random_Range_Actor_0004BDF5(s32 lo, s32 hi);
PON_REF(0x0004BDF5, &Random_Range_Actor_0004BDF5);
void HealthBar_PlayHitOnHud_000F6BE3(s32 direction);   // CHealthBarOverlay::PlayHitOnHud
PON_REF(0x000F6BE3, &HealthBar_PlayHitOnHud_000F6BE3);
void Reticle_OnActorHit_000F7166(SX2Actor* bullet);    // CReticleOverlay::OnActorHit
PON_REF(0x000F7166, &Reticle_OnActorHit_000F7166);
PON_REF(0x0009C2D5, &SX2ActorBrain::Hates);
PON_REF(0x000AFD1F, &Actor_OnProjectileNear);
PON_REF(0x000AEC07, &Actor_HitBodyPart);

void Actor_DebugLine_00023ECD(s32 colour, const Vec3* a, const Vec3* b, s32 a4, f32 a5);   // the folded empty function
PON_REF(0x00023ECD, &Actor_DebugLine_00023ECD);

// MSVC converts an x87 value to an integer by calling __ftol2 (0x001F9A34);
// clang's inline conversion would reload the control word (see Perlin.cpp).
static __forceinline s64 Actor_Ftol2(x87 v) {
    s64 r;
    __asm__("call __ftol2" : "=A"(r) : "t"(v) : "st", "ecx", "cc");
    return r;
}

// The held items, unless they are gone (flag 4).
// PON_TEST: args={0|0x40000000} ret=ptr poke=0x4000041C:{0|0x40100000} poke=0x40100088:{0|4|0x104}
PON_FUNC(0x000B5059) SX2Actor* Actor_HeldLeft(SX2Actor* actor) {
    if (actor == NULL || actor->m_heldLeft == NULL || (actor->m_heldLeft->m_flags & 4))
        return NULL;
    return actor->m_heldLeft;
}

// PON_TEST: args={0|0x40000000} ret=ptr poke=0x40000420:{0|0x40100000} poke=0x40100088:{0|4|0x104}
PON_FUNC(0x000B5077) SX2Actor* Actor_HeldRight(SX2Actor* actor) {
    if (actor == NULL || actor->m_heldRight == NULL || (actor->m_heldRight->m_flags & 4))
        return NULL;
    return actor->m_heldRight;
}

static __forceinline f32 Actor_Wrap180(f32 a) {
    while (a > 180.0f)
        a -= 360.0f;
    while (-180.0f > a)
        a += 360.0f;
    return a;
}

// Moves a bullet's hit test along its path this frame (+0xE4 -> +0xCC): the
// nearest actor whose sphere the segment crosses (dodging, allies, the shooter
// and invulnerable actors excepted; skinned actors by body part) is hit unless
// the level is in the way; a riot shield (held item 0x4A) facing the shot
// stops it. The hit actor gets the hit part / heading (+0x3CA / +0x3C8), its
// AI is hurt and the HUD reacts. Returns whether an actor was hit.
// "hit": the bullet 0x40000000 (bulletFX 0x4C000000, header 0x4B000000), shooter 0x40200000,
// actors 0x40300000 / 0x40400000 (headers 0x4B100000, aiheaders 0x4D000000 / 0x4D100000).
// PON_FIXTURE hit: poke=0x40000144:0x4B000000 poke=0x4B000054:float poke=0x4B00002C:{1|4|7} stub=0x00049764:{0|1}
// PON_FIXTURE hit: poke=0x002EEC54:0x40100000 poke=0x4010014C:{0x40300000|0x40300000|0} poke=0x40300080:{0|0x40400000} poke=0x40400080:0
// PON_FIXTURE hit: poke=0x40000438:0x4C000000 poke=0x4C000060:{0|0|0|4} poke=0x002CF220:0x4A000000
// PON_FIXTURE hit: stub=0x00047DE6:{0|0|0|1} stub=0x00047DF9:{0|0|0|1} stub=0x00047E11:{0|0|0|1} stub=0x00048399:{0|1}
// PON_FIXTURE hit: poke=0x400003F8:{0x40200000|0|0x40200000} poke=0x4020041C:{0|0x40500000} poke=0x40200420:{0|0x40600000}
// PON_FIXTURE hit: poke=0x40500088:{0|4} poke=0x40600088:{4|0} poke=0x405003E8:{0|0x4A100000} poke=0x406003E8:{0|0x4A100000}
// PON_FIXTURE hit: poke=0x4A100060:{0|0xBF800000|0x3F800000} poke=0x4020016C:{0|0x4D200000} poke=0x4D20005C:0x4E200000
// PON_FIXTURE hit: poke=0x40200088:{0|0x20000} poke=0x40000060:float poke=0x40000064:float poke=0x40000068:float
// PON_FIXTURE hit: poke=0x002EF594:0x4A300000 poke=0x4A300184:{0|1} poke=0x4A3002A8:{0|0|1}
// PON_FIXTURE hit: poke=0x40300144:0x4B100000 poke=0x40400144:0x4B100000 poke=0x4B100000:{1|0x11|0|1} poke=0x40100000:{0|0|0x10}
// PON_FIXTURE hit: poke=0x40300088:{0|0|0x20000|0x40} poke=0x40400088:{0x20000|0} poke=0x4030016C:{0x4D000000|0x4D000000|0}
// PON_FIXTURE hit: poke=0x4040016C:0x4D100000 poke=0x4D00005C:{0x4E000000|0x4E000000|0} poke=0x4D10005C:0x4E100000
// PON_FIXTURE hit: stub=0x0009C298:{0|0|1} poke=0x40300178:{0|0x4C300000} poke=0x40400178:{0x4C400000|0}
// PON_FIXTURE hit: poke=0x4C3005D4:{0|0x1000000} poke=0x4C4005D4:{0x1000000|0} poke=0x40000148:{0xB9|0}
// PON_FIXTURE hit: poke=0x4C300864:0x4E300000 poke=0x4C400864:0x4E300000 poke=0x4E300054:{0|50|100|-1} stub=0x0004BDF5:{0|60|99}
// PON_FIXTURE hit: poke=0x40000094:{0|5} stub=0x00017DC0:f{100|100000}
// PON_FIXTURE hit: poke=0x40300120:float poke=0x40300124:float poke=0x40300128:float poke=0x4030012C:{0x447A0000|0x42C80000}
// PON_FIXTURE hit: poke=0x40400120:float poke=0x40400124:float poke=0x40400128:float poke=0x4040012C:{0x447A0000|0x44FA0000}
// PON_FIXTURE hit: poke=0x400000CC:float poke=0x400000D0:float poke=0x400000D4:float poke=0x400000E4:float poke=0x400000E8:float poke=0x400000EC:float
// PON_FIXTURE hit: stub=0x000AEC07:{0xFF|3|0} out=0x000AEC07:3:float out=0x000AEC07:3@4:float out=0x000AEC07:3@8:float
// PON_FIXTURE hit: poke=0x4030041C:0x40700000 poke=0x40700148:0x4A poke=0x40300040:float poke=0x40300048:float
// PON_FIXTURE hit: poke=0x4C300040:float poke=0x4C300048:float stub=0x00112C99:f{0|90|-170|45|180|-190} stub=0x00112CEF:f{0|90|-170|45|135|180|-190|-300|300}
// PON_FIXTURE hit: stub=0x00047263:{0x4A400000} poke=0x4A4000BC:{0|0|1} poke=0x002EEC5C:0x4A500000
// PON_FIXTURE hit: poke=0x4A500258:float poke=0x4A500260:float poke=0x4C000036:{6|0} stub=0x0009C2D5:{0|1}
// PON_FIXTURE hit: poke=0x40100144:0x40800000 poke=0x4080016C:0x4D300000 poke=0x4D30005C:0x4E400000 poke=0x4C000068:{0|0x4A600000}
// PON_FIXTURE hit: poke=0x4A6000C0:float poke=0x40200144:0x4B200000 poke=0x4B200028:{0x11|1} poke=0x40200178:{0|0x4C500000} poke=0x4C5005D4:{0|0x400000}
// PON_TEST: args=0x40000000,int,{0|1|0} ret=u8 use=hit seeds=4096 deref=0x00047263:1:12 deref=0x00047263:0:12
// PON_TEST: deref=0x000AEC07:1:12 deref=0x000AEC07:2:12
PON_FUNC(0x000B3285) u8 Bullet_HitActors(SX2Actor* b, u32 hitArg, s32 noInvulnerable) {
    f32 bulletRadius = b->m_header->m_54;
    SX2Actor* a = g_actorGamePointers_002EEC54->m_actors;
    f32 best = 100000000.0f;
    SX2Actor* hit = NULL;
    if (b->m_bulletFX->m_flags60 & 0xC)
        return 0;
    SX2ActorPlayerState* player = (SX2ActorPlayerState*)g_actorPlayer_002CF220;
    if (player->IsState3Or4() || player->IsFlag74Or94Set())
        noInvulnerable = 1;
    SX2Actor* right = Actor_HeldRight(b->m_shooter);
    SX2Actor* left = Actor_HeldLeft(b->m_shooter);
    if ((right != NULL && right->m_lockStore != NULL && 0.0f > right->m_lockStore->m_60) ||
        (left != NULL && left->m_lockStore != NULL && 0.0f > left->m_lockStore->m_60)) {
        b->m_hitActor = NULL;
        return 0;
    }
    f32 dirX = b->m_world.m[8];
    f32 dirY = b->m_world.m[9];
    f32 dirZ = b->m_world.m[10];
    s32 heading = 0;
    s32 part = 0xFF;
    u8 isBullet = 0;
    u8 testParts = 0;
    if (Weapon_IsBullet_00049764(b->m_header->m_type, 1)) {
        isBullet = 1;
        testParts = 1;
    }
    if (b->m_header->m_type == 4)
        testParts = 1;
    SX2Actor* shooter = NULL;
    u8 shooterFlag = 0;
    if (b->m_shooter != NULL && b->m_shooter->m_aiHeader != NULL) {
        shooter = b->m_shooter;
        shooterFlag = (u8)((shooter->m_flags >> 17) & 1);
    }
    if (g_actorDebugSettings_002EF594->m_184 != 0)
        Actor_DebugLine_00023ECD(0x32, &b->m_pos, &b->m_E4, 0, 5.0f);
    Vec3 bestPos;
    f32 bestDist;
    for (; a != NULL; a = a->m_next) {
        if (!(a->m_header->m_flags & 1))
            continue;
        if (g_actorGamePointers_002EEC54->m_flags & 0x10)
            noInvulnerable = 1;
        if (noInvulnerable && (a->m_flags & 0x20000))
            continue;
        if (a->m_aiHeader == NULL || a->m_aiHeader->m_brain == NULL)
            continue;
        if (shooter != NULL && !shooterFlag && !(a->m_flags & 0x20000) &&
            a->m_aiHeader->m_brain->IsAlly(shooter->m_aiHeader->m_brain))
            continue;
        if (player->IsActor8C(a))
            continue;
        if (a->m_flags & 0x40)
            continue;
        if (a->m_ai != NULL && (a->m_ai->m_flags5D4 & 0x1000000) &&
            (b->m_148 != 0xB9 || !player->IsPlayerFlag5D5())) {
            if (a == g_actorGamePointers_002EEC54->m_player)
                continue;
            f32 dodge = (f32)a->m_ai->m_fightAI->m_stats.m_dodge;
            if (dodge >= 100.0f)
                continue;
            if (dodge > (f32)Random_Range_Actor_0004BDF5(0, 100))
                continue;
        }
        if (a == b->m_shooter || (a->m_flags & 0x10))
            continue;
        if (b->m_94 < 3 && b->m_shooter != NULL && b->m_shooter != g_actorGamePointers_002EEC54->m_player &&
            b->m_shooter->m_aiHeader->m_brain->IsAlly(a->m_aiHeader->m_brain) &&
            (x87)62500.0f > Vec3_DistanceSq_Actor_00017DC0(&b->m_shooter->m_pos, &b->m_pos))
            continue;
        f32 r = a->m_12C + bulletRadius;
        f32 d = 0.0f - a->m_centre.x * dirX - a->m_centre.y * dirY - a->m_centre.z * dirZ;
        f32 s0 = b->m_E4.x * dirX + dirZ * b->m_E4.z + dirY * b->m_E4.y + d;
        if (!(s0 > 0.0f - r))
            continue;
        f32 s1 = b->m_pos.z * dirZ + b->m_pos.y * dirY + dirX * b->m_pos.x + d;
        if (!(r > s1))
            continue;
        f32 t = s0 / (s0 - s1);
        f32 u = 1.0f - t;
        Vec3 p;
        p.x = b->m_E4.x * u + t * b->m_pos.x;
        p.z = b->m_pos.z * t + u * b->m_E4.z;
        p.y = b->m_pos.y * t + u * b->m_E4.y;
        f32 tx = b->m_pos.x - p.x;
        f32 ty = b->m_pos.y - p.y;
        f32 tz = b->m_pos.z - p.z;
        f32 travel = tz * tz + ty * ty + tx * tx;
        if (!(best > travel))
            continue;
        f32 cx = a->m_centre.x - p.x;
        f32 cy = a->m_centre.y - p.y;
        f32 cz = a->m_centre.z - p.z;
        f32 distSq = cz * cz + cy * cy + cx * cx;
        Actor_OnProjectileNear(a, distSq, r, b);
        if (!(r * r > distSq))
            continue;
        part = 0xFF;
        u32 hf = a->m_header->m_flags;
        if ((hf & 1) && !(hf & 0x10) && testParts) {
            Vec3 from = b->m_pos;
            Vec3 to = b->m_E4;
            Vec3 at;
            part = Actor_HitBodyPart(a, &from, &to, &at);
            if (part != 0xFF) {
                best = travel;
                bestPos = p;
                b->m_bulletFX->m_hitPos = at;
                hit = a;
            }
        } else {
            best = travel;
            bestPos = p;
            b->m_bulletFX->m_hitPos = p;
            hit = a;
        }
        const Mat4* m = &a->m_world;
        if (a->m_heldLeft != NULL && a->m_heldLeft->m_148 == 0x4A)
            m = &a->m_ai->m_matrix;
        Vec2 v1;
        v1.x = dirX;
        v1.y = dirZ;
        Vec2 v2;
        v2.x = 0.0f - m->m[8];
        v2.y = 0.0f - m->m[10];
        f32 h1 = (f32)v1.HeadingDegrees();
        heading = -(s32)(s16)Actor_Ftol2((x87)h1 - v2.HeadingDegrees());
    }
    if (hit == NULL) {
        b->m_hitActor = NULL;
        return 0;
    }
    Vec3 from = b->m_pos;
    if (SX3Collide_Sweep_Actor_00047263(&from, &bestPos, 0.0f, 0, 0, 0, NULL, 0xF000, 0x20001000, 0, 0, 0, 0)->m_flags &
        1) {
        b->m_flags |= 0x200;
        b->m_hitActor = NULL;
        return 0;
    }
    SX2Actor* shield = hit->m_heldLeft;
    if (shield != NULL && shield->m_148 == 0x4A) {
        f32 ang = Actor_Wrap180((f32)heading + 180.0f);
        if (ang >= -90.0f && 90.0f >= ang && g_actorDebugSettings_002EF594->m_2A8 == 0) {
            RimTrace("RIOTSHIELD WAS HIT\n");
            hit->m_heldLeft->m_flags |= 0x80;
            b->m_flags |= 0x200;
            b->m_hitActor = NULL;
            if (b->m_bulletFX != NULL)
                b->m_bulletFX->m_flags60 |= 0x40;
            return 0;
        }
    }
    if (hit->m_flags & 0x20000) {
        Vec2 v1;
        v1.x = dirX;
        v1.y = dirZ;
        Vec2 cam;
        cam.x = ((SX2ActorRenderView*)g_actorViewport_002EEC5C)->m_camera.m[8];
        cam.y = 0.0f - ((SX2ActorRenderView*)g_actorViewport_002EEC5C)->m_camera.m[10];
        f32 h1 = (f32)v1.HeadingDegreesUnit();
        s16 rel = (s16)Actor_Ftol2((x87)h1 - cam.HeadingDegreesUnit());
        f32 ang = Actor_Wrap180((f32)rel + 180.0f);
        s32 side;
        if (ang >= -45.0f && 45.0f >= ang)
            side = 1;
        else if (ang >= -135.0f && -45.0f >= ang)
            side = 0;
        else if (ang >= 45.0f && 135.0f >= ang)
            side = 2;
        else
            side = 3;
        HealthBar_PlayHitOnHud_000F6BE3(side);
    }
    if (part != 0xFF) {
        if (b->m_shooter != NULL && b->m_shooter->m_header->m_category == 0x11)
            part |= 0x4000;
        else
            part |= 0x2000;
    }
    hit->m_flags |= 0x80;
    hit->m_hitPart = (u16)part;
    hit->m_1A4 = 1;
    hit->m_454 = hitArg;
    hit->m_hitHeading = (u16)heading;
    hit->m_3CC = 0;
    if (b->m_shooter != NULL)
        hit->m_aiHeader->m_lastAttacker = b->m_shooter;
    else
        hit->m_aiHeader->m_lastAttacker = NULL;
    if (hit != b->m_shooter)
        hit->m_aiHeader->OnHurt(b->m_shooter, 1, isBullet == 1 ? 1 : 2);
    if (b->m_shooter != NULL && b->m_shooter->m_ai != NULL && (b->m_shooter->m_ai->m_flags5D4 & 0x400000))
        hit->m_aiHeader->m_lastAttacker = NULL;
    b->m_hitActor = hit;
    Reticle_OnActorHit_000F7166(b);
    SX2ActorBulletFX* fx = b->m_bulletFX;
    if (fx->m_36 == 6 &&
        g_actorGamePointers_002EEC54->m_player->m_aiHeader->m_brain->Hates(b->m_hitActor->m_aiHeader->m_brain)) {
        u8* stats = fx->m_stats;
        if (stats != NULL)
            g_actorGamePointers_002EEC54->m_player->AddFocus(*(f32*)(stats + 0xC0));
    }
    return 1;
}

// ---- actor sound sequences ----------------------------------------------------------------------------------
// The 48 sound slots of actors (built by the static initializer 0x002190A1).
PON_DATA(0x00306EE0) SX2ActorSoundSlot g_actorSoundSlots[48];
class SX2ActorSoundVolume {
public:
    void SetVolume(s32 handle, s32 kind, f32 volume);   // 0x000CB0B7
};
PON_REF(0x000CB0B7, &SX2ActorSoundVolume::SetVolume);
PON_REF(0x000AECE9, &SX2ActorSound_Callback);

// Plays `sound` at the actor (once per actor and sound) in a free slot.
// PON_FIXTURE seq: poke=0x002EA6D8:0x4A000000 poke=0x00306EE8:{0|0x40000000} poke=0x00306EE0:{5|6}
// PON_FIXTURE seq: poke=0x00306EF4:{0x40000000|0} poke=0x00306EEC:{6|5} poke=0x00306F00:{0|0x40100000}
// PON_FIXTURE seq: poke=0x400000CC:float poke=0x400000D0:float poke=0x400000D4:float poke=0x400004E4:float
// PON_TEST: args=0x40000000,{5|6|7} ret=int use=seq seeds=256 stub=0x000CB7B3:{1|0} out=0x000CB7B3:5:int
// PON_TEST: poke=0x00306F0C:{0|0x40100000}
// PON_TEST: poke=0x00306F18:0x40100000 poke=0x00306F24:0x40100000 poke=0x00306F30:0x40100000 poke=0x00306F3C:0x40100000 poke=0x00306F48:0x40100000 poke=0x00306F54:0x40100000
// PON_TEST: poke=0x00306F60:0x40100000 poke=0x00306F6C:0x40100000 poke=0x00306F78:0x40100000 poke=0x00306F84:0x40100000 poke=0x00306F90:0x40100000 poke=0x00306F9C:0x40100000
// PON_TEST: poke=0x00306FA8:0x40100000 poke=0x00306FB4:0x40100000 poke=0x00306FC0:0x40100000 poke=0x00306FCC:0x40100000 poke=0x00306FD8:0x40100000 poke=0x00306FE4:0x40100000
// PON_TEST: poke=0x00306FF0:0x40100000 poke=0x00306FFC:0x40100000 poke=0x00307008:0x40100000 poke=0x00307014:0x40100000 poke=0x00307020:0x40100000 poke=0x0030702C:0x40100000
// PON_TEST: poke=0x00307038:0x40100000 poke=0x00307044:0x40100000 poke=0x00307050:0x40100000 poke=0x0030705C:0x40100000 poke=0x00307068:0x40100000 poke=0x00307074:0x40100000
// PON_TEST: poke=0x00307080:0x40100000 poke=0x0030708C:0x40100000 poke=0x00307098:0x40100000 poke=0x003070A4:0x40100000 poke=0x003070B0:0x40100000 poke=0x003070BC:0x40100000
// PON_TEST: poke=0x003070C8:0x40100000 poke=0x003070D4:0x40100000 poke=0x003070E0:0x40100000 poke=0x003070EC:0x40100000 poke=0x003070F8:0x40100000 poke=0x00307104:0x40100000
// PON_TEST: poke=0x00307110:0x40100000 poke=0x0030711C:0x40100000
PON_FUNC(0x000B3C83) s32 ActorSequence_Play(SX2Actor* actor, u32 sound) {
    NP3_EnsureSoundEngine_Actor_00022E10();
    s32 handle = -1;
    SX2ActorSoundPlay* snd = (SX2ActorSoundPlay*)g_actorSoundEngine_002EA6D8;
    SX2ActorSoundSlot* slot = NULL;
    for (s32 i = 0; i < 48; i++) {
        SX2ActorSoundSlot* s = &g_actorSoundSlots[i];
        if (s->m_actor == NULL) {
            if (slot == NULL)
                slot = s;
        } else if (s->m_actor == actor && s->m_sound == sound) {
            return 0;
        }
    }
    if (slot == NULL) {
        RimTrace("ActorSequencePlay():  Out of trackers!  Cannot play!\n");
        return 0;
    }
    if (snd->Play(sound, 2, (void (*)(s32, s32, s32, SX2ActorBulletFX*))SX2ActorSound_Callback,
                  (SX2ActorBulletFX*)slot, 0, &handle) == 1) {
        slot->m_sound = sound;
        slot->m_handle = handle;
        slot->m_actor = actor;
        snd->SetPosition(handle, 2, actor->m_pos.x, actor->m_pos.y, actor->m_pos.z);
        ((SX2ActorSoundVolume*)snd)->SetVolume(handle, 2, actor->m_4E4);
    }
    return 1;
}

// Stops the actor's slots playing `sound` (NULL: any actor, 0xFFFF: any sound).
// PON_TEST: args={0|0x40000000|0x40100000},{5|6|0xFFFF} ret=int use=seq seeds=256
PON_FUNC(0x000B3D5A) s32 ActorSequence_Stop(SX2Actor* actor, u32 sound) {
    NP3_EnsureSoundEngine_Actor_00022E10();
    SX2ActorSoundEngine* snd = g_actorSoundEngine_002EA6D8;
    SX2ActorSoundSlot* s = g_actorSoundSlots;
    for (s32 n = 48; n != 0; n--, s++) {
        if ((actor == NULL || actor == s->m_actor) && (sound == 0xFFFF || sound == s->m_sound)) {
            snd->Stop(s->m_handle, 2, 0, 0, 0);
            snd->Release(s->m_handle, 2);
            s->m_handle = -1;
            s->m_actor = NULL;
            s->m_sound = 0xFFFF;
        }
    }
    return 1;
}

// The slots' sounds follow their actors.
// PON_TEST: ret=int use=seq seeds=64 poke=0x40100000:float
PON_FUNC(0x000B3DCE) s32 ActorSequence_Update() {
    NP3_EnsureSoundEngine_Actor_00022E10();
    SX2ActorSoundPlay* snd = (SX2ActorSoundPlay*)g_actorSoundEngine_002EA6D8;
    SX2ActorSoundSlot* s = g_actorSoundSlots;
    for (s32 n = 48; n != 0; n--, s++) {
        SX2Actor* a = s->m_actor;
        if (a != NULL)
            snd->SetPosition(s->m_handle, 2, a->m_pos.x, a->m_pos.y, a->m_pos.z);
    }
    return 1;
}

// Moves actors in sleeping zones (no zone flag 1 or 4) to the second list (flag
// 8, effects released) and the others back (all of them with `keepAll`).
// "lists": actors 0x40200000.. in both lists, zones 0x4E000000 / 0x4E100000.
// PON_FIXTURE lists: poke=0x4010014C:{0x40200000|0x40200000|0} poke=0x40200080:{0x40300000|0} poke=0x40300080:0
// PON_FIXTURE lists: poke=0x40200084:0 poke=0x40300084:0x40200000 poke=0x40100150:{0x40400000|0} poke=0x40400080:{0x40500000|0}
// PON_FIXTURE lists: poke=0x40500080:0 poke=0x40200094:{0|-1} poke=0x40300094:{-1|0} poke=0x40400094:{0|-1} poke=0x40500094:0
// PON_FIXTURE lists: poke=0x402001A0:{0x4E000000|0x4E100000} poke=0x403001A0:0x4E000000 poke=0x404001A0:{0x4E100000|0x4E000000}
// PON_FIXTURE lists: poke=0x405001A0:0x4E100000 poke=0x4E000000:{0|2} poke=0x4E100000:{1|4}
// PON_TEST: args=0x40100000,{0|1|0} ret=void use=lists seeds=256
PON_FUNC(0x000B3E23) void Actors_UpdateLists(SX2ActorGamePointers* gp, u8 keepAll) {
    SX2Actor* a = gp->m_actors;
    if (!keepAll && a != NULL) {
        do {
            SX2Actor* next = a->m_next;
            if (a->m_94 != -1 && !(a->m_zone->m_flags & 5)) {
                if (a->m_prev != NULL)
                    a->m_prev->m_next = next;
                if (a->m_next != NULL)
                    a->m_next->m_prev = a->m_prev;
                a->m_prev = NULL;
                a->m_next = gp->m_actors2;
                gp->m_actors2 = a;
                a->m_flags |= 8;
                Actor_ReleaseFX(a, 0);
                if (gp->m_actors == a)
                    gp->m_actors = next;
            }
            a = next;
        } while (a != NULL);
    }
    SX2Actor* prev = NULL;
    for (a = gp->m_actors2; a != NULL;) {
        SX2Actor* next = a->m_next;
        if (a->m_94 != -1 && !keepAll && !(a->m_zone->m_flags & 5)) {
            prev = a;
        } else {
            if (prev != NULL)
                prev->m_next = next;
            if (gp->m_actors != NULL)
                gp->m_actors->m_prev = a;
            a->m_prev = NULL;
            a->m_next = gp->m_actors;
            gp->m_actors = a;
            a->m_flags &= ~8;
            if (gp->m_actors2 == a)
                gp->m_actors2 = next;
        }
        a = next;
    }
}

// ---- damage -------------------------------------------------------------------------------------------------
class SX2ActorPlayerFlag94 {
public:
    u8 IsFlag94Set(s32 flag);                  // 0x00047DAB (CSX3Player::IsFlag94Set)
};
PON_REF(0x00047DAB, &SX2ActorPlayerFlag94::IsFlag94Set);
extern s32 g_actorDamageCaps_002EF598;         // enables the health-cap damage below
PON_REF(0x002EF598, &g_actorDamageCaps_002EF598);

// Takes `amount` of health (its absolute value; not the player while flag 0x2E
// of CSX3Player +0x94 is set), gives focus for it (a third for the player) and,
// below a share of the cap, lowers the cap too.
// PON_TEST: conv=thiscall this=0x40000000 args={0x41200000|0xC1200000|0|0x7FC00000} ret=void
// PON_TEST: poke=0x002EEC54:0x40100000 poke=0x40100144:{0x40000000|0x40200000} poke=0x002CF220:0x4A000000
// PON_TEST: stub=0x00047DAB:{0|0|1} poke=0x400003C0:{0x42C80000|0x41200000|0} poke=0x400003C4:{0x42C80000|0x42480000}
// PON_TEST: poke=0x40000144:0x4B000000 poke=0x40000178:{0x4C000000|0x4C000000|0} poke=0x4C000864:{0x4D000000|0}
// PON_TEST: poke=0x4D0000BD:int poke=0x002EF598:{0|1|1} stub=0x00021E6B:f{1|0.5|2} poke=0x4D000066:{50|100|10}
// PON_TEST: poke=0x4D000060:int poke=0x4D000028:{100|50} poke=0x4000016C:0x4E000000
PON_FUNC(0x000B3F36) void SX2Actor::Hurt(f32 amount) {
    if (this == g_actorGamePointers_002EEC54->m_player &&
        ((SX2ActorPlayerFlag94*)g_actorPlayer_002CF220)->IsFlag94Set(0x2E))
        return;
    if (0.0f > amount)
        amount = 0.0f - amount;
    f32 h = m_health - amount;
    if (0.0f > h)
        h = 0.0f;
    if (h > m_healthCap)
        h = m_healthCap;
    m_health = h;
    RimTrace("%s Health is now %f\n", m_header->m_name, (f64)h);
    m_1A4 = 1;
    if (m_ai == NULL || m_ai->m_fightAI == NULL)
        return;
    // The original tests the stats' address (FightAI +0x10) for NULL.
    u32 statsAddr = (u32)m_ai->m_fightAI + 0x10;
    if (statsAddr == 0)
        return;
    SX2ActorFightStats* stats = (SX2ActorFightStats*)statsAddr;
    s32 gain = stats->m_focusPerHit;
    if (this != g_actorGamePointers_002EEC54->m_player)
        AddFocus((f32)gain);
    else
        AddFocus((f32)((x87)gain * (x87)0.33));
    if (g_actorDamageCaps_002EF598 == 0)
        return;
    x87 stat = Cs_Stat_Actor_00021E6B(m_aiHeader, 0x18);
    if (!((x87)stats->m_capShare * (x87)0.01f * (x87)m_healthCap * stat >= (x87)m_health))
        return;
    f32 floor = (f32)(stats->m_capFloor * stats->m_maxHealth) * 0.01f;
    f32 cap = m_healthCap - (f32)stats->m_capLoss * 0.01f * amount;
    m_healthCap = floor > cap ? floor : cap;
}

// The hit sounds by actor type (8 bytes each; this file's .bss, filled by another file).
struct SX2ActorHitSound {
    s32 m_type;
    u16 m_sound;
    u16 m_06;
};
PON_DATA(0x003069E0) SX2ActorHitSound* g_actorHitSounds = NULL;
PON_DATA(0x003069E4) u32 g_actorHitSoundCount = 0;

// Plays the hit sound of the actor's type at the actor (from frame 6 on).
// PON_TEST: args=0x40000000 ret=int poke=0x002EEC54:0x40100000 poke=0x40100104:{0|5|6|100}
// PON_TEST: poke=0x40000144:{0x4B000000|0x4B000000|0} poke=0x4B00002C:{3|4|5} poke=0x003069E0:0x4A000000
// PON_TEST: poke=0x003069E4:{2|1|0} poke=0x4A000000:4 poke=0x4A000004:int poke=0x4A000008:3 poke=0x4A00000C:int
// PON_TEST: stub=0x000CB7B3:{1|0} out=0x000CB7B3:5:int poke=0x400000CC:float poke=0x400000D0:float poke=0x400000D4:float
PON_FUNC(0x000B40BA) s32 Actor_PlayHitSound(SX2Actor* a) {
    s32 handle = -1;
    NP3_EnsureSoundEngine_Actor_00022E10();
    SX2ActorSoundPlay* snd = (SX2ActorSoundPlay*)g_actorSoundEngine_002EA6D8;
    if (g_actorGamePointers_002EEC54->m_frame <= 5)
        return 0;
    SX2ActorHeader* h = a->m_header;
    if (h == NULL)
        return 0;
    s32 type = h->m_type;
    for (u32 i = 0; i < g_actorHitSoundCount; i++) {
        if (g_actorHitSounds[i].m_type == type) {
            s32 r = snd->Play(g_actorHitSounds[i].m_sound, 1, NULL, NULL, 0, &handle);
            if (r == 1)
                snd->SetPosition(handle, r, a->m_pos.x, a->m_pos.y, a->m_pos.z);
            break;
        }
    }
    return 1;
}

// ---- freeing an actor ---------------------------------------------------------------------------------------
void AI_ClearPlayerMark_Actor_00086B0C(SX2Actor* actor);
PON_REF(0x00086B0C, &AI_ClearPlayerMark_Actor_00086B0C);
class SX2ActorAIRelease {
public:
    void Release_0007736C();                   // 0x0007736C (AnimEd)
};
PON_REF(0x0007736C, &SX2ActorAIRelease::Release_0007736C);
class SX2ActorRimRunTimeRemove {
public:
    u8 RemoveActor(SX2Actor* actor);           // 0x0012CE1D (RimRunTimeManager::RemoveActor)
};
PON_REF(0x0012CE1D, &SX2ActorRimRunTimeRemove::RemoveActor);
void Actor_Fn_000BB180(SX2Actor* actor);       // SX2AnimPlayerCallback.cpp area
PON_REF(0x000BB180, &Actor_Fn_000BB180);
class SX2ActorDialogMan {
public:
    static SX2ActorDialogMan* GetInstance();                   // 0x00149747
    s32 stifleCustom(void* actor, s32 dialogId);               // 0x00148FDE
    s32 stifleDefault(void* actor, s32 voice, s32 dialogId);   // 0x00148F78
};
PON_REF(0x00149747, &SX2ActorDialogMan::GetInstance);
PON_REF(0x00148FDE, &SX2ActorDialogMan::stifleCustom);
PON_REF(0x00148F78, &SX2ActorDialogMan::stifleDefault);
class SX2ActorShockwaves {
public:
    void RemoveForActor(SX2Actor* actor, s32 hardpoint);       // 0x000AB657 (SX3PostFX.cpp)
};
PON_REF(0x000AB657, &SX2ActorShockwaves::RemoveForActor);
void __thiscall SX2Physics_DeleteController_Actor_000FE584(SX2ActorCollisionWorld* self, SX2Actor* actor);
PON_REF(0x000FE584, &SX2Physics_DeleteController_Actor_000FE584);
class SX2ActorFightAIMove {
public:
    void ResetMove();                          // 0x0005E234 (FightAI)
};
PON_REF(0x0005E234, &SX2ActorFightAIMove::ResetMove);
class SX2ActorFightComSlots {
public:
    s32 FindSlot(SX2Actor* occupant);          // 0x0005A4BB (FightCom)
};
PON_REF(0x0005A4BB, &SX2ActorFightComSlots::FindSlot);
extern s32 g_actorFlySmithSoundOwner_002CFB24;
PON_REF(0x002CFB24, &g_actorFlySmithSoundOwner_002CFB24);
void SX3Collide_Destroy_Actor_00046DF1(SX2ActorCollide* c);
PON_REF(0x00046DF1, &SX3Collide_Destroy_Actor_00046DF1);
void AI_DeleteHeader_Actor_000891C3(SX2ActorAIHeader* h);
PON_REF(0x000891C3, &AI_DeleteHeader_Actor_000891C3);
extern void (*g_actorFreeHook_002EF34C)(SX2Actor* actor);
PON_REF(0x002EF34C, &g_actorFreeHook_002EF34C);
PON_REF(0x000AF4A7, &SX2Actor::SetLTF);
PON_REF(0x000B3D5A, &ActorSequence_Stop);
PON_REF(0x000ABDDA, &Actor_SetOwner);
PON_REF(0x000ABCAD, &Actor_FreeMatrices);
struct SX2ActorPlayerLock {            // CSX3Player +0xD4 (SX3Player.h) as far as used here
    u32 m_flags;               // 0x00: 0x400 locked on
    u32 m_04;
    SX2Actor* m_target;        // 0x08
};

static __forceinline void Actor_ForgetPtr(void* slot, void* who) {
    if (*(void**)slot == who)
        *(void**)slot = NULL;
}

// Frees an actor: detaches it from the AI, RIM, dialogue, effects and physics,
// frees its held items first, removes every reference other actors keep to it
// or its AI, unlinks it from its list and frees what it owns.
// "free": the actor 0x40000000 (header 0x4B000000), another actor 0x40200000 (AI 0x4C200000, aiheader 0x4D200000).
// PON_FIXTURE free: poke=0x40000178:{0|0x4C000000} poke=0x40000144:0x4B000000 poke=0x4B000028:{0xA|0xF|1|0x12}
// PON_FIXTURE free: poke=0x400004A8:{0|0x4A000000} poke=0x4B000000:{0|1} poke=0x002EEC54:0x40100000 poke=0x401001BC:0x4A100000
// PON_FIXTURE free: poke=0x40000470:{0|0x4A200000} poke=0x4A200000:0x4A210000 poke=0x4A210000:0x7C2D0000 poke=0x400003F4:{0|0x40300000} poke=0x400003EC:{0|0|0x40800000}
// PON_FIXTURE free: poke=0x40000084:{0|0x40400000} poke=0x40400080:0x40000000 poke=0x4010014C:{0x40200000|0x40000000|0}
// PON_FIXTURE free: poke=0x40100150:{0|0x40200000} poke=0x40200080:{0|0x40000000} poke=0x40000080:{0|0x40500000}
// PON_FIXTURE free: poke=0x40000088:{0|8} poke=0x40500084:0x40000000 poke=0x40500080:0 poke=0x40500144:0x4B100000 poke=0x4050016C:0 poke=0x402003F8:{0x40000000|0} poke=0x402003FC:{0x40000000|0}
// PON_FIXTURE free: poke=0x40200178:{0x4C200000|0} poke=0x4C200864:{0x4E200000|0} poke=0x4E20039C:{0x4C000000|0x4C300000}
// PON_FIXTURE free: poke=0x4C30041C:0x40000000 poke=0x4020016C:{0x4D200000|0} poke=0x40200144:0x4B100000 poke=0x4B100000:{1|0}
// PON_FIXTURE free: poke=0x4D20005C:{0x4E300000|0} poke=0x4E3006D0:{0x40000000|0} poke=0x4D200088:{0x40000000|0}
// PON_FIXTURE free: poke=0x4D2001B4:{0x40000000|0} poke=0x4D2001D8:{0x40000000|0} poke=0x4D20030C:{0x40000000|0}
// PON_FIXTURE free: poke=0x4D2000DC:{0|2} poke=0x4D2000E0:{0x40000000|0} poke=0x4D2000E8:{0|0x40000000}
// PON_FIXTURE free: poke=0x402003E0:{0|0x4A300000} poke=0x402003E4:{0|0x4A300000} poke=0x4A300008:{0x40000000|0}
// PON_FIXTURE free: poke=0x402003E8:{0|0x4A400000} poke=0x4A400008:{0x40000000|0|5} poke=0x402004A8:{0|0x4A500000}
// PON_FIXTURE free: stub=0x0005A4BB:{-1|0|1} poke=0x002EF594:0x4A600000 poke=0x4A600314:{0|4}
// PON_FIXTURE free: poke=0x401005D4:{0|1|2} poke=0x401005D8:{0x40200000|0x40300000} poke=0x401005EC:{0x40200000|0}
// PON_FIXTURE free: poke=0x002CFB24:{0|1|-1} execute=0x001F9AB0
// PON_FIXTURE free: poke=0x4C200664:{0x4C000000|0} poke=0x4C200688:{0x4C000000|0} poke=0x4C200410:{0x4C000000|0}
// PON_FIXTURE free: poke=0x4C200660:{0x4C000000|0} poke=0x4C200674:{0x4C000000|0}
// PON_FIXTURE free: poke=0x4C200668:{0x4C000000|0} poke=0x4C20066C:{0|0x4C000000} poke=0x4C200650:{0x4C000000|0} poke=0x4C200670:{0|0x4C000000} poke=0x4C20068C:{0x4C000000|0}
// PON_FIXTURE free: poke=0x4D2001B8:{0x40000000|0} poke=0x4D2001BC:{0|0x40000000} poke=0x4D2001D4:{0x40000000|0} poke=0x4D2001DC:{0|0x40000000} poke=0x4D2001F0:{0x40000000|0} poke=0x4D200310:{0|0x40000000}
// PON_FIXTURE free: poke=0x002CF220:{0|0x4A700000} poke=0x4A7000D4:{0|0x4A800000} poke=0x4A800008:{0x40000000|0}
// PON_FIXTURE free: poke=0x40100144:{0x40000000|0x40200000} poke=0x40000440:{0|0x4A900000} poke=0x40100148:{0x40000000|0}
// PON_FIXTURE free: poke=0x002EEC5C:0x4AA00000 poke=0x4AA00278:{0x40000000|0} poke=0x4AA004BC:0x4AB00000
// PON_FIXTURE free: poke=0x4000016C:{0|0x4D000000} poke=0x400003E8:{0|0x4AC00000} poke=0x40000168:{0|0x4AD00000}
// PON_FIXTURE free: poke=0x4AD00008:{0|0x4AE00000} poke=0x4AE00008:0 poke=0x40000164:{0|0x4AF00000}
// PON_FIXTURE free: poke=0x002EF34C:{0|0x7C300000} poke=0x002EFB0C:0x7C400000
// Held items are freed first, recursively, while +0x3EC is set: the item 0x40800000 (owner 0x40000000)
// leaves the owner's list in Actor_SetOwner, whose stub clears the owner's +0x3EC for that.
// PON_FIXTURE free: out=0x000ABDDA:*0x400003EC:0 poke=0x408003F4:0x40000000 poke=0x40800080:0 poke=0x40800084:0
// PON_FIXTURE free: poke=0x408003EC:0 poke=0x40800178:0 poke=0x40800144:0x4B100000 poke=0x4080016C:0
// PON_FIXTURE free: poke=0x408004A8:0 poke=0x40800470:0 poke=0x40800440:0 poke=0x40800168:0 poke=0x40800164:0
// PON_FIXTURE free: poke=0x4D0000DC:{0|1}
// 0x000B4493 cannot run: 0x000B4451-0x000B4460 already cleared the aiheader's +0x1F0 when it held the
// freed (non-NULL) actor, and the stores in between write NULL to its +0x30C / +0x310 only.
// PON_TEST: args=0x40000000 ret=void use=free seeds=1024 dead=0xB4493-0xB4493
PON_FUNC(0x000B4160) void Actor_Free(SX2Actor* a) {
    AI_ClearPlayerMark_Actor_00086B0C(a);
    a->SetLTF(NULL);
    if (a->m_ai != NULL)
        ((SX2ActorAIRelease*)a->m_ai)->Release_0007736C();
    ((SX2ActorRimRunTimeRemove*)&g_actorRimRunTime_0030F7B4)->RemoveActor(a);
    g_actorLastPlayerId = a->m_id;
    strncpy(g_actorLastPlayerName, a->m_header->m_name, 15);
    g_actorLastPlayerName[15] = 0;
    Actor_Fn_000BB180(a);
    if (a->m_fightCom != NULL) {
        operator delete(a->m_fightCom);
        a->m_fightCom = NULL;
    }
    ActorSequence_Stop(a, 0xFFFF);
    if (a->m_header->m_category == 0xA) {
        SX2ActorDialogMan* dm = SX2ActorDialogMan::GetInstance();
        dm->stifleCustom(a, -1);
        dm->stifleDefault(a, -1, -1);
        ((SX2ActorShockwaves*)(*(u8**)((u8*)g_actorViewport_002EEC5C + 0x4BC) + 0xDC))->RemoveForActor(a, -1);
    }
    s32 category = a->m_header->m_category;
    if (category != 0x12 && category != 0xF && category != 0x1B)
        RimTrace("Freed actor %s, EntityID: %d\n", a->m_header->m_name, a->m_id);
    if (a->m_header->m_flags & 1)
        SX2Physics_DeleteController_Actor_000FE584(g_actorGamePointers_002EEC54->m_collisionWorld, a);
    a->m_94 = -1;
    a->m_98 = -1.0f;
    g_actorGamePointers_002EEC54->m_collisionWorld->RemoveActor(a);
    if (a->m_470 != NULL)
        a->m_470->Delete(1);
    a->m_474 = 0;
    if (a->m_owner != NULL)
        Actor_SetOwner(a, NULL, 0);
    while (a->m_childHead != NULL)
        Actor_Free(a->m_childHead);
    SX2ActorGamePointers* gp = g_actorGamePointers_002EEC54;
    if (a->m_prev == NULL && gp->m_actors != a)
        a->m_flags |= 8;
    else
        a->m_flags &= ~8;
    if (a->m_header->m_category != 0xF) {
        for (s32 pass = 0; pass < 2; pass++) {
            for (SX2Actor* o = pass == 0 ? gp->m_actors : gp->m_actors2; o != NULL; o = o->m_next) {
                Actor_ForgetPtr(&o->m_shooter, a);
                Actor_ForgetPtr(&o->m_weapon, a);
                if (o->m_ai != NULL && o->m_ai->m_fightAI != NULL) {
                    SX2ActorAI* target = o->m_ai->m_fightAI->m_stats.m_moveTarget;
                    if (target != NULL && target->m_actor == a) {
                        o->m_ai->m_fightAI->m_stats.m_moveTarget = NULL;
                        o->m_ai->m_flags5D4 &= ~4;
                        ((SX2ActorFightAIMove*)o->m_ai->m_fightAI)->ResetMove();
                    }
                }
                if (o->m_aiHeader == NULL || !(o->m_header->m_flags & 1))
                    continue;
                SX2ActorBrain* brain = o->m_aiHeader->m_brain;
                if (brain != NULL && brain->m_6D0 == a) {
                    brain->m_6D0 = NULL;
                    brain->m_6CC = NULL;
                    brain->m_6DA = 0;
                }
                static const u16 kHeaderRefs[] = {0x88,  0x1B4, 0x1B8, 0x1BC, 0x1D4, 0x1D8,
                                                  0x1DC, 0x1F0, 0x30C, 0x310, 0x1F0};
                for (u32 k = 0; k < sizeof(kHeaderRefs) / sizeof(kHeaderRefs[0]); k++)
                    Actor_ForgetPtr((u8*)o->m_aiHeader + kHeaderRefs[k], a);
                for (s32 j = 0; j < o->m_aiHeader->m_DC; j++)
                    Actor_ForgetPtr((u8*)o->m_aiHeader + 0xE0 + j * 8, a);
                if ((o->m_lock != NULL && o->m_lock->m_target == a) ||
                    (o->m_lock2 != NULL && o->m_lock2->m_target == a)) {
                    o->m_flags &= ~0x400;
                    o->m_lock = NULL;
                    o->m_lock2 = NULL;
                }
                SX2ActorLock* store = o->m_lockStore;
                if (store != NULL && store->m_target != NULL && store->m_target == a) {
                    store->m_target = NULL;
                    o->m_flags &= ~0x400;
                }
                if (o->m_fightCom != NULL) {
                    s32 slot = ((SX2ActorFightComSlots*)o->m_fightCom)->FindSlot(a);
                    if (slot != -1) {
                        *(u32*)((u8*)o->m_fightCom + slot * 0x44 + 0x1C) = 0;
                        *((u8*)o->m_fightCom + slot * 0x44 + 0x24) = 0;
                        *(f32*)((u8*)o->m_fightCom + slot * 0x44 + 0x20) = 0.0f;
                    }
                }
                if (g_actorDebugSettings_002EF594->m_314 == 4) {
                    // The flight list loses the entries of `o` (not of the freed actor).
                    SX2ActorGamePointers* g = g_actorGamePointers_002EEC54;
                    s32 count = g->m_flyCount;
                    SX2ActorFlyEntry* e = g->m_fly;
                    for (s32 i = 0; i < count; i++, e++) {
                        if (e->m_actor != o)
                            continue;
                        if (i == g_actorFlySmithSoundOwner_002CFB24)
                            g_actorFlySmithSoundOwner_002CFB24 = -1;
                        SX2ActorFlyEntry* d = e;
                        for (s32 k = i; k < g->m_flyCount - 1; k++, d++)
                            memcpy(d, d + 1, sizeof(SX2ActorFlyEntry));
                        g->m_flyCount--;
                    }
                }
                if (a->m_ai == NULL || o->m_ai == NULL)
                    continue;
                SX2ActorFightAI* f = o->m_ai->m_fightAI;
                if (f != NULL && f->m_stats.m_moveTarget == a->m_ai)
                    f->m_stats.m_moveTarget = NULL;
                static const u16 kAIRefs[] = {0x664, 0x688, 0x668, 0x66C, 0x410, 0x650, 0x670, 0x68C, 0x674, 0x660};
                for (u32 k = 0; k < sizeof(kAIRefs) / sizeof(kAIRefs[0]); k++)
                    Actor_ForgetPtr((u8*)o->m_ai + kAIRefs[k], a->m_ai);
            }
        }
        SX2ActorPlayerLock* lock;
        if (g_actorPlayer_002CF220 != NULL &&
            (lock = *(SX2ActorPlayerLock**)((u8*)g_actorPlayer_002CF220 + 0xD4)) != NULL && lock->m_target == a) {
            lock->m_target = NULL;
            (*(SX2ActorPlayerLock**)((u8*)g_actorPlayer_002CF220 + 0xD4))->m_flags &= ~0x400;
        }
    }
    if (a != gp->m_player) {
        if (a->m_inventory != NULL) {
            g_pfnFree(a->m_inventory);
            a->m_inventory = NULL;
        }
        if (a == gp->m_player)
            gp->m_player = NULL;
    } else {
        gp->m_player = NULL;
    }
    Actor_ForgetPtr(&gp->m_148, a);
    Actor_ForgetPtr((u8*)g_actorViewport_002EEC5C + 0x278, a);
    gp->m_actorCount--;
    Actor_ReleaseFX(a, 1);
    SX3Collide_Destroy_Actor_00046DF1(a->m_collide);
    if (a->m_flags & 8) {
        SX2Actor* prev = NULL;
        for (SX2Actor* o = gp->m_actors2; o != NULL && o != a; o = o->m_next)
            prev = o;
        if (prev == NULL)
            gp->m_actors2 = a->m_next;
        else
            prev->m_next = a->m_next;
    } else {
        if (a->m_prev == NULL) {
            gp->m_actors = a->m_next;
            if (a->m_next != NULL)
                a->m_next->m_prev = NULL;
        } else {
            a->m_prev->m_next = a->m_next;
        }
        if (a->m_next != NULL)
            a->m_next->m_prev = a->m_prev;
    }
    SX2ActorAI* ai = a->m_ai;
    if (ai != NULL)
        delete ai;
    if (a->m_aiHeader != NULL)
        AI_DeleteHeader_Actor_000891C3(a->m_aiHeader);
    if (a->m_lockStore != NULL)
        g_pfnFree(a->m_lockStore);
    Actor_FreeMatrices(a);
    if (g_actorFreeHook_002EF34C != NULL)
        g_actorFreeHook_002EF34C(a);
    for (SX2ActorEventTime* e = a->m_eventTimes; e != NULL;) {
        SX2ActorEventTime* next = e->m_next;
        g_pfnFree(e);
        e = next;
    }
    if (a->m_164 != 0)
        g_pfnFree((void*)a->m_164);
    g_pfnFree(a);
}

PON_REF(0x000B4160, &Actor_Free);

// Frees actors that are gone (+0x94 == -1, not the player) after two frames
// in the sleeping list or three in the active one; within one call only the
// first one and those after the tenth are actually freed.
// "gone": sleeping actors 0x40200000 / 0x40300000, active 0x40400000 / 0x40500000.
// PON_FIXTURE gone: poke=0x002EEC54:0x40100000 poke=0x40100150:{0x40200000|0} poke=0x40200080:{0x40300000|0} poke=0x40300080:0
// PON_FIXTURE gone: poke=0x4010014C:{0x40400000|0} poke=0x40400080:{0x40500000|0} poke=0x40500080:0
// PON_FIXTURE gone: poke=0x40200094:{-1|0} poke=0x40300094:{-1|5} poke=0x40400094:{-1|0} poke=0x40500094:-1
// PON_FIXTURE gone: poke=0x4020049C:{0|1|5} poke=0x4030049C:{1|0} poke=0x4040049C:{1|2|0} poke=0x4050049C:{2|0}
// PON_FIXTURE gone: poke=0x40100144:{0|0x40200000|0x40400000}
// PON_TEST: ret=void use=gone seeds=256
PON_FUNC(0x000B48CB) void Actors_FreeGone() {
    SX2ActorGamePointers* gp = g_actorGamePointers_002EEC54;
    s32 freed = 0;
    for (SX2Actor* a = gp->m_actors2; a != NULL;) {
        a->m_flags |= 8;
        SX2Actor* next = a->m_next;
        if (a->m_94 == -1 && a != g_actorGamePointers_002EEC54->m_player) {
            if (++a->m_goneFrames >= 2) {
                if (freed == 0 || freed > 10)
                    Actor_Free(a);
                freed++;
            }
        } else {
            a->m_goneFrames = 0;
        }
        a = next;
    }
    for (SX2Actor* a = gp->m_actors; a != NULL;) {
        SX2Actor* next = a->m_next;
        if (a->m_94 == -1 && a != g_actorGamePointers_002EEC54->m_player) {
            if (++a->m_goneFrames >= 3) {
                if (freed == 0 || freed > 10)
                    Actor_Free(a);
                freed++;
            }
        } else {
            a->m_goneFrames = 0;
        }
        a = next;
    }
}

// ---- the actor pass -----------------------------------------------------------------------------------------
class SX2ActorCamBlender {
public:
    void* FindCamera(s32 id, u8 create, f32 blend);           // 0x00054C97 (CCamBlender::FindCamera)
};
PON_REF(0x00054C97, &SX2ActorCamBlender::FindCamera);
class SX2ActorAIHeaderLook {
public:
    void SetLookPoint(Vec3 p);                                 // 0x0008D7D5 (SX2AIHeader::SetLookPoint)
};
PON_REF(0x0008D7D5, &SX2ActorAIHeaderLook::SetLookPoint);
class SX2ActorFightComUpdate {
public:
    void Update();                                             // 0x00061373 (FightCom::Update)
};
PON_REF(0x00061373, &SX2ActorFightComUpdate::Update);
PON_REF(0x000B24D9, &Actor_Update);
PON_REF(0x000AFEA3, &Actor_UpdatePhysics);
PON_REF(0x000B3E23, &Actors_UpdateLists);
PON_REF(0x000AED23, &Actor_FlushSector);

// The frame's actor pass: with `playerOnly` just the player (update, physics
// with `physics`, health reset unless +0x1D0 bit 11 / debug +0xB0 are clear);
// else the sleeping lists, every other actor's update (thrown items of a
// shooter without a right-hand item are gone; +0x3BE counts down to gone),
// then physics for all but the player, and the sector flushing.
// "pass": gamepointers 0x40100000, the player 0x40200000, actors 0x40300000 / 0x40400000.
// PON_FIXTURE pass: poke=0x002EEC54:0x40100000 poke=0x002EEC5C:0x4A000000 poke=0x4A0002AC:0x4A100000 stub=0x00054C97:{0|0x4A200000}
// PON_FIXTURE pass: poke=0x002EF594:0x4A300000 poke=0x4A300314:{0|4} poke=0x40100570:{0|0x40300000} poke=0x4010051C:{0x40200000|0}
// PON_FIXTURE pass: poke=0x4020016C:0x4D200000 poke=0x4030016C:{0x4D300000|0} poke=0x402003E8:{0|0x4A400000}
// PON_FIXTURE pass: poke=0x402000CC:float poke=0x402000D0:float poke=0x402000D4:float
// PON_FIXTURE pass: poke=0x40100144:{0x40200000|0x40200000|0} poke=0x40200178:{0|0x4C200000} poke=0x402004A8:{0|0x4A500000}
// PON_FIXTURE pass: poke=0x40200094:{0|-1} poke=0x4A3000B0:{0|1} poke=0x401001D0:{0|0x800} poke=0x4C2005D4:{0|0x400000}
// PON_FIXTURE pass: poke=0x4010014C:{0x40300000|0x40200000} poke=0x40200080:{0x40300000|0} poke=0x40300080:{0x40400000|0}
// PON_FIXTURE pass: poke=0x40400080:0 poke=0x4A3001B0:{0|1} poke=0x40300498:{0|1} poke=0x40400498:0
// PON_FIXTURE pass: poke=0x40300144:0x4B000000 poke=0x40400144:0x4B100000 poke=0x4B00002C:{4|1} poke=0x4B10002C:4
// PON_FIXTURE pass: poke=0x403003F8:{0|0x40500000} poke=0x404003F8:0x40500000 poke=0x40500420:{0|0x40600000}
// PON_FIXTURE pass: poke=0x40300438:0x4A600000 poke=0x40400438:0x4A600000 poke=0x4A600060:{0|0x10}
// PON_FIXTURE pass: poke=0x403004A8:{0|0x4A500000} poke=0x403003BE:{0|1|2} poke=0x404003BE:0 poke=0x40300094:{0|-1}
// PON_FIXTURE pass: poke=0x40300178:{0|0x4C300000} poke=0x40400178:0 poke=0x40400094:0
// PON_FIXTURE pass: poke=0x403003F4:{0|0x40700000} poke=0x404003F4:{0|0x40700000}
// PON_FIXTURE pass: out=0x000B24D9:0@0x80:{0x40400000|0x40400000|0x40500000|0} poke=0x40500144:0x4B000000 poke=0x40500080:0 poke=0x405003F4:{0|0x40700000} poke=0x40500438:0x4A600000
// PON_TEST: args={0|1|0},{0|1},{0|1} ret=void use=pass seeds=512
PON_FUNC(0x000B4989) void Actors_UpdateAll(u8 playerOnly, s32 readPad, s32 physics) {
    SX2ActorGamePointers* gp = g_actorGamePointers_002EEC54;
    if (((SX2ActorCamBlender*)((SX2ActorViewportCamera*)g_actorViewport_002EEC5C)->m_camera)->FindCamera(0xB, 0, 1.0f))
        g_actorGamePointers_002EEC54->m_flags |= 0x20;
    else
        g_actorGamePointers_002EEC54->m_flags &= ~0x20;
    if (g_actorDebugSettings_002EF594->m_314 == 4) {
        SX2Actor* other = (SX2Actor*)gp->m_tieUp.m_active;
        SX2Actor* p = gp->m_tieUp.m_actor;
        if (other != NULL && p != NULL) {
            p->m_aiHeader->m_1B4 = other;
            other->m_aiHeader->m_1B4 = p;
            if (p->m_lockStore != NULL) {
                p->m_lock = p->m_lockStore;
                p->m_lockStore->m_6C = (u32)other;
            }
            if (other->m_aiHeader != NULL) {
                other->m_aiHeader->m_lookPoint = p->m_pos;
                ((SX2ActorAIHeaderLook*)other->m_aiHeader)->SetLookPoint(p->m_pos);
            }
        }
    }
    if (playerOnly) {
        SX2Actor* pl = gp->m_player;
        if (pl == NULL)
            return;
        Actor_Update(pl, readPad != 0, physics != 0);
        if (gp->m_player->m_fightCom != NULL)
            ((SX2ActorFightComUpdate*)gp->m_player->m_fightCom)->Update();
        if (physics) {
            pl = gp->m_player;
            if (pl->m_94 >= 0 && pl->m_ai != NULL)
                pl->m_ai->StartAction();
            Actor_UpdatePhysics(gp->m_player);
        }
        if (g_actorDebugSettings_002EF594->m_B0 == 0 && !(g_actorGamePointers_002EEC54->m_1D0 & 0x800))
            return;
        pl = gp->m_player;
        if (pl->m_ai != NULL && (pl->m_ai->m_flags5D4 & 0x400000))
            return;
        pl->ResetHealth();
        return;
    }
    Actors_UpdateLists(gp, 0);
    SX2Actor* player = gp->m_player;
    for (SX2Actor* a = gp->m_actors; a != NULL;) {
        SX2Actor* next = a->m_next;
        if (a != player && (g_actorDebugSettings_002EF594->m_1B0 == 0 || !a->m_active)) {
            if (a->m_header->m_type == 4 && a->m_shooter != NULL && a->m_shooter->m_heldRight == NULL &&
                !(a->m_bulletFX->m_flags60 & 0x10)) {
                a->m_94 = -1;
                a->m_98 = -1.0f;
            }
            Actor_Update(a, readPad != 0, physics != 0);
            if (a->m_fightCom != NULL)
                ((SX2ActorFightComUpdate*)a->m_fightCom)->Update();
            s16 t = a->m_3BE;
            if (t > 0) {
                t--;
                a->m_3BE = t;
                if (t == 0) {
                    a->m_94 = -1;
                    a->m_98 = -1.0f;
                }
            }
            if (physics && a->m_94 >= 0 && a->m_ai != NULL)
                a->m_ai->StartAction();
            if (next != NULL && next != a->m_next) {
                // The update changed the list: held items stop the pass.
                if (a->m_owner != NULL && next->m_owner != NULL)
                    break;
                if (next->m_owner != NULL)
                    next = a->m_next;
            }
        }
        a = next;
    }
    if (physics) {
        for (SX2Actor* a = gp->m_actors; a != NULL;) {
            SX2Actor* next = a->m_next;
            if (a != player)
                Actor_UpdatePhysics(a);
            a = next;
        }
    }
    Actor_FlushSector(gp);
}

// ---- small actor helpers ------------------------------------------------------------------------------------
PON_REF(0x000B3F36, &SX2Actor::Hurt);

// Adds `delta` to the health (negative: Hurt), clamped to [0, cap]; clears the AI's +0x6E0.
// PON_TEST: conv=thiscall this=0x40000000 args={0x41200000|0xC1200000|0|0x7FC00000} ret=void
// PON_TEST: poke=0x40000178:{0|0x4C000000} poke=0x400003C0:{0x42C80000|0x41200000|0xC2C80000|0x7FC00000}
// PON_TEST: poke=0x400003C4:{0x42C80000|0x42480000|0}
PON_FUNC(0x000B4C89) void SX2Actor::ChangeHealth(f32 delta) {
    if (m_ai != NULL)
        m_ai->m_6E0 = 0;
    if (0.0f > delta) {
        Hurt(0.0f - delta);
        return;
    }
    f32 h = m_health + delta;
    f32 v = 0.0f > h ? 0.0f : h;
    if (v > m_healthCap)
        v = m_healthCap;
    m_health = v;
}

// A one-byte flag object's constructor (an inline constructor emitted here; used by 0x00196B10 / 0x00196D30).
struct SX2ActorByteFlag {
    u8 m_value;
    SX2ActorByteFlag(u8 value);
};
// PON_TEST: conv=thiscall args=int ret=ptr
PON_FUNC(0x000B4CE8) SX2ActorByteFlag::SX2ActorByteFlag(u8 value) {
    m_value = value;
}

// The held / carried items (NULL for no actor).
// PON_TEST: args={0|0x40000000} ret=ptr poke=0x4000041C:int
PON_FUNC(0x000B4CF3) SX2Actor* Actor_GetHeldLeft(SX2Actor* actor) {
    if (actor == NULL)
        return actor;
    return actor->m_heldLeft;
}

// PON_TEST: args={0|0x40000000} ret=ptr poke=0x40000424:int
PON_FUNC(0x000B4D03) SX2Actor* Actor_Get424(SX2Actor* actor) {
    if (actor == NULL)
        return actor;
    return actor->m_424;
}

// PON_TEST: args={0|0x40000000} ret=ptr poke=0x40000420:int
PON_FUNC(0x000B4D13) SX2Actor* Actor_GetHeldRight(SX2Actor* actor) {
    if (actor == NULL)
        return actor;
    return actor->m_heldRight;
}

// PON_TEST: args={0|0x40000000} ret=ptr poke=0x40000428:int
PON_FUNC(0x000B4D23) SX2Actor* Actor_Get428(SX2Actor* actor) {
    if (actor == NULL)
        return actor;
    return actor->m_428;
}

// Drops the actor's lock-on (flag 0x400 off, flag 4 on, lock targets cleared).
// PON_TEST: args=0x40000000 ret=void poke=0x40000088:int poke=0x400003E8:{0|0x4C000000} poke=0x400003E0:{0|5} poke=0x400003E4:{0|6}
PON_FUNC(0x000B500B) void Actor_DropLock(SX2Actor* actor) {
    actor->m_flags = (actor->m_flags & ~0x400) | 4;
    if (actor->m_lockStore != NULL)
        actor->m_lockStore->m_target = NULL;
    if (actor->m_lock != NULL)
        actor->m_lock = NULL;
    if (actor->m_lock2 != NULL)
        actor->m_lock2 = NULL;
}

// PON_TEST: args={0|0x40000000} ret=ptr poke=0x4000042C:int
PON_FUNC(0x000B5049) SX2Actor* Actor_Get42C(SX2Actor* actor) {
    if (actor == NULL)
        return actor;
    return actor->m_42C;
}

// The held items only when they are gone (flag 4).
// PON_TEST: args=0x40000000 ret=ptr poke=0x4000041C:{0|0x40100000} poke=0x40100088:{0|4|0x104}
PON_FUNC(0x000B5095) SX2Actor* Actor_HeldLeftGone(SX2Actor* actor) {
    SX2Actor* h = actor->m_heldLeft;
    if (h == NULL || !(h->m_flags & 4))
        return NULL;
    return h;
}

// PON_TEST: args=0x40000000 ret=ptr poke=0x40000420:{0|0x40100000} poke=0x40100088:{0|4|0x104}
PON_FUNC(0x000B50AF) SX2Actor* Actor_HeldRightGone(SX2Actor* actor) {
    SX2Actor* h = actor->m_heldRight;
    if (h == NULL || !(h->m_flags & 4))
        return NULL;
    return h;
}

// Whether `actor` is the player and `flag` is set.
// PON_TEST: args={0x40000000|0x40100000},{0|1|5} ret=int poke=0x002EEC54:0x40200000 poke=0x40200144:0x40000000
PON_FUNC(0x000B5252) BOOL Actor_IsPlayerAnd(SX2Actor* actor, s32 flag) {
    return actor == g_actorGamePointers_002EEC54->m_player && flag != 0;
}

// ---- holding weapons ----------------------------------------------------------------------------------------
class SX2ActorKeyed {
public:
    void FindKeyedRecord(s32 row, void** where, u32* value, s32 key);  // 0x0006DC04 (SkAI_FindKeyedRecord)
};
PON_REF(0x0006DC04, &SX2ActorKeyed::FindKeyedRecord);

// Picks the owner's hold record for an item (`kind` -1: by the item's
// category and hand) into the item's aiheader +0x54 / +0x40.
// PON_FIXTURE hold: poke=0x40100144:0x4B000000 poke=0x4B000028:{0x13|0xD|0x11|0x17|0x18|0x19|1|5}
// PON_FIXTURE hold: poke=0x40000420:{0x40100000|0} poke=0x4000041C:{0|0x40200000} poke=0x4020043C:0x4C000000
// PON_FIXTURE hold: poke=0x4C000128:0x4C100000 poke=0x4C1000D4:{0|1} poke=0x4010043C:0x4C200000 poke=0x4C200128:0x4C300000
// PON_FIXTURE hold: poke=0x4C3000D4:{0|1} poke=0x40100148:{0x4A|1} poke=0x4010016C:0x4D000000 poke=0x40000178:0x4E000000
// PON_FIXTURE hold: poke=0x4E0005E8:int
// PON_TEST: args=0x40000000,0x40100000,{-1|-1|-1|0|3|-2} ret=void use=hold seeds=512
PON_FUNC(0x000B4D33) void Actor_SetHoldRecord(SX2Actor* owner, SX2Actor* item, s32 kind) {
    s32 category = item->m_header->m_category;
    if (category == 0x13 || category == 0x1E)
        return;
    if (kind == -1) {
        if (owner->m_heldRight == item) {
            switch (category) {
            case 0xD:
                kind = 0;
                break;
            case 0x11: {
                SX2Actor* left = owner->m_heldLeft;
                kind = (left != NULL && left->m_weaponFX->m_weaponStats->m_D4 != 0) ? 0 : 4;
                break;
            }
            case 0x17:
                kind = 1;
                break;
            case 0x18:
                kind = 2;
                break;
            case 0x19:
                kind = 3;
                break;
            default:
                return;
            }
        } else {
            switch (category) {
            case 1:
                if (item->m_148 != 0x4A)
                    return;
                kind = 7;
                break;
            case 0xD:
                kind = 5;
                break;
            case 0x11:
                if (item->m_weaponFX->m_weaponStats->m_D4 == 0)
                    return;
                kind = 5;
                break;
            case 0x17:
                kind = 6;
                break;
            default:
                return;
            }
        }
    } else if (kind < 0) {
        return;
    }
    u8* h = (u8*)item->m_aiHeader;
    ((SX2ActorKeyed*)owner->m_ai)->FindKeyedRecord(owner->m_ai->m_5E8, (void**)(h + 0x54), (u32*)(h + 0x40), kind);
}

// Whether the owner can take `item` with what it holds in +0x42C (dual
// wielding by the weapon stats +0xD4; the player only by those, other actors
// also by their FightAI +0x75).
// PON_FIXTURE dual: poke=0x40100144:0x4B000000 poke=0x4B000028:{0x13|0x1C|0x11|1|2|0xD}
// PON_FIXTURE dual: poke=0x4000042C:{0|0x40200000|0x40200000} poke=0x40200144:0x4B100000 poke=0x4B100028:{0x13|0x11}
// PON_FIXTURE dual: poke=0x002EEC54:0x40300000 poke=0x40300144:{0x40000000|0} poke=0x4020043C:0x4C000000
// PON_FIXTURE dual: poke=0x4C000128:0x4C100000 poke=0x4C1000D4:{0|1} poke=0x4010043C:0x4C200000 poke=0x4C200128:0x4C300000
// PON_FIXTURE dual: poke=0x4C3000D4:{0|1} poke=0x40000178:{0|0x4E000000} poke=0x4E000864:{0|0x4E100000} poke=0x4E100075:{0|1}
// PON_TEST: args=0x40000000,0x40100000 ret=u8 use=dual seeds=512
PON_FUNC(0x000B4E1C) u8 Actor_CanTakeSecond(SX2Actor* owner, SX2Actor* item) {
    s32 category = item->m_header->m_category;
    if (category == 0x13 || category == 0x1C || category == 0x1D || category == 0x1E)
        return 1;
    SX2Actor* held = owner->m_42C;
    if (held == NULL || held->m_header->m_category == 0x13)
        return 1;
    if (owner == g_actorGamePointers_002EEC54->m_player) {
        if (held->m_weaponFX->m_weaponStats->m_D4 == 0)
            return 0;
        return item->m_weaponFX->m_weaponStats->m_D4 != 0;
    }
    if (category == 1 || category == 2)
        return 1;
    SX2ActorAI* ai = owner->m_ai;
    if (ai != NULL && ai->m_fightAI != NULL && ai->m_fightAI->m_stats.m_65 == 0)
        return 0;
    if (held->m_weaponFX->m_weaponStats->m_D4 == 0)
        return 0;
    if (item->m_weaponFX->m_weaponStats->m_D4 != 0)
        return 1;
    return 0;
}

PON_REF(0x000B4E1C, &Actor_CanTakeSecond);

// Records `item` as the owner's second weapon (+0x42C) or, when it may be
// dual-wielded, as +0x428; marks +0x434 while the AI flags 0xFE4000 are set.
// PON_TEST: args=0x40000000,{0x40100000|0x40100000|0},{0|1} ret=void use=dual seeds=512 stub=0x000B4E1C:{0|1}
// PON_TEST: poke=0x4E0005F8:{0|2|0} poke=0x4E0005D8:{0|0x4000} poke=0x40000420:{0|0x40100000} poke=0x4000041C:{0x40100000|0}
// PON_TEST: poke=0x40000178:0x4E000000
PON_FUNC(0x000B4F02) void Actor_SetSecondItem(SX2Actor* owner, SX2Actor* item, u8 asSecond) {
    SX2ActorAI* ai = owner->m_ai;
    if (ai->m_flags5F8 & 2)
        return;
    if (item == NULL)
        return;
    if (asSecond) {
        if (owner->m_heldRight == item)
            return;
        owner->m_42C = item;
    } else {
        if (item->m_header != NULL && item->m_header->m_category == 0x1E)
            return;
        if (owner->m_heldLeft == item)
            return;
        if (Actor_CanTakeSecond(owner, item))
            owner->m_428 = item;
    }
    if (ai->m_flags5D8 & 0xFE4000)
        owner->m_434 = 1;
}

void Louie_RefreshWeaponSelector_Actor_0013D21D();
PON_REF(0x0013D21D, &Louie_RefreshWeaponSelector_Actor_0013D21D);

// Resets a held item's pose (aiheader matrix from its hold record +0x54, or
// identity; blend 0.1 / weight 1) and refreshes the player's weapon selector.
// PON_TEST: args=0x40000000 ret=void execute=0x001101ED,0x00110192 poke=0x40000144:0x4B000000 poke=0x4B000028:{0x13|1|0x1E|5}
// PON_TEST: poke=0x4000016C:0x4D000000 poke=0x4D000054:{0|0x4C000000} poke=0x4C000000:float poke=0x4C000014:float
// PON_TEST: poke=0x4C000030:float poke=0x4D000040:int poke=0x002EEC54:0x40100000 poke=0x40100144:{0x40200000|0}
// PON_TEST: poke=0x400003F4:{0x40200000|0}
PON_FUNC(0x000B4F79) void Actor_ResetHoldPose(SX2Actor* item) {
    s32 category = item->m_header->m_category;
    if (category != 0x13 && category != 0x1E) {
        item->m_flags &= ~4;
        item->m_aiHeader->m_50 = 0.1f;
        item->m_aiHeader->m_48 = 1.0f;
        Mat4* m = (Mat4*)item->m_aiHeader;
        if (item->m_aiHeader->m_holdRecord != NULL)
            *m = *item->m_aiHeader->m_holdRecord;
        else
            m->SetIdentity();
        item->m_aiHeader->m_58 = item->m_aiHeader->m_holdRecord;
        item->m_aiHeader->m_44 = item->m_aiHeader->m_40;
    }
    if (item->m_owner == g_actorGamePointers_002EEC54->m_player)
        Louie_RefreshWeaponSelector_Actor_0013D21D();
}

s32 Inventory_IsPairable_Actor_0003B13B(SX2Actor* item);
PON_REF(0x0003B13B, &Inventory_IsPairable_Actor_0003B13B);
PON_REF(0x000AF0D4, &Actor_ResetFocusEmptyTime);

// Whether the actor wants to pick `item` up: health / focus pick-ups while
// not full; weapons while it has none of the type, or a pairable second one,
// or less ammo than both can carry.
// "pick": the actor 0x40000000 (AI 0x4E000000, aiheader 0x4D000000), the item 0x40100000 (header 0x4B000000),
// held children 0x40200000 / 0x40300000 (weapon FX 0x4C200000 / 0x4C300000, stats 0x4C400000).
// PON_FIXTURE pick: poke=0x40000178:0x4E000000 poke=0x4E0005F8:{0|0|2} poke=0x4E0005D8:{0x4000000|0} poke=0x4000016C:0x4D000000
// PON_FIXTURE pick: poke=0x4D000314:{0xA|0} poke=0x40100144:0x4B000000 poke=0x4B000028:{0x1C|0x1D|1|1|1} poke=0x4B00002C:{5|6}
// PON_FIXTURE pick: poke=0x4E000864:{0x4E100000|0} poke=0x4E100028:{100|50} poke=0x400003C0:{0x42C80000|0x42480000}
// PON_FIXTURE pick: poke=0x400003D0:{0x42C80000|0x42480000} poke=0x400003D4:0x42C80000
// PON_FIXTURE pick: poke=0x400003EC:{0|0x40200000|0x40200000} poke=0x40200080:{0x40300000|0} poke=0x40300080:0
// PON_FIXTURE pick: poke=0x40200144:0x4B100000 poke=0x40300144:0x4B100000 poke=0x4B10002C:{5|6} stub=0x0003B13B:{0|1}
// PON_FIXTURE pick: poke=0x4020043C:0x4C200000 poke=0x4030043C:0x4C300000 poke=0x4C200128:0x4C400000 poke=0x4C300128:0x4C400000
// PON_FIXTURE pick: poke=0x4C20009C:{10|5} poke=0x4C30009C:{10|5} poke=0x4C20009E:{2|1} poke=0x4C400030:10 poke=0x4C40002C:{2|3}
// PON_TEST: args=0x40000000,{0x40100000|0x40100000|0} ret=u8 use=pick seeds=512
PON_FUNC(0x000B50C9) u8 Actor_WantsItem(SX2Actor* a, SX2Actor* item) {
    SX2ActorAI* ai = a->m_ai;
    if (ai->m_flags5F8 & 2)
        return 0;
    if (!(ai->m_flags5D8 & 0x4000000) && ((u8*)a->m_aiHeader)[0x314] != 0xA)
        return 0;
    if (item == NULL)
        return 0;
    SX2ActorHeader* itemHeader = item->m_header;
    s32 category = itemHeader->m_category;
    if (category == 0x1C) {
        __asm__("" : "+r"(ai));   // the original tests the AI after using it
        if (ai == NULL || ai->m_fightAI == NULL)
            return 0;
        u32 statsAddr = (u32)ai->m_fightAI + 0x10;
        if (statsAddr == 0)
            return 0;
        if (a->m_health >= (f32)((SX2ActorFightStats*)statsAddr)->m_maxHealth)
            return 0;
        return 1;
    }
    if (category == 0x1D) {
        if (a->m_focus >= a->m_focusMax)
            return 0;
        Actor_ResetFocusEmptyTime();
        return 1;
    }
    SX2Actor* first = NULL;
    SX2Actor* second = NULL;
    for (SX2Actor* c = a->m_childHead; c != NULL; c = c->m_next) {
        if (c->m_header->m_type == itemHeader->m_type) {
            if (first != NULL) {
                second = c;
                break;
            }
            first = c;
        }
    }
    if (first == NULL)
        return 1;
    if (second == NULL && Inventory_IsPairable_Actor_0003B13B(item))
        return 1;
    SX2ActorWeaponFX* f1 = first->m_weaponFX;
    if (f1->m_ammo != f1->m_weaponStats->m_30)
        return 1;
    if (second != NULL && second->m_weaponFX->m_ammo != second->m_weaponFX->m_weaponStats->m_30)
        return 1;
    if (f1->m_9E < f1->m_weaponStats->m_2C)
        return 1;
    if (second == NULL)
        return 0;
    s32 have = f1->m_9E + f1->m_ammo + second->m_weaponFX->m_ammo;
    s32 cap = second->m_weaponFX->m_weaponStats->m_2C + f1->m_weaponStats->m_30 + f1->m_weaponStats->m_2C;
    if (have < cap)
        return 1;
    return 0;
}

PON_REF(0x000B5059, &Actor_HeldLeft);
PON_REF(0x000B5077, &Actor_HeldRight);

// Sets the AI's weapon flags (+0x5D8 bits 0x20000-0x800000, 0x4000 riot
// shield) from the held items' categories, and the actor's flag 0x800 while
// one of 0xE0000 is set.
// "wf": the actor 0x40000000 (AI 0x4C000000), right item 0x40100000, left item 0x40200000.
// PON_FIXTURE wf: poke=0x40000178:0x4C000000 poke=0x4C0005D8:int poke=0x40000088:int execute=0x000B5059,0x000B5077
// PON_FIXTURE wf: poke=0x40000420:{0x40100000|0x40100000|0} poke=0x4000041C:{0x40200000|0|0x40200000}
// PON_FIXTURE wf: poke=0x40100088:0 poke=0x40200088:{0|0|4} poke=0x40100144:0x4B000000 poke=0x40200144:0x4B100000
// PON_FIXTURE wf: poke=0x4B000028:{0xD|0x11|0x17|0x18|0x19|1} poke=0x4B100028:{1|0xD|0x11|0x17|5}
// PON_FIXTURE wf: poke=0x4020043C:0x4C200000 poke=0x4C200128:0x4C300000 poke=0x4C3000D4:{0|1} poke=0x40200148:{0x4A|1}
// PON_TEST: args=0x40000000 ret=void use=wf seeds=512
PON_FUNC(0x000B5780) void Actor_UpdateWeaponFlags(SX2Actor* a) {
    a->m_ai->m_flags5D8 &= 0xFF01BFFF;
    SX2Actor* right = Actor_HeldRight(a);
    SX2Actor* left;
    if (right != NULL) {
        switch (right->m_header->m_category) {
        case 0xD:
            a->m_ai->m_flags5D8 |= 0x40000;
            break;
        case 0x11:
            left = Actor_HeldLeft(a);
            if (left != NULL && left->m_weaponFX->m_weaponStats->m_D4 != 0)
                a->m_ai->m_flags5D8 |= 0x40000;
            else
                a->m_ai->m_flags5D8 |= 0x20000;
            break;
        case 0x17:
            a->m_ai->m_flags5D8 |= 0x200000;
            break;
        case 0x18:
            a->m_ai->m_flags5D8 |= 0x800000;
            break;
        case 0x19:
            a->m_ai->m_flags5D8 |= 0x100000;
            break;
        }
        left = Actor_HeldLeft(a);
        if (left != NULL) {
            switch (left->m_header->m_category) {
            case 1:
                goto shield;
            case 0xD:
                a->m_ai->m_flags5D8 |= 0x80000;
                break;
            case 0x11:
                if (left->m_weaponFX->m_weaponStats->m_D4 != 0)
                    a->m_ai->m_flags5D8 |= 0x80000;
                break;
            case 0x17:
                a->m_ai->m_flags5D8 |= 0x400000;
                break;
            }
        }
    } else {
        left = Actor_HeldLeft(a);
        if (left != NULL) {
        shield:
            if (left->m_148 == 0x4A) {
                a->m_ai->m_flags5D8 |= 0x4000;
                left->m_flags |= 0x80000000;
            }
        }
    }
    if (a->m_ai->m_flags5D8 & 0xE0000)
        a->m_flags |= 0x800;
    else
        a->m_flags &= ~0xC00;
}

PON_REF(0x000B500B, &Actor_DropLock);
PON_REF(0x000B5780, &Actor_UpdateWeaponFlags);

static __forceinline void Actor_HolsterLeft(SX2Actor* a) {
    if (a->m_heldLeft->m_lockStore != NULL)
        a->m_heldLeft->m_lockStore->m_60 = 0.0f;
    if (a->m_heldLeft->m_header->m_category != 1) {
        Actor_DropLock(a->m_heldLeft);
        if (a->m_428 == a->m_heldLeft)
            a->m_428 = NULL;
        a->m_heldLeft = NULL;
    }
}

// Puts the held items away (with `leftOnly` just the left-hand one; riot
// shields, category 1, stay), then refreshes the weapon flags and the player's
// weapon selector.
// PON_FIXTURE hol: poke=0x40000178:0x4C000000 poke=0x4C0005F8:{0|0|2} poke=0x40000088:int
// PON_FIXTURE hol: poke=0x4000041C:{0x40100000|0} poke=0x40000420:{0x40200000|0} poke=0x40100144:0x4B000000 poke=0x4B000028:{1|5}
// PON_FIXTURE hol: poke=0x401003E8:{0|0x4A000000} poke=0x402003E8:{0|0x4A100000} poke=0x40000428:{0x40100000|0}
// PON_FIXTURE hol: poke=0x4000042C:{0x40200000|0} poke=0x002EEC54:0x40300000 poke=0x40300144:{0x40000000|0}
// PON_TEST: args=0x40000000,{0|1} ret=void use=hol seeds=256
PON_FUNC(0x000B58D2) void Actor_Holster(SX2Actor* a, u8 leftOnly) {
    if (a->m_ai->m_flags5F8 & 2)
        return;
    a->m_flags &= ~0x400;
    if (leftOnly) {
        if (a->m_heldLeft != NULL)
            Actor_HolsterLeft(a);
    } else {
        if (a->m_heldLeft != NULL)
            Actor_HolsterLeft(a);
        if (a->m_heldRight != NULL) {
            if (a->m_heldRight->m_lockStore != NULL)
                a->m_heldRight->m_lockStore->m_60 = 0.0f;
            Actor_DropLock(a->m_heldRight);
            if (a->m_42C == a->m_heldRight) {
                a->m_428 = NULL;
                a->m_42C = NULL;
            }
            a->m_heldRight = NULL;
        }
    }
    Actor_UpdateWeaponFlags(a);
    if (a == g_actorGamePointers_002EEC54->m_player)
        Louie_RefreshWeaponSelector_Actor_0013D21D();
}

PON_REF(0x000B4F79, &Actor_ResetHoldPose);
PON_REF(0x000B4D33, &Actor_SetHoldRecord);
PON_REF(0x000AF083, &SX2Actor::IsPlayer);

// Puts `item` into a hand: riot shields (category 1) and, beside a right-hand
// item that allows it (categories 0xD / 0x17, dual stats, or a throwable for
// AI actors), the left hand (item flag 0x800000); else the right hand. Then
// resets both hands' poses (`instant`, or +0x434 with a right-hand weapon) or
// drops their locks, picks the hold record and refreshes the flags.
// PON_FIXTURE eq: poke=0x40000178:0x4C000000 poke=0x4C0005F8:{0|0|2} poke=0x40000088:int poke=0x40100088:int
// PON_FIXTURE eq: poke=0x40100144:0x4B000000 poke=0x4B000028:{1|5|0x11} poke=0x4B00002C:int stub=0x0004994A:{0|1}
// PON_FIXTURE eq: poke=0x40000420:{0x40200000|0|0x40200000} poke=0x40200144:{0x4B100000|0x4B100000|0} poke=0x4B100028:{0xD|0x17|5|0x13}
// PON_FIXTURE eq: poke=0x4020043C:0x4C200000 poke=0x4C200128:0x4C300000 poke=0x4C3000D4:{0|1} stub=0x000AF083:{0|1}
// PON_FIXTURE eq: poke=0x4000041C:{0|0x40300000} poke=0x40300144:0x4B200000 poke=0x4B200028:{1|5} poke=0x40000434:{0|1}
// PON_FIXTURE eq: poke=0x4010016C:0x4D000000 poke=0x002EEC54:0x40400000 poke=0x40400144:{0x40000000|0}
// PON_TEST: args=0x40000000,0x40100000,int,{0|1|0},{-1|2} ret=void use=eq seeds=512
PON_FUNC(0x000B59FB) void Actor_Equip(SX2Actor* a, SX2Actor* item, s32 unused, u8 instant, s32 kind) {
    if (a->m_ai->m_flags5F8 & 2)
        return;
    a->m_flags &= ~0x400;
    if (item->m_header->m_category == 1) {
        a->m_heldLeft = item;
    } else {
        u8 left = 0;
        SX2Actor* right = a->m_heldRight;
        if (right != NULL && right->m_header != NULL) {
            s32 c = right->m_header->m_category;
            if (c == 0xD || c == 0x17 || right->m_weaponFX->m_weaponStats->m_D4 != 0)
                left = 1;
            if (!a->IsPlayer() && Weapon_IsThrowable_0004994A(item->m_header->m_type))
                left = 1;
        }
        if (left) {
            a->m_heldLeft = item;
            item->m_flags |= 0x800000;
        } else {
            a->m_heldRight = item;
            item->m_flags &= ~0x800000;
        }
    }
    SX2Actor* right = a->m_heldRight;
    if (right != NULL && right->m_header->m_category != 0x13 && right->m_header->m_category != 0x1E && a->m_434)
        instant = 1;
    if (instant) {
        if (right != NULL)
            Actor_ResetHoldPose(right);
        if (a->m_heldLeft != NULL)
            Actor_ResetHoldPose(a->m_heldLeft);
    } else {
        if (right != NULL)
            Actor_DropLock(right);
        SX2Actor* l = a->m_heldLeft;
        if (l != NULL && l->m_header->m_category != 1)
            Actor_DropLock(l);
    }
    Actor_SetHoldRecord(a, item, kind);
    item->m_aiHeader->m_48 = 1.0f;
    Actor_UpdateWeaponFlags(a);
    if (a == g_actorGamePointers_002EEC54->m_player)
        Louie_RefreshWeaponSelector_Actor_0013D21D();
}

u8 Actor_CanEquip_00049AD3(SX2Actor* owner, SX2Actor* item, u8 equip);
PON_REF(0x00049AD3, &Actor_CanEquip_00049AD3);
PON_REF(0x000B58D2, &Actor_Holster);
PON_REF(0x000B4F02, &Actor_SetSecondItem);
PON_REF(0x000B59FB, &Actor_Equip);
void Overlays_OnWeaponChanged_000F7EE8(SX2Actor** right, SX2Actor** left, SX2ActorInventory* inventory,
                                       SX2Actor* owner, SX2Actor* selected);
PON_REF(0x000F7EE8, &Overlays_OnWeaponChanged_000F7EE8);
extern "C" int rand(void);   // CRT 0x001F9A11 (config/symbols.d/Perlin.tsv)
PON_REF(0x0006C038, &SX2ActorAI::ActiveAnimFlags);
PON_REF(0x0003B0E9, &SX2ActorInventory::Find);
PON_REF(0x0003B167, &SX2ActorInventory::CanPairWith);
PON_REF(0x0003B1C0, &SX2ActorInventory::SetAtNextEmptySlot);
PON_REF(0x000B0F2A, &SX2Actor::AddHealth);
PON_REF(0x000B40BA, &Actor_PlayHitSound);
PON_REF(0x000B5252, &Actor_IsPlayerAnd);

// Picks `item` up. Category 3 pick-ups set a player flag, health (0x1C) and
// focus (0x1D) pick-ups are used at once. A weapon of a type the owner already
// holds twice (or once, when it does not pair) gives its ammo (the player gets
// half) and health to the held one(s), which `equip` wields again; otherwise
// it goes into a free or pairing inventory slot, the spare slot (`useSpare`),
// or - for the player with a full inventory - replaces the weapon the selector
// overlay hands back. A better weapon (its weaponFX +0x126 above 0, -10 for
// AI actors) is then taken into a hand. Returns NULL when the item was used up
// or merged, else the item.
// "pu": the owner 0x40000000 (AI 0x4E000000, inventory 0x4A000000), the item 0x40100000 (header 0x4B000000,
// weapon FX 0x4C000000, stats 0x4C100000, aiheader 0x4D000000), held weapons 0x40200000 / 0x40300000
// (header 0x4B100000, weapon FX 0x4C200000 / 0x4C300000, stats 0x4C400000, aiheader 0x4D200000).
// PON_FIXTURE pu: poke=0x40000440:{0x4A000000|0x4A000000|0} poke=0x4A000028:{0|2} poke=0x40000178:0x4E000000
// PON_FIXTURE pu: poke=0x4E0005F8:{0|0|0|2} poke=0x4E0005D8:{0|0x4000} poke=0x40000098:float
// PON_FIXTURE pu: poke=0x401003F4:{0|0|0x40500000} poke=0x40100088:int poke=0x40100094:{0|-1|5} poke=0x40100148:int
// PON_FIXTURE pu: poke=0x40100144:{0x4B000000|0x4B000000|0x4B000000|0} poke=0x4B000034:int poke=0x4B00002C:{7|7|8}
// PON_FIXTURE pu: poke=0x4B000028:{5|5|0x11|0x13|0x14|1|0x1E|3|0x1C|0x1D}
// PON_FIXTURE pu: poke=0x4010043C:{0x4C000000|0x4C000000|0x4C000000|0} poke=0x4C00009C:{3|0|30|-5}
// PON_FIXTURE pu: poke=0x4C00009E:{40|0|7|100} poke=0x4C000126:{1|0|-5|-20} poke=0x4C000128:{0x4C100000|0x4C100000|0}
// PON_FIXTURE pu: poke=0x4C100030:{10|20} poke=0x4C10002C:{50|5|100} poke=0x401003C0:{0x42200000|0|0xC1200000}
// PON_FIXTURE pu: poke=0x4010016C:0x4D000000 poke=0x002EEC54:0x40600000 poke=0x40600144:{0x40000000|0}
// PON_FIXTURE pu: poke=0x400003EC:{0|0x40200000|0x40200000} poke=0x40200080:{0|0x40300000} poke=0x40300080:0
// PON_FIXTURE pu: poke=0x40200144:0x4B100000 poke=0x40300144:0x4B100000 poke=0x4B10002C:{7|7|8}
// PON_FIXTURE pu: poke=0x4020043C:0x4C200000 poke=0x4030043C:0x4C300000 poke=0x4C20009C:{1|9} poke=0x4C20009E:{2|45}
// PON_FIXTURE pu: poke=0x4C30009C:{4|10} poke=0x4C30009E:{8|0} poke=0x4C200128:0x4C400000 poke=0x4C300128:0x4C400000
// PON_FIXTURE pu: poke=0x4C400030:{10|12} poke=0x4C40002C:{50|48}
// PON_FIXTURE pu: poke=0x402003C0:{0x42C80000|0x41200000} poke=0x402003C4:{0x42C80000|0x41A00000}
// PON_FIXTURE pu: poke=0x4020016C:0x4D200000 poke=0x4030016C:0x4D200000 poke=0x002CF220:0x4A100000
// PON_FIXTURE pu: poke=0x40000420:{0|0x40200000|0x40100000|0x40300000} poke=0x4000041C:{0|0x40300000}
// PON_FIXTURE pu: poke=0x4000042C:{0|0x40200000|0x40300000}
// PON_FIXTURE pu: stub=0x0003B13B:{0|1} stub=0x000AF083:{1|0|1} stub=0x0003B089:{0|0x40700000|0x40700000}
// PON_FIXTURE pu: stub=0x0003B167:{0|0|1} stub=0x0003B1C0:{0|-1|1} stub=0x0003B0E9:{0|1} out=0x0003B0E9:1:{0|2}
// PON_FIXTURE pu: out=0x000F7EE8:0:{0|0x40800000} out=0x000F7EE8:1:{0|0x40900000} poke=0x40700144:0x4B200000
// PON_FIXTURE pu: poke=0x4B200028:{5|0x13|0x1E} poke=0x40800088:int poke=0x40900088:int
// PON_FIXTURE pu: stub=0x000B5252:{0|1} stub=0x0006C038:{0|4|0x20} stub=0x000B4E1C:{0|1}
// Actor_Equip reads only the low byte of `instant` (byte ptr [ebp+0x14]); the original pushes the
// dword whose top byte is its `take` flag. (callee_types.d/WeaponStats.tsv's row for 0x000B59FB,
// which wins over this file's, types that argument int.)
// PON_TEST: args=0x40000000,0x40100000,{0|1|0},{0|0|1},{-1|2} ret=ptr use=pu seeds=1024 argmask=0x000B59FB:3:0xFF
PON_FUNC(0x000B5B63) SX2Actor* Actor_PickUp(SX2Actor* owner, SX2Actor* item, u8 equip, u8 useSpare, s32 kind) {
    SX2ActorInventory* inv = owner->m_inventory;
    s32 firstWeapon = inv != NULL && inv->m_count == 0;
    if (owner->m_ai->m_flags5F8 & 2)
        return NULL;
    if (item->m_owner != NULL) {
        Actor_SetOwner(item, NULL, NULL);
        item->m_flags &= 0xBFFFFFFB;
    }
    u8 traded = 0;
    if (item->m_header != NULL && item->m_header->m_category == 0x1E && !owner->IsPlayer())
        return NULL;
    SX2ActorWeaponFX* fx = item->m_weaponFX;
    if (item->m_94 == -1 && fx != NULL && (fx->m_ammo != 0 || fx->m_9E != 0)) {
        item->m_94 = 0;
        item->m_98 = 0.0f;
    }
    item->m_flags |= 0x20000000;
    s32 category = item->m_header->m_category;
    if (category == 3) {
        if (!owner->IsPlayer() || item->m_94 == -1)
            return NULL;
        Actor_PlayHitSound(item);
        item->m_94 = -1;
        item->m_98 = -1.0f;
        g_actorPlayer_002CF220->SetFlagACFor(item->m_148);
        return NULL;
    }
    if (category == 0x1C || category == 0x1D) {
        if (item->m_94 == -1)
            return NULL;
        if (category == 0x1C) {
            owner->AddHealth((f32)(s32)item->m_header->m_34);
        } else {
            Actor_ResetFocusEmptyTime();
            owner->AddFocus((f32)(s32)item->m_header->m_34);
        }
        item->m_94 = -1;
        item->m_98 = -1.0f;
        if (owner->IsPlayer())
            Actor_PlayHitSound(item);
        return NULL;
    }

    owner->m_lastPickupTime = owner->m_98;
    // The weapons of the same type already held (a second one takes over the
    // reserve of the first).
    SX2Actor* first = NULL;
    SX2Actor* second = NULL;
    for (SX2Actor* c = owner->m_childHead; c != NULL; c = c->m_next) {
        if (c->m_header->m_type == item->m_header->m_type) {
            if (first != NULL) {
                second = c;
                first->m_weaponFX->m_9E += c->m_weaponFX->m_9E;
                c->m_weaponFX->m_9E = 0;
                break;
            }
            first = c;
        }
    }
    s32 shares = 1;
    if (owner == g_actorGamePointers_002EEC54->m_player) {
        rand();
        shares = 2;
        if (item->m_weaponFX != NULL && !(item->m_flags & 0x4000000) && item->m_header != NULL &&
            item->m_header->m_category != 0x1E) {
            item->m_flags |= 0x4000000;
            // (Both tests always clear the clip: the original's.)
            if (item->m_header->m_category != 0x13)
                item->m_weaponFX->m_ammo = 0;
            if (item->m_header->m_category != 0x14)
                item->m_weaponFX->m_ammo = 0;
        }
    }

    if (second != NULL || (first != NULL && !Inventory_IsPairable_Actor_0003B13B(item))) {
        // Merge: the ammo goes into the held weapon(s), reserve first.
        SX2ActorWeaponFX* f = item->m_weaponFX;
        if (f != NULL && f->m_weaponStats != NULL) {
            first->m_weaponFX->m_9E += (s16)((f->m_9E + f->m_ammo) / shares);
            SX2ActorWeaponFX* ff = first->m_weaponFX;
            s32 over = ff->m_9E - ff->m_weaponStats->m_2C;
            if (over > 0) {
                ff->m_9E = (s16)ff->m_weaponStats->m_2C;
                first->m_weaponFX->m_ammo += (s16)over;
                ff = first->m_weaponFX;
                over = ff->m_ammo - ff->m_weaponStats->m_30;
                if (over > 0) {
                    ff->m_ammo = (s16)ff->m_weaponStats->m_30;
                    if (second != NULL) {
                        second->m_weaponFX->m_ammo += (s16)over;
                        SX2ActorWeaponFX* sf = second->m_weaponFX;
                        if (sf->m_ammo > sf->m_weaponStats->m_30)
                            sf->m_ammo = (s16)sf->m_weaponStats->m_30;
                    }
                }
            }
        }
        item->m_weaponFX->m_9E = 0;
        item->m_weaponFX->m_ammo = 0;
        if (first != NULL && item->m_health > 0.0f) {
            f32 health = first->m_health + item->m_health;
            first->m_health = health;
            if (health > first->m_healthCap)
                first->m_health = first->m_healthCap;
        }
        if (owner->IsPlayer())
            Actor_PlayHitSound(item);
        item->m_94 = -1;
        if (!equip)
            return NULL;
        Actor_Holster(owner, 0);
        Actor_SetSecondItem(owner, first, 1);
        if (second != NULL)
            Actor_SetSecondItem(owner, second, 0);
        Actor_Equip(owner, first, 1, 1, kind);
        if (second != NULL)
            Actor_Equip(owner, second, 0, 1, kind);
        first->m_aiHeader->m_50 = 0.1f;
        first->m_aiHeader->m_48 = 0.0f;
        first->m_aiHeader->m_4C = 0.0f;
        first->m_world = item->m_world;
        first->m_aiHeader->m_44 = (u32)-1;
        return NULL;
    }

    // Keep it: the reserve goes into the clip, what exceeds the clip into the
    // held weapon's reserve (or back into its own, a throwable's clip taking
    // what exceeds that).
    SX2ActorWeaponFX* f = item->m_weaponFX;
    if (f != NULL && f->m_weaponStats != NULL) {
        s32 reserve = f->m_9E;
        s32 clip = f->m_ammo;
        f->m_9E = 0;
        item->m_weaponFX->m_ammo = (s16)(clip + reserve);
        f = item->m_weaponFX;
        s32 over = f->m_ammo - f->m_weaponStats->m_30;
        if (over > 0) {
            f->m_ammo = (s16)f->m_weaponStats->m_30;
            if (first != NULL) {
                first->m_weaponFX->m_9E += (s16)over;
                SX2ActorWeaponFX* ff = first->m_weaponFX;
                over = ff->m_9E - ff->m_weaponStats->m_2C;
                if (over > 0) {
                    ff->m_9E = (s16)ff->m_weaponStats->m_2C;
                    first->m_weaponFX->m_ammo += (s16)over;
                    ff = first->m_weaponFX;
                    if (ff->m_ammo > ff->m_weaponStats->m_30)
                        ff->m_ammo = (s16)ff->m_weaponStats->m_30;
                }
            } else {
                item->m_weaponFX->m_9E = (s16)over;
                f = item->m_weaponFX;
                if (f->m_9E > f->m_weaponStats->m_2C) {
                    if (item->m_header->m_category == 0x13)
                        f->m_ammo = f->m_9E;
                    if (item->m_header->m_category == 0x14)
                        item->m_weaponFX->m_ammo = item->m_weaponFX->m_9E;
                    item->m_weaponFX->m_9E = (s16)item->m_weaponFX->m_weaponStats->m_2C;
                }
            }
        }
    }

    if (item->m_header->m_category == 0x1E) {
        g_actorPlayer_002CF220->AddToInventory(item);
    } else {
        s32 slot;
        for (slot = 0; slot < 3; slot++) {
            SX2Actor* held = inv->GetItem(owner, slot, 1);
            BOOL pairs = inv->CanPairWith(slot, item);
            if (held == NULL || pairs)
                break;
        }
        if (slot < 3) {
            if (owner->IsPlayer())
                Actor_PlayHitSound(item);
            if (inv->SetAtNextEmptySlot(owner, item, 0) != -1 && item->m_header->m_category != 1)
                Actor_DropLock(item);
        } else if (useSpare) {
            if (inv->SetAtNextEmptySlot(owner, item, 1) == -1)
                return item;
        } else {
            // Full: the player trades in the weapon the selector hands back.
            SX2Actor* outRight = NULL;
            SX2Actor* outLeft = NULL;
            if (owner != g_actorGamePointers_002EEC54->m_player)
                return item;
            g_actorPlayer_002CF220->m_120 = 5;
            Overlays_OnWeaponChanged_000F7EE8(&outRight, &outLeft, inv, owner, item);
            if (outRight == NULL)
                return item;
            inv->RemoveItem(owner, outRight, 0, 0, 0);
            if (inv->SetAtNextEmptySlot(owner, item, 0) != -1 && item->m_header->m_category != 1)
                Actor_DropLock(item);
            s32 foundSlot;
            s32 foundHand;
            if (inv->Find(item, &foundSlot, &foundHand)) {
                Actor_Holster(owner, 0);
                SX2Actor* right = inv->GetItem(owner, foundSlot, 1);
                Actor_SetSecondItem(owner, right, 1);
                Actor_SetSecondItem(owner, inv->GetItem(owner, foundSlot, 0), 0);
                if (!(owner->m_ai->m_flags5D8 & 0xFE4000) && right->m_header->m_category != 0x13 &&
                    right->m_header->m_category != 0x1E)
                    inv->m_30 = 1;
            }
            outRight->m_flags |= 0x40000000;
            if (outLeft != NULL)
                outLeft->m_flags |= 0x40000000;
            traded = 1;
        }
    }

    // Take it into a hand when it is better than nothing (or than the held
    // one of its type), or when asked to.
    s32 threshold = owner == g_actorGamePointers_002EEC54->m_player ? 0 : -10;
    u8 asRight = 1;
    SX2Actor* right = owner->m_heldRight;
    if (right != NULL && right != item && right->m_header->m_type == item->m_header->m_type)
        asRight = 0;
    u8 take = 0;
    if (item->m_header->m_category == 1) {
        asRight = 0;
        take = 1;
        equip = 1;
    }
    if (equip && (inv->GetItem(owner, 3, 1) == NULL || useSpare))
        take = 1;
    u8 better = item->m_weaponFX->m_126 > threshold && (first == NULL || first == owner->m_heldRight);
    if (better && owner->m_42C != NULL && !asRight)
        take = 1;
    if (((better && owner->m_42C == NULL) || take) && !traded) {
        u8 instant = equip ? 1 : 0;
        if (owner->m_ai->m_flags5D8 & 0xFE4000)
            instant = 1;
        if (Actor_IsPlayerAnd(owner, firstWeapon))
            instant = 1;
        if (first != NULL && first != owner->m_42C)
            Actor_SetSecondItem(owner, first, 1);
        Actor_SetSecondItem(owner, item, asRight);
        if (first != NULL && first == owner->m_heldRight)
            equip = 1;
        if ((equip || !(owner->m_ai->ActiveAnimFlags() & 0x1C)) && (instant || !asRight)) {
            if (asRight && owner->m_heldRight != NULL)
                Actor_Holster(owner, 0);
            else if (owner->m_heldLeft != NULL)
                Actor_Holster(owner, 1);
            Actor_Equip(owner, item, asRight, instant, kind);
            item->m_aiHeader->m_50 = 0.1f;
            item->m_aiHeader->m_48 = 0.0f;
            item->m_aiHeader->m_4C = 0.0f;
            item->m_aiHeader->m_44 = (u32)-1;
        }
    }
    if (first != NULL && first != owner->m_heldRight && first == owner->m_42C && Actor_CanTakeSecond(owner, item))
        owner->m_428 = item;
    return item;
}
PON_REF(0x000B5B63, &Actor_PickUp);

// Gives `item` to `owner` (with `equip`: the owner's AI gets event 0x23, puts
// its weapons away, takes the item and wields it when the left hand is free).
// Returns whether the owner holds it now.
// PON_TEST: args=0x40000000,0x40100000,{0|1} ret=u8 stub=0x00049AD3:{0|1|1|2} poke=0x40000178:0x4C000000 seeds=512
// PON_TEST: poke=0x4C0005F0:0x7C500000 stub=0x7C500000:f{0} poke=0x401003F4:{0x40000000|0} poke=0x4000041C:{0|5}
PON_FUNC(0x000B64FA) u8 Actor_GiveItem(SX2Actor* owner, SX2Actor* item, u8 equip) {
    if (!Actor_CanEquip_00049AD3(owner, item, equip))
        return 0;
    if (!equip) {
        Actor_PickUp(owner, item, 0, 0, -1);
        return item->m_owner == owner;
    }
    owner->m_ai->m_event(0x23, owner->m_ai, 0);
    Actor_Holster(owner, 0);
    Actor_PickUp(owner, item, 0, 0, -1);
    if (item->m_owner != owner)
        return 0;
    if (owner->m_heldLeft == NULL && Actor_CanEquip_00049AD3(owner, item, equip) == 1) {
        Actor_SetSecondItem(owner, item, 1);
        Actor_Equip(owner, item, 1, 1, -1);
    }
    return item->m_owner == owner;
}

x87 Vec3_DistanceSq_Actor_001132E8(const Vec3* a, const Vec3* b);
PON_REF(0x001132E8, &Vec3_DistanceSq_Actor_001132E8);
PON_REF(0x000B50C9, &Actor_WantsItem);

// The nearest item the actor wants within `range` of its position (moved by
// `offset` along the world matrix columns): weapons with ammo (any kind with
// `anyWeapon`, else categories 0xD / 0x17 or dual-wieldable ones) and, for the
// player, health / focus / category 3 pick-ups; items above are measured from
// at most 125 below them. *outDist gets the best squared distance; NULL when
// the level blocks the line from the actor's centre.
static __forceinline void Actor_PickupCandidate(SX2Actor* a, SX2Actor* o, const Vec3* p, x87 range2, f32* best,
                                                SX2Actor** found) {
    Vec3 q = o->m_pos;
    if (q.y > p->y) {
        if (q.y > p->y + 125.0f)
            q.y = q.y - 125.0f;
        else
            q.y = p->y;
    }
    x87 dist = Vec3_DistanceSq_Actor_001132E8(p, &q);
    f32 d = (f32)dist;
    if (range2 > dist && *best > d && Actor_WantsItem(a, o)) {
        *best = d;
        *found = o;
    }
}

// "pickup": the actor 0x40000000 (aiheader 0x4D000000), items 0x40200000 / 0x40300000 (headers 0x4B000000 / 0x4B100000).
// PON_FIXTURE pickup: stub=0x000AF083:{1|0|1} poke=0x4000016C:0x4D000000 poke=0x4D000314:{0xA|0} poke=0x002EEC54:0x40100000
// PON_FIXTURE pickup: poke=0x4010014C:{0x40200000|0} poke=0x40200080:{0x40300000|0} poke=0x40300080:0 poke=0x40100144:{0x40000000|0}
// PON_FIXTURE pickup: poke=0x400000CC:float poke=0x400000D0:{0|0|0x3F800000} poke=0x400000D4:float poke=0x40000048:float poke=0x40000058:{0|0x3F800000}
// PON_FIXTURE pickup: poke=0x40000068:float poke=0x40500000:float poke=0x40500004:float poke=0x40500008:float
// PON_FIXTURE pickup: poke=0x40200498:{0|0|1} poke=0x40300498:0 poke=0x40200144:0x4B000000 poke=0x40300144:0x4B100000
// PON_FIXTURE pickup: poke=0x4B000028:{0x11|0xD|0x17|0x1C|0x1D|3|0xF|0x1E} poke=0x4B100028:{0x19|0x1C|3|0x13|5}
// PON_FIXTURE pickup: poke=0x40200094:{0|-1} poke=0x40300094:{0|-1} poke=0x400001A0:0x4E000000 poke=0x402001A0:{0x4E000000|0x4E100000}
// PON_FIXTURE pickup: poke=0x403001A0:0x4E000000 poke=0x40200088:{0|0x80000000} poke=0x40300088:0
// PON_FIXTURE pickup: poke=0x4020043C:0x4C200000 poke=0x4030043C:0x4C300000 poke=0x4C200128:0x4C400000 poke=0x4C300128:0x4C400000
// PON_FIXTURE pickup: poke=0x4C4000D4:{0|1} poke=0x4C20009C:{0|5} poke=0x4C20009E:{0|1} poke=0x4C30009C:{0|5}
// PON_FIXTURE pickup: poke=0x402000CC:float poke=0x402000D0:{0|0x43480000|0x43C80000|0x42C80000} poke=0x402000D4:float
// PON_FIXTURE pickup: poke=0x403000CC:float poke=0x403000D0:{0|0x43480000|0x42C80000} poke=0x403000D4:float
// PON_FIXTURE pickup: execute=0x001132E8 stub=0x000B50C9:{0|1|1} poke=0x40000120:float poke=0x40000124:float poke=0x40000128:float
// PON_FIXTURE pickup: poke=0x4000012C:float poke=0x40200120:float poke=0x40200124:float poke=0x40200128:float poke=0x4020012C:float
// PON_FIXTURE pickup: poke=0x40300120:float poke=0x40300124:float poke=0x40300128:float poke=0x4030012C:float
// PON_FIXTURE pickup: execute=0x00023E46 stub=0x00047263:{0x4A000000} poke=0x4A0000BC:{0|1|0}
// PON_TEST: args=0x40000000,{0|1},{0|0x40500000},{0x447A0000|0x41200000},{0|0x4F800000},{0|0|1} ret=ptr use=pickup seeds=1024
// PON_TEST: deref=0x00047263:0:12 deref=0x00047263:1:12
PON_FUNC(0x000B526E) SX2Actor* Actor_FindPickup(SX2Actor* a, u8 anyWeapon, const Vec3* offset, f32 range, f32* outDist,
                                               u8 skipAll) {
    if (!a->IsPlayer() && ((u8*)a->m_aiHeader)[0x314] != 0xA)
        return NULL;
    SX2ActorGamePointers* gp = g_actorGamePointers_002EEC54;
    SX2Actor* o = gp->m_actors;
    f32 best = 100000000.0f;
    SX2Actor* found = NULL;
    Vec3 p = a->m_pos;
    if (offset != NULL) {
        p.x = a->m_world.m[2] * offset->x + p.x;
        p.y = a->m_world.m[6] * offset->y + p.y;
        p.z = a->m_world.m[10] * offset->z + p.z;
    }
    x87 range2 = (x87)(range * range);
    for (; o != NULL; o = o->m_next) {
        if (o->m_active)
            continue;
        s32 category = o->m_header->m_category;
        if ((category == 0x1E || category == 0x1C || category == 0x1D || category == 3) && o->m_94 == -1)
            continue;
        if (category == 0xF || o->m_zone != a->m_zone)
            continue;
        if (a->IsPlayer() && o->m_header->m_category == 0x4A)
            continue;
        if ((o->m_flags & 0x80000000) && a != gp->m_player)
            continue;
        if (skipAll)
            continue;
        if (!anyWeapon && category != 0xD && category != 0x17 && o->m_weaponFX->m_weaponStats->m_D4 == 0)
            continue;
        if (category == 0x11 || category == 0xD) {
            if (o->m_weaponFX->m_ammo == 0 && o->m_weaponFX->m_9E == 0)
                continue;
            Actor_PickupCandidate(a, o, &p, range2, &best, &found);
        } else if (category == 0x19 || category == 0x17 || category == 0x18 || category == 0x13 || category == 0x14) {
            if (o->m_weaponFX->m_ammo == 0)
                continue;
            Actor_PickupCandidate(a, o, &p, range2, &best, &found);
        }
        if (category == 0x1C || category == 0x1D) {
            if (!a->IsPlayer())
                continue;
            Actor_PickupCandidate(a, o, &p, range2, &best, &found);
        }
        if (category == 3) {
            if (!a->IsPlayer())
                continue;
            Actor_PickupCandidate(a, o, &p, range2, &best, &found);
        }
    }
    if (outDist != NULL)
        *outDist = best;
    if (found == NULL)
        return NULL;
    Vec3 from = a->m_centre;
    from.y = a->m_12C * 0.5f + a->m_centre.y;
    Vec3 to = found->m_centre;
    to.y = found->m_12C * 0.5f + found->m_centre.y;
    Vec3 dir;
    dir.x = from.x - to.x;
    dir.y = from.y - to.y;
    dir.z = from.z - to.z;
    dir.Normalize_00023E46();
    f32 k = a->m_12C * 0.5f;
    to.x = dir.x * k + to.x;
    to.y = dir.y * k + to.y;
    to.z = dir.z * k + to.z;
    if (SX3Collide_Sweep_Actor_00047263(&from, &to, 0.0f, 0, 0, 0, NULL, 0xF001, 0x20001000, 0, 0, 0, 0)->m_flags & 1)
        return NULL;
    return found;
}
