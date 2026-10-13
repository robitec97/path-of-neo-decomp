// gameRimExeSpacewarp.h - CGameRimExeSpacewarp, the RIM command executor for
// space warp effects ("SPACEWARP"), and the view of the effect object its
// handlers use.
//
// File name: hypothesis after gameRimDialogLoader.cpp / CGameRimDialogLoader
// (Matrix\Shared\RIM), as for gameRimExeAI.cpp. The class name comes from RTTI
// (.?AVCGameRimExeSpacewarp@@, vftable 0x002A6AE8, base CRimExecuteClass); the
// handlers have no log messages: their names describe what they do.
#pragma once
#include <pon/pon.h>

#include "unknown/gameRimExeAI.h"
#include "unknown/gameRimExeParticle.h"

class CGameRimExeSpacewarp : public CRimExecuteClass {
public:
    CGameRimExeSpacewarp();                                // 0x0012A007
    // Slot 4 is 0x000A8D8C (`return true`, shared by every CGameRimExe* class).
    virtual bool Initialise() { return true; }
    virtual bool RegisterFunctions();                      // 0x0012A0D4
};

// ---- the space warp (second handler argument) ---------------------------------------------
// A running space warp effect (0x001357D5 releases it: clears its owner link
// and flag 0x40 of +0xAC).
struct RimSpacewarpFx {
    u8 m_00[0xB0];
    void* body;                   // 0xB0: removed from the collision world when stopped (hypothesis)

    void Release_001357D5();                               // thiscall
};
PON_OFFSET(RimSpacewarpFx, body, 0xB0);

// A space warp placed in the level (spawned by 0x000C0B61 like the placed
// particle effects of gameRimExeParticle.h).
struct RimSpacewarp {
    s32 effect;                   // 0x00: effect id (-1: none)
    u32 flags;                    // 0x04: 8 = stopped
    u8 m_08[0x0C - 0x08];
    RimSpacewarpFx* fx;           // 0x0C: the running effect
    u8 m_10[0x1C - 0x10];
    RimParticleOwner* owner;      // 0x1C: NULL: the section comes from the script's track handle
};
PON_OFFSET(RimSpacewarp, flags, 0x04);
PON_OFFSET(RimSpacewarp, fx, 0x0C);
PON_OFFSET(RimSpacewarp, owner, 0x1C);
