// gameRimExeSpacewarp.cpp - CGameRimExeSpacewarp, the RIM script commands for
// space warp effects (0x0012A007-0x0012A0F4).
//
// Bounds (observed): the CGameRimExeSound file ends with its RegisterFunctions
// at 0x0012A006; this file's code is the constructor, two handlers and
// CGameRimExeSpacewarp::RegisterFunctions (0x0012A0D4-0x0012A0F4, RTTI vftable
// slot 5), followed by the CGameRimExeTrigger constructor (0x0012A0F5,
// "TRIGGER"). Its .rdata starts with the three per-file float constants
// (FLT_EPSILON, FLT_MAX, pi at 0x002A6AD8) before the CGameRimExeSpacewarp
// vftable (0x002A6AE8) and the "SPACEWARP" name. No __FILE__ string; the file
// name is a hypothesis.
//
// Every handler is `bool (RimContext*, void* obj, RimCommand*, RimParam*
// result)`; the second argument is the placed space warp (RimSpacewarp). Both
// do nothing (false) while the particle system is off (DebugSettings +0x2DC),
// as the PARTICLE commands do.
#include "gameRimExeSpacewarp.h"

// ---- externals -------------------------------------------------------------------------
PON_REF(0x001357D5, &RimSpacewarpFx::Release_001357D5);
// The level section with this handle (as in gameRimExeParticle.cpp).
void* Level_FindParticleSection_000C1F73(void* level, s32 handle);
PON_REF(0x000C1F73, &Level_FindParticleSection_000C1F73);
// Spawns a placed space warp in a section (stores the running effect in
// warp->fx; non-zero when it runs).
BOOL Spacewarp_Spawn_000C0B61(void* section, RimSpacewarp* warp);
PON_REF(0x000C0B61, &Spacewarp_Spawn_000C0B61);
// Removes a body from the collision world (GamePointers::collisionWorld; a
// thunk to its +0x10 member's method 0x001A8D10).
void __thiscall World_RemoveBody_0010F31C(SXCollisionWorld* world, void* body);
PON_REF(0x0010F31C, &World_RemoveBody_0010F31C);

inline bool Rim_ParticlesOn() {
    return g_debugSettings->m_2DC != 0;
}

// ---- test fixtures ---------------------------------------------------------------------
// Handler arguments: script instance 0x40000100 (track handle +0x18), space
// warp 0x40100100 (or NULL), command 0x40200100, result 0x40300100. "on":
// debug settings 0x40800000 with the particle switch.
// PON_FIXTURE on: poke=0x002EF594:0x40800000 poke=0x408002DC:{1|1|1|0|0x100}

// ---- CGameRimExeSpacewarp --------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x0012A007) CGameRimExeSpacewarp::CGameRimExeSpacewarp() : CRimExecuteClass("SPACEWARP") {
    m_numFunctions = 3;
}

// ---- command handlers ------------------------------------------------------------------
// 0x01: spawn the space warp in its owner's section, or in the section of the
// script's track handle (flag 8 cleared first).
// PON_TEST: args=ptr,{0|0x40100100|0x40100100|0x40100100},ptr,ptr ret=bool seeds=256 use=on
// PON_TEST: poke=0x40000118:int poke=0x4010011C:{0|0x40500000} poke=0x40500048:{0|0x40510000|0x40510000}
// PON_TEST: poke=0x40100104:int poke=0x002EEC54:0x40900000 poke=0x4090013C:int
// PON_TEST: stub=0x000C1F73:{0|0x40520000|0x40520000} stub=0x000C0B61:{0|1|0x100|-1}
PON_FUNC(0x0012A025) bool RimSpacewarp_Play(RimContext* ctx, void* data, RimCommand*, RimParam*) {
    RimSpacewarp* warp = (RimSpacewarp*)data;
    if (!Rim_ParticlesOn() || warp == NULL)
        return false;
    void* section;
    if (warp->owner != NULL)
        section = warp->owner->section;
    else
        section = Level_FindParticleSection_000C1F73(g_gamePointers->m_13C,
                                                     ((RimParticleContext*)ctx)->trackHandle);
    if (section == NULL)
        return false;
    warp->flags &= ~8;
    return Spacewarp_Spawn_000C0B61(section, warp) != 0;
}

// 0x02: stop the space warp (flag 8): its running effect's body leaves the
// collision world and the effect is released. Original quirk: it always
// returns false.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100|0x40100100},ptr,ptr ret=bool seeds=128 use=on
// PON_TEST: poke=0x40100104:int poke=0x4010010C:{0|0x40500000|0x40500000} poke=0x405000B0:{0|0x40510000}
// PON_TEST: poke=0x002EEC54:0x40900000 poke=0x409001BC:0x40910000
PON_FUNC(0x0012A07D) bool RimSpacewarp_Stop(RimContext*, void* data, RimCommand*, RimParam*) {
    RimSpacewarp* warp = (RimSpacewarp*)data;
    if (Rim_ParticlesOn() && warp != NULL) {
        RimSpacewarpFx* fx = warp->fx;
        warp->flags |= 8;
        if (fx != NULL) {
            if (fx->body != NULL) {
                World_RemoveBody_0010F31C(g_gamePointers->collisionWorld, fx->body);
                warp->fx->body = NULL;
            }
            warp->fx->Release_001357D5();
            warp->fx = NULL;
        }
    }
    return false;
}

// ---- registration ------------------------------------------------------------------------
// vftable slot 5: registers the handlers of both SPACEWARP commands through
// the virtual SetFunction.
// PON_TEST: conv=thiscall ret=bool poke=0x4F000100:0x002A6AE8
PON_FUNC(0x0012A0D4) bool CGameRimExeSpacewarp::RegisterFunctions() {
    SetFunction(0x01, RimSpacewarp_Play);
    SetFunction(0x02, RimSpacewarp_Stop);
    return true;
}
