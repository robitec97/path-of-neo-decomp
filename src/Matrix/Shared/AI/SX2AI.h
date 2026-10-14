// SX2AI.h - the actor AI objects as Matrix\Shared\AI\SX2AI.cpp uses them
// (functions 0x00089B8B-0x00097863). Only the fields used there are named;
// names are descriptive unless a string or RTTI gives them.
//
// These are this file's own views: AIHeader.cpp (the code before this file)
// keeps its views in src/unknown/AIHeader.h (AIHeader, AIBrain, AIActor);
// the names here are distinct so both can be used side by side.
//
// actor+0x16C is the 0x360-byte "aiheader" (SX2AIHeader, created by
// AI_CreateHeader 0x00089B8B) whose +0x5C is the 0x6E4-byte "AI_Brain", an
// SX3AIBrain (RTTI: SX3AIBrain : SX3AICombatantBase : SX3AIEntity; constructor
// 0x00099861, in the file after this one).
#pragma once
#include <pon/pon.h>

#include "unknown/GamePointers.h"
#include "unknown/SXAlloc.h"
#include "unknown/Vec3.h"
#include "unknown/VectorMath.h"

struct SX2AIActor;
struct SX2AIHeader;
class SX3AIBrain;

// ---- the actor (SX2Actor), fields used here ------------------------------------------------

// The actor's AI (SX2ActorAI, actor+0x178).
struct SX2AIActorAI {
    u8 m_000[0x41C];
    SX2AIActor* actor;          // 0x41C: the actor this AI drives
    u8 m_420[0x5D4 - 0x420];
    u32 m_5D4;                  // 0x5D4: 4 engaged, 0x200 dead, 0x80000 aiming (AIHeader.h)
    u8 m_5D8[0x660 - 0x5D8];
    SX2AIActorAI* m_660;        // 0x660: the AI of the target it adopted (AIHeader.h)
};
PON_OFFSET(SX2AIActorAI, m_660, 0x660);
PON_OFFSET(SX2AIActorAI, m_5D4, 0x5D4);

// An actor's "aimdata" (0x78 bytes, actor+0x3E8; AIHeader.h: AIAimData /
// AILock). actor+0x3E0 / +0x3E4 point at the aim data of the weapons locked on.
struct SX2AIAimData {
    u32 flags;                  // 0x00: 1 aims at an actor, 2 at an object
    void* object;               // 0x04: the object aimed at
    SX2AIActor* target;         // 0x08: the actor aimed at
    Vec3 targetPos;             // 0x0C: the aim point
    u8 m_18[0x6C - 0x18];
    SX2AIActor* m_6C;           // 0x6C: the actor locked on
    void* m_70;                 // 0x70: the object locked on
    u8 m_74[4];
};
PON_SIZE(SX2AIAimData, 0x78);

// A weapon's state (weapon actor +0x43C).
struct SX2AIWeaponState {
    u8 m_000[0x12C];
    s32 m_12C;                  // 0x12C
};

struct SX2AIActorType {         // actor+0x144
    u8 flags;                   // 0x00: bit 0: the actor gets a brain
    u8 m_01[0x2C - 1];
    s32 m_2C;                   // 0x2C: class (0xB7 is never too high to lock on)
};

struct SX2AIActor {
    u8 m_000[0x40];
    f32 matrix[4][4];           // 0x040: rows right, up, forward, position
    SX2AIActor* next;           // 0x080: next actor in gamepointers' lists
    u8 m_084[0x88 - 0x84];
    u32 m_88;                   // 0x088: 4 (weapon not usable), 0x10, 0x400 (weapon locked),
                                //        0x4000 (in view this update), 0x40000, 0x2000000
    u8 m_08C[0xA0 - 0x8C];
    u32 m_A0;                   // 0x0A0: control bits; 0x800000 (AIHeader.h: bit 20 crouched)
    u8 m_0A4[0xCC - 0xA4];
    Vec3 pos;                   // 0x0CC
    u8 m_0D8[0x144 - 0xD8];
    SX2AIActorType* typeInfo;   // 0x144
    u8 m_148[0x16C - 0x148];
    SX2AIHeader* header;        // 0x16C
    u8 m_170[0x178 - 0x170];
    SX2AIActorAI* ai;           // 0x178
    u8 m_17C[0x3E0 - 0x17C];
    SX2AIAimData* m_3E0;        // 0x3E0: aim data of the weapon locked on (AIHeader.h: lock)
    SX2AIAimData* m_3E4;        // 0x3E4: same for the second weapon
    SX2AIAimData* aim;          // 0x3E8: "aimdata"
    u8 m_3EC[0x41C - 0x3EC];
    SX2AIActor* weapon2;        // 0x41C: second weapon
    SX2AIActor* weapon;         // 0x420: the weapon in hand
    u8 m_424[0x43C - 0x424];
    SX2AIWeaponState* weaponState;  // 0x43C (of a weapon actor)
    u8 m_440[0x498 - 0x440];
    u8 m_498;                   // 0x498: set when the actor gets a brain
    u8 m_499[0x4C8 - 0x499];
    u32 m_4C8;                  // 0x4C8: 1 seen by the camera, 4 hidden (AIHeader.h)

    bool IsPlayer_000AF083();               // this == gamepointers->playerActor
};
PON_OFFSET(SX2AIActor, pos, 0xCC);
PON_OFFSET(SX2AIActor, typeInfo, 0x144);
PON_OFFSET(SX2AIActor, header, 0x16C);
PON_OFFSET(SX2AIActor, m_498, 0x498);
PON_OFFSET(SX2AIActor, m_3E0, 0x3E0);
PON_OFFSET(SX2AIActor, weapon, 0x420);
PON_OFFSET(SX2AIActor, weaponState, 0x43C);
PON_OFFSET(SX2AIActor, m_4C8, 0x4C8);

// ---- path corridors (AIHeader.h: AIPathRef / AIPathInfo / AIPathLink) ------------------------

// An actor's place in a corridor ("A2Hide", 0x10 bytes).
struct SX2AIPathLink {
    SX2AIActor* actor;          // 0x0
    s32 slot;                   // 0x4: -1 none
    f32 side;                   // 0x8
    SX2AIPathLink* next;        // 0xC
};
PON_SIZE(SX2AIPathLink, 0x10);

struct SX2AIPathInfo {
    u8 m_00[0xC8];
    SX2AIPathLink* links;       // 0xC8

    // Inline in the original (the loop is expanded in its callers).
    inline bool HasActor(SX2AIActor* actor) {
        for (SX2AIPathLink* l = links; l != NULL; l = l->next)
            if (l->actor == actor)
                return true;
        return false;
    }
};
PON_OFFSET(SX2AIPathInfo, links, 0xC8);

// A path object with a corridor (header+0x2C8).
struct SX2AIPath {
    u8 m_00[4];
    Vec3 pos;                   // 0x04
    u8 m_10[0x38 - 0x10];
    SX2AIPathInfo* info;        // 0x38
};
PON_OFFSET(SX2AIPath, info, 0x38);

// ---- the "aiheader" (actor+0x16C, 0x360 bytes) -----------------------------------------------

// One entry of the header's list at +0xE0 (count at +0xDC).
struct SX2AIHeaderEntry {
    SX2AIActor* actor;          // 0x0
    u16 flags;                  // 0x4: 0x40: line of sight tested
    u8 m_6[2];
};
PON_SIZE(SX2AIHeaderEntry, 8);

struct SX2AIHeader {
    u8 m_000[0x5C];
    SX3AIBrain* brain;          // 0x05C
    SX2AIActor* actor;          // 0x060
    u8 m_064[0x70 - 0x64];
    Vec3 lookAt;                // 0x070: head tracking's look direction (AIHeadTrack +0x0C)
    u8 m_07C[0xB1 - 0x7C];
    u8 m_B1;                    // 0x0B1: bit 7 lets the player be alerted (AIHeader.h: throws grenades)
    u8 m_0B2[0xB8 - 0xB2];
    s32 m_B8;                   // 0x0B8
    s32 m_BC;                   // 0x0BC
    u8 m_0C0[0xD4 - 0xC0];
    s32 m_D4;                   // 0x0D4: -1 at creation
    u8 m_0D8[0xDC - 0xD8];
    s32 entryCount;             // 0x0DC
    SX2AIHeaderEntry entries[1];    // 0x0E0 (count unknown)
    u8 m_0E8[0x188 - 0xE8];
    u8 m_188;                   // 0x188
    u8 m_189[0x1A8 - 0x189];
    s32 m_1A8;                  // 0x1A8: 15 at creation
    s32 m_1AC;                  // 0x1AC: 15 at creation
    u8 m_1B0[0x1B4 - 0x1B0];
    SX2AIActor* m_1B4;          // 0x1B4: the target (AIHeader.h)
    SX2AIActor* m_1B8;          // 0x1B8: preferred target for GetTargetVector
    u8 m_1BC[0x1E0 - 0x1BC];
    s32 m_1E0;                  // 0x1E0: level time of the last aim change (-10000 at creation)
    u8 m_1E4[0x1F4 - 0x1E4];
    s32 m_1F4;                  // 0x1F4: level times, -10000 at creation
    s32 m_1F8;
    s32 m_1FC;
    u8 m_200[0x2C8 - 0x200];
    SX2AIPath* path;            // 0x2C8: path object whose corridor the actor uses
    u8 m_2CC[0x2DC - 0x2CC];
    f32 m_2DC;                  // 0x2DC: 200 at creation
    f32 m_2E0;                  // 0x2E0: 100 at creation
    f32 m_2E4;                  // 0x2E4: 100 at creation
    u8 m_2E8[0x300 - 0x2E8];
    s32 corridorSlot;           // 0x300: corridor slot (-1: look it up)
    s32 m_304;                  // 0x304: -1 at creation
    s32 m_308;                  // 0x308: -1 at creation
    u8 m_30C[0x314 - 0x30C];
    u8 m_314;                   // 0x314: 1 at creation
    u8 m_315;                   // 0x315: 1 at creation
    u8 m_316[0x31C - 0x316];
    f32 m_31C;                  // 0x31C: melee vortex (AIHeader.h)
    u8 m_320[0x358 - 0x320];
    s32 m_358;                  // 0x358: -10000 at creation
    s32 m_35C;                  // 0x35C: -10000 at creation

    // AIHeader.cpp
    bool IsRecent(s32 frames);                              // 0x00083751
    Vec3* GetPosition(Vec3* out);                           // 0x0008444F
    Vec3* GetTargetVector(Vec3* out);                       // 0x00084528
    void SetTarget(SX2AIActor* target, bool force);         // 0x00087D92
    void SetHeadMode(s32 mode, s32 a4, s32 duration);       // 0x00088A14
};
PON_SIZE(SX2AIHeader, 0x360);
PON_OFFSET(SX2AIHeader, brain, 0x5C);
PON_OFFSET(SX2AIHeader, entries, 0xE0);
PON_OFFSET(SX2AIHeader, m_1E0, 0x1E0);
PON_OFFSET(SX2AIHeader, path, 0x2C8);
PON_OFFSET(SX2AIHeader, corridorSlot, 0x300);
PON_OFFSET(SX2AIHeader, m_35C, 0x35C);

// ---- the AI entities (RTTI) ------------------------------------------------------------------

class SX3AIEntity {
public:
    virtual ~SX3AIEntity();                 // 0x00097864 (deleting: 0x0009786B)
    virtual void vf01() = 0;
    u8 m_004[0x84 - 4];
    u32 m_84;                   // 0x084: blocks (bit n: AI_Blocked(n)), with m_8C
    u32 m_88;                   // 0x088
    u32 m_8C;                   // 0x08C
    u8 m_090[0x98 - 0x90];
    s32 faction;                // 0x098: row/column of the relation table 0x002FD2EC
    struct SX3AIGroup* group;   // 0x09C: the squad or faction the entity is in
};

// Bit `bit` of +0x84 | +0x8C (they block the matching behaviours).
inline bool AI_Blocked(SX3AIEntity* e, s32 bit) {
    return (u8)((u8)(e->m_8C >> bit) | (u8)(e->m_84 >> bit)) & 1;
}

// What a brain's group (+0x9C) answers (0x0009C7CC: picks a member's target).
struct SX3AIGroup {
    SX3AIBrain* PickTarget_0009C7CC(SX3AIBrain* brain, s32 a2, f32 a3, SX2AIHeader* asker);
};

// A combatant's opinions of other actors (+0xA0): 10 records of 0x28 bytes
// keyed by header (+0x1C, +0x20 counts, +0x24 a float); the opinion of an
// actor is (int)+0x24 + +0x20, else the faction relation.
struct SX3AIOpinions {
    u8 m_000[0x198];
    void Add_0009C524(SX2AIHeader* h, s32 n);       // +0x1C and +0x20 += n
    void AddF_0009C547(SX2AIHeader* h, s32 n);      // +0x24 += (float)n
};

class SX3AIBrain : public SX3AIEntity {
public:
    SX3AIOpinions opinions;     // 0x0A0
    u8 m_238[0x280 - 0x238];
    SX2AIHeader* owner;         // 0x280: the header holding this brain
    u8 m_284[0x6E4 - 0x284];

    SX3AIBrain(SX2AIHeader* owner);         // 0x00099861 (config/symbols.d/SX2AI.tsv)
    virtual void vf01();                    // 0x00023ECD (empty)
    u8 Hates_0009C2D5(SX3AIBrain* other);   // faction relation or opinion >= 300
    bool Knows_0009C34F(SX2AIHeader* h, s32 a2, s32 a3);
};
PON_OFFSET(SX3AIBrain, m_84, 0x84);
PON_OFFSET(SX3AIBrain, faction, 0x98);
PON_OFFSET(SX3AIBrain, group, 0x9C);
PON_OFFSET(SX3AIBrain, opinions, 0xA0);
PON_OFFSET(SX3AIBrain, owner, 0x280);
PON_SIZE(SX3AIBrain, 0x6E4);

// The AI overlord (0x002FBEA8; gameRimExeAI.cpp's g_nimLocks).
struct SX3AIOverlord {
    void AddBrain_0009CBDB(SX3AIBrain* brain, s32 faction, s32 a3);
    SX3AIBrain* Next_0009D177(SX3AIBrain* after);   // the brains in turn (NULL: first)
};
extern SX3AIOverlord g_aiOverlord_002FBEA8;
PON_REF(0x002FBEA8, &g_aiOverlord_002FBEA8);

// ---- globals --------------------------------------------------------------------------------

extern GamePointers* g_gamePointers;
PON_REF(0x002EEC54, &g_gamePointers);
extern u8 g_aiSpawning_002EEC50;            // set while a level spawns its actors (hypothesis)
PON_REF(0x002EEC50, &g_aiSpawning_002EEC50);

inline s32 SX2AI_LevelTime() {              // gamepointers+0x6B0: the level clock in updates
    return *(s32*)((u8*)g_gamePointers + 0x6B0);
}
inline SX2AIActor* SX2AI_PlayerActor() {
    return (SX2AIActor*)g_gamePointers->playerActor;
}

// The original tests some pointers for NULL after code that already used
// them; this keeps clang from dropping such tests.
#define SX2AI_OPAQUE(p) __asm__("" : "+r"(p))
