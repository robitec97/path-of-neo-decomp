// gameRimExeParticle.h - CGameRimExeParticle, the RIM command executor for
// particle effects ("PARTICLE"), and the views of the effect objects its
// handlers use.
//
// File name: hypothesis after gameRimDialogLoader.cpp / CGameRimDialogLoader
// (Matrix\Shared\RIM), as for gameRimExeAI.cpp. The class name comes from RTTI
// (.?AVCGameRimExeParticle@@, vftable 0x002A5AC4, base CRimExecuteClass);
// handler names come from their RIM log messages where they have one
// ("RimPlayParticle", "GlobalAddParticleToWeapon"), else from what they do.
#pragma once
#include <pon/pon.h>

#include "unknown/gameRimExeAI.h"

class CGameRimExeParticle : public CRimExecuteClass {
public:
    CGameRimExeParticle();                                 // 0x001282A8
    // Slot 4 is 0x000A8D8C (`return true`, shared by every CGameRimExe* class).
    virtual bool Initialise() { return true; }
    virtual bool RegisterFunctions();                      // 0x001285F3
};

// ---- the running effect -------------------------------------------------------------------
// One emitter of a running effect (linked through +0x84). Commands 4 / 5 move
// its value at +0x28 towards a percentage of its first value (kept at +0x8C).
struct RimParticleEmitter {
    u8 m_00[0x28];
    f32 value;                    // 0x28: current value (hypothesis: emission rate)
    u8 m_2C[0x3C - 0x2C];
    f32 step;                     // 0x3C: change per frame
    f32 target;                   // 0x40: value to reach
    u8 m_44[0x84 - 0x44];
    RimParticleEmitter* next;     // 0x84
    u8 m_88[0x8C - 0x88];
    f32 base;                     // 0x8C: `value` when first changed (0: not yet)
};
PON_OFFSET(RimParticleEmitter, value, 0x28);
PON_OFFSET(RimParticleEmitter, step, 0x3C);
PON_OFFSET(RimParticleEmitter, next, 0x84);
PON_OFFSET(RimParticleEmitter, base, 0x8C);

// A running effect (returned by the effect spawner; 0x0013054B stops it).
struct RimParticleFx {
    u8 m_000[0x123];
    u8 m_flags123;                // 0x123: 2 set by command 4 (fade up), 1 by command 5 (fade down)
    u8 m_124[0x133 - 0x124];
    u8 m_flags133;                // 0x133: 0x10 for effects the player's actor carries
    u8 m_134[0x16C - 0x134];
    RimParticleEmitter* emitters; // 0x16C

    void Stop_0013054B(s32 force);                         // thiscall, ret 4
};
PON_OFFSET(RimParticleFx, m_flags123, 0x123);
PON_OFFSET(RimParticleFx, m_flags133, 0x133);
PON_OFFSET(RimParticleFx, emitters, 0x16C);

// ---- the particle object (second handler argument) ----------------------------------------
// The object a placed effect belongs to (+0x48: its level section).
struct RimParticleOwner {
    u8 m_00[0x48];
    void* section;                // 0x48
};
PON_OFFSET(RimParticleOwner, section, 0x48);

// An effect placed in the level.
struct RimParticle {
    s16 effect;                   // 0x00: effect id (-1: none)
    u8 m_flags02;                 // 0x02: 8 = stopped (StopParticle), 0x80 = disabled
    u8 m_03[0x08 - 0x03];
    RimParticleFx* fx;            // 0x08: the running effect
    u8 m_0C[0x14 - 0x0C];
    RimParticleOwner* owner;      // 0x14: NULL: the section comes from the script's track handle
};
PON_OFFSET(RimParticle, m_flags02, 0x02);
PON_OFFSET(RimParticle, fx, 0x08);
PON_OFFSET(RimParticle, owner, 0x14);

// The script instance's track handle (first handler argument, RimContext).
struct RimParticleContext {
    char name[0x18];              // printed with %s
    s32 trackHandle;              // 0x18: handle of the level section ("track handle")
};
PON_OFFSET(RimParticleContext, trackHandle, 0x18);
