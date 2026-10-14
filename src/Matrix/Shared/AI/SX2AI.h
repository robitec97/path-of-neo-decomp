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
    u8 m_000[0x260];
    f32 m_260;                  // 0x260: (of an adopted target's AI) 0 lets the actor block (hypothesis)
    u8 m_264[0x41C - 0x264];
    SX2AIActor* actor;          // 0x41C: the actor this AI drives
    u8 m_420[0x5D4 - 0x420];
    u32 m_5D4;                  // 0x5D4: 4 engaged, 0x200 dead, 0x80000 aiming (AIHeader.h)
    u32 m_5D8;                  // 0x5D8: 0x4000000 drops the actor's target
    u8 m_5DC[0x660 - 0x5DC];
    SX2AIActorAI* m_660;        // 0x660: the AI of the target it adopted (AIHeader.h)
    u8 m_664[0x680 - 0x664];
    void* m_680;                // 0x680/0x684: master / slave AIs (gameRimExeAI.md)
    void* m_684;
    u8 m_688[0x69C - 0x688];
    f32 m_69C;                  // 0x69C: the direction a blast came from (degrees, three copies)
    f32 m_6A0;
    u8 m_6A4[4];
    f32 m_6A8;
    u8 m_6AC[0x6C4 - 0x6AC];
    f32 m_6C4;                  // 0x6C4: noise (x100: distance it is heard at; AIHeader.h: closeness scale)
    u8 m_6C8[0x754 - 0x6C8];
    Vec3 m_754;                 // 0x754: a second eye point (aim points lie between the two)
    Vec3 eye;                   // 0x760: eye point
    u8 m_76C[0x864 - 0x76C];
    struct SX2AIFightAI* fightAI;   // 0x864: "NEWFightAI" (AnimEd\FightAI.cpp)

    void Fn_0008000B(s32 attacker, s32 a2, s32 a3, s32 a4);   // previous range (not reconstructed)
    void StartFight_0005E7F1();                             // AnimEd\FightAI.cpp
    void UpdateFightAI_0006FB8A(s32 mode);                  // AnimEd (Skeleton.cpp range)
    Vec3* ProbeWall_0006E40F();                             // the wall normal ahead (SkAI_ProbeWall)
};
// The FightAI's fields used here (AnimEd\FightAI.h has the class).
struct SX2AIFightAI {
    u8 m_00[0x28];
    s32 m_28;                   // 0x28: full health (the player's low-health barks compare with it)
    u8 m_2C[0x55 - 0x2C];
    s8 m_55;                    // 0x55: chance (of 80) to avoid a blast
    s8 m_56;                    // 0x56: damage reduction (percent) when it does
    u8 m_57[0x440 - 0x57];
    s32 m_440;                  // 0x440: cleared by SX2AIHeader::Update when not in melee
    void AddMoodLayer(s32 id, bool setHealth);      // 0x000615C2
};
PON_OFFSET(SX2AIActorAI, m_754, 0x754);
PON_OFFSET(SX2AIActorAI, m_660, 0x660);
PON_OFFSET(SX2AIActorAI, m_5D4, 0x5D4);

// An actor's "aimdata" (0x78 bytes, actor+0x3E8; AIHeader.h: AIAimData /
// AILock). actor+0x3E0 / +0x3E4 point at the aim data of the weapons locked on.
struct SX2AIAimData {
    u32 flags;                  // 0x00: 1 aims at an actor, 2 at an object
    void* object;               // 0x04: the object aimed at
    SX2AIActor* target;         // 0x08: the actor aimed at
    Vec3 targetPos;             // 0x0C: the aim point
    u8 m_18[0x5C - 0x18];
    f32 m_5C;                   // 0x5C: distance to the aim point (or the weapon's range)
    f32 m_60;                   // 0x60: updates the same target has been aimed at (scaled, AIHeader.h)
    f32 m_64;                   // 0x64: cleared when the player switches targets
    s32 m_68;                   // 0x68
    SX2AIActor* m_6C;           // 0x6C: the actor locked on
    void* m_70;                 // 0x70: the object locked on
    f32 m_74;                   // 0x74
};
PON_SIZE(SX2AIAimData, 0x78);

// A weapon's state (weapon actor +0x43C).
struct SX2AIWeaponStats {        // weapon state +0x128 (WeaponStats.cpp's stats record, hypothesis)
    u8 m_00[0x18];
    f32 range;                  // 0x18: how far the player's aim reaches without a lock
    u8 m_1C[0xD0 - 0x1C];
    s32 maxAngle;               // 0xD0: widest yaw (degrees) at which a lock is kept
};
struct SX2AIWeaponState {
    u8 m_000[0x9C];
    u16 m_9C;                   // 0x9C, 0x9E: cleared when an AI picks the weapon up
    u16 m_9E;
    u8 m_0A0[0x128 - 0xA0];
    SX2AIWeaponStats* stats;    // 0x128
    s32 m_12C;                  // 0x12C
};

// The actor's team / zone (actor+0x1A0; AIHeader.h: AITeam).
struct SX2AITeam {
    u8 m_00[4];
    s32 id;                     // 0x04
    u8 m_08[0x54 - 0x08];
    s32 pathCount;              // 0x54
    u8 m_58[0x84 - 0x58];
    struct SX2AIPath* paths;    // 0x84: records of 0x3C bytes
};

struct SX2AIActorType {         // actor+0x144
    u8 flags;                   // 0x00: bit 0: the actor gets a brain
    u8 m_01[3];
    char name[0x2C - 4];        // 0x04: the character's name (OnDeath's warning; length a hypothesis)
    s32 m_2C;                   // 0x2C: class (0xB7 is never too high to lock on)
};

struct SX2AIActor {
    u8 m_000[0x40];
    f32 matrix[4][4];           // 0x040: rows right, up, forward, position
    SX2AIActor* next;           // 0x080: next actor in gamepointers' lists
    u8 m_084[0x88 - 0x84];
    u32 m_88;                   // 0x088: 4 (weapon not usable), 0x10, 0x400 (weapon locked),
                                //        0x4000 (in view this update), 0x40000, 0x2000000
    u8 m_08C[0x90 - 0x8C];
    u32 m_90;                   // 0x090: bit 1 set when hurt
    s32 m_94;                   // 0x094: the actor's clock (event times are compared with it; -1 when killed)
    u8 m_098[0xA0 - 0x98];
    u32 m_A0;                   // 0x0A0: control bits; 0x800000 (AIHeader.h: bit 20 crouched)
    u32 m_A4;                   // 0x0A4: the control bits of the previous update
    u8 m_0A8[0xAC - 0xA8];
    f32 turn;                   // 0x0AC: turn (degrees, AIHeader.h)
    u8 m_0B0[0xCC - 0xB0];
    Vec3 pos;                   // 0x0CC
    u8 m_0D8[0x114 - 0xD8];
    Vec3 m_114;                 // 0x114: knock-back direction (x, 0.75, z) of the last impulse
    Vec3 m_120;                 // 0x120: fallback aim point (AIHeader.h: line of sight)
    u8 m_12C[0x144 - 0x12C];
    SX2AIActorType* typeInfo;   // 0x144
    u8 m_148[0x14C - 0x148];
    s32 m_14C;                  // 0x14C: the actor's number (in messages)
    u8 m_150[0x168 - 0x150];
    struct SX2AIEventTime* eventTimes;  // 0x168: "EventTime" records (0x000AE29E / 0x000AE2C0)
    SX2AIHeader* header;        // 0x16C
    u8 m_170[0x178 - 0x170];
    SX2AIActorAI* ai;           // 0x178
    u8 m_17C[0x1A0 - 0x17C];
    struct SX2AITeam* team;     // 0x1A0: the actor's team / zone (AIHeader.h: AITeam)
    u8 m_1A4[0x1AC - 0x1A4];
    f32 m_1AC;                  // 0x1AC: hearing distance (AIHeader.h: radius, hypothesis)
    u8 m_1B0[0x3C0 - 0x1B0];
    f32 m_3C0;                  // 0x3C0: health (gameRimExeAI.md; WeaponStats.h: ammo)
    u8 m_3C4[0x3E0 - 0x3C4];
    SX2AIAimData* m_3E0;        // 0x3E0: aim data of the weapon locked on (AIHeader.h: lock)
    SX2AIAimData* m_3E4;        // 0x3E4: same for the second weapon
    SX2AIAimData* aim;          // 0x3E8: "aimdata"
    u8 m_3EC[0x3F4 - 0x3EC];
    SX2AIActor* owner;          // 0x3F4: a weapon's owner
    SX2AIActor* m_3F8;          // 0x3F8: who fired a projectile (hypothesis)
    u8 m_3FC[0x41C - 0x3FC];
    SX2AIActor* weapon2;        // 0x41C: second weapon
    SX2AIActor* weapon;         // 0x420: the weapon in hand
    u8 m_424[0x438 - 0x424];
    struct SX2AIWeaponInfo* m_438;  // 0x438 (of a weapon actor): +0x6C its blast data
    SX2AIWeaponState* weaponState;  // 0x43C (of a weapon actor)
    u8 m_440[0x464 - 0x440];
    f32 m_464;                  // 0x464
    u8 m_468[0x498 - 0x468];
    u8 m_498;                   // 0x498: set when the actor gets a brain
    u8 m_499[0x4AC - 0x499];
    s32 barkTime;               // 0x4AC (AIHeader.h)
    u8 barkWaiting;             // 0x4B0
    u8 m_4B1[3];
    s32 barkEvent;              // 0x4B4
    SX2AIActor* barkTarget;     // 0x4B8
    u8 m_4BC[0x4C8 - 0x4BC];
    u32 m_4C8;                  // 0x4C8: 1 seen by the camera, 4 hidden (AIHeader.h)

    bool IsPlayer_000AF083();               // this == gamepointers->playerActor
    bool Fn_000AF0A2();                     // AI, header and brain set and AI +0x5D5 bit 0 (...)
    bool Fn_000AF515(SX2AIActor* other);    // compares the two actors' brains (not reconstructed)
    x87 ChestHeight_000833DF();             // AIHeader.cpp
    void Action_000AF4C3(s32 id, f32 a2);   // (AIHeader.h's name)
};
// A weapon's blast data (weapon +0x438 -> +0x6C).
struct SX2AIBlast {
    u8 m_00[0x2C];
    s32 m_2C;                   // 0x2C
    u8 m_30[0x58 - 0x30];
    s32 m_58;                   // 0x58: rumble arguments (0x58-0x64)
    f32 m_5C;
    s32 m_60;
    s32 m_64;
};
struct SX2AIWeaponInfo {
    u8 m_00[0x6C];
    SX2AIBlast* blast;          // 0x6C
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

struct SX2AIPathPoint {
    f32 x, y, z, w;             // w 1e8: slot not used (AIHeader.h)
};
struct SX2AIPathInfo {
    Vec3 corners[4];            // 0x00
    u8 m_30[0x80 - 0x30];
    SX2AIPathPoint points[4];   // 0x80
    u8 m_C0[0xC8 - 0xC0];
    SX2AIPathLink* links;       // 0xC8
    s32 m_CC;                   // 0xCC: a penalty (x10 in AI_FindPath's scores)

    // Inline in the original (the loop is expanded in its callers).
    inline bool HasActor(SX2AIActor* actor) {
        for (SX2AIPathLink* l = links; l != NULL; l = l->next)
            if (l->actor == actor)
                return true;
        return false;
    }
};
PON_OFFSET(SX2AIPathInfo, links, 0xC8);

// A path object with a corridor (header+0x2C8; a record of 0x3C bytes in the
// actor's team / zone, AIHeader.h's AITeamEntry).
struct SX2AIPath {
    u16 flags;                  // 0x00: 0x100 not usable
    u8 m_02[2];
    Vec3 pos;                   // 0x04
    f32 radius;                 // 0x10
    u8 m_14[0x19 - 0x14];
    u8 m_19;                    // 0x19: how many actors it holds (0: one)
    u8 m_1A[0x38 - 0x1A];
    SX2AIPathInfo* info;        // 0x38

    Vec3* SlotPoint(Vec3* out, s32 slot);               // 0x000853D7 (AIHeader.cpp: Vec3 result)
    bool SlotUsable(s32 i);                             // 0x000852C0
    bool SlotUsed(s32 i);                               // 0x00085302
    bool IsNarrow();                                    // 0x00085333
    x87 SlotW(s32 i);                                   // 0x0008542C
    bool AnySlotFacing_0008544C(const Vec3* dir);       // AIHeader.cpp (AIPathRef::AnySlotFacing)
};
PON_OFFSET(SX2AIPath, info, 0x38);

// ---- the "aiheader" (actor+0x16C, 0x360 bytes) -----------------------------------------------

// One entry of the header's list at +0xE0 (count at +0xDC).
struct SX2AIHeaderEntry {
    SX2AIActor* actor;          // 0x0
    u16 flags;                  // 0x4: 1 seen, 4 heard, 0x10 the target, 0x20 a heard enemy target,
                                //      0x40 line of sight tested, 0x100 heard long, 0x200, 0x400 disabled,
                                //      0x1000 chooses targets, 0x2000 has an adopted target or master
    u8 sight;                   // 0x6: updates seen (never accumulated, see AI_UpdatePerception)
    u8 hear;                    // 0x7: updates heard (up to 255)
};
PON_SIZE(SX2AIHeaderEntry, 8);

struct SX2AIHeader {
    u8 m_000[0x5C];
    SX3AIBrain* brain;          // 0x05C
    SX2AIActor* actor;          // 0x060
    u8 m_064[0x70 - 0x64];
    Vec3 lookAt;                // 0x070: head tracking's look direction (AIHeadTrack +0x0C)
    Vec3 m_7C;                  // 0x07C: a point 1000 behind a dead actor (Update)
    SX2AIActor* lookActor;      // 0x088: head tracking mode 4's actor (AIHeadTrack +0x24)
    u8 m_08C[4];
    s32 headMode;               // 0x090: head tracking mode (AIHeadTrack +0x2C)
    s32 headSaved;              // 0x094: the mode under an overlay (AIHeadTrack +0x30)
    u8 m_098[0xB1 - 0x98];
    u8 m_B1;                    // 0x0B1: bit 7 lets the player be alerted (AIHeader.h: throws grenades)
    u8 m_0B2[0xB4 - 0xB2];
    u16 m_B4;                   // 0x0B4: cleared after each update (AIHeader.h)
    u16 m_B6;                   // 0x0B6: cleared before each update
    s32 m_B8;                   // 0x0B8
    s32 m_BC;                   // 0x0BC
    f32 reach;                  // 0x0C0: 8000 by AI_ResetHeader (AIHeader.h)
    u8 m_0C4[0xC8 - 0xC4];
    f32 m_C8;                   // 0x0C8: 63 by AI_ResetHeader: half the field of view (hypothesis)
    u8 m_0CC[0xD4 - 0xCC];
    s32 m_D4;                   // 0x0D4: -1 at creation
    u32 senseFlags;             // 0x0D8: the entries' flags or-ed together
    s32 entryCount;             // 0x0DC
    SX2AIHeaderEntry entries[20];   // 0x0E0: actors seen or heard (AI_UpdatePerception)
    u8 m_180[0x188 - 0x180];
    u8 m_188;                   // 0x188
    u8 m_189[0x194 - 0x189];
    s32 m_194;                  // 0x194: level time of death
    u8 m_198[0x1A4 - 0x198];
    s32 m_1A4;                  // 0x1A4: updates without seeing or hearing an enemy
    s32 m_1A8;                  // 0x1A8: 15 at creation
    s32 m_1AC;                  // 0x1AC: 15 at creation
    u8 m_1B0[0x1B4 - 0x1B0];
    SX2AIActor* m_1B4;          // 0x1B4: the target (AIHeader.h); aimed at when not choosing
    SX2AIActor* m_1B8;          // 0x1B8: preferred target for GetTargetVector
    SX2AIActor* m_1BC;          // 0x1BC: a second target (AIHeader.h)
    Vec3 lookPoint;             // 0x1C0: the point looked at (1000 ahead without a target)
    u8 m_1CC[0x1D4 - 0x1CC];
    void* m_1D4;                // 0x1D4: set while aiming (AIHeader::StartAim / StopAim)
    SX2AIActor* m_1D8;          // 0x1D8
    SX2AIActor* m_1DC;          // 0x1DC
    s32 m_1E0;                  // 0x1E0: level time of the last aim change (-10000 at creation)
    u8 m_1E4;                   // 0x1E4: keeps aiming
    u8 m_1E5[0x1F0 - 0x1E5];
    SX2AIActor* m_1F0;          // 0x1F0: who attacked the actor last (AIHeader.h: who aims at it)
    s32 m_1F4;                  // 0x1F4: level times, -10000 at creation
    s32 m_1F8;                  // 0x1F8: level time the actor was last hurt by an enemy
    s32 m_1FC;
    u8 m_200[0x208 - 0x200];
    u16 m_208;                  // 0x208: how the actor was last hurt (1 melee, 2 shot, 4, 8, 0x10, 0x20)
    u8 m_20A[0x20C - 0x20A];
    s32 m_20C;                  // 0x20C: level time before which the actor does not block
    u8 m_210[4];
    Vec3 m_214;                 // 0x214: the point the actor moves to
    u8 m_220[4];
    f32 m_224;                  // 0x224: distance to it
    u8 m_228[0x238 - 0x228];
    f32 lookDistance;           // 0x238: distance to the look point
    f32 m_23C;                  // 0x23C: yaw to the next path node
    f32 m_240;                  // 0x240: heading of the next path node (wrapped)
    f32 m_244;                  // 0x244: yaw to the look point (degrees; locks are kept within 180)
    f32 lookHeading;            // 0x248: heading of the look point (facing heading + yaw)
    f32 lookPitch;              // 0x24C: 90 - angle from the up axis
    Vec3 lookVector;            // 0x250: look point - position
    Vec3 nodePos;               // 0x25C: position of the next path node (AIHeader.h)
    struct SX2AIPathNode* nextNode;     // 0x268
    struct SX2AIPathNode* node;         // 0x26C: current path node
    s32 m_270;                  // 0x270: speed override (0: AIHeader::ChooseSpeed)
    s32 m_274;                  // 0x274: speed
    f32 m_278;                  // 0x278: fatigue (AIHeader.h)
    struct SX2AIWall* m_27C;    // 0x27C: the wall the actor stands at (+0x48 its normal)
    Vec3 m_280;                 // 0x280: a point to steer for first (cleared when reached)
    Vec3 m_28C;                 // 0x28C: the point steered for this update
    f32 m_298;                  // 0x298: yaw to it (degrees)
    u8 m_29C[0x2A4 - 0x29C];
    struct SX2AIRoute* m_2A4;   // 0x2A4: the route followed ("APathHdr", AI_SetRoute)
    u8 m_2A8[4];
    SX2AIPath* m_2AC;           // 0x2AC: the hide node fled to / the route's first node
    u8 m_2B0[0x2C0 - 0x2B0];
    s32 m_2C0;                  // 0x2C0: cleared with the route
    SX2AIPath* m_2C4;           // 0x2C4: the previous path object (AIHeader.h)
    SX2AIPath* path;            // 0x2C8: path object whose corridor the actor uses
    u8 m_2CC[0x2DC - 0x2CC];
    f32 m_2DC;                  // 0x2DC: 200 at creation
    f32 m_2E0;                  // 0x2E0: 100 at creation
    f32 m_2E4;                  // 0x2E4: 100 at creation
    u8 m_2E8[0x300 - 0x2E8];
    s32 corridorSlot;           // 0x300: corridor slot (-1: look it up)
    s32 m_304;                  // 0x304: -1 at creation
    s32 m_308;                  // 0x308: -1 at creation
    SX2AIActor* m_30C;          // 0x30C: the weapon pickup the actor goes for (AIHeader.h)
    SX2AIActor* m_310;          // 0x310
    u8 m_314;                   // 0x314: 1 at creation
    u8 m_315;                   // 0x315: 1 at creation (0 and 10: no melee)
    u8 m_316[0x318 - 0x316];
    f32 m_318;                  // 0x318: reach (AIHeader.h)
    f32 m_31C;                  // 0x31C: melee vortex (AIHeader.h)
    f32 m_320;                  // 0x320: engagement range override (AIHeader.h)
    s32 grenades;               // 0x324: grenades left (AIHeader.h)
    u8 m_328[4];
    s32 m_32C;                  // 0x32C: above 1 the update only keeps the pad (3 while acting)
    u8 m_330;                   // 0x330: set when a cover side move ends
    u8 m_331[0x334 - 0x331];
    Vec3 m_334;                 // 0x334: the player's aim point (AI_UpdatePlayerLock)
    u8 m_340[4];
    u8 m_344;                   // 0x344: set when m_334 is a lock target's
    u8 m_345[0x34C - 0x345];
    Vec3 m_34C;                 // 0x34C: a remembered point (cover)
    s32 m_358;                  // 0x358: -10000 at creation
    s32 m_35C;                  // 0x35C: -10000 at creation

    // AIHeader.cpp
    bool IsOnCeiling();                                     // 0x00083571
    bool CanActAlone();                                     // 0x000836DE
    bool IsRecent(s32 frames);                              // 0x00083751
    void Flinch(SX2AIHeader* other, s32 id);                // 0x00083B15
    void MeleeOff(s32 unused);                              // 0x0008790F
    void UnloadWeapon(bool notify);                         // 0x000834CB
    bool WeaponIsReady();                                   // 0x00083540
    bool HasLongWeapon();                                   // 0x0008359F
    void GetPosition2(Vec3* out);                           // 0x0008446F
    s32 NextCorridorSlot(bool back);                        // 0x000853AD
    bool TryThrowGrenade();                                 // 0x00087857
    BOOL StrafeInCorridor(s32 side);                        // 0x0008926E
    Vec3* Backward(Vec3* out);                              // 0x00083A70 (Vec3 result)
    bool UpdateEngaged();                                   // 0x0008376D
    SX2AIActor* FindNearestAttacker();                      // 0x00086776
    Vec3* GetPosition(Vec3* out);                           // 0x0008444F
    Vec3* GetTargetVector(Vec3* out);                       // 0x00084528
    void SetTarget(SX2AIActor* target, bool force);         // 0x00087D92

    // SX2AI.cpp
    void EnterMelee(SX2AIActor* target);                    // 0x0008D271
    bool TryMelee(SX2AIActor* target);                      // 0x0008D319
    bool UpdateMelee();                                     // 0x0008D3C5
    void Forget(SX2AIActor* who);                           // 0x0008D4EE
    void OnAttacked(SX2AIActor* attacker, s32 unused);      // 0x0008D61F
    void OnSeenAttack(SX2AIHeader* other);                  // 0x0008D745
    void SetLookPoint(Vec3 p);                              // 0x0008D7D5
    void UpdateLook(SX2AIActor* target);                    // 0x0008D896
    x87 YawTo_0002E030(const Vec3* p);                      // header helper (WeaponScript.cpp)
    Vec3* GetEyePosition(Vec3* out);                        // 0x000844BD
    x87 AngleTo(Vec3 point);                                // 0x00088911
    bool CanEngage(SX2AIActor* t);                          // 0x0008DB0C
    void SetPathNode(struct SX2AIPathNode* node);           // 0x0008DC29
    bool ShiftCorridorSlot();                               // 0x0008DCEE
    Vec3* FindCoverPoint(Vec3* out, s32 mode, SX2AIPath* hint, f32 radius, Vec3* from);   // 0x0008DE6F
    bool TakeCover(s32 anim);                               // 0x0008E153
    bool EngageOnPath(SX2AIPath* path, SX2AIHeader* other); // 0x00089515
    void ExtendTime_000691DA(s32 frames);                   // AnimEd (Skeleton.cpp range)
    bool WantsReload(s32 percent, s32 unused);              // 0x00086DED
    void SetHeadMode(s32 mode, s32 a4, s32 duration);       // 0x00088A14
    void OnHit_000882A3(SX2AIHeader* src, Vec3* at);        // AIHeader.cpp (AIHeader::OnHit; `at` unused there)
    void OnDeath(SX2AIActor* killer, u32 how);              // 0x000917D4
    void OnHurt(SX2AIActor* attacker, s32 damage, u32 how); // 0x00091BCD
    void Kill(u32 how);                                     // 0x00092583
    Vec3* Steer(Vec3* out, const Vec3* target);             // 0x00092262 (Vec3 result)
    void Update();                                          // 0x000925B2
    void CeilingHeight(Vec3* p);                            // 0x00097839
    // AIHeader.cpp
    bool ReleasePath_000897FC();
    void AlertOthers_000881F0();
    s32 IsClose_00088140(SX2AIActor* other);
    void OnTargetLost_000884C3(bool lost, bool search);
    SX2AIActor* FindWeapon_00087547(s32 range);
    bool FindBackOffPoint_0008729A(Vec3* out);
    bool IsEngagedNow_000878DA();
    x87 EngageRange_00084630();
    f32 KeepDistance_00087F09(s32 mode);
    bool ShouldFlee_00087C31(s32 unused);
    SX2AIPath* FindHideNode_00087AD6(s32 unused);
    s32 HideEntrance_0008982F();
    void OnPathEvent_00085570();
    BOOL CanThrow_00083AF4();
    bool WantsMelee_00087A58();
    void StartAim_00083BF2(SX2AIActor* target);
    void StopAim_00083C57();
    s32 ChooseSpeed_00083F5D();
    u32 SetTurn_00083CCB(f32 turn, s32 mode);
    s32 DampSpeed_00084020(s32 speed);
    void SetSpeed_00083E9F(s32 speed);
    void ApplyPad_000840EB(s32 unused);
    void BeginUpdate_000847AB();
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
    s32 m_004;                  // 0x004: the entity's kind (999 can be frozen on its own, Update)
    u32 flags;                  // 0x008: 0x10 flinched, 0xF00 busy (AIHeader.h), 0x200000
    u8 m_00C[0x84 - 0xC];
    u32 m_84;                   // 0x084: blocks (bit n: AI_Blocked(n)), with m_8C
    u32 m_88;                   // 0x088
    u32 m_8C;                   // 0x08C
    u8 m_090[4];
    s32 id;                     // 0x094: the AI's number (in messages)
    s32 faction;                // 0x098: row/column of the relation table 0x002FD2EC
    struct SX3AIGroup* group;   // 0x09C: the squad or faction the entity is in
};

// Bit `bit` of +0x84 | +0x8C (they block the matching behaviours).
inline bool AI_Blocked(SX3AIEntity* e, s32 bit) {
    return (u8)((u8)(e->m_8C >> bit) | (u8)(e->m_84 >> bit)) & 1;
}

// A squad (brain+0x27C; SX3AIOverlord's file).
struct SX3AISquad {
    bool IsMember_0009DFBD(SX3AIBrain* b);  // b->squad == this
    bool Fn_0009E0A4(SX3AIBrain* b, SX2AIHeader* target);
    void Broadcast_0009E28C(u32 event);     // to the leader and the 20 member slots (+0x240)
};

// What a brain's group (+0x9C) answers (0x0009C7CC: picks a member's target).
struct SX3AIGroup {
    SX3AIBrain* PickTarget_0009C7CC(SX3AIBrain* brain, s32 a2, f32 a3, SX2AIHeader* asker);
    SX3AIBrain* Fn_0009C71A(SX3AIBrain* brain, s32 a2);
};

// A combatant's opinions of other actors (+0xA0): 10 records of 0x28 bytes
// keyed by header (+0x1C, +0x20 counts, +0x24 a float); the opinion of an
// actor is (int)+0x24 + +0x20, else the faction relation.
struct SX3AIOpinions {
    u8 m_000[0x190];
    u8 m_190;                   // 0x190 (brain+0x230): keeps a flinched brain on its target without one
    u8 m_191[0x198 - 0x191];
    void Add_0009C524(SX2AIHeader* h, s32 n);       // +0x1C and +0x20 += n
    void AddF_0009C547(SX2AIHeader* h, s32 n);      // +0x24 += (float)n
    void Remove_0009C11E(SX2AIHeader* h);
    void Add_0009C457(SX2AIHeader* h, Vec3 pos, s32 id, s32 a4);
    void Fn_0009C570(SX2AIHeader* h);
};

// The brain's route on its nav mesh (+0x248; SX3NavMesh.cpp).
struct SX2AINavRoute {
    Vec3 target;                // 0x00: the point to steer for (SX3NavMesh.h's NavRoute)
    u8 m_0C[0x11 - 0xC];
    s8 mesh;                    // 0x11: the mesh it is on
    u16 mask;                   // 0x12: variation bits the route may use
    void Reset_0009FE6D(void* polys);       // NavRoute::Reset (0x0009FE6D)
    void Init_0009FE91(void* polys, s32 poly);  // NavRoute::Init (0x0009FE91)
};
// A nav mesh (SX3NavMesh.cpp): +0x7C its polys.
struct SX2AINavMesh {
    u8 m_00[0x7C];
    void* polys;                // 0x7C
    s32 m_80;                   // 0x80
    bool IsPolyOpenFor_000A071B(s32 poly, u16 mask);
    s32 Walk_000A1DDB(const Vec3* from, const Vec3* to, s32 fromHint, s32 toHint);
    s32 FindPoly_000A0921(Vec3 pos, s32 hint, s32 a3);
    s32 Steer_000A3C10(Vec3 pos, Vec3 goal, SX2AINavRoute* route);     // SX3NavMesh::Steer: a state 0-9
    struct SX2AIPathNode* GetLink_00083459(s32 poly);  // SX3NavMesh::GetLink (out-of-line copy)
};
struct SX2AINavMeshManager {
    SX2AINavMesh* meshes[1];    // 0x00: by index (NavRoute +0x11)
    SX2AINavMesh* FindMesh_000A29C1(s32 team, Vec3 pos, s32 a3, s32 a4);
    SX2AINavMesh* SetPosition_000A39D1(s32 zone, const Vec3* pos, SX2AINavRoute* route);
};

class SX3AIBrain : public SX3AIEntity {
public:
    SX3AIOpinions opinions;     // 0x0A0
    u8 courageFlag;             // 0x238: 0: no melee (AIHeader.h: flee when courage runs out)
    u8 courage;                 // 0x239
    u8 m_23A[0x240 - 0x23A];
    u32 m_240;                  // 0x240: bit 0 set when a traversal ends
    SX2AINavMesh* navMesh;      // 0x244: the nav mesh the actor is on
    SX2AINavRoute navRoute;     // 0x248
    s16 navPoly;                // 0x25C: the poly of the nav mesh the actor is on
    u8 m_25E[0x273 - 0x25E];
    u8 m_273;                   // 0x273: the move kind (1 and 4 measure distances flat)
    u8 m_274[0x278 - 0x274];
    u8 m_278;                   // 0x278: set while the move needs no steering
    u8 m_279[0x27C - 0x279];
    struct SX3AISquad* squad;   // 0x27C: the squad the brain is in (hypothesis)
    SX2AIHeader* owner;         // 0x280: the header holding this brain
    f32 m_284;                  // 0x284: added to the weapon range (AIHeader.h)
    s32 m_288;                  // 0x288: a level time
    u8 m_28C[4];
    s32 m_290;                  // 0x290: level time of the last search step (AIHeader.h)
    u8 m_294[0x29C - 0x294];
    s32 m_29C;                  // 0x29C: 40..120 updates (random) when taking cover
    u8 m_2A0[0x2A8 - 0x2A0];
    s32 state;                  // 0x2A8: 3 and 4 keep the actor from acting alone (AIHeader.h)
    s32 search;                 // 0x2AC: search step (AIHeader.h)
    s32 m_2B0;                  // 0x2B0
    u8 m_2B4[0x2B8 - 0x2B4];
    u8 m_2B8;                   // 0x2B8: may unload a partly used clip while in cover
    u8 m_2B9[0x2BC - 0x2B9];
    s32 m_2BC;                  // 0x2BC: updates the steering stays direct
    u8 m_2C0;                   // 0x2C0: set when the move arrived
    u8 m_2C1[12];               // 0x2C1: (unaligned Vec3) the point steered for last update
    u8 m_2CD[0x2D4 - 0x2CD];
    s32 noiseRange;             // 0x2D4: AI_AlertEnemies range every 32nd update (0: none)
    s32 noiseLevel;             // 0x2D8
    u8 m_2DC[0x2E4 - 0x2DC];
    Vec3 m_2E4;                 // 0x2E4: a drift the actor follows (x50 a step)
    u8 m_2F0[0x320 - 0x2F0];
    u32 pad;                    // 0x320: virtual pad bits the AI presses (AIHeader.h)
    u8 m_324[0x328 - 0x324];
    u8 m_328;                   // 0x328
    u8 m_329[0x330 - 0x329];
    u32 m_330;                  // 0x330: options (0x4000, 0x200000 no melee)
    u32 m_334;                  // 0x334: 0x400000 / 0x800000 ignore blasts of class 0xF / 0x10
    u8 m_338;                   // 0x338: bit 7 keeps the crouch timer current
    u8 m_339[0x33C - 0x339];
    u8 m_33C;                   // 0x33C: moving (a traversal in progress)
    u8 m_33D;                   // 0x33D: turning on the spot
    u8 m_33E;                   // 0x33E: set when a move ends
    u8 m_33F[0x490 - 0x33F];
    s32 m_490;                  // 0x490/0x494: equal when the brain is idle (AIHeader.h, hypothesis)
    s32 m_494;
    u8 m_498[0x6CC - 0x498];
    s32 m_6CC;                  // 0x6CC
    SX2AIActor* m_6D0;          // 0x6D0
    u8 m_6D4[0x6D8 - 0x6D4];
    u16 m_6D8;                  // 0x6D8: a distance kept from m_6D0
    u8 m_6DA;                   // 0x6DA
    u8 m_6DB[0x6E4 - 0x6DB];

    SX3AIBrain(SX2AIHeader* owner);         // 0x00099861 (config/symbols.d/SX2AI.tsv)
    virtual void vf01();                    // 0x00023ECD (empty)
    u8 Hates_0009C2D5(SX3AIBrain* other);   // faction relation or opinion >= 300
    bool Knows_0009C34F(SX2AIHeader* h, s32 a2, s32 a3);
    void SetFlags_000629AD(u32 mask);       // header helper (FlightFight.cpp: FlyFaction::SetFlags)
    u8 Fn_00097D67(SX2AIActor* source);
    void Fn_0009A7EB(SX2AIActor* source, s32 attacker);
    u8 Notify_0009C298(SX3AIBrain* other);  // AIHeader.h: 1 for allies (hypothesis)
    void ClearFlags_0009BF82(u32 mask);
    void Fn_00097B2A(s32 a1, s32 a2);
    void SetMove_00097945(s32 a, s32 b, s32 c);
    void Event_0009AA64(s32 id, s32 a2, Vec3* pos, SX2AIActor* from);
    void Fn_00097EE0();
    bool TargetVector_00098C1E(SX2AIHeader* target, Vec3* out);    // false when it knows none (AIHeader.h)
    void Event_00097D02(s32 id);
    void GoTo_00099E77(Vec3* pos, s32 a2);
    bool Accepts_00098C7F(Vec3* pos, s32 a2, f32 a3);    // SX2AI.cpp (AIHeader.h's name)
    bool EnqueueAt_00099AEB(Vec3 pos, s32 a2, SX2AIActor* actor);   // (gameRimExeAI.cpp's name)
    bool HasAction_00097BA6(s32 id);
    void Action_0009A12C(s32 id, s32 a2, s32 a3, s32 a4);   // queues an action
    void SetSlot_00097888(s32 a, s32 b);
    void Fn_000979FC(SX2AIActor* actor);
    void Fn_0009A16D();
    void Fn_000978C6(s32 a, s32 b);
    s32 Fn_00099096(Vec3* pos, s32 kind, Vec3* out);
    Vec3* Fn_00098F1A(Vec3* out, Vec3* pos);
    x87 Fn_000995FD();
    Vec3* Fn_00098029(Vec3* out, Vec3 dir);
    Vec3* Fn_0009870A(Vec3* out, Vec3 dir);
    Vec3* Fn_0009B9CF(Vec3* out, Vec3 dir);
    bool Fn_00098431();
    u8 Fn_00097F0C(Vec3* pos);
    void StartAction_0009A013(s32 id, s32 a2, s32 a3, s32 a4);  // (AIHeader.h's name)
    bool IsPastTarget(SX2AIHeader* target, f32 margin);     // 0x00085637 (AIHeader.cpp)
    s32 CoverStep();                                        // 0x0008E48E
    bool UpdateCover();                                     // 0x0008E8C0
    bool Sees_00098BC5(SX2AIActor* actor);
    bool CanChangeAim_000996C9();
    bool Fn_00099754();
    void Fn_0009BCEF();
};
PON_OFFSET(SX3AIBrain, flags, 0x08);
PON_OFFSET(SX3AIBrain, m_84, 0x84);
PON_OFFSET(SX3AIBrain, state, 0x2A8);
PON_OFFSET(SX3AIBrain, m_330, 0x330);
PON_OFFSET(SX3AIBrain, m_490, 0x490);
PON_OFFSET(SX3AIBrain, m_6DA, 0x6DA);
PON_OFFSET(SX3AIBrain, faction, 0x98);
PON_OFFSET(SX3AIBrain, group, 0x9C);
PON_OFFSET(SX3AIBrain, opinions, 0xA0);
PON_OFFSET(SX3AIBrain, owner, 0x280);
PON_SIZE(SX3AIBrain, 0x6E4);

// The AI overlord (0x002FBEA8; gameRimExeAI.cpp's g_nimLocks).
struct SX3AIOverlord {
    void AddBrain_0009CBDB(SX3AIBrain* brain, s32 faction, s32 a3);
    SX3AIBrain* Next_0009D177(SX3AIBrain* after);   // the brains in turn (NULL: first)
    void RemoveBrain_0009D42B(SX3AIBrain* brain);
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
