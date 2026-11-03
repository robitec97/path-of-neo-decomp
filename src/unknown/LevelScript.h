// LevelScript.h - views shared by the level script files (LevelScript_*.cpp):
// the per-beat script translation units between the CChain block and
// Matrix\Scripts\ScriptObjects.cpp (0x00016F5D-0x0001ADD5), and the ones after
// ScriptObjects.cpp up to MainScript.cpp.
//
// Every name here is descriptive (no strings name these structures); layouts
// follow gameRimExeAI.h / gameRimExeBgObj.h (RimActor, RimZone, RimTrigger,
// RimBgObject), SX2Game.h and AITutorialScript.cpp's views.
//
// How the scripts are wired (observed, MainScript.cpp's 0x00025BDB and
// 0x000245C3 dispatch on GamePointers +0x120 (level list) / +0x124 (index)):
// - a level's "init" function (game, actor, state) runs when the level starts:
//   it preloads resources (0x0002BEE1, unless 0x002EEC64 is set), may install
//   a level condition callback in GamePointers +0x6A4 and sets the state's
//   per-frame update (+0x1C), usually to the empty Stub_000187A3;
// - a level's "actor script" getter (game, actor, state, &callback, id) picks
//   the callback an actor runs (the player's and the others').
#pragma once
#include <pon/pon.h>

#include "unknown/Vec3.h"
#include "Matrix/Scripts/ScriptObjects.h"

struct LsGame;
struct LsActor;
struct LsState;

// A script function: (game, actor, state) -> 0.
typedef int (*LsScriptFn)(LsGame* game, LsActor* actor, LsState* state);

// ---- the level -----------------------------------------------------------------------------
struct LsAnimState {             // gameRimExeBgObj.h's RimBgAnimState
    f32 frame;                   // 0x00
    u16 start;                   // 0x04: first frame of the segment (read zero-extended)
    u16 end;                     // 0x06: last frame
    f32 speed;                   // 0x08
    u32 flags;                   // 0x0C: 0x100000 (byte 0x0E bit 4): see RimBgAnimState::m_flags0E
};
PON_OFFSET(LsAnimState, flags, 0x0C);

struct LsAnim {                  // gameRimExeBgObj.h's RimBgAnim
    u8 m_00[0x4C];
    LsAnimState* state;          // 0x4C
};
PON_OFFSET(LsAnim, state, 0x4C);

struct LsBgObject {              // gameRimExeBgObj.h's RimBgObject, 0x90 bytes
    u8 m_00[0x50];
    u32 flags;                   // 0x50
    u8 m_54[0x64 - 0x54];
    LsAnim* anim;                // 0x64
    u8 m_68[0x90 - 0x68];
};
PON_SIZE(LsBgObject, 0x90);
PON_OFFSET(LsBgObject, flags, 0x50);
PON_OFFSET(LsBgObject, anim, 0x64);

// A trigger's shape (trigger +0x5C): two planes (normal, distance) the lift-near-edge
// camera tweaker measures the player against (MainScript.cpp).
struct LsTriggerShape {
    u8 m_00[0x30];
    f32 plane0[4];               // 0x30
    u8 m_40[0x50 - 0x40];
    f32 plane1[4];               // 0x50
};

struct LsTrigger {               // gameRimExeAI.h's RimTrigger, 0x88 bytes
    u8 m_00[0x20];
    s32 m_20;                    // 0x20: parameters (MainScript.cpp: camera offset x / lift height)
    s32 m_24;                    // 0x24: (camera offset y / lift mode 0, 100 or a percentage)
    s32 m_28;                    // 0x28: (camera offset z)
    s32 m_2C;                    // 0x2C: of a camera track trigger: 0 lets the pad end the track (ScriptSetup.cpp)
    u8 m_flags30;                // 0x30: 0x40 = fired (AITutorialScript.cpp)
    u8 m_flags31;                // 0x31: 2 = flagged by a script; 0x20 = a teleport target (B13)
    u8 m_32[0x34 - 0x32];
    s32 handle;                  // 0x34
    Vec3 pos;                    // 0x38
    u8 m_44[0x48 - 0x44];
    Vec3 dir;                    // 0x48: orientation
    f32 radius;                  // 0x54: of a bullet attractor (ScriptSetup.cpp)
    u8 m_58[0x5C - 0x58];
    LsTriggerShape* shape;       // 0x5C
    u8 m_60[0x64 - 0x60];
    u16 kind;                    // 0x64: trigger type (0x20-0x22 lift edges, 0x2B camera offset; MainScript.cpp)
    u8 m_66[0x78 - 0x66];
    s16 numObjects;              // 0x78: entries of +0x7C
    u8 m_7A[0x7C - 0x7A];
    u16* objects;                // 0x7C: indices of linked objects of its zone (doors use [0], [1])
    u8 m_80[0x88 - 0x80];
};
PON_SIZE(LsTrigger, 0x88);
PON_OFFSET(LsTrigger, pos, 0x38);
PON_OFFSET(LsTrigger, objects, 0x7C);
PON_OFFSET(LsTrigger, handle, 0x34);
PON_OFFSET(LsTrigger, dir, 0x48);
PON_OFFSET(LsTrigger, kind, 0x64);

struct LsZone {                  // gameRimExeAI.h's RimZone, 0xF0 bytes
    u32 m_00;
    s32 number;                  // 0x04: the zone's number (RimZone: u16 at +4; pushed as a dword)
    u8 m_08[0x34 - 0x08];
    s32 numTriggers;             // 0x34
    u8 m_38[0x68 - 0x38];
    LsBgObject* objects;         // 0x68
    LsTrigger* triggers;         // 0x6C
    u8 m_70[0xE8 - 0x70];
    u32 m_E8;                    // 0xE8: bits 0-2: the zone has camera triggers (MainScript.cpp, hypothesis)
    u8 m_EC[0xF0 - 0xEC];
};
PON_SIZE(LsZone, 0xF0);
PON_OFFSET(LsZone, objects, 0x68);
PON_OFFSET(LsZone, numTriggers, 0x34);
PON_OFFSET(LsZone, triggers, 0x6C);

struct LsLevel {                 // gameRimExeAI.h's RimLevel
    u8 m_00[0x64];
    s32 startZone;               // 0x64: -1 is taken as 0 (ScriptSetup.cpp 0x0002AB8B)
    Vec3 startPos;               // 0x68: where the player is spawned
    u8 m_74[0x80 - 0x74];
    f32 startHeading;            // 0x80
    u8 m_84[0x9C - 0x84];
    LsZone* zones;               // 0x9C
    u8* cameraPaths;             // 0xA0: 0xE0-byte camera paths (a camera track trigger's object 0)
};
PON_OFFSET(LsLevel, zones, 0x9C);

// ---- actors --------------------------------------------------------------------------------
struct LsFightAI {               // AnimEd\FightAI.h's FightAI (actor AI +0x864)
    u32 m_00;
    s32 m_04;                    // 0x04: 0 = "Fight AI Has no base" (CharacterScripts.cpp)
    u8 m_08[0x28 - 0x08];
    s32 maxHealth;               // 0x28 (SX2Game.cpp: health / (+0x28 * 255) for the status block)
    u8 m_2C[0x62 - 0x2C];
    s16 m_62;                    // 0x62: CharacterScripts.cpp: time (x 0x0027F138) before a health step
    s16 m_64;                    // 0x64: CharacterScripts.cpp: health step (x stat 8 x frame time)

    s32 FindMoodLayer(s32 id);                   // 0x0005C9E2: -1: none
    void RemoveMoodLayer(s32 id);                // 0x0005FE0C
    void AddMoodLayer(s32 id, bool setHealth);   // 0x000615C2
};
PON_OFFSET(LsFightAI, maxHealth, 0x28);

struct LsAnim34 {
    s16 m_00;
    s16 id;                      // 0x02: animation id
};
struct LsAnimPlayer {
    u8 m_00[0x34];
    LsAnim34* current;           // 0x34
    u8 m_38[0x44 - 0x38];
    u32 flags44;                 // 0x44: bit 1: at the animation's event (ScriptSetup.cpp's door routine)
};

struct LsActorAI {               // actor+0x178 (gameRimExeAI.h's RimActorAI)
    u8 m_000[0x208];
    Vec3 m_208;                  // 0x208: cleared when the actor is teleported
    u8 m_214[0x238 - 0x214];
    f32 m_238;                   // 0x238: speed of a scripted slide (CharacterScripts.cpp 0x00022427)
    u8 m_23C[0x264 - 0x23C];
    f32 m_264;                   // 0x264
    u8 m_268[0x294 - 0x268];
    f32 m_294;                   // 0x294
    u8 m_298[0x29C - 0x298];
    LsTrigger* m_29C;            // 0x29C: a trigger the actor goes for (ScriptSetup.cpp 0x0002A91B)
    u8 m_2A0[0x2E8 - 0x2A0];
    f32 m_2E8;                   // 0x2E8: added to the actor's +0xF4 when it is teleported
    u8 m_2EC[0x5D4 - 0x2EC];
    u32 m_flags5D4;              // 0x5D4: 0x200 (byte 0x5D5 bit 1) tested as "out of the fight" (hypothesis)
    u32 m_5D8;                   // 0x5D8: bits 0x00FE4000 keep an actor from taking pending weapons (WeaponStats.h)
    u8 m_5DC[0x5E0 - 0x5DC];
    u32 m_5E0;                   // 0x5E0: 0x800000: the player keeps its heading without a camera (CharacterScripts.cpp)
    u8 m_5E4[0x5F0 - 0x5E4];
    // 0x5F0: a callback (id, ai, a3) returning a float in ST0; CharacterScripts.cpp calls it with id 9.
#ifdef PON_PORT
    // The port: 0x000B65AB returns x87 (double there); an indirect call must use the
    // definition's type, or arm64 reads the result from the wrong register.
    x87 (*m_5F0)(s32 id, LsActorAI* ai, s32 a3);
#else
    f32 (*m_5F0)(s32 id, LsActorAI* ai, s32 a3);
#endif
    u8 m_5F4[0x5F8 - 0x5F4];
    u32 m_flags5F8;              // 0x5F8: 0x4000 (byte 0x5F9 bit 6): aim at the eyes instead of +0x784 / +0x790
    u8 m_5FC[0x65C - 0x5FC];
    f32 m_65C;                   // 0x65C: heading offset in degrees (ScriptSetup.cpp 0x0002BB4C)
    LsActorAI* m_660;            // 0x660: the B13 Mega Smith points it at the player's AI
    u8 m_664[0x680 - 0x664];
    LsActorAI* m_680;            // 0x680: (0x0006D51F releases it; CharacterScripts.cpp)
    LsActorAI* m_684;            // 0x684: another AI (0x0006D51F is called on it); no health steps while set
    u8 m_688[0x6D4 - 0x688];
    struct LsAnimPlayer* m_6D4;  // 0x6D4: its +0x34 -> +0x02 is the playing animation id (ScriptSetup.cpp)
    u8 m_6D8[0x784 - 0x6D8];
    Vec3 m_784;                  // 0x784: where the left weapon fires (CharacterScripts.cpp 0x00022992)
    Vec3 m_790;                  // 0x790: where the right weapon fires
    u8 m_79C[0x864 - 0x79C];
    LsFightAI* fightAI;          // 0x864

    void Fn_0006FA41();
};
PON_OFFSET(LsActorAI, m_208, 0x208);
PON_OFFSET(LsActorAI, m_264, 0x264);
PON_OFFSET(LsActorAI, m_2E8, 0x2E8);
PON_OFFSET(LsActorAI, m_660, 0x660);
PON_OFFSET(LsActorAI, m_flags5D4, 0x5D4);
PON_OFFSET(LsActorAI, fightAI, 0x864);

// The AI agent of a character (gameRimExeAI.h's RimAIAgent; brain +0x5C).
struct LsAgent {
    u8 m_000[0x9];
    u8 m_009;                    // 0x009: low nibble tested by CharacterScripts.cpp
    u8 m_00A;
    u8 m_00B;                    // 0x00B: bit 7 cleared by the Gameplay Test Scenario
    u8 m_00C[0x98 - 0xC];
    s32 m_098;                   // 0x098: difficulty class source (CharacterScripts.cpp 0x00021E48: 6 / 1,5,8 / other)
    struct LsAgentSet* m_09C;    // 0x09C: the agent's group (0x0009C71A finds a partner)
    u8 m_0A0[0x238 - 0xA0];
    u8 m_238;                    // 0x238
    u8 m_239[0x278 - 0x239];
    u8 m_278;                    // 0x278: set by the Lobby Fight Demo's fighters
    u8 m_279[0x280 - 0x279];
    struct LsBrain* brain;       // 0x280: the owner's brain (0x00097A83: +0x60 -> actor)
    u8 m_284[0x2A8 - 0x284];
    s32 m_2A8;                   // 0x2A8: CharacterScripts.cpp skips value 4
    u8 m_2AC[0x2FC - 0x2AC];
    s32 m_2FC;                   // 0x2FC
    u8 m_300[0x32C - 0x300];
    u32 m_32C;                   // 0x32C: bits 2 / 3 set the actor's +0xA2 bit 4 / +0xA1 bit 2 (CharacterScripts.cpp)
    u32 m_flags330;              // 0x330: behaviour flags (0x00097AA5 recomputes the agent's state from them)
    u8 m_334[0x336 - 0x334];
    u8 m_336;                    // 0x336: CharacterScripts.cpp sets bits 6, 7
    u8 m_337[0x33C - 0x337];
    u8 m_33C;                    // 0x33C: busy (hypothesis; CharacterScripts.cpp tests it)
    u8 m_33D;
    u8 idle;                     // 0x33E (AITutorialScript.cpp)
    u8 m_33F[0x490 - 0x33F];
    s32 m_490;                   // 0x490: CharacterScripts.cpp acts only while +0x490 == +0x494 (queue empty, hypothesis)
    s32 m_494;                   // 0x494

    void SetLock_0009BE11(u32 lock, u32 breaks, void* originator);
    void RemoveLock_0009BE69(u32 lock, void* originator, u8 a3, u8 a4);
    void Enqueue_0009A013(s32 type, s32 action, s32 a3, s32 a4);
    void Fn_00097945(s32 a1, s32 a2, s32 a3);
    void EnqueueAt_00099AEB(Vec3 pos, s32 type, s32 a);
    void EnqueueMove_00099FC7(s32 type, s32 a2, Vec3 pos, s32 a4, s32 a5);
    void SetFightFlags_00097A83(u32 flags);      // ORs flags into its actor's FightAI +0x398
    void FlagsChanged_00097AA5();
    // B12 file (out-of-line copy shared by other level scripts): m_flags330 |= flags.
    void AddFlags_00017B23(u32 flags);
    void Fn_0009BCEF();
    // B6 file (out-of-line copy): m_flags330 &= ~flags (the fight AI is still given the flags).
    void RemoveFlags_00019817(u32 flags);
    // Other modules (CharacterScripts.cpp calls them; meanings not established).
    u8 Fn_0009C34F(struct LsBrain* target, s32 a2, s32 a3);
    u8 Fn_00098C7F(const Vec3* pos, s32 a2, f32 a3);
};
PON_OFFSET(LsAgent, m_238, 0x238);
PON_OFFSET(LsAgent, m_278, 0x278);
PON_OFFSET(LsAgent, brain, 0x280);
PON_OFFSET(LsAgent, m_2FC, 0x2FC);
struct LsAgentSet {
    LsAgent* Fn_0009C71A(LsAgent* agent, s32 a2);
};
PON_REF(0x0009C71A, &LsAgentSet::Fn_0009C71A);
PON_REF(0x0009BCEF, &LsAgent::Fn_0009BCEF);
PON_OFFSET(LsAgent, m_flags330, 0x330);
PON_OFFSET(LsAgent, idle, 0x33E);

struct LsBrainTarget {
    u8 m_00[8];
    f32 m_08;                    // 0x08
};

struct LsBrain {                 // actor+0x16C (gameRimExeAI.h's RimActorBrain, AIHeader.h's AIHeader)
    u8 m_000[0x5C];
    LsAgent* agent;              // 0x5C
    struct LsActor* actor;       // 0x60
    u8 m_064[0xB0 - 0x64];
    u32 m_0B0;                   // 0x0B0: flags (CharacterScripts.cpp sets 0x40; byte 0xB1 bit 7 = 0x8000)
    u8 m_0B4[0xB8 - 0xB4];
    s32 m_0B8;                   // 0x0B8: behaviour, passed to the level's actor script getter as its id
    u8 m_0BC[0xC0 - 0xBC];
    f32 m_0C0;                   // 0x0C0 (AIHeader.h: 8000 by AI_ResetHeader)
    f32 m_0C4;                   // 0x0C4 (AIHeader.h: 1)
    f32 m_0C8;                   // 0x0C8 (AIHeader.h: 63; Neo's script sets 60)
    u8 m_0CC[0x188 - 0xCC];
    u8 m_188;                    // 0x188: set for Neo unless the player object's flag 0x2C is set (WeaponStats.h: special weapons)
    u8 m_189[0x18E - 0x189];
    u16 m_18E;                   // 0x18E: high half of AIHeader.h's route flags +0x18C
    u8 m_190[0x1B4 - 0x190];
    LsActor* m_1B4;              // 0x1B4: the B13 Mega Smith points it at the player
    u8 m_1B8[0x1C0 - 0x1B8];
    Vec3 m_1C0;                  // 0x1C0: the player's target position (CharacterScripts.cpp)
    u8 m_1CC[0x1D0 - 0x1CC];
    LsZone* m_1D0;               // 0x1D0: the target's zone
    u8 m_1D4[0x214 - 0x1D4];
    Vec3 m_214;                  // 0x214: a second target point (AIHeader.h)
    LsZone* m_220;               // 0x220: the target's zone again (AIHeader.h's s32 m_220)
    u8 m_224[0x238 - 0x224];
    f32 m_238;                   // 0x238 (AIHeader.h)
    u8 m_23C[0x244 - 0x23C];
    f32 m_244;                   // 0x244 (AIHeader.h)
    f32 m_248;                   // 0x248: heading set from the camera (CharacterScripts.cpp)
    u8 m_24C[0x270 - 0x24C];
    s32 m_270;                   // 0x270
    u8 m_274[0x2C8 - 0x274];
    LsBrainTarget* m_2C8;        // 0x2C8
    u8 m_2CC[0x2D4 - 0x2CC];
    u32 m_2D4;                   // 0x2D4: flags (CharacterScripts.cpp ORs 0x5680F and others)
    u8 m_2D8[0x315 - 0x2D8];
    u8 m_315;                    // 0x315: a state (AIHeader.h; CharacterScripts.cpp tests 9)
    u8 m_316[0x328 - 0x316];
    s32 m_328;                   // 0x328: the grenade index (AIHeader.h / WeaponStats.h)

    void Fn_00092583(s32 a1);
    void Fn_000925B2();          // CharacterScripts.cpp, every update (other module)
    u8 WeaponCheck_00083595();   // AIHeader.cpp's AIHeader::WeaponCheck
};
PON_OFFSET(LsBrain, m_0B8, 0xB8);
PON_OFFSET(LsBrain, m_18E, 0x18E);
PON_OFFSET(LsBrain, m_2D4, 0x2D4);
PON_OFFSET(LsBrain, m_315, 0x315);
PON_OFFSET(LsBrain, m_1B4, 0x1B4);
PON_OFFSET(LsBrain, agent, 0x5C);
PON_OFFSET(LsBrain, m_270, 0x270);
PON_OFFSET(LsBrain, m_2C8, 0x2C8);

struct LsItemInfo {              // actor class +0x48 / character record +0x48
    u8 m_00[0x40];
    s32 m_40;                    // 0x40: the item may be carried (MainScript.cpp's restore, hypothesis)
};

struct LsActorClass {            // actor+0x144
    u8 m_00[0x24];
    s32 m_24;                    // 0x24: copied to a character spawned in the player's place
    s32 m_28;                    // 0x28: category (WeaponStats.h's m_category)
    s32 id;                      // 0x2C
    u8 m_30[0x44 - 0x30];
    s32 soundId;                 // 0x44: the key of the weapon / body sound tables (ScriptSetup.cpp)
    LsItemInfo* item;            // 0x48
};

// A weapon's stats record (WeaponStats.h's WeaponStatsRecord, 0xF4 bytes).
struct LsWeaponStats {
    u8 m_00[0x2C];
    s32 maxReserve;              // 0x2C: the reserve's limit (ScriptSetup.cpp 0x0002B7FC)
    u8 m_30[0x7C - 0x30];
    s32 m_7C;                    // 0x7C: shots in a burst (CharacterScripts.cpp)
    s32 m_80;                    // 0x80: pause between bursts (x difficulty stat 14)
    s32 spread;                  // 0x84: jitter of the extra projectiles (ScriptSetup.cpp's shot)
    u8 m_88[0xD8 - 0x88];
    s32 projectiles;             // 0xD8: projectiles per shot
};
// A weapon's "atmanWeaponInfo" (0x17C bytes at actor+0x43C; WeaponStats.h's WeaponFX),
// set up by MainScript.cpp's 0x0002359A.
struct LsWeaponFX {
    u8 m_000[0x0C];
    s16 m_00C;                   // 0x00C: -1 at creation
    s16 m_00E;                   // 0x00E: -1
    u8 m_010[0x18 - 0x10];
    s16 m_018;                   // 0x018: -1
    u8 m_01A[0x4A - 0x1A];
    s16 m_04A[11];               // 0x04A-0x05F: -1 at creation, except [4] (+0x52)
    s32 m_060;                   // 0x060: -1
    u8 m_064[0x98 - 0x64];
    f32 m_098;                   // 0x098: 300 when the item is dropped (MainScript.cpp)
    s16 m_ammo;                  // 0x09C
    s16 m_reserve;               // 0x09E (WeaponStats.h: hypothesis reserve)
    f32 m_0A0;                   // 0x0A0
    u8 m_0A4[0x11C - 0xA4];
    s16 m_11C;                   // 0x11C: 0 at creation
    s16 m_11E;                   // 0x11E: 1
    s16 m_120;                   // 0x120: 1
    s16 m_122;                   // 0x122: shots of the current burst (CharacterScripts.cpp)
    s16 m_124;                   // 0x124: frames of the current pause
    u8 m_126[0x128 - 0x126];
    LsWeaponStats* stats;        // 0x128
    s32 m_12C;                   // 0x12C (WeaponStats.h: the grenade stats)
    u8 m_130[0x134 - 0x130];
    f32 shotMatrix[16];          // 0x134: the matrix of the last shot (a Mat4)
    u8 m_174[0x17C - 0x174];
};
PON_SIZE(LsWeaponFX, 0x17C);
PON_OFFSET(LsWeaponFX, m_060, 0x60);
PON_OFFSET(LsWeaponFX, m_ammo, 0x9C);
PON_OFFSET(LsWeaponFX, m_11C, 0x11C);
PON_OFFSET(LsWeaponFX, stats, 0x128);

// actor+0x404 (ScriptSetup.cpp's hit effects).
struct LsSurfaceInfo {
    u8 m_00[0x3A];
    u16 material;                // 0x3A: bits 0-12 a mask (ceil log2 -> row), 13-15 a column
};

// actor+0x1B0: the actor's collision contact (ScriptSetup.cpp 0x0002B739).
struct LsContactSurface {
    u8 m_00[0x38];
    u32 flags;                   // 0x38: bit 3: no goo
};
struct LsActorContact {
    u8 m_00[0xE0];
    s32 m_E0;                    // 0xE0: contacts
    u8 m_E4[0xE8 - 0xE4];
    LsContactSurface* surface;   // 0xE8
};

// A projectile's "bulletFX" (WeaponStats.h's BulletFX, 0x74 bytes).
struct LsBulletFX {
    u8 m_00[0x34];
    u16 weaponType;              // 0x34: the firing weapon's class id
    u8 m_36[0x68 - 0x36];
    LsWeaponStats* stats;        // 0x68
    s32 m_6C;                    // 0x6C: grenade stats
    u8 m_70[0x74 - 0x70];
};

// actor+0x3E0 (WeaponStats.h's WeaponActorTarget): what the actor aims at.
struct LsActorTarget {
    u8 m_00[0x08];
    struct LsActor* actor;       // 0x08
    Vec3 pos;                    // 0x0C
    u8 m_18[0x68 - 0x18];
    s32 shots;                   // 0x68: shots fired at it (ScriptSetup.cpp)
};
PON_OFFSET(LsActorTarget, pos, 0x0C);

struct LsActor {                 // gameRimExeAI.h's RimActor / SX2Game.h's SX2GameActor
    u8 m_000[0x40];
    f32 matrix[16];              // 0x040: the actor's matrix (a Mat4; +0x70 its position row)
    LsActor* next;               // 0x080: actor list link
    LsActor* m_084;              // 0x084: of a weapon: its owner (hypothesis; CharacterScripts.cpp compares types)
    u32 m_flags88;               // 0x088
    u32 m_flags8C;               // 0x08C: of a projectile: 0x100 / 0x800 set by the shot (ScriptSetup.cpp)
    u32 m_flags90;               // 0x090: bit 0 set by the AI test walk scripts once the agent arrived
    s32 m_094;                   // 0x094: frames the actor's script has run (scripts reset it when < 0)
    f32 m_098;                   // 0x098: cleared with +0x94
    u32 m_09C;                   // 0x09C: flags (0x40000 tested with +0xA0's by MainScript.cpp)
    u32 m_flagsA0;               // 0x0A0
    u8 m_0A4[0xA8 - 0xA4];
    f32 m_0A8;                   // 0x0A8: the player's aim drift (CharacterScripts.cpp 0x00022E46)
    u8 m_0AC[0xCC - 0xAC];
    Vec3 pos;                    // 0x0CC
    Vec3 m_0D8;                  // 0x0D8
    u8 m_0E4[0xF0 - 0xE4];
    Vec3 m_0F0;                  // 0x0F0
    Vec3 m_0FC;                  // 0x0FC
    Vec3 m_108;                  // 0x108
    u8 m_114[0x144 - 0x114];
    struct LsActorClass* cls;    // 0x144: the actor's class description
    s32 type;                    // 0x148: character type
    s32 m_14C;                   // 0x14C
    f32 m_150;                   // 0x150: CharacterScripts.cpp sets 800 every frame (one character)
    f32 m_154;                   // 0x154: CharacterScripts.cpp sets 5000 every frame (one character)
    u8 m_158[0x164 - 0x158];
    struct LsActorLocalVar* localVar;   // 0x164: the character script's 8-byte "ActorLocalVar"
    u8 m_168[0x16C - 0x168];
    LsBrain* brain;              // 0x16C
    u8 m_170[0x178 - 0x170];
    LsActorAI* ai;               // 0x178
    u8 m_17C[0x1A0 - 0x17C];
    LsZone* zone;                // 0x1A0
    u8 m_1A4;                    // 0x1A4: CharacterScripts.cpp clears it with +0x1A8
    u8 m_1A5[0x1A8 - 0x1A5];
    f32 m_1A8;                   // 0x1A8: time since the last health step (CharacterScripts.cpp)
    u8 m_1AC[0x1B0 - 0x1AC];
    struct LsActorContact* contact;   // 0x1B0: the collision contact (ScriptSetup.cpp's goo, Goo_AddFromCollision)
    u8 m_1B4[0x3C0 - 0x1B4];
    f32 health;                  // 0x3C0
    f32 m_3C4;                   // 0x3C4: restored with the health from the level save (maximum, hypothesis)
    s16 m_3C8;                   // 0x3C8: passed (as a float) with the animation +0x454 to the AI's 0x00080328
    u8 m_3CA[0x3D0 - 0x3CA];
    f32 m_3D0;                   // 0x3D0: focus (hypothesis; restored from the level save +0x78, ScriptSetup.cpp 0x0002A829)
    f32 m_3D4;                   // 0x3D4: its previous value (0x0002A905 sets it)
    s32 m_3D8;                   // 0x3D8
    u8 m_3DC[0x3E0 - 0x3DC];
    struct LsActorTarget* target;   // 0x3E0 (WeaponStats.h's m_target)
    s32 m_3E4;                   // 0x3E4: cleared with the target (MainScript.cpp)
    struct LsActorTarget* m_3E8; // 0x3E8: its +0x08 is cleared when a restored weapon is put away
    LsActor* m_3EC;              // 0x3EC: of the player: a list of weapons (linked through +0x80; ScriptSetup.cpp)
    u8 m_3F0[0x3F4 - 0x3F0];
    LsActor* holder;             // 0x3F4: of a weapon / pick-up: the actor holding it (MainScript.cpp)
    u8 m_3F8[0x3FC - 0x3F8];
    LsActor* weapon;             // 0x3FC: of a projectile: the weapon that fired it
    u8 m_400[0x404 - 0x400];
    struct LsSurfaceInfo* surface;   // 0x404: its +0x3A is the material bits of the surface sounds (ScriptSetup.cpp)
    u8 m_408[0x41C - 0x408];
    LsActor* leftWeapon;         // 0x41C (WeaponStats.h: hypothesis left hand)
    LsActor* rightWeapon;        // 0x420 (WeaponStats.h: hypothesis right hand)
    s32 m_424;                   // 0x424: takes +0x430 unless the AI's 0x0006C038 has bit 4
    LsActor* pendingLeft;        // 0x428 (WeaponStats.h: hypothesis; set by 0x000B4F02)
    LsActor* pendingRight;       // 0x42C (WeaponStats.h: hypothesis)
    s32 m_430;                   // 0x430
    u8 m_434;                    // 0x434: CharacterScripts.cpp 0x00022AC3 turns it into +0xA3 bit 0
    u8 m_435[0x438 - 0x435];
    struct LsBulletFX* bulletFX; // 0x438: of a projectile (WeaponStats.h's "bulletFX")
    struct LsWeaponFX* weaponFX; // 0x43C: of a weapon (WeaponStats.h's WeaponFX)
    // 0x440: set from the player object's +0xD8 when it becomes the player; the
    // actor's inventory (WeaponStats.h's m_inventory).
    s32 m_440;
    u8 m_444[0x454 - 0x444];
    s32 m_454;                   // 0x454: an animation id (CharacterScripts.cpp 0x00021F79)
    f32 m_458;                   // 0x458: set by the character scripts at start (0x0027ECD0)
    u8 m_45C[0x460 - 0x45C];
    u32 m_460;                   // 0x460: bit 0 marks the player's shots (ScriptSetup.cpp)
    f32 m_464;                   // 0x464: a countdown (frame time / GamePointers... per frame, CharacterScripts.cpp)
    u8 m_468[0x498 - 0x468];
    u8 m_498;                    // 0x498
    u8 m_499[0x4BC - 0x499];
    s32 m_4BC;                   // 0x4BC: use +0x4C2 as the material bits
    u8 m_4C0[0x4C2 - 0x4C0];
    u16 m_4C2;                   // 0x4C2
    u8 m_4C4[0x4C8 - 0x4C4];
    u32 m_4C8;                   // 0x4C8: bit 2 keeps the player's camera mode (MainScript.cpp 0x00025708)
    u8 m_4CC[0x4E4 - 0x4CC];
    f32 m_4E4;                   // 0x4E4: a sound volume (ScriptSetup.cpp's hit sounds)

    u8 IsPlayer_000AF083();      // == GamePointers +0x144
    // MainScript.cpp: trigger `index` of zone `zone` (*zoneOut = the zone); when
    // the actor is not in that zone the trigger's fired bit (0x40) is cleared.
    LsTrigger* GetTrigger_0002A973(LsGame* game, LsZone** zoneOut, s32 zone, s32 index);
    // MainScript.cpp: (actor zone - level zones) / 0xF0.
    u32 ZoneIndex_0002B769(LsGame* game);
    // MainScript.cpp: forwards to 0x000C6460(actor, actor zone, a1, a2, a3, entry a4 of
    // the table 0x002EA6E0 (24-byte records; NULL for a4 < 0), a5).
    void Fn_0002AD25(void* a1, s32 a2, f32 a3, s32 a4, s32 a5);
    void Fn_000B0F7D(f32 a1);
    // B3 file (out-of-line inline helper): actor zone == &level zones[zone].
    bool IsInZone_00018FA6(LsGame* game, s32 zone);
    // MainScript.cpp: makes the actor attack / target `target` (0x000B64FA, then
    // more when `a2`; meaning not established).
    void Fn_0002B934(LsActor* target, bool a2);
    // AITutorialScript.cpp: clears bit 1 of +0x31 of trigger `trigger` of zone `zone`.
    void ClearTriggerFlag_000110C1(LsGame* game, LsZone** unused, s32 zone, s32 trigger);
    // MainScript.cpp: an action (0xA74 unless already playing 0xA74/0xA75), then AI
    // +0x29C = &zone triggers[trigger] (the actor's zone).
    void Fn_0002A91B(LsGame* game, s32 trigger);
    // MainScript.cpp (thiscall, 2 arguments): makes the actor fight `target` (hypothesis).
    void Fn_000273BD(LsActor* target, s32 a2);
};
PON_OFFSET(LsActor, next, 0x80);
PON_OFFSET(LsActor, m_094, 0x94);
PON_OFFSET(LsActor, m_14C, 0x14C);
PON_OFFSET(LsActor, m_0D8, 0xD8);
PON_OFFSET(LsActor, m_0F0, 0xF0);
PON_OFFSET(LsActor, m_108, 0x108);
PON_OFFSET(LsActor, cls, 0x144);
PON_OFFSET(LsActor, m_flagsA0, 0xA0);
PON_OFFSET(LsActor, pos, 0xCC);
PON_OFFSET(LsActor, type, 0x148);
PON_OFFSET(LsActor, brain, 0x16C);
PON_OFFSET(LsActor, ai, 0x178);
PON_OFFSET(LsActor, zone, 0x1A0);
PON_OFFSET(LsActor, health, 0x3C0);
PON_OFFSET(LsActor, m_498, 0x498);

// ---- the game pointers (GamePointers.h) ----------------------------------------------------
typedef u8 (*LsConditionFn)(LsGame* game, LsActor* actor, s32 id);
typedef void (*LsEventFn)(s32 id);

struct LsCollisionWorld1C {
    u8 m_00[0x18];
    u8 m_18;                     // 0x18
};
struct LsCollisionWorld {        // GamePointers +0x1BC
    u8 m_00[0x1C];
    LsCollisionWorld1C* m_1C;    // 0x1C
};

struct LsGame {
    u8 m_000[4];
    s32 clock;                   // 0x004: GamePointers.h's m_004
    f32 m_008;                   // 0x008: cleared with the clock at a level change (ScriptSetup.cpp)
    u8 m_00C[0x120 - 0xC];
    s32 level;                   // 0x120: level list
    s32 loadpoint;               // 0x124: index in the list
    u8 m_128[0x13C - 0x128];
    LsLevel* map;                // 0x13C
    u8 m_140[0x144 - 0x140];
    LsActor* player;             // 0x144
    LsActor* m_148;              // 0x148: a second actor spawned with the player (debug settings +0x314 == 3); no player health steps while set
    LsActor* actors;             // 0x14C: linked through actor+0x80
    u8 m_150[0x154 - 0x150];
    u8* characters;              // 0x154: GamePointers.h's m_154 (100-byte records; +0x28 their kind)
    u8 m_158[0x17C - 0x158];
    LsScriptFn mainScript;       // 0x17C: the level actor's script (MainScript.cpp's creator 0x0002737D)
    s32 numLevelLists;           // 0x180: "LevelList" (ScriptSetup.cpp)
    s32 m_184;                   // 0x184: the level's resource (LoadPointList +0x04)
    s32 m_188;                   // 0x188: its second resource (+0x08)
    struct LsLevelList* levels;  // 0x18C: the level lists (12-byte records; ScriptSetup.cpp builds them)
    u8 m_190[0x1A0 - 0x190];
    s32 numPathRoutines;         // 0x1A0: "PathRoutineList" (ScriptSetup.cpp)
    void** pathRoutines;         // 0x1A4
    u8 m_1A8[0x1BC - 0x1A8];
    LsCollisionWorld* collisionWorld;   // 0x1BC
    s32 m_1C0;                   // 0x1C0: set from a folded empty function at level load (always 0)
    u8 m_1C4[0x1D0 - 0x1C4];
    u32 m_1D0;                   // 0x1D0: bit 5 (ScriptSetup.cpp 0x0002A829)
    s32 m_1D4;                   // 0x1D4: the last hint shown (ScriptSetup.cpp 0x0002A7DA, hypothesis)
    u32 m_1D8;                   // 0x1D8: hint flags the player script sets once (0x4000 / 0x8000 / 0x10000; hypothesis)
    u8 m_1DC[0x44C - 0x1DC];
    u32 rimFlags;                // 0x44C: GamePointers.h's rimFlags
    u8 m_450[0x6A0 - 0x450];
    LsConditionFn m_6A0;         // 0x6A0: a callback the Teahouse init sets to 0x000A8D8C (`return true`)
    LsConditionFn condition;     // 0x6A4: the level's script condition callback
    LsEventFn event;             // 0x6A8: the level's script event callback
    s32 m_6AC;                   // 0x6AC: while set, no health steps for anyone (CharacterScripts.cpp)
    s32 m_6B0;                   // 0x6B0: the game time (MainScript.cpp's power-ups time themselves with it)
    s32 m_6B4;                   // 0x6B4: cleared at a level start (MainScript.cpp)
    f32 m_6B8;                   // 0x6B8: cleared at a level start
};
PON_OFFSET(LsGame, event, 0x6A8);
PON_OFFSET(LsGame, collisionWorld, 0x1BC);
PON_OFFSET(LsGame, rimFlags, 0x44C);
PON_OFFSET(LsGame, level, 0x120);
PON_OFFSET(LsGame, map, 0x13C);
PON_OFFSET(LsGame, player, 0x144);
PON_OFFSET(LsGame, actors, 0x14C);
PON_OFFSET(LsGame, condition, 0x6A4);

extern LsGame* g_lsGame_002EEC54;
PON_REF(0x002EEC54, &g_lsGame_002EEC54);
// Set while resources are not to be preloaded (tested by 0x0002BEE1 and by
// every level's preload; hypothesis: "loading a saved game / streaming").
extern s32 g_lsNoPreload_002EEC64;
PON_REF(0x002EEC64, &g_lsNoPreload_002EEC64);

// ---- the viewport and its cameras (SXCamera.h, AnimEd\Camera.h) ---------------------------
struct LsFlightCam {             // AnimEd\Camera.h's CFlightCam
    u8 m_00[0x94];
    f32 time;                    // 0x94
    u8 m_98[0xC3 - 0x98];
    u8 loop;                     // 0xC3

    bool Start(s32 path, f32 time);              // 0x0004EF9D
    void SetSpeed(s32 percent, s32 frames);      // 0x0004F3F9
};
PON_OFFSET(LsFlightCam, time, 0x94);
PON_OFFSET(LsFlightCam, loop, 0xC3);
struct LsCameraObj {
    void SetTarget_0004B3BB(LsActor* actor);
};
PON_REF(0x0004B3BB, &LsCameraObj::SetTarget_0004B3BB);
struct LsCamBlender {            // AnimEd\Camera.h's CCamBlender
    LsFlightCam* FindCamera(s32 id, bool create, f32 blend);   // 0x00054C97
};
PON_REF(0x0004EF9D, &LsFlightCam::Start);
PON_REF(0x0004F3F9, &LsFlightCam::SetSpeed);
PON_REF(0x00054C97, &LsCamBlender::FindCamera);

struct LsViewport {              // SXCamera.h's SXViewport
    u8 m_000[0x70];
    f32 nearClip;                // 0x070
    f32 farClip;                 // 0x074
    u8 m_078[0x234 - 0x78];
    u8 camera[0x2AC - 0x234];    // 0x234: the camera object (SXCamera.h; 0x0004B3BB sets its target)
    LsCamBlender* blender;       // 0x2AC
    f32 m_2B0;                   // 0x2B0 (AITutorialScript.cpp scales the space warp by it)
    u8 m_2B4[0x2E8 - 0x2B4];
    LsZone* m_2E8;               // 0x2E8: the start zone at level load (ScriptSetup.cpp)
    u8 m_2EC[0x4C0 - 0x2EC];
    s32 m_4C0;                   // 0x4C0: set by the main script while 0x002EED30 bit 5 is set (MainScript.cpp)
};
PON_OFFSET(LsViewport, nearClip, 0x70);
PON_OFFSET(LsViewport, blender, 0x2AC);
extern LsViewport* g_lsViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_lsViewport_002EEC5C);

// The player object (SX3Player.h's CSX3Player, g_pPlayer 0x002CF220).
struct LsPlayerState {
    u8 m_00[4];
    s32 m_04;                    // 0x04: the current section (CharacterScripts.cpp switches the music when it changes)
    u8 m_08[0x24 - 0x08];
    s32 m_24;                    // 0x24: restored at a level start (MainScript.cpp 0x00026AC2)
    s32 m_28;                    // 0x28
    u8 m_2C[0x3C - 0x2C];
    s32 m_3C;                    // 0x3C: counted once when menu event 5 starts level 3.0 (ScriptSetup.cpp)
    s32 m_40;                    // 0x40: from the level save +0x08
    s32 m_44;                    // 0x44: from the level save +0x0C
    u8 m_48[0x8C - 0x48];
    LsActor* m_8C;               // 0x8C: set to the type-0x96 actor by Hallway Warehouse Loft (B7)
    u8 m_90[0xD8 - 0x90];
    s32 m_D8;                    // 0xD8
    u8 m_DC[0x1A8 - 0xDC];
    s32 m_1A8;                   // 0x1A8: cleared when the player takes a pending weapon (CharacterScripts.cpp)

    void SetFlag98(s32 bit);     // 0x00047D62
    void ClearFlag98(s32 bit);   // 0x00047D6D
    void AddScore(s32 points);   // 0x000482EC
    void Fn_00048295();          // 0x00048295 (after a player change; "CreateInventory" in other files' names)
};
PON_REF(0x00048295, &LsPlayerState::Fn_00048295);
PON_REF(0x000482EC, &LsPlayerState::AddScore);
extern LsPlayerState* g_lsPlayer_002CF220;
PON_REF(0x002CF220, &g_lsPlayer_002CF220);
PON_REF(0x00047D62, &LsPlayerState::SetFlag98);
PON_REF(0x00047D6D, &LsPlayerState::ClearFlag98);

// The debug settings block (GamePointers.h's DebugSettings, 0x002EF594).
struct LsDebugSettings {
    u8 m_000[0x0B0];
    s32 m_0B0;                   // 0x0B0: the player's weapons use no ammo while set (GamePointers.h)
    u8 m_0B4[0x120 - 0x0B4];
    s32 m_120;                   // 0x120: cleared at a level start (MainScript.cpp)
    u8 m_124[0x1AC - 0x124];
    s32 m_1AC;                   // 0x1AC: CSX3Player::Update() sets every flag of its unlock table
    u8 m_1B0[0x2A8 - 0x1B0];
    s32 m_2A8;                   // 0x2A8: hurts of non-Neo actors are 30000 unless their behaviour is 0x4000080 (MainScript.cpp)
    u8 m_2AC[0x2DC - 0x2AC];
    s32 m_2DC;                   // 0x2DC: particle effects are started only while set (ScriptSetup.cpp)
    u8 m_2E0[0x314 - 0x2E0];
    s32 m_314;                   // 0x314: no health steps while set (CharacterScripts.cpp)
};
PON_OFFSET(LsDebugSettings, m_1AC, 0x1AC);
extern LsDebugSettings* g_lsDebug_002EF594;
PON_REF(0x002EF594, &g_lsDebug_002EF594);

// ---- the per-script state (third argument) -------------------------------------------------
struct LsState {
    LsTrigger* trigger;          // 0x00: the trigger looked up last
    LsBgObject* object;          // 0x04: the object looked up last
    u8 m_08[0x0C - 0x08];
    LsZone* zone;                // 0x0C: its zone
    LsBrain* brain;              // 0x10: the actor's brain; its +0xB8 is passed to the actor script getters
    u8 m_14[0x1C - 0x14];
    LsScriptFn update;           // 0x1C: called every frame (level scripts)
    // 0x20: the actor's callback from the level's actor script getter (character
    // scripts keep 0x1C / 0x20 in the actor's ActorLocalVar between frames).
    LsScriptFn callback;
};
PON_SIZE(LsState, 0x24);
PON_OFFSET(LsState, zone, 0x0C);
PON_OFFSET(LsState, update, 0x1C);

// An actor script getter: (game, actor, state, &callback, id) -> 0.
typedef int (*LsActorScriptFn)(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);

// ---- helpers of other files (names descriptive) --------------------------------------------
// MainScript.cpp: loads resource `id` (waits until 0x0002B523 succeeds) unless
// 0x002EEC64 is set; returns true.
u8 Script_LoadResource_0002BEE1(s32 id);
PON_REF(0x0002BEE1, &Script_LoadResource_0002BEE1);

// Starts the object's animation (`mode` 1 loop, 2 once; gameRimExeBgObj.cpp's
// BgObj_StartAnim_000C66DE) and sets its frame range / position (float args).
void BgObj_StartAnim_000C66DE(LsBgObject* obj, s32 mode);
void BgObj_SetAnimRange_000C675E(LsBgObject* obj, f32 frame, f32 end, f32 speed);
PON_REF(0x000C66DE, &BgObj_StartAnim_000C66DE);
PON_REF(0x000C675E, &BgObj_SetAnimRange_000C675E);
// MainScript.cpp: `jmp 0x000C66DE` (an out-of-line copy of the same call).
void BgObj_StartAnim_0002AD86(LsBgObject* obj, s32 mode);
PON_REF(0x0002AD86, &BgObj_StartAnim_0002AD86);

PON_REF(0x000AF083, &LsActor::IsPlayer_000AF083);
PON_REF(0x0002A973, &LsActor::GetTrigger_0002A973);
PON_REF(0x000B0F7D, &LsActor::Fn_000B0F7D);
PON_REF(0x0006FA41, &LsActorAI::Fn_0006FA41);
PON_REF(0x00092583, &LsBrain::Fn_00092583);
// Actor helpers of other modules (cdecl; names descriptive).
void Actor_Fn_000AC56D(LsActor* actor, s32 a2, s32 a3);
void Actor_SetPosition_000AC5DF(LsActor* actor, const Vec3* pos, s32 a3, s32 a4, s32 a5);
void Actor_SetHeading_000ACA6C(LsActor* actor, f32 degrees, s32 a3, s32 a4);
void Actor_Fn_000ABBE8(LsActor* actor);
LsActor* Actor_FindById_000AF41E(s32 id);          // searches GamePointers +0x14C, then +0x150, by +0x14C
void FollowCamera_SetFlagEF();                     // 0x0005544B (Camera.cpp)
PON_REF(0x000AC56D, &Actor_Fn_000AC56D);
PON_REF(0x000AC5DF, &Actor_SetPosition_000AC5DF);
PON_REF(0x000ACA6C, &Actor_SetHeading_000ACA6C);
PON_REF(0x000ABBE8, &Actor_Fn_000ABBE8);
PON_REF(0x000AF41E, &Actor_FindById_000AF41E);
PON_REF(0x0005544B, &FollowCamera_SetFlagEF);
PON_REF(0x0002B769, &LsActor::ZoneIndex_0002B769);
PON_REF(0x0002AD25, &LsActor::Fn_0002AD25);
PON_REF(0x00097A83, &LsAgent::SetFightFlags_00097A83);
PON_REF(0x00097AA5, &LsAgent::FlagsChanged_00097AA5);
PON_REF(0x00017B23, &LsAgent::AddFlags_00017B23);
// ScriptSetup.cpp's door routine (cdecl): 1 / 2 while a door animation runs, -1 otherwise.
s32 Script_Fn_0002C8B6(LsGame* game, LsActor* actor, LsState* state, s32 a4, s32 a5, f32 a6, s32 a7);
PON_REF(0x0002C8B6, &Script_Fn_0002C8B6);
// Restarts the object's animation state (0x000C3295) and sets bits 6 of its
// animation's first byte.
void BgObj_ResetAnim_000C6744(LsBgObject* obj);
PON_REF(0x000C6744, &BgObj_ResetAnim_000C6744);
PON_REF(0x0005C9E2, &LsFightAI::FindMoodLayer);
PON_REF(0x0005FE0C, &LsFightAI::RemoveMoodLayer);
PON_REF(0x000615C2, &LsFightAI::AddMoodLayer);
PON_REF(0x0009BE11, &LsAgent::SetLock_0009BE11);
PON_REF(0x0009BE69, &LsAgent::RemoveLock_0009BE69);
PON_REF(0x0009A013, &LsAgent::Enqueue_0009A013);
PON_REF(0x00097945, &LsAgent::Fn_00097945);

// The dialog manager (gameRimExeAI.h's CDialogMan).
class LsDialogMan {
public:
    static LsDialogMan* GetInstance_00149747();
    BOOL ShoutCustom_00149FF9(LsActor* actor, s32 line);
};
PON_REF(0x00149747, &LsDialogMan::GetInstance_00149747);
PON_REF(0x00149FF9, &LsDialogMan::ShoutCustom_00149FF9);

extern "C" int abs(int);         // CRT 0x001F9907 (config/symbols.d/LevelScripts.tsv)
extern "C" int rand(void);       // CRT 0x001F9A11 (config/symbols.d/Perlin.tsv)

// MainScript.cpp (stdcall): hurts the actor by `amount` (scaled by the difficulty
// 0x002EF598 unless debug settings say otherwise) through 0x000B65AB with the hurt
// type 0x002D0668; false for a zero amount.
u8 __stdcall Script_HurtActor_0002746D(LsActor* actor, f32 amount);
PON_REF(0x0002746D, &Script_HurtActor_0002746D);

// The global RIM / NIM lock set (0x002FBEA8; gameRimExeAI.h's RimLockSet).
struct LsLockSet {
    void SetLock_0009BE11(u32 lock, u32 breaks, void* originator);
    void Fn_0009CBDB(LsAgent* agent, s32 a2, s32 a3);
    void Fn_0009D42B(LsAgent* agent);
};
PON_REF(0x0009D42B, &LsLockSet::Fn_0009D42B);
extern LsLockSet g_lsNimLocks_002FBEA8;
PON_REF(0x002FBEA8, &g_lsNimLocks_002FBEA8);
PON_REF(0x0009BE11, &LsLockSet::SetLock_0009BE11);
PON_REF(0x0009CBDB, &LsLockSet::Fn_0009CBDB);
// Spawns character record `index` in zone `zone` at `pos` (other module).
LsActor* Actor_Spawn_000B2155(s32 index, s32 zone, const Vec3* pos, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
PON_REF(0x000B2155, &Actor_Spawn_000B2155);
// `return true` (shared by every CGameRimExe* vftable slot 4); used as a callback.
u8 LsCondition_True_000A8D8C(LsGame* game, LsActor* actor, s32 id);
PON_REF(0x000A8D8C, &LsCondition_True_000A8D8C);

// ---- functions of the level script files (shared or folded) --------------------------------
// B7 file (out-of-line copies of inline vector helpers, used by many files):
// *result = a - b (thiscall on a, returns result); |v| through the CRT sqrt (ST0).
Vec3* __thiscall Vec3_Sub_00019E01(const Vec3* a, Vec3* result, const Vec3* b);
x87 __thiscall Vec3_Length_00019E36(const Vec3* v);
PON_REF(0x00019E01, &Vec3_Sub_00019E01);
PON_REF(0x00019E36, &Vec3_Length_00019E36);
extern "C" double sqrt(double x);   // CRT 0x001F91A8 (config/symbols.d/VectorMath.tsv); result in ST0
// The empty script function (`return 0`): every level's default update and
// actor callback; the linker folded all copies into the one in the B2 file.
int Stub_000187A3(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x000187A3, &Stub_000187A3);
// The actor script getter that gives every actor the empty callback (B2 file).
int LevelScript_GetActorScriptNone_00018F63(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x00018F63, &LevelScript_GetActorScriptNone_00018F63);
// A script function that only looks up the actor's zone index (B3 file).
int LevelScript_ZoneIndexOnly_000191E7(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x000191E7, &LevelScript_ZoneIndexOnly_000191E7);
PON_REF(0x00018FA6, &LsActor::IsInZone_00018FA6);
PON_REF(0x00019817, &LsAgent::RemoveFlags_00019817);
PON_REF(0x00099AEB, &LsAgent::EnqueueAt_00099AEB);
PON_REF(0x00099FC7, &LsAgent::EnqueueMove_00099FC7);
PON_REF(0x000110C1, &LsActor::ClearTriggerFlag_000110C1);
PON_REF(0x0002A91B, &LsActor::Fn_0002A91B);
PON_REF(0x000273BD, &LsActor::Fn_000273BD);
// MainScript.cpp helpers (AITutorialScript.cpp's names): a space warp created unless
// *handle holds one, moved, given its parameters; a particle effect started at a position.
void* Script_CreateSpaceWarp_0002B657(s32 type, const Vec3* pos, s32 a3, s32 a4, void** handle);
void Script_SetSpaceWarpPos_0002B67F(void* warp, const Vec3* pos);
void Script_SetSpaceWarpParams_0002B691(void* warp, f32 strength, f32 a2, f32 a3);
s32 Script_StartParticle_0002B6B9(s32 effect, const Vec3* pos, s32 a3, s32 a4, u32 flags, s32 a6, s32* handle);
PON_REF(0x0002B657, &Script_CreateSpaceWarp_0002B657);
PON_REF(0x0002B67F, &Script_SetSpaceWarpPos_0002B67F);
PON_REF(0x0002B691, &Script_SetSpaceWarpParams_0002B691);
PON_REF(0x0002B6B9, &Script_StartParticle_0002B6B9);
x87 __thiscall Vec3_Distance_00011030(const Vec3* self, const Vec3* other);   // AITutorialScript.cpp
PON_REF(0x00011030, &Vec3_Distance_00011030);
// MainScript.cpp helpers (cdecl): the position of trigger `trigger` of zone `zone`;
// object `i` linked to a trigger (NULL when out of range or the trigger is flagged
// 0x32 in +0x32); hide (flag 0x80) or show an object (platform callback 0x002EF31C).
Vec3 Script_TriggerPos_0002B5AB(LsGame* game, s32 zone, s32 trigger);
LsBgObject* Script_TriggerObject_0002B4E8(LsZone* zone, LsTrigger* trigger, s32 i);
void Script_SetObjectHidden_0002B71B(LsBgObject* obj, bool hide);
PON_REF(0x0002B5AB, &Script_TriggerPos_0002B5AB);
PON_REF(0x0002B4E8, &Script_TriggerObject_0002B4E8);
PON_REF(0x0002B71B, &Script_SetObjectHidden_0002B71B);
PON_REF(0x0002B934, &LsActor::Fn_0002B934);
// MainScript.cpp helpers (cdecl; meanings not established): 0x0002B615 forwards
// (level, a2, a3) to 0x000B1DB7; 0x0002B575 finds an actor in the actor lists
// by (a2, a3); 0x00024347 sets a camera tweaker up for the player.
void Script_Fn_0002B615(LsGame* game, s32 a2, s32 a3);
LsActor* Script_FindActor_0002B575(LsGame* game, s32 a2, s32 a3);
int Script_CameraTweak_00024347(LsGame* game, LsActor* actor, LsState* state, void* data);
PON_REF(0x0002B615, &Script_Fn_0002B615);
PON_REF(0x0002B575, &Script_FindActor_0002B575);
PON_REF(0x00024347, &Script_CameraTweak_00024347);
// B13 file.
void B13_SetClipPlanes(f32 nearClip, f32 farClip);
PON_REF(0x00017E3F, &B13_SetClipPlanes);
// The getter that gives every actor the empty callback without asking IsPlayer (B3 file).
int LevelScript_GetActorScriptEmpty_0001932C(LsGame* game, LsActor* actor, LsState* state, LsScriptFn* out, s32 id);
PON_REF(0x0001932C, &LevelScript_GetActorScriptEmpty_0001932C);
// The shared empty function (`ret`; MainScript.cpp's range, also named DebugDrawSweep):
// installed as an empty level event callback.
void LsEvent_Empty_00023ECD(s32 id);
PON_REF(0x00023ECD, &LsEvent_Empty_00023ECD);
// The empty level condition (`return false`), B13 file.
u8 LsCondition_False_00018760(LsGame* game, LsActor* actor, s32 id);
PON_REF(0x00018760, &LsCondition_False_00018760);
