// gameRimExeAI.h - CGameRimExeAI, the RIM command executor for actors ("AI"),
// and the views of game objects its command handlers use.
//
// File name: hypothesis after gameRimDialogLoader.cpp / CGameRimDialogLoader
// (Matrix\Shared\RIM). The class name comes from RTTI (.?AVCGameRimExeAI@@,
// vftable 0x002A0EE0, base CRimExecuteClass); handler names come from their
// RIM log messages where they have one, else from the command id.
//
// The game objects are seen through views named after this file (as
// WeaponStats.h does): the actor (SX2Actor; other partial layouts in
// Matrix/Shared/General/SX3Player.h and unknown/WeaponStats.h), its AI and the
// level data. Only the fields used here are named; names are descriptive.
#pragma once
#include <pon/pon.h>

#include "Matrix/Shared/RIM/RimTypes.h"
#include "unknown/GamePointers.h"
#include "unknown/Vec3.h"
#include "unknown/VectorMath.h"

// ---- RIM runtime (rimRunTime module) ------------------------------------------------
struct RimTrigger;

// A child of a group object (RimContext::children).
struct RimGroupChild {
    char name[0x20];      // printed with %s
    RimTrigger* trigger;  // 0x20
};
PON_OFFSET(RimGroupChild, trigger, 0x20);

// First argument of every handler: the object the running script belongs to
// (an actor's or marker's handle at 0x1C, or a trigger group with children).
// Its name is printed with %s, so it starts the object.
struct RimContext {
    char name[0x14];
    u16 numChildren;      // 0x14
    u8 m_16[0x1C - 0x16];
    s32 actorHandle;      // 0x1C: handle (SX2Actor +0x494) of the script's actor or marker
    s32 m_20;             // 0x20: index used by the runtime to pick the second argument
    RimGroupChild** children;  // 0x24
};
PON_OFFSET(RimContext, numChildren, 0x14);
PON_OFFSET(RimContext, actorHandle, 0x1C);
PON_OFFSET(RimContext, children, 0x24);

// A command handler: (instance, per-class object, command, result). The result
// is written as a RimParam (type 0 = int/bool, 2 = float).
typedef bool (*RimHandler)(RimContext* ctx, void* obj, RimCommand* cmd, RimParam* result);

// Base class (RTTI CRimExecuteClass, vftable 0x002A7304; code 0x0012B80D-0x0012B8DC,
// reconstructed in RimExecute.cpp).
class CRimExecuteClass {
public:
    CRimExecuteClass(const char* name);                    // 0x0012B80D: strcpy(m_name, name)
    virtual void Trace(s32 opcode);                        // slot 0: 0x0012B8C5: "Missing OpCode %d in ExecuteClass %s"
    virtual bool AllocFunctions();                         // slot 1: 0x0012B876 ("RimExecuteAllocFunctions")
    virtual bool FreeFunctions();                          // slot 2: 0x0012B854
    virtual bool SetFunction(s32 id, RimHandler handler);  // slot 3: 0x0012B8B2: m_functions[id] = handler
    virtual bool Initialise() = 0;                         // slot 4 (pure in the base)
    virtual bool RegisterFunctions() = 0;                  // slot 5 (pure in the base)
    // The handler of `id`; Trace(id) when it has none (RimExecute.cpp).
    RimHandler GetFunction(s32 id);                        // 0x0012B833

    s32 m_numFunctions;          // 0x04
    RimHandler* m_functions;     // 0x08
    char m_name[0x20];           // 0x0C (length not verified)
};
PON_OFFSET(CRimExecuteClass, m_numFunctions, 0x04);
PON_OFFSET(CRimExecuteClass, m_functions, 0x08);
PON_OFFSET(CRimExecuteClass, m_name, 0x0C);

class CGameRimExeAI : public CRimExecuteClass {
public:
    CGameRimExeAI();                                       // 0x00118AEC
    // Slot 4 is 0x000A8D8C (`return true`), one body shared (identical code
    // folding) by every CGameRimExe* class and other code; not in this file.
    virtual bool Initialise() { return true; }
    virtual bool RegisterFunctions();                      // 0x00120DCE
};

// ---- the RIM log ----------------------------------------------------------------------
// 0x0012B5F2: formats the message and RIMTRACEs it with the current script's
// name, frame and the game clock (or "(RIM unknown)").
void RimLog_0012B5F2(const char* format, ...);
// 0x0012B661: formats into a local buffer only (output compiled out).
void RimLogQuiet_0012B661(const char* format, ...);
// 0x0012B688: formats, then prefixes the script name and frame into a second
// local buffer (output compiled out).
void RimLogFrame_0012B688(const char* format, ...);

// ---- level data (GamePointers::m_13C) ---------------------------------------------------
struct RimTriggerLink {           // *RimTrigger::m_84
    u8 m_00[0x50];
    u8 m_flags50;                 // 0x50: bit 7 cleared by TeleportGroup
};
struct RimTriggerLinkInfo {       // returned by 0x000C089E
    u8 m_00[2];
    u8 m_flags02;                 // 0x02: bit 3 set by TeleportGroup
};
RimTriggerLinkInfo* TriggerLink_Info_000C089E(RimTriggerLink* link);

struct RimTrigger {               // 0x88 bytes
    u8 m_00[0x30];
    u32 m_flags30;                // 0x30: 0x2000000 "_TRIGrimflagged" (TeleportGroup), 0x20000000 -> 0x200
    s32 handle;                   // 0x34
    Vec3 pos;                     // 0x38
    u8 m_44[0x48 - 0x44];
    Vec3 dir;                     // 0x48: orientation (FindTriggerOrientation)
    f32 radius;                   // 0x54: command 0xFF keeps actors within it
    u8 m_58[0x66 - 0x58];
    u16 type;                     // 0x66: a zone's triggers are searched up to the first of type 0xC
    u8 m_68[0x84 - 0x68];
    RimTriggerLink** m_84;        // 0x84
};
PON_SIZE(RimTrigger, 0x88);
PON_OFFSET(RimTrigger, m_flags30, 0x30);
PON_OFFSET(RimTrigger, handle, 0x34);
PON_OFFSET(RimTrigger, m_84, 0x84);
PON_OFFSET(RimTrigger, pos, 0x38);
PON_OFFSET(RimTrigger, dir, 0x48);
PON_OFFSET(RimTrigger, type, 0x66);

struct RimPathNode {              // 0x3C bytes
    u8 m_00[0x20];
    s32 handle;                   // 0x20
    u8 m_24[0x3C - 0x24];
};
PON_SIZE(RimPathNode, 0x3C);

struct RimRimRef {                // 0x7C bytes: a script placed in a zone
    u8 m_00[0x4C];
    Vec3 pos;                     // 0x4C: where MOVETORIM walks to
    u8 m_58[0x5C - 0x58];
    Vec3 dir;                     // 0x5C: its orientation
    s32 handle;                   // 0x68
    u8 m_6C[0x7C - 0x6C];
};
PON_SIZE(RimRimRef, 0x7C);

// A zone of the level (0xF0 bytes; SX3Player.h's GamePointers13CTeam, whose
// +4 is compared with the actor's +0x1A0->+4: actors point at their zone).
struct RimZone {
    u32 m_00;
    u16 number;                   // 0x04 (SX3Player.h: GamePointers13CTeam::m_id)
    u8 m_06[0x34 - 0x06];
    s32 numTriggers;              // 0x34
    u8 m_38[0x54 - 0x38];
    s32 numPathNodes;             // 0x54
    u8 m_58[0x5C - 0x58];
    s32 numRims;                  // 0x5C
    u8 m_60[0x6C - 0x60];
    RimTrigger* triggers;         // 0x6C
    u8 m_70[0x84 - 0x70];
    RimPathNode* pathNodes;       // 0x84
    u8 m_88[0x98 - 0x88];
    RimRimRef* rims;              // 0x98
    u8 m_9C[0xF0 - 0x9C];
};
PON_SIZE(RimZone, 0xF0);
PON_OFFSET(RimZone, numTriggers, 0x34);
PON_OFFSET(RimZone, numPathNodes, 0x54);
PON_OFFSET(RimZone, numRims, 0x5C);
PON_OFFSET(RimZone, triggers, 0x6C);
PON_OFFSET(RimZone, pathNodes, 0x84);
PON_OFFSET(RimZone, rims, 0x98);

// Named markers of the level (0x94 bytes); "!P"/"!p" stands for the player.
// A spawn marker is followed by unnamed markers for the parts spawned with it.
struct RimMarker {
    Vec3 pos;                     // 0x00: spawn position
    Mat4 matrix;                  // 0x0C: spawn orientation (row 3 = position)
    u32 m_4C;
    u16 zone;                     // 0x50: zone number (SpawnAtActorPosition copies the target's +0x1A0->+4)
    u16 m_52;
    u32 m_flags54;                // 0x54: 4 = spawned
    s32 m_58;                     // 0x58: passed to the respawn (0x000B1E81)
    u8 m_5C[0x64 - 0x5C];
    u32 m_flags64;                // 0x64: 0x4000 = play action 0x4048 after spawning
    char name[0x14];              // 0x68
    s32 handle;                   // 0x7C
    u8 m_80[0x94 - 0x80];

    // Field-by-field copy (0x000AE1F8, other module).
    void Assign_000AE1F8(const RimMarker& src);
};
PON_SIZE(RimMarker, 0x94);
PON_OFFSET(RimMarker, matrix, 0x0C);
PON_OFFSET(RimMarker, zone, 0x50);
PON_OFFSET(RimMarker, m_flags54, 0x54);
PON_OFFSET(RimMarker, m_flags64, 0x64);
PON_OFFSET(RimMarker, name, 0x68);
PON_OFFSET(RimMarker, handle, 0x7C);

struct RimLevel {
    u8 m_00[0x4C];
    s32 numZones;                 // 0x4C
    u8 m_50[0x60 - 0x50];
    s32 numMarkers;               // 0x60
    u8 m_64[0x9C - 0x64];
    RimZone* zones;               // 0x9C
    u8 m_A0[0xB0 - 0xA0];
    RimMarker* markers;           // 0xB0
};
PON_OFFSET(RimLevel, numZones, 0x4C);
PON_OFFSET(RimLevel, numMarkers, 0x60);
PON_OFFSET(RimLevel, zones, 0x9C);
PON_OFFSET(RimLevel, markers, 0xB0);

inline RimLevel* Rim_Level() {
    return (RimLevel*)g_gamePointers->m_13C;
}

// Objects of the running script (RimHeader::m_locals): searched before the zones.
struct RimLocals {
    u8 m_00[0x3A];
    s16 numTriggers;              // 0x3A
    s16 numRims;                  // 0x3C
    u8 m_3E[0x5C - 0x3E];
    RimTrigger** triggers;        // 0x5C
    RimRimRef** rims;             // 0x60
};
PON_OFFSET(RimLocals, numTriggers, 0x3A);
PON_OFFSET(RimLocals, numRims, 0x3C);
PON_OFFSET(RimLocals, triggers, 0x5C);
PON_OFFSET(RimLocals, rims, 0x60);

// ---- the actor --------------------------------------------------------------------------
struct RimActor;

// Lock bookkeeping shared by actor AIs and the faction table: SetLock stores a
// lock in one of ten slots; RemoveLock clears it (in another module).
struct RimAIAgent;
struct RimLockSet {
    void SetLock_0009BE11(u32 lock, u32 breaks, void* originator);
    void RemoveLock_0009BE69(u32 lock, void* originator, u8 a3, u8 a4);
    bool HasLock_0009BDE0(u32 lock, s32 a2, void* originator);   // hypothesis (tested before removing)
    // The group at 0x002FBEA8 also iterates over AI agents (NULL: the first).
    RimAIAgent* NextAgent_0009D177(RimAIAgent* prev);
    struct RimSquad* FindSquad_0009CBA8(s32 id);
    struct RimSquad* GetOrCreateSquad_0009D393(s32 id, s32 a2);   // hypothesis ("Squad Creation failed")
    void ChangeFaction_0009DC69(RimAIAgent* agent, s32 faction);
};

// actor+0x16C->+0x5C: the actor's AI agent ("AI %i" in its messages).
struct RimActorBrain;

// agent+0x9C: finds an agent for SilentAlarm (hypothesis: the nearest enemy).
struct RimAIAgent9C {
    RimAIAgent* Find_0009C7CC(RimAIAgent* agent, s32 a, f32 b, s32 c);
};

// A squad of AI agents ("RIM SquadForceLeader", found by number through the
// group at 0x002FBEA8).
struct RimSquad {
    u8 m_000[0x23C];
    s32 maneuver;                 // 0x23C: non-zero while a maneuver runs (SquadIsInManeuver)
    u8 m_240[0x298 - 0x240];
    s32 number;                   // 0x298: printed as the squad number
    s32 m_29C;                    // 0x29C: returned by command 0x3D

    void SetLeader_0009DFCF(RimAIAgent* leader);
    RimAIAgent* GetLeader_0009DFDC();
    void BeginEntranceManeuver_0009E4B0(RimTrigger* trigger);
    void BeginManeuver_0009F399(s32 maneuver, Vec3 pos, s32 options, s32 a4);
    void EndManeuver_0009E3FC();
    bool Merge_0009EAF5(RimSquad* other);
    void Remove_0009DF3A(RimAIAgent* agent);
    void Add_0009E9E9(RimAIAgent* agent);
};
PON_OFFSET(RimSquad, m_29C, 0x29C);

// agent+0xA0: what the AI remembers ("RIM Reset AI Memory").
struct RimAIMemory {
    u8 m_00[1];
    void Reset_0009C0B8();
};

struct RimAIAgent : RimLockSet {
    u8 m_000[0x08];
    u32 m_flags08;                // 0x08: 0x20 counted by command 0x0C state 7
    u8 m_00C[0x84 - 0x0C];
    u32 m_84;                     // 0x84: with +0x8C, the bits command 0x39 tests
    u8 m_088[0x8C - 0x88];
    u32 m_8C;                     // 0x8C
    u8 m_090[0x98 - 0x90];
    s32 m_98;                     // 0x98: passed when a squad is created (SX3Player.h: faction index)
    RimAIAgent9C* m_9C;           // 0x9C
    RimAIMemory memory;           // 0xA0
    u8 m_0A1[0x240 - 0xA1];
    u32 m_flags240;               // 0x240: bit 0: reached its destination (cleared when read)
    u8 m_244[0x278 - 0x244];
    u8 m_278;                     // 0x278: set by command 0x3E (params[0] == 0)
    u8 m_279[0x27C - 0x279];
    struct RimSquad* squad;       // 0x27C: the squad the agent is in
    RimActorBrain* brain;         // 0x280: back pointer (brain->agent == this)
    f32 hideTime;                 // 0x284: random time from the brain's hide node limits
    u8 m_288[0x2A8 - 0x288];
    s32 mode;                     // 0x2A8: 1 / 3 are reset to normal by AIReturnToNormalMode
    u8 m_2AC[0x2DC - 0x2AC];
    s32 weaponPickupPercent;      // 0x2DC: "SetWeaponPickupPercent"
    u8 m_2E0[0x33C - 0x2E0];
    u8 m_33C;                     // 0x33C: counted by command 0x0C state 6
    u8 m_33D[0x6CC - 0x33D];
    void* tetherTrigger;          // 0x6CC-0x6DA: tether state, cleared by "Breaking Tether"; 0x6CC is
    s32 tether6D0;                //   compared with a trigger (IsTetheredToTrigger)
    u8 m_6D4[0x6DA - 0x6D4];
    u8 tether6DA;

    void ClearActionQueue_00097BE4();
    void CancelMovement_00097C7D();
    // Queues AI command `type` (1 target, 9 turn to, 0xB turn by, 0xC face
    // actor, 0x1D/0x1E animation actions, ...).
    void Enqueue_0009A013(s32 type, s32 a, s32 b, s32 c);
    // Queues a command with a position (4 move to, 7 move to actor, 0xA face
    // a point); ret 0x1C.
    void EnqueueMove_00099FC7(s32 type, s32 a, Vec3 pos, s32 b, s32 c);
    // As Enqueue for a patrol loop ("RIM Enqueue Command, patrol loop").
    void EnqueuePatrol_0009A053(s32 type, s32 a, s32 b, s32 c);
    void EnqueueAt_00099AEB(Vec3 pos, s32 type, s32 a);
    void Fn_00097945(s32 a, s32 b, s32 c);
    void Fn_000629AD(s32 a);
    void SetMode_000978C6(s32 mode, s32 a2);
    // Relation to another agent (SX3Player.h: hostile, hypothesis).
    bool IsHostile_0009C2D5(RimAIAgent* other);
    // Tethers ("Tethered actor %s (%i) to actor %i with %i radius" / "to Trigger").
    void TetherToActor_00098E6A(RimActor* target, s32 radius);
    void TetherToTrigger_00098EE1(RimTrigger* trigger);
    bool Fn_00098C7F(void* destination, s32 a, f32 b);
    // AI attributes ("Rim command SetAttribute"): set / clear.
    void SetAttribute_00017B23(s32 attribute);
    void ClearAttribute_00019817(s32 attribute);
};
PON_OFFSET(RimAIAgent, memory, 0xA0);
PON_OFFSET(RimAIAgent, m_84, 0x84);
PON_OFFSET(RimAIAgent, m_9C, 0x9C);
PON_OFFSET(RimAIAgent, brain, 0x280);
PON_OFFSET(RimAIAgent, hideTime, 0x284);
PON_OFFSET(RimAIAgent, squad, 0x27C);
PON_OFFSET(RimAIAgent, mode, 0x2A8);
PON_OFFSET(RimAIAgent, m_98, 0x98);
PON_OFFSET(RimAIAgent, m_33C, 0x33C);
PON_OFFSET(RimAIAgent, tetherTrigger, 0x6CC);
PON_OFFSET(RimAIAgent, tether6DA, 0x6DA);
PON_OFFSET(RimAIAgent, m_flags240, 0x240);

// The faction table (10 entries of 0x1D0 bytes at 0x002FBF9C).
struct RimFaction : RimLockSet {
    u8 m_000[0x1D0];
};
PON_SIZE(RimFaction, 0x1D0);

struct RimBrainSub64 {            // brain+0x64
    u8 m_00[0x2C];
    s32 m_2C;                     // 0x2C (brain +0x90): cleared by command 0x43
    void Fn_000849BF();           // NIM mode on
    void Fn_000849DF();           // NIM mode off
};
PON_SIZE(RimBrainSub64, 0x30);

struct RimActorBrain {            // actor+0x16C
    u8 m_000[0x5C];
    RimAIAgent* agent;            // 0x5C
    RimActor* actor;              // 0x60: the brain's actor
    RimBrainSub64 m_64;           // 0x64
    s32 m_94;                     // 0x94: cleared by command 0x43
    u8 m_098[0xAC - 0x98];
    s32 m_AC;                     // 0xAC: set by command 0x3F
    u32 m_flagsB0;                // 0xB0: 0x8000 on the player's brain while NIM mode or RIM player control is on
    u8 m_0B4[0xC8 - 0xB4];
    f32 m_C8;                     // 0xC8: |params[1] * 11.378| (command 0x3A)
    u8 m_0CC[0x188 - 0xCC];
    u8 useAmmo;                   // 0x188: "RIM UseAmmo" (WeaponStats.h: AI shooters use up special weapons only while set)
    u8 m_189[0x1B4 - 0x189];
    RimActor* m_1B4;              // 0x1B4: compared with the player's actor (hypothesis: the actor it targets)
    u8 m_1B8[0x1DC - 0x1B8];
    RimActor* lastDamagedBy;      // 0x1DC: "LastDamagedBy"
    u8 m_1E0[0x214 - 0x1E0];
    u8 m_214[0x270 - 0x214];      // 0x214: a destination checked when tethering (passed to 0x00098C7F)
    s32 motionLevel;              // 0x270: "RIM Set Motion Level"
    u8 m_274[0x2D4 - 0x274];
    u32 abilityFlags;             // 0x2D4: "SetAbilityFlag"
    u32 behaviorFlags;            // 0x2D8: "SetBehaviorFlag"
    u8 m_2DC[0x304 - 0x2DC];
    s32 hideMin;                  // 0x304: hide node time limits (-1: 0x276 / 0x4E2)
    s32 hideMax;                  // 0x308
    RimActor* m_30C;              // 0x30C: the weapon "Pickup A Weapon" goes for
    u8 m_310[0x314 - 0x310];
    s8 m_314;                     // 0x314: passed with +0x214
    u8 m_315[0x31C - 0x315];
    f32 meleeVortex;              // 0x31C: "RIM OverrideMeleeVortex"
    u8 m_320[0x324 - 0x320];
    s32 grenadeCount;             // 0x324: "GrenadeSetNumAndType" number (incremented by GrenadeThrowAtTarget)
    s32 grenadeType;              // 0x328: (WeaponStats.h: m_grenadeIndex)

    void Fn_00087D92(RimActor* target, s32 b);   // target NULL when stopping
    void Fn_00088A14(s32 a, s32 b, s32 c);
    void Fn_000897FC();           // leaves the hiding place (hypothesis, "Force Hide Exit")
    // Bit 9 of the AI flags of the brain's actor (+0x60): dead.
    bool IsDead_00083AD0();
    void Fn_00092583(s32 a);
    void Fn_000917D4(RimActor* actor, s32 a2);
    bool Fn_00083AE5();
    void Fn_0008D745(RimActorBrain* other);
    void Fn_000834CB(s32 a);
    bool HasLineOfSight_0008DB0C(RimActor* target);
    bool IsOnCeiling_00083571();
    bool IsHoldingWeapon_000835F1();
    RimActor* FindWeapon_00087547(s32 range);   // hypothesis ("Pickup A Weapon")
    // Melee on / off ("Setting AI %s (%i) melee value to %s").
    void MeleeOn_0008D271(s32 a);
    void MeleeOff_0008790F(s32 a);
    // Head tracking: mode 4 at an actor, 3 at a trigger, for `frames`.
    void HeadTrack_000889F9(s32 mode, void* target, s32 frames);
};
PON_OFFSET(RimActorBrain, agent, 0x5C);
PON_OFFSET(RimActorBrain, actor, 0x60);
PON_OFFSET(RimActorBrain, m_64, 0x64);
PON_OFFSET(RimActorBrain, m_94, 0x94);
PON_OFFSET(RimActorBrain, m_AC, 0xAC);
PON_OFFSET(RimActorBrain, m_flagsB0, 0xB0);
PON_OFFSET(RimActorBrain, m_C8, 0xC8);
PON_OFFSET(RimActorBrain, m_1B4, 0x1B4);
PON_OFFSET(RimActorBrain, motionLevel, 0x270);
PON_OFFSET(RimActorBrain, hideMin, 0x304);
PON_OFFSET(RimActorBrain, m_214, 0x214);
PON_OFFSET(RimActorBrain, m_314, 0x314);
PON_OFFSET(RimActorBrain, useAmmo, 0x188);
PON_OFFSET(RimActorBrain, lastDamagedBy, 0x1DC);
PON_OFFSET(RimActorBrain, meleeVortex, 0x31C);
PON_OFFSET(RimActorBrain, grenadeCount, 0x324);
PON_OFFSET(RimActorBrain, abilityFlags, 0x2D4);
PON_OFFSET(RimActorBrain, hideMax, 0x308);

struct RimAnimAction {            // RimAnimState::action
    u8 m_00[2];
    s16 id;                       // 0x02: compared with command 0x3B's argument
};

struct RimAnimMask {              // RimAnimDef::m_1C
    u8 m_00[8];
    u16 mask;                     // 0x08: secondary actions stop running ones that share a bit
};
struct RimAnimDef {               // RimAnimState::def
    u8 m_00[0x1C];
    RimAnimMask* m_1C;            // 0x1C
};

// A running animation action (ai+0x6D4 is the primary one; secondary ones
// follow through +0x208).
struct RimAnimState {
    u8 m_00[0x34];
    RimAnimAction* action;        // 0x34
    RimAnimDef* def;              // 0x38
    u8 m_3C[0x44 - 0x3C];
    u32 m_flags44;                // 0x44: bit params[1] set / cleared by command 0x95
    f32 m_48;                     // 0x48: set to 1 by the *Instant secondary actions
    u8 m_4C[0x50 - 0x4C];
    f32 m_50;                     // 0x50: set to 1 by the *Instant secondary actions
    f32 m_54;                     // 0x54: frame (SetAnimActionFrame)
    f32 m_58;                     // 0x58: frame
    u8 m_5C[0x208 - 0x5C];
    RimAnimState* next;           // 0x208
};
PON_OFFSET(RimAnimState, def, 0x38);
PON_OFFSET(RimAnimState, m_50, 0x50);
PON_OFFSET(RimAnimState, next, 0x208);

struct RimActorAI864 {            // ai+0x864: the "FightAI" (mood layers, health)
    // (fields below; 0x428 / 0x42C are cleared by command 0x93)
    // Mood layers: add (with a flag), remove (-1: all), find (-1: none).
    void AddMoodLayer_000615C2(s32 layer, s32 a2);
    void RemoveMoodLayer_0005FE0C(s32 layer);
    s32 FindMoodLayer_0005C9E2(s32 layer);
    bool Fn_0005DF94(s32 a);
    bool Fn_0005E6D0(struct RimActorAI* ai);
    bool Fn_0005E740(struct RimActorAI* ai);

    u8 m_00[0x10];
    u8 m_10[0x28 - 0x10];         // 0x10: sub-object tested for NULL by FocusPercent / HealthPercent
    s32 hpMax;                    // 0x28: "HpMax" (HealthPercent)
    u8 m_2C[0x202 - 0x2C];
    s16 m_202;                    // 0x202: truncated copy of brain +0xC8 (command 0x3A)
    u8 m_204[0x223 - 0x204];
    u8 motionLevel;               // 0x223: copy of the motion level (low byte)
    u8 m_224[0x3B0 - 0x224];
    u8 m_3B0;                     // 0x3B0: tested by command 0xF9
    u8 m_3B1[0x428 - 0x3B1];
    s32 m_428;                    // 0x428
    s32 m_42C;                    // 0x42C
    u8 m_430[0x440 - 0x430];
    u32 fightMessages;            // 0x440: SetFightMessage bits (+0x10000 variants)
};
PON_OFFSET(RimActorAI864, fightMessages, 0x440);
PON_OFFSET(RimActorAI864, m_428, 0x428);
PON_OFFSET(RimActorAI864, motionLevel, 0x223);

struct RimActorAI;
// ai+0x5F0: function pointer called by command 0x20 (returns a float in ST0).
#ifdef PON_PORT
// The port: 0x000B65AB returns x87 (double there); an indirect call must use the
// definition's type, or arm64 reads the result from the wrong register.
typedef x87 (*RimAIFunc5F0)(s32 a, RimActorAI* ai, s32 c);
#else
typedef f32 (*RimAIFunc5F0)(s32 a, RimActorAI* ai, s32 c);
#endif

struct RimActorAI {               // actor+0x178
    u8 m_000[0x70];
    Vec3 pos;                     // 0x70: compared with trigger positions (command 0xFF)
    u8 m_07C[0x1FC - 0x7C];
    Vec3 m_1FC;                   // 0x1FC: set to the promoting actor's position (CrittersHasPromotedAtRange)
    Vec3 m_208;                   // 0x208: cleared by a teleport (hypothesis: velocity)
    u8 m_214[0x23C - 0x214];
    union {                       // 0x23C: "TimeScaleActor" frames (logged as a float)
        s32 timeScaleFrames;
        f32 timeScaleFramesAsFloat;
    };
    f32 timeScale;                // 0x240
    u8 m_244[0x250 - 0x244];
    s32 m_250;                    // 0x250: not -1 while ragdolling (the failure message says so)
    u8 m_254[0x260 - 0x254];
    f32 m_260;                    // 0x260-0x26C: four values tested against 0 (0x00119135)
    f32 m_264;
    f32 m_268;
    f32 m_26C;
    u8 m_270[0x2A0 - 0x270];
    RimTrigger* m_2A0;            // 0x2A0: set by command 0x44
    u8 m_2A4[0x2B4 - 0x2A4];
    f32 shortStun;                // 0x2B4: "IsShortStunned" while > 0
    f32 stun;                     // 0x2B8: stunned while > 0 (IsStunned)
    u8 m_2BC[0x2E8 - 0x2BC];
    f32 m_2E8;                    // 0x2E8: height added to the teleported actor's +0xF4 (with 1.1)
    u8 m_2EC[0x340 - 0x2EC];
    Vec3 m_340;                   // 0x340: minus the trigger's orientation after a teleport
    u8 m_34C[0x35C - 0x34C];
    f32 m_35C;                    // 0x35C: set to the AI's height (+0x74) by command 0xB9
    u8 m_360[0x41C - 0x360];
    RimActor* actor;              // 0x41C: the AI's actor
    u8 m_420[0x5D4 - 0x420];
    u32 m_flags5D4;               // 0x5D4: 0x80 hiding, 0x100 in focus, 0x200 dead, 0x800 tested by
                                  //        0x00119135, 0x80000 cleared by PrepareForRim, 0x400000
                                  //        dying, 0x1000000 bullet dodging (CheckState tests any bits)
    u32 m_flags5D8;               // 0x5D8: bits 0x00FE4000 cleared when a detonator is used up (WeaponStats.h)
    u8 m_5DC[0x5F0 - 0x5DC];
    RimAIFunc5F0 m_5F0;           // 0x5F0
    u8 m_5F4[0x5F8 - 0x5F4];
    u32 m_flags5F8;               // 0x5F8: 4 set/cleared by command 0x64; tested by Kill
    u8 m_5FC[0x608 - 0x5FC];
    s32 m_608;                    // 0x608: set by command 0xFA
    u8 m_60C[0x660 - 0x60C];
    RimActorAI* m_660;            // 0x660: AI of the actor it targets (IsTargetingActor)
    RimActorAI* m_664;            // 0x664: set by command 0x56 to another actor's AI
    s32 m_668;                    // 0x668-0x670: cleared with 0x660/0x664 by ChangeFaction
    s32 m_66C;
    s32 m_670;
    u8 m_674[0x680 - 0x674];
    RimActorAI* master;           // 0x680: linked master AI (LinkWithSlave walks up these)
    RimActorAI* slave;            // 0x684: linked slave AI
    u8 m_688[0x6AC - 0x688];
    f32 m_6AC;                    // 0x6AC: -1 after a teleport
    u8 m_6B0[0x6D4 - 0x6B0];
    RimAnimState* m_animState;    // 0x6D4: set while an animation action runs
    u8 m_6D8[0x6E0 - 0x6D8];
    s32 m_6E0;                    // 0x6E0: cleared by SubtractHealth
    u8 m_6E4[0x864 - 0x6E4];
    RimActorAI864* m_864;         // 0x864
    s32 lastDamageType;           // 0x868: "LastDamageType"
    f32 lastDamage;               // 0x86C: compared with command 0x8A's amount

    void Fn_0006FA41();
    void Fn_00070A4C();
    void Fn_000772C9(s32 a);
    void Link_0006DC70(RimActorAI* slave, s32 a2);
    // Starts animation action `action` (0x000AC5C3 passes (action, -1, 1, flag));
    // returns its state.
    RimAnimState* SetAction_0008016C(s32 action, s32 a2, s32 a3, s32 a4);
    void StopAction_00071332(RimAnimState* state);   // hypothesis
    void Fn_00080A50();
    void Unlink_0006D51F();       // hypothesis: undoes the master / slave link
};
PON_OFFSET(RimActorAI, pos, 0x70);
PON_OFFSET(RimActorAI, m_208, 0x208);
PON_OFFSET(RimActorAI, m_5F0, 0x5F0);
PON_OFFSET(RimActorAI, m_flags5F8, 0x5F8);
PON_OFFSET(RimActorAI, stun, 0x2B8);
PON_OFFSET(RimActorAI, m_660, 0x660);
PON_OFFSET(RimActorAI, m_664, 0x664);
PON_OFFSET(RimActorAI, actor, 0x41C);
PON_OFFSET(RimActorAI, master, 0x680);
PON_OFFSET(RimActorAI, slave, 0x684);
PON_OFFSET(RimActorAI, timeScaleFrames, 0x23C);
PON_OFFSET(RimActorAI, timeScale, 0x240);
PON_OFFSET(RimActorAI, m_250, 0x250);
PON_OFFSET(RimActorAI, m_2A0, 0x2A0);
PON_OFFSET(RimActorAI, m_2E8, 0x2E8);
PON_OFFSET(RimActorAI, m_340, 0x340);
PON_OFFSET(RimActorAI, m_6AC, 0x6AC);
PON_OFFSET(RimActorAI, m_260, 0x260);
PON_OFFSET(RimActorAI, m_flags5D4, 0x5D4);
PON_OFFSET(RimActorAI, m_animState, 0x6D4);
PON_OFFSET(RimActorAI, m_864, 0x864);
PON_OFFSET(RimActorAI, lastDamageType, 0x868);

struct RimActorClass {            // actor+0x144: the actor's class description
    u8 m_00[4];
    char name[0x24];              // 0x04: printed with %s (length not verified)
    s32 category;                 // 0x28: 1 = prop (ShowProps; WeaponStats.h: m_category)
    s32 type;                     // 0x2C: 0x5F gets NIM idle action 0x30C2 (WeaponStats.h: weapon type)
    u8 m_30[0x44 - 0x30];
    s32 charType;                 // 0x44: low byte = character type (SetLock by character type)
    const char* m_48;             // 0x48: printed with %s
};
PON_OFFSET(RimActorClass, type, 0x2C);
PON_OFFSET(RimActorClass, name, 0x04);
PON_OFFSET(RimActorClass, charType, 0x44);
PON_OFFSET(RimActorClass, m_48, 0x48);

struct RimActor {
    u8 m_000[0x40];
    Mat4 m_matrix;                // 0x40: row 3 (0x70) is the position
    RimActor* next;               // 0x80: next actor in GamePointers' lists
    u8 m_084[0x88 - 0x84];
    u32 m_flags88;                // 0x88: bits 0x21 cleared when NIM mode is turned off; 0x4 excludes a held
                                  //       object; 0x40 god mode (command 0x1F)
    u32 m_flags8C;                // 0x8C: 0x400 set by ActorCrossFade
    u32 m_flags90;                // 0x90: 2 = damaged this frame (cleared when read)
    s32 m_094;                    // 0x94: -1 when removed (WeaponStats.h: dropped weapon)
    f32 m_098;                    // 0x98: -1 when removed
    u8 m_09C[0xA0 - 0x9C];
    u32 m_flagsA0;                // 0xA0: bits set / cleared by commands 0x47 / 0x46
    u8 m_0A4[0xCC - 0xA4];
    Vec3 pos;                     // 0xCC
    Vec3 m_0D8;                   // 0xD8: set to the position by a teleport (hypothesis: previous positions)
    u8 m_0E4[0xF0 - 0xE4];
    Vec3 m_0F0;                   // 0xF0
    Vec3 m_0FC;                   // 0xFC
    Vec3 m_108;                   // 0x108
    u8 m_114[0x120 - 0x114];
    Vec3 m_120;                   // 0x120: position used for distances (SX3Player.h); SpawnAtActorPosition
    u8 m_12C[0x138 - 0x12C];
    f32 fadeFrames;               // 0x138: ActorFade
    f32 fadeCurrent;              // 0x13C: set to the target at once when there are no frames
    f32 fadeTarget;               // 0x140: params[1] * 1.28, at least 127 -> 128
    RimActorClass* m_class;       // 0x144
    s32 type;                     // 0x148: compared with command arguments (held objects)
    s32 id;                       // 0x14C: printed as the actor's number
    u8 m_150[0x15C - 0x150];
    f32 m_15C;                    // 0x15C-0x160: set from integers by command 0xA2
    f32 m_160;
    u8 m_164[0x16C - 0x164];
    RimActorBrain* brain;         // 0x16C
    u8 m_170[0x178 - 0x170];
    RimActorAI* ai;               // 0x178
    u8 m_17C[0x1A0 - 0x17C];
    RimZone* zone;                // 0x1A0: zone of the trigger the actor was teleported to
    u8 m_1A4[0x3C0 - 0x1A4];
    f32 health;                   // 0x3C0: hit points ("HealthPercent" = health / HpMax)
    f32 m_3C4;                    // 0x3C4: set with the health by SetHealthPercent
    u8 m_3C8[0x3D0 - 0x3C8];
    f32 focus;                    // 0x3D0: "FocusPercent" = focus / focusMax * 100
    f32 focusMax;                 // 0x3D4
    u8 m_3D8[0x41C - 0x3D8];
    RimActor* m_41C;              // 0x41C: held objects (WeaponStats.h: left / right weapon)
    RimActor* m_420;              // 0x420
    u8 m_424[0x428 - 0x424];
    RimActor* m_428;              // 0x428-0x42C: pending objects (WeaponStats.h, hypothesis)
    RimActor* m_42C;
    u8 m_430[0x434 - 0x430];
    u8 m_434;                     // 0x434: set by DrawWeapon
    u8 m_435[0x43C - 0x435];
    struct RimWeaponFX* weaponFX; // 0x43C: a weapon's state (WeaponStats.h: WeaponFX)
    struct RimInventory* inventory;   // 0x440
    u8 m_444[0x448 - 0x444];
    s16 m_448;                    // 0x448-0x44A: set by command 0xCB
    s16 m_44A;
    u8 m_44C[0x468 - 0x44C];
    struct RimActor468* m_468;    // 0x468
    u8 m_46C[0x494 - 0x46C];
    s32 handle;                   // 0x494: the handle scripts use
    u8 active;                    // 0x498: tested before using an actor (SX3Player.h)
    u8 m_499[0x4A0 - 0x499];
    s32 voice;                    // 0x4A0: "RIM AssignVoice"
    u8 m_4A4[0x4A8 - 0x4A4];
    struct RimMelee* melee;       // 0x4A8: +0x1CC = number of enemies in melee
    u8 m_4AC[0x4C8 - 0x4AC];
    u32 miscFlags;                // 0x4C8: "SetActorMiscFlag" (0x20 refused; 0x8 detonates; 0x100 weapon decay
                                  //        override; 0x800 / 0x2000 commands 0xFD / 0xFE)
    u8 m_4CC[0x4D4 - 0x4CC];
    s32 m_4D4;                    // 0x4D4-0x4D8: command 0x9D tests whether either is set
    s32 m_4D8;
    u8 m_4DC[0x4E4 - 0x4DC];
    f32 soundDistanceScale;       // 0x4E4: RimSetSoundMinMaxDistanceMultiplier

    // Whether this is the player's actor (this == GamePointers::playerActor).
    bool IsPlayer_000AF083();
    void SubtractHealth_000B3F36(f32 amount);
    void SetHealth_000B4C89(f32 health);     // hypothesis ("AddHealth")
    void ResetFocusStun_000AF0D4();
    bool Fn_000B10D5();
};
PON_OFFSET(RimActor, m_matrix, 0x40);
PON_OFFSET(RimActor, next, 0x80);
PON_OFFSET(RimActor, pos, 0xCC);
PON_OFFSET(RimActor, m_0D8, 0xD8);
PON_OFFSET(RimActor, m_0F0, 0xF0);
PON_OFFSET(RimActor, m_0FC, 0xFC);
PON_OFFSET(RimActor, m_108, 0x108);
PON_OFFSET(RimActor, fadeFrames, 0x138);
PON_OFFSET(RimActor, m_flags8C, 0x8C);
PON_OFFSET(RimActor, zone, 0x1A0);
PON_OFFSET(RimActor, m_class, 0x144);
PON_OFFSET(RimActor, id, 0x14C);
PON_OFFSET(RimActor, brain, 0x16C);
PON_OFFSET(RimActor, ai, 0x178);
PON_OFFSET(RimActor, health, 0x3C0);
PON_OFFSET(RimActor, focus, 0x3D0);
PON_OFFSET(RimActor, m_41C, 0x41C);
PON_OFFSET(RimActor, m_468, 0x468);
PON_OFFSET(RimActor, handle, 0x494);
PON_OFFSET(RimActor, active, 0x498);
PON_OFFSET(RimActor, soundDistanceScale, 0x4E4);
PON_OFFSET(RimActor, m_15C, 0x15C);
PON_OFFSET(RimActor, m_434, 0x434);
PON_OFFSET(RimActor, m_4D4, 0x4D4);
PON_OFFSET(RimActor, voice, 0x4A0);
PON_OFFSET(RimActor, miscFlags, 0x4C8);
PON_OFFSET(RimActor, m_428, 0x428);
PON_OFFSET(RimActor, m_448, 0x448);
PON_OFFSET(RimActor, m_flags90, 0x90);
PON_OFFSET(RimActor, m_flagsA0, 0xA0);

// The actor's inventory (WeaponStats.h: WeaponInventory).
struct RimInventory {
    u8 m_00[0x28];
    s32 count;                    // 0x28: full at 3 (IsInventoryFull)
    RimActor* GetItem_0003B089(RimActor* owner, s32 index, s32 a3);
    void Remove_0003B4D0(RimActor* owner, RimActor* item, s32 a3, s32 a4, s32 a5);
};
PON_OFFSET(RimInventory, count, 0x28);

// A weapon's state (WeaponStats.h: WeaponFX, 0x17C bytes) and its stats record.
struct RimWeaponRecord {
    u8 m_00[0x30];
    s32 clipSize;                 // 0x30: ammo above it goes to the reserve
};
// Ribbon trail of a melee weapon ("RibbonFX", 0xE14 bytes, allocated on demand).
struct RimRibbonFX {
    s32 m_00;                     // set from RibbonEffect's parameters
    s32 m_04;
    s32 m_08;
    s32 m_0C;                     // -1: off
    s32 m_10;
};
struct RimWeaponFX {
    u8 m_000[0x9C];
    s16 ammo;                     // 0x9C
    s16 reserve;                  // 0x9E
    u8 m_0A0[0x128 - 0xA0];
    RimWeaponRecord* record;      // 0x128
    u8 m_12C[0x130 - 0x12C];
    RimRibbonFX* ribbon;          // 0x130
};
PON_OFFSET(RimWeaponFX, ribbon, 0x130);
PON_OFFSET(RimWeaponFX, ammo, 0x9C);
PON_OFFSET(RimWeaponFX, record, 0x128);

struct RimMelee {
    u8 m_000[0x1CC];
    s8 numEnemies;                // 0x1CC: "NumEnemiesInMelee"
};

struct RimActor468 {
    u8 m_00[0x40];
    s32 m_40;                     // 0x40: Kill releases links only while 0
    void Fn_000FCF5A();
};

// Length of a Vec3 (sqrt through 0x001F91A8), returned in ST0.
x87 __thiscall Vec3_Length_00019E36(const Vec3* v);
// Weapon types (WeaponStats.cpp).
bool Weapon_IsWeapon(s32 type);                                       // 0x0004996A
// The level's collision world (GamePointers::collisionWorld): forget an actor.
void __thiscall CollisionWorld_RemoveActor_000FC8A2(SXCollisionWorld* world, RimActor* actor);
// Respawns the actor of marker `from` at marker `to` (marker +0x58 values).
void* Level_Respawn_000B1E81(void* level, s32 from, s32 to);
// The script that turned NIM mode on (same declaration as SX2Game.cpp).
extern CRim* g_nimRim_0030F780;

// The camera objects of the viewport (0x002EEC5C; SX2Game.cpp's SX2Viewport).
struct RimCameraC4 {
    void Fn_000AA95C(RimActor* actor, s32 p0, s32 p1, Vec3 pos, f32 p2, f32 p3, s32 p4, f32 p5, s32 p7, s32 p6);
    void Fn_000AAA40(RimActor* actor, s32 p0, s32 p1);
};
struct RimCameraDC {
    void Fn_000AB2F4(RimActor* actor, s32 p0, s32 p1, Vec3 pos, f32 p2, f32 p3, s32 p4, s32 p5, f32 p6, s32 r,
                     f32 p8, f32 p9);
    void Fn_000AB657(RimActor* actor, s32 p0);
};
struct RimCameraSet {             // viewport+0x4BC
    u8 m_00[0xC4];
    RimCameraC4 m_C4;             // 0xC4
    u8 m_C5[0xDC - 0xC5];
    RimCameraDC m_DC;             // 0xDC
};
PON_OFFSET(RimCameraSet, m_C4, 0xC4);
PON_OFFSET(RimCameraSet, m_DC, 0xDC);
struct RimViewportCamera {        // viewport+0x234 (SXCamera.h: SXCamera, SetTarget)
    void SetTarget_0004B3BB(RimActor* actor);
};
struct RimViewport {
    u8 m_000[0x234];
    RimViewportCamera camera;     // 0x234
    u8 m_235[0x4BC - 0x235];
    RimCameraSet* cameras;        // 0x4BC
};
PON_OFFSET(RimViewport, camera, 0x234);
PON_OFFSET(RimViewport, cameras, 0x4BC);
extern RimViewport* g_viewport_002EEC5C;
// When set, the camera commands use *it instead of the script's actor.
extern RimActor** g_cameraActor_0030F7C0;
s32 Fn_0012D3C4(s32 a);
void Actor_Fn_000AFC62(RimActor* actor, s32 a, s32 b, bool c, s32 d);
void Actor_Fn_000ACE20(RimActor* actor, s32 a, s32 b);
void Hud_FlashHealthMeter_000F70E1(s32 slot, s32 a);
// The actor's detonator (hypothesis: "Cannot detonate with detonator").
RimActor* Actor_GetDetonator_000B4D13(RimActor* actor);
void Actor_Fn_000ABDDA(RimActor* actor, s32 a2, s32 a3);
// Script variables (Matrix\Scripts\ScriptObjects.cpp, allocation name
// "CScriptObjects"): the singleton (created on first use) and its slots.
class CScriptObjects {
public:
    static CScriptObjects* GetInstance_0001B49B();
    void SetFloat_0001B300(s32 slot, f32 value);
    f32 GetFloat_0001B32C(s32 slot);                    // returned in ST0
    void SaveActorPos_0001B1FF(RimActor* actor, s32 slot);
    void RestoreActorPos_0001B26D(RimActor* actor, s32 slot);
};
// Physics impulses on an actor ("ActorImpulse" / "BGImpulse"); the first
// returns a float in ST0 that the caller drops.
f32 Physics_ActorImpulse_0008CBAB(GamePointers* gp, RimActor* actor, f32 a, f32 b, Vec3 pos, s32 c, bool d,
                                  f32 e, f32 f, f32 g, bool h, bool i);
void Physics_BGImpulse_000C3740(GamePointers* gp, RimActor* actor, f32 a, f32 b, const Vec3* pos, f32 c, s32 d,
                                s32 e, s32 f);
// Line of sight between two actors; 0 when it is clear (the caller inverts it).
s32 Actor_LOSBlocked_00085879(RimActor* a, RimActor* b, s32 c);
// Critter commands ("CritterFollowBRPChain" / "CritterSetTargetBRP" /
// "CrittersSpawnFlockFromBRP" / "CrittersHasPromotedAtRange").
void Critters_SpawnFlock_000BF8B8(s32 flock, s32 b, s32 c, RimActor* actor, s32 e, f32 f, Vec3 pos);
u8 Critters_HasPromoted_000C0062(s32 flock, f32 range, RimMarker* marker);
void Actor_PurgeInventory_000AC248(RimActor* actor);
// Animation sequences on an actor ("RimPlaySequenceOnActor" / "RimStopSequenceOnActor").
void Actor_PlaySequence_000B3C83(RimActor* actor, s32 sequence);
void Actor_StopSequence_000B3D5A(RimActor* actor, s32 sequence);
// Creates the NP3 sound engine on first use (SX2Game.cpp: 0x002EA6D8); returns 1.
bool NP3_EnsureSoundEngine_00022E10();
// Whether a vector is (0, 0, 0) (other module, hypothesis).
bool __thiscall Vec3_IsZero_00059611(const Vec3* v);
void Critter_FollowBRPChain_000BEBEE(s32 a, RimActor* actor, s32 b, f32 c, s32 d);
void Critter_SetTargetBRP_000BEBC2(s32 a, RimActor* actor, s32 b, f32 c, bool d);
// The player's flag set CSX3Player::m_flags98 (SX3Player.h: Flags_0003A3E1).
void __thiscall PlayerFlags_Fn_0003A4A5(void* flags);   // "LockAllPlayerMoves"
void Actor_Fn_000B5780(RimActor* actor);                // after ShowProps
// Weapon drop variants of command 0x86 (other module).
void Actor_Fn_0015ED61(RimActor* actor);
void Actor_Fn_0015EAAA(RimActor* actor);
// Reports an actor without AI (actor number; called where the AI is missing).
void Rim_ReportNoAI_0009D13E(s32 actorId);
// Health meter `slot` (0-5) shows the actor (type, id); 0x000F64A2 hides it.
void Hud_AttachHealthMeter_000F64E2(s32 actorType, s32 actorId, s32 a3, s32 slot, s32 a5);
void Hud_DetachHealthMeter_000F64A2(s32 slot);

// Dialog manager (RTTI CDialogMan; Matrix\Shared\Dialog\DialogMan.cpp). The
// custom-line calls return FALSE on failure.
class CDialogMan {
public:
    static CDialogMan* GetInstance_00149747();
    BOOL ShoutCustom_00149FF9(RimActor* actor, s32 line);
    BOOL StifleCustom_00148FDE(RimActor* actor, s32 line);            // NULL: every actor
    BOOL ShoutCustom2D_0014A0B2(s32 line);
    BOOL StifleCustom2D_00149062(s32 line);
    BOOL IsShoutingCustom_001490D8(RimActor* actor, s32 line, s32* shouting);   // NULL: any actor
    BOOL IsShoutingCustom2D_00149182(s32 line, s32* shouting);
    BOOL ResetRepeatTimeoutGlobal_001486CB(s32 line);
    BOOL ResetRepeatTimeout_001488C6(s32 a, s32 b);
};

// CRT fabs (0x001F9F1B, config/symbols.tsv).
extern "C" double fabs(double x);

// Spawns the actor of a marker (other module).
RimActor* Actor_SpawnFromMarker_000B1ACD(RimMarker* marker, s32 a2);
// Attaches `part` to `actor` (other module); false when it fails ("Item not picked up").
bool Actor_Attach_000B64FA(RimActor* actor, RimActor* part, bool a3);
// Equips an inventory item of a type (WeaponStats.cpp: Actor_EquipFromInventory).
bool Actor_EquipFromInventory_00049CFC(RimActor* actor, s32 type);
void Actor_Fn_000B58D2(RimActor* actor, s32 a2);
void Fn_000BEB9B(s32 a, RimActor* actor, f32 b);
bool Actor_Fn_0012A113(RimActor* actor, RimTrigger* trigger);
// Draw a weapon item (DrawWeapon).
void Actor_Fn_000B4F02(RimActor* actor, RimActor* item, s32 a3);
void Actor_Fn_000B59FB(RimActor* actor, RimActor* item, s32 a3, s32 a4, s32 a5);
// Squared distance, returned unrounded (as declared in SX3Player.cpp).
x87 Vec3_DistanceSq_00017DC0(const Vec3* a, const Vec3* b);
// Set while RIMSPAWN spawns (restored afterwards).
extern u8 g_spawning_002EEC50;

// Next actor of the game's actor iteration (NULL: the first).
RimActor* Actor_Next_000ABA35(RimActor* actor);
// Random integer in [lo, hi] (hypothesis from its use for the hide time).
s32 RandomRange_0004BDF5(s32 lo, s32 hi);
// Called when NIM mode is turned off.
void Fn_00055425();
// Flags word; bit 0x20 is cleared when NIM mode is turned on.
extern u32 g_flags_002EED30;
// Lock set at 0x002FBEA8 (lock 0xFFFFF while NIM mode is on).
extern RimLockSet g_nimLocks_002FBEA8;

// SetAction (0x000AC5C3 -> 0x0008016C(action, -1, 1, flag)).
void Actor_SetAction_000AC5C3(RimActor* actor, s32 action, bool flag);
// Places the actor at a position (other module; flags unknown).
void Actor_SetPosition_000AC5DF(RimActor* actor, const Vec3* pos, s32 a3, s32 a4, s32 a5);
// Turns the actor to a heading in degrees (other module; flags unknown).
void Actor_SetHeading_000ACA6C(RimActor* actor, f32 degrees, s32 a3, s32 a4);
// Wraps an angle into [-180, 180] by steps of 360; returned in ST0.
x87 AngleWrap180_00017DEF(f32 degrees);
// Flags the object returned by 0x00054C97(0, 0, 0) (+0xEF = 1); called after
// the player is teleported.
void Fn_0005544B();

// Action names: 32 characters per action id (pointer at 0x002FBDB0; the
// empty string at 0x0027F6FF is also tested by one caller).
extern char (*g_actionNames_002FBDB0)[32];
extern const char g_emptyString_0027F6FF[];

// ---- helpers of this file ---------------------------------------------------------------
RimActor* Rim_FindActor(s32 handle, u8 includeInactive, u8 searchHeld);         // 0x00118B0A
RimMarker* Rim_FindMarker(s32 handle);                                           // 0x00118C29
RimTrigger* Rim_FindTrigger(s32 handle, RimZone** zone);                         // 0x00118C5F
RimPathNode* Rim_FindPathNode(s32 handle, RimZone** zone);                       // 0x00118D03
RimRimRef* Rim_FindRim(s32 handle, RimZone** zone);                              // 0x00118D72
Vec3 Rim_GetTriggerPos(s32 handle, RimZone** zone);                              // 0x00118E10
Vec3 Rim_GetTriggerDir(s32 handle, RimZone** zone);                              // 0x00118E53
void Rim_Teleport(RimActor* actor, s32 trigger, s32 unused);                     // 0x00118EA9
bool Rim_IsAIValueZero(RimActor* actor, s32 which);                              // 0x00119135
bool Rim_SetNIMMode(u8 on, u8 checkLock);                                        // 0x0011A571
void Rim_SetWeaponAmmo(RimActor* weapon, s32 count);                             // 0x0011D2E8
s32 Rim_NearerOf(const Vec3* a, const Vec3* b, const Vec3* c);                    // 0x0011E710
