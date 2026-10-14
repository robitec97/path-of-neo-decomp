// LevelScript_B6.cpp - the scripts of beat 6 ("Beat 6 Levels": 8.0
// B6_Subway_Showdown, 8.1 B6_Train_Station, 8.2 B6_Underground_Construction,
// 8.3 / 8.4 B6_Urban_Sprawl (two halves)), 0x00019817-0x00019DAD. See
// LevelScript_B1.cpp for the file split and LevelScript.h for the views.
//
// Observed: Subway Showdown tracks the fight with the agent (type 0x34,
// +0x14C == 1): flag bits when the agent's health falls to 1/4 and 1/2 of its
// start value and when the player's falls to 3/4, 1/2 and 1/4 of its maximum,
// and when trigger 2 of zone 0 fires (the double constants 0.25 / 0.5 / 0.75
// are compared on the x87 stack). The flags are not read in this file.
#include "unknown/LevelScript.h"

// Removes behaviour flags from an AI agent (an out-of-line copy of an inline
// member; it still passes the flags to 0x00097A83, which ORs them into the
// fight AI).
// PON_TEST: conv=thiscall args={0|0x100|0xFFFFFFFF} ret=void poke=0x4F000430:{0|0x100|0xFFFFFFFF}
PON_FUNC(0x00019817) void LsAgent::RemoveFlags_00019817(u32 flags) {
    m_flags330 &= ~flags;
    SetFightFlags_00097A83(flags);
    FlagsChanged_00097AA5();
}

// ---- Subway Showdown (8.0) -------------------------------------------------------------------
PON_DATA(0x002EA620) u32 s_b6PlayerHealthSteps;   // 1/2/4: player health <= 3/4, 1/2, 1/4; 8: agent <= 1/2
PON_DATA(0x002EA624) f32 s_b6PlayerMaxHealth;
PON_DATA(0x002EA628) s32 s_b6Var628;              // cleared by the init and the preload only
PON_DATA(0x002EA62C) u32 s_b6FightFlags;          // 1: agent <= 1/4; 2: trigger 0:2 fired; 4: agent +0x88 bit 0x10
PON_DATA(0x002EA630) f32 s_b6AgentMaxHealth;
PON_DATA(0x002EA634) s32 s_b6Var634;              // cleared by the init only

// Preloads and clears the fight state.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x0001983A) int B6_SubwayShowdown_Preload(LsGame*, LsActor*, LsState*) {
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0xE);
        Script_LoadResource_0002BEE1(0x34);
        Script_LoadResource_0002BEE1(4);
        Script_LoadResource_0002BEE1(9);
        Script_LoadResource_0002BEE1(0x29);
    }
    s_b6Var628 = 0;
    s_b6FightFlags = 0;
    s_b6PlayerHealthSteps = 0;
    s_b6AgentMaxHealth = 0.0f;
    s_b6PlayerMaxHealth = 0.0f;
    return 0;
}

// The player: on frame 1 remembers its maximum health; on frame 2 makes
// actor (0x29, 3) target it (0x0002B615(game, 3, 0) first); in zone 0
// (flagged +0xA0 bit 27) flags trigger 2 when it fired.
// PON_TEST: args=ptr,ptr,ptr ret=int seeds=96 poke=0x40100194:{0|1|2|3} poke=0x40100278:0x40800000 poke=0x40800864:0x40900000
// PON_TEST: poke=0x40900028:{100|0x7FFFFFFF|-5} stub=0x0002B575:{0x41000000|0} stub=0x0002B769:{0|1}
// PON_TEST: poke=0x401001A0:{0x08000000|0} poke=0x401002A0:0x40A00000 poke=0x40A0006C:{0x40B00000|0x40B00000|0xFFFFFEF0}
// PON_TEST: poke=0x40B00140:{0x40|0xBF|0x240}
PON_FUNC(0x00019894) int B6_SubwayShowdown_UpdatePlayer(LsGame* game, LsActor* actor, LsState* state) {
    s32 frame = actor->m_094;
    if (frame == 1) {
        s_b6PlayerMaxHealth = (f32)actor->ai->fightAI->maxHealth;
    } else if (frame > 1 && frame == 2) {
        Script_Fn_0002B615(game, 3, 0);
        LsActor* other = Script_FindActor_0002B575(game, 0x29, 3);
        if (other != NULL)
            actor->Fn_0002B934(other, false);
    }
    if (actor->ZoneIndex_0002B769(game) == 0 && (actor->m_flagsA0 & 0x08000000)) {
        LsZone* zone = actor->zone;
        state->zone = zone;
        u32 addr = (u32)zone->triggers + 2 * sizeof(LsTrigger);   // tested for NULL as an address
        state->trigger = (LsTrigger*)addr;
        if (addr != 0 && (((LsTrigger*)addr)->m_flags30 & 0x40)) {
            ((LsTrigger*)addr)->m_flags31 |= 2;
            s_b6FightFlags |= 2;
        }
    }
    return 0;
}

// The agent: on frame 1 remembers its maximum health, later sets the health
// step flags (see the file comment); +0x88 bit 0x10 sets fight flag 4.
// PON_FIXTURE agent: poke=0x40100278:0x40800000 poke=0x40800864:0x40900000 poke=0x40900028:{100|40}
// PON_FIXTURE agent: poke=0x002EEC54:0x40A00000 poke=0x40A00144:0x40B00000
// PON_TEST: args=ptr,ptr,ptr ret=int seeds=256 use=agent poke=0x40100194:{0|1|2|5}
// PON_TEST: poke=0x002EA62C:{0|1|2|3|4} poke=0x002EA620:{0|1|3|7|0xF|8|2|4}
// PON_TEST: poke=0x002EA630:{0x42C80000|0x42200000|0x7FC00000} poke=0x401004C0:{0x41C80000|0x41C80001|0x42480000|0x42480001|0x41000000|0x42C80000|0x7FC00000}
// PON_TEST: poke=0x002EA624:{0x42C80000|0x3F800000|0} poke=0x40B003C0:{0x42960000|0x42960001|0x42480000|0x42480001|0x41C80000|0x41C80001|0x7FC00000|0x41000000}
// PON_TEST: poke=0x40100188:{0x10|0|0xFFFFFFEF}
PON_FUNC(0x00019936) int B6_SubwayShowdown_UpdateAgent(LsGame*, LsActor* actor, LsState*) {
    s32 frame = actor->m_094;
    if (frame == 1) {
        s_b6AgentMaxHealth = (f32)actor->ai->fightAI->maxHealth;
    } else if (frame > 1) {
        if (!(s_b6FightFlags & 1) && (x87)s_b6AgentMaxHealth * 0.25 >= (x87)actor->health)
            s_b6FightFlags |= 1;
        f32 ratio = g_lsGame_002EEC54->player->health / s_b6PlayerMaxHealth;
        u32 steps = s_b6PlayerHealthSteps;
        if (!(steps & 1) && 0.75 >= (x87)ratio) {
            steps |= 1;
            s_b6PlayerHealthSteps = steps;
        }
        if (!(steps & 2) && 0.5 >= (x87)ratio) {
            steps |= 2;
            s_b6PlayerHealthSteps = steps;
        }
        if (!(steps & 4) && 0.25 >= (x87)ratio) {
            steps |= 4;
            s_b6PlayerHealthSteps = steps;
        }
        if (!(steps & 8) && (x87)s_b6AgentMaxHealth * 0.5 >= (x87)actor->health) {
            steps |= 8;
            s_b6PlayerHealthSteps = steps;
        }
        if (!(steps & 1) && (s_b6FightFlags & 2)) {
            steps |= 1;
            s_b6PlayerHealthSteps = steps;
        }
    }
    if ((actor->m_flags88 & 0x10) && !(s_b6FightFlags & 4))
        s_b6FightFlags |= 4;
    return 0;
}

// ---- Train Station (8.1) / Urban Sprawl (8.3, 8.4) ------------------------------------------
// Train Station preloads (always).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x00019A63) int B6_TrainStation_Preload(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(0);
    Script_LoadResource_0002BEE1(0x67);
    Script_LoadResource_0002BEE1(6);
    Script_LoadResource_0002BEE1(0x2A);
    Script_LoadResource_0002BEE1(9);
    Script_LoadResource_0002BEE1(0x2D);
    Script_LoadResource_0002BEE1(0x2B);
    Script_LoadResource_0002BEE1(0x78);
    Script_LoadResource_0002BEE1(4);
    Script_LoadResource_0002BEE1(0xE1);
    Script_LoadResource_0002BEE1(0x29);
    Script_LoadResource_0002BEE1(0xA8);
    Script_LoadResource_0002BEE1(0x65);
    Script_LoadResource_0002BEE1(0x86);
    Script_LoadResource_0002BEE1(0x4C);
    Script_LoadResource_0002BEE1(0x34);
    Script_LoadResource_0002BEE1(0x11F);
    Script_LoadResource_0002BEE1(0x9A);
    Script_LoadResource_0002BEE1(0xB);
    Script_LoadResource_0002BEE1(8);
    return 0;
}

PON_DATA(0x002EA638) s32 s_b6CameraTweak;      // passed to 0x00024347 by Underground Construction's player

// Underground Construction's player: the camera tweaker helper.
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x00019B07) int B6_UndergroundConstruction_UpdatePlayer(LsGame* game, LsActor* actor, LsState* state) {
    Script_CameraTweak_00024347(game, actor, state, &s_b6CameraTweak);
    return 0;
}

// Urban Sprawl (8.3): far clip planes, preloads.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x00019B23) int B6_UrbanSprawl_Preload(LsGame*, LsActor*, LsState*) {
    B13_SetClipPlanes(-1.0f, 450000.0f);
    Script_LoadResource_0002BEE1(6);
    Script_LoadResource_0002BEE1(0x2A);
    Script_LoadResource_0002BEE1(0x2B);
    Script_LoadResource_0002BEE1(9);
    Script_LoadResource_0002BEE1(0x3C);
    Script_LoadResource_0002BEE1(4);
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x32);
        Script_LoadResource_0002BEE1(0x31);
        Script_LoadResource_0002BEE1(0x33);
        Script_LoadResource_0002BEE1(1);
        Script_LoadResource_0002BEE1(0x36);
        Script_LoadResource_0002BEE1(0x51);
        Script_LoadResource_0002BEE1(0x3D);
        Script_LoadResource_0002BEE1(0x34);
        Script_LoadResource_0002BEE1(0x4E);
        Script_LoadResource_0002BEE1(0x86);
    }
    return 0;
}

// Urban Sprawl, second half (8.4) preloads (always).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x00019BC2) int B6_UrbanSprawl2_Preload(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(6);
    Script_LoadResource_0002BEE1(0x2A);
    Script_LoadResource_0002BEE1(0x2B);
    Script_LoadResource_0002BEE1(9);
    Script_LoadResource_0002BEE1(0x3C);
    Script_LoadResource_0002BEE1(4);
    Script_LoadResource_0002BEE1(0x86);
    Script_LoadResource_0002BEE1(0x31);
    Script_LoadResource_0002BEE1(0x33);
    Script_LoadResource_0002BEE1(1);
    Script_LoadResource_0002BEE1(0x36);
    Script_LoadResource_0002BEE1(0x51);
    Script_LoadResource_0002BEE1(0x3D);
    Script_LoadResource_0002BEE1(0x34);
    Script_LoadResource_0002BEE1(0x4E);
    return 0;
}

// Urban Sprawl's other actors: on frame 1 the agent drops behaviour flag 0x100.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x40100194:{1|0|2} poke=0x4010026C:0x40800000 poke=0x4080005C:0x40900000
PON_FUNC(0x00019C34) int B6_UrbanSprawl_UpdateNpc(LsGame*, LsActor* actor, LsState*) {
    if (actor->m_094 == 1)
        actor->brain->agent->RemoveFlags_00019817(0x100);
    return 0;
}

// ---- level inits and actor script getters ----------------------------------------------------
// Subway Showdown (8.0).
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EA628:{0|5} poke=0x002EA634:{0|5}
PON_FUNC(0x00019C57) int B6_SubwayShowdown_Init(LsGame* game, LsActor* actor, LsState* state) {
    s_b6Var628 = 0;
    s_b6Var634 = 0;
    B6_SubwayShowdown_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Subway Showdown: the agent's part runs while its +0x14C is 1.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x4010024C:{1|0|2}
PON_FUNC(0x00019C86) int B6_SubwayShowdown_UpdateAgentIf(LsGame* game, LsActor* actor, LsState* state) {
    if (actor->m_14C == 1)
        B6_SubwayShowdown_UpdateAgent(game, actor, state);
    return 0;
}

// Train Station (8.1).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x00019CA7) int B6_TrainStation_Init(LsGame* game, LsActor* actor, LsState* state) {
    B6_TrainStation_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Underground Construction (8.2): the player runs the camera tweaker.
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x00019CC8) int B6_UndergroundConstruction_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = B6_UndergroundConstruction_UpdatePlayer;
    else
        *out = Stub_000187A3;
    return 0;
}

// Underground Construction (8.2): sets debug settings +0x1AC (every unlock flag).
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EF594:0x40800000
PON_FUNC(0x00019CEA) int B6_UndergroundConstruction_Init(LsGame*, LsActor*, LsState* state) {
    g_lsDebug_002EF594->m_1AC = 1;
    state->update = Stub_000187A3;
    return 0;
}

// Urban Sprawl (8.3).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x00019D07) int B6_UrbanSprawl_Init(LsGame* game, LsActor* actor, LsState* state) {
    B6_UrbanSprawl_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Urban Sprawl (8.3, 8.4): the other actors.
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x00019D28) int B6_UrbanSprawl_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = Stub_000187A3;
    else
        *out = B6_UrbanSprawl_UpdateNpc;
    return 0;
}

// Urban Sprawl, second half (8.4).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x00019D4A) int B6_UrbanSprawl2_Init(LsGame* game, LsActor* actor, LsState* state) {
    B6_UrbanSprawl2_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Subway Showdown: agents (type 0x34).
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x40100248:{0x34|0x35}
PON_FUNC(0x00019D6B) int B6_SubwayShowdown_UpdateNpc(LsGame* game, LsActor* actor, LsState* state) {
    if (actor->type == 0x34)
        B6_SubwayShowdown_UpdateAgentIf(game, actor, state);
    return 0;
}

// Subway Showdown (8.0).
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x00019D8C) int B6_SubwayShowdown_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = B6_SubwayShowdown_UpdatePlayer;
    else
        *out = B6_SubwayShowdown_UpdateNpc;
    return 0;
}
