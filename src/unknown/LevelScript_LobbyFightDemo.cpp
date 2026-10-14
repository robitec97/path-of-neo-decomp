// LevelScript_LobbyFightDemo.cpp - the script of the "Lobby Fight Demo" (level
// 2.1, "AI Tutorial Levels"), 0x0001D0F9-0x0001F0AD. See LevelScript_B1.cpp
// for the dispatch and LevelScript.h for the views. File name descriptive.
//
// Evidence: the level dispatchers run 0x0001F08D (init) and 0x0001F06B
// (actor scripts) for level 2.1; the code has its own .rdata after the
// CChain<SX3NP3Resource> vftable of ScriptObjects.cpp ("IMS_SETUP() / IMS_STOP()
// disabled -- please use RIM command instead!", the effect position
// (-315, 325, 245), 8.0, 200.0) and globals 0x002EA684-0x002EA6CC.
//
// Observed: the player keeps the AI tutorial's space warp; the agent (+0x14C ==
// 0x13) never drops below 200 health and, once the first wave is in place,
// unlocks after 8 x (0x002EECB4) frames; first-wave fighters (+0x14C 0xE-0x12)
// walk to two trigger positions each and then attack the player, second-wave
// fighters (1-8, from frame 20) walk to their waypoints first; each fighter's
// trigger 0:0x27 (or leaving the fight) counts it as done. The interactive
// music calls are left as "disabled" messages. Original bug: first-wave kind
// 0x10 reads kind 0xE's step variable (0x002EA6B8) and writes its own.
#include "unknown/LevelScript.h"

PON_DATA(0x002EA684) s32 s_lfdState12;        // first wave, kind 0x12: step 0..3
PON_DATA(0x002EA688) s32 s_lfdState6;         // second wave, kind 6
PON_DATA(0x002EA68C) s32 s_lfdState3;         // second wave, kind 3
PON_DATA(0x002EA690) s32 s_lfdState4;         // second wave, kind 4
PON_DATA(0x002EA694) s32 s_lfdState10;        // first wave, kind 0x10
PON_DATA(0x002EA698) s32 s_lfdState5;         // second wave, kind 5
PON_DATA(0x002EA69C) s32 s_lfdState2;         // second wave, kind 2
PON_DATA(0x002EA6A0) s32 s_lfdState1;         // second wave, kind 1
PON_DATA(0x002EA6A4) s32 s_lfdStateF;         // first wave, kind 0xF
PON_DATA(0x002EA6A8) s32 s_lfdState8;         // second wave, kind 8
PON_DATA(0x002EA6AC) s32 s_lfdState11;        // first wave, kind 0x11
PON_DATA(0x002EA6B0) s32 s_lfdFirstWaveDone;  // first-wave fighters done (3: group 0x13 spawns)
PON_DATA(0x002EA6B4) s32 s_lfdState7;         // second wave, kind 7
PON_DATA(0x002EA6B8) s32 s_lfdStateE;         // first wave, kind 0xE
PON_DATA(0x002EA6BC) s32 s_lfdAgentFrames;    // frames since the first wave was released
// 1: space warp requested; 0x200: the effect started (frame 60); 0x400-0x4000:
// first-wave fighters ready; 0x8000-0x80000: first-wave fighters done; 0x100000:
// the second wave spawned; 0x200000: blocks kind 0xE; 0x4000000: group 0x13
// spawned; 0x8000000 / 0x10000000: the agent locked / unlocked.
PON_DATA(0x002EA6C0) u32 s_lfdFlags;
PON_DATA(0x002EA6C4) u32 s_lfdWave2Done;     // bits 2..0x100: second-wave fighters done
PON_DATA(0x002EA6C8) void* s_lfdSpaceWarp;
PON_DATA(0x002EA6CC) u8 s_lfdAlert;          // copied to the fighters' agents (+0x278) on frame 1

extern f32 g_lsFrameRate_002EECB4;            // hypothesis: frames per second
PON_REF(0x002EECB4, &g_lsFrameRate_002EECB4);
void RimTrace(const char* message);           // 0x00117227
PON_REF(0x00117227, &RimTrace);

// A first-wave fighter (+0x14C 0xE-0x12): parameters of its script.
struct LfdFighter1 {
    u32 readyBit;
    bool setA0;           // ready also sets the actor's +0xA0 bit 0
    u32 blockBit;         // a flag that keeps it from moving (0: none)
    bool lockAtStart;     // frame 1 locks every lock first
    bool unlockAtStep0;   // step 0 removes every lock first
    s32 trigger0;
    bool lockAtStep1;
    s32 trigger1;
    s32 action;           // final action id (0: none)
    bool attackFirst;     // the attack (0x000273BD) comes before the queued actions
    u32 doneBit;
};

static inline void Lfd_FirstWave(LsGame* game, LsActor* actor, LsState* state, LsActor* target, s32* readStep,
                                 s32* step, const LfdFighter1& p) {
    if (actor->m_094 == 1) {
        if (p.lockAtStart)
            target->brain->agent->SetLock_0009BE11(0xFFFFFFFF, 0, NULL);
        if (s_lfdAlert)
            target->brain->agent->m_278 = 1;
    }
    if ((s_lfdFlags & 0x200) && !(s_lfdFlags & p.readyBit)) {
        if (p.setA0)
            actor->m_flagsA0 |= 1;
        s_lfdFlags |= p.readyBit;
    }
    if (actor->m_094 > 1 && (s_lfdFlags & p.readyBit) && !(s_lfdFlags & p.blockBit)) {
        switch (*readStep) {
        case 0:
            if (p.unlockAtStep0)
                target->brain->agent->RemoveLock_0009BE69(0xFFFFFFFF, NULL, 0, 0);
            target->brain->agent->SetLock_0009BE11(0xFFF00, 0, NULL);
            target->brain->agent->EnqueueAt_00099AEB(Script_TriggerPos_0002B5AB(game, 0, p.trigger0), 0, 0);
            *step = 1;
            break;
        case 1:
            if (target->brain->agent->idle) {
                if (p.lockAtStep1)
                    target->brain->agent->SetLock_0009BE11(0xFFF00, 0, NULL);
                target->brain->agent->EnqueueAt_00099AEB(Script_TriggerPos_0002B5AB(game, 0, p.trigger1), 0, 0);
                *step = 2;
            }
            break;
        case 2:
            if (target->brain->agent->idle) {
                target->brain->agent->RemoveLock_0009BE69(0xFFF00, NULL, 0, 0);
                target->brain->agent->SetLock_0009BE11(0x2000, 0, NULL);
                if (p.attackFirst)
                    actor->Fn_000273BD(game->player, 1);
                target->brain->agent->Enqueue_0009A013(0, 0x2EE0, 0, 0);
                if (p.action != 0)
                    target->brain->agent->Enqueue_0009A013(0x1C, p.action, 0, 1);
                target->brain->agent->Fn_0009BCEF();
                if (!p.attackFirst)
                    actor->Fn_000273BD(game->player, 1);
                *step = 3;
            }
            break;
        }
    }
    LsTrigger* t = actor->GetTrigger_0002A973(game, &state->zone, 0, 0x27);
    state->trigger = t;
    if (t != NULL && (actor->m_flagsA0 & 0x08000000) && (t->m_flags30 & 0x40) && !(s_lfdFlags & p.doneBit)) {
        s_lfdFlags |= p.doneBit;
        s_lfdFirstWaveDone++;
    }
    if ((actor->ai->m_flags5D4 & 0x200) && !(s_lfdFlags & p.doneBit)) {
        s_lfdFlags |= p.doneBit;
        s_lfdFirstWaveDone++;
    }
}

// A second-wave fighter (+0x14C 1-8): from `startFrame` it walks through its
// waypoints (triggers of zone 0), then attacks the player with `action`.
static inline void Lfd_SecondWave(LsGame* game, LsActor* actor, LsState* state, LsActor* target, s32* step,
                                  s32 startFrame, const s32* waypoints, s32 count, s32 action, u32 doneBit) {
    s32 frame = actor->m_094;
    if (frame == 1) {
        target->brain->agent->SetLock_0009BE11(0xFFFFFFFF, 0, NULL);
        if (s_lfdAlert)
            target->brain->agent->m_278 = 1;
    } else if (frame == startFrame) {
        target->brain->agent->RemoveLock_0009BE69(0xFFFFFFFF, NULL, 0, 0);
        target->brain->agent->SetLock_0009BE11(0xFFF00, 0, NULL);
        target->brain->agent->EnqueueAt_00099AEB(Script_TriggerPos_0002B5AB(game, 0, waypoints[0]), 0, 0);
        *step = 1;
    } else if (frame > startFrame) {
        s32 s = *step;
        if (s >= 1 && s < count) {
            if (target->brain->agent->idle) {
                target->brain->agent->EnqueueAt_00099AEB(Script_TriggerPos_0002B5AB(game, 0, waypoints[s]), 0, 0);
                *step = s + 1;
            }
        } else if (s == count) {
            if (target->brain->agent->idle) {
                target->brain->agent->RemoveLock_0009BE69(0xFFF00, NULL, 0, 0);
                target->brain->agent->SetLock_0009BE11(0x2000, 0, NULL);
                target->brain->agent->Enqueue_0009A013(0x1C, action, 0, 1);
                target->brain->agent->Enqueue_0009A013(0, 0x2EE0, 0, 0);
                target->brain->agent->Fn_0009BCEF();
                actor->Fn_000273BD(game->player, 1);
                *step = count + 1;
            }
        }
    }
    LsTrigger* t = actor->GetTrigger_0002A973(game, &state->zone, 0, 0x27);
    state->trigger = t;
    if (t != NULL && (actor->m_flagsA0 & 0x08000000) && (t->m_flags30 & 0x40))
        s_lfdWave2Done |= doneBit;
    if (actor->ai->m_flags5D4 & 0x200)
        s_lfdWave2Done |= doneBit;
}

// The fighter fixture: actor 0x40100100 (+0x94 frame, +0xA0, AI 0x40A00000),
// target 0x40300100 (brain 0x40800000, agent 0x40900000), the level for the
// trigger positions (0x0002B5AB runs), the player 0x40B00000.
// PON_FIXTURE fighter: poke=0x40100194:{0|1|2|3|0x14|0x15|0x15|0x16} poke=0x401001A0:{0x08000000|0} poke=0x40100278:0x40A00000
// PON_FIXTURE fighter: poke=0x40A005D4:{0|0x200} poke=0x4030026C:0x40800000 poke=0x4080005C:0x40900000
// PON_FIXTURE fighter: poke=0x4090033C:{0|0x10000} poke=0x002EA6CC:{0|1} poke=0x40000244:0x40B00000
// PON_FIXTURE fighter: poke=0x4000023C:0x40C00000 poke=0x40C0009C:0x40D00000 poke=0x40D0006C:0x40E00000 execute=0x0002B5AB
// PON_FIXTURE fighter: stub=0x0002A973:{0x41000000|0} poke=0x41000030:{0x40|0}

// The per-frame update: infinite ammo at clock 2; at clock 60 the effect 0x16B
// at (-315, 325, 245) and flag 0x200 (the first wave gets ready); group 0x13
// once three first-wave fighters are done; groups 1-8 (the second wave) once
// all five first-wave fighters are done; the IMS_STOP message once the second
// wave is done.
// PON_TEST: args=ptr,ptr,ptr ret=int seeds=128 poke=0x40000104:{0|2|0x3C|5} poke=0x002EF594:0x40800000
// PON_TEST: poke=0x002EA6B0:{0|3|4} poke=0x002EA6C0:{0|0x4000000|0xF8000|0xF8200|0x1F8000|0x78000|0xE8000|0xD8000|0xB8000}
// PON_TEST: poke=0x002EA6C4:{0|0x1FE|0x1F6|0x17E|0x1FC|0xFE|0x1DE|0x1EE|0x1BE|0x1FA}
PON_FUNC(0x0001D0F9) int Lfd_Update(LsGame* game, LsActor*, LsState*) {
    s32 clock = game->clock;
    if (clock == 2) {
        g_lsDebug_002EF594->m_0B0 = 1;
    } else if (clock == 0x3C) {
        Vec3 pos;
        pos.x = -315.0f;
        pos.y = 325.0f;
        pos.z = 245.0f;
        Script_StartParticle_0002B6B9(0x16B, &pos, 0, 0, 0, 0, NULL);
        s_lfdFlags |= 0x200;
    }
    u32 flags = s_lfdFlags;
    if (s_lfdFirstWaveDone == 3 && !(flags & 0x4000000)) {
        Script_Fn_0002B615(game, 0x13, 0);
        flags = s_lfdFlags | 0x4000000;
        s_lfdFlags = flags;
    }
    if (!(flags & 0x100000) && (flags & 0x8000) && (flags & 0x10000) && (flags & 0x20000) && (flags & 0x40000) &&
        (flags & 0x80000)) {
        for (s32 group = 1; group <= 8; group++)
            Script_Fn_0002B615(game, group, 0);
        s_lfdFlags |= 0x100000;
    }
    u32 done = s_lfdWave2Done;
    if ((done & 2) && (done & 4) && (done & 8) && (done & 0x10) && (done & 0x20) && (done & 0x40) && (done & 0x80) &&
        (done & 0x100))
        RimTrace("IMS_STOP() disabled -- please use RIM command instead!\n");
    return 0;
}

// The player: the AI tutorial's space warp (strength by the horizontal distance
// from +0xD8, up to 10), then its zone index (unused).
// PON_TEST: args=ptr,ptr,ptr ret=int seeds=128 execute=0x00011030,0x001F91A8
// PON_TEST: poke=0x002EA6C8:{0|0|0x40C00000} poke=0x002EA6C0:{0|0|1} stub=0x0002B657:{0x40C00000|0x40C00010}
// PON_TEST: poke=0x401001CC:{0x3F800000|0x447A0000} poke=0x401001D0:{0|0x40400000} poke=0x401001D4:{0x41200000|0xC1200000}
// PON_TEST: poke=0x401001D8:{0x3F800000|0x41F00000|0x40000000} poke=0x401001E0:{0x41200000|0x40A00000|0xC2C80000}
// PON_TEST: poke=0x002EEC5C:0x40D00000 poke=0x40D002B0:{0x42700000|0x3F800000}
PON_FUNC(0x0001D24D) int Lfd_UpdatePlayer(LsGame* game, LsActor* actor, LsState*) {
    Vec3 pos = actor->pos;
    if (s_lfdSpaceWarp == NULL && !(s_lfdFlags & 1)) {
        s_lfdFlags |= 1;
        s_lfdSpaceWarp = Script_CreateSpaceWarp_0002B657(0, &pos, 0, 0, &s_lfdSpaceWarp);
    }
    Script_SetSpaceWarpPos_0002B67F(s_lfdSpaceWarp, &pos);
    Vec3 ref;
    ref.x = actor->m_0D8.x;
    ref.y = pos.y;
    ref.z = actor->m_0D8.z;
    f32 distance = (f32)Vec3_Distance_00011030(&ref, &pos);
    f32 strength = distance > 10.0f ? 10.0f : distance;
    Script_SetSpaceWarpParams_0002B691(s_lfdSpaceWarp, strength * 0.1f / (g_lsViewport_002EEC5C->m_2B0 * 0.5f), -1.0f,
                                       -1.0f);
    actor->ZoneIndex_0002B769(game);
    return 0;
}

// The agent (+0x14C == 0x13): at least 200 health; on frame 1 its AI is set up
// (behaviour flags 0x802160 and 1, partner from its group); once the second
// wave spawned it counts frames, locks at once and unlocks after 8 x 0x002EECB4.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=int seeds=128 poke=0x401004C0:{0x43480000|0x43470000|0x7FC00000|0x44000000}
// PON_TEST: poke=0x40100194:{0|1|2|3} poke=0x4030026C:0x40800000 poke=0x4080005C:0x40900000 poke=0x4090009C:0x40A00000
// PON_TEST: stub=0x0009C71A:{0|0x40B00000} poke=0x40B00280:0x40C00000 poke=0x40C00060:0x40D00000 poke=0x40900280:0x40E00000
// PON_TEST: poke=0x002EA6C0:{0|0x100000|0x8100000|0x18100000} poke=0x002EA6BC:{0|5|0x1F|0x20|0x7FFFFFFF} poke=0x002EECB4:{0x40800000|0x7FC00000}
PON_FUNC(0x0001D362) int Lfd_UpdateAgent(LsGame*, LsActor* actor, LsState*, LsActor* target) {
    if (200.0f > actor->health)
        actor->health = 200.0f;
    s32 frame = actor->m_094;
    if (frame == 1) {
        target->brain->agent->m_238 = 0x64;
        target->brain->m_270 = 3;
        target->brain->agent->AddFlags_00017B23(0x802160);
        target->brain->agent->AddFlags_00017B23(1);
        LsAgent* agent = target->brain->agent;
        LsAgent* partner = agent->m_09C->Fn_0009C71A(agent, agent->m_2FC);
        if (partner != NULL)
            agent->brain->m_1B4 = partner->brain->actor;
    } else if (frame > 1 && (s_lfdFlags & 0x100000)) {
        s_lfdAgentFrames++;
        u32 flags = s_lfdFlags;
        if (!(flags & 0x8000000)) {
            target->brain->agent->SetLock_0009BE11(0xFFFFFFFF, 0, NULL);
            flags = s_lfdFlags | 0x8000000;
            s_lfdFlags = flags;
            if (!(flags & 0x8000000))
                return 0;
        }
        if ((f32)s_lfdAgentFrames >= g_lsFrameRate_002EECB4 * 8.0f && !(flags & 0x10000000)) {
            target->brain->agent->RemoveLock_0009BE69(0xFFFFFFFF, NULL, 0, 0);
            s_lfdFlags |= 0x10000000;
        }
    }
    return 0;
}

// ---- the first wave ----------------------------------------------------------------------------
// PON_TEST: args=ptr,ptr,ptr,ptr ret=int seeds=160 use=fighter poke=0x002EA6B8:{0|1|2|3}
// PON_TEST: poke=0x002EA6C0:{0x200|0x400|0x600|0x200600|0|0x8400|0x8000}
PON_FUNC(0x0001D4A1) int Lfd_FighterE(LsGame* game, LsActor* actor, LsState* state, LsActor* target) {
    static const LfdFighter1 p = {0x400, false, 0x200000, false, false, 0x18, true, 0x19, 0x161B, false, 0x8000};
    Lfd_FirstWave(game, actor, state, target, &s_lfdStateE, &s_lfdStateE, p);
    return 0;
}

// Original bug: it reads kind 0xE's step (0x002EA6B8) but writes its own
// (0x002EA694), so it follows kind 0xE's progress.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=int seeds=160 use=fighter poke=0x002EA6B8:{0|1|2|3} poke=0x002EA694:{0|2}
// PON_TEST: poke=0x002EA6C0:{0x200|0x800|0xA00|0|0x10800|0x10000}
PON_FUNC(0x0001D6B1) int Lfd_Fighter10(LsGame* game, LsActor* actor, LsState* state, LsActor* target) {
    static const LfdFighter1 p = {0x800, true, 0, false, false, 0x1A, false, 0x1B, 0, false, 0x10000};
    Lfd_FirstWave(game, actor, state, target, &s_lfdStateE, &s_lfdState10, p);
    return 0;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=int seeds=160 use=fighter poke=0x002EA6A4:{0|1|2|3}
// PON_TEST: poke=0x002EA6C0:{0x200|0x1000|0x1200|0|0x21000|0x20000}
PON_FUNC(0x0001D89F) int Lfd_FighterF(LsGame* game, LsActor* actor, LsState* state, LsActor* target) {
    static const LfdFighter1 p = {0x1000, false, 0, false, false, 0x1C, false, 0x1D, 0, false, 0x20000};
    Lfd_FirstWave(game, actor, state, target, &s_lfdStateF, &s_lfdStateF, p);
    return 0;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=int seeds=160 use=fighter poke=0x002EA6AC:{0|1|2|3}
// PON_TEST: poke=0x002EA6C0:{0x200|0x2000|0x2200|0|0x42000|0x40000}
PON_FUNC(0x0001DA80) int Lfd_Fighter11(LsGame* game, LsActor* actor, LsState* state, LsActor* target) {
    static const LfdFighter1 p = {0x2000, true, 0, false, false, 0x1E, false, 0x1F, 0, true, 0x40000};
    Lfd_FirstWave(game, actor, state, target, &s_lfdState11, &s_lfdState11, p);
    return 0;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=int seeds=160 use=fighter poke=0x002EA684:{0|1|2|3}
// PON_TEST: poke=0x002EA6C0:{0x200|0x4000|0x4200|0|0x84000|0x80000}
PON_FUNC(0x0001DC73) int Lfd_Fighter12(LsGame* game, LsActor* actor, LsState* state, LsActor* target) {
    static const LfdFighter1 p = {0x4000, false, 0, true, true, 0x20, false, 0x21, 0, false, 0x80000};
    Lfd_FirstWave(game, actor, state, target, &s_lfdState12, &s_lfdState12, p);
    return 0;
}

// ---- the second wave ---------------------------------------------------------------------------
// PON_TEST: args=ptr,ptr,ptr,ptr ret=int seeds=160 use=fighter poke=0x002EA6A0:{0|1|2|3|4}
PON_FUNC(0x0001DE7B) int Lfd_Fighter1(LsGame* game, LsActor* actor, LsState* state, LsActor* target) {
    static const s32 waypoints[] = {7, 8, 0xC};
    Lfd_SecondWave(game, actor, state, target, &s_lfdState1, 2, waypoints, 3, 0x161B, 2);
    return 0;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=int seeds=192 use=fighter poke=0x002EA69C:{0|1|2|3|4|5}
PON_FUNC(0x0001E0B4) int Lfd_Fighter2(LsGame* game, LsActor* actor, LsState* state, LsActor* target) {
    static const s32 waypoints[] = {9, 0x22, 0x23, 0x24};
    Lfd_SecondWave(game, actor, state, target, &s_lfdState2, 0x14, waypoints, 4, 0x1620, 4);
    return 0;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=int seeds=192 use=fighter poke=0x002EA68C:{0|1|2|3|4|5}
PON_FUNC(0x0001E341) int Lfd_Fighter3(LsGame* game, LsActor* actor, LsState* state, LsActor* target) {
    static const s32 waypoints[] = {0xA, 0xB, 0x25, 0x26};
    Lfd_SecondWave(game, actor, state, target, &s_lfdState3, 0x14, waypoints, 4, 0x1621, 8);
    return 0;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=int seeds=160 use=fighter poke=0x002EA690:{0|1|2|3}
PON_FUNC(0x0001E5CE) int Lfd_Fighter4(LsGame* game, LsActor* actor, LsState* state, LsActor* target) {
    static const s32 waypoints[] = {0xD, 0xE};
    Lfd_SecondWave(game, actor, state, target, &s_lfdState4, 0x14, waypoints, 2, 0x1622, 0x10);
    return 0;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=int seeds=128 use=fighter poke=0x002EA698:{0|1|2}
PON_FUNC(0x0001E7BB) int Lfd_Fighter5(LsGame* game, LsActor* actor, LsState* state, LsActor* target) {
    static const s32 waypoints[] = {0xF};
    Lfd_SecondWave(game, actor, state, target, &s_lfdState5, 0x14, waypoints, 1, 0x1623, 0x20);
    return 0;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=int seeds=128 use=fighter poke=0x002EA688:{0|1|2}
PON_FUNC(0x0001E959) int Lfd_Fighter6(LsGame* game, LsActor* actor, LsState* state, LsActor* target) {
    static const s32 waypoints[] = {0x10};
    Lfd_SecondWave(game, actor, state, target, &s_lfdState6, 0x14, waypoints, 1, 0x1624, 0x40);
    return 0;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=int seeds=160 use=fighter poke=0x002EA6B4:{0|1|2|3}
PON_FUNC(0x0001EAF7) int Lfd_Fighter7(LsGame* game, LsActor* actor, LsState* state, LsActor* target) {
    static const s32 waypoints[] = {0x11, 0x12};
    Lfd_SecondWave(game, actor, state, target, &s_lfdState7, 0x14, waypoints, 2, 0x1625, 0x80);
    return 0;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=int seeds=160 use=fighter poke=0x002EA6A8:{0|1|2|3}
PON_FUNC(0x0001ECE7) int Lfd_Fighter8(LsGame* game, LsActor* actor, LsState* state, LsActor* target) {
    static const s32 waypoints[] = {0x13, 0x14};
    Lfd_SecondWave(game, actor, state, target, &s_lfdState8, 0x14, waypoints, 2, 0x161B, 0x100);
    return 0;
}

// ---- setup, dispatch, init ----------------------------------------------------------------------
// Preloads, clears the fight state and logs that IMS_SETUP() is disabled.
// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001EED7) int Lfd_Setup(LsGame*, LsActor*, LsState*) {
    Script_LoadResource_0002BEE1(0x2A);
    Script_LoadResource_0002BEE1(4);
    Script_LoadResource_0002BEE1(9);
    Script_LoadResource_0002BEE1(0x2C);
    Script_LoadResource_0002BEE1(0x2F);
    s_lfdFirstWaveDone = 0;
    s_lfdAgentFrames = 0;
    RimTrace("IMS_SETUP() disabled -- please use RIM command instead!\n");
    s_lfdStateE = 0;
    s_lfdState10 = 0;
    s_lfdStateF = 0;
    s_lfdState11 = 0;
    s_lfdState12 = 0;
    s_lfdState1 = 0;
    s_lfdState2 = 0;
    s_lfdState3 = 0;
    s_lfdState4 = 0;
    s_lfdState5 = 0;
    s_lfdState6 = 0;
    s_lfdState7 = 0;
    s_lfdState8 = 0;
    return 0;
}

// The other actors by +0x14C: the agent and the first wave, then the second wave.
// PON_TEST: args=ptr,ptr,ptr ret=int seeds=128 poke=0x4010024C:{0x13|0xE|0x10|0xF|0x11|0x12|1|2|3|4|5|6|7|8|9}
PON_FUNC(0x0001EF68) int Lfd_UpdateNpc(LsGame* game, LsActor* actor, LsState* state) {
    s32 kind = actor->m_14C;
    if (kind == 0x13)
        Lfd_UpdateAgent(game, actor, state, actor);
    else if (kind == 0xE)
        Lfd_FighterE(game, actor, state, actor);
    else if (kind == 0x10)
        Lfd_Fighter10(game, actor, state, actor);
    else if (kind == 0xF)
        Lfd_FighterF(game, actor, state, actor);
    else if (kind == 0x11)
        Lfd_Fighter11(game, actor, state, actor);
    else if (kind == 0x12)
        Lfd_Fighter12(game, actor, state, actor);
    kind = actor->m_14C;
    if (kind == 1)
        Lfd_Fighter1(game, actor, state, actor);
    else if (kind == 2)
        Lfd_Fighter2(game, actor, state, actor);
    else if (kind == 3)
        Lfd_Fighter3(game, actor, state, actor);
    else if (kind == 4)
        Lfd_Fighter4(game, actor, state, actor);
    else if (kind == 5)
        Lfd_Fighter5(game, actor, state, actor);
    else if (kind == 6)
        Lfd_Fighter6(game, actor, state, actor);
    else if (kind == 7)
        Lfd_Fighter7(game, actor, state, actor);
    else if (kind == 8)
        Lfd_Fighter8(game, actor, state, actor);
    return 0;
}

// PON_TEST: args=ptr,ptr,ptr,ptr,int ret=int stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x0001F06B) int Lfd_GetActorScript(LsGame*, LsActor* actor, LsState*, LsScriptFn* out, s32) {
    if (actor->IsPlayer_000AF083())
        *out = Lfd_UpdatePlayer;
    else
        *out = Lfd_UpdateNpc;
    return 0;
}

// PON_TEST: args=ptr,ptr,ptr ret=int
PON_FUNC(0x0001F08D) int Lfd_Init(LsGame* game, LsActor* actor, LsState* state) {
    Lfd_Setup(game, actor, state);
    state->update = Lfd_Update;
    return 0;
}
