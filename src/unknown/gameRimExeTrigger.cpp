// gameRimExeTrigger.cpp - CGameRimExeTrigger, the RIM script commands for
// triggers (0x0012A0F5-0x0012B5F1).
//
// Bounds (observed): the CGameRimExeSpacewarp file ends with its
// RegisterFunctions at 0x0012A0F4; this file's code runs from the constructor
// to CGameRimExeTrigger::RegisterFunctions (0x0012B457-0x0012B5F1), followed
// by the RIM log functions of the RIM execution core (0x0012B5F2,
// RimExecute.cpp). Its .rdata starts with the three float constants every
// CGameRimExe* file has, the vftable (0x002A6B1C), "TRIGGER" and the
// handlers' messages (0x002A6B3C-0x002A729F). No __FILE__ string; the file name
// is a hypothesis (see gameRimExeTrigger.h).
//
// Every handler is `bool (RimContext*, void* obj, RimCommand*, RimParam*
// result)`. Most work on the script's trigger (handle RimContext::actorHandle)
// or on the triggers their parameters name; the volume test
// Rim_IsActorInTrigger (sphere, box, one-way plane) is the file's helper and
// is also used by RIM AI command 0x9F.
#include "gameRimExeTrigger.h"

#include "unknown/RimTrace.h"
#include <pon/crt.h>

// ---- externals -------------------------------------------------------------------------
// Declared in gameRimExeAI.h (also referenced there).
PON_REF(0x0012B5F2, &RimLog_0012B5F2);
PON_REF(0x0012B661, &RimLogQuiet_0012B661);
PON_REF(0x0008CBAB, &Physics_ActorImpulse_0008CBAB);
PON_REF(0x000C3740, &Physics_BGImpulse_000C3740);
PON_REF(0x00022E10, &NP3_EnsureSoundEngine_00022E10);
PON_REF(0x002EEC5C, &g_viewport_002EEC5C);
PON_REF(0x0012D3C4, &Fn_0012D3C4);

// p . n + d, returned unrounded in ST0 (SXCamera.cpp's declaration).
x87 Plane_Distance_00023EAD(const Vec3* point, const Plane* plane);
PON_REF(0x00023EAD, &Plane_Distance_00023EAD);
// Hurts an actor's AI by *amount (damage type first; hypothesis from
// "HurtAllInTrigger"); returns a float in ST0 that the caller drops.
f32 Actor_Hurt_000B65AB(s32 type, RimActorAI* ai, s32* amount);
PON_REF(0x000B65AB, &Actor_Hurt_000B65AB);
extern s32 g_hurtType_002D0668;       // 0x1E in the image
PON_REF(0x002D0668, &g_hurtType_002D0668);
// GLOBAL file's Fn_0003A682 (a camera shake or rumble, hypothesis).
void Fn_0003A682(s32 a, f32 b, s32 c, bool d, s32 e);
PON_REF(0x0003A682, &Fn_0003A682);
PON_REF(0x000A9FDA, &RimTrigShake::Fn_000A9FDA);
PON_REF(0x000AAF4E, &RimTrigRipple::Fn_000AAF4E);
PON_REF(0x000AB265, &RimTrigHeatHaze::Add_000AB265);
PON_REF(0x000AAA03, &RimTrigHeatHaze::Remove_000AAA03);
PON_REF(0x000CB7B3, &RimTrigSound::Play_000CB7B3);
PON_REF(0x000CAF7C, &RimTrigSound::SetPosition_000CAF7C);
PON_REF(0x00108BAE, &RimTrigCollision::AntiGravity_00108BAE);
extern RimTrigSound* g_np3_002EA6D8;
PON_REF(0x002EA6D8, &g_np3_002EA6D8);
extern RimTrigSoundIds* g_soundIds_003069D0;
PON_REF(0x003069D0, &g_soundIds_003069D0);
extern RimTrigExplosion* g_grenadeStats_002EB710;    // WeaponStats.h's g_grenadeStats
PON_REF(0x002EB710, &g_grenadeStats_002EB710);
// Platform interface slot (struct at 0x002EEC88; XBRender.cpp stores
// 0x00138049): spawns particle effect `id` at a position.
extern void (*g_spawnEffect_002EF3E0)(s32 id, const Vec3* pos, s32 a3, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
PON_REF(0x002EF3E0, &g_spawnEffect_002EF3E0);

inline RimTrigVolume* Trig_Find(s32 handle) {
    return (RimTrigVolume*)Rim_FindTrigger(handle, NULL);
}

inline RimTrigEffects* Trig_Effects() {
    return (RimTrigEffects*)g_viewport_002EEC5C->cameras;
}

// ---- test fixtures ---------------------------------------------------------------------
// Handler arguments: script instance 0x40000100, object 0x40100100, command
// 0x40200100 with its parameters at 0x40400000, result 0x40300100. "trig":
// Rim_FindTrigger finds nothing or the trigger 0x40700000.
// PON_FIXTURE cmd: poke=0x40200108:0x40400000
// PON_FIXTURE trig: use=cmd stub=0x00118C5F:{0|0x40700000|0x40700000}
// "actors": the actor list (gamepointers 0x40900000 +0x14C) with two actors
// 0x41000000 / 0x41100000; brains 0x41200000 / 0x41400000, agents 0x41300000 /
// 0x41500000 (faction +0x98 1 or 2, squads 0x41600000 / 0x41700000 numbered
// 3 or 4), classes 0x41800000 / 0x41900000 (type +0x2C, character type +0x44),
// health 1, 0 or -1; the volume test answers 0, 1 or 0x100.
// PON_FIXTURE actors: poke=0x002EEC54:0x40900000 poke=0x4090014C:{0|0x41000000|0x41000000}
// PON_FIXTURE actors: poke=0x41000080:{0|0x41100000|0x41100000} poke=0x41100080:0
// PON_FIXTURE actors: poke=0x4100016C:{0|0x41200000|0x41200000} poke=0x4110016C:{0|0x41400000|0x41400000}
// PON_FIXTURE actors: poke=0x4120005C:{0|0x41300000|0x41300000} poke=0x4140005C:{0|0x41500000|0x41500000}
// PON_FIXTURE actors: poke=0x41300098:{1|2} poke=0x41500098:{1|2}
// PON_FIXTURE actors: poke=0x4130027C:{0|0x41600000} poke=0x4150027C:{0|0x41700000}
// PON_FIXTURE actors: poke=0x41600298:{0|3|4} poke=0x41700298:{0|3|4}
// PON_FIXTURE actors: poke=0x41000144:0x41800000 poke=0x41100144:0x41900000
// PON_FIXTURE actors: poke=0x4180002C:{5|6} poke=0x4190002C:{5|6}
// PON_FIXTURE actors: poke=0x41800044:{0|0x105|0x10005|0x20005|0x7} poke=0x41900044:{0|0x105|0x10005|0x20005|0x7}
// PON_FIXTURE actors: poke=0x410003C0:{0x3F800000|0|0xBF800000|0x3F800000} poke=0x411003C0:{0x3F800000|0|0x3F800000}
// PON_FIXTURE actors: poke=0x41000178:0x41A00000 poke=0x41100178:0x41B00000
// PON_FIXTURE actors: stub=0x0012A113:{0|1|0x100}
// "group": the script instance as a trigger group with up to three children
// (0x40050000..) whose triggers are 0x40060000, NULL, 0x40060200.
// PON_FIXTURE group: poke=0x40000114:{0|1|2|3} poke=0x40000124:0x40040000
// PON_FIXTURE group: poke=0x40040000:0x40050000 poke=0x40040004:0x40050100 poke=0x40040008:0x40050200
// PON_FIXTURE group: poke=0x40050020:{0x40060000|0} poke=0x40050120:{0|0x40060100} poke=0x40050220:0x40060200
// PON_FIXTURE group: poke=0x40060030:{0|0x200|0x2000000|0x2000200} poke=0x40060130:{0|0x200|0x2000000}
// PON_FIXTURE group: poke=0x40060230:{0|0x200|0x2000000}

// ---- CGameRimExeTrigger ----------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0012A0F5) CGameRimExeTrigger::CGameRimExeTrigger() : CRimExecuteClass("TRIGGER") {
    m_numFunctions = 0x20;
}

// ---- the volume test -------------------------------------------------------------------
// Facing (TRIG_FACING without TRIG_NO_FACING): the actor's forward axis
// against the trigger's direction, at least 0.9 (either sign with
// TRIG_TWO_SIDED). Sphere: the centre within the radius (shrunk by the actor's
// radius, or widened with TRIG_ADD_RADIUS). Box: behind all six planes. One-way
// plane: crossed from behind to the front since the previous position (or
// back, with TRIG_TWO_SIDED), within the four edge planes. NaN comparisons
// fail every test except the facing one, as compiled (comiss / ja / jbe).
// PON_FIXTURE vol: poke=0x40100130:{0x200|0x4001|0x4801|0x4101|0x1|0x11|0x2|0x12|0x4|0x14|0x804|0x814|0x3|0x8}
// PON_FIXTURE vol: poke=0x40000148:{0x3F800000|0|0xBF800000|0x7F800000} poke=0x40000158:{0x3F800000|0|0xBF800000}
// PON_FIXTURE vol: poke=0x40000168:{0x3F800000|0|0xBF800000} poke=0x40100148:{0x3F800000|0|0xBF800000}
// PON_FIXTURE vol: poke=0x4010014C:{0x3F800000|0|0xBF666666} poke=0x40100150:{0xBF800000|0|0x3F7AE148}
// PON_FIXTURE vol: poke=0x400001F0:{0|0x3F800000|0x40A00000|0xC0A00000} poke=0x400001F4:{0|0x3F800000|0xC0400000}
// PON_FIXTURE vol: poke=0x400001F8:{0|0x3F800000|0x40A00000|0xC0A00000} poke=0x40000208:{0|0x3F800000|0xC0A00000}
// PON_FIXTURE vol: poke=0x4000020C:{0|0x3F800000|0xC0A00000} poke=0x40000210:{0|0x40A00000|0xC0A00000}
// PON_FIXTURE vol: poke=0x400002AC:{0x3F800000|0x40000000|0|0x3F99999A}
// PON_FIXTURE vol: poke=0x40100138:{0|0x3F800000|0x3F000000|0xBF800000} poke=0x4010013C:{0|0x3F800000|0xBF800000}
// PON_FIXTURE vol: poke=0x40100140:{0|0x3F800000|0x3F000000} poke=0x40100144:{0|0xBF800000|0x3F800000|0x40000000}
// PON_FIXTURE vol: poke=0x40100154:{0x40A00000|0x41200000|0x3F800000|0x40400000} poke=0x4010015C:0x40500000
// PON_FIXTURE vol: poke=0x40500000:{0|0x3F800000|0xBF800000} poke=0x40500004:{0|0x3F800000}
// PON_FIXTURE vol: poke=0x40500008:{0|0xBF800000} poke=0x4050000C:{0xC1200000|0xC1200000|0x3F800000}
// PON_FIXTURE vol: poke=0x40500010:{0|0x3F800000} poke=0x40500014:{0|0xBF800000} poke=0x40500018:{0|0x3F800000}
// PON_FIXTURE vol: poke=0x4050001C:{0xC1200000|0xC1200000|0x40A00000} poke=0x40500020:{0|0xBF800000}
// PON_FIXTURE vol: poke=0x40500024:{0|0x3F800000} poke=0x40500028:{0|0x3F800000} poke=0x4050002C:{0xC1200000|0}
// PON_FIXTURE vol: poke=0x40500030:{0|0x3F800000} poke=0x40500034:{0|0xBF800000} poke=0x40500038:{0|0x3F800000}
// PON_FIXTURE vol: poke=0x4050003C:{0xC1200000|0xC1200000|0x3F800000} poke=0x40500040:0 poke=0x40500044:0
// PON_FIXTURE vol: poke=0x40500048:{0|0x3F800000} poke=0x4050004C:{0xC1200000|0xC0A00000}
// PON_FIXTURE vol: poke=0x40500050:{0|0x3F800000} poke=0x40500054:0 poke=0x40500058:0 poke=0x4050005C:{0xC1200000|0}
// PON_TEST: args=ptr,ptr ret=bool seeds=1024 use=vol execute=0x0011319D
PON_FUNC(0x0012A113) bool Rim_IsActorInTrigger(RimActor* actorIn, RimTrigVolume* trigger) {
    RimTrigActor* actor = (RimTrigActor*)actorIn;
    if (trigger->flags & TRIG_OFF)
        return false;
    if ((trigger->flags & TRIG_FACING) && !(trigger->flags & TRIG_NO_FACING)) {
        f32 dot = actor->matrix.m[6] * trigger->dir.y + actor->matrix.m[2] * trigger->dir.x -
                  actor->matrix.m[10] * trigger->dir.z;
        if (trigger->flags & TRIG_TWO_SIDED)
            dot = (f32)fabs(dot);
        if (0.9f > dot)
            return false;
    }
    Vec3 p = actor->pos;
    switch (trigger->flags & 0xF) {
    case TRIG_SPHERE: {
        Vec3 d;
        Vec3_SubTo(&d, &p, &trigger->pos);
        f32 distSq = d.z * d.z + d.y * d.y + d.x * d.x;
        f32 r;
        if (trigger->flags & TRIG_ADD_RADIUS)
            r = actor->radius + trigger->radius;
        else
            r = trigger->radius - actor->radius;
        return r * r > distSq;
    }
    case TRIG_BOX: {
        f32 r;
        if (trigger->flags & TRIG_ADD_RADIUS)
            r = actor->radius;
        else
            r = 0.0f - actor->radius;
        Plane* plane = trigger->planes;
        for (s32 i = 6; i > 0; i--, plane++) {
            if (plane->n.z * p.z + plane->n.y * p.y + plane->n.x * p.x + plane->d > r)
                return false;
        }
        return true;
    }
    case TRIG_PLANE: {
        f32 r;
        if (trigger->flags & TRIG_ADD_RADIUS)
            r = actor->radius;
        else
            r = 0.0f;
        const Vec3& n = trigger->pos;
        if (n.z * p.z + n.y * p.y + n.x * p.x + trigger->d > r) {
            f32 prev = n.z * actor->prevPos.z + n.y * actor->prevPos.y + n.x * actor->prevPos.x + trigger->d;
            if (!(r > prev))
                return false;
        } else {
            if (!(trigger->flags & TRIG_TWO_SIDED))
                return false;
            f32 prev = n.z * actor->prevPos.z + n.y * actor->prevPos.y + n.x * actor->prevPos.x + trigger->d;
            if (!(prev > r))
                return false;
        }
        Plane* edge = trigger->planes;
        for (s32 i = 4; i > 0; i--, edge++) {
            if (edge->n.z * p.z + edge->n.y * p.y + edge->n.x * p.x + edge->d > r)
                return false;
        }
        return true;
    }
    }
    return false;
}

// ---- command handlers ------------------------------------------------------------------
// 0x0A: clear "_TRIGrimflagged" on every child trigger of the script's group.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=group
PON_FUNC(0x0012A3FB) bool RimTrig_ClearRimFlagGroup(RimContext* ctx, void*, RimCommand*, RimParam*) {
    s32 count = ctx->numChildren;
    if (count == 0) {
        RimTrace("RIM ClearRimFlagGroup: trigger group %s doesn't have any children\n", ctx);
    } else {
        for (s32 i = 0; i < count; i++) {
            RimGroupChild* child = ctx->children[i];
            RimTrigVolume* trigger = (RimTrigVolume*)child->trigger;
            if (trigger == NULL)
                RimTrace("RIM ClearRimFlagGroup: trigger %s not found!\n", child);
            else
                trigger->flags &= ~TRIG_RIMFLAGGED;
        }
        RimLog_0012B5F2("ClearRimFlagGroup executed!\n");
    }
    return true;
}

// 0x06: whether the actor params[0] is in one of the group's active child
// triggers that is not "_TRIGrimflagged" yet; the first one found gets the
// flag.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=256 use=group use=cmd stub=0x00118B0A:{0|0x41000000|0x41000000}
// PON_TEST: poke=0x40400004:int stub=0x0012A113:{0|1|0x100|0}
PON_FUNC(0x0012A455) bool RimTrig_TriggerTouchedGroup(RimContext* ctx, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor == NULL) {
        RimTrace("RIM TriggerTouchedGroup: actor not found!\n");
        return true;
    }
    s32 count = ctx->numChildren;
    if (count == 0) {
        RimTrace("RIM TriggerTouchedGroup: trigger group %s doesn't have any children\n", ctx);
        return true;
    }
    for (s32 i = 0; i < count; i++) {
        RimGroupChild* child = ctx->children[i];
        RimTrigVolume* trigger = (RimTrigVolume*)child->trigger;
        if (trigger == NULL) {
            RimTrace("RIM TriggerTouchedGroup: trigger %s not found!\n", child);
        } else if (!(trigger->flags & TRIG_OFF)) {
            result->i = (u8)Rim_IsActorInTrigger(actor, trigger);
            if (result->i != 0) {
                trigger->flags |= TRIG_RIMFLAGGED;
                RimLog_0012B5F2("_TRIGrimflagged was assigned to %s (%x)\n", trigger, trigger->handle);
                return true;
            }
        }
    }
    return true;
}

// 0x01: whether the script's actor is in the trigger params[1].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=trig stub=0x00118B0A:{0|0x41000000|0x41000000}
// PON_TEST: poke=0x40400004:int poke=0x4040000C:int stub=0x0012A113:{0|1|0x100}
PON_FUNC(0x0012A50C) bool RimTrig_TriggerTouched(RimContext* ctx, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(ctx->actorHandle, 0, 0);
    if (actor == NULL) {
        RimLog_0012B5F2("RIM TriggerTouched: actor not found! \n");
    } else {
        RimTrigVolume* trigger = Trig_Find(cmd->params[1].i);
        if (trigger == NULL)
            RimLog_0012B5F2("RIM TriggerTouched: trigger not found!\n");
        else
            result->i = (u8)Rim_IsActorInTrigger(actor, trigger);
    }
    return true;
}

// 0x1F: whether the script's trigger has been touched (TRIG_TOUCHED).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=trig poke=0x40700030:{0|0x8000000|0xF7FFFFFF|0x8000200}
PON_FUNC(0x0012A570) bool RimTrig_TriggerTouchedFlag(RimContext* ctx, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimTrigVolume* trigger = Trig_Find(ctx->actorHandle);
    if (trigger == NULL)
        RimLog_0012B5F2("RIM TriggerTouched: trigger not found!\n");
    else if (trigger->flags & TRIG_TOUCHED)
        result->i = 1;
    return true;
}

// 0x16: whether an actor of class type params[0] is in the trigger params[1].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=256 use=trig use=actors poke=0x40400004:{5|6|7}
// PON_TEST: poke=0x4040000C:int
PON_FUNC(0x0012A5AF) bool RimTrig_IsActortypeInTrigger(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    s32 type = cmd->params[0].i;
    s32 handle = cmd->params[1].i;
    RimTrigVolume* trigger = Trig_Find(handle);
    if (trigger == NULL) {
        RimLogQuiet_0012B661("IsActortypeInTrigger: Unable to find trigger for handle %x \n", handle);
        return false;
    }
    for (RimActor* actor = (RimActor*)g_gamePointers->m_14C; actor != NULL; actor = actor->next) {
        if (actor->m_class->type == type && Rim_IsActorInTrigger(actor, trigger)) {
            result->i = 1;
            return true;
        }
    }
    return true;
}

// 0x02: number of living actors in the script's trigger whose AI is of
// faction params[0]... (agent +0x98 == params[1]), of squad params[2] (when
// >= 0) and, when params[3] has its low byte and one of bits 16-23 set, of
// character type params[3] (whole or low byte).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=512 use=trig use=actors poke=0x4040000C:{1|2}
// PON_TEST: poke=0x40400014:{-1|0|3|4} poke=0x4040001C:{0|5|0x105|0x10005|0x20005|0x10000|0x10007}
PON_FUNC(0x0012A62C) bool RimTrig_GetActorsInTrigger(RimContext* ctx, void*, RimCommand* cmd, RimParam* result) {
    result->type = 1;
    result->i = 0;
    RimTrigVolume* trigger = Trig_Find(ctx->actorHandle);
    if (trigger == NULL) {
        RimLogQuiet_0012B661("GetActorsInTrigger: Unable to find trigger for handle %x \n", ctx->actorHandle);
        return false;
    }
    RimParam* params = cmd->params;
    s32 faction = params[1].i;
    s32 charType = params[3].i;
    s32 count = 0;
    s32 squad = params[2].i;
    u8 testType = 0;
    if ((u8)charType != 0 && (charType & 0xFF0000) != 0)
        testType = 1;
    for (RimActor* actor = (RimActor*)g_gamePointers->m_14C; actor != NULL; actor = actor->next) {
        if (actor->brain == NULL)
            continue;
        RimAIAgent* agent = actor->brain->agent;
        if (agent == NULL || agent->m_98 != faction)
            continue;
        if (squad >= 0 && (agent->squad == NULL || agent->squad->number != squad))
            continue;
        if (testType && charType != 0) {
            s32 t = actor->m_class->charType;
            if (t != charType && (t & 0xFF) != charType)
                continue;
        }
        if (actor->health > 0.0f && Rim_IsActorInTrigger(actor, trigger))
            count++;
    }
    result->i = count;
    return true;
}

// 0x03: activate (params[0] != 0) or deactivate the script's trigger.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=trig poke=0x40400004:{0|1|0x100} poke=0x40700030:int
PON_FUNC(0x0012A733) bool RimTrig_MakeActive(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimTrigVolume* trigger = Trig_Find(ctx->actorHandle);
    if (trigger == NULL) {
        RimLogQuiet_0012B661("Rim command MakeActive: Unable to find trigger for handle %x\n", ctx->actorHandle);
        return false;
    }
    if (cmd->params[0].i != 0)
        trigger->flags &= ~TRIG_OFF;
    else
        trigger->flags |= TRIG_OFF;
    return true;
}

// 0x04: hurt every living AI actor in the script's trigger by params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=256 use=trig use=actors poke=0x40400004:int
PON_FUNC(0x0012A776) bool RimTrig_HurtAllInTrigger(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimTrigVolume* trigger = Trig_Find(ctx->actorHandle);
    if (trigger == NULL) {
        RimLog_0012B5F2("Rim command HurtAllInTrigger: Unable to find trigger for handle %x\n", ctx->actorHandle);
        return false;
    }
    for (RimActor* actor = (RimActor*)g_gamePointers->m_14C; actor != NULL; actor = actor->next) {
        if (actor->brain != NULL && actor->brain->agent != NULL && actor->health > 0.0f &&
            Rim_IsActorInTrigger(actor, trigger)) {
            s32 amount = cmd->params[0].i;
            Actor_Hurt_000B65AB(g_hurtType_002D0668, actor->ai, &amount);
        }
    }
    return true;
}

// 0x07: physics impulse (params[0], params[1]; flags params[2]-[4]) at the
// script trigger's centre, strengths 100, no actor (gameRimExeBgObj.cpp's
// command 0x1F passes (x, x, x) instead).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=trig poke=0x40400004:float poke=0x4040000C:float
// PON_TEST: poke=0x40400014:{0|1|0x100} poke=0x4040001C:{0|1} poke=0x40400024:{0|1|2}
// PON_TEST: poke=0x40700038:float poke=0x4070003C:float poke=0x40700040:float poke=0x002EEC54:0x40900000
PON_FUNC(0x0012A814) bool RimTrig_ActorImpulse(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimTrigVolume* trigger = Trig_Find(ctx->actorHandle);
    if (trigger == NULL) {
        RimLog_0012B5F2("Rim command ActorImpulse: Unable to find trigger for handle %x \n", ctx->actorHandle);
        return false;
    }
    RimParam* params = cmd->params;
    f32 a = params[0].f;
    f32 b = params[1].f;
    bool flag2 = params[2].i != 0;
    bool flag3 = cmd->params[3].i != 0;
    bool flag4 = cmd->params[4].i != 0;
    Physics_ActorImpulse_0008CBAB(g_gamePointers, NULL, a, b, trigger->pos, (s32)b, flag2, b, 100.0f, 100.0f, flag3,
                                  flag4);
    return true;
}

// 0x08: background impulse (params[0..2]) at the script trigger's centre.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=trig poke=0x40400004:float poke=0x4040000C:float
// PON_TEST: poke=0x40400014:float poke=0x002EEC54:0x40900000
PON_FUNC(0x0012A8F1) bool RimTrig_BGImpulse(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimTrigVolume* trigger = Trig_Find(ctx->actorHandle);
    if (trigger == NULL) {
        RimLog_0012B5F2("Rim command BGImpulse: Unable to find trigger for handle %x \n", ctx->actorHandle);
        return false;
    }
    RimParam* params = cmd->params;
    Vec3 pos = trigger->pos;
    Physics_BGImpulse_000C3740(g_gamePointers, NULL, params[0].f, params[1].f, &pos, params[2].f, 0, 0, 0);
    return true;
}

// 0x0C: set (params[0] != 0) or clear the script trigger's streamer flag.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=trig poke=0x40400004:{0|1|0x100} poke=0x40700030:int
PON_FUNC(0x0012A976) bool RimTrig_SetStreamerFlag(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimTrigVolume* trigger = Trig_Find(ctx->actorHandle);
    if (trigger == NULL) {
        RimLog_0012B5F2("Rim command SetStreamerFlag: Unable to find trigger for handle %x \n", ctx->actorHandle);
        return false;
    }
    if (cmd->params[0].i != 0)
        trigger->flags |= TRIG_STREAMER;
    else
        trigger->flags &= ~TRIG_STREAMER;
    return true;
}

// 0x09: OpenDoor, only a warning.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool
PON_FUNC(0x0012A9B9) bool RimTrig_OpenDoor(RimContext*, void*, RimCommand*, RimParam*) {
    RimLog_0012B5F2("Rim command OpenDoor is non-functional. You shouldn't be using this.");
    return true;
}

// 0x0D: whether the sphere trigger params[0] lies in the trigger params[1]
// (a sphere: centre distance within the radius difference, or sum with
// TRIG_ADD_RADIUS; a box: behind all six planes, x87 plane distances).
// The sphere inputs include b - a = (4096, 1, 1.5) with radius 4096.0005 - 0:
// its squared distance is 2^24 + 4 summed in the original's order (z, y, x)
// and 2^24 + 2 in the order (x, y, z), against r^2 = 2^24 + 4.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=4096 use=cmd poke=0x40400004:int poke=0x4040000C:int
// PON_TEST: stub=0x00118C5F:{0|0x40700000|0x40800000|0x40800000|0x40700000|0x40700000|0x40800000}
// PON_TEST: poke=0x40700030:{0|1|0x11|1} poke=0x40800030:{0|1|2|3|1}
// PON_TEST: poke=0x40700038:{0|0|0|0x3F800000} poke=0x4070003C:0 poke=0x40700040:0
// PON_TEST: poke=0x40700054:{0|0|0x3F800000|0x7FC00000}
// PON_TEST: poke=0x40800038:{0x45800000|0x45800000|0x3F800000|0x40400000} poke=0x4080003C:{0x3F800000|0x3F800000|0}
// PON_TEST: poke=0x40800040:{0x3FC00000|0x3FC00000|0x40000000|0}
// PON_TEST: poke=0x40800054:{0x45800001|0x45800001|0x40800000|0x40400000}
// PON_TEST: poke=0x4080005C:0x40500000 execute=0x00023EAD
// PON_TEST: poke=0x40500000:{0|0x3F800000} poke=0x40500004:{0|0xBF800000} poke=0x40500008:0
// PON_TEST: poke=0x4050000C:{0xC1200000|0xC1200000|0x3F800000} poke=0x40500010:0 poke=0x40500014:{0|0x3F800000}
// PON_TEST: poke=0x40500018:0 poke=0x4050001C:{0xC1200000|0xC1200000|0x40000000} poke=0x40500020:{0|0x3F800000}
// PON_TEST: poke=0x40500024:0 poke=0x40500028:0 poke=0x4050002C:{0xC1200000|0xBF800000} poke=0x40500030:0
// PON_TEST: poke=0x40500034:0 poke=0x40500038:{0|0x3F800000} poke=0x4050003C:{0xC1200000|0x7FC00000}
// PON_TEST: poke=0x40500040:0 poke=0x40500044:0 poke=0x40500048:0 poke=0x4050004C:0xC1200000
// PON_TEST: poke=0x40500050:0 poke=0x40500054:0 poke=0x40500058:0 poke=0x4050005C:0xC1200000
PON_FUNC(0x0012A9C7) bool RimTrig_IsTriggerInTrigger(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimParam* params = cmd->params;
    s32 handleB = params[1].i;
    RimTrigVolume* a = Trig_Find(params[0].i);
    RimTrigVolume* b = Trig_Find(handleB);
    if (a == NULL || b == NULL || !(a->flags & TRIG_SPHERE))
        return true;
    if (b->flags & TRIG_SPHERE) {
        f32 dy = b->pos.y - a->pos.y;
        f32 dx = b->pos.x - a->pos.x;
        f32 dz = b->pos.z - a->pos.z;
        f32 distSq = dz * dz + dy * dy + dx * dx;
        f32 r;
        if (a->flags & TRIG_ADD_RADIUS)
            r = b->radius + a->radius;
        else
            r = b->radius - a->radius;
        if (!(r * r > distSq))
            return true;
    } else {
        if (!(b->flags & TRIG_BOX))
            return true;
        f32 r;
        if (a->flags & TRIG_ADD_RADIUS)
            r = a->radius;
        else
            r = 0.0f - a->radius;
        Plane* plane = b->planes;
        for (s32 i = 6; i > 0; i--, plane++) {
            if (Plane_Distance_00023EAD(&a->pos, plane) > (x87)r)
                return true;
        }
    }
    result->i = 1;
    return true;
}

// 0x0F: whether the script's trigger is on (TRIG_OFF clear).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=trig poke=0x40700030:{0|0x200|0xFFFFFDFF|0xFFFFFFFF}
PON_FUNC(0x0012AAD0) bool RimTrig_IsTriggerOn(RimContext* ctx, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimTrigVolume* trigger = Trig_Find(ctx->actorHandle);
    if (trigger == NULL)
        RimLogQuiet_0012B661("IsTriggerOn: Unable to find trigger for handle %x \n", ctx->actorHandle);
    else
        result->i = !(trigger->flags & TRIG_OFF);
    return true;
}

// 0x10: whether the trigger params[0] is on.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=trig poke=0x40700030:{0|0x200|0xFFFFFDFF|0xFFFFFFFF}
// PON_TEST: poke=0x40400004:int
PON_FUNC(0x0012AB17) bool RimTrig_IsTriggerOnItemless(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimTrigVolume* trigger = Trig_Find(cmd->params[0].i);
    if (trigger == NULL)
        RimLogQuiet_0012B661("IsTriggerOnItemless: Unable to find trigger for handle %x \n", cmd->params[0].i);
    else
        result->i = !(trigger->flags & TRIG_OFF);
    return true;
}

// 0x11: number of living AI actors of faction params[1] (agent +0x98) in the
// script's trigger (logs GetActorsInTrigger's message).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=256 use=trig use=actors poke=0x4040000C:{1|2}
PON_FUNC(0x0012AB64) bool RimTrig_GetFactionInTrigger(RimContext* ctx, void*, RimCommand* cmd, RimParam* result) {
    result->type = 1;
    result->i = 0;
    RimTrigVolume* trigger = Trig_Find(ctx->actorHandle);
    if (trigger == NULL) {
        RimLogQuiet_0012B661("GetActorsInTrigger: Unable to find trigger for handle %x \n", ctx->actorHandle);
        return false;
    }
    s32 count = 0;
    s32 faction = cmd->params[1].i;
    for (RimActor* actor = (RimActor*)g_gamePointers->m_14C; actor != NULL; actor = actor->next) {
        if (actor->brain == NULL)
            continue;
        RimAIAgent* agent = actor->brain->agent;
        if (agent != NULL && agent->m_98 == faction && actor->health > 0.0f && Rim_IsActorInTrigger(actor, trigger))
            count++;
    }
    result->i = count;
    return true;
}

// 0x12: a 3D ripple (viewport effects +0xBC, as RIM GLOBAL's
// "Ripple3DBRPAxis") at the script trigger with params[0..3]; its size is the
// radius, or for a box the plane-pair extents fabs(d4 + d2) (x) and fabs(d5 +
// d3) (z), the larger of either with fabs(d1 + d0) (y). A linked trigger
// (TRIG_LINKED with m_60) passes its background object's matrix and does
// nothing without one. Logs GetActorsInTrigger's message.
// PON_FIXTURE ripple: use=trig poke=0x002EEC5C:0x40880000 poke=0x408804BC:0x40890000
// PON_FIXTURE ripple: poke=0x40700030:{0|2|0x20|0x22|0x20} poke=0x40700060:{0|1} poke=0x40700084:{0|0x40720000}
// PON_FIXTURE ripple: poke=0x40720000:{0|0x40730000} poke=0x40700054:float poke=0x4070005C:0x40500000
// PON_FIXTURE ripple: poke=0x4050000C:{0x3F800000|0xC0000000|0x40400000} poke=0x4050001C:{0x3F800000|0x40A00000}
// PON_FIXTURE ripple: poke=0x4050002C:{0xBF800000|0x40000000} poke=0x4050003C:{0x3F800000|0xC0800000}
// PON_FIXTURE ripple: poke=0x4050004C:{0x40800000|0x3F800000} poke=0x4050005C:{0x40000000|0xC1000000}
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=512 use=ripple poke=0x40400004:float poke=0x4040000C:float
// PON_TEST: poke=0x40400014:float poke=0x4040001C:float poke=0x40700038:float poke=0x4070003C:float
// PON_TEST: poke=0x40700040:float
PON_FUNC(0x0012AC0C) bool RimTrig_Ripple(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimTrigVolume* trigger = Trig_Find(ctx->actorHandle);
    if (trigger == NULL) {
        RimLogQuiet_0012B661("GetActorsInTrigger: Unable to find trigger for handle %x \n", ctx->actorHandle);
        return false;
    }
    f32 sizeA;
    f32 sizeB;
    if (trigger->flags & TRIG_BOX) {
        sizeA = (f32)fabs((double)trigger->planes[4].d + trigger->planes[2].d);
        sizeB = (f32)fabs((double)trigger->planes[5].d + trigger->planes[3].d);
        f32 sizeY = (f32)fabs((double)trigger->planes[1].d + trigger->planes[0].d);
        if ((x87)sizeY > (x87)sizeA)
            sizeA = sizeY;
        else if (sizeY > sizeB)
            sizeB = sizeY;
    } else {
        sizeB = trigger->radius;
        sizeA = sizeB;
    }
    RimParam* params = cmd->params;
    f32 p0 = params[0].f;
    f32 p1 = params[1].f;
    f32 p2 = params[2].f;
    f32 p3 = params[3].f;
    Vec3 pos = trigger->pos;
    const Mat4* m;
    if ((trigger->flags & TRIG_LINKED) && trigger->m_60 != 0) {
        if (trigger->link == NULL || *trigger->link == NULL)
            return true;
        m = (const Mat4*)*trigger->link;
    } else {
        m = NULL;
    }
    Trig_Effects()->ripple.Fn_000AAF4E(&pos, m, sizeA, sizeB, p0, p1, p2, p3);
    return true;
}

// 0x13: a heat haze mask on the script's trigger (params[0], params[1],
// params[2] int, params[3]; the effect id params[5], or the ribbon definition
// params[4] when >= 0, as RIM AI command 0xE6).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=trig poke=0x002EEC5C:0x40880000 poke=0x408804BC:0x40890000
// PON_TEST: poke=0x40400004:float poke=0x4040000C:float poke=0x40400014:int poke=0x4040001C:float
// PON_TEST: poke=0x40400024:{-1|0|5} poke=0x4040002C:int poke=0x40700038:float poke=0x4070003C:float
// PON_TEST: poke=0x40700040:float
PON_FUNC(0x0012AD97) bool RimTrig_HeatHazeMask(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimTrigVolume* trigger = Trig_Find(ctx->actorHandle);
    if (trigger == NULL) {
        RimLogQuiet_0012B661("HeatHazeMask: Unable to find trigger for handle %x \n", ctx->actorHandle);
        return false;
    }
    RimParam* params = cmd->params;
    f32 p0 = params[0].f;
    s32 ribbon = params[4].i;
    s32 p2 = params[2].i;
    f32 p1 = params[1].f;
    f32 p3 = params[3].f;
    s32 effect = params[5].i;
    if (ribbon >= 0)
        effect = Fn_0012D3C4(ribbon);
    Trig_Effects()->heatHaze.Add_000AB265(trigger, trigger->pos, p0, p1, p2, p3, effect);
    return true;
}

// 0x17: remove the script trigger's heat haze mask (logs HeatHazeMask's
// message).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=trig poke=0x002EEC5C:0x40880000 poke=0x408804BC:0x40890000
PON_FUNC(0x0012AE57) bool RimTrig_RemoveHeatHazeMask(RimContext* ctx, void*, RimCommand*, RimParam*) {
    RimTrigVolume* trigger = Trig_Find(ctx->actorHandle);
    if (trigger == NULL) {
        RimLogQuiet_0012B661("HeatHazeMask: Unable to find trigger for handle %x \n", ctx->actorHandle);
        return false;
    }
    Trig_Effects()->heatHaze.Remove_000AAA03(trigger);
    return true;
}

// 0x14: activate (params[1] != 0) or deactivate the trigger params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=trig poke=0x40400004:int poke=0x4040000C:{0|1|0x100}
// PON_TEST: poke=0x40700030:int
PON_FUNC(0x0012AE9A) bool RimTrig_ToggleTrigger(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimTrigVolume* trigger = Trig_Find(cmd->params[0].i);
    if (trigger == NULL) {
        RimLogQuiet_0012B661("ToggleTrigger: Unable to find trigger for handle %x \n", cmd->params[0].i);
        return false;
    }
    if (cmd->params[1].i != 0)
        trigger->flags &= ~TRIG_OFF;
    else
        trigger->flags |= TRIG_OFF;
    return true;
}

// 0x15: WeatherSystemTrigger, only a warning; fails.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool
PON_FUNC(0x0012AEDF) bool RimTrig_WeatherSystemTrigger(RimContext*, void*, RimCommand*, RimParam*) {
    RimLogQuiet_0012B661("WeatherSystemTrigger: IS NOT TO BE USED, USE WeatherSystem on the Global track instead");
    return false;
}

// 0x18: an anti-gravity space (collision world) on the script's trigger when
// params[0] != 0: half the radius, or for a box half the plane-pair extents
// (x from planes 4/2, y from 1/0, z from 5/3) with the centre raised by half
// the height.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=256 use=trig poke=0x002EEC54:0x40900000
// PON_TEST: poke=0x409001BC:{0|0x40910000|0x40910000} poke=0x40400004:{0|1|1} poke=0x40700030:{0|2|0xFFFFFFFD}
// PON_TEST: poke=0x40700038:float poke=0x4070003C:float poke=0x40700040:float poke=0x40700054:float
// PON_TEST: poke=0x4070005C:0x40500000 poke=0x4050000C:{0x3F800000|0xC0000000|0x40400000}
// PON_TEST: poke=0x4050001C:{0x3F800001|0x40A00000} poke=0x4050002C:{0xBF800000|0x40000000}
// PON_TEST: poke=0x4050003C:{0x3F800000|0xC0800000} poke=0x4050004C:{0x40800000|0x3F800000}
// PON_TEST: poke=0x4050005C:{0x40000000|0xC1000000}
PON_FUNC(0x0012AEED) bool RimTrig_AntiGravityTriggerSpace(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimTrigVolume* trigger = Trig_Find(ctx->actorHandle);
    if (trigger == NULL) {
        RimLog_0012B5F2("Rim command AntiGravityTriggerSpace: Unable to find trigger for handle %x \n",
                        ctx->actorHandle);
        return false;
    }
    if (g_gamePointers->collisionWorld == NULL || cmd->params[0].i == 0)
        return false;
    Vec3 pos = trigger->pos;
    Vec3 half;
    if (trigger->flags & TRIG_BOX) {
        half.x = (f32)(fabs((double)trigger->planes[4].d + trigger->planes[2].d) * 0.5f);
        half.y = (f32)(fabs((double)trigger->planes[1].d + trigger->planes[0].d) * 0.5f);
        half.z = (f32)(fabs((double)trigger->planes[5].d + trigger->planes[3].d) * 0.5f);
        pos.y = (f32)((x87)pos.y + half.y);
    } else {
        f32 h = trigger->radius * 0.5f;
        half.x = h;
        half.y = h;
        half.z = h;
    }
    ((RimTrigCollision*)g_gamePointers->collisionWorld)->AntiGravity_00108BAE(&pos, &half);
    return true;
}

// 0x1B: the flight offset height: the trigger params[0]'s height above
// gamepointers +0x488.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=trig poke=0x40400004:int poke=0x4070003C:float
// PON_TEST: poke=0x002EEC54:0x40900000 poke=0x40900488:float
PON_FUNC(0x0012AFF5) bool RimTrig_SetFlightOffsetFromTrigger(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimTrigVolume* trigger = Trig_Find(cmd->params[0].i);
    if (trigger == NULL) {
        RimLog_0012B5F2("Rim command SetFlightOffsetFromTrigger: Unable to find trigger for handle %x \n",
                        cmd->params[0].i);
        return false;
    }
    RimTrigGamePointers* gp = (RimTrigGamePointers*)g_gamePointers;
    gp->flightOffset.y = trigger->pos.y - gp->m_484.y;
    return true;
}

// 0x1D: trigger params[0]'s value params[1] = params[2].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=trig poke=0x40400004:int poke=0x4040000C:{0|1|2|3}
// PON_TEST: poke=0x40400014:int
PON_FUNC(0x0012B041) bool RimTrig_SetTriggerValue(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimTrigVolume* trigger = Trig_Find(cmd->params[0].i);
    if (trigger == NULL) {
        RimLog_0012B5F2("Rim command SetTriggerValue: Unable to find trigger for handle %x \n", cmd->params[0].i);
        return false;
    }
    trigger->values[cmd->params[1].i] = cmd->params[2].i;
    return true;
}

// 0x1C: trigger params[0]'s value params[1].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=trig poke=0x40400004:int poke=0x4040000C:{0|1|2|3}
// PON_TEST: poke=0x40700020:int poke=0x40700024:int poke=0x40700028:int poke=0x4070002C:int
PON_FUNC(0x0012B080) bool RimTrig_GetTriggerValue(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->i = 0;
    result->type = 1;
    RimTrigVolume* trigger = Trig_Find(cmd->params[0].i);
    if (trigger == NULL) {
        RimLog_0012B5F2("Rim command GetTriggerValue: Unable to find trigger for handle %x \n", cmd->params[0].i);
        return false;
    }
    result->i = trigger->values[cmd->params[1].i];
    return true;
}

// 0x1E: trigger params[0]'s value params[1] += params[2].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=trig poke=0x40400004:int poke=0x4040000C:{0|1|2|3}
// PON_TEST: poke=0x40400014:int poke=0x40700020:int poke=0x40700024:int poke=0x40700028:int
// PON_TEST: poke=0x4070002C:int
PON_FUNC(0x0012B0CF) bool RimTrig_IncrementTriggerValue(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimTrigVolume* trigger = Trig_Find(cmd->params[0].i);
    if (trigger == NULL) {
        RimLog_0012B5F2("Rim command IncrementTriggerValue: Unable to find trigger for handle %x \n",
                        cmd->params[0].i);
        return false;
    }
    trigger->values[cmd->params[1].i] += cmd->params[2].i;
    return true;
}

// 0x19: a detpack explosion (only params[0] == 13) of grenade record params[1]
// in the script's sphere trigger: its sound (focus variant while the player's
// AI is in focus) placed at the centre, ten particle effects (when particles
// are on), the actor impulse and, when that returns non-zero, a shake scaled
// by the result, then the background impulse.
// PON_FIXTURE boom: use=trig poke=0x40700030:{0|1|1|1|0xFFFFFFFF} poke=0x40400004:{13|13|13|12}
// PON_FIXTURE boom: poke=0x4040000C:{0|1|2} poke=0x002EEC54:0x40900000 poke=0x40900144:{0|0x41000000|0x41000000}
// PON_FIXTURE boom: poke=0x41000178:{0|0x41A00000|0x41A00000} poke=0x41A005D4:{0|0x100|0xFFFFFEFF|0x100}
// PON_FIXTURE boom: poke=0x003069D0:0x40C00000 poke=0x40C006B0:int poke=0x40C006B4:int
// PON_FIXTURE boom: poke=0x002EA6D8:0x40D00000 stub=0x000CB7B3:{0|1|1|2}
// PON_FIXTURE boom: poke=0x002EF594:0x40800000 poke=0x408002DC:{0|1} poke=0x002EF3E0:0x7C100000
// PON_FIXTURE boom: poke=0x002EB710:0x40E00000 poke=0x40E00010:int poke=0x40E00014:float poke=0x40E00018:float
// PON_FIXTURE boom: poke=0x40E0001C:float poke=0x40E00020:float poke=0x40E00058:int poke=0x40E0005C:float
// PON_FIXTURE boom: poke=0x40E00060:int poke=0x40E00064:{0|1|0x100} poke=0x40E000A0:int poke=0x40E000E4:int
// PON_FIXTURE boom: poke=0x40E000F0:int poke=0x40E00100:int poke=0x40E00104:float poke=0x40E0011C:float
// PON_FIXTURE boom: poke=0x40E0011C:int poke=0x40E00120:float poke=0x40E00128:float
// PON_FIXTURE boom: poke=0x002EEC5C:0x40880000 poke=0x408804BC:0x40890000
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=512 use=boom poke=0x40700038:float poke=0x4070003C:float
// PON_TEST: poke=0x40700040:float
PON_FUNC(0x0012B110) bool RimTrig_InstantExplosion(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    RimTrigVolume* trigger = Trig_Find(ctx->actorHandle);
    if (trigger == NULL) {
        RimLog_0012B5F2("Rim command InstantExplosion: Unable to find trigger for handle %x \n", ctx->actorHandle);
        return false;
    }
    if (!(trigger->flags & TRIG_SPHERE)) {
        RimLogQuiet_0012B661("Rim command InstantExplosion: Only support for SPHERES baby!!!!!");
        return false;
    }
    RimParam* params = cmd->params;
    s32 kind = params[0].i;
    s32 record = params[1].i;
    Vec3 pos = trigger->pos;
    if (kind != 13) {
        RimLogQuiet_0012B661("Rim command InstantExplosion: Only support for DETPACK baby!!!!!");
        return false;
    }

    bool focus = false;
    RimActor* player = (RimActor*)g_gamePointers->playerActor;
    if (player != NULL && player->ai != NULL && (player->ai->m_flags5D4 & 0x100))
        focus = true;
    s32 handle = -1;
    u16 sound;
    if (focus)
        sound = g_soundIds_003069D0->detpackFocus;
    else
        sound = g_soundIds_003069D0->detpack;
    NP3_EnsureSoundEngine_00022E10();
    if (g_np3_002EA6D8->Play_000CB7B3(sound, 2, NULL, NULL, 0, &handle) == 1) {
        NP3_EnsureSoundEngine_00022E10();
        g_np3_002EA6D8->SetPosition_000CAF7C(handle, 2, pos.x, pos.y, pos.z);
    }

    RimTrigExplosion* stats = &g_grenadeStats_002EB710[record];
    if (g_debugSettings->m_2DC != 0) {
        g_spawnEffect_002EF3E0(stats->effects[0], &pos, 0, 0, 0, 0, 0, 0);
        g_spawnEffect_002EF3E0(stats->effects[1], &pos, 0, 0, 0, 0, 0, 0);
        g_spawnEffect_002EF3E0(stats->effects[2], &pos, 0, 0, 0, 0, 0, 0);
        g_spawnEffect_002EF3E0(stats->effects[3], &pos, 0, 0, 0, 0, 0, 0);
        g_spawnEffect_002EF3E0(stats->effects[4], &pos, 0, 0, 0, 0, 0, 0);
        g_spawnEffect_002EF3E0(stats->effects[5], &pos, 0, 0, 0, 0, 0, 0);
        g_spawnEffect_002EF3E0(stats->effects[6], &pos, 0, 0, 0, 0, 0, 0);
        g_spawnEffect_002EF3E0(stats->effects[7], &pos, 0, 0, 0, 0, 0, 0);
        g_spawnEffect_002EF3E0(stats->effects[8], &pos, 0, 0, 0, 0, 0, 0);
        g_spawnEffect_002EF3E0(stats->effects[9], &pos, 0, 0, 0, 0, 0, 0);
    }
    f32 impulse = Physics_ActorImpulse_0008CBAB(g_gamePointers, NULL, stats->m_14 * 100.0f, (f32)stats->m_10, pos, -1,
                                                false, stats->m_18, stats->m_1C, stats->m_20, false, false);
    if (impulse != 0.0f) {
        Fn_0003A682(stats->m_58, impulse * stats->m_5C, stats->m_60, stats->m_64 != 0, 0);
        f32 shake = impulse * stats->m_5C;
        Trig_Effects()->shake.Fn_000A9FDA(shake * 10.0f, shake * 100.0f, 0.0f, stats->m_60);
    }
    f32 b = (f32)stats->m_10;
    Physics_BGImpulse_000C3740(g_gamePointers, NULL, stats->m_14 * 100.0f, b, &pos, b * 0.16666667f, 0, 0, 0);
    return true;
}

// ---- registration ------------------------------------------------------------------------
// vftable slot 5: registers the handler of every TRIGGER command (ids 1-0x1F
// without 5 and 0x1A; 0x0B and 0x0E get the shared `return true` 0x000A8D8C)
// through the virtual SetFunction.
bool Rim_ReturnTrue_000A8D8C(RimContext*, void*, RimCommand*, RimParam*);
PON_REF(0x000A8D8C, &Rim_ReturnTrue_000A8D8C);
// PON_TEST: conv=thiscall ret=bool poke=0x4F000100:0x002A6B1C
PON_FUNC(0x0012B457) bool CGameRimExeTrigger::RegisterFunctions() {
    SetFunction(0x01, RimTrig_TriggerTouched);
    SetFunction(0x02, RimTrig_GetActorsInTrigger);
    SetFunction(0x03, RimTrig_MakeActive);
    SetFunction(0x04, RimTrig_HurtAllInTrigger);
    SetFunction(0x06, RimTrig_TriggerTouchedGroup);
    SetFunction(0x07, RimTrig_ActorImpulse);
    SetFunction(0x08, RimTrig_BGImpulse);
    SetFunction(0x09, RimTrig_OpenDoor);
    SetFunction(0x0B, Rim_ReturnTrue_000A8D8C);
    SetFunction(0x0A, RimTrig_ClearRimFlagGroup);
    SetFunction(0x0C, RimTrig_SetStreamerFlag);
    SetFunction(0x0D, RimTrig_IsTriggerInTrigger);
    SetFunction(0x0E, Rim_ReturnTrue_000A8D8C);
    SetFunction(0x0F, RimTrig_IsTriggerOn);
    SetFunction(0x10, RimTrig_IsTriggerOnItemless);
    SetFunction(0x11, RimTrig_GetFactionInTrigger);
    SetFunction(0x12, RimTrig_Ripple);
    SetFunction(0x13, RimTrig_HeatHazeMask);
    SetFunction(0x17, RimTrig_RemoveHeatHazeMask);
    SetFunction(0x14, RimTrig_ToggleTrigger);
    SetFunction(0x15, RimTrig_WeatherSystemTrigger);
    SetFunction(0x16, RimTrig_IsActortypeInTrigger);
    SetFunction(0x18, RimTrig_AntiGravityTriggerSpace);
    SetFunction(0x19, RimTrig_InstantExplosion);
    SetFunction(0x1B, RimTrig_SetFlightOffsetFromTrigger);
    SetFunction(0x1D, RimTrig_SetTriggerValue);
    SetFunction(0x1C, RimTrig_GetTriggerValue);
    SetFunction(0x1E, RimTrig_IncrementTriggerValue);
    SetFunction(0x1F, RimTrig_TriggerTouchedFlag);
    return true;
}
