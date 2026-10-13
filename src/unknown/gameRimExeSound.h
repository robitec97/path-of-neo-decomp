// gameRimExeSound.h - CGameRimExeSound, the RIM command executor for sound
// ("SOUND": sound objects, IMS interactive music, reverb, presets, sequences,
// script sound banks, sound modes and mix manager programs), and the views of
// the NoisePilot3 (NP3) sound objects its handlers use.
//
// File name: hypothesis after gameRimDialogLoader.cpp / CGameRimDialogLoader
// (Matrix\Shared\RIM), as for gameRimExeAI.cpp. The class name comes from RTTI
// (.?AVCGameRimExeSound@@, vftable 0x002A658C, base CRimExecuteClass); handler
// names come from their RIM log messages ("RimPlaySoundObj()", "RimSetupIMS()",
// ...). Names of the NP3 methods are descriptive.
#pragma once
#include <pon/pon.h>

#include "unknown/gameRimExeAI.h"
#include "unknown/gameRimExeRim.h"

class CGameRimExeSound : public CRimExecuteClass {
public:
    CGameRimExeSound();                                    // 0x00129942
    // Slot 4 is 0x000A8D8C (`return true`, shared by every CGameRimExe* class).
    virtual bool Initialise() { return true; }
    virtual bool RegisterFunctions();                      // 0x00129EDD
};

// ---- NoisePilot3 -----------------------------------------------------------------------------
// The callback a sound bank load reports to (0x0012C5A7, rimRunTime module):
// states 0-2 clear the script's "loading" flag (CRim::flags 0x2000); state 2
// also forgets the bank (soundWad = -1).
typedef void (*RimWadCallback)(s32 state, s32 a2, CRim* rim);

// The NP3 sound engine (pointer at 0x002EA6D8, created by
// NP3_EnsureSoundEngine_00022E10; gameRimExeTrigger.h's RimTrigSound,
// RpgInterface.cpp's RpgSoundEngine). Methods are thiscall.
struct RimSoundEngine {
    // Plays sound `id` as kind 1 (preset) or 2 (sequence); *handle gets the
    // instance (ret 0x18).
    s32 Play_000CB7B3(s32 id, s32 kind, void* callback, void* user, s32 a5, s32* handle);
    // Loads a sound bank (WAD) asynchronously (ret 0x14).
    BOOL LoadWad_000CC2C6(const char* path, RimWadCallback callback, CRim* user, s32 a4, s32* handle);
    BOOL ActivateMode_000CC55C(s32 mode);                  // ret 4
    BOOL DeactivateMode_000CC577(s32 mode, s32 a2);        // ret 8
    // CNP3::update() ("CNP3::update(): ..." messages; ret 8).
    void Update_000CEFF0(f32 a, f32 b);
};

// IMS, the interactive music system (instance at 0x0030AC38; 0x000C87EE
// creates it on first use and returns it).
struct RimIMS {
    u8 m_000[0x1E0];
    s32 style;                    // 0x1E0: the style playing ("RimGetIsIMSStyle()")

    BOOL StartStyle_000C7EC8(s32 style, s32 segment, s32 loops);   // ret 0xC
    BOOL Stop_000C8342(s32 time);                                   // ret 4
    // Loads IMS project `project` from its three paths (ret 0x10).
    BOOL Setup_000C8521(const char* common, const char* ims, const char* name, u32 project);
    // 1 while a style plays (state 0x10 / 0x11).
    BOOL IsPlaying_000C78CC();
};
PON_OFFSET(RimIMS, style, 0x1E0);

// The reverb manager (instance at 0x0030ACC0; 0x000D8EA9 creates it on first
// use and returns it).
struct RimReverb {
    BOOL Start_000D86CF(s32 priority, s32 type, f32 wetness, s32 time);   // ret 0x10
    BOOL Stop_000D899E(s32 priority);                                     // ret 4
};

// The mix manager (pointer at 0x002EA6DC, created by 0x00022E2B;
// gameRimExeGlobal.cpp's SX2MixManView).
struct RimSoundMixMan {
    BOOL StartProgram_000D2F39(u32 program, s32 time, s32 a3);   // ret 0xC
    BOOL StopProgram_000D2FB5(u32 program, s32 time, s32 a3);    // ret 0xC
};

// NoisePilot3 singletons used while a sound bank loads (NoisePilot3/unknown's
// CDiskManFront and CSleeper; create() then the instance pointer).
struct RimDiskManFront {
    BOOL Update_000F4ECB(BOOL send);                       // CDiskManFront::update (ret 4)
};
struct RimSleeper {
    BOOL Sleep_000F0405(u32 microseconds);                 // CSleeper::sleep (ret 4)
};

// The sound objects command 0x17 stores (GamePointers +0x5C4, indexed).
struct RimSoundPointers {
    u8 m_000[0x5C4];
    void* soundObjects[1];        // 0x5C4: params[0] selects the slot (not checked)
};
PON_OFFSET(RimSoundPointers, soundObjects, 0x5C4);
