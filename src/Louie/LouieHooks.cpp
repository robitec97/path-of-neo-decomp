// LouieHooks.cpp - the Louie UI's hook functions (0x0013D100-0x0013EF93; Louie\LouieHooks.cpp
// after the message "Bad hook ID %d sent to LouieHooksGetWeaponStatus" and the alphabetical
// order of the Louie files, a hypothesis): the game-side functions a Louie file's timeline
// calls through its "Call Hook" keyframe command (the dispatcher in LouieKeyframe.cpp,
// 0x00140B07, calls them as Hook(hook, file)). A hook reads and writes the file's integer
// variables (LouieFile::GetHookValue with the hook's return variable id, +0xC).
//
// Bounds (observed): LouieFont.cpp's .rdata ends with "louie_font_file"; this file's .rdata is
// the one message (0x002A85E0); LouieKeyframe.cpp's starts with the render object vftables
// (0x002A8618). The code from 0x0013EF94 (render object accessors and constructors) belongs to
// LouieKeyframe.cpp. Names are descriptive; game structures are seen through local views.
#include <pon/pon.h>

#include "unknown/RimTrace.h"

// ---- views of game structures -------------------------------------------------------------
#define LH_FIELD(p, type, off) (*(type*)((u8*)(p) + (off)))

struct LhHook {                     // LouieFile.h's LouieHook
    u8 m_00[0x0C];
    s32 m_returnVariableId;         // 0x0C
};
struct LhFile {                     // LouieFile (the file whose timeline calls the hook)
    s32* GetHookValue(s32 index);   // 0x001396D9 (LouieFile.cpp)
};
PON_REF(0x001396D9, &LhFile::GetHookValue);

// An actor (SX2Actor): character type record +0x144 (type +0x28, class +0x2C), flags +0x88,
// health +0x3C4, AI +0x178, weapon record +0x43C, inventory +0x440.
struct LhActor;
struct LhInventory {
    LhActor* GetItem(LhActor* owner, s32 slot, u8 right);                          // 0x0003B089
    s32 BestRankedSlot();                                                           // 0x0003B0A8
    u8 Find(LhActor* item, s32* slot, s32* hand);                                   // 0x0003B0E9
    bool RemoveItem(LhActor* owner, LhActor* item, u8 reselect, u8 drop, u8 keepPair);  // 0x0003B4D0
};
PON_REF(0x0003B089, &LhInventory::GetItem);
PON_REF(0x0003B4D0, &LhInventory::RemoveItem);
PON_REF(0x0003B0A8, &LhInventory::BestRankedSlot);
PON_REF(0x0003B0E9, &LhInventory::Find);
struct LhPlayer {                   // CSX3Player (g_pPlayer 0x002CF220): inventory +0xD8
    u8 m_00[0xD8];
    u8* m_inventory;                // 0xD8: Inventory (+0x2C the item left in the slot, +0x30 / +0x31 flags)
};
extern LhPlayer* g_lhPlayer_002CF220;
PON_REF(0x002CF220, &g_lhPlayer_002CF220);
extern u8* g_lhGamePointers_002EEC54;   // GamePointers: +0x120 level, +0x124 loadpoint, +0x144 player actor
PON_REF(0x002EEC54, &g_lhGamePointers_002EEC54);
extern u8* g_lhDebugSettings_002EF594;
PON_REF(0x002EF594, &g_lhDebugSettings_002EF594);
LhActor* Actor_GetRightWeapon_000B4D13(LhActor* actor);
PON_REF(0x000B4D13, &Actor_GetRightWeapon_000B4D13);
LhActor* Actor_GetLeftWeapon_000B4CF3(LhActor* actor);
PON_REF(0x000B4CF3, &Actor_GetLeftWeapon_000B4CF3);
void Actor_QueueWeapon_000B4F02(LhActor* actor, LhActor* weapon, s32 right);
PON_REF(0x000B4F02, &Actor_QueueWeapon_000B4F02);
void Weapon_Drop_000ABDDA(LhActor* weapon, s32 a2, s32 a3);
PON_REF(0x000ABDDA, &Weapon_Drop_000ABDDA);
void Mat4_TransformVec4_001114B7(const f32* in, f32* out, void* matrix);
PON_REF(0x001114B7, &Mat4_TransformVec4_001114B7);
extern void* g_lhViewport_002EEC5C;     // the current viewport (SXCamera.cpp)
PON_REF(0x002EEC5C, &g_lhViewport_002EEC5C);
extern s32 g_lhScreenWidth_002EF24C;
PON_REF(0x002EF24C, &g_lhScreenWidth_002EF24C);
extern s32 g_lhScreenHeight_002EF250;
PON_REF(0x002EF250, &g_lhScreenHeight_002EF250);
extern f32 g_lhScreenScaleX_002EF260;
PON_REF(0x002EF260, &g_lhScreenScaleX_002EF260);
extern f32 g_lhScreenScaleY_002EF264;
PON_REF(0x002EF264, &g_lhScreenScaleY_002EF264);
struct LhWeaponSelector {
    void UpdateInventory();         // 0x000F6D56 (Overlays.cpp)
};
PON_REF(0x000F6D56, &LhWeaponSelector::UpdateInventory);
LhWeaponSelector* LouieManager_GetWeaponSelector();   // 0x00144A1D
PON_REF(0x00144A1D, &LouieManager_GetWeaponSelector);
// The 128-bit flag set at 0x002F04D8 (Flags128.cpp) and the save game's per-chapter records
// (0x002F04EC, 0x8C bytes each, up to 0x002F20D0; +4 a word that is 0 for an unplayed one).
struct LhFlags {
    u8 IsSet(s32 bit);              // 0x0003A4B6 (bool)
};
PON_REF(0x0003A4B6, &LhFlags::IsSet);
extern LhFlags g_lhFlags_002F04D8;
PON_REF(0x002F04D8, &g_lhFlags_002F04D8);
extern u8 g_lhChapters_002F04EC[];
PON_REF(0x002F04EC, &g_lhChapters_002F04EC);
// Weapon-selection tutorial flags (0x0030B944..46: first pistol / rifle / shotgun hint shown).
extern u8 g_lhHintShown_0030B944;
PON_REF(0x0030B944, &g_lhHintShown_0030B944);
extern u8 g_lhHintShown_0030B945;
PON_REF(0x0030B945, &g_lhHintShown_0030B945);
extern u8 g_lhHintShown_0030B946;
PON_REF(0x0030B946, &g_lhHintShown_0030B946);
// Level loading (SX2Game.cpp / LoadSaveManager.cpp).
extern u8 g_lhLoading_002EEC94;
PON_REF(0x002EEC94, &g_lhLoading_002EEC94);
struct LhLoadSave {
    void StartNewGame(s32 a1, s32 a2);   // 0x0003BB82
    void SaveOptions(LhHook* hook, LhFile* file);   // 0x0003C782
};
PON_REF(0x0003BB82, &LhLoadSave::StartNewGame);
PON_REF(0x0003C782, &LhLoadSave::SaveOptions);
extern u8* g_lhLouieManager_002EFB4C;   // the Louie manager: its CLoadSaveManager at +0x20
PON_REF(0x002EFB4C, &g_lhLouieManager_002EFB4C);
void LoadSave_LevelFromTextId_0003B798(s32* level, s32* loadpoint, s32 textId);
PON_REF(0x0003B798, &LoadSave_LevelFromTextId_0003B798);
s32 LoadSave_ChapterOfTextId_0003BC3C(s32 textId, s32 a2);
PON_REF(0x0003BC3C, &LoadSave_ChapterOfTextId_0003BC3C);
void SaveGame_RestoreLevel_00040B1D(s32 a1, s32 a2, s32 a3, s32 a4);
PON_REF(0x00040B1D, &SaveGame_RestoreLevel_00040B1D);
void Game_LoadLevel_0002B5FA(s32 level, s32 loadpoint, s32 a3, s32 a4);
PON_REF(0x0002B5FA, &Game_LoadLevel_0002B5FA);
void Game_Fn_0002BC96();
PON_REF(0x0002BC96, &Game_Fn_0002BC96);
extern s16* g_lhLevelRequest_002EED60;   // { -1, -1, level, loadpoint } words
PON_REF(0x002EED60, &g_lhLevelRequest_002EED60);
extern s32 g_lh_002EFCD8;
PON_REF(0x002EFCD8, &g_lh_002EFCD8);
extern s32 g_lhChapter_002EFCF0;
PON_REF(0x002EFCF0, &g_lhChapter_002EFCF0);
extern s32 g_lh_002EFB54;
PON_REF(0x002EFB54, &g_lh_002EFB54);
extern s32 g_lh_002EFB58;
PON_REF(0x002EFB58, &g_lh_002EFB58);
void CPromptManager_SetAnswer_000F87EB(s32 answer);
PON_REF(0x000F87EB, &CPromptManager_SetAnswer_000F87EB);
void Goals_Show_000F92EF(s32 a1);
PON_REF(0x000F92EF, &Goals_Show_000F92EF);
BOOL Goals_Scroll_000F9469(BOOL down);
PON_REF(0x000F9469, &Goals_Scroll_000F9469);
struct LhChoicePrompt {
    void MoveSelection(BOOL down);  // 0x000F8EDB
    void Select();                  // 0x000F8F69
};
PON_REF(0x000F8EDB, &LhChoicePrompt::MoveSelection);
PON_REF(0x000F8F69, &LhChoicePrompt::Select);
struct LhLouieManager {
    void Pause(s32 resume);         // 0x00145886
    void RefreshText(BOOL deferred);   // 0x00144A2D
    void* FindFile(s32 id, s32 subId);   // 0x00144DA7
    void ResetSubtitles();          // 0x0014492E (LouieGameUI)
    void UpdateControllerConfig();  // 0x00144F00
};
PON_REF(0x0014492E, &LhLouieManager::ResetSubtitles);
PON_REF(0x00144F00, &LhLouieManager::UpdateControllerConfig);
PON_REF(0x00145886, &LhLouieManager::Pause);
PON_REF(0x00144A2D, &LhLouieManager::RefreshText);
PON_REF(0x00144DA7, &LhLouieManager::FindFile);
void SX2Game_PauseFrame_00043F2D(s32 a1, s32 a2);
PON_REF(0x00043F2D, &SX2Game_PauseFrame_00043F2D);
void SX2Game_ResumeFrame_00043F53(s32 a1, s32 a2);
PON_REF(0x00043F53, &SX2Game_ResumeFrame_00043F53);
void Options_Backup_000F8AE6(s32 a1);
PON_REF(0x000F8AE6, &Options_Backup_000F8AE6);
void Options_Restore_000F8C27(s32 a1);
PON_REF(0x000F8C27, &Options_Restore_000F8C27);
extern s32 g_lhConfigType_002EEC58;      // the controller configuration type (0, 3, 6, 9, 12, 18, 19)
PON_REF(0x002EEC58, &g_lhConfigType_002EEC58);
extern LhFlags g_lhFlags_002EFCDC;
PON_REF(0x002EFCDC, &g_lhFlags_002EFCDC);
struct LhPlayerFlags {              // CSX3Player's flags at +0x94
    u8 IsFlag94Set(s32 bit);        // 0x00047DAB (bool)
    void SetFlag94(s32 bit, bool on);   // 0x00047D83
};
PON_REF(0x00047DAB, &LhPlayerFlags::IsFlag94Set);
PON_REF(0x00047D83, &LhPlayerFlags::SetFlag94);
extern LhPlayerFlags* g_lhPlayerFlags_002CF220;
PON_REF(0x002CF220, &g_lhPlayerFlags_002CF220);
extern s32 g_lhLanguage_002EF59C;
PON_REF(0x002EF59C, &g_lhLanguage_002EF59C);
extern s32 g_lh_002EF5A0;
PON_REF(0x002EF5A0, &g_lh_002EF5A0);
void Options_Set230_000F90F7(s32 value, s32 a2);
PON_REF(0x000F90F7, &Options_Set230_000F90F7);
extern void* g_lhMoviePlayer_002EEBAC;
PON_REF(0x002EEBAC, &g_lhMoviePlayer_002EEBAC);
void MoviePlayer_Destroy_0003DEC5();
PON_REF(0x0003DEC5, &MoviePlayer_Destroy_0003DEC5);
void MoviePlayer_Create_0003DE52();
PON_REF(0x0003DE52, &MoviePlayer_Create_0003DE52);
struct LhMaterialLib {
    void Fn_000A8DF0();             // 0x000A8DF0
};
PON_REF(0x000A8DF0, &LhMaterialLib::Fn_000A8DF0);
void __thiscall LouieHooks_DebugHook_00023ECD(void* self);
PON_REF(0x00023ECD, &LouieHooks_DebugHook_00023ECD);
extern u8 g_lhFlag_0030B942;
PON_REF(0x0030B942, &g_lhFlag_0030B942);
struct LhCamBlender {               // CCamBlender (AnimEd\Camera.cpp)
    void* FindCamera(s32 id, bool create, f32 blend);   // 0x00054C97
};
PON_REF(0x00054C97, &LhCamBlender::FindCamera);
u8* SX3Collide_Sweep_00047263(f32* start, f32* end, f32 radius, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8, s32 a9,
                              s32 a10, s32 a11, s32 a12, s32 a13);
PON_REF(0x00047263, &SX3Collide_Sweep_00047263);
extern u8* g_lhMainViewport_002EF590;
PON_REF(0x002EF590, &g_lhMainViewport_002EF590);
struct LhSoundEngine {              // the NoisePilot3 sound engine (0x002EA6D8)
    void SetVolume(s32 group, f32 volume);   // 0x000CABB9
    s32 Play_000CB7B3(s32 sound, s32 a2, s32 a3, s32 a4, s32 a5, s32* handle);   // 0x000CB7B3
    void Fn_000CADE2(s32 handle, s32 a2, f32 volume);   // 0x000CADE2
    void Fn_000CC396(s32 on);       // 0x000CC396
};
PON_REF(0x000CABB9, &LhSoundEngine::SetVolume);
PON_REF(0x000CB7B3, &LhSoundEngine::Play_000CB7B3);
PON_REF(0x000CADE2, &LhSoundEngine::Fn_000CADE2);
PON_REF(0x000CC396, &LhSoundEngine::Fn_000CC396);
extern LhSoundEngine* g_lhSoundEngine_002EA6D8;
PON_REF(0x002EA6D8, &g_lhSoundEngine_002EA6D8);
void NP3_EnsureSoundEngine_00022E10();
PON_REF(0x00022E10, &NP3_EnsureSoundEngine_00022E10);
struct LhPad {
    void SetRumbleEnabled(u8 on);   // 0x001562C8
};
PON_REF(0x001562C8, &LhPad::SetRumbleEnabled);
extern LhPad* g_lhPad_00310188;
PON_REF(0x00310188, &g_lhPad_00310188);
extern f32 g_lhSetting_002EF5CC;
PON_REF(0x002EF5CC, &g_lhSetting_002EF5CC);
extern s32 g_lhSetting_002EF5A4;
PON_REF(0x002EF5A4, &g_lhSetting_002EF5A4);
extern void (*g_lhSettingCallback_002EF290)(s32 a1);
PON_REF(0x002EF290, &g_lhSettingCallback_002EF290);
extern f32 g_lhVolume_002EF5BC;
PON_REF(0x002EF5BC, &g_lhVolume_002EF5BC);
extern f32 g_lhVolume_002EF5B8;
PON_REF(0x002EF5B8, &g_lhVolume_002EF5B8);
extern f32 g_lhVolume_002EF5C0;
PON_REF(0x002EF5C0, &g_lhVolume_002EF5C0);
extern s32 g_lhPendingLanguage_002D5EE8;
PON_REF(0x002D5EE8, &g_lhPendingLanguage_002D5EE8);
void Options_SetLanguage_000F9127(s32 language, s32 a2);
PON_REF(0x000F9127, &Options_SetLanguage_000F9127);
extern u8 g_lhSubtitles_002EF5A8;
PON_REF(0x002EF5A8, &g_lhSubtitles_002EF5A8);
extern s32 g_lhSetting_002EF5AC;
PON_REF(0x002EF5AC, &g_lhSetting_002EF5AC);
extern s32 g_lhSetting_002EF5B0;
PON_REF(0x002EF5B0, &g_lhSetting_002EF5B0);
extern u8 g_lhRumbleChanged_0030B941;
PON_REF(0x0030B941, &g_lhRumbleChanged_0030B941);
extern u8 g_lhRumble_002EF5B4;
PON_REF(0x002EF5B4, &g_lhRumble_002EF5B4);
s32 ControllerSettings_GetCameraReset_0008213E();
PON_REF(0x0008213E, &ControllerSettings_GetCameraReset_0008213E);
void ControllerSettings_SetCameraReset_00082117(s32 value);
PON_REF(0x00082117, &ControllerSettings_SetCameraReset_00082117);
BOOL ControllerSettings_IsNotCurrent_000820F9(s32 layout);
PON_REF(0x000820F9, &ControllerSettings_IsNotCurrent_000820F9);
void ControllerSettings_Set_00082091(s32 layout);
PON_REF(0x00082091, &ControllerSettings_Set_00082091);
extern s32 g_lhSetting_002EF5D4;
PON_REF(0x002EF5D4, &g_lhSetting_002EF5D4);
extern u8 g_lhSetting_002EF5E0;
PON_REF(0x002EF5E0, &g_lhSetting_002EF5E0);
extern f32 g_lhSetting_002EF5E4;
PON_REF(0x002EF5E4, &g_lhSetting_002EF5E4);
extern u8 g_lhSetting_002EF5E1;
PON_REF(0x002EF5E1, &g_lhSetting_002EF5E1);
// The options menu setters (Overlays.cpp): store the value (clamped / wrapped), return it.
s32 Options_Set264_000F908F(s32 value, BOOL force);
s32 Options_SetFlag244_000F8A14(s32 value, BOOL force);
s32 Options_Set260_000F905A(s32 value, BOOL force);
s32 Options_SetVolume220_000F8FF4(s32 value, BOOL force);
s32 Options_SetVolume224_000F9027(s32 value, BOOL force);
s32 Options_SetVolume22C_000F90C4(s32 value, BOOL force);
s32 Options_Set2D5EE8_000F9150(s32 value, BOOL force);
s32 Options_SetFlag270_000F8A3E(s32 value, BOOL force);
s32 Options_SetFlag234_000F8A68(s32 value, BOOL force);
s32 Options_SetFlag238_000F8A92(s32 value, BOOL force);
s32 Options_SetFlag268_000F89EA(s32 value, BOOL force);
s32 Options_SetFlag23C_000F8ABC(s32 value, BOOL force);
PON_REF(0x000F908F, &Options_Set264_000F908F);
PON_REF(0x000F8A14, &Options_SetFlag244_000F8A14);
PON_REF(0x000F905A, &Options_Set260_000F905A);
PON_REF(0x000F8FF4, &Options_SetVolume220_000F8FF4);
PON_REF(0x000F9027, &Options_SetVolume224_000F9027);
PON_REF(0x000F90C4, &Options_SetVolume22C_000F90C4);
PON_REF(0x000F9150, &Options_Set2D5EE8_000F9150);
PON_REF(0x000F8A3E, &Options_SetFlag270_000F8A3E);
PON_REF(0x000F8A68, &Options_SetFlag234_000F8A68);
PON_REF(0x000F8A92, &Options_SetFlag238_000F8A92);
PON_REF(0x000F89EA, &Options_SetFlag268_000F89EA);
PON_REF(0x000F8ABC, &Options_SetFlag23C_000F8ABC);
void Pad1_Rumble_0003A682(s32 motor, f32 strength, s32 frames, u8 fade, s32 slot);
PON_REF(0x0003A682, &Pad1_Rumble_0003A682);
struct LhFloatList {                // a file's float variables (SUList at +0x1BC): value at node +4
    u8* GetAt(u32 index);           // 0x000F9233 (folded SUList GetAt)
};
PON_REF(0x000F9233, &LhFloatList::GetAt);

// ---- actors -------------------------------------------------------------------------------
// An actor's health as a float: the health float (+0x3C4) for character types 0xD, 0x11, 0x14
// and 0x17..0x19, else the integer of its AI's FightAI (+0x178 -> +0x864 -> +0x28); 0 without
// an actor.
// PON_TEST: args={0|0x40000100} ret=float poke=0x40000244:0x40300000 poke=0x40300028:{0xD|0x11|0x14|0x16|0x17|0x19|0x1A|3}
// PON_TEST: poke=0x400004C4:{0x3F800000|0x42C80000} poke=0x40000278:0x40400000 poke=0x40400864:0x40500000 poke=0x40500028:{7|-3|100}
PON_FUNC(0x0013D100) f32 Actor_GetMaxHealth(LhActor* actor) {
    if (actor == NULL)
        return 0.0f;
    s32 type = LH_FIELD(LH_FIELD(actor, u8*, 0x144), s32, 0x28);
    if (type == 0xD || type == 0x11 || type == 0x14 || (type > 0x16 && type <= 0x19))
        return LH_FIELD(actor, f32, 0x3C4);
    return (f32)LH_FIELD(LH_FIELD(LH_FIELD(actor, u8*, 0x178), u8*, 0x864), s32, 0x28);
}

// Projects a point to screen coordinates (x right, y down) with the current viewport.
// PON_TEST: args=ptr,ptr ret=void poke=0x002EEC5C:0x40600000 out=0x001114B7:1:{0x3F800000|0x40400000}
// PON_TEST: out=0x001114B7:1@4:{0xBF000000|0x3E800000|0x3EAAAAAB|0xBF2AAAAB} out=0x001114B7:1@8:{0x3F000000|0x3F7FFFFF}
// PON_TEST: out=0x001114B7:1@0xC:{0x40000000|0x3FC00000|0x40400000|0} poke=0x002EF24C:{640|720|639} poke=0x002EF250:{480|576|477}
// PON_TEST: poke=0x002EF260:{0x3F800000|0x3F666666|0x3F7A3D71} poke=0x002EF264:{0x3F800000|0x3F733333|0x3F7A3D71} seeds=128
PON_FUNC(0x0013D159) void Louie_ProjectToScreen(const f32* point, f32* out) {
    Mat4_TransformVec4_001114B7(point, out, g_lhViewport_002EEC5C);
    f32 inv = 1.0f / out[3];
    out[2] = out[2] * inv;
    out[3] = inv;
    f32 y = 0.0f - out[1] * inv;
    out[1] = y;
    f32 x = inv * out[0];
    out[0] = x;
    x = (f32)g_lhScreenWidth_002EF24C * x * g_lhScreenScaleX_002EF260 * 0.5f;
    out[0] = x;
    y = (f32)g_lhScreenHeight_002EF250 * y * g_lhScreenScaleY_002EF264 * 0.5f;
    out[1] = y;
    out[0] = (f32)g_lhScreenWidth_002EF24C * 0.5f + x;
    out[1] = (f32)g_lhScreenHeight_002EF250 * 0.5f + y;
}

// The weapon selector refreshes its inventory (when the debug setting +0x2E8 is on).
// PON_TEST: ret=void poke=0x002EF594:0x40600000 poke=0x406002E8:{0|1} stub=0x00144A1D:{0|0x40700000}
PON_FUNC(0x0013D21D) void Louie_RefreshWeaponSelector() {
    if (LH_FIELD(g_lhDebugSettings_002EF594, s32, 0x2E8) != 0) {
        LhWeaponSelector* selector = LouieManager_GetWeaponSelector();
        if (selector != NULL)
            selector->UpdateInventory();
    }
}

// Pad input while the player holds an object of class 0xB0 in the right hand: the first
// press of button 0x40000 is taken (bits 0x01040000 cleared afterwards); with the player's
// "drop" flag (+0x4C8 & 8) the object is removed from the inventory and dropped.
// PON_TEST: args=ptr ret=void seeds=128 poke=0x002EEC54:0x40600000 poke=0x40600144:0x40700000 stub=0x000B4D13:{0|0x40800000|0x40800000}
// PON_TEST: poke=0x40800144:0x40900000 poke=0x4090002C:{0xB0|0xB0|0xB1} poke=0x40000100:{0x40000|0x01040000|0}
// PON_TEST: poke=0x40800088:{0|0x80000|0x08000000} poke=0x407004C8:{8|0|9} poke=0x4080043C:0x40A00000
// PON_TEST: poke=0x40A0009C:{0|0|1} poke=0x40700440:0x40B00000 poke=0x4070042C:{0|0x40800000} poke=0x40700428:{0|0x40800000}
// PON_TEST: poke=0x40700178:0x40C00000
PON_FUNC(0x0013D23C) void Louie_HeldObjectInput(u32* input) {
    LhActor* held = Actor_GetRightWeapon_000B4D13(LH_FIELD(g_lhGamePointers_002EEC54, LhActor*, 0x144));
    if (held == NULL)
        return;
    if (LH_FIELD(LH_FIELD(held, u8*, 0x144), s32, 0x2C) != 0xB0)
        return;
    u32 flags = *input;
    if (!(flags & 0x40000)) {
        LH_FIELD(held, u8, 0x8A) &= ~8;
        return;
    }
    if (LH_FIELD(held, u32, 0x88) & 0x80000) {
        *input = flags & 0xFEFBFFFF;
    } else {
        LhActor* player = LH_FIELD(g_lhGamePointers_002EEC54, LhActor*, 0x144);
        if (LH_FIELD(player, u8, 0x4C8) & 8) {
            LH_FIELD(player, u32, 0x4C8) &= ~8u;
            ((u16*)input)[1] &= 0xFEFB;
            if (LH_FIELD(LH_FIELD(held, u8*, 0x43C), s16, 0x9C) == 0) {
                LhActor* owner = LH_FIELD(g_lhGamePointers_002EEC54, LhActor*, 0x144);
                LH_FIELD(owner, LhInventory*, 0x440)->RemoveItem(owner, held, 1, 0, 0);
                owner = LH_FIELD(g_lhGamePointers_002EEC54, LhActor*, 0x144);
                if (LH_FIELD(owner, LhActor*, 0x42C) == held || LH_FIELD(owner, LhActor*, 0x428) == held) {
                    LH_FIELD(owner, LhActor*, 0x428) = NULL;
                    LH_FIELD(LH_FIELD(g_lhGamePointers_002EEC54, LhActor*, 0x144), LhActor*, 0x42C) = NULL;
                }
                LH_FIELD(LH_FIELD(LH_FIELD(g_lhGamePointers_002EEC54, LhActor*, 0x144), u8*, 0x178), u32, 0x5D8) &= 0xFF01BFFF;
                LH_FIELD(LH_FIELD(g_lhGamePointers_002EEC54, LhActor*, 0x144), u8, 0x89) &= ~8;
                Weapon_Drop_000ABDDA(held, 0, 0);
            }
        }
    }
    LH_FIELD(held, u32, 0x88) |= 0x80000;
}

// ---- weapon selection hints ---------------------------------------------------------------
// A first weapon of kind 999 / 1999 / other gets hint 4 / 7 / 1 once, later 3 / 6 / 0.
// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000} poke=0x40800000:{999|1999|5}
// PON_TEST: poke=0x0030B944:{0|1} poke=0x0030B945:{0|1} poke=0x0030B946:{0|1}
PON_FUNC(0x0013D36D) void LouieHook_WeaponHint(LhHook* hook, LhFile* file) {
    if (*file->GetHookValue(hook->m_returnVariableId) == 999) {
        if (g_lhHintShown_0030B945) {
            *file->GetHookValue(hook->m_returnVariableId) = 3;
        } else {
            *file->GetHookValue(hook->m_returnVariableId) = 4;
            g_lhHintShown_0030B945 = 1;
        }
    } else if (*file->GetHookValue(hook->m_returnVariableId) == 1999) {
        if (g_lhHintShown_0030B946) {
            *file->GetHookValue(hook->m_returnVariableId) = 6;
        } else {
            *file->GetHookValue(hook->m_returnVariableId) = 7;
            g_lhHintShown_0030B946 = 1;
        }
    } else if (g_lhHintShown_0030B944) {
        *file->GetHookValue(hook->m_returnVariableId) = 0;
    } else {
        *file->GetHookValue(hook->m_returnVariableId) = 1;
        g_lhHintShown_0030B944 = 1;
    }
}

// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000}
PON_FUNC(0x0013D41C) void LouieHook_ClearValue(LhHook* hook, LhFile* file) {
    *file->GetHookValue(hook->m_returnVariableId) = 0;
}

// The inventory slot (1..3) whose items are the player's current right / left weapons, 0 if
// none or the player holds nothing.
// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000} poke=0x002EEC54:0x40600000 poke=0x002CF220:0x40700000
// PON_TEST: poke=0x407000D8:0x40900000 stub=0x000B4D13:{0|0x40A00000} stub=0x000B4CF3:{0|0x40B00000}
// PON_TEST: stub=0x0003B089:{0|0x40A00000|0x40B00000}
PON_FUNC(0x0013D430) void LouieHook_CurrentWeaponSlot(LhHook* hook, LhFile* file) {
    LhActor* right = Actor_GetRightWeapon_000B4D13(LH_FIELD(g_lhGamePointers_002EEC54, LhActor*, 0x144));
    LhActor* left = Actor_GetLeftWeapon_000B4CF3(LH_FIELD(g_lhGamePointers_002EEC54, LhActor*, 0x144));
    s32* value = file->GetHookValue(hook->m_returnVariableId);
    *value = 0;
    if (right == NULL && left == NULL)
        return;
    for (s32 slot = 0; slot < 3; slot++) {
        LhActor* r = ((LhInventory*)g_lhPlayer_002CF220->m_inventory)
                         ->GetItem(LH_FIELD(g_lhGamePointers_002EEC54, LhActor*, 0x144), slot, 1);
        LhActor* l = ((LhInventory*)g_lhPlayer_002CF220->m_inventory)
                         ->GetItem(LH_FIELD(g_lhGamePointers_002EEC54, LhActor*, 0x144), slot, 0);
        if (r == right && l == left) {
            *value = slot + 1;
            return;
        }
    }
}

// PON_TEST: ret=void poke=0x002CF220:0x40700000 poke=0x407000D8:0x40900000
PON_FUNC(0x0013D4D6) void LouieHook_SetInventoryFlag31() {
    g_lhPlayer_002CF220->m_inventory[0x31] = 1;
}

// Equips the weapons of inventory slot `slot` (0..2; else none). `now` = 1: only weapons with
// ammo (+0x43C -> +0x126 > 0) are queued and the inventory's +0x2C / +0x30 updated
// accordingly; otherwise both are queued and +0x30 says whether there was any. The first two
// arguments are not used (the caller passes its own argument twice).
// PON_TEST: args=int,int,{-1|0|1|2|3},{1|0|0x101} ret=void poke=0x002EEC54:0x40600000 poke=0x002CF220:0x40700000
// PON_TEST: poke=0x407000D8:0x40900000 stub=0x0003B089:{0|0x40A00000|0x40B00000} poke=0x40A0043C:{0|0x40C00000}
// PON_TEST: poke=0x40B0043C:{0|0x40D00000} poke=0x40C00124:{0|0x10000|0xFFFF0000} poke=0x40D00124:{0|0x10000|0xFFFF0000}
PON_FUNC(0x0013D4E6) void Louie_EquipSlot(s32, s32, s32 slot, u8 now) {
    LhActor* right = slot >= 0 && slot < 3
                         ? ((LhInventory*)g_lhPlayer_002CF220->m_inventory)
                               ->GetItem(LH_FIELD(g_lhGamePointers_002EEC54, LhActor*, 0x144), slot, 1)
                         : NULL;
    LhActor* left = slot >= 0 && slot < 3
                        ? ((LhInventory*)g_lhPlayer_002CF220->m_inventory)
                              ->GetItem(LH_FIELD(g_lhGamePointers_002EEC54, LhActor*, 0x144), slot, 0)
                        : NULL;
    if (now == 1) {
        if (right != NULL) {
            u8** record = &LH_FIELD(right, u8*, 0x43C);
            if (*record != NULL && LH_FIELD(*record, s16, 0x126) > 0)
                LH_FIELD(g_lhPlayer_002CF220->m_inventory, LhActor*, 0x2C) = right;
            if (*record != NULL && LH_FIELD(*record, s16, 0x126) > 0)
                Actor_QueueWeapon_000B4F02(LH_FIELD(g_lhGamePointers_002EEC54, LhActor*, 0x144), right, 1);
        }
        if (left != NULL && LH_FIELD(left, u8*, 0x43C) != NULL && LH_FIELD(LH_FIELD(left, u8*, 0x43C), s16, 0x126) > 0)
            Actor_QueueWeapon_000B4F02(LH_FIELD(g_lhGamePointers_002EEC54, LhActor*, 0x144), left, 0);
        g_lhPlayer_002CF220->m_inventory[0x30] = 0;
        if ((right != NULL && LH_FIELD(right, u8*, 0x43C) != NULL && LH_FIELD(LH_FIELD(right, u8*, 0x43C), s16, 0x126) > 0) ||
            (left != NULL && LH_FIELD(left, u8*, 0x43C) != NULL && LH_FIELD(LH_FIELD(left, u8*, 0x43C), s16, 0x126) > 0))
            g_lhPlayer_002CF220->m_inventory[0x30] = 1;
    } else {
        if (right != NULL)
            LH_FIELD(g_lhPlayer_002CF220->m_inventory, LhActor*, 0x2C) = right;
        Actor_QueueWeapon_000B4F02(LH_FIELD(g_lhGamePointers_002EEC54, LhActor*, 0x144), right, 1);
        Actor_QueueWeapon_000B4F02(LH_FIELD(g_lhGamePointers_002EEC54, LhActor*, 0x144), left, 0);
        g_lhPlayer_002CF220->m_inventory[0x30] = right != NULL || left != NULL;
    }
}

// ---- chapters -----------------------------------------------------------------------------
// The number of chapter records in use plus one (records until the first with word -1).
// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000} poke=0x002F04EC:{0xFFFF|5} poke=0x002F0578:{0xFFFF|2}
// PON_TEST: poke=0x002F0604:{0xFFFF|7|0xFFFF}
PON_FUNC(0x0013D672) void LouieHook_CountChapters(LhHook* hook, LhFile* file) {
    s32* value = file->GetHookValue(hook->m_returnVariableId);
    *value = 1;
    for (u8* record = g_lhChapters_002F04EC; record < g_lhChapters_002F04EC + 51 * 0x8C; record += 0x8C) {
        if (*(s16*)record == -1)
            break;
        (*value)++;
    }
}

// The number of played chapters (in order, of the first 33) minus the value; for 89999 whether
// flag 5 is set.
// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000} poke=0x40800000:{0|2|89999} stub=0x0003A4B6:{0|1|2}
// PON_TEST: poke=0x002F04F0:{0|1} poke=0x002F057C:{0|7} poke=0x002F0608:{0|3|0} poke=0x002F0694:{0|1}
PON_FUNC(0x0013D6A4) void LouieHook_CountPlayedChapters(LhHook* hook, LhFile* file) {
    s32 chapters[33] = {0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16,
                        17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32};
    s32* value = file->GetHookValue(hook->m_returnVariableId);
    s32 base = *value;
    if (base == 89999) {
        *value = g_lhFlags_002F04D8.IsSet(5) != 0;
        return;
    }
    *value = 0;
    for (s32 i = 0; i < 33; i++) {
        if (*(s16*)(g_lhChapters_002F04EC + chapters[i] * 0x8C + 4) == 0)
            break;
        (*value)++;
    }
    *value -= base;
}

// Whether chapter `value` was played (-1: no, 33: yes, 34: flag 5).
// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000} poke=0x40800000:{-1|0x21|0x22|0|2} stub=0x0003A4B6:{0|1|2}
// PON_TEST: poke=0x002F04F0:{0|1} poke=0x002F0608:{0|3}
PON_FUNC(0x0013D7EC) void LouieHook_IsChapterPlayed(LhHook* hook, LhFile* file) {
    s32* value = file->GetHookValue(hook->m_returnVariableId);
    s32 chapter = *value;
    if (chapter == -1) {
        *value = 0;
        return;
    }
    if (chapter == 0x21) {
        *value = 1;
        return;
    }
    if (chapter == 0x22) {
        *value = g_lhFlags_002F04D8.IsSet(5) != 0;
        return;
    }
    *value = *(s16*)(g_lhChapters_002F04EC + chapter * 0x8C + 4) != 0;
}

// PON_TEST: args=int,int ret=void poke=0x002EFB4C:{0|0x40600000}
PON_FUNC(0x0013D849) void LouieHook_StartNewGame(s32 a1, s32 a2) {
    g_lhLoading_002EEC94 = 1;
    if (g_lhLouieManager_002EFB4C != NULL)
        ((LhLoadSave*)(g_lhLouieManager_002EFB4C + 0x20))->StartNewGame(a1, a2);
}

// Loads the level of a text id: -1 (the default 0x1997), 0x1FB1 and 0x20B8 only; negative ids
// do nothing on level 0x13 loadpoint 2. Returns whether the id was handled.
// PON_TEST: args={-1|-2|0x1FB1|0x20B8|5} ret=int poke=0x002EEC54:{0|0x40600000} poke=0x40600120:{0x13|5} poke=0x40600124:{2|1}
// PON_TEST: out=0x0003B798:0:{3|0x13} out=0x0003B798:1:{1|0x10002} poke=0x002EED60:0x40700000
PON_FUNC(0x0013D86A) BOOL Louie_LoadLevelByTextId(s32 textId) {
    g_lhLoading_002EEC94 = 1;
    if (textId < 0 && g_lhGamePointers_002EEC54 != NULL && LH_FIELD(g_lhGamePointers_002EEC54, s32, 0x120) == 0x13 &&
        LH_FIELD(g_lhGamePointers_002EEC54, s32, 0x124) == 2)
        return TRUE;
    if (textId == -1)
        textId = 0x1997;
    else if (textId != 0x1FB1 && textId != 0x20B8)
        return FALSE;
    g_lh_002EFCD8 = 0;
    s32 level;
    s32 loadpoint;
    LoadSave_LevelFromTextId_0003B798(&level, &loadpoint, textId);
    g_lhLevelRequest_002EED60[2] = (s16)level;
    g_lhLevelRequest_002EED60[3] = (s16)loadpoint;
    g_lhLevelRequest_002EED60[0] = -1;
    g_lhLevelRequest_002EED60[1] = -1;
    Game_LoadLevel_0002B5FA(g_lhLevelRequest_002EED60[2], g_lhLevelRequest_002EED60[3], 0, 0);
    return TRUE;
}

// Loads the chapter of a text id (999: the current chapter, 1999: 0x0002BC96).
// PON_TEST: args={0|0x40000100},{0|0x40100100} ret=void stub=0x001396D9:{0x40800000} poke=0x40800000:{999|1999|0x1234}
// PON_TEST: stub=0x0013D86A:{0|0|1} poke=0x002EFCF0:{-1|2} stub=0x0003BC3C:{-1|0|3} poke=0x002EED60:0x40700000
PON_FUNC(0x0013D917) void LouieHook_LoadChapter(LhHook* hook, LhFile* file) {
    g_lhLoading_002EEC94 = 1;
    if (file == NULL || hook == NULL)
        return;
    s32 textId = *file->GetHookValue(hook->m_returnVariableId);
    if (Louie_LoadLevelByTextId(textId))
        return;
    s32 chapter;
    if (textId == 999) {
        chapter = g_lhChapter_002EFCF0 != -1 ? g_lhChapter_002EFCF0 : 0;
        g_lh_002EFCD8 = 0;
    } else if (textId == 1999) {
        Game_Fn_0002BC96();
        return;
    } else {
        g_lh_002EFCD8 = 0;
        chapter = LoadSave_ChapterOfTextId_0003BC3C(textId, 0);
        g_lhChapter_002EFCF0 = chapter;
    }
    if (chapter == -1)
        return;
    s16* record = (s16*)(g_lhChapters_002F04EC + chapter * 0x8C);
    SaveGame_RestoreLevel_00040B1D(record[2], record[3], record[0], record[1]);
    Game_LoadLevel_0002B5FA(g_lhLevelRequest_002EED60[2], g_lhLevelRequest_002EED60[3], 0, 0);
    g_lh_002EFB54 = g_lhLevelRequest_002EED60[0];
    g_lh_002EFB58 = g_lhLevelRequest_002EED60[1];
}

// ---- prompts, goals, pause, options -------------------------------------------------------
// PON_TEST: ret=void
PON_FUNC(0x0013D9F8) void LouieHook_ShowGoals() {
    CPromptManager_SetAnswer_000F87EB(0x6C);
    Goals_Show_000F92EF(0);
}

// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000} poke=0x40800000:{0|1|-1} stub=0x000F9469:{0|1|2}
PON_FUNC(0x0013DA09) void LouieHook_ScrollGoals(LhHook* hook, LhFile* file) {
    s32* value = file->GetHookValue(hook->m_returnVariableId);
    *value = Goals_Scroll_000F9469(*value != 0) != 0;
}

// Reloads the current level when the file's int variable 1 is 0.
// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000} poke=0x40800000:{0|1} poke=0x002EEC54:0x40600000
PON_FUNC(0x0013DA34) void LouieHook_ReloadLevel(LhHook*, LhFile* file) {
    if (*file->GetHookValue(1) == 0)
        Game_LoadLevel_0002B5FA(LH_FIELD(g_lhGamePointers_002EEC54, s32, 0x120), LH_FIELD(g_lhGamePointers_002EEC54, s32, 0x124), 0, 0);
}

// PON_TEST: ret=void
PON_FUNC(0x0013DA61) void LouieHook_LoadFrontEnd() {
    g_lhLoading_002EEC94 = 1;
    Game_LoadLevel_0002B5FA(0x13, 2, 0, 0);
}

// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000} poke=0x40800000:{0|1|-1} poke=0x002EFB4C:0x40600000
// PON_TEST: poke=0x40600000:{0|0x40700000}
PON_FUNC(0x0013DA79) void LouieHook_MoveChoice(LhHook* hook, LhFile* file) {
    if (*(LhChoicePrompt**)g_lhLouieManager_002EFB4C != NULL) {
        BOOL down = *file->GetHookValue(hook->m_returnVariableId) != 0;
        (*(LhChoicePrompt**)g_lhLouieManager_002EFB4C)->MoveSelection(down);
    }
}

// PON_TEST: args=ptr,ptr,int ret=void poke=0x002EFB4C:0x40600000
PON_FUNC(0x0013DAAA) void LouieHook_Pause(LhHook*, LhFile*, s32 resume) {
    ((LhLouieManager*)g_lhLouieManager_002EFB4C)->Pause(resume);
}

// PON_TEST: args=ptr,ptr,{0|1|0x100} ret=void
PON_FUNC(0x0013DABA) void LouieHook_PauseFrame(LhHook*, LhFile*, u8 pause) {
    if (pause)
        SX2Game_PauseFrame_00043F2D(0, 0);
    else
        SX2Game_ResumeFrame_00043F53(0, 0);
}

// PON_TEST: ret=void poke=0x002EFB4C:0x40600000 poke=0x40600000:{0|0x40700000}
PON_FUNC(0x0013DAD3) void LouieHook_SelectChoice() {
    LhChoicePrompt* prompt = *(LhChoicePrompt**)g_lhLouieManager_002EFB4C;
    if (prompt != NULL)
        prompt->Select();
}

// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000}
PON_FUNC(0x0013DAE4) void LouieHook_BackupOptions(LhHook* hook, LhFile* file) {
    Options_Backup_000F8AE6(*file->GetHookValue(hook->m_returnVariableId));
}

// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000}
PON_FUNC(0x0013DAFD) void LouieHook_RestoreOptions(LhHook* hook, LhFile* file) {
    Options_Restore_000F8C27(*file->GetHookValue(hook->m_returnVariableId));
}

// ---- option texts -------------------------------------------------------------------------
// The text id of a volume-like setting (0..100 in steps of 10: 0x1E39 ... 0x1E2F).
// PON_TEST: args={-1|0|1|10|11|20|30|40|50|51|60|70|80|85|90|91|100} ret=int
PON_FUNC(0x0013DB16) s32 Louie_LevelTextId(s32 value) {
    if (value <= 0)
        return 0x1E39;
    if (value <= 10)
        return 0x1E38;
    if (value <= 20)
        return 0x1E37;
    if (value <= 30)
        return 0x1E36;
    if (value <= 40)
        return 0x1E35;
    if (value <= 50)
        return 0x1E34;
    if (value <= 60)
        return 0x1E33;
    if (value <= 70)
        return 0x1E32;
    if (value <= 80)
        return 0x1E31;
    return 0x1E2F + (value <= 90);
}

// PON_TEST: args={0|1|2|3|4|5|6|7|8|9|-1} ret=int
PON_FUNC(0x0013DB8D) s32 Louie_LanguageTextId(s32 value) {
    switch (value) {
    case 0:
        return 0x1E7C;
    case 1:
        return 0x1E7D;
    case 2:
        return 0x1E81;
    case 3:
        return 0x1E80;
    case 4:
        return 0x1E7E;
    case 5:
        return 0x1E7F;
    case 6:
        return 0x1E83;
    case 7:
    case 8:
        return 0x1E82;
    }
    return 0;
}

// Two mappings of a value by the controller configuration type 0x002EEC58 (0, 3, 6, 9, 12,
// 18, 19); their meaning is not known.
// PON_TEST: args={0|1|2|3|4|5|6|8|7} ret=int seeds=256 poke=0x002EEC58:{0|3|6|9|12|18|19|5|1}
PON_FUNC(0x0013DBF0) s32 Louie_ConfigMapA(s32 value) {
    switch (g_lhConfigType_002EEC58) {
    case 0:
        if (value == 0)
            return 3;
        if (value == 1)
            return 0;
        return value == 3;
    case 3:
        if (value == 0)
            return 3;
        if (value == 1)
            return 0;
        if (value == 4)
            return 1;
        if (value == 5)
            return 4;
        if (value == 3)
            return 5;
        return 0;
    case 6:
        return value == 2 ? 0 : 2;
    case 9:
        return value == 6 ? 0 : 6;
    case 12:
        if (value == 8)
            return 2;
        if (value == 0)
            return 8;
        return value != 2 ? 8 : 0;
    case 18:
        return 0;
    case 19:
        if (value == 0)
            return 3;
        if (value == 1)
            return 0;
        if (value == 4)
            return 1;
        if (value == 3)
            return 4;
        return 0;
    }
    return 0;
}

// PON_TEST: args={0|1|2|3|4|5|6|8|7} ret=int seeds=256 poke=0x002EEC58:{0|3|6|9|12|18|19|5|1}
PON_FUNC(0x0013DCAF) s32 Louie_ConfigMapB(s32 value) {
    switch (g_lhConfigType_002EEC58) {
    case 0:
        if (value == 0)
            return 1;
        if (value == 1)
            return 3;
        return 0;
    case 3:
        if (value == 0)
            return 1;
        if (value == 1)
            return 4;
        if (value == 4)
            return 5;
        return value == 5 ? 3 : 0;
    case 6:
        return value == 2 ? 0 : 2;
    case 9:
        return value == 6 ? 0 : 6;
    case 12:
        if (value == 8)
            return 0;
        if (value != 0)
            return 8;
        return 2;
    case 18:
        return 0;
    case 19:
        if (value == 0)
            return 1;
        if (value == 1)
            return 4;
        return value == 4 ? 3 : 0;
    }
    return 0;
}

// PON_TEST: args={0|1|2|3} ret=int
PON_FUNC(0x0013DD44) s32 Louie_DifficultyValue(s32 value) {
    if (value == 0)
        return 5;
    if (value == 1)
        return 10;
    return value == 2 ? 15 : 5;
}

// PON_TEST: args={0|1|2|3} ret=int
PON_FUNC(0x0013DD6B) s32 Louie_DifficultyTextId(s32 value) {
    if (value == 0)
        return 0x2440;
    if (value == 1)
        return 0x2441;
    return 0x2440 + (value == 2) * 2;
}

// ---- flags --------------------------------------------------------------------------------
// int variable 5 = flag (value) of the flag set 0x002EFCDC.
// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000|0x40810000} stub=0x0003A4B6:{0|1|2}
PON_FUNC(0x0013DD96) void LouieHook_GetFlagCDC(LhHook* hook, LhFile* file) {
    s32 bit = *file->GetHookValue(hook->m_returnVariableId);
    s32* out = file->GetHookValue(5);
    *out = g_lhFlags_002EFCDC.IsSet(bit);
}

// Toggles the player's flag (value) of +0x94 (variable 4 is looked up but not used).
// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000} poke=0x002CF220:0x40700000 stub=0x00047DAB:{0|1|2}
PON_FUNC(0x0013DDCA) void LouieHook_TogglePlayerFlag(LhHook* hook, LhFile* file) {
    s32 bit = *file->GetHookValue(hook->m_returnVariableId);
    file->GetHookValue(4);
    g_lhPlayerFlags_002CF220->SetFlag94(bit, g_lhPlayerFlags_002CF220->IsFlag94Set(bit) ? 0 : 1);
}

// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000|0x40810000} poke=0x002CF220:0x40700000 stub=0x00047DAB:{0|1|2}
PON_FUNC(0x0013DE0C) void LouieHook_GetPlayerFlag(LhHook* hook, LhFile* file) {
    s32 bit = *file->GetHookValue(hook->m_returnVariableId);
    s32* out = file->GetHookValue(4);
    *out = g_lhPlayerFlags_002CF220->IsFlag94Set(bit) != 0;
}

// int variable 4 = flag (value) of the flag set 0x002F04D8.
// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000|0x40810000} stub=0x0003A4B6:{0|1|2}
PON_FUNC(0x0013DE44) void LouieHook_GetFlag4D8To4(LhHook* hook, LhFile* file) {
    s32 bit = *file->GetHookValue(hook->m_returnVariableId);
    s32* out = file->GetHookValue(4);
    *out = g_lhFlags_002F04D8.IsSet(bit);
}

// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000|0x40810000} stub=0x0003A4B6:{0|1|2}
PON_FUNC(0x0013DE78) void LouieHook_GetFlag4D8To2(LhHook* hook, LhFile* file) {
    s32 bit = *file->GetHookValue(hook->m_returnVariableId);
    s32* out = file->GetHookValue(2);
    *out = g_lhFlags_002F04D8.IsSet(bit);
}

// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000} poke=0x002EEC58:{0|3|19}
PON_FUNC(0x0013DEAC) void LouieHook_GetConfigType(LhHook* hook, LhFile* file) {
    *file->GetHookValue(hook->m_returnVariableId) = g_lhConfigType_002EEC58;
}

// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000}
PON_FUNC(0x0013DEC5) void LouieHook_GetTwo(LhHook* hook, LhFile* file) {
    *file->GetHookValue(hook->m_returnVariableId) = 2;
}

// Switches the language (0x002EF59C) and refreshes the Louie texts.
// PON_TEST: args={0|1|4} ret=void poke=0x002EF59C:{0|1|2} poke=0x002EFB4C:0x40600000
PON_FUNC(0x0013DEDC) void Louie_SetLanguage(s32 language) {
    if (g_lhLanguage_002EF59C == language)
        return;
    g_lh_002EF5A0 = language;
    g_lhLanguage_002EF59C = language;
    Options_Set230_000F90F7(language, 0);
    ((LhLouieManager*)g_lhLouieManager_002EFB4C)->RefreshText(1);
}

// Recreates the movie player.
// PON_TEST: ret=void poke=0x002EEBAC:{0|0x40600000}
PON_FUNC(0x0013DF0A) void LouieHook_ResetMoviePlayer() {
    if (g_lhMoviePlayer_002EEBAC != NULL) {
        MoviePlayer_Destroy_0003DEC5();
        MoviePlayer_Create_0003DE52();
    }
}

// 999: the file's texture library runs 0x000A8DF0; 1999: the empty debug hook on it.
// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000} poke=0x40800000:{999|1999|3}
PON_FUNC(0x0013DF1E) void LouieHook_MaterialsCommand(LhHook* hook, LhFile* file) {
    s32 value = *file->GetHookValue(hook->m_returnVariableId);
    if (value == 999)
        LH_FIELD(file, LhMaterialLib*, 0x1F0)->Fn_000A8DF0();
    else if (value == 1999)
        LouieHooks_DebugHook_00023ECD(LH_FIELD(file, void*, 0x1F0));
}

// Whether the current level / loadpoint is 0xB/7, 0xA/9 or 0x13/4.
// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000} poke=0x002EEC54:{0x40600000|0x40600000|0}
// PON_TEST: poke=0x40600120:{0xB|0xA|0x13|5} poke=0x40600124:{7|9|4|2}
PON_FUNC(0x0013DF5B) void LouieHook_IsSpecialLevel(LhHook* hook, LhFile* file) {
    s32* value = file->GetHookValue(hook->m_returnVariableId);
    u8* gp = g_lhGamePointers_002EEC54;
    if (gp != NULL) {
        s32 level = LH_FIELD(gp, s32, 0x120);
        if ((level == 0xB && LH_FIELD(gp, s32, 0x124) == 7) || (level == 0xA && LH_FIELD(gp, s32, 0x124) == 9) ||
            (level == 0x13 && LH_FIELD(gp, s32, 0x124) == 4)) {
            *value = 1;
            return;
        }
    }
    *value = 0;
}

// int variable 0 = flag (value) of the flag set 0x002F04D8.
// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000|0x40810000} stub=0x0003A4B6:{0|1|2}
PON_FUNC(0x0013DFB0) void LouieHook_GetFlag4D8To0(LhHook* hook, LhFile* file) {
    s32* value = file->GetHookValue(hook->m_returnVariableId);
    s32* out = file->GetHookValue(0);
    *out = g_lhFlags_002F04D8.IsSet(*value);
}

// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000} poke=0x40800000:{0|1|2}
PON_FUNC(0x0013DFE5) void LouieHook_SetFlag942(LhHook* hook, LhFile* file) {
    g_lhFlag_0030B942 = *file->GetHookValue(hook->m_returnVariableId) == 1;
}

// Takes the flag 0x0030B942 (cleared); 0 unless the Louie manager's +0x24 bit 0 is set.
// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000} poke=0x0030B940:{0|0x10000} poke=0x002EFB4C:{0|0x40600000}
// PON_TEST: poke=0x40600024:{0|1}
PON_FUNC(0x0013E001) void LouieHook_TakeFlag942(LhHook* hook, LhFile* file) {
    s32* value = file->GetHookValue(hook->m_returnVariableId);
    *value = g_lhFlag_0030B942;
    u8* manager = g_lhLouieManager_002EFB4C;
    g_lhFlag_0030B942 = 0;
    if (manager != NULL && !(manager[0x24] & 1))
        *value = 0;
}

// With no weapon in either hand, equips the inventory's selected item's slot (or the best
// ranked slot when none is selected; an item not in the inventory is deselected).
// PON_TEST: ret=void poke=0x002EEC54:0x40600000 stub=0x000B4D13:{0|0|0x40A00000} stub=0x000B4CF3:{0|0|0x40B00000}
// PON_TEST: poke=0x002CF220:0x40700000 poke=0x407000D8:0x40900000 poke=0x40900028:{0|1|1} poke=0x4090002C:{0|0x40C00000}
// PON_TEST: stub=0x0003B0E9:{0|1|2} out=0x0003B0E9:1:{1|2}
PON_FUNC(0x0013E035) void Louie_SelectWeapon() {
    LhActor* right = Actor_GetRightWeapon_000B4D13(LH_FIELD(g_lhGamePointers_002EEC54, LhActor*, 0x144));
    LhActor* left = Actor_GetLeftWeapon_000B4CF3(LH_FIELD(g_lhGamePointers_002EEC54, LhActor*, 0x144));
    if (right != NULL || left != NULL)
        return;
    LhInventory* inventory = (LhInventory*)g_lhPlayer_002CF220->m_inventory;
    if (LH_FIELD(inventory, s32, 0x28) == 0)
        return;
    LhActor* item = LH_FIELD(inventory, LhActor*, 0x2C);
    if (item == NULL) {
        Louie_EquipSlot(0, 0, inventory->BestRankedSlot(), 1);
        return;
    }
    s32 slot;
    s32 hand;
    if (inventory->Find(item, &slot, &hand))
        Louie_EquipSlot(0, 0, slot, 1);
    else
        LH_FIELD(g_lhPlayer_002CF220->m_inventory, LhActor*, 0x2C) = NULL;
}

// The text id of option `value` (0..16) of the save manager's settings into int variable 1.
// PON_TEST: args=ptr,ptr ret=void seeds=128 stub=0x001396D9:{0x40800000|0x40810000}
// PON_TEST: poke=0x40800000:{0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16|17|-1} poke=0x002EFB4C:0x40600000
// PON_TEST: poke=0x40600244:{0|1} poke=0x40600270:{0|1} poke=0x40600234:{0|1} poke=0x40600238:{0|1} poke=0x40600268:{0|1}
// PON_TEST: poke=0x4060023C:{0|1} poke=0x4060025C:{0|1} poke=0x40600274:{0|1} poke=0x40600278:{0|1} stub=0x00144DA7:{0|0x40700000}
PON_FUNC(0x0013E0C1) void LouieHook_OptionText(LhHook* hook, LhFile* file) {
    u32 option = *file->GetHookValue(hook->m_returnVariableId);
    s32* out = file->GetHookValue(1);
    u8* manager = g_lhLouieManager_002EFB4C;
    switch (option) {
    case 0:
        *out = Louie_LevelTextId(LH_FIELD(manager, s32, 0x264));
        break;
    case 1:
        *out = LH_FIELD(manager, s32, 0x244) != 0 ? 0x19D0 : 0x19D1;
        break;
    case 2:
        *out = Louie_LevelTextId(LH_FIELD(manager, s32, 0x220));
        break;
    case 3:
        *out = Louie_LevelTextId(LH_FIELD(manager, s32, 0x224));
        break;
    case 4:
        *out = Louie_LevelTextId(LH_FIELD(manager, s32, 0x22C));
        break;
    case 5:
        *out = Louie_LanguageTextId(LH_FIELD(manager, s32, 0x230));
        break;
    case 6:
        *out = Louie_LanguageTextId(g_lhLanguage_002EF59C);
        break;
    case 7:
        *out = LH_FIELD(manager, s32, 0x270) != 0 ? 0x19CE : 0x19CF;
        break;
    case 8:
        *out = 0x19CE + (LH_FIELD(manager, s32, 0x234) != 0);
        break;
    case 9:
        *out = LH_FIELD(manager, s32, 0x238) != 0 ? 0x19CE : 0x19CF;
        break;
    case 10:
        *out = LH_FIELD(manager, s32, 0x268) != 0 ? 0x19CE : 0x19CF;
        break;
    case 11:
        *out = 0x20A6 + (LH_FIELD(manager, s32, 0x23C) != 0);
        break;
    case 12: {
        s32 value = LH_FIELD(manager, s32, 0x254);
        if (((LhLouieManager*)manager)->FindFile(4, 0) != NULL)
            *out = Louie_DifficultyTextId(value);
        else
            *out = Louie_DifficultyValue(value);
        break;
    }
    case 13:
        *out = LH_FIELD(manager, s32, 0x25C) != 0 ? 0x20C3 : 0x20C4;
        break;
    case 14:
        *out = Louie_LevelTextId(LH_FIELD(manager, s32, 0x260));
        break;
    case 15:
        *out = LH_FIELD(manager, s32, 0x274) != 0 ? 0x19CE : 0x19CF;
        break;
    case 16:
        *out = LH_FIELD(manager, s32, 0x278) != 0 ? 0x20C3 : 0x20C4;
        break;
    }
}

// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000}
PON_FUNC(0x0013E228) void LouieHook_SetLanguage(LhHook* hook, LhFile* file) {
    Louie_SetLanguage(*file->GetHookValue(hook->m_returnVariableId));
}

// ---- the reticle ----------------------------------------------------------------------------
// The screen position (float variables id, id + 1: x, y as fractions of the screen) and depth
// (id + 2) of the point the player aims at: the player's aim point (+0x16C -> +0x334), or with
// the aim camera (id 1, no camera 0xB) the first solid hit of a ray from the camera; the
// camera blender gets the position too. Centred by default (0.5, 0.5, depth 0.01); the
// size arguments centre the reticle object when the Louie manager has files (+8 > 0).
// PON_TEST: args=ptr,ptr,float,float ret=void seeds=128 poke=0x002EEC54:0x40600000 poke=0x40600144:{0|0x40700000|0x40700000}
// PON_TEST: poke=0x407003E0:{0|1|0} poke=0x002EEC5C:0x40800000 poke=0x408002AC:0x40900000 poke=0x409000DC:{0|1}
// PON_TEST: stub=0x00054C97:{0|0x40A00000|0x40B00000} poke=0x40A00000:0x00284C3C poke=0x40B00000:0x00284C3C
// PON_TEST: poke=0x4070016C:0x40C00000 stub=0x00047263:{0|0x40D00000} poke=0x40D000BC:{0|1} poke=0x002EF590:0x40800000
// PON_TEST: out=0x0013D159:1:{0x43200000|0x42000000} out=0x0013D159:1@4:{0x42F00000|0x41200000} out=0x0013D159:1@8:{0x3F000000|0x3D000000}
// PON_TEST: poke=0x002EF24C:{640|720} poke=0x002EF250:{480|576} poke=0x002EFB4C:0x40E00000 poke=0x40E00008:{0|2|-1}
// PON_TEST: stub=0x000F9233:{0x40F00000|0x40F10000|0x40F20000}
PON_FUNC(0x0013E241) void LouieHook_ReticlePosition(LhHook* hook, LhFile* file, f32 width, f32 height) {
    LhActor* player = LH_FIELD(g_lhGamePointers_002EEC54, LhActor*, 0x144);
    if (player == NULL)
        return;
    f32 x = 0.5f;
    f32 y = 0.5f;
    f32 depth = 0.01f;
    if (LH_FIELD(player, s32, 0x3E0) != 0 || LH_FIELD(LH_FIELD(g_lhViewport_002EEC5C, u8*, 0x2AC), u8, 0xDC) != 0) {
        void* aim = LH_FIELD(g_lhViewport_002EEC5C, LhCamBlender*, 0x2AC)->FindCamera(0xB, 0, 0.0f);
        void* camera = LH_FIELD(g_lhViewport_002EEC5C, LhCamBlender*, 0x2AC)->FindCamera(1, 0, 0.0f);
        f32* point;
        f32 target[3];
        if (aim == NULL && camera != NULL) {
            f32 start[3];
            f32 f8;
            f32 fC;
            ((void(__thiscall*)(void*, f32*, f32*, f32*, f32*))(*(void***)camera)[7])(camera, target, start, &f8, &fC);
            f32* from = (f32*)(LH_FIELD(LH_FIELD(g_lhGamePointers_002EEC54, LhActor*, 0x144), u8*, 0x16C) + 0x334);
            target[0] = from[0];
            target[1] = from[1];
            target[2] = from[2];
            u8* hit = SX3Collide_Sweep_00047263(start, target, 0.0f, 0, 0, 0, 0, 0xF000, 0x401000, 0, 0, 0, 0);
            if (hit != NULL && (hit[0xBC] & 1)) {
                f32* p = (f32*)(hit + 0x64);
                if (p != NULL) {
                    target[0] = p[0];
                    target[1] = p[1];
                    target[2] = p[2];
                }
            }
            point = target;
        } else {
            point = (f32*)(LH_FIELD(LH_FIELD(g_lhGamePointers_002EEC54, LhActor*, 0x144), u8*, 0x16C) + 0x334);
        }
        f32 in[4];
        f32 out[4];
        in[0] = point[0];
        in[1] = point[1];
        in[2] = point[2];
        in[3] = 1.0f;
        Louie_ProjectToScreen(in, out);
        x = out[0] / (f32)g_lhScreenWidth_002EF24C;
        LH_FIELD(LH_FIELD(g_lhViewport_002EEC5C, u8*, 0x2AC), f32, 0xD4) = x;
        y = out[1] / (f32)g_lhScreenHeight_002EF250;
        LH_FIELD(LH_FIELD(g_lhViewport_002EEC5C, u8*, 0x2AC), f32, 0xD8) = y;
        void* lockOn = LH_FIELD(g_lhMainViewport_002EF590, LhCamBlender*, 0x2AC)->FindCamera(0xC, 0, 1.0f);
        if (lockOn != NULL)
            depth = out[2] - 0.05f;
        else
            depth = out[2] - 0.01f;
    }
    if (LH_FIELD(g_lhLouieManager_002EFB4C, s32, 8) > 0) {
        x = x - height * 0.5f;
        y = y - width * 0.5f;
    }
    LhFloatList* floats = &LH_FIELD(file, LhFloatList, 0x1BC);
    LH_FIELD(floats->GetAt(hook->m_returnVariableId), f32, 4) = x;
    LH_FIELD(floats->GetAt(hook->m_returnVariableId + 1), f32, 4) = y;
    LH_FIELD(floats->GetAt(hook->m_returnVariableId + 2), f32, 4) = depth;
}

// ---- weapon status ------------------------------------------------------------------------
// int variable `id` = the Louie manager's file count (+8).
// PON_TEST: args=ptr,ptr ret=void stub=0x000F9233:{0x40800000} poke=0x002EFB4C:0x40600000
PON_FUNC(0x0013E4F3) void LouieHook_GetFileCount(LhHook* hook, LhFile* file) {
    LH_FIELD(LH_FIELD(file, LhFloatList, 0x17C).GetAt(hook->m_returnVariableId), s32, 4) = LH_FIELD(g_lhLouieManager_002EFB4C, s32, 8);
}

// The status of the right-hand weapon of inventory slot `slot`: -1 none (or no weapon record),
// 1 present, 2 present and the file's +0x200 bit 1 set.
// PON_TEST: args=ptr,ptr,{0|1|2} ret=void stub=0x000F9233:{0x40800000} poke=0x002EEC54:0x40600000 poke=0x002CF220:0x40700000
// PON_TEST: poke=0x407000D8:0x40900000 stub=0x0003B089:{0|0x40A00000} poke=0x40A0043C:{0|1} poke=0x40100300:{0|2|1}
PON_FUNC(0x0013E516) void LouieHook_WeaponStatus(LhHook* hook, LhFile* file, s32 slot) {
    LhActor* item = ((LhInventory*)g_lhPlayer_002CF220->m_inventory)
                        ->GetItem(LH_FIELD(g_lhGamePointers_002EEC54, LhActor*, 0x144), slot, 1);
    s32 status = -1;
    if (item != NULL && LH_FIELD(item, void*, 0x43C) != NULL) {
        status = 1;
        if (LH_FIELD(file, u8, 0x200) & 2)
            status = 2;
    }
    LH_FIELD(LH_FIELD(file, LhFloatList, 0x17C).GetAt(hook->m_returnVariableId), s32, 4) = status;
}

// Hooks 0x15 / 0x16 / 0x18: the status of slot 1 / 0 / 2 (message "Bad hook ID %d sent to
// LouieHooksGetWeaponStatus" otherwise).
// PON_TEST: args=ptr,ptr ret=void poke=0x40000104:{0x15|0x16|0x17|0x18|0x19}
PON_FUNC(0x0013E572) void LouieHooksGetWeaponStatus(LhHook* hook, LhFile* file) {
    s32 slot;
    switch (LH_FIELD(hook, s32, 4)) {
    case 0x15:
        slot = 1;
        break;
    case 0x16:
        slot = 0;
        break;
    case 0x18:
        slot = 2;
        break;
    default:
        RimTrace("Bad hook ID %d sent to LouieHooksGetWeaponStatus\n", LH_FIELD(hook, s32, 4));
        return;
    }
    LouieHook_WeaponStatus(hook, file, slot);
}

// ---- settings -----------------------------------------------------------------------------
// Applies setting `index` (0..16) of `settings` (NULL: the save manager's current settings at
// Louie manager +0x1F0) to the game: volumes, language, subtitles, rumble, controller layout...
// LoadSaveManager.cpp calls it for every index.
// PON_TEST: args={0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16|17},{0|0x40100100} ret=void seeds=256
// PON_TEST: poke=0x002EFB4C:0x40600000 poke=0x002EF290:{0|0x7C100000} poke=0x002EA6D8:0x40700000
// PON_TEST: poke=0x406001F0:{0|5|100} poke=0x40100100:{0|5|100} poke=0x40600230:{0|5|100} poke=0x40100130:{0|5|100}
// PON_TEST: poke=0x40600244:{0|1} poke=0x40100154:{0|1} poke=0x40600264:{0|7} poke=0x40100174:{0|7} poke=0x40600270:{0|1}
// PON_TEST: poke=0x40100180:{0|1} poke=0x40600268:{0|1} poke=0x40100178:{0|1} poke=0x4060023C:{0|3} poke=0x4010014C:{0|3}
// PON_TEST: poke=0x40600254:{0|2} poke=0x40100164:{0|2} poke=0x40600274:{0|1} poke=0x40100184:{0|1}
// PON_TEST: poke=0x40600278:{0|1} poke=0x40100188:{0|1} poke=0x002D5EE8:{-1|1|2} poke=0x002EF59C:{1|2}
// PON_TEST: poke=0x00310188:0x40800000 stub=0x0008213E:{0|3} stub=0x000820F9:{0|1}
PON_FUNC(0x0013E5AD) void Louie_ApplySetting(s32 index, u8* settings) {
    u8* manager = g_lhLouieManager_002EFB4C;
    u8* s = settings != NULL ? settings : manager + 0x1F0;
    switch ((u32)index) {
    case 0:
        g_lhSetting_002EF5CC = (f32)LH_FIELD(s, s32, 0x74) * 0.02f;
        break;
    case 1:
        g_lhSetting_002EF5A4 = LH_FIELD(s, s32, 0x54) == 0;
        if (g_lhSettingCallback_002EF290 != NULL)
            g_lhSettingCallback_002EF290(1);
        break;
    case 2:
        g_lhVolume_002EF5BC = (f32)LH_FIELD(s, s32, 0x30);
        NP3_EnsureSoundEngine_00022E10();
        g_lhSoundEngine_002EA6D8->SetVolume(1, g_lhVolume_002EF5BC * 0.01f);
        break;
    case 3: {
        g_lhVolume_002EF5B8 = (f32)LH_FIELD(s, s32, 0x34);
        NP3_EnsureSoundEngine_00022E10();
        f32 volume = g_lhVolume_002EF5B8 * 0.01f;
        LhSoundEngine* engine = g_lhSoundEngine_002EA6D8;
        engine->SetVolume(0, volume);
        engine->SetVolume(5, volume);
        engine->SetVolume(2, volume);
        engine->SetVolume(3, volume);
        engine->SetVolume(6, volume);
        break;
    }
    case 4:
        g_lhVolume_002EF5C0 = (f32)LH_FIELD(s, s32, 0x3C);
        NP3_EnsureSoundEngine_00022E10();
        g_lhSoundEngine_002EA6D8->SetVolume(4, g_lhVolume_002EF5C0 * 0.01f);
        break;
    case 5:
        break;
    case 6: {
        s32 language = g_lhPendingLanguage_002D5EE8;
        if (language == -1)
            break;
        if (g_lhLanguage_002EF59C != language) {
            Options_SetLanguage_000F9127(language, 1);
            ((LhLouieManager*)g_lhLouieManager_002EFB4C)->RefreshText(1);
        }
        g_lhPendingLanguage_002D5EE8 = -1;
        break;
    }
    case 7: {
        u8 on = LH_FIELD(s, s32, 0x80) != 0;
        g_lhSubtitles_002EF5A8 = on;
        if (!on && settings == NULL)
            ((LhLouieManager*)manager)->ResetSubtitles();
        break;
    }
    case 8:
        g_lhSetting_002EF5AC = LH_FIELD(s, s32, 0x44);
        break;
    case 9:
        g_lhSetting_002EF5B0 = LH_FIELD(s, s32, 0x48);
        break;
    case 10: {
        g_lhRumbleChanged_0030B941 = 0;
        u8 on = LH_FIELD(s, s32, 0x78) != 0;
        g_lhRumble_002EF5B4 = on;
        g_lhPad_00310188->SetRumbleEnabled(on);
        break;
    }
    case 11: {
        s32 value = LH_FIELD(s, s32, 0x4C);
        if (ControllerSettings_GetCameraReset_0008213E() != value) {
            ControllerSettings_SetCameraReset_00082117(value);
            if (settings == NULL)
                ((LhLouieManager*)g_lhLouieManager_002EFB4C)->UpdateControllerConfig();
        }
        break;
    }
    case 12:
        if (ControllerSettings_IsNotCurrent_000820F9(LH_FIELD(s, s32, 0x64)))
            ControllerSettings_Set_00082091(LH_FIELD(s, s32, 0x64));
        g_lhSetting_002EF5D4 = LH_FIELD(s, s32, 0x64);
        break;
    case 13:
        g_lhSetting_002EF5E0 = LH_FIELD(s, s32, 0x6C) != 0;
        break;
    case 14:
        g_lhSetting_002EF5E4 = (f32)LH_FIELD(s, s32, 0x70) * 0.02f;
        break;
    case 15:
        NP3_EnsureSoundEngine_00022E10();
        g_lhSoundEngine_002EA6D8->Fn_000CC396(LH_FIELD(s, s32, 0x84) != 0);
        break;
    case 16:
        g_lhSetting_002EF5E1 = LH_FIELD(s, s32, 0x88) != 0;
        break;
    }
}

// Plays the menu sound 0x3D03 at `volume`.
// PON_TEST: args=float ret=void poke=0x002EA6D8:0x40700000 stub=0x000CB7B3:{0|1|2} out=0x000CB7B3:5:{3|7}
PON_FUNC(0x0013E87C) void Louie_PlayMenuSound(f32 volume) {
    NP3_EnsureSoundEngine_00022E10();
    LhSoundEngine* engine = g_lhSoundEngine_002EA6D8;
    s32 handle = -1;
    if (engine->Play_000CB7B3(0x3D03, 1, 0, 0, 0, &handle) == 1)
        engine->Fn_000CADE2(handle, 1, volume);
}

// ---- cycling options ------------------------------------------------------------------------
// Steps option `value` (0..16) of the save manager's settings up (`up`) or down and puts the
// new value's text id into int variable 1: volumes in steps of 10 (a click sound unless the
// old volume was above 90 / below 10), language and subtitle language through the
// configuration mappings, flags toggled, difficulty 0..2 wrapping. Toggling rumble on gives a
// short rumble.
__forceinline void LouieCycleOption(LhHook* hook, LhFile* file, BOOL up) {
    s32 option = *file->GetHookValue(hook->m_returnVariableId);
    s32* out = file->GetHookValue(1);
    u8* m = g_lhLouieManager_002EFB4C;
    s32 step = up ? 10 : -10;
    switch ((u32)option) {
    case 0:
        *out = Louie_LevelTextId(Options_Set264_000F908F(LH_FIELD(m, s32, 0x264) + step, 1));
        break;
    case 1: {
        u8 on = LH_FIELD(m, s32, 0x244) != 0;
        Options_SetFlag244_000F8A14(on == 0, 1);
        *out = 0x19D0 + (on != 0);
        break;
    }
    case 2:
    case 3:
    case 4: {
        s32* volume = option == 2 ? &LH_FIELD(m, s32, 0x220) : option == 3 ? &LH_FIELD(m, s32, 0x224) : &LH_FIELD(m, s32, 0x22C);
        s32 old = *volume;
        f32 oldf = (f32)old;
        s32 result = option == 2   ? Options_SetVolume220_000F8FF4(old + step, 1)
                     : option == 3 ? Options_SetVolume224_000F9027(old + step, 1)
                                   : Options_SetVolume22C_000F90C4(old + step, 1);
        if (up ? !(90.0f < oldf) : !(oldf < 10.0f))
            Louie_PlayMenuSound((f32)*volume * 0.01f);
        *out = Louie_LevelTextId(result);
        break;
    }
    case 5: {
        s32 value = up ? Louie_ConfigMapB(LH_FIELD(m, s32, 0x230)) : Louie_ConfigMapA(LH_FIELD(m, s32, 0x230));
        Options_Set230_000F90F7(value, 1);
        *out = Louie_LanguageTextId(value);
        break;
    }
    case 6: {
        s32 language = g_lhPendingLanguage_002D5EE8 == -1 ? g_lhLanguage_002EF59C : g_lhPendingLanguage_002D5EE8;
        s32 value = up ? Louie_ConfigMapB(language) : Louie_ConfigMapA(language);
        Options_Set2D5EE8_000F9150(value, 1);
        *out = Louie_LanguageTextId(value);
        break;
    }
    case 7: {
        u8 on = LH_FIELD(m, s32, 0x270) != 0;
        Options_SetFlag270_000F8A3E(on == 0, 1);
        *out = 0x19CE + (on != 0);
        break;
    }
    case 8: {
        u8 on = LH_FIELD(m, s32, 0x234) != 0;
        Options_SetFlag234_000F8A68(on == 0, 0);
        *out = on != 0 ? 0x19CE : 0x19CF;
        break;
    }
    case 9: {
        u8 on = LH_FIELD(m, s32, 0x238) != 0;
        Options_SetFlag238_000F8A92(on == 0, 0);
        *out = 0x19CE + (on != 0);
        break;
    }
    case 10: {
        u8 on = LH_FIELD(m, s32, 0x268) != 0;
        Options_SetFlag268_000F89EA(on == 0, 0);
        *out = 0x19CE + (on != 0);
        if (!on) {
            g_lhPad_00310188->SetRumbleEnabled(1);
            g_lhRumbleChanged_0030B941 = 1;
            Pad1_Rumble_0003A682(4, 0.0f, 5, 0, 1);
        }
        break;
    }
    case 11: {
        u8 on = LH_FIELD(m, s32, 0x23C) != 0;
        Options_SetFlag23C_000F8ABC(on == 0, 0);
        *out = on != 0 ? 0x20A6 : 0x20A7;
        break;
    }
    case 12: {
        s32* difficulty = &LH_FIELD(m, s32, 0x254);
        s32 value;
        if (up) {
            value = *difficulty + 1;
            if (value > 2)
                value = 0;
        } else {
            value = *difficulty - 1;
            if (value < 0)
                value = 2;
        }
        *difficulty = value;
        if (((LhLouieManager*)g_lhLouieManager_002EFB4C)->FindFile(4, 0) != NULL)
            *out = Louie_DifficultyTextId(value);
        else
            *out = Louie_DifficultyValue(value);
        break;
    }
    case 13:
    case 16: {
        s32* flag = option == 13 ? &LH_FIELD(m, s32, 0x25C) : &LH_FIELD(m, s32, 0x278);
        u8 on = *flag != 0;
        *flag = on == 0;
        *out = 0x20C3 + (on != 0);
        break;
    }
    case 14:
        *out = Louie_LevelTextId(Options_Set260_000F905A(LH_FIELD(m, s32, 0x260) + step, 1));
        break;
    case 15: {
        s32* flag = &LH_FIELD(m, s32, 0x274);
        u8 on = *flag != 0;
        s32 handle = -1;
        NP3_EnsureSoundEngine_00022E10();
        g_lhSoundEngine_002EA6D8->Play_000CB7B3(0x3D03, 1, 0, 0, 0, &handle);
        *flag = on == 0;
        *out = 0x19CE + (on != 0);
        break;
    }
    }
}

// PON_FIXTURE options: seeds=256 poke=0x40800000:{0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16|17|-1} poke=0x002EFB4C:0x40600000
// PON_FIXTURE options: stub=0x001396D9:{0x40800000|0x40810000} poke=0x40600220:{0|5|90|100} poke=0x40600224:{10|95}
// PON_FIXTURE options: poke=0x4060022C:{0|9|91} poke=0x40600244:{0|1} poke=0x40600270:{0|1} poke=0x40600234:{0|1}
// PON_FIXTURE options: poke=0x40600238:{0|1} poke=0x40600268:{0|1} poke=0x4060023C:{0|1} poke=0x40600254:{0|1|2}
// PON_FIXTURE options: poke=0x4060025C:{0|1} poke=0x40600274:{0|1} poke=0x40600278:{0|1} poke=0x002D5EE8:{-1|3}
// PON_FIXTURE options: poke=0x00310188:0x40900000 poke=0x002EA6D8:0x40A00000 stub=0x00144DA7:{0|0x40B00000}
// PON_TEST: args=ptr,ptr ret=void use=options
PON_FUNC(0x0013E8C1) void LouieHook_NextOption(LhHook* hook, LhFile* file) {
    LouieCycleOption(hook, file, TRUE);
}

// PON_TEST: args=ptr,ptr ret=void use=options
PON_FUNC(0x0013EC0E) void LouieHook_PrevOption(LhHook* hook, LhFile* file) {
    LouieCycleOption(hook, file, FALSE);
}

// 999 saves the options (CLoadSaveManager::SaveOptions), anything else applies that setting.
// PON_TEST: args=ptr,ptr ret=void stub=0x001396D9:{0x40800000} poke=0x40800000:{999|3} poke=0x002EFB4C:0x40600000
PON_FUNC(0x0013EF59) void LouieHook_SaveOptions(LhHook* hook, LhFile* file) {
    s32 value = *file->GetHookValue(hook->m_returnVariableId);
    if (value == 999)
        ((LhLoadSave*)(g_lhLouieManager_002EFB4C + 0x20))->SaveOptions(hook, file);
    else
        Louie_ApplySetting(value, NULL);
}
