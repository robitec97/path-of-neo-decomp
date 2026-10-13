// gameRimExeLight.h - CGameRimExeLight, the RIM command executor for level
// lights ("LIGHT"), and the views of the light objects its handlers use.
//
// File name: hypothesis after gameRimDialogLoader.cpp / CGameRimDialogLoader
// (Matrix\Shared\RIM), as for gameRimExeAI.cpp. The class name comes from RTTI
// (.?AVCGameRimExeLight@@, vftable 0x002A5AA0, base CRimExecuteClass); the
// handlers have no log messages: their names describe what they do.
#pragma once
#include <pon/pon.h>

#include "unknown/gameRimExeAI.h"
#include "unknown/gameRimExeBgObj.h"

class CGameRimExeLight : public CRimExecuteClass {
public:
    CGameRimExeLight();                                    // 0x001280C5
    // Slot 4 is 0x000A8D8C (`return true`, shared by every CGameRimExe* class).
    virtual bool Initialise() { return true; }
    virtual bool RegisterFunctions();                      // 0x0012825D
};

// ---- the light (second handler argument) --------------------------------------------------
// A light of the level (0x1DC bytes, in the zones' light arrays).
struct RimLight {
    u32 flags;                    // 0x00: bit 0 set by command 1, cleared by command 2 (on, hypothesis)
    s32 handle;                   // 0x04: the handle scripts use
    u8 m_008[0x104 - 0x08];
    u32 textureCrc;               // 0x104: resource looked up (type 0x20) for the movie command
    u8 m_108[0x1DC - 0x108];
};
PON_SIZE(RimLight, 0x1DC);
PON_OFFSET(RimLight, handle, 0x04);
PON_OFFSET(RimLight, textureCrc, 0x104);

// The light fields of a level zone (gameRimExeAI.h's RimZone, 0xF0 bytes).
struct RimLightZone {
    u8 m_00[0x44];
    s32 numLights;                // 0x44
    u8 m_48[0x70 - 0x48];
    RimLight* lights;             // 0x70
    u8 m_74[0xF0 - 0x74];
};
PON_SIZE(RimLightZone, 0xF0);
PON_OFFSET(RimLightZone, numLights, 0x44);
PON_OFFSET(RimLightZone, lights, 0x70);

// A colour passed by value (one byte per component).
struct RimLightColour {
    u8 r, g, b, a;
};

// ---- helpers of this file ---------------------------------------------------------------
RimLight* Rim_FindLight(s32 handle);                       // 0x001280E3
