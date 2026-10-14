// LevelScript_B9.cpp - the scripts of beat 9 ("Beat 9 Levels": 12.0
// B9_Teahouse, 12.1 B9_Teahouse_part2, 12.2 B9_Chinese_Market),
// 0x0001AA2E-0x0001AB06: preloads and inits. See LevelScript_B1.cpp for the
// file split and LevelScript.h for the views.
#include "unknown/LevelScript.h"

// Teahouse (12.0) preloads (always).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001AA2E) int B9_Teahouse_Preload(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(0x2A);
    Script_LoadResource_0002BEE1(4);
    Script_LoadResource_0002BEE1(9);
    Script_LoadResource_0002BEE1(6);
    Script_LoadResource_0002BEE1(0x2F);
    return 0;
}

// Teahouse Part 2 (12.1) preloads (always).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001AA57) int B9_Teahouse2_Preload(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(0xE);
    Script_LoadResource_0002BEE1(5);
    return 0;
}

// Chinese Market (12.2) preloads.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x0001AA6A) int B9_ChineseMarket_Preload(LsGame*, LsActor*, LsState*) {
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(5);
        Script_LoadResource_0002BEE1(0x28);
    }
    return 0;
}

// Teahouse (12.0): preloads, no update, GamePointers +0x6A0 = `return true`,
// the empty condition.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC54:0x40800000
PON_FUNC(0x0001AA86) int B9_Teahouse_Init(LsGame* game, LsActor* actor, LsState* state) {
    B9_Teahouse_Preload(game, actor, state);
    state->update = Stub_000187A3;
    g_lsGame_002EEC54->m_6A0 = LsCondition_True_000A8D8C;
    g_lsGame_002EEC54->condition = LsCondition_False_00018760;
    return 0;
}

// Teahouse Part 2 (12.1).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001AAC5) int B9_Teahouse2_Init(LsGame* game, LsActor* actor, LsState* state) {
    B9_Teahouse2_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Chinese Market (12.2).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001AAE6) int B9_ChineseMarket_Init(LsGame* game, LsActor* actor, LsState* state) {
    B9_ChineseMarket_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}
