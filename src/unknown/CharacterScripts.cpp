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
struct LsWeaponStats {           // WeaponStats.h's WeaponStatsRecord
    u8 m_00[0x7C];
    s32 m_7C;                    // 0x7C: shots in a burst
    s32 m_80;                    // 0x80: pause (x stat 14)
};
struct LsWeaponFX {              // WeaponStats.h's WeaponFX
    u8 m_000[0x122];
    s16 m_122;                   // 0x122: shots of this burst
    s16 m_124;                   // 0x124: frames of this pause
    u8 m_126[0x128 - 0x126];
    LsWeaponStats* stats;        // 0x128
};
PON_OFFSET(LsWeaponFX, stats, 0x128);
// PON_FIXTURE burst: poke=0x40300520:{0|0x40400000|0x40400000|0x40400000} poke=0x4040053C:{0|0x40500000|0x40500000}
// PON_FIXTURE burst: poke=0x40500628:0x40600000 poke=0x4060017C:{3|5} poke=0x40600180:{2|10}
// PON_FIXTURE burst: poke=0x40500620:{0x20000|0x30000|0x50000|0x40000|0x60000|0x00010003|0x00050002}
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
// PON_TEST: args=float,float,float ret=float seeds=128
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
