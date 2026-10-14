// LevelScript_B5.cpp - the scripts of beat 5 ("Beat 5 Levels": 7.0 B5_Lobby,
// 7.1 B5_Ascent_Rooftop, 7.2 B5_Helicopter), 0x00019567-0x00019816. See
// LevelScript_B1.cpp for the file split and LevelScript.h for the views.
#include "unknown/LevelScript.h"

// Lobby (7.0) preloads.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x00019567) int B5_Lobby_Preload(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(4);
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x2A);
        Script_LoadResource_0002BEE1(0x29);
        Script_LoadResource_0002BEE1(9);
        Script_LoadResource_0002BEE1(0x2F);
        Script_LoadResource_0002BEE1(6);
        Script_LoadResource_0002BEE1(0x18);
        Script_LoadResource_0002BEE1(0x2B);
        Script_LoadResource_0002BEE1(0x3B);
        Script_LoadResource_0002BEE1(0x82);
        Script_LoadResource_0002BEE1(0x43);
        Script_LoadResource_0002BEE1(0x4A);
        Script_LoadResource_0002BEE1(0xB);
        Script_LoadResource_0002BEE1(0xA8);
    }
    return 0;
}

// Helicopter (7.2) preloads.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x000195DF) int B5_Helicopter_Preload(LsGame*, LsActor*, LsState*) {
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0xB2);
        Script_LoadResource_0002BEE1(0xB7);
        Script_LoadResource_0002BEE1(0x11F);
        Script_LoadResource_0002BEE1(9);
        Script_LoadResource_0002BEE1(0x29);
        Script_LoadResource_0002BEE1(6);
        Script_LoadResource_0002BEE1(0x2A);
        Script_LoadResource_0002BEE1(0xBC);
        Script_LoadResource_0002BEE1(0x51);
        Script_LoadResource_0002BEE1(0x4E);
        Script_LoadResource_0002BEE1(0x34);
        Script_LoadResource_0002BEE1(0x3B);
        Script_LoadResource_0002BEE1(0xA7);
        Script_LoadResource_0002BEE1(0x57);
        Script_LoadResource_0002BEE1(0xE);
        Script_LoadResource_0002BEE1(0x82);
        Script_LoadResource_0002BEE1(0x2C);
        Script_LoadResource_0002BEE1(0);
        Script_LoadResource_0002BEE1(0xF6);
        Script_LoadResource_0002BEE1(0x17B);
        Script_LoadResource_0002BEE1(0x17C);
        Script_LoadResource_0002BEE1(0x118);
    }
    Script_LoadResource_0002BEE1(4);
    return 0;
}

// Ascent Rooftop (7.1) preloads.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x000196B5) int B5_AscentRooftop_Preload(LsGame*, LsActor*, LsState*) {
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x2C);
        Script_LoadResource_0002BEE1(0x4A);
        Script_LoadResource_0002BEE1(9);
        Script_LoadResource_0002BEE1(0x29);
        Script_LoadResource_0002BEE1(6);
        Script_LoadResource_0002BEE1(0x2A);
        Script_LoadResource_0002BEE1(0x51);
        Script_LoadResource_0002BEE1(0x76);
        Script_LoadResource_0002BEE1(0);
        Script_LoadResource_0002BEE1(0x43);
        Script_LoadResource_0002BEE1(0x77);
        Script_LoadResource_0002BEE1(0x9D);
        Script_LoadResource_0002BEE1(0x22);
        Script_LoadResource_0002BEE1(0xF);
        Script_LoadResource_0002BEE1(0x21);
        Script_LoadResource_0002BEE1(0x10);
        Script_LoadResource_0002BEE1(0x11);
        Script_LoadResource_0002BEE1(0x2E);
    }
    Script_LoadResource_0002BEE1(4);
    return 0;
}

// Ascent Rooftop's other actors: a flagged actor (+0xA0 bit 27) whose zone's
// trigger 1 fired is hurt by 10000 (killed).
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x401001A0:{0x08000000|0x08000000|0} poke=0x401002A0:0x40800000
// PON_TEST: poke=0x4080006C:{0x40900000|0x40900000|0xFFFFFF78} poke=0x409000B8:{0x40|0xBF}
PON_FUNC(0x00019753) int B5_AscentRooftop_UpdateNpc(LsGame*, LsActor* actor, LsState* state) {
    if (actor->m_flagsA0 & 0x08000000) {
        LsZone* zone = actor->zone;
        state->zone = zone;
        u32 addr = (u32)zone->triggers + 1 * sizeof(LsTrigger);   // tested for NULL as an address
        state->trigger = (LsTrigger*)addr;
        if (addr != 0 && (((LsTrigger*)addr)->m_flags30 & 0x40))
            Script_HurtActor_0002746D(actor, 10000.0f);
    }
    return 0;
}

// Lobby (7.0).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x00019792) int B5_Lobby_Init(LsGame* game, LsActor* actor, LsState* state) {
    B5_Lobby_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Helicopter (7.2).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x000197B3) int B5_Helicopter_Init(LsGame* game, LsActor* actor, LsState* state) {
    B5_Helicopter_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Ascent Rooftop (7.1): the other actors run the kill-trigger callback.
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x000197D4) int B5_AscentRooftop_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = Stub_000187A3;
    else
        *out = B5_AscentRooftop_UpdateNpc;
    return 0;
}

// Ascent Rooftop (7.1).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x000197F6) int B5_AscentRooftop_Init(LsGame* game, LsActor* actor, LsState* state) {
    B5_AscentRooftop_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}
