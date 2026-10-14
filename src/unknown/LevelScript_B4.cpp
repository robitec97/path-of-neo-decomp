// LevelScript_B4.cpp - the scripts of beat 4 ("Beat 4 Levels": 6.0
// B4_Lafayette_Hotel, 6.1 B4_Lafayette_Basement, 6.2 B4_Sewer_Underground),
// 0x000193AC-0x00019566: preloads and inits only. See LevelScript_B1.cpp for
// the file split and LevelScript.h for the views.
#include "unknown/LevelScript.h"

PON_DATA(0x002EA61C) u8 s_b4Flag;       // cleared by the Basement preload (no other reference)

// Lafayette Basement (6.1) preloads (always) and clears its flag.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EA61C:{0|1}
PON_FUNC(0x000193AC) int B4_Basement_Preload(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(8);
    Script_LoadResource_0002BEE1(0);
    Script_LoadResource_0002BEE1(0xE);
    Script_LoadResource_0002BEE1(0x29);
    Script_LoadResource_0002BEE1(6);
    s_b4Flag = 0;
    return 0;
}

// Sewer Underground (6.2) preloads (always).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x000193DC) int B4_Sewer_Preload(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(0x85);
    Script_LoadResource_0002BEE1(0x72);
    Script_LoadResource_0002BEE1(0x9E);
    Script_LoadResource_0002BEE1(0x2C);
    Script_LoadResource_0002BEE1(0x35);
    Script_LoadResource_0002BEE1(0);
    Script_LoadResource_0002BEE1(0x2F);
    Script_LoadResource_0002BEE1(0x3B);
    Script_LoadResource_0002BEE1(0x11F);
    Script_LoadResource_0002BEE1(0x4E);
    Script_LoadResource_0002BEE1(0x34);
    Script_LoadResource_0002BEE1(0x51);
    Script_LoadResource_0002BEE1(6);
    Script_LoadResource_0002BEE1(0x2A);
    Script_LoadResource_0002BEE1(0x29);
    Script_LoadResource_0002BEE1(8);
    Script_LoadResource_0002BEE1(0x21);
    Script_LoadResource_0002BEE1(0x22);
    Script_LoadResource_0002BEE1(0xF);
    Script_LoadResource_0002BEE1(0x10);
    Script_LoadResource_0002BEE1(0x11);
    Script_LoadResource_0002BEE1(4);
    Script_LoadResource_0002BEE1(0x3C);
    Script_LoadResource_0002BEE1(0xB0);
    Script_LoadResource_0002BEE1(0xB1);
    Script_LoadResource_0002BEE1(0x4A);
    Script_LoadResource_0002BEE1(0x18);
    return 0;
}

// Lafayette Hotel (6.0): no update, preloads.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x000194B1) int B4_Hotel_Init(LsGame*, LsActor*, LsState* state) {
    state->update = Stub_000187A3;
    Script_LoadResource_0002BEE1(4);
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x35);
        Script_LoadResource_0002BEE1(0x91);
        Script_LoadResource_0002BEE1(0x92);
        Script_LoadResource_0002BEE1(0x2C);
        Script_LoadResource_0002BEE1(0x9E);
        Script_LoadResource_0002BEE1(0x72);
        Script_LoadResource_0002BEE1(0);
        Script_LoadResource_0002BEE1(0x43);
        Script_LoadResource_0002BEE1(0x85);
        Script_LoadResource_0002BEE1(6);
    }
    return 0;
}

// Lafayette Basement (6.1).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x00019525) int B4_Basement_Init(LsGame* game, LsActor* actor, LsState* state) {
    B4_Basement_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Sewer Underground (6.2).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x00019546) int B4_Sewer_Init(LsGame* game, LsActor* actor, LsState* state) {
    B4_Sewer_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}
