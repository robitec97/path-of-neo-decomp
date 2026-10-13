// gameRimExeGlobal.cpp - CGameRimExeGlobal, the RIM script commands for global
// game state (0x00123A3A-0x00127CC7).
//
// Bounds (observed): the CGameRimExeCamera file ends with its RegisterFunctions
// at 0x00123A39; this file's code runs from the constructor (0x00123A3A) to
// CGameRimExeGlobal::RegisterFunctions (0x00126FEF-0x00127CC7), followed by the
// CGameRimExeGroup constructor (0x00127CC8). Its .rdata follows the
// CGameRimExeGlobal vftable (0x002A53F0). No __FILE__ string; the file name is
// a hypothesis. The file was compiled with frame pointers (push ebp / mov ebp,
// esp in most handlers), unlike the AI, BgObj and Camera files.
//
// Every handler is `bool (RimContext*, void*, RimCommand*, RimParam* result)`;
// most only forward their parameters to other modules (HUD, script variables,
// critters, sound, camera, player state).
#include "gameRimExeGlobal.h"

#include "Matrix/Shared/RIM/gameRimDialogLoader.h"
#include "unknown/RimTrace.h"
#include "unknown/WeaponStats.h"

// ---- externals -------------------------------------------------------------------------
// Externals declared in gameRimExeAI.h (also referenced there).
PON_REF(0x0012B5F2, &RimLog_0012B5F2);
extern "C" void* memcpy(void* dst, const void* src, unsigned int size);
void operator delete(void* p);

extern SXViewport* g_viewport;
PON_REF(0x002EEC5C, &g_viewport);
inline SX2Viewport* Rim_Vp() {
    return (SX2Viewport*)g_viewport;
}
inline CCamBlender* Rim_Blender() {
    return g_viewport->camera.blender;
}
inline RimViewExtras* Rim_Extras() {
    return (RimViewExtras*)Rim_Vp()->extras;
}

extern RimLouie* g_rimLouie_002EFB4C;
PON_REF(0x002EFB4C, &g_rimLouie_002EFB4C);
PON_REF(0x00144DA7, &RimLouie::FindItem_00144DA7);
PON_REF(0x00145861, &RimLouie::Fn_00145861);
PON_REF(0x00145886, &RimLouie::Fn_00145886);
PON_REF(0x00145490, &RimLouie::Fn_00145490);
PON_REF(0x00145D62, &RimLouie::Fn_00145D62);
PON_REF(0x00144831, &RimLouie::Save_00144831);
PON_REF(0x00139A0F, &RimLouieItem::Fn_00139A0F);
PON_REF(0x000F9529, &RimHud::Fn_000F9529);
PON_REF(0x000F967D, &RimHud::Fn_000F967D);
PON_REF(0x000F8D7B, &RimHud::Fn_000F8D7B);
PON_REF(0x000F9B16, &RimHud::Fn_000F9B16);
PON_REF(0x000A9FDA, &RimExtras94::Fn_000A9FDA);
PON_REF(0x000A9EBD, &RimExtrasB8::Fn_000A9EBD);
PON_REF(0x000AAF4E, &RimExtrasBC::Fn_000AAF4E);
PON_REF(0x000AB0C2, &RimExtrasC0::Fn_000AB0C2);
PON_REF(0x000AB18E, &RimExtrasC4::Fn_000AB18E);
PON_REF(0x000AB657, &RimExtrasDC::Fn_000AB657);
PON_REF(0x000A9E2A, &RimViewExtras::Fn_000A9E2A);
PON_REF(0x000AB732, &RimWeather::AddBox_000AB732);
PON_REF(0x000AB8DD, &RimWeather::Fn_000AB8DD);
PON_REF(0x0014B4CD, &RimResourceManager::FindMaterial_0014B4CD);
PON_REF(0x0014AD60, &RimResourceManager::Fn_0014AD60);
PON_REF(0x0003A84C, &RimFlags310188::IsSet_0003A84C);
PON_REF(0x0012C5FE, &RimGlobalRunTime::Find_0012C5FE);

// The mix manager (SX2Game.cpp's SX2MixMan; created on first use by 0x00022E2B).
struct SX2MixManView {
    s32 StartProgram_000D2F39(s32 id, s32 a2, s32 a3);
};

// HUD, sound and screen functions of other modules (cdecl; names descriptive).
void Hud_Fn_00145DB1();
void Hud_Fn_00145DDF();
void Hud_Fn_00145B7C(s32 a, s32 b);
void Hud_Fn_00145DBD(s32 a, s32 b);
void Hud_Fn_00144F22(s32 a, s32 b, s32 c);
void Hud_Fn_000F88E7(s32 a, s32* values);
void Hud_Fn_000F989D(s32 a);
void Hud_Message_000F9898(s32 id, s32* values);           // thunk to 0x000F9845
void Hud_Fn_000F95FA(s32 a);
void Hud_Fn_000F87EB(s32 a);
void Hud_Fn_000F8FC6();
PON_REF(0x00145DB1, &Hud_Fn_00145DB1);
PON_REF(0x00145DDF, &Hud_Fn_00145DDF);
PON_REF(0x00145B7C, &Hud_Fn_00145B7C);
PON_REF(0x00145DBD, &Hud_Fn_00145DBD);
PON_REF(0x00144F22, &Hud_Fn_00144F22);
PON_REF(0x000F88E7, &Hud_Fn_000F88E7);
PON_REF(0x000F989D, &Hud_Fn_000F989D);
PON_REF(0x000F9898, &Hud_Message_000F9898);
PON_REF(0x000F95FA, &Hud_Fn_000F95FA);
PON_REF(0x000F87EB, &Hud_Fn_000F87EB);
PON_REF(0x000F8FC6, &Hud_Fn_000F8FC6);
// Controller / screen effects (0x0015D9AC and 0x0015DA6D take an actor, 0x0015DB23 two colours).
void Effect_Fn_0015D9AC(s32 a, bool on, RimActor* actor, f32 b, f32 c, s32 d, s32 e);
void Effect_Fn_0015DA6D(s32 a, bool on, s32 b, s32 c, s32 d, f32 e, f32 f, s32 g, s32 h);
void Effect_Fade_0015DB23(s32 a, bool on, const Vec4* from, const Vec4* to, s32 frames, s32 b);
void Fn_0015E627(bool on);
bool Fn_000A97E8();                                       // thunk to 0x0015D6BE
PON_REF(0x0015D9AC, &Effect_Fn_0015D9AC);
PON_REF(0x0015DA6D, &Effect_Fn_0015DA6D);
PON_REF(0x0015DB23, &Effect_Fade_0015DB23);
PON_REF(0x0015E627, &Fn_0015E627);
PON_REF(0x000A97E8, &Fn_000A97E8);
// Script variables (CScriptObjects, Matrix\Scripts\ScriptObjects.cpp; thiscall).
void __thiscall ScriptObjects_Fn_0001ADE8(CScriptObjects* so, s32 a, s32 b);
bool __thiscall ScriptObjects_Fn_0001AE11(CScriptObjects* so, s32 a);
s32 __thiscall ScriptObjects_Fn_0001AE3B(CScriptObjects* so, s32 a);
void __thiscall ScriptObjects_Fn_0001AE7B(CScriptObjects* so, s32 a);
void __thiscall ScriptObjects_Fn_0001AEA6(CScriptObjects* so, u8 a, u8 b, bool c, s32 d);
void __thiscall ScriptObjects_Fn_0001B017(CScriptObjects* so, bool a);
void __thiscall ScriptObjects_Fn_0001B031(CScriptObjects* so, s32 a, bool b);
bool __thiscall ScriptObjects_Fn_0001B056(CScriptObjects* so, s32 a);
void __thiscall ScriptObjects_Fn_0001B06D(CScriptObjects* so, s32 a, bool b);
bool __thiscall ScriptObjects_Fn_0001B092(CScriptObjects* so, s32 a);
void __thiscall ScriptObjects_Fn_0001B0A9(CScriptObjects* so, s32 a, bool b);
bool __thiscall ScriptObjects_Fn_0001B0CE(CScriptObjects* so, s32 a);
void __thiscall ScriptObjects_Fn_0001B0E5(CScriptObjects* so, s32 a, s32 b);
void __thiscall ScriptObjects_Fn_0001B10F(CScriptObjects* so, s32 a, s32 b);
void __thiscall ScriptObjects_Fn_0001B139(CScriptObjects* so, s32 a, s32 b);
s32 __thiscall ScriptObjects_Fn_0001B161(CScriptObjects* so, s32 a);
void __thiscall ScriptObjects_Fn_0001B187(CScriptObjects* so, s32 a, bool b);
bool __thiscall ScriptObjects_Fn_0001B1AC(CScriptObjects* so, s32 a);
void __thiscall ScriptObjects_Fn_0001B1C3(CScriptObjects* so, s32 a, bool b);
bool __thiscall ScriptObjects_Fn_0001B1E8(CScriptObjects* so, s32 a);
PON_REF(0x0001B49B, &CScriptObjects::GetInstance_0001B49B);
PON_REF(0x0001ADE8, &ScriptObjects_Fn_0001ADE8);
PON_REF(0x0001AE11, &ScriptObjects_Fn_0001AE11);
PON_REF(0x0001AE3B, &ScriptObjects_Fn_0001AE3B);
PON_REF(0x0001AE7B, &ScriptObjects_Fn_0001AE7B);
PON_REF(0x0001AEA6, &ScriptObjects_Fn_0001AEA6);
PON_REF(0x0001B017, &ScriptObjects_Fn_0001B017);
PON_REF(0x0001B031, &ScriptObjects_Fn_0001B031);
PON_REF(0x0001B056, &ScriptObjects_Fn_0001B056);
PON_REF(0x0001B06D, &ScriptObjects_Fn_0001B06D);
PON_REF(0x0001B092, &ScriptObjects_Fn_0001B092);
PON_REF(0x0001B0A9, &ScriptObjects_Fn_0001B0A9);
PON_REF(0x0001B0CE, &ScriptObjects_Fn_0001B0CE);
PON_REF(0x0001B0E5, &ScriptObjects_Fn_0001B0E5);
PON_REF(0x0001B10F, &ScriptObjects_Fn_0001B10F);
PON_REF(0x0001B139, &ScriptObjects_Fn_0001B139);
PON_REF(0x0001B161, &ScriptObjects_Fn_0001B161);
PON_REF(0x0001B187, &ScriptObjects_Fn_0001B187);
PON_REF(0x0001B1AC, &ScriptObjects_Fn_0001B1AC);
PON_REF(0x0001B1C3, &ScriptObjects_Fn_0001B1C3);
PON_REF(0x0001B1E8, &ScriptObjects_Fn_0001B1E8);
// The player's flag set CSX3Player::m_flagsAC (SX3Player.h: Flags_0003A3E1).
void __thiscall PlayerFlags_Set_0003A44F(Flags_0003A3E1* flags, s32 bit);
bool __thiscall PlayerFlags_IsSet_0003A4B6(Flags_0003A3E1* flags, s32 bit);
PON_REF(0x0003A44F, &PlayerFlags_Set_0003A44F);
PON_REF(0x0003A4B6, &PlayerFlags_IsSet_0003A4B6);
// Critters (other module; cdecl).
void Critter_Spawn_000BF7FE(s32 flock, const f32* pos, s32 kind, s32 a, f32 b, RimTrigger* trigger, f32 c);
void Critter_Fn_000BC9A6(s32 a);
void Critter_Fn_000BEB72(s32 a, const f32* pos, bool on, f32 radius);
s32 Critter_Fn_000BB6B5(s32 a);
void Critter_Fn_000BEC1A(s32 a, s32 b);
void Critter_Fn_000BC9EE(s32 a, bool b);
void Critter_Fn_000BBCA6();
void Critter_Fn_000BCA7F(s32 a, f32 b);
void Critter_Fn_000BCA07(s32 a, f32 b);
void Critter_Fn_000BEC5C(s32 a, f32 b, f32 c);
void Critter_Fn_000BCADE(s32 a, RimMarker* marker);
void Critter_Fn_000BCA45(s32 a, f32 b);
void Critter_Fn_000BCA62(s32 a, f32 b);
void Critter_Fn_000BCA24(s32 a, f32 b);
void Critter_Fn_000BCAC1(s32 a, f32 b);
void Critter_Fn_000BCAA4(s32 a, f32 b);
void Critter_Fn_000BBD38(s32 kind, s32 a);
void Critter_Fn_000BCAFA(s32 kind, s32 mode, s32 a, s32 b, f32 c);
void Critter_Fn_000BEC86(s32 kind, s32 a, s32 b, s32 c, s32 d);
void Critter_Fn_000BBD4D(s32 kind);
void Critter_Fn_000BEC37(s32 a, s32 b, f32 c);
void Critter_Fn_000BCB23(s32 a, f32 b);
void Critter_Fn_000BCB48(s32 a, f32 b);
void Critter_Fn_000BC9D2(s32 a, bool b);
PON_REF(0x000BF7FE, &Critter_Spawn_000BF7FE);
PON_REF(0x000BC9A6, &Critter_Fn_000BC9A6);
PON_REF(0x000BEB72, &Critter_Fn_000BEB72);
PON_REF(0x000BB6B5, &Critter_Fn_000BB6B5);
PON_REF(0x000BEC1A, &Critter_Fn_000BEC1A);
PON_REF(0x000BC9EE, &Critter_Fn_000BC9EE);
PON_REF(0x000BBCA6, &Critter_Fn_000BBCA6);
PON_REF(0x000BCA7F, &Critter_Fn_000BCA7F);
PON_REF(0x000BCA07, &Critter_Fn_000BCA07);
PON_REF(0x000BEC5C, &Critter_Fn_000BEC5C);
PON_REF(0x000BCADE, &Critter_Fn_000BCADE);
PON_REF(0x000BCA45, &Critter_Fn_000BCA45);
PON_REF(0x000BCA62, &Critter_Fn_000BCA62);
PON_REF(0x000BCA24, &Critter_Fn_000BCA24);
PON_REF(0x000BCAC1, &Critter_Fn_000BCAC1);
PON_REF(0x000BCAA4, &Critter_Fn_000BCAA4);
PON_REF(0x000BBD38, &Critter_Fn_000BBD38);
PON_REF(0x000BCAFA, &Critter_Fn_000BCAFA);
PON_REF(0x000BEC86, &Critter_Fn_000BEC86);
PON_REF(0x000BBD4D, &Critter_Fn_000BBD4D);
PON_REF(0x000BEC37, &Critter_Fn_000BEC37);
PON_REF(0x000BCB23, &Critter_Fn_000BCB23);
PON_REF(0x000BCB48, &Critter_Fn_000BCB48);
PON_REF(0x000BC9D2, &Critter_Fn_000BC9D2);
// Random numbers (SXCamera.cpp's definitions; SXCamera.h declares them as
// SXRandom_Range / RandomFloat).
s32 Random_Range(s32 lo, s32 hi);                          // 0x0004BDF5
x87 Random_Float(f32 scale, BOOL positive);                // 0x0004BE19
// Other modules.
void Fn_0003AC87();
void Fn_0003A682(s32 a, f32 b, s32 c, bool d, s32 e);
BOOL Fn_0003B68E();
void Fn_001383B3(s32 level, s32 loadpoint, s32 a, s32 b);
RimSection* Level_FindSection_000C1F73(void* level, s32 handle);
void Fn_000A5B28(GamePointers* gp, RimZone* zone, void* a, s32 b, f32 c, f32 d, s32 e, s32 f, s32 g, s32 h, s32 i);
RimWeather* Weather_Get_000AB960();
x87 Fabsf_00023E35(f32 x);                                 // fabs of a float, returned in ST0
void __thiscall RpgInterface_On_0003F504(void* rpg);
void __thiscall RpgInterface_Off_0003ECF4(void* rpg);
void __thiscall PlayerAI_Fn_0006BCBC(RimActorAI* ai);
void __thiscall Actor_SetFloat_000B2046(RimActor* actor, f32 value);
void __thiscall Actor_SetFloat_000B0F2A(RimActor* actor, f32 value);
bool __thiscall Actor_GetBRP_000AF14C(RimActor* actor, s32 brp, Mat4* out, s32 a);
s32 __thiscall CollisionWorld_CountInBox_00104A1D(SXCollisionWorld* world, const Vec3* a, const Vec3* b, s32 mask);
void __thiscall MixMan_Fn_000D3097(SX2MixManView* mix, s32 a, s32 b, s32 c);
PON_REF(0x0003AC87, &Fn_0003AC87);
PON_REF(0x0003A682, &Fn_0003A682);
PON_REF(0x0003B68E, &Fn_0003B68E);
PON_REF(0x001383B3, &Fn_001383B3);
PON_REF(0x000C1F73, &Level_FindSection_000C1F73);
PON_REF(0x000A5B28, &Fn_000A5B28);
PON_REF(0x000AB960, &Weather_Get_000AB960);
PON_REF(0x00023E35, &Fabsf_00023E35);
PON_REF(0x0003F504, &RpgInterface_On_0003F504);
PON_REF(0x0003ECF4, &RpgInterface_Off_0003ECF4);
PON_REF(0x0006BCBC, &PlayerAI_Fn_0006BCBC);
PON_REF(0x000B2046, &Actor_SetFloat_000B2046);
PON_REF(0x000B0F2A, &Actor_SetFloat_000B0F2A);
PON_REF(0x000AF14C, &Actor_GetBRP_000AF14C);
PON_REF(0x00104A1D, &CollisionWorld_CountInBox_00104A1D);
PON_REF(0x00092583, &RimActorBrain::Fn_00092583);
PON_REF(0x000ACE20, &Actor_Fn_000ACE20);
PON_REF(0x000AF083, &RimActor::IsPlayer_000AF083);
PON_REF(0x0011A571, &Rim_SetNIMMode);
PON_REF(0x0030F780, &g_nimRim_0030F780);
PON_REF(0x0030F7C0, &g_cameraActor_0030F7C0);
PON_REF(0x0012B661, &RimLogQuiet_0012B661);

PON_REF(0x000D2F39, &SX2MixManView::StartProgram_000D2F39);
PON_REF(0x000D3097, &MixMan_Fn_000D3097);
extern SX2MixManView* g_rimMixMan_002EA6DC;
PON_REF(0x002EA6DC, &g_rimMixMan_002EA6DC);
bool MixMan_Ensure_00022E2B();
PON_REF(0x00022E2B, &MixMan_Ensure_00022E2B);

// Globals of other modules.
extern SX2Viewport* g_rimViewports_002EF590;              // the viewport list (SX2Game.cpp)
extern s32 g_rimScreenHeight_002EF250;                    // (SX2Game.cpp: g_screenHeight_002EF250)
extern RimFlags310188* g_rimFlags_00310188;
extern s32 g_rim2EEBB0;
extern s16 g_rim2F16FC;
extern s32 g_rimNextLevel_002EED4C;                       // (SX2Game.cpp: level being loaded next)
extern s32 g_rimNextLoadpoint_002EED50;
extern s32 g_rimLoadLevel_002EFB54;                       // (SX2Game.cpp: g_loadLevel_002EFB54)
extern s32 g_rimLoadLoadpoint_002EFB58;
extern SaveGameLevelSpecific* g_rimLevelSave_002EED60;
extern s32 g_rimDifficulty_002EF598;
extern RimResourceManager* g_rimResources_0030FDE8;
extern RimFlagIds2FBE10* g_rimFlagIds_002FBE10;
extern f32 g_rim2D085C;
extern u8 g_rimPaused_002EEC95;
extern u32 g_rimFlags_002EED30;
extern s32 g_rim2EEC58;
extern u8 g_rim312693;
extern u8 g_rim31268C;
extern s32 g_rim2CF6AC;
extern f32 g_rimConstraint_002CF834;
extern f32 g_rimConstraint_002CF838;
extern s32 g_rimConstraint_002CF83C;
extern f32 g_rimConstraint_002F39A8;
extern u8 g_rim30B944;
extern u8 g_rim2EED58;
extern s32 g_rimPlatform_002EECA0;
extern s32 g_rim2EF5D4;
extern SaveGame g_rimSaveGame_002EFB60;
extern u8 g_rim2EEC14[];                                  // the "rpginterface" object (SX2Game.cpp)
extern RimGlobalRunTime g_rimRunTime_0030F7B4;
extern RimNimList g_rimNimList_0030F7C4;
extern RimMixConfig* g_rimMixConfigs_0030ACB0;
extern u8 g_rim2FBE08;
extern u8 g_rim30F778;
extern f32 g_rim2EECC4;
extern f32 g_rim2EECC8;
PON_REF(0x002EF590, &g_rimViewports_002EF590);
PON_REF(0x002EF250, &g_rimScreenHeight_002EF250);
PON_REF(0x00310188, &g_rimFlags_00310188);
PON_REF(0x002EEBB0, &g_rim2EEBB0);
PON_REF(0x002F16FC, &g_rim2F16FC);
PON_REF(0x002EED4C, &g_rimNextLevel_002EED4C);
PON_REF(0x002EED50, &g_rimNextLoadpoint_002EED50);
PON_REF(0x002EFB54, &g_rimLoadLevel_002EFB54);
PON_REF(0x002EFB58, &g_rimLoadLoadpoint_002EFB58);
PON_REF(0x002EED60, &g_rimLevelSave_002EED60);
PON_REF(0x002EF598, &g_rimDifficulty_002EF598);
PON_REF(0x0030FDE8, &g_rimResources_0030FDE8);
PON_REF(0x002FBE10, &g_rimFlagIds_002FBE10);
PON_REF(0x002D085C, &g_rim2D085C);
PON_REF(0x002EEC95, &g_rimPaused_002EEC95);
PON_REF(0x002EED30, &g_rimFlags_002EED30);
PON_REF(0x002EEC58, &g_rim2EEC58);
PON_REF(0x00312693, &g_rim312693);
PON_REF(0x0031268C, &g_rim31268C);
PON_REF(0x002CF6AC, &g_rim2CF6AC);
PON_REF(0x002CF834, &g_rimConstraint_002CF834);
PON_REF(0x002CF838, &g_rimConstraint_002CF838);
PON_REF(0x002CF83C, &g_rimConstraint_002CF83C);
PON_REF(0x002F39A8, &g_rimConstraint_002F39A8);
PON_REF(0x0030B944, &g_rim30B944);
PON_REF(0x002EED58, &g_rim2EED58);
PON_REF(0x002EECA0, &g_rimPlatform_002EECA0);
PON_REF(0x002EF5D4, &g_rim2EF5D4);
PON_REF(0x002EFB60, &g_rimSaveGame_002EFB60);
PON_REF(0x002EEC14, &g_rim2EEC14);
PON_REF(0x0030F7B4, &g_rimRunTime_0030F7B4);
PON_REF(0x0030F7C4, &g_rimNimList_0030F7C4);
PON_REF(0x0030ACB0, &g_rimMixConfigs_0030ACB0);
PON_REF(0x002FBE08, &g_rim2FBE08);
PON_REF(0x0030F778, &g_rim30F778);
PON_REF(0x002EECC4, &g_rim2EECC4);
PON_REF(0x002EECC8, &g_rim2EECC8);

inline bool Rim_LogEnabled() {
    return (g_currentRim->flags & 0x1000) != 0;
}
inline CScriptObjects* Rim_ScriptObjects() {
    return CScriptObjects::GetInstance_0001B49B();
}
inline RimActor* Rim_PlayerActor() {
    return (RimActor*)g_gamePointers->playerActor;
}

// ---- test fixtures ---------------------------------------------------------------------
// Handler arguments: script instance 0x40000100, object 0x40100100, command
// 0x40200100 with its parameters at 0x40400000, result 0x40300100.
// PON_FIXTURE cmd: poke=0x40200108:0x40400000
// "gp": GamePointers at 0x40900000 (player actor 0x41000000).
// PON_FIXTURE gp: poke=0x002EEC54:0x40900000 poke=0x40900144:0x41000000
// "vp": the viewport 0x40880000 (camera blender 0x40890000, extras 0x408A0000).
// PON_FIXTURE vp: poke=0x002EEC5C:0x40880000 poke=0x408802AC:0x40890000 poke=0x408804BC:0x408A0000
// "so": the script objects singleton 0x40600000.
// PON_FIXTURE so: use=cmd stub=0x0001B49B:0x40600000 poke=0x40400004:int poke=0x4040000C:{0|1|0x100}
// "louie": Louie (or none) with its HUD (or none).
// PON_FIXTURE louie: poke=0x002EFB4C:{0|0x40700000|0x40700000} poke=0x40700000:{0|0x40710000}
// PON_FIXTURE louie: poke=0x002EF594:0x40780000 poke=0x407802E8:{0|1|1|1}

// ---- CGameRimExeGlobal -----------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00123A3A) CGameRimExeGlobal::CGameRimExeGlobal() : CRimExecuteClass("GLOBAL") {
    m_numFunctions = 0xE5;
}

// ---- command handlers ------------------------------------------------------------------
// 0x03: Louie call 0x00145886(params[0]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=louie poke=0x40400004:int
PON_FUNC(0x00123A58) bool RimGlb_Louie03(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (g_rimLouie_002EFB4C != NULL)
        g_rimLouie_002EFB4C->Fn_00145886(cmd->params[0].i);
    return true;
}

// 0x04: letterbox on / off.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:{0|1|0x100}
PON_FUNC(0x00123A77) bool RimGlb_Letterbox(RimContext*, void*, RimCommand* cmd, RimParam*) {
    SX2Game_Letterbox(cmd->params[0].i != 0);
    return true;
}

// 0x27: viewport extras +0x94 call (three floats and an integer).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=vp poke=0x40400004:float poke=0x4040000C:float
// PON_TEST: poke=0x40400014:float poke=0x4040001C:int
PON_FUNC(0x00123A93) bool RimGlb_Extras94(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    Rim_Extras()->m_94.Fn_000A9FDA(params[0].f, params[1].f, params[2].f, params[3].i);
    return true;
}

// 0x38: viewport extras +0xB8 call with the colour (params[0..2] as floats, 0).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=vp poke=0x40400004:int poke=0x4040000C:int
// PON_TEST: poke=0x40400014:int poke=0x4040001C:int
PON_FUNC(0x00123AD0) bool RimGlb_ExtrasB8(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    Vec4 colour;
    colour.x = (f32)params[0].i;
    colour.y = (f32)params[1].i;
    colour.z = (f32)params[2].i;
    colour.w = 0.0f;
    Rim_Extras()->m_B8.Fn_000A9EBD(colour, params[3].i);
    return true;
}

// 0x28: viewport extras call (four floats, a frame count as float, an integer).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=vp poke=0x40400004:float poke=0x4040000C:float
// PON_TEST: poke=0x40400014:float poke=0x4040001C:float poke=0x40400024:int poke=0x4040002C:int
PON_FUNC(0x00123B2F) bool RimGlb_Extras(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    Rim_Extras()->Fn_000A9E2A(params[0].f, params[1].f, params[2].f, params[3].f, (f32)params[4].i, params[5].i);
    return true;
}

// 0x10: letterbox reset (-1), viewport +0x4C4 = params[0] != 0 and the first
// viewport's height 0.567234 of the screen height. Returns EAX = 1 (no
// return statement in the original: the value left by the flag store).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=vp poke=0x40400004:{0|1|0x100}
// PON_TEST: poke=0x002EF590:0x40890000 poke=0x002EF250:{480|576|-7|0x7FFFFFFF}
PON_FUNC(0x00123B78) bool RimGlb_LetterboxReset(RimContext*, void*, RimCommand* cmd, RimParam*) {
    SX2Game_Letterbox(-1);
    if (cmd->params[0].i != 0)
        Rim_Vp()->m_4C4 = 1;
    else
        Rim_Vp()->m_4C4 = 0;
    g_rimViewports_002EF590->height = (s32)((f32)g_rimScreenHeight_002EF250 * 0x1.226c8p-1f);
    return true;
}

// 0x05 / 0x0A: controller effect (first argument 0 / 1) on the actor
// params[1] (none for 0), on = params[0].
// PON_FIXTURE eff: use=cmd stub=0x00118B0A:{0|0x41000000} poke=0x40400004:{0|1|0x100}
// PON_FIXTURE eff: poke=0x4040000C:{0|5} poke=0x40400014:float poke=0x4040001C:float poke=0x40400024:int
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=eff
PON_FUNC(0x00123BC6) bool RimGlb_Effect05(RimContext*, void*, RimCommand* cmd, RimParam*) {
    bool on = cmd->params[0].i != 0;
    s32 handle = cmd->params[1].i;
    RimActor* actor = NULL;
    if (handle != 0)
        actor = Rim_FindActor(handle, 0, 0);
    RimParam* params = cmd->params;
    Effect_Fn_0015D9AC(0, on, actor, params[2].f, params[3].f, params[4].i, 0);
    return true;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=eff
PON_FUNC(0x00123C19) bool RimGlb_Effect0A(RimContext*, void*, RimCommand* cmd, RimParam*) {
    bool on = cmd->params[0].i != 0;
    s32 handle = cmd->params[1].i;
    RimActor* actor = NULL;
    if (handle != 0)
        actor = Rim_FindActor(handle, 0, 0);
    RimParam* params = cmd->params;
    Effect_Fn_0015D9AC(1, on, actor, params[2].f, params[3].f, params[4].i, 0);
    return true;
}

// 0x06: controller effect 0x0015DA6D (first argument 0).
// PON_FIXTURE eff2: use=cmd poke=0x40400004:{0|1|0x100} poke=0x4040000C:int poke=0x40400014:int
// PON_FIXTURE eff2: poke=0x4040001C:int poke=0x40400024:float poke=0x4040002C:float poke=0x40400034:int
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=eff2
PON_FUNC(0x00123C6B) bool RimGlb_Effect06(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    Effect_Fn_0015DA6D(0, params[0].i != 0, params[1].i, params[2].i, params[3].i, params[4].f, params[5].f,
                       params[6].i, 0);
    return true;
}

// 0x0B: as 0x06 with first argument 1. Original quirk: params[1] is passed
// three times (params[2] and params[3] are ignored).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=eff2
PON_FUNC(0x00123CA6) bool RimGlb_Effect0B(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    s32 a = params[1].i;
    Effect_Fn_0015DA6D(1, params[0].i != 0, a, a, a, params[4].f, params[5].f, params[6].i, 0);
    return true;
}

// 0x07: HUD 0x00145DB1 (params[0] != 0) or 0x00145DDF.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:{0|1}
PON_FUNC(0x00123CDF) bool RimGlb_Hud07(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->params[0].i != 0)
        Hud_Fn_00145DB1();
    else
        Hud_Fn_00145DDF();
    return true;
}

// 0x01: time scale params[0] reached over params[3] (seconds, hypothesis).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=vp poke=0x40400004:float poke=0x4040001C:int
PON_FUNC(0x00123CFE) bool RimGlb_SetTimeScale(RimContext*, void*, RimCommand* cmd, RimParam*) {
    Rim_Vp()->timeScaleTarget = cmd->params[0].f;
    Rim_Vp()->timeScaleBlendTime = (f32)cmd->params[3].i;
    return true;
}

// 0x09: far clip distance of the current viewport and every listed one.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=vp poke=0x40400004:float
// PON_TEST: poke=0x002EF590:{0|0x40890000} poke=0x40890480:{0|0x408B0000} poke=0x408B0480:0
PON_FUNC(0x00123D2F) bool RimGlb_SetFarClip(RimContext*, void*, RimCommand* cmd, RimParam*) {
    f32 farZ = cmd->params[0].f;
    Rim_Vp()->farZ = farZ;
    for (SX2Viewport* vp = g_rimViewports_002EF590; vp != NULL; vp = vp->next)
        vp->farZ = farZ;
    return true;
}

// 0xD7: 0x0003AC87.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool
PON_FUNC(0x00123D61) bool RimGlb_Fn3AC87(RimContext*, void*, RimCommand*, RimParam*) {
    Fn_0003AC87();
    return true;
}

// 0x0D: HUD 0x00145B7C / 0x00145DBD (params[1]) with params[0], params[2].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int poke=0x4040000C:{0|1} poke=0x40400014:int
PON_FUNC(0x00123D69) bool RimGlb_Hud0D(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    if (params[1].i != 0)
        Hud_Fn_00145B7C(params[0].i, params[2].i);
    else
        Hud_Fn_00145DBD(params[0].i, params[2].i);
    return true;
}

// 0x0E: HUD 0x00144F22(params[0..2]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int poke=0x4040000C:int poke=0x40400014:int
PON_FUNC(0x00123D94) bool RimGlb_Hud0E(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    Hud_Fn_00144F22(params[0].i, params[1].i, params[2].i);
    return true;
}

// 0x90: Louie item params[0]/params[1] gets 0x00139A0F(params[2], 0) (with
// debug setting +0x2E8 only).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=louie stub=0x00144DA7:{0|0x40720000}
// PON_TEST: poke=0x40400004:int poke=0x4040000C:int poke=0x40400014:int
PON_FUNC(0x00123DB2) bool RimGlb_LouieItem(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (g_debugSettings->m_2E8 == 0)
        return false;
    RimParam* params = cmd->params;
    s32 a = params[2].i;
    RimLouieItem* item = g_rimLouie_002EFB4C->FindItem_00144DA7(params[0].i, params[1].i);
    if (item == NULL)
        return false;
    item->Fn_00139A0F(a, 0);
    return true;
}

// 0x14: pause (params[0] != 0) or resume the frame.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:{0|1}
PON_FUNC(0x00123DFB) bool RimGlb_PauseFrame(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->params[0].i != 0)
        SX2Game_PauseFrame(0, 0);
    else
        SX2Game_ResumeFrame(0, 0);
    return true;
}

// 0x17: set 0x002EEBB0.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool
PON_FUNC(0x00123E1F) bool RimGlb_Set2EEBB0(RimContext*, void*, RimCommand*, RimParam*) {
    g_rim2EEBB0 = 1;
    return true;
}

// 0x16: whether flag 8 of the object at 0x00310188 is set (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool stub=0x0003A84C:{0|1|0x100}
PON_FUNC(0x00123E28) bool RimGlb_IsFlag8(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = 0;
    if (g_rimFlags_00310188->IsSet_0003A84C(8))
        result->i = 1;
    return true;
}

// 0xDE: whether 0x002F16FC is 0x13 (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool poke=0x002F16FC:{0x13|0x14|0x10013}
PON_FUNC(0x00123E53) bool RimGlb_Is2F16FC13(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = 0;
    if (g_rim2F16FC == 0x13)
        result->i = 1;
    return true;
}

// 0x0F: screen fade (0x0015DB23, first argument 0) from colour params[1..3]
// to colour params[4..6] (percent) over params[7] frames; 1 frame while the
// game is paused in NIM mode (GamePointers flag 0x10).
// PON_FIXTURE fade: use=cmd use=gp poke=0x40400004:{0|1|0x100} poke=0x4040000C:float poke=0x40400014:float
// PON_FIXTURE fade: poke=0x4040001C:float poke=0x40400024:float poke=0x4040002C:float poke=0x40400034:float
// PON_FIXTURE fade: poke=0x4040003C:int poke=0x40900000:{0|0x10|0xFFFFFFEF} poke=0x002EEC95:{0|1}
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=fade
PON_FUNC(0x00123E75) bool RimGlb_Fade(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    bool on = params[0].i != 0;
    Vec4 from;
    Vec4 to;
    from.x = params[1].f * 0.01f;
    from.y = params[2].f * 0.01f;
    from.z = params[3].f * 0.01f;
    from.w = 0.0f;
    to.x = params[4].f * 0.01f;
    to.y = params[5].f * 0.01f;
    to.z = params[6].f * 0.01f;
    to.w = 0.0f;
    s32 frames = params[7].i;
    if ((g_gamePointers->m_000 & 0x10) && g_rimPaused_002EEC95 != 0)
        frames = 1;
    Effect_Fade_0015DB23(0, on, &from, &to, frames, 0);
    return true;
}

// 0x11: as 0x0F with first argument 1 and no pause override.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=fade
PON_FUNC(0x00123F49) bool RimGlb_Fade1(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    bool on = params[0].i != 0;
    Vec4 from;
    Vec4 to;
    from.x = params[1].f * 0.01f;
    from.y = params[2].f * 0.01f;
    from.z = params[3].f * 0.01f;
    from.w = 0.0f;
    to.x = params[4].f * 0.01f;
    to.y = params[5].f * 0.01f;
    to.z = params[6].f * 0.01f;
    to.w = 0.0f;
    Effect_Fade_0015DB23(1, on, &from, &to, params[7].i, 0);
    return true;
}

// 0x12: obsolete.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool
PON_FUNC(0x00124007) bool RimGlb_ActivateSectionHack(RimContext*, void*, RimCommand*, RimParam*) {
    RimLog_0012B5F2("ActivateSectionHack: you should not use this command (won't do anything, but that's probably "
                    "not what you had in mind)");
    return true;
}

// 0x13: turret mode on (params[0] != 0): the actor params[1] becomes the
// player, the turret camera (12) aims from offset params[2..4]; off: back to
// the stored player and the follow camera.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cmd use=gp use=vp poke=0x40400004:{0|1|0x100}
// PON_TEST: stub=0x00118B0A:{0|0x41100000|0x41100000} poke=0x4040000C:int poke=0x40400014:float
// PON_TEST: poke=0x4040001C:float poke=0x40400024:float
PON_FUNC(0x00124015) bool RimGlb_SetTurretMode(RimContext*, void*, RimCommand* cmd, RimParam*) {
    bool on = cmd->params[0].i != 0;
    RimActor* actor = Rim_FindActor(cmd->params[1].i, 0, 0);
    RimParam* params = cmd->params;
    f32 x = params[2].f;
    f32 y = params[3].f;
    f32 z = params[4].f;
    if (actor == NULL) {
        RimLog_0012B5F2("Rim command SetTurretMode, couldn't find actor %d", params[1].i);
        return false;
    }
    if (on) {
        Vec3* offset = &Rim_Blender()->m_turretOffset;
        offset->x = x;
        offset->y = y;
        offset->z = z;
        Rim_Blender()->FindCamera(12, true, 1.0f);
        g_viewport->camera.SetTarget((SX2Actor*)actor);
        g_pPlayer->SetPlayerByActor((SX2Actor*)actor);
        Rim_PlayerActor()->focusMax = 100.0f;
    } else {
        g_pPlayer->SetPlayerToStoredPlayer();
        Vec3* offset = &Rim_Blender()->m_turretOffset;
        offset->x = 0.0f;
        offset->y = 0.0f;
        offset->z = 0.0f;
        Rim_Blender()->FindCamera(0, true, 1.0f);
        g_viewport->camera.SetTarget(g_gamePointers->playerActor);
    }
    return true;
}

// 0x18: a random float in [0, 1) (kept in GamePointers +0x6B8).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=gp
PON_FUNC(0x00124145) bool RimGlb_RandomFloat(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 2;
    g_gamePointers->rimRandomFloat = (f32)Random_Float(1.0f, TRUE);
    result->i = *(s32*)&g_gamePointers->rimRandomFloat;
    return true;
}

// 0x19: a random integer in [params[0], params[1]] (kept in GamePointers +0x6B4).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=gp poke=0x40400004:int poke=0x4040000C:int
PON_FUNC(0x0012417F) bool RimGlb_RandomInt(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 1;
    RimParam* params = cmd->params;
    g_gamePointers->rimRandomInt = Random_Range(params[0].i, params[1].i);
    result->i = g_gamePointers->rimRandomInt;
    return true;
}

// 0x21: the last random integer.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=gp poke=0x409006B4:int
PON_FUNC(0x001241BE) bool RimGlb_LastRandomInt(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 1;
    result->i = g_gamePointers->rimRandomInt;
    return true;
}

// 0x22: the last random float.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=gp poke=0x409006B8:int
PON_FUNC(0x001241DD) bool RimGlb_LastRandomFloat(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 2;
    result->i = *(s32*)&g_gamePointers->rimRandomFloat;
    return true;
}

// 0x1A: add goal params[0] (kind 0); HUD message 0x6C unless params[1].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int poke=0x4040000C:{0|1}
PON_FUNC(0x001241FC) bool RimGlb_AddGoal(RimContext*, void*, RimCommand* cmd, RimParam*) {
    g_pPlayer->AddGoal(0, cmd->params[0].i, -1);
    if (cmd->params[1].i == 0)
        Hud_Message_000F9898(0x6C, NULL);
    return true;
}

// 0x1C: add goal params[0] of kind 1 with value params[1]; message unless params[2].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int poke=0x4040000C:int poke=0x40400014:{0|1}
PON_FUNC(0x00124231) bool RimGlb_AddGoalValue(RimContext*, void*, RimCommand* cmd, RimParam*) {
    g_pPlayer->AddGoal(1, cmd->params[0].i, cmd->params[1].i);
    if (cmd->params[2].i == 0)
        Hud_Message_000F9898(0x6C, NULL);
    return true;
}

// 0x1D: add goal params[0] of kind 2; message unless params[1].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int poke=0x4040000C:{0|1}
PON_FUNC(0x00124267) bool RimGlb_AddGoal2(RimContext*, void*, RimCommand* cmd, RimParam*) {
    g_pPlayer->AddGoal(2, cmd->params[0].i, -1);
    if (cmd->params[1].i == 0)
        Hud_Message_000F9898(0x6C, NULL);
    return true;
}

// 0x1B: goal params[0] done.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int
PON_FUNC(0x0012429C) bool RimGlb_SetGoalDone(RimContext*, void*, RimCommand* cmd, RimParam*) {
    g_pPlayer->SetGoalDone(cmd->params[0].i);
    return true;
}

// 0x1E: request level params[0] / load point params[1] (with params[4]: the
// target is stored and level 0x13 loaded first); refused while a request is
// active.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int poke=0x4040000C:int
// PON_TEST: poke=0x40400024:{0|1|0x100} poke=0x002EED4C:{-1|-1|3} poke=0x002EED50:int
PON_FUNC(0x001242B7) bool RimGlb_RequestLoadLevel(RimContext*, void*, RimCommand* cmd, RimParam*) {
    bool viaLevel19 = cmd->params[4].i != 0;
    s32 next = g_rimNextLevel_002EED4C;
    g_rimLoadLevel_002EFB54 = -1;
    g_rimLoadLoadpoint_002EFB58 = -1;
    if (next == -1) {
        if (viaLevel19) {
            g_rimLoadLevel_002EFB54 = cmd->params[0].i;
            g_rimLoadLoadpoint_002EFB58 = cmd->params[1].i;
            Fn_001383B3(0x13, 1, 0, 0);
        } else {
            Fn_001383B3(cmd->params[0].i, cmd->params[1].i, 0, 0);
        }
    } else {
        RimTrace("REQUESTLOADLEVEL: another request is already active [%d,%d]\n", next, g_rimNextLoadpoint_002EED50);
    }
    return true;
}

// 0x1F: section params[0] flag 0x80 on / off (params[1]).
// PON_FIXTURE sect: use=cmd use=gp stub=0x000C1F73:{0|0x40500000|0x40500000} poke=0x40500000:int
// PON_FIXTURE sect: poke=0x40400004:int poke=0x4040000C:{0|1|0x100}
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=sect
PON_FUNC(0x00124331) bool RimGlb_SectionFlag80(RimContext*, void*, RimCommand* cmd, RimParam*) {
    s32 handle = cmd->params[0].i;
    RimSection* section = Level_FindSection_000C1F73(g_gamePointers->m_13C, handle);
    if (section == NULL) {
        RimTrace("RIM ERROR: Unable to find section by handle %x\n", handle);
        return false;
    }
    if (cmd->params[1].i != 0)
        section->m_flags01 |= 0x80;
    else
        section->m_flags01 &= 0x7F;
    return true;
}

// 0x20: show the score or not.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:{0|1|0x100}
PON_FUNC(0x00124380) bool RimGlb_EnableScore(RimContext*, void*, RimCommand* cmd, RimParam*) {
    g_pPlayer->EnableScore(cmd->params[0].i != 0);
    return true;
}

// 0x31: the score (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool poke=0x002F304C:int
PON_FUNC(0x001243A0) bool RimGlb_GetScore(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 1;
    result->i = g_pPlayer->m_score;
    return true;
}

// 0x63: add params[0] to the score.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int
PON_FUNC(0x001243BC) bool RimGlb_AddScore(RimContext*, void*, RimCommand* cmd, RimParam*) {
    g_pPlayer->AddScore(cmd->params[0].i);
    return true;
}

// 0x2D: reset the score.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool
PON_FUNC(0x001243D7) bool RimGlb_ResetScore(RimContext*, void*, RimCommand*, RimParam*) {
    g_pPlayer->m_score = 0;
    return true;
}

// 0x23: set player bit params[0] of +0x24 (the level save's +0x88 is set when
// it was set already).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int stub=0x00048233:{0|1|0x100}
// PON_TEST: poke=0x002EED60:0x40500000
PON_FUNC(0x001243E3) bool RimGlb_SetBit24(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (g_pPlayer->IsBit24Set(cmd->params[0].i))
        g_rimLevelSave_002EED60->m_88 = 1;
    g_pPlayer->SetBit24(cmd->params[0].i);
    return true;
}

// 0x24: the same for +0x28.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int stub=0x00048258:{0|1|0x100}
// PON_TEST: poke=0x002EED60:0x40500000
PON_FUNC(0x00124424) bool RimGlb_SetBit28(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (g_pPlayer->IsBit28Set(cmd->params[0].i))
        g_rimLevelSave_002EED60->m_88 = 1;
    g_pPlayer->SetBit28(cmd->params[0].i);
    return true;
}

// 0x25: player bit params[0] of +0x24 (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int stub=0x00048233:{0|1|0x100}
PON_FUNC(0x00124465) bool RimGlb_IsBit24Set(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = g_pPlayer->IsBit24Set(cmd->params[0].i);
    return true;
}

// 0x26: player bit params[0] of +0x28 (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int stub=0x00048258:{0|1|0x100}
PON_FUNC(0x0012448E) bool RimGlb_IsBit28Set(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = g_pPlayer->IsBit28Set(cmd->params[0].i);
    return true;
}

// 0x29: 0x000A5B28 for the player's zone (debug level type 4 only).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=gp poke=0x002EF594:0x40780000
// PON_TEST: poke=0x40780314:{4|4|3} poke=0x40400004:int poke=0x4040000C:int poke=0x410001A0:int
PON_FUNC(0x001244B7) bool RimGlb_Fn29(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (g_debugSettings->m_314 != 4)
        return false;
    RimParam* params = cmd->params;
    GamePointers* gp = g_gamePointers;
    Fn_000A5B28(gp, Rim_PlayerActor()->zone, gp->m_484, 0, (f32)params[0].i, 0.0f, 0xFF, 0xFF, 0xFF, params[1].i,
                0);
    return true;
}

// 0x2A: set the difficulty (0x002EF598, hypothesis).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int
PON_FUNC(0x00124518) bool RimGlb_SetDifficulty(RimContext*, void*, RimCommand* cmd, RimParam*) {
    g_rimDifficulty_002EF598 = cmd->params[0].i;
    return true;
}

// 0x2B: the difficulty (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool poke=0x002EF598:int
PON_FUNC(0x0012452D) bool RimGlb_GetDifficulty(RimContext*, void*, RimCommand*, RimParam* result) {
    result->i = 0;
    result->type = 1;
    result->i = g_rimDifficulty_002EF598;
    return true;
}

// 0x2C: Louie 0x00145861 on item params[0] (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x002EFB4C:0x40700000 poke=0x40400004:int
// PON_TEST: stub=0x00144DA7:{0|0x40720000} stub=0x00145861:{0|1|0x100}
PON_FUNC(0x0012454A) bool RimGlb_LouieItemState(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimLouieItem* item = g_rimLouie_002EFB4C->FindItem_00144DA7(cmd->params[0].i, 0);
    if (g_rimLouie_002EFB4C->Fn_00145861(item))
        result->i = 1;
    return true;
}

// 0x2E: count kills or not.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:{0|1|0x100}
PON_FUNC(0x0012458A) bool RimGlb_CountKills(RimContext*, void*, RimCommand* cmd, RimParam*) {
    g_pPlayer->m_countKills = cmd->params[0].i != 0;
    return true;
}

// 0x2F: the kills (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool poke=0x002F3054:int
PON_FUNC(0x001245A7) bool RimGlb_GetKills(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 1;
    result->i = g_pPlayer->m_kills;
    return true;
}

// 0x30: reset the kills.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool
PON_FUNC(0x001245C3) bool RimGlb_ResetKills(RimContext*, void*, RimCommand*, RimParam*) {
    g_pPlayer->m_kills = 0;
    return true;
}

// 0x32: script objects 0x0001ADE8(params[0], params[1]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=so
PON_FUNC(0x001245CF) bool RimGlb_Script32(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    ScriptObjects_Fn_0001ADE8(Rim_ScriptObjects(), params[0].i, params[1].i);
    return true;
}

// 0x33: script objects 0x0001AE11(params[0]) (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=so stub=0x0001AE11:{0|1|0x100}
PON_FUNC(0x001245EE) bool RimGlb_Script33(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = ScriptObjects_Fn_0001AE11(Rim_ScriptObjects(), cmd->params[0].i);
    return true;
}

// 0x34: sound state params[0], params[1] (third argument 1).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int poke=0x4040000C:int
PON_FUNC(0x00124618) bool RimGlb_SetSoundState(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    SX2Game_SetSoundState(params[0].i, params[1].i, 1);
    return true;
}

// 0xC8: actor params[0] +0x4E8 = params[1] when in 0..5.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd stub=0x00118B0A:{0|0x41000000} poke=0x40400004:{0|5}
// PON_TEST: poke=0x4040000C:{-1|0|3|5|6}
PON_FUNC(0x00124635) bool RimGlb_SetActor4E8(RimContext*, void*, RimCommand* cmd, RimParam*) {
    s32 handle = cmd->params[0].i;
    RimGlobalActor* actor = handle != 0 ? (RimGlobalActor*)Rim_FindActor(handle, 0, 0) : NULL;
    if (actor == NULL)
        return false;
    s32 value = cmd->params[1].i;
    if (value >= 0 && value <= 5)
        actor->m_4E8 = value;
    return true;
}

// 0x68: GamePointers +0x574 bits params[0] on / off (params[1]) while +0x570.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=gp poke=0x40900570:{0|1} poke=0x40900574:int
// PON_TEST: poke=0x40400004:int poke=0x4040000C:{0|1}
PON_FUNC(0x00124679) bool RimGlb_SetFlags574(RimContext*, void*, RimCommand* cmd, RimParam*) {
    GamePointers* gp = g_gamePointers;
    if (gp->m_570 != 0) {
        u32 bits = cmd->params[0].i;
        if (cmd->params[1].i != 0)
            gp->m_574 |= bits;
        else
            gp->m_574 &= ~bits;
    }
    return true;
}

// 0x69: whether any of the bits params[0] of +0x574 is set (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=gp poke=0x40900570:{0|1} poke=0x40900574:int
// PON_TEST: poke=0x40400004:int
PON_FUNC(0x001246AD) bool RimGlb_TestFlags574(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    GamePointers* gp = g_gamePointers;
    if (gp->m_570 != 0 && (gp->m_574 & cmd->params[0].i))
        result->i = 1;
    return true;
}

// 0x36: copy the layers of material params[1] (CRC) into material params[0].
// PON_FIXTURE mat: use=cmd poke=0x40400004:{0|7|7|7} poke=0x4040000C:{0|9|9|9}
// PON_FIXTURE mat: poke=0x0030FDE8:{0|0x40500000|0x40500000} stub=0x0014B4CD:{0|0x40510000|0x40520000}
// PON_FIXTURE mat: poke=0x40510008:{0|0x40530000} poke=0x40520008:{0|0x40540000}
// PON_FIXTURE mat: poke=0x40530054:{2|3} poke=0x40540054:{2|3}
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=256 use=mat
PON_FUNC(0x001246E3) bool RimGlb_MaterialReplace(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    s32 oldCrc = params[0].i;
    s32 newCrc = params[1].i;
    if (oldCrc == 0 || newCrc == 0) {
        RimTrace("RIM MaterialReplace: Invalid crcs\n");
        return false;
    }
    if (g_rimResources_0030FDE8 == NULL) {
        RimTrace("RIM ERORR MaterialReplace: no ResourceManager!\n");
        return true;
    }
    RimMaterialRef* oldRef = g_rimResources_0030FDE8->FindMaterial_0014B4CD(oldCrc, 0, 0x20);
    if (oldRef == NULL || oldRef->material == NULL) {
        RimTrace("RIM MaterialReplace: old material not found, (%d/%u/%x)\n", oldCrc, oldCrc, oldCrc);
        return false;
    }
    RimMaterialRef* newRef = g_rimResources_0030FDE8->FindMaterial_0014B4CD(newCrc, 0, 0x20);
    if (newRef == NULL || newRef->material == NULL) {
        RimTrace("RIM MaterialReplace: new material not found, (%d/%u/%x)\n", newCrc, newCrc, newCrc);
        return false;
    }
    RimMaterial* dst = oldRef->material;
    RimMaterial* src = newRef->material;
    if (dst->numLayers != src->numLayers) {
        RimTrace("RIM MaterialReplace: mismatching number of layers, (%d/%u/%x)\n", newCrc, newCrc, newCrc);
        return false;
    }
    memcpy(dst->layers, src->layers, 0x50);
    memcpy(dst->m_C0, src->m_C0, 0x10);
    return true;
}

// 0x37: jump to frame params[0] of the running script (index of the frame
// that contains it; its flag 2 set).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cmd poke=0x0030F77C:0x40A00000
// PON_TEST: poke=0x40A00016:{0|1|2|4} poke=0x40A0001C:0x40A10000 poke=0x40A10000:2 poke=0x40A10008:5
// PON_TEST: poke=0x40A10010:8 poke=0x40A10018:12 poke=0x40400004:{0|2|3|5|7|8|11|12|20|0x10006}
PON_FUNC(0x001247CE) bool RimGlb_GotoFrame(RimContext*, void*, RimCommand* cmd, RimParam*) {
    CRim* rim = g_currentRim;
    s16 frame = (s16)cmd->params[0].i;
    rim->flags |= 2;
    rim->frame = frame;
    RimFrame* frames = rim->frames;
    s32 i = 0;
    for (; i < rim->numFrames - 1; i++, frames++) {
        s32 f = rim->frame;
        if (f >= frames[0].frame && f < frames[1].frame)
            break;
    }
    rim->m_20 = 0;
    rim->m_0E = rim->frame;
    rim->frameIndex = (u16)i;
    return true;
}

// 0x3C: HUD 0x000F88E7(params[0], {params[1], params[2]}).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int poke=0x4040000C:int poke=0x40400014:int
PON_FUNC(0x0012482E) bool RimGlb_Hud3C(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    s32 values[2];
    for (s32 i = 0; i < 2; i++)
        values[i] = params[1 + i].i;
    Hud_Fn_000F88E7(params[0].i, values);
    return true;
}

// 0x3D: HUD 0x000F989D(params[0]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int
PON_FUNC(0x00124861) bool RimGlb_Hud3D(RimContext*, void*, RimCommand* cmd, RimParam*) {
    Hud_Fn_000F989D(cmd->params[0].i);
    return true;
}

// 0x3E: HUD message params[0] with {params[1], params[2]}.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int poke=0x4040000C:int poke=0x40400014:int
PON_FUNC(0x00124877) bool RimGlb_HudMessage(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    s32 values[2];
    for (s32 i = 0; i < 2; i++)
        values[i] = params[1 + i].i;
    Hud_Message_000F9898(params[0].i, values);
    return true;
}

// 0x56: HUD 0x000F95FA(params[0]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int
PON_FUNC(0x001248AA) bool RimGlb_Hud56(RimContext*, void*, RimCommand* cmd, RimParam*) {
    Hud_Fn_000F95FA(cmd->params[0].i);
    return true;
}

// 0x41: Louie HUD 0x000F9529 (debug setting +0x2E8 only).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=louie
PON_FUNC(0x001248C0) bool RimGlb_Hud41(RimContext*, void*, RimCommand*, RimParam*) {
    if (g_debugSettings->m_2E8 == 0)
        return false;
    RimHud* hud = g_rimLouie_002EFB4C->hud;
    if (hud != NULL)
        hud->Fn_000F9529();
    return true;
}

// 0x42: Louie HUD 0x000F967D(params[0], params[1]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=louie poke=0x40400004:int poke=0x4040000C:int
PON_FUNC(0x001248E4) bool RimGlb_Hud42(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (g_debugSettings->m_2E8 == 0)
        return false;
    RimHud* hud = g_rimLouie_002EFB4C->hud;
    if (hud != NULL)
        hud->Fn_000F967D(cmd->params[0].i, cmd->params[1].i);
    return true;
}

// 0x43: Louie HUD 0x000F8D7B.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=louie
PON_FUNC(0x00124919) bool RimGlb_Hud43(RimContext*, void*, RimCommand*, RimParam*) {
    if (g_debugSettings->m_2E8 == 0)
        return false;
    RimHud* hud = g_rimLouie_002EFB4C->hud;
    if (hud != NULL)
        hud->Fn_000F8D7B();
    return true;
}

// 0x85: Louie 0x00145490(params[0], params[1]) (debug setting +0x2E8 only).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=louie poke=0x40400004:int poke=0x4040000C:int
PON_FUNC(0x0012493D) bool RimGlb_Louie85(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (g_debugSettings->m_2E8 == 0)
        return false;
    g_rimLouie_002EFB4C->Fn_00145490(cmd->params[0].i, cmd->params[1].i);
    return true;
}

// 0x45: Louie 0x00145D62(params[0], params[1]) (debug setting +0x2E8 only).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=louie poke=0x40400004:int poke=0x4040000C:int
PON_FUNC(0x0012496D) bool RimGlb_Louie45(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (g_debugSettings->m_2E8 == 0)
        return false;
    g_rimLouie_002EFB4C->Fn_00145D62(cmd->params[0].i, cmd->params[1].i);
    return true;
}

// Flag id `table` of the block at 0x002FBE10, or the default.
#define RIM_FLAG_ID(field, def) (g_rimFlagIds_002FBE10 != NULL ? g_rimFlagIds_002FBE10->field : (def))

// 0x39: one of twelve flags of the object at 0x00310188 (cases 1-4: either of
// two fixed flags; 5-12: a flag number from the block at 0x002FBE10 or a
// default) (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=256 use=cmd poke=0x40400004:{0|1|2|3|4|5|6|7|8|9|10|11|12|13}
// PON_TEST: poke=0x002FBE10:{0|0x40500000} stub=0x0003A84C:{0|1|0|0x100}
PON_FUNC(0x0012499D) bool RimGlb_IsFlagSet39(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    s32 flag;
    switch (cmd->params[0].i) {
    case 1:
        result->i = g_rimFlags_00310188->IsSet_0003A84C(2) || g_rimFlags_00310188->IsSet_0003A84C(0x10);
        return true;
    case 2:
        result->i = g_rimFlags_00310188->IsSet_0003A84C(3) || g_rimFlags_00310188->IsSet_0003A84C(0x11);
        return true;
    case 3:
        result->i = g_rimFlags_00310188->IsSet_0003A84C(4) || g_rimFlags_00310188->IsSet_0003A84C(0x12);
        return true;
    case 4:
        result->i = g_rimFlags_00310188->IsSet_0003A84C(5) || g_rimFlags_00310188->IsSet_0003A84C(0x13);
        return true;
    case 5:
        flag = RIM_FLAG_ID(m_28, 8);
        break;
    case 6:
        flag = RIM_FLAG_ID(m_2C, 6);
        break;
    case 7:
        flag = RIM_FLAG_ID(m_20, 0xB);
        break;
    case 8:
        flag = RIM_FLAG_ID(m_08, 9);
        break;
    case 9:
        flag = RIM_FLAG_ID(m_10, 7);
        break;
    case 10:
        flag = RIM_FLAG_ID(m_0C, 6);
        break;
    case 11:
        flag = RIM_FLAG_ID(m_14, 8);
        break;
    case 12:
        flag = RIM_FLAG_ID(m_18, 0xE);
        break;
    default:
        return true;
    }
    result->i = g_rimFlags_00310188->IsSet_0003A84C(flag);
    return true;
}

// 0x3F: script objects 0x0001B031(params[0], params[1] != 0).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=so
PON_FUNC(0x00124B03) bool RimGlb_Script3F(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    ScriptObjects_Fn_0001B031(Rim_ScriptObjects(), params[0].i, params[1].i != 0);
    return true;
}

// 0x40: script objects 0x0001B056(params[0]) (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=so stub=0x0001B056:{0|1|0x100}
PON_FUNC(0x00124B27) bool RimGlb_Script40(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = ScriptObjects_Fn_0001B056(Rim_ScriptObjects(), cmd->params[0].i);
    return true;
}

// 0x46: script objects 0x0001AE3B(params[0]) (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=so
PON_FUNC(0x00124B51) bool RimGlb_Script46(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 1;
    result->i = ScriptObjects_Fn_0001AE3B(Rim_ScriptObjects(), cmd->params[0].i);
    return true;
}

// 0x47: the frames the player spent in his team (CSX3Player +0x30) (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool poke=0x002F3070:int
PON_FUNC(0x00124B7B) bool RimGlb_GetTeamFrames(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 1;
    result->i = g_pPlayer->m_teamFrames;
    return true;
}

// 0x49: time since the last kill by the player (params[0]) or of an enemy (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:{0|1}
PON_FUNC(0x00124B97) bool RimGlb_TimeSinceKill(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 1;
    if (cmd->params[0].i != 0)
        result->i = g_pPlayer->TimeSince38();
    else
        result->i = g_pPlayer->TimeSince34();
    return true;
}

// 0x4C: enemies in the player's team (0), team params[1] (1) or all teams (2) (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:{0|1|2|3} poke=0x4040000C:int
PON_FUNC(0x00124BCA) bool RimGlb_CountEnemies(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->i = 0;
    result->type = 1;
    RimParam* params = cmd->params;
    switch (params[0].i) {
    case 0:
        result->i = g_pPlayer->CountEnemiesInPlayerTeam();
        break;
    case 1:
        result->i = g_pPlayer->CountEnemiesInTeam(params[1].i);
        break;
    case 2:
        result->i = g_pPlayer->CountEnemiesInAllTeams();
        break;
    }
    return true;
}

// 0x4D: the player's deaths (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool poke=0x002F307C:int
PON_FUNC(0x00124C1F) bool RimGlb_GetDeaths(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 1;
    result->i = g_pPlayer->m_deaths;
    return true;
}

// 0x4E: reset the deaths.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool
PON_FUNC(0x00124C3B) bool RimGlb_ResetDeaths(RimContext*, void*, RimCommand*, RimParam*) {
    g_pPlayer->m_deaths = 0;
    return true;
}

// 0xCE: count a death.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool poke=0x002F307C:int
PON_FUNC(0x00124C47) bool RimGlb_AddDeath(RimContext*, void*, RimCommand*, RimParam*) {
    g_pPlayer->m_deaths++;
    return true;
}

// 0x4F: whether goal params[0] is done (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int stub=0x00048EB2:{0|1|0x100}
PON_FUNC(0x00124C52) bool RimGlb_IsGoalDone(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = g_pPlayer->IsGoalDone(cmd->params[0].i);
    return true;
}

// 0x51: whether NIM mode is on (GamePointers flag 0x10) (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=gp poke=0x40900000:int
PON_FUNC(0x00124C7B) bool RimGlb_IsNIMMode(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = (g_gamePointers->m_000 >> 4) & 1;
    return true;
}

// 0xCA: 0x002EED58 (byte) (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool poke=0x002EED58:int
PON_FUNC(0x00124C99) bool RimGlb_Get2EED58(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = g_rim2EED58;
    return true;
}

// 0xCD: 1 unless none of the selected conditions holds: NIM mode
// (params[0]), 0x002EED58 (params[1]), the player missing or dying (params[2]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=256 use=cmd use=gp poke=0x40400004:{0|1} poke=0x4040000C:{0|1}
// PON_TEST: poke=0x40400014:{0|1} poke=0x40900000:{0|0x10} poke=0x002EED58:{0|1} poke=0x40900144:{0|0x41000000}
// PON_TEST: poke=0x41000178:0x41400000 poke=0x414005D4:{0|0x400000|0xFFBFFFFF}
PON_FUNC(0x00124CB0) bool RimGlb_IsBusy(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 1;
    RimParam* params = cmd->params;
    GamePointers* gp = g_gamePointers;
    if (params[0].i != 0 && (gp->m_000 & 0x10))
        return true;
    if (params[1].i != 0 && g_rim2EED58 != 0)
        return true;
    if (params[2].i != 0) {
        RimActor* player = (RimActor*)gp->playerActor;
        if (player == NULL || (player->ai->m_flags5D4 & 0x400000))
            return true;
    }
    result->i = 0;
    return true;
}

// 0x52: flight camera time params[0] (debug level type 4 only).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=vp poke=0x002EF594:0x40780000 poke=0x40780314:{4|4|3}
// PON_TEST: stub=0x00054C97:{0|0x41500000} poke=0x40400004:int
PON_FUNC(0x00124D0B) bool RimGlb_FlightCamTime(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (g_debugSettings->m_314 == 4) {
        CFlightCam* flight = (CFlightCam*)Rim_Blender()->FindCamera(10, false, 20.0f);
        if (flight != NULL)
            flight->SetTime(cmd->params[0].i);
    }
    return true;
}

// 0x53: set the debug level type (+0x314).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x002EF594:0x40780000 poke=0x40400004:int
PON_FUNC(0x00124D52) bool RimGlb_SetLevelType(RimContext*, void*, RimCommand* cmd, RimParam*) {
    g_debugSettings->m_314 = cmd->params[0].i;
    return true;
}

// 0x54 / 0x55: obsolete.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool
PON_FUNC(0x00124D6E) bool RimGlb_SetMaxFocusEnergy(RimContext*, void*, RimCommand*, RimParam*) {
    RimLog_0012B5F2("SetMaxFocusEnergy is OBSOLETE and no longer does anything\n");
    return true;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool
PON_FUNC(0x00124D7C) bool RimGlb_SetFocusGrowthStage(RimContext*, void*, RimCommand*, RimParam*) {
    RimLog_0012B5F2("SetFocusGrowthStage is OBSOLETE and no longer does anything\n");
    return true;
}

// 0x57: GamePointers +0x44C bits params[0] on / off (params[1]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=gp poke=0x4090044C:int poke=0x40400004:int
// PON_TEST: poke=0x4040000C:{0|1}
PON_FUNC(0x00124D8A) bool RimGlb_SetRimFlags(RimContext*, void*, RimCommand* cmd, RimParam*) {
    u32 bits = cmd->params[0].i;
    if (cmd->params[1].i != 0)
        g_gamePointers->rimFlags |= bits;
    else
        g_gamePointers->rimFlags &= ~bits;
    return true;
}

// 0x58: whether any of the bits params[0] of +0x44C is set (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=gp poke=0x4090044C:int poke=0x40400004:int
PON_FUNC(0x00124DB6) bool RimGlb_TestRimFlags(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = (g_gamePointers->rimFlags & cmd->params[0].i) != 0;
    return true;
}

// 0x59: whether bit 0x8000 of +0x44C is set; clears it (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=gp poke=0x4090044C:{0|0x8000|0xFFFF7FFF|-1}
PON_FUNC(0x00124DE1) bool RimGlb_TakeRimFlag8000(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = 0;
    if (g_gamePointers->rimFlags & 0x8000) {
        result->i = 1;
        g_gamePointers->rimFlags &= ~0x8000;
    }
    return true;
}

// 0x5A: flight camera flag +0xC0.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=vp stub=0x00054C97:{0|0x41500000} poke=0x40400004:{0|1|0x100}
PON_FUNC(0x00124E14) bool RimGlb_FlightCamC0(RimContext*, void*, RimCommand* cmd, RimParam*) {
    bool on = cmd->params[0].i != 0;
    CFlightCam* flight = (CFlightCam*)Rim_Blender()->FindCamera(10, false, 20.0f);
    if (flight != NULL)
        flight->m_C0 = on;
    return true;
}

// 0x5B: script objects 0x0001AEA6(params[0], params[1] (bytes), params[2] != 0, params[3]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=so poke=0x40400014:{0|1|0x100} poke=0x4040001C:int
PON_FUNC(0x00124E52) bool RimGlb_Script5B(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    ScriptObjects_Fn_0001AEA6(Rim_ScriptObjects(), (u8)params[0].i, (u8)params[1].i, params[2].i != 0,
                              params[3].i);
    return true;
}

// 0x5C: script objects 0x0001AE7B(1).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=so
PON_FUNC(0x00124E84) bool RimGlb_Script5C(RimContext*, void*, RimCommand*, RimParam*) {
    ScriptObjects_Fn_0001AE7B(Rim_ScriptObjects(), 1);
    return true;
}

// 0x5D: script objects byte +0x80 (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=so poke=0x40600080:int
PON_FUNC(0x00124E95) bool RimGlb_Script5D(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = ((u8*)Rim_ScriptObjects())[0x80];
    return true;
}

// 0x5E: script objects 0x0001B06D(params[0], params[1] != 0).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=so
PON_FUNC(0x00124EB3) bool RimGlb_Script5E(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    ScriptObjects_Fn_0001B06D(Rim_ScriptObjects(), params[0].i, params[1].i != 0);
    return true;
}

// 0x62: reset GamePointers +0x520-0x5B4 (copies +0x53C to +0x524 and +0x590 to +0x578).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=gp poke=0x4090053C:int poke=0x40900540:int poke=0x40900544:int
// PON_TEST: poke=0x40900590:int poke=0x40900594:int poke=0x40900598:int
PON_FUNC(0x00124ED7) bool RimGlb_ResetState520(RimContext*, void*, RimCommand*, RimParam*) {
    g_gamePointers->tieUpFlags = 0;
    g_gamePointers->m_574 = 0;
    GamePointers* gp = g_gamePointers;
    gp->m_530.y = 0.0f;
    gp->m_530.z = 0.0f;
    gp->m_530.x = 0.0f;
    g_gamePointers->m_560 = 0;
    gp = g_gamePointers;
    gp->m_584.y = 0.0f;
    gp->m_584.z = 0.0f;
    gp->m_584.x = 0.0f;
    g_gamePointers->m_5B4 = 0;
    gp = g_gamePointers;
    *(u32*)&gp->m_524.x = *(u32*)&gp->m_53C.x;
    *(u32*)&gp->m_524.y = *(u32*)&gp->m_53C.y;
    *(u32*)&gp->m_524.z = *(u32*)&gp->m_53C.z;
    gp = g_gamePointers;
    *(u32*)&gp->m_578.x = *(u32*)&gp->m_590.x;
    *(u32*)&gp->m_578.y = *(u32*)&gp->m_590.y;
    *(u32*)&gp->m_578.z = *(u32*)&gp->m_590.z;
    return true;
}

// 0x5F: script objects 0x0001B092(params[0]) (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=so stub=0x0001B092:{0|1|0x100}
PON_FUNC(0x00124F87) bool RimGlb_Script5F(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = ScriptObjects_Fn_0001B092(Rim_ScriptObjects(), cmd->params[0].i);
    return true;
}

// Critter kind of a script value: 0 -> 0, 1 -> 2, 2 -> 4, 3 -> 3, 4 -> 5,
// others 0. /GL convention: the argument in ECX; callers keep EDX across it.
// PON_TEST: conv=fastcall args={0|1|2|3|4|5|-1|0x100} ret=int
PON_FUNC(0x00124FB1) s32 __fastcall Rim_CritterKind(s32 kind) {
    switch (kind) {
    case 1:
        return 2;
    case 2:
        return 4;
    case 3:
        return 3;
    case 4:
        return 5;
    default:
        return 0;
    }
}

// "crit": the running script 0x40A00000 with header 0x40A10000 (position at
// +0x4C) or none.
// PON_FIXTURE crit: use=cmd poke=0x0030F77C:{0|0x40A00000|0x40A00000|0x40A00000} poke=0x40A00024:{0|0x40A10000|0x40A10000}
// PON_FIXTURE crit: poke=0x40A1004C:float poke=0x40A10050:float poke=0x40A10054:float poke=0x40400004:int
// PON_FIXTURE crit: poke=0x4040000C:{0|1|2|3|4|7} poke=0x40400014:int poke=0x4040001C:float execute=0x00124FB1
// PON_FIXTURE kindmask: argmask=0x00124FB1:0:0 argmask=0x00124FB1:1:0 argmask=0x00124FB1:2:0 argmask=0x00124FB1:3:0
// Rim_CritterKind takes its argument in ECX (compared); the original calls it
// after pushing the outer call's first arguments, which the harness counts as
// its stack arguments: "kindmask" leaves those words out of its comparison
// (they are compared at the outer call).
// 0x60: spawn critter flock params[0] at the script's position (kind
// params[1], params[2], params[3]); false without a script.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=crit use=kindmask
PON_FUNC(0x00124FD3) bool RimGlb_CritterSpawn(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (g_currentRim == NULL || g_currentRim->header == NULL)
        return false;
    RimHeader* header = g_currentRim->header;
    f32 pos[3];
    pos[0] = header->pos[0];
    pos[1] = header->pos[1];
    pos[2] = header->pos[2];
    RimParam* params = cmd->params;
    Critter_Spawn_000BF7FE(params[0].i, pos, Rim_CritterKind(params[1].i), params[2].i, params[3].f, NULL, 1.0f);
    return true;
}

// 0xA5: as 0x60 with trigger params[4] and a speed params[5] (outside
// [-0.1, 1.1]: 1).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=256 use=crit use=kindmask stub=0x00118C5F:{0|0x40500000}
// PON_TEST: poke=0x40400024:int
// PON_TEST: poke=0x4040002C:{0|0xBDCCCCCD|0xBDCCCCCE|0x3F8CCCCD|0x3F8CCCCE|0x3F000000|0x7FC00000|0xC0000000}
PON_FUNC(0x0012503F) bool RimGlb_CritterSpawnAtTrigger(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (g_currentRim == NULL || g_currentRim->header == NULL)
        return false;
    RimHeader* header = g_currentRim->header;
    f32 pos[3];
    pos[0] = header->pos[0];
    pos[1] = header->pos[1];
    pos[2] = header->pos[2];
    RimParam* params = cmd->params;
    s32 a = params[2].i;
    f32 b = params[3].f;
    s32 kind = params[1].i;
    s32 flock = params[0].i;
    RimTrigger* trigger = Rim_FindTrigger(params[4].i, NULL);
    f32 speed = cmd->params[5].f;
    if (-0.1f > speed || speed > 1.1f)
        speed = 1.0f;
    Critter_Spawn_000BF7FE(flock, pos, Rim_CritterKind(kind), a, b, trigger, speed);
    return true;
}

// 0x73: critter 0x000BC9A6(params[0]) (false without a script).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=crit
PON_FUNC(0x00125109) bool RimGlb_Critter73(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (g_currentRim == NULL || g_currentRim->header == NULL)
        return false;
    Critter_Fn_000BC9A6(cmd->params[0].i);
    return true;
}

// 0x61: critters params[0] at the script's position within 200 (on: params[1]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=crit argmask=0x000BEB72:2:0xFF
PON_FUNC(0x00125132) bool RimGlb_Critter61(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (g_currentRim == NULL || g_currentRim->header == NULL)
        return false;
    RimHeader* header = g_currentRim->header;
    RimParam* params = cmd->params;
    bool on = params[1].i != 0;
    s32 a = params[0].i;
    f32 pos[3];
    pos[0] = header->pos[0];
    pos[1] = header->pos[1];
    pos[2] = header->pos[2];
    Critter_Fn_000BEB72(a, pos, on, 200.0f);
    return true;
}

// 0x76: as 0x61 at trigger params[2] with its radius (not tested for NULL).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=crit stub=0x00118C5F:0x40500000
// PON_TEST: poke=0x40500038:float poke=0x4050003C:float poke=0x40500040:float poke=0x40500054:float
// PON_TEST: argmask=0x000BEB72:2:0xFF
PON_FUNC(0x0012519B) bool RimGlb_Critter76(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (g_currentRim == NULL || g_currentRim->header == NULL)
        return false;
    RimParam* params = cmd->params;
    s32 a = params[0].i;
    RimTrigger* trigger = Rim_FindTrigger(params[2].i, NULL);
    bool on = cmd->params[1].i != 0;
    f32 pos[3];
    pos[0] = trigger->pos.x;
    pos[1] = trigger->pos.y;
    pos[2] = trigger->pos.z;
    Critter_Fn_000BEB72(a, pos, on, trigger->radius);
    return true;
}

// 0x6D: critter 0x000BEC1A(params[0], 0x000BB6B5(params[1])).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int poke=0x4040000C:int
PON_FUNC(0x00125214) bool RimGlb_Critter6D(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    s32 a = params[0].i;
    Critter_Fn_000BEC1A(a, Critter_Fn_000BB6B5(params[1].i));
    return true;
}

// 0x77: critter 0x000BC9EE(params[0], params[1] != 0).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int poke=0x4040000C:{0|1|0x100}
PON_FUNC(0x00125238) bool RimGlb_Critter77(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    Critter_Fn_000BC9EE(params[0].i, params[1].i != 0);
    return true;
}

// 0x78: critter 0x000BBCA6.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool
PON_FUNC(0x00125257) bool RimGlb_Critter78(RimContext*, void*, RimCommand*, RimParam*) {
    Critter_Fn_000BBCA6();
    return true;
}

// Critter calls (params[0], params[1] float).
// PON_FIXTURE cf: use=cmd poke=0x40400004:int poke=0x4040000C:float
// 0x79
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cf
PON_FUNC(0x0012525F) bool RimGlb_Critter79(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    Critter_Fn_000BCA7F(params[0].i, params[1].f);
    return true;
}

// 0x7A
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cf
PON_FUNC(0x0012527D) bool RimGlb_Critter7A(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    Critter_Fn_000BCA07(params[0].i, params[1].f);
    return true;
}

// 0x7B: critter 0x000BEC5C(params[0], params[1] * 100, params[2] * 100).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cf poke=0x40400014:float
PON_FUNC(0x0012529B) bool RimGlb_Critter7B(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    Critter_Fn_000BEC5C(params[0].i, params[1].f * 100.0f, params[2].f * 100.0f);
    return true;
}

// 0x91: critter 0x000BCADE(params[0], marker params[1]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int poke=0x4040000C:int
PON_FUNC(0x001252DA) bool RimGlb_Critter91(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    s32 a = params[0].i;
    Critter_Fn_000BCADE(a, Rim_FindMarker(params[1].i));
    return true;
}

// 0x99
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cf
PON_FUNC(0x001252FE) bool RimGlb_Critter99(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    Critter_Fn_000BCA45(params[0].i, params[1].f);
    return true;
}

// 0x9A
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cf
PON_FUNC(0x0012531C) bool RimGlb_Critter9A(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    Critter_Fn_000BCA62(params[0].i, params[1].f);
    return true;
}

// 0x9C and 0x9D
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cf
PON_FUNC(0x0012533A) bool RimGlb_Critter9C(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    Critter_Fn_000BCA24(params[0].i, params[1].f);
    return true;
}

// 0xB3
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cf
PON_FUNC(0x00125358) bool RimGlb_CritterB3(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    Critter_Fn_000BCAC1(params[0].i, params[1].f);
    return true;
}

// 0xA0
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cf
PON_FUNC(0x00125376) bool RimGlb_CritterA0(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    Critter_Fn_000BCAA4(params[0].i, params[1].f);
    return true;
}

// 0xA1: critter 0x000BBD38(kind of params[0], params[1]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:{0|1|2|3|4|9} poke=0x4040000C:int
// PON_TEST: execute=0x00124FB1 use=kindmask
PON_FUNC(0x00125394) bool RimGlb_CritterA1(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    s32 a = params[1].i;
    Critter_Fn_000BBD38(Rim_CritterKind(params[0].i), a);
    return true;
}

// 0xA2: critter 0x000BCAFA(kind of params[0], mode of params[1] (0, 1, 2, 3 -> 4,
// else 2), params[2], params[3], params[4] float).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cmd poke=0x40400004:{0|1|2|3|4|9}
// PON_TEST: poke=0x4040000C:{0|1|2|3|4|-1} poke=0x40400014:int poke=0x4040001C:int poke=0x40400024:float
// PON_TEST: execute=0x00124FB1 use=kindmask
PON_FUNC(0x001253B4) bool RimGlb_CritterA2(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    s32 kind = Rim_CritterKind(params[0].i);
    s32 mode;
    switch (params[1].i) {
    case 0:
        mode = 0;
        break;
    case 1:
        mode = 1;
        break;
    case 3:
        mode = 4;
        break;
    default:
        mode = 2;
        break;
    }
    params = cmd->params;
    Critter_Fn_000BCAFA(kind, mode, params[2].i, params[3].i, params[4].f);
    return true;
}

// 0xA3: critter 0x000BEC86(kind of params[0], params[1..4]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:{0|1|2|3|4|9} poke=0x4040000C:int
// PON_TEST: poke=0x40400014:int poke=0x4040001C:int poke=0x40400024:int execute=0x00124FB1 use=kindmask
PON_FUNC(0x00125407) bool RimGlb_CritterA3(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    Critter_Fn_000BEC86(Rim_CritterKind(params[0].i), params[1].i, params[2].i, params[3].i, params[4].i);
    return true;
}

// 0xA4: critter 0x000BBD4D(kind of params[0]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:{0|1|2|3|4|9} execute=0x00124FB1 use=kindmask
PON_FUNC(0x00125431) bool RimGlb_CritterA4(RimContext*, void*, RimCommand* cmd, RimParam*) {
    Critter_Fn_000BBD4D(Rim_CritterKind(cmd->params[0].i));
    return true;
}

// 0xB4: critter 0x000BEC37(params[0], params[1], params[2] float).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int poke=0x4040000C:int poke=0x40400014:float
PON_FUNC(0x0012544D) bool RimGlb_CritterB4(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    Critter_Fn_000BEC37(params[0].i, params[1].i, params[2].f);
    return true;
}

// 0xA6
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cf
PON_FUNC(0x0012546F) bool RimGlb_CritterA6(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    Critter_Fn_000BCB23(params[0].i, params[1].f);
    return true;
}

// 0xA7
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cf
PON_FUNC(0x0012548D) bool RimGlb_CritterA7(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    Critter_Fn_000BCB48(params[0].i, params[1].f);
    return true;
}

// 0x65: script objects 0x0001B0E5(params[0], params[1]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=so
PON_FUNC(0x001254AB) bool RimGlb_Script65(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    ScriptObjects_Fn_0001B0E5(Rim_ScriptObjects(), params[0].i, params[1].i);
    return true;
}

// 0x66: script objects 0x0001B10F(params[0], params[1]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=so
PON_FUNC(0x001254CA) bool RimGlb_Script66(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    ScriptObjects_Fn_0001B10F(Rim_ScriptObjects(), params[0].i, params[1].i);
    return true;
}

// 0x67: script objects 0x0001B161(params[0]) (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=so
PON_FUNC(0x001254E9) bool RimGlb_Script67(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 1;
    result->i = ScriptObjects_Fn_0001B161(Rim_ScriptObjects(), cmd->params[0].i);
    return true;
}

// 0x72: script objects 0x0001B139(params[0], params[1]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=so
PON_FUNC(0x00125513) bool RimGlb_Script72(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    ScriptObjects_Fn_0001B139(Rim_ScriptObjects(), params[0].i, params[1].i);
    return true;
}

// 0x44: set the float at 0x002D085C.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:float
PON_FUNC(0x00125532) bool RimGlb_Set2D085C(RimContext*, void*, RimCommand* cmd, RimParam*) {
    g_rim2D085C = cmd->params[0].f;
    return true;
}

// 0x6A: the player actor's 0x000B2046(params[0] as float).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=gp poke=0x40400004:int
PON_FUNC(0x0012554C) bool RimGlb_PlayerB2046(RimContext*, void*, RimCommand* cmd, RimParam*) {
    Actor_SetFloat_000B2046(Rim_PlayerActor(), (f32)cmd->params[0].i);
    return true;
}

// 0x6C: fade (first argument 0) from black (params[0] != 0: -1) to 0, at once.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:{0|1|0x100}
PON_FUNC(0x00125574) bool RimGlb_FadeReset(RimContext*, void*, RimCommand* cmd, RimParam*) {
    f32 v = 0.0f;
    if (cmd->params[0].i != 0)
        v = -1.0f;
    Vec4 from;
    Vec4 to;
    from.x = v;
    from.y = v;
    from.z = v;
    from.w = 0.0f;
    to.x = 0.0f;
    to.y = 0.0f;
    to.z = 0.0f;
    to.w = 0.0f;
    Effect_Fade_0015DB23(0, true, &from, &to, -1, 0);
    return true;
}

// 0x6E: the counter at GamePointers +0x470 (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=gp poke=0x40900470:int
PON_FUNC(0x001255E3) bool RimGlb_GetCounter(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 1;
    result->i = g_gamePointers->rimCounter;
    return true;
}

// 0x6F: count.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=gp poke=0x40900470:int
PON_FUNC(0x00125602) bool RimGlb_IncCounter(RimContext*, void*, RimCommand*, RimParam*) {
    g_gamePointers->rimCounter++;
    return true;
}

// 0x70: clear bits 0x3D8 of +0x520 and the vector +0x530 and +0x560.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=gp poke=0x40900520:int
PON_FUNC(0x00125610) bool RimGlb_ResetState530(RimContext*, void*, RimCommand*, RimParam*) {
    *(u16*)&g_gamePointers->tieUpFlags &= 0xFC27;
    Vec3Raw* v = &g_gamePointers->m_530;
    v->x = 0.0f;
    v->y = 0.0f;
    v->z = 0.0f;
    g_gamePointers->m_560 = 0;
    return true;
}

// 0x80 / 0x82 / 0x83: GamePointers flags 0x100 / 0x200 (set when params[0] is
// 0) and 0x400 (set when it is not).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=gp poke=0x40400004:{0|1|0x100} poke=0x40900000:int
PON_FUNC(0x00125648) bool RimGlb_Flag100(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->params[0].i == 0)
        g_gamePointers->m_000 |= 0x100;
    else
        g_gamePointers->m_000 &= ~0x100;
    return true;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=gp poke=0x40400004:{0|1|0x100} poke=0x40900000:int
PON_FUNC(0x0012566A) bool RimGlb_Flag200(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->params[0].i == 0)
        g_gamePointers->m_000 |= 0x200;
    else
        g_gamePointers->m_000 &= ~0x200;
    return true;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=gp poke=0x40400004:{0|1|0x100} poke=0x40900000:int
PON_FUNC(0x0012568C) bool RimGlb_Flag400(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->params[0].i != 0)
        g_gamePointers->m_000 |= 0x400;
    else
        g_gamePointers->m_000 &= ~0x400;
    return true;
}

// 0x71: actor params[0]'s 0x000B0F2A(params[1] float).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd stub=0x00118B0A:{0|0x41000000} poke=0x40400004:{0|5}
// PON_TEST: poke=0x4040000C:float
PON_FUNC(0x001256AE) bool RimGlb_ActorB0F2A(RimContext*, void*, RimCommand* cmd, RimParam*) {
    s32 handle = cmd->params[0].i;
    RimActor* actor = handle != 0 ? Rim_FindActor(handle, 0, 0) : NULL;
    if (actor == NULL)
        return false;
    Actor_SetFloat_000B0F2A(actor, cmd->params[1].f);
    return true;
}

// 0x74: script objects 0x0001B017(params[0] != 0).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=so
PON_FUNC(0x001256EE) bool RimGlb_Script74(RimContext*, void*, RimCommand* cmd, RimParam*) {
    bool on = cmd->params[0].i != 0;
    ScriptObjects_Fn_0001B017(Rim_ScriptObjects(), on);
    return true;
}

// 0xC1: clear flag 0x20 of 0x002EED30 (blackout off).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool poke=0x002EED30:int
PON_FUNC(0x0012570F) bool RimGlb_BlackoutOff(RimContext*, void*, RimCommand*, RimParam*) {
    g_rimFlags_002EED30 &= ~0x20;
    return true;
}

// 0xC2: blackout on (flag 0x20), refused while paused (flag 1).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool poke=0x002EED30:{0|1|0x20|0xFFFFFFFE}
PON_FUNC(0x00125719) bool RimGlb_BlackoutOn(RimContext*, void*, RimCommand*, RimParam*) {
    if (g_rimFlags_002EED30 & 1)
        RimTrace("You are not allowed to do blackout when the game is paused");
    else
        g_rimFlags_002EED30 |= 0x20;
    return true;
}

// 0x75 / 0x7E: set flag params[0] of the player's flag set +0xAC.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int
PON_FUNC(0x00125739) bool RimGlb_SetFlagAC(RimContext*, void*, RimCommand* cmd, RimParam*) {
    PlayerFlags_Set_0003A44F(&g_pPlayer->m_flagsAC, cmd->params[0].i);
    return true;
}

// 0x7C: checkpoint params[0] / params[1] (level state stored first); HUD
// message 0x1DFC with params[2].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int poke=0x4040000C:int poke=0x40400014:{0|1}
PON_FUNC(0x0012575A) bool RimGlb_SetCheckpoint(RimContext*, void*, RimCommand* cmd, RimParam*) {
    SaveGame_StoreLevelState(true);
    g_pPlayer->SetCheckpoint(cmd->params[0].i, cmd->params[1].i);
    if (cmd->params[2].i != 0)
        Hud_Message_000F9898(0x1DFC, NULL);
    return true;
}

// 0x7D: the checkpoint (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool poke=0x002F308C:int
PON_FUNC(0x00125799) bool RimGlb_GetCheckpoint(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 1;
    result->i = g_pPlayer->m_checkpoint[0];
    return true;
}

// 0x7F / 0xAE: flag params[0] of the player's flag set +0xAC (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int stub=0x0003A4B6:{0|1|0x100}
PON_FUNC(0x001257B5) bool RimGlb_IsFlagAC(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = PlayerFlags_IsSet_0003A4B6(&g_pPlayer->m_flagsAC, cmd->params[0].i);
    return true;
}

// 0xB9: whether the load point is params[0] (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=gp poke=0x40900124:{1|2} poke=0x40400004:{1|2}
PON_FUNC(0x001257E4) bool RimGlb_IsLoadpoint(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    s32 value = cmd->params[0].i;
    result->type = 0;
    result->i = g_gamePointers->loadpoint == value;
    return true;
}

// 0x84: whether the level is params[0] (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=gp poke=0x40900120:{1|2} poke=0x40400004:{1|2}
PON_FUNC(0x00125810) bool RimGlb_IsLevel(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    s32 value = cmd->params[0].i;
    result->type = 0;
    result->i = g_gamePointers->level == value;
    return true;
}

// 0x86: remove the camera actor (dead or dying: removal markers; else its
// brain's 0x00092583(0x20)). Original quirk: the actor's AI is read before
// the actor is tested for NULL.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 poke=0x0030F7C0:{0|0x40600000|0x40600000|0x40600000}
// PON_TEST: poke=0x40600000:0x41000000 poke=0x41000178:{0|0x41400000|0x41400000}
// PON_TEST: poke=0x414005D4:{0|0x200|0x400000|0xFFBFFDFF} poke=0x4100016C:{0|0x41100000}
PON_FUNC(0x0012583C) bool RimGlb_RemoveCameraActor(RimContext*, void*, RimCommand*, RimParam*) {
    RimActor** cameraActor = g_cameraActor_0030F7C0;
    if (cameraActor != NULL) {
        RimActor* actor = *cameraActor;
        RimActorAI* ai = actor->ai;
        if (ai != NULL && (ai->m_flags5D4 & 0x400200)) {
            actor->m_094 = -1;
            (*cameraActor)->m_098 = -1.0f;
        } else {
            __asm__("" : "+r"(actor));
            if (actor != NULL && actor->brain != NULL)
                actor->brain->Fn_00092583(0x20);
        }
    }
    return true;
}

// 0x87: fade the camera actor to params[0] percent of 128 over params[1] frames.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x0030F7C0:{0|0x40600000|0x40600000}
// PON_TEST: poke=0x40600000:{0|0x41000000|0x41000000} poke=0x40400004:float poke=0x4040000C:{0|0|5|-2}
PON_FUNC(0x00125893) bool RimGlb_FadeCameraActor(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (g_cameraActor_0030F7C0 != NULL) {
        RimActor* actor = *g_cameraActor_0030F7C0;
        if (actor != NULL) {
            actor->fadeTarget = cmd->params[0].f * 1.28f;
            f32 frames = (f32)cmd->params[1].i;
            actor->fadeFrames = frames;
            if (frames == 0.0f)
                *(u32*)&actor->fadeCurrent = *(u32*)&actor->fadeTarget;
        }
    }
    return true;
}

// 0x88 / 0x8A / 0x8C: script objects setters (params[0], params[1] != 0);
// 0x89 / 0x8B / 0x8D: getters (params[0]) (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=so
PON_FUNC(0x001258ED) bool RimGlb_Script88(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    ScriptObjects_Fn_0001B187(Rim_ScriptObjects(), params[0].i, params[1].i != 0);
    return true;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=so stub=0x0001B1AC:{0|1|0x100}
PON_FUNC(0x00125911) bool RimGlb_Script89(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = ScriptObjects_Fn_0001B1AC(Rim_ScriptObjects(), cmd->params[0].i);
    return true;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=so
PON_FUNC(0x0012593B) bool RimGlb_Script8A(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    ScriptObjects_Fn_0001B1C3(Rim_ScriptObjects(), params[0].i, params[1].i != 0);
    return true;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=so stub=0x0001B1E8:{0|1|0x100}
PON_FUNC(0x0012595F) bool RimGlb_Script8B(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = ScriptObjects_Fn_0001B1E8(Rim_ScriptObjects(), cmd->params[0].i);
    return true;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=so
PON_FUNC(0x00125989) bool RimGlb_Script8C(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    ScriptObjects_Fn_0001B0A9(Rim_ScriptObjects(), params[0].i, params[1].i != 0);
    return true;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=so stub=0x0001B0CE:{0|1|0x100}
PON_FUNC(0x001259AD) bool RimGlb_Script8D(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = ScriptObjects_Fn_0001B0CE(Rim_ScriptObjects(), cmd->params[0].i);
    return true;
}

// 0x8E: CSX3Player +0x78 = params[0] != 0.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:{0|1|0x100}
PON_FUNC(0x001259D7) bool RimGlb_SetPlayer78(RimContext*, void*, RimCommand* cmd, RimParam*) {
    g_pPlayer->m_78 = cmd->params[0].i != 0;
    return true;
}

// 0x8F: 0x0003A682(params[0], params[1] float, params[2], params[3] != 0, 0).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int poke=0x4040000C:float poke=0x40400014:int
// PON_TEST: poke=0x4040001C:{0|1|0x100}
PON_FUNC(0x001259F4) bool RimGlb_Fn8F(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    Fn_0003A682(params[0].i, params[1].f, params[2].i, params[3].i != 0, 0);
    return true;
}

// 0x95: one of ten fixed 0x0003A682 sequences (params[0] = 1..10).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:{0|1|2|3|4|5|6|7|8|9|10|11}
PON_FUNC(0x00125A20) bool RimGlb_Preset95(RimContext*, void*, RimCommand* cmd, RimParam*) {
    switch (cmd->params[0].i) {
    case 1:
        Fn_0003A682(4, 0.0f, 5, false, 0);
        break;
    case 2:
        Fn_0003A682(4, 0.0f, 10, false, 0);
        Fn_0003A682(5, 0.5f, 10, false, 0);
        break;
    case 3:
        Fn_0003A682(4, 0.0f, 10, false, 0);
        Fn_0003A682(5, 0.7f, 15, false, 0);
        break;
    case 4:
        Fn_0003A682(4, 0.0f, 25, false, 0);
        Fn_0003A682(5, 1.0f, 25, true, 0);
        break;
    case 5:
        Fn_0003A682(4, 0.5f, 10, false, 0);
        break;
    case 6:
        Fn_0003A682(5, 0.3f, 30, true, 0);
        Fn_0003A682(4, 0.5f, 30, false, 0);
        break;
    case 7:
        Fn_0003A682(5, 1.0f, 15, true, 0);
        break;
    case 8:
        Fn_0003A682(5, 1.0f, 15, true, 0);
        Fn_0003A682(4, 1.0f, 15, false, 0);
        break;
    case 9:
        Fn_0003A682(5, 0.6f, 30, true, 0);
        Fn_0003A682(4, 0.75f, 30, false, 0);
        break;
    case 10:
        Fn_0003A682(5, 1.0f, 20, true, 0);
        Fn_0003A682(4, 0.5f, 20, false, 0);
        break;
    }
    return true;
}

// Extras +0xC0 / +0xC4 calls (params[0..3], params[4] float, params[5]).
// PON_FIXTURE ex6: use=cmd use=vp poke=0x40400004:int poke=0x4040000C:int poke=0x40400014:int
// PON_FIXTURE ex6: poke=0x4040001C:int poke=0x40400024:float poke=0x4040002C:int
// 0x96
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=ex6
PON_FUNC(0x00125B86) bool RimGlb_ExtrasC0(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    Rim_Extras()->m_C0.Fn_000AB0C2(params[0].i, params[1].i, params[2].i, params[3].i, params[4].f, params[5].i);
    return true;
}

// 0xAD
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=ex6
PON_FUNC(0x00125BBF) bool RimGlb_ExtrasC4(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    Rim_Extras()->m_C4.Fn_000AB18E(params[0].i, params[1].i, params[2].i, params[3].i, params[4].f, params[5].i);
    return true;
}

// 0x92: in NIM mode, the visibility walk follows portals unless params[0] is 0.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=gp use=vp poke=0x40900000:{0|0x10} poke=0x40400004:{0|1}
PON_FUNC(0x00125BF8) bool RimGlb_NoPortals(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (g_gamePointers->m_000 & 0x10)
        Rim_Vp()->noPortals = cmd->params[0].i == 0;
    return true;
}

// 0x94: section params[0] flag 0x01 on / off (params[1]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=sect
PON_FUNC(0x00125C22) bool RimGlb_SectionFlag01(RimContext*, void*, RimCommand* cmd, RimParam*) {
    s32 handle = cmd->params[0].i;
    RimSection* section = Level_FindSection_000C1F73(g_gamePointers->m_13C, handle);
    if (section == NULL) {
        RimTrace("RIM ERROR: Unable to find section by handle %x\n", handle);
        return false;
    }
    if (cmd->params[1].i != 0)
        section->m_flags01 |= 1;
    else
        section->m_flags01 &= 0xFE;
    return true;
}

// 0x93: CSX3Player +0x79 = 1.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool
PON_FUNC(0x00125C71) bool RimGlb_SetPlayer79(RimContext*, void*, RimCommand*, RimParam*) {
    g_pPlayer->m_79 = 1;
    return true;
}

// 0x97: weather system over the triggers of the script's group: started with
// the number of usable triggers (type 0xC, box or sphere, not off) and
// params[1..4]; every box / sphere trigger adds its box (spheres: radius,
// twice the height); the last box sets the scale of the effect.
// PON_FIXTURE wx: use=cmd poke=0x40000114:{0|1|2|3} poke=0x40000124:0x40050000 poke=0x40050000:0x40060000
// PON_FIXTURE wx: poke=0x40050004:0x40060100 poke=0x40050008:0x40060200 poke=0x40060020:{0|0x40070000}
// PON_FIXTURE wx: poke=0x40060120:0x40070200 poke=0x40060220:{0x40070400|0x40070200}
// PON_FIXTURE wx: poke=0x40070066:{0xC|0xC|0xD} poke=0x40070030:{2|0x40000000|0x202|0|0x40000002}
// PON_FIXTURE wx: poke=0x40070266:0xC poke=0x40070230:{0x40000000|2} poke=0x40070466:0xC poke=0x40070430:2
// PON_FIXTURE wx: poke=0x40070038:float poke=0x4007003C:float poke=0x40070040:float poke=0x40070054:float
// PON_FIXTURE wx: poke=0x40070238:float poke=0x4007023C:float poke=0x40070240:float poke=0x40070254:float
// PON_FIXTURE wx: poke=0x40070438:float poke=0x4007043C:float poke=0x40070440:float
// PON_FIXTURE wx: poke=0x4007005C:0x40080000 poke=0x4007025C:0x40080000 poke=0x4007045C:0x40080100
// PON_FIXTURE wx: poke=0x4008000C:float poke=0x4008001C:float poke=0x4008002C:float poke=0x4008003C:float
// PON_FIXTURE wx: poke=0x4008004C:float poke=0x4008005C:float poke=0x4008010C:float poke=0x4008011C:float
// PON_FIXTURE wx: poke=0x4008012C:float poke=0x4008013C:float poke=0x4008014C:float poke=0x4008015C:float
// PON_FIXTURE wx: poke=0x40400004:{0|1|1|1} poke=0x4040000C:int poke=0x40400014:int poke=0x4040001C:int
// PON_FIXTURE wx: poke=0x40400024:int poke=0x4040002C:float poke=0x40400034:float poke=0x4040003C:float
// PON_FIXTURE wx: poke=0x40400044:float poke=0x4040004C:float poke=0x40400054:float poke=0x4040005C:float
// PON_FIXTURE wx: poke=0x40400064:float stub=0x000AB960:{0|0x40090000|0x40090000} poke=0x40090000:0x40091000
// PON_FIXTURE wx: poke=0x40091000:0x000244F7 stub=0x000244F7:{0|1|1} execute=0x00023E35
// The weather object's vftable (0x40091000) points slot 0 at a function with
// `ret 0x14` (0x000244F7, five arguments like the real slot), stubbed with the
// results above.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=512 use=wx
PON_FUNC(0x00125C7D) bool RimGlb_WeatherSystem(RimContext* ctx, void*, RimCommand* cmd, RimParam*) {
    s32 count = ctx->numChildren;
    if (count == 0) {
        RimLog_0012B5F2("RIM WeatherSystem: trigger group %s doesn't have any children\n", ctx);
        return true;
    }
    RimParam* params = cmd->params;
    f32 p5 = params[5].f;
    f32 p6 = params[6].f;
    f32 p7 = params[7].f;
    f32 p8 = params[8].f;
    f32 p9 = params[9].f;
    f32 p10 = params[10].f;
    f32 p11 = params[11].f;
    f32 p12 = params[12].f;
    s32 p1 = params[1].i;
    s32 p2 = params[2].i;
    s32 p3 = params[3].i;
    s32 p4 = params[4].i;
    if (params[0].i == 0)
        return true;
    s32 usable = 0;
    for (s32 i = 0; i < count; i++) {
        RimGroupChild* child = ctx->children[i];
        RimWeatherTrigger* trigger = (RimWeatherTrigger*)child->trigger;
        if (trigger == NULL) {
            RimLog_0012B5F2("RIM WeatherSystem: trigger %s not found!\n", child);
        } else if (trigger->type == 0xC && (trigger->flags & 0x40000002) && !(trigger->flags & 0x200)) {
            usable++;
        }
    }
    if (usable == 0)
        return false;
    RimWeather* weather = Weather_Get_000AB960();
    if (weather == NULL) {
        g_rim312693 = 1;
        return true;
    }
    if (!weather->Start(p4, usable, p1, p2, p3))
        return true;
    weather->m_10 = p11;
    weather->m_14 = p12;
    u8 any = 0;
    Vec3 min;
    Vec3 max;
    for (s32 i = 0; i < count; i++) {
        RimGroupChild* child = ctx->children[i];
        RimWeatherTrigger* trigger = (RimWeatherTrigger*)child->trigger;
        if (trigger == NULL) {
            RimLog_0012B5F2("RIM WeatherSystem: trigger %s not found!\n", child);
            continue;
        }
        if (trigger->type != 0xC || (trigger->flags & 0x200))
            continue;
        if (trigger->flags & 2) {
            RimWeatherBox* box = trigger->box;
            any = 1;
            f32 hx = (f32)(Fabsf_00023E35(box->m_4C + box->m_2C) * 0.5f);
            f32 hy = (f32)(Fabsf_00023E35(trigger->box->m_1C + trigger->box->m_0C) * 0.5f);
            f32 hz = (f32)(Fabsf_00023E35(trigger->box->m_5C + trigger->box->m_3C) * 0.5f);
            min.x = trigger->pos.x - hx;
            min.y = trigger->pos.y;
            min.z = trigger->pos.z - hz;
            max.x = trigger->pos.x + hx;
            max.y = hy * 2.0f + trigger->pos.y;
            max.z = trigger->pos.z + hz;
            weather->AddBox_000AB732(min, max);
            RimTrace("RIM: WeatherSystem ....make this trigger a dummy for mad optimizations\n");
        } else if (trigger->flags & 0x40000000) {
            f32 r = trigger->radius;
            max.x = trigger->pos.x + r;
            max.y = r * 2.0f + trigger->pos.y;
            max.z = trigger->pos.z + r;
            min.x = trigger->pos.x - r;
            min.y = trigger->pos.y;
            min.z = trigger->pos.z - r;
            any = 1;
            weather->AddBox_000AB732(min, max);
        }
    }
    if (any) {
        f32 d = (f32)((x87)max.x - (x87)min.x);
        f32 t = (f32)(Fabsf_00023E35(d) * 0.25f);
        f32 sx = (f32)(t / Fabsf_00023E35(d));
        d = (f32)((x87)max.y - (x87)min.y);
        t = (f32)(Fabsf_00023E35(d) * 0.25f);
        f32 sy = (f32)(t / Fabsf_00023E35(d));
        d = (f32)((x87)max.z - (x87)min.z);
        t = (f32)(Fabsf_00023E35(d) * 0.25f);
        Vec3 scale;
        scale.x = sx;
        scale.y = sy;
        scale.z = (f32)(t / Fabsf_00023E35(d));
        weather->Fn_000AB8DD(scale, p4, p6, p5, -p8, -p7, p10, p9);
    }
    return true;
}

// 0x98: whether the actor params[0] was last hit by damage type 0x30-0x43 of
// at most 30 (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cmd stub=0x00118B0A:{0|0x41000000}
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x41400868:{0x2F|0x30|0x43|0x44}
// PON_TEST: poke=0x4140086C:{0x41F00000|0x41F00001|0|0x7FC00000}
PON_FUNC(0x00126088) bool RimGlb_WasHitByType(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor != NULL) {
        RimActorAI* ai = actor->ai;
        if (ai != NULL && 30.0f >= ai->lastDamage) {
            s32 type = ai->lastDamageType;
            if (type > 0x2F && type < 0x44)
                result->i = 1;
        }
    }
    return true;
}

// 0x9B: whether 0x002EEC58 is params[0] (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x002EEC58:{1|2} poke=0x40400004:{1|2}
PON_FUNC(0x001260E7) bool RimGlb_Is2EEC58(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = g_rim2EEC58 == cmd->params[0].i;
    return true;
}

// 0x9E: fight stat params[1] of the actor params[0] (byte + float; float 0
// without one).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=256 use=cmd stub=0x00118B0A:{0|0x41000000|0x41000000|0x41000000}
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x41400864:{0|0x41600000|0x41600000}
// PON_TEST: poke=0x4040000C:{0|1|2|3|4|5|6|7|8|9|10|14|15|16|-1}
// PON_TEST: poke=0x4160008C:int poke=0x41600090:int poke=0x41600094:int poke=0x41600098:int
// PON_TEST: poke=0x4160009C:int poke=0x416000A0:int poke=0x4160045C:float poke=0x41600460:float
// PON_TEST: poke=0x41600464:float poke=0x41600468:float poke=0x4160046C:float poke=0x41600470:float
// PON_TEST: poke=0x41600474:float poke=0x41600478:float poke=0x4160047C:float
PON_FUNC(0x0012610D) bool RimGlb_GetFightStat(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 2;
    result->f = 0.0f;
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor == NULL || actor->ai == NULL || actor->ai->m_864 == NULL)
        return true;
    f32 value;
    switch (cmd->params[1].i) {
    case 0:
    case 7:
    case 15: {
        RimFightStats* s = (RimFightStats*)actor->ai->m_864;
        value = (f32)s->stat8D + s->m_460;
        break;
    }
    case 1:
    case 3: {
        RimFightStats* s = (RimFightStats*)actor->ai->m_864;
        value = (f32)s->stat8F + s->m_45C;
        break;
    }
    case 2: {
        RimFightStats* s = (RimFightStats*)actor->ai->m_864;
        value = (f32)s->stat98 + s->m_464;
        break;
    }
    case 4: {
        RimFightStats* s = (RimFightStats*)actor->ai->m_864;
        value = (f32)s->statA0 + s->m_46C;
        break;
    }
    case 5: {
        RimFightStats* s = (RimFightStats*)actor->ai->m_864;
        value = (f32)s->statA1 + s->m_468;
        break;
    }
    case 6: {
        RimFightStats* s = (RimFightStats*)actor->ai->m_864;
        value = (f32)s->statA3 + s->m_470;
        break;
    }
    case 8: {
        RimFightStats* s = (RimFightStats*)actor->ai->m_864;
        value = (f32)s->stat9C + s->m_474;
        break;
    }
    case 9: {
        RimFightStats* s = (RimFightStats*)actor->ai->m_864;
        value = (f32)s->stat9E + s->m_478;
        break;
    }
    case 10:
    case 11:
    case 12:
    case 13:
    case 14: {
        RimFightStats* s = (RimFightStats*)actor->ai->m_864;
        value = (f32)s->stat94 + s->m_47C;
        break;
    }
    default:
        value = 0.0f;
        break;
    }
    result->f = value;
    return true;
}

// 0x9F: whether the actor params[0]'s fight state is params[1] with +0x48C
// at most 20 (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 use=cmd stub=0x00118B0A:{0|0x41000000|0x41000000}
// PON_TEST: poke=0x41000178:{0|0x41400000|0x41400000} poke=0x41400864:{0|0x41600000|0x41600000}
// PON_TEST: poke=0x41600498:{3|4} poke=0x4040000C:{3|4} poke=0x4160048C:{0x41A00000|0x41A00001|0|0x7FC00000}
PON_FUNC(0x001262F1) bool RimGlb_IsFightState(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor != NULL && actor->ai != NULL) {
        RimFightStats* s = (RimFightStats*)actor->ai->m_864;
        if (s != NULL && s->m_498 == cmd->params[1].i && 20.0f >= s->m_48C)
            result->i = 1;
    }
    return true;
}

// 0xA8 / 0xA9: set / clear the byte at 0x0031268C.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool
PON_FUNC(0x0012635A) bool RimGlb_Set31268C(RimContext*, void*, RimCommand*, RimParam*) {
    g_rim31268C = 1;
    return true;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool
PON_FUNC(0x00126364) bool RimGlb_Clear31268C(RimContext*, void*, RimCommand*, RimParam*) {
    g_rim31268C = 0;
    return true;
}

// 0xAA: running script flag 0x4000.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool poke=0x0030F77C:0x40A00000 poke=0x40A00004:int
PON_FUNC(0x0012636E) bool RimGlb_SetRimFlag4000(RimContext*, void*, RimCommand*, RimParam*) {
    g_currentRim->flags |= 0x4000;
    return true;
}

// 0xAB: load the stored level request (0x002EFB54 / 0x002EFB58), then clear it.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool poke=0x002EFB54:int poke=0x002EFB58:int
PON_FUNC(0x0012637A) bool RimGlb_LoadStoredLevel(RimContext*, void*, RimCommand*, RimParam*) {
    Fn_001383B3(g_rimLoadLevel_002EFB54, g_rimLoadLoadpoint_002EFB58, 0, 0);
    g_rimLoadLevel_002EFB54 = -1;
    g_rimLoadLoadpoint_002EFB58 = -1;
    return true;
}

// 0xAC: whether the player actor has misc flag 8 (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=gp poke=0x410004C8:{0|8|0xFFFFFFF7}
PON_FUNC(0x001263A3) bool RimGlb_IsPlayerMiscFlag8(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = 0;
    if (Rim_PlayerActor()->miscFlags & 8)
        result->i = 1;
    return true;
}

// 0xAF / 0xB0 / 0xB1: player flags +0xC0: set / test (int) / clear.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int
PON_FUNC(0x001263D0) bool RimGlb_SetFlagC0(RimContext*, void*, RimCommand* cmd, RimParam*) {
    g_pPlayer->SetFlagC0(cmd->params[0].i);
    return true;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int stub=0x00047DDB:{0|1|0x100}
PON_FUNC(0x001263EB) bool RimGlb_IsFlagC0Set(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = g_pPlayer->IsFlagC0Set(cmd->params[0].i);
    return true;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int
PON_FUNC(0x00126414) bool RimGlb_ClearFlagC0(RimContext*, void*, RimCommand* cmd, RimParam*) {
    g_pPlayer->ClearFlagC0(cmd->params[0].i);
    return true;
}

// 0xB2: the "rpginterface" object (0x002EEC14) on / off.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:{0|1}
PON_FUNC(0x0012642F) bool RimGlb_RpgInterface(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (cmd->params[0].i != 0)
        RpgInterface_On_0003F504(g_rim2EEC14);
    else
        RpgInterface_Off_0003ECF4(g_rim2EEC14);
    return true;
}

// 0xB5: constraint system params[0] (0x002CF6AC).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int poke=0x0030F77C:0x40A00000
// PON_TEST: poke=0x40A00004:{0|0x1000}
PON_FUNC(0x00126453) bool RimGlb_ConstraintSystem(RimContext*, void*, RimCommand* cmd, RimParam*) {
    s32 value = cmd->params[0].i;
    g_rim2CF6AC = value;
    if (Rim_LogEnabled())
        RimLog_0012B5F2("CONSTRAINTSYSTEM: %d \n", value);
    return true;
}

// 0xB6: constraint system defaults (200, 2.5, 15, 0).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool poke=0x0030F77C:0x40A00000 poke=0x40A00004:{0|0x1000}
PON_FUNC(0x00126487) bool RimGlb_ConstraintSystemReset(RimContext*, void*, RimCommand*, RimParam*) {
    g_rimConstraint_002CF834 = 200.0f;
    g_rimConstraint_002CF838 = 2.5f;
    g_rimConstraint_002CF83C = 0xF;
    g_rimConstraint_002F39A8 = 0.0f;
    if (Rim_LogEnabled())
        RimLog_0012B5F2("CONSTRAINTSYSTEMRESET\n");
    return true;
}

// 0xB7: constraint system values params[0..3].
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:float poke=0x4040000C:float poke=0x40400014:int
// PON_TEST: poke=0x4040001C:float poke=0x0030F77C:0x40A00000 poke=0x40A00004:{0|0x1000}
PON_FUNC(0x001264DA) bool RimGlb_ConstraintSystemChange(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam** params = &cmd->params;
    g_rimConstraint_002CF834 = (*params)[0].f;
    g_rimConstraint_002CF838 = (*params)[1].f;
    g_rimConstraint_002CF83C = (*params)[2].i;
    g_rimConstraint_002F39A8 = (*params)[3].f;
    if (Rim_LogEnabled())
        RimLog_0012B5F2("CONSTRAINTSYSTEMCHANGE: %f, %f, %d, %f \n", (double)g_rimConstraint_002CF834,
                        (double)g_rimConstraint_002CF838, g_rimConstraint_002CF83C, (double)g_rimConstraint_002F39A8);
    return true;
}

// 0xB8: whether the box params[0..5] (z negated; in the camera actor's frame
// when there is one) collides with anything (mask 0xF) (int).
// PON_FIXTURE area: use=cmd use=gp poke=0x409001BC:0x40800000 poke=0x40400004:float poke=0x4040000C:float
// PON_FIXTURE area: poke=0x40400014:float poke=0x4040001C:float poke=0x40400024:float poke=0x4040002C:float
// PON_FIXTURE area: poke=0x0030F7C0:{0|0x40600000} poke=0x40600000:0x41000000 stub=0x00104A1D:{0|1|-1|5}
// PON_FIXTURE area: poke=0x0030F77C:0x40A00000 poke=0x40A00004:{0|0x1000} execute=0x00110BEC
// PON_FIXTURE area: poke=0x41000040:float poke=0x41000044:float poke=0x41000050:float poke=0x41000054:float
// PON_FIXTURE area: poke=0x41000060:float poke=0x41000068:float poke=0x41000070:float poke=0x41000078:float
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=256 use=area
PON_FUNC(0x0012655E) bool RimGlb_AreaCollision(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimParam* params = cmd->params;
    Vec3 a;
    Vec3 b;
    a.x = params[0].f;
    a.y = params[1].f;
    a.z = 0.0f - params[2].f;
    b.x = params[3].f;
    b.y = params[4].f;
    b.z = 0.0f - params[5].f;
    RimActor** cameraActor = g_cameraActor_0030F7C0;
    if (cameraActor != NULL) {
        (*cameraActor)->m_matrix.TransformPoint(&a, &a);
        (*cameraActor)->m_matrix.TransformPoint(&b, &b);
    }
    f32 t = a.x;
    if (b.x > t) {
        a.x = b.x;
        b.x = t;
    }
    t = a.y;
    if (t > b.y) {
        a.y = b.y;
        b.y = t;
    }
    t = a.z;
    if (t > b.z) {
        a.z = b.z;
        b.z = t;
    }
    s32 hits = CollisionWorld_CountInBox_00104A1D(g_gamePointers->collisionWorld, &a, &b, 0xF);
    if (hits > 0)
        result->i = 1;
    if (Rim_LogEnabled())
        RimLog_0012B5F2("AREACOLLISION: (%.0f, %.0f, %.0f)->(%.0f, %.0f, %.0f) returned %d collisions\n", (double)a.x,
                        (double)a.y, (double)a.z, (double)b.x, (double)b.y, (double)b.z, hits);
    return true;
}

// 0xBB: whether the game is paused (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool poke=0x002EEC95:int
PON_FUNC(0x001266A2) bool RimGlb_IsPaused(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = g_rimPaused_002EEC95;
    return true;
}

// 0xBE: whether any of the bits params[0] of GamePointers +0x44C is set (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=gp poke=0x4090044C:int poke=0x40400004:int
PON_FUNC(0x001266B9) bool RimGlb_TestRimFlags2(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    if (g_gamePointers->rimFlags & cmd->params[0].i)
        result->i = 1;
    return true;
}

// 0xBA: Louie HUD 0x000F9B16(params[0]) (debug setting +0x2E8; false without HUD).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd use=louie poke=0x40400004:int
PON_FUNC(0x001266E8) bool RimGlb_HudBA(RimContext*, void*, RimCommand* cmd, RimParam*) {
    if (g_debugSettings->m_2E8 != 0) {
        RimHud* hud = g_rimLouie_002EFB4C->hud;
        if (hud != NULL) {
            hud->Fn_000F9B16(cmd->params[0].i);
            return true;
        }
    }
    return false;
}

// 0xBC: CSX3Player::Set7A(params[0] != 0).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:{0|1|0x100}
PON_FUNC(0x0012671A) bool RimGlb_SetPlayer7A(RimContext*, void*, RimCommand* cmd, RimParam*) {
    g_pPlayer->Set7A(cmd->params[0].i != 0);
    return true;
}

// 0xBF: ripple effect at BRP params[1] of the actor params[0] about axis
// params[2] (0: down, 2: diagonal, -1: the BRP's own orientation; others:
// identity), strengths params[3..7].
// PON_FIXTURE ripple: use=cmd use=vp stub=0x00118B0A:{0|0x41000000|0x41000000} stub=0x000AF14C:{0|1|0x100}
// PON_FIXTURE ripple: poke=0x40400004:int poke=0x4040000C:int poke=0x40400014:{-1|0|1|2}
// PON_FIXTURE ripple: poke=0x4040001C:float poke=0x40400024:float poke=0x4040002C:float poke=0x40400034:float
// PON_FIXTURE ripple: poke=0x4040003C:float out=0x000AF14C:1@0x30:float out=0x000AF14C:1@0x34:float
// PON_FIXTURE ripple: out=0x000AF14C:1@0x38:float execute=0x00110AB3,0x00110192,0x00110A64,0x00111F9D
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=256 use=ripple
PON_FUNC(0x0012673A) bool RimGlb_Ripple3DBRPAxis(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimActor* actor = Rim_FindActor(cmd->params[0].i, 0, 0);
    if (actor == NULL) {
        RimTrace("RIM Ripple3DBRPAxis: couldn't find actor %d\n", cmd->params[0].i);
        return false;
    }
    Mat4 m;
    Vec3 eye;
    Vec3 target;
    Vec3 up;
    eye.x = 0.0f;
    eye.y = 0.0f;
    eye.z = 0.0f;
    target.x = 0.0f;
    target.y = 0.0f;
    target.z = 1.0f;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    if (!Actor_GetBRP_000AF14C(actor, cmd->params[1].i, &m, 0)) {
        RimTrace("RIM Ripple3DBRPAxis: Couldn't find BRP %d\n", cmd->params[1].i);
        return false;
    }
    Vec3 pos = m.GetTranslation();
    s32 axis = cmd->params[2].i;
    if (axis != -1) {
        m.SetIdentity();
        if (axis == 0) {
            target.y = -1.0f;
            target.x = 0.0f;
            up.z = 0.0f;
            up.y = 0.0f;
            up.x = 1.0f;
            target.z = 0.0f;
            m.LookAt(&eye, &target, &up);
        } else if (axis == 2) {
            target.y = -0.5f;
            target.x = 0.0f;
            up.z = 0.5f;
            up.y = 0.5f;
            up.x = 0.0f;
            target.z = 0.5f;
            m.LookAt(&eye, &target, &up);
        }
        Vec3 t = pos;
        m.SetTranslation(&t);
        m.m[15] = 1.0f;
    }
    RimParam* params = cmd->params;
    Rim_Extras()->m_BC.Fn_000AAF4E(&pos, &m, params[6].f, params[6].f, params[3].f, params[4].f, params[5].f,
                                   params[7].f);
    return true;
}

// 0xC0: the resource manager's 0x0014AD60 (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool stub=0x0014AD60:{0|1|0x100}
PON_FUNC(0x00126905) bool RimGlb_ResourcesC0(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = g_rimResources_0030FDE8->Fn_0014AD60();
    return true;
}

// 0xC9: 1 without Louie or while its +0x5F0 is 0 (int). Returns EAX = 1 (no
// return statement in the original).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool poke=0x002EFB4C:{0|0x40700000} poke=0x407005F0:{0|1}
PON_FUNC(0x00126925) bool RimGlb_IsLouieIdle(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = 0;
    if (g_rimLouie_002EFB4C == NULL || g_rimLouie_002EFB4C->m_5F0 == 0)
        result->i = 1;
    return true;
}

// 0xCF / 0xD0: CSX3Player +0x90 (set / int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:{0|1|0x100}
PON_FUNC(0x0012694D) bool RimGlb_SetPlayer90(RimContext*, void*, RimCommand* cmd, RimParam*) {
    g_pPlayer->m_90 = cmd->params[0].i != 0;
    return true;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool poke=0x002F30D0:int
PON_FUNC(0x0012696D) bool RimGlb_GetPlayer90(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = g_pPlayer->m_90;
    return true;
}

// 0xD2: player flag params[0] of +0x94 on / off (params[1]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int poke=0x4040000C:{0|1|0x100}
PON_FUNC(0x0012698A) bool RimGlb_SetFlag94(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    g_pPlayer->SetFlag94(params[0].i, params[1].i != 0);
    return true;
}

// 0xD3: with GamePointers bit 16 of +0x574: 0 for states 2 / 4, 1 for 1 / 5
// of +0x460[+0x474]; else -1 (int). Returns EAX = 1.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=gp poke=0x40900574:{0|0x10000|0xFFFEFFFF}
// PON_TEST: poke=0x40900474:{0|1|2|3} poke=0x40900460:{1|2|3|4|5} poke=0x40900464:{1|2|5|6}
// PON_TEST: poke=0x40900468:{4|5} poke=0x4090046C:{0|2}
PON_FUNC(0x001269AD) bool RimGlb_GetState460(RimContext*, void*, RimCommand*, RimParam* result) {
    result->i = -1;
    result->type = 1;
    GamePointers* gp = g_gamePointers;
    if (gp->m_574 & 0x10000) {
        s32 state = gp->m_460[gp->m_474];
        if (state == 4 || state == 2) {
            result->i = 0;
        } else if (state == 1 || state == 5) {
            result->i = 1;
        }
    }
    return true;
}

// 0xD4: whether the resource manager's +0x70 has params[0] / params[1] (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x0030FDE8:{0|0x40500000|0x40500000}
// PON_TEST: poke=0x40500070:{0|0x40510000|0x40510000} poke=0x40510060:{1|2} poke=0x40510064:{3|4}
// PON_TEST: poke=0x40400004:{1|2} poke=0x4040000C:{3|4}
PON_FUNC(0x001269F7) bool RimGlb_IsResource70(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    RimResourceManager* resources = g_rimResources_0030FDE8;
    if (resources != NULL) {
        RimResource70* r = resources->m_70;
        if (r != NULL && r->m_60 == cmd->params[0].i && r->m_64 == cmd->params[1].i)
            result->i = 1;
    }
    return true;
}

// 0xD5: GamePointers +0x45C (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=gp poke=0x4090045C:int
PON_FUNC(0x00126A37) bool RimGlb_Get45C(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 1;
    result->i = g_gamePointers->m_45C;
    return true;
}

// 0xD6: critter 0x000BC9D2(params[0], params[1] != 0).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int poke=0x4040000C:{0|1|0x100}
PON_FUNC(0x00126A56) bool RimGlb_CritterD6(RimContext*, void*, RimCommand* cmd, RimParam*) {
    RimParam* params = cmd->params;
    Critter_Fn_000BC9D2(params[0].i, params[1].i != 0);
    return true;
}

// 0xD8: HUD 0x000F87EB(params[0]).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x40400004:int
PON_FUNC(0x00126A75) bool RimGlb_HudD8(RimContext*, void*, RimCommand* cmd, RimParam*) {
    Hud_Fn_000F87EB(cmd->params[0].i);
    return true;
}

// 0xBD / 0xDD: HUD 0x000F8FC6.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool
PON_FUNC(0x00126A8B) bool RimGlb_HudBD(RimContext*, void*, RimCommand*, RimParam*) {
    Hud_Fn_000F8FC6();
    return true;
}

// 0xDA / 0xD9: set / get (int) the byte at 0x0030B944.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool
PON_FUNC(0x00126A93) bool RimGlb_Set30B944(RimContext*, void*, RimCommand*, RimParam*) {
    g_rim30B944 = 1;
    return true;
}

// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool poke=0x0030B944:int
PON_FUNC(0x00126A9D) bool RimGlb_Get30B944(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = g_rim30B944;
    return true;
}

// 0xDC: on level 3, load point 0: save the game when Louie has a save
// pending (its flag 0x80) and 0x0003B68E agrees.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=128 poke=0x002EEC54:{0|0x40900000|0x40900000|0x40900000}
// PON_TEST: poke=0x40900120:{3|3|2} poke=0x40900124:{0|0|1} stub=0x0003B68E:{0|1|1}
// PON_TEST: poke=0x002EFB4C:0x40700000 poke=0x40700024:{0|0x80|0xFF}
PON_FUNC(0x00126AB4) bool RimGlb_SaveIfPending(RimContext*, void*, RimCommand*, RimParam*) {
    GamePointers* gp = g_gamePointers;
    if (gp != NULL && gp->level == 3 && gp->loadpoint == 0 && Fn_0003B68E() &&
        (g_rimLouie_002EFB4C->m_flags24 & 0x80)) {
        g_rimLouie_002EFB4C->m_flags24 &= 0x7F;
        SaveGame_Init();
        g_rimLouie_002EFB4C->Save_00144831(&g_rimSaveGame_002EFB60, 0x2570);
    }
    return true;
}

// 0xDB: whether the debug level type (+0x314) is params[0] (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x002EF594:0x40780000 poke=0x40780314:{1|2}
// PON_TEST: poke=0x40400004:{1|2}
PON_FUNC(0x00126B04) bool RimGlb_IsLevelType(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    if (g_debugSettings->m_314 == cmd->params[0].i)
        result->i = 1;
    return true;
}

// 0xDF: HUD 0x00145B7C with an id chosen by 0x002EEC58.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool poke=0x002EEC58:{0|1|2|3|4|5|6|7|8|9|10|12|13|18|19|20|-1}
PON_FUNC(0x00126B33) bool RimGlb_HudByMode(RimContext*, void*, RimCommand*, RimParam*) {
    s32 id;
    switch (g_rim2EEC58) {
    case 2:
        id = 0x2F;
        break;
    case 3:
    case 5:
    case 19:
        id = 0x25;
        break;
    case 6:
        id = 0x26;
        break;
    case 9:
        id = 0x27;
        break;
    case 12:
        id = 0x23;
        break;
    case 18:
        id = 0x24;
        break;
    default:
        id = 6;
        break;
    }
    Hud_Fn_00145B7C(id, 0);
    return true;
}

// 0xE1: GamePointers flag 0x20000 (false without GamePointers).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x002EEC54:{0|0x40900000|0x40900000}
// PON_TEST: poke=0x40900000:int poke=0x40400004:{0|1}
PON_FUNC(0x00126B8C) bool RimGlb_Flag20000(RimContext*, void*, RimCommand* cmd, RimParam*) {
    GamePointers* gp = g_gamePointers;
    if (gp == NULL)
        return false;
    if (cmd->params[0].i != 0)
        gp->m_000 |= 0x20000;
    else
        gp->m_000 &= ~0x20000;
    return true;
}

// 0xE0: whether the platform id (0x002EECA0) matches params[0] (int): 0 -> id 0,
// 1 -> id 2, 2 -> id 1.
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x002EECA0:{0|1|2} poke=0x40400004:{0|1|2|3}
PON_FUNC(0x00126BB6) bool RimGlb_IsPlatform(RimContext*, void*, RimCommand* cmd, RimParam* result) {
    result->type = 0;
    result->i = 0;
    switch (cmd->params[0].i) {
    case 0:
        result->i = g_rimPlatform_002EECA0 == 0;
        break;
    case 1:
        result->i = g_rimPlatform_002EECA0 == 2;
        break;
    case 2:
        result->i = g_rimPlatform_002EECA0 == 1;
        break;
    default:
        RimLog_0012B5F2("RIM GetPlatform() -- somehow we got an unknown platform id\n");
        break;
    }
    return true;
}

// 0xE2: 0x002EF5D4 (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool poke=0x002EF5D4:int
PON_FUNC(0x00126C0B) bool RimGlb_Get2EF5D4(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 1;
    result->i = g_rim2EF5D4;
    return true;
}

// 0xE3: player actor god mode (flag 0x40) on; off keeps only that flag
// (original bug: `&= 0x40` instead of `&= ~0x40`).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool use=cmd poke=0x002EEC54:{0|0x40900000|0x40900000}
// PON_TEST: poke=0x40900144:{0|0x41000000|0x41000000} poke=0x41000088:int poke=0x40400004:{0|1}
PON_FUNC(0x00126C24) bool RimGlb_PlayerGodMode(RimContext*, void*, RimCommand* cmd, RimParam*) {
    GamePointers* gp = g_gamePointers;
    if (gp != NULL && gp->playerActor != NULL) {
        RimActor* player = (RimActor*)gp->playerActor;
        if (cmd->params[0].i != 0)
            player->m_flags88 |= 0x40;
        else
            player->m_flags88 &= 0x40;
    }
    return true;
}

// 0xE4: always 0 (int).
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool
PON_FUNC(0x00126C5F) bool RimGlb_ReturnZero(RimContext*, void*, RimCommand*, RimParam* result) {
    result->type = 0;
    result->i = 0;
    return true;
}

// ---- the NIM list (0x0030F7C4) ---------------------------------------------------------
// The node destructor destroys the payload (0x0012C666, tail call).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x00126C70) RimNimNode::~RimNimNode() {
}

// Scalar deleting destructor (compiler-generated; called directly).
// PON_TEST: conv=thiscall args={0|1} ret=ptr
PON_FUNC(0x00126C78) RimNimNode* RimNimNode::ScalarDelete(u32 flags) {
    this->~RimNimNode();
    if (flags & 1)
        operator delete(this);
    return this;
}

// PON_TEST: conv=thiscall args={0|0x40500000} ret=void poke=0x4F000108:int
PON_FUNC(0x00126C97) void RimNimList::DeleteNode(RimNimNode* node) {
    if (node != NULL)
        node->ScalarDelete(1);
    count--;
}

// PON_TEST: conv=thiscall ret=void poke=0x4F000100:{0|0x40500000} poke=0x40500000:{0|0x40510000}
// PON_TEST: poke=0x40510000:0
PON_FUNC(0x00126CB3) void RimNimList::Clear() {
    RimNimNode* node = head;
    while (node != NULL) {
        RimNimNode* next = node->next;
        node->ScalarDelete(1);
        node = next;
    }
    count = 0;
    tail = NULL;
    head = NULL;
}

// PON_TEST: conv=thiscall args=0x40510000 ret=void seeds=128 poke=0x4F000100:{0x40510000|0x40500000}
// PON_TEST: poke=0x4F000104:{0x40510000|0x40520000} poke=0x40510000:0x40520000 poke=0x40510004:0x40500000
// PON_TEST: poke=0x4F000108:int
PON_FUNC(0x00126CD5) void RimNimList::Remove(RimNimNode* node) {
    if (node == head)
        head = node->next;
    else
        node->prev->next = node->next;
    if (node == tail)
        tail = node->prev;
    else
        node->next->prev = node->prev;
    DeleteNode(node);
}

// 0x0C: NIM mode on (params[0] != 0) or off. On: music program of the
// checkpoint, NIM flags 0x310, the dialog loader looks ahead, list entries
// not of the run-time's entry 0xEBF92C49 are removed, the follow camera is
// reset and props / grenades / bullets are removed (category 0xA objects
// leave the camera); off: the reverse, unpausing. Both end with 0x0015E627
// and Rim_SetNIMMode.
// PON_FIXTURE nim: use=cmd use=gp use=vp poke=0x40400004:{0|1|1|0x100} poke=0x40900000:{0|0x10|0|0x20010}
// PON_FIXTURE nim: poke=0x41000178:{0|0x41400000} stub=0x0012B661:0 stub=0x000A97E8:{0|1}
// PON_FIXTURE nim: poke=0x0030F77C:0x40A00000 stub=0x00118AAB:0x40B00000 stub=0x0012C5FE:{0|0x40C00000}
// PON_FIXTURE nim: poke=0x40C00018:5 poke=0x0030F7C4:{0|0x40D00000} poke=0x40D00000:{0|0x40D10000}
// PON_FIXTURE nim: poke=0x40D10000:0 poke=0x40D00010:{0|0x40D20000} poke=0x40D10010:0x40D30000
// PON_FIXTURE nim: poke=0x40D20018:{5|6} poke=0x40D30018:5 stub=0x00054C97:{0|0x41500000}
// PON_FIXTURE nim: poke=0x4090014C:{0|0x41600000} poke=0x41600144:0x41700000 poke=0x41600080:{0|0x41610000}
// PON_FIXTURE nim: poke=0x41610144:0x41710000 poke=0x41610080:0 poke=0x41700028:{0xF|0xA|1}
// PON_FIXTURE nim: poke=0x4170002C:{0xB1|0x10|0x20} poke=0x41710028:{0xA|0xF} poke=0x4171002C:{0x30|0xB1}
// PON_FIXTURE nim: stub=0x000496D5:{0|1} stub=0x00049764:{0|0|1} stub=0x000AF083:{0|1}
// PON_FIXTURE nim: poke=0x002EEC95:{0|1} poke=0x0030ACB0:0x40E00000 stub=0x000428FE:{0|1|2}
// PON_TEST: args=ptr,ptr,ptr,ptr ret=bool seeds=512 use=nim
PON_FUNC(0x00126D0D) bool RimGlb_SetNIM(RimContext*, void*, RimCommand* cmd, RimParam*) {
    s32 on = cmd->params[0].i;
    Fn_0003AC87();
    GamePointers* gp = g_gamePointers;
    RimActor* player = (RimActor*)gp->playerActor;
    if (player != NULL && player->ai != NULL) {
        PlayerAI_Fn_0006BCBC(player->ai);
        gp = g_gamePointers;
    }
    if (on != 0) {
        if (gp->m_000 & 0x10) {
            RimLogQuiet_0012B661(
                "Already in NIM mode!  Are you performing LoadSound() and SetNIM() on the same frame?");
            gp = g_gamePointers;
            if (gp->m_000 & 0x10)
                return true;
        }
        Actor_Fn_000ACE20((RimActor*)gp->playerActor, -1, -1);
        s32 checkpoint = SX2Game_CheckpointNumber();
        MixMan_Ensure_00022E2B();
        g_rimMixMan_002EA6DC->StartProgram_000D2F39(g_rimMixConfigs_0030ACB0[checkpoint].program, -1, 0);
        if (Fn_000A97E8())
            SX2Game_SetSoundState(0, 0, 0);
        *(u16*)&g_gamePointers->m_000 |= 0x310;
        g_nimRim_0030F780 = g_currentRim;
        CGameRimDialogLoader::GetInstance()->LoadAhead(g_currentRim);
        RimRunTimeEntry* entry = g_rimRunTime_0030F7B4.Find_0012C5FE(0xEBF92C49);
        if (entry != NULL) {
            RimNimNode* node = g_rimNimList_0030F7C4.head;
            while (node != NULL) {
                RimNimNode* cur = node;
                RimRunTimeEntry* e = cur->payload.entry;
                node = node->next;
                if (e == NULL || e->m_18 != entry->m_18)
                    g_rimNimList_0030F7C4.Remove(cur);
            }
        } else {
            g_rimNimList_0030F7C4.Clear();
        }
        CFollowCamera2* follow = (CFollowCamera2*)Rim_Blender()->FindCamera(0, false, 1.0f);
        if (follow != NULL) {
            follow->ResetFov();
            follow->ResetRoll();
            follow->m_settings.m_holdFrames = 0;
        }
        for (RimActor* actor = (RimActor*)g_gamePointers->m_14C; actor != NULL; actor = actor->next) {
            RimActorClass* cls = actor->m_class;
            if (cls->category == 0xF || (Weapon_IsGrenade(cls->type) && actor->m_class->type != 0xB1) ||
                Weapon_IsBullet(actor->m_class->type, TRUE)) {
                actor->m_094 = -1;
                actor->m_098 = -1.0f;
            } else if (actor->m_class->category == 0xA) {
                Rim_Extras()->m_DC.Fn_000AB657(actor, -1);
                if (!actor->IsPlayer_000AF083())
                    Actor_Fn_000ACE20(actor, -1, -1);
            }
        }
        Fn_0003AC87();
        g_rim2FBE08 = 0;
    } else {
        gp->m_000 &= ~0x20000;
        CGameRimDialogLoader::GetInstance()->Reset();
        if (!(g_gamePointers->m_000 & 0x10))
            RimLogQuiet_0012B661(
                "Already out of NIM mode!  Are you performing LoadSound() and SetNIM() on the same frame?");
        if (!(g_gamePointers->m_000 & 0x10))
            return true;
        MixMan_Ensure_00022E2B();
        MixMan_Fn_000D3097(g_rimMixMan_002EA6DC, 3, -1, 0);
        *(u16*)&g_gamePointers->m_000 &= 0xFCEF;
        g_nimRim_0030F780 = NULL;
        Rim_Vp()->noPortals = 0;
        if (g_rimPaused_002EEC95 != 0) {
            SX2Game_SetPaused(false);
            SX2Game_UpdateTimeScale();
            f32* dt = &Rim_Vp()->dt;
            g_rim30F778 = 1;
            g_rim2EECC8 = *dt * 0.5f;
            g_rim2EECC4 = *dt;
        }
        g_pPlayer->ApplyLevelFlags();
    }
    bool nim = on != 0;
    Fn_0015E627(nim);
    Rim_SetNIMMode(nim, 0);
    return true;
}

// ---- registration ------------------------------------------------------------------------
// The handler of commands 0x08, 0x35, 0x64, 0xC5-0xC7 and 0xD1: 0x000A8D8C
// (`return true`, shared by the CGameRimExe* slot 4 and other code).
bool Rim_ReturnTrue_000A8D8C(RimContext* ctx, void* obj, RimCommand* cmd, RimParam* result);
PON_REF(0x000A8D8C, &Rim_ReturnTrue_000A8D8C);

// vftable slot 5: registers the handler of every GLOBAL command through the
// virtual SetFunction (214 registrations; several handlers serve two ids).
// PON_TEST: conv=thiscall ret=bool poke=0x4F000100:0x002A53F0
PON_FUNC(0x00126FEF) bool CGameRimExeGlobal::RegisterFunctions() {
    SetFunction(0x01, RimGlb_SetTimeScale);
    SetFunction(0x03, RimGlb_Louie03);
    SetFunction(0x04, RimGlb_Letterbox);
    SetFunction(0x05, RimGlb_Effect05);
    SetFunction(0x06, RimGlb_Effect06);
    SetFunction(0x07, RimGlb_Hud07);
    SetFunction(0x08, Rim_ReturnTrue_000A8D8C);
    SetFunction(0x09, RimGlb_SetFarClip);
    SetFunction(0x0A, RimGlb_Effect0A);
    SetFunction(0x0B, RimGlb_Effect0B);
    SetFunction(0x0C, RimGlb_SetNIM);
    SetFunction(0x0D, RimGlb_Hud0D);
    SetFunction(0x0E, RimGlb_Hud0E);
    SetFunction(0x0F, RimGlb_Fade);
    SetFunction(0x12, RimGlb_ActivateSectionHack);
    SetFunction(0x10, RimGlb_LetterboxReset);
    SetFunction(0x11, RimGlb_Fade1);
    SetFunction(0x14, RimGlb_PauseFrame);
    SetFunction(0x17, RimGlb_Set2EEBB0);
    SetFunction(0x16, RimGlb_IsFlag8);
    SetFunction(0x13, RimGlb_SetTurretMode);
    SetFunction(0x18, RimGlb_RandomFloat);
    SetFunction(0x19, RimGlb_RandomInt);
    SetFunction(0x21, RimGlb_LastRandomInt);
    SetFunction(0x22, RimGlb_LastRandomFloat);
    SetFunction(0x1A, RimGlb_AddGoal);
    SetFunction(0x1C, RimGlb_AddGoalValue);
    SetFunction(0x1D, RimGlb_AddGoal2);
    SetFunction(0x1B, RimGlb_SetGoalDone);
    SetFunction(0x1E, RimGlb_RequestLoadLevel);
    SetFunction(0x1F, RimGlb_SectionFlag80);
    SetFunction(0x20, RimGlb_EnableScore);
    SetFunction(0x2D, RimGlb_ResetScore);
    SetFunction(0x31, RimGlb_GetScore);
    SetFunction(0x23, RimGlb_SetBit24);
    SetFunction(0x24, RimGlb_SetBit28);
    SetFunction(0x25, RimGlb_IsBit24Set);
    SetFunction(0x26, RimGlb_IsBit28Set);
    SetFunction(0x27, RimGlb_Extras94);
    SetFunction(0x28, RimGlb_Extras);
    SetFunction(0x38, RimGlb_ExtrasB8);
    SetFunction(0x29, RimGlb_Fn29);
    SetFunction(0x2A, RimGlb_SetDifficulty);
    SetFunction(0x2B, RimGlb_GetDifficulty);
    SetFunction(0x2C, RimGlb_LouieItemState);
    SetFunction(0x2E, RimGlb_CountKills);
    SetFunction(0x2F, RimGlb_GetKills);
    SetFunction(0x30, RimGlb_ResetKills);
    SetFunction(0x32, RimGlb_Script32);
    SetFunction(0x33, RimGlb_Script33);
    SetFunction(0x34, RimGlb_SetSoundState);
    SetFunction(0x35, Rim_ReturnTrue_000A8D8C);
    SetFunction(0x36, RimGlb_MaterialReplace);
    SetFunction(0x37, RimGlb_GotoFrame);
    SetFunction(0x39, RimGlb_IsFlagSet39);
    SetFunction(0x3C, RimGlb_Hud3C);
    SetFunction(0x3D, RimGlb_Hud3D);
    SetFunction(0x3E, RimGlb_HudMessage);
    SetFunction(0x3F, RimGlb_Script3F);
    SetFunction(0x40, RimGlb_Script40);
    SetFunction(0x41, RimGlb_Hud41);
    SetFunction(0x42, RimGlb_Hud42);
    SetFunction(0x43, RimGlb_Hud43);
    SetFunction(0x45, RimGlb_Louie45);
    SetFunction(0x46, RimGlb_Script46);
    SetFunction(0x47, RimGlb_GetTeamFrames);
    SetFunction(0x49, RimGlb_TimeSinceKill);
    SetFunction(0x4C, RimGlb_CountEnemies);
    SetFunction(0x4D, RimGlb_GetDeaths);
    SetFunction(0x4E, RimGlb_ResetDeaths);
    SetFunction(0x4F, RimGlb_IsGoalDone);
    SetFunction(0x51, RimGlb_IsNIMMode);
    SetFunction(0x52, RimGlb_FlightCamTime);
    SetFunction(0x53, RimGlb_SetLevelType);
    SetFunction(0x56, RimGlb_Hud56);
    SetFunction(0x54, RimGlb_SetMaxFocusEnergy);
    SetFunction(0x55, RimGlb_SetFocusGrowthStage);
    SetFunction(0x57, RimGlb_SetRimFlags);
    SetFunction(0x58, RimGlb_TestRimFlags);
    SetFunction(0x59, RimGlb_TakeRimFlag8000);
    SetFunction(0x5A, RimGlb_FlightCamC0);
    SetFunction(0x5B, RimGlb_Script5B);
    SetFunction(0x5C, RimGlb_Script5C);
    SetFunction(0x5D, RimGlb_Script5D);
    SetFunction(0x5E, RimGlb_Script5E);
    SetFunction(0x5F, RimGlb_Script5F);
    SetFunction(0x60, RimGlb_CritterSpawn);
    SetFunction(0x73, RimGlb_Critter73);
    SetFunction(0x61, RimGlb_Critter61);
    SetFunction(0x6D, RimGlb_Critter6D);
    SetFunction(0x76, RimGlb_Critter76);
    SetFunction(0x77, RimGlb_Critter77);
    SetFunction(0x78, RimGlb_Critter78);
    SetFunction(0x79, RimGlb_Critter79);
    SetFunction(0x7A, RimGlb_Critter7A);
    SetFunction(0x7B, RimGlb_Critter7B);
    SetFunction(0x91, RimGlb_Critter91);
    SetFunction(0x99, RimGlb_Critter99);
    SetFunction(0x9A, RimGlb_Critter9A);
    SetFunction(0x9C, RimGlb_Critter9C);
    SetFunction(0xA0, RimGlb_CritterA0);
    SetFunction(0xA1, RimGlb_CritterA1);
    SetFunction(0xA2, RimGlb_CritterA2);
    SetFunction(0xA3, RimGlb_CritterA3);
    SetFunction(0xA4, RimGlb_CritterA4);
    SetFunction(0xA5, RimGlb_CritterSpawnAtTrigger);
    SetFunction(0xA6, RimGlb_CritterA6);
    SetFunction(0xA7, RimGlb_CritterA7);
    SetFunction(0x9D, RimGlb_Critter9C);
    SetFunction(0xB3, RimGlb_CritterB3);
    SetFunction(0xB4, RimGlb_CritterB4);
    SetFunction(0x62, RimGlb_ResetState520);
    SetFunction(0x63, RimGlb_AddScore);
    SetFunction(0x64, Rim_ReturnTrue_000A8D8C);
    SetFunction(0x65, RimGlb_Script65);
    SetFunction(0x66, RimGlb_Script66);
    SetFunction(0x67, RimGlb_Script67);
    SetFunction(0x44, RimGlb_Set2D085C);
    SetFunction(0x6A, RimGlb_PlayerB2046);
    SetFunction(0x6C, RimGlb_FadeReset);
    SetFunction(0x68, RimGlb_SetFlags574);
    SetFunction(0x69, RimGlb_TestFlags574);
    SetFunction(0x6E, RimGlb_GetCounter);
    SetFunction(0x6F, RimGlb_IncCounter);
    SetFunction(0x70, RimGlb_ResetState530);
    SetFunction(0x72, RimGlb_Script72);
    SetFunction(0xD1, Rim_ReturnTrue_000A8D8C);
    SetFunction(0x71, RimGlb_ActorB0F2A);
    SetFunction(0x74, RimGlb_Script74);
    SetFunction(0x75, RimGlb_SetFlagAC);
    SetFunction(0x7C, RimGlb_SetCheckpoint);
    SetFunction(0x7D, RimGlb_GetCheckpoint);
    SetFunction(0x80, RimGlb_Flag100);
    SetFunction(0x82, RimGlb_Flag200);
    SetFunction(0x7E, RimGlb_SetFlagAC);
    SetFunction(0x7F, RimGlb_IsFlagAC);
    SetFunction(0x83, RimGlb_Flag400);
    SetFunction(0x84, RimGlb_IsLevel);
    SetFunction(0x85, RimGlb_Louie85);
    SetFunction(0x86, RimGlb_RemoveCameraActor);
    SetFunction(0x87, RimGlb_FadeCameraActor);
    SetFunction(0x88, RimGlb_Script88);
    SetFunction(0x89, RimGlb_Script89);
    SetFunction(0x8A, RimGlb_Script8A);
    SetFunction(0x8B, RimGlb_Script8B);
    SetFunction(0x8C, RimGlb_Script8C);
    SetFunction(0x8D, RimGlb_Script8D);
    SetFunction(0x8E, RimGlb_SetPlayer78);
    SetFunction(0x8F, RimGlb_Fn8F);
    SetFunction(0x90, RimGlb_LouieItem);
    SetFunction(0x92, RimGlb_NoPortals);
    SetFunction(0x94, RimGlb_SectionFlag01);
    SetFunction(0x93, RimGlb_SetPlayer79);
    SetFunction(0x95, RimGlb_Preset95);
    SetFunction(0x96, RimGlb_ExtrasC0);
    SetFunction(0x97, RimGlb_WeatherSystem);
    SetFunction(0x98, RimGlb_WasHitByType);
    SetFunction(0x9B, RimGlb_Is2EEC58);
    SetFunction(0x9E, RimGlb_GetFightStat);
    SetFunction(0x9F, RimGlb_IsFightState);
    SetFunction(0xA8, RimGlb_Set31268C);
    SetFunction(0xA9, RimGlb_Clear31268C);
    SetFunction(0xAA, RimGlb_SetRimFlag4000);
    SetFunction(0xAB, RimGlb_LoadStoredLevel);
    SetFunction(0xAC, RimGlb_IsPlayerMiscFlag8);
    SetFunction(0xAD, RimGlb_ExtrasC4);
    SetFunction(0xAE, RimGlb_IsFlagAC);
    SetFunction(0xAF, RimGlb_SetFlagC0);
    SetFunction(0xB0, RimGlb_IsFlagC0Set);
    SetFunction(0xB1, RimGlb_ClearFlagC0);
    SetFunction(0xB2, RimGlb_RpgInterface);
    SetFunction(0xB5, RimGlb_ConstraintSystem);
    SetFunction(0xB6, RimGlb_ConstraintSystemReset);
    SetFunction(0xB7, RimGlb_ConstraintSystemChange);
    SetFunction(0xB8, RimGlb_AreaCollision);
    SetFunction(0xB9, RimGlb_IsLoadpoint);
    SetFunction(0xBB, RimGlb_IsPaused);
    SetFunction(0xBA, RimGlb_HudBA);
    SetFunction(0xBC, RimGlb_SetPlayer7A);
    SetFunction(0xBD, RimGlb_HudBD);
    SetFunction(0xBE, RimGlb_TestRimFlags2);
    SetFunction(0xBF, RimGlb_Ripple3DBRPAxis);
    SetFunction(0xC0, RimGlb_ResourcesC0);
    SetFunction(0xC2, RimGlb_BlackoutOn);
    SetFunction(0xC1, RimGlb_BlackoutOff);
    SetFunction(0xC5, Rim_ReturnTrue_000A8D8C);
    SetFunction(0xC6, Rim_ReturnTrue_000A8D8C);
    SetFunction(0xC7, Rim_ReturnTrue_000A8D8C);
    SetFunction(0xC8, RimGlb_SetActor4E8);
    SetFunction(0xC9, RimGlb_IsLouieIdle);
    SetFunction(0xCA, RimGlb_Get2EED58);
    SetFunction(0xCD, RimGlb_IsBusy);
    SetFunction(0xCE, RimGlb_AddDeath);
    SetFunction(0xCF, RimGlb_SetPlayer90);
    SetFunction(0xD0, RimGlb_GetPlayer90);
    SetFunction(0xD2, RimGlb_SetFlag94);
    SetFunction(0xD3, RimGlb_GetState460);
    SetFunction(0xD4, RimGlb_IsResource70);
    SetFunction(0xD5, RimGlb_Get45C);
    SetFunction(0xD6, RimGlb_CritterD6);
    SetFunction(0xD7, RimGlb_Fn3AC87);
    SetFunction(0xD8, RimGlb_HudD8);
    SetFunction(0xD9, RimGlb_Get30B944);
    SetFunction(0xDA, RimGlb_Set30B944);
    SetFunction(0xDB, RimGlb_IsLevelType);
    SetFunction(0xDC, RimGlb_SaveIfPending);
    SetFunction(0xDD, RimGlb_HudBD);
    SetFunction(0xDE, RimGlb_Is2F16FC13);
    SetFunction(0xDF, RimGlb_HudByMode);
    SetFunction(0xE0, RimGlb_IsPlatform);
    SetFunction(0xE1, RimGlb_Flag20000);
    SetFunction(0xE2, RimGlb_Get2EF5D4);
    SetFunction(0xE3, RimGlb_PlayerGodMode);
    SetFunction(0xE4, RimGlb_ReturnZero);
    return true;
}
