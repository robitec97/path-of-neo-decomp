// gameRimExeCamera.cpp - CGameRimExeCamera, the RIM script commands for
// cameras (0x00123213-0x00123A39).
//
// Bounds (observed): the CGameRimExeBgObj file ends with its RegisterFunctions
// at 0x00123212; this file's code runs from the constructor to
// CGameRimExeCamera::RegisterFunctions (0x0012390F-0x00123A39), followed by the
// CGameRimExeGlobal constructor (0x00123A3A). Its .rdata (the "CAMERA" name and
// four messages, 0x002A52B0-0x002A53DF) follows the CGameRimExeCamera vftable
// (0x002A5298). No __FILE__ string; the file name is a hypothesis.
//
// Every handler is `bool (RimContext*, void* obj, RimCommand*, RimParam*
// result)`; the second argument is the script's camera object (a trigger or a
// camera path), the first the script's instance (a trigger group for
// PlayRandomCamera). The cameras come from the viewport camera's blender
// (CCamBlender::FindCamera(id, create, blend frames)).
#include "gameRimExeCamera.h"

#include "unknown/RimTrace.h"

// ---- externals -------------------------------------------------------------------------
// Externals declared in gameRimExeAI.h (also referenced there).
PON_REF(0x0012B5F2, &RimLog_0012B5F2);
extern "C" int rand();

PON_REF(0x00039E07, &RimCamera_Show_00039E07);
PON_REF(0x00039622, &RimCamera_Release_00039622);
PON_REF(0x00039479, &RimCamera_SetActor_00039479);
PON_REF(0x000392AB, &RimCamera_Fn_000392AB);
PON_REF(0x00039356, &RimCamera_Fn_00039356);
PON_REF(0x00039E8F, &RimCamera_BlendPaths_00039E8F);
PON_REF(0x0016F111, &FlightCam_Empty_0016F111);
PON_REF(0x0005544B, &Fn_0005544B);
PON_REF(0x0030F7C0, &g_cameraActor_0030F7C0);

extern SXViewport* g_viewport;
PON_REF(0x002EEC5C, &g_viewport);

inline CCamBlender* Rim_CamBlender() {
    return g_viewport->camera.blender;
}

inline CRimCamera* Rim_RimCamera(bool create) {
    return (CRimCamera*)Rim_CamBlender()->FindCamera(11, create, 1.0f);
}

inline CFlightCam* Rim_FlightCamera(bool create) {
    return (CFlightCam*)Rim_CamBlender()->FindCamera(10, create, 20.0f);
}

inline RimCamLevel* Rim_CamLevel() {
    return (RimCamLevel*)g_gamePointers->m_13C;
}

// ---- test fixtures ---------------------------------------------------------------------
// Handler arguments: script instance 0x40000100, camera object 0x40100100 (or
// NULL), command 0x40200100 with its parameters at 0x40400000, result
// 0x40300100. "blend": the viewport 0x40880000 whose camera's blender is
// 0x40890000; FindCamera finds nothing or the camera 0x41000000.
// PON_FIXTURE cmd: poke=0x40200108:0x40400000
// PON_FIXTURE blend: use=cmd poke=0x002EEC5C:0x40880000 poke=0x408802AC:0x40890000
// PON_FIXTURE blend: stub=0x00054C97:{0|0x41000000|0x41000000}
// "paths": the level 0x40980000 with three camera paths at 0x40990000
// (handles 5, 6, 7; groups 1, 2, 1). ResetFlightCam and BlendPaths do not test
// the level pointer, so only SetActivePath (which does) also gets none.
// PON_FIXTURE paths: poke=0x002EEC54:0x40900000 poke=0x4090013C:0x40980000
// PON_FIXTURE paths: poke=0x40980050:{0|1|2|3} poke=0x409800A0:{0|0x40990000|0x40990000}
// PON_FIXTURE paths: poke=0x4099001C:5 poke=0x409900FC:6 poke=0x409901DC:7
// PON_FIXTURE paths: poke=0x40990020:int poke=0x40990100:int poke=0x409901E0:int
// PON_FIXTURE paths: poke=0x409900B0:1 poke=0x40990190:2 poke=0x40990270:{1|3}

// ---- CGameRimExeCamera -----------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00123213) CGameRimExeCamera::CGameRimExeCamera() : CRimExecuteClass("CAMERA") {
    m_numFunctions = 0x18;
}

// ---- command handlers ------------------------------------------------------------------
// 0x01: show the script's camera object on the RIM camera.
// PON_TEST: args=ptr,{0|0x40100100},ptr,ptr ret=bool use=blend
PON_FUNC(0x00123231) bool RimCam_PlayCamera(RimContext*, void* data, RimCommand*, RimParam*) {
    if (data != NULL)
        RimCamera_Show_00039E07(Rim_RimCamera(true), data, NULL, 0);
    return true;
}

// 0x07: show a random child of the script's trigger group (index rand() &
// (count - 1): only uniform for powers of two).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=blend poke=0x40000114:{0|1|2|4|3}
// PON_TEST: poke=0x40000124:0x40050000 poke=0x40050000:0x40060000 poke=0x40050004:0x40060100
// PON_TEST: poke=0x40050008:0x40060200 poke=0x4005000C:0x40060300 poke=0x40060020:{0|0x40070000}
// PON_TEST: poke=0x40060120:{0|0x40070100} poke=0x40060220:0x40070200 poke=0x40060320:0x40070300
PON_FUNC(0x00123264) bool RimCam_PlayRandomCamera(RimContext* ctx, void*, RimCommand*, RimParam*) {
    u32 count = ctx->numChildren;
    if (count == 0) {
        RimTrace("RIM PlayRandomCamera: camera group %s doesn't have any children\n", ctx);
    } else {
        void* object = ctx->children[rand() & (count - 1)]->trigger;
        if (object != NULL)
            RimCamera_Show_00039E07(Rim_RimCamera(true), object, NULL, 0);
    }
    return true;
}

// 0x02: back to the game camera: release the RIM camera, or (without one
// running) reset the follow camera's fov and roll.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=blend poke=0x4100008C:{0|1|-1}
PON_FUNC(0x001232C1) bool RimCam_GameCamera(RimContext*, void*, RimCommand*, RimParam*) {
    CRimCamera* rim = Rim_RimCamera(false);
    if (rim != NULL) {
        if (rim->m_8C == 0) {
            RimTrace("GAMECAMERA: calling gamecamera, but there wasn't a bg/rim camera active!!!\n");
            CFollowCamera2* follow = (CFollowCamera2*)Rim_CamBlender()->FindCamera(0, true, 1.0f);
            follow->ResetFov();
            follow->ResetRoll();
        } else {
            RimCamera_Release_00039622(rim);
            Fn_0005544B();
        }
    }
    return true;
}

// 0x03: enable (params[1] != 0) or disable the trigger params[0] as a camera
// trigger (trigger flag 0x200 = disabled, hypothesis).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd stub=0x00118C5F:{0|0x40700000|0x40700000}
// PON_TEST: poke=0x40400004:int poke=0x4040000C:{0|1|0x100} poke=0x40700030:int
PON_FUNC(0x0012332D) bool RimCam_EnableTrigger(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    s32 handle = params[0].i;
    bool enable = params[1].i != 0;
    RimTrigger* trigger = Rim_FindTrigger(handle, NULL);
    if (trigger == NULL)
        return false;
    if (enable)
        trigger->m_flags30 &= ~0x200;
    else
        trigger->m_flags30 |= 0x200;
    return true;
}

// 0x04: show the camera object and give the RIM camera the actor params[1]
// (flag params[2]).
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool seeds=128 use=blend
// PON_TEST: stub=0x00118B0A:{0|0x41100000} poke=0x4040000C:int poke=0x40400014:{0|1|0x100}
PON_FUNC(0x00123363) bool RimCam_PlayCameraOnActor(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    if (data != NULL) {
        CRimCamera* rim = Rim_RimCamera(true);
        RimCamera_Show_00039E07(rim, data, NULL, 0);
        RimActor* actor = Rim_FindActor(cmd->params[1].i, 0, 0);
        if (actor != NULL)
            RimCamera_SetActor_00039479(rim, actor, cmd->params[2].i != 0);
    }
    return true;
}

// 0x05: 0x000392AB(params[1]) on the RIM camera (with a camera object).
// PON_TEST: args=ptr,{0|0x40100100},ptr,ptr ret=bool use=blend poke=0x4040000C:int
PON_FUNC(0x001233C8) bool RimCam_Fn05(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    if (data != NULL)
        RimCamera_Fn_000392AB(Rim_RimCamera(true), cmd->params[1].i);
    return true;
}

// Index of the level's camera path with this handle, -1 without one.
inline s32 Rim_FindCamPathIndex(s32 handle) {
    RimCamLevel* level = Rim_CamLevel();
    RimCamPath* paths = level->camPaths;
    s32 count = level->numCamPaths;
    for (s32 i = 0; i < count; i++) {
        if (paths[i].handle == handle)
            return i;
    }
    return -1;
}

// 0x09: start the flight camera on the path params[0] at time params[1] with
// speed params[2] percent, not looping.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=blend use=paths poke=0x40400004:{5|6|7|9}
// PON_TEST: poke=0x4040000C:int poke=0x40400014:int
PON_FUNC(0x001233FD) bool RimCam_ResetFlightCam(RimContext*, void*, RimCommand* cmd, RimParam*) {
    s32 handle = cmd->params[0].i;
    RimCamLevel* level = Rim_CamLevel();
    if (level->camPaths == NULL)
        return true;
    s32 index = Rim_FindCamPathIndex(handle);
    if (index == -1) {
        RimTrace("ResetFlightCam: Couldn't find the camera you were looking for\n");
        return true;
    }
    CFlightCam* flight = Rim_FlightCamera(true);
    if (flight == NULL)
        return false;
    flight->Start(index, (f32)cmd->params[1].i);
    flight->SetSpeed(cmd->params[2].i, 0);
    flight->m_C3 = 0;
    return true;
}

// 0x0B: flight camera speed params[0] percent over params[1] frames.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=blend poke=0x40400004:int poke=0x4040000C:int
PON_FUNC(0x001234AE) bool RimCam_FlightCamSpeed(RimContext*, void*, RimCommand* cmd, RimParam*) {
    CFlightCam* flight = Rim_FlightCamera(false);
    if (flight == NULL)
        return false;
    flight->SetSpeed(cmd->params[0].i, cmd->params[1].i);
    return true;
}

// 0x0C: flight camera fov params[0] over params[1] frames.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=blend poke=0x40400004:float poke=0x4040000C:int
PON_FUNC(0x001234EA) bool RimCam_FlightCamFov(RimContext*, void*, RimCommand* cmd, RimParam*) {
    CFlightCam* flight = Rim_FlightCamera(false);
    if (flight == NULL)
        return false;
    flight->SetFov(cmd->params[0].f, cmd->params[1].i);
    return true;
}

// 0x0A: switch from the RIM camera to the flight camera (tunable 1 = 0).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=blend poke=0x4100008C:{0|1|-1}
PON_FUNC(0x0012352A) bool RimCam_FlightCamera(RimContext*, void*, RimCommand*, RimParam*) {
    CRimCamera* rim = Rim_RimCamera(false);
    if (rim != NULL) {
        if (rim->m_8C == 0) {
            RimTrace("FlightCamera: calling FlightCamera, but there wasn't a bg/rim camera active!!!\n");
            Rim_CamBlender()->FindCamera(10, true, 1.0f);
        } else {
            CFlightCam* flight = (CFlightCam*)Rim_CamBlender()->FindCamera(10, true, 1.0f);
            if (flight != NULL)
                flight->SetTunable(1, 0.0f);
            RimCamera_Release_00039622(rim);
        }
    }
    return true;
}

// 0x0D: show the camera object following the camera actor (or the player).
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool seeds=128 use=blend
// PON_TEST: poke=0x0030F7C0:{0|0x40600000|0x40600000} poke=0x40600000:{0|0x41100000}
// PON_TEST: poke=0x002EEC54:0x40900000 poke=0x40900144:0x41200000
PON_FUNC(0x001235B1) bool RimCam_FollowCameraActor(RimContext*, void* data, RimCommand*, RimParam*) {
    if (data == NULL)
        return true;
    if (g_cameraActor_0030F7C0 == NULL) {
        CRimCamera* rim = Rim_RimCamera(true);
        RimCamera_Show_00039E07(rim, data, (RimActor*)g_gamePointers->playerActor, 1);
    } else {
        RimActor* actor = *g_cameraActor_0030F7C0;
        if (actor != NULL)
            RimCamera_Show_00039E07(Rim_RimCamera(true), data, actor, 1);
    }
    return true;
}

// 0x0E: follow camera fov params[0] over params[1] frames.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=blend poke=0x40400004:float poke=0x4040000C:int
PON_FUNC(0x00123626) bool RimCam_GameCamFov(RimContext*, void*, RimCommand* cmd, RimParam*) {
    CFollowCamera2* follow = (CFollowCamera2*)Rim_CamBlender()->FindCamera(0, false, 1.0f);
    if (follow != NULL)
        follow->SetFov(cmd->params[0].f, cmd->params[1].i);
    return true;
}

// 0x0F: follow camera roll params[0] over params[1] frames.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=blend poke=0x40400004:float poke=0x4040000C:int
PON_FUNC(0x0012365F) bool RimCam_GameCamRoll(RimContext*, void*, RimCommand* cmd, RimParam*) {
    CFollowCamera2* follow = (CFollowCamera2*)Rim_CamBlender()->FindCamera(0, false, 1.0f);
    if (follow != NULL)
        follow->SetRoll(cmd->params[0].f, cmd->params[1].i);
    return true;
}

// 0x14: a flight camera call that is empty in this build (params[0] float,
// params[1]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=blend poke=0x40400004:float poke=0x4040000C:int
PON_FUNC(0x00123698) bool RimCam_FlightCam14(RimContext*, void*, RimCommand* cmd, RimParam*) {
    CFlightCam* flight = Rim_FlightCamera(false);
    if (flight == NULL)
        return false;
    FlightCam_Empty_0016F111(flight, cmd->params[0].f, cmd->params[1].i);
    return true;
}

// 0x10: set two values of the trigger-tracking camera (camera 2).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=blend poke=0x40400004:int poke=0x4040000C:int
PON_FUNC(0x001236D8) bool RimCam_TrackCamera(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimTrackCamera* track = (RimTrackCamera*)Rim_CamBlender()->FindCamera(2, false, 1.0f);
    if (track != NULL) {
        track->m_9C = cmd->params[0].i;
        track->m_98 = cmd->params[1].i;
    }
    return true;
}

// 0x11: make the camera path the active one of its group (flag 8; the other
// paths of the group lose it) or not.
// PON_TEST: args=ptr,{0|0x40990000|0x409900E0|0x40100100},ptr,ptr ret=bool seeds=256 use=cmd use=paths
// PON_TEST: poke=0x4040000C:{0|1|0x100} poke=0x401001B0:{1|2} poke=0x4090013C:{0x40980000|0x40980000|0}
PON_FUNC(0x00123715) bool RimCam_SetActivePath(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    RimCamPath* path = (RimCamPath*)data;
    if (path == NULL)
        return true;
    if (cmd->params[1].i != 0)
        path->flags |= 8;
    else
        path->flags &= ~8;
    s32 group = path->group;
    if (cmd->params[1].i != 0) {
        RimCamLevel* level = Rim_CamLevel();
        if (level != NULL) {
            RimCamPath* other = level->camPaths;
            for (s32 i = 0; i < level->numCamPaths; i++, other++) {
                if (other != path && other->group == group)
                    other->flags &= ~8;
                level = Rim_CamLevel();
            }
        }
    }
    return true;
}

// 0x12: 0x00039356(params[0] float, params[1]) on the RIM camera.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=blend poke=0x40400004:float poke=0x4040000C:int
PON_FUNC(0x0012378B) bool RimCam_RimCamera12(RimContext*, void*, RimCommand* cmd, RimParam*) {
    CRimCamera* rim = Rim_RimCamera(false);
    if (rim != NULL)
        RimCamera_Fn_00039356(rim, cmd->params[0].f, cmd->params[1].i);
    return true;
}

// 0x15: flight camera roll mode params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=blend poke=0x40400004:int
PON_FUNC(0x001237C4) bool RimCam_FlightCamRollMode(RimContext*, void*, RimCommand* cmd, RimParam*) {
    CFlightCam* flight = Rim_FlightCamera(false);
    if (flight == NULL)
        return false;
    flight->SetRollMode(cmd->params[0].i);
    return true;
}

// 0x16: reset the flight camera's fov (-1) over params[0] frames.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=blend poke=0x40400004:int
PON_FUNC(0x001237FD) bool RimCam_FlightCamResetFov(RimContext*, void*, RimCommand* cmd, RimParam*) {
    CFlightCam* flight = Rim_FlightCamera(false);
    if (flight == NULL)
        return false;
    flight->SetFov(-1.0f, cmd->params[0].i);
    return true;
}

// 0x13: blend the RIM camera between the camera paths params[0] and params[1]
// (params[2] passed on) when both exist.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=256 use=blend use=paths poke=0x40400004:{5|6|7|9}
// PON_TEST: poke=0x4040000C:{5|6|7|9} poke=0x40400014:int
PON_FUNC(0x00123840) bool RimCam_BlendPaths(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    s32 handleA = params[0].i;
    s32 handleB = params[1].i;
    s32 frames = params[2].i;
    RimCamLevel* level = Rim_CamLevel();
    RimCamPath* path = level->camPaths;
    s32 count = level->numCamPaths;
    RimCamPath* a = NULL;
    RimCamPath* b = NULL;
    for (s32 i = 0; i < count; i++, path++) {
        if (path->handle == handleA)
            a = path;
        else if (path->handle == handleB)
            b = path;
    }
    if (a != NULL && b != NULL)
        RimCamera_BlendPaths_00039E8F(Rim_RimCamera(true), b, a, frames);
    return true;
}

// 0x17: follow camera flag +0x96 (params[0]) and, when set, its +0x9C
// (params[1], hypothesis: a distance).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=blend poke=0x40400004:{0|1|0x100} poke=0x4040000C:float
PON_FUNC(0x001238CA) bool RimCam_GameCamDistance(RimContext*, void*, RimCommand* cmd, RimParam*) {
    CFollowCamera2* follow = (CFollowCamera2*)Rim_CamBlender()->FindCamera(0, false, 1.0f);
    if (follow != NULL) {
        u8 on = cmd->params[0].i != 0;
        follow->m_96 = on;
        if (on)
            follow->m_9C = cmd->params[1].f;
    }
    return true;
}

// ---- registration ------------------------------------------------------------------------
// vftable slot 5: registers the handler of every CAMERA command (ids 1-0x17
// without 6 and 8) through the virtual SetFunction.
// PON_TEST: conv=thiscall ret=bool poke=0x4F000100:0x002A5298
PON_FUNC(0x0012390F) bool CGameRimExeCamera::RegisterFunctions() {
    SetFunction(0x01, RimCam_PlayCamera);
    SetFunction(0x02, RimCam_GameCamera);
    SetFunction(0x03, RimCam_EnableTrigger);
    SetFunction(0x04, RimCam_PlayCameraOnActor);
    SetFunction(0x05, RimCam_Fn05);
    SetFunction(0x07, RimCam_PlayRandomCamera);
    SetFunction(0x09, RimCam_ResetFlightCam);
    SetFunction(0x0A, RimCam_FlightCamera);
    SetFunction(0x0B, RimCam_FlightCamSpeed);
    SetFunction(0x0C, RimCam_FlightCamFov);
    SetFunction(0x0D, RimCam_FollowCameraActor);
    SetFunction(0x0E, RimCam_GameCamFov);
    SetFunction(0x0F, RimCam_GameCamRoll);
    SetFunction(0x10, RimCam_TrackCamera);
    SetFunction(0x11, RimCam_SetActivePath);
    SetFunction(0x12, RimCam_RimCamera12);
    SetFunction(0x13, RimCam_BlendPaths);
    SetFunction(0x14, RimCam_FlightCam14);
    SetFunction(0x15, RimCam_FlightCamRollMode);
    SetFunction(0x16, RimCam_FlightCamResetFov);
    SetFunction(0x17, RimCam_GameCamDistance);
    return true;
}
