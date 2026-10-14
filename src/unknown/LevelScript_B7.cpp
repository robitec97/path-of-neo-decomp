// LevelScript_B7.cpp - the scripts of beat 7 ("Beat 7 Levels": 10.1
// B7_Hallway_Warehouse_Loft, 10.2 B7_Chinatown, 10.3 B7_Library_Museum, 10.4
// B7_Cortechs_Redux, 10.5 B7_Church_Tower, 10.8 B7_Club_Hel),
// 0x00019E01-0x0001A557, with two inline vector helpers emitted out of line
// (Vec3 subtraction and length, called by many other files). See
// LevelScript_B1.cpp for the file split and LevelScript.h for the views.
//
// Original bugs (observed): the Library Museum condition reads uninitialized
// actor pointers when the actors it looks for are missing (id 1: the
// argument slot, i.e. (actor*)1; id 0: a stack slot for the 0x13 actor).
#include "unknown/LevelScript.h"

// MSVC's float-to-int conversion helper (__ftol2, transparent in the harness):
// the low 32 bits of the 64-bit truncation.
static inline s32 Ls_Ftol(x87 value) {
    return (s32)(s64)value;
}

// *result = a - b (an inline operator emitted out of line; SG_Shader_Skeleton.cpp
// calls it).
// PON_TEST: conv=thiscall args=ptr,ptr ret=ptr
// PON_TEST: poke=0x4F000100:{0x3F800000|0x7FC00000|0x4B800001} poke=0x40100100:{0x40000000|0x3F800000|0xCB800000}
PON_FUNC(0x00019E01) Vec3* __thiscall Vec3_Sub_00019E01(const Vec3* a, Vec3* result, const Vec3* b) {
    f32 z = a->z - b->z;
    f32 y = a->y - b->y;
    f32 x = a->x - b->x;
    result->x = x;
    result->y = y;
    result->z = z;
    return result;
}

// |v|: the squares summed in float ((x*x + y*y) + z*z), then the CRT sqrt.
// PON_TEST: conv=thiscall ret=double execute=0x001F91A8 seeds=96
// PON_TEST: poke=0x4F000100:{0x3F800000|0x40400000|0xC2C80000|0x447A0123} poke=0x4F000104:{0|0x3DCCCCCD|0x4479C000}
// PON_TEST: poke=0x4F000108:{0xBF800000|0x42F60000|0x3A83126F}
PON_FUNC(0x00019E36) x87 __thiscall Vec3_Length_00019E36(const Vec3* v) {
    f32 sq = v->x * v->x + v->y * v->y + v->z * v->z;
    return sqrt(sq);
}

// Hallway Warehouse Loft (10.1) preloads.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x00019E7B) int B7_HallwayLoft_Preload(LsGame*, LsActor*, LsState*) {
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x54);
        Script_LoadResource_0002BEE1(0);
        Script_LoadResource_0002BEE1(6);
        Script_LoadResource_0002BEE1(0x29);
        Script_LoadResource_0002BEE1(0x3D);
        Script_LoadResource_0002BEE1(0x75);
        Script_LoadResource_0002BEE1(0x28);
        Script_LoadResource_0002BEE1(9);
        Script_LoadResource_0002BEE1(0x2A);
        Script_LoadResource_0002BEE1(0x11F);
        Script_LoadResource_0002BEE1(0x43);
        Script_LoadResource_0002BEE1(0x9A);
        Script_LoadResource_0002BEE1(0x11D);
    }
    Script_LoadResource_0002BEE1(4);
    return 0;
}

// Chinatown (10.2) preloads (always).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x00019EF6) int B7_Chinatown_Preload(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(0);
    Script_LoadResource_0002BEE1(0x96);
    Script_LoadResource_0002BEE1(0x28);
    Script_LoadResource_0002BEE1(0x62);
    Script_LoadResource_0002BEE1(0x56);
    Script_LoadResource_0002BEE1(0x63);
    Script_LoadResource_0002BEE1(9);
    Script_LoadResource_0002BEE1(6);
    Script_LoadResource_0002BEE1(0x2A);
    Script_LoadResource_0002BEE1(0x2D);
    Script_LoadResource_0002BEE1(0x4E);
    Script_LoadResource_0002BEE1(0x9F);
    Script_LoadResource_0002BEE1(0xA5);
    Script_LoadResource_0002BEE1(0x43);
    Script_LoadResource_0002BEE1(0x11F);
    return 0;
}

// Hallway Warehouse Loft's other actors: a type-0x96 actor registers itself
// with the player object (+0x8C).
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x40100248:{0x96|0x95} poke=0x002CF220:0x40800000
PON_FUNC(0x00019F71) int B7_HallwayLoft_UpdateNpc(LsGame*, LsActor* actor, LsState*) {
    if (actor->type == 0x96)
        g_lsPlayer_002CF220->m_8C = actor;
    return 0;
}

// Library Museum's condition: 0 - whether the player is farther from the
// +0x14C == 0x13 actor than from the 0x14 one (false without the 0x14 actor);
// 1 - whether the +0x14C == 0x11 actor is more than 2000 units from the
// player (truncated distance); other ids: true.
// PON_FIXTURE lib: poke=0x002EEC54:0x40000100 poke=0x40000244:0x41000000 poke=0x4000024C:0x41100000
// PON_FIXTURE lib: poke=0x41100080:0x41200000 poke=0x41200080:0x41300000 poke=0x41300080:0
// PON_FIXTURE lib: poke=0x4110014C:{0x11|5|0x11} poke=0x4120014C:{0x14|0x14|0x13|0x11} poke=0x4130014C:{0x13|0x13|0x14|5}
// PON_FIXTURE lib: poke=0x410000CC:{0|0|0x447A0000} poke=0x410000D0:0 poke=0x410000D4:{0|0|0x41200000}
// PON_FIXTURE lib: poke=0x411000CC:{0x44FA0000|0x44FA2000|0|0x4F32D05E} poke=0x411000D0:{0|0x3F800000} poke=0x411000D4:0
// PON_FIXTURE lib: poke=0x412000CC:{0x447A0000|0x447A0000|0x42C80000} poke=0x412000D0:0 poke=0x412000D4:{0|0|0x3F800000}
// PON_FIXTURE lib: poke=0x413000CC:{0x447A0000|0x447A0000|0x44FA0001} poke=0x413000D0:0 poke=0x413000D4:{0x3C23D70A|0x3C23D70A|0|0xC0000000}
// PON_TEST: args=ptr,ptr,{0|0|1|2|-1} ret=bool seeds=256 use=lib execute=0x00019E36,0x001F91A8
PON_FUNC(0x00019F90) u8 B7_LibraryMuseum_Condition(LsGame*, LsActor*, s32 id) {
    switch (id) {
    case 0: {
        LsActor* near = NULL;   // original: uninitialized
        LsActor* far = NULL;
        for (LsActor* a = g_lsGame_002EEC54->actors; a != NULL; a = a->next) {
            s32 kind = a->m_14C;
            if (kind == 0x13)
                near = a;
            if (kind == 0x14)
                far = a;
        }
        if (far == NULL || near == NULL)
            return 0;
        LsActor* player = g_lsGame_002EEC54->player;
        Vec3 toFar;
        toFar.x = player->pos.x - far->pos.x;
        toFar.y = player->pos.y - far->pos.y;
        toFar.z = player->pos.z - far->pos.z;
        Vec3 toNear;
        toNear.x = player->pos.x - near->pos.x;
        toNear.y = player->pos.y - near->pos.y;
        toNear.z = player->pos.z - near->pos.z;
        f32 farDistance = (f32)Vec3_Length_00019E36(&toFar);
        return Vec3_Length_00019E36(&toNear) > (x87)farDistance;
    }
    case 1: {
        LsActor* found = (LsActor*)1;   // original: uninitialized (the argument slot, which holds 1)
        for (LsActor* a = g_lsGame_002EEC54->actors; a != NULL; a = a->next) {
            if (a->m_14C == 0x11) {
                found = a;
                break;
            }
        }
        if (found == NULL)
            return 0;
        LsActor* player = g_lsGame_002EEC54->player;
        Vec3 d;
        d.x = found->pos.x - player->pos.x;
        d.y = found->pos.y - player->pos.y;
        d.z = found->pos.z - player->pos.z;
        s32 distance = Ls_Ftol(Vec3_Length_00019E36(&d));
        if (distance < 0)
            distance = -distance;
        return distance > 2000;
    }
    }
    return 1;
}

// Cortechs Redux (10.4) preloads (always).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001A121) int B7_Cortechs_Preload(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(0x35);
    Script_LoadResource_0002BEE1(0x4E);
    Script_LoadResource_0002BEE1(9);
    Script_LoadResource_0002BEE1(0x29);
    Script_LoadResource_0002BEE1(0x4D);
    Script_LoadResource_0002BEE1(0xAB);
    return 0;
}

// Cortechs Redux's per-frame update: sets debug settings +0x1AC when the
// game clock is 1.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x40000104:{0|1|2} poke=0x002EF594:0x40800000
PON_FUNC(0x0001A154) int B7_Cortechs_Update(LsGame* game, LsActor*, LsState*) {
    if (game->clock == 1)
        g_lsDebug_002EF594->m_1AC = 1;
    return 0;
}

// Cortechs Redux's player: flagged (+0xA0 bit 27) in zone 5 when trigger 2
// fired, or in zone 14 when trigger 0 fired: 0x0002AD25(trigger, 0, 1.0, 0, 0).
// PON_TEST: args=ptr,ptr,ptr ret=int stub=0x0002B769:{5|14|0|5} poke=0x401001A0:{0x08000000|0x08000000|0}
// PON_TEST: poke=0x401002A0:0x40800000 poke=0x4080006C:{0x40900000|0x40900000|0xFFFFFEF0|0}
// PON_TEST: poke=0x40900030:{0x40|0xBF} poke=0x40900140:{0x40|0xBF}
PON_FUNC(0x0001A16F) int B7_Cortechs_UpdatePlayer(LsGame* game, LsActor* actor, LsState* state) {
    u32 zoneIndex = actor->ZoneIndex_0002B769(game);
    u32 addr;
    if (zoneIndex == 5) {
        if (!(actor->m_flagsA0 & 0x08000000))
            return 0;
        LsZone* zone = actor->zone;
        state->zone = zone;
        addr = (u32)zone->triggers + 2 * sizeof(LsTrigger);   // tested for NULL as an address
    } else if (zoneIndex == 0xE) {
        if (!(actor->m_flagsA0 & 0x08000000))
            return 0;
        LsZone* zone = actor->zone;
        state->zone = zone;
        addr = (u32)zone->triggers;
    } else {
        return 0;
    }
    state->trigger = (LsTrigger*)addr;
    if (addr != 0 && (((LsTrigger*)addr)->m_flags30 & 0x40))
        actor->Fn_0002AD25((LsTrigger*)addr, 0, 1.0f, 0, 0);
    return 0;
}

// Cortechs Redux's other actors: on frame 1, those with +0x14C other than
// 0xB / 0xC get behaviour flags 3.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x4010024C:{0xB|0xC|0|0xD} poke=0x40100194:{1|0|2}
// PON_TEST: poke=0x4010026C:0x40800000 poke=0x4080005C:0x40900000
PON_FUNC(0x0001A1E5) int B7_Cortechs_UpdateNpc(LsGame*, LsActor* actor, LsState*) {
    s32 kind = actor->m_14C;
    if (kind != 0xB && kind != 0xC && actor->m_094 == 1)
        actor->brain->agent->AddFlags_00017B23(3);
    return 0;
}

// Church Tower (10.5) preloads.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x0001A215) int B7_ChurchTower_Preload(LsGame*, LsActor*, LsState*) {
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x2A);
        Script_LoadResource_0002BEE1(0x29);
        Script_LoadResource_0002BEE1(6);
        Script_LoadResource_0002BEE1(0x2B);
        Script_LoadResource_0002BEE1(0);
        Script_LoadResource_0002BEE1(0x11F);
        Script_LoadResource_0002BEE1(0x38);
        Script_LoadResource_0002BEE1(0x93);
        Script_LoadResource_0002BEE1(0x5E);
        Script_LoadResource_0002BEE1(0x3C);
        Script_LoadResource_0002BEE1(9);
        Script_LoadResource_0002BEE1(0x22);
        Script_LoadResource_0002BEE1(0x21);
        Script_LoadResource_0002BEE1(0x10);
        Script_LoadResource_0002BEE1(0xF);
        Script_LoadResource_0002BEE1(0xB);
        Script_LoadResource_0002BEE1(8);
        Script_LoadResource_0002BEE1(0x3B);
        Script_LoadResource_0002BEE1(0x43);
        Script_LoadResource_0002BEE1(0x4A);
    }
    Script_LoadResource_0002BEE1(4);
    return 0;
}

// Church Tower's other actors: flagged (+0xA0 bit 27) actors are killed
// (hurt 10000) by triggers 0:9 and 4:0x15.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x401001A0:{0x08000000|0x08000000|0}
// PON_TEST: stub=0x0002A973:{0x40800000|0x40900000|0} poke=0x40800030:{0x40|0xBF} poke=0x40900030:{0x40|0}
PON_FUNC(0x0001A2C5) int B7_ChurchTower_UpdateNpc(LsGame* game, LsActor* actor, LsState* state) {
    if (actor->m_flagsA0 & 0x08000000) {
        LsTrigger* t = actor->GetTrigger_0002A973(game, &state->zone, 0, 9);
        state->trigger = t;
        if (t != NULL && (t->m_flags30 & 0x40))
            Script_HurtActor_0002746D(actor, 10000.0f);
        t = actor->GetTrigger_0002A973(game, &state->zone, 4, 0x15);
        state->trigger = t;
        if (t != NULL && (t->m_flags30 & 0x40))
            Script_HurtActor_0002746D(actor, 10000.0f);
    }
    return 0;
}

// Club Hel (10.8) preloads.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x0001A33E) int B7_ClubHel_Preload(LsGame*, LsActor*, LsState*) {
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x53);
        Script_LoadResource_0002BEE1(0x19);
        Script_LoadResource_0002BEE1(0x1A);
        Script_LoadResource_0002BEE1(0x87);
        Script_LoadResource_0002BEE1(0x55);
        Script_LoadResource_0002BEE1(0x29);
        Script_LoadResource_0002BEE1(6);
        Script_LoadResource_0002BEE1(0x2A);
        Script_LoadResource_0002BEE1(0x2B);
        Script_LoadResource_0002BEE1(0x2D);
        Script_LoadResource_0002BEE1(9);
        Script_LoadResource_0002BEE1(0x7F);
        Script_LoadResource_0002BEE1(0x8C);
        Script_LoadResource_0002BEE1(0x8A);
        Script_LoadResource_0002BEE1(0x88);
    }
    Script_LoadResource_0002BEE1(4);
    return 0;
}

// Hallway Warehouse Loft (10.1).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001A3CA) int B7_HallwayLoft_Init(LsGame* game, LsActor* actor, LsState* state) {
    B7_HallwayLoft_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Hallway Warehouse Loft (10.1): the others register type 0x96.
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x0001A3EB) int B7_HallwayLoft_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = Stub_000187A3;
    else
        *out = B7_HallwayLoft_UpdateNpc;
    return 0;
}

// Chinatown (10.2).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001A40D) int B7_Chinatown_Init(LsGame* game, LsActor* actor, LsState* state) {
    B7_Chinatown_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Library Museum (10.3): no update, preloads, the distance condition.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1} poke=0x002EEC54:0x40800000
PON_FUNC(0x0001A42E) int B7_LibraryMuseum_Init(LsGame*, LsActor*, LsState* state) {
    state->update = Stub_000187A3;
    Script_LoadResource_0002BEE1(4);
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0);
        Script_LoadResource_0002BEE1(0x4E);
        Script_LoadResource_0002BEE1(0x51);
        Script_LoadResource_0002BEE1(0x97);
        Script_LoadResource_0002BEE1(0x11F);
        Script_LoadResource_0002BEE1(0x9C);
        Script_LoadResource_0002BEE1(0x86);
        Script_LoadResource_0002BEE1(0x4D);
        Script_LoadResource_0002BEE1(0x29);
        Script_LoadResource_0002BEE1(0x7E);
    }
    g_lsGame_002EEC54->condition = B7_LibraryMuseum_Condition;
    return 0;
}

// Cortechs Redux (10.4).
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x0001A4B1) int B7_Cortechs_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = B7_Cortechs_UpdatePlayer;
    else
        *out = B7_Cortechs_UpdateNpc;
    return 0;
}

// Cortechs Redux (10.4): the clock update.
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001A4D3) int B7_Cortechs_Init(LsGame* game, LsActor* actor, LsState* state) {
    B7_Cortechs_Preload(game, actor, state);
    state->update = B7_Cortechs_Update;
    return 0;
}

// Church Tower (10.5): the others run the kill triggers.
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x0001A4F4) int B7_ChurchTower_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = Stub_000187A3;
    else
        *out = B7_ChurchTower_UpdateNpc;
    return 0;
}

// Church Tower (10.5).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001A516) int B7_ChurchTower_Init(LsGame* game, LsActor* actor, LsState* state) {
    B7_ChurchTower_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Club Hel (10.8).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001A537) int B7_ClubHel_Init(LsGame* game, LsActor* actor, LsState* state) {
    B7_ClubHel_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}
