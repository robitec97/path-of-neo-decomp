// LevelScript_Tests.cpp - scripts of test levels of list 0 ("Matrix3 Test
// Levels": 0.16 Church Tower, 0.18 Camera Test Environment, 0.1 Darran
// Character Test), 0x0001AB07-0x0001ADD5, the last level script file before
// Matrix\Scripts\ScriptObjects.cpp. See LevelScript_B1.cpp for the file split
// and LevelScript.h for the views.
//
// Observed: the Darran Character Test condition replaces the player with the
// next character record of kind 0xA (GamePointers +0x154, 100-byte records,
// skipping records 0x3A and 0xB6; 0x11C is tested too but is out of range)
// spawned 100 units behind it, so each trigger cycles through the cast.
#include "unknown/LevelScript.h"

PON_DATA(0x002EA674) s32 s_testCharacter;   // the next character record to try (0..0x114)

// Church Tower test level (0.16) preloads (always).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001AB07) int Test_ChurchTower_Preload(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(6);
    Script_LoadResource_0002BEE1(4);
    Script_LoadResource_0002BEE1(0);
    return 0;
}

// Church Tower's player: in zone 0 (flagged) remembers trigger 1 (no action).
// PON_TEST: args=ptr,ptr,ptr ret=int stub=0x0002B769:{0|0|1} poke=0x401001A0:{0x08000000|0} poke=0x401002A0:0x40800000
PON_FUNC(0x0001AB22) int Test_ChurchTower_UpdatePlayer(LsGame* game, LsActor* actor, LsState* state) {
    if (actor->ZoneIndex_0002B769(game) == 0 && (actor->m_flagsA0 & 0x08000000)) {
        LsZone* zone = actor->zone;
        state->zone = zone;
        state->trigger = (LsTrigger*)((u32)zone->triggers + 1 * sizeof(LsTrigger));
    }
    return 0;
}

// Church Tower test level (0.16).
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x0001AB5A) int Test_ChurchTower_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = Test_ChurchTower_UpdatePlayer;
    else
        *out = Stub_000187A3;
    return 0;
}

// Church Tower test level (0.16).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001AB7C) int Test_ChurchTower_Init(LsGame* game, LsActor* actor, LsState* state) {
    Test_ChurchTower_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Camera Test Environment (0.18) preloads (always).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001AB9D) int Test_CameraTest_Preload(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(0x29);
    Script_LoadResource_0002BEE1(0);
    return 0;
}

// Camera Test Environment's per-frame update: when the game clock is 1, no
// ammo use (debug settings +0xB0) and every NIM lock (0x0009BE11(-1, 0, 0)).
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x40000104:{0|1|2} poke=0x002EF594:0x40800000
PON_FUNC(0x0001ABB0) int Test_CameraTest_Update(LsGame* game, LsActor*, LsState*) {
    if (game->clock == 1) {
        g_lsDebug_002EF594->m_0B0 = 1;
        g_lsNimLocks_002FBEA8.SetLock_0009BE11(0xFFFFFFFF, 0, NULL);
    }
    return 0;
}

// Camera Test Environment's player: flagged (+0xA0 bit 27), when trigger 4 of
// its zone fired, sets +0xA0 bit 20.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x401001A0:{0x08000000|0x08000000|0|0x08100000} poke=0x401002A0:0x40800000
// PON_TEST: poke=0x4080006C:{0x40900000|0x40900000|0xFFFFFDE0} poke=0x40900250:{0x40|0xBF}
PON_FUNC(0x0001ABDB) int Test_CameraTest_UpdatePlayer(LsGame*, LsActor* actor, LsState* state) {
    if (actor->m_flagsA0 & 0x08000000) {
        LsZone* zone = actor->zone;
        state->zone = zone;
        u32 addr = (u32)zone->triggers + 4 * sizeof(LsTrigger);   // tested for NULL as an address
        state->trigger = (LsTrigger*)addr;
        if (addr != 0 && (((LsTrigger*)addr)->m_flags30 & 0x40))
            actor->m_flagsA0 |= 0x100000;
    }
    return 0;
}

// The next character record of kind 0xA from s_testCharacter (wrapping at
// 0x115); remembers and returns its index (0 when none is left).
// PON_FIXTURE chars: poke=0x002EEC54:0x40800000 poke=0x40800154:0x41000000
// PON_FIXTURE chars: poke=0x41000028:{0xA|0} poke=0x4100008C:{0xA|1} poke=0x410016D0:{0xA|0} poke=0x41001734:{0xA|0}
// PON_FIXTURE chars: poke=0x410046DC:{0xA|0} poke=0x41004740:{0xA|0} poke=0x410047A4:{0xA|3} poke=0x41006BF8:{0xA|0}
// PON_TEST: args= ret=int seeds=128 use=chars poke=0x002EA674:{0|1|0x3A|0xB5|0xB6|0x114|0x115|0x116|-1}
PON_FUNC(0x0001AC11) s32 Test_NextCharacter() {
    s32 i = s_testCharacter;
    if (i == 0x115) {
        i = 0;
        s_testCharacter = 0;
    }
    if (i < 0x115) {
        do {
            if (*(s32*)(g_lsGame_002EEC54->characters + i * 100 + 0x28) == 0xA && i != 0x3A && i != 0xB6 &&
                i != 0x11C) {
                s_testCharacter = i;
                return i;
            }
            i++;
        } while (i < 0x115);
    }
    return 0;
}

// Spawns the next character 100 units behind the player (-z) in its zone,
// makes it the player (class +0x24, +0x14C, camera target, player object) and
// retires the old one (+0x14C = -1, brain 0x00092583(0x20)).
// PON_FIXTURE swap: poke=0x002EEC54:0x40800000 poke=0x40800144:0x40900000 poke=0x409002A0:0x40A00000
// PON_FIXTURE swap: poke=0x40900244:0x40B00000 poke=0x4090026C:0x40C00000 poke=0x409001D4:{0x42C80000|0x3F800001|0x7FC00000}
// PON_FIXTURE swap: stub=0x000B2155:{0x41000000|0} poke=0x4100016C:0x41100000 poke=0x41000144:0x41200000
// PON_FIXTURE swap: poke=0x002EEC5C:0x41300000 poke=0x002CF220:0x41400000 stub=0x0001AC11:{3|0x40}
// PON_TEST: args= ret=void seeds=64 use=swap deref=0x000B2155:2:12
PON_FUNC(0x0001AC6A) void Test_SwapPlayer() {
    LsActor* player = g_lsGame_002EEC54->player;
    Vec3 pos;
    pos.x = player->pos.x;
    pos.y = player->pos.y;
    pos.z = player->pos.z - 100.0f;
    LsActor* actor = Actor_Spawn_000B2155(Test_NextCharacter(), player->zone->number, &pos, 0, 0, 0, 0, 0);
    if (actor != NULL) {
        g_lsNimLocks_002FBEA8.Fn_0009CBDB(actor->brain->agent, 6, 0);
        Actor_Fn_000AC56D(actor, 1, 1);
        actor->cls->m_24 = player->cls->m_24;
        actor->m_14C = player->m_14C;
        ((LsCameraObj*)g_lsViewport_002EEC5C->camera)->SetTarget_0004B3BB(actor);
        g_lsGame_002EEC54->player = actor;
        g_lsPlayer_002CF220->Fn_00048295();
        actor->m_440 = g_lsPlayer_002CF220->m_D8;
        player->m_14C = -1;
        player->brain->Fn_00092583(0x20);
        s_testCharacter++;
    }
}

// Camera Test Environment (0.18).
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x0001AD6E) int Test_CameraTest_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = Test_CameraTest_UpdatePlayer;
    else
        *out = Stub_000187A3;
    return 0;
}

// Camera Test Environment (0.18): the clock update.
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001AD90) int Test_CameraTest_Init(LsGame* game, LsActor* actor, LsState* state) {
    Test_CameraTest_Preload(game, actor, state);
    state->update = Test_CameraTest_Update;
    return 0;
}

// Darran Character Test's condition: swaps the player for the next character
// and returns true (every id).
// PON_TEST: args=ptr,ptr,int ret=bool
PON_FUNC(0x0001ADB1) u8 Test_DarranTest_Condition(LsGame*, LsActor*, s32) {
    Test_SwapPlayer();
    return 1;
}

// Darran Character Test (0.1): the character-swap condition.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC54:0x40800000
PON_FUNC(0x0001ADB9) int Test_DarranTest_Init(LsGame*, LsActor*, LsState* state) {
    state->update = Stub_000187A3;
    g_lsGame_002EEC54->condition = Test_DarranTest_Condition;
    return 0;
}
