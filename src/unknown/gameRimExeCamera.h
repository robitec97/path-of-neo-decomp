// gameRimExeCamera.h - CGameRimExeCamera, the RIM command executor for cameras
// ("CAMERA"), and the views of the camera objects its command handlers use.
//
// File name: hypothesis after gameRimDialogLoader.cpp / CGameRimDialogLoader
// (Matrix\Shared\RIM), as for gameRimExeAI.cpp. The class name comes from RTTI
// (.?AVCGameRimExeCamera@@, vftable 0x002A5298, base CRimExecuteClass); handler
// names come from their RIM log messages where they have one, else from what
// they do. The cameras are AnimEd's (AnimEd/Camera.h): the blender's camera 0
// (CFollowCamera2), 2 (CTrackTriggerCamera), 10 (CFlightCam) and 11 (CRimCamera).
#pragma once
#include <pon/pon.h>

#include "AnimEd/Camera.h"
#include "unknown/gameRimExeAI.h"

class CGameRimExeCamera : public CRimExecuteClass {
public:
    CGameRimExeCamera();                                   // 0x00123213
    // Slot 4 is 0x000A8D8C (`return true`, shared by every CGameRimExe* class).
    virtual bool Initialise() { return true; }
    virtual bool RegisterFunctions();                      // 0x0012390F
};

// ---- views ------------------------------------------------------------------------------
// The level's camera paths (GamePointers::m_13C; SX3Player.h's GamePointers13C,
// gameRimExeAI.h's RimLevel).
struct RimCamLevel {
    u8 m_00[0x50];
    s32 numCamPaths;              // 0x50
    u8 m_54[0xA0 - 0x54];
    struct RimCamPath* camPaths;  // 0xA0: 0xE0 bytes each (AnimEd/Camera.h's CamPath)
};
PON_OFFSET(RimCamLevel, numCamPaths, 0x50);
PON_OFFSET(RimCamLevel, camPaths, 0xA0);

// A camera path seen by the camera commands (AnimEd/Camera.h's CamPath).
struct RimCamPath {
    u8 m_00[0x1C];
    s32 handle;                   // 0x1C: the handle scripts use
    u32 flags;                    // 0x20: CamPath::m_20; 8 = the active path of its group
    u8 m_24[0xB0 - 0x24];
    s32 group;                    // 0xB0: paths of one group exclude each other (CamPath "curve 8")
    u8 m_B4[0xE0 - 0xB4];
};
PON_SIZE(RimCamPath, 0xE0);
PON_OFFSET(RimCamPath, flags, 0x20);
PON_OFFSET(RimCamPath, group, 0xB0);

// CTrackTriggerCamera (camera 2) fields set by command 0x10.
struct RimTrackCamera {
    u8 m_00[0x98];
    s32 m_98;                     // 0x98: params[1]
    s32 m_9C;                     // 0x9C: params[0]
};
PON_OFFSET(RimTrackCamera, m_98, 0x98);

// CRimCamera (camera 11) methods in another file (0x00039xxx; thiscall).
// Shows camera object `object` (a trigger or path of the script), following
// `actor` (or none); `flag` 1 when following the camera actor (hypothesis).
void __thiscall RimCamera_Show_00039E07(CRimCamera* cam, void* object, RimActor* actor, s32 flag);
// Fades the camera out (FadeOut + CCamBlender::RequestReset).
void __thiscall RimCamera_Release_00039622(CRimCamera* cam);
void __thiscall RimCamera_SetActor_00039479(CRimCamera* cam, RimActor* actor, bool flag);
void __thiscall RimCamera_Fn_000392AB(CRimCamera* cam, s32 a);
void __thiscall RimCamera_Fn_00039356(CRimCamera* cam, f32 a, s32 b);
// Blends between two camera paths (from, to, frames; hypothesis).
void __thiscall RimCamera_BlendPaths_00039E8F(CRimCamera* cam, RimCamPath* to, RimCamPath* from, s32 frames);
// A CFlightCam method that is empty in this build (identical-code folding with
// other `ret 8` functions).
void __thiscall FlightCam_Empty_0016F111(CFlightCam* cam, f32 a, s32 b);
