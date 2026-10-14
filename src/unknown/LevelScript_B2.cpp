// LevelScript_B2.cpp - the scripts of beat 2 ("Beat 2 Levels": 4.0
// B2_Rat_Maze, 4.1 B2_Scaffolding, 4.2 B2_Chased_Streets), 0x00018763-0x00018FA5,
// with the folded empty script function (Stub_000187A3) and the "no actor
// scripts" getter used by many levels. See LevelScript_B1.cpp for the file
// split and LevelScript.h for the views.
//
// Observed: Scaffolding runs a lift (.data 0x002CD714): a trigger whose
// objects[0] is the car (animation frame = height) and [1] / [2] the doors.
// The level condition (GamePointers +0x6A4) sends it to floors 0..900 (ids
// 1..15, -15..-1 with the doors kept closed) and asks whether it is there
// (ids 0x15..0x23); the level event callback (+0x6A8) moves it too.
#include "unknown/LevelScript.h"

// The empty script function: every level's default update and actor callback
// (the linker folded the identical functions into this copy; ParticleEffect
// and SX2ActorBody vftable slots point here as well).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x000187A3) int Stub_000187A3(LsGame*, LsActor*, LsState*) {
    return 0;
}

// ---- the lift (Scaffolding) ------------------------------------------------------------------
struct LsLift {
    u8 moving;                   // 0x00: the car moves (set by Move, cleared on arrival)
    LsTrigger* trigger;          // 0x04: objects[0] = car, [1] / [2] = doors
    s32 openFrame;               // 0x08: the doors' open frame
    LsZone* zone;                // 0x0C
    s32 pending;                 // 0x10: the floor to go to once the doors are shut (-1: none)
    u8 keepClosed;               // 0x14: keep the doors shut on arrival

    u8 Setup(LsTrigger* trigger, s32 openFrame, LsZone* zone);   // 0x000187A6
    u8 Move(s32 frame, bool keepClosed);                          // 0x000187FF
    void Update();                                                // 0x0001898F
    u8 IsAt(s32 frame);                                           // 0x00018B3D
};
PON_SIZE(LsLift, 0x18);
PON_OFFSET(LsLift, pending, 0x10);

PON_DATA(0x002CD714) LsLift s_b2Lift = {0, NULL, 0, NULL, -1, 0};
PON_DATA(0x002EA600) u32 s_b2Flags;     // bit 0x200: the lift ignores events 1-3; bit 0x10 cleared by event 1
PON_DATA(0x002EA604) u32 s_b2Flags2;    // bit 8: set by event 4
PON_DATA(0x002EA608) s32 s_b2Random;    // rand() % 10 at setup (no other reference)

static inline LsBgObject* LsLift_Object(LsZone* zone, LsTrigger* trigger, int i) {
    return &zone->objects[trigger->objects[i]];
}

// A lift fixture: this = 0x4F000100 -> trigger 0x40800000 (objects 0x40810000:
// indices 1, 2, 3), zone 0x40900000 (objects 0x40A00000); car / door
// animations 0x40B00000 / 0x40B10000 / 0x40B20000 with states 0x40C00000 /
// 0x40C10000 / 0x40C20000.
// PON_FIXTURE lift: poke=0x4F000104:0x40800000 poke=0x4F00010C:0x40900000 poke=0x4080007C:0x40810000
// PON_FIXTURE lift: poke=0x40810000:0x00020001 poke=0x40810004:3 poke=0x40900068:0x40A00000
// PON_FIXTURE lift: poke=0x40A000F4:0x40B00000 poke=0x40A00184:0x40B10000 poke=0x40A00214:0x40B20000
// PON_FIXTURE lift: poke=0x40B0004C:0x40C00000 poke=0x40B1004C:0x40C10000 poke=0x40B2004C:0x40C20000

// Sets the lift up (no trigger: false); marks the doors' animations 0x100000.
// PON_TEST: conv=thiscall args={0x40800000|0},{100|0},0x40900000 ret=bool use=lift
PON_FUNC(0x000187A6) u8 LsLift::Setup(LsTrigger* t, s32 open, LsZone* z) {
    if (t == NULL)
        return 0;
    trigger = t;
    zone = z;
    LsLift_Object(z, t, 1)->anim->state->flags |= 0x100000;
    LsLift_Object(z, t, 2)->anim->state->flags |= 0x100000;
    openFrame = open;
    return 1;
}

// Sends the car to `frame` (forwards or backwards from its current frame);
// with the doors shut it starts at once, else the doors close first and the
// floor is kept as pending.
// PON_TEST: conv=thiscall args={0|100|0x181|0x384|-5},{0|1|0x100} ret=bool use=lift seeds=96
// PON_TEST: poke=0x40C00000:{0|0x42C80000|0x43C08000|0x3F7FFFFF|0xC0000000} poke=0x40C10000:{0|0x3F800000|0x42C80000|0xBF800000}
PON_FUNC(0x000187FF) u8 LsLift::Move(s32 frame, bool closed) {
    LsBgObject* car = LsLift_Object(zone, trigger, 0);
    LsBgObject* door1 = LsLift_Object(zone, trigger, 1);
    LsBgObject* door2 = LsLift_Object(zone, trigger, 2);
    s32 carFrame = (s32)car->anim->state->frame;
    s32 doorFrame = (s32)door1->anim->state->frame;
    LsAnimState* cs = car->anim->state;
    if (carFrame < frame) {
        cs->flags &= ~0x100000;
        BgObj_SetAnimRange_000C675E(car, (f32)carFrame, (f32)frame, 1.0f);
    } else {
        cs->flags |= 0x100000;
        f32 from = (f32)carFrame;
        BgObj_SetAnimRange_000C675E(car, (f32)frame, from, -1.0f);
        car->anim->state->frame = from;
    }
    if (doorFrame <= 0) {
        BgObj_StartAnim_0002AD86(car, 2);
        moving = 1;
    } else {
        f32 from = (f32)doorFrame;
        door1->anim->state->flags |= 0x100000;
        door2->anim->state->flags |= 0x100000;
        BgObj_SetAnimRange_000C675E(door1, 0.0f, from, -1.0f);
        door1->anim->state->frame = from;
        BgObj_StartAnim_0002AD86(door1, 2);
        BgObj_SetAnimRange_000C675E(door2, 0.0f, from, -1.0f);
        BgObj_StartAnim_0002AD86(door2, 2);
        door2->anim->state->frame = from;
        pending = frame;
    }
    keepClosed = closed;
    return 1;
}

// Per frame: when the car reached the end of its segment and the doors are
// shut, stops it and opens the doors (unless keepClosed); while it has not, a
// pending floor starts once the doors are shut; doors that reached the open
// frame while opening are stopped there.
// PON_TEST: conv=thiscall ret=void use=lift seeds=192
// PON_TEST: poke=0x40C00000:{0|0x42C80000|0x42C60000|0x43160000|0x3F800000} poke=0x40C00004:{0x00960064|0x00640000|0x00C80096|0x00C8FF00}
// PON_TEST: poke=0x40C00008:{0x3F800000|0xBF800000|0|0x7FC00000} poke=0x40C10000:{0|0x42C80000|0x42C60000|0x3F800000|0xBF800000}
// PON_TEST: poke=0x40C10008:{0x3F800000|0xBF800000|0} poke=0x4F000108:{100|0x63|0}
// PON_TEST: poke=0x4F000110:{-1|0x96|0} poke=0x4F000114:{0|1}
PON_FUNC(0x0001898F) void LsLift::Update() {
    LsBgObject* car = LsLift_Object(zone, trigger, 0);
    LsBgObject* door1 = LsLift_Object(zone, trigger, 1);
    LsBgObject* door2 = LsLift_Object(zone, trigger, 2);
    LsAnimState* cs = car->anim->state;
    s32 start = cs->start;
    s32 carFrame = (s32)cs->frame;
    s32 doorFrame = (s32)door1->anim->state->frame;
    if ((cs->speed > 0.0f && carFrame >= cs->end) || (0.0f > car->anim->state->speed && carFrame <= start)) {
        if (doorFrame <= 0) {
            moving = 0;
            BgObj_SetAnimRange_000C675E(car, (f32)carFrame, (f32)carFrame, 1.0f);
            BgObj_StartAnim_0002AD86(car, 0);
            if (!keepClosed) {
                f32 from = (f32)doorFrame;
                BgObj_SetAnimRange_000C675E(door1, from, (f32)openFrame, 1.0f);
                BgObj_StartAnim_0002AD86(door1, 2);
                BgObj_SetAnimRange_000C675E(door2, from, (f32)openFrame, 1.0f);
                BgObj_StartAnim_0002AD86(door2, 2);
            }
        }
    } else if (doorFrame <= 0 && pending != -1) {
        Move(pending, keepClosed);
        pending = -1;
    }
    if (doorFrame >= openFrame && door1->anim->state->speed > 0.0f) {
        f32 at = (f32)doorFrame;
        BgObj_SetAnimRange_000C675E(door1, at, at, 1.0f);
        BgObj_SetAnimRange_000C675E(door2, at, at, 1.0f);
        BgObj_StartAnim_0002AD86(door1, 0);
        BgObj_StartAnim_0002AD86(door2, 0);
    }
}

// Whether the car is at `frame` with the doors as requested (shut with
// keepClosed, open otherwise).
// PON_TEST: conv=thiscall args={0|100|0x181} ret=bool use=lift poke=0x4F000114:{0|1} poke=0x4F000108:{100|50}
// PON_TEST: poke=0x40C00000:{0|0x42C80000|0x43C08000|0x42C7FFFF} poke=0x40C10000:{0|0x42C80000|0x42480000|0x3F800000}
PON_FUNC(0x00018B3D) u8 LsLift::IsAt(s32 frame) {
    s32 carFrame = (s32)LsLift_Object(zone, trigger, 0)->anim->state->frame;
    s32 doorFrame = (s32)LsLift_Object(zone, trigger, 1)->anim->state->frame;
    if (keepClosed) {
        if (doorFrame > 0)
            return 0;
    } else if (doorFrame < openFrame) {
        return 0;
    }
    if (carFrame != frame)
        return 0;
    return 1;
}

// ---- Rat Maze (4.0) --------------------------------------------------------------------------
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x00018763) int B2_RatMaze_Preload(LsGame*, LsActor*, LsState*) {
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x4C);
        Script_LoadResource_0002BEE1(0x4D);
        Script_LoadResource_0002BEE1(0x39);
        Script_LoadResource_0002BEE1(0x34);
        Script_LoadResource_0002BEE1(0x4E);
        Script_LoadResource_0002BEE1(0x38);
        Script_LoadResource_0002BEE1(0x35);
    }
    return 0;
}

// ---- Scaffolding (4.1) -----------------------------------------------------------------------
// The level condition: lift commands (see the file comment); id 0: the car moves.
// PON_TEST: args=ptr,ptr,{-16|-15|-14|-13|-12|-10|-9|-8|-7|-6|-5|-4|-3|-1|0|1|2|4|5|6|7|8|9|10|11|13|14|15|16|0x15|0x16|0x18|0x19|0x1A|0x1B|0x1C|0x1D|0x1E|0x1F|0x21|0x22|0x23|0x24} ret=bool seeds=256
// PON_TEST: poke=0x002CD714:{0|1|0x100} stub=0x00018B3D:{0|1|0x100}
PON_FUNC(0x00018B92) u8 B2_Scaffolding_Condition(LsGame*, LsActor*, s32 id) {
    switch (id) {
    case -15: s_b2Lift.Move(0x384, true); break;
    case -14: s_b2Lift.Move(0x320, true); break;
    case -13: s_b2Lift.Move(0x2BC, true); break;
    case -10: s_b2Lift.Move(0x226, true); break;
    case -9: s_b2Lift.Move(0x1C2, true); break;
    case -8: s_b2Lift.Move(0x15E, true); break;
    case -7: s_b2Lift.Move(0xFA, true); break;
    case -6: s_b2Lift.Move(0x96, true); break;
    case -5: s_b2Lift.Move(0x64, true); break;
    case -4: s_b2Lift.Move(0, true); break;
    case -1: s_b2Lift.Move(0x181, true); break;
    case 0: return s_b2Lift.moving;
    case 1: s_b2Lift.Move(0x181, false); break;
    case 4: s_b2Lift.Move(0, false); break;
    case 5: s_b2Lift.Move(0x64, false); break;
    case 6: s_b2Lift.Move(0x96, false); break;
    case 7: s_b2Lift.Move(0xFA, false); break;
    case 8: s_b2Lift.Move(0x15E, false); break;
    case 9: s_b2Lift.Move(0x1C2, false); break;
    case 10: s_b2Lift.Move(0x226, false); break;
    case 13: s_b2Lift.Move(0x2BC, false); break;
    case 14: s_b2Lift.Move(0x320, false); break;
    case 15: s_b2Lift.Move(0x384, false); break;
    case 0x15: return s_b2Lift.IsAt(0x181);
    case 0x18: return s_b2Lift.IsAt(0);
    case 0x19: return s_b2Lift.IsAt(0x64);
    case 0x1A: return s_b2Lift.IsAt(0x96);
    case 0x1B: return s_b2Lift.IsAt(0xFA);
    case 0x1C: return s_b2Lift.IsAt(0x15E);
    case 0x1D: return s_b2Lift.IsAt(0x1C2);
    case 0x1E: return s_b2Lift.IsAt(0x226);
    case 0x21: return s_b2Lift.IsAt(0x2BC);
    case 0x22: return s_b2Lift.IsAt(0x320);
    case 0x23: return s_b2Lift.IsAt(0x384);
    }
    return 0;
}

// Preloads, sets the lift up on trigger 0:0x1F (doors open at frame 100) and
// draws a random number 0..9 (kept, not used).
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1} poke=0x4000023C:0x40800000 poke=0x4080009C:0x40900000
// PON_TEST: stub=0x0002A973:{0x41000000|0} stub=0x001F9A11:{0|7|0x7FFF|23}
PON_FUNC(0x00018D43) int B2_Scaffolding_Setup(LsGame* game, LsActor* actor, LsState* state) {
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(9);
        Script_LoadResource_0002BEE1(0x35);
        Script_LoadResource_0002BEE1(0x34);
        Script_LoadResource_0002BEE1(3);
        Script_LoadResource_0002BEE1(0x36);
    }
    Script_LoadResource_0002BEE1(4);
    LsTrigger* t = actor->GetTrigger_0002A973(game, &state->zone, 0, 0x1F);
    state->trigger = t;
    s_b2Lift.Setup(t, 100, game->map->zones);
    s_b2Random = rand() % 10;
    return 0;
}

// Per frame: the lift.
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x00018DC7) int B2_Scaffolding_Update(LsGame*, LsActor*, LsState*) {
    s_b2Lift.Update();
    return 0;
}

// The level event callback: 1-3 send the lift to 250 / 250 / 450 unless flag
// 0x200 is set (1 also clears flag 0x10); 4 sends it to 900 and sets flag 8.
// PON_TEST: args={0|1|2|3|4|5|-1} ret=void poke=0x002EA600:{0|0x200|0x210|0x10} poke=0x002EA604:{0|1}
PON_FUNC(0x00018DD4) void B2_Scaffolding_Event(s32 id) {
    switch (id) {
    case 1:
        if (!(s_b2Flags & 0x200)) {
            s_b2Lift.Move(0xFA, false);
            s_b2Flags &= ~0x10;
        }
        break;
    case 2:
        if (!(s_b2Flags & 0x200))
            s_b2Lift.Move(0xFA, false);
        break;
    case 3:
        if (!(s_b2Flags & 0x200))
            s_b2Lift.Move(0x1C2, false);
        break;
    case 4:
        s_b2Lift.Move(0x384, false);
        s_b2Flags2 |= 8;
        break;
    }
}

// ---- Chased Streets (4.2) --------------------------------------------------------------------
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x00018E4C) int B2_ChasedStreets_Preload(LsGame*, LsActor*, LsState*) {
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x10D);
        Script_LoadResource_0002BEE1(0x34);
        Script_LoadResource_0002BEE1(0x51);
        Script_LoadResource_0002BEE1(0x38);
        Script_LoadResource_0002BEE1(0x39);
        Script_LoadResource_0002BEE1(0x35);
        Script_LoadResource_0002BEE1(0x4C);
        Script_LoadResource_0002BEE1(0x4D);
        Script_LoadResource_0002BEE1(0x31);
        Script_LoadResource_0002BEE1(0x32);
        Script_LoadResource_0002BEE1(0x29);
        Script_LoadResource_0002BEE1(0x36);
        Script_LoadResource_0002BEE1(0x37);
        Script_LoadResource_0002BEE1(0x2C);
        Script_LoadResource_0002BEE1(0x92);
    }
    Script_LoadResource_0002BEE1(4);
    return 0;
}

// ---- level inits and actor script getters ----------------------------------------------------
// Rat Maze (4.0): every actor runs the zone-index-only function.
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x00018ED2) int B2_RatMaze_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = LevelScript_ZoneIndexOnly_000191E7;
    else
        *out = LevelScript_ZoneIndexOnly_000191E7;
    return 0;
}

// Rat Maze (4.0): preloads, no update, the empty condition.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC54:0x40800000
PON_FUNC(0x00018EF4) int B2_RatMaze_Init(LsGame* game, LsActor* actor, LsState* state) {
    B2_RatMaze_Preload(game, actor, state);
    state->update = Stub_000187A3;
    g_lsGame_002EEC54->condition = LsCondition_False_00018760;
    return 0;
}

// Scaffolding (4.1): the lift update, event and condition callbacks.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC54:0x40800000
PON_FUNC(0x00018F24) int B2_Scaffolding_Init(LsGame* game, LsActor* actor, LsState* state) {
    B2_Scaffolding_Setup(game, actor, state);
    state->update = B2_Scaffolding_Update;
    g_lsGame_002EEC54->event = B2_Scaffolding_Event;
    g_lsGame_002EEC54->condition = B2_Scaffolding_Condition;
    return 0;
}

// Every actor gets the empty callback (the dispatcher's default for many
// levels; the linker kept this file's copy of the identical getters).
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x00018F63) int LevelScript_GetActorScriptNone_00018F63(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = Stub_000187A3;
    else
        *out = Stub_000187A3;
    return 0;
}

// Chased Streets (4.2).
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x00018F85) int B2_ChasedStreets_Init(LsGame* game, LsActor* actor, LsState* state) {
    B2_ChasedStreets_Preload(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}
