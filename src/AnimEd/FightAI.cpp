// FightAI.cpp - the melee fight AI (Z:\M3\Code\AnimEd\FightAI.cpp, functions
// 0x00056CDB-0x000629AC): moods, strategies, moves, block combos, the update
// and the creator. See FightAI.h and docs/findings/FightAI.md.
#include "FightAI.h"

#include <pon/crt.h>

#include "FightTriangle.h"

#include "Matrix/Shared/General/SX3Player.h"
#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"
#include "unknown/WeaponStats.h"

#define FIGHTAI_FILE "Z:\\M3\\Code\\AnimEd\\FightAI.cpp"

// ---- externals -------------------------------------------------------------------------
// Tracked operator new (SXAlloc.cpp, 0x00046D5B). Declared non-throwing so that
// the result is tested for NULL before the constructor runs, as MSVC does.
void* operator new(unsigned int size, const char* file, int line) throw();
void operator delete(void* p);   // 0x0004697B (SXAlloc.cpp)

extern "C" {
int rand();                                                     // 0x001F9A11 (symbols.d/Perlin.tsv)
int sprintf(char* buffer, const char* format, ...);             // 0x001FA2C8
}

// The empty function debug labels go to (DebugDrawSweep in SX3Collide.cpp).
void DebugLabel_00023ECD(void* object, const char* label);
PON_REF(0x00023ECD, &DebugLabel_00023ECD);

// Resets the brain's fight parameters when the mood layers are cleared (another file).
void Brain_ResetMood_000857D2(FightBrain* brain);
PON_REF(0x000857D2, &Brain_ResetMood_000857D2);

// A stat of the brain's class and the difficulty (table 0x002D09B8, another
// file); the float stays in ST0 (config/callee_types.d/FlightFight.tsv).
x87 Brain_GetStat_00021E6B(FightBrain* brain, s32 stat);
PON_REF(0x00021E6B, &Brain_GetStat_00021E6B);

// Seconds since the last frame (platform interface 0x002EEC88 + 0xA4).
extern f32 g_frameTime_002EED2C;
PON_REF(0x002EED2C, &g_frameTime_002EED2C);

// The frame-time scale of CanFight: viewport +0x2B0 over 0x002EECA4.
struct FightViewport {
    u8 m_000[0x2B0];
    f32 m_2B0;
};
extern FightViewport* g_fightViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_fightViewport_002EEC5C);
extern f32 g_frameTime_002EECA4;
PON_REF(0x002EECA4, &g_frameTime_002EECA4);

// Raises an actor event (hypothesis: 0x00086C6A sets bit `event` < 32 of the
// actor's AI events; another file).
void Actor_Event_00086C6A(FightActor* actor, s32 event, s32 a3);
PON_REF(0x00086C6A, &Actor_Event_00086C6A);

// The player's move scale: the player's FightAI mood +0x4A / 100, times its
// +0x5C / 100 while the player's AI has flag 0x100 (another file; a float in
// ST0, config/callee_types.d/FightAI.tsv).
x87 PlayerMoveScale_000AFE45();
PON_REF(0x000AFE45, &PlayerMoveScale_000AFE45);

// Whether actor `a` can reach `b` (mode 5; another file, hypothesis).
bool Actor_CanReach_00083602(FightActor* a, FightActor* b, s32 mode, s32 a4);
PON_REF(0x00083602, &Actor_CanReach_00083602);

// Actor function used for evades of class 0x300005 (another file).
void Actor_Fn_00086CE0(FightActor* actor);
PON_REF(0x00086CE0, &Actor_Fn_00086CE0);

// A word of the flight-fight file (FlightFight.cpp: g_flySmithChase), cleared
// by every performed move.
extern s32 g_fightAI_2F3AB8;
PON_REF(0x002F3AB8, &g_fightAI_2F3AB8);

// |a - b| (AITutorialScript.cpp); the CRT sqrt's ST0 result.
x87 __thiscall Vec3_Distance_00011030(const Vec3* self, const Vec3* other);

// Vec3 == (0, 0, 0) (FightAI_Geometry part of this file).
bool __thiscall Vec3_IsZero_00059611(const Vec3* v);

// Defaults of the brain values a mood leaves at -2 (another file's data;
// 0x002D085C is set by RIM GLOBAL command 0x44).
extern f32 g_meleeVortexDefault_002D085C;   // 490
extern f32 g_brain318Default_002D0814;      // 240
PON_REF(0x002D085C, &g_meleeVortexDefault_002D085C);
PON_REF(0x002D0814, &g_brain318Default_002D0814);

// ---- data ------------------------------------------------------------------------------
// Initial values of FightAI::m_3B4 (tunables, .data).
PON_DATA(0x002CFA64) f32 g_fightAI3B4_0 = 306.0f;
PON_DATA(0x002CFA68) f32 g_fightAI3B4_4 = 320.0f;
PON_DATA(0x002CFA6C) f32 g_fightAI3B4_1 = 230.0f;
PON_DATA(0x002CFA70) f32 g_fightAI3B4_2 = 560.0f;
PON_DATA(0x002CFA74) f32 g_fightAI3B4_11 = -30.0f;
PON_DATA(0x002CFA78) f32 g_fightAI3B4_10 = 50.0f;

// The mood sheet: g_moodCount records of 0x1C4 bytes (loaded by other code,
// 0x0003FC81 in SX2Game.cpp).
PON_DATA(0x002F3A08) FightMood* g_moodTable;
PON_DATA(0x002F3A0C) s32 g_moodCount;
// The strategy sheet: g_strategyCount records of 0x28 bytes (loaded by other code,
// 0x0003FCE7 in SX2Game.cpp).
PON_DATA(0x002F3A18) FightStrategy* g_strategies;
PON_DATA(0x002F3A1C) s32 g_strategyCount;

// The move sequences: g_moveSequenceCount records of 0x18 bytes (loaded by
// other code, 0x0003FD23 in SX2Game.cpp).
PON_DATA(0x002F3A20) FightMoveSequence* g_moveSequences;
PON_DATA(0x002F3A24) s32 g_moveSequenceCount;

// Tunables (.data).
PON_DATA(0x002CFA28) s32 g_strategyTimeout_2CFA28 = 60;   // RunStrategy gives up after this much frame time (m_434)
PON_DATA(0x002CFA4C) f32 g_strategyGrappleReach_2CFA4C = 65.0f;   // added to m_3B4[1] for grapple events
PON_DATA(0x002CFA48) f32 g_slotRetries_2CFA48 = 2.0f;   // MayAttack goes to a free slot after this many failed tries
PON_DATA(0x002CFA50) f32 g_fightAIDisarmStun_2CFA50 = 150.0f;   // stun after a disarm (ReactToGrapple / ReactToStrike)
PON_DATA(0x002CFA54) f32 g_fightAI_2CFA54 = 5.0f;   // compared with FightAI::m_490
PON_DATA(0x002CFA58) f32 g_fightAI_2CFA58 = 15.0f;  // compared with the opponent's +0x290 (ReactToGrapple)
PON_DATA(0x002CFA5C) f32 g_minAttackDelay_2CFA5C = 800.0f;   // m_43C is raised to this while the AI waits
PON_DATA(0x002CFA7C) f32 g_fightMaxMoveDistance_2CFA7C = 600.0f;   // no move beyond this distance (DecideMove)

// ---- test fixtures -----------------------------------------------------------------------
// `this` (a FightAI) is 0x4F000100; its owner (actor AI) 0x4E000000, the actor
// 0x4D000000 (class 0x4D800000), brain 0x4C000000, agent 0x4B000000. The mood
// table is at 0x48000000 (entries 0x1C4 apart: 0x48000000, 0x480001C4,
// 0x48000388, 0x4800054C).
// PON_FIXTURE owner: poke=0x4F000100:0x4E000000 poke=0x4E00041C:0x4D000000 poke=0x4D000144:0x4D800000
// PON_FIXTURE owner: poke=0x4D00016C:0x4C000000 poke=0x4C00005C:0x4B000000 poke=0x4D000178:0x4E000000
// PON_FIXTURE table: poke=0x002F3A08:0x48000000 poke=0x002F3A0C:{0|1|2|3|3|3}
// PON_FIXTURE table: poke=0x48000010:{0x8D|7|0x42} poke=0x48000014:{0|1|6|2|3}
// PON_FIXTURE table: poke=0x480001D4:{0x8D|7|0x42} poke=0x480001D8:{0|1|6|2|3}
// PON_FIXTURE table: poke=0x48000398:{0x8D|7|0x42} poke=0x4800039C:{0|1|6|2|3}

// ==== moods ===============================================================================
// Copies the merged mood to the actor: health limit, brain and agent values,
// and the agent flags the script layer does not lock.

// Sets or clears agent flag `bit` from a mood byte; the agent is told when the
// flag changed.
static inline void FightAgent_SetFlag(FightAgent* agent, u32 bit, s8 on) {
    if (on && !((agent->m_flags330 >> bit) & 1)) {
        agent->m_flags330 |= 1u << bit;
        agent->FlagsChanged_00097AA5();
    } else if (!on && ((agent->m_flags330 >> bit) & 1)) {
        agent->m_flags330 &= ~(1u << bit);
        agent->FlagsChanged_00097AA5();
    }
}

// PON_FIXTURE apply: use=owner poke=0x4D00016C:{0x4C000000|0x4C000000|0x4C000000|0}
// PON_FIXTURE apply: poke=0x4C00005C:{0x4B000000|0x4B000000|0x4B000000|0} poke=0x4E00041C:{0x4D000000|0x4D000000|0x4D000000|0}
// PON_FIXTURE apply: poke=0x4F000498:{0|0|0xFFFFFFFF|0x4740C362} poke=0x4B000330:int
// PON_FIXTURE apply: poke=0x4F000144:{0x00010000|0xFFFE0005|0x0000FFFE|0xFFFEFFFE} poke=0x4F000148:{0x0001FFFE|0xFFFF0003}
// PON_FIXTURE apply: poke=0x4F00015C:{0x00000101|0x00010000|0x01010101|0} poke=0x4F00016C:{0x01000100|0x00010001|0|0x01010101}
// PON_FIXTURE apply: poke=0x4F000170:{0x01000100|0x00010001|0|0x01010101} poke=0x4F000174:{0x01000100|0x00010001|0|0x01010101}
// PON_FIXTURE apply: poke=0x4F000178:{0x01000100|0x00010001|0|0x01010101} poke=0x4F00015E:{0x0000FF00|0x00000500|0}
// PON_TEST: conv=thiscall ret=void use=apply seeds=128
PON_FUNC(0x0005A932) void FightAI::ApplyMood() {
    FightActor* actor = m_owner->actor;
    if (actor == NULL)
        return;
    FightBrain* brain = actor->m_brain;
    if (brain == NULL)
        return;
    FightAgent* agent = brain->agent;
    if (agent == NULL)
        return;
    actor->maxHealth = (f32)m_mood.hpMax;
    actor->Fn_000B4C89((f32)m_mood.m_24);
    agent->m_238 = m_mood.m_41;
    agent->m_239 = m_mood.m_40;
    agent->weaponPickupPercent = m_mood.m_47;
    agent->m_2D8 = m_mood.m_4E;
    agent->m_2D4 = m_mood.m_30;
    brain->m_210 = (f32)m_mood.m_2A * 0.01f;
    brain->m_0C8 = (f32)m_mood.m_2E;
    brain->m_0C0 = (f32)m_mood.m_2C;
    brain->m_0C4 = (f32)m_mood.m_3C * 0.01f;
    agent->m_2E0 = (f32)m_mood.m_3E * 0.01f;
    brain->meleeVortex = m_mood.m_36 != -2 ? (f32)m_mood.m_36 : g_meleeVortexDefault_002D085C;
    brain->m_318 = m_mood.m_38 != -2 ? (f32)m_mood.m_38 : g_brain318Default_002D0814;
    brain->m_320 = (f32)m_mood.m_3A;
    if (m_mood.m_4F > 0)
        brain->motionLevel = m_mood.m_4F;
    if (!(m_scriptLocks & 0x100))
        FightAgent_SetFlag(agent, 8, m_mood.m_5E);
    if (!(m_scriptLocks & 0x40))
        FightAgent_SetFlag(agent, 6, m_mood.m_63);
    if (!(m_scriptLocks & 0x20))
        FightAgent_SetFlag(agent, 5, m_mood.m_5C);
    if (!(m_scriptLocks & 0x2))
        FightAgent_SetFlag(agent, 1, m_mood.m_5D);
    if (!(m_scriptLocks & 0x80))
        FightAgent_SetFlag(agent, 7, m_mood.m_60);
    if (!(m_scriptLocks & 0x40000))
        FightAgent_SetFlag(agent, 18, m_mood.m_61);
    if (!(m_scriptLocks & 0x200))
        FightAgent_SetFlag(agent, 9, m_mood.m_62);
    if (!(m_scriptLocks & 0x2000000))
        FightAgent_SetFlag(agent, 25, m_mood.m_64);
    if (!(m_scriptLocks & 0x4000000))
        FightAgent_SetFlag(agent, 26, m_mood.m_6B);
    if (!(m_scriptLocks & 0x8000))
        FightAgent_SetFlag(agent, 15, m_mood.m_67);
    if (!(m_scriptLocks & 0x1000000))
        FightAgent_SetFlag(agent, 24, m_mood.m_69);
    if (!(m_scriptLocks & 0x4000))
        FightAgent_SetFlag(agent, 14, m_mood.m_42);
    if (!(m_scriptLocks & 0x20000))
        FightAgent_SetFlag(agent, 17, m_mood.m_66);
    if (!(m_scriptLocks & 0x10000))
        FightAgent_SetFlag(agent, 16, m_mood.m_6A);
    if (!(m_scriptLocks & 0x400000))
        FightAgent_SetFlag(agent, 22, m_mood.m_5F);
}

// Rebuilds the merged mood: the base mood, then each mood layer from the
// bottom, then the script layer; every field that is not -1 in a layer
// overrides the field. HpMax also lowers the actor's health (or sets it when
// `setHealth`). Three statements of the original copy a neighbouring field
// (marked "original").
// "merge": the script layer's fields are -1 or not at random.
// PON_FIXTURE merge: poke=0x4F0002EC:{0xFFFFFFFF|100|-5|0x7FFFFFFF|0xFFFFFFFF|0|0} poke=0x4F0002F0:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0002F4:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0002F8:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F0002FC:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000300:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000304:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000308:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00030C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000310:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000314:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000318:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00031C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000320:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000324:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000328:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00032C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000330:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000334:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000338:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00033C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000340:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000344:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000348:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00034C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000350:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000354:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000358:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00035C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000360:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000364:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000368:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00036C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000370:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000374:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000378:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00037C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000380:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000384:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000388:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00038C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000390:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000394:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000398:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00039C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003A0:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003A4:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003A8:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F0003AC:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003B0:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003B4:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003B8:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F0003BC:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003C0:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003C4:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003C8:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F0003CC:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003D0:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003D4:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003D8:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F0003DC:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003E0:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003E4:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003E8:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F0003EC:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003F0:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003F4:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F0003F8:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F0003FC:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000400:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000404:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000408:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00040C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000410:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000414:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000418:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00041C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000420:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000424:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000428:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00042C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000430:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000434:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000438:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00043C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000440:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000444:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000448:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00044C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000450:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000454:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000458:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00045C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000460:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000464:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000468:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00046C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000470:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000474:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000478:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00047C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000480:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000484:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000488:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
// PON_FIXTURE merge: poke=0x4F00048C:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000490:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF} poke=0x4F000494:{0xFFFFFFFF|0|0xFFFF0000|0x0000FFFF|0xFF00FF00|0x00FF00FF|0x12345678|0xFFFFFFFF}
#define FIGHT_MOOD_MERGE(f) \
    if (src.f != -1)        \
    dst.f = src.f
// PON_TEST: conv=thiscall args=bool ret=void use=owner,merge seeds=256
// PON_TEST: poke=0x4F000104:{0x48000000|0x48000000|0x48000000|0} poke=0x4F0004F4:{0|1|2|0xFF}
// PON_TEST: poke=0x4F0004F8:0x480001C4 poke=0x4F0004FC:0x48000388 poke=0x4D0003C0:{0x43480000|0x40000000|0x7FC00000|0x80000000|0x80000000}
PON_FUNC(0x0005AF0F) void FightAI::UpdateMood(bool setHealth) {
    if (m_baseMood == NULL)
        return;
    memcpy(&m_mood, m_baseMood, sizeof(FightMood));
    for (s32 i = 0; i < m_moodCount + 1; i++) {
        FightMood src;
        memcpy(&src, i < m_moodCount ? m_moodStack[i] : &m_scriptMood, sizeof(FightMood));
        FightMood& dst = m_mood;
        if (src.hpMax != -1) {
            dst.hpMax = src.hpMax;
            f32 hp = (f32)src.hpMax;
            f32* health = &m_owner->actor->health;
            if (*health > hp || setHealth)
                *health = hp;
        }
        FIGHT_MOOD_MERGE(m_1C);
        FIGHT_MOOD_MERGE(m_20);
        FIGHT_MOOD_MERGE(m_24);
        FIGHT_MOOD_MERGE(m_28);
        FIGHT_MOOD_MERGE(m_40);
        FIGHT_MOOD_MERGE(m_41);
        FIGHT_MOOD_MERGE(m_42);
        FIGHT_MOOD_MERGE(m_44);
        FIGHT_MOOD_MERGE(m_47);
        FIGHT_MOOD_MERGE(m_48);
        FIGHT_MOOD_MERGE(m_49);
        FIGHT_MOOD_MERGE(m_2C);
        FIGHT_MOOD_MERGE(m_2E);
        FIGHT_MOOD_MERGE(m_3C);
        FIGHT_MOOD_MERGE(m_2A);
        FIGHT_MOOD_MERGE(m_30);
        FIGHT_MOOD_MERGE(m_4E);
        FIGHT_MOOD_MERGE(m_32);
        FIGHT_MOOD_MERGE(m_34);
        FIGHT_MOOD_MERGE(m_4A);
        FIGHT_MOOD_MERGE(m_4C);
        FIGHT_MOOD_MERGE(m_50);
        FIGHT_MOOD_MERGE(m_51);
        FIGHT_MOOD_MERGE(m_52);
        FIGHT_MOOD_MERGE(m_54);
        FIGHT_MOOD_MERGE(m_56);
        FIGHT_MOOD_MERGE(m_58);
        FIGHT_MOOD_MERGE(m_59);
        FIGHT_MOOD_MERGE(m_5A);
        FIGHT_MOOD_MERGE(m_5B);
        FIGHT_MOOD_MERGE(m_5C);
        FIGHT_MOOD_MERGE(m_5D);
        FIGHT_MOOD_MERGE(m_5E);
        FIGHT_MOOD_MERGE(m_5F);
        FIGHT_MOOD_MERGE(m_60);
        FIGHT_MOOD_MERGE(m_61);
        FIGHT_MOOD_MERGE(m_62);
        FIGHT_MOOD_MERGE(m_63);
        FIGHT_MOOD_MERGE(m_64);
        FIGHT_MOOD_MERGE(m_65);
        FIGHT_MOOD_MERGE(m_66);
        FIGHT_MOOD_MERGE(m_67);
        FIGHT_MOOD_MERGE(m_69);
        FIGHT_MOOD_MERGE(m_6A);
        FIGHT_MOOD_MERGE(m_74);
        FIGHT_MOOD_MERGE(m_76);
        FIGHT_MOOD_MERGE(m_78);
        FIGHT_MOOD_MERGE(m_7A);
        FIGHT_MOOD_MERGE(m_7C);
        FIGHT_MOOD_MERGE(m_7D);
        FIGHT_MOOD_MERGE(m_7E);
        FIGHT_MOOD_MERGE(m_7F);
        FIGHT_MOOD_MERGE(m_83);
        FIGHT_MOOD_MERGE(m_85);
        FIGHT_MOOD_MERGE(m_87);
        FIGHT_MOOD_MERGE(m_88);
        FIGHT_MOOD_MERGE(m_8B);
        FIGHT_MOOD_MERGE(m_8C);
        FIGHT_MOOD_MERGE(m_8D);
        FIGHT_MOOD_MERGE(m_8E);
        FIGHT_MOOD_MERGE(m_8F);
        FIGHT_MOOD_MERGE(m_90);
        FIGHT_MOOD_MERGE(m_91);
        FIGHT_MOOD_MERGE(m_92);
        FIGHT_MOOD_MERGE(m_93);
        FIGHT_MOOD_MERGE(m_AA);
        FIGHT_MOOD_MERGE(m_AB);
        FIGHT_MOOD_MERGE(m_A8);
        FIGHT_MOOD_MERGE(m_AC);
        FIGHT_MOOD_MERGE(m_AE);
        FIGHT_MOOD_MERGE(m_AF);
        FIGHT_MOOD_MERGE(m_B0);
        FIGHT_MOOD_MERGE(m_B1);
        FIGHT_MOOD_MERGE(m_B2);
        FIGHT_MOOD_MERGE(m_B3);
        FIGHT_MOOD_MERGE(moves[0].value);
        FIGHT_MOOD_MERGE(moves[0].m_2);
        FIGHT_MOOD_MERGE(moves[0].m_3);
        FIGHT_MOOD_MERGE(moves[1].value);
        FIGHT_MOOD_MERGE(moves[1].m_2);
        FIGHT_MOOD_MERGE(moves[1].m_3);
        FIGHT_MOOD_MERGE(moves[2].value);
        FIGHT_MOOD_MERGE(moves[2].m_2);
        FIGHT_MOOD_MERGE(moves[2].m_3);
        FIGHT_MOOD_MERGE(moves[3].value);
        FIGHT_MOOD_MERGE(moves[3].m_2);
        FIGHT_MOOD_MERGE(moves[3].m_3);
        FIGHT_MOOD_MERGE(moves[4].value);
        FIGHT_MOOD_MERGE(moves[4].m_2);
        FIGHT_MOOD_MERGE(moves[4].m_3);
        FIGHT_MOOD_MERGE(moves[5].value);
        FIGHT_MOOD_MERGE(moves[5].m_2);
        FIGHT_MOOD_MERGE(moves[5].m_3);
        FIGHT_MOOD_MERGE(moves[6].value);
        FIGHT_MOOD_MERGE(moves[6].m_2);
        FIGHT_MOOD_MERGE(moves[6].m_3);
        FIGHT_MOOD_MERGE(moves[7].value);
        FIGHT_MOOD_MERGE(moves[7].m_2);
        FIGHT_MOOD_MERGE(moves[7].m_3);
        FIGHT_MOOD_MERGE(moves[8].value);
        FIGHT_MOOD_MERGE(moves[8].m_2);
        FIGHT_MOOD_MERGE(moves[8].m_3);
        FIGHT_MOOD_MERGE(moves[9].value);
        FIGHT_MOOD_MERGE(moves[9].m_2);
        FIGHT_MOOD_MERGE(moves[9].m_3);
        FIGHT_MOOD_MERGE(moves[10].value);
        FIGHT_MOOD_MERGE(moves[10].m_2);
        FIGHT_MOOD_MERGE(moves[10].m_3);
        FIGHT_MOOD_MERGE(moves[11].value);
        FIGHT_MOOD_MERGE(moves[11].m_2);
        FIGHT_MOOD_MERGE(moves[11].m_3);
        FIGHT_MOOD_MERGE(moves[12].value);
        FIGHT_MOOD_MERGE(moves[12].m_2);
        FIGHT_MOOD_MERGE(moves[12].m_3);
        FIGHT_MOOD_MERGE(moves[13].value);
        FIGHT_MOOD_MERGE(moves[13].m_2);
        FIGHT_MOOD_MERGE(moves[13].m_3);
        FIGHT_MOOD_MERGE(moves[14].value);
        FIGHT_MOOD_MERGE(moves[14].m_2);
        FIGHT_MOOD_MERGE(moves[14].m_3);
        FIGHT_MOOD_MERGE(moves[15].value);
        FIGHT_MOOD_MERGE(moves[15].m_2);
        FIGHT_MOOD_MERGE(moves[15].m_3);
        FIGHT_MOOD_MERGE(moves[16].value);
        FIGHT_MOOD_MERGE(moves[16].m_2);
        FIGHT_MOOD_MERGE(moves[16].m_3);
        FIGHT_MOOD_MERGE(moves[17].value);
        FIGHT_MOOD_MERGE(moves[17].m_2);
        FIGHT_MOOD_MERGE(moves[17].m_3);
        FIGHT_MOOD_MERGE(moves[18].value);
        FIGHT_MOOD_MERGE(moves[18].m_2);
        FIGHT_MOOD_MERGE(moves[18].m_3);
        FIGHT_MOOD_MERGE(moves[19].value);
        FIGHT_MOOD_MERGE(moves[19].m_2);
        FIGHT_MOOD_MERGE(moves[19].m_3);
        FIGHT_MOOD_MERGE(moves[20].value);
        FIGHT_MOOD_MERGE(moves[20].m_2);
        FIGHT_MOOD_MERGE(moves[20].m_3);
        FIGHT_MOOD_MERGE(moves[21].value);
        FIGHT_MOOD_MERGE(moves[21].m_2);
        FIGHT_MOOD_MERGE(moves[21].m_3);
        FIGHT_MOOD_MERGE(moves[22].value);
        FIGHT_MOOD_MERGE(moves[22].m_2);
        FIGHT_MOOD_MERGE(moves[22].m_3);
        FIGHT_MOOD_MERGE(moves[23].value);
        FIGHT_MOOD_MERGE(moves[23].m_2);
        FIGHT_MOOD_MERGE(moves[23].m_3);
        FIGHT_MOOD_MERGE(moves[24].value);
        FIGHT_MOOD_MERGE(moves[24].m_2);
        FIGHT_MOOD_MERGE(moves[24].m_3);
        FIGHT_MOOD_MERGE(moves[25].value);
        FIGHT_MOOD_MERGE(moves[25].m_2);
        FIGHT_MOOD_MERGE(moves[25].m_3);
        FIGHT_MOOD_MERGE(moves[26].value);
        FIGHT_MOOD_MERGE(moves[26].m_2);
        FIGHT_MOOD_MERGE(moves[26].m_3);
        FIGHT_MOOD_MERGE(moves[27].value);
        FIGHT_MOOD_MERGE(moves[27].m_2);
        FIGHT_MOOD_MERGE(moves[27].m_3);
        FIGHT_MOOD_MERGE(moves[28].value);
        FIGHT_MOOD_MERGE(moves[28].m_2);
        FIGHT_MOOD_MERGE(moves[28].m_3);
        FIGHT_MOOD_MERGE(moves[29].value);
        FIGHT_MOOD_MERGE(moves[29].m_2);
        FIGHT_MOOD_MERGE(moves[29].m_3);
        FIGHT_MOOD_MERGE(moves[30].value);
        FIGHT_MOOD_MERGE(moves[30].m_2);
        FIGHT_MOOD_MERGE(moves[30].m_3);
        FIGHT_MOOD_MERGE(moves[31].value);
        FIGHT_MOOD_MERGE(moves[31].m_2);
        FIGHT_MOOD_MERGE(moves[31].m_3);
        FIGHT_MOOD_MERGE(moves[32].value);
        FIGHT_MOOD_MERGE(moves[32].m_2);
        FIGHT_MOOD_MERGE(moves[32].m_3);
        FIGHT_MOOD_MERGE(moves[33].value);
        FIGHT_MOOD_MERGE(moves[33].m_2);
        FIGHT_MOOD_MERGE(moves[33].m_3);
        FIGHT_MOOD_MERGE(moves[34].value);
        FIGHT_MOOD_MERGE(moves[34].m_2);
        FIGHT_MOOD_MERGE(moves[34].m_3);
        FIGHT_MOOD_MERGE(moves[35].value);
        FIGHT_MOOD_MERGE(moves[35].m_2);
        FIGHT_MOOD_MERGE(moves[35].m_3);
        FIGHT_MOOD_MERGE(moves[36].value);
        FIGHT_MOOD_MERGE(moves[36].m_2);
        FIGHT_MOOD_MERGE(moves[36].m_3);
        FIGHT_MOOD_MERGE(moves[37].value);
        FIGHT_MOOD_MERGE(moves[37].m_2);
        FIGHT_MOOD_MERGE(moves[37].m_3);
        FIGHT_MOOD_MERGE(moves[38].value);
        FIGHT_MOOD_MERGE(moves[38].m_2);
        FIGHT_MOOD_MERGE(moves[38].m_3);
        FIGHT_MOOD_MERGE(moves[39].value);
        FIGHT_MOOD_MERGE(moves[39].m_2);
        FIGHT_MOOD_MERGE(moves[39].m_3);
        FIGHT_MOOD_MERGE(moves[40].value);
        FIGHT_MOOD_MERGE(moves[40].m_2);
        FIGHT_MOOD_MERGE(moves[40].m_3);
        FIGHT_MOOD_MERGE(moves[41].value);
        FIGHT_MOOD_MERGE(moves[41].m_2);
        FIGHT_MOOD_MERGE(moves[41].m_3);
        FIGHT_MOOD_MERGE(moves[42].value);
        FIGHT_MOOD_MERGE(moves[42].m_2);
        FIGHT_MOOD_MERGE(moves[42].m_3);
        FIGHT_MOOD_MERGE(moves[43].value);
        FIGHT_MOOD_MERGE(moves[43].m_2);
        FIGHT_MOOD_MERGE(moves[43].m_3);
        FIGHT_MOOD_MERGE(moves[44].value);
        FIGHT_MOOD_MERGE(moves[44].m_2);
        FIGHT_MOOD_MERGE(moves[44].m_3);
        FIGHT_MOOD_MERGE(moves[45].value);
        FIGHT_MOOD_MERGE(moves[45].m_2);
        FIGHT_MOOD_MERGE(moves[45].m_3);
        if (src.moves[46].value != -1)
            dst.moves[46].value = src.moves[44].value;   // original: copies moves[44]
        if (src.moves[46].m_2 != -1)
            dst.moves[46].m_2 = src.moves[45].m_2;       // original: copies moves[45]
        FIGHT_MOOD_MERGE(moves[46].m_3);
        FIGHT_MOOD_MERGE(moves[47].value);
        FIGHT_MOOD_MERGE(moves[47].m_2);
        FIGHT_MOOD_MERGE(moves[47].m_3);
        FIGHT_MOOD_MERGE(moves[48].value);
        FIGHT_MOOD_MERGE(moves[48].m_2);
        FIGHT_MOOD_MERGE(moves[48].m_3);
        FIGHT_MOOD_MERGE(moves[49].value);
        FIGHT_MOOD_MERGE(moves[49].m_2);
        FIGHT_MOOD_MERGE(moves[49].m_3);
        FIGHT_MOOD_MERGE(moves[50].value);
        FIGHT_MOOD_MERGE(moves[50].m_2);
        FIGHT_MOOD_MERGE(moves[50].m_3);
        FIGHT_MOOD_MERGE(moves[51].value);
        FIGHT_MOOD_MERGE(moves[51].m_2);
        FIGHT_MOOD_MERGE(moves[51].m_3);
        FIGHT_MOOD_MERGE(moves[52].value);
        FIGHT_MOOD_MERGE(moves[52].m_2);
        FIGHT_MOOD_MERGE(moves[52].m_3);
        FIGHT_MOOD_MERGE(moves[53].value);
        FIGHT_MOOD_MERGE(moves[53].m_2);
        FIGHT_MOOD_MERGE(moves[53].m_3);
        FIGHT_MOOD_MERGE(moves[54].value);
        FIGHT_MOOD_MERGE(moves[54].m_2);
        FIGHT_MOOD_MERGE(moves[54].m_3);
        FIGHT_MOOD_MERGE(moves[55].value);
        FIGHT_MOOD_MERGE(moves[55].m_2);
        FIGHT_MOOD_MERGE(moves[55].m_3);
        FIGHT_MOOD_MERGE(moves[56].value);
        FIGHT_MOOD_MERGE(moves[56].m_2);
        FIGHT_MOOD_MERGE(moves[56].m_3);
        FIGHT_MOOD_MERGE(moves[57].value);
        FIGHT_MOOD_MERGE(moves[57].m_2);
        FIGHT_MOOD_MERGE(moves[57].m_3);
        FIGHT_MOOD_MERGE(moves[58].value);
        FIGHT_MOOD_MERGE(moves[58].m_2);
        FIGHT_MOOD_MERGE(moves[58].m_3);
        FIGHT_MOOD_MERGE(moves[59].value);
        FIGHT_MOOD_MERGE(moves[59].m_2);
        FIGHT_MOOD_MERGE(moves[59].m_3);
        FIGHT_MOOD_MERGE(moves[60].value);
        FIGHT_MOOD_MERGE(moves[60].m_2);
        FIGHT_MOOD_MERGE(moves[60].m_3);
        FIGHT_MOOD_MERGE(moves[61].value);
        FIGHT_MOOD_MERGE(moves[61].m_2);
        FIGHT_MOOD_MERGE(moves[61].m_3);
        FIGHT_MOOD_MERGE(moves[62].value);
        FIGHT_MOOD_MERGE(moves[62].m_2);
        FIGHT_MOOD_MERGE(moves[62].m_3);
        FIGHT_MOOD_MERGE(moves[63].value);
        FIGHT_MOOD_MERGE(moves[63].m_2);
        FIGHT_MOOD_MERGE(moves[63].m_3);
        FIGHT_MOOD_MERGE(moves[64].value);
        FIGHT_MOOD_MERGE(moves[64].m_2);
        FIGHT_MOOD_MERGE(moves[64].m_3);
        FIGHT_MOOD_MERGE(moves[65].value);
        FIGHT_MOOD_MERGE(moves[65].m_2);
        FIGHT_MOOD_MERGE(moves[65].m_3);
        FIGHT_MOOD_MERGE(moves[66].value);
        FIGHT_MOOD_MERGE(moves[66].m_2);
        FIGHT_MOOD_MERGE(moves[66].m_3);
        FIGHT_MOOD_MERGE(moves[67].value);
        FIGHT_MOOD_MERGE(moves[67].m_2);
        FIGHT_MOOD_MERGE(moves[67].m_3);
        FIGHT_MOOD_MERGE(m_68);
        FIGHT_MOOD_MERGE(m_6C);
        FIGHT_MOOD_MERGE(m_6D);
        FIGHT_MOOD_MERGE(m_6E);
        FIGHT_MOOD_MERGE(m_71);
        FIGHT_MOOD_MERGE(m_82);
        FIGHT_MOOD_MERGE(m_86);
        FIGHT_MOOD_MERGE(m_89);
        FIGHT_MOOD_MERGE(m_8A);
        FIGHT_MOOD_MERGE(m_4F);
        FIGHT_MOOD_MERGE(m_36);
        FIGHT_MOOD_MERGE(m_38);
        FIGHT_MOOD_MERGE(m_3A);
        FIGHT_MOOD_MERGE(m_43);
        FIGHT_MOOD_MERGE(m_45);
        FIGHT_MOOD_MERGE(m_46);
        FIGHT_MOOD_MERGE(m_94);
        FIGHT_MOOD_MERGE(m_9D);
        FIGHT_MOOD_MERGE(m_95);
        FIGHT_MOOD_MERGE(m_9E);
        FIGHT_MOOD_MERGE(m_96);
        FIGHT_MOOD_MERGE(m_9F);
        FIGHT_MOOD_MERGE(m_97);
        FIGHT_MOOD_MERGE(m_A0);
        FIGHT_MOOD_MERGE(m_98);
        FIGHT_MOOD_MERGE(m_A1);
        if (src.m_99 != -1) {
            dst.m_99 = src.m_99;
            dst.m_43 = src.m_43;    // original: also copies m_43 (even when it is -1)
        }
        FIGHT_MOOD_MERGE(m_9A);
        FIGHT_MOOD_MERGE(m_A3);
        FIGHT_MOOD_MERGE(m_9B);
        FIGHT_MOOD_MERGE(m_A4);
        FIGHT_MOOD_MERGE(m_3E);
        FIGHT_MOOD_MERGE(m_80);
        FIGHT_MOOD_MERGE(m_81);
        FIGHT_MOOD_MERGE(m_6F);
        FIGHT_MOOD_MERGE(m_84);
        FIGHT_MOOD_MERGE(m_9C);
        FIGHT_MOOD_MERGE(m_A6);
        FIGHT_MOOD_MERGE(m_AD);
    }
    ApplyMood();
}
#undef FIGHT_MOOD_MERGE

// Adds `bits` to the fight messages (RIM "SetFightMessage", gameRimExeAI.h).
// PON_TEST: conv=thiscall args=int ret=void
PON_FUNC(0x0005C200) void FightAI::SetFightMessage(u32 bits) {
    m_fightMessages |= bits;
}

// Whether mood table entry `index` is a base mood (kind 0, 1 or 6).
// PON_TEST: conv=thiscall args={0|1|2} ret=bool use=table
PON_FUNC(0x0005C20D) bool FightAI::IsBaseMood(s32 index) {
    s32 kind = g_moodTable[index].kind;
    return kind == 0 || kind == 6 || kind == 1;
}

// Index of the table entry whose id is m_moodType, -1 if there is none. The
// argument is not used (callers pass the type they look for, which is not
// always m_moodType).
// PON_TEST: conv=thiscall args=int ret=int use=table poke=0x4F0004A4:{0x8D|7|0x42|5}
PON_FUNC(0x0005C238) s32 FightAI::FindBaseMoodIndex(s32 type) {
    for (s32 i = 0; i < g_moodCount; i++) {
        if (g_moodTable[i].id == m_moodType)
            return i;
    }
    return -1;
}

// Points m_baseMood at the table entry of m_moodType (0x8D when unset and
// `useDefault`). An entry that is not a base mood is refused (with
// `useDefault`: replaced by the default; that lookup is not checked).
// "Couldn't assign default mood" prints the requested type.
// PON_FIXTURE basemood: use=owner,table poke=0x4F0004A4:{-1|0x8D|7|0x42|5}
// IsBaseMood is executed: the original keeps the index in EDX across that
// call (/GL knows the callee leaves EDX alone).
// PON_TEST: conv=thiscall args=bool ret=bool use=basemood seeds=256 execute=0x0005C238,0x0005C20D
// PON_TEST: poke=0x4F000100:{0x4E000000|0x4E000000|0x4E000000|0} poke=0x4E00041C:{0x4D000000|0x4D000000|0x4D000000|0}
PON_FUNC(0x0005C26A) bool FightAI::SetBaseMood(bool useDefault) {
    m_baseMood = NULL;
    if (m_moodType == -1) {
        if (!useDefault)
            return false;
        m_moodType = 0x8D;
    }
    s32 type = m_moodType;
    s32 index = FindBaseMoodIndex(type);
    if (index == -1) {
        if (!useDefault) {
            RimTrace("Couldn't find mood for type %d.\n", type);
            return false;
        }
        index = FindBaseMoodIndex(0x8D);
        if (index == -1) {
            RimTrace("Couldn't assign default mood (%d).\n", type);
            return false;
        }
    } else if (!IsBaseMood(index)) {
        if (m_owner == NULL)
            return false;
        FightActor* actor = m_owner->actor;
        if (actor == NULL)
            return false;
        RimTrace("WARNING: trying to assign mood ID %d to %s as base.\n", type, actor->m_class->name);
        if (!useDefault)
            return false;
        RimTrace("- Defaulting base.\n");
        index = FindBaseMoodIndex(0x8D);
    }
    m_baseMood = &g_moodTable[index];
    UpdateMood(true);
    return m_baseMood != NULL;
}

// Chooses the base mood from the actor's class: the low byte is the category,
// the whole value selects a class of it (values as in the original; some
// repeat the category's default).
// PON_TEST: conv=thiscall ret=void use=owner seeds=512 stub=0x0005C26A:{0|1}
// PON_TEST: args={0|1|2|0x2A0002|0x2B0002|3|0x10003|0x20003|0x30003|0x40003|0x50003|0x60003|0x70003|0x80003|0x90003|0xA0003|0xB0003|0xC0003|4|0x1D0004|0x1C0004|0x1E0004|0x1F0004|0x310004|5|0x2D0005|0x2E0005|0x2F0005|0x300005|6|0xA0006|0xB0006|0xC0006|0xD0006|0xE0006|0xF0006|0x100006|0x110006|0x120006|0x140006|0x150006|0x160006|0x180006|0x190006|0x1A0006|0x3D0006|7|0x200007|0x210007|0x220007|0x230007|0x370007|0x3B0007|0x320007|0x330007|0x340007|0x350007|0x360007|0x380007|0x390007|0x3A0007|0x3C0007|8|0x250008|0x260008|0x270008|0x280008|9|0x3B0009|0x3C0009|0x3E0009|0x3F0009|0x400009|0x420009|0x430009|0x440009|10|0x45000A|0x46000A|0x47000A|0x48000A|11|0x1FF}
PON_FUNC(0x0005C35F) void FightAI::SetBaseMoodForClass(u32 actorClass) {
    m_owner->actor->IsPlayer_000AF083();
    m_moodType = 0x8D;
    switch (actorClass & 0xFF) {
    case 1:
        RimTrace("warning: actorclass of %s is set to none.\n", m_owner->actor->m_class->name);
        break;
    case 2:
        m_moodType = 0x42;
        if (actorClass == 0x2A0002)
            m_moodType = 0x43;
        else if (actorClass == 0x2B0002)
            m_moodType = 0x44;
        break;
    case 3:
        m_moodType = 6;
        if (actorClass == 0x10003)
            m_moodType = 6;
        else if (actorClass == 0x20003 || actorClass == 0x30003)
            m_moodType = 5;
        else if (actorClass == 0x40003)
            m_moodType = 7;
        else if (actorClass == 0x50003)
            m_moodType = 8;
        else if (actorClass == 0x60003)
            m_moodType = 0;
        else if (actorClass == 0x70003)
            m_moodType = 1;
        else if (actorClass == 0x80003)
            m_moodType = 2;
        else if (actorClass == 0x90003)
            m_moodType = 3;
        else if (actorClass == 0xA0003)
            m_moodType = 4;
        else if (actorClass == 0xB0003)
            m_moodType = 6;
        break;
    case 4:
        m_moodType = 0x16;
        if (actorClass == 0x1D0004)
            m_moodType = 0xA;
        else if (actorClass == 0x1C0004)
            m_moodType = 0x17;
        else if (actorClass == 0x1E0004)
            m_moodType = 0xC;
        else if (actorClass == 0x1F0004)
            m_moodType = 0xB;
        else if (actorClass == 0x310004)
            m_moodType = 0x24;
        break;
    case 5:
        m_moodType = 0x49;
        if (actorClass == 0x2D0005)
            m_moodType = 0x4A;
        else if (actorClass == 0x2E0005)
            m_moodType = 0x4E;
        else if (actorClass == 0x2F0005)
            m_moodType = 0x4F;
        else if (actorClass == 0x300005)
            m_moodType = 0x54;
        break;
    case 6:
        m_moodType = 0x80;
        if (actorClass == 0xA0006)
            m_moodType = 0x6F;
        else if (actorClass == 0xB0006)
            m_moodType = 0x70;
        else if (actorClass == 0xC0006)
            m_moodType = 0x71;
        else if (actorClass == 0xD0006)
            m_moodType = 0x7E;
        else if (actorClass == 0xE0006)
            m_moodType = 0x77;
        else if (actorClass == 0xF0006)
            m_moodType = 0x68;
        else if (actorClass == 0x100006)
            m_moodType = 0x69;
        else if (actorClass == 0x110006)
            m_moodType = 0x6A;
        else if (actorClass == 0x120006)
            m_moodType = 0x6B;
        else if (actorClass == 0x140006)
            m_moodType = 0x7B;
        else if (actorClass == 0x150006)
            m_moodType = 0x81;
        else if (actorClass == 0x160006)
            m_moodType = 0x7F;
        else if (actorClass == 0x180006)
            m_moodType = 0x7D;
        else if (actorClass == 0x190006)
            m_moodType = 0x7C;
        else if (actorClass == 0x1A0006)
            m_moodType = 0x8D;
        else if (actorClass == 0x3D0006)
            m_moodType = 0x86;
        break;
    case 7:
        m_moodType = 0x3E;
        if (actorClass == 0x200007)
            m_moodType = 0x3E;
        else if (actorClass == 0x210007)
            m_moodType = 0x37;
        else if (actorClass == 0x220007)
            m_moodType = 0x38;
        else if (actorClass == 0x230007)
            m_moodType = 0x39;
        else if (actorClass == 0x370007)
            m_moodType = 0x61;
        else if (actorClass == 0x3B0007)
            m_moodType = 0x62;
        else if (actorClass == 0x320007)
            m_moodType = 0x59;
        else if (actorClass == 0x330007)
            m_moodType = 0x5A;
        else if (actorClass == 0x340007)
            m_moodType = 0x5B;
        else if (actorClass == 0x350007)
            m_moodType = 0x5E;
        else if (actorClass == 0x360007)
            m_moodType = 0x5F;
        else if (actorClass == 0x380007)
            m_moodType = 0x64;
        else if (actorClass == 0x390007)
            m_moodType = 0x65;
        else if (actorClass == 0x3A0007)
            m_moodType = 4;
        break;
    case 8:
        m_moodType = 0x26;
        if (actorClass == 0x250008)
            m_moodType = 0x27;
        else if (actorClass == 0x260008)
            m_moodType = 0x31;
        else if (actorClass == 0x270008)
            m_moodType = 0x32;
        else if (actorClass == 0x280008)
            m_moodType = 0x33;
        break;
    case 9:
        m_moodType = 0x8D;
        if (actorClass == 0x3B0009)
            m_moodType = 0x84;
        else if (actorClass == 0x3C0009)
            m_moodType = 0x85;
        else if (actorClass == 0x3E0009)
            m_moodType = 0x88;
        else if (actorClass == 0x3F0009)
            m_moodType = 0x89;
        else if (actorClass == 0x400009)
            m_moodType = 0x8A;
        else if (actorClass == 0x420009)
            m_moodType = 0x8F;
        else if (actorClass == 0x430009)
            m_moodType = 0x90;
        else if (actorClass == 0x440009)
            m_moodType = 0x8E;
        break;
    case 10:
        m_moodType = 0x96;
        if (actorClass == 0x45000A)
            m_moodType = 0x94;
        else if (actorClass == 0x46000A)
            m_moodType = 0x95;
        else if (actorClass == 0x47000A)
            m_moodType = 0x96;
        break;
    }
    if (!SetBaseMood(true))
        RimTrace("Couldn't assign a base mood for %s. Check the moodsheet (excel)\n", m_owner->actor->m_class->name);
}

// Position of the mood layer with mood id `id` (bottom = 0); -2 when it is the
// base mood, -1 when it is neither.
// PON_TEST: conv=thiscall args={0x8D|7|0x42|5} ret=int use=table seeds=128
// PON_TEST: poke=0x4F000104:{0x48000000|0x480001C4} poke=0x4F0004F4:{0|1|2|3|0xFF}
// PON_TEST: poke=0x4F0004F8:0x48000388 poke=0x4F0004FC:0x480001C4 poke=0x4F000500:0x48000000
PON_FUNC(0x0005C9E2) s32 FightAI::FindMoodLayer(s32 id) {
    for (s32 i = 0; i < m_moodCount; i++) {
        if (id == m_moodStack[i]->id)
            return i;
    }
    return (m_baseMood->id != id) - 2;
}

// The table entry with mood id `id` (its index through `index` when given), or NULL.
// PON_TEST: conv=thiscall args={0x8D|7|0x42|5},{0|0x40100100} ret=ptr use=table
PON_FUNC(0x0005CA20) FightMood* FightAI::FindMood(s32 id, s32* index) {
    for (s32 i = 0; i < g_moodCount; i++) {
        if (g_moodTable[i].id == id) {
            if (index != NULL)
                *index = i;
            return &g_moodTable[i];
        }
    }
    return NULL;
}

// Clears the script layer (every field -1, no locks), names it "ScriptAI".
// PON_TEST: conv=thiscall args=bool ret=void
PON_FUNC(0x0005FBC9) void FightAI::ResetScriptMood(bool update) {
    memset(&m_scriptMood, -1, sizeof(FightMood));
    m_scriptLocks = 0;
    m_scriptMood.kind = 2;
    sprintf(m_scriptMood.name, "ScriptAI");
    m_scriptMood.id = 0xFFF1;
    if (update)
        UpdateMood(false);
}

// Removes the mood layer with mood id `id`; -1 removes all layers and resets
// the script layer. For the base mood's id (FindMoodLayer: -2) the original
// shifts from slot -1, i.e. it moves the count byte's word into m_3B4[15]
// and the bottom layer's pointer over the count byte.
// PON_TEST: conv=thiscall args={-1|-1|0x8D|7|0x42|5} ret=void use=owner,table seeds=256 execute=0x0005C9E2
// PON_TEST: poke=0x4F000104:{0x48000000|0x48000000|0x48000000|0} poke=0x4F0004F4:{0|1|2|3}
// PON_TEST: poke=0x4F0004F8:0x48000388 poke=0x4F0004FC:{0x480001C4|0} poke=0x4F000500:0x48000000
// PON_TEST: poke=0x4F000100:{0x4E000000|0x4E000000|0x4E000000|0} poke=0x4E00041C:{0x4D000000|0x4D000000|0x4D000000|0}
PON_FUNC(0x0005FE0C) void FightAI::RemoveMoodLayer(s32 id) {
    if (m_baseMood == NULL)
        return;
    if (id == -1) {
        memcpy(&m_mood, m_baseMood, sizeof(FightMood));
        for (s32 i = 0; i < 10; i++)
            m_moodStack[i] = NULL;
        m_moodCount = 0;
        if (m_owner != NULL && m_owner->actor != NULL)
            Brain_ResetMood_000857D2(m_owner->actor->m_brain);
        ResetScriptMood(true);
        return;
    }
    s32 pos = FindMoodLayer(id);
    if (m_moodCount == 0 || pos == -1)
        return;
    if (m_moodCount == 1) {
        for (s32 i = 0; i < 10; i++)
            m_moodStack[i] = NULL;
        m_moodCount = 0;
    } else {
        for (s32 i = pos + 1; i < m_moodCount; i++) {
            if (m_moodStack[i] == NULL)
                break;
            m_moodStack[i - 1] = m_moodStack[i];
        }
        m_moodCount--;
        m_moodStack[m_moodCount] = NULL;
    }
    UpdateMood(false);
}

// Constructor: no mood layers, the script layer reset, base mood `moodType`
// (the default when -1).
// PON_TEST: conv=thiscall args={-1|0x8D|7},ptr ret=ptr poke=0x002EEC54:0x41000000
// PON_TEST: poke=0x41000120:{12|12|3} poke=0x41000124:{2|2|1}
PON_FUNC(0x00061435) FightAI::FightAI(s32 moodType, FightActorAI* owner) {
    m_owner = owner;
    m_moodType = moodType;
    m_3B0 = 0;
    m_4B0 = 0;
    m_3B2 = 0;
    m_3B1 = 0;
    m_newMood = NULL;
    m_baseMood = NULL;
    m_39C = NULL;
    m_strategy = NULL;
    m_3A8 = 0;
    m_4A4 = 2;
    m_3AC = 0;
    for (s32 i = 0; i < 16; i++)
        m_3B4[i] = 250.0f;
    m_3B4[0] = g_fightAI3B4_0;
    m_3B4[4] = g_fightAI3B4_4;
    m_3B4[1] = g_fightAI3B4_1;
    m_3B4[2] = g_fightAI3B4_2;
    m_3B4[10] = g_fightAI3B4_10;
    m_3B4[11] = g_fightAI3B4_11;
    if (g_gamePointers->level == 12 && g_gamePointers->loadpoint == 2) {
        m_3B4[0] = 700.0f;
        m_3B4[1] = 700.0f;
        m_3B4[10] = 300.0f;
        m_3B4[11] = -300.0f;
    }
    memset(&m_mood, 0, sizeof(FightMood));
    memset(&m_moodCount, 0, 0x50);      // 0x3F4-0x443: mood layers up to the fight messages
    memset(m_damageAdapt, 0, 0x48);     // 0x45C-0x4A3
    memset(&m_444, 0, 0x18);            // 0x444-0x45B
    memset(&m_4B1, 0, 1);
    m_438 = -1;
    m_498 = -1;
    m_434 = 0.0f;
    ResetScriptMood(false);
    SetBaseMood(true);
}

// Adds mood `id` from the table as the top mood layer (a layer it already is
// moves to the top). A base mood replaces the base instead: the layers are
// removed and, with `setHealth`, the actor's health is set to its HpMax. The
// original passes the mood's id to IsBaseMood, which takes a table index.
// PON_TEST: conv=thiscall args={0x8D|7|0x42|5|9},bool ret=void use=owner,table seeds=256
// PON_TEST: execute=0x0005C9E2,0x0005CA20,0x0005C20D
// PON_TEST: poke=0x4F000104:{0x48000000|0x48000000|0x48000000|0} poke=0x4F0004F4:{0|1|2|3|10}
// PON_TEST: poke=0x4F0004F8:0x48000388 poke=0x4F0004FC:0x480001C4 poke=0x4F000500:0x48000000
PON_FUNC(0x000615C2) void FightAI::AddMoodLayer(s32 id, bool setHealth) {
    if (m_baseMood == NULL)
        return;
    if (m_moodCount == 10) {
        RimTrace("Reached max nr of moods for character\n");
        return;
    }
    s32 pos = FindMoodLayer(id);
    if (pos >= 0) {
        RimTrace("MOOD: assigning mood %d to actor EntityID %d that was already assigned. Bumping it to the top...\n",
                 id, m_owner->actor->id);
        if (pos == m_moodCount - 1)
            return;
        m_newMood = m_moodStack[pos];
        for (s32 i = pos; i < m_moodCount - 1; i++)
            m_moodStack[i] = m_moodStack[i + 1];
        m_moodStack[m_moodCount - 1] = m_newMood;
    } else {
        m_newMood = FindMood(id, &id);
        if (m_newMood != NULL) {
            if (IsBaseMood(m_newMood->id)) {
                m_moodCount = 0;
                m_baseMood = &g_moodTable[id];
                RimTrace("MOOD: assigning a BASE mood (%d) to %s (ID: %d). Not invalid, but is it really what you "
                         "wanted to do?\n",
                         m_baseMood->id, m_owner->actor->m_class->name, m_owner->actor->id);
                RemoveMoodLayer(-1);
                UpdateMood(true);
                if (setHealth)
                    m_owner->actor->health = (f32)m_mood.hpMax;
                return;
            }
            m_moodStack[m_moodCount] = m_newMood;
            m_moodCount++;
        }
    }
    UpdateMood(true);
}

// ==== the actor AI's FightAI ===============================================================
// PON_TEST: conv=thiscall ret=void poke=0x4F000964:{0|0x4E000000}
PON_FUNC(0x0005E7C6) void FightActorAI::DeleteFightAI() {
    if (fightAI != NULL)
        delete fightAI;
    fightAI = NULL;
}

// PON_TEST: conv=thiscall args=int ret=void poke=0x4F000964:{0|0x4E000000}
PON_FUNC(0x0005E7DF) void FightActorAI::SetFightMoodForClass(u32 actorClass) {
    if (fightAI != NULL)
        fightAI->SetBaseMoodForClass(actorClass);
}

// Puts the actor into fight mode (hypothesis): AI flag 4, fight message 8.
// PON_TEST: conv=thiscall ret=void seeds=128 poke=0x4F000964:{0|0x4E000000|0x4E000000}
// PON_TEST: poke=0x4F0006D4:{0|0|4|0x200|0x400000|0x00400600} poke=0x4F0006D8:{0|0x20000|0xFFFDFFFF|0xFFFFFFFF}
// PON_TEST: poke=0x002EEC54:0x41000000 poke=0x410001D0:{0|0|8|0xF7} poke=0x4F00051C:0x4D000000
PON_FUNC(0x0005E7F1) void FightActorAI::StartFight_0005E7F1() {
    if ((m_flags5D4 & 0x400600) == 0 && fightAI != NULL && !(g_gamePointers->m_1D0 & 8)) {
        m_flags5D4 |= 4;
        fightAI->m_fightMessages = 8;
        rand();
        if (m_flags5D8 & 0x20000) {
            m_flags5E0 |= 0x40000;
            actor->m_flagsA0 |= 0x40000;
        }
    }
}

// Replaces the actor AI's FightAI by a new one ("NEWFightAI").
// PON_TEST: conv=thiscall ret=void poke=0x4F000964:{0|0x4E000000} stub=0x00046D5B:{0|0x4E100000|0x4E100000}
PON_FUNC(0x00062925) void FightActorAI::CreateFightAI() {
    if (fightAI != NULL)
        DeleteFightAI();
    SXAlloc_SetThreadHeap(0, 0);
    fightAI = new (FIGHTAI_FILE, 0x1501) FightAI(-1, this);
    SXAlloc_SetThreadHeap(-1, 1);
    DebugLabel_00023ECD(fightAI, "NEWFightAI");
}

// ==== strategies ==========================================================================
// The group a strategy belongs to for this fight: (groupA << 16) | groupB; 0
// for type 7, without groups or when the opponent has no fight triangle; -1
// when the group's side does not match m_444 (groupA 1 needs m_444 set,
// groupB 1 needs it clear).
// PON_TEST: conv=thiscall args=ptr ret=int seeds=128 poke=0x4F00049C:{0x4E000000|0x4E000000|0x4E000000|0}
// PON_TEST: poke=0x4E00041C:0x4D000000 poke=0x4D0004A8:{0x4C000000|0x4C000000|0}
// PON_TEST: poke=0x40000114:{0x00000007|0x00010000|0x00000100|0x00010100|0x00020300|0x00000000|0x00FF0100}
// PON_TEST: poke=0x4F000544:{0|0|1}
PON_FUNC(0x0005CA67) s32 FightAI::StrategyGroup(const FightStrategy* strategy) {
    if (strategy->type == 7)
        return 0;
    s8 a = strategy->groupA;
    s8 b = strategy->groupB;
    s32 group = ((s32)a << 16) | b;
    if (group == 0 || m_39C->actor->fightCom == NULL)
        return 0;
    if ((a == 1 && m_444 == 0) || (b == 1 && m_444 != 0))
        return -1;
    return group;
}

// The mood's chance byte for a move kind (-1 for kinds without one).
// PON_TEST: conv=thiscall args={0|1|2|3|4|5|6|7|8|9|10|12|14|15|-1} ret=int seeds=128
PON_FUNC(0x0005CAC8) s32 FightAI::MoveMoodChance(s32 kind) {
    switch (kind) {
    case 4:
        return m_mood.m_8F;
    case 0:
        return m_mood.m_7C;
    case 1:
        return m_mood.m_7E;
    case 2:
        return m_mood.m_87;
    case 6:
        return m_mood.m_92;
    case 8:
        return m_mood.m_8B;
    }
    if (kind > 9 && kind < 15)
        return m_mood.m_85;
    return -1;
}

// When the opponent's FightAI has fight message 0x20 and its AI flag 0x800,
// this AI waits (m_49C 4, m_438 1) and false is returned. The test that would
// clear the opponent's message 0x20 can never pass (bit 0x20 is known to be
// set), so its two instructions are dead: dead=0x5CB64-0x5CB6C.
// PON_TEST: conv=thiscall ret=bool seeds=64 dead=0x5CB64-0x5CB6C poke=0x4F00049C:0x4E000000
// PON_TEST: poke=0x4E000864:0x4F800000 poke=0x4F800440:{0|0x20|0x10020|0xFFFFFFDF} poke=0x4E0005D4:{0|0x800|0xFFFFF7FF|0x800}
PON_FUNC(0x0005CB37) bool FightAI::CheckOpponentMessage20() {
    FightAI** opponent = &m_39C->fightAI;
    u32 messages = (*opponent)->m_fightMessages;
    if ((messages & 0x20) && (m_39C->m_flags5D4 & 0x800)) {
        if (!(messages & 0x10020))
            (*opponent)->m_fightMessages &= ~0x20u;
        m_49C = 4;
        m_490 = 0.0f;
        m_438 = 1;
        return false;
    }
    return true;
}

// PON_TEST: conv=thiscall args={3|4|5|6|7|0|-1} ret=bool
PON_FUNC(0x0005CB94) bool FightAI::IsMoveKind4To6(s32 kind) {
    return kind == 4 || kind == 6 || kind == 5;
}

// PON_TEST: conv=thiscall args={1|3|100|7} ret=int
PON_FUNC(0x0005CBB0) s32 FightAI::RandomBelow(s32 n) {
    return rand() % n;
}

// Whether the AI cannot act now: check 1 its own timers (+0x260-0x270, the
// last one not in level type 4), check 2 a running animation or (AI actors)
// m_490 not above g_fightAI_2CFA54, check 4 (AI actors) m_3B0 == 1; -1: all.
// PON_FIXTURE ai: poke=0x4F000100:0x4E000000 poke=0x4E00041C:0x4D000000 poke=0x002EF594:0x41800000
// PON_FIXTURE ai: poke=0x41800314:{0|4} poke=0x4E0006D4:{0|0x4C800000} poke=0x4C800060:{0|1}
// PON_FIXTURE aitimers: poke=0x4E000260:{0|0x3F800000|0x3F800000|0x7FC00000} poke=0x4E000264:{0|0x3F800000|0x3F800000}
// PON_FIXTURE aitimers: poke=0x4E000268:{0|0x3F800000|0x3F800000} poke=0x4E00026C:{0|0x3F800000|0x3F800000|0x80000000}
// PON_FIXTURE aitimers: poke=0x4E000270:{0|0x3F800000|0x3F800000}
// PON_TEST: conv=thiscall args={-1|1|2|4|6|0|0xFFFFFFF8} ret=bool use=ai,aitimers seeds=256
// PON_TEST: poke=0x4F000590:{0|0x40A00000|0x40A00001|0x7FC00000} poke=0x4F0004B0:{0|1|2} stub=0x000AF083:{0|1}
PON_FUNC(0x0005DF94) bool FightAI::IsBusy(u32 checks) {
    if (checks == 0xFFFFFFFF || (checks & 1)) {
        FightActorAI* ai = m_owner;
        if (ai->m_260 == 0.0f || ai->m_264 == 0.0f || ai->m_268 == 0.0f || ai->m_26C == 0.0f)
            return true;
        if (g_debugSettings->m_314 != 4 && ai->m_270 == 0.0f)
            return true;
    }
    if (checks == 0xFFFFFFFF || (checks & 2)) {
        FightActorAI* ai = m_owner;
        if (ai->animState != NULL && ai->animState->m_60 != 0)
            return true;
        if (!ai->actor->IsPlayer_000AF083() && g_fightAI_2CFA54 >= m_490)
            return true;
    }
    if (checks == 0xFFFFFFFF || (checks & 4)) {
        if (!m_owner->actor->IsPlayer_000AF083() && m_3B0 == 1)
            return true;
    }
    return false;
}

// Clears the pending counters m_480 / m_481 / m_484 once the opponent's
// matching timers ran out (all of them when `all`).
// PON_TEST: conv=thiscall args=bool ret=void seeds=256 poke=0x4F000100:0x4E000000
// PON_TEST: poke=0x4F00049C:{0x4E800000|0x4E800000|0x4E800000|0} poke=0x4F000580:{0|0x0101|0x0100|0x01|0xFFFF}
// PON_TEST: poke=0x4F000584:{0|1|7|-1} poke=0x4E800268:{0|0x3F800000|0x7FC00000} poke=0x4E80026C:{0|0x3F800000}
// PON_TEST: poke=0x4E800260:{0|0|0x3F800000|0x7FC00000} poke=0x4E000674:{0|1} poke=0x4E0006D4:0x4C800000
// PON_TEST: poke=0x4C800044:{0|8} poke=0x4E8006D4:0x4C900000 poke=0x4C900034:0x4CA00000 poke=0x4CA00000:{0x00070000|0x00010000}
PON_FUNC(0x0005E086) void FightAI::ClearPending(bool all) {
    if (!all) {
        FightActorAI* opponent = m_39C;
        if (opponent != NULL) {
            if (m_480 > 0 && opponent->m_268 != 0.0f)
                m_480 = 0;
            if (m_481 > 0 && opponent->m_26C != 0.0f)
                m_481 = 0;
            if (m_484 <= 0)
                return;
            if (opponent->m_260 == 0.0f &&
                (m_owner->m_674 == 0 || !(m_owner->animState->m_flags44 & 8)) &&
                m_484 == opponent->animState->action->id)
                return;
            m_484 = 0;
            return;
        }
    }
    m_480 = 0;
    m_481 = 0;
    m_484 = 0;
}

// The move kind a strategy kind uses (-1: none).
// PON_TEST: conv=thiscall args={0xB|0x22|0x23|0x12|0x24|0x25|0x13|0x26|0xF|0xE|0xC|0xD|0|0x27|-1} ret=int seeds=128
PON_FUNC(0x0005E13A) s32 FightAI::StrategyToMoveKind(s32 strategy) {
    switch (strategy) {
    case 0xB:
        return 0;
    case 0x22:
        return 4;
    case 0x23:
        return 6;
    case 0x12:
    case 0x24:
    case 0x25:
        return 1;
    case 0x13:
        return 2;
    case 0x26:
        return 8;
    case 0xF:
        return 10;
    case 0xE:
        return 11;
    case 0xC:
        return 12;
    case 0xD:
        return 13;
    }
    return -1;
}

// The actor flags (+0xA0, AI +0x5E0) a strategy kind sets (-1: none).
// PON_TEST: conv=thiscall args={0xB|0x22|0x23|0x12|0x24|0x25|0x13|0x26|0xF|0xE|0xC|0xD|0|0x27|-1} ret=int seeds=128
PON_FUNC(0x0005E1AC) u32 FightAI::StrategyToActorFlags(s32 strategy) {
    switch (strategy) {
    case 0xB:
    case 0x26:
        return 0x10000;
    case 0x22:
        return 0x10400;
    case 0x23:
        return 0x20400;
    case 0x12:
    case 0x24:
    case 0x25:
        return 0x800;
    case 0x13:
        return 0x20000;
    case 0xF:
        return 0x4001;
    case 0xE:
        return 0x4002;
    case 0xC:
        return 0x4004;
    case 0xD:
        return 0x4008;
    }
    return 0xFFFFFFFF;
}

// Forgets the current move.
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0005E234) void FightAI::ResetMove() {
    m_438 = -1;
    m_3B0 = 0;
    m_4B0 = 0;
    m_3B2 = 0;
    m_3B1 = 0;
    m_420 = 0;
    m_421 = 0;
    m_488 = 0;
    m_480 = 0;
    m_481 = 0;
    m_484 = 0;
}

// While m_428 is positive, counts frames in m_42C up to the mood's +0x76 * 0.03
// (x87 double compare), then clears both.
// PON_TEST: conv=thiscall ret=bool seeds=128 poke=0x4F000528:{0|1|-1|5} poke=0x4F00052C:{0|2|29|99|-5}
// PON_TEST: poke=0x4F000184:{0|0x00640000|0x03E80000|0xFC180000|0x03E70000}
PON_FUNC(0x0005E5A2) bool FightAI::CountDown428() {
    if (m_428 > 0) {
        m_42C++;
        if ((f64)m_42C >= (f64)m_mood.m_76 * 0.03)
            m_428 = 0, m_42C = 0;
    }
    return true;
}

// PON_TEST: conv=thiscall args=ptr ret=bool poke=0x4000036C:{0|0x80000000|0x3F800000|0x7FC00000}
PON_FUNC(0x0005E6AE) bool FightAI::IsIdle26C(FightActorAI* ai) {
    return ai->m_26C == 0.0f;
}

// True when the AI's animation runs with +0x268 below the other three timers,
// when it is linked (master / slave) or when +0x268 is 0.
// PON_FIXTURE timers4: poke=0x40000360:{0|0x3F800000|0x40000000|0x7FC00000} poke=0x40000364:{0|0x3F800000|0x40000000|0x7FC00000}
// PON_FIXTURE timers4: poke=0x40000368:{0|0x3F800000|0x40000000|0x7FC00000|0x80000000} poke=0x4000036C:{0|0x3F800000|0x40000000|0x7FC00000}
// PON_TEST: conv=thiscall args=ptr ret=bool seeds=1024 poke=0x400007D4:{0|0x4C800000|0x4C800000} poke=0x4C800060:{0|1|1}
// PON_TEST: poke=0x40000780:{0|0|0|1} poke=0x40000784:{0|0|0|1} poke=0x40000368:{0x3F800000|0x3F800000|0|0x7FC00000}
// PON_TEST: poke=0x40000360:{0x40000000|0x40000000|0x3F800000|0|0x7FC00000} poke=0x40000364:{0x40000000|0x40000000|0x3F800000|0|0x7FC00000}
// PON_TEST: poke=0x4000036C:{0x40000000|0x40000000|0x3F800000|0|0x7FC00000}
PON_FUNC(0x0005E6D0) bool FightAI::Fn_0005E6D0(FightActorAI* ai) {
    if (ai->animState != NULL && ai->animState->m_60 != 0 && ai->m_264 > ai->m_268 && ai->m_260 > ai->m_268 &&
        ai->m_26C > ai->m_268)
        return true;
    if (ai->master != NULL || ai->slave != NULL)
        return true;
    return ai->m_268 == 0.0f;
}

// For the player's AI while its animation runs with +0x260 not above the other
// three timers: whether +0x1F4 reaches the level of the highest player flag
// 8..5 that is set (flag 8: 5, ..., flag 5: 2).
// PON_TEST: conv=thiscall args=ptr ret=bool seeds=256 use=timers4 poke=0x400007D4:{0|0x4C800000|0x4C800000} poke=0x4C800060:{0|1|1}
// PON_TEST: poke=0x4000051C:{0x4D000000|0x4D000000|0} poke=0x002EEC54:0x41000000 poke=0x41000144:0x4D000000
// PON_TEST: poke=0x400002F4:{0|1|2|3|4|5|6} stub=0x00047D78:{0|0|1}
PON_FUNC(0x0005E740) bool FightAI::Fn_0005E740(FightActorAI* ai) {
    if (ai->animState != NULL && ai->animState->m_60 != 0 && !(ai->m_260 > ai->m_264) && !(ai->m_260 > ai->m_268) &&
        !(ai->m_260 > ai->m_26C) && ai->actor == (FightActor*)g_gamePointers->playerActor) {
        s32 level = ai->m_1F4;
        if (level != 0) {
            s32 need = 5;
            for (s32 flag = 8; flag >= 5; flag--, need--) {
                if (g_pPlayer->IsFlag98Set(flag))
                    return level >= need;
            }
        }
    }
    return false;
}

// Picks a strategy of `type` for the actor's class: the table is scanned while
// the entries match the class (byte test, then the whole mask) and belong to
// one group; entries with a positive weight for the mood's phase (+0x6D) are
// candidates (at most 16 fit). The candidates are sorted by weight (insertion
// sort, 4-byte memcpy moves), the weights scaled to percent and one is drawn
// from the heaviest down. The "phase is out of bound" message cannot appear:
// every candidate has a positive weight, so the total is never 0
// (dead=0x6009C-0x600B7), and the last candidate is always taken (dead=0x60155).
// PON_FIXTURE strat: poke=0x002F3A18:0x47000000 poke=0x002F3A1C:{0|1|2|2|2|3|4|5|6}
// PON_FIXTURE strat: poke=0x47000010:{0x13|0x13|0x13|0x113|0x03} poke=0x47000014:{0x0F|0x0F|0x0F|0x0003|0x07}
// PON_FIXTURE strat: poke=0x47000020:{0x03020100|0x03020100|0x7F000500|0xFF0000FF} poke=0x47000024:{0x00050009|0x7FFF0003|0xFFFF0000}
// PON_FIXTURE strat: poke=0x47000038:{0x13|0x13|0x13|0x23|0x113} poke=0x4700003C:{0x0F|0x0F|0x0F|0x0003}
// PON_FIXTURE strat: poke=0x47000048:{0x04030200|0x04030200|0x01000300|0x02020200} poke=0x4700004C:{0x00010002|0x00040000|0x00020002}
// PON_FIXTURE strat: poke=0x47000060:{0x13|0x13|0x03} poke=0x47000064:{0x0F|0x0F|0x0003}
// PON_FIXTURE strat: poke=0x47000070:{0x05040300|0x02000100} poke=0x47000074:{0x00030004|0x00010001}
// PON_FIXTURE strat: poke=0x47000088:{0x13|0x13|0x113} poke=0x4700008C:{0x0F|0x0F}
// PON_FIXTURE strat: poke=0x47000098:{0x01010100|0x09090900} poke=0x4700009C:{0x00020002|0x00090009}
// PON_FIXTURE strat: poke=0x470000B0:{0x13|0x113} poke=0x470000B4:{0x0F|0x03}
// PON_FIXTURE strat: poke=0x470000C0:{0x01010100|0x09090900} poke=0x470000C4:{0x00020002|0x00090009}
// PON_FIXTURE strat: poke=0x470000D8:{0x13|0x13} poke=0x470000DC:{0x0F|0x0F}
// PON_FIXTURE strat: poke=0x470000E8:{0x04040400|0x02020200} poke=0x470000EC:{0x00030003|0x00030003}
// PON_TEST: conv=thiscall args={0xF|0xF|0xF|3} ret=bool use=owner,strat seeds=2048 dead=0x6009C-0x600B7,0x60155
// PON_TEST: poke=0x4D800044:{0x13|0x13|0x13|0x113|0x03} poke=0x4F00017C:{0|0|0|0x100|0x200|0x300|0x400|0x500}
// PON_TEST: stub=0x0005CA67:{0|0|0|0|0|-1|0x10001|5} stub=0x001F9A11:{0|1|20|33|40|49|50|60|66|66|66|67|80|98|99|0x7FFF}
PON_FUNC(0x0005FEEE) bool FightAI::PickStrategy(s32 type) {
    u32 classMask = m_owner->actor->m_class->charType;
    m_strategy = NULL;
    s32 count = 0;
    FightStrategy* candidates[16];
    memset(candidates, 0, sizeof(candidates));
    s32 phase = m_mood.m_6D;
    s32 group = -1;
    bool found = false;
    s32 total = 0;
    for (s32 i = 0; i < g_strategyCount; i++) {
        FightStrategy* st = &g_strategies[i];
        if ((u8)(classMask & st->classMask) == 0 || (classMask == st->classMask && st->type != type)) {
            if (found)
                break;
            continue;
        }
        if (classMask != st->classMask)
            continue;
        s32 g = StrategyGroup(st);
        if (g == -1) {
            if (group != -1)
                break;
            continue;
        }
        if (group == -1)
            group = g;
        else if (group != g)
            break;
        found = true;
        s32 w;
        if (phase == 0)
            w = st->weight0;
        else if (phase == 1)
            w = st->weight1;
        else if (phase == 2)
            w = st->weight2;
        else if (phase == 3)
            w = st->weight3;
        else if (phase == 4)
            w = st->weight4;
        else
            continue;
        if (w > 0)
            candidates[count++] = st;
    }
    if (count == 0)
        return false;
    struct Order {
        s16 index;
        s16 weight;
    } order[20];
    for (s32 j = 0; j < count; j++) {
        s32 w;
        if (phase == 0)
            w = candidates[j]->weight0;
        else if (phase == 1)
            w = candidates[j]->weight1;
        else if (phase == 2)
            w = candidates[j]->weight2;
        else if (phase == 3)
            w = candidates[j]->weight3;
        else if (phase == 4)
            w = candidates[j]->weight4;
        else
            break;
        total += w;
        s32 k;
        for (k = 0; k < j; k++) {
            if (order[k].weight > w)
                break;
        }
        if (k < j) {
            for (s32 m = j; m > k; m--)
                memcpy(&order[m], &order[m - 1], 4);
            order[k].index = (s16)j;
            order[k].weight = (s16)w;
        } else {
            order[j].weight = (s16)w;
            order[j].index = (s16)j;
        }
    }
    if (total == 0) {
        RimTrace("Entity ID %d is tring to pick a strategy, but his phase is out of bound (%d)\n", m_owner->actor->id,
                 phase);
        return false;
    }
    f32 scale = 100.0f / (f32)total;
    s32 r = rand() % 100;
    s32 sum = 0;
    for (s32 n = count - 1; n >= 0; n--) {
        f32 v = (f32)order[n].weight * scale;
        order[n].weight = (s16)(s32)v;
        sum += (s32)v;
        if (sum >= r || n == 0) {
            m_strategy = candidates[order[n].index];
            return true;
        }
    }
    return false;
}

// While the opponent is stunned (and no move runs) picks a strategy of type
// 0xF once (m_3AC bit 0) and starts it: the strategy's actor flags go to the
// actor (+0xA0) and its AI (+0x5E0). Returns false when one started.
// ResetMove is executed: the original keeps the flags in EDX across that call.
// PON_TEST: conv=thiscall ret=bool seeds=256 use=owner execute=0x0005E234
// PON_TEST: poke=0x4F00049C:0x4E800000 poke=0x4E8002B8:{0|0x3F800000|0x3F800000|0x7FC00000}
// PON_TEST: poke=0x4F0004B0:{0|0|1} poke=0x4F0004AC:{0|0|1|0xFFFFFFFE} stub=0x0005FEEE:{0|1|1}
// PON_TEST: poke=0x4F000108:0x47000000 stub=0x0005E1AC:{-1|0x800|0x10400|0x4001}
PON_FUNC(0x0006016D) bool FightAI::ChooseStrategy() {
    if (m_39C->stun > 0.0f && m_3B0 == 0) {
        if (!(m_3AC & 1) && PickStrategy(0xF)) {
            u32 flags = StrategyToActorFlags(m_strategy->events[0]);
            if (flags != 0xFFFFFFFF) {
                ResetMove();
                m_owner->actor->m_0B0[0] = 0;
                m_owner->actor->m_0B0[1] = 0;
                m_owner->actor->m_0B0[2] = 0;
                m_owner->actor->m_0B0[3] = 0;
                m_434 = 0.0f;
                m_3B0 = 1;
                m_4B1 = 1;
                if (flags == 0x800)
                    m_4B1 = 0;
                m_owner->actor->m_flagsA0 |= flags;
                m_owner->m_flags5E0 |= flags;
                m_3AC |= 1;
                return false;
            }
            m_strategy = NULL;
        }
    } else if (m_3AC & 1) {
        m_3AC &= ~1u;
    }
    return true;
}

// A random value from the mood's +0x7A to +0x78, both scaled by brain stats 9
// and 10 (not in level 5, load point 0); the sum is returned unrounded in ST0.
// PON_TEST: conv=thiscall ret=double seeds=256 use=owner poke=0x002EEC54:0x41000000
// PON_TEST: poke=0x41000120:{5|5|3} poke=0x41000124:{0|1} poke=0x4F000188:{0x00640014|0x0014000A|0x00050005|0xFFF60064}
PON_FUNC(0x00060270) x87 FightAI::RandomStatRange() {
    FightBrain* brain = m_owner->actor->m_brain;
    f32 lo = (f32)m_mood.m_7A;
    f32 loScaled = (f32)(Brain_GetStat_00021E6B(brain, 9) * lo);
    f32 hi = (f32)m_mood.m_78;
    f32 hiScaled = (f32)(Brain_GetStat_00021E6B(brain, 10) * hi);
    f32 range;
    if (g_gamePointers->level == 5 && g_gamePointers->loadpoint == 0) {
        loScaled = lo;
        range = hi - loScaled;
    } else {
        range = hiScaled - loScaled;
    }
    s32 r;
    if (range == 0.0f)
        r = 0;
    else
        r = RandomBelow((s32)range);
    return (x87)r + loScaled;
}

// Counts the delay m_43C (milliseconds) down while the opponent is fightable
// and the AI could act; true when no delay is left. In level 12, load point 2
// m_450 is set; outside level type 4 the AI does not wait in modes 1 and 3.
// PON_FIXTURE gpdbg: poke=0x002EEC54:0x41000000 poke=0x002EF594:0x41800000 poke=0x41800314:{0|0|4}
// PON_FIXTURE gpdbg: poke=0x41000120:{12|12|3} poke=0x41000124:{2|2|0}
// PON_FIXTURE opp: poke=0x4F00049C:{0x4E800000|0x4E800000|0x4E800000|0} poke=0x4E8005D4:{0|0x400|0x400}
// PON_FIXTURE opp: poke=0x4E8002B8:{0|0x3F800000} poke=0x4E80041C:0x4D800000 poke=0x4D8004A8:{0|0|0x4C000000}
// PON_FIXTURE opp: poke=0x4E800294:{0x3F800000|0x3F800000|0|0x7FC00000}
// PON_TEST: conv=thiscall ret=bool seeds=512 use=owner,gpdbg,opp,ai,aitimers stub=0x000AF083:{0|1}
// PON_TEST: poke=0x4F0004A8:{0|1|3|2} poke=0x4F000550:{0|1|2} poke=0x4E0005D4:{0|0|0x800|0x4000|0x400}
// PON_TEST: poke=0x4F00053C:{0x447A0000|0x41200000|0x41200000|0|0xC1200000|0x7FC00000} poke=0x002EED2C:{0x3C888889|0x3D000000|0x7FC00000}
// PON_TEST: poke=0x4F000590:{0|0x41000000|0x7FC00000} poke=0x4F0004B0:{0|1|2}
// PON_TEST: poke=0x4E000260:{0x3F800000|0x3F800000|0x3F800000|0} poke=0x4E000264:{0x3F800000|0x3F800000|0x3F800000|0}
// PON_TEST: poke=0x4E000268:{0x3F800000|0x3F800000|0x3F800000|0} poke=0x4E00026C:{0x3F800000|0x3F800000|0x3F800000|0}
// PON_TEST: poke=0x4E000270:{0x3F800000|0x3F800000|0x3F800000|0}
PON_FUNC(0x0005E27A) bool FightAI::CheckAttackDelay() {
    bool special = g_gamePointers->level == 12 && g_gamePointers->loadpoint == 2;
    if (g_debugSettings->m_314 == 4) {
        if (special)
            m_450 = 1;
    } else if (special) {
        m_450 = 1;
    } else if (m_3A8 == 1 || m_3A8 == 3) {
        return false;
    }
    FightActorAI* opponent = m_39C;
    FightActorAI* ai = m_owner;
    u32 flags = ai->m_flags5D4;
    bool fightable = true;
    if (opponent == NULL || ((opponent->m_flags5D4 & 0x400) && opponent->stun == 0.0f) ||
        (opponent->actor->fightCom != NULL && m_450 != 1) || opponent->m_294 == 0.0f)
        fightable = false;
    s32 levelType = g_debugSettings->m_314;
    if (levelType != 4 && (flags & 0x4800))
        fightable = false;
    if (!(m_43C > 0.0f))
        return true;
    if (!fightable)
        return false;
    if (ai->m_260 == 0.0f || ai->m_264 == 0.0f || ai->m_268 == 0.0f || ai->m_26C == 0.0f)
        return false;
    if (levelType != 4 && ai->m_270 == 0.0f)
        return false;
    if (ai->animState != NULL && ai->animState->m_60 != 0)
        return false;
    if (!ai->actor->IsPlayer_000AF083() && g_fightAI_2CFA54 >= m_490)
        return false;
    if (!m_owner->actor->IsPlayer_000AF083() && m_3B0 == 1)
        return false;
    if (flags & 0x400)
        return false;
    m_43C = m_43C - g_frameTime_002EED2C * 1000.0f;
    if (0.0f >= m_43C) {
        m_43C = 0.0f;
        return true;
    }
    return false;
}

// Drops the strategy when the AI has flag 0x400 and clears m_3AC bit 2 with
// flags 0x400 / 0x800000; without m_3A0 the pending counters are cleared. The
// current move (m_438) is dropped unless the AI can act. ResetMove is executed:
// the original keeps the flags in EDX across that call.
// PON_TEST: conv=thiscall ret=bool seeds=512 use=owner,ai,aitimers execute=0x0005E234 stub=0x000AF083:{0|1}
// PON_TEST: poke=0x4E0005D4:{0|0|0x400|0x800000|0x800400} poke=0x4F0004AC:{0|4|0xFFFFFFFF} poke=0x4F0004A0:{0|1}
// PON_TEST: poke=0x4F000538:{-1|0|0|5} poke=0x4F000590:{0|0x41000000|0x7FC00000} poke=0x4F0004B0:{0|1|2}
PON_FUNC(0x0005E45E) bool FightAI::CheckMove() {
    u32 flags = m_owner->m_flags5D4;
    u32 waiting = flags & 0x400;
    if (waiting) {
        ResetMove();
        m_strategy = NULL;
        if (m_3AC & 4)
            m_3AC &= ~4u;
    }
    if (flags & 0x800000) {
        if (m_3AC & 4)
            m_3AC &= ~4u;
    }
    if (m_3A0 == NULL) {
        m_488 = 0;
        m_480 = 0;
        m_481 = 0;
        m_484 = 0;
    }
    if (m_438 == -1)
        return true;
    if (waiting == 0) {
        FightActorAI* ai = m_owner;
        if (ai->m_260 != 0.0f && ai->m_264 != 0.0f && ai->m_268 != 0.0f && ai->m_26C != 0.0f &&
            (g_debugSettings->m_314 == 4 || ai->m_270 != 0.0f) &&
            (ai->animState == NULL || ai->animState->m_60 == 0) &&
            (ai->actor->IsPlayer_000AF083() || !(g_fightAI_2CFA54 >= m_490))) {
            if (m_owner->actor->IsPlayer_000AF083() || m_3B0 != 1)
                return true;
        }
    }
    m_438 = -1;
    return true;
}

// Sends the actor to the first free valid slot (1-3) of the opponent's fight
// triangle whose position is set (AI command 5); returns the slot or -1. The
// agent bytes +0x264 / +0x265 take the low bytes of the slot's +0x3C / +0x40
// of every free slot looked at.
// PON_TEST: conv=thiscall ret=int seeds=256 use=owner poke=0x4F00049C:{0x4E800000|0x4E800000|0x4E800000|0}
// PON_TEST: poke=0x4E80041C:0x4D800000 poke=0x4D8004A8:{0x4C400000|0x4C400000|0}
// PON_TEST: poke=0x4C400060:{0|0|1} poke=0x4C400068:{0x0100|0x0000|0x0100} poke=0x4C40006A:{0|0x3F800000}
// PON_TEST: poke=0x4C4000A4:{0|0|1} poke=0x4C4000AC:{0x0100|0x0000} poke=0x4C4000AE:{0|0x3F800000}
// PON_TEST: poke=0x4C4000E8:{0|1} poke=0x4C4000F0:{0x0100|0x0100|0x0000} poke=0x4C4000F2:{0|0x3F800000}
// PON_TEST: execute=0x00059611
PON_FUNC(0x0005E5ED) s32 FightAI::GoToFreeSlot() {
    if (m_39C == NULL)
        return -1;
    FightCom* com = m_39C->actor->fightCom;
    if (com == NULL)
        return -1;
    for (s32 i = 1; i < 4; i++) {
        FightSlot* slot = &com->slots[i];
        if (slot->occupant == NULL && slot->valid) {
            m_owner->actor->m_brain->agent->m_264 = (u8)slot->m_3C;
            m_owner->actor->m_brain->agent->m_265 = (u8)slot->m_40;
            if (!Vec3_IsZero_00059611(&slot->pos)) {
                m_owner->actor->m_brain->agent->EnqueueAt_00099AEB(slot->pos, 5, 0);
                return i;
            }
        }
    }
    return -1;
}

// Whether the AI may fight this frame; first adds the frame scale (viewport
// +0x2B0 / 0x002EECA4, clamped to 0.5-2) to m_490. Not for the player's actor,
// dead (health <= 0) or busy AIs, nor in level type 4 while RIM flags 0x203000
// are set; the player's actor with flag 0x40000 also loses AI flag 4.
// PON_TEST: conv=thiscall ret=bool seeds=1024 use=owner poke=0x4F000104:{0x48000000|0x48000000|0x48000000|0x48000000|0}
// PON_TEST: poke=0x4F000100:{0x4E000000|0x4E000000|0x4E000000|0x4E000000|0} poke=0x002EEC5C:0x41400000
// PON_TEST: poke=0x414002B0:{0x3C888889|0x3D888889|0x3B888889|0x7FC00000} poke=0x002EECA4:{0x3C888889|0x3C888889|0}
// PON_TEST: poke=0x4F000590:{0|0x41000000|0x7FC00000} poke=0x002EF594:0x41800000 poke=0x41800314:{0|0|4|4}
// PON_TEST: poke=0x002EEC54:0x41000000 poke=0x4100044C:{0|0|0x1000|0x200000} poke=0x41000144:{0|0x4D000000|0x4D000000}
// PON_TEST: poke=0x4D0000A0:{0|0x40000} poke=0x4E00041C:{0x4D000000|0x4D000000|0x4D000000|0}
// PON_TEST: poke=0x4D00016C:{0x4C000000|0x4C000000|0x4C000000|0} poke=0x4B00031C:{0|0|1} poke=0x4B000008:{0|0|0xC00000|0x400000}
// PON_TEST: poke=0x4E0005D4:{0|0|0|0x200|0x400004|4} poke=0x4D0003C0:{0x42C80000|0x42C80000|0x42C80000|0|0x7FC00000|0xBF800000}
// PON_TEST: poke=0x4E000268:{0|0|0x3F800000|0x7FC00000} poke=0x4E000260:{0|0x3F800000|0x7FC00000}
PON_FUNC(0x00060932) bool FightAI::CanFight() {
    if (m_baseMood == NULL)
        return false;
    FightActorAI* ai = m_owner;
    if (ai == NULL)
        return false;
    f32 scale = g_fightViewport_002EEC5C->m_2B0 / g_frameTime_002EECA4;
    if (0.5f > scale)
        scale = 0.5f;
    else if (scale > 2.0f)
        scale = 2.0f;
    m_490 += scale;
    s32 levelType = g_debugSettings->m_314;
    if (levelType == 4 && (g_gamePointers->rimFlags & 0x203000))
        return false;
    FightActor* actor = ai->actor;
    FightActor* player = (FightActor*)g_gamePointers->playerActor;
    if (actor == player && (actor->m_flagsA0 & 0x40000)) {
        ai->m_flags5D4 &= ~4u;
        return false;
    }
    if (actor == NULL || actor->m_brain == NULL || actor == player)
        return false;
    FightAgent* agent = actor->m_brain->agent;
    if (agent->m_31C != 0)
        return false;
    if (ai->m_flags5D4 & 0x400200)
        return false;
    if (0.0f >= actor->health)
        return false;
    if (levelType != 4)
        return !(agent->m_00A & 0xC0);
    if (ai->m_268 != 0.0f)
        return true;
    return ai->m_260 != 0.0f;
}

// Per frame: advances m_48C by the frame scale; counts the hit-reaction delay
// m_458 down and, when the actor was hit (+0xB0 flag 0x400, not by damage types
// 0x36-0x38), rolls the mood's reaction chance (+0x68 with AI flag 0x800, else
// +0x89) for actor event 10 and waits 10 frames. Then fight message 1 ends the
// fight ("Interesting. %d is leaving FightAI.") and message 2 makes the AI wait
// (m_49C 3).
// PON_TEST: conv=thiscall ret=void seeds=512 use=owner poke=0x002EEC5C:0x41400000
// PON_TEST: poke=0x414002B0:{0x3C888889|0x3D888889|0x3B888889} poke=0x002EECA4:0x3C888889
// PON_TEST: poke=0x4F000558:{0|0|1|2|-3} poke=0x4E000868:{0|0x36|0x38|0x39|0x35} poke=0x4D0000B0:{0|0x400|0x400|0xFFFFFBFF}
// PON_TEST: poke=0x4E0005D4:{0|0x800} poke=0x4F000178:{0|0x32|0x64|0xFF} poke=0x4F000198:{0|0x3200|0x6400|0xFF00}
// PON_TEST: stub=0x001F9A11:{0|50|99|7|0x7FFF} poke=0x4F000540:{0|0|1|2|3|0xFFFFFFFC|0x10001}
// PON_TEST: poke=0x002EF594:0x41800000 poke=0x418002CC:{0|4} poke=0x4C000314:{0|5|0x105}
PON_FUNC(0x0005FC1E) void FightAI::HandleMessages() {
    f32 scale = g_fightViewport_002EEC5C->m_2B0 / g_frameTime_002EECA4;
    if (0.5f > scale)
        scale = 0.5f;
    else if (scale > 2.0f)
        scale = 2.0f;
    m_48C = scale + m_48C;
    if (m_458 > 0) {
        m_458--;
        if (m_458 <= 0)
            m_458 = 0;
    }
    FightActorAI* ai = m_owner;
    if ((ai->lastDamageType < 0x36 || ai->lastDamageType > 0x38) && (ai->actor->m_0B0[0] & 0x400)) {
        if (m_458 == 0) {
            if (ai->m_flags5D4 & 0x800) {
                if (m_mood.m_68 > 0 && rand() % 100 <= m_mood.m_68)
                    Actor_Event_00086C6A(m_owner->actor, 10, 0);
            } else {
                if (m_mood.m_89 > 0 && rand() % 100 <= m_mood.m_89)
                    Actor_Event_00086C6A(m_owner->actor, 10, 0);
            }
            m_458 = 10;
        }
        m_owner->actor->m_0B0[0] = 0;
    }
    u32 messages = m_fightMessages;
    if (messages == 0)
        return;
    if (messages & 1) {
        if (g_debugSettings->m_2CC == 4)
            RimTrace("Interesting. %d is leaving FightAI.", m_owner->actor->id);
        FightBrain* brain = m_owner->actor->m_brain;
        if (brain->m_314 == 5)
            brain->agent->Fn_00097945(0, 0, 0);
        m_owner->m_flags5D4 &= ~4u;
        m_3B0 = 0;
        m_4B0 = 0;
        m_3B2 = 0;
        m_3B1 = 0;
        m_488 = 0;
        m_480 = 0;
        m_481 = 0;
        m_484 = 0;
        m_fightMessages = 0;
    } else if (messages & 2) {
        m_fightMessages = messages & ~2u;
        m_4B0 = 1;
        m_49C = 3;
        m_490 = 0.0f;
        m_438 = 1;
    }
}

// Lets the damage adaptation (AdaptToDamage) wear off: each value above 0
// loses its mood byte * 0.001 per call and stops at 0.
#define FIGHTAI_DECAY(i, rate)                                     \
    if (m_damageAdapt[i] > 0.0f) {                                 \
        f32 v = m_damageAdapt[i] - (f32)(rate) * 0.001f;          \
        m_damageAdapt[i] = v;                                      \
        if (0.0f >= v)                                             \
            m_damageAdapt[i] = 0.0f;                               \
    }
// PON_FIXTURE decay: poke=0x4F000568:{0|0x42C80000|0x3A83126F|0x3C000000|0x7FC00000} poke=0x4F00056C:{0|0x42C80000|0x3A83126F|0x3C000000}
// PON_FIXTURE decay: poke=0x4F000570:{0|0x42C80000|0x3A83126F|0x3C000000} poke=0x4F000574:{0|0x42C80000|0x3A83126F|0xBF800000}
// PON_FIXTURE decay: poke=0x4F000578:{0|0x42C80000|0x3A83126F|0x3C000000} poke=0x4F00057C:{0|0x42C80000|0x3A83126F|0x3C000000}
// PON_TEST: conv=thiscall ret=void seeds=256 use=decay
// PON_TEST: poke=0x4F0001AC:{0|0x05FF6432|0x7F810101|0x01010101|0x64646464}
// PON_TEST: poke=0x4F0001B0:{0|0x05FF6432|0x7F810101|0x80000101|0x01010101|0x64646464}
// PON_TEST: poke=0x4F0001B4:{0|0x05FF6432|0x7F810101|0x80000101|0x00010001|0x00640064}
// PON_TEST: poke=0x4F00055C:{0|0x42C80000|0x3A83126F|0x3C000000|0x7FC00000} poke=0x4F000560:{0|0x42C80000|0x3A83126F|0x3C000000}
// PON_TEST: poke=0x4F000564:{0|0x42C80000|0x3A83126F|0x3C000000}
PON_FUNC(0x00060739) void FightAI::DecayDamageAdapt() {
    FIGHTAI_DECAY(0, m_mood.m_9E)
    FIGHTAI_DECAY(1, m_mood.m_9D)
    FIGHTAI_DECAY(2, m_mood.m_9F)
    FIGHTAI_DECAY(3, m_mood.m_A1)
    FIGHTAI_DECAY(4, m_mood.m_A0)
    FIGHTAI_DECAY(5, m_mood.m_A2)
    FIGHTAI_DECAY(6, m_mood.m_A3)
    FIGHTAI_DECAY(7, m_mood.m_A4)
    FIGHTAI_DECAY(8, m_mood.m_A6)
}
#undef FIGHTAI_DECAY

// Fight message 8 starts the fight ("WOO-HOO - %d is entering FightAI"):
// unless m_4AC (or, in level type 4, gamepointers +0x5B8 is 1 or 4) a
// strategy of type 7 is picked and its move started; message 0x10 picks a
// strategy of type 0xE (move kind 0xC, no move number). Returns false when a
// move started. The move kind / chance helpers are executed: the original
// keeps the strategy in EDX across those calls.
// PON_TEST: conv=thiscall ret=bool seeds=512 use=owner execute=0x0005E13A,0x0005CAC8
// PON_TEST: poke=0x4F000540:{0|8|0x10|0x18|0xFFFFFFFF} poke=0x002EF594:0x41800000 poke=0x418002CC:{0|4}
// PON_TEST: poke=0x41800314:{0|0|4} poke=0x002EEC54:0x41000000 poke=0x410005B8:{0|1|4} poke=0x4F0005AC:{0|0|1}
// PON_TEST: stub=0x0005FEEE:{0|1|1} poke=0x4F000108:0x47000000 poke=0x47000014:{0x0B000000|0x22000000|0x0C000000|0x01000000}
// PON_TEST: poke=0x4F00018C:{0|0x0101|0xFF00|0x0100} poke=0x4F000194:{0|0x01000000|0xFF000000} poke=0x4F00019C:{0|0x01000000}
PON_FUNC(0x00060F2C) bool FightAI::EnterFight() {
    if (m_fightMessages & 8) {
        if (g_debugSettings->m_2CC == 4)
            RimTrace("WOO-HOO - %d is entering FightAI. Let the ass kicking commence.\n", m_owner->actor->id);
        m_fightMessages &= ~8u;
        if (g_debugSettings->m_314 == 4) {
            s32 v = g_gamePointers->m_5B8;
            if (v == 1 || v == 4)
                return true;
        }
        if (m_4AC == 0 && PickStrategy(7)) {
            FightStrategy* strategy = m_strategy;
            s32 kind = StrategyToMoveKind(strategy->events[0]);
            if (kind != -1) {
                if (MoveMoodChance(kind) <= 0) {
                    m_strategy = NULL;
                    return true;
                }
                m_49C = 1;
                m_490 = 0.0f;
                m_438 = kind;
                m_434 = 0.0f;
                m_3B0 = 1;
                m_4B1 = 1;
                u32 flags = StrategyToActorFlags(strategy->events[0]);
                m_owner->actor->m_flagsA0 |= flags;
                m_owner->m_flags5E0 |= flags;
                return false;
            }
            m_strategy = NULL;
        }
    }
    u32 messages = m_fightMessages;
    if (!(messages & 0x10))
        return true;
    m_fightMessages = messages & ~0x10u;
    if (!PickStrategy(0xE))
        return true;
    s32 kind = StrategyToMoveKind(m_strategy->events[0]);
    if (kind == -1 || MoveMoodChance(kind) <= 0) {
        m_strategy = NULL;
        return true;
    }
    m_49C = 0xC;
    m_490 = 0.0f;
    m_434 = 0.0f;
    m_3B0 = 1;
    m_4B1 = 0;
    return false;
}

// Once per opponent action (m_481) while the opponent's +0x26C timer is 0:
// rolls the mood's chance (+0x93 against opponents with AI flag 0x800 outside
// level type 4, else +0x88; against the player with AI flag 0x100 scaled by
// brain stat 0x17 * mood +0x6E / 100) plus the damage adaptation, and starts
// move 10-12 (in level type 4 with tie-up flag 8: move 10, after actor event
// 0xF). Name: hypothesis (moves 10-12 are the strategy kinds 0xF/0xE/0xC).
// PON_TEST: conv=thiscall ret=bool seeds=512 use=owner poke=0x4F00049C:0x4E800000 poke=0x4E80041C:0x4D800000
// PON_TEST: poke=0x4E80026C:{0|0|0x3F800000|0x7FC00000} poke=0x4F000580:{0|0|0x100|0x0101} stub=0x000AF083:{0|1}
// PON_TEST: poke=0x4E8005D4:{0|0x100|0x800|0x900} poke=0x002EF594:0x41800000 poke=0x41800314:{0|0|4}
// PON_TEST: poke=0x4F00017C:{0|0x00640000|0x00320000|0x009C0000} poke=0x4F000198:{0|0x0A|0x64|0x64|0xC0}
// PON_TEST: poke=0x4F0001A0:{0|0x0A000000|0x64000000|0x9C000000} poke=0x4F000564:{0|0x41200000|0x7FC00000} poke=0x4F000570:{0|0x41200000}
// PON_TEST: stub=0x001F9A11:{0|1|5|50|99|0x7FFF}
// PON_TEST: poke=0x002EEC54:0x41000000 poke=0x41000520:{0|8}
PON_FUNC(0x0005CBBF) bool FightAI::TryDodge_0005CBBF() {
    FightActorAI* opponent = m_39C;
    if (opponent->m_26C != 0.0f || m_481 != 0)
        return false;
    m_438 = -1;
    m_481 = 1;
    f32 scale = 1.0f;
    if (opponent->actor->IsPlayer_000AF083() && (m_39C->m_flags5D4 & 0x100))
        scale = (f32)(Brain_GetStat_00021E6B(m_owner->actor->m_brain, 0x17) * ((x87)m_mood.m_6E * (x87)0.01f));
    s32 chance;
    f32* adapt;
    if ((m_39C->m_flags5D4 & 0x800) && g_debugSettings->m_314 != 4) {
        chance = m_mood.m_93;
        adapt = &m_damageAdapt[5];
    } else {
        chance = m_mood.m_88;
        adapt = &m_damageAdapt[2];
    }
    scale = (f32)chance * scale;
    if (!(scale > 0.0f))
        return false;
    s32 r = rand() % 100;
    if (!(*adapt + scale >= (f32)r))
        return false;
    s32 move;
    if (g_debugSettings->m_314 == 4) {
        Actor_Event_00086C6A(m_owner->actor, 0xF, 0);
        if (g_gamePointers->tieUpFlags & 8) {
            move = 0;
            goto start;
        }
    }
    move = rand() % 3;
start:
    m_438 = move + 10;
    m_49C = 7;
    m_490 = 0.0f;
    return true;
}

// A held gun of the opponent (not one that is itself held) loses its health
// (-1): the disarm of ReactToGrapple / ReactToStrike.
static inline void FightAI_DisarmGun(FightActor* weapon) {
    if (weapon != NULL && Weapon_IsGun(weapon->m_class->type, TRUE) && !(weapon->m_flags88 & 4))
        weapon->health = -1.0f;
}

// The chance scale against the player: brain stat 0x17 times mood +0x6E / 100
// (x87, rounded once), 1 otherwise.
// PON_FIXTURE react: use=owner poke=0x4F00049C:0x4E800000 poke=0x4E80041C:0x4D800000 stub=0x000AF083:{0|1}
// PON_FIXTURE react: poke=0x4E8005D4:{0|0x100|0x800|0x900|0x200000} poke=0x002EF594:0x41800000 poke=0x41800314:{0|0|4}
// PON_FIXTURE react: poke=0x4F00017C:{0|0x00640000|0x00320000|0x009C0000}
// PON_FIXTURE react: stub=0x001F9A11:{0|1|5|10|10|20|50|99|0x7FFF} poke=0x4D000144:0x4D900000 poke=0x4D900044:{0x2E0005|0x2E0005|0x13}
// PON_FIXTURE react: stub=0x0005C9E2:{-1|0|1} poke=0x4D800420:{0|0x4D400000} poke=0x4D80041C:{0|0x4D500000}
// PON_FIXTURE react: poke=0x4D400144:0x4DA00000 poke=0x4D500144:0x4DA00000 poke=0x4D400088:{0|4} poke=0x4D500088:{0|4}
// PON_FIXTURE react: stub=0x00049856:{0|1} poke=0x4F000558:{0x41200000|0|0x7FC00000|0x42C80000}
// PON_FIXTURE react: poke=0x4F00055C:{0|0x41200000|0x42C80000} poke=0x4F000560:{0|0x41200000|0x42C80000}
// PON_FIXTURE react: poke=0x4F000568:{0|0x41200000|0x42C80000} poke=0x4F00056C:{0|0x41200000|0x42C80000}
// PON_FIXTURE react: poke=0x4F000574:{0|0x41200000|0x42C80000} poke=0x4F000578:{0|0x41200000|0x42C80000}

// Twice in a row (m_480) while the opponent's +0x268 timer is 0 (and the
// opponent is linked only to this AI, or for AI opponents fights this actor):
// class 0x2E0005 with mood layer 0x50 disarms the player and stuns him; else
// the mood's chance (+0x8E against AI flag 0x200000, +0x91 against 0x800
// outside level type 4, else +0x7F) plus the damage adaptation starts move 1
// with actor event 0x12.
// PON_TEST: conv=thiscall ret=bool seeds=1024 use=react
// PON_TEST: poke=0x4E800268:{0|0|0|0x3F800000|0x7FC00000} poke=0x4E800290:{0|0x41700000|0x41800000|0x7FC00000}
// PON_TEST: poke=0x4E800680:{0|0|0x4E000000|0x4E400000} poke=0x4E800684:{0|0|0x4E000000|0x4E400000}
// PON_TEST: poke=0x4F0004A0:{0x4D000000|0x4D000000|0} poke=0x4F000580:{0|1|1|2|0x7F}
// PON_TEST: poke=0x4F00018C:{0|0x0A000000|0x64000000|0x9C000000} poke=0x4F00019C:{0|0x000A0000|0x00640000|0x009C0000}
// PON_TEST: poke=0x4F0001A0:{0|0x0A00|0x6400|0x9C00}
PON_FUNC(0x0005CD29) bool FightAI::ReactToGrapple_0005CD29() {
    FightActorAI* opponent = m_39C;
    if (opponent->m_268 != 0.0f)
        return false;
    if (g_debugSettings->m_314 != 4 && opponent->m_290 >= g_fightAI_2CFA58)
        return false;
    if (opponent->actor->IsPlayer_000AF083()) {
        FightActorAI* o = m_39C;
        if (o->master != NULL && o->master != m_owner)
            return false;
        if (o->slave != NULL && o->slave != m_owner)
            return false;
    } else if (m_3A0 != m_owner->actor) {
        return false;
    }
    if (m_480 >= 2)
        return false;
    f32 scale = 1.0f;
    if (m_39C->actor->IsPlayer_000AF083() && (m_39C->m_flags5D4 & 0x100))
        scale = (f32)(Brain_GetStat_00021E6B(m_owner->actor->m_brain, 0x17) * ((x87)m_mood.m_6E * (x87)0.01f));
    m_480++;
    if (m_480 < 2)
        return false;
    m_438 = -1;
    s32 count;
    if (m_owner->actor->m_class->charType == 0x2E0005 && FindMoodLayer(0x50) != -1 &&
        m_39C->actor->IsPlayer_000AF083()) {
        FightAI_DisarmGun(m_39C->actor->weapon420);
        FightAI_DisarmGun(m_39C->actor->weapon41C);
        m_39C->stun = g_fightAIDisarmStun_2CFA50;
        count = 1;
        m_438 = 1;
        m_49C = 0xE;
    } else {
        s32 chance;
        f32* adapt;
        u32 flags = m_39C->m_flags5D4;
        if (flags & 0x200000) {
            chance = m_mood.m_8E;
            adapt = &m_damageAdapt[7];
            count = 9;
        } else if ((flags & 0x800) && g_debugSettings->m_314 != 4) {
            chance = m_mood.m_91;
            adapt = &m_damageAdapt[3];
            count = 5;
        } else {
            chance = m_mood.m_7F;
            adapt = &m_damageAdapt[0];
            count = 1;
        }
        scale = (f32)chance * scale;
        if (!(scale > 0.0f))
            return false;
        s32 r = rand() % 100;
        if (!(*adapt + scale >= (f32)r))
            return false;
        m_438 = 1;
        Actor_Event_00086C6A(m_owner->actor, 0x12, 0);
        m_49C = 8;
    }
    m_498 = count;
    m_490 = 0.0f;
    return true;
}

// Once per opponent action (m_484 = its animation's id) while the opponent's
// +0x260 timer is 0: class 0x2E0005 with mood layer 0x50 disarms the player;
// else the mood's block chance (+0x8C against AI flag 0x200000, +0x90 against
// 0x800 outside level type 4, else +0x7D, which also counts the block chain
// m_488) plus the damage adaptation blocks (move 0), or the evade chance +0x83
// starts move 10-12 (only without the opponent's fight triangle or m_444).
// PON_TEST: conv=thiscall ret=bool seeds=1024 use=react
// PON_TEST: poke=0x4E800260:{0|0|0|0x3F800000|0x7FC00000} poke=0x4F000584:{0|0|0|3} poke=0x4E0001C8:{0|0|1}
// PON_TEST: poke=0x4E8006D4:0x4C900000 poke=0x4C900034:{0|0x4CA00000|0x4CA00000} poke=0x4CA00000:{0x00070000|0x00010000}
// PON_TEST: poke=0x4F00018C:{0|0x0A00|0x6400|0x9C00} poke=0x4F000190:{0|0x0A000000|0x64000000|0x9C000000}
// PON_TEST: poke=0x4F00019C:{0|0x0A|0x64|0x9C} poke=0x4F0001A0:{0|0x0A|0x64|0x9C}
// PON_TEST: poke=0x4D8004A8:{0|0|0x4C000000} poke=0x4F000544:{0|0|1} poke=0x4F000588:{0|5}
PON_FUNC(0x0005D00E) bool FightAI::ReactToStrike_0005D00E() {
    FightActorAI* opponent = m_39C;
    if (opponent->m_260 != 0.0f || m_484 != 0 || m_owner->m_1C8 != 0)
        return false;
    s32 r = rand() % 100;
    FightAnimAction* action = m_39C->animState->action;
    s32 id = action != NULL ? action->id : 1;
    m_438 = -1;
    f32 scale = 1.0f;
    m_484 = id;
    if (m_39C->actor->IsPlayer_000AF083() && (m_39C->m_flags5D4 & 0x100))
        scale = (f32)(Brain_GetStat_00021E6B(m_owner->actor->m_brain, 0x17) * ((x87)m_mood.m_6E * (x87)0.01f));
    if (m_owner->actor->m_class->charType == 0x2E0005 && FindMoodLayer(0x50) != -1 &&
        m_39C->actor->IsPlayer_000AF083()) {
        FightAI_DisarmGun(m_39C->actor->weapon420);
        FightAI_DisarmGun(m_39C->actor->weapon41C);
        m_39C->stun = g_fightAIDisarmStun_2CFA50;
        m_438 = 0;
        m_498 = 0;
        m_49C = 0xE;
        m_490 = 0.0f;
        return true;
    }
    f32 evade = (f32)m_mood.m_83 * scale;
    u32 flags = m_39C->m_flags5D4;
    bool counted = false;
    f32 chance;
    f32* adapt;
    s32 count;
    if (flags & 0x200000) {
        chance = (f32)m_mood.m_8C;
        adapt = &m_damageAdapt[6];
        count = 8;
    } else if ((flags & 0x800) && g_debugSettings->m_314 != 4) {
        chance = (f32)m_mood.m_90;
        adapt = &m_damageAdapt[4];
        count = 4;
    } else {
        chance = (f32)m_mood.m_7D;
        adapt = &m_damageAdapt[1];
        count = 0;
        counted = true;
    }
    chance = scale * chance;
    if (chance > 0.0f && *adapt + chance >= (f32)r) {
        m_438 = 0;
        m_49C = 9;
        m_490 = 0.0f;
        m_498 = count;
        if (counted) {
            m_488++;
            m_454 = m_488;
        }
        return true;
    }
    if (m_39C->actor->fightCom == NULL || m_444 == 0) {
        if (evade > 0.0f && evade >= (f32)r) {
            s32 move = rand() % 3;
            m_49C = 0xA;
            m_498 = count;
            m_438 = move + 10;
            m_490 = 0.0f;
            return true;
        }
    }
    return false;
}

// The parameters of move `move` from the merged mood: its value (scaled by the
// mood's +0x4A percent, or with `scaleByPlayer` by the player's scale
// 0x000AFE45 except for categories 2 and 6) and its two bytes; returns the
// move's category (0 for unknown moves). The switch of the original names the
// move records: moves 0x32-0x42 use records 0x33-0x43 and move 0x43 record
// 0x32; moves 0x19 and 0x32 take their second byte from record 0.
#define FIGHTAI_MOVE(k, rec, rec2, cat)            \
    case k:                                         \
        *value = (f32)m_mood.moves[rec].value;      \
        *b3 = (f32)m_mood.moves[rec].m_3;           \
        b2 = m_mood.moves[rec2].m_2;                \
        category = cat;                             \
        break;
// PON_TEST: conv=thiscall args={0x0|0x1|0x2|0x3|0x4|0x5|0x6|0x7|0x8|0x9|0xa|0xb|0xc|0xd|0xe|0xf|0x10|0x11|0x12|0x13|0x14|0x15|0x16|0x17|0x18|0x19|0x1a|0x1b|0x1c|0x1d|0x1e|0x1f|0x20|0x21|0x22|0x23|0x24|0x25|0x26|0x27|0x28|0x29|0x2a|0x2b|0x2c|0x2d|0x2e|0x2f|0x30|0x31|0x32|0x33|0x34|0x35|0x36|0x37|0x38|0x39|0x3a|0x3b|0x3c|0x3d|0x3e|0x3f|0x40|0x41|0x42|0x43|0x44|0x45|-1|0x7FFFFFFF},ptr,ptr,ptr,bool
// PON_TEST: ret=int seeds=1024
// PON_TEST: poke=0x4F000168:{0|0x00640000|0x00320000|0xFF9C0000}
PON_FUNC(0x0005D31A) s32 FightAI::GetMoveParams(s32 move, f32* value, f32* b3, f32* b2out, bool scaleByPlayer) {
    s32 category = 0;
    s32 b2;
    *value = 0.0f;
    *b3 = 0.0f;
    *b2out = 0.0f;
    switch (move) {
    FIGHTAI_MOVE(0x00, 0, 0, 0);
    FIGHTAI_MOVE(0x01, 1, 1, 0);
    FIGHTAI_MOVE(0x02, 2, 2, 0);
    FIGHTAI_MOVE(0x03, 3, 3, 0);
    FIGHTAI_MOVE(0x04, 4, 4, 0);
    FIGHTAI_MOVE(0x05, 5, 5, 0);
    FIGHTAI_MOVE(0x06, 6, 6, 0);
    FIGHTAI_MOVE(0x07, 7, 7, 0);
    FIGHTAI_MOVE(0x08, 8, 8, 4);
    FIGHTAI_MOVE(0x09, 9, 9, 4);
    FIGHTAI_MOVE(0x0A, 10, 10, 4);
    FIGHTAI_MOVE(0x0B, 11, 11, 0);
    FIGHTAI_MOVE(0x0C, 12, 12, 0);
    FIGHTAI_MOVE(0x0D, 13, 13, 0);
    FIGHTAI_MOVE(0x0E, 14, 14, 0);
    FIGHTAI_MOVE(0x0F, 15, 15, 0);
    FIGHTAI_MOVE(0x10, 16, 16, 0);
    FIGHTAI_MOVE(0x11, 17, 17, 0);
    FIGHTAI_MOVE(0x12, 18, 18, 0);
    FIGHTAI_MOVE(0x13, 19, 19, 0);
    FIGHTAI_MOVE(0x14, 20, 20, 0);
    FIGHTAI_MOVE(0x15, 21, 21, 0);
    FIGHTAI_MOVE(0x16, 22, 22, 0);
    FIGHTAI_MOVE(0x17, 23, 23, 0);
    FIGHTAI_MOVE(0x18, 24, 24, 0);
    FIGHTAI_MOVE(0x19, 25, 0, 0);   // original: m_2 of move record 0
    FIGHTAI_MOVE(0x1A, 26, 26, 0);
    FIGHTAI_MOVE(0x1B, 27, 27, 0);
    FIGHTAI_MOVE(0x1C, 28, 28, 0);
    FIGHTAI_MOVE(0x1D, 29, 29, 0);
    FIGHTAI_MOVE(0x1E, 30, 30, 4);
    FIGHTAI_MOVE(0x1F, 31, 31, 4);
    FIGHTAI_MOVE(0x20, 32, 32, 4);
    FIGHTAI_MOVE(0x21, 33, 33, 0);
    FIGHTAI_MOVE(0x22, 34, 34, 0);
    FIGHTAI_MOVE(0x23, 35, 35, 0);
    FIGHTAI_MOVE(0x24, 36, 36, 0);
    FIGHTAI_MOVE(0x25, 37, 37, 0);
    FIGHTAI_MOVE(0x26, 38, 38, 0);
    FIGHTAI_MOVE(0x27, 39, 39, 0);
    FIGHTAI_MOVE(0x28, 40, 40, 0);
    FIGHTAI_MOVE(0x29, 41, 41, 4);
    FIGHTAI_MOVE(0x2A, 42, 42, 4);
    FIGHTAI_MOVE(0x2B, 43, 43, 4);
    FIGHTAI_MOVE(0x2C, 44, 44, -1);
    FIGHTAI_MOVE(0x2D, 45, 45, -1);
    FIGHTAI_MOVE(0x2E, 46, 46, -1);
    FIGHTAI_MOVE(0x2F, 47, 47, -1);
    FIGHTAI_MOVE(0x30, 48, 48, 1);
    FIGHTAI_MOVE(0x31, 49, 49, 1);
    FIGHTAI_MOVE(0x32, 51, 0, 1);   // original: m_2 of move record 0
    FIGHTAI_MOVE(0x33, 52, 52, 1);
    FIGHTAI_MOVE(0x34, 53, 53, 5);
    FIGHTAI_MOVE(0x35, 54, 54, 5);
    FIGHTAI_MOVE(0x36, 55, 55, 2);
    FIGHTAI_MOVE(0x37, 56, 56, 2);
    FIGHTAI_MOVE(0x38, 57, 57, 2);
    FIGHTAI_MOVE(0x39, 58, 58, 6);
    FIGHTAI_MOVE(0x3A, 59, 59, 6);
    FIGHTAI_MOVE(0x3B, 60, 60, 6);
    FIGHTAI_MOVE(0x3C, 61, 61, 8);
    FIGHTAI_MOVE(0x3D, 62, 62, 8);
    FIGHTAI_MOVE(0x3E, 63, 63, 8);
    FIGHTAI_MOVE(0x3F, 64, 64, 9);
    FIGHTAI_MOVE(0x40, 65, 65, 9);
    FIGHTAI_MOVE(0x41, 66, 66, 9);
    FIGHTAI_MOVE(0x42, 67, 67, -1);
    FIGHTAI_MOVE(0x43, 50, 50, 1);
    default:
        goto scale;
    }
    *b2out = (f32)b2;
scale:
    if (!scaleByPlayer || category == 2 || category == 6)
        *value = (f32)m_mood.m_4A * *value * 0.01f;
    else
        *value = (f32)(PlayerMoveScale_000AFE45() * (x87)*value);
    return category;
}
#undef FIGHTAI_MOVE

// Picks the next move from move sequence `sequence` (-1: the mood's +0x6C;
// only the low byte counts): draws the attack delay (m_43C, m_494) first; the
// moves are tried in order with their mood chance, strikes and grapples only
// in range (m_3B4[0] / [1]) and on the same plane (height difference within
// m_3B4[11]..m_3B4[10]); off the plane only moves 4-6, or a forced jumpstrike
// (4) / aerial killing blow (6), else the actor goes to a free triangle slot.
// Against an opponent with a fight triangle and m_444 the mood's +0x7C chance
// gives move 0. Returns true when a move was chosen (m_438).
// PON_FIXTURE seqs: poke=0x002F3A20:0x46000000 poke=0x002F3A24:{0|1|2|2}
// PON_FIXTURE seqs: poke=0x46000000:{0|1|4|0xE} poke=0x46000004:{1|0|5|0xE|2} poke=0x46000008:{0|1|6|7}
// PON_FIXTURE seqs: poke=0x4600000C:{0|1|4|0xE} poke=0x46000010:{1|0|2|8} poke=0x46000014:{0|1|10|12}
// PON_FIXTURE seqs: poke=0x46000018:{0|1|4} poke=0x4600001C:{1|0|0xE} poke=0x46000020:{1|5}
// PON_FIXTURE seqs: poke=0x46000024:{0|1|4} poke=0x46000028:{1|0|0xE} poke=0x4600002C:{1|6}
// PON_TEST: conv=thiscall args={-1|-1|0|1|2|0x101|-2} ret=bool seeds=4096 use=owner,react
// PON_TEST: use=seqs stub=0x0005CB37:{1|1|1|0}
// PON_TEST: poke=0x4F0004B0:{0|0|0|1} poke=0x4F0004B1:{0|0|0x0100|0x0001} poke=0x4E00026C:{0|0x3F800000}
// PON_TEST: poke=0x4F000584:{0|0|0|1} poke=0x4B000084:{0|0|0x08000000|0x10000000} poke=0x4B00008C:{0|0|0x10000000}
// PON_TEST: poke=0x4F0005A4:{2|2|2|0} poke=0x4F00017C:{0|1|2|0xFF} poke=0x4F000544:{0|0|1}
// PON_TEST: poke=0x4D8000D0:{0|0x42C80000|0xC2C80000|0xC2C80000|0x43960000|0x42480000|0xC1F00000} poke=0x4D0000D0:0 poke=0x418002B4:{0|1}
// PON_TEST: poke=0x4F000198:{0x0A0A0A0A|0x64646464|0} poke=0x4F00019C:{0x0A0A0A0A|0x64646464|0}
// PON_TEST: poke=0x4F0001A0:{0x0A0A0A0A|0x64646464|0} poke=0x4F00018C:{0x0A0A0A0A|0x64646464|0}
// PON_TEST: poke=0x4F000190:{0x0A0A0A0A|0x64646464|0} poke=0x4F000194:{0x0A0A0A0A|0x64646464|0}
// PON_TEST: poke=0x4F0004DC:{0x42480000|0x42480000|0x7FC00000} poke=0x4F0004E0:{0xC1F00000|0xC1F00000|0x7FC00000}
// PON_TEST: poke=0x4F0004B4:{0x43990000|0x447A0000|0} poke=0x4F0004B8:{0x43660000|0x447A0000|0} stub=0x0005E5ED:{-1|1}
// PON_TEST: execute=0x0005CAC8,0x0005CB94
PON_FUNC(0x00060325) bool FightAI::DecideMove(s32 sequence) {
    m_438 = -1;
    x87 delay = RandomStatRange();
    m_43C = (f32)delay;
    m_494 = (f32)delay;
    m_4A0 = 0;
    m_owner->m_1F4 = 0;
    if (m_3B0 != 0)
        return false;
    if (m_3B1 != 0) {
        if (m_owner->m_26C == 0.0f)
            return true;
        m_3B1 = 0;
    }
    if (m_484 != 0)
        return false;
    m_4B1 = 0;
    bool canMove = true;
    if (g_debugSettings->m_314 != 4) {
        FightActorAI* ai = m_owner;
        if (ai != NULL && ai->actor != NULL && ai->actor->m_brain != NULL) {
            FightAgent* agent = ai->actor->m_brain->agent;
            if ((agent->m_08C | agent->m_084) & 0x08000000)
                return false;
        }
        FightAgent* agent = ai->actor->m_brain->agent;
        canMove = !((agent->m_08C | agent->m_084) & 0x10000000);
    }
    if (m_4A4 == 0 || !CheckOpponentMessage20())
        return false;
    s8 index = (s8)(sequence == -1 ? m_mood.m_6C : sequence);
    if (index < 0 || index >= g_moveSequenceCount)
        return false;
    FightMoveSequence* seq = &g_moveSequences[index];
    if (seq == NULL)
        return false;
    FightActor* opponent = m_39C->actor;
    FightActor* self = m_owner->actor;
    f32 dy = opponent->pos.y - self->pos.y;
    f32 dist = (f32)Vec3_Distance_00011030(&self->pos, &opponent->pos);
    bool opponentFlag800 = (m_39C->m_flags5D4 >> 11) & 1;
    bool offPlane = dy > m_3B4[10] || m_3B4[11] > dy;
    if (dist >= g_fightMaxMoveDistance_2CFA7C) {
        if (g_debugSettings->m_314 == 4)
            m_43C = 0.0f;
        return false;
    }
    if (canMove) {
        if (m_39C->actor->fightCom != NULL && m_444 != 0 && m_mood.m_82 == 0) {
            s32 r = rand() % 100;
            s8 chance = m_mood.m_7C;
            if (chance > 0 && chance >= r) {
                m_49C = 6;
                m_438 = 0;
                m_490 = 0.0f;
                return true;
            }
        } else {
            for (s32 i = 0; i < 6; i++) {
                s32 move = seq->moves[i];
                s32 chance = MoveMoodChance(move);
                if (chance == 0)
                    continue;
                if (offPlane && !opponentFlag800 && !IsMoveKind4To6(move))
                    continue;
                if (move == 1) {
                    if (dist >= m_3B4[1] || offPlane)
                        continue;
                } else if (move == 0) {
                    if (dist >= m_3B4[0] || offPlane)
                        continue;
                } else if (move == 0xE) {
                    if (g_debugSettings->m_314 == 4)
                        continue;
                    move = 10;
                }
                s32 r = rand() % 100;
                if (chance >= r) {
                    if (g_debugSettings->m_2B4 != 0)
                        RimTrace("Actor %d decided to do move %d\n", m_owner->actor->id, move);
                    m_49C = 5;
                    m_438 = move;
                    m_490 = 0.0f;
                    return true;
                }
            }
            if (offPlane && !opponentFlag800) {
                if (m_mood.m_8F > 0 && dy > 0.0f) {
                    if (g_debugSettings->m_2B4 != 0)
                        RimTrace("Actor %d forced to do a jumpstrike because enemy is not on same plane\n",
                                 m_owner->actor->id);
                    m_49C = 5;
                    m_438 = 4;
                    m_490 = 0.0f;
                    return true;
                }
                if (m_mood.m_92 > 0) {
                    if (g_debugSettings->m_2B4 != 0)
                        RimTrace("Actor %d forced to do an aerial killing blow because enemy is not on same plane\n",
                                 m_owner->actor->id);
                    m_49C = 5;
                    m_438 = 6;
                    m_490 = 0.0f;
                    return true;
                }
                GoToFreeSlot();
            }
        }
    }
    if (g_debugSettings->m_2B4 != 0)
        RimTrace("Actor %d couldn't pick a move\n", m_owner->actor->id);
    m_438 = -1;
    return false;
}

// Runs the picked strategy (m_3B0 set): each call raises the strategy's next
// actor event (m_4B1 counts the steps; -1 ends the strategy). The strategy is
// dropped when the opponent is gone, out of reach (600, or for strike / grapple
// events m_3B4[4] / m_3B4[1] + 65 and the same plane), its +0x264 timer is 0,
// the AI has flags 0x800400, or (while the actor's +0xB0 / +0xB4 are not
// positive) after g_strategyTimeout_2CFA28 frame time. Without m_3B0 only a
// pending grapple (m_3AC bit 2) is finished. ResetMove is executed: the
// original keeps a pointer in EDX across that call.
// PON_TEST: conv=thiscall ret=bool seeds=4096 use=owner,react execute=0x0005E234,0x0005E6AE,0x0005DF94
// PON_TEST: poke=0x4F0004B0:{0|1|1|1|1} poke=0x4F0005B1:{0|0|0|0|1|2|3|4|5|6|7|8|9|10} poke=0x4E80026C:{0|0x3F800000|0x3F800000}
// PON_TEST: poke=0x4F0004AC:{0|2|3|0x12|0x22|0x13} poke=0x4E0005D4:{0|0|0|0x400} poke=0x4E800264:{0x3F800000|0x3F800000|0}
// PON_TEST: poke=0x4F000108:{0x47000000|0x47000000|0x47000000|0} poke=0x47000014:{0x0B000000|0x12000000|0x24000000|0xFF000000}
// PON_TEST: poke=0x47000018:{0x2125FF0B|0x12210B24|0x0BFF2112} poke=0x4700001C:{0x12FF0B21|0xFF250B12}
// PON_TEST: poke=0x47000020:{0xFF|0x0B|0x12} poke=0x4D0000B0:{0|1|1|-1} poke=0x4D0000B4:{0|0|1}
// PON_TEST: poke=0x4F000534:{0|0x42700000|0x42C80000|0x7FC00000} poke=0x002EEC5C:0x41400000 poke=0x414002B0:{0x3F800000|0x42700000}
// PON_TEST: poke=0x4E000268:{0|0|0x3F800000} poke=0x4E000260:{0x3F800000|0} poke=0x4E000264:{0x3F800000|0}
// PON_TEST: poke=0x4E00026C:{0x3F800000|0} poke=0x4E000270:{0x3F800000|0}
// PON_TEST: poke=0x4D8000D0:{0|0x42C80000|0xC2C80000} poke=0x4D0000D0:0 poke=0x4F0004DC:0x42480000 poke=0x4F0004E0:0xC1F00000
// PON_TEST: poke=0x4F0004B8:{0x43660000|0|0x447A0000} poke=0x4F0004C4:{0x43A00000|0|0x447A0000}
PON_FUNC(0x00060A3C) bool FightAI::RunStrategy() {
    u32 aiFlags = m_owner->m_flags5D4;
    if (m_3B0 == 0) {
        if (g_debugSettings->m_314 == 4)
            return false;
        FightActorAI* ai = m_owner;
        if (!(ai->actor->m_0B0[0] > 0) && !(ai->actor->m_0B0[1] > 0))
            return false;
        if (!(m_3AC & 2) || ai->m_268 != 0.0f)
            return false;
        m_3AC &= ~2u;
        f32 dist = (f32)Vec3_Distance_00011030(&ai->actor->pos, &m_39C->actor->pos);
        FightActor* self = m_owner->actor;
        f32 dy = m_39C->actor->pos.y - self->pos.y;
        bool offPlane = dy > m_3B4[10] || m_3B4[11] > dy;
        if (dist >= m_3B4[1] + g_strategyGrappleReach_2CFA4C || offPlane) {
            self->m_0B0[0] = 0;
            m_owner->actor->m_0B0[1] = 0;
            m_owner->actor->m_0B0[2] = 0;
            m_owner->actor->m_0B0[3] = 0;
            ResetMove();
            m_strategy = NULL;
            return false;
        }
        if (m_3AC & 0x10) {
            Actor_Event_00086C6A(self, 0x24, 0);
            m_3AC &= ~0x10u;
        } else if (m_3AC & 0x20) {
            Actor_Event_00086C6A(self, 0x25, 0);
            m_3AC &= ~0x20u;
        } else {
            Actor_Event_00086C6A(self, 0x12, 0);
        }
        return true;
    }
    m_438 = -1;
    if (g_debugSettings->m_314 != 4 && IsIdle26C(m_39C)) {
        s8 saved = m_481;
        ResetMove();
        m_3AC &= ~1u;
        m_481 = saved;
        m_strategy = NULL;
        m_owner->actor->m_0B0[0] = 0;
        m_owner->actor->m_0B0[1] = 0;
        m_owner->actor->m_0B0[2] = 0;
        m_owner->actor->m_0B0[3] = 0;
    }
    f32 dist = (f32)Vec3_Distance_00011030(&m_owner->actor->pos, &m_39C->actor->pos);
    FightActorAI* opponent = m_39C;
    FightActorAI* ai = m_owner;
    FightActor* self = ai->actor;
    f32 dy = opponent->actor->pos.y - self->pos.y;
    if (opponent == NULL || (aiFlags & 0x800400) || m_strategy == NULL || dist >= g_fightMaxMoveDistance_2CFA7C ||
        opponent->m_264 == 0.0f) {
        ResetMove();
        m_3AC &= ~1u;
        m_strategy = NULL;
        return false;
    }
    if (!(self->m_0B0[0] > 0) && !(self->m_0B0[1] > 0)) {
        if (!IsBusy(1))
            m_434 = g_fightViewport_002EEC5C->m_2B0 + m_434;
        if (m_434 >= (f32)g_strategyTimeout_2CFA28) {
            m_434 = 0.0f;
            ResetMove();
            m_strategy = NULL;
        }
        return true;
    }
    u8 step = m_4B1;
    s32 event = 0;
    m_434 = 0.0f;
    if (step < 10)
        event = m_strategy->events[step];
    if (g_debugSettings->m_314 != 4 && (m_3AC & 2) && ai->m_268 == 0.0f) {
        u32 flags = m_3AC & ~2u;
        m_3AC = flags;
        if (step == 0) {
            if (flags & 1) {
                Actor_Event_00086C6A(ai->actor, event, 0);
                m_4B1++;
                return true;
            }
            if (dist >= m_3B4[1] + g_strategyGrappleReach_2CFA4C) {
                ResetMove();
                m_strategy = NULL;
                return false;
            }
            if (flags & 0x10) {
                Actor_Event_00086C6A(ai->actor, 0x24, 0);
                m_3AC &= ~0x10u;
            } else if (flags & 0x20) {
                Actor_Event_00086C6A(ai->actor, 0x25, 0);
                m_3AC &= ~0x20u;
            } else {
                Actor_Event_00086C6A(ai->actor, 0x12, 0);
            }
            return true;
        }
    }
    bool offPlane = dy > m_3B4[10] || m_3B4[11] > dy;
    if (event == 0xB || event == 0x21) {
        if (dist >= m_3B4[4] || offPlane) {
            ResetMove();
            m_strategy = NULL;
            return true;
        }
    } else if (event == 0x12 || event == 0x24 || event == 0x25) {
        if (dist >= m_3B4[1] + g_strategyGrappleReach_2CFA4C || offPlane) {
            ResetMove();
            m_strategy = NULL;
            return true;
        }
    }
    if (event != -1) {
        Actor_Event_00086C6A(ai->actor, event, 0);
    } else {
        ai->actor->m_0B0[0] = 0;
        m_owner->actor->m_0B0[1] = 0;
        m_strategy = NULL;
    }
    m_4B1++;
    return true;
}

// Whether the AI may start an attack now: every fighter on the opponent's
// fight triangle can act, the AI has no flags 0x4800 (outside level type 4),
// the opponent is not busy (Fn_0005E6D0 / Fn_0005E740 / +0x26C timer / flag
// 0x4000 / flag 0x400 unstunned) and the path to it is clear (nav test, else
// 0x00083602) and not blocked (0x0006D63C). Otherwise the attack delay m_43C
// is raised to at least 800, or with the opponent's triangle (and no m_444)
// every second failure sends the AI to a free slot. IsIdle26C is executed:
// the original keeps m_39C in EDX across that call.
// PON_FIXTURE others: poke=0x4D8004A8:{0x4C400000|0x4C400000|0} poke=0x4C40001C:{0|0x4C600000}
// PON_FIXTURE others: poke=0x4C400060:{0|0x4C600000} poke=0x4C4000A4:0 poke=0x4C4000E8:0 poke=0x4C40012C:0
// PON_FIXTURE others: poke=0x4C400170:0 poke=0x4C4001B4:0 poke=0x4C600178:0x4C700000 poke=0x4C700864:0x4C800100
// PON_FIXTURE others: poke=0x4C800100:0x4C700000 poke=0x4C700260:{0x3F800000|0x3F800000|0} poke=0x4C700264:0x3F800000
// PON_FIXTURE others: poke=0x4C700268:0x3F800000 poke=0x4C70026C:0x3F800000 poke=0x4C700270:{0x3F800000|0}
// PON_FIXTURE others: poke=0x4C7006D4:0 poke=0x4C70041C:0x4C600000 poke=0x4C800590:{0x41000000|0} poke=0x4C8004B0:{0|1}
// PON_TEST: conv=thiscall ret=bool seeds=2048 use=owner,react,others execute=0x0005E6AE
// PON_TEST: stub=0x0005E6D0:{0|0|0|1} stub=0x0005E740:{0|0|0|1} poke=0x4E0005D4:{0|0|0|0x800}
// PON_TEST: poke=0x4E80026C:{0x3F800000|0x3F800000|0x3F800000|0} poke=0x4E8005D4:{0|0|0x4000|0x400|0x800}
// PON_TEST: poke=0x4E8002B8:{0|0x3F800000} poke=0x4E80041C:{0x4D800000|0x4D800000|0x4D800000|0}
// PON_TEST: poke=0x4B000244:{0|0x4BC00000} stub=0x000A1DDB:{0|1} stub=0x00083602:{0|1} stub=0x0006D63C:{0|0|1}
// PON_TEST: poke=0x4F000544:{0|0|1} poke=0x4F0005A0:{0|1|5} poke=0x4F00053C:{0|0x44480000|0x447A0000|0x7FC00000}
PON_FUNC(0x000610A6) bool FightAI::MayAttack() {
    if (m_39C->actor->fightCom != NULL) {
        for (s32 i = 0; i < 6; i++) {
            FightActor* occupant = m_39C->actor->fightCom->slots[i].occupant;
            if (occupant == NULL)
                continue;
            FightAI* other = occupant->ai->fightAI;
            FightActorAI* ai = other->m_owner;
            if (ai->m_260 == 0.0f || ai->m_264 == 0.0f || ai->m_268 == 0.0f || ai->m_26C == 0.0f)
                return false;
            if (g_debugSettings->m_314 != 4 && ai->m_270 == 0.0f)
                return false;
            if (ai->animState != NULL && ai->animState->m_60 != 0)
                return false;
            if (!ai->actor->IsPlayer_000AF083() && g_fightAI_2CFA54 >= other->m_490)
                return false;
            if (!other->m_owner->actor->IsPlayer_000AF083() && other->m_3B0 == 1)
                return false;
        }
    }
    if (g_debugSettings->m_314 != 4 && (m_owner->m_flags5D4 & 0x4800))
        return false;
    FightActorAI* opponent = m_39C;
    if (!Fn_0005E6D0(opponent) && !Fn_0005E740(opponent)) {
        FightActorAI* o = m_39C;
        if (!IsIdle26C(o) && !(o->m_flags5D4 & 0x4000) && !((o->m_flags5D4 & 0x400) && o->stun == 0.0f)) {
            FightActor* target = o->actor;
            if (target == NULL)
                return false;
            FightActor* self = m_owner->actor;
            if (self == NULL || self->m_brain == NULL)
                return false;
            FightAgent* agent = self->m_brain->agent;
            bool clear;
            if (agent->m_244 != NULL &&
                agent->m_244->TestPath_000A1DDB(&self->pos, &target->pos, agent->m_25C, -1) == 0) {
                clear = true;
            } else {
                clear = Actor_CanReach_00083602(m_owner->actor, m_39C->actor, 5, 0);
                if (!clear)
                    goto noPath;
            }
            if (m_owner->Fn_0006D63C(m_39C, 0))
                clear = false;
            if (clear)
                return true;
        noPath:
            if (m_39C->actor->fightCom != NULL && m_444 == 0) {
                m_4A0++;
                if ((f32)m_4A0 >= g_slotRetries_2CFA48) {
                    GoToFreeSlot();
                    m_4A0 = 0;
                }
                return false;
            }
            goto delay;
        }
    }
    if (m_39C->actor->fightCom != NULL && m_444 == 0)
        return false;
delay:
    if (g_minAttackDelay_2CFA5C >= m_43C)
        m_43C = g_minAttackDelay_2CFA5C;
    return false;
}

// Performs move `move` (0 strike, 1 grapple, 2 killing blow, 4 jumpstrike,
// 5 aerial grapple, 6 aerial killing blow, 10-14 evade) by setting the actor
// (+0xA0) and AI (+0x5E0) move flags; strikes and grapples need range
// (m_3B4[0] / [1]) unless m_3B2, the jumpstrike m_3B4[4]. Without a target
// (AI +0x660, or brain +0x1B4 for non-players) fight message 1 ends the fight.
// A pick of strategy `move` happens first when none runs. The second argument
// is not used. The harness counts three argument words for the evade message
// (its push analysis is misled by the `push 4; pop edi` before the shared
// tail); RimTrace reads only the id, so the third word is masked.
// PON_TEST: conv=thiscall args={-1|0|1|2|3|4|5|6|10|11|12|13|14|15},int ret=void seeds=4096 use=owner,react
// PON_TEST: poke=0x4E000660:{0|0x4E800000|0x4E800000} stub=0x000AF083:{0|1} poke=0x4C0001B4:{0|0x4D800000}
// PON_TEST: poke=0x4B000084:{0|0|0x08000000} poke=0x4B00008C:{0|0x08000000|0} poke=0x4F0004B0:{0|0|1}
// PON_TEST: poke=0x4F0004B2:{0|0|1} poke=0x4F0005B0:{0|0|1} stub=0x0005FEEE:{0|1} poke=0x418002B4:{0|1}
// PON_TEST: poke=0x4F0004B4:{0x43990000|0|0x7FC00000} poke=0x4F0004B8:{0x43660000|0} poke=0x4F0004C4:{0x43A00000|0}
// PON_TEST: poke=0x4F000544:{0|1|2|3} poke=0x4E0005E8:{0|0|0x2A} poke=0x4D900044:{0x13|0x300005|0x1F|0x10|0x18}
// PON_TEST: poke=0x4D000060:{0x3F800000|0|0x80000000} poke=0x4D000068:{0|0x3F800000|0xBF800000}
// PON_TEST: poke=0x4B000244:0x4BC00000 stub=0x000A1DDB:{0|1} execute=0x00023E46,0x00019E36,0x001F91A8
// PON_TEST: argmask=0x00117227:2:0 deref=0x000A1DDB:1:12 poke=0x4D8004A8:{0x4C400000|0x4C400000|0}
// PON_TEST: poke=0x4F00053C:{0x3DCCCCCD|0x4B800001|0x44480000|0x7FC00000} poke=0x4D0000CC:{0x3DCCCCCD|0x447A0000}
// PON_TEST: poke=0x4D0000D4:{0x3F800000|0xC47A0000} poke=0x4D0000D0:{0|0x41200000}
PON_FUNC(0x00061725) void FightAI::PerformMove(s32 move, s32 unused) {
    m_owner->actor->m_flagsA0 &= 0xFFF8B7FF;
    m_owner->m_flags5E0 &= 0xFFF8B7FF;
    m_3AC &= ~2u;
    FightActorAI* ai = m_owner;
    FightActor* target = ai->m_660 != NULL ? ai->m_660->actor : NULL;
    if (target == NULL) {
        if (ai->actor->IsPlayer_000AF083() || (target = m_owner->actor->m_brain->m_1B4) == NULL) {
            m_fightMessages |= 1;
            return;
        }
    }
    f32 dist = (f32)Vec3_Distance_00011030(&m_owner->actor->pos, &target->pos);
    if (g_debugSettings->m_314 != 4) {
        FightActorAI* a = m_owner;
        if (a != NULL && a->actor != NULL && a->actor->m_brain != NULL &&
            ((a->actor->m_brain->agent->m_08C | a->actor->m_brain->agent->m_084) & 0x08000000))
            return;
    }
    if (m_3B0 == 0) {
        if (move == -1)
            return;
        if (m_3B2 == 0 && m_4B0 == 0 && PickStrategy(move)) {
            m_434 = 0.0f;
            m_3B0 = 1;
        }
    }
    if (move == -1)
        return;
    switch (move) {
    case 2:
        if (g_debugSettings->m_2B4 != 0)
            RimTrace("Actor %d successfully performs killing blow\n", m_owner->actor->id);
        m_owner->actor->m_flagsA0 |= 0x20000;
        m_owner->m_flags5E0 |= 0x20000;
        m_owner->actor->m_flagsA0 &= ~0x400u;
        m_owner->m_flags5E0 &= ~0x400u;
        m_3B1 = 1;
        break;
    case 1:
        if (dist > m_3B4[1] && m_3B2 == 0)
            break;
        if (g_debugSettings->m_2B4 != 0)
            RimTrace("Actor %d successfully performs grapple\n", m_owner->actor->id);
        m_owner->actor->m_flagsA0 |= 0x800;
        m_owner->m_flags5E0 |= 0x800;
        m_owner->actor->m_flagsA0 &= ~0x400u;
        m_owner->m_flags5E0 &= ~0x400u;
        m_3AC |= 2;
        if (m_3B2 != 0)
            Actor_Event_00086C6A(m_owner->actor, 0x12, 1);
        break;
    case 0:
        if (dist > m_3B4[0] && m_3B2 == 0)
            break;
        if (g_debugSettings->m_2B4 != 0)
            RimTrace("Actor %d successfully performs strike\n", m_owner->actor->id);
        m_owner->actor->m_flagsA0 |= 0x10000;
        Actor_Event_00086C6A(m_owner->actor, 0x29, 1);
        m_owner->m_flags5E0 |= 0x10000;
        m_owner->actor->m_flagsA0 &= ~0x400u;
        m_owner->m_flags5E0 &= ~0x400u;
        if (m_39C->actor->fightCom != NULL && (m_444 == 1 || m_444 == 2))
            m_43C = (f32)(rand() % 2000) + m_43C + 1000.0f;
        break;
    case 4:
        if (dist > m_3B4[4])
            break;
        if (g_debugSettings->m_2B4 != 0)
            RimTrace("Actor %d successfully performs jumpstrike\n", m_owner->actor->id);
        m_owner->actor->m_flagsA0 |= 0x10400;
        m_owner->m_flags5E0 |= 0x10400;
        break;
    case 5:
        if (g_debugSettings->m_2B4 != 0)
            RimTrace("Actor %d successfully performs aerial grapple\n", m_owner->actor->id);
        m_owner->actor->m_flagsA0 |= 0xC00;
        m_owner->m_flags5E0 |= 0xC00;
        break;
    case 6:
        if (g_debugSettings->m_2B4 != 0)
            RimTrace("Actor %d successfully performs aerial killing blow\n", m_owner->actor->id);
        m_owner->actor->m_flagsA0 |= 0x20400;
        m_owner->m_flags5E0 |= 0x20400;
        m_3B1 = 1;
        break;
    case 10:
    case 11:
    case 12:
    case 13:
    case 14: {
        FightActor* self = m_owner->actor;
        u32 cls = self->m_class->charType;
        if (cls == 0x300005) {
            Actor_Fn_00086CE0(self);
            break;
        }
        u32 dir = 0;
        if (m_owner->m_5E8 == 0x2A) {
            dir = 1;
        } else if (move == 10) {
            dir = (cls & 0xF) != 0 ? 4 : 1;
        } else if (move == 11) {
            dir = 4;
            if (g_debugSettings->m_314 != 4) {
                FightActor* a = m_owner->actor;
                Vec3 back;
                back.x = 0.0f - a->dir.x;
                back.y = 0.0f;
                back.z = 0.0f - a->dir.z;
                back.Normalize_00023E46();
                a = m_owner->actor;
                Vec3 to;
                to.x = back.x * 250.0f + a->pos.x;
                to.z = a->pos.z + back.z * 250.0f;
                to.y = a->pos.y + back.y * 250.0f;
                FightAgent* agent = a->m_brain->agent;
                s32 blocked = agent->m_244->TestPath_000A1DDB(&a->pos, &to, agent->m_25C, -1);
                dir = blocked != 0 ? 4 : 2;
            }
        } else if (move == 12) {
            dir = 4;
        } else if (move == 13) {
            dir = 8;
        }
        if (g_debugSettings->m_2B4 != 0)
            RimTrace("Actor %d successfully performs evade\n", m_owner->actor->id);
        if (m_3B2 != 0 && g_debugSettings->m_314 == 4)
            dir = 0;
        m_owner->actor->m_flagsA0 |= dir | 0x4000;
        m_owner->m_flags5E0 |= dir | 0x4000;
        m_fightMessages |= 0x10;
        break;
    }
    }
    g_fightAI_2F3AB8 = 0;
}

// Block combos (m_488 counts the chain): a hit while the actor's +0xB4 flag
// 0x100 is set may end the chain (mood +0x84 plus damage adaptation, against
// the player with AI flag 0x100 scaled by mood +0x6E / 100: actor event 0x28);
// the chain is reset while the opponent's FightAI can act or its +0x260 timer
// reached 85. While it runs (and the opponent's action changed) it is
// continued with a counter strike (event 0x29, "block combo chain %d executed")
// or broken off by an evade (mood +0x8A: events 0xC / 0xD); at the mood's
// length +0x71 the AI decides a move of sequence 2. Otherwise one of the
// reactions (ReactToStrike when this AI is the opponent's partner,
// TryDodge_0005CBBF, ReactToGrapple_0005CD29) is performed at once. The
// opponent's action is read before its pointers are tested for NULL (the
// first page faults on the Xbox), so the fallback id 1 cannot be reached:
// dead=0x61F99-0x61F9B.
// PON_TEST: conv=thiscall ret=bool seeds=4096 use=owner,react,others dead=0x61F99-0x61F9B
// PON_TEST: poke=0x4D0000B4:{0|0|0x100|0x101} poke=0x4D0000B0:{0|0|1} poke=0x4D0000BC:{0|0|0x200}
// PON_TEST: poke=0x4F000588:{0|0|1|2|5|6|7|-1|-1} poke=0x4F000180:{0x00000000|0x00000300|0x00000600|0x00000100}
// PON_TEST: poke=0x4F000194:{0|0x0A|0x64} poke=0x4F000198:{0|0x000A0000|0x00640000} poke=0x4F00057C:{0|0x41200000}
// PON_TEST: poke=0x4E800864:{0x4C800100|0x4C800100|0x4F000100} poke=0x4E800260:{0|0x3F800000|0x42AA0000|0x42C80000}
// PON_TEST: poke=0x4E8001F4:{0|1} poke=0x4E8006D4:0x4C900000 poke=0x4C900034:0x4CA00000 poke=0x4CA00000:{0x00070000|0x00010000}
// PON_TEST: poke=0x4E0001C8:{0|7} poke=0x4F0004A0:{0x4D000000|0x4D000000|0} poke=0x4E0005D4:{0|0|0x800000|0x400|0x800|0x4000}
// PON_TEST: poke=0x4E8005D4:{0|0|0x800000|0x100} poke=0x4F0004AC:{0|0|4} poke=0x4E000270:{0|0x3F800000}
// PON_TEST: poke=0x4E800668:{0|0x4E000000} poke=0x4E000684:{0|0x4E800000} stub=0x0005D00E:{0|1} stub=0x0005CBBF:{0|1}
// PON_TEST: stub=0x0005CD29:{0|0|1} stub=0x00060325:{0|1}
PON_FUNC(0x00061D03) bool FightAI::BlockCombo() {
    u32 aiFlags = m_owner->m_flags5D4;
    if (m_owner->actor->m_0B0[1] & 0x100) {
        f32 scale = 1.0f;
        if (m_39C->actor->IsPlayer_000AF083() && (m_39C->m_flags5D4 & 0x100))
            scale = (f32)m_mood.m_6E * 0.01f;
        f32 chance = ((f32)m_mood.m_84 + m_damageAdapt[8]) * scale;
        s32 r = rand() % 100;
        if (chance >= (f32)r) {
            m_488 = 0;
            m_438 = -1;
            m_3B0 = 0;
            m_3B2 = 0;
            m_4B1 = 0;
            Actor_Event_00086C6A(m_owner->actor, 0x28, 0);
            return true;
        }
        m_owner->actor->m_0B0[1] &= ~0x100;
    }
    if (m_488 != 0) {
        FightAI* other = m_39C->fightAI;
        FightActorAI* oai = other->m_owner;
        bool reset;
        if (oai->m_260 == 0.0f || oai->m_264 == 0.0f || oai->m_268 == 0.0f || oai->m_26C == 0.0f ||
            (g_debugSettings->m_314 != 4 && oai->m_270 == 0.0f) ||
            (oai->animState != NULL && oai->animState->m_60 != 0) ||
            (!oai->actor->IsPlayer_000AF083() && g_fightAI_2CFA54 >= other->m_490) ||
            (!other->m_owner->actor->IsPlayer_000AF083() && other->m_3B0 == 1))
            reset = m_39C->m_260 >= 85.0f;
        else
            reset = true;
        if (reset) {
            m_488 = 0;
            m_484 = 0;
        }
        if (m_39C->m_1F4 == 0)
            m_484 = 0;
    }
    s32 chain = m_488;
    if (chain > 0) {
        FightActorAI* ai = m_owner;
        bool evading = (ai->actor->m_0B0[3] & 0x200) != 0;
        if (!(aiFlags & 0x400) && (g_debugSettings->m_314 == 4 || !(aiFlags & 0x4800)) && chain < m_mood.m_71 &&
            m_3A0 != NULL && m_3A0->ai == ai) {
            FightActorAI* opponent = m_39C;
            if (ai->m_1C8 == opponent->animState->action->id)
                return true;
            m_484 = (opponent->animState != NULL && opponent->animState->action != NULL)
                        ? opponent->animState->action->id
                        : 1;
            FightActor* a = ai->actor;
            if (!(a->m_0B0[0] > 0) && !(a->m_0B0[1] > 0)) {
                if (opponent->m_260 != 0.0f || (opponent->m_flags5D4 & 0x800000) || !(ai->m_flags5D4 & 0x800000))
                    return true;
                ai->m_flags5E0 |= 0x10000;
                m_owner->actor->m_flagsA0 |= 0x10000;
            } else if (m_488 > 1 && g_debugSettings->m_314 != 4 && !(ai->m_flags5D4 & 0x800) && m_mood.m_8A > 0) {
                s32 r = rand() % 100;
                if (r <= m_mood.m_8A) {
                    m_438 = -1;
                    m_3B0 = 0;
                    m_3B2 = 0;
                    m_488 = 0;
                    m_4B1 = 0;
                    m_owner->actor->m_0B0[2] = 0;
                    m_owner->actor->m_0B0[3] = 0;
                    Actor_Event_00086C6A(m_owner->actor, r % 2 == 0 ? 0xC : 0xD, 0);
                    m_fightMessages |= 0x10;
                    return true;
                }
            }
            Actor_Event_00086C6A(m_owner->actor, 0x29, 0);
            m_488++;
            RimTrace("block combo chain %d executed by EntityID %d (last %d) g:%d\n", m_488, m_owner->actor->id, m_454,
                     g_gamePointers->m_004);
            m_454 = m_488;
            return true;
        }
        if (evading)
            return true;
        if (chain >= m_mood.m_71) {
            m_488 = -1;
            DecideMove(2);
            m_438 = -1;
            if (m_mood.m_71 == 6)
                m_488 = 0;
        } else {
            m_488 = 0;
        }
        ClearPending(false);
        return true;
    }
    if (chain == -1) {
        FightAI* other = m_39C->fightAI;
        FightActorAI* oai = other->m_owner;
        if (oai->m_260 != 0.0f && oai->m_264 != 0.0f && oai->m_268 != 0.0f && oai->m_26C != 0.0f &&
            (g_debugSettings->m_314 == 4 || oai->m_270 != 0.0f) &&
            (oai->animState == NULL || oai->animState->m_60 == 0) &&
            (oai->actor->IsPlayer_000AF083() || !(g_fightAI_2CFA54 >= other->m_490)) &&
            (other->m_owner->actor->IsPlayer_000AF083() || other->m_3B0 != 1))
            m_488 = 0;
    }
    if (!(m_3AC & 4) && m_owner->m_270 == 0.0f)
        m_3AC |= 4;
    bool ok = !(g_debugSettings->m_314 != 4 && (aiFlags & 0x4800));
    if ((aiFlags & 0x400) || !ok || (m_3AC & 4))
        return false;
    FightActorAI* opponent = m_39C;
    FightActorAI* ai = m_owner;
    if (!((opponent->m_668 == ai || (ai->slave != NULL && ai->slave == opponent)) && m_488 == 0 &&
          ReactToStrike_0005D00E()) &&
        !TryDodge_0005CBBF() && !ReactToGrapple_0005CD29())
        return false;
    m_3B2 = 1;
    m_3B0 = 0;
    m_48C = 0.0f;
    PerformMove(m_438, 0);
    m_3B2 = 0;
    return true;
}
