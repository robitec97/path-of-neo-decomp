// LevelScript_B3.cpp - the scripts of beat 3 ("Beat 3 Levels": 5.0
// B3_KungFu_Compound, 5.1 B3_Bamboo_Forest, 5.2 B3_Japanese_winter, 5.3
// B3_Axe_Army, 5.4 B3_Gunrunners, 5.5 B3_Dojo, 5.6 B3_Skyline),
// 0x00018FA6-0x000193AB. See LevelScript_B1.cpp for the file split and
// LevelScript.h for the views.
//
// Observed: Axe Army scores the player (CSX3Player::AddScore) when an enemy
// still in the fight reaches trigger 80 of zone 0; the amount is set through
// the level condition callback (the condition id is the score).
#include "unknown/LevelScript.h"

// Whether the actor is in zone `zone` of the level (an inline helper emitted
// out of line; returns 0 / 1).
// PON_TEST: conv=thiscall args=ptr,{0|1|2} ret=bool poke=0x4000023C:0x40800000 poke=0x4080009C:0x40900000
// PON_TEST: poke=0x4F0002A0:{0x40900000|0x409000F0|0x409001E0|0x40900010}
PON_FUNC(0x00018FA6) bool LsActor::IsInZone_00018FA6(LsGame* game, s32 index) {
    return &game->map->zones[index] == zone;
}

// Japanese Winter (5.2) preloads.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x00018FCE) int B3_JapaneseWinter_Preload(LsGame*, LsActor*, LsState*) {
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x6E);
        Script_LoadResource_0002BEE1(0x6F);
        Script_LoadResource_0002BEE1(0x102);
        Script_LoadResource_0002BEE1(0x106);
        Script_LoadResource_0002BEE1(0x101);
        Script_LoadResource_0002BEE1(0x103);
        Script_LoadResource_0002BEE1(0xA4);
        Script_LoadResource_0002BEE1(0x10A);
        Script_LoadResource_0002BEE1(0x109);
    }
    return 0;
}

// Gunrunners (5.4) preloads.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x00019031) int B3_Gunrunners_Preload(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(4);
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x56);
        Script_LoadResource_0002BEE1(0x62);
        Script_LoadResource_0002BEE1(0x63);
        Script_LoadResource_0002BEE1(0xA3);
        Script_LoadResource_0002BEE1(0x30);
        Script_LoadResource_0002BEE1(9);
        Script_LoadResource_0002BEE1(6);
        Script_LoadResource_0002BEE1(0x3C);
        Script_LoadResource_0002BEE1(0x8F);
        Script_LoadResource_0002BEE1(0x90);
        Script_LoadResource_0002BEE1(0xAA);
        Script_LoadResource_0002BEE1(0xAE);
        Script_LoadResource_0002BEE1(0x4C);
        Script_LoadResource_0002BEE1(0x29);
    }
    return 0;
}

// ---- Axe Army (5.3) --------------------------------------------------------------------------
PON_DATA(0x002EA618) s32 s_b3Score;     // points for an enemy reaching the gate

// The level condition stores its id as the score; returns false.
// PON_TEST: args=ptr,ptr,{0|5|100|-1} ret=bool
PON_FUNC(0x000190B9) u8 B3_AxeArmy_Condition(LsGame*, LsActor*, s32 id) {
    s_b3Score = id;
    return 0;
}

// The enemies' callback: in zone 0, when trigger 80 fired, the actor is
// marked done (+0x94 = -1) and, if still in the fight, scores.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x40100194:{0|-1|5} poke=0x4000023C:0x40800000 poke=0x4080009C:0x40900000
// PON_TEST: poke=0x401002A0:{0x40900000|0x40900000|0x409000F0} poke=0x4090006C:{0x40A00000|0x40A00000|0xFFFFD580}
// PON_TEST: poke=0x40A02AB0:{0x40|0xBF} poke=0x40100278:0x40B00000 poke=0x40B005D4:{0|0x200} poke=0x002CF220:0x40C00000
// PON_TEST: poke=0x002EA618:{10|250} execute=0x00018FA6
PON_FUNC(0x000190C5) int B3_AxeArmy_UpdateNpc(LsGame* game, LsActor* actor, LsState* state) {
    if (actor->m_094 != -1 && actor->IsInZone_00018FA6(game, 0)) {
        LsZone* zone = actor->zone;
        state->zone = zone;
        u32 addr = (u32)zone->triggers + 80 * sizeof(LsTrigger);   // tested for NULL as an address
        state->trigger = (LsTrigger*)addr;
        if (addr != 0 && (((LsTrigger*)addr)->m_flags30 & 0x40)) {
            actor->m_094 = -1;
            if (!(actor->ai->m_flags5D4 & 0x200))
                g_lsPlayer_002CF220->AddScore(s_b3Score);
        }
    }
    return 0;
}

// Dojo (5.5) preloads.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x0001912E) int B3_Dojo_Preload(LsGame*, LsActor*, LsState*) {
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x49);
        Script_LoadResource_0002BEE1(0x4B);
        Script_LoadResource_0002BEE1(0x81);
        Script_LoadResource_0002BEE1(0xE6);
        Script_LoadResource_0002BEE1(0x7F);
        Script_LoadResource_0002BEE1(0xE4);
    }
    Script_LoadResource_0002BEE1(4);
    return 0;
}

// Skyline (5.6): far clip planes (B13's helper).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x00019178) int B3_Skyline_Setup(LsGame*, LsActor*, LsState*) {
    B13_SetClipPlanes(-1.0f, 450000.0f);
    return 0;
}

// Kung Fu Compound (5.0) preloads.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x00019197) int B3_KungFu_Preload(LsGame*, LsActor*, LsState*) {
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x45);
        Script_LoadResource_0002BEE1(1);
        Script_LoadResource_0002BEE1(0x52);
        Script_LoadResource_0002BEE1(0x64);
        Script_LoadResource_0002BEE1(0x10C);
        Script_LoadResource_0002BEE1(0xAB);
        Script_LoadResource_0002BEE1(0x7F);
        Script_LoadResource_0002BEE1(0x1A6);
    }
    return 0;
}

// A script function that only looks the actor's zone index up (the result is
// unused); Rat Maze (B2) and Kung Fu Compound give it to their actors.
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x000191E7) int LevelScript_ZoneIndexOnly_000191E7(LsGame* game, LsActor* actor, LsState*) {
    actor->ZoneIndex_0002B769(game);
    return 0;
}

// ---- level inits and actor script getters ----------------------------------------------------
// Japanese Winter (5.2).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x000191F7) int B3_JapaneseWinter_Init(LsGame* game, LsActor* actor, LsState* state) {
    B3_JapaneseWinter_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Gunrunners (5.4).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x00019218) int B3_Gunrunners_Init(LsGame* game, LsActor* actor, LsState* state) {
    B3_Gunrunners_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Bamboo Forest (5.1): no update, preloads.
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x00019239) int B3_BambooForest_Init(LsGame*, LsActor*, LsState* state) {
    state->update = Stub_000187A3;
    Script_LoadResource_0002BEE1(0xFE);
    Script_LoadResource_0002BEE1(0xAD);
    Script_LoadResource_0002BEE1(0x23);
    Script_LoadResource_0002BEE1(0x7E);
    Script_LoadResource_0002BEE1(0xB8);
    Script_LoadResource_0002BEE1(0xE8);
    return 0;
}

// Axe Army (5.3): the enemies run the gate callback.
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x00019280) int B3_AxeArmy_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = Stub_000187A3;
    else
        *out = B3_AxeArmy_UpdateNpc;
    return 0;
}

// Axe Army (5.3): no update, the empty event callback, preloads, the score condition.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1} poke=0x002EEC54:0x40800000
PON_FUNC(0x000192A2) int B3_AxeArmy_Init(LsGame*, LsActor*, LsState* state) {
    state->update = Stub_000187A3;
    g_lsGame_002EEC54->event = LsEvent_Empty_00023ECD;
    Script_LoadResource_0002BEE1(4);
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x60);
        Script_LoadResource_0002BEE1(0x61);
        Script_LoadResource_0002BEE1(0x11D);
        Script_LoadResource_0002BEE1(0x7F);
        Script_LoadResource_0002BEE1(0x80);
    }
    g_lsGame_002EEC54->condition = B3_AxeArmy_Condition;
    return 0;
}

// Dojo (5.5).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001930B) int B3_Dojo_Init(LsGame* game, LsActor* actor, LsState* state) {
    B3_Dojo_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Every actor gets the empty callback (the dispatcher's most common getter;
// the linker kept this file's copy of the identical functions).
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int
PON_FUNC(0x0001932C) int LevelScript_GetActorScriptEmpty_0001932C(LsGame*, LsActor*, LsState*, LsScriptFn* out, s32) {
    *out = Stub_000187A3;
    return 0;
}

// Skyline (5.6).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x00019339) int B3_Skyline_Init(LsGame* game, LsActor* actor, LsState* state) {
    B3_Skyline_Setup(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Kung Fu Compound (5.0): the player runs the zone-index function.
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x0001935A) int B3_KungFu_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = LevelScript_ZoneIndexOnly_000191E7;
    else
        *out = Stub_000187A3;
    return 0;
}

// Kung Fu Compound (5.0): preloads, no update, the empty condition.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC54:0x40800000
PON_FUNC(0x0001937C) int B3_KungFu_Init(LsGame* game, LsActor* actor, LsState* state) {
    B3_KungFu_Preload(game, actor, state);
    state->update = Stub_000187A3;
    g_lsGame_002EEC54->condition = LsCondition_False_00018760;
    return 0;
}
