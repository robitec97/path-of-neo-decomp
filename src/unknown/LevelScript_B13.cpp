// LevelScript_B13.cpp - the scripts of beat 13 ("Beat 13 Levels": 17.1
// B13_Street, 17.2 B13_Canyon, 17.4 B13_Sky, 17.5 B13_Mega_Smith; the flying
// levels 17.2/17.4/17.5 run a CFlightCam along a path), 0x00017DC0-0x00018762.
// See LevelScript_B1.cpp for the file split and LevelScript.h for the views.
//
// Evidence: this translation unit's .rdata opens with the per-TU FLT_EPSILON /
// FLT_MAX / pi triple (0x0027ECE8) followed by its constants (-180, 360, 180,
// 0.01, 10000, 1.1, 90, 1e7, 20, 450000, 35, 4779, 9197, 6241, 5365); the
// first function using them is 0x00017DEF. 0x00017DC0 (Vec3_DistanceSq, an
// inline helper emitted out of line, also called by gameRimExeAI.cpp and later
// level scripts) is first called from here (0x00017E9E).
#include "unknown/LevelScript.h"

// ---- helpers ------------------------------------------------------------------------------
// |a - b|^2 on the x87 stack, unrounded: (dx*dx + dy*dy) + dz*dz.
// PON_TEST: args=ptr,ptr ret=double seeds=96
// PON_TEST: poke=0x40000100:{0x3F800000|0x40400000|0xC2C80000|0x447A0123|0x7F800000} poke=0x40000104:{0|0x3DCCCCCD|0x4479C000}
// PON_TEST: poke=0x40000108:{0xBF800000|0x42F60000|0x3A83126F} poke=0x40100100:{0x3F800000|0x40A00000|0xC47A0000}
// PON_TEST: poke=0x40100104:{0|0x3DCCCCCE|0xC2000000} poke=0x40100108:{0xBF800000|0x3F000000|0x461C4000}
PON_FUNC(0x00017DC0) x87 Vec3_DistanceSq_00017DC0(const Vec3* a, const Vec3* b) {
    x87 dx = (x87)a->x - b->x;
    x87 dy = (x87)a->y - b->y;
    x87 dz = (x87)a->z - b->z;
    return dx * dx + dy * dy + dz * dz;
}

// Wraps an angle in degrees into [-180, 180].
// PON_TEST: args=float ret=float seeds=96
// PON_TEST: args={0x43340000|0x43340001|0xC3340001|0x44E10000|0xC4E10000|0x7FC00000|0x3F800000|0x45A00000}
PON_FUNC(0x00017DEF) f32 B13_WrapDegrees(f32 a) {
    if (a > 180.0f) {
        do
            a -= 360.0f;
        while (a > 180.0f);
    }
    if (-180.0f > a) {
        do
            a += 360.0f;
        while (-180.0f > a);
    }
    return a;
}

// Sets the viewport's clip planes; invalid values (negative, or far <= near)
// fall back to 0.01 / 10000.
// PON_TEST: args=float,float ret=void poke=0x002EEC5C:0x40800000
// PON_TEST: args={0xBF800000|0|0x41200000|0x48DBBA00|0x7FC00000},{0x48DBBA00|0x41200000|0xBF800000|0|0x7FC00000}
PON_FUNC(0x00017E3F) void B13_SetClipPlanes(f32 nearClip, f32 farClip) {
    if (farClip >= 0.0f && farClip > nearClip)
        g_lsViewport_002EEC5C->farClip = farClip;
    else
        g_lsViewport_002EEC5C->farClip = 10000.0f;
    if (nearClip >= 0.0f && farClip > nearClip)
        g_lsViewport_002EEC5C->nearClip = nearClip;
    else
        g_lsViewport_002EEC5C->nearClip = 0.01f;
}

// Moves the actor to the trigger of its zone nearest to `from` among those
// flagged 0x2000 (and not 0x200) other than trigger `exclude`, resets its
// movement state and returns that trigger's handle (`exclude` without an
// actor). Original bugs: the "found" test and the heading use the loop's end
// pointer (one past the zone's last trigger) instead of the found trigger, so
// the actor faces along the following trigger's direction; with no candidate
// it reads the handle at address 0x34.
// PON_FIXTURE tele: poke=0x400002A0:0x40800000 poke=0x40800034:{3|3|3|2|0} poke=0x4080006C:{0x40900000|0x40900000|0x40900000|0}
// PON_FIXTURE tele: poke=0x40900030:{0x2000|0x2000|0x2200|0x2000} poke=0x40900034:{5|7|5}
// PON_FIXTURE tele: poke=0x40900038:{0x41200000|0x41A00000|0xC1200000|0x41200000|0x41200000} poke=0x4090003C:0 poke=0x40900040:{0|0x3F800000|0|0|0}
// PON_FIXTURE tele: poke=0x409000B8:{0x2000|0x2000|0x1000} poke=0x409000BC:{6|5} poke=0x409000C0:{0x40A00000|0x41F00000|0x41200000|0x41200000|0x41200000}
// PON_FIXTURE tele: poke=0x409000C4:{0x3F800000|0|0|0} poke=0x409000C8:{0|0x40000000|0x3089705F|0x3089705F|0x3089705F}
// PON_FIXTURE tele: poke=0x40900140:{0x2000|0x2000|0} poke=0x40900144:{8|5} poke=0x40900148:{0x40A00001|0x42C80000}
// PON_FIXTURE tele: poke=0x4090014C:0x3F800000 poke=0x40900150:{0|0xC0000000}
// PON_FIXTURE tele: poke=0x40900158:{0x3F800000|0xBF800000|0x3F000000} poke=0x4090015C:0 poke=0x40900160:{0x3F800000|0|0xBF3504F3}
// PON_FIXTURE tele: poke=0x409001E0:{0x3F800000|0xBF800000|0x3F000000} poke=0x409001E4:0 poke=0x409001E8:{0x3F800000|0|0xBF3504F3}
// PON_FIXTURE tele: poke=0x40100100:{0x40A00000|0x40A00000|0x40A00000|0x41100000} poke=0x40100104:0 poke=0x40100108:{0x3F800000|0x3F800000|0x3F800000|0}
// PON_FIXTURE tele: poke=0x40000278:{0x40B00000|0x40B00000|0} poke=0x40B002E8:{0x3F800000|0x42C80000|0x4CBEBC20} poke=0x400001D0:{0x3F800001|0xCCBEBC20|0x40400000}
// PON_TEST: args={0x40000100|0x40000100|0x40000100|0},0x40100100,{0|5|6|8} ret=int seeds=400 use=tele
// PON_TEST: execute=0x00017DC0,0x00113018,0x00112C99,0x00017DEF stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x00017E9E) s32 B13_TeleportToTrigger(LsActor* actor, const Vec3* from, s32 exclude) {
    if (actor == NULL)
        return exclude;
    LsTrigger* best = NULL;
    f32 bestDistance = 1e7f;
    LsZone* zone = actor->zone;
    LsTrigger* t = zone->triggers;
    if (zone->numTriggers > 0) {
        s32 n = zone->numTriggers;
        do {
            if ((t->m_flags31 & 0x20) && !(t->m_flags31 & 2) && t->handle != exclude) {
                x87 d = Vec3_DistanceSq_00017DC0(from, &t->pos);
                f32 rounded = (f32)d;
                if ((x87)bestDistance > d) {
                    bestDistance = rounded;
                    best = t;
                }
            }
            t++;
        } while (--n);
    }
    if (t == NULL)
        return exclude;
    Actor_SetPosition_000AC5DF(actor, &best->pos, 1, 1, 1);
    Vec3 dir;
    dir.x = t->dir.x;
    dir.y = t->dir.y;
    dir.z = t->dir.z;
    Vec2 xz = dir.XZ();
    Actor_SetHeading_000ACA6C(actor, B13_WrapDegrees((f32)(-xz.HeadingDegrees() - 90.0f)), 1, 1);
    actor->m_108 = actor->pos;
    actor->m_0D8 = actor->pos;
    actor->m_0F0 = actor->pos;
    actor->ai->Fn_0006FA41();
    actor->ai->m_208.x = 0.0f;
    actor->ai->m_208.y = 0.0f;
    actor->ai->m_208.z = 0.0f;
    if (actor->ai != NULL) {
        actor->m_0F0.y = actor->ai->m_2E8 + actor->m_0F0.y + 1.1f;
        actor->m_0FC = actor->m_0F0;
    }
    if (actor->IsPlayer_000AF083())
        FollowCamera_SetFlagEF();
    return best->handle;
}

// ---- Street (17.1) -------------------------------------------------------------------------
// The level condition: any id but 1 moves the player and actor 1 to the
// flagged triggers nearest to the positions saved in CScriptObjects slots 0
// and 1 (actor 1 avoiding the player's trigger) and returns true.
// PON_TEST: args=ptr,ptr,{0|1|2|5} ret=bool poke=0x002EEC54:0x40800000 stub=0x00017E9E:{3|7}
PON_FUNC(0x00018082) u8 B13_Street_Condition(LsGame*, LsActor*, s32 id) {
    if (id == 1)
        return 0;
    s32 trigger = B13_TeleportToTrigger(g_lsGame_002EEC54->player, CScriptObjects::GetInstance()->GetActorPos(0), 0);
    B13_TeleportToTrigger(Actor_FindById_000AF41E(1), CScriptObjects::GetInstance()->GetActorPos(1), trigger);
    return 1;
}

// ---- flying levels ---------------------------------------------------------------------------
PON_DATA(0x002EA5E4) LsFlightCam* s_b13CanyonCam;
PON_DATA(0x002EA5EC) LsFlightCam* s_b13SkyCam;
PON_DATA(0x002EA5F0) u32 s_b13SkySpeedSteps;     // bits 0-2: the path speed changes done
PON_DATA(0x002EA5F4) LsFlightCam* s_b13MegaSmithCam;
// The player's last AI +0x264 per level (-1 initially; hypothesis: flight speed).
PON_DATA(0x002CD708) f32 s_b13CanyonLast = -1.0f;
PON_DATA(0x002CD70C) f32 s_b13SkyLast = -1.0f;
PON_DATA(0x002CD710) f32 s_b13MegaSmithLast = -1.0f;

// PON_FIXTURE cam: poke=0x002EEC5C:0x40800000 poke=0x408002AC:0x40900000 poke=0x002EEC54:0x40A00000
// PON_FIXTURE cam: stub=0x00054C97:{0x40B00000|0x40B00010}

// Canyon (17.2): far clip planes, resource 0x34, the flight camera on path 8
// at speed 100, not looping.
// PON_TEST: args=ptr,ptr,ptr ret=int use=cam
PON_FUNC(0x000180D4) int B13_Canyon_Setup(LsGame*, LsActor*, LsState*) {
    B13_SetClipPlanes(-1.0f, 450000.0f);
    Script_LoadResource_0002BEE1(0x34);
    s_b13CanyonCam = g_lsViewport_002EEC5C->blender->FindCamera(10, true, 20.0f);
    s_b13CanyonCam->Start(8, 0.0f);
    s_b13CanyonCam->SetSpeed(100, 0);
    s_b13CanyonCam->loop = 0;
    return 0;
}

// The player of a flying level: an action (0x2B7D) while +0x94 is 0, a call
// with 35 while its AI's +0x264 and +0x294 are 0, and remembers +0x264.
// PON_FIXTURE flyer: poke=0x40100194:{0|1} poke=0x40100278:0x40800000
// PON_FIXTURE flyer: poke=0x40800264:{0|0|0x80000000|0x3F800000|0x7FC00000} poke=0x40800294:{0|0x3F800000|0x7FC00000}
// PON_TEST: args=ptr,ptr,ptr ret=int use=flyer
PON_FUNC(0x00018147) int B13_Canyon_UpdatePlayer(LsGame*, LsActor* actor, LsState*) {
    if (actor->m_094 == 0)
        Actor_Fn_000AC56D(actor, 0x2B7D, 1);
    LsActorAI* ai = actor->ai;
    if (ai->m_264 == 0.0f && ai->m_294 == 0.0f)
        actor->Fn_000B0F7D(35.0f);
    s_b13CanyonLast = actor->ai->m_264;
    return 0;
}

// Sky (17.4): far clip planes, resource 0x34, RIM flag 8, the flight camera on
// path 0 from time 4779, speed changes, not looping.
// PON_TEST: args=ptr,ptr,ptr ret=int use=cam
PON_FUNC(0x000181BB) int B13_Sky_Setup(LsGame*, LsActor*, LsState*) {
    B13_SetClipPlanes(-1.0f, 450000.0f);
    Script_LoadResource_0002BEE1(0x34);
    g_lsGame_002EEC54->rimFlags |= 8;
    s_b13SkyCam = g_lsViewport_002EEC5C->blender->FindCamera(10, true, 20.0f);
    s_b13SkyCam->Start(0, 4779.0f);
    s_b13SkyCam->SetSpeed(0, 0);
    s_b13SkyCam->SetSpeed(0x3C, 0x5A);
    s_b13SkyCam->loop = 0;
    return 0;
}

// Sky's per-frame update: path speed changes at times 5365, 6241 and 9197.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC5C:0x40800000 poke=0x408002AC:0x40900000 stub=0x00054C97:{0x40B00000|0x40B00000|0}
// PON_TEST: poke=0x002EA5F0:{0|1|3|7|2} poke=0x40B00094:{0x45A7A000|0x45A7A800|0x45C30800|0x45C30801|0x460FB400|0x460FB401|0x7FC00000}
PON_FUNC(0x0001824D) int B13_Sky_Update(LsGame*, LsActor*, LsState*) {
    LsFlightCam* cam = g_lsViewport_002EEC5C->blender->FindCamera(10, false, 20.0f);
    if (cam != NULL) {
        if (!(s_b13SkySpeedSteps & 1) && cam->time > 5365.0f) {
            s_b13SkySpeedSteps |= 1;
            cam->SetSpeed(0x1E, 0x78);
        }
        if (!(s_b13SkySpeedSteps & 2) && cam->time > 6241.0f) {
            s_b13SkySpeedSteps |= 2;
            cam->SetSpeed(0x3C, 0x5A);
        }
        if (!(s_b13SkySpeedSteps & 4) && cam->time > 9197.0f) {
            s_b13SkySpeedSteps |= 4;
            cam->SetSpeed(0x1E, 0x78);
        }
    }
    return 0;
}

// Sky's player: on the first frame (+0x94 == 0) also sets player flags 9, 10,
// 12, 13 and clears 11, 14; the speed part runs unless RIM flag 0x4000 is set.
// PON_TEST: args=ptr,ptr,ptr ret=int use=flyer poke=0x002EEC54:0x40A00000 poke=0x40A0044C:{0|0x4000|0xFFFFBFFF}
// PON_TEST: poke=0x002CF220:0x40C00000
PON_FUNC(0x000182FE) int B13_Sky_UpdatePlayer(LsGame*, LsActor* actor, LsState*) {
    if (actor->m_094 == 0) {
        Actor_Fn_000AC56D(actor, 0x2B7D, 1);
        g_lsPlayer_002CF220->SetFlag98(9);
        g_lsPlayer_002CF220->SetFlag98(0xA);
        g_lsPlayer_002CF220->SetFlag98(0xC);
        g_lsPlayer_002CF220->SetFlag98(0xD);
        g_lsPlayer_002CF220->ClearFlag98(0xB);
        g_lsPlayer_002CF220->ClearFlag98(0xE);
    }
    if (!(g_lsGame_002EEC54->rimFlags & 0x4000)) {
        LsActorAI* ai = actor->ai;
        if (ai->m_264 == 0.0f && ai->m_294 == 0.0f)
            actor->Fn_000B0F7D(35.0f);
        s_b13SkyLast = actor->ai->m_264;
    }
    return 0;
}

// The other actors of Canyon and Sky: 0x000ABBE8 once the game clock runs,
// the action 0x2B7D while +0x94 is 0.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x40000104:{0|1|-1|100} poke=0x40100194:{0|1}
PON_FUNC(0x000183CE) int B13_Flying_UpdateNpc(LsGame* game, LsActor* actor, LsState*) {
    if (game->clock >= 1)
        Actor_Fn_000ABBE8(actor);
    if (actor->m_094 == 0)
        Actor_Fn_000AC56D(actor, 0x2B7D, 1);
    return 0;
}

// Mega Smith (17.5): far clip planes, four resources, RIM flag 0x10000, the
// flight camera on path 1, not looping.
// PON_TEST: args=ptr,ptr,ptr ret=int use=cam
PON_FUNC(0x00018401) int B13_MegaSmith_Setup(LsGame*, LsActor*, LsState*) {
    B13_SetClipPlanes(-1.0f, 450000.0f);
    Script_LoadResource_0002BEE1(0x5F);
    Script_LoadResource_0002BEE1(0x34);
    Script_LoadResource_0002BEE1(0x119);
    Script_LoadResource_0002BEE1(0xD9);
    g_lsGame_002EEC54->rimFlags |= 0x10000;
    s_b13MegaSmithCam = g_lsViewport_002EEC5C->blender->FindCamera(10, true, 20.0f);
    s_b13MegaSmithCam->Start(1, 0.0f);
    s_b13MegaSmithCam->loop = 0;
    return 0;
}

// Mega Smith's player (as Canyon's).
// PON_TEST: args=ptr,ptr,ptr ret=int use=flyer
PON_FUNC(0x0001848C) int B13_MegaSmith_UpdatePlayer(LsGame*, LsActor* actor, LsState*) {
    if (actor->m_094 == 0)
        Actor_Fn_000AC56D(actor, 0x2B7D, 1);
    LsActorAI* ai = actor->ai;
    if (ai->m_264 == 0.0f && ai->m_294 == 0.0f)
        actor->Fn_000B0F7D(35.0f);
    s_b13MegaSmithLast = actor->ai->m_264;
    return 0;
}

// Mega Smith's other actors by class (+0x144 -> +0x2C): Smith (0x5F) starts
// action 0x30C2 at +0x94 == 0, at 0x78 clears a collision-world byte, and
// targets the player (brain +0x1B4, AI +0x660); class 0x34 (flagged +0xA0 bit
// 27) leaves the fight (AI +0x5D4 |= 0x400200, brain 0x00092583(1)) for each
// of the triggers 1:0x1B, 1:0x1C, 2:0xD that fired.
// PON_FIXTURE smith: poke=0x40100244:0x40800000 poke=0x4080002C:{0x5F|0x5F|0x5F|0x34|0x34|0x33}
// PON_FIXTURE smith: poke=0x40100194:{0|0x78|5} poke=0x40000104:{0|1}
// PON_FIXTURE smith: poke=0x002EEC54:0x40A00000 poke=0x40A00144:{0x40B00000|0x40B00000|0} poke=0x40A002BC:0x40C00000
// PON_FIXTURE smith: poke=0x40C0001C:0x40D00000 poke=0x40B00178:{0x40E00000|0x40E10000}
// PON_FIXTURE smith: poke=0x4010026C:0x40F00000 poke=0x40F001B4:{0x40B00000|0} poke=0x40100278:0x41000000
// PON_FIXTURE smith: poke=0x41000660:{0x40E00000|0} poke=0x401001A0:{0x08000000|0x08000000|0}
// PON_FIXTURE smith: stub=0x0002A973:{0x41100000|0x41200000|0} poke=0x41100030:{0x40|0} poke=0x41200030:{0x40|0xBF}
// PON_TEST: args=ptr,ptr,ptr ret=int seeds=128 use=smith
PON_FUNC(0x00018500) int B13_MegaSmith_UpdateNpc(LsGame* game, LsActor* actor, LsState* state) {
    if (game->clock >= 1)
        Actor_Fn_000ABBE8(actor);
    s32 cls = actor->cls->id;
    if (cls == 0x5F) {
        s32 step = actor->m_094;
        if (step == 0)
            Actor_Fn_000AC56D(actor, 0x30C2, 1);
        else if (step == 0x78)
            g_lsGame_002EEC54->collisionWorld->m_1C->m_18 = 0;
        LsBrain* brain = actor->brain;
        if (brain->m_1B4 != g_lsGame_002EEC54->player)
            brain->m_1B4 = g_lsGame_002EEC54->player;
        LsActor* player = g_lsGame_002EEC54->player;
        if (player != NULL) {
            LsActorAI* ai = actor->ai;
            if (ai->m_660 != player->ai)
                ai->m_660 = player->ai;
        }
    } else if (cls == 0x34 && (actor->m_flagsA0 & 0x08000000)) {
        LsTrigger* t = actor->GetTrigger_0002A973(game, &state->zone, 1, 0x1B);
        state->trigger = t;
        if (t != NULL && (t->m_flags30 & 0x40)) {
            actor->ai->m_flags5D4 |= 0x400200;
            actor->brain->Fn_00092583(1);
        }
        t = actor->GetTrigger_0002A973(game, &state->zone, 1, 0x1C);
        state->trigger = t;
        if (t != NULL && (t->m_flags30 & 0x40)) {
            actor->ai->m_flags5D4 |= 0x400200;
            actor->brain->Fn_00092583(1);
        }
        t = actor->GetTrigger_0002A973(game, &state->zone, 2, 0xD);
        state->trigger = t;
        if (t != NULL && (t->m_flags30 & 0x40)) {
            actor->ai->m_flags5D4 |= 0x400200;
            actor->brain->Fn_00092583(1);
        }
    }
    return 0;
}

// ---- level inits and actor script getters ----------------------------------------------------
// Street (17.1): no update, the teleport condition.
// PON_TEST: args=ptr,ptr,ptr ret=int poke=0x002EEC54:0x40800000
PON_FUNC(0x0001867A) int B13_Street_Init(LsGame*, LsActor*, LsState* state) {
    state->update = Stub_000187A3;
    g_lsGame_002EEC54->condition = B13_Street_Condition;
    return 0;
}

// Canyon (17.2).
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x00018697) int B13_Canyon_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = B13_Canyon_UpdatePlayer;
    else
        *out = B13_Flying_UpdateNpc;
    return 0;
}

// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x000186B9) int B13_Canyon_Init(LsGame* game, LsActor* actor, LsState* state) {
    B13_Canyon_Setup(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// Sky (17.4).
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x000186DA) int B13_Sky_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = B13_Sky_UpdatePlayer;
    else
        *out = B13_Flying_UpdateNpc;
    return 0;
}

// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x000186FC) int B13_Sky_Init(LsGame* game, LsActor* actor, LsState* state) {
    B13_Sky_Setup(game, actor, state);
    state->update = B13_Sky_Update;
    return 0;
}

// Mega Smith (17.5).
// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x0001871D) int B13_MegaSmith_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = B13_MegaSmith_UpdatePlayer;
    else
        *out = B13_MegaSmith_UpdateNpc;
    return 0;
}

// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001873F) int B13_MegaSmith_Init(LsGame* game, LsActor* actor, LsState* state) {
    B13_MegaSmith_Setup(game, actor, state);
    state->update = Stub_000187A3;
    return 0;
}

// The empty level condition (`return false`); levels of other files install it too.
// PON_TEST: args=ptr,ptr,int ret=bool
PON_FUNC(0x00018760) u8 LsCondition_False_00018760(LsGame*, LsActor*, s32) {
    return 0;
}
