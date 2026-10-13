// AITutorialScript.cpp - the code at the start of .text before and between the
// CChain instances (0x00011019-0x000116EB, 0x00011724-0x00011753): five inline
// or compiler-generated helpers emitted out of line, then the script of the AI
// tutorial level (hypothesis), the first level script of the link.
//
// Evidence: 0x000110F0 is the "save game variables" callback the level table
// (0x00028CB8) registers for level 0xE "levels\AITutorial1.3d2" ("AITutorial
// Part 1", "AI_Tutorial01"); it hands the save game the addresses of this
// file's flags (0x002EA568) and of 0x002EA564. 0x00011729 (installed as an
// actor callback by 0x000245C3) and the functions it calls share those
// globals. The level scripts that follow (0x00016F5D..) and ScriptObjects.cpp
// (0x0001B49B, "Z:\M3\Code\Matrix\Scripts\ScriptObjects.cpp") suggest
// Matrix\Scripts\ for the directory; the file name is a hypothesis, so the file
// stays in src/unknown/. The script's .rdata (float constants 0x0027EAC4..)
// directly precedes the CChain vftables (see NoisePilot3/unknown/ChainInstances.h).
//
// What the script does (observed): for the player it keeps a space warp at the
// player's position whose strength grows with the player's horizontal distance
// from it (0..10 units), and in zones 2 and 4 it flags triggers 13 (zone 2) and
// 4, 8, 9 (zone 4) when they fire (+0x30 bit 0x40 -> +0x31 bit 2); the first
// time trigger 4 of zone 4 fires it starts four particle effects and clears
// trigger 9's flag. For the AI tutor it unlocks the agent once the player
// reached zone 4's triggers 8/9 and then walks it through nine trigger
// positions, one each time the agent is idle (+0x33E).
#include <pon/pon.h>

#include "unknown/SXAlloc.h"
#include "unknown/Vec3.h"

extern "C" double sqrt(double x);   // CRT 0x001F91A8 (config/symbols.d/VectorMath.tsv); result in ST0

// ---- views of the game structures (names descriptive; layouts as in
// gameRimExeAI.h's RimTrigger / RimZone / RimLevel and SX2Game.h's actor) ---------------
struct TutTrigger {              // a zone's trigger, 0x88 bytes
    u8 m_00[0x30];
    u8 m_flags30;                // 0x30: 0x40 = fired (hypothesis)
    u8 m_flags31;                // 0x31: 2 = flagged by the script
    u8 m_32[0x38 - 0x32];
    Vec3 pos;                    // 0x38
    u8 m_44[0x88 - 0x44];
};
PON_SIZE(TutTrigger, 0x88);
PON_OFFSET(TutTrigger, pos, 0x38);

struct TutZone {                 // a zone of the level, 0xF0 bytes
    u8 m_00[0x6C];
    TutTrigger* triggers;        // 0x6C
    u8 m_70[0xF0 - 0x70];
};
PON_SIZE(TutZone, 0xF0);

struct TutLevel {
    u8 m_00[0x9C];
    TutZone* zones;              // 0x9C
};

// The scripts' first argument: the game pointers (its +0x13C is the level, as
// GamePointers::m_13C).
struct TutGame {
    u8 m_000[0x13C];
    TutLevel* level;             // 0x13C
};
PON_OFFSET(TutGame, level, 0x13C);

// The AI agent of a character (gameRimExeAI.h's RimAIAgent).
struct TutAgent {
    u8 m_000[0x33E];
    u8 idle;                     // 0x33E: non-zero when the agent has nothing queued (hypothesis)

    void SetLock_0009BE11(u32 lock, u32 breaks, void* originator);
    void RemoveLock_0009BE69(u32 lock, void* originator, u8 a3, u8 a4);
    void EnqueueAt_00099AEB(Vec3 pos, s32 type, s32 a);
};
PON_OFFSET(TutAgent, idle, 0x33E);

struct TutBrain {
    u8 m_00[0x5C];
    TutAgent* agent;             // 0x5C
};

struct TutActor;
// What the scripts keep between calls (third argument).
struct TutState {
    TutTrigger* trigger;         // 0x00: the trigger tested last
    u8 m_04[0x0C - 0x04];
    TutZone* zone;               // 0x0C: the zone it belongs to
};

struct TutActor {                // SX2Game.h's SX2GameActor
    u8 m_000[0xA0];
    u32 m_flagsA0;               // 0x0A0: the script sets 3 and 0x10; byte 0xA3 bit 3 (0x08000000) tested
    u8 m_0A4[0xCC - 0xA4];
    Vec3 pos;                    // 0x0CC
    Vec3 m_0D8;                  // 0x0D8: the space warp's reference point (hypothesis)
    u8 m_0E4[0x14C - 0xE4];
    s32 m_14C;                   // 0x14C: the tutor script runs while it is 1
    u8 m_150[0x16C - 0x150];
    TutBrain* brain;             // 0x16C
    u8 m_170[0x1A0 - 0x170];
    TutZone* zone;               // 0x1A0
    u8 m_1A4[0x3F4 - 0x1A4];
    TutActor* owner;             // 0x3F4

    u8 IsPlayer_000AF083();                                           // == GamePointers +0x144
    u32 ZoneIndex_0002B769(TutGame* game);                            // (zone - level->zones) / 0xF0
    TutZone* GetZone();                                               // 0x000110A9
    void ClearTriggerFlag(TutGame* game, TutZone** unused, s32 zone, s32 trigger);  // 0x000110C1
};
PON_OFFSET(TutActor, m_flagsA0, 0xA0);
PON_OFFSET(TutActor, pos, 0xCC);
PON_OFFSET(TutActor, m_14C, 0x14C);
PON_OFFSET(TutActor, brain, 0x16C);
PON_OFFSET(TutActor, zone, 0x1A0);
PON_OFFSET(TutActor, owner, 0x3F4);

// A 3-dword vector copy (SG_Shader_Skeleton.cpp calls it on its sgLVec3).
struct Vec3_00011019 {
    u32 v[3];
    void Assign(const Vec3_00011019& other);
};
PON_SIZE(Vec3_00011019, 12);

// ---- other translation units (names descriptive) --------------------------------------
PON_REF(0x000AF083, &TutActor::IsPlayer_000AF083);
PON_REF(0x0002B769, &TutActor::ZoneIndex_0002B769);
PON_REF(0x0009BE11, &TutAgent::SetLock_0009BE11);
PON_REF(0x0009BE69, &TutAgent::RemoveLock_0009BE69);
PON_REF(0x00099AEB, &TutAgent::EnqueueAt_00099AEB);
// Level script helpers (game code, cdecl): the position of a zone's trigger; a
// space warp effect created unless *handle already holds one (platform callback
// 0x002EF3E4), moved, and given its parameters (SoGlo's SpaceWarps.cpp
// 0x001357F5 / 0x0013585B; NULL handles are ignored); and a particle effect
// started at a position unless *handle holds one (when particles are on,
// DebugSettings +0x2DC; flags masked with 0xD8C00008; platform callback 0x002EF3E0).
Vec3 Script_TriggerPos_0002B5AB(TutGame* game, s32 zone, s32 trigger);
PON_REF(0x0002B5AB, &Script_TriggerPos_0002B5AB);
void* Script_CreateSpaceWarp_0002B657(s32 type, const Vec3* pos, s32 a3, s32 a4, void** handle);
PON_REF(0x0002B657, &Script_CreateSpaceWarp_0002B657);
void Script_SetSpaceWarpPos_0002B67F(void* warp, const Vec3* pos);
PON_REF(0x0002B67F, &Script_SetSpaceWarpPos_0002B67F);
void Script_SetSpaceWarpParams_0002B691(void* warp, f32 strength, f32 a2, f32 a3);
PON_REF(0x0002B691, &Script_SetSpaceWarpParams_0002B691);
s32 Script_StartParticle_0002B6B9(s32 effect, const Vec3* pos, s32 a3, s32 a4, u32 flags, s32 a6, s32* handle);
PON_REF(0x0002B6B9, &Script_StartParticle_0002B6B9);

// The current viewport (SXCamera.h's SXViewport; +0x2B0 is not named there).
struct TutViewport {
    u8 m_000[0x2B0];
    f32 m_2B0;                   // 0x2B0
};
extern TutViewport* g_tutViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_tutViewport_002EEC5C);

// ---- this file's globals ---------------------------------------------------------------
PON_DATA(0x002EA560) s32 s_tutorStep;          // the tutor's next walk target (0..9)
PON_DATA(0x002EA564) s32 s_tutorialVar;        // saved with the game; not used by this code
// 1: trigger 4 of zone 4 handled; 2: (with 1) the effects were started, the tutor
// sets 4; 8: zone 4's trigger 8 or 9 fired; 0x10: the tutor was unlocked; 0x20:
// the space warp was requested.
PON_DATA(0x002EA568) u32 s_tutorialFlags;
PON_DATA(0x002EA574) u8 s_effectsStarted;
PON_DATA(0x002EA578) void* s_spaceWarp;

// The save game's view of a script's variables (allocated "SaveGameVariables").
struct TutSaveVars {
    s32 count;                   // 0x00
    void** vars;                 // 0x04: the addresses that follow
    void* addr[2];               // 0x08
};
struct TutLevelSave {
    u8 m_00[0x30];
    TutSaveVars* vars;           // 0x30
};

// ---- test fixtures ---------------------------------------------------------------------
// "level": the game 0x40000100 whose level (0x40800000) has zones at 0x40900000;
// zones 0-4 have their triggers at 0x40A00000 + zone * 0x1000.
// PON_FIXTURE level: poke=0x4000023C:0x40800000 poke=0x4080009C:0x40900000 poke=0x4090006C:0x40A00000
// PON_FIXTURE level: poke=0x4090015C:0x40A01000 poke=0x4090024C:0x40A02000 poke=0x4090033C:0x40A03000
// PON_FIXTURE level: poke=0x4090042C:0x40A04000

// ---- helpers emitted out of line ------------------------------------------------------
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x00011019) void Vec3_00011019::Assign(const Vec3_00011019& other) {
    v[0] = other.v[0];
    v[1] = other.v[1];
    v[2] = other.v[2];
}

// |this - other| through the CRT sqrt (double, left in ST0); WeaponStats.cpp,
// FlightFight.cpp and SX2CharacterController.cpp call it. The squares are summed
// in float: (dx * dx + dy * dy) + dz * dz.
// PON_TEST: conv=thiscall args=ptr ret=double execute=0x001F91A8 seeds=96
// PON_TEST: poke=0x4F000100:{0x3F800000|0x40400000|0xC2C80000|0x447A0123} poke=0x4F000104:{0|0x3DCCCCCD|0x4479C000}
// PON_TEST: poke=0x4F000108:{0xBF800000|0x42F60000|0x3A83126F} poke=0x40000100:{0x3F800000|0x40A00000|0xC47A0000}
// PON_TEST: poke=0x40000104:{0|0x3DCCCCCE|0xC2000000} poke=0x40000108:{0xBF800000|0x3F000000|0x461C4000}
PON_FUNC(0x00011030) x87 __thiscall Vec3_Distance_00011030(const Vec3* self, const Vec3* other) {
    f32 dx = self->x - other->x;
    f32 dy = self->y - other->y;
    f32 dz = self->z - other->z;
    f32 sq = dx * dx + dy * dy + dz * dz;
    return sqrt(sq);
}

// MSVC's `vector constructor iterator` (no destructor to unwind): runs the
// constructor (thiscall) on each of `count` elements.
// PON_TEST: conv=stdcall args=ptr,{4|0xC|0x88},{-1|0|1|3|5},0x000123D9 ret=void
PON_FUNC(0x00011087) void __stdcall VectorConstructorIterator_00011087(void* array, u32 size, s32 count, void* ctor) {
    typedef void(__thiscall * Ctor)(void*);
    u8* p = (u8*)array;
    while (--count >= 0) {
        ((Ctor)ctor)(p);
        p += size;
    }
}

// The zone of an attached actor is its owner's (167 callers).
// PON_TEST: conv=thiscall ret=ptr poke=0x4F0004F4:{0|0x40000100}
PON_FUNC(0x000110A9) TutZone* TutActor::GetZone() {
    return (owner ? owner : this)->zone;
}

// Clears the script flag of a trigger (thiscall on the actor, which, like the
// second argument, is not used).
// PON_TEST: conv=thiscall args=ptr,ptr,{0|1|4},{0|2|9} ret=void use=level
PON_FUNC(0x000110C1) void TutActor::ClearTriggerFlag(TutGame* game, TutZone**, s32 zone, s32 trigger) {
    game->level->zones[zone].triggers[trigger].m_flags31 &= ~2;
}

// ---- the AI tutorial's script ---------------------------------------------------------------
// Registers the variables the save game keeps (once): the flags and 0x002EA564.
// PON_TEST: args=ptr ret=void poke=0x40000130:{0|0|0x40500000} poke=0x002EFB00:0x00046B8A
// PON_TEST: stub=0x00046B8A:{0x40600000|0x40600010}
PON_FUNC(0x000110F0) void AITutorial_SaveGameVariables(TutLevelSave* save) {
    if (save->vars == NULL) {
        save->vars = (TutSaveVars*)g_pfnAlloc(0x10, "SaveGameVariables");
        void** addr = save->vars->addr;
        addr[0] = &s_tutorialFlags;
        addr[1] = &s_tutorialVar;
        save->vars->count = 2;
        save->vars->vars = addr;
    }
}

// Starts the tutorial's particle effects (0x111 / 0x112 and 0x15E / 0x160) at
// two fixed positions. Script function arguments are not used.
// PON_TEST: args=ptr,ptr,ptr ret=int deref=0x0002B6B9:1:12
PON_FUNC(0x0001112E) int AITutorial_StartEffects(TutGame*, TutActor*, TutState*) {
    Vec3 pos;
    pos.x = 2592.86f;
    pos.y = -500.0f;
    pos.z = 7650.4f;
    Script_StartParticle_0002B6B9(0x111, &pos, 0, 0, 0, 0, NULL);
    Script_StartParticle_0002B6B9(0x112, &pos, 0, 0, 0, 0, NULL);
    pos.x = 2389.0f;
    pos.y = -457.0f;
    pos.z = 8270.0f;
    Script_StartParticle_0002B6B9(0x15E, &pos, 0, 0, 0, 0, NULL);
    Script_StartParticle_0002B6B9(0x160, &pos, 0, 0, 0, 0, NULL);
    return 0;
}

// Flags trigger `index` of the actor's zone when it fired; remembers it in the
// state. Returns it when it fired (NULL otherwise). (A helper of this
// reconstruction: MSVC repeated the code.)
static inline TutTrigger* AITutorial_TestTrigger(TutActor* actor, TutState* state, u32 index) {
    TutZone* zone = actor->zone;
    state->zone = zone;
    u32 addr = (u32)zone->triggers + index * sizeof(TutTrigger);   // tested for NULL as an address
    state->trigger = (TutTrigger*)addr;
    if (addr != 0 && (((TutTrigger*)addr)->m_flags30 & 0x40))
        return (TutTrigger*)addr;
    return NULL;
}

// The player's part.
// PON_TEST: args=ptr,ptr,ptr ret=int seeds=256 use=level execute=0x0002B769,0x00011030,0x001F91A8
// PON_TEST: deref=0x0002B657:1:12 deref=0x0002B67F:1:12
// PON_TEST: poke=0x002EA578:{0|0|0x40C00000} poke=0x002EA568:{0|0|0x20|1|0x21} stub=0x0002B657:{0x40C00000|0x40C00010}
// PON_TEST: poke=0x401001CC:{0x3F800000|0x447A0000} poke=0x401001D0:{0|0x40400000} poke=0x401001D4:{0x41200000|0xC1200000}
// PON_TEST: poke=0x401001D8:{0x3F800000|0x41F00000|0x40000000} poke=0x401001E0:{0x41200000|0x40A00000|0xC2C80000}
// PON_TEST: poke=0x002EEC5C:0x40D00000 poke=0x40D002B0:{0x42700000|0x3F800000}
// PON_TEST: poke=0x401002A0:{0x40900000|0x409001E0|0x409003C0|0x409000F0} poke=0x401001A0:{0x08000000|0x08000000|0}
// PON_TEST: poke=0x40A02718:{0x40|0x40|0} poke=0x40A04250:{0x40|0x40|0} poke=0x40A044F8:{0x40|0x40|0}
// PON_TEST: poke=0x40A04470:{0x40|0|0x40}
PON_FUNC(0x000111DC) int AITutorial_UpdatePlayer(TutGame* game, TutActor* actor, TutState* state) {
    Vec3 pos = actor->pos;
    if (s_spaceWarp == NULL && !(s_tutorialFlags & 0x20)) {
        s_tutorialFlags |= 0x20;
        s_spaceWarp = Script_CreateSpaceWarp_0002B657(0, &pos, 0, 0, &s_spaceWarp);
    }
    Script_SetSpaceWarpPos_0002B67F(s_spaceWarp, &pos);
    Vec3 ref;
    ref.x = actor->m_0D8.x;
    ref.y = pos.y;
    ref.z = actor->m_0D8.z;
    f32 distance = (f32)Vec3_Distance_00011030(&ref, &pos);
    f32 strength = distance > 10.0f ? 10.0f : distance;
    Script_SetSpaceWarpParams_0002B691(s_spaceWarp, strength * 0.1f / (g_tutViewport_002EEC5C->m_2B0 * 0.5f), -1.0f,
                                       -1.0f);
    switch (actor->ZoneIndex_0002B769(game)) {
    case 2:
        if (actor->m_flagsA0 & 0x08000000) {
            TutTrigger* t = AITutorial_TestTrigger(actor, state, 13);
            if (t)
                t->m_flags31 |= 2;
        }
        break;
    case 4:
        if (actor->m_flagsA0 & 0x08000000) {
            if (!(s_tutorialFlags & 1) && AITutorial_TestTrigger(actor, state, 4)) {
                s_tutorialFlags |= 3;
                state->trigger->m_flags31 |= 2;
                AITutorial_StartEffects(game, actor, state);
                actor->ClearTriggerFlag(game, &state->zone, 4, 9);
                s_effectsStarted = 1;
            }
            if (AITutorial_TestTrigger(actor, state, 9)) {
                s_tutorialFlags |= 8;
                state->trigger->m_flags31 |= 2;
            }
            if (AITutorial_TestTrigger(actor, state, 8)) {
                s_tutorialFlags |= 8;
                state->trigger->m_flags31 |= 2;
            }
        }
        break;
    }
    return 0;
}

// The tutor's part: once the player passed zone 4's gate (flag 8) the agent is
// unlocked, then walks to the next trigger whenever it is idle.
// PON_TEST: args=ptr,ptr,ptr ret=int seeds=256 use=level execute=0x0002B5AB
// PON_TEST: poke=0x4010024C:{1|1|1|1|1|0|2} poke=0x002EA568:{0|2|6|8|0x18|0x1A|0x10}
// PON_TEST: poke=0x002EA560:{0|1|2|3|4|5|6|7|8|9} poke=0x4010026C:0x40B00000 poke=0x40B0005C:0x40C00000
// PON_TEST: poke=0x40C0033C:{0|0x10000|0x10000}
// PON_TEST: poke=0x40A04368:0x41000000 poke=0x40A043F0:0x41100000 poke=0x40A03148:0x42000000
// PON_TEST: poke=0x40A031D0:0x42100000 poke=0x40A03258:0x42200000 poke=0x40A02830:0x43000000
// PON_TEST: poke=0x40A028B8:0x43100000 poke=0x40A02940:0x43200000
PON_FUNC(0x000113EE) int AITutorial_UpdateTutor(TutGame* game, TutActor* actor, TutState*) {
    if (actor->m_14C != 1)
        return 0;
    u32 flags = s_tutorialFlags;
    if ((flags & 2) && !(flags & 4)) {
        flags |= 4;
        s_tutorialFlags = flags;
    }
    if ((flags & 8) && !(flags & 0x10)) {
        actor->brain->agent->RemoveLock_0009BE69(0xFFFFFFFF, NULL, 0, 0);
        actor->m_flagsA0 |= 3;
        flags = s_tutorialFlags | 0x10;
        s_tutorialFlags = flags;
    }
    if (!(flags & 0x10))
        return 0;
    switch (s_tutorStep) {
    case 0:
        actor->brain->agent->SetLock_0009BE11(0xFFF00, 0, NULL);
        actor->brain->agent->EnqueueAt_00099AEB(Script_TriggerPos_0002B5AB(game, 4, 6), 0, 0);
        s_tutorStep = 1;
        break;
    case 1:
        if (actor->brain->agent->idle) {
            actor->brain->agent->EnqueueAt_00099AEB(Script_TriggerPos_0002B5AB(game, 4, 7), 0, 0);
            s_tutorStep = 2;
        }
        break;
    case 2:
        if (actor->brain->agent->idle) {
            actor->brain->agent->EnqueueAt_00099AEB(Script_TriggerPos_0002B5AB(game, 3, 2), 0, 0);
            s_tutorStep = 3;
        }
        break;
    case 3:
        if (actor->brain->agent->idle) {
            actor->brain->agent->EnqueueAt_00099AEB(Script_TriggerPos_0002B5AB(game, 3, 3), 0, 0);
            s_tutorStep = 4;
        }
        break;
    case 4:
        if (actor->brain->agent->idle) {
            actor->brain->agent->EnqueueAt_00099AEB(Script_TriggerPos_0002B5AB(game, 3, 4), 0, 0);
            s_tutorStep = 5;
        }
        break;
    case 5:
        if (actor->brain->agent->idle) {
            actor->brain->agent->EnqueueAt_00099AEB(Script_TriggerPos_0002B5AB(game, 2, 0xF), 0, 0);
            s_tutorStep = 6;
        }
        break;
    case 6:
        if (actor->brain->agent->idle) {
            actor->brain->agent->EnqueueAt_00099AEB(Script_TriggerPos_0002B5AB(game, 2, 0x10), 0, 0);
            s_tutorStep = 7;
        }
        break;
    case 7:
        if (actor->brain->agent->idle) {
            actor->brain->agent->EnqueueAt_00099AEB(Script_TriggerPos_0002B5AB(game, 2, 0x11), 0, 0);
            s_tutorStep = 8;
        }
        break;
    case 8:
        if (actor->brain->agent->idle) {
            actor->m_flagsA0 |= 0x10;
            s_tutorStep = 9;
        }
        break;
    }
    return 0;
}

// The tutorial's actor callback: the player's part or the tutor's.
// PON_TEST: args=ptr,ptr,ptr ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x00011729) int AITutorial_Update(TutGame* game, TutActor* actor, TutState* state) {
    if (actor->IsPlayer_000AF083())
        AITutorial_UpdatePlayer(game, actor, state);
    else
        AITutorial_UpdateTutor(game, actor, state);
    return 0;
}
