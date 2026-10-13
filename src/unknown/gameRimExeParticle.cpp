// gameRimExeParticle.cpp - CGameRimExeParticle, the RIM script commands for
// particle effects (0x001282A8-0x00128659).
//
// Bounds (observed): the CGameRimExeLight file ends with its RegisterFunctions
// at 0x001282A7; this file's code runs from the constructor to
// CGameRimExeParticle::RegisterFunctions (0x001285F3-0x00128659, RTTI vftable
// slot 5), followed by the CGameRimExePathNode constructor (0x0012865A). Its
// .rdata ("PARTICLE" and the messages, 0x002A5ADC-0x002A5C1B) follows the
// CGameRimExeParticle vftable (0x002A5AC4). No __FILE__ string; the file name
// is a hypothesis.
//
// Every handler is `bool (RimContext*, void* obj, RimCommand*, RimParam*
// result)`; the second argument is the placed effect (RimParticle) for
// commands 1, 3, 4 and 5. Commands 6 and 8 attach effects to the camera actor
// or its weapons. Commands on placed effects do nothing (false) while the
// particle system is off (DebugSettings +0x2DC).
#include "gameRimExeParticle.h"

#include "unknown/RimTrace.h"

// ---- externals -------------------------------------------------------------------------
// Externals declared in gameRimExeAI.h (also referenced there).
PON_REF(0x0012B5F2, &RimLog_0012B5F2);
PON_REF(0x0030F7C0, &g_cameraActor_0030F7C0);
PON_REF(0x000AF083, &RimActor::IsPlayer_000AF083);

PON_REF(0x0013054B, &RimParticleFx::Stop_0013054B);
// The level section with this handle (level = GamePointers::m_13C; as in
// gameRimExeGlobal.cpp).
void* Level_FindParticleSection_000C1F73(void* level, s32 handle);
PON_REF(0x000C1F73, &Level_FindParticleSection_000C1F73);
// Spawns a placed effect in a section (stores the running effect in
// particle->fx; non-zero when it runs).
BOOL Particle_Spawn_000C0C20(void* section, RimParticle* particle);
PON_REF(0x000C0C20, &Particle_Spawn_000C0C20);
// Spawns effect `effect` at bone/part `part` of an actor (attached when
// `attach` is set; last argument an optional out slot) and returns it
// (gameRimExeAI.h declares the same function without its result).
RimParticleFx* Actor_AttachParticle_000AFC62(RimActor* actor, s32 effect, s32 part, bool attach, s32 slot);
PON_REF(0x000AFC62, &Actor_AttachParticle_000AFC62);

inline bool Rim_ParticlesOn() {
    return g_debugSettings->m_2DC != 0;
}

// ---- test fixtures ---------------------------------------------------------------------
// Handler arguments: script instance 0x40000100 ("ctx"), effect 0x40100100 (or
// NULL), command 0x40200100 with its parameters at 0x40400000, result
// 0x40300100. "on": debug settings 0x40800000 with the particle switch.
// PON_FIXTURE cmd: poke=0x40200108:0x40400000
// PON_FIXTURE on: poke=0x002EF594:0x40800000 poke=0x408002DC:{1|1|1|0|0x100}
// "fx": the effect's running instance 0x40500000 (or none) with two emitters.
// PON_FIXTURE fx: use=cmd use=on poke=0x40100108:{0x40500000|0x40500000|0x40500000|0}
// PON_FIXTURE fx: poke=0x40500120:int poke=0x4050016C:{0x40510000|0x40510000|0}
// PON_FIXTURE fx: poke=0x40510028:float poke=0x4051008C:{0|0x42C80000|0x7FC00000|0x80000000|0x3F800001}
// PON_FIXTURE fx: poke=0x40510084:{0x40520000|0} poke=0x40520028:float poke=0x4052008C:{0|0x3DCCCCCD}
// PON_FIXTURE fx: poke=0x40520084:0 poke=0x4040000C:{0|50|100|150|-25|0x7FFFFFFF|16777217|33}
// PON_FIXTURE fx: poke=0x40400014:{0|1|30|-7|3|16777219}
// "cam": the camera actor slot 0x40600000 (or none) holding the actor
// 0x40700000 (or none) with weapons; the attached effect 0x40710000 or none.
// PON_FIXTURE cam: use=cmd poke=0x0030F7C0:{0|0x40600000|0x40600000|0x40600000} poke=0x40600000:{0|0x40700000|0x40700000}
// PON_FIXTURE cam: poke=0x40400004:int poke=0x4040000C:int poke=0x40400014:{0|1|0x100}
// PON_FIXTURE cam: stub=0x000AFC62:{0|0x40710000|0x40710000} poke=0x40710130:int

// ---- CGameRimExeParticle ---------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x001282A8) CGameRimExeParticle::CGameRimExeParticle() : CRimExecuteClass("PARTICLE") {
    m_numFunctions = 9;
}

// ---- command handlers ------------------------------------------------------------------
// 0x01: "RimPlayParticle": spawn the placed effect in its owner's section, or
// in the section of the script's track handle.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100|0x40100100},ptr,ptr ret=bool seeds=256 use=on
// PON_TEST: poke=0x40000100:0x00787463 poke=0x0030F77C:0x40A00000 poke=0x40A00024:0x40A10000
// PON_TEST: poke=0x40A10000:0x00636261 poke=0x40000118:int poke=0x40100114:{0|0x40500000}
// PON_TEST: poke=0x40500048:{0|0x40510000|0x40510000} poke=0x40100100:int
// PON_TEST: poke=0x002EEC54:0x40900000 poke=0x4090013C:int stub=0x000C1F73:{0|0x40520000|0x40520000}
// PON_TEST: stub=0x000C0C20:{0|1|0x100|-1}
PON_FUNC(0x001282C6) bool RimParticle_Play(RimContext* ctx, void* data, RimCommand*, RimParam*) {
    if (!Rim_ParticlesOn())
        return false;
    RimParticle* particle = (RimParticle*)data;
    if (particle == NULL) {
        RimTrace("WARNING! RimPlayParticle: unable to find particle, %s, %s\n", ctx, g_currentRim->header);
        return false;
    }
    void* section;
    if (particle->owner != NULL)
        section = particle->owner->section;
    else
        section = Level_FindParticleSection_000C1F73(g_gamePointers->m_13C,
                                                     ((RimParticleContext*)ctx)->trackHandle);
    if (section == NULL) {
        RimTrace("WARNING! RimPlayParticle: unable to find section from track handle, %s, %s\n", ctx,
                 g_currentRim->header);
        return false;
    }
    particle->m_flags02 &= ~8;
    return Particle_Spawn_000C0C20(section, particle) != 0;
}

// 0x03: stop the placed effect (flag 8; its running instance is stopped with
// force 1 and forgotten).
// PON_TEST: args=ptr,{0|0x40100100|0x40100100|0x40100100},ptr,ptr ret=bool seeds=128 use=on
// PON_TEST: poke=0x40100100:int poke=0x40100108:{0|0x40500000}
PON_FUNC(0x00128349) bool RimParticle_Stop(RimContext*, void* data, RimCommand*, RimParam*) {
    if (!Rim_ParticlesOn())
        return false;
    RimParticle* particle = (RimParticle*)data;
    if (particle == NULL) {
        RimLog_0012B5F2("WARNING! RIM: unable to find particle\n");
        return false;
    }
    particle->m_flags02 |= 8;
    if (particle->fx != NULL) {
        particle->fx->Stop_0013054B(1);
        particle->fx = NULL;
    }
    return true;
}

// 0x06: attach effect params[1] to part params[0] of the camera actor
// (attached when params[2] != 0); marked 0x10 when that is the player.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cam stub=0x000AF083:{0|1|0x100}
PON_FUNC(0x00128389) bool RimParticle_AddToActor(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (g_cameraActor_0030F7C0 != NULL) {
        RimActor* actor = *g_cameraActor_0030F7C0;
        if (actor == NULL)
            return false;
        RimParam* params = cmd->params;
        RimParticleFx* fx = Actor_AttachParticle_000AFC62(actor, params[1].i, params[0].i, params[2].i != 0, 0);
        if (fx != NULL && actor->IsPlayer_000AF083())
            fx->m_flags133 |= 0x10;
    }
    return true;
}

// 0x08: "GlobalAddParticleToWeapon": attach effect params[1] to part params[0]
// of the camera actor's left (params[3] != 0) and / or right (params[4] != 0)
// weapon.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=256 use=cam poke=0x4040001C:{0|1|0x100}
// PON_TEST: poke=0x40400024:{0|1|0x100} poke=0x4070041C:{0|0x40720000} poke=0x40700420:{0|0x40730000}
PON_FUNC(0x001283DD) bool RimParticle_AddToWeapon(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (g_cameraActor_0030F7C0 != NULL) {
        RimActor* actor = *g_cameraActor_0030F7C0;
        if (actor == NULL)
            return false;
        if (cmd->params[3].i != 0) {
            RimActor* left = actor->m_41C;
            if (left == NULL)
                RimLog_0012B5F2("RIM GlobalAddParticleToWeapon: No weapon in the left hand.\n");
            else
                Actor_AttachParticle_000AFC62(left, cmd->params[1].i, cmd->params[0].i, cmd->params[2].i != 0, 0);
        }
        if (cmd->params[4].i != 0) {
            RimActor* right = actor->m_420;
            if (right == NULL)
                RimLog_0012B5F2("RIM GlobalAddParticleToWeapon: No weapon in the right hand.\n");
            else
                Actor_AttachParticle_000AFC62(right, cmd->params[1].i, cmd->params[0].i, cmd->params[2].i != 0, 0);
        }
    }
    return true;
}

// 0x04: fade the running effect up to params[1] percent of each emitter's
// first value over params[2] frames.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100|0x40100100},ptr,ptr ret=bool seeds=256 use=fx
PON_FUNC(0x00128475) bool RimParticle_FadeUp(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    if (!Rim_ParticlesOn())
        return false;
    RimParticle* particle = (RimParticle*)data;
    if (particle == NULL) {
        RimLog_0012B5F2("WARNING! RIM: unable to find particle\n");
        return false;
    }
    s32 percent = cmd->params[1].i;
    s32 frames = cmd->params[2].i;
    RimParticleFx* fx = particle->fx;
    if (fx == NULL)
        return false;
    fx->m_flags123 = (fx->m_flags123 & ~1) | 2;
    for (RimParticleEmitter* e = fx->emitters; e != NULL; e = e->next) {
        if (e->base == 0.0f)
            e->base = e->value;
        f32 target = e->base * (f32)percent * 0.01f;
        e->step = (target - e->value) / (f32)frames;
        e->target = target;
    }
    return true;
}

// 0x05: fade the running effect down by params[1] percent of each emitter's
// first value over params[2] frames.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100|0x40100100},ptr,ptr ret=bool seeds=256 use=fx
PON_FUNC(0x00128529) bool RimParticle_FadeDown(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    if (!Rim_ParticlesOn())
        return false;
    RimParticle* particle = (RimParticle*)data;
    if (particle == NULL) {
        RimLog_0012B5F2("WARNING! RIM: unable to find particle\n");
        return false;
    }
    s32 percent = cmd->params[1].i;
    s32 frames = cmd->params[2].i;
    RimParticleFx* fx = particle->fx;
    if (fx == NULL)
        return false;
    fx->m_flags123 = (fx->m_flags123 & ~2) | 1;
    for (RimParticleEmitter* e = fx->emitters; e != NULL; e = e->next) {
        if (e->base == 0.0f)
            e->base = e->value;
        f32 target = e->base - e->base * (f32)percent * 0.01f;
        e->step = (target - e->value) / (f32)frames;
        e->target = target;
    }
    return true;
}

// ---- registration ------------------------------------------------------------------------
// The handler of command 7: 0x000A8D8C (`return true`, shared by the
// CGameRimExe* slot 4 and other code).
bool Rim_ReturnTrue_000A8D8C(RimContext* ctx, void* obj, RimCommand* cmd, RimParam* result);
PON_REF(0x000A8D8C, &Rim_ReturnTrue_000A8D8C);

// vftable slot 5: registers the handler of every PARTICLE command (ids 1, 3-8)
// through the virtual SetFunction.
// PON_TEST: conv=thiscall ret=bool poke=0x4F000100:0x002A5AC4
PON_FUNC(0x001285F3) bool CGameRimExeParticle::RegisterFunctions() {
    SetFunction(0x01, RimParticle_Play);
    SetFunction(0x03, RimParticle_Stop);
    SetFunction(0x04, RimParticle_FadeUp);
    SetFunction(0x05, RimParticle_FadeDown);
    SetFunction(0x06, RimParticle_AddToActor);
    SetFunction(0x07, Rim_ReturnTrue_000A8D8C);
    SetFunction(0x08, RimParticle_AddToWeapon);
    return true;
}
