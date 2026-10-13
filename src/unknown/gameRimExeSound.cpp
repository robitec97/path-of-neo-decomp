// gameRimExeSound.cpp - CGameRimExeSound, the RIM script commands for sound
// (0x00129446-0x0012A006).
//
// Bounds (observed): CGameRimExeRim::RegisterFunctions ends at 0x00129445; the
// handlers from 0x00129446 are registered only by
// CGameRimExeSound::RegisterFunctions (0x00129EDD-0x0012A006, RTTI vftable slot
// 5), and the CGameRimExeSpacewarp constructor follows (0x0012A007). Unlike
// the other command files, the constructor (0x00129942) is not this file's
// first function: eleven handlers precede it. .rdata agrees: their strings
// (0x002A5E84-0x002A6587) come before the CGameRimExeSound COL / vftable
// (0x002A6588 / 0x002A658C), the "SOUND" name and the later handlers' strings
// after it, as if the file defined those handlers above the constructor
// (inferred; a separate file for them cannot be ruled out). No __FILE__
// string; the file name is a hypothesis.
//
// Every handler is `bool (RimContext*, void* obj, RimCommand*, RimParam*
// result)`. The handlers check the number and types of their parameters and
// log a message for each failure; music (IMS) and sound banks depend on
// DebugSettings +0x2E0 (sound on).
#include "gameRimExeSound.h"

// ---- externals -------------------------------------------------------------------------
// Externals declared in gameRimExeAI.h (also referenced there).
PON_REF(0x0012B5F2, &RimLog_0012B5F2);
PON_REF(0x00118D72, &Rim_FindRim);
PON_REF(0x00022E10, &NP3_EnsureSoundEngine_00022E10);
PON_REF(0x002EED30, &g_flags_002EED30);
extern "C" {
int sprintf(char* buffer, const char* format, ...);
char* strrchr(const char* s, int c);
}

PON_REF(0x000CB7B3, &RimSoundEngine::Play_000CB7B3);
PON_REF(0x000CC2C6, &RimSoundEngine::LoadWad_000CC2C6);
PON_REF(0x000CC55C, &RimSoundEngine::ActivateMode_000CC55C);
PON_REF(0x000CC577, &RimSoundEngine::DeactivateMode_000CC577);
PON_REF(0x000CEFF0, &RimSoundEngine::Update_000CEFF0);
extern RimSoundEngine* g_soundEngine_002EA6D8;
PON_REF(0x002EA6D8, &g_soundEngine_002EA6D8);
void RimLoadWadCallback_0012C5A7(s32 state, s32 a2, CRim* rim);
PON_REF(0x0012C5A7, &RimLoadWadCallback_0012C5A7);

PON_REF(0x000C7EC8, &RimIMS::StartStyle_000C7EC8);
PON_REF(0x000C8342, &RimIMS::Stop_000C8342);
PON_REF(0x000C8521, &RimIMS::Setup_000C8521);
PON_REF(0x000C78CC, &RimIMS::IsPlaying_000C78CC);
RimIMS* IMS_GetInstance_000C87EE();
PON_REF(0x000C87EE, &IMS_GetInstance_000C87EE);
// The IMS projects: 0x20-byte names and their number.
extern char (*g_imsProjects_0030AC30)[0x20];
PON_REF(0x0030AC30, &g_imsProjects_0030AC30);
extern u32 g_imsProjectCount_0030AC34;
PON_REF(0x0030AC34, &g_imsProjectCount_0030AC34);

PON_REF(0x000D86CF, &RimReverb::Start_000D86CF);
PON_REF(0x000D899E, &RimReverb::Stop_000D899E);
RimReverb* Reverb_GetInstance_000D8EA9();
PON_REF(0x000D8EA9, &Reverb_GetInstance_000D8EA9);

PON_REF(0x000D2F39, &RimSoundMixMan::StartProgram_000D2F39);
PON_REF(0x000D2FB5, &RimSoundMixMan::StopProgram_000D2FB5);
bool MixMan_Ensure_00022E2B();
PON_REF(0x00022E2B, &MixMan_Ensure_00022E2B);
extern RimSoundMixMan* g_soundMixMan_002EA6DC;
PON_REF(0x002EA6DC, &g_soundMixMan_002EA6DC);

PON_REF(0x000F4ECB, &RimDiskManFront::Update_000F4ECB);
PON_REF(0x000F0405, &RimSleeper::Sleep_000F0405);
BOOL DiskManFront_Create_0002CD82();
PON_REF(0x0002CD82, &DiskManFront_Create_0002CD82);
extern RimDiskManFront* g_diskManFront_002EB708;
PON_REF(0x002EB708, &g_diskManFront_002EB708);
BOOL Sleeper_Create_0002BEFB();
PON_REF(0x0002BEFB, &Sleeper_Create_0002BEFB);
extern RimSleeper* g_sleeper_002EB6A4;
PON_REF(0x002EB6A4, &g_sleeper_002EB6A4);

// Fires (on 1) or stops (0) a level sound object (0x000C0B2C, cdecl).
BOOL SoundObj_Fire_000C0B2C(void* obj, s32 on);
PON_REF(0x000C0B2C, &SoundObj_Fire_000C0B2C);

inline bool Rim_SoundOn() {
    return g_debugSettings->m_2E0 != 0;
}

// Waits until the running script's sound bank has loaded (the load callback
// clears CRim::flags 0x2000), playing mix manager program 0x5D meanwhile.
// Written out in both loading handlers (an inline helper, hypothesis).
inline void Rim_WaitForSoundBank(RimSoundEngine* engine) {
    DiskManFront_Create_0002CD82();
    RimDiskManFront* disk = g_diskManFront_002EB708;
    Sleeper_Create_0002BEFB();
    RimSleeper* sleeper = g_sleeper_002EB6A4;
    MixMan_Ensure_00022E2B();
    RimSoundMixMan* mix = g_soundMixMan_002EA6DC;
    mix->StartProgram_000D2F39(0x5D, 0, 0);
    while (g_currentRim->flags & 0x2000) {
        engine->Update_000CEFF0(1.0f, 1.0f);
        disk->Update_000F4ECB(1);
        sleeper->Sleep_000F0405(0x8234);
    }
    mix->StopProgram_000D2FB5(0x5D, -1, 0);
}

// ---- test fixtures ---------------------------------------------------------------------
// Handler arguments: script instance 0x40000100, sound object 0x40100100 (or
// NULL), command 0x40200100 (numParams at +6) with its parameters at
// 0x40400000, result 0x40300100. "on": debug settings 0x40800000 with the
// sound switch (+0x2E0).
// PON_FIXTURE cmd: poke=0x40200108:0x40400000
// PON_FIXTURE on: poke=0x002EF594:0x40800000 poke=0x408002E0:{1|1|0|0x100}
// "ims": the IMS instance 0x40500000 (playing style at +0x1E0).
// PON_FIXTURE ims: stub=0x000C87EE:0x40500000 poke=0x405001E0:{3|-1|0x2B}

// ---- command handlers (before the constructor) -----------------------------------------
// 0x01: "RimPlaySoundObj()": fire the sound object.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool stub=0x000C0B2C:{0|1|0x100}
PON_FUNC(0x00129446) bool RimSound_PlaySoundObj(RimContext*, void* data, RimCommand*, RimParam*) {
    const char* message;
    if (data == NULL) {
        message = "RimPlaySoundObj():  Unable to find sound object!\n";
    } else {
        if (SoundObj_Fire_000C0B2C(data, 1))
            return true;
        message = "RimPlaySoundObj():  Failed to fire sound object!\n";
    }
    RimLog_0012B5F2(message);
    return false;
}

// 0x07: "RimStopSoundObj()": stop the sound object.
// PON_TEST: args=ptr,{0|0x40100100|0x40100100},ptr,ptr ret=bool stub=0x000C0B2C:{0|1|0x100}
PON_FUNC(0x00129476) bool RimSound_StopSoundObj(RimContext*, void* data, RimCommand*, RimParam*) {
    const char* message;
    if (data == NULL) {
        message = "RimStopSoundObj():  Unable to find sound object!\n";
    } else {
        if (SoundObj_Fire_000C0B2C(data, 0))
            return true;
        message = "RimStopSoundObj():  Failed to stop sound object!\n";
    }
    RimLog_0012B5F2(message);
    return false;
}

// 0x0E and 0x0F: "RimSetupIMS()": load IMS project params[0] (an index into
// the project table, unsigned) from "common\Sound\IMS_<name>",
// "Sound\IMS\IMS_<name>" and "Sound\IMS\<name>".
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cmd poke=0x40200104:{0x10000|0x10000|0|0x20000}
// PON_TEST: poke=0x40400000:{1|1|1|2} poke=0x40400004:{0|1|5|6|-1} poke=0x0030AC34:{6|2|0}
// PON_TEST: poke=0x0030AC30:0x40600000 stub=0x000C87EE:0x40500000 stub=0x000C8521:{0|1|0x100}
PON_FUNC(0x001294A6) bool RimSound_SetupIMS(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->numParams != 1) {
        RimLog_0012B5F2("RimSetupIMS():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* params = cmd->params;
    if (params[0].type != 1) {
        RimLog_0012B5F2("RimSetupIMS():  Incorrect parameter type!\n");
        return false;
    }
    u32 project = params[0].i;
    if (project >= g_imsProjectCount_0030AC34) {
        RimLog_0012B5F2("RimSetupIMS():  Invalid IMS Project ID!\n");
        return false;
    }
    char common[0x60] = "";
    char ims[0x60] = "";
    char name[0x60] = "";
    sprintf(common, "common\\Sound\\IMS_%s", g_imsProjects_0030AC30[project]);
    sprintf(ims, "Sound\\IMS\\IMS_%s", g_imsProjects_0030AC30[project]);
    sprintf(name, "Sound\\IMS\\%s", g_imsProjects_0030AC30[project]);
    if (!IMS_GetInstance_000C87EE()->Setup_000C8521(common, ims, name, project)) {
        RimLog_0012B5F2("RimSetupIMS():  Failed to setup IMS!\n");
        return false;
    }
    return true;
}

// 0x10: "RimStartIMSEx()": play IMS style params[0] (-1 or 0-0x2B) from
// segment params[1] (1-0x48) with at most params[2] loops (-1-0xFFFF).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=256 use=cmd poke=0x40200104:{0x30000|0x30000|0x30000|0x20000}
// PON_TEST: poke=0x40400000:{1|1|1|1|2} poke=0x40400008:{1|1|1|1|0} poke=0x40400010:{1|1|1|1|2}
// PON_TEST: poke=0x40400004:{-1|0|0x2B|7|0x2C|-2} poke=0x4040000C:{1|0x48|5|0|0x49|-1}
// PON_TEST: poke=0x40400014:{-1|0|0xFFFF|9|0x10000|-2} use=ims stub=0x000C7EC8:{0|1|0x100}
PON_FUNC(0x001295B5) bool RimSound_StartIMSEx(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->numParams != 3) {
        RimLog_0012B5F2("RimStartIMSEx():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* params = cmd->params;
    if (params[0].type != 1 || params[1].type != 1 || params[2].type != 1) {
        RimLog_0012B5F2("RimStartIMSEx():  Incorrect parameter type!\n");
        return false;
    }
    s32 style = params[0].i;
    if (style != -1 && (style < 0 || style > 0x2B)) {
        RimLog_0012B5F2("RimStartIMSEx():  Invalid IMS style %i!\n", style);
        return false;
    }
    s32 segment = params[1].i;
    if (segment < 1 || segment > 0x48) {
        RimLog_0012B5F2("RimStartIMSEx():  Invalid IMS starting segment ID %i!\n", segment);
        return false;
    }
    segment--;
    s32 loops = params[2].i;
    if (loops < -1 || loops > 0xFFFF) {
        RimLog_0012B5F2("RimStartIMSEx():  Invalid IMS max loop count %i\n", loops);
        return false;
    }
    if (loops == -1)
        loops = -1;
    if (!IMS_GetInstance_000C87EE()->StartStyle_000C7EC8(style, segment, loops)) {
        RimLog_0012B5F2("RimStartIMSEx():  Failed to play IMS style %i!\n", style);
        return false;
    }
    return true;
}

// 0x04: "RimStartIMS()": play IMS style params[0] (-1 or 0-0x2B) from the
// start, looping without limit.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cmd poke=0x40200104:{0x10000|0x10000|0x10000|0}
// PON_TEST: poke=0x40400000:{1|1|1|1|2} poke=0x40400004:{-1|0|0x2B|7|0x2C|-2} use=ims
// PON_TEST: stub=0x000C7EC8:{0|1|0x100}
PON_FUNC(0x0012965E) bool RimSound_StartIMS(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->numParams != 1) {
        RimLog_0012B5F2("RimStartIMS():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* params = cmd->params;
    if (params[0].type != 1) {
        RimLog_0012B5F2("RimStartIMS():  Incorrect parameter type!\n");
        return false;
    }
    s32 style = params[0].i;
    if (style != -1 && (style < 0 || style > 0x2B)) {
        RimLog_0012B5F2("RimStartIMS():  Invalid IMS style %i!\n", style);
        return false;
    }
    if (!IMS_GetInstance_000C87EE()->StartStyle_000C7EC8(style, 0, -1)) {
        RimLog_0012B5F2("RimStartIMS():  Failed to play IMS style %i!\n", style);
        return false;
    }
    return true;
}

// 0x03: "RimStopIMS()": stop the music over params[0] (-1: default).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cmd poke=0x40200104:{0x10000|0x10000|0x10000|0x20000}
// PON_TEST: poke=0x40400000:{1|1|1|1|0} poke=0x40400004:{-1|0|30|-2|0x80000000} use=ims
// PON_TEST: stub=0x000C8342:{0|1|0x100}
PON_FUNC(0x001296CA) bool RimSound_StopIMS(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->numParams != 1) {
        RimLog_0012B5F2("RimStopIMS():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* params = cmd->params;
    if (params[0].type != 1) {
        RimLog_0012B5F2("RimStopIMS():  Incorrect parameter type!\n");
        return false;
    }
    s32 time = params[0].i;
    if (time < -1) {
        RimLog_0012B5F2("RimStopIMS():  Invalid time %i!\n", time);
        return false;
    }
    if (time == -1)
        time = -1;
    if (!IMS_GetInstance_000C87EE()->Stop_000C8342(time)) {
        RimLog_0012B5F2("RimStopIMS():  Failed to stop IMS!\n");
        return false;
    }
    return true;
}

// 0x0B: "RimGetIsIMSStyle()": whether IMS plays style params[0] (int result;
// 1 while sound is off).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cmd use=on use=ims
// PON_TEST: poke=0x40200104:{0x10000|0x10000|0x10000|0x20000} poke=0x40400000:{1|1|1|1|0}
// PON_TEST: poke=0x40400004:{3|-1|0x2B|4}
PON_FUNC(0x00129728) bool RimSound_GetIsIMSStyle(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    if (cmd->numParams != 1) {
        RimLog_0012B5F2("RimGetIsIMSStyle():  Incorrect number of parameters!\n");
        return false;
    }
    if (cmd->params[0].type != 1) {
        RimLog_0012B5F2("RimGetIsIMSStyle():  Incorrect parameter type passed!\n");
        return false;
    }
    if (!Rim_SoundOn())
        result->i = 1;
    else
        result->i = IMS_GetInstance_000C87EE()->style == cmd->params[0].i;
    return true;
}

// 0x0D: "RimGetIsIMSPlaying()": whether IMS plays (int result; 0 while sound
// is off).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cmd use=on use=ims
// PON_TEST: poke=0x40200104:{0|0|0|0x10000} stub=0x000C78CC:{0|1|2|0x100}
PON_FUNC(0x00129794) bool RimSound_GetIsIMSPlaying(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    if (cmd->numParams != 0) {
        RimLog_0012B5F2("RimGetIsIMSPlaying():  Incorrect number of parameters!\n");
        return false;
    }
    if (Rim_SoundOn())
        result->i = IMS_GetInstance_000C87EE()->IsPlaying_000C78CC() == 1;
    return true;
}

// 0x05: "RimStartReverb()": reverb of priority params[0] (0-7) and type
// params[1] (0-6), wetness params[2] (float, 0-1; NaN passes) over params[3]
// (>= 0) frames.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=512 use=cmd poke=0x40200104:{0x40000|0x40000|0x40000|0x30000}
// PON_TEST: poke=0x40400000:{1|1|1|1|0} poke=0x40400008:{1|1|1|1|2} poke=0x40400010:{2|2|2|2|1}
// PON_TEST: poke=0x40400018:{1|1|1|1|2} poke=0x40400004:{0|7|3|8|-1} poke=0x4040000C:{0|6|2|7|-1}
// PON_TEST: poke=0x40400014:{0|0x3F800000|0x3F000000|0x3F800001|0xBF800000|0x80000000|0x7FC00000}
// PON_TEST: poke=0x4040001C:{0|30|-1|0x7FFFFFFF} stub=0x000D8EA9:0x40500000 stub=0x000D86CF:{0|1|0x100}
PON_FUNC(0x001297E4) bool RimSound_StartReverb(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->numParams != 4) {
        RimLog_0012B5F2("RimStartReverb():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* params = cmd->params;
    if (params[0].type != 1 || params[1].type != 1 || params[2].type != 2 || params[3].type != 1) {
        RimLog_0012B5F2("RimStartReverb():  Incorrect parameter type passed!\n");
        return false;
    }
    s32 priority = params[0].i;
    f32 wetness = params[2].f;
    s32 type = params[1].i;
    s32 time = params[3].i;
    if (priority > 7 || priority < 0) {
        RimLog_0012B5F2("RimStartReverb():  Invalid reverb priority %i!\n", priority);
        return false;
    }
    if (type > 6 || type < 0) {
        RimLog_0012B5F2("RimStartReverb():  Invalid reverb type %i!\n", type);
        return false;
    }
    if (wetness > 1.0f || 0.0f > wetness) {
        RimLog_0012B5F2("RimStartReverb():  Invalid reverb wetness %f!\n", wetness);
        return false;
    }
    if (time < 0) {
        RimLog_0012B5F2("RimStartReverb():  Invalid reverb time span %i\n", time);
        return false;
    }
    if (!Reverb_GetInstance_000D8EA9()->Start_000D86CF(priority, type, wetness, time)) {
        RimLog_0012B5F2("RimStartReverb():  Failed to start reverb!\n");
        return false;
    }
    return true;
}

// 0x06: "RimStopReverb()": stop the reverb of priority params[0] (0-7).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cmd poke=0x40200104:{0x10000|0x10000|0x10000|0}
// PON_TEST: poke=0x40400000:{1|1|1|1|2} poke=0x40400004:{0|7|3|8|-1}
// PON_TEST: stub=0x000D8EA9:0x40500000 stub=0x000D899E:{0|1|0x100}
PON_FUNC(0x001298C7) bool RimSound_StopReverb(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->numParams != 1) {
        RimLog_0012B5F2("RimStopReverb():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* params = cmd->params;
    if (params[0].type != 1) {
        RimLog_0012B5F2("RimStopReverb():  Incorrect parameter type passed!\n");
        return false;
    }
    s32 priority = params[0].i;
    if (priority > 7 || priority < 0) {
        RimLog_0012B5F2("RimStopReverb():  Invalid reverb priority %i!\n", priority);
        return false;
    }
    if (!Reverb_GetInstance_000D8EA9()->Stop_000D899E(priority)) {
        RimLog_0012B5F2("RimStopReverb():  Failed to stop reverb!\n");
        return false;
    }
    return true;
}

// 0x17: keep the sound object in GamePointers slot params[0] (+0x5C4; the
// index is not checked).
// PON_TEST: args=ptr,{0|0x40100100},ptr,ptr ret=bool use=cmd poke=0x002EEC54:0x40900000
// PON_TEST: poke=0x40400004:{0|1|5|0x20}
PON_FUNC(0x00129924) bool RimSound_SetSoundObject(RimContext*, void* data, RimCommand* cmd, RimParam*) {
    ((RimSoundPointers*)g_gamePointers)->soundObjects[cmd->params[0].i] = data;
    return true;
}

// ---- CGameRimExeSound ------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00129942) CGameRimExeSound::CGameRimExeSound() : CRimExecuteClass("SOUND") {
    m_numFunctions = 0x19;
}

// ---- command handlers (after the constructor) ------------------------------------------
// 0x08: "RimPlayPreset()": play sound preset params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cmd poke=0x40200104:{0x10000|0x10000|0x10000|0x20000}
// PON_TEST: poke=0x40400000:{1|1|1|1|2} poke=0x40400004:int poke=0x002EA6D8:0x40500000
// PON_TEST: stub=0x000CB7B3:{0|1|0x100}
PON_FUNC(0x00129960) bool RimSound_PlayPreset(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->numParams != 1) {
        RimLog_0012B5F2("RimPlayPreset():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* params = cmd->params;
    if (params[0].type != 1) {
        RimLog_0012B5F2("RimPlayPreset():  Incorrect parameter type passed!\n");
        return false;
    }
    s32 id = params[0].i;
    s32 handle = -1;
    NP3_EnsureSoundEngine_00022E10();
    if (!g_soundEngine_002EA6D8->Play_000CB7B3(id, 1, NULL, NULL, 0, &handle)) {
        RimLog_0012B5F2("RimPlayPreset():  Failed to play Preset!\n");
        return false;
    }
    return true;
}

// 0x09: "RimPlaySequence()": play sound sequence params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cmd poke=0x40200104:{0x10000|0x10000|0x10000|0x20000}
// PON_TEST: poke=0x40400000:{1|1|1|1|2} poke=0x40400004:int poke=0x002EA6D8:0x40500000
// PON_TEST: stub=0x000CB7B3:{0|1|0x100}
PON_FUNC(0x001299BF) bool RimSound_PlaySequence(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->numParams != 1) {
        RimLog_0012B5F2("RimPlaySequence():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* params = cmd->params;
    if (params[0].type != 1) {
        RimLog_0012B5F2("RimPlaySequence():  Incorrect parameter type passed!\n");
        return false;
    }
    s32 id = params[0].i;
    s32 handle = -1;
    NP3_EnsureSoundEngine_00022E10();
    if (!g_soundEngine_002EA6D8->Play_000CB7B3(id, 2, NULL, NULL, 0, &handle)) {
        RimLog_0012B5F2("RimPlaySequence():  Failed to play Sequence!\n");
        return false;
    }
    return true;
}

// "loading": the running script 0x40A00000 (flags, log flag 0x1000) with header
// 0x40A10000 ("x\abc" or "abcdc", sound bank +0x78); NP3 engine 0x40500000, mix manager
// 0x40510000, disk manager 0x40520000, sleeper 0x40530000. The wait loop ends
// because the sleep stub writes 0 into the running script's flags word: its
// argument 0x8234 plus 0x409F7DD0 is 0x40A00004.
// PON_FIXTURE loading: use=cmd use=on poke=0x0030F77C:0x40A00000 poke=0x40A00024:0x40A10000
// PON_FIXTURE loading: poke=0x40A10000:{0x62615C78|0x62615C78|0x64636261} poke=0x40A10004:0x63
// PON_FIXTURE loading: poke=0x40A10078:{-1|-1|5}
// PON_FIXTURE loading: poke=0x002EA6D8:0x40500000 poke=0x002EA6DC:0x40510000 poke=0x002EB708:0x40520000
// PON_FIXTURE loading: poke=0x002EB6A4:0x40530000 poke=0x002EED30:{0x20|0x20|0|0xFFFFFFDF}
// PON_FIXTURE loading: stub=0x000CC2C6:{0|1|0x100|1} out=0x000F0405:0@0x409F7DD0:0

// 0x18: "LoadSoundRimExternal": load the sound bank "Sound/NP3_PSTL_<name>.WAD"
// of the script params[0] (name after its last backslash) unless it has one
// or is loading (CRim::flags 0x8000), and (when the 0x002EED30 flag 0x20 is
// set) wait while the *running* script's flag 0x2000 is set.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=256 use=loading poke=0x40400004:int
// PON_TEST: stub=0x00118D72:{0|0x40A10000|0x40A10000|0x40A10000} poke=0x40A10044:0x40C00000
// PON_TEST: poke=0x40C00004:{0|0x8000|0x7FFF|0x1000} poke=0x40A00004:{0|0x2000|0x3000|0xFFFF}
PON_FUNC(0x00129A1E) bool RimSound_LoadSoundRimExternal(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (!Rim_SoundOn())
        return true;
    s32 handle = cmd->params[0].i;
    RimScript* script = (RimScript*)Rim_FindRim(handle, NULL);
    if (script == NULL) {
        RimLog_0012B5F2("LoadSoundRimExternal: unable to find rim with handle %x\n", handle);
        return false;
    }
    NP3_EnsureSoundEngine_00022E10();
    RimSoundEngine* engine = g_soundEngine_002EA6D8;
    char path[0x60] = "";
    if (script->soundWad == -1 && !(script->rim->flags & 0x8000)) {
        script->rim->flags |= 0x8000;
        sprintf(path, "Sound/NP3_PSTL_%s.WAD", strrchr(script->name, '\\') + 1);
        if (!engine->LoadWad_000CC2C6(path, RimLoadWadCallback_0012C5A7, script->rim, 0, &script->soundWad)) {
            RimLog_0012B5F2("LoadSoundRimExternal():  Failed to load WAD!\n");
            return false;
        }
        script->rim->flags |= 0x2000;
        if (g_flags_002EED30 & 0x20)
            Rim_WaitForSoundBank(engine);
    }
    return true;
}

// 0x11: "RimLoadSound()": the same for the running script's own sound bank,
// waiting for it to load.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=256 use=loading poke=0x40200104:{0|0|0|0x10000}
// PON_TEST: poke=0x40A00004:{0|0x8000|0x7FFF|0x1000}
PON_FUNC(0x00129B7D) bool RimSound_LoadSound(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->numParams != 0) {
        RimLog_0012B5F2("RimLoadSound():  Incorrect number of parameters!\n");
        return false;
    }
    if (!Rim_SoundOn())
        return true;
    NP3_EnsureSoundEngine_00022E10();
    RimSoundEngine* engine = g_soundEngine_002EA6D8;
    char path[0x60] = "";
    CRim* rim = g_currentRim;
    if (((RimScript*)rim->header)->soundWad == -1 && !(rim->flags & 0x8000)) {
        rim->flags |= 0x8000;
        sprintf(path, "Sound/NP3_PSTL_%s.WAD", strrchr(g_currentRim->header->name, '\\') + 1);
        if (!engine->LoadWad_000CC2C6(path, RimLoadWadCallback_0012C5A7, g_currentRim, 0,
                                      &((RimScript*)g_currentRim->header)->soundWad)) {
            RimLog_0012B5F2("RimLoadSound():  Failed to load WAD!\n");
            return false;
        }
        g_currentRim->flags |= 0x2000;
        if (g_flags_002EED30 & 0x20)
            Rim_WaitForSoundBank(engine);
    }
    return true;
}

// 0x12: "RimGetIsSoundLoaded()": whether the running script's sound bank has
// finished loading (int result; 1 while sound is off or without a bank).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=loading poke=0x40200104:{0|0|0|0x10000}
// PON_TEST: poke=0x40A00004:{0|0x2000|0xDFFF|0xFFFF}
PON_FUNC(0x00129CE3) bool RimSound_GetIsSoundLoaded(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 1;
    if (cmd->numParams != 0) {
        RimLog_0012B5F2("RimGetIsSoundLoaded():  Incorrect number of parameters!\n");
        return false;
    }
    if (Rim_SoundOn()) {
        NP3_EnsureSoundEngine_00022E10();
        CRim* rim = g_currentRim;
        if (((RimScript*)rim->header)->soundWad != -1)
            result->i = ~(rim->flags >> 13) & 1;
    }
    return true;
}

// 0x13: "RimActivateSoundMode()": activate NP3 sound mode params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cmd poke=0x40200104:{0x10000|0x10000|0x10000|0x20000}
// PON_TEST: poke=0x40400000:{1|1|1|1|2} poke=0x40400004:int poke=0x002EA6D8:0x40500000
// PON_TEST: stub=0x000CC55C:{0|1|0x100}
PON_FUNC(0x00129D40) bool RimSound_ActivateSoundMode(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->numParams != 1) {
        RimLog_0012B5F2("RimActivateSoundMode():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* params = cmd->params;
    if (params[0].type != 1) {
        RimLog_0012B5F2("RimActivateSoundMode():  Incorrect parameter type passed!\n");
        return false;
    }
    s32 mode = params[0].i;
    NP3_EnsureSoundEngine_00022E10();
    if (!g_soundEngine_002EA6D8->ActivateMode_000CC55C(mode)) {
        RimLog_0012B5F2("RimActivateSoundMode():  Failed to activate sound mode %u!\n", mode);
        return false;
    }
    return true;
}

// 0x14: "RimDeactivateSoundMode()": deactivate NP3 sound mode params[0].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cmd poke=0x40200104:{0x10000|0x10000|0x10000|0x20000}
// PON_TEST: poke=0x40400000:{1|1|1|1|2} poke=0x40400004:int poke=0x002EA6D8:0x40500000
// PON_TEST: stub=0x000CC577:{0|1|0x100}
PON_FUNC(0x00129D96) bool RimSound_DeactivateSoundMode(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->numParams != 1) {
        RimLog_0012B5F2("RimDeactivateSoundMode():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* params = cmd->params;
    if (params[0].type != 1) {
        RimLog_0012B5F2("RimDeactivateSoundMode():  Incorrect parameter type passed!\n");
        return false;
    }
    s32 mode = params[0].i;
    NP3_EnsureSoundEngine_00022E10();
    if (!g_soundEngine_002EA6D8->DeactivateMode_000CC577(mode, 0)) {
        RimLog_0012B5F2("RimDeactivateSoundMode():  Failed to deactivate sound mode %u!\n", mode);
        return false;
    }
    return true;
}

// 0x15: "RimStartMixManProgram()": start mix manager program params[0] (low
// byte) with time params[1].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cmd poke=0x40200104:{0x20000|0x20000|0x20000|0x10000}
// PON_TEST: poke=0x40400000:{1|1|1|1|0} poke=0x40400008:{1|1|1|1|2} poke=0x40400004:{0x5D|0x1FF|0x12345678}
// PON_TEST: poke=0x4040000C:{-1|0|30} poke=0x002EA6DC:0x40510000 stub=0x000D2F39:{0|1|0x100}
PON_FUNC(0x00129DEE) bool RimSound_StartMixManProgram(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->numParams != 2) {
        RimLog_0012B5F2("RimStartMixManProgram():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* params = cmd->params;
    if (params[0].type != 1 || params[1].type != 1) {
        RimLog_0012B5F2("RimStartMixManProgram():  Incorrect parameter type passed!\n");
        return false;
    }
    u8 program = (u8)params[0].i;
    s32 time = -1;
    if (params[1].i != -1)
        time = params[1].i;
    MixMan_Ensure_00022E2B();
    if (!g_soundMixMan_002EA6DC->StartProgram_000D2F39(program, time, 0)) {
        RimLog_0012B5F2("RimStartMixManProgram():  Failed to start MixMan Program %u!\n", program);
        return false;
    }
    return true;
}

// 0x16: "RimStopMixManProgram()": stop mix manager program params[0] (low
// byte) with time params[1]. Original slip: a wrong second parameter type logs
// the RimStartMixManProgram() message.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cmd poke=0x40200104:{0x20000|0x20000|0x20000|0x10000}
// PON_TEST: poke=0x40400000:{1|1|1|1|0} poke=0x40400008:{1|1|1|1|2} poke=0x40400004:{0x5D|0x1FF|0x12345678}
// PON_TEST: poke=0x4040000C:{-1|0|30} poke=0x002EA6DC:0x40510000 stub=0x000D2FB5:{0|1|0x100}
PON_FUNC(0x00129E62) bool RimSound_StopMixManProgram(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->numParams != 2) {
        RimLog_0012B5F2("RimStopMixManProgram():  Incorrect number of parameters!\n");
        return false;
    }
    RimParam* params = cmd->params;
    if (params[0].type != 1) {
        RimLog_0012B5F2("RimStopMixManProgram():  Incorrect parameter type passed!\n");
        return false;
    }
    if (params[1].type != 1) {
        RimLog_0012B5F2("RimStartMixManProgram():  Incorrect parameter type passed!\n");
        return false;
    }
    u8 program = (u8)params[0].i;
    s32 time = -1;
    if (params[1].i != -1)
        time = params[1].i;
    MixMan_Ensure_00022E2B();
    if (!g_soundMixMan_002EA6DC->StopProgram_000D2FB5(program, time, 0)) {
        RimLog_0012B5F2("RimStopMixManProgram():  Failed to stop MixMan Program %u!\n", program);
        return false;
    }
    return true;
}

// ---- registration ------------------------------------------------------------------------
// vftable slot 5: registers the handler of every SOUND command (ids 1, 3-0x18;
// 0x0E and 0x0F share RimSetupIMS) through the virtual SetFunction.
// PON_TEST: conv=thiscall ret=bool poke=0x4F000100:0x002A658C
PON_FUNC(0x00129EDD) bool CGameRimExeSound::RegisterFunctions() {
    SetFunction(0x01, RimSound_PlaySoundObj);
    SetFunction(0x07, RimSound_StopSoundObj);
    SetFunction(0x0E, RimSound_SetupIMS);
    SetFunction(0x0F, RimSound_SetupIMS);
    SetFunction(0x04, RimSound_StartIMS);
    SetFunction(0x10, RimSound_StartIMSEx);
    SetFunction(0x03, RimSound_StopIMS);
    SetFunction(0x0B, RimSound_GetIsIMSStyle);
    SetFunction(0x0D, RimSound_GetIsIMSPlaying);
    SetFunction(0x05, RimSound_StartReverb);
    SetFunction(0x06, RimSound_StopReverb);
    SetFunction(0x08, RimSound_PlayPreset);
    SetFunction(0x09, RimSound_PlaySequence);
    SetFunction(0x11, RimSound_LoadSound);
    SetFunction(0x12, RimSound_GetIsSoundLoaded);
    SetFunction(0x13, RimSound_ActivateSoundMode);
    SetFunction(0x14, RimSound_DeactivateSoundMode);
    SetFunction(0x15, RimSound_StartMixManProgram);
    SetFunction(0x16, RimSound_StopMixManProgram);
    SetFunction(0x17, RimSound_SetSoundObject);
    SetFunction(0x18, RimSound_LoadSoundRimExternal);
    return true;
}
