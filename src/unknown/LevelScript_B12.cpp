// LevelScript_B12.cpp - the scripts of beat 12 ("Beat 12 Levels": 15.0
// B12_Television_Superstore, 15.1 B12_Old_Church, 15.2 B12_Senate_Floor),
// 0x00017B23-0x00017DBF. See LevelScript_B1.cpp for the file split (a
// hypothesis) and LevelScript.h for the views. The next file (B13) opens its
// .rdata with the per-TU FLT_EPSILON / FLT_MAX / pi triple (0x0027ECE8).
#include "unknown/LevelScript.h"

// Adds behaviour flags to an AI agent and tells its fight AI and itself. An
// out-of-line copy of an inline member (other level scripts call it too:
// 0x0001A1E5, 0x0001CE7C, 0x0001F0AE, 0x0001F0C6, 0x0001F12D).
// PON_TEST: conv=thiscall args={0|0x2060|0x80000000} ret=void poke=0x4F000430:{0|0x10|0xFFFFFFFF}
PON_FUNC(0x00017B23) void LsAgent::AddFlags_00017B23(u32 flags) {
    m_flags330 |= flags;
    SetFightFlags_00097A83(flags);
    FlagsChanged_00097AA5();
}

// Television Superstore (15.0) preloads.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x00017B41) int B12_TVSuperstore_Preload(LsGame*, LsActor*, LsState*) {
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x0E);
        Script_LoadResource_0002BEE1(0x34);
        Script_LoadResource_0002BEE1(4);
        Script_LoadResource_0002BEE1(0x3C);
        Script_LoadResource_0002BEE1(7);
        Script_LoadResource_0002BEE1(0x7C);
    }
    return 0;
}

// Old Church (15.1) preloads.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x00017B7A) int B12_OldChurch_Preload(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(4);
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x0E);
        Script_LoadResource_0002BEE1(6);
        Script_LoadResource_0002BEE1(0x34);
        Script_LoadResource_0002BEE1(0x119);
        Script_LoadResource_0002BEE1(0x7C);
        Script_LoadResource_0002BEE1(0x7E);
        Script_LoadResource_0002BEE1(0xB1);
        Script_LoadResource_0002BEE1(0x29);
        Script_LoadResource_0002BEE1(0x2A);
        Script_LoadResource_0002BEE1(0x23);
        Script_LoadResource_0002BEE1(9);
        Script_LoadResource_0002BEE1(0xCC);
        Script_LoadResource_0002BEE1(7);
    }
    return 0;
}

// The level's zone fixture: the game's level 0x40800000 with zones at
// 0x40900000; zone 4 at 0x409003C0 has its triggers at 0x40A00000.
// PON_FIXTURE zones: poke=0x4000023C:0x40800000 poke=0x4080009C:0x40900000 poke=0x4090042C:0x40A00000

// Old Church, the player's callback: when the player is in zone 4 and its
// trigger 1 fired, runs 0x0002C8B6(game, actor, state, 0, 0, 1.0, 0).
// PON_TEST: args=ptr,ptr,ptr ret=int use=zones poke=0x401002A0:{0x409003C0|0x409003C0|0x409000F0}
// PON_TEST: poke=0x40A000B8:{0x40|0x40|0xBF} execute=0x0002B769 poke=0x4090042C:{0x40A00000|0x40A00000|0xFFFFFF78}
PON_FUNC(0x00017BF5) int B12_OldChurch_UpdatePlayer(LsGame* game, LsActor* actor, LsState* state) {
    if (actor->ZoneIndex_0002B769(game) == 4) {
        LsZone* zone = actor->zone;
        state->zone = zone;
        u32 addr = (u32)zone->triggers + 1 * sizeof(LsTrigger);   // tested for NULL as an address
        state->trigger = (LsTrigger*)addr;
        if (addr != 0 && (((LsTrigger*)addr)->m_flags30 & 0x40))
            Script_Fn_0002C8B6(game, actor, state, 0, 0, 1.0f, 0);
    }
    return 0;
}

// Old Church: an actor with +0x94 == 1 makes `target`'s agent add flags 0x2060
// and sets its +0x238 to 0x50.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=int poke=0x40100194:{1|0|2} poke=0x4030026C:0x40800000
// PON_TEST: poke=0x4080005C:0x40900000
PON_FUNC(0x00017C48) int B12_OldChurch_Alert(LsGame*, LsActor* actor, LsState*, LsActor* target) {
    if (actor->m_094 == 1) {
        target->brain->agent->AddFlags_00017B23(0x2060);
        target->brain->agent->m_238 = 0x50;
    }
    return 0;
}

// Senate Floor (15.2) preloads.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x00017C7F) int B12_SenateFloor_Preload(LsGame*, LsActor*, LsState*) {
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x34);
        Script_LoadResource_0002BEE1(7);
        Script_LoadResource_0002BEE1(0x7C);
        Script_LoadResource_0002BEE1(0x7F);
        Script_LoadResource_0002BEE1(0xCA);
        Script_LoadResource_0002BEE1(0x0E);
        Script_LoadResource_0002BEE1(0x38);
    }
    return 0;
}

// Television Superstore (15.0) init.
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x00017CC2) int B12_TVSuperstore_Init(LsGame* game, LsActor* actor, LsState* state) {
    B12_TVSuperstore_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Old Church (15.1) init.
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x00017CE3) int B12_OldChurch_Init(LsGame* game, LsActor* actor, LsState* state) {
    B12_OldChurch_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Old Church, the other actors' callback by their +0x14C: 7 alerts itself,
// 0xD looks up its zone index (unused), 0xC (flagged +0xA0 bit 27) runs
// 0x0002AD25(trigger 15 of its zone, 0, 5.0, 0, 0) when that trigger fired.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x4010024C:{7|0xD|0xC|0xC|0xC|0} poke=0x401001A0:{0x08000000|0x08000000|0}
// PON_TEST: poke=0x401002A0:0x40900000 poke=0x4090006C:{0x40A00000|0x40A00000|0xFFFFF808} poke=0x40A00828:{0x40|0xBF}
PON_FUNC(0x00017D04) int B12_OldChurch_UpdateNpc(LsGame* game, LsActor* actor, LsState* state) {
    s32 kind = actor->m_14C;
    if (kind == 7) {
        B12_OldChurch_Alert(game, actor, state, actor);
    } else if (kind == 0xD) {
        actor->ZoneIndex_0002B769(game);
    } else if (kind == 0xC && (actor->m_flagsA0 & 0x08000000)) {
        LsZone* zone = actor->zone;
        state->zone = zone;
        u32 addr = (u32)zone->triggers + 15 * sizeof(LsTrigger);   // tested for NULL as an address
        state->trigger = (LsTrigger*)addr;
        if (addr != 0 && (((LsTrigger*)addr)->m_flags30 & 0x40))
            actor->Fn_0002AD25((LsTrigger*)addr, 0, 5.0f, 0, 0);
    }
    return 0;
}

// Senate Floor (15.2) init.
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x00017D7D) int B12_SenateFloor_Init(LsGame* game, LsActor* actor, LsState* state) {
    B12_SenateFloor_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Old Church (15.1): the player's and the others' callbacks.
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x00017D9E) int B12_OldChurch_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = B12_OldChurch_UpdatePlayer;
    else
        *out = B12_OldChurch_UpdateNpc;
    return 0;
}
