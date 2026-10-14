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
struct SX2ActorGamePointers {
    u8 m_000[0x13C];
    SX2ActorLevelGeometry* m_geometry;     // 0x13C
    u8 m_140[0x144 - 0x140];
    SX2Actor* m_player;        // 0x144
    u8 m_148[0x14C - 0x148];
    SX2Actor* m_actors;        // 0x14C
    u8 m_150[0x444 - 0x150];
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
