// LevelScript_AITests.cpp - scripts of AI / gameplay test levels after
// ScriptObjects.cpp (0x0001C167-0x0001D0F8): Gameplay Test Scenario (0.20),
// the "AI Testing Grounds" list (1.1 Ladder Climb, 1.2 Hand to Hand, 1.3 Mesh
// Destruction, 1.4/1.5 Wall / Ceiling Run, 1.9 AI Test Scenario 2), Franco
// Test Lobby (0.25) and the Designer RIM tests (0.30-0.35). See
// LevelScript_B1.cpp for the dispatch and LevelScript.h for the views.
//
// File split (hypothesis): this code has no .rdata of its own; the Lobby
// Fight Demo script that follows (0x0001D0F9, LevelScript_LobbyFightDemo.cpp)
// has (the "IMS_SETUP() / IMS_STOP() disabled" messages), and its globals
// (0x002EA684..) follow this part's (0x002EA680).
//
// Observed: these scripts spawn groups when triggers fire (0x0002B615 with a
// group id and a zone; a fired trigger is marked with +0x31 bit 1 so it fires
// once), walk AI agents to trigger positions, turn infinite ammo on at a
// given game-clock value, and open / close a door object (Mesh Destruction).
#include "unknown/LevelScript.h"

PON_DATA(0x002EA680) u32 s_aiTestLadderFlags;   // 1/2: trigger 0:1 / 0:4 fired last; 0x10 agent unlocked; 4/8 walking to 0:2 / 0:3

// A trigger of the actor's zone that fired (else NULL); remembers it in the state.
static inline LsTrigger* AITests_Fired(LsActor* actor, LsState* state, u32 index) {
    LsZone* zone = actor->zone;
    state->zone = zone;
    u32 addr = (u32)zone->triggers + index * sizeof(LsTrigger);   // tested for NULL as an address
    state->trigger = (LsTrigger*)addr;
    if (addr != 0 && (((LsTrigger*)addr)->m_flags30 & 0x40))
        return (LsTrigger*)addr;
    return NULL;
}

// The fixture of the trigger scripts: the actor 0x40100100 is flagged (+0xA0
// bit 27) in zone 0x40800000 whose triggers are at 0x40900000; triggers 0-4 fired or not.
// PON_FIXTURE trig: poke=0x401002A0:0x40800000 poke=0x4080006C:{0x40900000|0x40900000|0x40900000|0} poke=0x401001A0:{0x08000000|0x08000000|0}
// PON_FIXTURE trig: poke=0x40900030:{0x40|0} poke=0x409000B8:{0x40|0|0x40} poke=0x40900140:{0x40|0x40|0} poke=0x409001C8:{0x40|0|0x40}
// PON_FIXTURE trig: poke=0x40900250:{0x40|0x40|0}

// An agent's walk to trigger `trigger` of zone 0 (Gameplay Test Scenario): on
// frame 1 it is locked (0xFFF00, brain +0x270 = 3) and sent there; once idle
// it is unlocked and the actor plays its arrival action (0x0002A91B), once.
static inline int AITests_Walk(LsGame* game, LsActor* actor, LsActor* target, s32 trigger) {
    s32 frame = actor->m_094;
    if (frame == 1) {
        target->brain->m_270 = 3;
        target->brain->agent->SetLock_0009BE11(0xFFF00, 0, NULL);
        target->brain->agent->EnqueueAt_00099AEB(Script_TriggerPos_0002B5AB(game, 0, trigger), 0, 0);
    } else if (frame > 1 && !(actor->m_flags90 & 1) && target->brain->agent->idle) {
        actor->Fn_0002A91B(game, trigger);
        target->brain->agent->RemoveLock_0009BE69(0xFFF00, NULL, 0, 0);
        actor->m_flags90 |= 1;
    }
    return 0;
}

// AI Test Scenario 2's agents: at frame 60 a move to trigger 0:n (type 4),
// at frame `actionFrame` the action 0x161B.
static inline int AITests_Scenario2_Agent(LsGame* game, LsActor* actor, LsActor* target, s32 trigger,
                                          s32 actionFrame) {
    LsAgent* agent = target->brain->agent;
    if (actor->m_094 == 0x3C)
        agent->EnqueueMove_00099FC7(4, 0, Script_TriggerPos_0002B5AB(game, 0, trigger), 0, 1);
    if (actor->m_094 == actionFrame)
        agent->Enqueue_0009A013(0x1C, 0x161B, 0, 1);
    return 0;
}

// Gameplay Test Scenario (0.20) preloads (always).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001C167) int AITests_Gameplay_Preload(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(0xE);
    Script_LoadResource_0002BEE1(0);
    Script_LoadResource_0002BEE1(0x29);
    Script_LoadResource_0002BEE1(9);
    Script_LoadResource_0002BEE1(0x2B);
    Script_LoadResource_0002BEE1(6);
    Script_LoadResource_0002BEE1(0x2A);
    Script_LoadResource_0002BEE1(4);
    return 0;
}

// Gameplay Test Scenario's player: by its zone (0-4, flagged +0xA0 bit 27),
// each trigger that fires (marked +0x31 bit 1) spawns groups (0x0002B615).
// PON_TEST: args=ptr,ptr,ptr ret=int seeds=128 use=trig stub=0x0002B769:{0|1|2|3|4|5}
PON_FUNC(0x0001C1A5) int AITests_Gameplay_UpdatePlayer(LsGame* game, LsActor* actor, LsState* state) {
    LsTrigger* t;
    switch (actor->ZoneIndex_0002B769(game)) {
    case 0:
        if (!(actor->m_flagsA0 & 0x08000000))
            break;
        if ((t = AITests_Fired(actor, state, 1)) != NULL) {
            t->m_flags31 |= 2;
            Script_Fn_0002B615(game, 0x10, 0);
            Script_Fn_0002B615(game, 0x11, 0);
        }
        if ((t = AITests_Fired(actor, state, 2)) != NULL) {
            t->m_flags31 |= 2;
            Script_Fn_0002B615(game, 0x17, 0);
        }
        if ((t = AITests_Fired(actor, state, 4)) != NULL) {
            t->m_flags31 |= 2;
            Script_Fn_0002B615(game, 0x12, 0);
            Script_Fn_0002B615(game, 0x13, 0);
            Script_Fn_0002B615(game, 0x14, 0);
            Script_Fn_0002B615(game, 0x15, 0);
        }
        if ((t = AITests_Fired(actor, state, 3)) != NULL) {
            t->m_flags31 |= 2;
            Script_Fn_0002B615(game, 0x16, 0);
        }
        break;
    case 1:
        if (!(actor->m_flagsA0 & 0x08000000))
            break;
        if ((t = AITests_Fired(actor, state, 1)) != NULL) {
            t->m_flags31 |= 2;
            Script_Fn_0002B615(game, 0x1A, 1);
            Script_Fn_0002B615(game, 0x1B, 1);
            Script_Fn_0002B615(game, 0x1C, 1);
            Script_Fn_0002B615(game, 0x1D, 1);
        }
        if ((t = AITests_Fired(actor, state, 2)) != NULL) {
            t->m_flags31 |= 2;
            Script_Fn_0002B615(game, 0x1E, 1);
            Script_Fn_0002B615(game, 0x1F, 1);
        }
        break;
    case 2:
        if (!(actor->m_flagsA0 & 0x08000000))
            break;
        if ((t = AITests_Fired(actor, state, 2)) != NULL) {
            t->m_flags31 |= 2;
            Script_Fn_0002B615(game, 0x20, 2);
        }
        if ((t = AITests_Fired(actor, state, 3)) != NULL) {
            t->m_flags31 |= 2;
            Script_Fn_0002B615(game, 0x21, 2);
            Script_Fn_0002B615(game, 0x22, 2);
        }
        break;
    case 3:
        if (!(actor->m_flagsA0 & 0x08000000))
            break;
        if ((t = AITests_Fired(actor, state, 1)) != NULL) {
            t->m_flags31 |= 2;
            Script_Fn_0002B615(game, 0x23, 3);
            Script_Fn_0002B615(game, 0x24, 3);
        }
        if ((t = AITests_Fired(actor, state, 2)) != NULL) {
            t->m_flags31 |= 2;
            Script_Fn_0002B615(game, 0x25, 3);
            Script_Fn_0002B615(game, 0x26, 3);
        }
        break;
    case 4:
        if (!(actor->m_flagsA0 & 0x08000000))
            break;
        if ((t = AITests_Fired(actor, state, 1)) != NULL) {
            t->m_flags31 |= 2;
            for (s32 group = 0x39; group <= 0x40; group++)
                Script_Fn_0002B615(game, group, 4);
        }
        break;
    }
    return 0;
}

// PON_FIXTURE walk: poke=0x40100194:{0|1|2|5} poke=0x40100190:{0|1|0x10} poke=0x4030026C:0x40800000 poke=0x4080005C:0x40900000
// PON_FIXTURE walk: poke=0x4090033C:{0|0x10000|0x20000} use=level
// PON_FIXTURE level: poke=0x4000023C:0x40A00000 poke=0x40A0009C:0x40B00000 poke=0x40B0006C:0x40C00000 execute=0x0002B5AB
// PON_FIXTURE level: poke=0x40C00160:0x41000000 poke=0x40C001E8:0x41100000 poke=0x40C002F8:0x41200000 poke=0x40C00380:0x41300000
// PON_FIXTURE level: poke=0x40C00408:0x41400000 poke=0x40C00490:0x41500000 poke=0x40C00518:0x41600000
// PON_TEST: args=ptr,ptr,ptr,ptr ret=int use=walk
PON_FUNC(0x0001C524) int AITests_WalkTo5(LsGame* game, LsActor* actor, LsState*, LsActor* target) {
    return AITests_Walk(game, actor, target, 5);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=int use=walk
PON_FUNC(0x0001C5D9) int AITests_WalkTo8(LsGame* game, LsActor* actor, LsState*, LsActor* target) {
    return AITests_Walk(game, actor, target, 8);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=int use=walk
PON_FUNC(0x0001C68E) int AITests_WalkTo7(LsGame* game, LsActor* actor, LsState*, LsActor* target) {
    return AITests_Walk(game, actor, target, 7);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=int use=walk
PON_FUNC(0x0001C743) int AITests_WalkTo6(LsGame* game, LsActor* actor, LsState*, LsActor* target) {
    return AITests_Walk(game, actor, target, 6);
}

// Ladder Climb Test's player in zone 0 (flagged): trigger 1 sets flag 1 and
// re-arms trigger 4 (flag 2 cleared); trigger 4 the other way round.
// PON_TEST: args=ptr,ptr,ptr ret=int use=trig stub=0x0002B769:{0|0|1} poke=0x002EA680:{0|3|0x13}
PON_FUNC(0x0001C7F8) int AITests_Ladder_UpdatePlayer(LsGame* game, LsActor* actor, LsState* state) {
    if (actor->ZoneIndex_0002B769(game) == 0 && (actor->m_flagsA0 & 0x08000000)) {
        LsTrigger* t = AITests_Fired(actor, state, 1);
        if (t != NULL) {
            t->m_flags31 |= 2;
            s_aiTestLadderFlags |= 1;
            actor->ClearTriggerFlag_000110C1(game, &state->zone, 0, 4);
            s_aiTestLadderFlags &= ~2;
        }
        t = AITests_Fired(actor, state, 4);
        if (t != NULL) {
            t->m_flags31 |= 2;
            s_aiTestLadderFlags |= 2;
            actor->ClearTriggerFlag_000110C1(game, &state->zone, 0, 1);
            s_aiTestLadderFlags &= ~1;
        }
    }
    return 0;
}

// Ladder Climb Test's agent (+0x14C == 5): locked on frame 1; once the
// player reached a trigger it is unlocked (relocked 0xFFF00) and walks to
// trigger 0:2 (flag 1) or 0:3 (flag 2).
// PON_TEST: args=ptr,ptr,ptr ret=int seeds=128 poke=0x4010024C:{5|5|5|4} poke=0x40100194:{0|1|2|3}
// PON_TEST: poke=0x002EA680:{0|1|2|3|0x10|0x11|0x12|0x15|0x1A|0x13|0x19|0x16} poke=0x4010026C:0x40800000 poke=0x4080005C:0x40900000 use=level
PON_FUNC(0x0001C8A3) int AITests_Ladder_UpdateNpc(LsGame* game, LsActor* actor, LsState*) {
    if (actor->m_14C != 5)
        return 0;
    s32 frame = actor->m_094;
    if (frame == 1) {
        actor->brain->agent->SetLock_0009BE11(0xFFFFFFFF, 0, NULL);
        return 0;
    }
    if (frame <= 1)
        return 0;
    u32 flags = s_aiTestLadderFlags;
    if (flags & 3) {
        if (!(flags & 0x10)) {
            actor->brain->agent->RemoveLock_0009BE69(0xFFFFFFFF, NULL, 0, 0);
            actor->brain->agent->SetLock_0009BE11(0xFFF00, 0, NULL);
            flags = s_aiTestLadderFlags | 0x10;
            s_aiTestLadderFlags = flags;
        }
    }
    if (!(flags & 0x10))
        return 0;
    if ((flags & 1) && !(flags & 4)) {
        actor->brain->agent->EnqueueAt_00099AEB(Script_TriggerPos_0002B5AB(game, 0, 2), 0, 0);
        s_aiTestLadderFlags = (s_aiTestLadderFlags & ~8) | 4;
    } else if ((flags & 2) && !(flags & 8)) {
        actor->brain->agent->EnqueueAt_00099AEB(Script_TriggerPos_0002B5AB(game, 0, 3), 0, 0);
        s_aiTestLadderFlags = (s_aiTestLadderFlags & ~4) | 8;
    }
    return 0;
}

// A per-frame update: infinite ammo (debug settings +0xB0) when the game clock is 1.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x40000104:{0|1|2} poke=0x002EF594:0x40800000
PON_FUNC(0x0001C9A4) int AITests_ClockUpdate1(LsGame* game, LsActor*, LsState*) {
    if (game->clock == 1)
        g_lsDebug_002EF594->m_0B0 = 1;
    return 0;
}

// Hand to Hand Test's other actors: locked (0xFFF00) on frame 0.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x40100194:{0|1} poke=0x4010026C:0x40800000 poke=0x4080005C:0x40900000
PON_FUNC(0x0001C9BF) int AITests_H2H_UpdateNpc(LsGame*, LsActor* actor, LsState*) {
    if (actor->m_094 == 0)
        actor->brain->agent->SetLock_0009BE11(0xFFF00, 0, NULL);
    return 0;
}

// Mesh Destruction Test's player in zone 0 (flagged): trigger 2 re-arms
// trigger 3 and shows the object of trigger 1; trigger 3 re-arms trigger 2 and
// hides it.
// PON_TEST: args=ptr,ptr,ptr ret=int use=trig stub=0x0002B769:{0|0|1} stub=0x0002A973:{0x40A00000|0} stub=0x0002B4E8:{0x40B00000|0}
PON_FUNC(0x0001C9E5) int AITests_MeshDestruction_UpdatePlayer(LsGame* game, LsActor* actor, LsState* state) {
    if (actor->ZoneIndex_0002B769(game) == 0 && (actor->m_flagsA0 & 0x08000000)) {
        LsTrigger* t = AITests_Fired(actor, state, 2);
        if (t != NULL) {
            t->m_flags31 |= 2;
            actor->ClearTriggerFlag_000110C1(game, &state->zone, 0, 3);
            LsTrigger* door = actor->GetTrigger_0002A973(game, &state->zone, 0, 1);
            state->trigger = door;
            LsBgObject* obj = Script_TriggerObject_0002B4E8(state->zone, door, 0);
            state->object = obj;
            Script_SetObjectHidden_0002B71B(obj, false);
        }
        t = AITests_Fired(actor, state, 3);
        if (t != NULL) {
            t->m_flags31 |= 2;
            actor->ClearTriggerFlag_000110C1(game, &state->zone, 0, 2);
            LsTrigger* door = actor->GetTrigger_0002A973(game, &state->zone, 0, 1);
            state->trigger = door;
            LsBgObject* obj = Script_TriggerObject_0002B4E8(state->zone, door, 0);
            state->object = obj;
            Script_SetObjectHidden_0002B71B(obj, true);
        }
    }
    return 0;
}

// A per-frame update: infinite ammo when the game clock is 2.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x40000104:{0|1|2} poke=0x002EF594:0x40800000
PON_FUNC(0x0001CAC6) int AITests_ClockUpdate2(LsGame* game, LsActor*, LsState*) {
    if (game->clock == 2)
        g_lsDebug_002EF594->m_0B0 = 1;
    return 0;
}

// AI Test Scenario 2 (1.9) preloads (always).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001CAE2) int AITests_Scenario2_Preload(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(0xE);
    Script_LoadResource_0002BEE1(0x35);
    Script_LoadResource_0002BEE1(4);
    Script_LoadResource_0002BEE1(0x29);
    Script_LoadResource_0002BEE1(0x2B);
    Script_LoadResource_0002BEE1(0x34);
    return 0;
}

// AI Test Scenario 2's update: infinite ammo at clock 1, group 0x4F at clock 90.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x40000104:{0|1|0x5A} poke=0x002EF594:0x40800000
PON_FUNC(0x0001CB12) int AITests_Scenario2_Update(LsGame* game, LsActor*, LsState*) {
    if (game->clock == 1)
        g_lsDebug_002EF594->m_0B0 = 1;
    if (game->clock == 0x5A)
        Script_Fn_0002B615(game, 0x4F, 0);
    return 0;
}

// AI Test Scenario 2's player in zone 0 (flagged): trigger 1 spawns groups
// 0x50 / 0x51, trigger 2 group 0x54 (each marked when done).
// PON_TEST: args=ptr,ptr,ptr ret=int use=trig stub=0x0002B769:{0|0|1}
PON_FUNC(0x0001CB40) int AITests_Scenario2_UpdatePlayer(LsGame* game, LsActor* actor, LsState* state) {
    if (actor->ZoneIndex_0002B769(game) == 0 && (actor->m_flagsA0 & 0x08000000)) {
        if (AITests_Fired(actor, state, 1) != NULL) {
            Script_Fn_0002B615(game, 0x50, 0);
            Script_Fn_0002B615(game, 0x51, 0);
            state->trigger->m_flags31 |= 2;
        }
        if (AITests_Fired(actor, state, 2) != NULL) {
            Script_Fn_0002B615(game, 0x54, 0);
            state->trigger->m_flags31 |= 2;
        }
    }
    return 0;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=int poke=0x40100194:{0|0x3C|0x78|0x12C} poke=0x4030026C:0x40800000 poke=0x4080005C:0x40900000 use=level
PON_FUNC(0x0001CBD9) int AITests_Scenario2_Agent3(LsGame* game, LsActor* actor, LsState*, LsActor* target) {
    return AITests_Scenario2_Agent(game, actor, target, 3, 0x78);
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=int poke=0x40100194:{0|0x3C|0x78|0x12C} poke=0x4030026C:0x40800000 poke=0x4080005C:0x40900000 use=level
PON_FUNC(0x0001CC5D) int AITests_Scenario2_Agent4(LsGame* game, LsActor* actor, LsState*, LsActor* target) {
    return AITests_Scenario2_Agent(game, actor, target, 4, 0x12C);
}

// AI Test Scenario 2's third kind: locked at frame 600; once out of the fight
// (AI +0x5D4 bit 0x200) group 0x52 spawns at clock 900.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=int poke=0x40100194:{0|0x258} poke=0x4030026C:0x40800000 poke=0x4080005C:0x40900000
// PON_TEST: poke=0x40100278:0x40A00000 poke=0x40A005D4:{0|0x200} poke=0x40000104:{0|0x384}
PON_FUNC(0x0001CCE4) int AITests_Scenario2_Agent5(LsGame* game, LsActor* actor, LsState*, LsActor* target) {
    if (actor->m_094 == 0x258)
        target->brain->agent->SetLock_0009BE11(0xFFF00, 0, NULL);
    if ((actor->ai->m_flags5D4 & 0x200) && game->clock == 0x384)
        Script_Fn_0002B615(game, 0x52, 0);
    return 0;
}

// Franco Test Lobby (0.25) preloads (always).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001CD3D) int AITests_Franco_Preload(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(0xE);
    Script_LoadResource_0002BEE1(4);
    Script_LoadResource_0002BEE1(0x29);
    Script_LoadResource_0002BEE1(0x2B);
    Script_LoadResource_0002BEE1(0x2A);
    Script_LoadResource_0002BEE1(0x2F);
    Script_LoadResource_0002BEE1(0x3B);
    return 0;
}

// Franco Test Lobby's player in zone 0 (not checked for the flag): triggers 3,
// 1 and 2 spawn groups 0x34, 0x35 and 0x37.
// PON_TEST: args=ptr,ptr,ptr ret=int use=trig stub=0x0002B769:{0|0|1}
PON_FUNC(0x0001CD74) int AITests_Franco_UpdatePlayer(LsGame* game, LsActor* actor, LsState* state) {
    if (actor->ZoneIndex_0002B769(game) == 0) {
        if (AITests_Fired(actor, state, 3) != NULL) {
            Script_Fn_0002B615(game, 0x34, 0);
            state->trigger->m_flags31 |= 2;
        }
        if (AITests_Fired(actor, state, 1) != NULL) {
            Script_Fn_0002B615(game, 0x35, 0);
            state->trigger->m_flags31 |= 2;
        }
        if (AITests_Fired(actor, state, 2) != NULL) {
            Script_Fn_0002B615(game, 0x37, 0);
            state->trigger->m_flags31 |= 2;
        }
    }
    return 0;
}

// Designer RIM tests (0.30-0.35) preloads (always).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001CE2B) int AITests_DesignerRim_Preload(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(0);
    Script_LoadResource_0002BEE1(0x29);
    Script_LoadResource_0002BEE1(9);
    Script_LoadResource_0002BEE1(0x2B);
    Script_LoadResource_0002BEE1(6);
    Script_LoadResource_0002BEE1(0x2A);
    return 0;
}

// Gameplay Test Scenario (0.20): the clock update.
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001CE5B) int AITests_Gameplay_Init(LsGame* game, LsActor* actor, LsState* state) {
    AITests_Gameplay_Preload(game, actor, state);
    state->update = AITests_ClockUpdate2;
    return 0;
}

// Gameplay Test Scenario's other actors: on frame 1 behaviour flags 3, two
// NIM lock-set calls and agent +0xB bit 7 cleared; agents 0x12-0x15 walk to
// triggers 5, 8, 7 and 6.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x40100194:{0|1} poke=0x4010024C:{0x12|0x13|0x14|0x15|0x16}
// PON_TEST: poke=0x4010026C:0x40800000 poke=0x4080005C:0x40900000
PON_FUNC(0x0001CE7C) int AITests_Gameplay_UpdateNpc(LsGame* game, LsActor* actor, LsState* state) {
    LsAgent* agent = actor->brain->agent;
    if (actor->m_094 == 1) {
        agent->AddFlags_00017B23(3);
        g_lsNimLocks_002FBEA8.Fn_0009D42B(agent);
        agent->m_00B &= 0x7F;
        g_lsNimLocks_002FBEA8.Fn_0009CBDB(agent, 2, 0);
    }
    s32 kind = actor->m_14C;
    if (kind == 0x12)
        AITests_WalkTo5(game, actor, state, actor);
    else if (kind == 0x13)
        AITests_WalkTo8(game, actor, state, actor);
    else if (kind == 0x14)
        AITests_WalkTo7(game, actor, state, actor);
    else if (kind == 0x15)
        AITests_WalkTo6(game, actor, state, actor);
    return 0;
}

// Ladder Climb Test (1.1).
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x0001CF1B) int AITests_Ladder_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = AITests_Ladder_UpdatePlayer;
    else
        *out = AITests_Ladder_UpdateNpc;
    return 0;
}

// Ladder Climb Test (1.1): clears the script flags, no update.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EA680:{0|0x1F}
PON_FUNC(0x0001CF3D) int AITests_Ladder_Init(LsGame*, LsActor*, LsState* state) {
    s_aiTestLadderFlags = 0;
    state->update = Stub_000187A3;
    return 0;
}

// Hand to Hand Test (1.2).
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x0001CF52) int AITests_H2H_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = AITests_ClockUpdate1;
    else
        *out = AITests_H2H_UpdateNpc;
    return 0;
}

// Hand to Hand Test (1.2): resource 9, no update.
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001CF74) int AITests_H2H_Init(LsGame*, LsActor*, LsState* state) {
    Script_LoadResource_0002BEE1(9);
    state->update = Stub_000187A3;
    return 0;
}

// Mesh Destruction Test (1.3).
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x0001CF8A) int AITests_MeshDestruction_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = AITests_MeshDestruction_UpdatePlayer;
    else
        *out = Stub_000187A3;
    return 0;
}

// Mesh Destruction / Wall Run / Ceiling Run Tests (1.3-1.5): the clock update.
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001CFAC) int AITests_InitClockUpdate(LsGame*, LsActor*, LsState* state) {
    state->update = AITests_ClockUpdate2;
    return 0;
}

// Wall Run / Ceiling Run Tests: every actor gets the empty callback (the
// output is written before IsPlayer is asked).
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x0001CFBA) int AITests_CeilingRun_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    *out = Stub_000187A3;
    if (actor->IsPlayer_000AF083())
        *out = Stub_000187A3;
    else
        *out = Stub_000187A3;
    return 0;
}

// AI Test Scenario 2 (1.9): its clock update.
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001CFE3) int AITests_Scenario2_Init(LsGame* game, LsActor* actor, LsState* state) {
    AITests_Scenario2_Preload(game, actor, state);
    state->update = AITests_Scenario2_Update;
    return 0;
}

// AI Test Scenario 2's other actors by +0x14C: 0x54 / 0x53 walk (triggers 3 / 4),
// 0x51 the clock-900 group.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x4010024C:{0x54|0x53|0x51|0x52}
PON_FUNC(0x0001D004) int AITests_Scenario2_UpdateNpc(LsGame* game, LsActor* actor, LsState* state) {
    s32 kind = actor->m_14C;
    if (kind == 0x54)
        AITests_Scenario2_Agent3(game, actor, state, actor);
    else if (kind == 0x53)
        AITests_Scenario2_Agent4(game, actor, state, actor);
    else if (kind == 0x51)
        AITests_Scenario2_Agent5(game, actor, state, actor);
    return 0;
}

// Franco Test Lobby (0.25): the clock update of the Hand to Hand player.
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001D051) int AITests_Franco_Init(LsGame* game, LsActor* actor, LsState* state) {
    AITests_Franco_Preload(game, actor, state);
    state->update = AITests_ClockUpdate1;
    return 0;
}

// Designer RIM tests (0.30-0.35).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001D072) int AITests_DesignerRim_Init(LsGame* game, LsActor* actor, LsState* state) {
    AITests_DesignerRim_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Gameplay Test Scenario (0.20).
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x0001D093) int AITests_Gameplay_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = AITests_Gameplay_UpdatePlayer;
    else
        *out = AITests_Gameplay_UpdateNpc;
    return 0;
}

// AI Test Scenario 2 (1.9).
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x0001D0B5) int AITests_Scenario2_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = AITests_Scenario2_UpdatePlayer;
    else
        *out = AITests_Scenario2_UpdateNpc;
    return 0;
}

// Franco Test Lobby (0.25).
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x0001D0D7) int AITests_Franco_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = AITests_Franco_UpdatePlayer;
    else
        *out = Stub_000187A3;
    return 0;
}
