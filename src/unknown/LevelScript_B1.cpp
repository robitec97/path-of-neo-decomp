// LevelScript_B1.cpp - the script of beat 1 ("B1_Lobby_Dream", level list 3,
// "Beat 1 Levels"), the first of the per-beat level script files
// (0x00016F5D-0x0001701B).
//
// Evidence (file split, hypothesis): MainScript.cpp's level dispatcher
// 0x00025BDB runs 0x00016FED for level 3.0 (B1_Lobby_Dream). The level scripts
// between the CChain block and ScriptObjects.cpp are ordered B1, B10, B11,
// B12, B13, B2, ..., B9, then test levels: the beats sorted as names, which
// suggests one file per beat. The B13 file's .rdata opens with the per-TU
// FLT_EPSILON / FLT_MAX / pi triple (0x0027ECE8), confirming a translation
// unit boundary there; the boundaries between B1..B12 rest on the dispatch
// tables only. File names are descriptive; the directory is probably
// Matrix\Scripts (ScriptObjects.cpp, MainScript.cpp).
#include "unknown/LevelScript.h"

// The level's resources (preloaded once unless 0x002EEC64 is set); resource 4
// is loaded in any case.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x00016F5D) int B1_LobbyDream_Preload(LsGame*, LsActor*, LsState*) {
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x0E);
        Script_LoadResource_0002BEE1(0x38);
        Script_LoadResource_0002BEE1(0x39);
        Script_LoadResource_0002BEE1(0x35);
        Script_LoadResource_0002BEE1(0x91);
        Script_LoadResource_0002BEE1(0x92);
        Script_LoadResource_0002BEE1(0);
        Script_LoadResource_0002BEE1(0x9D);
        Script_LoadResource_0002BEE1(0x3B);
        Script_LoadResource_0002BEE1(0x51);
        Script_LoadResource_0002BEE1(0x55);
        Script_LoadResource_0002BEE1(0x34);
        Script_LoadResource_0002BEE1(0x29);
        Script_LoadResource_0002BEE1(9);
        Script_LoadResource_0002BEE1(6);
        Script_LoadResource_0002BEE1(0x2A);
    }
    Script_LoadResource_0002BEE1(4);
    return 0;
}

// Level 3.0's init: preload, no per-frame update.
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x00016FED) int B1_LobbyDream_Init(LsGame* game, LsActor* actor, LsState* state) {
    B1_LobbyDream_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// The init of levels without a script (no preload, no update): the dispatcher
// uses it for 54 levels; the linker kept this file's copy of the identical
// functions.
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001700E) int LevelScript_InitEmpty(LsGame*, LsActor*, LsState* state) {
    state->update = Stub_000187A3;
    return 0;
}
