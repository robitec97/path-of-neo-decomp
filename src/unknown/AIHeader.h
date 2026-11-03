// AIHeader.h - the actor AI objects as AIHeader.cpp uses them (functions
// 0x00082F37-0x00089B8A). Only the fields used there are named; names are
// descriptive unless a string gives them.
//
// actor+0x16C is a 0x360-byte "aiheader" (allocation tag; SX2AI.cpp's
// 0x00089B8B allocates and clears it, +0x60 is the actor) holding at +0x5C the
// 0x6E4-byte "AI_Brain" (constructor 0x00099861). Other files call the header
// RimActorBrain (gameRimExeAI.cpp), FightBrain or WeaponActorBrain.
#pragma once
#include <pon/pon.h>

#include "unknown/GamePointers.h"
#include "unknown/SX3Collide.h"
#include "unknown/SXAlloc.h"
#include "unknown/Vec3.h"
#include "unknown/VectorMath.h"

extern "C" {
double sqrt(double x);   // CRT 0x001F91A8; result in ST0
double fabs(double x);   // CRT 0x001F9F1B (transparent)
double cos(double x);    // CRT 0x001F9FF4
double sin(double x);    // CRT 0x001FA0A4
}

struct AIActor;
struct AIHeader;
struct AIActorAI;

// A group of actors (brain+0x9C / +0x27C): the member count is compared with 1.
struct AIGroup {
    u8 m_00[0x9C];
    s32 count;                  // 0x9C
};
struct AIBrain;
struct AISquad {
    u8 m_000[0x29C];
    s32 count;                  // 0x29C: members left
    s32 size;                   // 0x2A0: members

    void Report_0009E19E(AIBrain* brain, AIHeader* target, Vec3 pos, s32 entry);
};

// A list in the brain (+0xA0) that records headers with a position and an id.
struct AIBrainList {
    void Add_0009C457(AIHeader* header, Vec3 pos, s32 id, s32 a4);
    s32 Find_0009C227(AIHeader* header);
    void Add_0009C524(AIHeader* header, s32 a2);
    void Add_0009C547(AIHeader* header, s32 a2);
    bool Remembers_0009C201(AIHeader* header);
};

// "AI_Brain" (header+0x5C, 0x6E4 bytes).
struct AIBrain {
    u8 m_000[8];
    u32 flags;                  // 0x08: 0x10 flinched, 0x20, 0x400, 0x4000, 0xF00 / 0x200000 busy
    u8 m_00C[0x84 - 0x0C];
    u32 m_84;                   // 0x84: bit 30 (or in m_8C) keeps the actor quiet, 0x2000 busy, 0x400
    u32 m_88;                   // 0x88: flags cleared through ClearFlags
    u32 m_8C;
    u8 m_090[0x94 - 0x90];
    s32 m_94;                   // 0x94: the AI's number (in messages)
    s32 m_98;                   // 0x98: 3: the group at m_9C counts (hypothesis: squad type)
    AIGroup* group;             // 0x9C
    AIBrainList list;           // 0xA0
    u8 m_0A1[0x230 - 0xA1];
    s8 m_230;                   // 0x230: above 0 the player reacts slowly (ReactionTime)
    u8 m_231[0x238 - 0x231];
    s8 courageFlag;             // 0x238: 0: flee when courage runs out
    s8 courage;                 // 0x239
    u8 m_23A[0x244 - 0x23A];
    struct AINavPoly* m_244;    // 0x244: the navigation polygon the actor is on (may be NULL)
    u8 m_248[0x25C - 0x248];
    s16 m_25C;                  // 0x25C: its layer
    u8 m_25E[0x27C - 0x25E];
    AISquad* squad;             // 0x27C
    AIHeader* owner;            // 0x280: the header holding this brain
    f32 m_284;                  // 0x284: added to the weapon range (KeepDistance)
    s32 m_288;                  // 0x288: a level time (OnTargetLost)
    u8 m_28C[4];
    s32 searchTime;             // 0x290: level time of the last search step
    u8 m_294[0x2A8 - 0x294];
    s32 state;                  // 0x2A8: 3 and 4 keep the actor from acting alone; 1 searching
    s32 search;                 // 0x2AC: search step (slot)
    u8 m_2B0[0x2DC - 0x2B0];
    s32 m_2DC;                  // 0x2DC: range to look for weapon pickups
    f32 sureness;               // 0x2E0: below 0.6 an unarmed actor flinches (hypothesis: courage)
    Vec3 push;                  // 0x2E4: decays by 0.95 per update
    u8 m_2F0[0x320 - 0x2F0];
    u32 pad;                    // 0x320: virtual pad bits the AI presses (ApplyPad)
    u32 prevPad;                // 0x324
    s32 m_328;                  // 0x328: moved to m_32C every update
    s32 m_32C;
    u32 m_330;                  // 0x330: options (0x80 / 0x40000: AI_GrenadeAllowed; 0x10000: OnPathEvent)
    u8 m_334[0x338 - 0x334];
    s32 m_338;                  // 0x338: cleared every update
    u8 m_33C;                   // 0x33C
    u8 m_33D;                   // 0x33D: forces slow turning
    u8 m_33E[0x490 - 0x33E];
    s32 m_490;                  // 0x490/0x494: equal when the brain is idle (hypothesis)
    s32 m_494;
    u8 m_498[0x6DA - 0x498];
    u8 m_6DA;                   // 0x6DA

    void ClearFlags(u32 mask);                  // 0x00083406
    void ClearFlags_0009BF82(u32 mask);         // SX2AI.cpp
    void Event_00097D02(s32 id);                // SX2AI.cpp
    void SetFlags_000629AD(u32 mask);           // header helper (FlightFight.cpp)
    bool CanChangeAim_000996C9();               // SX2AI.cpp
    u8 Notify_0009C298(AIBrain* other);         // SX2AI.cpp: 1 for allies (compared with 1)
    void SetSlot_000978C6(s32 a, s32 b);        // SX2AI.cpp
    void SetSlot_00097888(s32 a, s32 b);        // SX2AI.cpp
    void SetMove_00097945(s32 a, s32 b, s32 c); // SX2AI.cpp
    bool TargetVector_00098C1E(AIHeader* target, Vec3* out);   // SX2AI.cpp: false when it knows none
    bool Knows_0009C34F(AIHeader* target, s32 a2, s32 a3);    // SX2AI.cpp
    bool IsHostile_0009C2D5(AIBrain* other);                   // SX2AI.cpp (SX3Player.h: CheckRelation)
    void Queue_000978F3(s32 a, s32 b);                         // SX2AI.cpp
    void Action_0009A12C(s32 id, s32 a2, s32 a3, s32 a4);      // SX2AI.cpp: queues an action
    bool IsPastTarget(AIHeader* target, f32 margin);           // 0x00085637
    void Event_0009AA64(s32 id, s32 a2, Vec3* pos, AIActor* from);   // SX2AI.cpp
    bool Accepts_00098C7F(Vec3* pos, s32 a2, f32 a3);                 // SX2AI.cpp
    bool Reachable_00097F0C(Vec3* pos);                              // SX2AI.cpp
    bool HasAction_00097BA6(s32 id);                                 // SX2AI.cpp
    void StartAction_0009A013(s32 id, s32 a2, s32 a3, s32 a4);       // SX2AI.cpp
    void GoTo_00099FC7(s32 a1, s32 a2, Vec3 pos, s32 id, s32 a5);    // SX2AI.cpp
    void Fn_00097B2A(s32 a1, s32 a2);                                // SX2AI.cpp
    void EnqueueAt_00099AEB(Vec3 pos, s32 a2, AIActor* actor);       // SX2AI.cpp (gameRimExeAI.cpp's name)
    bool Sees_00098BC5(AIActor* actor);                              // SX2AI.cpp
};
PON_OFFSET(AIBrain, m_84, 0x84);
PON_OFFSET(AIBrain, group, 0x9C);
PON_OFFSET(AIBrain, list, 0xA0);
PON_OFFSET(AIBrain, m_230, 0x230);
PON_OFFSET(AIBrain, squad, 0x27C);
PON_OFFSET(AIBrain, owner, 0x280);
PON_OFFSET(AIBrain, state, 0x2A8);
PON_OFFSET(AIBrain, sureness, 0x2E0);
PON_OFFSET(AIBrain, push, 0x2E4);
PON_OFFSET(AIBrain, pad, 0x320);
PON_OFFSET(AIBrain, m_338, 0x338);
PON_OFFSET(AIBrain, m_33C, 0x33C);

// Bit `bit` of brain +0x84 | +0x8C (they block the matching actions).
inline bool AI_Blocked(AIBrain* b, s32 bit) {
    return ((b->m_8C | b->m_84) >> bit) & 1;
}

// Head tracking (header+0x64, 0x48 bytes).
struct AIHeadTrack {
    Vec3 point;                 // 0x00: the point looked at
    Vec3 lookAt;                // 0x0C: the look direction (HeadTrackDirection for modes 1-6)
    Vec3 aimPoint;              // 0x18: 1000 units along the look direction
    AIActor* lookActor;         // 0x24: mode 4
    void* followActor;          // 0x28: mode 3 (an AIFollowObject)
    s32 current;                // 0x2C: mode (0 none; 2 point, 3 follow, 4 look at, 5; above 6 overlays)
    s32 saved;                  // 0x30: the mode under an overlay; ChooseLook's own mode (1, 4, 5)
    s32 pushed;                 // 0x34: Push / Pop
    s32 pushedTime;             // 0x38
    s32 endTime;                // 0x3C: level time the mode ends (0: never)
    s32 m_40;                   // 0x40: mode 2's extra argument (degrees)
    s32 request;                // 0x44: mode to switch to in the next update

    void Push();                                // 0x000849BF
    void Pop();                                 // 0x000849DF
    void Set(s32 mode, AIActor* target, const Vec3* point, s32 a4, s32 duration);   // 0x00084A03
    Vec3 ChooseLook(AIHeader* h, Vec3 eye, Vec3 dir);                               // 0x00084C9A
    void Update(AIHeader* h, Vec3 eye, Vec3 dir);                                   // 0x00088A2F
};
PON_SIZE(AIHeadTrack, 0x48);
// ChooseLook as its callers see it: the class result through `out`, which it returns.
Vec3* __thiscall AI_ChooseLook_00084C9A(AIHeadTrack* self, Vec3* out, AIHeader* h, Vec3 eye, Vec3 dir);

// What mode 3 follows: a point at +0x38, or the object's +0x84 -> -> +0x30.
struct AIFollowObject {
    u8 m_00[0x38];
    Vec3 m_38;                  // 0x38
    u8 m_44[0x84 - 0x44];
    void** m_84;                // 0x84
};

// A node of a path (header+0x268 / +0x26C).
struct AIPathNode {
    u8 m_00[0x38];
    Vec3 pos;                   // 0x38
    u8 m_44[0x64 - 0x44];
    s16 id;                     // 0x64
};
AIPathNode* PathNext_000A2980(AIPathNode* node, AIPathNode* prev);

// "aiheader" (actor+0x16C, 0x360 bytes).
struct AIHeader {
    u8 m_000[0x5C];
    AIBrain* brain;             // 0x5C
    AIActor* actor;             // 0x60
    AIHeadTrack headTrack;      // 0x64
    f32 m_AC;                   // 0xAC: reaction time override
    u8 m_B0;                    // 0xB0: 0x10 aimed at
    u8 m_B1;                    // 0xB1: bit 7 lets the player throw grenades (hypothesis)
    u8 m_0B2[0xB4 - 0xB2];
    union {
        u8 m_B4;                // 0xB4: 1 / 2 change how UpdateEngaged treats a running link
        u16 m_B4w;
    };
    u8 m_0B6[0xB8 - 0xB6];
    s32 m_B8;                   // 0xB8: passed to the route planner
    u8 m_0BC[0xC0 - 0xBC];
    f32 m_C0;                   // 0xC0: 8000 by AI_ResetHeader
    f32 m_C4;                   // 0xC4: 1
    f32 m_C8;                   // 0xC8: 63
    u8 m_0CC[0x18C - 0xCC];
    u32 m_18C;                  // 0x18C: route flags (0xCE0000 from the goal, 0x40000, 0x8000000)
    u32 m_190;                  // 0x190: the previous route flags
    s32 m_194;                  // 0x194
    u8 m_198[0x1B4 - 0x198];
    AIActor* m_1B4;             // 0x1B4: the target (hypothesis)
    AIActor* m_1B8;             // 0x1B8: preferred target for GetTargetVector
    AIActor* m_1BC;             // 0x1BC: a second target, preferred when it has an AI
    u8 m_1C0[0x1CC - 0x1C0];
    s32 m_1CC;                  // 0x1CC
    s32 m_1D0;                  // 0x1D0
    AIActor* m_1D4;             // 0x1D4: what the actor aims at
    u8 m_1D8[0x1E0 - 0x1D8];
    s32 m_1E0;                  // 0x1E0: level time of the last aim change (-10000 at creation)
    u8 m_1E4;                   // 0x1E4: aiming
    u8 m_1E5[0x1F0 - 0x1E5];
    AIActor* m_1F0;             // 0x1F0: who aims at the actor
    u8 m_1F4[0x1F8 - 0x1F4];
    s32 m_1F8;                  // 0x1F8: a level time (the hide node entrance tests it)
    s32 m_1FC;                  // 0x1FC: level time the actor was last engaged (-10000 at creation)
    s32 m_200;                  // 0x200: animation id the engagement waits for (-1: none)
    s32 m_204;                  // 0x204: actors targeting this one
    u8 m_208[0x20C - 0x208];
    s32 m_20C;                  // 0x20C: a level time
    f32 m_210;                  // 0x210: 1 by AI_ResetHeader; scales the weapon spread
    Vec3 m_214;                 // 0x214: a second point the brain may accept (KeepDistance)
    s32 m_220;                  // 0x220
    f32 m_224;                  // 0x224: distance to the target (hypothesis)
    u8 m_228[4];
    Vec3 m_22C;                 // 0x22C: the position, refreshed every 16th update
    f32 m_238;                  // 0x238
    f32 m_23C;                  // 0x23C: the turn of this update (degrees)
    u8 m_240[4];
    f32 m_244;                  // 0x244
    u8 m_248[4];
    f32 m_24C;                  // 0x24C
    Vec3 m_250;                 // 0x250
    Vec3 m_25C;                 // 0x25C: position of the next path node
    AIPathNode* m_268;          // 0x268: next path node
    AIPathNode* m_26C;          // 0x26C: current path node
    s32 m_270;                  // 0x270: movement mode
    s32 m_274;                  // 0x274: approach mode (3, 2, other)
    f32 m_278;                  // 0x278: fatigue (0..100 plus speed)
    s32 m_27C;                  // 0x27C: cleared every update
    u8 m_280[0x2A4 - 0x280];
    struct AIRouteState* m_2A4; // 0x2A4: route being followed
    u8 m_2A8[4];
    struct AIPathEvent* m_2AC;  // 0x2AC
    Vec3 m_2B0;                 // 0x2B0: the path event's position
    struct AIPathEvent* m_2BC;  // 0x2BC
    u8 m_2C0[0x2C4 - 0x2C0];
    struct AIPathRef* m_2C4;    // 0x2C4: the path object left by ReleasePath
    struct AIPathRef* m_2C8;    // 0x2C8: path object whose corridor the actor uses
    u8 m_2CC[0x300 - 0x2CC];
    s32 m_300;                  // 0x300: corridor slot (-1: look it up)
    u8 m_304[0x30C - 0x304];
    AIActor* m_30C;             // 0x30C: the weapon pickup the actor goes for
    u8 m_310[0x314 - 0x310];
    u8 m_314;                   // 0x314: a state (1 at creation)
    u8 m_315;                   // 0x315: a state (1 at creation)
    u8 m_316[0x318 - 0x316];
    f32 m_318;                  // 0x318: reach (FightAI.cpp: default 240, 0x002D0814)
    f32 m_31C;                  // 0x31C: melee vortex (0x002D085C)
    f32 m_320;                  // 0x320: engagement range override
    s32 grenades;               // 0x324: grenades left
    s32 grenadeType;            // 0x328: the grenade index (WeaponStats.cpp)
    s32 m_32C;                  // 0x32C: cleared every update
    u8 m_330[4];
    Vec3 m_334;                 // 0x334: the player's look point while +0x344 is set
    u8 m_340[4];
    u8 m_344;                   // 0x344
    u8 m_345[3];
    SX3Collide* m_348;          // 0x348: the collider of the last blocked line of sight

    void UnloadWeapon(bool notify);             // 0x000834CB
    bool WeaponIsReady();                       // 0x00083540
    bool IsOnCeiling();                         // 0x00083571
    bool WeaponCheck();                         // 0x00083595
    bool HasLongWeapon();                       // 0x0008359F
    bool IsHoldingWeapon();                     // 0x000835F1
    bool OnGrenadeSpawned(AIActor* grenade);    // 0x0008368A
    bool CanActAlone();                         // 0x000836DE
    bool IsRecent(s32 frames);                  // 0x00083751
    bool UpdateEngaged();                       // 0x0008376D
    Vec3 Backward();                            // 0x00083A70
    Vec3 Left();                                // 0x00083AA0
    bool IsDead();                              // 0x00083AD0
    bool ActorFlag10();                         // 0x00083AE5
    BOOL CanThrow();                            // 0x00083AF4
    void Flinch(AIHeader* other, s32 id);       // 0x00083B15
    void StartAim(AIActor* target);             // 0x00083BF2
    void StopAim();                             // 0x00083C57
    void ClearAimOffsets();                     // 0x00083C9B
    u32 SetTurn(f32 turn, s32 mode);            // 0x00083CCB
    void SetSpeed(s32 speed);                   // 0x00083E9F
    s32 ChooseSpeed();                          // 0x00083F5D
    s32 DampSpeed(s32 speed);                   // 0x00084020
    void ApplyPad(s32 unused);                  // 0x000840EB
    Vec3* GetPosition(Vec3* out);               // 0x0008444F
    void GetPosition2(Vec3* out);               // 0x0008446F
    void GetHeadPosition(Vec3* out);            // 0x0008448E
    Vec3* GetEyePosition(Vec3* out);            // 0x000844BD
    Vec3* GetTargetVector(Vec3* out);           // 0x00084528
    s32 PathNodeId();                           // 0x0008458A
    bool NextPathNode();                        // 0x0008459A
    x87 WeaponRange();                          // 0x000845F1
    x87 EngageRange();                          // 0x00084630
    void StopActing(const Vec3* pos, bool keepMove);   // 0x00084696
    void BeginUpdate();                         // 0x000847AB
    f32 ReactionTime();                         // 0x0008491A
    Vec3 HeadTrackDirection();                  // 0x00084AD5
    AIActor* FindNearestAttacker();             // 0x00086776
    bool WantsReload(s32 percent, s32 unused);  // 0x00086DED
    bool FindBackOffPoint(Vec3* out);           // 0x0008729A
    AIActor* FindWeapon(s32 range);             // 0x00087547
    bool TryThrowGrenade();                     // 0x00087857
    bool IsEngagedNow();                        // 0x000878DA
    void MeleeOff(s32 unused);                  // 0x0008790F
    bool WantsMelee();                          // 0x00087A58
    struct AITeamEntry* FindHideNode(s32 unused);   // 0x00087AD6
    bool ShouldFlee(s32 unused);                // 0x00087C31
    void SetTarget(AIActor* target, bool force);    // 0x00087D92
    f32 KeepDistance(s32 mode);                 // 0x00087F09
    s32 IsClose(AIActor* other);                // 0x00088140
    void AlertOthers();                         // 0x000881F0
    void OnHit(AIHeader* src, s32 unused);      // 0x000882A3
    void OnTargetLost(bool lost, bool search);  // 0x000884C3
    x87 AngleTo(Vec3 point);                    // 0x00088911
    x87 AngleTo2D(Vec2 point);                  // 0x00088979
    void LookAtPoint(s32 mode, Vec3 point, s32 duration);       // 0x000889DD
    void HeadTrack(s32 mode, AIActor* target, s32 duration);    // 0x000889F9
    void SetHeadMode(s32 mode, s32 a4, s32 duration);           // 0x00088A14
    bool CorridorOnRight();                     // 0x00085351
    s32 NextCorridorSlot(bool back);            // 0x000853AD
    BOOL StrafeInCorridor(s32 side);            // 0x0008926E
    bool EngageOnPath(AIPathRef* path, AIHeader* other);    // 0x00089515
    bool ReleasePath();                         // 0x000897FC
    s32 HideEntrance();                         // 0x0008982F
    void OnPathEvent();                         // 0x00085570
    void ExtendTime_000691DA(s32 frames);       // AnimEd (Skeleton.cpp range)
};
PON_OFFSET(AIHeader, actor, 0x60);
PON_OFFSET(AIHeader, headTrack, 0x64);
PON_OFFSET(AIHeader, m_AC, 0xAC);
PON_OFFSET(AIHeader, m_B4, 0xB4);
PON_OFFSET(AIHeader, m_1B4, 0x1B4);
PON_OFFSET(AIHeader, m_1E4, 0x1E4);
PON_OFFSET(AIHeader, m_1FC, 0x1FC);
PON_OFFSET(AIHeader, m_20C, 0x20C);
PON_OFFSET(AIHeader, m_224, 0x224);
PON_OFFSET(AIHeader, m_22C, 0x22C);
PON_OFFSET(AIHeader, m_23C, 0x23C);
PON_OFFSET(AIHeader, m_250, 0x250);
PON_OFFSET(AIHeader, m_268, 0x268);
PON_OFFSET(AIHeader, m_270, 0x270);
PON_OFFSET(AIHeader, m_27C, 0x27C);
PON_OFFSET(AIHeader, m_2AC, 0x2AC);
PON_OFFSET(AIHeader, m_2C8, 0x2C8);
PON_OFFSET(AIHeader, m_2C4, 0x2C4);
PON_OFFSET(AIHeader, m_1F8, 0x1F8);
PON_OFFSET(AIHeader, m_300, 0x300);
PON_OFFSET(AIHeader, m_31C, 0x31C);
PON_OFFSET(AIHeader, m_C8, 0xC8);
PON_OFFSET(AIHeader, m_210, 0x210);
PON_OFFSET(AIHeader, m_315, 0x315);
PON_OFFSET(AIHeader, m_318, 0x318);
PON_OFFSET(AIHeader, m_320, 0x320);
PON_OFFSET(AIHeader, grenades, 0x324);
PON_OFFSET(AIHeader, m_32C, 0x32C);
PON_OFFSET(AIHeader, m_344, 0x344);
PON_OFFSET(AIHeader, m_348, 0x348);
PON_OFFSET(AIHeader, m_18C, 0x18C);
PON_OFFSET(AIHeader, m_1CC, 0x1CC);
PON_OFFSET(AIHeader, m_220, 0x220);
PON_OFFSET(AIHeader, m_2A4, 0x2A4);
PON_OFFSET(AIHeader, m_2B0, 0x2B0);
PON_OFFSET(AIHeader, m_314, 0x314);
PON_OFFSET(AIHeader, m_B8, 0xB8);

// A path object's corridor (header+0x2C8 -> +0x38): four slots with a
// corner, a width and a point each, a slot mask and the actors' links.
struct AIPathLink {
    AIActor* actor;             // 0x0
    s32 slot;                   // 0x4: -1 none
    f32 side;                   // 0x8: 0: the slot bit is in slotMask, else slotMask2
    AIPathLink* next;           // 0xC
};
struct AIPoint {
    f32 x, y, z, w;             // w 1e8: slot not used
};
struct AIPathInfo {
    Vec3 corners[4];            // 0x00
    u8 m_30[0x70 - 0x30];
    f32 widths[4];              // 0x70: below 50.001 a slot is too narrow
    AIPoint points[4];          // 0x80
    f32 m_C0;                   // 0xC0: below 151 the path is narrow
    u8 slotMask;                // 0xC4: slots taken
    u8 slotMask2;               // 0xC5
    u8 m_C6[2];
    AIPathLink* links;          // 0xC8
};
PON_OFFSET(AIPathInfo, widths, 0x70);
PON_OFFSET(AIPathInfo, points, 0x80);
PON_OFFSET(AIPathInfo, links, 0xC8);
struct AIPathRef {
    u8 m_00[4];
    Vec3 pos;                   // 0x04
    u8 m_10[0x19 - 0x10];
    u8 m_19;                    // 0x19: below 2, actors on it that are not hostile are also alerted (0x00089515)
    u8 m_1A[0x38 - 0x1A];
    AIPathInfo* m_38;           // 0x38

    bool SlotUsable(s32 i);                     // 0x000852C0
    bool SlotUsed(s32 i);                       // 0x00085302
    bool IsNarrow();                            // 0x00085333
    Vec3 SlotPoint(s32 i);                      // 0x000853D7
    f32 SlotW(s32 i);                           // 0x0008542C
    bool AnySlotFacing(const Vec3* dir);        // 0x0008544C
};

// The actor's team (actor+0x1A0): records of 0x18 bytes owning entries of 0x3C.
// An entry of a team (0x3C bytes): hide nodes and the like.
struct AITeamEntry {
    u32 flags;                  // 0x00: 0x200 hide node, 0x100 not usable
    Vec3 pos;                   // 0x04
};
struct AITeamRecord {
    u32 flags;                  // 0x00: 2 usable, 0x100 not
    u8 m_04[0x0E - 0x04];
    u16 count;                  // 0x0E
    u8 m_10[2];
    u16 first;                  // 0x12
    u8 m_14[4];
};
PON_SIZE(AITeamRecord, 0x18);
struct AITeam {
    u8 m_00[4];
    s32 m_04;                   // 0x04: the team's id
    u8 m_08[0x50 - 0x08];
    s32 recordCount;            // 0x50
    s32 entryCount;             // 0x54
    u8 m_58[0x80 - 0x58];
    AITeamRecord* records;      // 0x80
    AITeamEntry* entries;       // 0x84: 0x3C bytes each
};
PON_OFFSET(AITeam, records, 0x80);

// header+0x2AC: the current path event.
struct AIPathEvent {
    u32 flags;                  // 0x00: 0x1000 bark, 0x4000 grenade, 0x40000, 0x8000; 8: use `link`
    Vec3 pos;                   // 0x04
    u8 m_10[0x1A - 0x10];
    s16 m_1A;                   // 0x1A: 0: no route to plan
    u8 m_1C[0x38 - 0x1C];
    AIPathEvent* link;          // 0x38
};
PON_OFFSET(AIPathEvent, link, 0x38);

// header+0x2A4: the route being followed.
struct AIRouteInfo {
    u8 flags;                   // 2 tested
};
struct AIRouteState {
    s16 m_00;
    s16 m_02;
    AITeam* team;               // 0x04
    AIRouteInfo* info;          // 0x08
};

// The level data's teams (GamePointers::m_13C; SX3Player.h has the full view).
struct GamePointers13CView {
    u8 m_00[0x4C];
    s32 teamCount;              // 0x4C
    u8 m_50[0x9C - 0x50];
    void* teams;                // 0x9C: records of 0xF0 bytes (AITeam)
};

// The actor's "aimdata" (0x78 bytes, actor+0x3E8; a weapon's too).
struct AIAimData {
    u32 flags;                  // 0x00: 1 has a target
    u8 m_04[4];
    AIActor* target;            // 0x08
    Vec3 targetPos;             // 0x0C: the aim point
    Vec3 side;                  // 0x18: aim matrix rows (side, up, back, muzzle)
    f32 m_24;
    Vec3 up;                    // 0x28
    f32 m_34;
    Vec3 back;                  // 0x38
    f32 m_44;
    Vec3 origin;                // 0x48: the muzzle
    f32 m_54;
    s32 id;                     // 0x58
    f32 distance;               // 0x5C: muzzle to aim point; above the weapon's +0x10 the spread grows
    f32 m_60;                   // 0x60: updates the same target has been aimed at (scaled)
    f32 hitChance;              // 0x64
    s32 m_68;
    u8 m_6C[0x74 - 0x6C];
    f32 m_74;                   // 0x74: drift (player)
};
PON_OFFSET(AIAimData, side, 0x18);
PON_OFFSET(AIAimData, origin, 0x48);
PON_OFFSET(AIAimData, distance, 0x5C);
PON_OFFSET(AIAimData, hitChance, 0x64);
PON_OFFSET(AIAimData, m_74, 0x74);

// A target lock (actor+0x3E0; AnimEd\Camera.cpp's SX2ActorLock): +0x0C the aim point.
struct AILockObject {
    u8 m_00[0x50];
    u8 m_50;                    // 0x50: 0x80 drops the player's lock on it
};
struct AILock {
    u8 m_00[4];
    AILockObject* object;       // 0x04: locked object (no actor)
    AIActor* actor;             // 0x08: locked actor
    Vec3 aim;                   // 0x0C
};

// The FightAI of an actor ("NEWFightAI", actor AI +0x864; AnimEd\FightAI.cpp).
struct AIFightAI {
    void SetFightMessage_0005C200(s32 message);   // FightAI.cpp
    u8 m_000[0x28];
    s32 maxHealth;              // 0x28
    u8 m_02C[0x6B - 0x2C];
    s8 m_6B;                    // 0x6B: a percentage (mood value)
    u8 m_06C[0x444 - 0x6C];
    s32 m_444;                  // 0x444: above 2 keeps a far actor at speed 2
};
PON_OFFSET(AIFightAI, m_444, 0x444);

// The animation state of an actor AI (+0x6D4): +0x34 -> +2 is the animation id.
struct AIAnimRef {
    u8 m_00[2];
    s16 id;                     // 0x02
};
struct AIAnimState {
    u8 m_00[0x34];
    AIAnimRef* anim;            // 0x34
    u8 m_38[0x60 - 0x38];
    void* m_60;                 // 0x60: while set, BeginUpdate extends the header's time
};

// SX2ActorAI (actor+0x178), the fields used here.
struct AIActorAI {
    u8 m_000[0x230];
    f32 m_230;                  // 0x230: below -0.01 the actor is on the ceiling (gameRimExeAI.cpp)
    u8 m_234[0x2B8 - 0x234];
    f32 m_2B8;                  // 0x2B8: up to 14 the actor counts as close in (FindWeapon)
    u8 m_2BC[0x41C - 0x2BC];
    AIActor* actor;             // 0x41C: the actor this AI drives
    u8 m_420[0x5D4 - 0x420];
    u32 m_5D4;                  // 0x5D4: 4 (engaged), 0x200 (dead), 0x80000 (aiming)
    u8 m_5D8[0x5F0 - 0x5D8];
#ifdef PON_PORT
    // The port: 0x000B65AB returns x87 (double there); an indirect call must use the
    // definition's type, or arm64 reads the result from the wrong register.
    x87 (*message)(s32 id, AIActorAI* ai, s32 a3);
#else
    f32 (*message)(s32 id, AIActorAI* ai, s32 a3);  // 0x5F0: 0x000B65AB (the actor's message handler)
#endif
    u8 m_5F4[0x660 - 0x5F4];
    AIActorAI* m_660;           // 0x660: the AI of the target it adopted
    u8 m_664[4];
    void* m_668;                // 0x668
    u8 m_66C[0x680 - 0x66C];
    void* m_680;                // 0x680/0x684: links of an AI chain
    void* m_684;
    u8 m_688[0x6C4 - 0x688];
    f32 m_6C4;                  // 0x6C4: closeness scale (IsClose)
    u8 m_6C8[0x6D4 - 0x6C8];
    AIAnimState* m_6D4;         // 0x6D4
    u8 m_6D8[0x754 - 0x6D8];
    Vec3 m_754;                 // 0x754: a second eye point (aim points lie between the two)
    Vec3 eye;                   // 0x760: eye point (line of sight)
    u8 m_76C[0x864 - 0x76C];
    AIFightAI* fightAI;         // 0x864
};
PON_OFFSET(AIActorAI, m_230, 0x230);
PON_OFFSET(AIActorAI, actor, 0x41C);
PON_OFFSET(AIActorAI, m_5D4, 0x5D4);
PON_OFFSET(AIActorAI, message, 0x5F0);
PON_OFFSET(AIActorAI, m_660, 0x660);
PON_OFFSET(AIActorAI, m_680, 0x680);
PON_OFFSET(AIActorAI, m_6D4, 0x6D4);
PON_OFFSET(AIActorAI, fightAI, 0x864);

struct AIWeaponStats {
    f32 m_00;                   // 0x00
    f32 minRange;               // 0x04: hit for certain within it
    f32 rangeSpan;              // 0x08: hit chance falls off over it
    f32 spread;                 // 0x0C
    f32 m_10;                   // 0x10
    f32 m_14;                   // 0x14: second spread
    u8 m_18[4];
    f32 m_1C;                   // 0x1C: the player's hit chance without a lock-on
    u8 m_20[4];
    f32 m_24;                   // 0x24
    f32 drift;                  // 0x28
    u8 m_2C[4];
    s32 clipSize;               // 0x30
    u8 m_34[0x50 - 0x34];
    f32 m_50;                   // 0x50
    f32 m_54;                   // 0x54
    u8 m_58[0xBC - 0x58];
    f32 m_BC;                   // 0xBC: above 5 counts as a long weapon (hypothesis: range)
    u8 m_C0[0xDC - 0xC0];
    s32 engageRange;            // 0xDC
    s32 range;                  // 0xE0
};
PON_OFFSET(AIWeaponStats, range, 0xE0);
PON_OFFSET(AIWeaponStats, clipSize, 0x30);
PON_OFFSET(AIWeaponStats, m_54, 0x54);
// A weapon's state (weapon actor +0x43C).
struct AIWeaponState {
    u8 m_000[0x9C];
    s16 clip;                   // 0x9C
    s16 reserve;                // 0x9E
    u8 m_0A0[0x118 - 0xA0];
    f32 m_118;                  // 0x118: the spread of the last shot
    u8 m_11C[0x128 - 0x11C];
    AIWeaponStats* stats;       // 0x128
};
PON_OFFSET(AIWeaponState, clip, 0x9C);
PON_OFFSET(AIWeaponState, stats, 0x128);

struct AIActorType {            // actor+0x144
    u8 m_00[0x28];
    s32 m_28;                   // 0x28: weapon class (0x13 tested)
    s32 m_2C;                   // 0x2C: class (compared between actors)
};

// A row of the actor's 4x4 matrix (+0x40: right, up, forward, position).
struct AIRow {
    f32 x, y, z, w;
};

// SX2Actor, the fields used here.
struct AIActor {
    u8 m_000[0x40];
    AIRow matrix[4];            // 0x040
    AIActor* next;              // 0x080: next actor in gamepointers' lists
    u8 m_084[0x88 - 0x84];
    u32 m_88;                   // 0x88: 4 (weapon), 0x400, 0x40000, 0x20000000 (reachable)
    u8 m_08C[0x90 - 0x8C];
    u32 m_90;                   // 0x90: bit 0 (AI_EnterState1)
    u8 m_094[0xA0 - 0x94];
    u32 m_A0;                   // 0xA0: control bits (walk, turn, speed...); bit 20 crouched
    u32 m_A4;                   // 0xA4
    f32 turnRate;               // 0xA8
    f32 turn;                   // 0xAC
    u32 combosLo;               // 0xB0: pad combos available (0-31)
    u32 combosHi;               // 0xB4: (32-63)
    u32 firedLo;                // 0xB8
    u32 firedHi;                // 0xBC
    u32 doneLo;                 // 0xC0
    u32 doneHi;                 // 0xC4
    u8 m_0C8[0xCC - 0xC8];
    Vec3 pos;                   // 0x0CC
    u8 m_0D8[0xFC - 0xD8];
    Vec3 m_FC;                  // 0x0FC: the point the camera must see
    u8 m_108[0x120 - 0x108];
    Vec3 m_120;                 // 0x120: fallback point for the line of sight
    f32 height;                 // 0x12C
    u8 m_130[0x144 - 0x130];
    AIActorType* typeInfo;      // 0x144
    s32 type;                   // 0x148: actor type (voice sets are per type)
    s32 id;                     // 0x14C
    u8 m_150[0x16C - 0x150];
    AIHeader* header;           // 0x16C
    u8 m_170[0x178 - 0x170];
    AIActorAI* ai;              // 0x178
    u8 m_17C[0x1A0 - 0x17C];
    AITeam* team;               // 0x1A0
    u8 m_1A4[0x1AC - 0x1A4];
    f32 m_1AC;                  // 0x1AC: passed to the route planner (hypothesis: radius)
    u8 m_1B0[0x3C0 - 0x1B0];
    f32 health;                 // 0x3C0
    u8 m_3C4[0x3E0 - 0x3C4];
    AILock* lock;               // 0x3E0: target-lock state (AnimEd\Camera.cpp)
    void* m_3E4;                // 0x3E4: cleared with the lock
    AIAimData* aim;             // 0x3E8: "aimdata"
    u8 m_3EC[0x3F4 - 0x3EC];
    AIActor* owner;             // 0x3F4: a weapon's owner
    u8 m_3F8[0x41C - 0x3F8];
    AIActor* weapon2;           // 0x41C: second weapon (used when +0x420 is empty)
    AIActor* weapon;            // 0x420: the weapon in hand
    u8 m_424[0x43C - 0x424];
    AIWeaponState* weaponState; // 0x43C (of a weapon actor)
    u8 m_440[0x44C - 0x440];
    f32 m_44C;                  // 0x44C: time aimed at this actor (up to 45, then 600)
    s32 m_450;                  // 0x450: 1 while aimed at
    u8 m_454[0x470 - 0x454];
    s32 m_470;                  // 0x470
    u8 m_474[0x498 - 0x474];
    u8 m_498;                   // 0x498: tested before using an actor (SX3Player.h; hypothesis: alive)
    u8 m_499[0x4A0 - 0x499];
    s32 voice;                  // 0x4A0: -1 until AI_Bark picks one
    s32 voiceSet;               // 0x4A4
    u8 m_4A8[4];
    u32 barkTime;               // 0x4AC: updates since the last bark of barkEvent
    u8 barkWaiting;             // 0x4B0
    u8 m_4B1[3];
    s32 barkEvent;              // 0x4B4
    AIActor* barkTarget;        // 0x4B8
    u8 m_4BC[0x4C8 - 0x4BC];
    u32 m_4C8;                  // 0x4C8: 1 seen by the camera, 4 hidden, 0x10, 0x40, 0x80
    u8 m_4CC[4];
    s32 m_4D0;                  // 0x4D0: updates since last seen

    bool IsCrouched_000AF095();                 // +0xA0 bit 20
    bool IsPlayer_000AF083();                   // this == gamepointers->playerActor
    bool HasGun_000AF374();                     // Actor_HasGun(this)
    void Action_000AF4C3(s32 id, f32 a2);
    f32 HeadHeight();                           // 0x000833B8
    f32 ChestHeight();                          // 0x000833DF
};
PON_OFFSET(AIActor, m_88, 0x88);
PON_OFFSET(AIActor, m_A0, 0xA0);
PON_OFFSET(AIActor, turn, 0xAC);
PON_OFFSET(AIActor, pos, 0xCC);
PON_OFFSET(AIActor, height, 0x12C);
PON_OFFSET(AIActor, m_1AC, 0x1AC);
PON_OFFSET(AIActor, aim, 0x3E8);
PON_OFFSET(AIActor, owner, 0x3F4);
PON_OFFSET(AIActor, typeInfo, 0x144);
PON_OFFSET(AIActor, header, 0x16C);
PON_OFFSET(AIActor, ai, 0x178);
PON_OFFSET(AIActor, weapon, 0x420);
PON_OFFSET(AIActor, weaponState, 0x43C);
PON_OFFSET(AIActor, voice, 0x4A0);
PON_OFFSET(AIActor, barkTime, 0x4AC);
PON_OFFSET(AIActor, barkTarget, 0x4B8);
PON_OFFSET(AIActor, m_4D0, 0x4D0);
PON_OFFSET(AIActor, m_FC, 0xFC);
PON_OFFSET(AIActor, doneHi, 0xC4);
PON_OFFSET(AIActor, m_470, 0x470);

// A square grid of 4-bit cells (two per byte, high nibble first).
struct AIGrid {
    u8* m_cells;                // 0x0
    u32 m_size;                 // 0x4: cells per side

    u8 Get(u32 x, u32 y);                       // 0x0008341B
};

// Nodes of 0x24 bytes with an optional object (navigation data, hypothesis).
struct AINode {
    u8 m_00[0x0E];
    u8 m_0E;                    // 0x0E: 0x20: the node has an object
    u8 m_0F[0x1F - 0x0F];
    s8 object;                  // 0x1F: index into AINodeSet::m_objects
    u8 m_20[0x24 - 0x20];
};
PON_SIZE(AINode, 0x24);
struct AINodeSet {
    u8 m_00[4];
    AINode* m_nodes;            // 0x04
    u8 m_08[0x94 - 0x08];
    void** m_objects;           // 0x94

    void* NodeObject(s32 i);                    // 0x00083459
};
PON_OFFSET(AINodeSet, m_objects, 0x94);

// A navigation polygon (FightTriangle.h's NavPoly).
struct AINavPoly {
    void* Find_000A0921(Vec3 point, s32 layer, s32 a3);
    s32 TestPath_000A1DDB(const Vec3* from, const Vec3* to, s32 layer, void* target);
};

// The AI group of all actors (0x002FBEA8; gameRimExeAI.cpp's g_nimLocks).
struct AIGroupAll {
    void Add_0009CE1E(AIActor* actor);
    AIBrain* Next_0009D177(AIBrain* after);     // the brains of the group in turn (NULL: first)
    void Fn_0009CBDB(s32 a, s32 b, s32 c);
    void RemoveHeader_0009D52B(AIHeader* h);
    void RemoveBrain_0009D42B(AIBrain* brain);
};
extern AIGroupAll g_aiGroup_002FBEA8;
PON_REF(0x002FBEA8, &g_aiGroup_002FBEA8);

// A record of common\misc\ReactDelayTimes.bin (0x10 bytes; SX2Game.cpp loads it):
// the range of updates an actor waits before barking the same event again.
struct AIReactDelay {
    u32 lo2, hi2;               // column 2 (alone)
    u32 lo3, hi3;               // column 3 (in a group)
};
PON_SIZE(AIReactDelay, 0x10);
extern AIReactDelay* g_reactDelayTimes;     // 0x002FBE2C (AIHeader.cpp)

extern GamePointers* g_gamePointers;
PON_REF(0x002EEC54, &g_gamePointers);
extern DebugSettings* g_debugSettings;
PON_REF(0x002EF594, &g_debugSettings);

// The original tests some pointers for NULL after code that already used
// them (the harness reaches those paths with lazily mapped memory); this
// keeps clang from dropping such tests.
#define AI_OPAQUE(p) __asm__("" : "+r"(p))

// Fields of the shared blocks that GamePointers.h does not name.
inline s32 AI_LevelTime() {             // gamepointers+0x6B0: the level clock in updates
    return *(s32*)((u8*)g_gamePointers + 0x6B0);
}
inline s32 AI_DebugF4() {               // debugsettings+0xF4: the player cannot be reached
    return *(s32*)((u8*)g_debugSettings + 0xF4);
}

x87 __thiscall Vec3_LengthSq_00056CF8(const Vec3* v);     // FightAI.cpp header helper
x87 AI_WrapDegrees_00017DEF(f32 degrees);                 // into -180..180, in ST0
Vec2* AI_FlatFacing_00022DA9(Vec2* out, AIActor* actor);  // the actor's facing in the XZ plane
bool __thiscall Vec3_IsZero_00059611(const Vec3* v);
x87 __thiscall AI_Vec3Length_00019E36(const Vec3* v);
x87 AI_RandomFloat_0004BE19(f32 scale, BOOL positive);     // SXCamera.cpp's Random_Float
// SX3Collide_Sweep (0x00047263) with all 13 words the callers here push.
SX3Collide* AI_Sweep_00047263(Vec3* start, Vec3* end, f32 radius, AITeam** team, s32 a5, s32 a6, SX3Collide* c,
                              s32 mask, s32 mask2, s32 a10, s32 a11, s32 a12, s32 a13);
// The debug draw hook (empty in this build) with the arguments pushed here.
void AI_DebugDraw_00023ECD(s32 kind, const Vec3* a, const Vec3* b, Vec3 size, s32 a5, s32 a6, f32 a7);
bool Route_000977F3(AITeam* team, Vec3* pos, f32 radius, s32 a4, s32* goal, s32 a6, u8* buffer, s32** goalOut,
                    AITeam* other);
bool RouteTo_000966E3(AITeam* team, struct AIPathEvent* event, Vec3* pos, u8* buffer, f32 a5, bool a6);
void RouteStart_000965E2(AIHeader* h, AITeam* team, u8* buffer);

// The current viewport's camera blender (+0x2AC): +0xDC set while a cut camera runs (hypothesis).
struct AIBlender {
    u8 m_00[0xA8];
    Vec3 m_A8;                  // 0xA8: the camera position (hypothesis)
    u8 m_B4[0xDC - 0xB4];
    u8 m_DC;
};
struct AICameraState {
    u8 m_000[0x2D4];
    s32 mode;                   // 0x2D4: 3 and 4 keep the player's hit chance at 0
};
struct AIViewport {
    u8 m_000[0x288];
    AICameraState* camera;      // 0x288
    u8 m_28C[0x2AC - 0x28C];
    AIBlender* blender;         // 0x2AC
    f32 m_2B0;                  // 0x2B0: this frame's time
};
PON_OFFSET(AIViewport, m_2B0, 0x2B0);
extern AIViewport* g_aiViewport_002EEC5C;
extern f32 g_aiFrameTime_002EECA4;
x87 __thiscall AI_EyeHeight_0002276B(AIActor* actor);   // 105 / 130 (crouched or not), in ST0
inline s32 AI_Debug31C() {              // debugsettings+0x31C
    return *(s32*)((u8*)g_debugSettings + 0x31C);
}
bool Actor_WeaponCheck_00049E2C(AIActor* actor);          // WeaponStats.cpp

x87 AI_Atan2_00027528(f32 y, f32 x);                       // in ST0 (radians)
void AI_Event_000A548B(AIActor* actor, s32 id, s32 delay, s32 a4, s32 a5, s32 a6, s32 a7);
x87 Grenade_GetStat14ByIndex(s32 index);                   // WeaponStats.cpp: blast radius, in ST0
bool Weapon_IsGrenade_000496D5(s32 type);                  // WeaponStats.cpp
AIActor* AI_NextPickup_000ABA5E(AIActor* after);           // the weapon pickups in turn (NULL: first)
// A cover node of the team (after `from`, flags 0x400).
struct AITeamEntry* AI_FindCover_000962E8(struct AITeamEntry* from, u32 flags, s32 team, s32 a4, bool a5);

// The player object (CSX3Player, SX3Player.h), the fields used here.
struct AIPlayerMark {
    u8 active;
    u8 m_1[3];
    s32 id;
};
struct AIPlayer {
    u8 m_000[8];
    s32 state;                  // 0x08: 3 hiding (hypothesis)
    u8 m_00C[0x124 - 0x0C];
    AIPlayerMark marks[15];     // 0x124
    u8 m_19C[0x1A0 - 0x19C];
    u8 m_1A0;                   // 0x1A0
    u8 m_1A1[0x1A8 - 0x1A1];
    s32 m_1A8;                  // 0x1A8
};
PON_OFFSET(AIPlayer, m_1A0, 0x1A0);
PON_OFFSET(AIPlayer, m_1A8, 0x1A8);
extern AIPlayer* g_aiPlayer_002CF220;

// A route record (0x3C bytes; its copy assignment is 0x00086BC6).
struct AIRouteRecord {
    u32 m_00, m_04, m_08, m_0C, m_10;
    u32 m_14;                   // bit fields (copied four times)
    u8 m_18;
    u8 m_19;
    u16 m_1A, m_1C, m_1E;
    u32 m_20;
    u32 m_24;                   // bit fields (copied twice)
    u32 m_28;
    u32 m_2C[3];
    u32 m_38;                   // bit fields (copied three times)

    AIRouteRecord& operator=(const AIRouteRecord& o);   // 0x00086BC6
};
PON_SIZE(AIRouteRecord, 0x3C);

// Data of AIHeader.cpp.
extern s32 g_aiNextGrenadeTime;     // 0x002D0818
extern f32 g_aiMeleeVortexInit;     // 0x002D0858
extern f32 g_aiMeleeVortex;         // 0x002D085C
extern f32 g_aiCloseDistance;       // 0x002D081C
extern f32 g_aiTurnScale;           // 0x002D0860
extern f32 g_aiWalkDistance;        // 0x002D0864
extern f32 g_aiRunDistance;         // 0x002D0868
extern f32 g_aiFatigueWalk;         // 0x002D086C
extern f32 g_aiFatigueRun;          // 0x002D0870
extern f32 g_aiFatigueRate;         // 0x002D0874
extern s16 g_aiTurnScheme;          // 0x002FBE3C
extern void* g_aiUpdateBrain;       // 0x002FBE34
extern f32 g_aiHeader318Default;    // 0x002D0814
extern f32 g_ai_2D0810;             // 0x002D0810
extern f32 g_aiThrowBack;           // 0x002D0878
extern u8 g_aiGrenadeCheckTarget;   // 0x002FBE3E
extern s32 g_aiThrowWait;           // 0x002D087C
extern f32 g_aiFleeLimit;           // 0x002D0880
extern f32 g_aiFleeSquadLoss;       // 0x002D0884
extern f32 g_aiFleeTargetLoss;      // 0x002D0888
extern f32 g_aiFleeOwnLoss;         // 0x002D088C
extern s32 g_aiFleeAlways;          // 0x002FBF5C
extern struct AITeamEntry* g_aiCoverNode;  // 0x002FBF98
extern f32 g_ai_2D0824, g_ai_2D0828, g_ai_2D0830, g_ai_2D0834, g_ai_2D0838;
extern f32 g_aiDefaultRange;        // 0x002D082C

// ---- other files ------------------------------------------------------------------------------
bool Actor_WeaponCheck_00049DAC(AIActor* actor);          // WeaponStats.cpp
bool Actor_HasCategory13Weapon_00049E0D(AIActor* actor);  // WeaponStats.cpp
x87 Stat_00021E6B(AIHeader* header, s32 row);             // a stat of the actor, in ST0
bool Reach_0009DD30(AIActor* a, AIActor* b, s32 range, s32 half);
bool Reach_0009DD9A(AIActor* a, AIActor* b, s32 range);

// ---- functions of AIHeader.cpp --------------------------------------------------------------
s32 AI_BarkColumn(AIActor* actor);                                       // 0x00082F37
s32 AI_BarkLine(AIActor* actor, s32 event);                             // 0x00082F8D
bool AI_BarkWaiting(AIActor* actor, s32 event);                          // 0x0008302D
bool AI_Bark(AIActor* actor, s32 event, AIActor* target, s32 a4, BOOL noWait);   // 0x0008309E
s32 AI_VoiceSetOfType(s32 type);                                         // 0x000831BF
s32 AI_VoiceCount(s32 voiceSet);                                         // 0x000831E2
s32 AI_PickVoice(AIActor* actor);                                        // 0x00083201
BOOL AI_GetVoicesOfType(s32 type, s32* voices, s32* count);              // 0x00083242
bool __thiscall Vec3_IsNear(const Vec3* a, const Vec3* b);               // 0x0008328E
f32 Vec3_CrossSignXZ(const Vec3* a, const Vec3* b);                      // 0x000832F9
Vec3* HeadingToDirXZ(Vec3* out, f32 degrees);                            // 0x0008333B
Vec2* HeadingToDir2(Vec2* out, f32 degrees);                             // 0x0008337E
x87 AI_ScaledStat(AIActor* actor);                                       // 0x00083485
void AI_ResetMeleeVortex();                                              // 0x000834BA
bool Actor_CanReach(AIActor* a, AIActor* b, s32 range, bool fallback);   // 0x00083602
x87 AI_ClipFill(AIActor* actor);                                         // 0x00085E40
bool AI_IsSquadFighter(AIHeader* h);                                     // 0x00086D8F
bool AI_Bark(AIActor* actor, s32 event, AIActor* target, s32 a4, BOOL noWait);
bool AI_CanReachActor(AIActor* from, AIActor* actor);                    // 0x0008364C
