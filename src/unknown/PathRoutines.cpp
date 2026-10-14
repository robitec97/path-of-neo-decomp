// PathRoutines.cpp - the trigger "path routines" between MainScript.cpp and
// WeaponScript.cpp (0x0002D387-0x0002DFF9). File name and directory are
// hypotheses (named after the "PathRoutineList" table that registers them).
//
// Evidence for the bounds: each translation unit's .rdata starts with its own
// copy of FLT_EPSILON / FLT_MAX / pi (as in the Havok files). The MainScript.cpp
// unit's constants end with "playHitReax(): ..." (used by 0x0002D2A3); the next
// triple sits at 0x0028261C and is followed by this file's 3.0f (0x00282628,
// first used by 0x0002D57C) and its two kill-trigger messages; the next triple
// (0x002826BC) opens WeaponScript.cpp's constants (first used by 0x0002E154).
// 0x0002DFFA-0x0002E153 are helpers used only by WeaponScript.cpp and other
// files (emitted with WeaponScript.cpp). 0x0002D387 (called by the trigger code
// next to the path-routine dispatch) is the first function (hypothesis: it
// could also be the last one of MainScript.cpp).
//
// The routine table: the level setup in MainScript.cpp (0x00027565, string
// "PathRoutineList") allocates gamepointers+0x1A4 and stores 19 routines; the
// trigger test (0x000ACEC0) calls routine trigger+0x66 (1-based) as
// routine(gamepointers, actor, trigger) for a fired trigger (+0x30 bit 0x40)
// whose +0x32 bit 0x40 is set. Index: 0 0x2D3F5, 1 0x2D984, 2 0x2D9AB,
// 3 0x2D9D2, 4 0x2D430, 5 0x2D45E, 6 0x2DABC, 7 0x2DA47, 8 0x2D9F9, 9 0x2DA20,
// 10 0x2DB33, 11 0x00023ECD (empty), 12 0x2DBFE, 13 0x2DC3B, 14 0x2DA6E,
// 15 0x2DA95, 16 0x2DC69, 17 0x2DDAD, 18 0x2DEB2. Four of them (0x2DA20,
// 0x2DA47, 0x2DA6E, 0x2DA95) are reached only through the table and are not in
// the REA inventory (bodies in config/function_overrides.d/PathRoutines.tsv).
//
// The routines rely on 0x0002D397 leaving ECX/EDX alone (/GL register
// knowledge), so their tests execute it.
#include <pon/pon.h>

#include "Matrix/Shared/General/SX3Player.h"
#include "unknown/GamePointers.h"
#include "unknown/RimTrace.h"
#include "unknown/Vec3.h"
#include "unknown/VectorMath.h"

// ---- views of the game structures (names descriptive) ----------------------------------
struct PrDoor {                  // a zone's 0x90-byte record indexed by a trigger's list
    u8 m_00[0x52];
    u8 flags52;                  // 0x52: 4 = the routines leave the door alone (hypothesis: locked)
    u8 m_53[0x90 - 0x53];
};
PON_SIZE(PrDoor, 0x90);

struct PrZone {
    u8 m_00[0x68];
    PrDoor* doors;               // 0x68
};

struct PrTriggerLink {           // trigger +0x60
    u8 m_00[0x34];
    f32 m_34;                    // 0x34: a height (hypothesis)
};

struct PrTrigger {               // a zone's trigger, 0x88 bytes (TutTrigger, RimTrigger)
    u8 m_00[0x30];
    u32 flags30;                 // 0x30: 0x40 fired, 2 and 0x2000 tested by routine 10
    s32 handle;                  // 0x34: printed as the trigger's handle
    u8 m_38[0x3C - 0x38];
    f32 m_3C;                    // 0x3C: a height used when there is no +0x60 link (hypothesis)
    u8 m_40[0x60 - 0x40];
    PrTriggerLink* link;         // 0x60
    u8 m_64[0x76 - 0x64];
    s16 interactId;              // 0x76: non-zero: the trigger code signals the interact overlay
    u8 m_78[0x7C - 0x78];
    u16* doors;                  // 0x7C: door record indices (count at +0x78, see 0x000C6460)
};
PON_OFFSET(PrTrigger, flags30, 0x30);
PON_OFFSET(PrTrigger, link, 0x60);
PON_OFFSET(PrTrigger, interactId, 0x76);
PON_OFFSET(PrTrigger, doors, 0x7C);

struct PrAnim {                  // ai +0x6D4 -> +0x34: the running animation (hypothesis)
    u8 m_00[2];
    s16 id;                      // 0x02
};

struct PrAnimState {             // ai +0x6D4
    u8 m_00[0x34];
    PrAnim* anim;                // 0x34
    u8 m_38[0x44 - 0x38];
    u8 flags44;                  // 0x44: 2 = the animation reached its event (hypothesis)
};
PON_OFFSET(PrAnimState, flags44, 0x44);

struct PrAI {                    // actor +0x178 (RimActorAI)
    u8 m_000[0x250];
    s32 m_250;
    u8 m_254[0x5D4 - 0x254];
    u32 flags5D4;                // 0x5D4: 0x400200 dead/dying, 0x400000 set by the kill routines,
                                 //        0x100 picks other door animations
    u8 m_5D8[0x5F8 - 0x5D8];
    u32 flags5F8;                // 0x5F8: 4 = has a ragdoll body (as in RimAI_Kill)
    u8 m_5FC[0x680 - 0x5FC];
    PrAI* master;                // 0x680
    PrAI* slave;                 // 0x684
    u8 m_688[0x6D4 - 0x688];
    PrAnimState* animState;      // 0x6D4

    void Unlink_0006D51F();
};
PON_OFFSET(PrAI, flags5D4, 0x5D4);
PON_OFFSET(PrAI, master, 0x680);
PON_OFFSET(PrAI, animState, 0x6D4);

struct PrAgent {                 // brain +0x5C
    u8 m_000[0x328];
    u32 flags328;                // 0x328: request bits set by the routines (1, 2, 4, 0x20)
};

struct PrActor;
struct PrBrain {                 // actor +0x16C
    u8 m_000[0x5C];
    PrAgent* agent;              // 0x5C
    u8 m_060[0x27C - 0x60];
    void* m_27C;                 // 0x27C: the trigger behind the request (set once)

    void Fn_000917D4(PrActor* actor, s32 a2);
};
PON_OFFSET(PrBrain, m_27C, 0x27C);

struct PrActor468 {
    u8 m_00[0x40];
    s32 m_40;
};

struct PrActor {                 // SX2Game.h's SX2GameActor / gameRimExeAI.h's RimActor
    f32 m[16];                   // 0x000: a matrix (routine 10 sets it to a y-flip)
    u8 m_040[0x88 - 0x40];
    u32 flags88;                 // 0x088: 1 keeps routine 10 from flipping the actor
    u8 m_08C[0xA0 - 0x8C];
    u32 flagsA0;                 // 0x0A0: 0x40/0x80 toggled by routines 12/13; 0x1000 (byte A1 bit 4)
                                 //        lets doors start animations; 0x100000 set by 0/4/5;
                                 //        0x08000000 (byte A3 bit 3) required by every routine
    u8 m_0A4[0xCC - 0xA4];
    Vec3 pos;                    // 0x0CC
    u8 m_0D8[0x148 - 0xD8];
    s32 type;                    // 0x148: 0x5C takes 1000 damage in routine 6, others 20
    s32 id;                      // 0x14C
    u8 m_150[0x16C - 0x150];
    PrBrain* brain;              // 0x16C
    u8 m_170[0x178 - 0x170];
    PrAI* ai;                    // 0x178
    u8 m_17C[0x1A0 - 0x17C];
    PrZone* zone;                // 0x1A0
    u8 m_1A4[0x3C0 - 0x1A4];
    f32 health;                  // 0x3C0
    u8 m_3C4[0x468 - 0x3C4];
    PrActor468* m_468;           // 0x468
    u8 m_46C[0x4C8 - 0x46C];
    u32 flags4C8;                // 0x4C8: 0x20 while routine 10's flip is on

    u8 IsPlayer_000AF083();
    u8 FacesTrigger_0002BB4C(PrTrigger* trigger);   // MainScript.cpp: facing within acos(0.8)
};
PON_OFFSET(PrActor, flags88, 0x88);
PON_OFFSET(PrActor, flagsA0, 0xA0);
PON_OFFSET(PrActor, pos, 0xCC);
PON_OFFSET(PrActor, type, 0x148);
PON_OFFSET(PrActor, brain, 0x16C);
PON_OFFSET(PrActor, ai, 0x178);
PON_OFFSET(PrActor, zone, 0x1A0);
PON_OFFSET(PrActor, health, 0x3C0);
PON_OFFSET(PrActor, m_468, 0x468);
PON_OFFSET(PrActor, flags4C8, 0x4C8);

// ---- other translation units (names descriptive) --------------------------------------
PON_REF(0x000AF083, &PrActor::IsPlayer_000AF083);
PON_REF(0x0002BB4C, &PrActor::FacesTrigger_0002BB4C);
PON_REF(0x0006D51F, &PrAI::Unlink_0006D51F);
PON_REF(0x000917D4, &PrBrain::Fn_000917D4);
// Signals overlay file 0x91 (Overlays.cpp; it does not read the argument).
void PR_SignalInteract_000F5DE0(s32 id);
PON_REF(0x000F5DE0, &PR_SignalInteract_000F5DE0);
// Starts animation `action` (Actor_SetAction in gameRimExeAI.h).
void PR_SetAction_000AC5C3(PrActor* actor, s32 action, bool flag);
PON_REF(0x000AC5C3, &PR_SetAction_000AC5C3);
// Opens the doors of a trigger's list (sets their animation speed and flags).
void PR_OpenTriggerDoors_000C6460(PrActor* actor, PrZone* zone, PrTrigger* trigger, s32 a4,
                                  f32 speed, s32 a6, s32 a7);
PON_REF(0x000C6460, &PR_OpenTriggerDoors_000C6460);
// "PlayDoorSound(): Invalid type %u!": type 0..2, sound 0..3, position.
void PR_PlayDoorSound_000C5C10(s32 type, s32 sound, Vec3 pos);
PON_REF(0x000C5C10, &PR_PlayDoorSound_000C5C10);
// Hurts an actor's AI by *amount (gameRimExeTrigger.cpp's Actor_Hurt).
f32 PR_Hurt_000B65AB(s32 type, PrAI* ai, s32* amount);
PON_REF(0x000B65AB, &PR_Hurt_000B65AB);
extern s32 g_prHurtType_002D0668;
PON_REF(0x002D0668, &g_prHurtType_002D0668);
// Calls 0x0016F111(flag != 0, actor) (hypothesis: the upside-down view).
void PR_SetFlipView_000C32C0(s32 on, PrActor* actor);
PON_REF(0x000C32C0, &PR_SetFlipView_000C32C0);
// Physics: the actor's ragdoll (SX2Physics_CreateRagdoll in SX2CharacterController.cpp).
struct PrPhysics {
    void CreateRagdoll_000FC8A2(PrActor* actor);
};
PON_REF(0x000FC8A2, &PrPhysics::CreateRagdoll_000FC8A2);
// The NIM script running (gameRimExeAI.cpp's g_nimRim_0030F780).
extern void* g_prNimRim_0030F780;
PON_REF(0x0030F780, &g_prNimRim_0030F780);
// RimRunTimeManager::AddActorRim (rimRunTime.cpp): script by name hash.
struct PrRimRunTime {
    void AddActorRim_0012CC6A(u32 hash, PrActor* actor, s32 a3);
};
extern PrRimRunTime g_prRimRunTime_0030F7B4;
PON_REF(0x0012CC6A, &PrRimRunTime::AddActorRim_0012CC6A);
PON_REF(0x0030F7B4, &g_prRimRunTime_0030F7B4);

// ---- this file's globals ---------------------------------------------------------------
PON_DATA(0x002EB70C) s32 s_hurtTriggerTicks;   // routine 6 hurts every fifth call

// ---- test fixtures ---------------------------------------------------------------------
// "rt": gamepointers 0x40900000 whose player is the actor argument (0x40100100) or
// another actor; the actor needs byte +0xA3 bit 3 and the trigger (0x40200100)
// +0x30 bit 0x40 for a routine to run (0x0002D397, executed).
// PON_FIXTURE rt: execute=0x0002D397 poke=0x002EEC54:0x40900000 poke=0x40900144:{0x40100100|0x40100100|0x41000000}
// PON_FIXTURE rt: poke=0x401001A0:{0x08000000|0x08000040|0x081010C0|0x00000040|0x0810F0FF} poke=0x40200130:{0x40|0x40|0x2042|0|0x42}
// "ai": the actor's AI 0x41100000 (or none), animation state 0x41200000, animation 0x41300000.
// PON_FIXTURE ai: poke=0x40100278:{0x41100000|0x41100000|0x41100000|0} poke=0x411006D4:{0x41200000|0x41200000|0|0x41200000}
// PON_FIXTURE ai: poke=0x41200034:{0x41300000|0x41300000|0x41300000|0}
// "door": the actor's zone 0x41400000 with door records at 0x41500000; the trigger's list
// at 0x41600000 names record {0|1|2}; record 1 is locked (+0x52 bit 2).
// PON_FIXTURE door: poke=0x401002A0:0x41400000 poke=0x41400068:{0x41500000|0x41500000|0} poke=0x4020017C:{0x41600000|0x41600000|0x41600000|0}
// PON_FIXTURE door: poke=0x41600000:{0|1|2|0x0010} poke=0x415000E2:{0|4|0xFB} poke=0x41500052:{0|0|4}

// ---- the trigger interaction ------------------------------------------------------------
// The trigger code (0x000ACEC0) calls this for the player in a fired trigger
// whose +0x76 is non-zero.
// PON_TEST: args=ptr ret=void poke=0x40000176:{0|1|0xFFFF|0x1234}
PON_FUNC(0x0002D387) void PR_TriggerInteract(PrTrigger* trigger) {
    PR_SignalInteract_000F5DE0(trigger->interactId);
}

// True when the actor (byte +0xA3 bit 3) stands in the trigger as it fires.
// PON_TEST: args={0|0x40000100|0x40000100|0x40000100},ptr ret=bool
// PON_TEST: poke=0x400001A0:{0|0x08000000|0xF7FFFFFF|0x08000000} poke=0x40100130:{0x40|0x40|0x40|0xFFFFFFBF|0}
PON_FUNC(0x0002D397) u8 PR_ActorInFiredTrigger(PrActor* actor, PrTrigger* trigger) {
    if (actor == NULL)
        return false;
    if ((actor->flagsA0 & 0x08000000) && (trigger->flags30 & 0x40))
        return true;
    return false;
}

// Sets request bits on the actor's AI agent; the brain remembers the first
// trigger (value) that asked.
// PON_TEST: args={0|0x40000100|0x40000100|0x40000100},int,ptr ret=void
// PON_TEST: poke=0x4000026C:{0x40800000|0x40800000|0|0x40800000} poke=0x4080005C:{0x40900000|0|0x40900000}
// PON_TEST: poke=0x4080027C:{0|0|0x12345678}
PON_FUNC(0x0002D3BC) void PR_SetBrainRequest(PrActor* actor, u32 flags, void* value) {
    if (actor == NULL || actor->brain == NULL || actor->brain->agent == NULL)
        return;
    actor->brain->agent->flags328 |= flags;
    if (actor->brain->m_27C == NULL)
        actor->brain->m_27C = value;
}

// ---- routines 0, 4, 5: mark the actor (+0xA2 bit 4) and request bit 4 ----------------------
// Routine 0: the player only.
// PON_TEST: args=ptr,{0x40100100|0x40100100|0},ptr ret=void use=rt
PON_FUNC(0x0002D3F5) void PathRoutine00_MarkPlayer(void*, PrActor* actor, PrTrigger* trigger) {
    if (PR_ActorInFiredTrigger(actor, trigger) && actor != NULL &&
        actor == (PrActor*)g_gamePointers->playerActor) {
        actor->flagsA0 |= 0x100000;
        PR_SetBrainRequest(actor, 4, NULL);
    }
}

// Routine 4: any actor.
// PON_TEST: args=ptr,{0x40100100|0x40100100|0},ptr ret=void use=rt
PON_FUNC(0x0002D430) void PathRoutine04_MarkActor(void*, PrActor* actor, PrTrigger* trigger) {
    if (PR_ActorInFiredTrigger(actor, trigger) && actor != NULL) {
        actor->flagsA0 |= 0x100000;
        PR_SetBrainRequest(actor, 4, NULL);
    }
}

// Routine 5: anyone but the player.
// PON_TEST: args=ptr,{0x40100100|0x40100100|0},ptr ret=void use=rt
PON_FUNC(0x0002D45E) void PathRoutine05_MarkNonPlayer(void*, PrActor* actor, PrTrigger* trigger) {
    if (PR_ActorInFiredTrigger(actor, trigger) && actor != NULL &&
        actor != (PrActor*)g_gamePointers->playerActor) {
        actor->flagsA0 |= 0x100000;
        PR_SetBrainRequest(actor, 4, NULL);
    }
}

// ---- door animations ----------------------------------------------------------------------
// The animation ids PR_StartDoorAnim picks with the AI's +0x5D5 bit 0
// (hypothesis: a kick; plays door sound 1 instead of 0).
// PON_TEST: args={0x40000100|0x40000100|0x40000100|0} ret=bool seeds=320 use=animIds
// PON_FIXTURE animIds: poke=0x40000278:{0x40800000|0x40800000|0x40800000|0} poke=0x408006D4:{0x40900000|0x40900000|0x40900000|0}
// PON_FIXTURE animIds: poke=0x40900034:{0x40A00000|0x40A00000|0x40A00000|0}
// PON_FIXTURE animIds: poke=0x40A00000:{0x034B0000|0x034C0000|0x034D0000|0x034E0000|0x08840000|0x08850000|0x08860000|0x08870000|0x08880000|0x08890000|0x088A0000|0x088B0000|0x088C0000|0x088E0000|0x08900000|0x08910000|0x0BBF0000|0x0BC00000|0x0BC20000|0x0BC30000|0x10980000|0x10990000|0x109A0000|0x109B0000|0x14CF0000|0x14D00000|0x14D10000|0x88900000|0x00200000|0x39FC0000|0x39FC1234|0xFFFF0000}
PON_FUNC(0x0002D499) u8 PR_IsKickAnim(PrActor* actor) {
    if (actor != NULL && actor->ai != NULL && actor->ai->animState != NULL &&
        actor->ai->animState->anim != NULL) {
        switch (actor->ai->animState->anim->id) {
        case 0x34D:
        case 0x88C: case 0x88D: case 0x88E: case 0x88F: case 0x890:
        case 0xBC0: case 0xBC1: case 0xBC2:
        case 0x14D0:
            return true;
        }
    }
    return false;
}

// Every animation PR_StartDoorAnim / PR_StartDoorAnim2 can start.
// PON_TEST: args={0x40000100|0x40000100|0x40000100|0} ret=bool seeds=320 use=animIds
PON_FUNC(0x0002D4F0) u8 PR_IsDoorAnim(PrActor* actor) {
    if (actor != NULL && actor->ai != NULL && actor->ai->animState != NULL &&
        actor->ai->animState->anim != NULL) {
        switch (actor->ai->animState->anim->id) {
        case 0x34C: case 0x34D:
        case 0x884: case 0x886: case 0x888: case 0x88A:
        case 0x88C: case 0x88D: case 0x88E: case 0x88F: case 0x890:
        case 0xBC0: case 0xBC1: case 0xBC2:
        case 0x1099: case 0x109A:
        case 0x14D0:
            return true;
        }
    }
    return false;
}

// The doors' animation speed: 3 with the AI's +0x5D5 bit 0, else 2 with
// actor +0xA0 bit 6, else 1.
// PON_TEST: args=ptr ret=float poke=0x40000278:{0x40800000|0x40800000|0x40800000|0} poke=0x408005D4:{0|0x100|0xFFFFFEFF}
// PON_TEST: poke=0x400001A0:{0|0x40|0xFFFFFFBF|0x40}
PON_FUNC(0x0002D57C) f32 PR_DoorSpeed(PrActor* actor) {
    f32 speed = 1.0f;
    if (actor->ai == NULL)
        return 1.0f;
    if (actor->ai->flags5D4 & 0x100)
        speed = 3.0f;
    else if (actor->flagsA0 & 0x40)
        speed = 2.0f;
    return speed;
}

// Starts the door animation for a routine kind (0..3).
// PON_TEST: args=ptr,{0|1|2|3|-1|4|0x80000000} ret=void seeds=160 use=doorAnim
// PON_FIXTURE doorAnim: poke=0x40000278:{0x40800000|0x40800000|0x40800000|0x40800000|0} poke=0x408005D4:{0|0x100|0xFFFFFEFF|0}
// PON_FIXTURE doorAnim: poke=0x400001A0:{0|0x40|0xFFFFFFBF|0x40|0xC0}
PON_FUNC(0x0002D5D0) void PR_StartDoorAnim(PrActor* actor, s32 kind) {
    if (actor->ai == NULL)
        return;
    s32 action;
    switch (kind) {
    case 0:
        if (actor->ai->flags5D4 & 0x100)
            action = 0x34D;
        else
            action = (actor->flagsA0 & 0x40) ? 0x88C : 0x884;
        break;
    case 1:
        if (actor->ai->flags5D4 & 0x100)
            action = 0x14D0;
        else
            action = (actor->flagsA0 & 0x40) ? 0xBC0 : 0x886;
        break;
    case 2:
    case 3:
        if (actor->ai->flags5D4 & 0x100)
            action = 0x34D;
        else
            action = (actor->flagsA0 & 0x40) ? 0x34D : 0x1099;
        break;
    default:
        return;
    }
    PR_SetAction_000AC5C3(actor, action, true);
}

// A door routine: a non-player actor first asks its agent (bit 1); then, if the
// trigger's first door is not locked, an actor in a door animation opens the
// doors when the animation reaches its event (+0x44 bit 1) and plays door sound
// 0 (1 for a kick); an actor not yet in one starts it (actor +0xA1 bit 4).
// PON_TEST: args={0|1|2|3},{0x40100100|0x40100100|0x40100100|0},ptr ret=void seeds=128
// PON_TEST: use=ai,door execute=0x0002D4F0,0x0002D57C stub=0x000AF083:{0|1|0}
// PON_TEST: poke=0x411005D4:{0|0x100|0x200|0x400000|0x100} poke=0x401001A0:{0x1000|0x1040|0|0x40}
// PON_TEST: poke=0x41300000:{0x08840000|0x08860000|0x14D00000|0x00200000|0x034D0000} poke=0x41200044:{2|0|0xFD|2}
// PON_TEST: poke=0x401001CC:{0x3F800000|0xC2C80000} poke=0x401001D0:{0x40000000|0x461C4000} poke=0x401001D4:{0x3DCCCCCD|0}
PON_FUNC(0x0002D66E) void PR_OpenDoorRoutine(s32 kind, PrActor* actor, PrTrigger* trigger) {
    if (actor == NULL)
        return;
    if (actor->ai != NULL && (actor->ai->flags5D4 & 0x400200))
        return;
    if (!actor->IsPlayer_000AF083())
        PR_SetBrainRequest(actor, 1, trigger);
    if (trigger->doors == NULL)
        return;
    u32 door = (u32)actor->zone->doors + (u32)*trigger->doors * sizeof(PrDoor);
    if (door == 0 || (((PrDoor*)door)->flags52 & 4))
        return;
    if (!PR_IsDoorAnim(actor)) {
        if (actor->flagsA0 & 0x1000)
            PR_StartDoorAnim(actor, kind);
        return;
    }
    if (actor->ai->animState->flags44 & 2) {
        PR_OpenTriggerDoors_000C6460(actor, actor->zone, trigger, 0, PR_DoorSpeed(actor), 0, 1);
        Vec3 pos = actor->pos;
        PR_PlayDoorSound_000C5C10(0, PR_IsKickAnim(actor) ? 1 : 0, pos);
    }
}

// The second set of door animations (kinds 0..3), used by PR_DoorSoundRoutine.
// PON_TEST: args=ptr,{0|1|2|3|-1|4|0x80000000} ret=void seeds=160 use=doorAnim
PON_FUNC(0x0002D766) void PR_StartDoorAnim2(PrActor* actor, s32 kind) {
    if (actor->ai == NULL)
        return;
    s32 action;
    switch (kind) {
    case 0:
        if (actor->ai->flags5D4 & 0x100)
            action = 0x890;
        else
            action = (actor->flagsA0 & 0x40) ? 0x88F : 0x88A;
        break;
    case 1:
        if (actor->ai->flags5D4 & 0x100)
            action = 0x890;
        else
            action = (actor->flagsA0 & 0x40) ? 0x88F : 0x888;
        break;
    case 2:
    case 3:
        if (actor->ai->flags5D4 & 0x100)
            action = 0x890;
        else
            action = (actor->flagsA0 & 0x40) ? 0x88F : 0x34C;
        break;
    default:
        return;
    }
    PR_SetAction_000AC5C3(actor, action, true);
}

// The player facing the trigger: plays door sound 3 at the animation's event,
// or starts the animation; nothing for others. The first door is tested only
// when the trigger has a list.
// PON_TEST: args={0|1|2|3},{0x40100100|0x40100100|0x40100100|0},ptr ret=void seeds=128
// PON_TEST: use=ai,door execute=0x0002D4F0 stub=0x000AF083:{1|1|0|1} stub=0x0002BB4C:{1|0|1}
// PON_TEST: poke=0x411005D4:{0|0x100|0x200|0x400000|0x100} poke=0x401001A0:{0x1000|0x1040|0|0x40}
// PON_TEST: poke=0x41300000:{0x08840000|0x08860000|0x14D00000|0x00200000|0x034D0000} poke=0x41200044:{2|0|0xFD|2}
// PON_TEST: poke=0x401001CC:{0x3F800000|0xC2C80000} poke=0x401001D0:{0x40000000|0x461C4000} poke=0x401001D4:{0x3DCCCCCD|0}
PON_FUNC(0x0002D804) void PR_DoorSoundRoutine(s32 kind, PrActor* actor, PrTrigger* trigger) {
    if (actor == NULL)
        return;
    if (actor->ai != NULL && (actor->ai->flags5D4 & 0x400200))
        return;
    if (!actor->IsPlayer_000AF083())
        return;
    if (trigger->doors != NULL) {
        u32 door = (u32)actor->zone->doors + (u32)*trigger->doors * sizeof(PrDoor);
        if (door != 0 && (((PrDoor*)door)->flags52 & 4))
            return;
    }
    if (!actor->FacesTrigger_0002BB4C(trigger))
        return;
    if (!PR_IsDoorAnim(actor)) {
        if (actor->flagsA0 & 0x1000)
            PR_StartDoorAnim2(actor, kind);
        return;
    }
    if (actor->ai->animState->flags44 & 2) {
        Vec3 pos = actor->pos;
        PR_PlayDoorSound_000C5C10(0, 3, pos);
    }
}

// Animation 0x20 or 0x39FC running (16-bit compare).
// PON_TEST: args={0x40000100|0x40000100|0x40000100|0} ret=bool seeds=320 use=animIds
PON_FUNC(0x0002D8CD) u8 PR_IsAnim39FC(PrActor* actor) {
    if (actor != NULL && actor->ai != NULL && actor->ai->animState != NULL &&
        actor->ai->animState->anim != NULL) {
        s16 id = actor->ai->animState->anim->id;
        if (id == 0x20 || id == 0x39FC)
            return true;
    }
    return false;
}

// Routine 7's body: an actor facing the trigger requests bit 2 and starts
// animation 0x39FC (actor +0xA1 bit 4); a non-player not facing it requests 0x20.
// PON_TEST: args=int,{0x40100100|0x40100100|0x40100100|0},ptr ret=void seeds=96
// PON_TEST: use=ai execute=0x0002D8CD stub=0x000AF083:{0|1|0} stub=0x0002BB4C:{1|0|0|1}
// PON_TEST: poke=0x411005D4:{0|0x200|0x400000|0} poke=0x401001A0:{0x1000|0x1040|0|0x40}
// PON_TEST: poke=0x41300000:{0x08840000|0x00200000|0x39FC0000|0x39FD0000}
PON_FUNC(0x0002D906) void PR_Anim39FCRoutine(s32, PrActor* actor, PrTrigger* trigger) {
    if (actor == NULL)
        return;
    if (actor->ai != NULL && (actor->ai->flags5D4 & 0x400200))
        return;
    if (PR_IsAnim39FC(actor))
        return;
    if (!actor->FacesTrigger_0002BB4C(trigger)) {
        if (!actor->IsPlayer_000AF083())
            PR_SetBrainRequest(actor, 0x20, trigger);
        return;
    }
    PR_SetBrainRequest(actor, 2, trigger);
    if (actor->flagsA0 & 0x1000)
        PR_SetAction_000AC5C3(actor, 0x39FC, false);
}

// ---- routines 1-3, 7-9, 14, 15: the door routines with a kind ---------------------------------
// PON_TEST: args=ptr,{0x40100100|0x40100100|0},ptr ret=void use=rt
PON_FUNC(0x0002D984) void PathRoutine01_OpenDoor0(void*, PrActor* actor, PrTrigger* trigger) {
    if (PR_ActorInFiredTrigger(actor, trigger))
        PR_OpenDoorRoutine(0, actor, trigger);
}

// PON_TEST: args=ptr,{0x40100100|0x40100100|0},ptr ret=void use=rt
PON_FUNC(0x0002D9AB) void PathRoutine02_OpenDoor1(void*, PrActor* actor, PrTrigger* trigger) {
    if (PR_ActorInFiredTrigger(actor, trigger))
        PR_OpenDoorRoutine(1, actor, trigger);
}

// PON_TEST: args=ptr,{0x40100100|0x40100100|0},ptr ret=void use=rt
PON_FUNC(0x0002D9D2) void PathRoutine03_OpenDoor2(void*, PrActor* actor, PrTrigger* trigger) {
    if (PR_ActorInFiredTrigger(actor, trigger))
        PR_OpenDoorRoutine(2, actor, trigger);
}

// PON_TEST: args=ptr,{0x40100100|0x40100100|0},ptr ret=void use=rt
PON_FUNC(0x0002D9F9) void PathRoutine08_DoorSound0(void*, PrActor* actor, PrTrigger* trigger) {
    if (PR_ActorInFiredTrigger(actor, trigger))
        PR_DoorSoundRoutine(0, actor, trigger);
}

// PON_TEST: args=ptr,{0x40100100|0x40100100|0},ptr ret=void use=rt
PON_FUNC(0x0002DA20) void PathRoutine09_DoorSound1(void*, PrActor* actor, PrTrigger* trigger) {
    if (PR_ActorInFiredTrigger(actor, trigger))
        PR_DoorSoundRoutine(1, actor, trigger);
}

// PON_TEST: args=ptr,{0x40100100|0x40100100|0},ptr ret=void use=rt
PON_FUNC(0x0002DA47) void PathRoutine07_Anim39FC(void*, PrActor* actor, PrTrigger* trigger) {
    if (PR_ActorInFiredTrigger(actor, trigger))
        PR_Anim39FCRoutine(0, actor, trigger);
}

// PON_TEST: args=ptr,{0x40100100|0x40100100|0},ptr ret=void use=rt
PON_FUNC(0x0002DA6E) void PathRoutine14_OpenDoor3(void*, PrActor* actor, PrTrigger* trigger) {
    if (PR_ActorInFiredTrigger(actor, trigger))
        PR_OpenDoorRoutine(3, actor, trigger);
}

// PON_TEST: args=ptr,{0x40100100|0x40100100|0},ptr ret=void use=rt
PON_FUNC(0x0002DA95) void PathRoutine15_DoorSound3(void*, PrActor* actor, PrTrigger* trigger) {
    if (PR_ActorInFiredTrigger(actor, trigger))
        PR_DoorSoundRoutine(3, actor, trigger);
}

// ---- routine 6: hurt the actor every fifth call ---------------------------------------------
// 1000 for actor type 0x5C, else 20; damage type g_hurtType (0x1E). The result
// of the hurt function is dropped.
// PON_TEST: args=ptr,{0x40100100|0x40100100|0x40100100|0},ptr ret=void seeds=96 use=rt
// PON_TEST: poke=0x002EB70C:{4|0|9|-1|0x7FFFFFFE|-6} poke=0x40100278:{0x41100000|0|0x41100000}
// PON_TEST: poke=0x40100248:{0x5C|0x5D|0} deref=0x000B65AB:2:4
PON_FUNC(0x0002DABC) void PathRoutine06_HurtActor(void*, PrActor* actor, PrTrigger* trigger) {
    if (!PR_ActorInFiredTrigger(actor, trigger))
        return;
    if (!(trigger->flags30 & 0x40))
        return;
    if (++s_hurtTriggerTicks % 5 != 0)
        return;
    s_hurtTriggerTicks = 0;
    if (actor == NULL || actor->ai == NULL)
        return;
    s32 amount = 1000;
    if (actor->type != 0x5C)
        amount = 20;
    PR_Hurt_000B65AB(g_prHurtType_002D0668, actor->ai, &amount);
}

// ---- routine 10: flip the actor upside down (debug setting +0x150) ---------------------------
// While the actor stands in a fired trigger with flag 2 (flag 0x2000: the player
// only; actor +0x88 bit 0 excludes it), its matrix becomes a y-flip lifted by
// twice the height and +0x4C8 bit 5 is set; the player also switches the view.
// Otherwise the flag is cleared (and the player's view switched back), but a
// trigger without flag 2 changes nothing.
// PON_TEST: args=ptr,0x40100100,ptr ret=void seeds=128 use=rt stub=0x000AF083:{1|0|1}
// PON_TEST: poke=0x002EF594:0x40A00000 poke=0x40A00150:{1|1|0|1} poke=0x40100188:{0|1|0|0|0xFE}
// PON_TEST: poke=0x40200160:{0|0x40B00000} poke=0x40B00034:{0x42C80000|0x3F7FFFFF} poke=0x4020013C:{0x41200000|0xC0400001}
PON_FUNC(0x0002DB33) void PathRoutine10_FlipActor(void*, PrActor* actor, PrTrigger* trigger) {
    if (PR_ActorInFiredTrigger(actor, trigger) && g_debugSettings->m_150 != 0) {
        u32 flags = trigger->flags30;
        if (!(flags & 2))
            return;
        u8 ok = 1;
        if ((flags & 0x2000) && !actor->IsPlayer_000AF083())
            ok = 0;
        if (actor->flags88 & 1)
            ok = 0;
        if ((trigger->flags30 & 0x40) && ok) {
            actor->flags4C8 |= 0x20;
            ((Mat4*)actor->m)->SetIdentity();
            actor->m[5] = -1.0f;
            f32 height = trigger->link != NULL ? trigger->link->m_34 : trigger->m_3C;
            actor->m[13] = height * 2.0f;
            if (actor->IsPlayer_000AF083())
                PR_SetFlipView_000C32C0(1, actor);
            return;
        }
    }
    actor->flags4C8 &= ~0x20u;
    if (actor->IsPlayer_000AF083())
        PR_SetFlipView_000C32C0(0, NULL);
}

// ---- routines 12, 13: the player's +0xA0 bits 6/7 -----------------------------------------
// Routine 12: bit 6 becomes bit 7.
// PON_TEST: args=ptr,{0x40100100|0x40100100|0},ptr ret=void use=rt
PON_FUNC(0x0002DBFE) void PathRoutine12_PlayerFlag40To80(void*, PrActor* actor, PrTrigger* trigger) {
    if (PR_ActorInFiredTrigger(actor, trigger) && actor != NULL &&
        actor == (PrActor*)g_gamePointers->playerActor) {
        u32 flags = actor->flagsA0;
        if (flags & 0x40)
            actor->flagsA0 = (flags & ~0x40u) | 0x80;
    }
}

// Routine 13: clears both.
// PON_TEST: args=ptr,{0x40100100|0x40100100|0},ptr ret=void use=rt
PON_FUNC(0x0002DC3B) void PathRoutine13_PlayerClearFlags(void*, PrActor* actor, PrTrigger* trigger) {
    if (PR_ActorInFiredTrigger(actor, trigger) && actor != NULL &&
        actor == (PrActor*)g_gamePointers->playerActor)
        *((u8*)&actor->flagsA0) &= 0x3F;
}

// ---- routines 16-18: kill triggers ------------------------------------------------------------
// The kill itself as in RimAI_Kill (gameRimExeAI.cpp): mark the AI dead, health
// 0, ragdoll (unlinking master/slave AIs), tell the brain (0x20), the player's
// death script, CSX3Player::HandleCharacterDeath.
// PON_FIXTURE kill: use=rt stub=0x000AF083:{0|1|0x100} poke=0x0030F780:{0|0x40A00000|0}
// PON_FIXTURE kill: poke=0x40100278:{0x41100000|0x41100000|0x41100000|0} poke=0x411005D4:{0|0|0x200|0x400000|0xFFBFFDFF|0}
// PON_FIXTURE kill: poke=0x411005F8:{4|4|0|0xFFFFFFFB} poke=0x40100568:{0x41D00000|0x41D00000|0} poke=0x41D00040:{0|0|1}
// PON_FIXTURE kill: poke=0x41100684:{0|0x41E00000} poke=0x41100680:{0|0x41E10000|0x41E10000} poke=0x409001BC:0x40F00000
// PON_FIXTURE kill: poke=0x4010026C:{0x41000000|0x41000000|0} poke=0x002CF220:0x40D00000 poke=0x40D00078:{0|0x10000|0x1000000}
// PON_FIXTURE kill: poke=0x40200134:{7|0x1234} poke=0x4010024C:{3|99}

// Routine 16: any actor; the player not while a NIM script runs.
// PON_TEST: args=ptr,{0x40100100|0x40100100|0x40100100|0},ptr ret=void seeds=256 use=kill
PON_FUNC(0x0002DC69) void PathRoutine16_KillActor(void*, PrActor* actor, PrTrigger* trigger) {
    if (!PR_ActorInFiredTrigger(actor, trigger))
        return;
    if (actor == NULL || actor->ai == NULL || (actor->ai->flags5D4 & 0x400200))
        return;
    if (actor == (PrActor*)g_gamePointers->playerActor && g_prNimRim_0030F780 != NULL) {
        RimTrace("ERROR: Kill trigger w/ handle %d trying to kill the player during NIM mode. Bad scripting!\n",
                 trigger->handle);
        return;
    }
    RimTrace("Kill trigger w/ handle %d killing actor id %d\n", trigger->handle, actor->id);
    actor->ai->flags5D4 |= 0x400000;
    actor->health = 0.0f;
    PrAI* ai = actor->ai;
    if ((ai->flags5F8 & 4) && actor->m_468 != NULL && actor->m_468->m_40 == 0) {
        if (ai->slave != NULL)
            ai->slave->Unlink_0006D51F();
        if (actor->ai->master != NULL)
            actor->ai->Unlink_0006D51F();
        actor->ai->m_250 = 0;
        ((PrPhysics*)g_gamePointers->collisionWorld)->CreateRagdoll_000FC8A2(actor);
    }
    if (actor->brain != NULL)
        actor->brain->Fn_000917D4(actor, 0x20);
    if (actor->IsPlayer_000AF083() && g_pPlayer->m_7A)
        g_prRimRunTime_0030F7B4.AddActorRim_0012CC6A(0xEB7DB6A8, actor, -1);
    g_pPlayer->HandleCharacterDeath((SX2Actor*)actor, NULL, 0);
}

// Routine 17: anyone but the player.
// PON_TEST: args=ptr,{0x40100100|0x40100100|0x40100100|0},ptr ret=void seeds=256 use=kill
PON_FUNC(0x0002DDAD) void PathRoutine17_KillNonPlayer(void*, PrActor* actor, PrTrigger* trigger) {
    if (!PR_ActorInFiredTrigger(actor, trigger))
        return;
    if (actor == NULL || actor->ai == NULL || (actor->ai->flags5D4 & 0x400200))
        return;
    if (actor->IsPlayer_000AF083())
        return;
    RimTrace("Kill trigger w/ handle %d killing actor id %d\n", trigger->handle, actor->id);
    actor->ai->flags5D4 |= 0x400000;
    actor->health = 0.0f;
    PrAI* ai = actor->ai;
    if ((ai->flags5F8 & 4) && actor->m_468 != NULL && actor->m_468->m_40 == 0) {
        if (ai->slave != NULL)
            ai->slave->Unlink_0006D51F();
        if (actor->ai->master != NULL)
            actor->ai->Unlink_0006D51F();
        actor->ai->m_250 = 0;
        ((PrPhysics*)g_gamePointers->collisionWorld)->CreateRagdoll_000FC8A2(actor);
    }
    if (actor->brain != NULL)
        actor->brain->Fn_000917D4(actor, 0x20);
    g_pPlayer->HandleCharacterDeath((SX2Actor*)actor, NULL, 0);
}

// Routine 18: the player only (not while a NIM script runs); the death script
// is added after HandleCharacterDeath here.
// PON_TEST: args=ptr,{0x40100100|0x40100100|0x40100100|0},ptr ret=void seeds=256 use=kill
PON_FUNC(0x0002DEB2) void PathRoutine18_KillPlayer(void*, PrActor* actor, PrTrigger* trigger) {
    if (!PR_ActorInFiredTrigger(actor, trigger))
        return;
    if (actor == NULL || actor->ai == NULL || (actor->ai->flags5D4 & 0x400200))
        return;
    if (!actor->IsPlayer_000AF083())
        return;
    if (g_prNimRim_0030F780 != NULL) {
        RimTrace("ERROR: Kill trigger w/ handle %d trying to kill the player during NIM mode. Bad scripting!\n",
                 trigger->handle);
        return;
    }
    RimTrace("Kill trigger w/ handle %d killing actor id %d\n", trigger->handle, actor->id);
    actor->ai->flags5D4 |= 0x400000;
    actor->health = 0.0f;
    PrAI* ai = actor->ai;
    if ((ai->flags5F8 & 4) && actor->m_468 != NULL && actor->m_468->m_40 == 0) {
        if (ai->slave != NULL)
            ai->slave->Unlink_0006D51F();
        if (actor->ai->master != NULL)
            actor->ai->Unlink_0006D51F();
        actor->ai->m_250 = 0;
        ((PrPhysics*)g_gamePointers->collisionWorld)->CreateRagdoll_000FC8A2(actor);
    }
    if (actor->brain != NULL)
        actor->brain->Fn_000917D4(actor, 0x20);
    if (actor->IsPlayer_000AF083()) {
        g_pPlayer->HandleCharacterDeath((SX2Actor*)actor, NULL, 0);
        if (g_pPlayer->m_7A)
            g_prRimRunTime_0030F7B4.AddActorRim_0012CC6A(0xEB7DB6A8, actor, -1);
    }
}
