// LevelScript_B6_5.cpp - the script of beat 6.5 ("Beat 6.5 Levels": 9.0
// B6_5_Hotel_Hallway), 0x00019DAE-0x00019E00: a preload and the init. See
// LevelScript_B1.cpp for the file split (B6_5 sorts after B6 as a file name,
// a hypothesis) and LevelScript.h for the views.
#include "unknown/LevelScript.h"

// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x00019DAE) int B6_5_HotelHallway_Preload(LsGame*, LsActor*, LsState*) {
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x34);
        Script_LoadResource_0002BEE1(0x51);
        Script_LoadResource_0002BEE1(0x4E);
        Script_LoadResource_0002BEE1(9);
        Script_LoadResource_0002BEE1(4);
    }
    return 0;
}

// Hotel Hallway (9.0).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x00019DE0) int B6_5_HotelHallway_Init(LsGame* game, LsActor* actor, LsState* state) {
    B6_5_HotelHallway_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}
