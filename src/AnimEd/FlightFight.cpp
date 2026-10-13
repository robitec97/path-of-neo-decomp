// FlightFight.cpp - the flying fight against Mega Smith (0x000629AD-0x00066A8A,
// between AnimEd\FightAI.cpp and AnimEd\LTFFile.cpp). See FlightFight.h and
// docs/findings/FlightFight.md.
//
// Float code: scalar SSE, except values returned in ST0 (vector length and
// distance, the signed angle, pad axes, the stat table lookup) which MSVC
// keeps on the x87 stack unrounded; those expressions are written with the
// x87 type. Operand order of the SSE operations follows the original.
#include "FlightFight.h"

#include <pon/crt.h>

#include "unknown/RimTrace.h"

extern "C" int rand();

// ---- externals -------------------------------------------------------------------------

// Pad 0 (0x00310188): whether a button is pressed.
struct FlyPad {
    bool IsPressed_0003A84C(s32 button);
    // An axis from two button ids (ret 8); the x87 value in ST0.
    x87 Axis_0003AF61(s32 a, s32 b);
};
PON_REF(0x0003AF61, &FlyPad::Axis_0003AF61);
PON_REF(0x0003A84C, &FlyPad::IsPressed_0003A84C);
extern FlyPad* g_flyPad_00310188;
PON_REF(0x00310188, &g_flyPad_00310188);

// The difficulty (0x002EF598, hypothesis: 0 easy, 1 normal, 2 hard).
extern s32 g_flyDifficulty_002EF598;
PON_REF(0x002EF598, &g_flyDifficulty_002EF598);

// The NP3 sound engine (0x002EA6D8, created by 0x00022E10).
struct FlySoundEngine {
    s32 Play_000CB7B3(s32 id, s32 a2, void (*callback)(s32), void* user, s32 a5, s32* handle);
    s32 Fn_000CB2B9(s32 handle, s32 a2, s32 a3, s32 a4, s32 a5);
    s32 Fn_000CABF9(s32 handle, s32 a2);
    void SetPosition_000CAF7C(s32 handle, s32 a2, f32 x, f32 y, f32 z);
};
PON_REF(0x000CB7B3, &FlySoundEngine::Play_000CB7B3);
PON_REF(0x000CB2B9, &FlySoundEngine::Fn_000CB2B9);
PON_REF(0x000CABF9, &FlySoundEngine::Fn_000CABF9);
PON_REF(0x000CAF7C, &FlySoundEngine::SetPosition_000CAF7C);
extern FlySoundEngine* g_flySound_002EA6D8;
PON_REF(0x002EA6D8, &g_flySound_002EA6D8);
bool FlySound_Ensure_00022E10();
PON_REF(0x00022E10, &FlySound_Ensure_00022E10);

// Vector length / distance (thiscall, other files), returned in ST0.
x87 __thiscall FlyVec3_Length_00019E36(const Vec3* v);
PON_REF(0x00019E36, &FlyVec3_Length_00019E36);
x87 __thiscall FlyVec3_Distance_00011030(const Vec3* a, const Vec3* b);
PON_REF(0x00011030, &FlyVec3_Distance_00011030);

// The current viewport and the platform's frame time (0x002EECA4).
extern SXViewport* g_flyViewport_002EEC5C;
PON_REF(0x002EEC5C, &g_flyViewport_002EEC5C);
extern f32 g_flyFrameTime_002EECA4;
PON_REF(0x002EECA4, &g_flyFrameTime_002EECA4);

// This frame's time in units of the nominal frame (viewport+0x2B0 / frame
// time), clamped to 0.5..2 (the same inline code in every update here).
static inline f32 FlightFrameScale() {
    f32 t = *(f32*)((u8*)g_flyViewport_002EEC5C + 0x2B0) / g_flyFrameTime_002EECA4;
    if (t < 0.5f)
        t = 0.5f;
    else if (t > 2.0f)
        t = 2.0f;
    return t;
}

// ---- data -------------------------------------------------------------------------------
// .data 0x002CFA9C-0x002CFB40, in address order. Tunables of the movement;
// FlightFight_UpdatePlayer sets most of them again on its first update (other
// values for the second part of the fight, flag 1 of byte gamepointers+0x44E).
// Words nothing reads in this build: 0x002CFAD4 (0.5), 0x002CFAF8 (65),
// 0x002CFB04 (1500), 0x002CFB08 (60), 0x002CFB0C (15), 0x002CFB10 (20),
// 0x002CFB34 (500); 0x002CFAB8/BC and 0x002CFAD8 are only written.
PON_DATA(0x002CFA9C) f32 g_flyForwardAccel = 0.3f;
PON_DATA(0x002CFAA0) f32 g_flyForwardDecel = 0.15f;
PON_DATA(0x002CFAA4) f32 g_flySideAccel = 0.3f;
PON_DATA(0x002CFAA8) f32 g_flySideDecel = 0.1f;
PON_DATA(0x002CFAAC) f32 g_flyForwardMax = 20.0f;
PON_DATA(0x002CFAB0) f32 g_flyBoostScale = 4.0f;
PON_DATA(0x002CFAB4) f32 g_flyBrakeScale = 1.5f;
PON_DATA(0x002CFAB8) f32 g_flyUnusedAB8 = 18.0f;
PON_DATA(0x002CFABC) f32 g_flyUnusedABC = 5.0f;
PON_DATA(0x002CFAC0) s32 g_flyOrbitFrames = 150;      // updates for a full circle around the other
PON_DATA(0x002CFAC4) f32 g_flySideMaxNear = 20.0f;
PON_DATA(0x002CFAC8) f32 g_flyMaxRadius = 1900.0f;    // distance from the flight origin
PON_DATA(0x002CFACC) f32 g_flyMinDistance = 160.0f;   // between the player and Smith
PON_DATA(0x002CFAD0) f32 g_flyStunSpeed = 45.0f;
PON_DATA(0x002CFAD4) f32 g_flyUnusedAD4 = 0.5f;
PON_DATA(0x002CFAD8) s32 g_flyUnusedAD8 = 60;
PON_DATA(0x002CFADC) f32 g_flyTieUpLengthScale = 120.0f;
PON_DATA(0x002CFAE0) f32 g_flyTieUpPressScale = 20.0f;   // presses needed per unit of stat 0x11
PON_DATA(0x002CFAE4) s32 g_flyTieUpInterval = 900;   // updates between tie-ups
PON_DATA(0x002CFAE8) f32 g_flyAttackPauseScale = 90.0f;
PON_DATA(0x002CFAEC) f32 g_flyAttackDelayScale = 90.0f;
PON_DATA(0x002CFAF0) f32 g_flyStunDelayScale = 30.0f;
PON_DATA(0x002CFAF4) f32 g_flyLilSmithDelay = 110.0f;
PON_DATA(0x002CFAF8) f32 g_flyUnusedAF8 = 65.0f;
PON_DATA(0x002CFAFC) f32 g_flyLilSmithLeash = 700.0f;
PON_DATA(0x002CFB00) f32 g_flyFacingAngle = 15.0f;
PON_DATA(0x002CFB04) s32 g_flyUnusedB04 = 1500;
PON_DATA(0x002CFB08) s32 g_flyUnusedB08 = 60;
PON_DATA(0x002CFB0C) s32 g_flyUnusedB0C = 15;
PON_DATA(0x002CFB10) f32 g_flyUnusedB10 = 20.0f;
PON_DATA(0x002CFB14) f32 g_flyB14 = 11.0f;
PON_DATA(0x002CFB18) f32 g_flyB18 = 25.0f;
PON_DATA(0x002CFB1C) f32 g_flyStartDelayInit = 30.0f;
// The looping sound near a lil' smith (handle) and the smith it follows.
PON_DATA(0x002CFB20) s32 g_flySmithSound = -1;
PON_DATA(0x002CFB24) s32 g_flySmithSoundOwner = -1;
PON_DATA(0x002CFB28) f32 g_flyRadiusMargin = 200.0f;
PON_DATA(0x002CFB2C) s32 g_flyTieUpCounter = 900;
PON_DATA(0x002CFB30) s32 g_flyNextSmithId = 100;     // ids 100-199 for the lil' smiths
PON_DATA(0x002CFB34) f32 g_flyUnusedB34 = 500.0f;
PON_DATA(0x002CFB38) s32 g_flyForcedState = -1;      // when set, Smith's next state (never written here)
PON_DATA(0x002CFB3C) f32 g_flyFarDistance = 1060.0f;
PON_DATA(0x002CFB40) f32 g_flyNearDistance = 460.0f;

// .bss 0x002F3A58-0x002F3ACB.
// The repel triggers of the level (records of 0x88 bytes with type 0xF).
PON_DATA(0x002F3A58) s32 g_flyRepelCount;
PON_DATA(0x002F3A5C) u8* g_flyRepelTriggers[20];
PON_DATA(0x002F3AAC) f32 g_flyIntroTime;     // the camera's intro (tunable 1 decreases with it)
PON_DATA(0x002F3AB0) f32 g_flyB0;
PON_DATA(0x002F3AB4) f32 g_flyStartDelay;
// Smith's updates in state 2/5 in a row (FightAI.cpp's 0x00061725 reads it too).
PON_DATA(0x002F3AB8) s32 g_flySmithChase;
PON_DATA(0x002F3ABC) f32 g_flyAttackTurnTime;
PON_DATA(0x002F3AC0) f32 g_flyAttackDelay;
PON_DATA(0x002F3AC4) s32 g_flyAC4;
PON_DATA(0x002F3AC8) s32 g_flyAC8;

// ==== header helper ==========================================================================
// PON_TEST: conv=thiscall args={0x80000000|1|0x11|0|0xFFFFFFFF} ret=void
// PON_TEST: poke=0x4F000108:{0|0x80000000|0x11|0x80000011|0xFFFFFFFF|1}
PON_FUNC(0x000629AD) void FlyFaction::SetFlags(u32 mask) {
    if ((flags & mask) != mask)
        flags |= mask;
}

// ==== lil' smiths ============================================================================
// Fixture "actors": gamepointers at 0x4A000000 with the actor list at +0x14C:
// three actors 0x4B000000/1000/2000 (types at 0x4B800000.., AIs at 0x4C000000..).
// PON_FIXTURE actors: poke=0x002EEC54:0x4A000000 poke=0x4A00014C:{0x4B000000|0x4B000000|0x4B000000|0}
// PON_FIXTURE actors: poke=0x4B000080:{0x4B001000|0x4B001000|0} poke=0x4B001080:{0x4B002000|0} poke=0x4B002080:0
// PON_FIXTURE actors: poke=0x4B000144:0x4B800000 poke=0x4B001144:0x4B801000 poke=0x4B002144:0x4B802000
// PON_FIXTURE actors: poke=0x4B80002C:{0x34|0x34|1} poke=0x4B80102C:{0x34|0x33} poke=0x4B80202C:{0x34|0x34|0}
// PON_FIXTURE actors: poke=0x4B000178:{0x4C000000|0x4C000000|0} poke=0x4B001178:{0x4C001000|0}
// PON_FIXTURE actors: poke=0x4B002178:{0x4C002000|0x4C002000|0}
// PON_FIXTURE actors: poke=0x4C000864:{0|1} poke=0x4C001864:{1|0} poke=0x4C002864:{1|1|0}
// PON_FIXTURE actors: poke=0x4C000680:{0|0|1} poke=0x4C000684:{0|0|1} poke=0x4C001680:{0|0|1} poke=0x4C001684:{0|1}
// PON_FIXTURE actors: poke=0x4C002680:{0|0|0|1} poke=0x4C002684:{0|0|1}
// PON_FIXTURE actors: poke=0x4C0005D4:{0|0x400|0x200|0x400000|0x800} poke=0x4C0015D4:{0|0x400600|0x100}
// PON_FIXTURE actors: poke=0x4C0025D4:{0|0x200|0x1000}

// Whether a lil' smith (type 0x34) with a fight AI is in a tie-up (AI chain links set).
// PON_TEST: ret=bool seeds=160 use=actors
PON_FUNC(0x000629C6) bool FlightFight_AnyLilSmithLinked() {
    for (FlyActor* a = FlightGP()->actors; a != NULL; a = a->next) {
        if (a->typeInfo->type == 0x34) {
            FlyActorAI* ai = a->ai;
            if (ai != NULL && ai->fightAI != NULL && (ai->m_680 != NULL || ai->m_684 != NULL))
                return true;
        }
    }
    return false;
}

// Whether a lil' smith (type 0x34) with a fight AI is still active (none of
// the AI flags 0x400600).
// PON_TEST: ret=bool seeds=160 use=actors
PON_FUNC(0x00062A1A) bool FlightFight_AnyLilSmithActive() {
    for (FlyActor* a = FlightGP()->actors; a != NULL; a = a->next) {
        if (a->typeInfo->type == 0x34) {
            FlyActorAI* ai = a->ai;
            if (ai != NULL && ai->fightAI != NULL && !(ai->flags5D4 & 0x400600))
                return true;
        }
    }
    return false;
}

// Counts a press of buttons 6, 8, 9 or 7 during a tie-up.
// PON_TEST: ret=void poke=0x002EEC54:0x4A000000 poke=0x4A000454:int stub=0x0003A84C:{0|0|0|1|0x100}
PON_FUNC(0x00062A66) void FlightFight_CountTieUpPress() {
    if (g_flyPad_00310188->IsPressed_0003A84C(6) || g_flyPad_00310188->IsPressed_0003A84C(8) ||
        g_flyPad_00310188->IsPressed_0003A84C(9) || g_flyPad_00310188->IsPressed_0003A84C(7))
        FlightGP()->tieUpPresses++;
}

// Callback of the lil' smith sound (FlightFight_UpdateLilSmiths): event 9
// (hypothesis: the sound ended) forgets it.
// PON_TEST: args={9|9|8|0|-1} ret=void poke=0x002CFB20:int poke=0x002CFB24:int
PON_FUNC(0x00062AB6) void FlightFight_SmithSoundEvent(s32 event) {
    if (event == 9) {
        g_flySmithSound = -1;
        g_flySmithSoundOwner = -1;
    }
}

// Clears Smith's attack pattern.
// PON_TEST: ret=void poke=0x002EEC54:0x4A000000 poke=0x4A000574:int poke=0x4A000460:int
PON_FUNC(0x00062ACC) void FlightFight_ResetAttacks() {
    FlightGP()->attackCount = 0;
    FlightGP()->attackIndex = -1;
    FlightGP()->attackTimer = 0.0f;
    g_flyAttackDelay = 0.0f;
    g_flyAttackTurnTime = 0.0f;
    memset(FlightGP()->attacks, 0, sizeof(FlightGP()->attacks));
    FlightGP()->smith.flags &= 0xFFE6DFFF;
}

// Maps a random attack number to an attack id; the higher the difficulty, the
// more attacks there are to choose from.
// PON_TEST: args={0|1|2|3|4|5|6|7|-1} ret=int seeds=128 poke=0x002EF598:{0|1|2|3}
PON_FUNC(0x00062B2B) s32 FlightFight_AttackId(s32 n) {
    if (g_flyDifficulty_002EF598 == 0) {
        switch (n) {
        case 0: return 0;
        case 1: return 6;
        case 2: return 3;
        }
    } else if (g_flyDifficulty_002EF598 == 1) {
        switch (n) {
        case 0: return 0;
        case 1: return 1;
        case 2: return 6;
        case 3: return 3;
        case 4: return 4;
        }
    } else {
        switch (n) {
        case 0: return 0;
        case 1: return 1;
        case 2: return 2;
        case 3: return 6;
        case 4: return 3;
        case 5: return 4;
        case 6: return 5;
        }
    }
    return -1;
}

// Collects up to 20 repel triggers (records of type 0xF) of the player's
// level zone (hypothesis: actor+0x1A0) when its flag 0x80 at +0xE5 is set.
// Fixture: the player 0x4B000000, zone 0x4B800000 with 3 or 25 records at 0x4C000000.
// PON_TEST: ret=void seeds=96 poke=0x002EEC54:0x4A000000 poke=0x4A000144:0x4B000000
// PON_TEST: poke=0x4B0001A0:{0x4B800000|0x4B800000|0x4B800000|0} poke=0x4B8000E5:{0x80|0x80|0x7F}
// PON_TEST: poke=0x4B800034:{3|25|0|-1} poke=0x4B80006C:0x4C000000 poke=0x002F3A58:{0|0|5|19}
// PON_TEST: poke=0x4C000064:{0xF|1} poke=0x4C0000EC:{0xF|0} poke=0x4C000174:{0xF|0x10F}
// PON_TEST: poke=0x4C0001FC:0xF poke=0x4C000284:0xF poke=0x4C00030C:{0xF|2} poke=0x4C000394:0xF
// PON_TEST: poke=0x4C00041C:0xF poke=0x4C0004A4:0xF poke=0x4C00052C:0xF poke=0x4C0005B4:0xF
// PON_TEST: poke=0x4C00063C:0xF poke=0x4C0006C4:0xF poke=0x4C00074C:0xF poke=0x4C0007D4:0xF
// PON_TEST: poke=0x4C00085C:0xF poke=0x4C0008E4:0xF poke=0x4C00096C:0xF poke=0x4C0009F4:0xF
// PON_TEST: poke=0x4C000A7C:0xF poke=0x4C000B04:0xF poke=0x4C000B8C:0xF poke=0x4C000C14:0xF
// PON_TEST: poke=0x4C000C9C:0xF poke=0x4C000D24:0xF
PON_FUNC(0x00062B92) void FlightFight_FindRepelTriggers() {
    u8* zone = *(u8**)((u8*)FlightGP()->playerActor + 0x1A0);
    if (zone == NULL)
        return;
    s32 count = *(s32*)(zone + 0x34);
    u8* rec = *(u8**)(zone + 0x6C);
    if ((zone[0xE5] & 0x80) && count > 0) {
        for (s32 i = 0; i < count; i++, rec += 0x88) {
            if (*(s16*)(rec + 0x64) == 0xF) {
                g_flyRepelTriggers[g_flyRepelCount] = rec;
                g_flyRepelCount++;
                if (g_flyRepelCount >= 20) {
                    RimTrace("Not all repel triggers were taken into account, because there are more than %d in "
                             "the level\n",
                             20);
                    break;
                }
            }
        }
    }
    RimTrace("Found %d repel triggers\n", g_flyRepelCount);
}

// ==== the ripple at the player ===============================================================
// The player's branch point (thiscall on the actor): its matrix into `out`.
bool __thiscall FlyActor_GetBRP_000AF14C(FlyActor* actor, s32 brp, Mat4* out, s32 a3);
PON_REF(0x000AF14C, &FlyActor_GetBRP_000AF14C);
// The 3D ripple effect (viewport+0x4BC -> +0xBC; RIM Ripple3DBRPAxis starts the same one).
struct FlyRipple {
    void Start_000AAF4E(const Vec3* pos, const Mat4* m, f32 a, f32 b, f32 c, f32 d, f32 e, f32 f);
};
PON_REF(0x000AAF4E, &FlyRipple::Start_000AAF4E);
static inline FlyRipple* FlyRippleEffect() {
    return (FlyRipple*)(*(u8**)((u8*)g_flyViewport_002EEC5C + 0x4BC) + 0xBC);
}

// Starts a ripple at the player's branch point 0x19, oriented from 200 units
// in front of the player (towards Smith, 300 below the player) to that point.
// Fixture: the BRP matrix comes through out=; the matrix helpers run for real.
// PON_FIXTURE ripple: poke=0x002EEC54:0x4A000000 poke=0x4A000144:0x4B000000 poke=0x4A00051C:0x4B100000
// PON_FIXTURE ripple: poke=0x4A000570:0x4B200000 poke=0x002EEC5C:0x4C000000 poke=0x4C0004BC:0x4C100000
// PON_FIXTURE ripple: poke=0x4B1000CC:{0x41200000|0xC3480000|0x3F800000} poke=0x4B1000D0:{0x42C80000|0x40000000|0}
// PON_FIXTURE ripple: poke=0x4B1000D4:{0x3F000000|0x447A0000|0xC2C80000}
// PON_FIXTURE ripple: poke=0x4B2000CC:{0x43C80000|0xC1200000|0x3F800000} poke=0x4B2000D0:{0x42480000|0x41F00000}
// PON_FIXTURE ripple: poke=0x4B2000D4:{0x44160000|0x3F800000|0xC4610000}
// PON_FIXTURE ripple: stub=0x000AF14C:{0|1|0x100} out=0x000AF14C:1@0x30:{0x3F800000|0x43480000|0xBF000000}
// PON_FIXTURE ripple: out=0x000AF14C:1@0x34:{0x42C80000|0xC1200000} out=0x000AF14C:1@0x38:{0x40400000|0x3DCCCCCD}
// PON_FIXTURE ripple: execute=0x00110AB3,0x00110A64,0x00111F9D,0x00112F5E,0x00023E46,0x00019E36,0x001F91A8
// PON_TEST: ret=void seeds=96 use=ripple deref=0x000AAF4E:0:12 deref=0x000AAF4E:1:64
PON_FUNC(0x000630CB) void FlightFight_RippleAtPlayer() {
    Mat4 m;
    if (!FlyActor_GetBRP_000AF14C(FlightGP()->playerActor, 0x19, &m, 0))
        return;
    Vec3 pos = m.GetTranslation();
    Vec3 up;
    up.x = 0.0f;
    up.z = 0.0f;
    up.y = 1.0f;
    Vec3 eye = FlightGP()->player.actor->pos;
    Vec3 target = FlightGP()->smith.actor->pos;
    target.y = eye.y - 300.0f;
    Vec3 dir;
    dir.x = target.x - eye.x;
    dir.y = target.y - eye.y;
    dir.z = target.z - eye.z;
    dir.Normalize_00023E46();
    eye.x = dir.x * 200.0f + eye.x;
    pos.y = pos.y - 50.0f;
    eye.y = dir.y * 200.0f + eye.y;
    eye.z = dir.z * 200.0f + eye.z;
    m.LookAt(&eye, &target, &up);
    m.SetTranslation(&pos);
    m.m[15] = 1.0f;
    FlyRippleEffect()->Start_000AAF4E(&pos, &m, 300.0f, 300.0f, 3.0f, -50.0f, 50.0f, 50.0f);
}

// Whether a lil' smith is within `distance` of the player (searched from the last).
// PON_FIXTURE smiths: poke=0x002EEC54:0x4A000000 poke=0x4A000144:0x4B000000 poke=0x4A0005D4:{0|1|3|6}
// PON_FIXTURE smiths: poke=0x4A0005D8:0x4B100000 poke=0x4A0005EC:0x4B200000 poke=0x4A000600:0x4B300000
// PON_FIXTURE smiths: poke=0x4A000614:0x4B400000 poke=0x4A000628:0x4B500000 poke=0x4A00063C:0x4B600000
// PON_TEST: args={0x43FA0000|0x43FA0000|0|0x7FC00000} ret=bool seeds=128 use=smiths
// PON_TEST: stub=0x00011030:{0x447A0000|0x43FA0000|0x43000000|0x7FC00000}
PON_FUNC(0x0006329C) bool FlightFight_LilSmithWithin(f32 distance) {
    for (s32 i = FlightGP()->lilSmiths.count - 1; i >= 0; i--) {
        if (distance >= FlyVec3_Distance_00011030(&FlightGP()->lilSmiths.smiths[i].actor->pos,
                                                  &FlightGP()->playerActor->pos))
            return true;
    }
    return false;
}

// Plays a 2D sound; returns its handle (0 when it did not start).
// PON_TEST: args={0x54C|0x54D|0x54F} ret=int poke=0x002EA6D8:0x4C000000 stub=0x000CB7B3:{0|1|2|0x100}
// PON_TEST: out=0x000CB7B3:5:{7|-1|0x1234}
PON_FUNC(0x0006395E) s32 FlightFight_PlaySound(s32 id) {
    s32 handle = -1;
    FlySound_Ensure_00022E10();
    if (g_flySound_002EA6D8->Play_000CB7B3(id, 2, NULL, NULL, 0, &handle) != 0)
        return handle;
    return 0;
}

// ==== starting and stopping ==================================================================
// The AI's action (thiscall on the actor's AI): starts animation `action`.
void* __thiscall FlyAI_SetAction_0008016C(FlyActorAI* ai, s32 action, s32 a2, s32 a3, s32 a4);
PON_REF(0x0008016C, &FlyAI_SetAction_0008016C);
// Applies the AI's placement (thiscall).
void __thiscall FlyAI_ApplyPlacement_00070A4C(FlyActorAI* ai);
PON_REF(0x00070A4C, &FlyAI_ApplyPlacement_00070A4C);
// A value of the stat table for the brain's character (cdecl; float in ST0).
x87 FlyStat_00021E6B(FlyBrain* brain, s32 index);
PON_REF(0x00021E6B, &FlyStat_00021E6B);

// Handles the flags of the flight (gamepointers+0x44C) before the update:
// 1 = (re)start: without flag 0x10000 the two fliers start 1000 units in
// front of / behind the origin; in the second part (0x10000) Smith's attacks
// restart, in the third (0x20000) the player's offset is taken from where he
// is. While gamepointers flag 0x10 is set (hypothesis: a cut-scene) nothing
// moves and the next update restarts. Returns whether the fliers move now.
// Fixture "mode": gamepointers 0x4A000000, the player 0x4B000000 (AI 0x4C000000),
// Smith 0x4B100000 (AI 0x4C100000), the view at 0x40200100, the camera 0x40300100.
// PON_FIXTURE mode: poke=0x002EEC54:0x4A000000 poke=0x4A000000:{0|0|0x10} poke=0x4A00044C:int
// PON_FIXTURE mode: poke=0x4A00044C:{1|0x10001|0x30001|0x800|0x10800|0|0x801} poke=0x4A000144:0x4B200000
// PON_FIXTURE mode: poke=0x4B20016C:0x4B300000 poke=0x4B3000B1:{0|0x80|0xFF}
// PON_FIXTURE mode: poke=0x40000100:0x4B000000 poke=0x4B000178:0x4C000000 poke=0x40100100:0x4B100000
// PON_FIXTURE mode: poke=0x4B100178:0x4C100000 poke=0x4A00051C:0x4B000000 poke=0x4A000570:0x4B100000
// PON_FIXTURE mode: poke=0x4C0005D4:{0x800000|0x800000|0} poke=0x4C1005D4:{0x800000|0}
// PON_FIXTURE mode: poke=0x4C000214:{0x447A0000|0x42C80000|0xC4BB8000} poke=0x4C000218:{0x41200000|0xC3480000}
// PON_FIXTURE mode: poke=0x4C00021C:{0x44FA0000|0x3F800000|0x45000000}
// PON_FIXTURE mode: poke=0x4000012C:{0x42C80000|0x41200000|0} poke=0x40000130:{0x41F00000|0}
// PON_FIXTURE mode: poke=0x40000134:{0x43480000|0xC2480000|0} poke=0x40000108:{0x42C80000|0x44FA0000|0x45BB8000}
// PON_FIXTURE mode: poke=0x4000010C:{0x40000000|0x42480000} poke=0x40000110:{0x41200000|0x45C35000|0xC5BB8000}
// PON_FIXTURE mode: poke=0x40200100:{0x41200000|0xC2C80000} poke=0x40200104:{0x42480000|0x3F800000}
// PON_FIXTURE mode: poke=0x40200108:{0x40A00000|0xC47A0000} poke=0x002F3AB0:{0|0x3F800000|0xBF800000}
// PON_FIXTURE mode: stub=0x00021E6B:{0x3F800000|0x3FC00000|0x41000000}
// PON_FIXTURE mode: execute=0x00019E36,0x00023E46,0x001F91A8
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=256 use=mode
PON_FUNC(0x00062C0F) bool FlightFight_UpdateMode(FlightActor* player, FlightActor* smith, FlightView* view,
                                                CFlightCam* cam) {
    if (FlightGP()->flags & 0x10) {
        u32* flags = &FlightGP()->flightFlags;
        if (!(*flags & 1)) {
            if (!(*flags & 0x10000)) {
                *flags &= ~0x800u;
                g_flyStartDelay = g_flyStartDelayInit;
            } else {
                if (g_flyB0 > 0.0f) {
                    FlyAI_SetAction_0008016C(smith->actor->ai, 0x4161, -1, 0, 0);
                    g_flyB0 = 0.0f;
                }
                FlightFight_ResetAttacks();
            }
            FlightGP()->flightFlags |= 1;
        }
        player->speed.x = 0.0f;
        player->speed.y = 0.0f;
        player->speed.z = 0.0f;
        smith->speed.x = 0.0f;
        smith->speed.y = 0.0f;
        smith->speed.z = 0.0f;
        return false;
    }
    u32 flags = FlightGP()->flightFlags;
    if (flags & 1) {
        if (flags & 0x10000) {
            if (!(flags & 0x20000)) {
                FlightFight_ResetAttacks();
                g_flyAttackDelay = (f32)(FlyStat_00021E6B(FlightGP()->playerActor->brain, 0x14) *
                                         (x87)g_flyAttackDelayScale);
                Vec3* offset = &player->offset;
                Vec3* fp = &player->actor->ai->flightPos;
                f32 x = fp->x - player->lastPos.x;
                f32 y = fp->y - player->lastPos.y;
                f32 z = fp->z - player->lastPos.z;
                x = x + offset->x;
                y = y + offset->y;
                z = z + offset->z;
                offset->x = x;
                offset->y = y;
                offset->z = z;
                player->lastPos = player->actor->ai->flightPos;
                player->offset.y = 0.0f;
                if (5900.0f > FlyVec3_Length_00019E36(offset)) {
                    Vec3 dir = *offset;
                    dir.Normalize_00023E46();
                    offset->x = dir.x * 5900.0f;
                    offset->y = dir.y * 5900.0f;
                    offset->z = dir.z * 5900.0f;
                }
            } else {
                player->lastPos = player->actor->ai->flightPos;
                player->offset.x = player->lastPos.x - view->pos.x;
                player->offset.y = player->lastPos.y - view->pos.y;
                player->offset.z = player->lastPos.z - view->pos.z;
            }
        } else {
            player->offset.x = 0.0f;
            player->offset.y = 0.0f;
            player->offset.z = 1000.0f;
            smith->offset.x = 0.0f;
            smith->offset.y = 0.0f;
            smith->offset.z = -1000.0f;
            player->lastPos.x = player->offset.x + view->pos.x;
            player->lastPos.y = player->offset.y + view->pos.y;
            player->lastPos.z = player->offset.z + view->pos.z;
            smith->lastPos.x = smith->offset.x + view->pos.x;
            smith->lastPos.y = smith->offset.y + view->pos.y;
            smith->lastPos.z = smith->offset.z + view->pos.z;
            FlightGP()->flightFlags &= 0xFFDFCFFF;
            cam->m_C0 = 1;
            player->actor->ai->flightPos = player->lastPos;
            FlyActorAI* ai = player->actor->ai;
            *(Vec3*)&ai->placement.m[12] = ai->flightPos;
            FlyAI_ApplyPlacement_00070A4C(player->actor->ai);
            smith->actor->ai->flightPos = smith->lastPos;
            ai = smith->actor->ai;
            *(Vec3*)&ai->placement.m[12] = ai->flightPos;
            FlyAI_ApplyPlacement_00070A4C(smith->actor->ai);
            FlightGP()->sideInput = 0.0f;
            FlightGP()->forwardInput = 0.0f;
            cam->SetTunable(1, 0.0f);
            cam->SetTunable(3, 1.0f);
            cam->SetTunable(2, 1.0f);
            player->speed.x = 0.0f;
            player->speed.y = 0.0f;
            player->speed.z = 0.0f;
            smith->speed.x = 0.0f;
            smith->speed.y = 0.0f;
            smith->speed.z = 0.0f;
            player->actor->ai->m_608 = 3;
            smith->state = 0;
            g_flySmithChase = 0;
            FlightGP()->flightFlags |= 0x800000;
            g_flyIntroTime = 30.0f;
        }
        FlightGP()->flightFlags &= ~1u;
    }
    flags = FlightGP()->flightFlags;
    if (!(flags & 0x800))
        return true;
    if (flags & 0x10000) {
        FlightGP()->flightFlags &= ~0x800u;
        return false;
    }
    if ((FlightGP()->smith.actor->ai->flags5D4 & 0x800000) && (FlightGP()->player.actor->ai->flags5D4 & 0x800000)) {
        FlightGP()->flightFlags &= 0xFFDFC7FF;
        FlightGP()->playerActor->brain->m_B1 &= 0x7F;
        return true;
    }
    FlightGP()->playerActor->brain->m_B1 |= 0x80;
    return false;
}

// ==== lil' smiths: spawning ==================================================================
// SX2AddActor (named by the message below): creates an actor of `type`.
FlyActor* SX2AddActor_000B2155(s32 type, s32 team, Vec3* pos, s32 a4, s32 a5, s32 a6, FlyActor* owner, s32 a8);
PON_REF(0x000B2155, &SX2AddActor_000B2155);
// The lock set at 0x002FBEA8 (gameRimExeAI.h: the NIM locks / AI group).
struct FlyLockSet {
    void Fn_0009CBDB(FlyFaction* faction, s32 a2, s32 a3);
};
PON_REF(0x0009CBDB, &FlyLockSet::Fn_0009CBDB);
extern FlyLockSet g_flyLocks_002FBEA8;
PON_REF(0x002FBEA8, &g_flyLocks_002FBEA8);
// Turns the AI towards a point (thiscall).
void __thiscall FlyAI_TurnTowards_0006D93E(FlyActorAI* ai, const Vec3* point);
PON_REF(0x0006D93E, &FlyAI_TurnTowards_0006D93E);
void __thiscall FlyAI_Fn_00080A50(FlyActorAI* ai);
PON_REF(0x00080A50, &FlyAI_Fn_00080A50);
// Attaches effect `effect` to the actor (gameRimExeParticle: particles at a bone).
void FlyActor_AttachEffect_000AFC62(FlyActor* actor, s32 effect, s32 bone, bool on, s32 a5);
PON_REF(0x000AFC62, &FlyActor_AttachEffect_000AFC62);

// Spawns 3 to 6 lil' smiths at Smith's branch point for `attack` (0-6): one
// of them (the "leader", id + 100) flies to the player's position, the others
// to random points within 500 units of it. A running lil' smith sound stops.
// Fixture "spawn": Smith 0x40000100 (AI 0x4C000000), the player 0x40100100
// (AI 0x4C100000); spawned actors 0x4B000000 (AI 0x4C200000, brain 0x4B800000).
// PON_FIXTURE spawn: poke=0x002EEC54:0x4A000000 poke=0x40000278:0x4C000000 poke=0x40100278:0x4C100000
// PON_FIXTURE spawn: poke=0x4C100070:{0x41200000|0xC4BB8000} poke=0x4C100074:{0x42C80000|0x3F800000}
// PON_FIXTURE spawn: poke=0x4C100078:{0xC2480000|0x45000000} poke=0x002EA6D8:0x4D000000
// PON_FIXTURE spawn: stub=0x000AF14C:{0|1|1|1} out=0x000AF14C:1@0x30:{0x41200000|0xC3480000}
// PON_FIXTURE spawn: out=0x000AF14C:1@0x34:{0x42C80000|0x43960000} out=0x000AF14C:1@0x38:{0x3F800000|0xC1F00000}
// PON_FIXTURE spawn: stub=0x000B2155:{0x4B000000|0x4B000000|0x4B000000|0|0x4B001000}
// PON_FIXTURE spawn: poke=0x4B000178:{0x4C200000|0x4C200000|0x4C200000|0} poke=0x4B001178:0
// PON_FIXTURE spawn: poke=0x4B00016C:{0x4B800000|0x4B800000|0} poke=0x4B80005C:{0x4B900000|0}
// PON_FIXTURE spawn: poke=0x002CFB20:{-1|-1|5} poke=0x002CFB30:{100|150|199|-5}
// PON_FIXTURE spawn: stub=0x001F9A11:{0|1|2|5|7|11|999|1000|0x3039|0x7FFF|-7}
// PON_TEST: args=0x40000100,0x40100100,{0|1|2|3|4|5|6|7} ret=void seeds=256 use=spawn deref=0x000B2155:2:12
PON_FUNC(0x0006398D) void FlightFight_SpawnLilSmiths(FlyActor* smith, FlyActor* player, s32 attack) {
    LilSmithSet* set = &FlightGP()->lilSmiths;
    memset(set, 0, sizeof(LilSmithSet));
    s32 brp = 0;
    switch (attack) {
    case 0: brp = 4; break;
    case 1: brp = 0x33; break;
    case 2: brp = 0x30; break;
    case 3: brp = 2; break;
    case 4: brp = 0x2F; break;
    case 5: brp = 0x34; break;
    case 6: brp = 0x2E; break;
    }
    s32 n = rand() % 6 + 3;
    set->count = n;
    if (n < 3)
        set->count = 3;
    else if (n > 6)
        set->count = 6;
    s32 count = set->count;
    s32 leader = rand() % (count - 1);
    Vec3 base = *(Vec3*)&player->ai->placement.m[12];
    Mat4 m;
    if (!FlyActor_GetBRP_000AF14C(smith, brp, &m, 0)) {
        set->count = 0;
        RimTrace("ERROR: trying to spawn lil' smith off brp %d, but it doesn't exist\n", brp);
        return;
    }
    if (g_flySmithSound != -1) {
        FlySound_Ensure_00022E10();
        g_flySound_002EA6D8->Fn_000CB2B9(g_flySmithSound, 2, 0, 0, 0);
        FlySound_Ensure_00022E10();
        g_flySound_002EA6D8->Fn_000CABF9(g_flySmithSound, 2);
        g_flySmithSound = -1;
        g_flySmithSoundOwner = -1;
    }
    Vec3 spawnPos = *(Vec3*)&m.m[12];
    LilSmith* rec = set->smiths;
    for (s32 i = 0; i < count; i++) {
        FlyActor* a = SX2AddActor_000B2155(0x34, 1, &spawnPos, 0, 0, 0, NULL, 0);
        if (a == NULL || a->ai == NULL) {
            RimTrace("ERROR: trying to spawn an actor on Mega Smith, but the pointer is null after SX2AddActor\n");
            set->count--;
            continue;
        }
        a->id = g_flyNextSmithId;
        rec->actor = a;
        rec->free = 0;
        if (i == leader) {
            a->id += 100;
        } else {
            rec->offset.x = (f32)(rand() % 1000) - 500.0f;
            rec->offset.y = (f32)(rand() % 1000) - 500.0f;
            rec->offset.z = (f32)(rand() % 1000) - 500.0f;
        }
        Vec3 goal;
        goal.x = rec->offset.x + base.x;
        FlyBrain* brain = a->brain;
        goal.y = rec->offset.y + base.y;
        goal.z = base.z + rec->offset.z;
        if (brain != NULL && brain->faction != NULL) {
            a->id = -1;
            g_flyLocks_002FBEA8.Fn_0009CBDB(brain->faction, 3, 0);
            a->brain->faction->SetFlags(0x80000000);
        }
        FlyAI_TurnTowards_0006D93E(a->ai, (Vec3*)&player->ai->placement.m[12]);
        a->flags88 |= 0x20;
        a->ai->m_1FC = goal;
        FlyAI_SetAction_0008016C(a->ai, 0x3690, -1, 1, 0);
        FlyAI_Fn_00080A50(a->ai);
        FlyActor_AttachEffect_000AFC62(a, 0xDB9, 6, true, 0);
        FlyActor_AttachEffect_000AFC62(a, 0xDB9, 7, true, 0);
        rec++;
        g_flyNextSmithId++;
        if (g_flyNextSmithId >= 200)
            g_flyNextSmithId = 100;
    }
}

// ==== lil' smiths: update ====================================================================
// Removes dead lil' smiths (no AI or AI flags 0x400200), steers the others to
// their offset around the player until they leave the 65-degree cone towards
// Smith or come within g_flyLilSmithLeash (then they fly free), and keeps the
// lil' smith sound (0x54E) at the first one within 800 units.
// Original quirk: the cone test uses directions whose y is player.y - player.y.
// Fixture "lil": the player 0x40000100, Smith 0x4B000000, lil' smiths
// 0x4B100000.. (AIs 0x4C100000..); count 0-4. The vector math runs for real,
// so positions are finite (a NaN would reach the CRT sqrt): the y quirk only
// shows with a NaN or infinite height and is not exercised.
// PON_FIXTURE lil: poke=0x002EEC54:0x4A000000 poke=0x4A000570:0x4B000000 poke=0x4A0005D4:{0|1|2|3|4|4}
// PON_FIXTURE lil: poke=0x4B0000CC:{0x44960000|0xC4960000} poke=0x4B0000D0:0x42C80000 poke=0x4B0000D4:{0x447A0000|0}
// PON_FIXTURE lil: poke=0x400001CC:{0|0x41200000} poke=0x400001D4:{0|0x3F800000}
// PON_FIXTURE lil: poke=0x4A0005D8:0x4B100000 poke=0x4A0005EC:0x4B200000 poke=0x4A000600:0x4B300000
// PON_FIXTURE lil: poke=0x4A000614:0x4B400000
// PON_FIXTURE lil: poke=0x4B100178:{0x4C100000|0x4C100000|0} poke=0x4B200178:{0x4C200000|0x4C200000|0}
// PON_FIXTURE lil: poke=0x4B300178:{0x4C300000|0} poke=0x4B400178:0x4C400000
// PON_FIXTURE lil: poke=0x4C1005D4:{0|0|0x200} poke=0x4C2005D4:{0|0x400000|0x100} poke=0x4C3005D4:0 poke=0x4C4005D4:0
// PON_FIXTURE lil: poke=0x4A0005E8:{0|0|1} poke=0x4A0005FC:{0|1} poke=0x4A000610:0 poke=0x4A000624:{0|1}
// PON_FIXTURE lil: poke=0x4A0005DC:{0x43480000|0xC3480000} poke=0x4A0005E0:0x41200000 poke=0x4A0005E4:{0x3F800000|0xC2C80000}
// PON_FIXTURE lil: poke=0x4A0005F0:0xC1200000 poke=0x4A000604:0x42C80000 poke=0x4A000618:0x43FA0000
// PON_FIXTURE lil: poke=0x4B1000CC:{0x43C80000|0x44BB8000|0xC3480000|0x44480000} poke=0x4B1000D4:{0x447A0000|0xC47A0000|0x43480000}
// PON_FIXTURE lil: poke=0x4B2000CC:{0xC3480000|0x44FA0000|0x44160000} poke=0x4B2000D4:{0x43C80000|0x45000000|0x44610000}
// PON_FIXTURE lil: poke=0x4B3000CC:{0x43480000|0x44610000} poke=0x4B3000D4:{0x44160000|0x44960000} poke=0x4B4000CC:0x447A0000
// PON_FIXTURE lil: poke=0x002CFB20:{-1|-1|7} poke=0x002CFB24:{-1|0|1|2|3} poke=0x002EA6D8:0x4D000000
// PON_FIXTURE lil: stub=0x000CB7B3:{1|1|1|0|1|2|1}
// PON_TEST: args=0x40000100 ret=void seeds=384 use=lil deref=0x00112D8F:0:12 deref=0x00112D8F:1:12
// PON_TEST: deref=0x0006D93E:0:12 poke=0x400001D0:{0x43480000|0|0xC2C80000}
// PON_TEST: execute=0x00011030,0x001F91A8,0x00023E46,0x00019E36,0x00112D8F,0x00023F1D,0x001F9E64,0x000832F9
PON_FUNC(0x00063CEE) void FlightFight_UpdateLilSmiths(FlyActor* player) {
    LilSmithSet* set = &FlightGP()->lilSmiths;
    if (set->count == 0)
        return;
    for (s32 i = set->count - 1; i >= 0; i--) {
        LilSmith* rec = &set->smiths[i];
        FlyActorAI* ai = rec->actor->ai;
        if (ai == NULL || (ai->flags5D4 & 0x400200)) {
            if (i == g_flySmithSoundOwner)
                g_flySmithSoundOwner = -1;
            for (s32 j = i; j < set->count - 1; j++)
                memcpy(&set->smiths[j], &set->smiths[j + 1], sizeof(LilSmith));
            memset(&set->smiths[set->count - 1], 0, sizeof(LilSmith));
            set->count--;
            continue;
        }
        Vec3* pos = &player->pos;
        f32 dist = (f32)FlyVec3_Distance_00011030(pos, &rec->actor->pos);
        if (!rec->free) {
            Vec3 toSmith;
            Vec3* sp = &FlightGP()->smith.actor->pos;
            toSmith.x = sp->x - pos->x;
            toSmith.y = player->pos.y - pos->y;
            toSmith.z = sp->z - pos->z;
            toSmith.Normalize_00023E46();
            Vec3 toLil;
            Vec3* lp = &rec->actor->pos;
            toLil.x = lp->x - pos->x;
            toLil.y = player->pos.y - pos->y;
            toLil.z = lp->z - pos->z;
            toLil.Normalize_00023E46();
            f32 angle = (f32)Vec3_SignedAngleDegrees(&toSmith, &toLil);
            if (angle > 65.0f || -65.0f > angle || g_flyLilSmithLeash > dist)
                rec->free = 1;
        }
        if (800.0f >= dist) {
            if (g_flySmithSound == -1) {
                FlySound_Ensure_00022E10();
                if (g_flySound_002EA6D8->Play_000CB7B3(0x54E, 2, FlightFight_SmithSoundEvent, NULL, 0,
                                                       &g_flySmithSound) == 1) {
                    FlySound_Ensure_00022E10();
                    FlyActor* a = rec->actor;
                    g_flySound_002EA6D8->SetPosition_000CAF7C(g_flySmithSound, 2, a->pos.x, a->pos.y, a->pos.z);
                    g_flySmithSoundOwner = i;
                }
            } else if (i == g_flySmithSoundOwner) {
                FlySound_Ensure_00022E10();
                FlyActor* a = set->smiths[g_flySmithSoundOwner].actor;
                g_flySound_002EA6D8->SetPosition_000CAF7C(g_flySmithSound, 2, a->pos.x, a->pos.y, a->pos.z);
            }
        }
        if (!rec->free) {
            Vec3 goal;
            goal.x = rec->offset.x + pos->x;
            goal.y = rec->offset.y + pos->y;
            goal.z = pos->z + rec->offset.z;
            rec->actor->ai->m_1FC = goal;
            FlyAI_TurnTowards_0006D93E(rec->actor->ai, &goal);
        }
    }
}

// ==== Smith's decisions (first part) =========================================================
// FightAI.cpp methods on the AI's "NEWFightAI" (+0x864); bool results.
struct FlyFightAICalls {
    bool Fn_0005DF94(s32 a);
    bool Fn_0005E740(FlyActorAI* ai);
    bool Fn_0005E6D0(FlyActorAI* ai);
    void Fn_0005C200(s32 a);
};
PON_REF(0x0005C200, &FlyFightAICalls::Fn_0005C200);
PON_REF(0x0005DF94, &FlyFightAICalls::Fn_0005DF94);
PON_REF(0x0005E740, &FlyFightAICalls::Fn_0005E740);
PON_REF(0x0005E6D0, &FlyFightAICalls::Fn_0005E6D0);

// Smith's state machine while the fight has no flag 0x10000: picks a state by
// the distance band to the player (far >= g_flyFarDistance, near <
// g_flyNearDistance) and the player's movement and health, then turns the
// state into move requests on the actor (+0xA0): 1 = chase (move flag 1),
// 2 = attack (1), 4 = 0x20000 once, 5 = attack sideways, 1 = 0x200000. While
// the start delay runs nothing happens.
// Fixture "decide": Smith 0x40000100 (actor 0x4B000000, AI 0x4C000000, fight AI
// 0x4C800000), the player 0x40100100 (actor 0x4B100000, AI 0x4C100000, 0x4C900000).
// The vector math runs for real.
// PON_FIXTURE decide: poke=0x002EEC5C:0x4D000000 poke=0x4D0002B0:{0x3F800000|0x3F000000|0x40400000}
// PON_FIXTURE decide: poke=0x002EECA4:0x3F800000 poke=0x002F3AB4:{0|0|0|0|0|0|0|0|0|0x3F800000|0x40400000}
// PON_FIXTURE decide: poke=0x40000100:{0x4B000000|0x4B000000|0x4B000000|0x4B000000|0x4B000000|0x4B000000|0}
// PON_FIXTURE decide: poke=0x40100100:{0x4B100000|0x4B100000|0x4B100000|0x4B100000|0x4B100000|0x4B100000|0}
// PON_FIXTURE decide: poke=0x4B000178:0x4C000000 poke=0x4B100178:0x4C100000 poke=0x4C000864:0x4C800000
// PON_FIXTURE decide: poke=0x4C100864:0x4C900000 poke=0x4C900028:{100|300|0}
// PON_FIXTURE decide: poke=0x4B1003C0:{0x42C80000|0x41A00000|0x43960000} poke=0x4B000094:{0|100|91|90|90|91}
// PON_FIXTURE decide: poke=0x40000108:{0x44BB8000|0|0xC4E10000|0x43480000} poke=0x40000110:{0|0x44960000|0x44610000}
// PON_FIXTURE decide: poke=0x40100108:{0|0x44E10000|0xC4BB8000|0x41200000} poke=0x40100110:{0x44C80000|0|0x43480000|0xC3480000}
// PON_FIXTURE decide: poke=0x4B0000CC:{0|0|0|0x41200000} poke=0x4B0000D0:{0|0|0x41200000} poke=0x4B0000D4:0
// PON_FIXTURE decide: poke=0x4B1000CC:{0x42C80000|0x43960000|0x43F00000|0x44160000|0x447A0000|0x44960000|0x44FA0000}
// PON_FIXTURE decide: poke=0x4B1000D0:{0|0|0|0x42C80000} poke=0x4B1000D4:{0|0|0|0x43160000}
// PON_FIXTURE decide: poke=0x40100104:{0|0|8|0x40|0x80|0x80|0x80|0xC0|0x48|0x88|1|0x400}
// PON_FIXTURE decide: poke=0x40100114:{0|0|0x40A00000|0xC0A00000} poke=0x4010011C:{0|0|0x41200000}
// PON_FIXTURE decide: poke=0x4C0005D4:{0|0|0|0|0|0|0|4|4|0x400} poke=0x4C000680:{0|0|0|0|0|0|0|0|0|1}
// PON_FIXTURE decide: poke=0x4C000684:{0|0|0|0|0|0|0|0|0|1} poke=0x4C0002B4:{0|0|0|0|0|0|0|0|0|0x3F800000}
// PON_FIXTURE decide: poke=0x4C0002B8:{0|0|0|0|0|0|0|0|0|0x3F800000}
// PON_FIXTURE decide: poke=0x4C1002B4:{0|0|0|0|0|0x3F800000} poke=0x4C1002B8:{0|0|0|0|0|0x3F800000}
// PON_FIXTURE decide: poke=0x4C00026C:{0|0|0x3F800000|0x7FC00000} poke=0x4C10026C:{0|0x3F800000|0x3F800000}
// PON_FIXTURE decide: poke=0x4C100264:{0|0x3F800000|0x7FC00000}
// PON_FIXTURE decide: poke=0x40000148:{0|0|1|2|4|5} poke=0x4000014C:{0|1|2} poke=0x40000150:{0|4|1}
// PON_FIXTURE decide: poke=0x002F3AB8:{0|0|0|0|50|89|90|200} poke=0x002CFB38:{-1|-1|-1|-1|-1|-1|-1|-1|-1|1|2|4|5|0}
// PON_FIXTURE decide: stub=0x0005DF94:{0|0|0|1} stub=0x0005E740:{0|0|0|0|1} stub=0x0005E6D0:{0|0|0|0|0|1}
// PON_FIXTURE decide: stub=0x001F9A11:{0|50|51|60|61|70|71|99|1234}
// PON_FIXTURE decide: execute=0x00019E36,0x001F91A8,0x00023E46,0x00112D8F,0x00023F1D,0x001F9E64,0x000832F9
// PON_TEST: args=0x40000100,0x40100100 ret=void seeds=2048 use=decide
PON_FUNC(0x000632F1) void FlightFight_SmithDecide(FlightActor* self, FlightActor* other) {
    if (self->actor == NULL || other->actor == NULL)
        return;
    FlyActorAI* ai = self->actor->ai;
    self->actor->moveFlags &= 0xFFDFFBF0;
    f32 scale = FlightFrameScale();
    if (g_flyStartDelay > 0.0f) {
        g_flyStartDelay = g_flyStartDelay - scale;
        if (g_flyStartDelay <= 0.0f)
            g_flyStartDelay = 0.0f;
        return;
    }
    f32 selfRoom = (f32)((x87)g_flyMaxRadius - FlyVec3_Length_00019E36(&self->offset));
    f32 limit = (f32)((x87)g_flyMaxRadius - (x87)g_flyRadiusMargin);
    f32 otherRoom = (f32)((x87)limit - FlyVec3_Length_00019E36(&other->offset));
    Vec3 otherDir;
    otherDir.x = other->offset.x;
    otherDir.z = other->offset.z;
    otherDir.y = 0.0f;
    otherDir.Normalize_00023E46();
    Vec3 selfDir;
    selfDir.x = self->offset.x;
    selfDir.z = self->offset.z;
    selfDir.y = 0.0f;
    selfDir.Normalize_00023E46();
    Vec3 d;
    d.x = other->actor->pos.x - self->actor->pos.x;
    d.y = other->actor->pos.y - self->actor->pos.y;
    d.z = other->actor->pos.z - self->actor->pos.z;
    f32 dist = (f32)FlyVec3_Length_00019E36(&d);
    f32 health = other->actor->health / (f32)other->actor->ai->fightAI->maxHealth * 100.0f;
    x87 a = Vec3_SignedAngleDegrees(&otherDir, &selfDir);
    f32 angle = (f32)a;
    if (0.0 > a)
        angle = angle + 180.0f;
    else
        angle = angle - 180.0f;
    if ((other->flags & 0x400) || (other->flags & 1)) {
        self->state = 0;
        self->speed.x = 0.0f;
        self->speed.y = 0.0f;
        self->speed.z = 0.0f;
        return;
    }
    if (*(u8*)&ai->flags5D4 & 4) {
        if (self->state != 1) {
            if (((FlyFightAICalls*)ai->fightAI)->Fn_0005DF94(-1) ||
                ((FlyFightAICalls*)ai->fightAI)->Fn_0005E740(ai) ||
                ((FlyFightAICalls*)ai->fightAI)->Fn_0005E6D0(ai) || (self->state != 4 && 250.0f >= dist)) {
                self->state = 0;
                return;
            }
            g_flySmithChase = 0;
        }
    } else if (self->state != 1) {
        FlyActorAI* oai = other->actor->ai;
        if (oai->m_2B8 > 0.0f || oai->m_2B4 > 0.0f)
            self->state = 1;
    }
    if ((ai->flags5D4 & 0x400) || ai->m_680 != NULL || ai->m_684 != NULL || ai->m_2B4 > 0.0f ||
        ai->m_2B8 > 0.0f) {
        self->state = 0;
        self->speed.x = 0.0f;
        self->speed.y = 0.0f;
        self->speed.z = 0.0f;
        return;
    }
    if (selfRoom <= 400.0f) {
        if (200.0f >= dist) {
            if (otherRoom > selfRoom) {
                u32 bits = angle > 0.0f ? 0x4008 : 0x4004;
                self->actor->moveFlags |= bits;
                self->actor->ai->flags5E0 |= bits;
            }
        } else if (otherRoom > selfRoom) {
            if (angle > 0.0f)
                self->actor->moveFlags |= 8;
            else
                self->actor->moveFlags |= 4;
        }
    }
    if (!(dist < g_flyFarDistance)) {
        // Far.
        if (self->band != 0) {
            if (self->state == 2 || (self->state == 4 && ai->m_26C != 0.0f))
                self->state = 0;
        } else if (self->state == 4) {
            self->state = 0;
        }
        self->band = 0;
        if (g_flySmithChase >= 90)
            self->state = 1;
        if (self->state == 0) {
            s32 r = rand() % 100;
            if (other->speed.x == 0.0f && other->speed.z == 0.0f) {
                if (r <= 50)
                    goto attack;
            } else if (other->flags & 8) {
                if (r > 50)
                    goto attack;
            } else {
                if (!(other->flags & 0x40) && !(other->flags & 0x80))
                    goto attack;
                if (health < 30.0f || r <= 70)
                    goto attack;
            }
            if (self->actor->m_094 > 90) {
                self->state = 1;
                goto apply;
            }
        attack:
            self->state = 2;
        }
    } else if (!(dist < g_flyNearDistance)) {
        // Middle.
        u8 close = 500.0f >= dist;
        if (self->band == 1) {
            if (self->state == 4 && ai->m_26C != 0.0f)
                self->state = 0;
        } else if (self->state != 1) {
            self->state = 0;
        }
        self->band = 1;
        if (g_flySmithChase >= 90)
            self->state = close ? 4 : 1;
        if (self->state == 0) {
            s32 r = rand() % 100;
            if (other->speed.x == 0.0f && other->speed.z == 0.0f) {
                if (!close)
                    self->state = 2;
                else
                    self->state = (r > 70) * 2 + 2;
            } else {
                u32 of = other->flags;
                if ((of & 8) || other->actor->ai->m_26C == 0.0f) {
                    if (close)
                        self->state = 2;
                    else
                        self->state = (r <= 70) * 2 + 2;
                } else if (of & 0x40) {
                    if (health < 30.0f)
                        self->state = 2;
                    else
                        self->state = (r > 70) * 2 + 2;
                } else if (!(of & 0x80) || close || health < 30.0f) {
                    self->state = 2;
                } else {
                    self->state = (r <= 60) + 1;
                }
            }
        }
    } else {
        // Near.
        self->band = 2;
        if (ai->m_26C != 0.0f)
            self->state = 2;
        if (self->state == 1) {
            if (other->actor->ai->m_264 == 0.0f)
                self->state = 0;
        } else if (g_flyMinDistance + 20.0f >= dist) {
            self->speed.z = 0.0f;
            self->state = 0;
        }
    }
apply:
    if (g_flyForcedState != -1) {
        self->state = g_flyForcedState;
        g_flyForcedState = -1;
    }
    switch (self->state) {
    case 1:
        self->actor->moveFlags |= 0x200000;
        g_flySmithChase = 0;
        break;
    case 2:
        g_flySmithChase++;
        self->actor->moveFlags |= 1;
        break;
    case 4:
        if (self->prevState != 4)
            self->actor->moveFlags |= 0x20000;
        g_flySmithChase = 0;
        break;
    case 5:
        g_flySmithChase++;
        self->actor->moveFlags |= 1;
        if (0.0f > other->speed.x)
            self->actor->moveFlags |= 4;
        else if (other->speed.x > 0.0f)
            self->actor->moveFlags |= 8;
        break;
    }
    self->prevState = self->state;
}

// ==== movement ===============================================================================
// Whether the actor is the player (thiscall).
bool __thiscall FlyActor_IsPlayer_000AF083(FlyActor* actor);
PON_REF(0x000AF083, &FlyActor_IsPlayer_000AF083);
// A test on the actor's brain (thiscall; bool).
bool __thiscall FlyBrain_Fn_00083751(FlyBrain* brain, s32 a);
PON_REF(0x00083751, &FlyBrain_Fn_00083751);
// The dialog manager: a custom shout of the actor (gameRimExeAI.h names).
struct FlyDialogMan {
    static FlyDialogMan* GetInstance_00149747();
    BOOL ShoutCustom_00149FF9(FlyActor* actor, s32 line);
};
PON_REF(0x00149747, &FlyDialogMan::GetInstance_00149747);
PON_REF(0x00149FF9, &FlyDialogMan::ShoutCustom_00149FF9);

// Dialog lines shouted at the start of a tie-up (FlightFight_Move draws one of
// the first two) and while the player is stunned (FlightFight_UpdateSmith).
PON_RDATA(0x00285420) const s32 g_flyTieUpLines[3] = {0x972, 0x973, 0x974};
PON_RDATA(0x0028542C) const s32 g_flyStunLines[5] = {0x82F, 0x830, 0x831, 0x832, 0x833};

// Moves one flier by the steering input (`side` and `forward`, -1..1 from the
// pad or Smith's AI): accelerates / brakes its speeds, moves its offset along
// its own axes, keeps it inside the arena (g_flyMaxRadius around the origin)
// and g_flyMinDistance away from the other, and (second part, player only)
// outside the repel triggers. `limit` (-1: none) stops sideways input beyond
// +-limit of m_40. A tie-up (AI +0x268 == 0) stops both and starts the
// button-mash counter. Returns false only without an AI.
// Fixture "move": gamepointers 0x4A000000; the player's record (0x4A00051C,
// actor 0x4B000000, AI 0x4C000000) and Smith's (0x4A000570, 0x4B100000,
// 0x4C100000) are passed as self/other either way round; two repel triggers
// at 0x4D000000/0x4D000100. The vector math and the Mat4 copy run for real.
// PON_FIXTURE move: poke=0x002EEC54:0x4A000000 poke=0x002EEC5C:0x4D800000 poke=0x4D8002B0:{0x3F800000|0x40400000}
// PON_FIXTURE move: poke=0x002EECA4:0x3F800000 poke=0x4A000144:0x4B000000
// PON_FIXTURE move: poke=0x4A00044C:{0|0|0x10000|0x10000|0x30000|0x20000}
// PON_FIXTURE move: poke=0x4A000484:{0|0x42C80000} poke=0x4A000488:{0|0x41200000} poke=0x4A00048C:{0|0xC3480000}
// PON_FIXTURE move: poke=0x4A00051C:0x4B000000 poke=0x4A000570:0x4B100000
// PON_FIXTURE move: poke=0x4A000520:{0|0|0|1|4|8|0x400|0x40|0x80|0xC|0x300}
// PON_FIXTURE move: poke=0x4A000574:{0|0|0|1|4|8|0x400|0x40|0x80|0xC|0x300}
// PON_FIXTURE move: poke=0x4A000524:{0|0x44FA0000|0xC4E10000|0x45250000|0xC5280000|0x45300000}
// PON_FIXTURE move: poke=0x4A000528:{0|0x43480000|0xC3960000} poke=0x4A00052C:{0|0x44BB8000|0xC4FA0000}
// PON_FIXTURE move: poke=0x4A000578:{0|0x44960000|0xC4BB8000|0x45250000|0xC5280000} poke=0x4A00057C:{0|0x43160000}
// PON_FIXTURE move: poke=0x4A000580:{0|0xC4FA0000|0x44E10000}
// PON_FIXTURE move: poke=0x4A000530:{0|0x40A00000|0xC0A00000|0x41F00000|0xC1F00000|0x42C80000|0x3D4CCCCD|0xBD4CCCCD}
// PON_FIXTURE move: poke=0x4A000538:{0|0x41200000|0xC1200000|0x42C80000|0xC2C80000|0x41A00000|0x3DCCCCCD|0xBDCCCCCD}
// PON_FIXTURE move: poke=0x4A000584:{0|0x40A00000|0xC0A00000|0x41F00000|0xC1F00000|0x3D4CCCCD|0xBD4CCCCD}
// PON_FIXTURE move: poke=0x4A00058C:{0|0x41200000|0xC1200000|0x42C80000|0xC2C80000|0x3DCCCCCD|0xBDCCCCCD}
// PON_FIXTURE move: poke=0x4A00055C:{0|0x42C80000|0xC2C80000} poke=0x4A0005B0:{0|0x42C80000|0xC2C80000}
// PON_FIXTURE move: poke=0x4B000178:{0x4C000000|0x4C000000|0x4C000000|0x4C000000|0} poke=0x4B100178:0x4C100000
// PON_FIXTURE move: poke=0x4B00016C:0x4B800000 poke=0x4B10016C:0x4B900000
// PON_FIXTURE move: poke=0x4B000040:{0x3F800000|0x3F19999A} poke=0x4B000044:{0|0x3E4CCCCD} poke=0x4B000048:{0|0x3F4CCCCD}
// PON_FIXTURE move: poke=0x4C000268:{0x3F800000|0x3F800000|0x3F800000|0x3F800000|0}
// PON_FIXTURE move: poke=0x4C000260:{0|0|0x3F800000} poke=0x4C000264:{0x3F800000|0x3F800000|0x3F800000|0}
// PON_FIXTURE move: poke=0x4C100268:{0x3F800000|0x3F800000|0x3F800000|0x3F800000|0}
// PON_FIXTURE move: poke=0x4C100260:{0|0|0x3F800000} poke=0x4C100264:{0x3F800000|0x3F800000|0x3F800000|0}
// PON_FIXTURE move: poke=0x4C000680:{0|0|0|1} poke=0x4C000684:{0|0|0|0|0|1}
// PON_FIXTURE move: poke=0x4C100680:{0|0|0|1} poke=0x4C100684:{0|0|0|0|0|1}
// PON_FIXTURE move: poke=0x4C0005D4:{0|0|0|4|0x400} poke=0x4C1005D4:{0|0|0|4|0x400}
// PON_FIXTURE move: poke=0x4C000864:0x4C800000 poke=0x4C100864:0x4C900000
// PON_FIXTURE move: poke=0x4C000040:{0x3F800000|0x3F19999A} poke=0x4C000048:{0|0x3F4CCCCD|0xBF4CCCCD}
// PON_FIXTURE move: poke=0x4C000060:{0|0xBF4CCCCD|0x3F4CCCCD} poke=0x4C000068:{0x3F800000|0x3F19999A}
// PON_FIXTURE move: poke=0x4C100040:{0x3F800000|0x3F19999A} poke=0x4C100048:{0|0x3F4CCCCD}
// PON_FIXTURE move: poke=0x4C100060:{0|0xBF4CCCCD} poke=0x4C100068:{0x3F800000|0x3F19999A}
// PON_FIXTURE move: poke=0x4C000070:{0|0x42C80000|0x44FA0000|0xC5000000|0x45200000}
// PON_FIXTURE move: poke=0x4C000074:{0|0x42480000|0xC3480000} poke=0x4C000078:{0|0x43160000|0x44E10000|0xC4FA0000}
// PON_FIXTURE move: poke=0x4C100070:{0|0x42C80000|0x43480000|0xC4BB8000} poke=0x4C100074:{0|0x42480000}
// PON_FIXTURE move: poke=0x4C100078:{0|0x42C80000|0x42200000|0x44160000}
// PON_FIXTURE move: poke=0x002F3A58:{0|1|2} poke=0x002F3A5C:0x4D000000 poke=0x002F3A60:0x4D000100
// PON_FIXTURE move: poke=0x4D000030:{0|0x200} poke=0x4D000038:{0x44FA0000|0|0x42C80000}
// PON_FIXTURE move: poke=0x4D000040:{0x44BB8000|0|0xC4FA0000} poke=0x4D000054:{0x43FA0000|0x44FA0000|0x41200000}
// PON_FIXTURE move: poke=0x4D000130:0 poke=0x4D000138:{0xC4FA0000|0x44160000} poke=0x4D000140:{0|0x44960000}
// PON_FIXTURE move: poke=0x4D000154:{0x44FA0000|0x44BB8000}
// PON_FIXTURE move: poke=0x4B1000CC:{0|0x44FA0000} poke=0x4B1000D4:{0x44FA0000|0|0xC4BB8000}
// PON_FIXTURE move: stub=0x000AF083:{0|1|1} stub=0x00083751:{0|1} stub=0x0005DF94:{0|1}
// PON_FIXTURE move: stub=0x001F9A11:{0|25|26|99|1|3}
// PON_FIXTURE move: execute=0x00019E36,0x001F91A8,0x00023E46,0x00011030,0x0011012B
// PON_FIXTURE move: execute=0x00112D8F,0x00023F1D,0x001F9E64,0x000832F9
// PON_TEST: args={0|0|0x3F800000|0xBF800000|0x3F000000|0xBE800000},{0|0|0x3F800000|0xBF800000|0x3F000000|0xBE800000},{0x4A00051C|0x4A000570},{0x4A000570|0x4A00051C},{0xBF800000|0xBF800000|0x42C80000|0x41200000}
// Dead: 0x00064D09-0x00064D0C (side = 0 in the tie-up clamp) needs a nonzero
// speed.x, but that block runs only with an AI link, and with a link both
// speeds were zeroed at the top of the function.
// PON_TEST: ret=bool seeds=2048 use=move dead=0x00064D09-0x00064D0C
PON_FUNC(0x000649CA) bool FlightFight_Move(f32 side, f32 forward, FlightActor* self, FlightActor* other,
                                           f32 limit) {
    f32 forwardMul = 1.0f;
    f32 sideMul = 1.0f;
    f32 scale = FlightFrameScale();
    FlightGP()->sideInput = side;
    FlightGP()->forwardInput = forward;
    FlyActorAI* ai = self->actor->ai;
    if (ai == NULL)
        return false;
    f32 margin = 0.0f;
    if (FlyActor_IsPlayer_000AF083(self->actor) && !(FlightGP()->flightFlags & 0x10000))
        margin = g_flyRadiusMargin;
    if (ai->m_680 != NULL || ai->m_684 != NULL) {
        self->speed.x = 0.0f;
        self->speed.y = 0.0f;
        self->speed.z = 0.0f;
        other->speed.x = 0.0f;
        other->speed.y = 0.0f;
        other->speed.z = 0.0f;
    }
    if (ai->m_268 == 0.0f) {
        // A tie-up starts.
        self->flags |= 0x400;
        if (ai->m_260 != 0.0f)
            return true;
        if (!(self->flags & 1) && FlyActor_IsPlayer_000AF083(self->actor)) {
            FlightGamePointers* gp = FlightGP();
            gp->tieUpTimer = (s32)(FlyStat_00021E6B(gp->playerActor->brain, 0x12) * (x87)g_flyTieUpLengthScale);
            FlightGP()->tieUpPresses = 0;
            u32 flags = FlightGP()->flightFlags;
            if (flags & 0x10000) {
                if (!(flags & 0x20000))
                    FlightFight_PlaySound(0x54F);
            } else if (rand() % 100 <= 25) {
                s32 line = g_flyTieUpLines[rand() % 2];
                FlyActor* actor = self->actor;
                FlyDialogMan::GetInstance_00149747()->ShoutCustom_00149FF9(actor, line);
            }
        }
        self->speed.x = 0.0f;
        self->speed.y = 0.0f;
        self->speed.z = 0.0f;
        other->speed.x = 0.0f;
        other->speed.y = 0.0f;
        other->speed.z = 0.0f;
        self->flags |= 1;
        return true;
    }
    if (!(FlightGP()->flightFlags & 0x20000) && !(self->flags & 0x400) && !(self->flags & 1) &&
        (ai->m_684 != NULL || ai->m_680 != NULL)) {
        // In a tie-up: keep inside the arena.
        Vec3 d;
        Vec3* p = (Vec3*)&self->actor->ai->placement.m[12];
        Vec3* o = &FlightGP()->view.pos;
        d.x = p->x - o->x;
        d.y = p->y - o->y;
        d.z = p->z - o->z;
        f32 len = (f32)FlyVec3_Length_00019E36(&d);
        if ((x87)len > (x87)g_flyMaxRadius - (x87)margin) {
            d.Normalize_00023E46();
            f32 over = len - (g_flyMaxRadius - margin);
            f32 dx = over * d.x;
            f32 dy = d.y * over;
            f32 dz = d.z * over;
            self->offset.x = self->offset.x - dx;
            self->offset.y = self->offset.y - dy;
            self->offset.z = self->offset.z - dz;
            if (self->offset.y > 200.0f || -200.0f > self->offset.y)
                self->offset.y = 0.0f;
            if (0.0f > side) {
                if (0.0f > self->speed.x)
                    side = 0.0f;
            } else if (side > 0.0f) {
                if (self->speed.x > 0.0f)
                    side = 0.0f;
            }
        }
    }
    self->flags &= 0xFFFFFBFE;
    if (FlyActor_IsPlayer_000AF083(self->actor)) {
        FlightGP()->tieUpTimer = 0;
        FlightGP()->tieUpPresses = 0;
    }
    if (ai->m_264 == 0.0f) {
        side = 0.0f;
        forward = 0.0f;
    }
    Mat4 m(ai->placement);
    if (self->actor->ai->flags5D4 & 0x400) {
        self->speed.x = 0.0f;
        self->speed.y = 0.0f;
        self->speed.z = 0.0f;
        side = 0.0f;
        forward = 0.0f;
    }
    if (!FlyActor_IsPlayer_000AF083(self->actor) && FlyBrain_Fn_00083751(self->actor->brain, 0) &&
        (self->actor->ai->flags5D4 & 4) && ((FlyFightAICalls*)self->actor->ai->fightAI)->Fn_0005DF94(-1)) {
        side = 0.0f;
        forward = 0.0f;
    }
    Vec3 fwd;
    fwd.x = m.m[8];
    fwd.z = m.m[10];
    fwd.y = 0.0f;
    fwd.Normalize_00023E46();
    Vec3 right;
    right.x = m.m[0];
    right.z = m.m[2];
    right.y = 0.0f;
    right.Normalize_00023E46();
    f32 decel = 1.0f;
    f32 forwardMax = g_flyForwardMax;
    if (self->flags & 8)
        forwardMax = g_flyBoostScale * forwardMax;
    else if ((FlightGP()->flightFlags & 0x10000) && forward > 0.0f)
        forwardMax = 5.0f;
    Vec3 d;
    Vec3* op = (Vec3*)&other->actor->ai->placement.m[12];
    Vec3* sp = (Vec3*)&self->actor->ai->placement.m[12];
    d.x = op->x - sp->x;
    d.y = op->y - sp->y;
    d.z = op->z - sp->z;
    f32 dist = (f32)FlyVec3_Length_00019E36(&d);
    d.Normalize_00023E46();
    if (ai->m_680 == NULL && ai->m_684 == NULL && !(self->flags & 8) && g_flyMinDistance >= dist) {
        // Too close to the other: stop and stay g_flyMinDistance away.
        self->actor->moveFlags &= 0xFFDFFBFE;
        self->flags &= ~0x40u;
        if (self->speed.z > 0.0f)
            self->speed.z = 0.0f;
        if (forward >= 0.0f) {
            forward = 0.0f;
            Vec3* o = (Vec3*)&other->actor->ai->placement.m[12];
            f32 dy = d.y * g_flyMinDistance;
            f32 dx = d.x * g_flyMinDistance;
            f32 dz = d.z * g_flyMinDistance;
            f32 x = o->x - dx;
            f32 y = o->y - dy;
            f32 z = o->z - dz;
            Vec3* p = (Vec3*)&self->actor->ai->placement.m[12];
            p->x = x;
            p->y = y;
            p->z = z;
            FlyAI_ApplyPlacement_00070A4C(self->actor->ai);
        }
    }
    f32 sideMax = dist * 6.2831855f / (f32)g_flyOrbitFrames;
    if (FlightGP()->flightFlags & 0x10000)
        sideMax = g_flySideMaxNear;
    f32 forwardLimit = forwardMax;
    if (self == &FlightGP()->smith) {
        forwardLimit = forwardLimit * 0.6f;
        sideMax = sideMax * 0.6f;
    }
    if (limit != -1.0f) {
        if (0.0f - limit >= self->m_40) {
            if (0.0f > side)
                side = 0.0f;
            decel = 2.5f;
        } else if (self->m_40 >= limit) {
            if (side > 0.0f)
                side = 0.0f;
            decel = 2.5f;
        }
    }
    u32 flags = self->flags;
    if (flags & 4) {
        // Boosted: ease back into the normal range.
        if (self->speed.z >= 0.0f - forwardLimit && forwardLimit >= self->speed.z) {
            self->flags = flags & ~4u;
        } else {
            if (self->speed.z >= g_flyBoostScale * g_flyForwardMax)
                self->speed.z = g_flyBoostScale * g_flyForwardMax;
            f32 cap = g_flyBoostScale * g_flyForwardMax;
            if (0.0f - cap >= self->speed.z)
                self->speed.z = 0.0f - cap;
        }
    }
    // Forwards.
    f32 accel = g_flyForwardAccel;
    f32 brake = 0.0f;
    if ((FlightGP()->flightFlags & 0x10000) && forward > 0.0f && !(self->flags & 8))
        accel = 0.03f;
    if (forward != 0.0f) {
        u32 f = self->flags;
        if (forward > 0.0f) {
            self->flags = (f & ~0x80u) | 0x40;
            if (0.0f > self->speed.z)
                forwardMul = 2.5f;
        } else {
            f = (f & ~0x40u) | 0x80;
            self->flags = f;
            if (self->speed.z > 0.0f)
                forwardMul = 2.5f;
            else if (f & 8)
                brake = self->speed.z * g_flyBrakeScale;
        }
        self->speed.z = scale * accel * forwardMul * forward + self->speed.z + brake;
    } else {
        f32 v = self->speed.z;
        if (v != 0.0f) {
            if (v > 0.0f) {
                v = v - g_flyForwardDecel * decel;
                self->speed.z = v;
                if (0.0f >= v) {
                    self->flags &= ~0xC0u;
                    self->speed.z = 0.0f;
                }
            } else {
                v = g_flyForwardDecel * decel + self->speed.z;
                self->speed.z = v;
                if (v >= 0.0f) {
                    self->flags &= ~0xC0u;
                    self->speed.z = 0.0f;
                }
            }
        }
    }
    // Sideways.
    if (side != 0.0f) {
        u32 f = self->flags;
        if (0.0f > side) {
            self->flags = (f & ~0x100u) | 0x200;
            if (self->speed.x > 0.0f)
                sideMul = 2.5f;
            else if (0.0f - sideMax > self->speed.x)
                side = 0.0f;
        } else {
            self->flags = (f & ~0x200u) | 0x100;
            if (0.0f > self->speed.x)
                sideMul = 2.5f;
            else if (self->speed.x > sideMax)
                side = 0.0f;
        }
        self->speed.x = g_flySideAccel * side * scale * sideMul + self->speed.x;
    }
    if (side == 0.0f) {
        f32 v = self->speed.x;
        if (v != 0.0f) {
            if (v > 0.0f) {
                v = v - g_flySideDecel * decel;
                self->speed.x = v;
                if (0.0f >= v) {
                    self->flags &= ~0x300u;
                    self->speed.x = 0.0f;
                }
            } else {
                v = g_flySideDecel * decel + self->speed.x;
                self->speed.x = v;
                if (v >= 0.0f) {
                    self->flags &= ~0x300u;
                    self->speed.x = 0.0f;
                }
            }
        }
    }
    if (self->speed.x != 0.0f) {
        if (0.0f - sideMax > self->speed.x)
            self->speed.x = 0.0f - sideMax;
        if (self->speed.x > sideMax)
            self->speed.x = sideMax;
        f32 s = scale * self->speed.x;
        f32 dx = right.x * s;
        f32 dy = s * right.y;
        f32 dz = right.z * s;
        self->offset.x = self->offset.x + dx;
        self->offset.y = self->offset.y + dy;
        self->offset.z = dz + self->offset.z;
    }
    if (self->speed.z != 0.0f) {
        if (!(self->flags & 4)) {
            if (0.0f - forwardLimit > self->speed.z)
                self->speed.z = 0.0f - forwardLimit;
            if (self->speed.z > forwardLimit)
                self->speed.z = forwardLimit;
        }
        f32 s = scale * self->speed.z;
        f32 dx = fwd.x * s;
        f32 dy = s * fwd.y;
        f32 dz = fwd.z * s;
        f32 x = self->offset.x - dx;
        self->offset.y = self->offset.y - dy;
        self->offset.x = x;
        self->offset.z = self->offset.z - dz;
    }
    if (!(FlightGP()->flightFlags & 0x20000)) {
        // Keep inside the arena.
        Vec3* p = (Vec3*)&self->actor->ai->placement.m[12];
        Vec3* o = &FlightGP()->view.pos;
        Vec3 d2;
        d2.x = p->x - o->x;
        d2.y = p->y - o->y;
        d2.z = p->z - o->z;
        f32 len = (f32)FlyVec3_Length_00019E36(&d2);
        if ((x87)len > (x87)g_flyMaxRadius - (x87)margin) {
            d2.Normalize_00023E46();
            f32 over = len - (g_flyMaxRadius - margin);
            f32 dx = over * d2.x;
            f32 dy = d2.y * over;
            f32 dz = d2.z * over;
            self->offset.x = self->offset.x - dx;
            self->offset.y = self->offset.y - dy;
            self->offset.z = self->offset.z - dz;
            if (self->offset.y > 200.0f || -200.0f > self->offset.y)
                self->offset.y = 0.0f;
        }
        if ((FlightGP()->flightFlags & 0x10000) && FlyActor_IsPlayer_000AF083(self->actor)) {
            // Push the player out of the repel triggers.
            Vec3 pos;
            Vec3* v = &FlightGP()->view.pos;
            pos.y = self->offset.y + v->y;
            pos.z = self->offset.z + v->z;
            pos.x = self->offset.x + v->x;
            for (s32 i = 0; i < g_flyRepelCount; i++) {
                u8* trig = g_flyRepelTriggers[i];
                if (trig[0x31] & 2)
                    continue;
                Vec3 c;
                c.x = *(f32*)(trig + 0x38);
                c.z = *(f32*)(trig + 0x40);
                c.y = pos.y;
                Vec3 dir;
                dir.x = pos.x - c.x;
                dir.y = 0.0f;
                dir.z = pos.z - c.z;
                dir.Normalize_00023E46();
                f32 radius = *(f32*)(trig + 0x54);
                if (radius > FlyVec3_Distance_00011030(&c, &pos)) {
                    self->offset.x = dir.x * radius + c.x;
                    self->offset.y = dir.y * radius + pos.y;
                    self->offset.z = dir.z * radius + c.z;
                    if (self->flags & 8) {
                        // Boosting: slide along the trigger, away from Smith.
                        FlyActor* sm = FlightGP()->smith.actor;
                        Vec3 a;
                        a.x = pos.x - sm->pos.x;
                        Vec3 b;
                        b.x = c.x - sm->pos.x;
                        b.y = 0.0f;
                        b.z = c.z - sm->pos.z;
                        a.y = 0.0f;
                        a.z = pos.z - sm->pos.z;
                        a.Normalize_00023E46();
                        b.Normalize_00023E46();
                        x87 ax = Vec3_SignedAngleDegrees(&b, &a);
                        f32 angle = (f32)ax;
                        if (0.0 > ax)
                            angle = angle + 180.0f;
                        else
                            angle = angle - 180.0f;
                        Vec3 r = self->actor->right;
                        r.Normalize_00023E46();
                        if (angle >= 0.0f) {
                            f32 rx = r.x * 10.0f;
                            f32 ry = r.y * 10.0f;
                            f32 rz = r.z * 10.0f;
                            self->offset.x = self->offset.x + rx;
                            self->offset.y = ry + self->offset.y;
                            self->offset.z = rz + self->offset.z;
                        } else {
                            f32 rx = r.x * 10.0f;
                            f32 ry = r.y * 10.0f;
                            f32 rz = r.z * 10.0f;
                            self->offset.x = self->offset.x - rx;
                            self->offset.y = self->offset.y - ry;
                            self->offset.z = self->offset.z - rz;
                        }
                    }
                    Vec3* vp = &FlightGP()->view.pos;
                    self->offset.x = self->offset.x - vp->x;
                    self->offset.y = self->offset.y - vp->y;
                    self->offset.z = self->offset.z - vp->z;
                    return true;
                }
            }
        }
    } else if (self->offset.x >= 2615.0f) {
        // Third part: a corridor along x.
        self->flags &= ~0x200u;
        self->offset.x = 2615.0f;
        self->actor->moveFlags &= ~4u;
        self->actor->ai->flags5E0 &= ~4u;
    } else if (-2697.0f >= self->offset.x) {
        self->flags &= ~0x100u;
        self->offset.x = -2697.0f;
        self->actor->moveFlags &= ~8u;
        self->actor->ai->flags5E0 &= ~8u;
    }
    return true;
}

// ==== Smith's attacks (second part) ==========================================================
// Smith's attack patterns while the fight has flag 0x10000: after a pause he
// turns to face the player (animations 0x36CE-0x36D1), plays the next attack
// of a pattern of 2-3 (attack ids by difficulty, FlightFight_AttackId;
// animations 0x3556 ...), spawns lil' smiths at the end of a pattern (once
// gamepointers+0x470 reaches 4) and waits for them. Flag bits of Smith's
// record: 0x8000 turning, 0x10000 pattern running, 0x100000 last attack,
// 0x200000 lil' smiths spawned, 0x80000 stunned, 0x400000 short patterns.
// Fixture "attacks": Smith's record 0x40000100 (actor 0x4B000000, AI 0x4C000000),
// the player's 0x40100100 (0x4B100000, 0x4C100000); gamepointers 0x4A000000.
// The vector math runs for real; the lil' smith helpers and the attack-id
// mapping are stubbed.
// PON_FIXTURE attacks: poke=0x002EEC54:0x4A000000 poke=0x4A000004:{181|181|181|181|181|180}
// PON_FIXTURE attacks: poke=0x4A000000:{0|0|0|0|0|0|0x10} poke=0x002EEC5C:0x4D800000
// PON_FIXTURE attacks: poke=0x4D8002B0:{0x3F800000|0x3F800000|0x40000000|0x3E000000|0x40400000} poke=0x002EECA4:0x3F800000
// PON_FIXTURE attacks: poke=0x40000100:{0x4B000000|0x4B000000|0x4B000000|0x4B000000|0x4B000000|0}
// PON_FIXTURE attacks: poke=0x40100100:{0x4B100000|0x4B100000|0x4B100000|0x4B100000|0x4B100000|0}
// PON_FIXTURE attacks: poke=0x4B000178:{0x4C000000|0x4C000000|0x4C000000|0x4C000000|0x4C000000|0}
// PON_FIXTURE attacks: poke=0x4B100178:0x4C100000 poke=0x4A000144:0x4B100000 poke=0x4B10016C:0x4B900000
// PON_FIXTURE attacks: poke=0x4B000060:{0|0|0|0x3F19999A|0x3F800000} poke=0x4B000068:{0xBF800000|0xBF800000|0xBF800000|0x3F800000|0x3F4CCCCD|0}
// PON_FIXTURE attacks: poke=0x4B0000CC:{0|0x42C80000} poke=0x4B0000D4:{0|0xC2C80000}
// PON_FIXTURE attacks: poke=0x4B1000CC:{0|0|0|0x447A0000|0xC47A0000|0x43480000} poke=0x4B1000D4:{0x447A0000|0x447A0000|0x447A0000|0xC47A0000|0|0x43480000}
// PON_FIXTURE attacks: poke=0x40000104:{0x10000|0x10000|0x10000|0x10000|0x18000|0x18000|0|0x2000|0x80000|0x8000|0x110000|0x210000|0x400000|0x410000|0x800000|0x880000|0x10400}
// PON_FIXTURE attacks: poke=0x4A000458:{0|0|0|0|0|0|0x3F800000|0xBF800000} poke=0x4A00044C:{0x10000|0x10000|0x10000|0x10000|0x30000}
// PON_FIXTURE attacks: poke=0x4C0005D4:{0|0x800000|0x800000} poke=0x4C1005D4:{0|0|0|0|0x400}
// PON_FIXTURE attacks: poke=0x002F3ABC:{0|0|0x43158000|0x43158000|0x43480000} poke=0x4A000470:{0|4|5}
// PON_FIXTURE attacks: poke=0x002F3AC0:{0|0|0|0|0|0|0x3F800000|0x3F000000|0x41F00000}
// PON_FIXTURE attacks: poke=0x002F3AC4:{0|1|1} poke=0x002F3AC8:{0|1} poke=0x4C000260:{0|0|0x3F800000}
// PON_FIXTURE attacks: poke=0x002F3AAC:{0|0|0|0|0x3F000000|0x41F00000} poke=0x002F3AB0:{0|0|0x3F000000|0x41F00000}
// PON_FIXTURE attacks: poke=0x4A000474:{-1|0|0|1|1|2} poke=0x4A00046C:{0|1|1|1|2|3}
// PON_FIXTURE attacks: poke=0x4A000460:{0|1|2|3|4|5|5|5|6|6|6|7} poke=0x4A000464:{0|1|2|3|4|5|6|6|6|6|-1} poke=0x4A000468:{0|3|5|6|6|9}
// PON_FIXTURE attacks: poke=0x002EF598:{0|1|2|0|1|2|3}
// PON_FIXTURE attacks: stub=0x00062A1A:{0|1} stub=0x000629C6:{0|1} stub=0x00062B2B:{0|1|2|3|4|5|6}
// PON_FIXTURE attacks: stub=0x001F9A11:{0|49|50|99|1|2|3|4|5|6|7|11}
// PON_FIXTURE attacks: execute=0x00019E36,0x001F91A8,0x00023E46,0x00112D8F,0x00023F1D,0x001F9E64,0x000832F9
// PON_TEST: args=0x40000100,0x40100100 ret=void seeds=3072 use=attacks
PON_FUNC(0x00064003) void FlightFight_SmithAttacks(FlightActor* self, FlightActor* other) {
    if (FlightGP()->clock <= 180)
        return;
    if (FlightGP()->flags & 0x10)
        return;
    f32 scale = FlightFrameScale();
    if (self->actor == NULL || other->actor == NULL)
        return;
    FlyActorAI* ai = self->actor->ai;
    s32 difficulty = g_flyDifficulty_002EF598;
    if (ai == NULL)
        return;
    FlightFight_UpdateLilSmiths(other->actor);
    Vec3 fwd;
    fwd.x = self->actor->dir.x;
    fwd.y = self->actor->dir.y;
    fwd.z = self->actor->dir.z;
    Vec3 to;
    to.z = other->actor->pos.z - self->actor->pos.z;
    to.x = other->actor->pos.x - self->actor->pos.x;
    u8 turned = 0;
    fwd.y = 0.0f;
    to.y = 0.0f;
    fwd.Normalize_00023E46();
    to.Normalize_00023E46();
    x87 ax = Vec3_SignedAngleDegrees(&fwd, &to);
    f32 angle = (f32)ax;
    if (0.0 > ax)
        angle = angle + 180.0f;
    else
        angle = angle - 180.0f;
    FlyBrain* brain = FlightGP()->playerActor->brain;
    f32 pause = (f32)(FlyStat_00021E6B(brain, 0x13) * (x87)g_flyAttackPauseScale);
    f32 delay = (f32)(FlyStat_00021E6B(brain, 0x14) * (x87)g_flyAttackDelayScale);
    if (self->flags & 0x2000) {
        self->flags &= 0xFFE6DFFF;
        FlightGP()->attackTimer = pause;
    }
    if (FlightGP()->attackTimer > 0.0f) {
        // Stunned (hypothesis: the player hit him).
        self->flags &= ~0x4000u;
        if (!(self->flags & 0x80000)) {
            if (!(self->actor->ai->flags5D4 & 0x800000))
                return;
            FlightFight_ResetAttacks();
            FlightGP()->attackTimer = pause;
            self->flags |= 0x80000;
            u32 f = self->flags;
            if (f & 0x800000) {
                self->flags = f & ~0x2000000u;
                FlyAI_SetAction_0008016C(self->actor->ai, 0x3557, -1, 1, 0);
                FlightGP()->attackTimer = FlightGP()->attackTimer + pause;
            } else {
                self->flags = f & ~0x2000000u;
                FlightFight_PlaySound(0x54C);
                FlyAI_SetAction_0008016C(self->actor->ai, 0x3557, -1, 1, 0);
            }
            FlyAI_Fn_00080A50(self->actor->ai);
        }
        FlightGP()->attackTimer = FlightGP()->attackTimer - scale;
        return;
    }
    u32 flags = self->flags;
    if (flags & 0x80000) {
        if (FlightGP()->flightFlags & 0x20000)
            self->flags = flags | 0x2000000;
        self->flags &= ~0x4000u;
        FlightGP()->attackTimer = 0.0f;
        self->actor->moveFlags |= 3;
        if (ai->flags5D4 & 0x800000)
            FlightFight_ResetAttacks();
        return;
    }
    if (other->actor->ai->flags5D4 & 0x400) {
        FlightFight_ResetAttacks();
        g_flyAttackDelay =
            (f32)(FlyStat_00021E6B(FlightGP()->playerActor->brain, 0x15) * (x87)g_flyStunDelayScale);
        return;
    }
    if (flags & 0x8000) {
        g_flyAttackTurnTime = scale + g_flyAttackTurnTime;
        if (g_flyAttackTurnTime >= 150.0f) {
            g_flyAttackDelay = 0.0f;
            self->flags &= ~0x8000u;
            turned = 1;
            g_flyAttackTurnTime = 0.0f;
        }
    } else if (angle > g_flyFacingAngle || 0.0f - g_flyFacingAngle > angle) {
        if (ai->flags5D4 & 0x800000) {
            if (angle > g_flyFacingAngle) {
                FlyAI_SetAction_0008016C(self->actor->ai, angle > 140.0f ? 0x36D1 : 0x36CF, -1, 1, 0);
            } else if (0.0f - g_flyFacingAngle > angle) {
                FlyAI_SetAction_0008016C(self->actor->ai, -140.0f > angle ? 0x36D0 : 0x36CE, -1, 1, 0);
            }
            self->flags |= 0x8000;
            FlyAI_Fn_00080A50(self->actor->ai);
            return;
        }
    } else {
        g_flyAttackTurnTime = 0.0f;
        self->flags &= ~0x8000u;
    }
    if ((self->flags & 0x10000) && FlightGP()->m_470 >= 4 && FlightFight_AnyLilSmithActive() &&
        !FlightFight_AnyLilSmithLinked()) {
        g_flyAttackDelay = g_flyLilSmithDelay;
        return;
    }
    if (g_flyAttackDelay > 0.0f) {
        g_flyAttackDelay = g_flyAttackDelay - scale;
        if (g_flyAttackDelay <= 0.0f)
            g_flyAttackDelay = 0.0f;
        return;
    }
    if (FlightGP()->flightFlags & 0x20000) {
        if (g_flyAC4 == 0) {
            other->speed.x = 0.0f;
            other->speed.y = 0.0f;
            other->speed.z = 0.0f;
            g_flyAC4 = 1;
            self->flags &= ~0x4000u;
            g_flyAttackDelay = 60.0f;
            return;
        }
        if (g_flyAC8 == 0) {
            g_flyAC8 = 1;
            self->flags |= 0x4000;
        }
        return;
    }
    g_flyAC4 = 0;
    g_flyAC8 = 0;
    if ((self->flags & 0x200000) && ai->m_260 == 0.0f)
        self->flags &= ~0x200000u;
    if ((self->flags & 0x100000) && ai->m_260 != 0.0f) {
        // The last attack of the pattern hit: lil' smiths.
        FlyActor* oa = other->actor;
        if (!(oa->ai->flags5D4 & 0x400)) {
            if (FlightGP()->m_470 >= 4)
                FlightFight_SpawnLilSmiths(self->actor, oa, FlightGP()->attacks[FlightGP()->attackCount - 1]);
            FlightGP()->attackTimer = pause;
        }
        self->flags &= ~0x110000u;
        return;
    }
    if (ai->flags5D4 & 0x800000) {
        u32 f = self->flags;
        if (!(f & 0x10000)) {
            self->flags = f & 0xFFE6DFFF;
        } else {
            if (g_flyIntroTime > 0.0f) {
                g_flyIntroTime = g_flyIntroTime - scale;
                if (g_flyIntroTime <= 0.0f)
                    g_flyIntroTime = 0.0f;
                return;
            }
            // The next attack.
            FlightGP()->attackIndex++;
            FlightGamePointers* gp = FlightGP();
            if (gp->attackCount == gp->attackIndex + 1)
                self->flags |= 0x100000;
            s32 attack = gp->attacks[gp->attackIndex];
            if (attack == 6 && (angle > 30.0f || -30.0f > angle)) {
                // Original quirk: picks the index of the first entry that is
                // not an attack id 0-5 (none in practice: attack stays 6).
                s32 count = gp->attackCount;
                for (s32 i = 0; i < count; i++) {
                    s32 k = 0;
                    while (k != gp->attacks[i]) {
                        k++;
                        if (k >= 6) {
                            attack = i;
                            goto play;
                        }
                    }
                }
            }
        play:
            switch (attack) {
            case 0: FlyAI_SetAction_0008016C(self->actor->ai, 0x3556, -1, 1, 0); break;
            case 1: FlyAI_SetAction_0008016C(self->actor->ai, 0x3C76, -1, 1, 0); break;
            case 2: FlyAI_SetAction_0008016C(self->actor->ai, 0x3438, -1, 1, 0); break;
            case 3: FlyAI_SetAction_0008016C(self->actor->ai, 0x36C0, -1, 1, 0); break;
            case 4: FlyAI_SetAction_0008016C(self->actor->ai, 0x3C77, -1, 1, 0); break;
            case 5: FlyAI_SetAction_0008016C(self->actor->ai, 0x36B7, -1, 1, 0); break;
            case 6: FlyAI_SetAction_0008016C(self->actor->ai, 0x3554, -1, 1, 0); break;
            }
            FlyAI_SetAction_0008016C(self->actor->ai, 0x4162, -1, 0, 0);
            FlightFight_PlaySound(0x54D);
            self->actor->ai->m_260 = 0.0f;
            FlyAI_Fn_00080A50(self->actor->ai);
            g_flyB0 = g_flyB18;
            return;
        }
    } else if (self->flags & 0x10000) {
        if (!(self->flags & 0x200000) && ai->m_260 != 0.0f) {
            // An attack hit: lil' smiths.
            g_flyAttackDelay = delay;
            FlyActor* oa = other->actor;
            if (!(oa->ai->flags5D4 & 0x400) && FlightGP()->m_470 >= 4)
                FlightFight_SpawnLilSmiths(self->actor, oa, FlightGP()->attacks[FlightGP()->attackIndex]);
            self->flags |= 0x200000;
        }
        g_flyIntroTime = g_flyB14;
        if (g_flyB0 > 0.0f) {
            g_flyB0 = g_flyB0 - scale;
            if (g_flyB0 <= 0.0f)
                FlyAI_SetAction_0008016C(self->actor->ai, 0x4161, -1, 0, 0);
        }
    }
    // Choose the next pattern.
    if (self->flags & 0x10000)
        return;
    FlightGP()->attackCount = 0;
    FlightGP()->attackIndex = -1;
    if (turned || (50.0f > angle && angle > -50.0f)) {
        self->flags &= ~0x8000u;
        s32 r = rand() % 100;
        FlightGP()->attackCount = (r >= 50) + 2;
        if ((self->flags & 0x400000) && FlightGP()->attackCount > 2)
            FlightGP()->attackCount = 2;
    }
    s32 n = -1;
    switch (difficulty) {
    case 0: n = (~(self->flags >> 21) & 2) | 1; break;
    case 1: n = (self->flags & 0x400000) ? 2 : 5; break;
    case 2: n = (~(self->flags >> 20) & 4) | 3; break;
    }
    if (FlightGP()->attackCount == 0)
        return;
    memset(FlightGP()->attacks, 0, sizeof(FlightGP()->attacks));
    for (s32 i = 0; i < FlightGP()->attackCount; i++) {
        if (self->flags & 0x400000) {
            // A fixed sequence.
            if (difficulty == 0) {
                FlightGP()->attacks[i] = 0;
            } else if (i == 0) {
                s32 k = rand() % n;
                FlightGP()->attacks[0] = FlightFight_AttackId(k >= n ? n - 1 : k);
            } else {
                FlightGP()->attacks[i] = FlightGP()->attacks[i - 1] + 1;
                s32* a = &FlightGP()->attacks[i];
                if (*a >= n)
                    *a -= n;
            }
        } else {
            // Different random attacks.
            s32 id;
        again:
            {
                s32 k = rand() % n;
                id = FlightFight_AttackId(k >= n ? n - 1 : k);
                FlightGamePointers* gp = FlightGP();
                for (s32 j = 0; j < i; j++) {
                    if (gp->attacks[j] == id)
                        goto again;
                }
            }
            FlightGP()->attacks[i] = id;
        }
    }
    self->flags |= 0x10000;
}

// ==== the player's update ====================================================================
// Turns the AI towards a point with an angle offset (thiscall; nothing happens
// while the AI is linked).
void __thiscall FlyAI_TurnTowards_0006D9F5(FlyActorAI* ai, const Vec3* point, f32 offset, s32 a3, s32 a4, f32 a5);
PON_REF(0x0006D9F5, &FlyAI_TurnTowards_0006D9F5);
// Puts the actor at a position (cdecl; gameRimExeAI: Actor_SetPosition).
void FlyActor_SetPosition_000AC5DF(FlyActor* actor, const Vec3* pos, s32 a3, s32 a4, s32 a5);
PON_REF(0x000AC5DF, &FlyActor_SetPosition_000AC5DF);

// The player's flight update (called by FlightFight_Update for the player's
// AI): the first update places the player relative to the origin and sets the
// movement tunables for the part of the fight; then the pad steers (axes
// 0x12/0x10 forwards, 0x11/0x13 sideways), FlightFight_Move moves, the
// offset follows what the animation moved, the height eases back, and the
// AI's flight position is set from the origin. Every g_flyTieUpInterval
// updates without an attack Smith is told to start a tie-up (flag 0x8000);
// during a tie-up the presses are counted against a stat-dependent number.
// Returns false on the first update.
// Fixture "player": the player's record 0x40000100 (actor 0x4B000000, AI
// 0x4C000000, linked AI 0x4C200000), Smith's 0x40100100 (0x4B100000,
// 0x4C100000), the origin 0x40200100; gamepointers 0x4A000000. The movement
// itself (FlightFight_Move) and the other helpers of this file are stubbed;
// lengths and distances run for real.
// PON_FIXTURE player: poke=0x002EEC54:0x4A000000 poke=0x4A000144:0x4B000000 poke=0x4B00016C:0x4B800000
// PON_FIXTURE player: poke=0x4A000570:0x4B100000 poke=0x002EEC5C:0x4D800000 poke=0x4D8002AC:0x4D900000
// PON_FIXTURE player: poke=0x4A00044C:{0|0|0|0x10000|0x10000|0x30000|0x30000|0x40000|0x80000|0x100000|0x50000|0x90000|0x110000}
// PON_FIXTURE player: poke=0x40000100:0x4B000000 poke=0x40100100:{0x4B100000|0x4B100000|0x4B100000|0}
// PON_FIXTURE player: poke=0x4B000178:0x4C000000 poke=0x4B100178:0x4C100000 poke=0x4C100864:0x4C800000
// PON_FIXTURE player: poke=0x40000104:{0|0x1000|0x1000|0x1000|0x1001|0x1001|0x1008|0x9001008|0x1001000|0x8000008}
// PON_FIXTURE player: poke=0x40100104:{0|0|0x80000|0x80000|0x400|1}
// PON_FIXTURE player: poke=0x4C00026C:{0|0|0x40400000|0x40A00000|0x41000000} poke=0x4C000260:{0|0|0x3F800000}
// PON_FIXTURE player: poke=0x4C000680:{0|0|1} poke=0x4C000684:{0|0x4C200000|0x4C200000} poke=0x4C0005D4:{0|0|0x400}
// PON_FIXTURE player: poke=0x4C0006D4:0x4C500000 poke=0x4C2006D4:0x4C600000
// PON_FIXTURE player: poke=0x002CFB2C:{0|0|899|900|2000}
// PON_FIXTURE player: poke=0x4B0000A0:{0|0|0x200000|0x4004|0x4008|1|0x400000}
// PON_FIXTURE player: poke=0x40000108:{0|0x44FA0000|0xC4BB8000|0x43480000|0x45250000} poke=0x4000010C:{0|0x41200000|0xC1200000|0x3E800000}
// PON_FIXTURE player: poke=0x40000110:{0|0x44960000|0xC3480000} poke=0x40000114:{0|0x40A00000|0xC0A00000}
// PON_FIXTURE player: poke=0x4000011C:{0|0x41F00000|0x42C80000} poke=0x40000124:{0|0x42C80000|0xC2C80000}
// PON_FIXTURE player: poke=0x4000012C:{0|0x41200000} poke=0x40000130:{0|0x40000000} poke=0x40000134:{0|0xC1200000}
// PON_FIXTURE player: poke=0x4C000214:{0|0x41A00000|0x44FA0000} poke=0x4C000218:{0|0x41000000} poke=0x4C00021C:{0|0xC1A00000|0xC4BB8000}
// PON_FIXTURE player: poke=0x4C000070:{0|0x45250000|0xC5290000|0x43480000} poke=0x4C100070:{0|0x43480000}
// PON_FIXTURE player: poke=0x4C100074:{0|0x42480000} poke=0x4C100078:{0|0x44160000}
// PON_FIXTURE player: poke=0x40200100:{0|0x42C80000} poke=0x40200104:{0|0x41200000} poke=0x40200108:{0|0xC3480000}
// PON_FIXTURE player: poke=0x4B0000CC:{0|0x44FA0000|0x42F6E979} poke=0x4B0000D0:{0|0x43480000} poke=0x4B0000D4:{0|0x447A0000|0xC4D2F1A9}
// PON_FIXTURE player: poke=0x4B1000CC:{0|0x44FA0000|0x45DAC000} poke=0x4B1000D4:{0|0x447A0000}
// PON_FIXTURE player: poke=0x4C200218:{0|0x41200000} poke=0x4A000450:{0|1|5} poke=0x4A000454:{0|3|4|5|10|100|1000}
// PON_FIXTURE player: poke=0x002F3A58:{0|3} poke=0x00310188:0x4E400000
// PON_FIXTURE player: stub=0x0006329C:{0|1} stub=0x00054C97:{0|0x4E000000}
// PON_FIXTURE player: execute=0x00019E36,0x001F91A8,0x00011030
// Dead: 0x00065D2D-0x00065D32 clears flag 0x8000000 when it is set, but the
// flags were and-ed with 0xF7FFFFE7 (clearing it) earlier in the same update
// and nothing sets it again on that path.
// PON_TEST: args=0x40000100,0x40100100,0x40200100,ptr ret=bool seeds=3072 use=player
// PON_TEST: deref=0x0006D9F5:0:12 deref=0x000AC5DF:1:12 dead=0x00065D2D-0x00065D32
PON_FUNC(0x000657D8) bool FlightFight_UpdatePlayer(FlightActor* self, FlightActor* other, FlightView* view,
                                                   CFlightCam* cam) {
    FlyActor* actor = self->actor;
    f32 v = actor->ai->m_26C;
    if (v == 0.0f) {
        self->flags &= ~0x1000000u;
    } else if (v >= 3.0f && 7.0f >= v && !(self->flags & 0x1000000)) {
        self->flags |= 0x1000000;
        u32 ff = FlightGP()->flightFlags;
        if (!(ff & 0x10000)) {
            FlyActorAI* ai = actor->ai;
            if (ai->m_680 != NULL || ai->m_684 != NULL)
                FlightFight_RippleAtPlayer();
        } else if (!(ff & 0x20000)) {
            if (FlightFight_LilSmithWithin(500.0f))
                FlightFight_RippleAtPlayer();
        }
    }
    g_flyTieUpCounter++;
    Vec3 target;
    if (other->actor != NULL)
        target = *(Vec3*)&other->actor->ai->placement.m[12];
    else
        target = view->pos;
    if (!(self->flags & 0x1000)) {
        // First update.
        self->actor->flags88 |= 0x20;
        self->lastPos = self->actor->ai->flightPos;
        self->flags |= 0x1000;
        Vec3* fp = &self->actor->ai->flightPos;
        f32 x = fp->x - view->pos.x;
        f32 y = fp->y - view->pos.y;
        f32 z = fp->z - view->pos.z;
        self->offset.y = y;
        self->offset.x = x;
        self->offset.z = z;
        self->offset.y = 0.0f;
        g_flyForwardDecel = 0.15f;
        g_flyBoostScale = 4.0f;
        g_flyUnusedAB8 = 18.0f;
        g_flyUnusedABC = 5.0f;
        g_flyForwardAccel = 0.3f;
        g_flySideAccel = 0.3f;
        g_flyMaxRadius = 1900.0f;
        g_flySideDecel = 0.1f;
        g_flyMinDistance = 160.0f;
        g_flyForwardMax = 20.0f;
        g_flyOrbitFrames = 150;
        g_flyUnusedAD8 = 60;
        g_flyTieUpLengthScale = 120.0f;
        g_flyTieUpPressScale = 20.0f;
        if (FlightGP()->flightFlags & 0x10000) {
            memset(&g_flyRepelCount, 0, 0x54);
            FlightFight_FindRepelTriggers();
            FlightGP()->attackTimer = 0.0f;
            FlightGP()->m_45C = 0;
            memset(FlightGP()->attacks, 0, sizeof(FlightGP()->attacks));
            FlightGP()->attackCount = 0;
            FlightGP()->m_470 = 0;
            g_flyForwardAccel = 0.3f;
            g_flyForwardDecel = 0.2f;
            g_flySideAccel = 0.6f;
            g_flySideDecel = 0.5f;
            g_flyForwardMax = 40.0f;
            g_flyBoostScale = 2.0f;
            g_flyUnusedAB8 = 20.0f;
            g_flyUnusedABC = 5.0f;
            g_flyMaxRadius = 6000.0f;
            g_flyMinDistance = 4000.0f;
            g_flyTieUpLengthScale = 1800.0f;
            g_flyOrbitFrames = 60;
            g_flyUnusedAD8 = 60;
            g_flyTieUpPressScale = 15.0f;
        }
        f32 len = (f32)FlyVec3_Length_00019E36(&self->offset);
        if (len >= g_flyMaxRadius || g_flyMinDistance >= len) {
            if (FlightGP()->flightFlags & 0x10000) {
                self->offset.x = 0.0f;
                self->offset.z = -6000.0f;
            } else {
                self->offset.x = -800.0f;
                self->offset.z = 10.0f;
            }
        }
        self->startOffset = self->offset;
        return false;
    }
    FlyActorAI* ai = self->actor->ai;
    if (ai->m_26C == 0.0f && ai->m_260 == 0.0f && g_flyTieUpCounter >= g_flyTieUpInterval) {
        // Time for a tie-up.
        FlightGP()->flightFlags |= 0x8000;
        other->state = 0;
        other->actor->m_0B8 = 0;
        other->actor->m_0BC = 0;
        ((FlyFightAICalls*)other->actor->ai->fightAI)->Fn_0005C200(1);
        g_flyTieUpCounter = 0;
    }
    self->flags &= 0xF7FFFFE7;
    f32 forward = (f32)-g_flyPad_00310188->Axis_0003AF61(0x12, 0x10);
    if (FlightGP()->flightFlags & 0x20000)
        forward = 0.0f;
    f32 side = (f32)g_flyPad_00310188->Axis_0003AF61(0x11, 0x13);
    FlyActor* a = self->actor;
    if (a->moveFlags & 0x200000)
        self->flags |= 8;
    u32 f = self->flags;
    if (f & 8) {
        // Stunned.
        forward = 0.0f;
        side = 0.0f;
        if ((FlightGP()->flightFlags & 0x20000) && !(other->flags & 0x80000)) {
            a->moveFlags &= 0xFFDFFBFF;
            self->actor->ai->flags5E0 &= 0xFFDFFBFF;
        }
        if (self->actor->ai->m_26C == 0.0f) {
            self->flags |= 0x8000000;
            if (!(FlightGP()->flightFlags & 0x20000)) {
                forward = 3.0f;
                if (g_flyStunSpeed >= self->speed.z)
                    self->speed.z = g_flyStunSpeed;
            } else if (other->flags & 0x80000) {
                other->flags |= 0x40000;
            }
        } else if (self->flags & 0x8000000) {
            self->flags &= ~0x8000000u;
        }
    } else {
        self->m_44 = 0;
        self->flags = f | 4;
    }
    // Walls of the arena (flags set by RIM, hypothesis).
    if (FlightGP()->flightFlags & 0x40000) {
        u32* mf = &self->actor->moveFlags;
        if ((*mf & 4) && (*mf & 0x4000)) {
            *mf &= ~0x4000u;
            self->actor->ai->flags5E0 &= ~0x4000u;
        }
        self->actor->moveFlags &= ~4u;
        self->actor->ai->flags5E0 &= ~4u;
        if (0.0f > self->speed.x)
            self->speed.x = 0.0f;
        if (0.0f > side)
            side = 0.0f;
    }
    if (FlightGP()->flightFlags & 0x80000) {
        u32* mf = &self->actor->moveFlags;
        if ((*mf & 8) && (*mf & 0x4000)) {
            *mf &= ~0x4000u;
            self->actor->ai->flags5E0 &= ~0x4000u;
        }
        self->actor->moveFlags &= ~8u;
        self->actor->ai->flags5E0 &= ~8u;
        if (self->speed.x > 0.0f)
            self->speed.x = 0.0f;
        if (side > 0.0f)
            side = 0.0f;
    }
    if (FlightGP()->flightFlags & 0x100000) {
        self->actor->moveFlags &= ~1u;
        self->actor->ai->flags5E0 &= ~1u;
        if (forward > 0.0f)
            forward = 0.0f;
    }
    u32 ff = FlightGP()->flightFlags;
    if (ff & 0x10000) {
        u32 mask = (ff & 0x20000) ? 0xFFFEF7FC : 0xFFFEFFFF;
        self->actor->moveFlags &= mask;
        self->actor->ai->flags5E0 &= mask;
    }
    FlightFight_Move(side, forward, self, other, -1.0f);
    // Follow what the animation moved.
    Vec3* fp = &self->actor->ai->flightPos;
    f32 ox = self->offset.x;
    f32 dx = fp->x - self->lastPos.x;
    f32 dy = fp->y - self->lastPos.y;
    f32 dz = fp->z - self->lastPos.z;
    self->offset.y = dy + self->offset.y;
    self->offset.z = dz + self->offset.z;
    self->offset.x = ox + dx;
    f32 lift = 0.0f;
    if (!(FlightGP()->flightFlags & 0x10000)) {
        if (self->offset.y > 0.0f) {
            f32 y = self->offset.y - 0.5f;
            self->offset.y = y;
            if (0.0f >= y)
                self->offset.y = 0.0f;
        } else if (0.0f > self->offset.y) {
            f32 y = self->offset.y + 0.5f;
            self->offset.y = y;
            if (y >= 0.0f)
                self->offset.y = 0.0f;
        }
    } else {
        f32 y = self->offset.y;
        if (y > self->startOffset.y) {
            lift = -20.0f;
            y = y - 20.0f;
            self->offset.y = y;
            if (self->startOffset.y > y)
                self->offset.y = self->startOffset.y;
        } else if (self->startOffset.y > self->offset.y) {
            lift = 20.0f;
            y = self->offset.y + 20.0f;
            self->offset.y = y;
            if (y > self->startOffset.y)
                self->offset.y = self->startOffset.y;
        }
    }
    Vec3 off = self->offset;
    ff = FlightGP()->flightFlags;
    if ((ff & 0x10000) && !(ff & 0x20000)) {
        // Close to Smith the player rises.
        Vec3 sp;
        sp.x = FlightGP()->smith.actor->pos.x;
        sp.z = FlightGP()->smith.actor->pos.z;
        sp.y = self->actor->pos.y;
        f32 t = (f32)(5000.0 - FlyVec3_Distance_00011030(&self->actor->pos, &sp));
        if (t > 0.0f)
            off.y = t * 2000.0f * 0.0002f + off.y;
    }
    ai = self->actor->ai;
    ai->flightPos.x = off.x + view->pos.x;
    ai->flightPos.y = view->pos.y + off.y;
    ai->flightPos.z = view->pos.z + off.z;
    ai = self->actor->ai;
    *(Vec3*)&ai->placement.m[12] = ai->flightPos;
    if (!(self->actor->ai->flags5D4 & 0x400) && !(other->flags & 0x400) && !(other->flags & 1))
        FlyAI_TurnTowards_0006D9F5(self->actor->ai, &target, 0.0f, 0, 0, 0.0f);
    FlyAI_ApplyPlacement_00070A4C(self->actor->ai);
    ff = FlightGP()->flightFlags;
    if ((ff & 0x10000) && (ff & 0x20000)) {
        // Third part: the ends of the corridor.
        FlyActor* sa = self->actor;
        FlyActorAI* sai = sa->ai;
        if (sai->m_680 == NULL && sai->m_684 == NULL) {
            Vec3 p = *(Vec3*)&sai->placement.m[12];
            f32 x;
            bool clamp = true;
            if (p.x >= 2615.0f)
                x = 2615.0f;
            else if (-2697.0f >= p.x)
                x = -2697.0f;
            else
                clamp = false;
            if (clamp) {
                self->offset.x = x;
                p.x = x;
                FlyActor_SetPosition_000AC5DF(sa, &p, 1, 0, 0);
            }
        }
    }
    self->lastPos = self->actor->ai->flightPos;
    if (!(self->flags & 1))
        return true;
    // A tie-up.
    FlightFight_CountTieUpPress();
    FlightGamePointers* gp = FlightGP();
    s32 needed = (s32)(FlyStat_00021E6B(gp->playerActor->brain, 0x11) * (x87)g_flyTieUpPressScale);
    if (gp->flightFlags & 0x10000) {
        FlyActorAI* sai = self->actor->ai;
        if (sai->m_684 == NULL)
            return true;
        sai->m_684->flightPos.y = sai->m_684->flightPos.y + lift;
        FlyActorAI* oai = self->actor->ai->m_684;
        *(Vec3*)&oai->placement.m[12] = oai->flightPos;
        FlyAI_ApplyPlacement_00070A4C(self->actor->ai->m_684);
        if (FlightGP()->flightFlags & 0x20000)
            needed += 5;
        if (FlightGP()->tieUpPresses >= needed) {
            self->actor->ai->anim->flags |= 0x10;
            self->actor->ai->m_684->anim->flags |= 0x10;
            FlightGP()->tieUpTimer = 0;
            FlightGP()->tieUpPresses = 0;
            FlightGP()->flightFlags |= 0x800;
        }
        return true;
    }
    gp->tieUpTimer--;
    if (FlightGP()->tieUpPresses >= needed) {
        FlyActorAI* sai = self->actor->ai;
        if (sai->m_684 != NULL)
            sai->m_684->anim->flags |= 0x10;
        else
            sai->anim->flags |= 8;
        FlightGP()->flightFlags |= 0x2000;
    } else {
        if (FlightGP()->tieUpTimer > 0)
            return true;
        FlyActorAI* sai = self->actor->ai;
        if (sai->m_684 != NULL)
            sai->m_684->anim->flags |= 8;
        else
            sai->anim->flags |= 0x10;
        FlightGP()->flightFlags |= 0x1000;
    }
    FlightGP()->tieUpTimer = 0;
    FlightGP()->tieUpPresses = 0;
    FlightGP()->flightFlags |= 0x800;
    FlightGP()->playerActor->brain->m_B1 |= 0x80;
    CBaseCamera* c = g_flyViewport_002EEC5C->camera.blender->FindCamera(10, false, 20.0f);
    if (c != NULL)
        ((CFlightCam*)c)->m_C0 = 0;
    return true;
}

// ==== Smith's update =========================================================================
// Fires (1) or stops (0) a level sound object (gameRimExeSound.cpp's name).
BOOL FlySoundObj_Fire_000C0B2C(void* obj, s32 on);
PON_REF(0x000C0B2C, &FlySoundObj_Fire_000C0B2C);

// debugsettings+0xB4: Smith's AI is off while set (hypothesis; not named in GamePointers.h).
static inline s32 FlightSmithAIOff() {
    return *(const s32*)((const u8*)g_debugSettings + 0xB4);
}

// Smith's flight update (called by FlightFight_Update for Smith's AI), after
// the player's first update: the first call places him; then the level's
// sound objects (RIM slots gamepointers+0x5C4) follow his AI flag 0x800000,
// his AI picks moves (FlightFight_SmithDecide, or FlightFight_SmithAttacks in
// the second part), the move requests on his actor (+0xA0) become steering
// input, and he flies like the player (FlightFight_Move) and faces the
// player. Original quirk: the chase speed-up compares the distance band
// index (0-2), as a float, with g_flyFarDistance (1060), so it never applies.
// Returns false until both have been placed.
// Fixture "smith": the player's record 0x40000100 (actor 0x4B000000, AI
// 0x4C000000), Smith's 0x40100100 (0x4B100000, 0x4C100000, animation
// 0x4C500000), the origin 0x40200100; gamepointers 0x4A000000 (its own Smith
// record 0x4A000570 only supplies flags). Helpers of this file are stubbed.
// PON_FIXTURE smith: poke=0x002EEC54:0x4A000000 poke=0x002EF594:0x4E800000 poke=0x4E8000B4:{0|0|0|1}
// PON_FIXTURE smith: poke=0x4A00044C:{0|0|0|0x10000|0x10000|0x30000|0x410000|0x410000}
// PON_FIXTURE smith: poke=0x4A000574:{0|0x10000|0x210000|0x200000}
// PON_FIXTURE smith: poke=0x40000100:0x4B000000 poke=0x40100100:0x4B100000 poke=0x4B000178:0x4C000000
// PON_FIXTURE smith: poke=0x4B100178:0x4C100000 poke=0x40000104:{0|0x1000|0x1000|0x1000|0x1001}
// PON_FIXTURE smith: poke=0x40100104:{0|0x1000|0x1000|0x1000|0x1000|0x9000000|0x1400|0x1001|0x8001000}
// PON_FIXTURE smith: poke=0x4C0005D4:{0|0|0x800000} poke=0x4C1005D4:{0|0|0x800000|0x400}
// PON_FIXTURE smith: poke=0x4A0005C4:{0|0x4D000000} poke=0x4A0005C8:{0|0x4D000100} poke=0x4A0005CC:{0x4D000200|0}
// PON_FIXTURE smith: poke=0x4A0005D0:{0|1|2}
// PON_FIXTURE smith: poke=0x002F3AB8:{0|0|90|200|300} poke=0x4010014C:{0|1|2|1060}
// PON_FIXTURE smith: poke=0x4B1000A0:{0|1|2|4|8|5|0xA|0x200000}
// PON_FIXTURE smith: poke=0x4C10026C:{0|0x3F800000} poke=0x4010011C:{0|0x41F00000|0x42C80000}
// PON_FIXTURE smith: poke=0x4C1006D4:{0|0x4C500000|0x4C500000} poke=0x4C500034:0x4C500100
// PON_FIXTURE smith: poke=0x4C500100:{0|0x35540000|0x36CD0000|0x36CE0000|0x36D10000|0x36D20000|0x80010000}
// PON_FIXTURE smith: poke=0x40100108:{0|0x44FA0000|0x45250000} poke=0x4010010C:{0|0x41200000|0xC1200000|0x3E800000}
// PON_FIXTURE smith: poke=0x40100110:{0|0xC4BB8000|0x43480000}
// PON_FIXTURE smith: poke=0x4010012C:{0|0x41200000} poke=0x40100130:{0|0x40000000} poke=0x40100134:{0|0xC1200000}
// PON_FIXTURE smith: poke=0x4C100214:{0|0x41A00000|0x44FA0000} poke=0x4C100218:{0|0x41000000} poke=0x4C10021C:{0|0xC1A00000|0x45000000}
// PON_FIXTURE smith: poke=0x4C000070:{0|0x43480000} poke=0x4C000074:{0|0x42480000} poke=0x4C000078:{0|0x44160000}
// PON_FIXTURE smith: poke=0x40200100:{0|0x42C80000} poke=0x40200104:{0|0x41200000} poke=0x40200108:{0|0xC3480000}
// PON_FIXTURE smith: stub=0x001F9A11:{0|1|2|3|4|7}
// PON_FIXTURE smith: execute=0x00019E36,0x001F91A8
// PON_TEST: args=0x40000100,0x40100100,0x40200100,ptr ret=bool seeds=2048 use=smith deref=0x0006D9F5:0:12
PON_FUNC(0x000663AE) bool FlightFight_UpdateSmith(FlightActor* player, FlightActor* self, FlightView* view,
                                                  CFlightCam* cam) {
    Vec3 target = *(Vec3*)&player->actor->ai->placement.m[12];
    f32 forward = 0.0f;
    f32 side = 0.0f;
    if (!(player->flags & 0x1000))
        return false;
    if (!(self->flags & 0x1000)) {
        // First update.
        self->actor->flags88 |= 0x20;
        self->lastPos = self->actor->ai->flightPos;
        self->flags |= 0x1000;
        Vec3* fp = &self->actor->ai->flightPos;
        Vec3* offset = &self->offset;
        offset->x = fp->x - view->pos.x;
        offset->y = fp->y - view->pos.y;
        offset->z = fp->z - view->pos.z;
        self->offset.y = 0.0f;
        if (FlyVec3_Length_00019E36(offset) >= (x87)g_flyMaxRadius) {
            offset->x = 800.0f;
            self->offset.z = 10.0f;
        }
        g_flyAC4 = 0;
        g_flyAC8 = 0;
        if (FlightGP()->flightFlags & 0x10000) {
            offset->x = 0.0f;
            offset->y = 0.0f;
            offset->z = 0.0f;
            FlightFight_ResetAttacks();
            FlightGP()->flightFlags |= 0x400000;
        }
        self->startOffset = *offset;
        return false;
    }
    LilSmithSet* set = &FlightGP()->lilSmiths;
    if (self->actor->ai->flags5D4 & 0x800000) {
        if (set->soundsOn == 1) {
            for (s32 i = 0; i < 3; i++) {
                void* s = FlightGP()->lilSmiths.sounds[i];
                if (s != NULL)
                    FlySoundObj_Fire_000C0B2C(s, 0);
            }
            FlightGP()->lilSmiths.soundsOn = 0;
        }
    } else if (set->soundsOn == 0) {
        for (s32 i = 0; i < 3; i++) {
            void* s = FlightGP()->lilSmiths.sounds[i];
            if (s != NULL)
                FlySoundObj_Fire_000C0B2C(s, 1);
        }
        FlightGP()->lilSmiths.soundsOn = 1;
    }
    if (FlightSmithAIOff() == 0) {
        if (FlightGP()->flightFlags & 0x10000)
            FlightFight_SmithAttacks(self, player);
        else
            FlightFight_SmithDecide(self, player);
    }
    if (player->flags & 1)
        FlightFight_CountTieUpPress();
    f32 boost = (f32)(g_flySmithChase / 90);
    if (1.0f > boost)
        boost = 1.0f;
    if (boost > 2.5f)
        boost = 2.5f;
    if ((f32)self->band != g_flyFarDistance)
        boost = 1.0f;
    FlyActor* a = self->actor;
    u32 mf = a->moveFlags;
    if (mf & 1)
        forward = boost;
    if (mf & 2)
        forward = 0.0f - boost;
    if (mf & 4)
        side = 0.0f - boost;
    if (mf & 8)
        side = boost;
    if (mf & 0x200000)
        self->flags |= 8;
    else
        self->flags &= 0xF7FFFFE7;
    u32 f = self->flags;
    if (f & 8) {
        // Stunned.
        forward = 0.0f;
        side = 0.0f;
        if (a->ai->m_26C == 0.0f) {
            if (!(f & 0x8000000)) {
                self->flags = f | 0x8000000;
                s32 line = g_flyStunLines[rand() % 5];
                FlyActor* actor = self->actor;
                FlyDialogMan::GetInstance_00149747()->ShoutCustom_00149FF9(actor, line);
            }
            forward = 3.0f;
            if (g_flyStunSpeed >= self->speed.z)
                self->speed.z = g_flyStunSpeed;
            self->m_44++;
        }
    } else {
        self->m_44 = 0;
        self->flags = f | 4;
    }
    u32 ff = FlightGP()->flightFlags;
    if (ff & 0x10000) {
        // Second part: Smith stays where his attacks put him and faces the
        // player unless an attack or turn animation runs.
        if ((ff & 0x20000) ||
            ((ff & 0x400000) && (!(FlightGP()->smith.flags & 0x10000) || (FlightGP()->smith.flags & 0x200000)))) {
            FlyActorAI* ai = self->actor->ai;
            FlyAnim* an = ai->anim;
            if (an == NULL) {
                FlyAI_TurnTowards_0006D9F5(ai, &target, 0.0f, 0, 0, 0.0f);
            } else {
                s32 id = an->ref->anim;
                if (id != 0x3554 && (id <= 0x36CD || id > 0x36D1))
                    FlyAI_TurnTowards_0006D9F5(ai, &target, 0.0f, 0, 0, 0.0f);
            }
        }
        FlyAI_ApplyPlacement_00070A4C(self->actor->ai);
        return true;
    }
    FlightFight_Move(side, forward, self, player, -1.0f);
    Vec3* fp = &self->actor->ai->flightPos;
    f32 x = fp->x - self->lastPos.x;
    x = x + self->offset.x;
    f32 dy = fp->y - self->lastPos.y;
    f32 dz = fp->z - self->lastPos.z;
    self->offset.x = x;
    self->offset.y = self->offset.y + dy;
    self->offset.z = self->offset.z + dz;
    if (self->offset.y > 0.0f) {
        f32 y = self->offset.y - 0.5f;
        self->offset.y = y;
        if (0.0f >= y)
            self->offset.y = 0.0f;
    } else if (0.0f > self->offset.y) {
        f32 y = self->offset.y + 0.5f;
        self->offset.y = y;
        if (y >= 0.0f)
            self->offset.y = 0.0f;
    }
    f32 px = view->pos.x + self->offset.x;
    f32 py = view->pos.y + self->offset.y;
    f32 pz = view->pos.z + self->offset.z;
    FlyActorAI* ai = self->actor->ai;
    ai->flightPos.x = px;
    ai->flightPos.y = py;
    ai->flightPos.z = pz;
    ai = self->actor->ai;
    *(Vec3*)&ai->placement.m[12] = ai->flightPos;
    ai = self->actor->ai;
    if (!(ai->flags5D4 & 0x400) && !(self->flags & 0x400) && !(self->flags & 1))
        FlyAI_TurnTowards_0006D9F5(ai, &target, 0.0f, 0, 0, 0.0f);
    FlyAI_ApplyPlacement_00070A4C(self->actor->ai);
    self->lastPos = self->actor->ai->flightPos;
    return true;
}

// Whether a vector is (0, 0, 0) (thiscall; bool).
bool __thiscall FlyVec3_IsZero_00059611(const Vec3* v);
PON_REF(0x00059611, &FlyVec3_IsZero_00059611);

// ==== the update =============================================================================
// The flight update of an AI (thiscall; called by the actor update 0x000B24D9):
// in a flying level (debugsettings+0x314 == 4), with the player and Smith set
// and the flight camera (blender camera 10) present, the camera's published
// view becomes the flight origin (on the player's update), the flight flags
// are handled (FlightFight_UpdateMode), the camera's intro tunable runs down,
// and the player's or Smith's update runs.
// Fixture "update": this = 0x4F000100 is the player's or Smith's AI (or
// neither); gamepointers 0x4A000000.
// PON_FIXTURE update: poke=0x002EF594:0x4E800000 poke=0x4E800314:{4|4|4|4|3}
// PON_FIXTURE update: poke=0x002EEC54:{0x4A000000|0x4A000000|0x4A000000|0x4A000000|0}
// PON_FIXTURE update: poke=0x4A00051C:{0x4B000000|0x4B000000|0x4B000000|0} poke=0x4A000570:{0x4B100000|0x4B100000|0x4B100000|0}
// PON_FIXTURE update: poke=0x4B000178:{0x4F000100|0x4C000000} poke=0x4B100178:{0x4F000100|0x4C100000}
// PON_FIXTURE update: poke=0x002EEC5C:0x4D800000 poke=0x4D8002AC:0x4D900000
// PON_FIXTURE update: poke=0x4D8002B0:{0x3F800000|0x3F000000|0x40400000|0x3E000000} poke=0x002EECA4:0x3F800000
// PON_FIXTURE update: poke=0x4A00044C:{0|0x800000|0x800000} poke=0x002F3AAC:{0|0x3F000000|0x3F800000|0x41F00000|0xBF800000}
// PON_FIXTURE update: poke=0x4A0004D0:float poke=0x4A0004D4:float poke=0x4A0004D8:float
// PON_FIXTURE update: stub=0x00054C97:{0|0x4E000000|0x4E000000|0x4E000000} stub=0x00059611:{0|0|0|1}
// PON_FIXTURE update: stub=0x00062C0F:{0|1|1|1}
// PON_TEST: conv=thiscall ret=void seeds=512 use=update
PON_FUNC(0x000668D6) void FlyActorAI::UpdateFlight() {
    if (g_debugSettings->m_314 != 4)
        return;
    FlightGamePointers* gp = FlightGP();
    if (gp == NULL)
        return;
    FlightActor* player = &gp->player;
    FlightActor* smith = &gp->smith;
    if (player->actor == NULL || smith->actor == NULL)
        return;
    f32 scale = FlightFrameScale();
    CFlightCam* cam = (CFlightCam*)g_flyViewport_002EEC5C->camera.blender->FindCamera(10, false, 20.0f);
    if (cam == NULL)
        return;
    if (this == player->actor->ai) {
        FlightGP()->view.pos = FlightGP()->camView.pos;
        FlightGP()->view.m = FlightGP()->camView.m;
    }
    FlightView* view = &FlightGP()->view;
    if (FlyVec3_IsZero_00059611(&view->pos))
        return;
    if (!FlightFight_UpdateMode(player, smith, view, cam))
        return;
    if ((FlightGP()->flightFlags & 0x800000) && g_flyIntroTime > 0.0f) {
        g_flyIntroTime = g_flyIntroTime - scale;
        cam->SetTunable(1, 0.0f);
        if (0.0f >= g_flyIntroTime) {
            g_flyIntroTime = 0.0f;
            FlightGP()->flightFlags &= ~0x800000u;
            cam->SetupTunables();
        }
    }
    if (this == player->actor->ai)
        FlightFight_UpdatePlayer(player, smith, view, cam);
    else if (this == smith->actor->ai)
        FlightFight_UpdateSmith(player, smith, view, cam);
}
