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
#include <pon/crt.h>

#include "unknown/SXAlloc.h"
#include "Matrix/Scripts/MainScript.h"

// Hides a pointer's value from the optimiser, so a NULL test the original makes
// after a dereference stays (clang would drop it).
#define CS_OPAQUE(p) __asm__("" : "+r"(p))

// ---- views -----------------------------------------------------------------------------------
// The "ActorLocalVar" at actor +0x164: each script has its own variables after
// the two words every script keeps (8, 0xC or 0x2C bytes in this file).
struct LsActorLocalVar {
    LsScriptFn update;           // 0x00: the state's +0x1C
    LsScriptFn callback;         // 0x04: the state's +0x20

    void Script_0001F373(LsGame* game, LsActor* actor);
    void Script_0001F49C(LsGame* game, LsActor* actor);
    void Script_0001F61B(LsGame* game, LsActor* actor);
    void Script_0001F75A(LsGame* game, LsActor* actor);
    void Script_0001F879(LsGame* game, LsActor* actor);
    void Script_0001F998(LsGame* game, LsActor* actor);
    void Script_0001FBF1(LsGame* game, LsActor* actor);
    void Script_0001FD10(LsGame* game, LsActor* actor);
    void Script_0001FE2F(LsGame* game, LsActor* actor);
    void Script_0001FF61(LsGame* game, LsActor* actor);
    void Script_000200BA(LsGame* game, LsActor* actor);
    void Script_000201E5(LsGame* game, LsActor* actor);
    void Script_00020341(LsGame* game, LsActor* actor);
    void Script_0002046A(LsGame* game, LsActor* actor);
    void Script_000205F3(LsGame* game, LsActor* actor);
    void Script_0002071C(LsGame* game, LsActor* actor);
    void Script_00020845(LsGame* game, LsActor* actor);
    void Script_00020973(LsGame* game, LsActor* actor);
    void Script_00020A9C(LsGame* game, LsActor* actor);
    void Script_00020B99(LsGame* game, LsActor* actor);
    void Script_00020DFB(LsGame* game, LsActor* actor);
    void Script_0002109C(LsGame* game, LsActor* actor);
    void Script_00021140(LsGame* game, LsActor* actor);
    void Script_00021223(LsGame* game, LsActor* actor);
    void Script_00021342(LsGame* game, LsActor* actor);
    void Script_0002138D(LsGame* game, LsActor* actor);
    void Script_0002147B(LsGame* game, LsActor* actor);
    void Script_0002159A(LsGame* game, LsActor* actor);
    void Script_000234C2(LsGame* game, LsActor* actor);
};
PON_SIZE(LsActorLocalVar, 8);

// 0xC bytes: the game clock when the script started.
struct CsClockVars : LsActorLocalVar {
    s32 start;                   // 0x08

    void Script_0001FAB7(LsGame* game, LsActor* actor);
    void Script_00020CB8(LsGame* game, LsActor* actor);
};
PON_SIZE(CsClockVars, 0xC);

// 0x2C bytes: the variables of 0x00022427.
struct CsVars2C : LsActorLocalVar {
    u8 m_08;                     // 0x08
    f32 m_0C;                    // 0x0C: 15 at start
    f32 m_10;                    // 0x10: 15 at start
    Vec3 m_14;                   // 0x14
    Vec3 m_20;                   // 0x20

    void Script_00020F24(LsGame* game, LsActor* actor);
};
PON_SIZE(CsVars2C, 0x2C);

// ---- other modules ---------------------------------------------------------------------------
void RimTrace(const char* format, ...);                     // 0x00117227 (RimTrace.h, which clashes
PON_REF(0x00117227, &RimTrace);                             // with LevelScript.h's Stub_000187A3)
void AI_SetRouteFlags_00086B4E(LsActor* actor, u32 flags);   // AIHeader.cpp's AI_SetRouteFlags
PON_REF(0x00086B4E, &AI_SetRouteFlags_00086B4E);
s32 Random_Range_0004BDF5(s32 lo, s32 hi);
PON_REF(0x0004BDF5, &Random_Range_0004BDF5);
PON_REF(0x0009C34F, &LsAgent::Fn_0009C34F);
x87 Vec3_DistanceSq_00017DC0(const Vec3* a, const Vec3* b);   // B13 file; returned in ST0
PON_REF(0x00017DC0, &Vec3_DistanceSq_00017DC0);
PON_REF(0x00098C7F, &LsAgent::Fn_00098C7F);

// ---- agent flag helpers ----------------------------------------------------------------------
// PON_TEST: args=ptr ret=void poke=0x4000026C:0x40800000 poke=0x4080005C:0x40900000
PON_FUNC(0x0001F0AE) void Cs_AddFlags30000000(LsActor* actor) {
    actor->brain->agent->AddFlags_00017B23(0x30000000);
}

// PON_TEST: args=ptr ret=void poke=0x4000026C:0x40800000 poke=0x4080005C:0x40900000
PON_FUNC(0x0001F0C6) void Cs_LockAndAddFlags(LsActor* actor) {
    actor->brain->agent->SetLock_0009BE11(0x4000000, 0, NULL);
    actor->brain->agent->AddFlags_00017B23(0x2004);
    actor->brain->agent->AddFlags_00017B23(0x4000);
    actor->brain->agent->AddFlags_00017B23(0x20000000);
    actor->brain->agent->m_336 |= 0xC0;
}

// PON_TEST: args=ptr ret=void poke=0x4000026C:0x40800000 poke=0x4080005C:0x40900000
PON_FUNC(0x0001F12D) void Cs_AddFlags2004(LsActor* actor) {
    actor->brain->agent->AddFlags_00017B23(0x2004);
}

// Drops the left weapon's +0x8B bit 6 (an AI callback with id 9) after 30 frames
// when the right hand is empty; without a left weapon, gives the fight AI mood
// layer 0xEB ("Error!! Fight AI Has no base!!!" when its +0x04 is 0); with one,
// removes the layer and now and then (6 in 1000) walks to the target.
// PON_FIXTURE fab: poke=0x4000026C:0x40800000 poke=0x4080005C:0x40900000 poke=0x40000278:{0x40A00000|0x40A00000|0}
// PON_FIXTURE fab: poke=0x40A00864:{0x40B00000|0x40B00000|0} poke=0x40B00004:{1|0|1|1} poke=0x40000194:{31|30|0x100}
// PON_FIXTURE fab: poke=0x40000520:{0|0|0x40C00000} poke=0x4000051C:{0x40D00000|0|0x40D00000}
// PON_FIXTURE fab: poke=0x002EEC54:0x41300000 poke=0x41300144:0x40E00000 poke=0x40E0016C:0x40F00000
// PON_FIXTURE fab: poke=0x40F000B0:{0|0|0x8000|0} poke=0x40900280:0x41000000 poke=0x41000314:{0x900|0x900|0x800}
// PON_FIXTURE fab: poke=0x40900008:{0|0x1000|0} poke=0x4090033C:{1|0|0} poke=0x408001B4:{0x41100000|0}
// PON_FIXTURE fab: poke=0x40900490:{5|5|5|6} poke=0x40900494:5 poke=0x409002A8:{0|4|0|0}
// PON_FIXTURE fab: poke=0x410001B4:0x41100000 poke=0x4110016C:0x41200000
// PON_TEST: args=ptr ret=void seeds=256 use=fab stub=0x0005C9E2:{-1|0|-1|2} stub=0x0004BDF5:{0|5|6|100}
// PON_TEST: stub=0x0009C34F:{1|0|1|1} stub=0x00098C7F:{1|1|0|1}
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

// ---- the character scripts ---------------------------------------------------------------------
int Cs_Update_000220E1(LsGame* game, LsActor* actor, LsState* state);
int Cs_Fn_000222BB(LsGame* game, LsActor* actor, LsState* state, s32* start);
int Cs_Fn_00022427(LsGame* game, LsActor* actor, LsState* state, u8* a4, f32* a5, f32* a6, Vec3* a7, Vec3* a8);
PON_REF(0x000220E1, &Cs_Update_000220E1);
PON_REF(0x000222BB, &Cs_Fn_000222BB);
PON_REF(0x00022427, &Cs_Fn_00022427);
// The empty script function with a fourth argument (the linker folded this
// script's helper into Stub_000187A3).
int CsEmpty4_000187A3(LsGame* game, LsActor* actor, LsState* state, s32* start);
PON_REF(0x000187A3, &CsEmpty4_000187A3);

// Every script starts like this: the state keeps the brain and the two saved
// words; a negative frame count is reset (the script does nothing more then).
// (The original also reads game->clock while the frame count is positive and
// ignores it: an empty test.)
static inline bool Cs_Enter(LsActorLocalVar* self, LsActor* actor, LsState* st) {
    st->brain = actor->brain;
    st->update = self->update;
    st->callback = self->callback;
    if (actor->m_094 < 0) {
        actor->m_094 = 0;
        actor->m_098 = 0.0f;
        return false;
    }
    return true;
}

// First frame: the brain's behaviour (the level getter's id) and flags.
static inline void Cs_InitBrain(LsActor* actor, LsBrain* brain, s32 behaviour, u32 flags) {
    actor->m_458 = 1.0f;
    brain->m_0B8 = behaviour;
    brain->m_0C0 = 5000.0f;
    brain->m_2D4 |= flags;
    brain->m_0B0 |= 0x40;
    if (brain->m_18E == 0)
        AI_SetRouteFlags_00086B4E(actor, 0x40000);
}

// First frame: ask the level for the actor's callback, keep it, run it.
static inline void Cs_Start(LsActorLocalVar* self, LsGame* game, LsActor* actor, LsState* st) {
    st->callback = Script_GetActorScript(game, actor, st);
    self->update = st->update;
    self->callback = st->callback;
    if (st->callback != NULL && game != NULL)
        st->callback(game, actor, st);
}

static inline void Cs_RunCallback(LsGame* game, LsActor* actor, LsState* st) {
    if (st->callback != NULL && game != NULL)
        st->callback(game, actor, st);
}

static inline void Cs_Leave(LsActorLocalVar* self, LsState* st) {
    self->update = st->update;
    self->callback = st->callback;
}

// Later frames: the common character update, then the callback.
static inline void Cs_Frame(LsActorLocalVar* self, LsGame* game, LsActor* actor, LsState* st) {
    Cs_Update_000220E1(game, actor, st);
    Cs_RunCallback(game, actor, st);
    Cs_Leave(self, st);
}

// The scripts' tests: frame counts -1 / 0 / 5, an empty or set route word, a
// getter result of NULL or a function; the state's brain and saved words are
// checked where the getter and the update receive it.
// PON_FIXTURE cs: poke=0x40100194:{-1|0|0|0|5|5} poke=0x4010026C:0x40800000 poke=0x4080018C:{0|0x10000|0}
// PON_FIXTURE cs: poke=0x4F000100:{0|0x00018760} poke=0x4F000104:{0|0x0001F06B|0x0001F08D}
// PON_FIXTURE cs: stub=0x000245C3:{0|0x0001F06B|0x0001F08D} poke=0x40000104:{0|1}
// PON_FIXTURE cs: deref=0x000245C3:2@0x10:4 deref=0x000245C3:2@0x1C:8 deref=0x000220E1:2@0x10:4 deref=0x000220E1:2@0x1C:8

// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x0001F373) void LsActorLocalVar::Script_0001F373(LsGame* game, LsActor* actor) {
    LsState st;
    if (!Cs_Enter(this, actor, &st))
        return;
    if (actor->m_094 == 0) {
        Cs_AddFlags30000000(actor);
        Cs_InitBrain(actor, st.brain, 0x4000000, 0x5680F);
        Cs_Start(this, game, actor, &st);
    } else {
        Cs_Frame(this, game, actor, &st);
    }
}

// Walks after the player when the player is more than 350 units away (squared
// 122500) and the agent's queue is empty.
// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=128 use=cs poke=0x4080005C:0x40900000
// PON_TEST: poke=0x40000244:{0x40300000|0x40300000|0} poke=0x4030024C:7 poke=0x40900490:{3|3|4} poke=0x40900494:3
// PON_TEST: stub=0x00017DC0:f{0|122500|122500.5|1e9|nan}
PON_FUNC(0x0001F49C) void LsActorLocalVar::Script_0001F49C(LsGame* game, LsActor* actor) {
    LsState st;
    if (!Cs_Enter(this, actor, &st))
        return;
    LsAgent* agent = actor->brain->agent;
    if (actor->m_094 == 0) {
        actor->m_458 = 1.0f;
        st.brain->m_2D4 |= 0x5680F;
        st.brain->m_0B0 |= 0x40;
        if (st.brain->m_18E == 0)
            AI_SetRouteFlags_00086B4E(actor, 0x40000);
        Cs_Start(this, game, actor, &st);
        actor->brain->agent->SetLock_0009BE11(0xFFF00, 0, this);
    } else {
        LsActor* player = g_lsGame_002EEC54->player;
        if (player != NULL && agent->m_490 == agent->m_494 &&
            Vec3_DistanceSq_00017DC0(&actor->pos, &player->pos) > (x87)122500.0f)
            agent->Enqueue_0009A013(7, player->m_14C, 0, 1);
        Cs_Frame(this, game, actor, &st);
    }
}

// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x0001F61B) void LsActorLocalVar::Script_0001F61B(LsGame* game, LsActor* actor) {
    LsState st;
    if (!Cs_Enter(this, actor, &st))
        return;
    if (actor->m_094 == 0) {
        Cs_InitBrain(actor, st.brain, 0x4004000, 0x5680F);
        Cs_Start(this, game, actor, &st);
    } else {
        actor->m_150 = 800.0f;
        actor->m_154 = 5000.0f;
        Cs_Frame(this, game, actor, &st);
    }
}

// The plain scripts: behaviour and brain flags only.
#define CS_PLAIN_SCRIPT(Name, behaviour, flags)                       \
    void LsActorLocalVar::Name(LsGame* game, LsActor* actor) {       \
        LsState st;                                                   \
        if (!Cs_Enter(this, actor, &st))                              \
            return;                                                   \
        if (actor->m_094 == 0) {                                      \
            Cs_InitBrain(actor, st.brain, behaviour, flags);          \
            Cs_Start(this, game, actor, &st);                         \
        } else {                                                      \
            Cs_Frame(this, game, actor, &st);                         \
        }                                                             \
    }

// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x0001F75A) CS_PLAIN_SCRIPT(Script_0001F75A, 0x4004000, 0x5680F)
// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x0001F879) CS_PLAIN_SCRIPT(Script_0001F879, 0x14000000, 0x5680F)
// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x0001F998) CS_PLAIN_SCRIPT(Script_0001F998, 0x4000080, 0x1200B)

// Keeps the game clock of its first frame and passes it to a helper the linker
// folded into the empty Stub_000187A3.
// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs poke=0x002EEC54:0x40400000 poke=0x40400104:{7|0x1234}
PON_FUNC(0x0001FAB7) void CsClockVars::Script_0001FAB7(LsGame* game, LsActor* actor) {
    LsState st;
    if (!Cs_Enter(this, actor, &st))
        return;
    if (actor->m_094 == 0) {
        start = g_lsGame_002EEC54->clock;
        Cs_InitBrain(actor, st.brain, 0x4000000, 0x5680F);
        Cs_Start(this, game, actor, &st);
    } else {
        Cs_Update_000220E1(game, actor, &st);
        CsEmpty4_000187A3(game, actor, &st, &start);
        Cs_RunCallback(game, actor, &st);
        Cs_Leave(this, &st);
    }
}

// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x0001FBF1) CS_PLAIN_SCRIPT(Script_0001FBF1, 0x4000000, 0x5680F)
// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x0001FD10) CS_PLAIN_SCRIPT(Script_0001FD10, 4, 0x5680F)

// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x0001FE2F) void LsActorLocalVar::Script_0001FE2F(LsGame* game, LsActor* actor) {
    LsState st;
    if (!Cs_Enter(this, actor, &st))
        return;
    if (actor->m_094 == 0) {
        actor->brain->m_328 = 1;
        Cs_InitBrain(actor, st.brain, 4, 0x5680F);
        Cs_Start(this, game, actor, &st);
    } else {
        Cs_Frame(this, game, actor, &st);
    }
}

// Fighters with grenade index 2 / 0: the fight AI's base mood (0x0001F145) every
// frame unless the AI is out of the fight.
// PON_FIXTURE fab2: poke=0x40100278:{0x40A00000|0x40A00000|0} poke=0x40A005D4:{0|0x200|0x400000|0}
// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=128 use=cs,fab2 poke=0x4080005C:0x40900000
PON_FUNC(0x0001FF61) void LsActorLocalVar::Script_0001FF61(LsGame* game, LsActor* actor) {
    LsState st;
    if (!Cs_Enter(this, actor, &st))
        return;
    st.brain->agent->m_336 |= 0x80;
    if (actor->m_094 == 0) {
        actor->brain->m_328 = 2;
        Cs_InitBrain(actor, st.brain, 4, 0x5680F);
        Cs_Start(this, game, actor, &st);
    } else {
        if (actor->ai != NULL && !(actor->ai->m_flags5D4 & 0x400200))
            Cs_FightAIBase(actor);
        Cs_Frame(this, game, actor, &st);
    }
}

// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x000200BA) void LsActorLocalVar::Script_000200BA(LsGame* game, LsActor* actor) {
    LsState st;
    if (!Cs_Enter(this, actor, &st))
        return;
    if (actor->m_094 == 0) {
        actor->brain->m_328 = 0;
        Cs_InitBrain(actor, st.brain, 4, 0x5680F);
        Cs_Start(this, game, actor, &st);
    } else {
        Cs_Frame(this, game, actor, &st);
    }
}

// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=128 use=cs,fab2 poke=0x4080005C:0x40900000
PON_FUNC(0x000201E5) void LsActorLocalVar::Script_000201E5(LsGame* game, LsActor* actor) {
    LsState st;
    if (!Cs_Enter(this, actor, &st))
        return;
    if (actor->m_094 == 0) {
        Cs_InitBrain(actor, st.brain, 4, 0x5680F);
        Cs_Start(this, game, actor, &st);
        actor->brain->m_328 = 2;
        actor->brain->agent->m_336 |= 0x80;
    } else {
        if (actor->ai != NULL && !(actor->ai->m_flags5D4 & 0x400200))
            Cs_FightAIBase(actor);
        Cs_Frame(this, game, actor, &st);
    }
}

// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x00020341) void LsActorLocalVar::Script_00020341(LsGame* game, LsActor* actor) {
    LsState st;
    if (!Cs_Enter(this, actor, &st))
        return;
    if (actor->m_094 == 0) {
        actor->m_458 = 1.0f;
        Cs_LockAndAddFlags(actor);
        Cs_InitBrain(actor, st.brain, 0x8000, 0x5680F);
        Cs_Start(this, game, actor, &st);
    } else {
        Cs_Frame(this, game, actor, &st);
    }
}

// With debug settings +0x314 == 4 the AI's +0x5D4 bit 11 is cleared during the
// update and set again afterwards.
// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=128 use=cs poke=0x002EF594:0x40500000
// PON_TEST: poke=0x40500314:{4|4|0} poke=0x40100278:{0x40A00000|0x40A00000|0} poke=0x40A005D4:{0|0x800|0x880}
// PON_TEST: deref=0x000220E1:*0x40A005D4:4
PON_FUNC(0x0002046A) void LsActorLocalVar::Script_0002046A(LsGame* game, LsActor* actor) {
    LsState st;
    if (!Cs_Enter(this, actor, &st))
        return;
    if (actor->m_094 == 0) {
        actor->m_458 = 1.0f;
        Cs_LockAndAddFlags(actor);
        Cs_InitBrain(actor, st.brain, 0x100, 0x5680F);
        Cs_Start(this, game, actor, &st);
        return;
    }
    if (g_lsDebug_002EF594->m_314 == 4 && actor->ai != NULL) {
        u8 was = (actor->ai->m_flags5D4 >> 11) & 1;
        if (was)
            actor->ai->m_flags5D4 &= ~0x800u;
        Cs_Update_000220E1(game, actor, &st);
        if (was)
            actor->ai->m_flags5D4 |= 0x800;
    } else {
        Cs_Update_000220E1(game, actor, &st);
    }
    Cs_RunCallback(game, actor, &st);
    Cs_Leave(this, &st);
}

// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x000205F3) void LsActorLocalVar::Script_000205F3(LsGame* game, LsActor* actor) {
    LsState st;
    if (!Cs_Enter(this, actor, &st))
        return;
    if (actor->m_094 == 0) {
        actor->m_458 = 1.0f;
        Cs_LockAndAddFlags(actor);
        Cs_InitBrain(actor, st.brain, 0x100, 0x5680F);
        Cs_Start(this, game, actor, &st);
    } else {
        Cs_Frame(this, game, actor, &st);
    }
}

// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x0002071C) void LsActorLocalVar::Script_0002071C(LsGame* game, LsActor* actor) {
    LsState st;
    if (!Cs_Enter(this, actor, &st))
        return;
    if (actor->m_094 == 0) {
        Cs_LockAndAddFlags(actor);
        Cs_InitBrain(actor, st.brain, 0x100, 0x5680F);
        Cs_Start(this, game, actor, &st);
    } else {
        Cs_Frame(this, game, actor, &st);
    }
}

// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x00020845) void LsActorLocalVar::Script_00020845(LsGame* game, LsActor* actor) {
    LsState st;
    if (!Cs_Enter(this, actor, &st))
        return;
    if (actor->m_094 == 0) {
        actor->brain->m_328 = 0;
        Cs_InitBrain(actor, st.brain, 0x80, 0x5680F);
        Cs_Start(this, game, actor, &st);
    } else {
        Cs_Frame(this, game, actor, &st);
    }
}

// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x00020973) void LsActorLocalVar::Script_00020973(LsGame* game, LsActor* actor) {
    LsState st;
    if (!Cs_Enter(this, actor, &st))
        return;
    if (actor->m_094 == 0) {
        actor->m_458 = 1.0f;
        Cs_AddFlags2004(actor);
        Cs_InitBrain(actor, st.brain, 0x8000, 0x5680F);
        Cs_Start(this, game, actor, &st);
    } else {
        Cs_Frame(this, game, actor, &st);
    }
}

// Keeps the getter's callback without running it on the first frame; the route
// flags are set whatever the route word holds.
// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x00020A9C) void LsActorLocalVar::Script_00020A9C(LsGame* game, LsActor* actor) {
    LsState st;
    if (!Cs_Enter(this, actor, &st))
        return;
    if (actor->m_094 == 0) {
        actor->m_458 = 1.0f;
        Cs_AddFlags2004(actor);
        st.brain->m_0B8 = 0x8000;
        st.brain->m_0C0 = 5000.0f;
        AI_SetRouteFlags_00086B4E(actor, 0x40000);
        st.brain->m_2D4 |= 0x5680F;
        st.brain->m_0B0 |= 0x40;
        LsScriptFn callback = Script_GetActorScript(game, actor, &st);
        update = st.update;
        this->callback = callback;
    } else {
        Cs_Frame(this, game, actor, &st);
    }
}

// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x00020B99) CS_PLAIN_SCRIPT(Script_00020B99, 0x100, 0x5680F)

// Like 0x0001FAB7 with a real helper (0x000222BB).
// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs poke=0x002EEC54:0x40400000 poke=0x40400104:{7|0x1234}
PON_FUNC(0x00020CB8) void CsClockVars::Script_00020CB8(LsGame* game, LsActor* actor) {
    LsState st;
    if (!Cs_Enter(this, actor, &st))
        return;
    if (actor->m_094 == 0) {
        start = g_lsGame_002EEC54->clock;
        actor->m_458 = 1.0f;
        Cs_AddFlags2004(actor);
        Cs_InitBrain(actor, st.brain, 0x100, 0x5680F);
        Cs_Start(this, game, actor, &st);
    } else {
        Cs_Update_000220E1(game, actor, &st);
        Cs_Fn_000222BB(game, actor, &st, &start);
        Cs_RunCallback(game, actor, &st);
        Cs_Leave(this, &st);
    }
}

// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x00020DFB) void LsActorLocalVar::Script_00020DFB(LsGame* game, LsActor* actor) {
    LsState st;
    if (!Cs_Enter(this, actor, &st))
        return;
    if (actor->m_094 == 0) {
        actor->m_458 = 1.0f;
        Cs_AddFlags2004(actor);
        Cs_InitBrain(actor, st.brain, 0x100, 0x5680F);
        Cs_Start(this, game, actor, &st);
    } else {
        Cs_Frame(this, game, actor, &st);
    }
}

// Runs 0x00022427 on its variables after the callback.
// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x00020F24) void CsVars2C::Script_00020F24(LsGame* game, LsActor* actor) {
    LsState st;
    if (!Cs_Enter(this, actor, &st))
        return;
    if (actor->m_094 == 0) {
        m_0C = 15.0f;
        m_10 = 15.0f;
        m_08 = 0;
        m_14.x = 0.0f;
        m_14.y = 0.0f;
        m_14.z = 0.0f;
        m_20.x = 0.0f;
        m_20.y = 0.0f;
        m_20.z = 0.0f;
        Cs_InitBrain(actor, st.brain, 0x100, 0x5680F);
        Cs_Start(this, game, actor, &st);
    } else {
        Cs_Update_000220E1(game, actor, &st);
        Cs_RunCallback(game, actor, &st);
        Cs_Fn_00022427(game, actor, &st, &m_08, &m_0C, &m_10, &m_14, &m_20);
        Cs_Leave(this, &st);
    }
}

// No brain set-up; the first frame keeps the getter's callback and goes on
// like any other frame.
// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x0002109C) void LsActorLocalVar::Script_0002109C(LsGame* game, LsActor* actor) {
    LsState st;
    if (!Cs_Enter(this, actor, &st))
        return;
    if (actor->m_094 == 0) {
        st.callback = Script_GetActorScript(game, actor, &st);
        update = st.update;
        callback = st.callback;
    }
    Cs_Frame(this, game, actor, &st);
}

// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x00021140) void LsActorLocalVar::Script_00021140(LsGame* game, LsActor* actor) {
    LsState st;
    if (!Cs_Enter(this, actor, &st))
        return;
    if (actor->m_094 == 0) {
        actor->m_458 = 0.0f;
        st.brain->m_0B8 = 0x80;
        st.brain->m_0C0 = 5000.0f;
        st.brain->m_2D4 |= 0x402011;
        AI_SetRouteFlags_00086B4E(actor, 0x40000);
        LsScriptFn callback = Script_GetActorScript(game, actor, &st);
        update = st.update;
        this->callback = callback;
    } else {
        Cs_Frame(this, game, actor, &st);
    }
}

// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x00021223) CS_PLAIN_SCRIPT(Script_00021223, 0x80, 0x5680F)

// Only clears the brain's +0x2D4 flags on the first frame.
// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x00021342) void LsActorLocalVar::Script_00021342(LsGame* game, LsActor* actor) {
    LsBrain* brain = actor->brain;
    if (actor->m_094 < 0) {
        actor->m_094 = 0;
        actor->m_098 = 0.0f;
    } else if (actor->m_094 == 0) {
        brain->m_2D4 = 0;
    }
}

// No common update: only the callback runs after the first frame.
#define CS_CALLBACK_SCRIPT(Name, behaviour)                           \
    void LsActorLocalVar::Name(LsGame* game, LsActor* actor) {       \
        LsState st;                                                   \
        if (!Cs_Enter(this, actor, &st))                              \
            return;                                                   \
        if (actor->m_094 == 0) {                                      \
            actor->m_458 = 1.0f;                                      \
            st.brain->m_0B8 = behaviour;                              \
            st.brain->m_0C0 = 5000.0f;                                \
            st.brain->m_0C4 = 1.0f;                                   \
            st.brain->m_2D4 = 0;                                      \
            Cs_Start(this, game, actor, &st);                         \
        } else {                                                      \
            Cs_RunCallback(game, actor, &st);                         \
            Cs_Leave(this, &st);                                      \
        }                                                             \
    }

// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x0002138D) CS_CALLBACK_SCRIPT(Script_0002138D, 0x80)
// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x0002147B) CS_PLAIN_SCRIPT(Script_0002147B, 4, 0x205680F)
// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x0002159A) CS_CALLBACK_SCRIPT(Script_0002159A, 8)

// ---- the creators (the character records' script functions, +0x24) -------------------------------
// Allocates the actor's ActorLocalVar ("ActorLocalVar", cleared) on first use
// and runs the character's script on it.
template <class T>
static inline void Cs_Create(LsGame* game, LsActor* actor, void (T::*script)(LsGame*, LsActor*)) {
    if (actor->localVar == NULL) {
        actor->localVar = (LsActorLocalVar*)g_pfnAlloc(sizeof(T), "ActorLocalVar");
        memset(actor->localVar, 0, sizeof(T));
    }
    (((T*)actor->localVar)->*script)(game, actor);
}

// PON_FIXTURE create: poke=0x40100264:{0|0|0x4F000100} poke=0x002EFB00:0x00046AC8 stub=0x00046AC8:0x40800100
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021688) void Cs_Create_00021688(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_0001F373);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x000216C8) void Cs_Create_000216C8(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_0001F49C);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021708) void Cs_Create_00021708(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_0002071C);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021748) void Cs_Create_00021748(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_0001F75A);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021788) void Cs_Create_00021788(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_0001F61B);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x000217C8) void Cs_Create_000217C8(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_0001F879);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021808) void Cs_Create_00021808(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_00021223);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021848) void Cs_Create_00021848(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_0001F998);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021888) void Cs_Create_00021888(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<CsClockVars>(game, actor, &CsClockVars::Script_0001FAB7);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x000218C8) void Cs_Create_000218C8(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_0001FBF1);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021908) void Cs_Create_00021908(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_0001FE2F);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021948) void Cs_Create_00021948(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_0001FF61);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021988) void Cs_Create_00021988(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_000200BA);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x000219C8) void Cs_Create_000219C8(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_000201E5);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021A08) void Cs_Create_00021A08(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_00020341);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021A48) void Cs_Create_00021A48(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_0002046A);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021A88) void Cs_Create_00021A88(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_000205F3);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021AC8) void Cs_Create_00021AC8(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_00020845);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021B08) void Cs_Create_00021B08(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_00020973);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021B48) void Cs_Create_00021B48(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_00020A9C);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021B88) void Cs_Create_00021B88(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_00020B99);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021BC8) void Cs_Create_00021BC8(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<CsClockVars>(game, actor, &CsClockVars::Script_00020CB8);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021C08) void Cs_Create_00021C08(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_00020DFB);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021C48) void Cs_Create_00021C48(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<CsVars2C>(game, actor, &CsVars2C::Script_00020F24);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021C88) void Cs_Create_00021C88(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_0002109C);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021CC8) void Cs_Create_00021CC8(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_00021140);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021D08) void Cs_Create_00021D08(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_00021342);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021D48) void Cs_Create_00021D48(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_0002138D);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021D88) void Cs_Create_00021D88(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_0002147B);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021DC8) void Cs_Create_00021DC8(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_0001FD10);
}
// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x00021E08) void Cs_Create_00021E08(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_0002159A);
}

// ---- the common character update ------------------------------------------------------------------
// The difficulty table (0x002D09B8): 3 classes x 26 stats per difficulty level
// (0x002D0D60). Names descriptive.
extern f32 g_csStatTable_002D09B8[];
PON_REF(0x002D09B8, &g_csStatTable_002D09B8);
extern s32 g_csDifficulty_002D0D60;
PON_REF(0x002D0D60, &g_csDifficulty_002D0D60);
extern f32 g_csFrameTime_002EED2C;   // frame time (other files: g_sgFrameTime_002EED2C)
PON_REF(0x002EED2C, &g_csFrameTime_002EED2C);
extern f32 g_csFrameRate_002EECA4;   // other files: g_aiFrameTime_002EECA4 (viewport +0x2B0 is divided by it)
PON_REF(0x002EECA4, &g_csFrameRate_002EECA4);

// Other modules (thiscall; names descriptive).
void __thiscall Cs_AI_PlayEffect_00080328(LsActorAI* ai, s32 anim, f32 a, f32 b);   // SX2CharacterController.h
PON_REF(0x00080328, &Cs_AI_PlayEffect_00080328);
void __thiscall Cs_AI_Fn_0008000B(LsActorAI* ai, s32 anim, s32 a2, s32 a3, s32 a4);
PON_REF(0x0008000B, &Cs_AI_Fn_0008000B);
void __thiscall Cs_Actor_AddHealth_000B4C89(LsActor* actor, f32 amount);
PON_REF(0x000B4C89, &Cs_Actor_AddHealth_000B4C89);
PON_REF(0x000925B2, &LsBrain::Fn_000925B2);
PON_REF(0x00083595, &LsBrain::WeaponCheck_00083595);
void __thiscall Cs_Inventory_ReleaseSpare_0003B31F(void* inventory, LsActor* owner);   // Inventory.cpp
PON_REF(0x0003B31F, &Cs_Inventory_ReleaseSpare_0003B31F);
// MainScript.cpp's range (ScriptSetup.cpp): an animation id of the actor (thiscall).
s32 __thiscall Cs_Actor_Fn_0002B8B6(LsActor* actor);
PON_REF(0x0002B8B6, &Cs_Actor_Fn_0002B8B6);
// The shared empty function (DebugDrawSweep): called with (game, actor, colour).
void Cs_DebugDraw_00023ECD(LsGame* game, LsActor* actor, s32 colour);
PON_REF(0x00023ECD, &Cs_DebugDraw_00023ECD);

int Cs_Fn_00022992(LsGame* game, LsActor* actor, LsState* state);
int Cs_Fn_00022AC3(LsGame* game, LsActor* actor, LsState* state);
PON_REF(0x00022992, &Cs_Fn_00022992);
PON_REF(0x00022AC3, &Cs_Fn_00022AC3);

// The difficulty class of an agent kind (agent +0x98): 6 -> 0; 1, 5, 8 -> 1; others 2.
// PON_TEST: args={0|1|2|3|4|5|6|7|8|9|-1} ret=int
PON_FUNC(0x00021E48) s32 Cs_DifficultyClass(s32 kind) {
    if (kind == 6)
        return 0;
    if (kind == 5 || kind == 1 || kind == 8)
        return 1;
    return 2;
}

// Stat `index` of the brain's agent at the current difficulty (left in ST0).
// PON_TEST: args=ptr,{0|8|14|25} ret=double poke=0x4000015C:0x40800000 poke=0x40800098:{1|6|3}
// PON_TEST: poke=0x002D0D60:{0|1|2}
PON_FUNC(0x00021E6B) x87 Cs_Stat(LsBrain* brain, s32 index) {
    return g_csStatTable_002D09B8[(Cs_DifficultyClass(brain->agent->m_098) + g_csDifficulty_002D0D60 * 3) * 26 + index];
}

// The weapon in the right hand fires in bursts: +0x122 counts shots up to the
// stats' +0x7C (while actor +0xA0 bit 18 is set it counts first and then clears
// the bit), then +0x124 counts a pause of stat 14 x stats +0x80 frames before
// both restart. (Only the fourth argument is used.)
// PON_FIXTURE burst: poke=0x40300520:{0|0x40400000|0x40400000|0x40400000} poke=0x4040043C:{0|0x40500000|0x40500000}
// PON_FIXTURE burst: poke=0x40500128:0x40600000 poke=0x4060007C:{3|5} poke=0x40600080:{2|10}
// PON_FIXTURE burst: poke=0x40500120:{0x20000|0x30000|0x50000|0x40000|0x60000|0x00010003|0x00050002}
// PON_FIXTURE burst: poke=0x40500124:{0|2|5|0x10|0x14|0x15|0xFFFF}
// PON_FIXTURE burst: poke=0x403001A0:{0|0x40000|0x40001} poke=0x4030026C:0x40800000 poke=0x4080005C:0x40900000
// PON_FIXTURE burst: poke=0x40900098:{1|6|3} stub=0x00021E6B:f{0.5|1|2.75|1e10}
// PON_TEST: args=ptr,ptr,ptr,ptr ret=int seeds=128 use=burst
PON_FUNC(0x00021E99) int Cs_WeaponBurst(LsGame*, LsActor*, LsState*, LsActor* actor) {
    LsActor* weapon = actor->rightWeapon;
    if (weapon == NULL || weapon->weaponFX == NULL)
        return 0;
    LsWeaponStats* stats = weapon->weaponFX->stats;
    s32 shots = stats->m_7C;
    s32 pause = (s32)(s64)(Cs_Stat(actor->brain, 14) * (x87)stats->m_80);
    if (actor->m_flagsA0 & 0x40000) {
        if (weapon->weaponFX->m_122 < shots) {
            weapon->weaponFX->m_122++;
            return 0;
        }
        actor->m_flagsA0 &= ~0x40000u;
    } else if (weapon->weaponFX->m_122 < shots) {
        return 0;
    }
    weapon->weaponFX->m_124++;
    if (weapon->weaponFX->m_124 > pause) {
        weapon->weaponFX->m_124 = 0;
        weapon->weaponFX->m_122 = 0;
    }
    return 0;
}

// Plays the effect of a requested animation (actor +0x88 bit 7; the agent's kind 3
// with behaviour flag 14 plays 0xCE5 instead of +0x454, except for 0x4024 / 0x931
// / 0x3AE4), else starts animation 0xC8E while +0x464 runs; +0x464 counts down
// by the viewport's +0x2B0 / frame rate.
// PON_FIXTURE fx: poke=0x40100188:{0x80|0x80|0|0x10|0} poke=0x40100554:{0x4024|0x931|0x3AE4|7|7|7}
// PON_FIXTURE fx: poke=0x4010026C:0x40800000 poke=0x4080005C:0x40900000 poke=0x40900098:{3|3|2}
// PON_FIXTURE fx: poke=0x40900330:{0x4000|0|0x4000} poke=0x401004C8:{0|0x7FFF|0xFFFF8000|3} poke=0x40100278:0x40A00000
// PON_FIXTURE fx: poke=0x40A005D4:{0|0x200|0} poke=0x40100564:{0|0x3F800000|0x40000000|0xBF800000|0x7FC00000}
// PON_FIXTURE fx: poke=0x002EEC5C:0x40B00000 poke=0x40B002B0:{0x3F800000|0x3DCCCCCD|0x7FC00000}
// PON_FIXTURE fx: poke=0x002EECA4:{0x3F800000|0x41F00000} poke=0x002EEC54:0x40C00000 poke=0x40C00000:{0|0x10|0}
// PON_FIXTURE fx: stub=0x0002B8B6:{0xC8E|5|0}
// PON_TEST: args=ptr,ptr,ptr ret=int seeds=128 use=fx
PON_FUNC(0x00021F79) int Cs_UpdateEffects(LsGame* game, LsActor* actor, LsState*) {
    LsBrain* brain = actor->brain;
    if (actor->m_flags88 & 0x80) {
        s32 anim = actor->m_454;
        if (anim != 0x4024 && anim != 0x931 && anim != 0x3AE4 && brain->agent->m_098 == 3 &&
            ((brain->agent->m_flags330 >> 14) & 1)) {
            Cs_AI_PlayEffect_00080328(actor->ai, 0xCE5, 20.0f, (f32)actor->m_3C8);
        } else {
            Cs_AI_PlayEffect_00080328(actor->ai, anim, 20.0f, (f32)actor->m_3C8);
            Cs_DebugDraw_00023ECD(game, actor, g_lsViewport_002EEC5C->m_2B0 == g_csFrameRate_002EECA4 ? 0x2D : 0x38);
        }
        actor->m_flags88 &= ~0x80u;
    } else if (!(actor->ai->m_flags5D4 & 0x200) && !(actor->m_flags88 & 0x10) && actor->m_464 > 0.0f &&
               !(g_lsGame_002EEC54->m_000[0] & 0x10) && Cs_Actor_Fn_0002B8B6(actor) != 0xC8E) {
        Cs_AI_Fn_0008000B(actor->ai, 0xC8E, 0, 0, 0);
    }
    if (actor->m_464 > 0.0f)
        actor->m_464 -= g_lsViewport_002EEC5C->m_2B0 / g_csFrameRate_002EECA4;
    return 0;
}

// The common update of a character script (not the player's): health steps of
// the fight AI (+0x62 time, +0x64 amount) unless the level, the debug settings
// or the actor's state forbid them, the effects above, the brain's update,
// agent flags into the actor, weapon bursts, 0x00022992 / 0x00022AC3 and the
// inventory's spare slot.
// PON_FIXTURE upd: poke=0x40100194:{0|3|3|3|3} poke=0x002EEC54:0x40C00000 poke=0x40C00144:{0x40100100|0x40300000|0x40300000|0x40300000}
// PON_FIXTURE upd: poke=0x40C006AC:{0|0|0|0|1} poke=0x40100278:{0x40A00000|0x40A00000|0x40A00000|0x40A00000|0}
// PON_FIXTURE upd: poke=0x40A005D4:{0|0|0|0|0x400000|0x200} poke=0x002EF594:0x40D00000 poke=0x40D00314:{0|0|0|0|0|1}
// PON_FIXTURE upd: poke=0x40100188:{0|0|0|0|0x100000|0x80} poke=0x40A00684:{0|0|0|0|0|1} poke=0x401002A4:{0|0|0|0|0|1}
// PON_FIXTURE upd: poke=0x40A00864:{0x40B00000|0x40B00000|0x40B00000|0|0xFFFFFFF0} poke=0x40B00060:{0x00010000|0xFFF60000|0x00050000}
// PON_FIXTURE upd: poke=0x40B00064:{0|5|0xFFFF|7|3} poke=0x401002A8:{0|0x3F800000|0x42C80000|0x7FC00000|0x4479C000|0x3A83126F|0x3A83126F|0x3BA3D70B|0x3BA3D70B}
// PON_FIXTURE upd: poke=0x002EED2C:{0x3D088889|0x3F800000} stub=0x00021E6B:f{0.5|1|3.25|0.3|1.1|0.7}
// PON_FIXTURE upd: poke=0x4010026C:0x40800000 poke=0x4080005C:0x40900000 poke=0x4090032C:{0|4|8|12}
// PON_FIXTURE upd: stub=0x00083595:{0|1}
// PON_TEST: args=ptr,ptr,ptr ret=int seeds=512 use=upd
PON_FUNC(0x000220E1) int Cs_Update_000220E1(LsGame* game, LsActor* actor, LsState* state) {
    if (actor->m_094 <= 2)
        return 0;
    LsGame* g = g_lsGame_002EEC54;
    bool other = g->player != actor;
    if (g->m_6AC != 0 && other) {
        actor->m_1A8 = 0.0f;
        other = false;
    }
    if (other) {
        LsActorAI* ai = actor->ai;
        if ((ai->m_flags5D4 & 0x400200) || g_lsDebug_002EF594->m_314 != 0 || (actor->m_flags88 & 0x500000) ||
            (actor->m_flags88 & 0x80) || ai->m_684 != 0 || actor->m_1A4 != 0) {
            actor->m_1A8 = 0.0f;
            actor->m_1A4 = 0;
        } else {
            // The original tests ai for NULL after reading ai->m_flags5D4: keep the test.
            CS_OPAQUE(ai);
            if (ai == NULL || ai->fightAI == NULL)
                return 0;
            u32 steps = (u32)ai->fightAI + 0x10;   // the fight AI's step block (+0x52 / +0x54)
            if (steps == 0)
                return 0;
            f32 dt = g_csFrameTime_002EED2C;
            if (actor->m_1A8 >= (f32)ai->fightAI->m_62 * 0.001f) {
                x87 amount = Cs_Stat(actor->brain, 8) * (x87)ai->fightAI->m_64;
                Cs_Actor_AddHealth_000B4C89(actor, (f32)(amount * dt));
            } else {
                actor->m_1A8 += dt;
            }
        }
    }
    Cs_UpdateEffects(game, actor, state);
    actor->brain->Fn_000925B2();
    if ((actor->brain->agent->m_32C >> 2) & 1)
        actor->m_flagsA0 |= 0x100000;
    if ((actor->brain->agent->m_32C >> 3) & 1)
        actor->m_flagsA0 |= 0x400;
    if (actor->brain->WeaponCheck_00083595())
        Cs_WeaponBurst(game, actor, state, actor);
    Cs_Fn_00022992(game, actor, state);
    Cs_Fn_00022AC3(game, actor, state);
    Cs_Inventory_ReleaseSpare_0003B31F((void*)actor->m_440, actor);
    return 0;
}

// Now and then (25 in 100, not before *next) moves the actor to a teleport
// target trigger of its zone (+0x31 bit 5, not flagged) 50..150 units from the
// player and sets the next time 240..720 clock units later.
u8 __thiscall Cs_Brain_IsOnCeiling_00083571(LsBrain* brain);   // AIHeader.cpp
PON_REF(0x00083571, &Cs_Brain_IsOnCeiling_00083571);
// PON_FIXTURE tele: poke=0x40100278:{0x40A00000|0x40A00000|0x40A00000|0} poke=0x4010026C:{0x40800000|0x40800000|0}
// PON_FIXTURE tele: stub=0x00083571:{0|0|1} poke=0x002EEC54:0x40C00000 poke=0x40C00104:{100|100|5} poke=0x40300100:{50|100|200}
// PON_FIXTURE tele: stub=0x0004BDF5:{0|25|26|300} poke=0x40A005D4:{0|0|0|0x40|0x200|0x400000} poke=0x40A00684:{0|0|0|1}
// PON_FIXTURE tele: poke=0x40A00680:{0|0|0|1} poke=0x401002A0:0x40D00000 poke=0x40D00034:{0|1|3} poke=0x40D0006C:0x40E00000
// PON_FIXTURE tele: poke=0x40E00030:{0x2000|0x2200|0} poke=0x40E000B8:{0x2000|0x2000|0} poke=0x40E00140:0x2000
// PON_FIXTURE tele: poke=0x40C00144:0x40F00000 stub=0x00017DC0:f{100|2500|22500|22500.5|2499.9|nan|10000}
// PON_TEST: args=ptr,{0x40100100|0x40100100|0x40100100|0},ptr,ptr ret=int seeds=256 use=tele
PON_FUNC(0x000222BB) int Cs_Fn_000222BB(LsGame*, LsActor* actor, LsState*, s32* next) {
    if (actor == NULL || actor->ai == NULL)
        return 0;
    if (actor->brain != NULL && Cs_Brain_IsOnCeiling_00083571(actor->brain))
        return 0;
    if (g_lsGame_002EEC54->clock < *next)
        return 0;
    if (Random_Range_0004BDF5(0, 100) > 25)
        return 0;
    LsActorAI* ai = actor->ai;
    u32 flags = ai->m_flags5D4;
    if ((flags & 0xC0) || (flags & 0x400E00) || ai->m_684 != NULL || ai->m_680 != NULL)
        return 0;
    LsTrigger* t = actor->zone->triggers;
    s32 count = actor->zone->numTriggers;
    for (s32 i = 0; i < count; i++, t++) {
        if ((t->m_flags31 & 0x20) && !(t->m_flags31 & 2)) {
            f32 d = (f32)Vec3_DistanceSq_00017DC0(&g_lsGame_002EEC54->player->pos, &t->pos);
            if (d >= 2500.0f && 22500.0f >= d) {
                *next = Random_Range_0004BDF5(240, 720) + g_lsGame_002EEC54->clock;
                Actor_SetPosition_000AC5DF(actor, &t->pos, 1, 0, 1);
                return 0;
            }
        }
    }
    return 0;
}

// clamp(v, lo, hi) of floats, returned in ST0 (an inline helper emitted out of
// line; SG_Shader_Skeleton.cpp calls it).
// PON_TEST: ret=float seeds=128
// PON_TEST: args={0|0x3F800000|0xC2C80000|0x7FC00000|0x41200000},{0|0xBF800000|0x7FC00000|0x41200000},{0x3F800000|0x42C80000|0x7FC00000|0}
PON_FUNC(0x000223F8) f32 Cs_Clamp(f32 v, f32 lo, f32 hi) {
    f32 r = lo > v ? lo : v;
    if (r > hi)
        r = hi;
    return r;
}

// A scripted slide (actor +0x90 bit 0): on its first frame it picks the first
// teleport target trigger of the actor's zone 300..1000 units away (from = the
// actor, to = the trigger), then moves the actor from `from` to `to` while *left
// runs down from *total by the AI's +0x238 x the frame step (0.5..2); at the end
// (or without a target) the flag is cleared and *left restored.
void __thiscall Cs_AI_Release_0006D51F(LsActorAI* ai);
PON_REF(0x0006D51F, &Cs_AI_Release_0006D51F);
Vec3* Cs_Vec3_Lerp_0011302D(Vec3* out, f32 t, const Vec3* a, const Vec3* b);   // Vec3.h's Vec3_Lerp (hidden result)
PON_REF(0x0011302D, &Cs_Vec3_Lerp_0011302D);
extern u8 g_csRimRunTime_0030F7B4[];   // rimRunTime.cpp's run-time object
PON_REF(0x0030F7B4, &g_csRimRunTime_0030F7B4);
void __thiscall Cs_Rim_AddActorRim_0012CC6A(void* rim, s32 id, LsActor* actor, s32 param);
PON_REF(0x0012CC6A, &Cs_Rim_AddActorRim_0012CC6A);
// PON_FIXTURE slide: poke=0x40100190:{1|1|1|0} poke=0x40100278:{0x40A00000|0x40A00000|0x40A00000|0}
// PON_FIXTURE slide: poke=0x40300100:{0|0|1} poke=0x401002A0:0x40D00000 poke=0x40D00034:{0|1|3} poke=0x40D0006C:0x40E00000
// PON_FIXTURE slide: poke=0x40E00030:{0x2000|0x2200|0} poke=0x40E000B8:{0x2000|0x2000|0} poke=0x40E00140:0x2000
// PON_FIXTURE slide: stub=0x00017DC0:f{100|90000|1000000|1000000.5|89999.9|nan|250000}
// PON_FIXTURE slide: stub=0x00019E36:f{0|0.5|1|2|nan} poke=0x40A00684:{0|0x40B00000} poke=0x40A00680:{0|1}
// PON_FIXTURE slide: poke=0x40400100:{0x41F00000|0x41F00000|0x40A00000|0} poke=0x40500100:{0x41F00000|0x41200000|0xBF800000|0x3F800000|0x7FC00000}
// PON_FIXTURE slide: execute=0x0011302D poke=0x40600100:{0x3F800000|0x42C80000} poke=0x40700100:{0x447A0000|0xC2480000}
// PON_FIXTURE slide: poke=0x002EEC5C:0x40B00000 poke=0x40B002B0:{0x3F800000|0x3DCCCCCD|0x42C80000|0x7FC00000|0x40000000}
// PON_FIXTURE slide: poke=0x002EECA4:{0x3F800000|0x41F00000} poke=0x40A00238:{0x3F800000|0x41200000|0x3DCCCCCD}
// PON_TEST: args=ptr,ptr,ptr,ptr,ptr,ptr,ptr,ptr ret=int seeds=256 use=slide
PON_FUNC(0x00022427) int Cs_Fn_00022427(LsGame*, LsActor* actor, LsState*, u8* active, f32* total, f32* left, Vec3* from, Vec3* to) {
    if (!(actor->m_flags90 & 1) || actor->ai == NULL)
        return 0;
    if (*active == 0) {
        from->x = 0.0f;
        from->y = 0.0f;
        from->z = 0.0f;
        to->x = 0.0f;
        to->y = 0.0f;
        to->z = 0.0f;
        *active = 1;
        LsTrigger* t = actor->zone->triggers;
        s32 count = actor->zone->numTriggers;
        for (s32 i = 0; i < count; i++, t++) {
            if ((t->m_flags31 & 0x20) && !(t->m_flags31 & 2)) {
                f32 d = (f32)Vec3_DistanceSq_00017DC0(&actor->pos, &t->pos);
                if (d >= 90000.0f && 1000000.0f >= d) {
                    *from = actor->pos;
                    *to = t->pos;
                    break;
                }
            }
        }
    }
    if (Vec3_Length_00019E36(from) < (x87)1.0 && Vec3_Length_00019E36(to) < (x87)1.0) {
        *active = 0;
        *left = *total;
    } else {
        if (*active == 0)
            return 0;
        if (actor->ai->m_684 != NULL)
            Cs_AI_Release_0006D51F(actor->ai->m_684);
        if (actor->ai->m_680 != NULL)
            Cs_AI_Release_0006D51F(actor->ai);
        actor->ai->m_294 = 0.0f;
        if (*left == *total)
            Cs_Rim_AddActorRim_0012CC6A(g_csRimRunTime_0030F7B4, 0x64E67098, actor, -1);
        if (!(*left >= 0.0f))
            return 0;
        Vec3 pos;
        pos.x = 0.0f;
        pos.y = 0.0f;
        pos.z = 0.0f;
        Vec3 tmp;
        Vec3* p = Cs_Vec3_Lerp_0011302D(&tmp, *left / *total, to, from);
        pos.x = p->x;
        pos.y = p->y;
        pos.z = p->z;
        Actor_SetPosition_000AC5DF(actor, &pos, 1, 0, 1);
        f32 step = g_lsViewport_002EEC5C->m_2B0 / g_csFrameRate_002EECA4;
        f32 k = 0.5f > step ? 0.5f : (step > 2.0f ? 2.0f : step);
        *left = *left - actor->ai->m_238 * k;
        if (!(0.0f >= *left))
            return 0;
        *active = 0;
        *(u32*)left = *(u32*)total;
    }
    actor->m_flags90 &= ~1u;
    return 0;
}

// ---- small helpers -----------------------------------------------------------------------------
// A level's preload (resources 0x5C, 0, 0x6E) and init (update: the AI tests'
// clock update 0x0001CAC6); MainScript.cpp's 0x00025BDB calls the init.
// PON_TEST: ret=int
PON_FUNC(0x000226A5) int Cs_Preload_000226A5(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(0x5C);
    Script_LoadResource_0002BEE1(0);
    Script_LoadResource_0002BEE1(0x6E);
    return 0;
}

int AITests_ClockUpdate2_0001CAC6(LsGame* game, LsActor* actor, LsState* state);   // LevelScript_AITests.cpp
PON_REF(0x0001CAC6, &AITests_ClockUpdate2_0001CAC6);
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x000226C0) int Cs_Init_000226C0(LsGame* game, LsActor* actor, LsState* state) {
    Cs_Preload_000226A5(game, actor, state);
    state->update = AITests_ClockUpdate2_0001CAC6;
    return 0;
}

// |v| of a Vec2 through the CRT sqrt, left in ST0 (thiscall; Camera.cpp and
// others call this out-of-line copy).
// PON_TEST: conv=thiscall ret=double poke=0x4F000100:{0x3F800000|0x40400000|0xC2C80000|0x7FC00000|0}
// PON_TEST: poke=0x4F000104:{0x3F800000|0x40800000|0x3DCCCCCD|0}
PON_FUNC(0x000226E1) x87 __thiscall Vec2_Length_000226E1(const Vec2* v) {
    f32 sum = v->x * v->x + v->y * v->y;
    return sqrt((f64)sum);
}

// Normalizes in place ((0, 0) for a zero length) and returns the length unrounded.
// PON_TEST: conv=thiscall ret=double stub=0x000226E1:f{0|1|5|0.3|1e-30|nan}
// PON_TEST: poke=0x4F000100:{0x3F800000|0x40400000|0xC2C80000} poke=0x4F000104:{0x3F800000|0x40800000|0x3DCCCCCD}
PON_FUNC(0x00022716) x87 Vec2::Normalize_00022716() {
    x87 len = Vec2_Length_000226E1(this);
    f32 l = (f32)len;
    if (len == 0) {
        y = 0.0f;
        x = 0.0f;
    } else {
        f32 inv = 1.0f / l;
        x *= inv;
        y *= inv;
    }
    return len;
}

// The height of the actor's eyes: 105 when 0x000AF095 says so (crouched,
// hypothesis), else 130 (thiscall).
u8 __thiscall Cs_Actor_Fn_000AF095(LsActor* actor);
PON_REF(0x000AF095, &Cs_Actor_Fn_000AF095);
// PON_TEST: conv=thiscall ret=float stub=0x000AF095:{0|1|0x100}
PON_FUNC(0x0002276B) f32 __thiscall Cs_Actor_EyeHeight(LsActor* actor) {
    f32 h = 130.0f;
    if (Cs_Actor_Fn_000AF095(actor))
        h = 105.0f;
    return h;
}

// Prints the actor's zone and position unless 0x002EED30 bit 3 is set (thiscall).
void Cs_DebugPrintf_00156F2E(const char* format, ...);
PON_REF(0x00156F2E, &Cs_DebugPrintf_00156F2E);
extern u32 g_csGameFlags_002EED30;     // other files: g_sgGameFlags_002EED30
PON_REF(0x002EED30, &g_csGameFlags_002EED30);
// PON_TEST: conv=thiscall args=str:Neo ret=void poke=0x002EED30:{0|8|0x10} poke=0x4F0002A0:0x40800000
// PON_TEST: poke=0x4F0001CC:{0x3F800000|0x3DCCCCCD} poke=0x4F0001D0:{0xC2C80000|0x7FC00000} poke=0x4F0001D4:0x447A0123
PON_FUNC(0x00022792) void __thiscall Cs_Actor_PrintSection(LsActor* actor, const char* name) {
    if (!(g_csGameFlags_002EED30 & 8))
        Cs_DebugPrintf_00156F2E("%s Section: %s (%.2f,%.2f,%.2f)", name, (const char*)actor->zone + 0x10,
                                (f64)actor->pos.x, (f64)actor->pos.y, (f64)actor->pos.z);
}

// When 0x002EB57C is set, runs ScriptSetup.cpp's 0x0002A9FE(a) and returns true (thiscall).
extern u8 g_csFlag_002EB57C;
PON_REF(0x002EB57C, &g_csFlag_002EB57C);
void Cs_Fn_0002A9FE(s32 a);
PON_REF(0x0002A9FE, &Cs_Fn_0002A9FE);
// PON_TEST: conv=thiscall args=int ret=bool poke=0x002EB57C:{0|1|0x100}
PON_FUNC(0x000227D9) u8 __thiscall Cs_Fn_000227D9(LsActor*, s32 a) {
    if (g_csFlag_002EB57C) {
        Cs_Fn_0002A9FE(a);
        return 1;
    }
    return 0;
}

// ---- the player's update helpers ---------------------------------------------------------------
PON_DATA(0x002EA6D0) f32 s_csPlayerStepTime;    // time since the player's last health step
PON_DATA(0x002EA6D4) f32 s_csAlertTime;         // time the AI +0x5D7 bit 0 state has lasted
void AI_AlertPlayerAttackers_00086D2E();          // AIHeader.cpp
PON_REF(0x00086D2E, &AI_AlertPlayerAttackers_00086D2E);

// The player's health steps (as 0x000220E1's for other characters, with the
// player's own timer) and, while the AI's +0x5D7 bit 0 is set, an alert of the
// player's attackers every 120 time units.
// PON_FIXTURE regen: poke=0x40100194:{0|3|3|3|3} poke=0x40000248:{0|0|0|0|1} poke=0x40100278:{0x40A00000|0x40A00000|0x40A00000|0x40A00000|0}
// PON_FIXTURE regen: poke=0x40A005D4:{0|0|0|0|0x1000000|0x400000|0x40000|0x200} poke=0x40A00264:{0x3F800000|0x3F800000|0x3F800000|0|0x7FC00000}
// PON_FIXTURE regen: poke=0x002EF594:0x40D00000 poke=0x40D00314:{0|0|0|0|1|1} poke=0x002EEC54:0x40C00000 poke=0x40C00144:0x40300000
// PON_FIXTURE regen: poke=0x403004C0:{0x3F800000|0|0xBF800000|0x7FC00000} poke=0x40100188:{0|0|0|0|0x100000|0x80}
// PON_FIXTURE regen: poke=0x40A00684:{0|0|0|0|0|1} poke=0x401002A4:{0|0|0|0|0|1}
// PON_FIXTURE regen: poke=0x40A00864:{0x40B00000|0x40B00000|0x40B00000|0|0xFFFFFFF0} poke=0x40B00060:{0x00010000|0xFFF60000|0x00050000}
// PON_FIXTURE regen: poke=0x40B00064:{0|5|0xFFFF|7|3} poke=0x002EA6D0:{0|0x3F800000|0x42C80000|0x7FC00000|0x3A83126F|0x3BA3D70B}
// PON_FIXTURE regen: poke=0x002EED2C:{0x3D088889|0x3F800000} stub=0x00021E6B:f{0.5|1|3.25|0.3|1.1|0.7}
// PON_FIXTURE regen: poke=0x4030026C:0x40800000 poke=0x002EA6D4:{0|0x42EE0000|0x42F00000|0x7FC00000}
// PON_FIXTURE regen: poke=0x002EEC5C:0x40E00000 poke=0x40E002B0:{0x3F800000|0x40000000|0x3DCCCCCD} poke=0x002EECA4:{0x3F800000|0x41F00000}
// PON_TEST: args=ptr,ptr,ptr,ptr ret=int seeds=512 use=regen
PON_FUNC(0x000227F5) int Cs_PlayerHealthSteps(LsGame* game, LsActor* actor, LsState*, LsPlayerState*) {
    if (actor->m_094 == 0 || game->m_148 != 0)
        return 0;
    LsActorAI* ai = actor->ai;
    if (ai->m_flags5D4 & 0x1000000) {
        s_csAlertTime = g_lsViewport_002EEC5C->m_2B0 / g_csFrameRate_002EECA4 + s_csAlertTime;
        if (s_csAlertTime > 120.0f) {
            s_csAlertTime = 0.0f;
            AI_AlertPlayerAttackers_00086D2E();
        }
    } else {
        s_csAlertTime = 0.0f;
    }
    ai = actor->ai;
    if (ai->m_264 == 0.0f)
        actor->m_1A4 = 1;
    LsGame* g = g_lsGame_002EEC54;
    if ((ai->m_flags5D4 & 0x1440200) || (g_lsDebug_002EF594->m_314 != 0 && 0.0f >= g->player->health) ||
        (actor->m_flags88 & 0x500000) || (actor->m_flags88 & 0x80) || ai->m_684 != NULL || actor->m_1A4 != 0) {
        s_csPlayerStepTime = 0.0f;
        actor->m_1A4 = 0;
        return 0;
    }
    CS_OPAQUE(ai);
    if (ai == NULL || ai->fightAI == NULL)
        return 0;
    u32 steps = (u32)ai->fightAI + 0x10;   // the fight AI's step block (+0x52 / +0x54)
    if (steps == 0)
        return 0;
    if (s_csPlayerStepTime >= (f32)ai->fightAI->m_62 * 0.001f) {
        LsActor* player = g->player;
        x87 amount = Cs_Stat(player->brain, 8) * (x87)ai->fightAI->m_64;
        Cs_Actor_AddHealth_000B4C89(player, (f32)(amount * g_csFrameTime_002EED2C));
    } else {
        s_csPlayerStepTime = g_csFrameTime_002EED2C + s_csPlayerStepTime;
    }
    return 0;
}

// Fires the weapon the actor's +0x88 bits ask for (bit 28; bit 23 the left
// weapon) at the AI's target point or, with AI +0x5F9 bit 6, at the eyes'
// height above the actor; +0x424 takes +0x430 first.
u32 __thiscall Cs_AI_Fn_0006C038(LsActorAI* ai);
PON_REF(0x0006C038, &Cs_AI_Fn_0006C038);
void Weapon_Fire_0004AE80(LsActor* actor, const Vec3* target, LsActor* weapon);   // WeaponStats.cpp's Weapon_Fire
PON_REF(0x0004AE80, &Weapon_Fire_0004AE80);
// PON_TEST: args=ptr,ptr,ptr ret=int seeds=128 poke=0x40100530:{1|2|2} poke=0x40100524:{1|1|2} stub=0x0006C038:{0|0x10|0x20}
// PON_TEST: poke=0x40100188:{0|0x10000000|0x10800000|0x10800000|0x10000000} poke=0x40100278:0x40A00000
// PON_TEST: poke=0x40A005F8:{0|0x4000|0} poke=0x401001CC:0x3F800000 poke=0x401001D0:{0x42C80000|0x3F8CCCCD}
// PON_TEST: poke=0x401001D4:0x447A0000 poke=0x40A00784:0x40000000 poke=0x40A00790:0x40400000
// PON_TEST: stub=0x0002276B:f{105|130} deref=0x0004AE80:1:12
PON_FUNC(0x00022992) int Cs_Fn_00022992(LsGame*, LsActor* actor, LsState*) {
    if (actor->m_430 != actor->m_424 && !(Cs_AI_Fn_0006C038(actor->ai) & 0x10))
        actor->m_424 = actor->m_430;
    u32 flags = actor->m_flags88;
    if (!(flags & 0x10000000))
        return 0;
    Vec3 target;
    if (flags & 0x800000) {
        if (actor->ai->m_flags5F8 & 0x4000) {
            target = actor->pos;
            target.y = (f32)((x87)Cs_Actor_EyeHeight(actor) + target.y);
        } else {
            target = actor->ai->m_784;
        }
        Weapon_Fire_0004AE80(actor, &target, actor->leftWeapon);
    } else {
        if (actor->ai->m_flags5F8 & 0x4000) {
            target = actor->pos;
            target.y = (f32)((x87)Cs_Actor_EyeHeight(actor) + target.y);
        } else {
            target = actor->ai->m_790;
        }
        Weapon_Fire_0004AE80(actor, &target, actor->rightWeapon);
    }
    actor->m_flags88 &= ~0x800000u;
    actor->m_flags88 &= ~0x10000000u;
    return 0;
}

// Takes the pending weapons (+0x428 / +0x42C) into the hands when they differ,
// unless the AI is busy (0x0006C038 bits 2..4) or its +0x5D8 says no (then
// actor +0xA1 bit 5 is set).
void Cs_Actor_Fn_000B58D2(LsActor* actor, s32 a2);
PON_REF(0x000B58D2, &Cs_Actor_Fn_000B58D2);
void Cs_Actor_Equip_000B59FB(LsActor* actor, LsActor* weapon, s32 right, s32 a4, s32 a5);
PON_REF(0x000B59FB, &Cs_Actor_Equip_000B59FB);
// PON_TEST: args=ptr,ptr,ptr ret=int seeds=128 poke=0x4010052C:{0|0x40300000|0x40300000|0x40300000}
// PON_TEST: poke=0x40100520:{0x40300000|0|0x40300000} poke=0x40100528:{0|0x40400000|0x40400000}
// PON_TEST: poke=0x4010051C:{0x40400000|0} poke=0x40100278:0x40A00000 stub=0x0006C038:{0|0|0|4|0x10}
// PON_TEST: poke=0x40A005D8:{0|0|0|0x4000|0x800000} stub=0x000AF083:{0|1|0x100} poke=0x002CF220:0x40500000
// PON_TEST: poke=0x40100534:{0|1|0x100}
PON_FUNC(0x00022AC3) int Cs_Fn_00022AC3(LsGame*, LsActor* actor, LsState*) {
    if (actor->pendingRight == actor->rightWeapon && actor->pendingLeft == actor->leftWeapon)
        return 0;
    if (Cs_AI_Fn_0006C038(actor->ai) & 0x1C)
        return 0;
    if (actor->ai->m_5D8 & 0xFE4000) {
        actor->m_flagsA0 |= 0x2000;
        return 0;
    }
    Cs_Actor_Fn_000B58D2(actor, 0);
    if (actor->pendingRight != NULL) {
        Cs_Actor_Equip_000B59FB(actor, actor->pendingRight, 1, 0, -1);
        if (actor->IsPlayer_000AF083())
            g_lsPlayer_002CF220->m_1A8 = 0;
        if (actor->pendingLeft != NULL)
            Cs_Actor_Equip_000B59FB(actor, actor->pendingLeft, 0, 0, -1);
        if (actor->m_434)
            actor->m_flagsA0 |= 0x1000000;
    }
    actor->m_434 = 0;
    return 0;
}

// ==== NoisePilot3 singletons placed here ==========================================================
// The audio engine CNP3 (0x430 bytes) and its mix manager CNP3MixMan (0x2230
// bytes): template instances the compiler emitted in this file, the first one
// to create the singletons (RTTI: both derive from CSingleton<T>; their
// vftables 0x0028D528 / 0x0028EDE0 have one slot, the vector deleting
// destructor below). Constructors / destructors are in the audio engine's files.
#include "NoisePilot3/unknown/Singleton.h"
#include "NoisePilot3/Engine/Extras/Common/Source/Heap/ChainImpl.h"

class CNP3 : public CSingleton<CNP3> {
public:
    CNP3();                      // 0x000CEEDE
    ~CNP3();                     // 0x000D0264
    void* vectorDeletingDestructor(u32 flags);
    u8 m_004[0x430 - 4];
};
PON_SIZE(CNP3, 0x430);

class CNP3MixMan : public CSingleton<CNP3MixMan> {
public:
    CNP3MixMan();                // 0x000D314B
    ~CNP3MixMan();               // 0x000D3243
    void* vectorDeletingDestructor(u32 flags);
    u8 m_004[0x2230 - 4];
};
PON_SIZE(CNP3MixMan, 0x2230);

// The constructors / destructors by address (for the runtime's iterators).
extern "C" void CNP3_Ctor_000CEEDE();
PON_REF(0x000CEEDE, &CNP3_Ctor_000CEEDE);
extern "C" void CNP3_Dtor_000D0264();
PON_REF(0x000D0264, &CNP3_Dtor_000D0264);
extern "C" void CNP3MixMan_Ctor_000D314B();
PON_REF(0x000D314B, &CNP3MixMan_Ctor_000D314B);
extern "C" void CNP3MixMan_Dtor_000D3243();
PON_REF(0x000D3243, &CNP3MixMan_Dtor_000D3243);
PON_REF(0x001F93BA, &eh_vector_constructor_iterator_001F93BA);
PON_REF(0x001F92F8, &eh_vector_destructor_iterator_001F92F8);
PON_REF(0x002EA6D8, &CSingleton<CNP3>::s_instance);
PON_REF(0x002EA6DC, &CSingleton<CNP3MixMan>::s_instance);

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000F0253:{0|0x40800100|0x40800100} stub=0x000F02AD:{0|0x40800100}
template <> PON_FUNC(0x00022B83) void NP3New<CNP3>(CNP3*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CNP3_Ctor_000CEEDE, (void*)&CNP3_Dtor_000D0264);
}

// PON_TEST: args=ptr,{0|0|1|4} ret=void stub=0x000F0253:{0|0x40800100|0x40800100} stub=0x000F02AD:{0|0x40800100}
template <> PON_FUNC(0x00022C31) void NP3New<CNP3MixMan>(CNP3MixMan*& p, u32 count) {
    NP3ChainImpl::np3New(p, count, (void*)&CNP3MixMan_Ctor_000D314B, (void*)&CNP3MixMan_Dtor_000D3243);
}

// Slot 0 of the CNP3 vftable: MSVC's vector deleting destructor.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4} poke=0x4F000100:0x0028D528
PON_FUNC(0x00022CDF) void* CNP3::vectorDeletingDestructor(u32 flags) {
    if (flags & 2) {
        u32* cookie = (u32*)this - 1;
        eh_vector_destructor_iterator_001F92F8(this, sizeof(*this), *cookie, (void*)&CNP3_Dtor_000D0264);
        if (flags & 1)
            CHeapBase::operator delete[](cookie);
        return cookie;
    }
    this->CNP3::~CNP3();
    if (flags & 1)
        CHeapBase::operator delete(this);
    return this;
}

// Slot 0 of the CNP3MixMan vftable.
// PON_TEST: conv=thiscall args={0|1|2|3} ret=ptr poke=0x4F0000FC:{0|1|4} poke=0x4F000100:0x0028EDE0
PON_FUNC(0x00022D2D) void* CNP3MixMan::vectorDeletingDestructor(u32 flags) {
    if (flags & 2) {
        u32* cookie = (u32*)this - 1;
        eh_vector_destructor_iterator_001F92F8(this, sizeof(*this), *cookie, (void*)&CNP3MixMan_Dtor_000D3243);
        if (flags & 1)
            CHeapBase::operator delete[](cookie);
        return cookie;
    }
    this->CNP3MixMan::~CNP3MixMan();
    if (flags & 1)
        CHeapBase::operator delete(this);
    return this;
}

// PON_TEST: ret=int poke=0x002EA6D8:{0|0x40000100}
template <> PON_FUNC(0x00022E10) BOOL CSingleton<CNP3>::create() {
    if (!s_instance)
        NP3New(s_instance, 0);
    return TRUE;
}

// PON_TEST: ret=int poke=0x002EA6DC:{0|0x40000100}
template <> PON_FUNC(0x00022E2B) BOOL CSingleton<CNP3MixMan>::create() {
    if (!s_instance)
        NP3New(s_instance, 0);
    return TRUE;
}

// ==== the player's update ==========================================================================
// |a - b| < 1e-6 (an inline helper emitted out of line; VectorMath.cpp calls it).
// PON_TEST: ret=bool seeds=128
// PON_TEST: args={0|0x3F800000|0x358637BD|0xB58637BD|0x7FC00000|0x358637BC},{0|0x3F800000|0x358637BD|0x3F800001|0x7FC00000}
PON_FUNC(0x00022D7B) bool FloatNearlyEqual_00022D7B(f32 a, f32 b) {
    f32 d = a - b;
    f32 ad = d >= 0.0f ? d : 0.0f - d;
    return 1e-6f > ad;
}

// The heading of an object's (-x, -z) direction, normalized unless its y is
// (nearly) 0: returned by value (hidden pointer, read back from EAX).
struct LsDirObject {
    u8 m_00[0x60];
    Vec3 m_60;                   // 0x60
};
// PON_TEST: args=ptr,ptr ret=ptr poke=0x40100160:{0x3F800000|0xC2C80000|0x7FC00000}
// PON_TEST: poke=0x40100164:{0|0x3F800000|0x358637BC|0xB58637BD|0x7FC00000} poke=0x40100168:{0x40400000|0|0x3DCCCCCD}
// PON_TEST: stub=0x00022716:f{0|1|5} deref=0x00022716:ecx:8
PON_FUNC(0x00022DA9) Vec2* Cs_Fn_00022DA9(Vec2* out, const LsDirObject* obj) {
    Vec2 v;
    f32 y = obj->m_60.y;
    v.x = 0.0f - obj->m_60.x;
    v.y = 0.0f - obj->m_60.z;
    f32 ay = y >= 0.0f ? y : 0.0f - y;
    if (!(1e-6f > ay))
        v.Normalize_00022716();
    out->x = v.x;
    out->y = v.y;
    return out;
}

// Other modules (names descriptive).
s32 __thiscall Cs_Actor_Section_0002A829(LsActor* actor);     // ScriptSetup.cpp
PON_REF(0x0002A829, &Cs_Actor_Section_0002A829);
s32 SX2Game_CheckpointNumber_000428FE();
PON_REF(0x000428FE, &SX2Game_CheckpointNumber_000428FE);
void __thiscall Cs_NP3_Fn_000CC55C(CNP3* np3, s32 a);
PON_REF(0x000CC55C, &Cs_NP3_Fn_000CC55C);
void __thiscall Cs_NP3_Fn_000CC577(CNP3* np3, s32 a, s32 b);
PON_REF(0x000CC577, &Cs_NP3_Fn_000CC577);
void __thiscall Cs_MixMan_Fn_000D2F39(CNP3MixMan* mix, s32 config, s32 a, s32 b);
PON_REF(0x000D2F39, &Cs_MixMan_Fn_000D2F39);
void __thiscall Cs_MixMan_Fn_000D3097(CNP3MixMan* mix, s32 config, s32 a, s32 b);
PON_REF(0x000D3097, &Cs_MixMan_Fn_000D3097);
extern u8* g_csMixConfigs_0030ACB0;   // 4-byte records per checkpoint; byte 1: the mix configuration
PON_REF(0x0030ACB0, &g_csMixConfigs_0030ACB0);
void __thiscall Cs_Actor_Fn_0016F10B(LsActor* actor, f32 a);
PON_REF(0x0016F10B, &Cs_Actor_Fn_0016F10B);
void Cs_Fn_00092523(LsGame* game, LsActor* actor, s32 a3, s32 a4, s32 a5);
PON_REF(0x00092523, &Cs_Fn_00092523);
void Cs_Actor_SetAction_000AC5A0(LsActor* actor, s32 anim, s32 a3);
PON_REF(0x000AC5A0, &Cs_Actor_SetAction_000AC5A0);
struct LsGrenadeStats {          // WeaponStats.h's GrenadeStatsRecord (first record)
    u8 m_00[0xDC];
    s32 m_DC;                    // 0xDC: the damage of the 0xC8E hurt (hypothesis)
};
extern LsGrenadeStats* g_csGrenadeStats_002EB710;
PON_REF(0x002EB710, &g_csGrenadeStats_002EB710);
void Cs_Actor_Fn_0008F9AB(LsActor* actor);
PON_REF(0x0008F9AB, &Cs_Actor_Fn_0008F9AB);
extern f32 g_csHeadingOffset_002EED6C;
PON_REF(0x002EED6C, &g_csHeadingOffset_002EED6C);
// Actor_FindPickup (SX2Actor.cpp): writes the distance of the actor found (100000000.0f
// when none) through outDist.
LsActor* Cs_Actor_FindNear_000B526E(LsActor* actor, s32 a2, s32 a3, f32 range, f32* outDist, s32 a6, s32 a7);
PON_REF(0x000B526E, &Cs_Actor_FindNear_000B526E);
LsActor* Cs_Actor_Fn_000B5077(LsActor* actor);
PON_REF(0x000B5077, &Cs_Actor_Fn_000B5077);
extern void* g_csScriptCutscene_002EB6AC;
PON_REF(0x002EB6AC, &g_csScriptCutscene_002EB6AC);
void __thiscall Cs_Cutscene_Fn_0002C458(void* cutscene, s32 a);
PON_REF(0x0002C458, &Cs_Cutscene_Fn_0002C458);
PON_REF(0x00112CEF, &Vec2::HeadingDegreesUnit);
PON_REF(0x00054C97, &LsCamBlender::FindCamera);

// The player's update: health steps, the music of a new section, the aim drift,
// the target, effects and the hurt of animation 0xC8E, the heading from the
// camera, one-off hint flags, weapons, the callback, the section trigger, the
// cutscene camera and the camera tweaker.
// PON_FIXTURE pl: poke=0x40100564:{0|0x3F800000|0xBF800000} poke=0x40200110:0x40800000 poke=0x408000B0:{0|0|0|1}
// PON_FIXTURE pl: poke=0x40100188:{0|0|0x10|0x80|0x400|0x480} poke=0x002EF594:0x40D00000 poke=0x40D00314:{0|3|3}
// PON_FIXTURE pl: poke=0x40100278:0x40A00000 poke=0x40A005D4:{0|0x400000|0x200|0x80000} stub=0x0002A829:{0|5|7}
// PON_FIXTURE pl: poke=0x002CF220:0x40500000 poke=0x40500004:{0|5|7} stub=0x000428FE:{0|1|2} poke=0x0030ACB0:0x40600000
// PON_FIXTURE pl: poke=0x40600000:0x11223344 poke=0x40600004:0x55667788 poke=0x40600008:0x99AABBCC
// PON_FIXTURE pl: poke=0x002EA6D8:{0|0x41000000} poke=0x002EA6DC:{0|0x41100000}
// PON_FIXTURE pl: poke=0x401001A0:{0|0x80000F|0x800080|0x800041|0x8000C1|0x80000F} poke=0x401004E0:{0|0x40E00000|0x40E00000}
// PON_FIXTURE pl: poke=0x40E00008:{0x40F00000|0x40F00000|0} poke=0x40F00088:{0|0x10} poke=0x40800244:{0x45800000|0xC5800000|0x429B6666|0x42F6CCCD|0x425E0000|0x42C7CCCD}
// PON_FIXTURE pl: poke=0x40800238:{0x43200000|0x7FC00000|0x43A6A666|0x432BB333|0x43C88CCD|0x449A5000} poke=0x401001A8:{0|0|0x3F800000}
// PON_FIXTURE pl: poke=0x4010026C:0x41200000 poke=0x40200120:{0|0x00018760} poke=0x002EEC54:0x40C00000 poke=0x40C00000:{0|0x10}
// PON_FIXTURE pl: stub=0x0002B8B6:{0xC8E|5} poke=0x002EB710:0x41300000 poke=0x413000DC:{25|100}
// PON_FIXTURE pl: poke=0x002EEC5C:0x41400000 poke=0x414002B0:0x3F800000 poke=0x002EECA4:0x41F00000 poke=0x414002AC:0x41500000
// PON_FIXTURE pl: stub=0x00054C97:{0|0|0x41600000} poke=0x40A005E0:{0|0x800000} stub=0x00022DA9:{0x40400100}
// PON_FIXTURE pl: stub=0x00112CEF:f{10|-90.5|0.1} poke=0x002EED6C:{0|0x42B40000}
// PON_FIXTURE pl: poke=0x40C00104:{0|1|5|9} stub=0x000B526E:{0|0x41700000} poke=0x41700144:0x41800000
// PON_FIXTURE pl: poke=0x41800028:{0xD|0x11|0x17|0x18|0x19|0x1E} poke=0x40C001D8:{0|0x4000|0x8000|0x10000|0x1C000}
// PON_FIXTURE pl: poke=0x40100520:{0|0x41900000} poke=0x41900084:{0|0x41A00000} poke=0x41900148:{3|4} poke=0x41A00148:3
// PON_FIXTURE pl: stub=0x000B5077:{0|0x41B00000} poke=0x41B00144:{0|0x41C00000} poke=0x41C00028:{0x1E|5}
// PON_FIXTURE pl: poke=0x41B0043C:0x41D00000 poke=0x41D0009C:{1|2|0x10001} poke=0x41D0009E:{1|0|0xFFFF}
// PON_FIXTURE pl: poke=0x002EB57C:0 poke=0x002EB6AC:0x41E00000 poke=0x40000104:{0|1}
// PON_TEST: args=ptr,ptr,ptr ret=int seeds=512 use=pl
PON_FUNC(0x00022E46) int Cs_PlayerUpdate(LsGame* game, LsActor* actor, LsState* state) {
    if (0.0f >= actor->m_464)
        Cs_PlayerHealthSteps(game, actor, state, g_lsPlayer_002CF220);
    else
        actor->m_flagsA0 &= ~0x800000u;
    if ((state->brain->m_0B0 & 1) || (actor->m_flags88 & 0x10)) {
        actor->m_flagsA0 &= 0x8000000;
        actor->m_0A8 = 0.0f;
    }
    if (g_lsDebug_002EF594->m_314 == 3 && !(actor->ai->m_flags5D4 & 0x400000)) {
        actor->ai->m_flags5D4 &= 0xFDEF7F7A;
        actor->ai->m_flags5D4 |= 4;
    }
    s32 section = Cs_Actor_Section_0002A829(actor);
    if (section != g_lsPlayer_002CF220->m_04) {
        if (section != 0) {
            s32 checkpoint = SX2Game_CheckpointNumber_000428FE();
            CSingleton<CNP3>::create();
            Cs_NP3_Fn_000CC55C(CSingleton<CNP3>::s_instance, 0);
            CSingleton<CNP3MixMan>::create();
            Cs_MixMan_Fn_000D2F39(CSingleton<CNP3MixMan>::s_instance, g_csMixConfigs_0030ACB0[checkpoint * 4 + 1], -1, 0);
        } else {
            CSingleton<CNP3MixMan>::create();
            Cs_MixMan_Fn_000D3097(CSingleton<CNP3MixMan>::s_instance, 2, -1, 0);
            CSingleton<CNP3>::create();
            Cs_NP3_Fn_000CC577(CSingleton<CNP3>::s_instance, 0, 0);
        }
        g_lsPlayer_002CF220->m_04 = section;
    }
    Cs_Actor_Fn_0016F10B(actor, 800.0f);
    Cs_Fn_00092523(game, actor, 1, 10, 0);
    u32 a0 = actor->m_flagsA0;
    if ((a0 & 0x800000) && actor->target != NULL && actor->target->actor != NULL &&
        !(actor->target->actor->m_flags88 & 0x10) && (a0 & 0x1F)) {
        f32 k = 0.3f;
        if (a0 & 0x80)
            k = 0.6f;
        if (a0 & 0x40)
            k = 1.0f;
        f32 drift = state->brain->m_244 * 0.00048828125f;
        if (drift > 0.125f)
            drift = 0.125f;
        if (-0.125f > drift)
            drift = -0.125f;
        f32 d = state->brain->m_238;
        if (d > 160.0f) {
            if (250.0f > d)
                d = (250.0f - d) * 5.0f + 250.0f;
            actor->m_0A8 = drift / d * k * 1500.0f + actor->m_0A8;
        }
    }
    if ((actor->m_flags88 & 0x400) && actor->target != NULL && actor->target->actor != NULL)
        actor->brain->m_1B4 = actor->target->actor;
    if (state->brain->m_0B0 & 1) {
        if (state->callback != NULL && game != NULL)
            state->callback(game, actor, state);
        return 0;
    }
    if (actor->m_flags88 & 0x80) {
        Cs_AI_PlayEffect_00080328(actor->ai, actor->m_454, 20.0f, (f32)actor->m_3C8);
        actor->m_flags88 &= ~0x80u;
    } else if (!(actor->ai->m_flags5D4 & 0x200) && !(actor->m_flags88 & 0x10) && actor->m_464 > 0.0f &&
               !(g_lsGame_002EEC54->m_000[0] & 0x10)) {
        if (Cs_Actor_Fn_0002B8B6(actor) != 0xC8E)
            Cs_Actor_SetAction_000AC5A0(actor, 0xC8E, 0);
        Script_HurtActor_0002746D(actor, (f32)g_csGrenadeStats_002EB710->m_DC);
    }
    if (actor->m_464 > 0.0f)
        actor->m_464 -= g_lsViewport_002EEC5C->m_2B0 / g_csFrameRate_002EECA4;
    if (actor->target != NULL) {
        state->brain->m_1C0 = actor->target->pos;
        if (actor->target->actor != NULL)
            state->brain->m_1D0 = actor->target->actor->zone;
        else
            state->brain->m_1D0 = actor->zone;
        Cs_Actor_Fn_0008F9AB(actor);
        actor->ai->m_flags5D4 |= 0x80000;
    } else {
        LsFlightCam* cam = g_lsViewport_002EEC5C->blender->FindCamera(9, false, 1.0f);
        if (cam != NULL) {
            actor->ai->m_flags5D4 |= 0x80000;
        } else if (!(actor->ai->m_5E0 & 0x800000)) {
            Vec2 dir;
            Vec2* p = Cs_Fn_00022DA9(&dir, (const LsDirObject*)actor);
            actor->brain->m_248 = (f32)(p->HeadingDegreesUnit() + (x87)g_csHeadingOffset_002EED6C);
        }
    }
    LsGame* g = g_lsGame_002EEC54;
    if ((g->clock & 3) == 1) {
        // The original passes the address of the `actor` argument slot (`lea eax, [ebp+0xC]`):
        // MSVC reused the slot for the unused distance, as `actor` lives in ESI. Passing
        // &actor made the callee overwrite actor with a float (crash in the boot test).
        f32 dist;
        LsActor* found = Cs_Actor_FindNear_000B526E(actor, 1, 0, 100.0f, &dist, 0, 0);
        g = g_lsGame_002EEC54;
        if (found != NULL && g != NULL && !(g->m_1D8 & 0x4000)) {
            s32 kind = found->cls->m_28;
            if (kind == 0xD || kind == 0x11 || kind == 0x17 || kind == 0x18 || kind == 0x19) {
                g->m_1D8 |= 0x4000;
                g = g_lsGame_002EEC54;
            }
        }
    }
    if (!(g->m_1D8 & 0x8000) && actor->rightWeapon != NULL && actor->rightWeapon->m_084 != NULL &&
        actor->rightWeapon->type != actor->rightWeapon->m_084->type) {
        g->m_1D8 |= 0x8000;
        g = g_lsGame_002EEC54;
    }
    if (!(g->m_1D8 & 0x10000)) {
        LsActor* w = Cs_Actor_Fn_000B5077(actor);
        if (w != NULL && w->cls != NULL && w->cls->m_28 != 0x1E && w->weaponFX->m_ammo == 1 && w->weaponFX->m_reserve > 0)
            g_lsGame_002EEC54->m_1D8 |= 0x10000;
    }
    Cs_Fn_00022992(game, actor, state);
    Cs_Fn_00022AC3(game, actor, state);
    if (state->callback != NULL && game != NULL)
        state->callback(game, actor, state);
    Cs_Fn_000227D9(actor, (s32)game);
    if (!(actor->m_flagsA0 & 0x80000000) && game->clock != 0)
        Cs_Cutscene_Fn_0002C458(g_csScriptCutscene_002EB6AC, 0);
    Script_CameraTweak_00024347(game, actor, state, NULL);
    Cs_Inventory_ReleaseSpare_0003B31F((void*)g_lsPlayer_002CF220->m_D8, actor);
    return 0;
}

// ==== Neo's script ================================================================================
u8 __thiscall Cs_Player_IsFlag94Set_00047DAB(LsPlayerState* player, s32 bit);   // SX3Player.cpp
PON_REF(0x00047DAB, &Cs_Player_IsFlag94Set_00047DAB);
void __thiscall Cs_Actor_Fn_0002A905(LsActor* actor, f32 a);                   // ScriptSetup.cpp
PON_REF(0x0002A905, &Cs_Actor_Fn_0002A905);
u8 Cs_Fn_0002B630(LsGame* game);                                                // ScriptSetup.cpp
PON_REF(0x0002B630, &Cs_Fn_0002B630);

// Neo's update: the first frame sets the brain up (behaviour 3; +0x188 unless
// the player object's flag 0x2C is set); while 0x0002B630 says so (hypothesis:
// another character plays Neo) the common character update runs, else the
// player update.
// PON_TEST: ret=int seeds=96 poke=0x40100194:{0|0|5} poke=0x40200110:0x40800000
// PON_TEST: stub=0x00047DAB:{0|1|0x100} stub=0x0002B630:{0|1|0x100} poke=0x40200120:{0|0x00018760}
// PON_TEST: args={0x40000100|0x40000100|0},ptr,ptr poke=0x002EED30:8
PON_FUNC(0x000233DC) int Cs_NeoUpdate(LsGame* game, LsActor* actor, LsState* state) {
    Cs_Actor_PrintSection(actor, "Neo");
    if (actor->m_094 == 0) {
        Cs_AddFlags30000000(actor);
        actor->m_458 = 1.0f;
        actor->m_flags88 |= 0x20000;
        state->brain->m_0B8 = 3;
        state->brain->m_0C0 = 10000.0f;
        state->brain->m_0C4 = 1.0f;
        if (!Cs_Player_IsFlag94Set_00047DAB(g_lsPlayer_002CF220, 0x2C))
            state->brain->m_188 = 1;
        state->brain->m_0C8 = 60.0f;
        Cs_Actor_Fn_0002A905(actor, 100.0f);
    }
    if (Cs_Fn_0002B630(game)) {
        Cs_Update_000220E1(game, actor, state);
        if (state->callback != NULL && game != NULL)
            state->callback(game, actor, state);
    } else {
        Cs_PlayerUpdate(game, actor, state);
    }
    return 0;
}

// PON_TEST: conv=thiscall args={0x40000100|0x40000100|0},ptr ret=void seeds=96 use=cs
PON_FUNC(0x000234C2) void LsActorLocalVar::Script_000234C2(LsGame* game, LsActor* actor) {
    LsState st;
    if (!Cs_Enter(this, actor, &st))
        return;
    if (actor->m_094 == 0) {
        st.brain->m_0B8 = 3;
        st.callback = Script_GetActorScript(game, actor, &st);
        update = st.update;
        callback = st.callback;
    }
    Cs_NeoUpdate(game, actor, &st);
    Cs_Leave(this, &st);
}

// PON_TEST: args=ptr,ptr,ptr ret=void use=create
PON_FUNC(0x0002355A) void Cs_Create_0002355A(LsGame* game, LsActor* actor, LsState*) {
    Cs_Create<LsActorLocalVar>(game, actor, &LsActorLocalVar::Script_000234C2);
}
