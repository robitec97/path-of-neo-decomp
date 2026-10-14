// LevelScript_B8.cpp - the scripts of beat 8 ("Beat 8 Levels": 11.0
// B8_Captains_Meeting, 11.1 B8_AI_Tutorial, 11.2 B8_Sewer_Junction, 11.3
// B8_Dilapidated_Warehouse, 11.4 B8_Restaurant_Bar, 11.5 B8_Sewer_Sluice),
// 0x0001A558-0x0001AA2D. See LevelScript_B1.cpp for the file split and
// LevelScript.h for the views. Original quirk: the Sewer Sluice init does not
// set the state's update (0x0001AA17).
#include "unknown/LevelScript.h"

// Captains Meeting (11.0) preloads.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x0001A558) int B8_CaptainsMeeting_Preload(LsGame*, LsActor*, LsState*) {
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0);
        Script_LoadResource_0002BEE1(0x3B);
        Script_LoadResource_0002BEE1(0x4A);
        Script_LoadResource_0002BEE1(0x29);
        Script_LoadResource_0002BEE1(0x2A);
        Script_LoadResource_0002BEE1(0x2B);
        Script_LoadResource_0002BEE1(6);
        Script_LoadResource_0002BEE1(0x3C);
        Script_LoadResource_0002BEE1(0x3D);
        Script_LoadResource_0002BEE1(0x74);
        Script_LoadResource_0002BEE1(0x75);
        Script_LoadResource_0002BEE1(9);
        Script_LoadResource_0002BEE1(0x22);
        Script_LoadResource_0002BEE1(0xF);
    }
    Script_LoadResource_0002BEE1(4);
    return 0;
}

// AI Tutorial (11.1) preloads (always).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001A5D1) int B8_AITutorial_Preload(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(0);
    Script_LoadResource_0002BEE1(0x9F);
    Script_LoadResource_0002BEE1(0x7C);
    Script_LoadResource_0002BEE1(6);
    Script_LoadResource_0002BEE1(0x2A);
    Script_LoadResource_0002BEE1(0x11);
    Script_LoadResource_0002BEE1(0xA8);
    Script_LoadResource_0002BEE1(4);
    Script_LoadResource_0002BEE1(0x29);
    Script_LoadResource_0002BEE1(0xB7);
    Script_LoadResource_0002BEE1(0x18);
    Script_LoadResource_0002BEE1(0xAF);
    Script_LoadResource_0002BEE1(0x28);
    Script_LoadResource_0002BEE1(0x138);
    Script_LoadResource_0002BEE1(0x12B);
    Script_LoadResource_0002BEE1(9);
    Script_LoadResource_0002BEE1(0x2D);
    Script_LoadResource_0002BEE1(0x2B);
    Script_LoadResource_0002BEE1(0x9A);
    Script_LoadResource_0002BEE1(0x76);
    Script_LoadResource_0002BEE1(0x4A);
    Script_LoadResource_0002BEE1(0x75);
    return 0;
}

// Sewer Junction (11.2) preloads (always).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001A689) int B8_SewerJunction_Preload(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(0x2A);
    Script_LoadResource_0002BEE1(6);
    Script_LoadResource_0002BEE1(0);
    Script_LoadResource_0002BEE1(4);
    Script_LoadResource_0002BEE1(4);
    Script_LoadResource_0002BEE1(0x3C);
    Script_LoadResource_0002BEE1(0x38);
    Script_LoadResource_0002BEE1(0x75);
    Script_LoadResource_0002BEE1(0x4E);
    Script_LoadResource_0002BEE1(0x3D);
    Script_LoadResource_0002BEE1(0x2B);
    return 0;
}

// Dilapidated Warehouse (11.3) preloads.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x0001A6DC) int B8_Warehouse_Preload(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(4);
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x28);
        Script_LoadResource_0002BEE1(0x59);
        Script_LoadResource_0002BEE1(0);
        Script_LoadResource_0002BEE1(6);
        Script_LoadResource_0002BEE1(0x18);
        Script_LoadResource_0002BEE1(8);
        Script_LoadResource_0002BEE1(0x3C);
        Script_LoadResource_0002BEE1(0x2A);
        Script_LoadResource_0002BEE1(0x3B);
        Script_LoadResource_0002BEE1(0x2F);
        Script_LoadResource_0002BEE1(0x11F);
        Script_LoadResource_0002BEE1(0x9C);
        Script_LoadResource_0002BEE1(9);
        Script_LoadResource_0002BEE1(0x2B);
        Script_LoadResource_0002BEE1(0x50);
        Script_LoadResource_0002BEE1(0x18);
        Script_LoadResource_0002BEE1(0x2E);
        Script_LoadResource_0002BEE1(0x11);
        Script_LoadResource_0002BEE1(9);
    }
    return 0;
}

// Dilapidated Warehouse's player: in zone 0 (flagged +0xA0 bit 27), when
// trigger 104 fired, 0x0002C8B6(game, actor, state, 0, 0, 1.0, 1).
// PON_TEST: args=ptr,ptr,ptr ret=int stub=0x0002B769:{0|0|1} poke=0x401001A0:{0x08000000|0x08000000|0}
// PON_TEST: poke=0x401002A0:0x40800000 poke=0x4080006C:{0x40900000|0x40900000|0xFFFFC8C0} poke=0x40903770:{0x40|0xBF}
PON_FUNC(0x0001A785) int B8_Warehouse_UpdatePlayer(LsGame* game, LsActor* actor, LsState* state) {
    if (actor->ZoneIndex_0002B769(game) == 0 && (actor->m_flagsA0 & 0x08000000)) {
        LsZone* zone = actor->zone;
        state->zone = zone;
        u32 addr = (u32)zone->triggers + 104 * sizeof(LsTrigger);   // tested for NULL as an address
        state->trigger = (LsTrigger*)addr;
        if (addr != 0 && (((LsTrigger*)addr)->m_flags30 & 0x40))
            Script_Fn_0002C8B6(game, actor, state, 0, 0, 1.0f, 1);
    }
    return 0;
}

// Dilapidated Warehouse's other actors: in zone 0 (flagged), when trigger 103
// fired, 0x0002AD25(trigger, 0, 5.0, 0, 0).
// PON_TEST: args=ptr,ptr,ptr ret=int stub=0x0002B769:{0|0|1} poke=0x401001A0:{0x08000000|0x08000000|0}
// PON_TEST: poke=0x401002A0:0x40800000 poke=0x4080006C:{0x40900000|0x40900000|0xFFFFC948} poke=0x409036E8:{0x40|0xBF}
PON_FUNC(0x0001A7DF) int B8_Warehouse_UpdateNpc(LsGame* game, LsActor* actor, LsState* state) {
    if (actor->ZoneIndex_0002B769(game) == 0 && (actor->m_flagsA0 & 0x08000000)) {
        LsZone* zone = actor->zone;
        state->zone = zone;
        u32 addr = (u32)zone->triggers + 103 * sizeof(LsTrigger);   // tested for NULL as an address
        state->trigger = (LsTrigger*)addr;
        if (addr != 0 && (((LsTrigger*)addr)->m_flags30 & 0x40))
            actor->Fn_0002AD25((LsTrigger*)addr, 0, 5.0f, 0, 0);
    }
    return 0;
}

// Restaurant Bar (11.4) preloads.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x0001A838) int B8_RestaurantBar_Preload(LsGame*, LsActor*, LsState*) {
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x28);
        Script_LoadResource_0002BEE1(0x2A);
        Script_LoadResource_0002BEE1(6);
        Script_LoadResource_0002BEE1(0x29);
        Script_LoadResource_0002BEE1(0);
        Script_LoadResource_0002BEE1(0x9D);
        Script_LoadResource_0002BEE1(4);
        Script_LoadResource_0002BEE1(0x3C);
        Script_LoadResource_0002BEE1(0x2B);
        Script_LoadResource_0002BEE1(0x59);
        Script_LoadResource_0002BEE1(0x3D);
        Script_LoadResource_0002BEE1(0x75);
        Script_LoadResource_0002BEE1(0x51);
        Script_LoadResource_0002BEE1(0x74);
        Script_LoadResource_0002BEE1(0x2D);
        Script_LoadResource_0002BEE1(0x11F);
        Script_LoadResource_0002BEE1(0x9C);
        Script_LoadResource_0002BEE1(0x9A);
    }
    Script_LoadResource_0002BEE1(4);
    return 0;
}

// Sewer Sluice (11.5) preloads (always).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001A8DF) int B8_SewerSluice_Preload(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(0x2A);
    Script_LoadResource_0002BEE1(0x29);
    Script_LoadResource_0002BEE1(6);
    Script_LoadResource_0002BEE1(0x11);
    Script_LoadResource_0002BEE1(0);
    Script_LoadResource_0002BEE1(0x2F);
    Script_LoadResource_0002BEE1(0x3B);
    Script_LoadResource_0002BEE1(4);
    Script_LoadResource_0002BEE1(0x3C);
    Script_LoadResource_0002BEE1(0x4A);
    Script_LoadResource_0002BEE1(9);
    return 0;
}

// Captains Meeting (11.0): the empty event callback.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC54:0x40800000
PON_FUNC(0x0001A932) int B8_CaptainsMeeting_Init(LsGame* game, LsActor* actor, LsState* state) {
    B8_CaptainsMeeting_Preload(game, actor, state);
    state->update = Stub_000187A3;
    g_lsGame_002EEC54->event = LsEvent_Empty_00023ECD;
    return 0;
}

// AI Tutorial (11.1).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001A962) int B8_AITutorial_Init(LsGame* game, LsActor* actor, LsState* state) {
    B8_AITutorial_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Sewer Junction (11.2): the `return true` condition.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC54:0x40800000
PON_FUNC(0x0001A983) int B8_SewerJunction_Init(LsGame* game, LsActor* actor, LsState* state) {
    B8_SewerJunction_Preload(game, actor, state);
    state->update = Stub_000187A3;
    g_lsGame_002EEC54->condition = LsCondition_True_000A8D8C;
    return 0;
}

// Dilapidated Warehouse (11.3).
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x0001A9B3) int B8_Warehouse_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = B8_Warehouse_UpdatePlayer;
    else
        *out = B8_Warehouse_UpdateNpc;
    return 0;
}

// Dilapidated Warehouse (11.3).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001A9D5) int B8_Warehouse_Init(LsGame* game, LsActor* actor, LsState* state) {
    B8_Warehouse_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Restaurant Bar (11.4).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001A9F6) int B8_RestaurantBar_Init(LsGame* game, LsActor* actor, LsState* state) {
    B8_RestaurantBar_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Sewer Sluice (11.5): preloads only (the state's update is left as it is).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001AA17) int B8_SewerSluice_Init(LsGame* game, LsActor* actor, LsState* state) {
    B8_SewerSluice_Preload(game, actor, state);
    return 0;
}
