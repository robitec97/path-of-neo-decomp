// SX2Actor.cpp - Z:\M3\Code\Matrix\Shared\ActorSystem\SX2Actor.cpp (__FILE__ of
// the allocations in 0x000ADCE8, 0x000ADF9E, 0x000B1110, 0x000B1E81), functions
// from 0x000AB993. See SX2Actor.h and docs/findings/SX2Actor.md.
//
// Bounds: SX3WeatherSystem.cpp ends with 0x000AB960; this file's .rdata starts
// with its FLT_EPSILON / FLT_MAX / pi triple (0x00289044) and its .bss after the
// weather systems (0x003069B8).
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
struct SX2ActorMaterial;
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
class SX2ActorCollisionWorld {
public:
    void RemoveActor(SX2Actor* actor);     // 0x00105000 (SX2Physics.cpp)
};
PON_REF(0x00105000, &SX2ActorCollisionWorld::RemoveActor);
struct SX2ActorGamePointers {
    u32 m_flags;               // 0x000: bit 4 selects the 0x800 lights over the 0x400 ones
    u8 m_004[0x10C - 0x4];
    s32 m_actorCount;          // 0x10C
    s32 m_headerCount;         // 0x110
    u8 m_114[0x13C - 0x114];
    SX2ActorLevelGeometry* m_geometry;     // 0x13C
    u8 m_140[0x144 - 0x140];
    SX2Actor* m_player;        // 0x144
    u8 m_148[0x14C - 0x148];
    SX2Actor* m_actors;        // 0x14C
    SX2Actor* m_actors2;       // 0x150: second list, linked through +0x80 only
    SX2ActorHeader* m_headers; // 0x154: "ActorHeaders", m_headerCount records
    u8 m_158[0x1A0 - 0x158];
    s32 m_routineCount;        // 0x1A0
    void (**m_routines)(SX2ActorGamePointers* gp, SX2Actor* actor, SX2ActorTrigger* trigger);   // 0x1A4
    s32 m_dynamicLightCount;   // 0x1A8
    struct SX2Light* m_dynamicLights;  // 0x1AC: linked through +0x1C8
    u8 m_1B0[0x1BC - 0x1B0];
    SX2ActorCollisionWorld* m_collisionWorld;  // 0x1BC
    u8 m_1C0[0x444 - 0x1C0];
    SX2ActorTieUp m_tieUp;     // 0x444
};
PON_OFFSET(SX2ActorGamePointers, m_tieUp, 0x444);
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
void Actor_EquipBest(SX2Actor* actor, s32 a2);      // 0x000B58D2 (this file)
PON_REF(0x000B58D2, &Actor_EquipBest);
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
    u8 m_000[0x12C];
    s32 m_12C;                 // 0x12C: children are sorted with their owner
    u8 m_130[0x298 - 0x130];
    s32 m_298;                 // 0x298: 1 enables the hold below
    s32 m_29C;                 // 0x29C: seconds of the hold
};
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
    u8 m_184[0x1AA - 0x184];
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
        actor->m_owner->m_3E4 = 0;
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
    actor->m_4BC = 0;
    actor->m_4C0 = 0;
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
    Actor_EquipBest(actor, 0);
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
        actor->m_weaponFX->m_18 = -1;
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
        actor->m_weaponFX->m_18 = -1;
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
        Vec3* v = &actor->m_ai->m_754[i];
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

// The world matrix becomes the first matrix of the current set.
// PON_TEST: args=ptr ret=void poke=0x4000027C:0x4C000000
PON_FUNC(0x000ACC8C) void Actor_StoreWorldMatrix(SX2Actor* actor) {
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
// One slot of a light set-up (0x40 bytes); slot 0 is the ambient colour.
struct SX2LightSlot {
    u32 m_type;                // 0x00: 3 ambient; 1 light, | 0x10 directional, 8 spot, 4 point
    u8 m_04[0x10 - 0x4];
    Vec3 m_pos;                // 0x10
    Vec3 m_dir;                // 0x1C
    f32 m_colour[4];           // 0x28
    SX2Light* m_light;         // 0x38
    u8 m_3C[4];
};
PON_SIZE(SX2LightSlot, 0x40);
struct SX2LightPick {
    SX2Light* m_light;
    u32 m_04;
    f32 m_dist;
};
// The viewport's visible sectors (SXCamera.h's viewport).
struct SX2ActorViewport {
    u8 m_000[0x2E4];
    u32 m_sectorCount;         // 0x2E4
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
        gp->m_headers[i].m_24 = 0;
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
    m_4C = other.m_4C;
    m_zone = other.m_zone;
    m_52 = other.m_52;
    m_54 = other.m_54;
    m_58 = other.m_58;
    m_5C = other.m_5C;
    m_60 = other.m_60;
    m_64 = other.m_64;
    for (s32 i = 0; i < 0x14; i++)
        m_name[i] = other.m_name[i];
    m_handle = other.m_handle;
    m_80 = other.m_80;
    m_84 = other.m_84;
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
