// SX3AIOverlord.h - Matrix\Shared\AI\SX3AIOverlord.cpp (0x00097864-0x0009F522):
// the AI entities of RTTI (SX3AIEntity, SX3AICombatantBase, SX3AIBrain,
// SX3AIFactionController, SX3AIOverlord, SX3AISquad) and the overlord object
// 0x002FBEA8. Class names and the hierarchy come from RTTI; member names are
// descriptive unless a string gives them.
//
// SX2AI.h and AIHeader.h keep their own views of these classes (SX3AIBrain,
// AIBrain, SX3AIOverlord, AIGroupAll); this header is not to be included
// together with SX2AI.h. The actor and its "aiheader" are seen through this
// file's own views (OvlActor, OvlHeader).
#pragma once
#include <pon/pon.h>

#include "Matrix/Shared/AI/SX3NavMesh.h"
#include "Matrix/Shared/AI/SX3Scheduler.h"
#include "unknown/GamePointers.h"
#include "unknown/RimTrace.h"
#include "unknown/Vec3.h"

struct OvlActor;
struct OvlHeader;
class SX3AIEntity;
class SX3AIBrain;
class SX3AIFactionController;
class SX3AIOverlord;
class SX3AISquad;

// ---- the actor and its "aiheader" (fields used here) -----------------------------------------

struct OvlFightAI {             // actor AI +0x864 ("NEWFightAI", AnimEd\FightAI.cpp)
    u8 m_000[0x55];
    s8 evadeChance;             // 0x055: chance (percent) to evade (SX2AI.h: of a blast)
    u8 m_056[0x398 - 0x56];
    u32 lockedOptions;          // 0x398: brain option bits FightAI leaves alone (FightAI.md)
};
struct OvlActorAI {             // actor+0x178
    u8 m_000[0x864];
    OvlFightAI* fightAI;        // 0x864
};
struct OvlActorType {           // actor+0x144
    u8 flags;                   // 0x00
    u8 m_01[0x2C - 1];
    s32 cls;                    // 0x2C: actor class (weapon type for weapons)
};
struct OvlWeaponInfo {          // weapon actor +0x438
    u8 m_00[0x4C];
    f32 m_4C;                   // 0x4C, 0x50: the throw direction in XZ (hypothesis)
    f32 m_50;
};
struct OvlTeam {                // actor+0x1A0 (gameRimExeAI.md: the actor's zone)
    u8 m_00[4];
    s32 id;                     // 0x04
};
struct OvlActor {
    u8 m_000[0x88];
    u32 m_88;                   // 0x088: 4 (weapon not usable) ... (SX2AI.h)
    u8 m_08C[0xA0 - 0x8C];
    u32 control;                // 0x0A0: control bits (0x100000 set on narrow paths)
    u32 moveBits;               // 0x0A4: 1 back, 2 forward, 4 left, 8 right (hypothesis)
    u8 m_0A8[0xCC - 0xA8];
    Vec3 pos;                   // 0x0CC
    u8 m_0D8[0x144 - 0xD8];
    OvlActorType* type;         // 0x144
    u8 m_148[0x14C - 0x148];
    s32 m_14C;                  // 0x14C: handle (passed with scheduled events)
    u8 m_150[0x16C - 0x150];
    OvlHeader* header;          // 0x16C: "aiheader"
    u8 m_170[0x178 - 0x170];
    OvlActorAI* ai;             // 0x178
    u8 m_17C[0x1A0 - 0x17C];
    OvlTeam* team;              // 0x1A0
    u8 m_1A4[0x3F8 - 0x1A4];
    OvlActor* thrower;          // 0x3F8: who threw a grenade (hypothesis)
    u8 m_3FC[0x438 - 0x3FC];
    struct OvlWeaponInfo* weaponInfo;   // 0x438 (of a weapon actor)

    bool IsPlayer_000AF083();
    void Fn_000AF4C3(s32 a1, f32 a2);       // SX2Actor.cpp's range (hypothesis: plays an animation)
};
PON_OFFSET(OvlActor, header, 0x16C);
PON_OFFSET(OvlActor, thrower, 0x3F8);

struct OvlPathInfo {
    u8 m_00[0xC0];
    f32 m_C0;                   // 0xC0: below 151 the actor walks the path carefully (hypothesis)
};
struct OvlPath {                // header+0x2C8 (SX2AI.h: SX2AIPath)
    u8 m_00[0x38];
    OvlPathInfo* info;          // 0x38
};

// The 0x360-byte "aiheader" (actor+0x16C; SX2AI.h: SX2AIHeader).
struct OvlHeader {
    u8 m_000[0x5C];
    SX3AIBrain* brain;          // 0x05C
    OvlActor* actor;            // 0x060
    u8 m_064[0x90 - 0x64];
    s32 headMode;               // 0x090: head tracking mode (SX2AI.h)
    u8 m_094[0x1B4 - 0x94];
    OvlActor* target;           // 0x1B4
    u8 m_1B8[0x214 - 0x1B8];
    Vec3 goal;                  // 0x214: where the actor is going
    u8 m_220[0x270 - 0x220];
    s32 m_270;                  // 0x270: set by action 0x13
    u8 m_274[0x28C - 0x274];
    Vec3 m_28C;                 // 0x28C: a point flanking uses (hypothesis: the target's last position)
    u8 m_298[0x2AC - 0x298];
    u8* m_2AC;                  // 0x2AC: byte 1 bit 0x20 (hypothesis: a path node's flags)
    u8 m_2B0[0x2C8 - 0x2B0];
    OvlPath* path;              // 0x2C8
    u8 m_2CC[0x30C - 0x2CC];
    OvlActor* m_30C;            // 0x30C: the weapon pickup the actor goes for (AIHeader.h)
    OvlActor* grenade;          // 0x310: the grenade the actor reacts to
    u8 m_314;                   // 0x314
    u8 m_315;                   // 0x315: 0xD while avoiding a grenade (hypothesis)

    // AIHeader.cpp
    bool IsRecent(s32 frames);              // 0x00083751
    bool IsDead();                          // 0x00083AD0
    bool WeaponCheck();                     // 0x00083595
    Vec3* Backward(Vec3* out);              // 0x00083A70
    Vec3* Left(Vec3* out);                  // 0x00083AA0
    Vec3* GetPosition(Vec3* out);           // 0x0008444F
    Vec3 GetPositionV();                    // 0x0008444F (the same, as a Vec3 result)
    void GetPosition2(Vec3* out);           // 0x0008446F
    x87 YawTo_0002E030(const Vec3* p);      // header helper (WeaponScript.cpp's range)
    void Fn_00097839(Vec3* p);              // SX2AI.cpp's last function
    void MeleeOff(s32 unused);              // 0x0008790F
    void LookAtPoint(s32 mode, Vec3 point, s32 duration);  // 0x000889DD
    void SetTarget(OvlActor* target, bool force);   // 0x00087D92
    void UnloadWeapon(bool notify);         // 0x000834CB
    // SX2AI.cpp
    void OnSeenAttack(OvlHeader* other);    // 0x0008D745
    void SetPathNode(void* node);           // 0x0008DC29
    Vec3* FindCoverPoint(Vec3* out, s32 mode, void* hint, f32 radius, Vec3* from);  // 0x0008DE6F
};
PON_OFFSET(OvlHeader, brain, 0x5C);
PON_OFFSET(OvlHeader, target, 0x1B4);
PON_OFFSET(OvlHeader, path, 0x2C8);
PON_OFFSET(OvlHeader, m_315, 0x315);

// ---- SX3AIEntity -------------------------------------------------------------------------------

// Locks ("RIMLock" in a message): up to ten records of {bits, release
// conditions, originator task}. The bits of all records (without the top
// bit) are or-ed into `lockBits`; behaviours test lockBits | blocks.
class SX3AIEntity {
public:
    SX3AIEntity();                                  // 0x0009C25B
    virtual ~SX3AIEntity();                         // 0x00097864
    virtual void UpdateBlocks() = 0;                // slot 1: passes lockBits | blocks on

    void ResetLocks(bool noRemove);                 // 0x0009BD86
    bool HasLock(u32 bits, u32 release, SX3Task* owner);           // 0x0009BDE0
    void AddLock(u32 bits, u32 release, SX3Task* owner);           // 0x0009BE11
    void RemoveLock(u32 bits, SX3Task* owner, bool run, bool quiet);   // 0x0009BE69
    void ReleaseLocks(u32 release);                 // 0x0009BF82

    u8 m_04[4];
    u32 flags;                  // 0x08
    u32 lockBitsOf[10];         // 0x0C
    u32 lockReleaseOf[10];      // 0x34
    SX3Task* lockOwnerOf[10];   // 0x5C
    u32 lockBits;               // 0x84
    u32 lockRelease;            // 0x88
    u32 blocks;                 // 0x8C: lock bits passed down by the group
    s16 m_90;                   // 0x90: 0x200000 releases to skip
    s16 releasing;              // 0x92: ReleaseLocks is running
    s32 id;                     // 0x94: the AI's number (in messages)
};
PON_SIZE(SX3AIEntity, 0x98);
PON_OFFSET(SX3AIEntity, lockBits, 0x84);

// ---- SX3AICombatantBase ----------------------------------------------------------------------

// One opinion (0x28 bytes): what the combatant remembers of another actor.
struct SX3AIOpinion {
    OvlHeader* header;          // 0x00: the actor's header (key)
    Vec3 pos;                   // 0x04
    s32 time;                   // 0x10: level time it was last updated
    u8 m_14;                    // 0x14
    u8 m_15;                    // 0x15
    u8 m_16[0x1C - 0x16];
    s32 m_1C;                   // 0x1C
    s32 m_20;                   // 0x20: added to the relation
    f32 m_24;                   // 0x24: decays by 0.91 per update (below 2: 0)
};
PON_SIZE(SX3AIOpinion, 0x28);

struct SX3AIOpinions {
    SX3AIOpinion items[10];     // 0x000
    s8 count;                   // 0x190
    u8 m_191[3];
    class SX3AICombatantBase* owner;    // 0x194

    SX3AIOpinions();                                // 0x0009C3A7
    SX3AIOpinion* Find(OvlHeader* h);               // 0x0009C0DC
    bool Has(OvlHeader* h);                         // 0x0009C100
    void Remove(OvlHeader* h);                      // 0x0009C11E
    void RemoveOldest();                            // 0x0009C147
    s32 RelationTo(OvlHeader* h);                   // 0x0009C17F
    void Decay();                                   // 0x0009C1C1
    bool IsFamiliar(OvlHeader* h);                  // 0x0009C201
    void Add(OvlHeader* h, Vec3 pos, s32 kind, s32 time);  // 0x0009C457
    u8 Fn_0009C227(OvlHeader* h);                   // 0x0009C227
    void Clear();                                   // 0x0009C0B8
};
PON_SIZE(SX3AIOpinions, 0x198);

class SX3AICombatantBase : public SX3AIEntity {
public:
    SX3AICombatantBase();                           // 0x0009C5A1
    s32 faction;                // 0x098: row of the relation table (overlord +0x1444)
    SX3AIFactionController* group;  // 0x09C: the faction controller
    SX3AIOpinions opinions;     // 0x0A0
    u8 courageMax;              // 0x238: 40 at construction
    u8 courage;                 // 0x239: 60 at construction
    u8 m_23A[2];
};
PON_SIZE(SX3AICombatantBase, 0x23C);

// ---- SX3AIBrain --------------------------------------------------------------------------------

// A queued action (0x18 bytes; 14 at brain+0x340, the current one at +0x498).
struct SX3AIAction {
    u8 kind;                    // 0x00
    u8 flags;                   // 0x01: bits 0-1 3: given by a script
    u8 m_02[2];
    s32 arg;                    // 0x04
    s32 m_08;                   // 0x08
    Vec3 pos;                   // 0x0C
};
PON_SIZE(SX3AIAction, 0x18);

// A record of the brain's action history (0x20 bytes, 16 at +0x4C8).
struct SX3AIHistory {
    SX3AIAction action;         // 0x00
    u8 source;                  // 0x18: 0 queued, 2 the current action again
    u8 m_19[3];
    s32 time;                   // 0x1C: gamepointers+4 when queued
};
PON_SIZE(SX3AIHistory, 0x20);

class SX3AIBrain : public SX3AICombatantBase {
public:
    SX3AIBrain(OvlHeader* owner);                   // 0x00099861
    virtual void UpdateBlocks();                    // slot 1: 0x00023ECD (empty, shared)

    void SetSearch(s32 step, s32 time);             // 0x00097888
    void SetState(s32 state, s32 time);             // 0x000978C6
    void SetMode(s32 mode, s32 time);               // 0x000978F3
    void LeaveGroups();                             // 0x00097920
    void StopMove(bool keepPath, bool keepQueue, bool keepLock);    // 0x00097945
    bool GoalOnActor(OvlActor* actor);              // 0x000979FC
    void LockFightOptions(u32 bits);                // 0x00097A83
    void UpdateNavMask();                           // 0x00097AA5
    void SetMeleeNav(bool melee, bool warn);        // 0x00097B2A
    bool HasQueued(u32 kind);                       // 0x00097BA6
    void ClearQueue();                              // 0x00097BE4
    void CancelMove();                              // 0x00097C7D
    bool TargetKnown();                             // 0x00097CC6
    void Wait(s32 seconds);                         // 0x00097D02
    void RecordHistory(SX3AIAction* action, u8 source);  // 0x00097D26
    bool OnGrenade(OvlActor* grenade);              // 0x00097D67
    bool GrenadeDone();                             // 0x00097EE0
    bool IsReachable(Vec3* pos);                    // 0x00097F0C
    void Init();                                    // 0x00097FDF
    Vec3* Separate(Vec3* out, Vec3 dir);            // 0x00098029
    Vec3* FlankPoint(Vec3* out, SX3AIBrain* b, u8 right, u8 ahead);    // 0x000982F6
    bool CrowdedAhead();                            // 0x00098431
    bool CrowdedAt(Vec3 pos);                       // 0x000985AB
    Vec3* AvoidTeam(Vec3* out, Vec3 dir);           // 0x0009870A
    void AddPush(Vec3 v, s32 a4, s32 a5);           // 0x00098B5A
    u8 Ignores(OvlActor* a);                        // 0x00098BC5
    bool TargetVector(OvlHeader* h, Vec3* out);     // 0x00098C1E
    bool InTether(Vec3* pos, s32 mode, f32 margin); // 0x00098C7F
    void TetherToActor(OvlActor* actor, s32 radius);    // 0x00098E6A
    void TetherToVolume(void* volume);              // 0x00098EE1
    Vec3* ClampToTether(Vec3* out, Vec3* p);        // 0x00098F1A
    x87 DotBack(SX3AIBrain* b, Vec3 p);             // 0x00098FCA
    x87 DotLeft(SX3AIBrain* b, Vec3 p);             // 0x00099030
    s32 SetGoal(Vec3* pos, s32 mode, Vec3* out);    // 0x00099096
    bool CanReach(Vec3 pos);                        // 0x00099360
    void Enqueue(s32 kind, s32 arg, s32 a3, u8 a4, u8 a5, u8 front);  // 0x000993AA
    s32 CheckAction(SX3AIAction* a);                // 0x00099506
    x87 ActionHeading();                            // 0x000995FD
    bool IsBusy();                                  // 0x000996C9
    bool UpdateWait();                              // 0x00099754
    Vec3* FlankTowards(Vec3* out, SX3AIBrain* b, Vec3 dir, f32 dist);  // 0x000998CC
    bool MoveTo(Vec3 pos, s32 mode, OvlActor* target);  // 0x00099AEB
    void UpdateGoal(Vec3* pos, s32 mode);           // 0x00099E77
    void EnqueueAt(s32 kind, s32 arg, Vec3 pos, s32 a3, u8 a5);        // 0x00099FC7
    void EnqueueArg(s32 kind, s32 arg, s32 a3, u8 a5);                 // 0x0009A013
    void EnqueueArgFlag(s32 kind, s32 arg, s32 a3, u8 a5);             // 0x0009A053
    void EnqueueAtFlag(s32 kind, s32 arg, Vec3 pos, s32 a3, u8 a5);    // 0x0009A097
    void PushAt(s32 kind, s32 arg, Vec3* pos, s32 a3, u8 a5);          // 0x0009A0E7
    void PushArg(s32 kind, s32 arg, s32 a3, u8 a5);                    // 0x0009A12C
    bool UpdateGrenade();                           // 0x0009A16D
    bool AvoidBlast(OvlActor* source, s32 attacker);    // 0x0009A7EB
    void Event(s32 id, s32 a2, Vec3* pos, OvlActor* from);  // 0x0009AA64
    s32 StartAction(SX3AIAction* a);                // 0x0009AC0D
    void AddFlags_00017B23(u32 flags);              // header helpers (LevelScript files' ranges)
    void RemoveFlags_00019817(u32 flags);

    void SetFlags_000629AD(u32 mask);               // header helper (FlightFight.cpp's range)
    u8 Hates(SX3AIBrain* other);                    // 0x0009C2D5
    bool Knows(OvlHeader* h, s32 a2, s32 a3);       // 0x0009C34F
    u8 IsAlly(SX3AIBrain* other);                   // 0x0009C298

    u32 guard0;                 // 0x23C: 0x37373737
    u8 m_240[4];
    SX3NavMesh* navMesh;        // 0x244: the mesh the actor is on
    NavRoute route;             // 0x248
    u8 noNav;                   // 0x278: set: every point counts as reachable
    u8 m_279[3];
    SX3AISquad* squad;          // 0x27C
    OvlHeader* owner;           // 0x280: the header holding this brain
    u8 m_284[4];
    s32 stateTime;              // 0x288
    s32 modeTime;               // 0x28C
    s32 searchTime;             // 0x290
    s32 stateWait;              // 0x294
    s32 modeWait;               // 0x298
    s32 searchWait;             // 0x29C
    u8 m_2A0[0x2A8 - 0x2A0];
    s32 state;                  // 0x2A8
    s32 search;                 // 0x2AC
    s32 mode;                   // 0x2B0
    s32 prevSearch;             // 0x2B4
    u8 searchChanged;           // 0x2B8
    u8 m_2B9[3];
    s32 m_2BC;                  // 0x2BC: 60 at construction
    u8 m_2C0[0x2E0 - 0x2C0];
    f32 m_2E0;                  // 0x2E0: 30 at construction
    Vec3 push;                  // 0x2E4: AddPush (length at most 1)
    Vec3 crowd;                 // 0x2F0: pushes from other brains (Separate)
    u8 m_2FC[4];
    Vec3 separation;            // 0x300: the last direction Separate steered away
    Vec3 avoid;                 // 0x30C: smoothed team avoidance (AvoidTeam)
    s32 waitUntil;              // 0x318: level time (gamepointers+8, seconds)
    u8 waiting;                 // 0x31C
    u8 m_31D[3];
    u32 pad;                    // 0x320: virtual pad bits
    u8 m_324[0x330 - 0x324];
    u32 options;                // 0x330
    u8 m_334[0x338 - 0x334];
    u32 events;                 // 0x338: bit n: event n this update (9: pushed, AddPush)
    u8 moving;                  // 0x33C
    u8 m_33D;                   // 0x33D
    u8 m_33E;                   // 0x33E: set while a movement action may be cut short
    u8 m_33F;
    SX3AIAction queue[14];      // 0x340
    s32 queueTail;              // 0x490: next free slot
    s32 queueHead;              // 0x494: next action
    SX3AIAction current;        // 0x498
    s32 m_4B0;                  // 0x4B0
    Vec3 nextPos;               // 0x4B4: fields of the next action queued
    s32 nextArg;                // 0x4C0
    s32 nextFlags;              // 0x4C4
    SX3AIHistory history[16];   // 0x4C8
    s32 historyIndex;           // 0x6C8
    void* tetherVolume;         // 0x6CC: kind 2 ("tether")
    OvlActor* tetherActor;      // 0x6D0: kind 1
    s32 tetherTime;             // 0x6D4: level time the tether was set
    u16 tetherRadius;           // 0x6D8: kind 1
    u8 tetherKind;              // 0x6DA: 0 none, 1 an actor, 2 a volume
    u8 m_6DB[0x6E0 - 0x6DB];
    u32 guard1;                 // 0x6E0: 0x37373737
};
PON_OFFSET(SX3AIBrain, navMesh, 0x244);
PON_OFFSET(SX3AIBrain, route, 0x248);
PON_OFFSET(SX3AIBrain, squad, 0x27C);
PON_OFFSET(SX3AIBrain, options, 0x330);
PON_OFFSET(SX3AIBrain, queue, 0x340);
PON_OFFSET(SX3AIBrain, current, 0x498);
PON_OFFSET(SX3AIBrain, history, 0x4C8);
PON_SIZE(SX3AIBrain, 0x6E4);

// ---- SX3AIFactionController -------------------------------------------------------------------

class SX3AIFactionController : public SX3AIEntity {
public:
    SX3AIFactionController();                       // 0x0009CA9B
    virtual void UpdateBlocks();                    // 0x0009CAD5

    bool RemoveBrain(SX3AIBrain* brain);            // 0x0009C699

    s32 faction;                // 0x098
    s32 count;                  // 0x09C: brains
    SX3AIBrain* brains[64];     // 0x0A0
    SX3AISquad* squads[12];     // 0x1A0
};
PON_SIZE(SX3AIFactionController, 0x1D0);

// ---- SX3AISquad --------------------------------------------------------------------------------

class SX3AISquad : public SX3AICombatantBase {
public:
    virtual void UpdateBlocks();                    // 0x0009E347
    bool RemoveBrain(SX3AIBrain* brain);            // 0x0009DF3A

    u8 m_23C[4];
    SX3AIBrain* members[20];    // 0x240
    u8 m_290[4];
    SX3AIBrain* captain;        // 0x294
    s32 number;                 // 0x298
    s32 count;                  // 0x29C: members left
    s32 size;                   // 0x2A0: members
};

// ---- SX3AIOverlord -------------------------------------------------------------------------------

class SX3AIOverlord : public SX3AIEntity {
public:
    SX3AIOverlord();                                // 0x0009D53A
    virtual ~SX3AIOverlord();                       // 0x0009CB46
    virtual void UpdateBlocks();                    // 0x0009D1F7

    SX3AIBrain* NextBrain(SX3AIBrain* after);       // 0x0009D177

    u8 m_098[0xF4 - 0x98];
    SX3AIFactionController factions[10];    // 0x0F4
    SX3AISquad* squads[12];     // 0x1314
    SX3AIBrain* brains[64];     // 0x1344
    s16 relations[10][10];      // 0x1444: faction x faction
    SX3NavMesh* defaultMesh;    // 0x150C: 0x00303B08
    s32 m_1510;                 // 0x1510: 2000
};
PON_OFFSET(SX3AIOverlord, factions, 0xF4);
PON_OFFSET(SX3AIOverlord, relations, 0x1444);

extern SX3AIOverlord g_aiOverlord;
PON_REF(0x002FBEA8, &g_aiOverlord);

// ---- globals ---------------------------------------------------------------------------------------

extern GamePointers* g_gamePointers;
PON_REF(0x002EEC54, &g_gamePointers);
extern DebugSettings* g_debugSettings;
PON_REF(0x002EF594, &g_debugSettings);

inline s32 Ovl_LevelTime() {                // gamepointers+0x6B0: the level clock in updates
    return *(s32*)((u8*)g_gamePointers + 0x6B0);
}
inline s32 Ovl_Clock() {                    // gamepointers+0x4
    return *(s32*)((u8*)g_gamePointers + 0x4);
}
inline f32 Ovl_Seconds() {                  // gamepointers+0x8
    return *(f32*)((u8*)g_gamePointers + 0x8);
}
inline s32 Ovl_Debug(u32 off) {             // a word of the debug settings
    return *(s32*)((u8*)g_debugSettings + off);
}

// The original tests some pointers for NULL after code that already used
// them; this keeps clang from dropping such tests.
#define OVL_OPAQUE(p) __asm__("" : "+r"(p))
