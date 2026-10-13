// FightAI.h - the melee fight AI of an actor ("FightAI", 0x4B4 bytes at
// actor AI +0x864) with its moods, strategies and moves, and the views of the
// actor objects it uses. The other types of the same translation unit
// (functions 0x00056CDB-0x000629AC: cloth simulation, fight triangle FightCom)
// are in FightTriangle.h.
//
// File: Z:\M3\Code\AnimEd\FightAI.cpp (__FILE__ of the allocation in the
// creator 0x00062925, debug name "NEWFightAI"). The class name follows that
// label; member and method names are descriptive, "hypothesis" marks
// unconfirmed interpretations.
//
// The actor and its AI object are declared here as local views (only the
// fields this file uses), like the other files that use them (SX3Player.h,
// gameRimExeAI.h, WeaponStats.h): the actor and AI classes themselves are not
// reconstructed yet.
#pragma once
#include <pon/pon.h>

#include "unknown/GamePointers.h"
#include "unknown/Vec3.h"
#include "unknown/VectorMath.h"

class FightAI;
struct FightActor;
struct FightActorAI;
struct FightBrain;
struct FightAgent;
struct NavPoly;                 // FightTriangle.h

// ---- actor views -----------------------------------------------------------------------
struct FightActorClass {        // actor+0x144: the actor's class description
    u8 m_00[4];
    char name[0x24];            // 0x04: printed with %s
    u8 m_28[0x2C - 0x28];
    s32 type;                   // 0x2C: weapon type (Weapon_IsGun)
    u8 m_30[0x44 - 0x30];
    u32 charType;               // 0x44: matched with FightStrategy::classMask
};
PON_OFFSET(FightActorClass, name, 0x04);
PON_OFFSET(FightActorClass, charType, 0x44);

struct FightActor {
    u8 m_000[0x60];
    Vec3 dir;                   // 0x060: facing (the fight triangle faces away from it without a target)
    u8 m_06C[0x80 - 0x6C];
    FightActor* next;           // 0x080: next actor in gamepointers' lists (+0x14C)
    u8 m_084[0x88 - 0x84];
    u32 m_flags88;              // 0x088: 4: held (weapons are only disarmed without it)
    u8 m_08C[0x94 - 0x8C];
    s32 m_094;                  // 0x094: frame counter (the fight triangle updates when % 5 == 0)
    u8 m_098[0xA0 - 0x98];
    u32 m_flagsA0;              // 0x0A0: 0x40000 set by StartFight_0005E7F1
    u8 m_0A4[0xB0 - 0xA4];
    s32 m_0B0[4];               // 0x0B0: cleared when a strategy starts (ChooseStrategy)
    u8 m_0C0[0xCC - 0xC0];
    Vec3 pos;                   // 0x0CC
    u8 m_0D8[0x144 - 0xD8];
    FightActorClass* m_class;   // 0x144
    s32 m_148;
    s32 id;                     // 0x14C: "Actor %d", "EntityID %d"
    u8 m_150[0x16C - 0x150];
    FightBrain* m_brain;        // 0x16C
    u8 m_170[0x178 - 0x170];
    FightActorAI* ai;           // 0x178
    u8 m_17C[0x1A0 - 0x17C];
    void* m_team;               // 0x1A0
    u8 m_1A4[0x3C0 - 0x1A4];
    f32 health;                 // 0x3C0: set from the mood's HpMax (0x0005AF0F, 0x000615C2)
    f32 maxHealth;              // 0x3C4: the mood's HpMax (0x0005A932)
    u8 m_3C8[0x41C - 0x3C8];
    FightActor* weapon41C;      // 0x41C: held weapon actors (WeaponStats.h)
    FightActor* weapon420;      // 0x420
    u8 m_424[0x4A8 - 0x424];
    class FightCom* fightCom;   // 0x4A8: the actor's fight triangle (FightTriangle.h)

    bool IsPlayer_000AF083();               // this == gamepointers->playerActor
    void Fn_000B4C89(f32 value);            // gets the mood's +0x24 (as a float)
};
PON_REF(0x000AF083, &FightActor::IsPlayer_000AF083);
PON_REF(0x000B4C89, &FightActor::Fn_000B4C89);
PON_OFFSET(FightActor, health, 0x3C0);
PON_OFFSET(FightActor, fightCom, 0x4A8);
PON_OFFSET(FightActor, pos, 0xCC);
PON_OFFSET(FightActor, m_class, 0x144);
PON_OFFSET(FightActor, id, 0x14C);
PON_OFFSET(FightActor, ai, 0x178);
PON_OFFSET(FightActor, m_team, 0x1A0);

// actor+0x16C (gameRimExeAI.h: RimActorBrain); the fields ApplyMood sets.
struct FightBrain {
    u8 m_000[0x5C];
    FightAgent* agent;          // 0x05C
    u8 m_060[0xC0 - 0x60];
    f32 m_0C0;                  // 0x0C0: mood +0x2C
    f32 m_0C4;                  // 0x0C4: mood +0x3C / 100
    f32 m_0C8;                  // 0x0C8: mood +0x2E
    u8 m_0CC[0x1B4 - 0xCC];
    FightActor* m_1B4;          // 0x1B4: the actor it fights when its AI has no target (FightCom::PlaceSlots; hypothesis)
    u8 m_1B8[0x210 - 0x1B8];
    f32 m_210;                  // 0x210: mood +0x2A / 100
    Vec3 m_214;                 // 0x214: FightCom::DirectFighters measures the slot's distance to it (hypothesis: move goal)
    u8 m_220[0x270 - 0x220];
    s32 motionLevel;            // 0x270: "RIM Set Motion Level"
    u8 m_274[0x314 - 0x274];
    s8 m_314;                   // 0x314: 5: the agent's 0x00097945 runs when the AI leaves the fight
    s8 m_315;                   // 0x315: 5 (and 1) tested by FightCom::DirectFighters
    u8 m_316[0x318 - 0x316];
    f32 m_318;                  // 0x318: mood +0x38 (-2: g_brain318Default)
    f32 meleeVortex;            // 0x31C: "RIM OverrideMeleeVortex"; mood +0x36 (-2: default)
    f32 m_320;                  // 0x320: mood +0x3A

    // brain+0x1FC + frames >= gamepointers+0x6B0. A bool tested as a byte by the
    // callers (u8 here: clang would test bit 0 only).
    u8 TimeReached_00083751(s32 frames);
    u8 Fn_000836DE();           // FightCom::DirectFighters: a fighter moves only when true
};
PON_REF(0x00083751, &FightBrain::TimeReached_00083751);
PON_REF(0x000836DE, &FightBrain::Fn_000836DE);
PON_OFFSET(FightBrain, m_1B4, 0x1B4);
PON_OFFSET(FightBrain, m_214, 0x214);
PON_OFFSET(FightBrain, m_315, 0x315);
PON_OFFSET(FightBrain, agent, 0x5C);
PON_OFFSET(FightBrain, m_210, 0x210);
PON_OFFSET(FightBrain, motionLevel, 0x270);
PON_OFFSET(FightBrain, meleeVortex, 0x31C);

// brain+0x5C: the actor's AI agent (gameRimExeAI.h: RimAIAgent).
struct FightAgent {
    u8 m_000[0x0A];
    u8 m_00A;                   // 0x00A: bits 0xC0 stop CanFight outside level type 4
    u8 m_00B[0x84 - 0x0B];
    u32 m_084;                  // 0x084: with +0x8C: bit 27 stops DecideMove, bit 28 allows only triangle moves
    u8 m_088[0x8C - 0x88];
    u32 m_08C;
    u8 m_090[0x238 - 0x90];
    u8 m_238;                   // 0x238: mood +0x41
    u8 m_239;                   // 0x239: mood +0x40
    u8 m_23A[0x244 - 0x23A];
    NavPoly* m_244;             // 0x244: the nav polygon the actor stands on (FightCom::Rebuild; hypothesis)
    u8 m_248[0x25C - 0x248];
    s16 m_25C;                  // 0x25C: passed to the nav poly path test (FightCom::UpdateSlot)
    u8 m_25E[0x264 - 0x25E];
    u8 m_264;                   // 0x264: low byte of the slot's +0x3C (GoToFreeSlot)
    u8 m_265;                   // 0x265: low byte of the slot's +0x40
    u8 m_266[0x2D4 - 0x266];
    s32 m_2D4;                  // 0x2D4: mood +0x30
    s32 m_2D8;                  // 0x2D8: mood +0x4E
    s32 weaponPickupPercent;    // 0x2DC: "SetWeaponPickupPercent"; mood +0x47
    f32 m_2E0;                  // 0x2E0: mood +0x3E / 100
    u8 m_2E4[0x31C - 0x2E4];
    u8 m_31C;                   // 0x31C: non-zero: CanFight is false
    u8 m_31D[0x330 - 0x31D];
    u32 m_flags330;             // 0x330: mood flags (FightMood +0x5C-0x6B)

    void FlagsChanged_00097AA5();           // called after ApplyMood changed m_flags330
    // Queues an AI command with a position (gameRimExeAI.h: EnqueueAt; ret 0x14).
    void EnqueueAt_00099AEB(Vec3 pos, s32 type, s32 a);
    void Fn_00097945(s32 a, s32 b, s32 c);  // gameRimExeAI.h: RimAIAgent::Fn_00097945
};
PON_REF(0x00097AA5, &FightAgent::FlagsChanged_00097AA5);
PON_REF(0x00097945, &FightAgent::Fn_00097945);
PON_REF(0x00099AEB, &FightAgent::EnqueueAt_00099AEB);
PON_OFFSET(FightAgent, m_31C, 0x31C);
PON_OFFSET(FightAgent, m_244, 0x244);
PON_OFFSET(FightAgent, m_25C, 0x25C);
PON_OFFSET(FightAgent, m_238, 0x238);
PON_OFFSET(FightAgent, m_2D4, 0x2D4);
PON_OFFSET(FightAgent, m_flags330, 0x330);

// actor AI +0x6D4: the running animation action (gameRimExeAI.h: RimAnimState).
struct FightAnimAction {
    u8 m_00[2];
    s16 id;                     // 0x02
};
struct FightAnimState {
    u8 m_00[0x34];
    FightAnimAction* action;    // 0x34
    u8 m_38[0x44 - 0x38];
    u32 m_flags44;              // 0x44
    u8 m_48[0x60 - 0x48];
    s32 m_60;                   // 0x60: non-zero: busy (hypothesis)
};
PON_OFFSET(FightAnimState, action, 0x34);
PON_OFFSET(FightAnimState, m_60, 0x60);

struct FightActorAI {           // actor+0x178
    u8 m_000[0x1C8];
    s32 m_1C8;                  // 0x1C8: non-zero: no block reaction (ReactToStrike)
    u8 m_1CC[0x1F4 - 0x1CC];
    s32 m_1F4;                  // 0x1F4: compared with 5..8 by Fn_0005E740
    u8 m_1F8[0x260 - 0x1F8];
    // 0x260-0x270: tested against 0 before the AI may act (gameRimExeAI.h: four values
    // tested by 0x00119135); hypothesis: recovery timers.
    f32 m_260;
    f32 m_264;
    f32 m_268;
    f32 m_26C;
    f32 m_270;
    u8 m_274[0x290 - 0x274];
    f32 m_290;                  // 0x290: compared with g_fightAI_2CFA58 (15) by ReactToGrapple
    f32 m_294;
    u8 m_298[0x2B4 - 0x298];
    f32 shortStun;              // 0x2B4: "IsShortStunned" while > 0 (gameRimExeAI.h)
    f32 stun;                   // 0x2B8: stunned while > 0 (gameRimExeAI.h)
    u8 m_2BC[0x41C - 0x2BC];
    FightActor* actor;          // 0x41C: the AI's actor
    u8 m_420[0x5D4 - 0x420];
    u32 m_flags5D4;             // 0x5D4: 0x4 set by StartFight_0005E7F1; 0x400600 stop it
    u32 m_flags5D8;             // 0x5D8: 0x20000 (byte 0x5DA bit 1) tested by StartFight_0005E7F1
    u8 m_5DC[0x5E0 - 0x5DC];
    u32 m_flags5E0;             // 0x5E0
    u8 m_5E4[0x5E8 - 0x5E4];
    s32 m_5E8;                  // 0x5E8: 0x2A: evades go in direction 1 (PerformMove)
    u8 m_5EC[0x660 - 0x5EC];
    FightActorAI* m_660;        // 0x660: AI of the actor it targets (gameRimExeAI.h)
    u8 m_664[0x668 - 0x664];
    FightActorAI* m_668;        // 0x668: compared with the AI fighting it (BlockCombo)
    u8 m_66C[0x674 - 0x66C];
    s32 m_674;
    u8 m_678[0x680 - 0x678];
    FightActorAI* master;       // 0x680 (gameRimExeAI.h)
    FightActorAI* slave;        // 0x684
    u8 m_688[0x6D4 - 0x688];
    FightAnimState* animState;  // 0x6D4
    u8 m_6D8[0x864 - 0x6D8];
    FightAI* fightAI;           // 0x864
    s32 lastDamageType;         // 0x868: "LastDamageType" (gameRimExeAI.h)

    // Methods of the actor AI that live in FightAI.cpp.
    void DeleteFightAI();                           // 0x0005E7C6
    void SetFightMoodForClass(u32 actorClass);      // 0x0005E7DF
    void StartFight_0005E7F1();                     // 0x0005E7F1 (name: hypothesis)
    void CreateFightAI();                           // 0x00062925 ("NEWFightAI")

    // Another file: true when `other` ... (hypothesis: blocked by a third actor).
    bool Fn_0006D63C(FightActorAI* other, s32 a2);
};
PON_REF(0x0006D63C, &FightActorAI::Fn_0006D63C);
PON_OFFSET(FightActorAI, m_1F4, 0x1F4);
PON_OFFSET(FightActorAI, m_260, 0x260);
PON_OFFSET(FightActorAI, stun, 0x2B8);
PON_OFFSET(FightActorAI, actor, 0x41C);
PON_OFFSET(FightActorAI, master, 0x680);
PON_OFFSET(FightActorAI, animState, 0x6D4);
PON_OFFSET(FightActorAI, m_flags5D4, 0x5D4);
PON_OFFSET(FightActorAI, m_flags5E0, 0x5E0);
PON_OFFSET(FightActorAI, fightAI, 0x864);

// ---- moods ----------------------------------------------------------------------------
// One move of a mood (4 bytes; 0x0005D31A reads move k's record by a switch).
struct FightMoodMove {
    s16 value;                  // 0x0: converted to float (hypothesis: weight / chance)
    s8 m_2;
    s8 m_3;
};
PON_SIZE(FightMoodMove, 4);

// A mood record (0x1C4 bytes, "moodsheet (excel)"): the table at 0x002F3A08
// holds the moods of the mood sheet; FightAI+0x10 holds the actor's base mood
// with its mood layers and the script layer merged in (0x0005AF0F: every field
// that is not -1 in a layer overrides the field). Names are by offset unless
// a use is known; FightAI::ApplyMood (0x0005A932) copies many fields to the
// actor's brain (actor+0x16C) and AI agent (brain+0x5C).
struct FightMood {
    char name[0x10];            // 0x000: mood sheet name ("ScriptAI" for the script layer)
    s32 id;                     // 0x010: mood id (FightAI::m_moodType for base moods)
    s32 kind;                   // 0x014: 0, 1 and 6 are base moods (0x0005C20D)
    s32 hpMax;                  // 0x018: maximum health ("HpMax"): actor+0x3C4, health actor+0x3C0
    s32 m_1C;
    s32 m_20;
    s32 m_24;                   // 0x024: passed (as a float) to the actor's 0x000B4C89
    s16 m_28;
    s16 m_2A;                   // 0x02A: brain+0x210 = m_2A * 0.01
    s16 m_2C;                   // 0x02C: brain+0x0C0
    s16 m_2E;                   // 0x02E: brain+0x0C8
    s16 m_30;                   // 0x030: agent+0x2D4
    s16 m_32;
    s16 m_34;
    s16 m_36;                   // 0x036: brain+0x31C ("MeleeVortex"); -2: default
    s16 m_38;                   // 0x038: brain+0x318; -2: default
    s16 m_3A;                   // 0x03A: brain+0x320
    s16 m_3C;                   // 0x03C: brain+0x0C4 = m_3C * 0.01
    s16 m_3E;                   // 0x03E: agent+0x2E0 = m_3E * 0.01
    s8 m_40;                    // 0x040: agent+0x239
    s8 m_41;                    // 0x041: agent+0x238
    s8 m_42;                    // 0x042: agent flag 0x4000
    s8 m_43, m_44, m_45, m_46;
    s8 m_47;                    // 0x047: agent+0x2DC ("WeaponPickupPercent")
    s8 m_48, m_49;
    s16 m_4A, m_4C;
    s8 m_4E;                    // 0x04E: agent+0x2D8
    s8 m_4F;                    // 0x04F: brain+0x270 ("MotionLevel") when > 0
    s8 m_50, m_51;
    s16 m_52, m_54, m_56;
    s8 m_58, m_59, m_5A, m_5B;
    // 0x05C-0x06B: agent flags (+0x330) set or cleared by ApplyMood unless the
    // bit is in FightAI::m_scriptLocks: 0x5C 0x20, 0x5D 0x2, 0x5E 0x100,
    // 0x5F 0x400000, 0x60 0x80, 0x61 0x40000, 0x62 0x200, 0x63 0x40,
    // 0x64 0x2000000, 0x66 0x20000, 0x67 0x8000, 0x69 0x1000000, 0x6A 0x10000,
    // 0x6B 0x4000000 (0x6B is not merged).
    s8 m_5C, m_5D, m_5E, m_5F, m_60, m_61, m_62, m_63;
    s8 m_64, m_65, m_66, m_67, m_68, m_69, m_6A, m_6B;
    s8 m_6C, m_6D, m_6E, m_6F, m_70, m_71, m_72, m_73;   // 0x70, 0x72, 0x73 are not merged
    s16 m_74, m_76, m_78, m_7A;
    s8 m_7C, m_7D, m_7E, m_7F, m_80, m_81, m_82, m_83;
    s8 m_84, m_85, m_86, m_87, m_88, m_89, m_8A, m_8B;
    s8 m_8C, m_8D, m_8E, m_8F, m_90, m_91, m_92, m_93;
    s8 m_94, m_95, m_96, m_97, m_98, m_99, m_9A, m_9B;
    s8 m_9C, m_9D, m_9E, m_9F, m_A0, m_A1, m_A2, m_A3;   // 0xA2 is not merged
    s16 m_A4, m_A6, m_A8;
    s8 m_AA, m_AB, m_AC, m_AD, m_AE, m_AF, m_B0, m_B1, m_B2, m_B3;
    FightMoodMove moves[68];    // 0x0B4
};
PON_OFFSET(FightMood, hpMax, 0x18);
PON_OFFSET(FightMood, m_40, 0x40);
PON_OFFSET(FightMood, m_4A, 0x4A);
PON_OFFSET(FightMood, m_5C, 0x5C);
PON_OFFSET(FightMood, m_74, 0x74);
PON_OFFSET(FightMood, m_A4, 0xA4);
PON_OFFSET(FightMood, m_AA, 0xAA);
PON_OFFSET(FightMood, moves, 0xB4);
PON_SIZE(FightMood, 0x1C4);

// ---- strategies -------------------------------------------------------------------------
// A strategy record (0x28 bytes; table at 0x002F3A18, count 0x002F3A1C).
struct FightStrategy {
    u8 m_00[0x10];
    u32 classMask;              // 0x10: compared with the actor class's +0x44
    s8 type;                    // 0x14: PickStrategy's argument (7: no group)
    s8 groupA;                  // 0x15: StrategyGroup: (groupA << 16) | groupB
    s8 groupB;                  // 0x16
    // 0x17: actor events RunStrategy raises one per step (-1 ends); the first is
    // also the strategy's kind (StrategyToMoveKind / StrategyToActorFlags).
    s8 events[10];
    s8 weight0;                 // 0x21: weight in phase 0 (FightMood +0x6D)
    s8 weight1;                 // 0x22
    s8 weight2;                 // 0x23
    s16 weight3;                // 0x24
    s16 weight4;                // 0x26
};
PON_OFFSET(FightStrategy, classMask, 0x10);
PON_OFFSET(FightStrategy, weight3, 0x24);
PON_SIZE(FightStrategy, 0x28);

// A move sequence (0x18 bytes; table at 0x002F3A20, count 0x002F3A24): the
// moves DecideMove tries in order.
struct FightMoveSequence {
    s32 moves[6];
};
PON_SIZE(FightMoveSequence, 0x18);

// ---- FightAI ------------------------------------------------------------------------------
class FightAI {
public:
    FightAI(s32 moodType, FightActorAI* owner);    // 0x00061435

    // moods
    void ApplyMood();                               // 0x0005A932: merged mood -> brain / agent
    void UpdateMood(bool setHealth);                // 0x0005AF0F: merges base, layers, script layer
    void SetFightMessage(u32 bits);                 // 0x0005C200
    bool IsBaseMood(s32 index);                     // 0x0005C20D: table entry's kind is 0, 1 or 6
    s32 FindBaseMoodIndex(s32 type);                // 0x0005C238: searches m_moodType (not `type`)
    bool SetBaseMood(bool useDefault);              // 0x0005C26A
    void SetBaseMoodForClass(u32 actorClass);       // 0x0005C35F
    s32 FindMoodLayer(s32 id);                      // 0x0005C9E2: -2 for the base mood, -1: none
    FightMood* FindMood(s32 id, s32* index);        // 0x0005CA20: in the mood table
    void ResetScriptMood(bool update);              // 0x0005FBC9
    void RemoveMoodLayer(s32 id);                   // 0x0005FE0C: -1: all
    void AddMoodLayer(s32 id, bool setHealth);      // 0x000615C2
    void AdaptToDamage(s32 damageType);             // 0x0005A6BD: m_damageAdapt grows per damage type

    // strategies and moves
    s32 StrategyGroup(const struct FightStrategy* strategy);  // 0x0005CA67
    s32 MoveMoodChance(s32 kind);                   // 0x0005CAC8: mood byte per move kind, -1: none
    bool CheckOpponentMessage20();                  // 0x0005CB37
    bool IsMoveKind4To6(s32 kind);                  // 0x0005CB94 (does not use this)
    s32 RandomBelow(s32 n);                         // 0x0005CBB0: rand() % n (does not use this)
    bool IsBusy(u32 checks);                        // 0x0005DF94: checks bits 1, 2, 4 (-1: all)
    void ClearPending(bool all);                    // 0x0005E086
    s32 StrategyToMoveKind(s32 strategy);           // 0x0005E13A (does not use this)
    u32 StrategyToActorFlags(s32 strategy);         // 0x0005E1AC: -1: none (does not use this)
    void ResetMove();                               // 0x0005E234
    bool CountDown428();                            // 0x0005E5A2: always true
    bool IsIdle26C(FightActorAI* ai);               // 0x0005E6AE: ai->m_26C == 0
    bool Fn_0005E6D0(FightActorAI* ai);
    bool Fn_0005E740(FightActorAI* ai);
    bool PickStrategy(s32 type);                    // 0x0005FEEE
    bool ChooseStrategy();                          // 0x0006016D: false when a strategy started
    x87 RandomStatRange();                          // 0x00060270: mood +0x7A..+0x78 scaled by brain stats 9 / 10
    bool CheckAttackDelay();                        // 0x0005E27A: counts m_43C (ms) down while the AI could act
    bool CheckMove();                               // 0x0005E45E: drops the current move unless the AI can act
    s32 GoToFreeSlot();                             // 0x0005E5ED: slot 1-3 of the opponent's triangle, -1: none
    bool CanFight();                                // 0x00060932: also advances m_490 by the frame scale
    void HandleMessages();                          // 0x0005FC1E: hit reactions, fight messages 1 / 2
    void DecayDamageAdapt();                        // 0x00060739: m_damageAdapt[i] -= mood byte * 0.001
    bool EnterFight();                              // 0x00060F2C: fight messages 8 / 0x10; false: a strategy started
    bool TryDodge_0005CBBF();                       // 0x0005CBBF: move 10-12 when the opponent's +0x26C timer is 0
    bool ReactToGrapple_0005CD29();                 // 0x0005CD29: move 1 (or a disarm) on the opponent's +0x268 timer
    bool ReactToStrike_0005D00E();                  // 0x0005D00E: block (move 0) or evade (10-12) on +0x260
    s32 GetMoveParams(s32 move, f32* value, f32* b3, f32* b2, bool scaleByPlayer);   // 0x0005D31A
    bool DecideMove(s32 sequence);                  // 0x00060325: "Actor %d decided to do move %d"
    bool RunStrategy();                             // 0x00060A3C: one event of the strategy per step (m_4B1)
    bool MayAttack();                               // 0x000610A6: path to the opponent clear, no other attacker busy
    void PerformMove(s32 move, s32 unused);         // 0x00061725: "Actor %d successfully performs ..."
    bool BlockCombo();                              // 0x00061D03: "block combo chain %d executed ..."
    bool SelectOpponent();                          // 0x0006230E: m_39C / m_3A0; false while others attack
    void Update(s32 mode);                          // 0x000626CE: once per frame (mode: m_3A8)

    FightActorAI* m_owner;      // 0x000
    FightMood* m_baseMood;      // 0x004: entry of the mood table
    FightStrategy* m_strategy;  // 0x008: picked by PickStrategy
    FightMood* m_newMood;       // 0x00C: the mood AddMoodLayer works on
    FightMood m_mood;           // 0x010: the merged mood (0x0005AF0F)
    FightMood m_scriptMood;     // 0x1D4: "ScriptAI" layer, merged last (all fields -1 when reset)
    u32 m_scriptLocks;          // 0x398: agent flags ApplyMood leaves alone
    FightActorAI* m_39C;        // 0x39C: compared with other actors' AI (hypothesis: the opponent)
    FightActor* m_3A0;          // 0x3A0: compared with the owner's actor (ReactToGrapple)
    s32 m_moodType;             // 0x3A4: id of the base mood in the table (0x8D: default)
    s32 m_3A8;                  // 0x3A8: Update's argument
    s32 m_3AC;
    u8 m_3B0;
    u8 m_3B1;
    u8 m_3B2;
    u8 m_3B3;
    f32 m_3B4[16];              // 0x3B4: 250 each, then 306, 230, 560, [4] 320, [10] 50, [11] -30
    s8 m_moodCount;             // 0x3F4: mood layers (at most 10)
    u8 m_3F5[3];
    FightMood* m_moodStack[10]; // 0x3F8: mood layers, the last one on top
    u8 m_420;
    u8 m_421;
    u8 m_422[0x428 - 0x422];
    s32 m_428;                  // 0x428: CountDown428 runs while > 0 (gameRimExeAI.h: cleared by command 0x93)
    s32 m_42C;                  // 0x42C: frames counted up to mood +0x76 * 0.03
    u8 m_430[0x434 - 0x430];
    f32 m_434;
    s32 m_438;
    f32 m_43C;
    u32 m_fightMessages;        // 0x440: SetFightMessage bits
    s32 m_444;                  // 0x444: slot in the opponent's fight triangle (FightCom::PlaceSlots);
                                //        -1: none, 6: waiting for a slot
    s32 m_448;                  // 0x448: m_444 before the last placement
    s32 m_44C;                  // 0x44C: placements in a row with the same m_444
    s32 m_450;                  // 0x450: 1 sets the slot's m_08 (FightCom::PlaceSlots)
    s32 m_454;                  // 0x454: copy of m_488 after a counted block
    s32 m_458;                  // 0x458: frames until the next hit reaction roll (HandleMessages)
    // 0x45C: grows by a mood byte per hit of a damage type (AdaptToDamage), at most
    // 100 - another mood byte; index: damage types 1, 0, 2, 5, 4, 6, 8, 9, 10.
    f32 m_damageAdapt[9];
    s8 m_480;
    s8 m_481;
    u8 m_482;                   // 0x482: the short-stun evade was rolled (SelectOpponent)
    u8 m_483;
    s32 m_484;                  // 0x484: compared with the opponent's animation action id
    s32 m_488;
    f32 m_48C;                  // 0x48C: frame scale summed by HandleMessages
    f32 m_490;                  // 0x490: frame scale summed by CanFight (time since the last move, hypothesis)
    f32 m_494;                  // 0x494: the attack delay DecideMove drew (copy of m_43C)
    s32 m_498;
    s32 m_49C;
    s32 m_4A0;
    s32 m_4A4;
    u8 m_4A8[0x4AC - 0x4A8];
    s32 m_4AC;                  // 0x4AC: non-zero: no strategy of type 7 when entering a fight
    u8 m_4B0;
    u8 m_4B1;
    u8 m_4B2[2];
};
PON_OFFSET(FightAI, m_mood, 0x10);
PON_OFFSET(FightAI, m_scriptMood, 0x1D4);
PON_OFFSET(FightAI, m_scriptLocks, 0x398);
PON_OFFSET(FightAI, m_39C, 0x39C);
PON_OFFSET(FightAI, m_moodType, 0x3A4);
PON_OFFSET(FightAI, m_3B4, 0x3B4);
PON_OFFSET(FightAI, m_moodCount, 0x3F4);
PON_OFFSET(FightAI, m_moodStack, 0x3F8);
PON_OFFSET(FightAI, m_fightMessages, 0x440);
PON_OFFSET(FightAI, m_490, 0x490);
PON_OFFSET(FightAI, m_damageAdapt, 0x45C);
PON_OFFSET(FightAI, m_4B0, 0x4B0);
PON_SIZE(FightAI, 0x4B4);
