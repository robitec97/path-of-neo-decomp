// SX3Player.h - CSX3Player, the game-side state of the player (one static
// instance, 0x002F3040, reached through g_pPlayer at 0x002CF220).
//
// File: Z:\M3\Code\Matrix\Shared\General\SX3Player.cpp (__FILE__ of the
// allocation in the constructor). Class name from the messages
// "CSX3Player::HandleCharacterDeath ..." and "SX3Player::SetPlayerByActor()";
// m_StoredPlayerActorID from "SX3Player::SetPlayerToStoredPlayer()
// m_StoredPlayerActorID == -1". Other member and method names are descriptive;
// interpretations marked "hypothesis" are unconfirmed.
#pragma once
#include <pon/pon.h>

#include "SU/SUList.h"
#include "unknown/GamePointers.h"
#include "unknown/Vec3.h"
#include "unknown/VectorMath.h"

// ---- random numbers (0x00047C56-0x00047CB1) ------------------------------------------
// Linear congruential generator (Numerical Recipes constants 1664525 /
// 1013904223) with its state in one word. Embedded in other objects (+0x70 of
// the objects of 0x000BC79E/0x000BF3B3), a global at 0x002D6CD0, or a local with
// a fixed seed. Name descriptive.
class SXRandom {
public:
    u32 m_seed;

    u32 Range(u32 lo, u32 hi);           // 0x00047C56: lo + (next >> 16) % (hi - lo)
    x87 FloatRange(f32 lo, f32 hi);      // 0x00047C7D: lo..hi, returned unrounded in ST0
};
PON_SIZE(SXRandom, 4);

// ---- external types, as far as this file uses them -------------------------------------
// 128 flag bits plus an "all set" byte (0x14 bytes, functions at 0x0003A3E1-0x0003A581).
class Flags_0003A3E1 {
public:
    u32 m_bits[4];
    bool m_all;          // IsSet() is true for every bit while set

    Flags_0003A3E1();                          // 0x0003A3E1 (config/symbols.d)
    void Set(s32 bit);                         // 0x0003A44F
    void Clear(s32 bit);                       // 0x0003A479
    bool IsSet(s32 bit);                       // 0x0003A4B6
    void ClearRange(s32 first, s32 last);      // 0x0003A561
    // The rest of the class (src/unknown/Flags128.cpp).
    u32* WordFor(s32 bit);                     // 0x0003A3F4: the word holding `bit`, NULL from 128 on
    s32 BitIndex(s32 bit);                     // 0x0003A425: `bit` within its word (does not use this)
    void ClearAll();                           // 0x0003A4A5
    void Merge(Flags_0003A3E1 other);          // 0x0003A515: ORs the bits in; takes `all` when it is set
    void Assign(Flags_0003A3E1 other);         // 0x0003A53D
};
PON_SIZE(Flags_0003A3E1, 0x14);

// Object at actor+0x16C->+0x5C; 0x0009C2D5 looks up a 10x10 table of s16 at
// 0x002FD2EC indexed by both objects' +0x98 (>= 300, or 0x0009C273 >= 300).
// Hypothesis: relationship between factions (true = hostile).
class ActorFaction_0009C2D5 {
public:
    bool CheckRelation(ActorFaction_0009C2D5* other);   // 0x0009C2D5
};

struct SX2ActorBrain {          // actor+0x16C
    u8 m_000[0x5C];
    ActorFaction_0009C2D5* m_faction;   // 0x5C
    u8 m_060[0x188 - 0x60];
    u8 m_188;
    u8 m_189[0x194 - 0x189];
    s32 m_194;                  // 0x194: a frame time compared with gamepointers+0x6B0 (CTargetLockCamera)
    u8 m_198[0x334 - 0x198];
    Vec3 m_334;                 // 0x334: set by CSpecialMoveCamLinkUp::End (AnimEd/Camera.cpp)
};
PON_OFFSET(SX2ActorBrain, m_faction, 0x5C);
PON_OFFSET(SX2ActorBrain, m_188, 0x188);

struct SX2ActorAI {             // actor+0x178
    u8 m_000[0x40];
    Mat4 m_040;                 // 0x040: placement (CAnimScriptEventCamera transforms by it)
    u8 m_080[0x214 - 0x80];
    Vec3 m_214;                 // 0x214: the flight camera follows this point
    u8 m_220[0x2D0 - 0x220];
    Vec3 m_2D0;                 // 0x2D0: point (in m_040's frame) the follow camera averages
    u8 m_2DC[0x340 - 0x2DC];
    f32 m_340;                  // 0x340/0x348: read as an x/z direction by CSpecialMoveCamLinkUp
    f32 m_344;
    f32 m_348;
    u8 m_34C[0x41C - 0x34C];
    SX2Actor* m_41C;            // 0x41C: CFollowCamera2 keeps its distance to this actor's position
    u8 m_420[0x5D4 - 0x420];
    u32 m_5D4;                  // flags: 0x100 tested by IsPlayerFlag5D5(), 0x400200 excludes from counts
    u8 m_5D8[0x5E0 - 0x5D8];
    u32 m_5E0;                  // 0x5E0: flag 0x40000000 makes CFollowCamera2 reset its eye goal
    u8 m_5E4[0x664 - 0x5E4];
    SX2ActorAI* m_664;          // 0x664: with flag 0x800, the follow camera only counts this AI's actor
    u8 m_668[0x680 - 0x668];
    SX2ActorAI* m_680;          // 0x680/0x684: links of an AI chain (0x0002E04A walks m_684)
    SX2ActorAI* m_684;
    u8 m_688[0x6D4 - 0x688];
    struct SX2ActorAI6D4* m_6D4;  // 0x6D4: +0x34 -> +2: an animation id (CSpecialMoveCamLinkUp)
    u8 m_6D8[0x754 - 0x6D8];
    Vec3 m_754;                 // 0x754: the flight camera's base point with gamepointers flag 0x10000
    Vec3 m_760;                 // 0x760: point the target-lock camera's goal moves to
    u8 m_76C[0x7F0 - 0x76C];
    Vec3 m_7F0;                 // 0x7F0: CFollowCamera2 measures the eye goal's distance to it (and to m_754, m_760)
};
PON_OFFSET(SX2ActorAI, m_5D4, 0x5D4);
PON_OFFSET(SX2ActorAI, m_5E0, 0x5E0);
PON_OFFSET(SX2ActorAI, m_7F0, 0x7F0);

struct SX2ActorTeam {           // actor+0x1A0
    u32 m_00;
    s32 m_id;                   // 0x04: compared between actors (hypothesis: team/faction id)
};

struct SX2Actor144 {            // actor+0x144 (AnimEd/Camera.cpp)
    u8 m_00[0x28];
    s32 m_28;
};

struct SX2Actor170 {            // actor+0x170 (AnimEd/Camera.cpp)
    u8 m_00[0x30];
    Vec3 m_30;
};

struct SX2ActorLockObj {        // SX2ActorLock::m_04 (AnimEd/Camera.cpp)
    u8 m_00[0x30];
    Vec3 m_30;                  // 0x30: CTargetLockCamera's target position
    u8 m_3C[4];
    Vec3 m_40;                  // 0x40: CSpecialMoveCamLinkUp's target position
};

struct SX2ActorLock {           // actor+0x3E0 (AnimEd/Camera.cpp)
    u8 m_00[4];
    SX2ActorLockObj* m_04;      // 0x04: locked object (when there is no actor)
    SX2Actor* m_08;             // 0x08: locked actor
    Vec3 m_0C;                  // 0x0C: aim point
    u8 m_18[0x6C - 0x18];
    SX2Actor* m_6C;             // 0x6C: locked actor of the target-lock camera (cleared by ~CTargetLockCamera)
    SX2ActorLockObj* m_70;      // 0x70: locked object of the target-lock camera
};

struct SX2ActorMoveSource {     // actor+0x438->+0x68
    u8 m_00[0x48];
    u32 m_48;
};

struct SX2ActorMove {           // actor+0x438
    u8 m_00[0x14];
    f32 m_speed;                // 0x14 (hypothesis)
    u32 m_18;
    u32 m_1C;
    u32 m_20;
    u32 m_24;
    u8 m_28[0x36 - 0x28];
    s16 m_36;                   // index into g_s16Table_002FD364
    f32 m_savedSpeed;           // 0x38: m_speed before CSX3Player slowed the actor down
    u8 m_3C[0x60 - 0x3C];
    u16 m_flags;                // 0x60: 4/8 slowed, 0x10 handled, 0x20
    u8 m_62[0x68 - 0x62];
    SX2ActorMoveSource* m_68;
};
PON_OFFSET(SX2ActorMove, m_speed, 0x14);
PON_OFFSET(SX2ActorMove, m_36, 0x36);
PON_OFFSET(SX2ActorMove, m_flags, 0x60);
PON_OFFSET(SX2ActorMove, m_68, 0x68);

// An actor ("SX2Actor", allocated in ActorSystem\SX2Actor.cpp; the player's
// actor is GamePointers::playerActor). Only the fields used here.
struct SX2Actor {
    u8 m_000[0x40];
    u8 m_040[0x20];             // 0x40: sub-object (0x00112280 is called on it)
    Vec3 m_dir;                 // 0x60
    u32 m_06C;
    Vec3 m_070;                 // 0x70
    u32 m_07C;
    SX2Actor* m_next;           // 0x80: next actor in GamePointers' lists
    u32 m_084;
    u32 m_flags88;              // 0x88
    u32 m_08C;
    u32 m_090;
    s32 m_094;
    f32 m_098;
    u8 m_09C[0xA0 - 0x9C];
    u32 m_flagsA0;              // 0xA0: 0x1040000 / 0x80000 tested by CTurretCam (AnimEd/Camera.cpp)
    u8 m_0A4[0xCC - 0xA4];
    Vec3 m_pos;                 // 0xCC
    u8 m_0D8[0xE4 - 0xD8];
    Vec3 m_0E4;                 // 0xE4
    u8 m_0F0[0xFC - 0xF0];
    Vec3 m_0FC;                 // 0x0FC: CFollowCamera2's fight focus looks at it (AnimEd/Camera.cpp)
    u8 m_108[0x120 - 0x108];
    Vec3 m_120;                 // 0x120: position used for distances
    u8 m_12C[0x144 - 0x12C];
    struct SX2Actor144* m_144;  // 0x144: its +0x28 is 10 for the actors the follow camera counts as enemies
    s32 m_type;                 // 0x148
    s32 m_id;                   // 0x14C: actor id (SetPlayerByActor)
    u8 m_150[0x16C - 0x150];
    SX2ActorBrain* m_brain;     // 0x16C
    struct SX2Actor170* m_170;  // 0x170: object whose +0x30 position CTurretCam follows
    u8 m_174[0x178 - 0x174];
    SX2ActorAI* m_ai;           // 0x178
    u8 m_17C[0x1A0 - 0x17C];
    SX2ActorTeam* m_team;       // 0x1A0
    u8 m_1A4[0x3D0 - 0x1A4];
    f32 m_3D0;
    f32 m_3D4;
    u8 m_3D8[0x3E0 - 0x3D8];
    struct SX2ActorLock* m_lock;  // 0x3E0: target-lock state (AnimEd/Camera.cpp clears it)
    SX2ActorLock* m_3E4;        // 0x3E4: cleared with m_lock by CTargetLockCamera::Release
    SX2ActorLock* m_3E8;        // 0x3E8: its +0x0C aim point is set by CSpecialMoveCamLinkUp
    u8 m_3EC[0x3F8 - 0x3EC];
    SX2Actor* m_3F8;            // 0x3F8: set to the player's actor
    u8 m_3FC[0x408 - 0x3FC];
    u32 m_408;                  // 0x408: when set, CFollowCamera2 probes the ground below the actor
    Vec3 m_40C;                 // 0x40C: direction CFollowCamera2 compares with its view (dot > 0)
    u8 m_418[0x41C - 0x418];
    SX2Actor* m_41C;            // 0x41C/0x420: actors whose m_3E8 aim CSpecialMoveCamLinkUp updates
    SX2Actor* m_420;
    u8 m_424[0x438 - 0x424];
    SX2ActorMove* m_move;       // 0x438
    u8 m_43C[0x46C - 0x43C];
    s32 m_46C;
    u8 m_470[0x498 - 0x470];
    bool m_498;                 // 0x498: tested before using an actor (hypothesis: alive/active)
    u8 m_499[0x4C8 - 0x499];
    u32 m_flags4C8;             // 0x4C8
};
PON_OFFSET(SX2Actor, m_dir, 0x60);
PON_OFFSET(SX2Actor, m_next, 0x80);
PON_OFFSET(SX2Actor, m_flags88, 0x88);
PON_OFFSET(SX2Actor, m_pos, 0xCC);
PON_OFFSET(SX2Actor, m_120, 0x120);
PON_OFFSET(SX2Actor, m_id, 0x14C);
PON_OFFSET(SX2Actor, m_brain, 0x16C);
PON_OFFSET(SX2Actor, m_team, 0x1A0);
PON_OFFSET(SX2Actor, m_3F8, 0x3F8);
PON_OFFSET(SX2Actor, m_40C, 0x40C);
PON_OFFSET(SX2Actor, m_move, 0x438);
PON_OFFSET(SX2Actor, m_498, 0x498);
PON_OFFSET(SX2Actor, m_flags4C8, 0x4C8);

// GamePointers::m_13C (level data, hypothesis): teams and a spawn position.
struct GamePointers13CTeam {
    u32 m_00;
    s32 m_id;                   // 0x04: compared with SX2ActorTeam::m_id
    u8 m_08[0xF0 - 0x08];
};
PON_SIZE(GamePointers13CTeam, 0xF0);

struct GamePointers13C {
    u8 m_00[0x4C];
    s32 m_teamCount;            // 0x4C
    u8 m_50[0x68 - 0x50];
    Vec3 m_68;                  // 0x68: where the player's items are created
    u8 m_74[0x9C - 0x74];
    GamePointers13CTeam* m_teams;  // 0x9C
    struct CamPath* m_camPaths;    // 0xA0: camera paths of 0xE0 bytes (AnimEd/Camera.h; CFlightCam::Start)
};
PON_OFFSET(GamePointers13C, m_teamCount, 0x4C);
PON_OFFSET(GamePointers13C, m_68, 0x68);
PON_OFFSET(GamePointers13C, m_teams, 0x9C);

// The player's inventory ("Inventory", 0x34 bytes; functions in another file).
class Inventory_0003B26F {
public:
    u8 m_00[0x34];

    bool Init();                                     // 0x0003B26F
    void Add(SX2Actor* owner, SX2Actor* item);       // 0x0003B3B4
};
PON_SIZE(Inventory_0003B26F, 0x34);

// Block at CSX3Player+0xD4 (0x78 bytes, allocated by the constructor), copied
// field by field by SetStoredData(). Field meanings unknown.
struct SX3PlayerData {
    s32 m_00;
    s32 m_04;
    s32 m_08;
    Vec3 m_0C;
    Mat4 m_18;                      // assigned with Mat4::operator= (0x001101ED)
    f32 m_58;
    f32 m_5C;
    f32 m_60;
    f32 m_64;
    s32 m_68;
    s32 m_6C;
    s32 m_70;
    f32 m_74;
};
PON_SIZE(SX3PlayerData, 0x78);

// Record of the list at CSX3Player+0xDC: added by script functions
// (0x001241FC/0x00124231/0x00124267 add kinds 0, 1, 2 with an id and a value),
// marked done by id (0x0012429C) and queried by id (0x00124C52). Hypothesis:
// mission goals. Constructor 0x0003DBA4 and empty destructor in another file.
struct SX3PlayerGoal {
    s32 m_kind;      // 0x00: -1
    bool m_done;     // 0x04
    s32 m_08;
    s32 m_id;        // 0x0C: -1
    s32 m_value;     // 0x10: -1

    SX3PlayerGoal();     // 0x0003DBA4 (config/symbols.d)
    ~SX3PlayerGoal();    // empty, out of line (folded into 0x00023ECD)
};
PON_SIZE(SX3PlayerGoal, 0x14);

// Nodes of SUList<SX3PlayerGoal> have a constructor and a destructor, so MSVC
// allocates and frees their arrays through the CRT iterators and the node's
// compiler-generated "vector deleting destructor" (0x00048ED4).
typedef SUListNode<SX3PlayerGoal> SX3PlayerGoalNode;
PON_SIZE(SX3PlayerGoalNode, 0x1C);
// The node's implicit constructor (0x00048675, defined in SX3Player.cpp) and
// destructor (0x001604AE: `jmp` to the payload's empty destructor), as plain
// functions because MSVC passes them to the CRT iterators.
void* __thiscall SX3PlayerGoalNode_Ctor(void* node);  // 0x00048675
void __thiscall SX3PlayerGoalNode_Dtor(void* node);   // 0x001604AE
void* __thiscall SX3PlayerGoalNode_VectorDeletingDtor(SX3PlayerGoalNode* nodes, u32 flags);  // 0x00048ED4

template <>
inline SX3PlayerGoalNode* SUList_NewNodes<SX3PlayerGoalNode>(int count) {
    s32* block = (s32*)operator new(count * sizeof(SX3PlayerGoalNode) + 4, SULIST_FILE, 111);
    if (block == NULL)
        return NULL;
    *block = count;
    SU_EhVectorConstructorIterator(block + 1, sizeof(SX3PlayerGoalNode), count,
                                   (SUVectorCtor)SX3PlayerGoalNode_Ctor, SX3PlayerGoalNode_Dtor);
    return (SX3PlayerGoalNode*)(block + 1);
}
template <>
inline void SUList_DeleteNodes<SX3PlayerGoalNode>(SX3PlayerGoalNode* nodes) {
    SX3PlayerGoalNode_VectorDeletingDtor(nodes, 3);
}

// The list at CSX3Player+0xFC; nothing in this file uses its nodes (payload
// unknown, trivially destructible).
struct SX3PlayerFCItem {
    u32 m_00;
};

// Out-of-line instances emitted by this file (defined in SX3Player.cpp).
template <> SUList<SX3PlayerGoal>::~SUList();                                     // 0x00049049
template <> void SUList<SX3PlayerGoal>::Clear();                                  // 0x000490B8
template <> void SUList<SX3PlayerGoal>::AllocNodes(SX3PlayerGoalNode** out, s32 count);  // 0x00048F1F
template <> void SUList<SX3PlayerGoal>::AddBlock(s32 count);                      // 0x0004912B
template <> SX3PlayerGoalNode* SUList<SX3PlayerGoal>::GetFreeNode();              // 0x00049274
template <> SX3PlayerGoalNode* SUList<SX3PlayerGoal>::Iterator::Insert();         // 0x000492B7
template <> void SUList<SX3PlayerGoal>::ReleaseAll();                             // 0x00138B45 (another file)
template <> SUList<SX3PlayerFCItem>::~SUList();                                   // 0x00048606
template <> void SUList<SX3PlayerFCItem>::Clear();                                // 0x0004862D

// ---- CSX3Player ----------------------------------------------------------------------
class CSX3Player {
public:
    CSX3Player();                                       // 0x000491E5
    ~CSX3Player();                                      // 0x00049070

    // flags at 0x98 (hypothesis: unlocks; see IsUnlockAhead) and 0xC0
    void SetFlag98(s32 bit);                            // 0x00047D62
    void ClearFlag98(s32 bit);                          // 0x00047D6D
    bool IsFlag98Set(s32 bit);                          // 0x00047D78
    void SetFlagC0(s32 bit);                            // 0x00047DC5
    void ClearFlagC0(s32 bit);                          // 0x00047DD0
    bool IsFlagC0Set(s32 bit);                          // 0x00047DDB
    void SetFlag94(s32 bit, bool on);                   // 0x00047D83 (bits numbered from 32)
    bool IsFlag94Set(s32 bit);                          // 0x00047DAB
    bool IsBit24Set(s32 bit);                           // 0x00048233
    void SetBit24(s32 bit);                             // 0x00048247
    bool IsBit28Set(s32 bit);                           // 0x00048258
    void SetBit28(s32 bit);                             // 0x0004826C
    void SetFlags74(u32 mask, bool on);                 // 0x0004827D

    void UpdateFlag24ForLevel();                        // 0x00047CB2
    void RecordPlayerKill();                            // 0x00047D02
    s32 TimeSince34();                                  // 0x00047D17
    s32 TimeSince38();                                  // 0x00047D23
    void SetPlayerByActor(SX2Actor* actor);             // 0x00047D2F
    bool IsState3Or4();                                 // 0x00047DE6
    bool IsFlag74Or94Set();                             // 0x00047DF9
    bool IsActor8C(SX2Actor* actor);                    // 0x00047E11
    void SetPoint7C(const Vec3* point);                 // 0x00047E2A
    void TurnActorToPoint7C(SX2Actor* actor);           // 0x00047E57
    void DeflectActor(SX2Actor* actor);                 // 0x00047F4D
    void StopActorNear8C(SX2Actor* actor);              // 0x000480A2
    BOOL IsUnlockAhead(s32 id);                         // 0x0004818F
    s32 ComputeValue44();                               // 0x000481D9
    void SetValue44(s32 value);                         // 0x00048229
    void CreateInventory();                             // 0x00048295
    void FreeInventory();                               // 0x000482B5
    void AddToInventory(SX2Actor* item);                // 0x000482CF
    void AddScore(s32 points);                          // 0x000482EC
    void EnableScore(bool enable);                      // 0x000482FF
    SX2Actor* FindStoredPlayerActor(s32 id);            // 0x00048328
    BOOL IsPlayerFlag5D5();                             // 0x00048399
    bool IsEnemyOfPlayer(SX2Actor* actor);              // 0x000483C2
    void Set7A(bool value);                             // 0x00048406
    void SetCheckpoint(s32 a, s32 b);                   // 0x00048414
    void SetStoredData(const SX3PlayerData* data);      // 0x00048467
    s32 LookupFlagAC(s32 key);                          // 0x000485A5
    void SetFlagACFor(s32 key);                         // 0x000485C8
    void Reset(bool full);                              // 0x00048681
    void Update();                                      // 0x00048741
    void HandleCharacterDeath(SX2Actor* pKilled, SX2Actor* pKilledBy, s32 unused);   // 0x00048804
    void HandleCharacterHurt(SX2Actor* pHurt, SX2Actor* pHurtBy, s32 damage);        // 0x000488AC
    void GiveFlaggedItems();                            // 0x0004892C
    void ApplyLevelFlags();                             // 0x00048B10
    s32 CountEnemiesInTeam(s32 team);                   // 0x00048BA5
    void SetPlayerToStoredPlayer();                     // 0x00048C56
    void SlowActor(SX2Actor* actor, f32 unused);        // 0x00048C94
    void UpdateValue44();                               // 0x00048E48
    void SetGoalDone(s32 id);                           // 0x00048E91
    bool IsGoalDone(s32 id);                            // 0x00048EB2
    void ResetForLevel();                               // 0x00048FBF
    s32 CountEnemiesInPlayerTeam();                     // 0x00048FEF
    s32 CountEnemiesInAllTeams();                       // 0x00049009
    void Shutdown();                                    // 0x00049100
    void AddGoal(s32 kind, s32 id, s32 value);          // 0x00049327

    s32 m_00;
    s32 m_04;
    s32 m_state;                    // 0x08: 3 and 4 tested; 3 sets the actor's flag 4 in Update()
    s32 m_score;                    // 0x0C: shown with "%d" (hypothesis: score)
    bool m_scoreEnabled;            // 0x10
    s32 m_kills;                    // 0x14: player's kills while m_countKills
    bool m_countKills;              // 0x18
    s32 m_playerActorID;            // 0x1C: id of the actor set by SetPlayerByActor()
    s32 m_StoredPlayerActorID;      // 0x20
    u32 m_bits24;                   // 0x24
    u32 m_bits28;                   // 0x28
    s32 m_team;                     // 0x2C: player's team id (actor+0x1A0->+4) seen by Update()
    s32 m_teamFrames;               // 0x30: Update() calls with the same team
    s32 m_enemyKillTime;            // 0x34: GamePointers::m_004 when an enemy died
    s32 m_playerKillTime;           // 0x38: same, killed by the player
    s32 m_deaths;                   // 0x3C: deaths of the player's actor
    s32 m_40;
    s32 m_44;
    bool m_48;
    s32 m_checkpoint[2];            // 0x4C: SetCheckpoint() arguments
    char m_checkpointName[0x20];    // 0x54
    u32 m_flags74;                  // 0x74
    bool m_78;
    bool m_79;
    bool m_7A;
    bool m_hasPoint7C;              // 0x7B
    Vec3 m_point7C;                 // 0x7C
    s16 m_point7CFrames;            // 0x88: frames left for m_point7C
    SX2Actor* m_8C;
    bool m_90;
    u32 m_flags94;                  // 0x94: bits 32..63 of SetFlag94()
    Flags_0003A3E1 m_flags98;       // 0x98
    Flags_0003A3E1 m_flagsAC;       // 0xAC
    Flags_0003A3E1 m_flagsC0;       // 0xC0
    SX3PlayerData* m_data;          // 0xD4
    Inventory_0003B26F* m_inventory;  // 0xD8
    SUList<SX3PlayerGoal> m_goals;  // 0xDC
    SUList<SX3PlayerFCItem> m_listFC;  // 0xFC
    bool m_11C;
    s32 m_120;
    u8 m_124[0x1A8 - 0x124];        // used by other files
    s32 m_1A8;                      // 0x1A8: 3 makes CSpecialMoveCamLinkUp aim at the lock target
    s32 m_1AC;
    s32 m_1B0;
    s32 m_1B4;
    s32 m_1B8;
};
PON_OFFSET(CSX3Player, m_score, 0x0C);
PON_OFFSET(CSX3Player, m_StoredPlayerActorID, 0x20);
PON_OFFSET(CSX3Player, m_checkpointName, 0x54);
PON_OFFSET(CSX3Player, m_flags74, 0x74);
PON_OFFSET(CSX3Player, m_point7C, 0x7C);
PON_OFFSET(CSX3Player, m_flags94, 0x94);
PON_OFFSET(CSX3Player, m_flags98, 0x98);
PON_OFFSET(CSX3Player, m_data, 0xD4);
PON_OFFSET(CSX3Player, m_goals, 0xDC);
PON_OFFSET(CSX3Player, m_listFC, 0xFC);
PON_OFFSET(CSX3Player, m_120, 0x120);
PON_OFFSET(CSX3Player, m_1AC, 0x1AC);
// 0x1BC bytes are used; the next static object starts at 0x002F3200 (0x1C0).
PON_SIZE(CSX3Player, 0x1BC);

extern CSX3Player g_player;     // 0x002F3040
extern CSX3Player* g_pPlayer;   // 0x002CF220 = &g_player

// ---- the static object at 0x002F3200 ---------------------------------------------------
// Four lists (trivially destructible payloads, unknown) and a flag; pointer at
// 0x002CF240. Nothing in the game references either; constructed by
// 0x00049563, destroyed at exit by 0x0004943A. Name descriptive.
struct ListItem_49356 { u32 m_00; };
struct ListItem_4937D { u32 m_00; };
struct ListItem_493A4 { u32 m_00; };
struct ListItem_493CB { u32 m_00; };

template <> SUList<ListItem_49356>::~SUList();      // 0x00049356
template <> SUList<ListItem_4937D>::~SUList();      // 0x0004937D
template <> SUList<ListItem_493A4>::~SUList();      // 0x000493A4
template <> SUList<ListItem_493CB>::~SUList();      // 0x000493CB
template <> void SUList<ListItem_493A4>::Clear();   // 0x000493F2
template <> void SUList<ListItem_49356>::Clear();   // 0x0004948B
template <> void SUList<ListItem_4937D>::Clear();   // 0x000494D3
template <> void SUList<ListItem_493CB>::Clear();   // 0x0004951B

class SX3ListSet_002F3200 {
public:
    SX3ListSet_002F3200();      // 0x00049563
    ~SX3ListSet_002F3200();     // 0x0004943A

    bool m_00;
    SUList<ListItem_49356> m_list04;   // 0x04
    SUList<ListItem_4937D> m_list24;   // 0x24
    SUList<ListItem_493A4> m_list44;   // 0x44
    SUList<ListItem_493CB> m_list64;   // 0x64
};
PON_SIZE(SX3ListSet_002F3200, 0x84);
