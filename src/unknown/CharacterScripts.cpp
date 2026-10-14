// CharacterScripts.cpp - the per-character scripts ("ActorLocalVar" scripts),
// 0x0001F0AE-0x00023599. File name descriptive (no __FILE__ string); the code
// lies between the Lobby Fight Demo level script and MainScript.cpp, its
// .rdata (0x0027F0D0-0x0027F1A7: "Error!! Fight AI Has no base!!!", the
// "ActorLocalVar" allocation name, "%s Section: ...", "Neo") between the Lobby
// Fight Demo's and MainScript.cpp's (which opens with the per-TU FLT_EPSILON /
// FLT_MAX / pi triple at 0x0027F1A8).
//
// Observed: ScriptSetup.cpp's 0x00027565 stores the creators of this file
// (64-byte functions 0x00021688-0x00021E08, 0x0002355A) in the character records
// (GamePointers +0x154, 100-byte records, +0x24). A creator allocates the
// actor's 8-byte "ActorLocalVar" (actor +0x164) on first use and runs the
// character's script on it: thiscall (game, actor). The script keeps the level
// script state's +0x1C / +0x20 (update / callback) in the ActorLocalVar between
// frames. On the first frame (actor +0x94 == 0) it sets the brain up (behaviour
// +0xB8, which the level's actor script getter receives as its id; flags) and
// asks MainScript.cpp's getter for the actor's callback; later frames run the
// common character update 0x000220E1 (health steps, weapon bursts, ...) and the
// callback. Neo's script (0x000234C2) runs the player update 0x000233DC instead.
#include "unknown/LevelScript.h"
#include "unknown/SXAlloc.h"
#include "Matrix/Scripts/MainScript.h"

// ---- views -----------------------------------------------------------------------------------
// The 8-byte "ActorLocalVar" at actor +0x164.
struct LsActorLocalVar {
    LsScriptFn update;           // 0x00: the state's +0x1C
    LsScriptFn callback;         // 0x04: the state's +0x20
};
PON_SIZE(LsActorLocalVar, 8);

// ---- other modules ---------------------------------------------------------------------------
void RimTrace(const char* format, ...);                     // 0x00117227 (RimTrace.h, which clashes
PON_REF(0x00117227, &RimTrace);                             // with LevelScript.h's Stub_000187A3)
void AI_SetRouteFlags_00086B4E(LsActor* actor, u32 flags);   // AIHeader.cpp's AI_SetRouteFlags
PON_REF(0x00086B4E, &AI_SetRouteFlags_00086B4E);
s32 Random_Range_0004BDF5(s32 lo, s32 hi);
PON_REF(0x0004BDF5, &Random_Range_0004BDF5);
PON_REF(0x0009C34F, &LsAgent::Fn_0009C34F);
PON_REF(0x00098C7F, &LsAgent::Fn_00098C7F);

// ---- agent flag helpers ----------------------------------------------------------------------
// PON_TEST: args=ptr ret=void poke=0x4010026C:0x40800000 poke=0x4080005C:0x40900000
PON_FUNC(0x0001F0AE) void Cs_AddFlags30000000(LsActor* actor) {
    actor->brain->agent->AddFlags_00017B23(0x30000000);
}

// PON_TEST: args=ptr ret=void poke=0x4010026C:0x40800000 poke=0x4080005C:0x40900000
PON_FUNC(0x0001F0C6) void Cs_LockAndAddFlags(LsActor* actor) {
    actor->brain->agent->SetLock_0009BE11(0x4000000, 0, NULL);
    actor->brain->agent->AddFlags_00017B23(0x2004);
    actor->brain->agent->AddFlags_00017B23(0x4000);
    actor->brain->agent->AddFlags_00017B23(0x20000000);
    actor->brain->agent->m_336 |= 0xC0;
}

// PON_TEST: args=ptr ret=void poke=0x4010026C:0x40800000 poke=0x4080005C:0x40900000
PON_FUNC(0x0001F12D) void Cs_AddFlags2004(LsActor* actor) {
    actor->brain->agent->AddFlags_00017B23(0x2004);
}

// Drops the left weapon's +0x8B bit 6 (an AI callback with id 9) after 30 frames
// when the right hand is empty; without a left weapon, gives the fight AI mood
// layer 0xEB ("Error!! Fight AI Has no base!!!" when its +0x04 is 0); with one,
// removes the layer and now and then (6 in 1000) walks to the target.
// PON_FIXTURE fab: poke=0x4010026C:0x40800000 poke=0x4080005C:0x40900000 poke=0x40100278:{0x40A00000|0}
// PON_FIXTURE fab: poke=0x40A00864:{0x40B00000|0x40B00000|0} poke=0x40B00004:{1|0|1|1} poke=0x40100194:{31|30|0x100}
// PON_FIXTURE fab: poke=0x40100520:{0|0|0x40C00000} poke=0x4010051C:{0x40D00000|0|0x40D00000|0}
// PON_FIXTURE fab: poke=0x002EEC54:0x40000100 poke=0x40000244:0x40E00000 poke=0x40E0016C:0x40F00000
// PON_FIXTURE fab: poke=0x40F000B1:{0|0|0x80|0} poke=0x40900280:0x41000000 poke=0x41000315:{9|9|8}
// PON_FIXTURE fab: poke=0x40900009:{0|0x10|0} poke=0x4090033C:{1|1|0|0} poke=0x408001B4:{0x41100000|0}
// PON_FIXTURE fab: poke=0x40900490:{5|5|6} poke=0x40900494:5 poke=0x409002A8:{0|4|0}
// PON_FIXTURE fab: poke=0x410001B4:0x41100000 poke=0x4110016C:0x41200000
// PON_TEST: args=ptr ret=void seeds=128 use=fab stub=0x0005C9E2:{-1|0|-1|2} stub=0x0004BDF5:{0|5|6|100}
// PON_TEST: stub=0x0009C34F:{1|0|1} stub=0x00098C7F:{1|1|0}
PON_FUNC(0x0001F145) void Cs_FightAIBase(LsActor* actor) {
    LsAgent* agent = actor->brain->agent;
    if (actor->rightWeapon == NULL && actor->m_094 > 30 && actor->leftWeapon != NULL &&
        !(g_lsGame_002EEC54->player->brain->m_0B0 & 0x8000)) {
        actor->leftWeapon->m_flags88 |= 0x40000000;
        if (actor->ai != NULL)
            actor->ai->m_5F0(9, actor->ai, 0);
    }
    if (actor->leftWeapon == NULL) {
        if (actor->m_094 > 30 && actor->ai != NULL && actor->ai->fightAI != NULL &&
            !(g_lsGame_002EEC54->player->brain->m_0B0 & 0x8000)) {
            if (actor->ai->fightAI->m_04 == 0)
                RimTrace("Error!! Fight AI Has no base!!!\n");
            else if (actor->ai->fightAI->FindMoodLayer(0xEB) == -1)
                actor->ai->fightAI->AddMoodLayer(0xEB, true);
        }
    }
    if (actor->leftWeapon != NULL) {
        if (actor->ai != NULL && actor->ai->fightAI != NULL && actor->ai->fightAI->m_04 != 0 &&
            actor->ai->fightAI->FindMoodLayer(0xEB) != -1) {
            actor->ai->fightAI->RemoveMoodLayer(0xEB);
            if (agent->brain->m_315 == 9 && !(agent->m_009 & 0xF) && agent->m_33C)
                agent->Fn_00097945(0, 0, 0);
        }
    }
    if (actor->leftWeapon != NULL && actor->brain->m_1B4 != NULL && Random_Range_0004BDF5(0, 1000) < 6) {
        LsAgent* a = actor->brain->agent;
        if (!a->m_33C && a->m_490 == a->m_494 && a->m_2A8 != 4 &&
            a->Fn_0009C34F(a->brain->m_1B4->brain, -1, 0x14) && a->Fn_00098C7F(&a->brain->m_1B4->pos, 9, 40.0f)) {
            LsActor* target = a->brain->m_1B4;
            a->EnqueueAt_00099AEB(target->pos, 9, (s32)target);
        }
    }
}
