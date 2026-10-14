// LevelScript_B10.cpp - the script of beat 10 ("B10_Big_Brawl", level 13.0,
// "Beat 10 Levels"), 0x0001701C-0x00017075. See LevelScript_B1.cpp for the
// file split (a hypothesis) and LevelScript.h for the views.
#include "unknown/LevelScript.h"

// The level's resources: resource 4 always, the others unless 0x002EEC64 is set.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x0001701C) int B10_BigBrawl_Preload(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(4);
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x34);
        Script_LoadResource_0002BEE1(0x86);
        Script_LoadResource_0002BEE1(0xD8);
        Script_LoadResource_0002BEE1(0x47);
    }
    return 0;
}

// Level 13.0's init: preload, no per-frame update.
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x00017055) int B10_BigBrawl_Init(LsGame* game, LsActor* actor, LsState* state) {
    B10_BigBrawl_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}
