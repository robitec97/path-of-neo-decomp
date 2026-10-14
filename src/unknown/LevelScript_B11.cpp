// LevelScript_B11.cpp - the scripts of beat 11 ("Beat 11 Levels": 14.0
// B11_Great_Hall, 14.1 / 14.2 / 14.3 B11_Endless_Chambers_A / B / C),
// 0x00017076-0x00017B22. See LevelScript_B1.cpp for the file split (a
// hypothesis) and LevelScript.h for the views.
//
// Observed: Endless Chambers A keeps four sliding double doors (two animated
// objects linked to a trigger, 0x002EA5A4..) that open while the player stands
// in the trigger in the door's zone and close otherwise; Endless Chambers B
// gives its fighters mood layers by health (with a shout) and installs a
// level condition callback that counts fighters.
#include "unknown/LevelScript.h"

// ---- sliding doors (Endless Chambers A) ---------------------------------------------------
// A door: the trigger whose objects[0] / [1] are the two panels, a second
// trigger (stored, not used) and the zone the objects belong to.
struct LsDoor {
    LsTrigger* trigger;          // 0x00
    LsTrigger* other;            // 0x04
    LsZone* zone;                // 0x08

    void Open();                                                  // 0x00017076
    void Close();                                                 // 0x0001717E
    void Setup(LsTrigger* trigger, LsTrigger* other, LsZone* zone);  // 0x0001764B
    void Update(LsActor* player);                                 // 0x00017667
};
PON_SIZE(LsDoor, 0xC);

PON_DATA(0x002EA5A4) LsDoor s_b11Door0;
PON_DATA(0x002EA5B0) LsDoor s_b11Door1;
PON_DATA(0x002EA5BC) LsDoor s_b11Door2;
PON_DATA(0x002EA5C8) LsDoor s_b11Door3;

// Endless Chambers B: set by condition 4, returned by condition 3.
PON_DATA(0x002EA59C) u8 s_b11ConditionFlag;
// Endless Chambers B: number of mood layers the fighters were given.
PON_DATA(0x002EA5A0) s32 s_b11MoodLayers;

// The panel `i` of a door (the address is tested for NULL as computed).
static inline LsBgObject* LsDoor_Panel(LsZone* zone, LsTrigger* trigger, int i) {
    return (LsBgObject*)((u32)zone->objects + trigger->objects[i] * sizeof(LsBgObject));
}
static inline bool LsDoor_Animated(LsBgObject* a, LsBgObject* b) {
    return a != NULL && a->anim != NULL && a->anim->state != NULL && b != NULL && b->anim != NULL &&
           b->anim->state != NULL;
}

// A door fixture: this = door 0x4F000100 -> trigger 0x40800000 (objects at
// 0x40810000: indices 1, 3), zone 0x40900000 (objects at 0x40A00000); the
// panels' animations 0x40B00000 / 0x40B10000 with states 0x40C00000 / 0x40C10000.
// PON_FIXTURE door: poke=0x4F000100:0x40800000 poke=0x4F000108:0x40900000 poke=0x4080007C:0x40810000
// PON_FIXTURE door: poke=0x40810000:0x00030001 poke=0x40900068:0x40A00000
// PON_FIXTURE door: poke=0x40A000F4:0x40B00000 poke=0x40A001F4:0x40B10000
// PON_FIXTURE door: poke=0x40B0004C:0x40C00000 poke=0x40B1004C:0x40C10000

// Plays both panels forward: if the first is short of frame 100 and flagged
// 0x40000, at speed 1; else from frame 0 (frame range [frame, 100], speed 1).
// PON_TEST: conv=thiscall ret=void seeds=96 use=door
// PON_TEST: poke=0x40C00000:{0|0x42C80000|0x42200000|0x7FC00000|0x80000000|0x42F00000}
// PON_TEST: poke=0x40C10000:{0x41200000|0} poke=0x40A00140:{0x40000|0|0xFFFFFFFF}
// PON_TEST: poke=0x40B0004C:{0x40C00000|0x40C00000|0x40C00000|0x40C00000|0}
// PON_TEST: poke=0x40B1004C:{0x40C10000|0x40C10000|0x40C10000|0x40C10000|0}
// PON_TEST: poke=0x40A000F4:{0x40B00000|0x40B00000|0x40B00000|0x40B00000|0x40B00000|0}
PON_FUNC(0x00017076) void LsDoor::Open() {
    LsBgObject* a = LsDoor_Panel(zone, trigger, 0);
    LsBgObject* b = LsDoor_Panel(zone, trigger, 1);
    if (!LsDoor_Animated(a, b))
        return;
    LsAnimState* s = a->anim->state;
    if (100.0f > s->frame && (a->flags & 0x40000)) {
        s->speed = 1.0f;
        b->anim->state->speed = 1.0f;
        BgObj_StartAnim_000C66DE(a, 2);
        BgObj_StartAnim_000C66DE(b, 2);
    } else if (s->frame == 0.0f) {
        BgObj_SetAnimRange_000C675E(a, s->frame, 100.0f, 1.0f);
        BgObj_StartAnim_000C66DE(a, 2);
        BgObj_SetAnimRange_000C675E(b, b->anim->state->frame, 100.0f, 1.0f);
        BgObj_StartAnim_000C66DE(b, 2);
    }
}

// Plays both panels backwards when the first is past frame 0. Original quirk:
// `flags &= 0x40000` keeps only that bit (instead of clearing it).
// PON_TEST: conv=thiscall ret=void seeds=96 use=door
// PON_TEST: poke=0x40C00000:{0|0x42C80000|0x3F800000|0x7FC00000|0x80000000|0xBF800000}
// PON_TEST: poke=0x40A00140:{0x40000|0xFFFFFFFF|0x12345678} poke=0x40A00230:{0xFFFFFFFF|0x40001}
// PON_TEST: poke=0x40B0004C:{0x40C00000|0x40C00000|0x40C00000|0x40C00000|0}
// PON_TEST: poke=0x40B1004C:{0x40C10000|0x40C10000|0x40C10000|0}
// PON_TEST: poke=0x40A001F4:{0x40B10000|0x40B10000|0x40B10000|0x40B10000|0x40B10000|0}
PON_FUNC(0x0001717E) void LsDoor::Close() {
    LsBgObject* a = LsDoor_Panel(zone, trigger, 0);
    LsBgObject* b = LsDoor_Panel(zone, trigger, 1);
    if (!LsDoor_Animated(a, b))
        return;
    if (a->anim->state->frame > 0.0f) {
        a->flags &= 0x40000;
        a->anim->state->speed = -1.0f;
        b->flags &= 0x40000;
        b->anim->state->speed = -1.0f;
        BgObj_StartAnim_000C66DE(a, 2);
        BgObj_StartAnim_000C66DE(b, 2);
    }
}

// Sets the door up once (while it has no trigger).
// PON_TEST: conv=thiscall args=ptr,ptr,ptr ret=void poke=0x4F000100:{0|0x40800000}
PON_FUNC(0x0001764B) void LsDoor::Setup(LsTrigger* t, LsTrigger* o, LsZone* z) {
    if (trigger == NULL) {
        trigger = t;
        zone = z;
        other = o;
    }
}

static inline void LsDoor_SetFrames(LsBgObject* a, LsBgObject* b, f32 frame) {
    a->anim->state->frame = frame;
    b->anim->state->frame = frame;
    BgObj_ResetAnim_000C6744(a);
    BgObj_ResetAnim_000C6744(b);
}

// Opens the door while the player is in its zone, flagged (+0xA0 bit 27) and
// the trigger fired (+0x30 bit 0x40), closes it otherwise; a panel frame out
// of [0, 100] is clamped instead.
// PON_TEST: conv=thiscall args=0x40D00000 ret=void seeds=128 use=door
// PON_TEST: poke=0x4F000100:{0x40800000|0x40800000|0x40800000|0x40800000|0x40800000|0x40800000|0}
// PON_TEST: poke=0x40D001A0:{0x40900000|0x40900000|0x40900000|0x40900000|0x40900000|0x40900010}
// PON_TEST: poke=0x40D000A0:{0x08000000|0x08000000|0x08000000|0xF7FFFFFF|0x08000000}
// PON_TEST: poke=0x40800030:{0x40|0x40|0x40|0xBF|0x40|0}
// PON_TEST: poke=0x40C00000:{0|0x42C80000|0x42C80001|0xBF800000|0x7FC00000|0x42000000|0x80000000}
// PON_TEST: poke=0x40B0004C:{0x40C00000|0x40C00000|0x40C00000|0x40C00000|0x40C00000|0x40C00000|0}
// PON_TEST: poke=0x40B1004C:{0x40C10000|0x40C10000|0x40C10000|0x40C10000|0x40C10000|0}
PON_FUNC(0x00017667) void LsDoor::Update(LsActor* player) {
    LsTrigger* t = trigger;
    if (t == NULL)
        return;
    LsBgObject* a = LsDoor_Panel(zone, t, 0);
    LsBgObject* b = LsDoor_Panel(zone, t, 1);
    if (zone == player->zone && (player->m_flagsA0 & 0x08000000) && (t->m_flags30 & 0x40)) {
        if (!LsDoor_Animated(a, b))
            return;
        if (a->anim->state->frame > 100.0f)
            LsDoor_SetFrames(a, b, 100.0f);
        else
            Open();
    } else {
        if (!LsDoor_Animated(a, b))
            return;
        if (0.0f > a->anim->state->frame)
            LsDoor_SetFrames(a, b, 0.0f);
        else
            Close();
    }
}

// Endless Chambers A: looks up the four doors' triggers (zone:trigger 0:6/0:7,
// 1:5/1:6, 2:5/2:6, 5:6/5:7) through the actor, remembering each in the state.
// Door 0 is cleared first, so only it is set up again on a restart.
// PON_TEST: args=ptr,ptr,ptr ret=int seeds=64 poke=0x4000023C:0x40800000 poke=0x4080009C:0x40900000
// PON_TEST: poke=0x002EA5A4:{0|0x41000000} poke=0x002EA5B0:{0|0x41000000} poke=0x002EA5C8:{0|0x41000000}
// PON_TEST: stub=0x0002A973:{0x41100000|0x41200000|0x41300000|0x41400000|0x41500000}
PON_FUNC(0x00017745) int B11_ChambersA_SetupDoors(LsGame* game, LsActor* actor, LsState* state) {
    s_b11Door0.trigger = NULL;
    s_b11Door0.other = NULL;
    s_b11Door0.zone = NULL;
    LsTrigger* t = actor->GetTrigger_0002A973(game, &state->zone, 0, 6);
    state->trigger = t;
    LsTrigger* o = actor->GetTrigger_0002A973(game, &state->zone, 0, 7);
    state->trigger = o;
    s_b11Door0.Setup(t, o, &game->map->zones[0]);
    t = actor->GetTrigger_0002A973(game, &state->zone, 1, 5);
    state->trigger = t;
    o = actor->GetTrigger_0002A973(game, &state->zone, 1, 6);
    state->trigger = o;
    s_b11Door1.Setup(t, o, &game->map->zones[1]);
    t = actor->GetTrigger_0002A973(game, &state->zone, 2, 5);
    state->trigger = t;
    o = actor->GetTrigger_0002A973(game, &state->zone, 2, 6);
    state->trigger = o;
    s_b11Door2.Setup(t, o, &game->map->zones[2]);
    t = actor->GetTrigger_0002A973(game, &state->zone, 5, 6);
    state->trigger = t;
    o = actor->GetTrigger_0002A973(game, &state->zone, 5, 7);
    state->trigger = o;
    s_b11Door3.Setup(t, o, &game->map->zones[5]);
    return 0;
}

// Endless Chambers A, the player's callback: updates the doors unless the
// player is in zone 7.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x4000023C:0x40800000 poke=0x4080009C:0x40900000
// PON_TEST: poke=0x002EEC54:0x40A00000 poke=0x40A00144:0x40B00000 poke=0x40B001A0:{0x40900690|0x40900000}
PON_FUNC(0x00017874) int B11_ChambersA_UpdatePlayer(LsGame* game, LsActor*, LsState*) {
    if (g_lsGame_002EEC54->player->zone == &game->map->zones[7])
        return 0;
    s_b11Door0.Update(g_lsGame_002EEC54->player);
    s_b11Door1.Update(g_lsGame_002EEC54->player);
    s_b11Door2.Update(g_lsGame_002EEC54->player);
    s_b11Door3.Update(g_lsGame_002EEC54->player);
    return 0;
}

// ---- Endless Chambers B ---------------------------------------------------------------------
// Counts the fighters still in the fight (actor AI +0x5D4 bit 0x200 clear):
// 0: at most one of types 0x53/0x19/0x1A; 1: at most five non-player actors
// with +0x498 set; 3: the flag condition 4 sets; 5: no actor of type 0x89/0x8D
// whose AI has neither 0x200 nor 0x400000 set.
// PON_FIXTURE actors: poke=0x002EEC54:0x40000100 poke=0x4000024C:{0x41000000|0x41000000|0x41000000|0x41000000|0}
// PON_FIXTURE actors: poke=0x41000080:{0x41010000|0x41010000|0x41010000|0x41010000|0} poke=0x41010080:0x41020000
// PON_FIXTURE actors: poke=0x41020080:{0x41030000|0x41030000|0x41030000|0x41030000|0} poke=0x41030080:0x41040000 poke=0x41040080:0x41050000
// PON_FIXTURE actors: poke=0x41050080:0 poke=0x41000148:{0x53|0x89|0x19|0x8D} poke=0x41010148:{0x1A|0x8D|0x53|0x89|7}
// PON_FIXTURE actors: poke=0x41020148:{0x19|0x89|0x1A} poke=0x41030148:0x53 poke=0x41040148:0x89 poke=0x41050148:0x1A
// PON_FIXTURE actors: poke=0x41000178:0x42000000 poke=0x41010178:{0x42010000|0x42010000|0x42010000|0x42010000|0} poke=0x41020178:0x42020000
// PON_FIXTURE actors: poke=0x41030178:0x42030000 poke=0x41040178:0x42040000 poke=0x41050178:0x42050000
// PON_FIXTURE actors: poke=0x420005D4:{0|0|0|0|0x200|0x400000} poke=0x420105D4:{0|0|0|0|0x400000|0x200|0x201}
// PON_FIXTURE actors: poke=0x420205D4:{0x200|0|0|0} poke=0x420305D4:0 poke=0x420405D4:{0|0|0|0x400000} poke=0x420505D4:0
// PON_FIXTURE actors: poke=0x41000498:{1|1|1|1|0} poke=0x41010498:{1|1|1|1|0} poke=0x41020498:1
// PON_FIXTURE actors: poke=0x41030498:1 poke=0x41040498:1 poke=0x41050498:1
// PON_TEST: args=ptr,ptr,{0|1|1|1|2|3|4|5|6|-1} ret=bool seeds=600 use=actors poke=0x002EA59C:{0|1}
// PON_TEST: stub=0x000AF083:{0|0|0|0|0|0|0|0|0|0|0|1|0x100}
PON_FUNC(0x0001720E) u8 B11_ChambersB_Condition(LsGame*, LsActor*, s32 id) {
    switch (id) {
    case 0: {
        s32 n = 0;
        for (LsActor* a = g_lsGame_002EEC54->actors; a != NULL; a = a->next) {
            s32 type = a->type;
            if ((type == 0x53 || type == 0x19 || type == 0x1A) && !(a->ai->m_flags5D4 & 0x200))
                n++;
            if (n > 1)
                return 0;
        }
        return 1;
    }
    case 1: {
        LsActor* a = g_lsGame_002EEC54->actors;
        s32 n = 0;
        if (a == NULL)
            return 1;
        do {
            if (a->m_498 && !a->IsPlayer_000AF083() && a->ai != NULL && !(a->ai->m_flags5D4 & 0x200))
                n++;
            a = a->next;
        } while (a != NULL);
        if (n > 5)
            return 0;
        return 1;
    }
    case 3:
        return s_b11ConditionFlag != 0;
    case 4:
        s_b11ConditionFlag = 1;
        return 0;
    case 5:
        for (LsActor* a = g_lsGame_002EEC54->actors; a != NULL; a = a->next) {
            s32 type = a->type;
            if ((type == 0x89 || type == 0x8D) && a->ai != NULL && !(a->ai->m_flags5D4 & 0x400200))
                return 0;
        }
        return 1;
    }
    return 0;
}

// The non-player callback: fighters of types 0x53/0x19/0x1A get mood layer 0xA8
// (with an action and brain +0x270 = 1) between 33% and 66% health and 0xA9
// below 33% (dropping 0xA8); types 0x89/0x8D get 0x45 below 50% and stop
// (agent 0x00097945) when their brain's target is more than 140 units above
// or below them. Each new layer comes with a shout and is counted.
// PON_FIXTURE fighter: poke=0x40100278:0x40800000 poke=0x40800864:0x40900000 poke=0x40900028:{100|200|1}
// PON_FIXTURE fighter: poke=0x4010026C:{0x40A00000|0x40A00000|0} poke=0x40A0005C:0x40B00000
// PON_TEST: args=ptr,ptr,ptr ret=int seeds=256 use=fighter
// PON_TEST: poke=0x40100248:{0x53|0x19|0x1A|0x89|0x8D|0x54} poke=0x401004C0:{0x42200000|0x42480000|0x41A00000|0x42840000|0x42C80000|0x42080000|0x7FC00000}
// PON_TEST: stub=0x0005C9E2:{-1|-1|0|-1|2} poke=0x40A002C8:{0x40C00000|0x40C00000|0} poke=0x40C00008:{0x43200000|0x42C80000|0xC3200000|0x430C0000}
// PON_TEST: poke=0x401001D0:{0|0x41200000|0x3F000000|0xC1200000}
PON_FUNC(0x00017329) int B11_ChambersB_UpdateNpc(LsGame*, LsActor* actor, LsState*) {
    s32 type = actor->type;
    if (type == 0x89 || type == 0x8D) {
        LsFightAI* fight = actor->ai->fightAI;
        f32 ratio = actor->health / (f32)fight->maxHealth;
        if (0.5f > ratio && fight->FindMoodLayer(0x45) == -1) {
            actor->ai->fightAI->AddMoodLayer(0x45, true);
            LsDialogMan::GetInstance_00149747()->ShoutCustom_00149FF9(actor, 0x643);
            s_b11MoodLayers++;
        }
        LsBrain* brain = actor->brain;
        if (brain != NULL && brain->m_2C8 != NULL) {
            if ((f32)abs((int)(brain->m_2C8->m_08 - actor->pos.y)) > 140.0f)
                actor->brain->agent->Fn_00097945(0, 0, 0);
        }
    } else if (type == 0x53 || type == 0x19 || type == 0x1A) {
        LsFightAI* fight = actor->ai->fightAI;
        f32 ratio = actor->health / (f32)fight->maxHealth;
        if (0.66f > ratio && ratio > 0.33f) {
            if (fight->FindMoodLayer(0xA8) == -1) {
                actor->brain->agent->Enqueue_0009A013(0x1D, 0x3884, 1, 1);
                actor->ai->fightAI->AddMoodLayer(0xA8, true);
                actor->brain->m_270 = 1;
                LsDialogMan::GetInstance_00149747()->ShoutCustom_00149FF9(actor, 0x639);
                s_b11MoodLayers++;
            }
        } else if (0.33f > ratio) {
            if (fight->FindMoodLayer(0xA8) != -1) {
                actor->ai->fightAI->RemoveMoodLayer(0xA8);
                actor->brain->m_270 = 0;
            }
            if (actor->ai->fightAI->FindMoodLayer(0xA9) == -1) {
                actor->ai->fightAI->AddMoodLayer(0xA9, true);
                LsDialogMan::GetInstance_00149747()->ShoutCustom_00149FF9(actor, 0x639);
                s_b11MoodLayers++;
            }
        }
    }
    return 0;
}

// ---- level inits and actor script getters ----------------------------------------------------
// Great Hall (14.0): no update, the empty condition, preloads.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1} poke=0x002EEC54:0x40800000
PON_FUNC(0x0001753E) int B11_GreatHall_Init(LsGame*, LsActor*, LsState* state) {
    state->update = Stub_000187A3;
    g_lsGame_002EEC54->condition = LsCondition_False_00018760;
    Script_LoadResource_0002BEE1(4);
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x73);
        Script_LoadResource_0002BEE1(0xA2);
        Script_LoadResource_0002BEE1(0x53);
        Script_LoadResource_0002BEE1(0x19);
        Script_LoadResource_0002BEE1(0x1A);
        Script_LoadResource_0002BEE1(0x55);
        Script_LoadResource_0002BEE1(0x23);
        Script_LoadResource_0002BEE1(0x7E);
        Script_LoadResource_0002BEE1(0x7F);
        Script_LoadResource_0002BEE1(0xC4);
        Script_LoadResource_0002BEE1(0xC5);
        Script_LoadResource_0002BEE1(0xC6);
        Script_LoadResource_0002BEE1(0xC7);
        Script_LoadResource_0002BEE1(0xC8);
        Script_LoadResource_0002BEE1(0xCB);
        Script_LoadResource_0002BEE1(0xBE);
        Script_LoadResource_0002BEE1(0xC0);
        Script_LoadResource_0002BEE1(0xC9);
        Script_LoadResource_0002BEE1(0xCC);
        Script_LoadResource_0002BEE1(0xCD);
        Script_LoadResource_0002BEE1(0xCE);
        Script_LoadResource_0002BEE1(0xCF);
        Script_LoadResource_0002BEE1(0xD1);
        Script_LoadResource_0002BEE1(6);
    }
    return 0;
}

// Endless Chambers B (14.2): actors other than the player run the fighter callback.
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x000178EA) int B11_ChambersB_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = Stub_000187A3;
    else
        *out = B11_ChambersB_UpdateNpc;
    return 0;
}

// Endless Chambers B (14.2): no update, preloads, the fighter-count condition.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1} poke=0x002EEC54:0x40800000
PON_FUNC(0x0001790C) int B11_ChambersB_Init(LsGame*, LsActor*, LsState* state) {
    state->update = Stub_000187A3;
    Script_LoadResource_0002BEE1(4);
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x53);
        Script_LoadResource_0002BEE1(0x19);
        Script_LoadResource_0002BEE1(0x1A);
        Script_LoadResource_0002BEE1(0x89);
        Script_LoadResource_0002BEE1(0x8D);
        Script_LoadResource_0002BEE1(0xA0);
        Script_LoadResource_0002BEE1(0x5C);
        Script_LoadResource_0002BEE1(0x53);
        Script_LoadResource_0002BEE1(0x29);
        Script_LoadResource_0002BEE1(6);
        Script_LoadResource_0002BEE1(9);
        Script_LoadResource_0002BEE1(0x2A);
        Script_LoadResource_0002BEE1(0x2B);
        Script_LoadResource_0002BEE1(0x2E);
        Script_LoadResource_0002BEE1(0x11);
        Script_LoadResource_0002BEE1(0x2D);
        Script_LoadResource_0002BEE1(0x22);
        Script_LoadResource_0002BEE1(0x18);
    }
    g_lsGame_002EEC54->condition = B11_ChambersB_Condition;
    return 0;
}

// Endless Chambers C (14.3): no update, the empty condition, preloads.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1} poke=0x002EEC54:0x40800000
PON_FUNC(0x000179CA) int B11_ChambersC_Init(LsGame*, LsActor*, LsState* state) {
    state->update = Stub_000187A3;
    g_lsGame_002EEC54->condition = LsCondition_False_00018760;
    Script_LoadResource_0002BEE1(4);
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x73);
        Script_LoadResource_0002BEE1(0xA2);
        Script_LoadResource_0002BEE1(0x23);
        Script_LoadResource_0002BEE1(0x7E);
        Script_LoadResource_0002BEE1(0x7F);
        Script_LoadResource_0002BEE1(0xC4);
        Script_LoadResource_0002BEE1(0xC5);
        Script_LoadResource_0002BEE1(0xC6);
        Script_LoadResource_0002BEE1(0xC7);
        Script_LoadResource_0002BEE1(0xC8);
        Script_LoadResource_0002BEE1(0xCB);
        Script_LoadResource_0002BEE1(0xBE);
        Script_LoadResource_0002BEE1(0xC0);
        Script_LoadResource_0002BEE1(0xC9);
        Script_LoadResource_0002BEE1(0xCC);
        Script_LoadResource_0002BEE1(0xCD);
        Script_LoadResource_0002BEE1(0xCE);
        Script_LoadResource_0002BEE1(0xCF);
        Script_LoadResource_0002BEE1(0xD1);
    }
    return 0;
}

// Endless Chambers A (14.1): the player runs the door update.
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x00017AB4) int B11_ChambersA_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = B11_ChambersA_UpdatePlayer;
    else
        *out = Stub_000187A3;
    return 0;
}

// Endless Chambers A (14.1): sets the doors up, no update, preloads.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC64:{0|1}
PON_FUNC(0x00017AD6) int B11_ChambersA_Init(LsGame* game, LsActor* actor, LsState* state) {
    B11_ChambersA_SetupDoors(game, actor, state);
    state->update = Stub_000187A3;
    if (g_lsNoPreload_002EEC64 == 0) {
        Script_LoadResource_0002BEE1(0x5C);
        Script_LoadResource_0002BEE1(0x73);
        Script_LoadResource_0002BEE1(0xE2);
    }
    Script_LoadResource_0002BEE1(4);
    return 0;
}
