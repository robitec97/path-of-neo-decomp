// SX2Game.cpp - the game layer: engine and level start-up, level load and
// unload, the per-frame loop (SX2GameMain), the save-game records of the level
// transitions and the sector/portal visibility walk (0x0003F9F6-0x0004648C,
// between the "rpginterface" code and SXAlloc). See SX2Game.h for what is
// known and what is hypothesis.
#include "SX2Game.h"

#include <xbox/xapi.h>

#include "Matrix/Shared/RIM/RimTypes.h"
#include "Matrix/Shared/RIM/gameRimDialogLoader.h"
#include "Matrix/Shared/Rendering/SX3WeatherSystem.h"
#include "unknown/RimTrace.h"
#include "unknown/SXAlloc.h"

#define SX2GAME_FILE "Z:\\M3\\Code\\Matrix\\Shared\\General\\SX2Game.cpp"

extern "C" char* strcat(char* dst, const char* src);
extern "C" int _stricmp(const char* a, const char* b);
extern "C" unsigned int strlen(const char* s);
extern "C" void* memset(void* dst, int value, unsigned int size);
extern "C" void* memcpy(void* dst, const void* src, unsigned int size);

// ---- XAPI --------------------------------------------------------------------------------
// XGetVideoStandard (ExQueryNonVolatileSetting 0x103, XC_FACTORY_AV_REGION) and
// XGetVideoFlags (setting 8); addresses in config/symbols.d/SX2Game.tsv.
extern "C" DWORD __stdcall XGetVideoStandard(void);
extern "C" DWORD __stdcall XGetVideoFlags(void);
#define XC_VIDEO_STANDARD_PAL_I 3
#define XC_VIDEO_FLAGS_HDTV_480p 0x08
#define XC_VIDEO_FLAGS_PAL_60Hz 0x40

// ---- file system (SF_FileSystem) -----------------------------------------------------------
// Messages "GetFileSize Error: file not found in wad: %s" and "Incbin() from
// wadfile failed: %s" name the last two; `inWad` looks the file up in the wad first.
bool File_Exists_00157291(const char* name, bool inWad);
u32 File_GetSize_001572E0(const char* name, bool inWad);
void* File_Incbin_001576CD(const char* name, bool inWad, bool a3);
PON_REF(0x00157291, &File_Exists_00157291);
PON_REF(0x001572E0, &File_GetSize_001572E0);
PON_REF(0x001576CD, &File_Incbin_001576CD);

// ---- globals of other modules ---------------------------------------------------------------
extern CRim* g_nimRim_0030F780;       // the script that turned NIM mode on (0x0011B8AC copies g_currentRim)
PON_REF(0x0030F780, &g_nimRim_0030F780);

// The Louie user interface ("FREE LOUIE"; 0x654 bytes, constructed by 0x00145737).
class Louie_002EFB4C;
class LouieItem_00144DA7 {
public:
    void Show_00139A0F(s32 a, s32 b);                 // 0x00139A0F
};
class LouieWidget;
class Louie_002EFB4C {
public:
    LouieItem_00144DA7* FindItem_00144DA7(s32 type, s32 sub);   // 0x00144DA7: item with +0x208/+0x20C equal
    Louie_002EFB4C();                                           // 0x00145737
    LouieWidget* Create_00145551(s32 type, s32 a2);             // 0x00145551
    void Save_00144831(void* data, u32 size);                   // 0x00144831
    void Update_00145C5D();                                     // 0x00145C5D
    void Fn_00145CF6();                                         // 0x00145CF6
    void Free_00144D3C();                                       // 0x00144D3C: "FREE LOUIE"
    void Fn_00144DD7();                                         // 0x00144DD7
    u8 m_000[0x0C];
    void* m_0C;
    u8 m_010[0x5F4 - 0x10];
    bool m_5F4;                                       // 0x5F4: the level's widgets exist
    u8 m_5F5[0x654 - 0x5F5];
};
PON_SIZE(Louie_002EFB4C, 0x654);
PON_REF(0x00144DA7, &Louie_002EFB4C::FindItem_00144DA7);
PON_REF(0x00145551, &Louie_002EFB4C::Create_00145551);
PON_REF(0x00145C5D, &Louie_002EFB4C::Update_00145C5D);
PON_REF(0x00145CF6, &Louie_002EFB4C::Fn_00145CF6);
PON_REF(0x00144D3C, &Louie_002EFB4C::Free_00144D3C);
PON_REF(0x00144DD7, &Louie_002EFB4C::Fn_00144DD7);
PON_REF(0x00139A0F, &LouieItem_00144DA7::Show_00139A0F);
extern Louie_002EFB4C* g_louie_002EFB4C;
PON_REF(0x002EFB4C, &g_louie_002EFB4C);

// The current viewport (SXViewport in SXCamera.h).
extern SX2Viewport* g_vp_002EEC5C;
PON_REF(0x002EEC5C, &g_vp_002EEC5C);

// ---- globals around the platform interface ---------------------------------------------------
extern u8 g_skipLevelLoad_002EEC50;   // set while the level is entered without InitLevel/LoadLevel
extern s32 g_2EEC60;
extern s32 g_flag_002EEC64;           // 1 after SX2FirstTimeEngine (hypothesis: streaming via the resource manager)
extern s32 g_hintTimer_002EEC70;
PON_REF(0x002EEC50, &g_skipLevelLoad_002EEC50);
PON_REF(0x002EEC60, &g_2EEC60);
PON_REF(0x002EEC64, &g_flag_002EEC64);
PON_REF(0x002EEC70, &g_hintTimer_002EEC70);
extern s32 g_fixedStep_002EEC9C;      // selects the 30/60 fps targets (hypothesis)
extern f32 g_frameTime_002EECA4;      // seconds per frame of the target rate (hypothesis)
extern f32 g_targetFps_002EECB4;
extern f32 g_fps_002EECCC;            // measured frame rate (hypothesis)
extern u32 g_platformFlags_002EED30;  // bit 0: paused (0x00043F2D/0x00043F53), 0x20 level flag
PON_REF(0x002EEC9C, &g_fixedStep_002EEC9C);
PON_REF(0x002EECA4, &g_frameTime_002EECA4);
PON_REF(0x002EECB4, &g_targetFps_002EECB4);
PON_REF(0x002EECCC, &g_fps_002EECCC);
PON_REF(0x002EED30, &g_platformFlags_002EED30);

// Data tables loaded from common\misc (pointer and record count).
extern void* g_moodSheet_002F3A08;
extern u32 g_moodSheetCount_002F3A0C;
extern void* g_difficultySettings_002F3A10;
extern void* g_fightStrat_002F3A18;
extern u32 g_fightStratCount_002F3A1C;
extern void* g_fightStyles_002F3A20;
extern u32 g_fightStylesCount_002F3A24;
PON_REF(0x002F3A08, &g_moodSheet_002F3A08);
PON_REF(0x002F3A0C, &g_moodSheetCount_002F3A0C);
PON_REF(0x002F3A10, &g_difficultySettings_002F3A10);
PON_REF(0x002F3A18, &g_fightStrat_002F3A18);
PON_REF(0x002F3A1C, &g_fightStratCount_002F3A1C);
PON_REF(0x002F3A20, &g_fightStyles_002F3A20);
PON_REF(0x002F3A24, &g_fightStylesCount_002F3A24);

// Record of common\misc\GrenadeStats6.bin (0x90 bytes) and WeaponStats16.bin
// (0xF4 bytes); WeaponStats.h has the other fields.
struct SX2GrenadeStats {
    u8 m_00[0x58];
    s32 m_58;           // 0 -> 4, otherwise 5 after loading
    u8 m_5C[0x90 - 0x5C];
};
PON_SIZE(SX2GrenadeStats, 0x90);
struct SX2WeaponStats {
    u8 m_00[0xE4];
    s32 m_E4;           // 0 -> 4, otherwise 5 after loading
    u8 m_E8[0xF4 - 0xE8];
};
PON_SIZE(SX2WeaponStats, 0xF4);

extern void* g_bodyImpactEffects_002EB6C0;
extern void* g_bodyImpactSounds_0030BF78;
extern u32 g_bodyImpactSoundsCount_0030BF7C;
extern void* g_bulletGoo_002EB718;
extern void* g_bulletOnBodyEffects_002EB724;
extern u32 g_bulletOnBodyEffectsCount_002EB728;
extern void* g_bulletOnBodySounds_003069D8;
extern u32 g_bulletOnBodySoundsCount_003069DC;
extern void* g_bulletParticles_002EB71C;
extern void* g_bulletSounds_002EB720;
extern u32 g_clothSoundsCount_002EB6B8;
extern void* g_clothSounds_002EB6BC;
extern void* g_critterSounds_00309FF8;
extern u32 g_critterSoundsCount_00309FFC;
extern void* g_doorSounds_0030AB94;
extern u32 g_doorSoundsCount_0030AB98;
extern void* g_fmvSounds_002EEBA4;
extern u32 g_fmvSoundsCount_002EEBA8;
extern void* g_footstepParticles_002EB6B0;
extern void* g_footstepSounds_002EB6B4;
extern SX2GrenadeStats* g_grenadeStats_002EB710;
extern void* g_imsProjects_0030AC30;
extern u32 g_imsProjectsCount_0030AC34;
extern u32 g_mixManLevelConfigsCount_0030ACAC;
extern void* g_mixManLevelConfigs_0030ACB0;
extern void* g_objectImpactSounds_0030BF68;
extern u32 g_objectImpactSoundsCount_0030BF6C;
extern void* g_pickupSounds_003069E0;
extern u32 g_pickupSoundsCount_003069E4;
extern u32 g_reactDelayTimesCount_002FBE28;
extern void* g_reactDelayTimes_002FBE2C;
extern void* g_shellImpactSounds_0030BF70;
extern u32 g_shellImpactSoundsCount_0030BF74;
extern void* g_weaponSounds_003069D0;
extern u32 g_weaponSoundsCount_003069D4;
extern SX2WeaponStats* g_weaponStats_002EB714;
PON_REF(0x002EB6C0, &g_bodyImpactEffects_002EB6C0);
PON_REF(0x0030BF78, &g_bodyImpactSounds_0030BF78);
PON_REF(0x0030BF7C, &g_bodyImpactSoundsCount_0030BF7C);
PON_REF(0x002EB718, &g_bulletGoo_002EB718);
PON_REF(0x002EB724, &g_bulletOnBodyEffects_002EB724);
PON_REF(0x002EB728, &g_bulletOnBodyEffectsCount_002EB728);
PON_REF(0x003069D8, &g_bulletOnBodySounds_003069D8);
PON_REF(0x003069DC, &g_bulletOnBodySoundsCount_003069DC);
PON_REF(0x002EB71C, &g_bulletParticles_002EB71C);
PON_REF(0x002EB720, &g_bulletSounds_002EB720);
PON_REF(0x002EB6B8, &g_clothSoundsCount_002EB6B8);
PON_REF(0x002EB6BC, &g_clothSounds_002EB6BC);
PON_REF(0x00309FF8, &g_critterSounds_00309FF8);
PON_REF(0x00309FFC, &g_critterSoundsCount_00309FFC);
PON_REF(0x0030AB94, &g_doorSounds_0030AB94);
PON_REF(0x0030AB98, &g_doorSoundsCount_0030AB98);
PON_REF(0x002EEBA4, &g_fmvSounds_002EEBA4);
PON_REF(0x002EEBA8, &g_fmvSoundsCount_002EEBA8);
PON_REF(0x002EB6B0, &g_footstepParticles_002EB6B0);
PON_REF(0x002EB6B4, &g_footstepSounds_002EB6B4);
PON_REF(0x002EB710, &g_grenadeStats_002EB710);
PON_REF(0x0030AC30, &g_imsProjects_0030AC30);
PON_REF(0x0030AC34, &g_imsProjectsCount_0030AC34);
PON_REF(0x0030ACAC, &g_mixManLevelConfigsCount_0030ACAC);
PON_REF(0x0030ACB0, &g_mixManLevelConfigs_0030ACB0);
PON_REF(0x0030BF68, &g_objectImpactSounds_0030BF68);
PON_REF(0x0030BF6C, &g_objectImpactSoundsCount_0030BF6C);
PON_REF(0x003069E0, &g_pickupSounds_003069E0);
PON_REF(0x003069E4, &g_pickupSoundsCount_003069E4);
PON_REF(0x002FBE28, &g_reactDelayTimesCount_002FBE28);
PON_REF(0x002FBE2C, &g_reactDelayTimes_002FBE2C);
PON_REF(0x0030BF70, &g_shellImpactSounds_0030BF70);
PON_REF(0x0030BF74, &g_shellImpactSoundsCount_0030BF74);
PON_REF(0x003069D0, &g_weaponSounds_003069D0);
PON_REF(0x003069D4, &g_weaponSoundsCount_003069D4);
PON_REF(0x002EB714, &g_weaponStats_002EB714);

// Slot sizes set by SX2Game_SetSlots (8 words; meaning unknown).
extern s32 g_slots_002EB778[8];
PON_REF(0x002EB778, &g_slots_002EB778);

extern SaveGame g_saveGame;           // 0x002EFB60
PON_REF(0x002EFB60, &g_saveGame);


// ---- externals of the level life cycle -------------------------------------------------------
// SetXboxGameRegion() (own messages), the language selection and
// mgDisplayGame::LoadLoadingText() on the display object at 0x003126A8.
void SetXboxGameRegion_00156CB0();
void SetXboxLanguage_00156CF7();
PON_REF(0x00156CB0, &SetXboxGameRegion_00156CB0);
PON_REF(0x00156CF7, &SetXboxLanguage_00156CF7);
class mgDisplayGame {
public:
    void LoadLoadingText();                     // 0x00158DD3
};
PON_REF(0x00158DD3, &mgDisplayGame::LoadLoadingText);
extern mgDisplayGame* g_displayGame_003126A8;
PON_REF(0x003126A8, &g_displayGame_003126A8);

// strcpy that takes the buffer size (another file; the size is not used).
void StrCopy_000F6A10(char* dst, const char* src, s32 size);
PON_REF(0x000F6A10, &StrCopy_000F6A10);
// Level / load point description (NULL when out of range).
SX2LevelInfo* LevelInfo_000C1513(GamePointers* gp, s32 level, s32 loadpoint, s32 a4);
PON_REF(0x000C1513, &LevelInfo_000C1513);
// Index of a level / load point in the save game's level records (-1 if none).
s32 LevelLookup_0003BBE8(s32 level, s32 loadpoint, s32 a3);
PON_REF(0x0003BBE8, &LevelLookup_0003BBE8);

// The resource manager ("FREEING RESOURCE MANAGER!"; another file names it
// LevelState_0030FDE8).
class SX2ResourceManager {
public:
    bool TryLock_0016AACE(bool mainThread);         // 0x0016AACE
    void Unlock_0016AB06(bool mainThread);          // 0x0016AB06
    void* Fn_0014F196(const char* name, s32 a2);    // 0x0014F196
    void Fn_0014A8B5(void* a);                      // 0x0014A8B5
    void Fn_0014C1A3();                             // 0x0014C1A3
    void Fn_0014ECBF();                             // 0x0014ECBF
    void Free_0014E7DD();                           // 0x0014E7DD: "FREEING RESOURCE MANAGER!"
    u8 m_00[0x38];
    bool m_38;
    bool m_39;
    bool m_3A;
    bool m_3B;
};
PON_REF(0x0014F196, &SX2ResourceManager::Fn_0014F196);
PON_REF(0x0016AACE, &SX2ResourceManager::TryLock_0016AACE);
PON_REF(0x0016AB06, &SX2ResourceManager::Unlock_0016AB06);
PON_REF(0x0014A8B5, &SX2ResourceManager::Fn_0014A8B5);
PON_REF(0x0014C1A3, &SX2ResourceManager::Fn_0014C1A3);
PON_REF(0x0014ECBF, &SX2ResourceManager::Fn_0014ECBF);
PON_REF(0x0014E7DD, &SX2ResourceManager::Free_0014E7DD);
extern SX2ResourceManager* g_resourceManager_0030FDE8;
PON_REF(0x0030FDE8, &g_resourceManager_0030FDE8);

// Level loading and actor creation (other files).
void CollisionWorld_Destroy_001032DB(SXCollisionWorld* world);
SXCollisionWorld* CollisionWorld_Create_0010A5F9(SX2Level* level);
void Level_Load_000C43E0(const char* name, s32 a2, bool a3, s32 a4, bool a5, s32 a6, bool a7);
SX2GameActor* SpawnActor_000B2155(s32 type, s32 sector, Vec3* pos, s32 a4, s32 a5, s32 a6, SX2GameActor* owner,
                                  s32 a8);
void Actor_SetYaw_000ACA6C(SX2GameActor* actor, f32 yaw, bool a3, bool a4);
void Actor_Fn_000AC56D(SX2GameActor* actor, s32 a2, bool a3);
void Level_Fn_000B1FE4(SX2Level* level);
PON_REF(0x001032DB, &CollisionWorld_Destroy_001032DB);
PON_REF(0x0010A5F9, &CollisionWorld_Create_0010A5F9);
PON_REF(0x000C43E0, &Level_Load_000C43E0);
PON_REF(0x000B2155, &SpawnActor_000B2155);
PON_REF(0x000ACA6C, &Actor_SetYaw_000ACA6C);
PON_REF(0x000AC56D, &Actor_Fn_000AC56D);
PON_REF(0x000B1FE4, &Level_Fn_000B1FE4);

// The RIM runner (CRimExecute::Run is called non-virtually; config/symbols.d).
PON_REF(0x0012B90D, &CRimExecute::Register);
PON_REF(0x0012BCF9, &CRimExecute::Fn_0012BCF9);

// Pads (two; their state is copied to the previous state by 0x0003A669).
struct SX2Pad;
extern SX2Pad* g_pads_00310188[2];
PON_REF(0x00310188, &g_pads_00310188);
void Pad_SavePrevious_0003A669(SX2Pad* pad);
PON_REF(0x0003A669, &Pad_SavePrevious_0003A669);
// Camera-relative pad input of each pad (0x134 bytes, filled by 0x0008228F).
struct SX2PadInput {
    s32 m_00;
    s32 m_04;
    s32 m_08;
    u8 m_0C[0x134 - 0x0C];
};
PON_SIZE(SX2PadInput, 0x134);
extern SX2PadInput g_padInput_002EED68[4];
PON_REF(0x002EED68, &g_padInput_002EED68);
void PadInput_Update_0008228F(SX2Pad* pad, SX2PadInput* input, bool a3, f32 cameraYaw, f32 actorYaw, SX2AI* ai);
PON_REF(0x0008228F, &PadInput_Update_0008228F);
// Heading of a matrix in degrees: atan2(-m[2], m[0]) * 180 / pi, unrounded.
x87 __thiscall Mat4_Heading_000680A4(const Mat4* m);
// Turns a camera matrix into the camera's own placement (swaps the 3x3 part
// across the diagonal and negates the translation).
void __thiscall Mat4_InvertCamera_00068493(Mat4* m);
PON_REF(0x000680A4, &Mat4_Heading_000680A4);
PON_REF(0x00068493, &Mat4_InvertCamera_00068493);

extern s32 g_allModules_0030B75C;     // load every module ("all") (hypothesis)
PON_REF(0x0030B75C, &g_allModules_0030B75C);
extern s32 g_gameState_002EF238;      // SX2GameMain runs while 2
PON_REF(0x002EF238, &g_gameState_002EF238);
extern void (*g_pfn_002EFB3C)(s32 a);
PON_REF(0x002EFB3C, &g_pfn_002EFB3C);
extern s32 g_levelFrame_002EEC8C;     // frames since the level started
PON_REF(0x002EEC8C, &g_levelFrame_002EEC8C);
extern s32 g_2EF3D0;
extern s32 g_2EF3D4;
PON_REF(0x002EF3D0, &g_2EF3D0);
PON_REF(0x002EF3D4, &g_2EF3D4);
extern u8 g_progressSeen_002EEC78;
PON_REF(0x002EEC78, &g_progressSeen_002EEC78);
extern s32 g_difficulty_002EF598;     // 0-2 (hypothesis: difficulty; DifficultySettings01.bin)
PON_REF(0x002EF598, &g_difficulty_002EF598);
extern SaveGameLevelSpecific* g_levelSave_002EED60;   // "SaveGameLevelSpecific"
PON_REF(0x002EED60, &g_levelSave_002EED60);
extern s32 g_levelIndex_002EED64;     // save game level record of the current level, -1 = none
PON_REF(0x002EED64, &g_levelIndex_002EED64);
extern s32 g_saveOnLoad_002EEC90;     // InitLevel writes the save game when set
PON_REF(0x002EEC90, &g_saveOnLoad_002EEC90);
extern s32 g_frameStep_002EECBC;      // sub-step of the frame (1 = first)
PON_REF(0x002EECBC, &g_frameStep_002EECBC);
extern f32 g_refreshRate_002EECA8;
extern s32 g_halfSteps_002EECAC;
extern f32 g_frameTimeAcc_002EECB0;
extern f32 g_stepFraction_002EECB8;
extern f32 g_2EECC4;
extern f32 g_2EECC8;
PON_REF(0x002EECA8, &g_refreshRate_002EECA8);
PON_REF(0x002EECAC, &g_halfSteps_002EECAC);
PON_REF(0x002EECB0, &g_frameTimeAcc_002EECB0);
PON_REF(0x002EECB8, &g_stepFraction_002EECB8);
PON_REF(0x002EECC4, &g_2EECC4);
PON_REF(0x002EECC8, &g_2EECC8);

static inline SX2Level* Level() {
    return (SX2Level*)g_gamePointers->m_13C;
}

// ---- externals of the effects and swooshes ------------------------------------------------------
SX2RibbonDef* RibbonDef_Find_0012CEFC(s32 id);
PON_REF(0x0012CEFC, &RibbonDef_Find_0012CEFC);
// Draws `count` segments of a swoosh trail (another file).
void Swoosh_Draw_00167840(s32 count, SX2RibbonSegment* segs, Vec4* colours, Vec4* fades, SX2RibbonDef* def,
                          s32 newest);
PON_REF(0x00167840, &Swoosh_Draw_00167840);
// WeaponStats.cpp.
bool Weapon_IsGun(s32 type, BOOL withPistols);          // 0x00049856
bool Weapon_IsBullet(s32 type, BOOL withPistolBullets); // 0x00049764
PON_REF(0x00049856, &Weapon_IsGun);
PON_REF(0x00049764, &Weapon_IsBullet);
// Position of bone reference point `id` of an actor; false if it has none.
bool __thiscall Actor_GetBrp_000AF258(SX2GameActor* actor, s32 id, Vec3* out, s32 a3);
PON_REF(0x000AF258, &Actor_GetBrp_000AF258);
// 105 or 130 depending on 0x000AF095 (hypothesis: eye height, crouched or not),
// returned through a float in ST0.
x87 __thiscall Actor_EyeHeight_0002276B(SX2GameActor* actor);
PON_REF(0x0002276B, &Actor_EyeHeight_0002276B);
bool __thiscall Actor_UsesAimPoint_000AF083(SX2GameActor* actor);
PON_REF(0x000AF083, &Actor_UsesAimPoint_000AF083);
// The camera blender's sub-camera `id` (created on request).
u8* __thiscall Blender_Find_00054C97(SX2CamBlender* blender, s32 id, bool create, f32 a3);
PON_REF(0x00054C97, &Blender_Find_00054C97);

// The effect manager at 0x0030F894 (first effect of its list).
class SX2EffectManager {
public:
    SX2Effect* First_001305F3();                // 0x001305F3
};
PON_REF(0x001305F3, &SX2EffectManager::First_001305F3);
extern SX2EffectManager* g_effects_0030F894;
PON_REF(0x0030F894, &g_effects_0030F894);
PON_REF(0x00130474, &SX2Effect::SetScale_00130474);
PON_REF(0x0013051E, &SX2Effect::SetColour_0013051E);
PON_REF(0x001303F6, &SX2Effect::SetMatrix_001303F6);
PON_REF(0x00130131, &SX2Effect::SetPos_00130131);
PON_REF(0x00130511, &SX2Effect::SetSector_00130511);
PON_REF(0x0012FF28, &SX2Effect::SetPos_0012FF28);
PON_REF(0x0013054B, &SX2Effect::Stop_0013054B);
// Platform interface callback (0x00138049, see SX3Player.cpp): starts effect
// `id` at `pos`, optionally with a matrix, and stores the handle through `out`.
extern SX2Effect* (*g_pfnEffect_002EF3E0)(s32 id, const Vec3* pos, s32 a3, s32 a4, const Mat4* m, u32 flags,
                                          SX2Sector* sector, SX2Effect** out);
PON_REF(0x002EF3E0, &g_pfnEffect_002EF3E0);
// The viewport list (first viewport; SX2GameMain makes it current).
extern SX2Viewport* g_viewports_002EF590;
PON_REF(0x002EF590, &g_viewports_002EF590);

// ---- externals of the frame loop -------------------------------------------------------------
// Pad::IsPressed(button) (0x0003A84C).
bool __thiscall Pad_IsPressed_0003A84C(SX2Pad* pad, s32 button);
PON_REF(0x0003A84C, &Pad_IsPressed_0003A84C);
extern s32 g_cutscene_0030ABAC;       // pausing needs viewport camera flag 2 while set (hypothesis: cutscene)
PON_REF(0x0030ABAC, &g_cutscene_0030ABAC);
extern u8 g_pausePending_0031017D;
PON_REF(0x0031017D, &g_pausePending_0031017D);
extern s32 g_screenHeight_002EF250;
PON_REF(0x002EF250, &g_screenHeight_002EF250);
void Fn_0015E20E();
PON_REF(0x0015E20E, &Fn_0015E20E);
// SXCamera.cpp (declared there with SXViewport).
void Viewport_SetFov_0004BCA5(f32 vfov, SX2Viewport* vp, f32 aspect);
void Viewport_UpdateFrustum_0004BE58(SX2Viewport* vp);
void Viewport_BuildProjection_0004BBE2(Mat4* out, f32 width, f32 height, f32 focal, f32 farZ, f32 aspect);
void Viewport_RectPlanes_0004C506(SX2Viewport* vp, const f32* rect, Plane* out, f32 aspect);
PON_REF(0x0004BCA5, &Viewport_SetFov_0004BCA5);
PON_REF(0x0004BE58, &Viewport_UpdateFrustum_0004BE58);
PON_REF(0x0004BBE2, &Viewport_BuildProjection_0004BBE2);
PON_REF(0x0004C506, &Viewport_RectPlanes_0004C506);
PON_REF(0x00045ECE, &Vis_FindSector);
PON_REF(0x00045DB0, &Vis_MarkSectors);
extern f32 g_safeScaleX_002EF260;
extern f32 g_aspect_002EF270;
PON_REF(0x002EF260, &g_safeScaleX_002EF260);
PON_REF(0x002EF270, &g_aspect_002EF270);

// ---- externals of the per-frame helpers ---------------------------------------------------------
// Runs a phase of the actors' step (first argument: before or after physics, hypothesis).
void Actors_Step_000B4989(bool pre, s32 firstStep, s32 lastStep);
PON_REF(0x000B4989, &Actors_Step_000B4989);
// A Louie widget: slot 4 activates it (hypothesis).
class LouieWidget {
public:
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void Activate();
};
class LouieObject_000F62DE {
public:
    s32 Fn_000F62DE(s32 a);                     // 0x000F62DE
};
PON_REF(0x000F62DE, &LouieObject_000F62DE::Fn_000F62DE);
LouieObject_000F62DE* Louie_GetObject_00144A1D();   // Louie +0x10 (NULL without Louie)
PON_REF(0x00144A1D, &Louie_GetObject_00144A1D);
extern s32 g_2EEC84;
PON_REF(0x002EEC84, &g_2EEC84);
extern u8 g_paused_002EEC95;          // set while the game is paused (SX2Game_SetPaused)
PON_REF(0x002EEC95, &g_paused_002EEC95);
void Actor_Fn_00089D66(SX2GameActor* actor, s32 a2);
PON_REF(0x00089D66, &Actor_Fn_00089D66);

// ---- externals of the level transitions -----------------------------------------------------------
// The empty function (identical-code folding) behind compiled-out debug calls;
// here it is called with an object and its debug name.
void DebugSetName_00023ECD(void* object, const char* name);
PON_REF(0x00023ECD, &DebugSetName_00023ECD);
// The command executors as this file creates them (0x4C bytes each; classes
// from RTTI, constructors in the RIM module, config/symbols.d).
#define SX2_RIM_EXECUTOR(Name)  \
    class Name {                \
    public:                     \
        Name();                 \
        u8 m_00[0x4C];          \
    };
SX2_RIM_EXECUTOR(CGameRimExeGlobal)
SX2_RIM_EXECUTOR(CGameRimExeBgObj)
SX2_RIM_EXECUTOR(CGameRimExeGroup)
SX2_RIM_EXECUTOR(CGameRimExeSound)
SX2_RIM_EXECUTOR(CGameRimExeAI)
SX2_RIM_EXECUTOR(CGameRimExeParticle)
SX2_RIM_EXECUTOR(CGameRimExeSpacewarp)
SX2_RIM_EXECUTOR(CGameRimExeRim)
SX2_RIM_EXECUTOR(CGameRimExeCamera)
SX2_RIM_EXECUTOR(CGameRimExeLight)
SX2_RIM_EXECUTOR(CGameRimExeTrigger)
SX2_RIM_EXECUTOR(CGameRimExePathNode)
#undef SX2_RIM_EXECUTOR
void Fn_0011A571(bool a, bool b);
PON_REF(0x0011A571, &Fn_0011A571);
extern s32 g_nextLevel_002EED4C;      // level being loaded next (hypothesis; with 0x002EED50 its load point)
PON_REF(0x002EED4C, &g_nextLevel_002EED4C);
// Flags_0003A3E1 method (another file): ORs a flag set passed by value into this one.
void __thiscall Flags_Merge_0003A515(Flags_0003A3E1* self, Flags_0003A3E1 other);
PON_REF(0x0003A515, &Flags_Merge_0003A515);
// Inventory methods: item `index` of a hand, and the weaponFX of an item
// (its own or its +0x3FC parent's; `this` unused).
SX2WeaponFX* __thiscall Inventory_GetFX_0003B38F(Inventory_0003B26F* inventory, SX2GameActor* item);
PON_REF(0x0003B38F, &Inventory_GetFX_0003B38F);
PON_REF(0x0003B089, &SX2Inventory::GetItem_0003B089);
extern "C" void __stdcall Sleep(DWORD milliseconds);
extern DWORD g_mainThreadId_002CEE08; // SXAlloc.cpp's main thread id
PON_REF(0x002CEE08, &g_mainThreadId_002CEE08);
void Input_Poll_00161854(bool a);
void Input_Update_0015610C();
PON_REF(0x00161854, &Input_Poll_00161854);
PON_REF(0x0015610C, &Input_Update_0015610C);

// ---- externals of engine and level start ---------------------------------------------------------
// Platform interface callbacks (set by 0x000A7AFB, 0x000A7D58 and 0x00177EEF;
// names descriptive, from the messages around their calls where possible).
struct SX2TimeInfo {
    u32 m_00;
    u32 m_04;
    f32 seconds;                // 0x08: seeds the random generator (hypothesis)
};
extern void (*g_pfnGetTime_002EFB28)(SX2TimeInfo* out);           // 0x00177E51
extern bool (*g_pfnReady_002EFAFC)();                             // 0x000A7A55: polled until true
extern void (*g_pfnViewport_002EF28C)(f32 fov, f32 a2, f32 a3, f32 a4, f32 a5);   // 0x00177DEF
extern void (*g_pfnParticlesInit_002EF394)();                     // 0x00137D14
extern void (*g_pfnParticlesFree_002EF39C)(s32 a);                // 0x0013830C: "FREEING PARTICLES!"
extern s32 (*g_pfnParticlesLoadWad_002EF3DC)(const char* wad, const char* name, s32 a3);  // 0x0012D015: "PFX WADS"
extern void (*g_pfn_002EF2E4)();                                  // empty in this build
extern void (*g_pfnLevelStart_002EF554)(GamePointers* gp);
extern void (*g_pfn_002EF290)(s32 a);                             // 0x000A748E
PON_REF(0x002EFB28, &g_pfnGetTime_002EFB28);
PON_REF(0x002EFAFC, &g_pfnReady_002EFAFC);
PON_REF(0x002EF28C, &g_pfnViewport_002EF28C);
PON_REF(0x002EF394, &g_pfnParticlesInit_002EF394);
PON_REF(0x002EF39C, &g_pfnParticlesFree_002EF39C);
PON_REF(0x002EF3DC, &g_pfnParticlesLoadWad_002EF3DC);
PON_REF(0x002EF2E4, &g_pfn_002EF2E4);
PON_REF(0x002EF554, &g_pfnLevelStart_002EF554);
PON_REF(0x002EF290, &g_pfn_002EF290);
extern "C" void srand(unsigned int seed);
// Empty functions (folded into 0x00023ECD) called as compiled-out hooks.
void DebugHook3f_00023ECD(f32 a, f32 b, f32 c);
void DebugHook1_00023ECD(s32 a);
void DebugHook_00023ECD();
void DebugHookGp_00023ECD(GamePointers* gp);
void __thiscall Player_DebugHook_00023ECD(CSX3Player* player);
PON_REF(0x00023ECD, &DebugHook3f_00023ECD);
PON_REF(0x00023ECD, &DebugHook1_00023ECD);
PON_REF(0x00023ECD, &DebugHook_00023ECD);
PON_REF(0x00023ECD, &DebugHookGp_00023ECD);
PON_REF(0x00023ECD, &Player_DebugHook_00023ECD);
// The NP3 sound engine (0x002EA6D8) and its mix manager (0x002EA6DC, CNP3MixMan),
// created on first use by 0x00022E10 / 0x00022E2B.
class SX2SoundEngine {
public:
    s32 Init_000D02FF(f32 a, s32 language);         // 0x000D02FF
    void SetLanguage_000D00BE(s32 language);        // 0x000D00BE
    void Fn_000CC577(s32 a, s32 b);                 // 0x000CC577
    void Fn_000CC55C(s32 a);                        // 0x000CC55C
    void Pause_000CF2E7(s32 a, s32 b);              // 0x000CF2E7
    void Resume_000CC494(s32 a, s32 b);             // 0x000CC494
    void Update_000CEFF0(f32 a, f32 b);             // 0x000CEFF0
    void Fn_000CB82A(s32 a);                        // 0x000CB82A
    void Fn_000CBD16();                             // 0x000CBD16
    void Fn_000CBD77();                             // 0x000CBD77
    void Fn_000CC42C();                             // 0x000CC42C
    void Fn_000CF1EC();                             // 0x000CF1EC
    void Fn_000CBDE0();                             // 0x000CBDE0: jmp 0x000CBD16
    void Fn_000CBDE5();                             // 0x000CBDE5: jmp 0x000CBD77
};
PON_REF(0x000CBDE0, &SX2SoundEngine::Fn_000CBDE0);
PON_REF(0x000CBDE5, &SX2SoundEngine::Fn_000CBDE5);
class SX2MixMan {
public:
    s32 StartProgram_000D2F39(s32 id, s32 a2, s32 a3);  // 0x000D2F39: "CNP3MixMan::startProgram()"
    s32 Fn_000D2FB5(s32 id, s32 a2, s32 a3);            // 0x000D2FB5
};
PON_REF(0x000D02FF, &SX2SoundEngine::Init_000D02FF);
PON_REF(0x000D00BE, &SX2SoundEngine::SetLanguage_000D00BE);
PON_REF(0x000CC577, &SX2SoundEngine::Fn_000CC577);
PON_REF(0x000CC55C, &SX2SoundEngine::Fn_000CC55C);
PON_REF(0x000CF2E7, &SX2SoundEngine::Pause_000CF2E7);
PON_REF(0x000CC494, &SX2SoundEngine::Resume_000CC494);
PON_REF(0x000CEFF0, &SX2SoundEngine::Update_000CEFF0);
PON_REF(0x000CB82A, &SX2SoundEngine::Fn_000CB82A);
PON_REF(0x000CBD16, &SX2SoundEngine::Fn_000CBD16);
PON_REF(0x000CBD77, &SX2SoundEngine::Fn_000CBD77);
PON_REF(0x000CC42C, &SX2SoundEngine::Fn_000CC42C);
PON_REF(0x000CF1EC, &SX2SoundEngine::Fn_000CF1EC);
PON_REF(0x000D2F39, &SX2MixMan::StartProgram_000D2F39);
PON_REF(0x000D2FB5, &SX2MixMan::Fn_000D2FB5);
extern SX2SoundEngine* g_np3_002EA6D8;
extern SX2MixMan* g_mixMan_002EA6DC;
PON_REF(0x002EA6D8, &g_np3_002EA6D8);
PON_REF(0x002EA6DC, &g_mixMan_002EA6DC);
bool NP3_Ensure_00022E10();
bool MixMan_Ensure_00022E2B();
PON_REF(0x00022E10, &NP3_Ensure_00022E10);
PON_REF(0x00022E2B, &MixMan_Ensure_00022E2B);
static inline SX2SoundEngine* NP3() {
    NP3_Ensure_00022E10();
    return g_np3_002EA6D8;
}
static inline SX2MixMan* MixMan() {
    MixMan_Ensure_00022E2B();
    return g_mixMan_002EA6DC;
}
// The music/stream mixer returned by 0x00149747.
class SX2Mixer {
public:
    void Fn_00149752(s32 a);                        // 0x00149752
    void Fn_00148F78(s32 a, s32 b, s32 c);          // 0x00148F78
    void Fn_00148FDE(s32 a, s32 b);                 // 0x00148FDE
    void Fn_00149062(s32 a);                        // 0x00149062
    void Fn_00149456(s32 a);                        // 0x00149456
    void Fn_00148C1F();                             // 0x00148C1F
};
SX2Mixer* Mixer_Get_00149747();
PON_REF(0x00149747, &Mixer_Get_00149747);
PON_REF(0x00149752, &SX2Mixer::Fn_00149752);
PON_REF(0x00148F78, &SX2Mixer::Fn_00148F78);
PON_REF(0x00148FDE, &SX2Mixer::Fn_00148FDE);
PON_REF(0x00149062, &SX2Mixer::Fn_00149062);
PON_REF(0x00149456, &SX2Mixer::Fn_00149456);
PON_REF(0x00148C1F, &SX2Mixer::Fn_00148C1F);
// Script objects (Scripts\ScriptObjects.cpp): created on first use by 0x0001B49B.
class SX2ScriptObjects {
public:
    void Fn_0001B500();                             // 0x0001B500
};
SX2ScriptObjects* ScriptObjects_Get_0001B49B();
PON_REF(0x0001B49B, &ScriptObjects_Get_0001B49B);
PON_REF(0x0001B500, &SX2ScriptObjects::Fn_0001B500);
// The difficulty multipliers (0x2D09B8, 0xEA floats; 1.0 when the file is missing).
class SX2DifficultyTable {
public:
    void Load_0009F3EA();                           // 0x0009F3EA: LoadDifficultySettings
};
PON_REF(0x0009F3EA, &SX2DifficultyTable::Load_0009F3EA);
extern SX2DifficultyTable g_difficultyTable_002D09B8;
PON_REF(0x002D09B8, &g_difficultyTable_002D09B8);
class SX2RimRunTime {
public:
    void Fn_0012CB3C();                             // 0x0012CB3C
};
PON_REF(0x0012CB3C, &SX2RimRunTime::Fn_0012CB3C);
extern SX2RimRunTime g_rimRunTime_0030F7B4;
PON_REF(0x0030F7B4, &g_rimRunTime_0030F7B4);
void __thiscall FightingCam_FreeCollider_0004CAB7(SX2FightingCam* cam);
void __thiscall FightingCam_Fn_0004F859(SX2FightingCam* cam);
void __thiscall Blender_Fn_0004CF1A(SX2CamBlender* blender);
void* __thiscall Blender_Fn_0005498E(SX2CamBlender* blender, s32 a, f32 b);
PON_REF(0x0004CAB7, &FightingCam_FreeCollider_0004CAB7);
PON_REF(0x0004F859, &FightingCam_Fn_0004F859);
PON_REF(0x0004CF1A, &Blender_Fn_0004CF1A);
PON_REF(0x0005498E, &Blender_Fn_0005498E);
void Fn_000A923E();
void Fn_000A5FB9(GamePointers* gp);
void Fn_000C08EE(GamePointers* gp);
void Fn_000AF59A();
void Fn_00082EBC();
void Fn_000675F0();
void Fn_000BEAFD();
void Fn_000F5DBD();
void Fn_0003AC87();
void Fn_00155A97(s32 a);
void Fn_000A5F52(SX2Viewport* vp);
void Fn_000F5DB3(s32 a);
void Fn_0003DE52();
void Fn_0006731F();
void Fn_000A7284(s32 a);
void Fn_0015D6F4();
PON_REF(0x000A923E, &Fn_000A923E);
PON_REF(0x000A5FB9, &Fn_000A5FB9);
PON_REF(0x000C08EE, &Fn_000C08EE);
PON_REF(0x000AF59A, &Fn_000AF59A);
PON_REF(0x00082EBC, &Fn_00082EBC);
PON_REF(0x000675F0, &Fn_000675F0);
PON_REF(0x000BEAFD, &Fn_000BEAFD);
PON_REF(0x000F5DBD, &Fn_000F5DBD);
PON_REF(0x0003AC87, &Fn_0003AC87);
PON_REF(0x00155A97, &Fn_00155A97);
PON_REF(0x000A5F52, &Fn_000A5F52);
PON_REF(0x000F5DB3, &Fn_000F5DB3);
PON_REF(0x0003DE52, &Fn_0003DE52);
PON_REF(0x0006731F, &Fn_0006731F);
PON_REF(0x000A7284, &Fn_000A7284);
PON_REF(0x0015D6F4, &Fn_0015D6F4);
void SXAlloc_Sync();                                // SXAlloc.cpp
PON_REF(0x000468BE, &SXAlloc_Sync);
// Writes the save game (0x2570 bytes) through Louie (hypothesis: to the memory card).
PON_REF(0x00144831, &Louie_002EFB4C::Save_00144831);
extern u8 g_2EF658[0x90];
PON_REF(0x002EF658, &g_2EF658);
extern u8 g_2EEC94;
extern u8 g_2EEC96;
extern u8 g_2EEC97;
extern u8 g_2EEC98;
extern s32 g_2EECA0;
extern s32 g_loadLevel_002EFB54;      // level / load point of a pending game load (-1 = none, hypothesis)
extern s32 g_loadLoadpoint_002EFB58;
extern u8 g_2EED58;
extern s32 g_loadGamePending_002EED48;
extern s32 g_2FBEA0;
extern s32 g_2FBEA4;
extern s32 g_language_002EF5A0;       // set by SetXboxLanguage_00156CF7 (hypothesis)
PON_REF(0x002EEC94, &g_2EEC94);
PON_REF(0x002EEC96, &g_2EEC96);
PON_REF(0x002EEC97, &g_2EEC97);
PON_REF(0x002EEC98, &g_2EEC98);
PON_REF(0x002EECA0, &g_2EECA0);
PON_REF(0x002EFB54, &g_loadLevel_002EFB54);
PON_REF(0x002EFB58, &g_loadLoadpoint_002EFB58);
PON_REF(0x002EED58, &g_2EED58);
PON_REF(0x002EED48, &g_loadGamePending_002EED48);
PON_REF(0x002FBEA0, &g_2FBEA0);
PON_REF(0x002FBEA4, &g_2FBEA4);
PON_REF(0x002EF5A0, &g_language_002EF5A0);

// ---- externals of pause and unload ----------------------------------------------------------------
extern u8 g_2FBE08;
extern u8 g_2FBE09;
extern s32 g_2EEC7C;
extern s32 g_2EED20;
extern f32 g_2EF5C4;
extern f32 g_2EF5C8;
extern f32 g_2EF5CC;
extern s32 g_pauseCount_002EED34;     // nested SX2Game_PauseFrame calls
PON_REF(0x002FBE08, &g_2FBE08);
PON_REF(0x002FBE09, &g_2FBE09);
PON_REF(0x002EEC7C, &g_2EEC7C);
PON_REF(0x002EED20, &g_2EED20);
PON_REF(0x002EF5C4, &g_2EF5C4);
PON_REF(0x002EF5C8, &g_2EF5C8);
PON_REF(0x002EF5CC, &g_2EF5CC);
PON_REF(0x002EED34, &g_pauseCount_002EED34);
void Fn_0003AC64();
PON_REF(0x0003AC64, &Fn_0003AC64);
// Sound state switches (another file): 0x0015D6BE returns a byte, ignoring arguments.
void Sound_SetState_0015D663(bool a, bool b, bool c);
bool Sound_GetState_0015D6BE(s32 a, s32 b);
PON_REF(0x0015D663, &Sound_SetState_0015D663);
PON_REF(0x0015D6BE, &Sound_GetState_0015D6BE);
// Louie's +0x0C object handles the pause button with the HUD on.
void __thiscall LouiePause_000F8664(void* object);
PON_REF(0x000F8664, &LouiePause_000F8664);
// Object at 0x002EB6A4 (created on first use by 0x0002BEFB): sleeps for microseconds.
class SX2Timer {
public:
    s32 SleepMicro_000F0405(u32 microseconds);      // 0x000F0405: Sleep(us / 1000, at least 1)
};
PON_REF(0x000F0405, &SX2Timer::SleepMicro_000F0405);
extern SX2Timer* g_timer_002EB6A4;
PON_REF(0x002EB6A4, &g_timer_002EB6A4);
bool Timer_Ensure_0002BEFB();
PON_REF(0x0002BEFB, &Timer_Ensure_0002BEFB);
static inline SX2Timer* Timer() {
    Timer_Ensure_0002BEFB();
    return g_timer_002EB6A4;
}
extern s32 g_nimFrames_002EEC74;      // frames before a NIM script may be paused (-1: allowed)
PON_REF(0x002EEC74, &g_nimFrames_002EEC74);
extern void (*g_pfnEffects_002EF398)(s32 a, s32 b, f32 c);       // 0x00166310
PON_REF(0x002EF398, &g_pfnEffects_002EF398);
void Fn_000A5C9D(GamePointers* gp);
PON_REF(0x000A5C9D, &Fn_000A5C9D);
void __thiscall ViewExtras_Step_000AB5CC(SX2ViewExtras* extras);
PON_REF(0x000AB5CC, &ViewExtras_Step_000AB5CC);
// The flags word at +0x04 of a running script (RimTypes.h does not name it);
// bit 14 is tested by SX2Game_UpdatePause.
static inline u16 Rim_Flags(CRim* rim) {
    return *(u16*)((u8*)rim + 4);
}

// ---- externals of the level unload ----------------------------------------------------------------
extern s32 g_327174;
extern s32 g_32712C;
extern s32 g_326FBC;
extern s32 g_3271BC;
PON_REF(0x00327174, &g_327174);
PON_REF(0x0032712C, &g_32712C);
PON_REF(0x00326FBC, &g_326FBC);
PON_REF(0x003271BC, &g_3271BC);
// The cutscene object at 0x002EB6AC ("FREEING CUTSCENE!" follows its deletion;
// destructor 0x0002C37F, config/symbols.d).
class SX2Cutscene {
public:
    ~SX2Cutscene();
};
extern SX2Cutscene* g_cutscene_002EB6AC;
PON_REF(0x002EB6AC, &g_cutscene_002EB6AC);
extern f32 g_2EFAE8;
extern f32 g_2EFAEC;
extern f32 g_2EFAF0;
extern f32 g_2EFAF4;
PON_REF(0x002EFAE8, &g_2EFAE8);
PON_REF(0x002EFAEC, &g_2EFAEC);
PON_REF(0x002EFAF0, &g_2EFAF0);
PON_REF(0x002EFAF4, &g_2EFAF4);
extern s32 g_nextLoadpoint_002EED50;
PON_REF(0x002EED50, &g_nextLoadpoint_002EED50);
extern void* g_2EFB34;
extern s32 g_2EFB38;
PON_REF(0x002EFB34, &g_2EFB34);
PON_REF(0x002EFB38, &g_2EFB38);
extern void (*g_pfn_002EFB30)();                  // 0x0003DEC5
extern void (*g_pfnLevelEnd_002EF558)(GamePointers* gp);
PON_REF(0x002EFB30, &g_pfn_002EFB30);
PON_REF(0x002EF558, &g_pfnLevelEnd_002EF558);
extern s32 g_2EED44;
extern s32 g_levelsLoaded_002EEC68;   // decremented per unload (hypothesis)
PON_REF(0x002EED44, &g_2EED44);
PON_REF(0x002EEC68, &g_levelsLoaded_002EEC68);
void Fn_0014E755();
void Fn_00103D3E();
void Actors_FreeAll_000B3E23(GamePointers* gp, s32 a2);
void Actor_Free_000B4160(SX2Actor* actor);
void Fn_0006B71A();
void Fn_000ABB96(u8* item);
void Level_Free_000C5124(SX2Level* level);
void Fn_000A7220(s32 a);
void Fn_000ACCE3();
void Fn_000C87EE();
void Fn_000C7A25();
void Fn_0009F519();
PON_REF(0x0014E755, &Fn_0014E755);
PON_REF(0x00103D3E, &Fn_00103D3E);
PON_REF(0x000B3E23, &Actors_FreeAll_000B3E23);
PON_REF(0x000B4160, &Actor_Free_000B4160);
PON_REF(0x0006B71A, &Fn_0006B71A);
PON_REF(0x000ABB96, &Fn_000ABB96);
PON_REF(0x000C5124, &Level_Free_000C5124);
PON_REF(0x000A7220, &Fn_000A7220);
PON_REF(0x000ACCE3, &Fn_000ACCE3);
PON_REF(0x000C87EE, &Fn_000C87EE);
PON_REF(0x000C7A25, &Fn_000C7A25);
PON_REF(0x0009F519, &Fn_0009F519);
void __thiscall ViewExtras_Free_000AB617(SX2ViewExtras* extras);
void __thiscall ViewExtras_Set_000A9E2A(SX2ViewExtras* extras, f32 a, f32 b, f32 c, f32 d, f32 e, s32 f);
void __thiscall Blender_Fn_0004CF2E(SX2CamBlender* blender);
PON_REF(0x000AB617, &ViewExtras_Free_000AB617);
PON_REF(0x000A9E2A, &ViewExtras_Set_000A9E2A);
PON_REF(0x0004CF2E, &Blender_Fn_0004CF2E);
// The AI's scheduled events (0x00303C50) and pointers (0x002FBEA8).
class SX2AIEvents {
public:
    void Clear_000A5259();                          // 0x000A5259
};
class SX2AIPointers {
public:
    void Clear_0009CF04(s32 a);                     // 0x0009CF04
    void Fn_0009D593();                             // 0x0009D593
};
PON_REF(0x000A5259, &SX2AIEvents::Clear_000A5259);
PON_REF(0x0009CF04, &SX2AIPointers::Clear_0009CF04);
PON_REF(0x0009D593, &SX2AIPointers::Fn_0009D593);
extern SX2AIEvents g_aiEvents_00303C50;
extern SX2AIPointers g_aiPointers_002FBEA8;
PON_REF(0x00303C50, &g_aiEvents_00303C50);
PON_REF(0x002FBEA8, &g_aiPointers_002FBEA8);
void SXAlloc_FreeAllPending();                      // SXAlloc.cpp
void SXAlloc_46A6C();
PON_REF(0x000464BA, &SXAlloc_FreeAllPending);
PON_REF(0x00046A6C, &SXAlloc_46A6C);

// ---- externals of the frame loop -------------------------------------------------------------------
extern void (*g_pfnFirstFrame_002EFB40)(s32 a);   // empty in this build
PON_REF(0x002EFB40, &g_pfnFirstFrame_002EFB40);
// The "rpginterface" object at 0x002EEC14 (the file before this one) and its flags.
struct SX2RpgInterface;
extern SX2RpgInterface g_rpgInterface_002EEC14;
extern u8 g_rpgActive_002EEC18;
extern u8 g_rpgFlag_002EEC19;
PON_REF(0x002EEC14, &g_rpgInterface_002EEC14);
PON_REF(0x002EEC18, &g_rpgActive_002EEC18);
PON_REF(0x002EEC19, &g_rpgFlag_002EEC19);
void __thiscall RpgInterface_Fn_0003ECF4(SX2RpgInterface* rpg);
void __thiscall RpgInterface_Fn_0003ED1A(SX2RpgInterface* rpg);
PON_REF(0x0003ECF4, &RpgInterface_Fn_0003ECF4);
PON_REF(0x0003ED1A, &RpgInterface_Fn_0003ED1A);
extern s32 g_30A020;
PON_REF(0x0030A020, &g_30A020);
extern s32 g_lastStep_002EECC0;       // set during the frame's last step
PON_REF(0x002EECC0, &g_lastStep_002EECC0);
void __thiscall CollisionWorld_Step_0010592B(SXCollisionWorld* world, f32 dt);
PON_REF(0x0010592B, &CollisionWorld_Step_0010592B);
// SXCamera::Update (SXCamera.cpp), thiscall on SX2Viewport + 0x234.
void __thiscall Camera_Update_0004B2F8(void* camera);
PON_REF(0x0004B2F8, &Camera_Update_0004B2F8);
void Fn_000B48CB();
void Fn_000B19EC();
void Fn_000C77DD(SX2Level* level);
void Fn_000C0EB9(SX2Level* level);
void Fn_000C0D1F(SX2Level* level);
void Fn_000C5BFF(SX2Level* level);
void Fn_000B3DCE();
void Fn_0002CD82();
void Fn_000A8647();
void Fn_0003E0B3();
PON_REF(0x000B48CB, &Fn_000B48CB);
PON_REF(0x000B19EC, &Fn_000B19EC);
PON_REF(0x000C77DD, &Fn_000C77DD);
PON_REF(0x000C0EB9, &Fn_000C0EB9);
PON_REF(0x000C0D1F, &Fn_000C0D1F);
PON_REF(0x000C5BFF, &Fn_000C5BFF);
PON_REF(0x000B3DCE, &Fn_000B3DCE);
PON_REF(0x0002CD82, &Fn_0002CD82);
PON_REF(0x000A8647, &Fn_000A8647);
PON_REF(0x0003E0B3, &Fn_0003E0B3);
// The disk manager at 0x002EB708 ("Failed to update DiskMan!").
class SX2DiskMan {
public:
    s32 Update_000F4ECB(s32 a);                     // 0x000F4ECB
};
PON_REF(0x000F4ECB, &SX2DiskMan::Update_000F4ECB);
extern SX2DiskMan* g_diskMan_002EB708;
PON_REF(0x002EB708, &g_diskMan_002EB708);
extern void (*g_pfnFrameStart_002EF3D8)(s32 a);   // 0x00177ED5
extern void (*g_pfnFrameEnd_002EF298)(s32 a);     // 0x00177DE4
extern void (*g_pfn_002EFB2C)();                  // 0x0003DCD6
PON_REF(0x002EF3D8, &g_pfnFrameStart_002EF3D8);
PON_REF(0x002EF298, &g_pfnFrameEnd_002EF298);
PON_REF(0x002EFB2C, &g_pfn_002EFB2C);
extern s32 g_frameCount_002EEC88;     // frames since start (0: the engine is not set up yet)
extern u8 g_2EEC80;
extern f32 g_frameScale_002EED2C;
PON_REF(0x002EEC88, &g_frameCount_002EEC88);
PON_REF(0x002EEC80, &g_2EEC80);
PON_REF(0x002EED2C, &g_frameScale_002EED2C);
void __thiscall Pad_Fn_0003A7E9(SX2Pad* pad, s32 a);
PON_REF(0x0003A7E9, &Pad_Fn_0003A7E9);

// ---- externals of the visibility code --------------------------------------------------------------
// Signed distance of a point to a plane, computed on the x87 stack and
// returned unrounded (another file).
x87 Plane_Dist_00023EAD(const Vec3* point, const Plane* plane);
PON_REF(0x00023EAD, &Plane_Dist_00023EAD);
extern "C" double sqrt(double x);
void Actor_Push_000AC5DF(SX2GameActor* actor, const Vec3* v, s32 a3, s32 a4, s32 a5);
PON_REF(0x000AC5DF, &Actor_Push_000AC5DF);
// Sector objects (door leaves): 0x000C3260 makes one solid, 0x000C3295 not (hypothesis).
void Obj_Activate_000C3260(SX2SectorObject* object);
void Obj_Deactivate_000C3295(SX2SectorObject* object);
PON_REF(0x000C3260, &Obj_Activate_000C3260);
PON_REF(0x000C3295, &Obj_Deactivate_000C3295);
// The portal walk's queue (static, 0x002F20E0): sector, rectangle, depth.
struct SX2VisQueueEntry {
    SX2Sector* sector;
    Vec4 rect;
    s32 depth;
};
PON_SIZE(SX2VisQueueEntry, 0x18);
extern SX2VisQueueEntry g_visQueue_002F20E0[];
PON_REF(0x002F20E0, &g_visQueue_002F20E0);
// SXCamera.cpp (declared there with SXViewport, ScreenVertex and ClipVertex).
struct ScreenVertex {
    Vec3 pos;                   // 0x00: camera space
    u8 m_0C[0x2C - 0x0C];
    f32 sx, sy;                 // 0x2C: screen position
    f32 rhw;                    // 0x34
    u8 m_38[0x54 - 0x38];
};
PON_SIZE(ScreenVertex, 0x54);
struct ClipVertex : ScreenVertex {
    BOOL clipped;               // 0x54
    f32 dist;                   // 0x58
    ClipVertex* next;           // 0x5C
};
PON_SIZE(ClipVertex, 0x60);
void Viewport_ProjectPoint_0004BD45(SX2Viewport* vp, const Vec3* point, ScreenVertex* out);
ClipVertex* Clip_Quad_0004BA67(SX2Viewport* vp, const ScreenVertex* a, const ScreenVertex* b, const ScreenVertex* c,
                               const ScreenVertex* d, BOOL* passedNearFar);
PON_REF(0x0004BD45, &Viewport_ProjectPoint_0004BD45);
PON_REF(0x0004BA67, &Clip_Quad_0004BA67);
extern f32 g_aspectX_002EF274;
PON_REF(0x002EF274, &g_aspectX_002EF274);
PON_REF(0x00113712, &Plane_IntersectSegment);
// The load game record (0x002EED5C) applied by SX2Game_LoadGameInitialize.
struct SX2LoadRecord {
    u8 m_00[0x06];
    u16 scriptLevel;            // 0x06: level << 10 | load point << 4 of the script values
    u16 where;                  // 0x08: level << 10 | load point << 4 | n << 2
    u8 m_0A[0x0F - 0x0A];
    u8 health;                  // 0x0F: percent of the maximum (0 = 100)
    u8 focus;                   // 0x10: percent * 0.7 of the maximum (0 = 100) (hypothesis: focus)
    u8 m_11;
    u8 valueCount;              // 0x12
    u8 m_13;
    u32* values;                // 0x14
    u16* items;                 // 0x18: 6 pairs {id | 0x8000 in hand, ammo byte, reserve byte}
};
PON_OFFSET(SX2LoadRecord, where, 0x08);
PON_OFFSET(SX2LoadRecord, values, 0x14);
PON_OFFSET(SX2LoadRecord, items, 0x18);
extern SX2LoadRecord* g_loadRecord_002EED5C;
PON_REF(0x002EED5C, &g_loadRecord_002EED5C);
void Actor_DropWeapon_000B58D2(SX2GameActor* actor, s32 a2);
SX2GameActor* SpawnItem_000B1110(s32 type, u32 team, Mat4* placement, s32 a4, s32 a5, s32 a6, s32 a7, s32 a8);
void Actor_Fn_000B500B(SX2GameActor* item);
// WeaponStats.cpp names: 0x000B4F02 queues `item` for a hand, 0x000B59FB takes it.
void Actor_QueueWeapon_000B4F02(SX2GameActor* actor, SX2GameActor* item, bool rightHand);
void Actor_TakeWeapon_000B59FB(SX2GameActor* actor, SX2GameActor* item, bool rightHand, s32 a4, s32 a5);
void Actor_Fn_000B4D33(SX2GameActor* actor, SX2GameActor* item, s32 a3);
PON_REF(0x000B58D2, &Actor_DropWeapon_000B58D2);
PON_REF(0x000B1110, &SpawnItem_000B1110);
PON_REF(0x000B500B, &Actor_Fn_000B500B);
PON_REF(0x000B4F02, &Actor_QueueWeapon_000B4F02);
PON_REF(0x000B59FB, &Actor_TakeWeapon_000B59FB);
PON_REF(0x000B4D33, &Actor_Fn_000B4D33);
// Inventory_0003B26F::Add-like method (0x0003B1C0): slot of the item, -1 if not added.
s32 __thiscall Inventory_Add_0003B1C0(Inventory_0003B26F* inventory, SX2GameActor* owner, SX2GameActor* item, s32 a3);
PON_REF(0x0003B1C0, &Inventory_Add_0003B1C0);

// ---- data --------------------------------------------------------------------------------
// Flags of CSX3Player::m_flagsAC set when a level / load point is entered
// (SX2Game_ApplyLoadpointFlags).
struct SX2LoadpointFlag {
    s32 level;
    s32 loadpoint;
    s32 flag;
};
PON_DATA(0x002CE540) static SX2LoadpointFlag s_loadpointFlags[25] = {
    {3, 0, 12}, {4, 0, 13}, {4, 1, 14}, {4, 2, 15}, {5, 4, 16}, {5, 5, 17},
    {6, 0, 18}, {6, 2, 19}, {7, 0, 20}, {7, 2, 21}, {8, 1, 22}, {8, 3, 23},
    {9, 0, 24}, {10, 9, 25}, {11, 0, 26}, {12, 0, 27}, {12, 1, 28}, {13, 0, 29},
    {14, 3, 30}, {15, 2, 31}, {17, 1, 32}, {17, 0, 33}, {17, 5, 44}, {17, 5, 45},
    {17, 5, 46},
};

// Per load point: whether the player keeps weapons / health when the level is
// entered (bytes 8 and 9, hypothesis from SaveGame_StoreLevelState) and the
// expected progress value (CSX3Player::m_44, LevelProgress).
struct SX2LoadpointInfo {
    s32 level;
    s32 loadpoint;
    u8 keepsHealth;     // 0x08
    u8 keepsWeapons;    // 0x09
    s32 progress;       // 0x0C
};
PON_SIZE(SX2LoadpointInfo, 0x10);
PON_DATA(0x002CE670) static SX2LoadpointInfo s_loadpointInfo[61] = {
    {3, 0, 0, 0, 7}, {4, 0, 0, 0, 0}, {4, 1, 0, 0, 0}, {4, 2, 0, 0, 0},
    {5, 0, 0, 0, 0}, {5, 1, 0, 0, 1}, {5, 2, 0, 0, 2}, {5, 3, 0, 0, 3},
    {5, 4, 0, 0, 3}, {5, 5, 0, 0, 3}, {5, 6, 0, 0, 3}, {6, 0, 1, 1, 4},
    {6, 1, 0, 0, 5}, {6, 2, 0, 0, 6}, {7, 0, 0, 0, 7}, {7, 1, 0, 0, 8},
    {7, 2, 0, 0, 10}, {8, 0, 1, 1, 10}, {8, 1, 1, 1, 11}, {8, 2, 0, 0, 11},
    {8, 3, 0, 0, 11}, {8, 4, 0, 0, 11}, {8, 5, 0, 0, 11}, {9, 0, 0, 0, 11},
    {10, 0, 0, 0, 12}, {10, 1, 0, 1, 12}, {10, 2, 0, 1, 12}, {10, 3, 0, 1, 12},
    {10, 4, 0, 0, 12}, {10, 5, 0, 1, 12}, {10, 6, 0, 0, 12}, {10, 7, 0, 0, 12},
    {10, 8, 0, 1, 12}, {10, 9, 0, 0, 12}, {11, 0, 0, 0, 14}, {11, 1, 0, 1, 15},
    {11, 2, 0, 1, 15}, {11, 3, 0, 1, 15}, {11, 4, 0, 1, 15}, {11, 5, 0, 0, 15},
    {11, 6, 0, 0, 15}, {11, 7, 0, 0, 15}, {12, 0, 0, 0, 15}, {12, 1, 0, 0, 15},
    {12, 2, 0, 0, 15}, {12, 3, 0, 0, 15}, {13, 0, 0, 0, 15}, {14, 0, 0, 0, 15},
    {14, 1, 0, 0, 15}, {14, 2, 0, 0, 15}, {14, 3, 0, 0, 15}, {15, 0, 1, 1, 15},
    {15, 1, 1, 0, 15}, {15, 2, 0, 0, 15}, {16, 0, 0, 0, 15}, {17, 0, 0, 0, 15},
    {17, 1, 0, 0, 15}, {17, 2, 1, 1, 15}, {17, 3, 0, 0, 15}, {17, 4, 1, 1, 15},
    {17, 5, 0, 0, 15},
};

// Checkpoint number of each level / load point (SX2Game_CheckpointNumber);
// the last entry is empty.
struct SX2Checkpoint {
    s32 number;
    s32 level;
    s32 loadpoint;
};
PON_DATA(0x002CEA40) static SX2Checkpoint s_checkpoints[68] = {
    {1, 3, 0}, {2, 4, 0}, {3, 4, 1}, {4, 4, 2}, {5, 5, 0}, {6, 5, 1},
    {7, 5, 2}, {8, 5, 3}, {9, 5, 4}, {10, 5, 5}, {11, 5, 6}, {12, 6, 0},
    {13, 6, 1}, {14, 6, 2}, {15, 7, 0}, {16, 7, 1}, {17, 7, 2}, {18, 8, 0},
    {19, 8, 1}, {20, 8, 2}, {21, 8, 3}, {22, 8, 4}, {23, 8, 5}, {24, 9, 0},
    {25, 10, 0}, {26, 10, 1}, {27, 10, 2}, {28, 10, 3}, {29, 10, 4}, {30, 10, 5},
    {31, 10, 6}, {32, 10, 7}, {33, 10, 8}, {34, 10, 9}, {35, 11, 0}, {36, 11, 1},
    {37, 11, 2}, {38, 11, 3}, {39, 11, 4}, {40, 11, 5}, {41, 11, 6}, {42, 11, 7},
    {43, 12, 0}, {44, 12, 1}, {45, 12, 2}, {46, 12, 3}, {47, 13, 0}, {48, 14, 0},
    {49, 14, 1}, {50, 14, 2}, {51, 14, 3}, {52, 15, 0}, {53, 15, 1}, {54, 15, 2},
    {55, 16, 0}, {56, 17, 0}, {57, 17, 1}, {58, 17, 2}, {59, 17, 3}, {60, 17, 4},
    {61, 17, 5}, {62, 19, 1}, {63, 19, 2}, {64, 19, 3}, {65, 19, 4}, {66, 19, 5},
    {67, 19, 6}, {0, 0, 0},
};

PON_DATA(0x002CED8C) static f32 s_frameScale = 0.03336670249700546f;
// The HUD items (Louie widget types) of a level (SX2Game_GetHudItems).
PON_RDATA(0x0028374C) static const s32 s_hudItems[12] = {3, 2, 5, 7, 4, 0x90, 0x85, 0x45, 0x5C, 0x92, 0x91, 0x84};
// Scale of the viewport extras' offset added to the camera position (hypothesis: shake).
PON_DATA(0x002CEDCC) static f32 s_cameraShakeScale = 1.4f;
// Users of the letterbox (SX2Game_Letterbox).
PON_DATA(0x002F20D0) static s32 s_letterbox;
// SX2Game_HoldStreaming: the paused flag kept aside, and whether the hold is on.
PON_DATA(0x002F20D4) static u8 s_wasPaused;
PON_DATA(0x002F20D5) static u8 s_streamingHeld;
// SX2Game_SuspendForMenu: the suspended state is on.
PON_DATA(0x002F20D6) static u8 s_suspended;
// Passed to SX2Game_FrameSteps by the next SX2GameMain, then cleared.
PON_DATA(0x002F20D7) static u8 s_noCatchUp;
// Frame-rate bounds that follow the measured rate (0.05 per frame) (SX2Game_Frame).
PON_DATA(0x002F20D8) static f32 s_maxFps;
PON_DATA(0x002CEDD0) static f32 s_minFps = 200.0f;

// ---- test fixtures -------------------------------------------------------------------------
// "gp": GamePointers at 0x40900000 (level data 0x40940000, player actor 0x40A00000).
// PON_FIXTURE gp: poke=0x002EEC54:0x40900000 poke=0x4090013C:0x40940000 poke=0x40900144:0x40A00000
// "dbg": DebugSettings at 0x40800000.
// PON_FIXTURE dbg: poke=0x002EF594:0x40800000
// "vp": the viewport at 0x40880000.
// PON_FIXTURE vp: poke=0x002EEC5C:0x40880000
// "pfn": the platform interface callbacks with their real targets (0x00177EEF,
// 0x000A7AFB and 0x000A7D58 install them).
// PON_FIXTURE pfn: poke=0x002EF394:0x00137D14 poke=0x002EF39C:0x0013830C poke=0x002EF3DC:0x0012D015
// PON_FIXTURE pfn: poke=0x002EF2E4:0x00023ECD poke=0x002EF298:0x00177DE4 poke=0x002EF28C:0x00177DEF
// PON_FIXTURE pfn: poke=0x002EF398:0x00166310 poke=0x002EF3D8:0x00177ED5 poke=0x002EFB2C:0x0003DCD6
// PON_FIXTURE pfn: poke=0x002EFB30:0x0003DEC5 poke=0x002EFB3C:0x00023ECD poke=0x002EFB40:0x00023ECD
// PON_FIXTURE pfn: poke=0x002EF290:0x000A748E poke=0x002EFAFC:0x000A7A55 poke=0x002EF554:{0x00023ECD|0}

// ---- colour helper ---------------------------------------------------------------------------
// Clamps the four channels to [0, max] (an inline method of a colour type,
// emitted with this file; other files call this copy). A NaN channel stays.
// PON_TEST: conv=thiscall args=float ret=void seeds=128
// PON_TEST: poke=0x4F000100:{0|0x3F000000|0xBF800000|0x40000000|0x7FC00000|0x3F800000}
// PON_TEST: poke=0x4F000104:{0x3F000000|0xBF800000|0x40000000|0x7FC00000|0}
// PON_TEST: poke=0x4F000108:{0xBF800000|0x40000000|0x7FC00000|0|0x3F000000|0x3F800001}
// PON_TEST: poke=0x4F00010C:{0x40000000|0x7FC00000|0|0x3F000000|0xBF800000|0x80000000}
PON_FUNC(0x0003F9F6) void __thiscall Colour_Clamp(Vec4* colour, f32 max) {
    colour->x = colour->x < 0.0f ? 0.0f : (colour->x > max ? max : colour->x);
    colour->y = colour->y < 0.0f ? 0.0f : (colour->y > max ? max : colour->y);
    colour->z = colour->z < 0.0f ? 0.0f : (colour->z > max ? max : colour->z);
    colour->w = colour->w < 0.0f ? 0.0f : (colour->w > max ? max : colour->w);
}

// PAL output at 50 Hz (not PAL-60, not 480p).
// PON_TEST: ret=bool stub=0x0017BBF6:{3|3|1|2|0} stub=0x0017BBAD:{0|0x40|0x08|0x01|0x48|0x10}
PON_FUNC(0x0003FA81) bool IsPal50Hz() {
    if (XGetVideoStandard() == XC_VIDEO_STANDARD_PAL_I &&
        !(XGetVideoFlags() & (XC_VIDEO_FLAGS_PAL_60Hz | XC_VIDEO_FLAGS_HDTV_480p)))
        return true;
    return false;
}

// Records the id of the running NIM script in the save game; false if it was
// recorded before or the table (300 ids) is full.
// PON_TEST: ret=bool poke=0x0030F780:0x40100000 poke=0x40100024:0x40110000 poke=0x40110068:{5|7|0x1234}
// PON_TEST: poke=0x002EFD00:{0|5|3} poke=0x002EFD04:{0|7|9} poke=0x002EFD08:{0|0x1234|5}
PON_FUNC(0x0003FA9A) bool SaveGame_RecordNim() {
    s32 id = g_nimRim_0030F780->header->id;
    for (s32 i = 0; i < 300; i++) {
        if (g_saveGame.nimSeen[i] == id)
            break;
        if (g_saveGame.nimSeen[i] == 0) {
            g_saveGame.nimSeen[i] = id;
            return true;
        }
    }
    return false;
}

// Every 100 frames: shows Louie hints 10 (item 7) and 6, 1 (item 2, once the
// player's progress value is positive). reset == 1 or a running NIM script
// restart the count. Hypothesis: hints/tutorial prompts.
// PON_TEST: args={0|1|0|2} use=dbg use=vp ret=void poke=0x0030F780:{0|0|0|0x40100000}
// PON_TEST: poke=0x002EEC70:{0|0|0|1|5} poke=0x408002E8:{1|1|0} poke=0x408804C0:{0|0|1}
// PON_TEST: poke=0x002CF220:0x40200000 poke=0x40200044:{1|0|-1|2} stub=0x00144DA7:{0x40300000|0|0x40310000}
PON_FUNC(0x0003FACB) void SX2Game_UpdateHint(s32 reset) {
    if (reset == 1 || g_nimRim_0030F780 != NULL) {
        g_hintTimer_002EEC70 = 0;
        return;
    }
    if (g_hintTimer_002EEC70 == 0) {
        if (g_debugSettings->m_2E8 != 0 && g_vp_002EEC5C->m_4C0 == 0) {
            LouieItem_00144DA7* item = g_louie_002EFB4C->FindItem_00144DA7(7, 0);
            if (item != NULL)
                item->Show_00139A0F(10, 0);
            item = g_louie_002EFB4C->FindItem_00144DA7(2, 0);
            if (item != NULL && g_pPlayer->m_44 > 0) {
                item->Show_00139A0F(6, 0);
                item->Show_00139A0F(1, 0);
            }
        }
        g_hintTimer_002EEC70 = 100;
    }
    g_hintTimer_002EEC70--;
}

// Target frame rate: 50/25 fps, or 60/30 fps with g_fixedStep_002EEC9C set; the
// lower rate inside a level.
// PON_TEST: args=bool ret=void poke=0x002EEC9C:{0|1|0|7}
PON_FUNC(0x0003FB71) void SX2Game_SetTargetFps(bool inLevel) {
    if (g_fixedStep_002EEC9C == 0)
        g_targetFps_002EECB4 = inLevel ? 25.0f : 50.0f;
    else
        g_targetFps_002EECB4 = inLevel ? 30.0f : 60.0f;
}

// 1 / measured fps (0.1 at 10 fps or less), 0 while paused, scaled by the
// viewport's dt / frame time; kept in s_frameScale.
// PON_TEST: ret=float use=vp poke=0x002EECCC:{0x41F00000|0x41200000|0x40000000|0x7FC00000|0x42700000}
// PON_TEST: poke=0x002EED30:{0|1|2|0|0|3} poke=0x002EEC5C:{0x40880000|0x40880000|0x40880000|0}
// PON_TEST: poke=0x408802B0:float poke=0x002EECA4:{0x3D088889|0x3CA3D70A}
PON_FUNC(0x0003FBB4) f32 SX2Game_FrameScale() {
    f32 scale = g_fps_002EECCC > 10.0f ? 1.0f / g_fps_002EECCC : 0.1f;
    s_frameScale = scale;
    if (g_platformFlags_002EED30 & 1) {
        scale = 0.0f;
        s_frameScale = 0.0f;
    }
    if (g_vp_002EEC5C != NULL)
        s_frameScale = g_vp_002EEC5C->dt / g_frameTime_002EECA4 * scale;
    return s_frameScale;
}

// Sets the eight slot values: mode 0 and 3 all 0x4C, mode 1 all 0x38, mode 2
// the first four 0x38 and the rest 0x4C.
// PON_TEST: args={0|1|2|3|4|-1} ret=void
PON_FUNC(0x0003FC23) void SX2Game_SetSlots(s32 mode) {
    s32 first, rest;
    switch (mode) {
    case 0:
    case 3:
        first = 0x4C;
        rest = 0x4C;
        break;
    case 1:
        first = 0x38;
        rest = 0x38;
        break;
    case 2:
        first = 0x38;
        rest = 0x4C;
        break;
    default:
        return;
    }
    g_slots_002EB778[0] = first;
    g_slots_002EB778[1] = first;
    g_slots_002EB778[2] = first;
    g_slots_002EB778[3] = first;
    g_slots_002EB778[4] = rest;
    g_slots_002EB778[5] = rest;
    g_slots_002EB778[6] = rest;
    g_slots_002EB778[7] = rest;
}

// ---- game data loaders -------------------------------------------------------------------------
// PON_TEST: ret=void stub=0x00157291:{1|0|1} stub=0x001572E0:{0|0x1C4|0x3888|0x1C3|0xFFFFFFFF}
PON_FUNC(0x0003FC81) void LoadMoodSheet() {
    const char* name = "common\\misc\\MoodSheet30.bin";
    if (File_Exists_00157291(name, true)) {
        g_moodSheetCount_002F3A0C = File_GetSize_001572E0(name, true) / 0x1C4;
        g_moodSheet_002F3A08 = File_Incbin_001576CD(name, true, false);
    }
}

// Called from another file (0x0009F3EA), not from this one.
// PON_TEST: ret=void stub=0x00157291:{1|0|1}
PON_FUNC(0x0003FCBF) void LoadDifficultySettings() {
    const char* name = "common\\misc\\DifficultySettings01.bin";
    if (File_Exists_00157291(name, true))
        g_difficultySettings_002F3A10 = File_Incbin_001576CD(name, true, false);
}

// PON_TEST: ret=void stub=0x00157291:{1|0|1} stub=0x001572E0:{0|0x28|0x3888|0x27|0xFFFFFFFF}
PON_FUNC(0x0003FCE7) void LoadFightStrat() {
    const char* name = "common\\misc\\FightStrat03.bin";
    if (File_Exists_00157291(name, true)) {
        g_fightStratCount_002F3A1C = File_GetSize_001572E0(name, true) / 0x28;
        g_fightStrat_002F3A18 = File_Incbin_001576CD(name, true, false);
    }
}

// PON_TEST: ret=void stub=0x00157291:{1|0|1} stub=0x001572E0:{0|0x18|0x3888|0x17|0xFFFFFFFF}
PON_FUNC(0x0003FD23) void LoadFightStyles() {
    const char* name = "common\\misc\\FightStyles01.bin";
    if (File_Exists_00157291(name, true)) {
        g_fightStylesCount_002F3A24 = File_GetSize_001572E0(name, true) / 0x18;
        g_fightStyles_002F3A20 = File_Incbin_001576CD(name, true, false);
    }
}

// Loads a table that has a record count.
#define LOAD_TABLE(file, table, count, recordSize)                          \
    name = "common\\misc\\" file;                                           \
    if (File_Exists_00157291(name, true)) {                                 \
        count = File_GetSize_001572E0(name, true) / (recordSize);           \
        table = File_Incbin_001576CD(name, true, false);                    \
        if (table == NULL)                                                  \
            RimTrace("ERROR: %s not found \n", name);                       \
    }
// Loads a table without a count.
#define LOAD_BLOB(file, table)                                              \
    name = "common\\misc\\" file;                                           \
    if (File_Exists_00157291(name, true)) {                                 \
        table = File_Incbin_001576CD(name, true, false);                    \
        if (table == NULL)                                                  \
            RimTrace("ERROR: %s not found \n", name);                       \
    }

// "LOADING EFFECT BINS": the effect, sound and weapon tables. The 0x58 field of
// every grenade record and the 0xE4 field of every weapon record become 4 or 5.
// PON_TEST: ret=void seeds=96 stub=0x00157291:{1|1|0|1|1|1|0}
// PON_TEST: stub=0x001576CD:{0x40100000|0|0x40100000|0x40200000|0}
// PON_TEST: stub=0x001572E0:{0x1B0|0x480|0x90|0|0x2DC|0xF4|0x1C4|0x123}
PON_FUNC(0x0003FD5F) void LoadEffectBins() {
    const char* name;
    LOAD_BLOB("BodyImpactEffects3.bin", g_bodyImpactEffects_002EB6C0)
    LOAD_TABLE("BodyImpactSounds2.bin", g_bodyImpactSounds_0030BF78, g_bodyImpactSoundsCount_0030BF7C, 0x28)
    LOAD_BLOB("BulletGoo2.bin", g_bulletGoo_002EB718)
    LOAD_TABLE("BulletOnBodyEffects.bin", g_bulletOnBodyEffects_002EB724, g_bulletOnBodyEffectsCount_002EB728, 0x2C)
    LOAD_TABLE("BulletOnBodySounds.bin", g_bulletOnBodySounds_003069D8, g_bulletOnBodySoundsCount_003069DC, 8)
    LOAD_BLOB("BulletParticles2.bin", g_bulletParticles_002EB71C)
    LOAD_BLOB("BulletSounds2.bin", g_bulletSounds_002EB720)
    LOAD_TABLE("ClothSoundsV2.bin", g_clothSounds_002EB6BC, g_clothSoundsCount_002EB6B8, 0x1C)
    LOAD_TABLE("CritterSoundsV2.bin", g_critterSounds_00309FF8, g_critterSoundsCount_00309FFC, 0x30)
    LOAD_TABLE("DoorSoundsV1.bin", g_doorSounds_0030AB94, g_doorSoundsCount_0030AB98, 0x30)
    LOAD_TABLE("FMVSoundsV2.bin", g_fmvSounds_002EEBA4, g_fmvSoundsCount_002EEBA8, 0x54)
    LOAD_BLOB("FootstepParticles2.bin", g_footstepParticles_002EB6B0)
    LOAD_BLOB("FootstepSounds2.bin", g_footstepSounds_002EB6B4)
    name = "common\\misc\\GrenadeStats6.bin";
    if (File_Exists_00157291(name, true)) {
        g_grenadeStats_002EB710 = (SX2GrenadeStats*)File_Incbin_001576CD(name, true, false);
        if (g_grenadeStats_002EB710 == NULL)
            RimTrace("ERROR: %s not found \n", name);
        s32 count = File_GetSize_001572E0(name, true) / sizeof(SX2GrenadeStats);
        for (s32 i = 0; i < count; i++)
            g_grenadeStats_002EB710[i].m_58 = (g_grenadeStats_002EB710[i].m_58 != 0) + 4;
    }
    LOAD_TABLE("IMSProjects.bin", g_imsProjects_0030AC30, g_imsProjectsCount_0030AC34, 0x20)
    LOAD_TABLE("MixManLevelConfigs.bin", g_mixManLevelConfigs_0030ACB0, g_mixManLevelConfigsCount_0030ACAC, 4)
    LOAD_TABLE("ObjectImpactSoundsV3.bin", g_objectImpactSounds_0030BF68, g_objectImpactSoundsCount_0030BF6C, 0x50)
    LOAD_TABLE("PickupSounds.bin", g_pickupSounds_003069E0, g_pickupSoundsCount_003069E4, 8)
    LOAD_TABLE("ReactDelayTimes.bin", g_reactDelayTimes_002FBE2C, g_reactDelayTimesCount_002FBE28, 0x10)
    LOAD_TABLE("ShellImpactSounds.bin", g_shellImpactSounds_0030BF70, g_shellImpactSoundsCount_0030BF74, 0x94)
    LOAD_TABLE("WeaponSoundsV7.bin", g_weaponSounds_003069D0, g_weaponSoundsCount_003069D4, 0x7C)
    name = "common\\misc\\WeaponStats16.bin";
    if (File_Exists_00157291(name, true)) {
        g_weaponStats_002EB714 = (SX2WeaponStats*)File_Incbin_001576CD(name, true, false);
        if (g_weaponStats_002EB714 == NULL)
            RimTrace("ERROR: %s not found \n", name);
        s32 count = File_GetSize_001572E0(name, true) / sizeof(SX2WeaponStats);
        for (s32 i = 0; i < count; i++)
            g_weaponStats_002EB714[i].m_E4 = (g_weaponStats_002EB714[i].m_E4 != 0) + 4;
    }
}
#undef LOAD_TABLE
#undef LOAD_BLOB

// ---- engine and level set-up -------------------------------------------------------------------
// PON_TEST: ret=void
PON_FUNC(0x000402E5) void SX2Game_InitRegion() {
    SetXboxGameRegion_00156CB0();
    SetXboxLanguage_00156CF7();
    g_displayGame_003126A8->LoadLoadingText();
}

// Enters level 19, load point 2 without InitLevel/LoadLevel (hypothesis: the
// front end) and starts the game loop (state 2).
// PON_TEST: ret=void use=gp poke=0x002EFB3C:{0|0x00401000}
PON_FUNC(0x000402FA) void SX2Game_EnterLevel19() {
    g_skipLevelLoad_002EEC50 = 1;
    g_2EEC60 = 0xE;
    g_gamePointers->level = 19;
    g_gamePointers->loadpoint = 2;
    g_gameState_002EF238 = 2;
    if (g_pfn_002EFB3C != NULL)
        g_pfn_002EFB3C(1);
    g_levelFrame_002EEC8C = 0;
}

// `return value;` (one body for several identical functions, linker folding;
// called from 0x0006EE4F, 0x000B1110 and 0x0016D44E).
// PON_TEST: args=int ret=int
PON_FUNC(0x00040344) s32 Identity_00040344(s32 value) {
    return value;
}

// Builds the module list "chicken2:<modules>" (every module with
// g_allModules_0030B75C, else the level's list, "core,shooting" by default) and
// creates the module object from it.
// PON_TEST: ret=void use=gp poke=0x40900120:{0|5|-1} poke=0x40900124:{0|1}
// PON_TEST: poke=0x0030B75C:{0|1|0|2} poke=0x002EEC64:{0|0|1|0} poke=0x002EEC50:{0|1}
// PON_TEST: stub=0x000C1513:{0x40300000|0|0x40310000} poke=0x4030001C:{0x00282204|0} poke=0x4031001C:0x00283B2C
PON_FUNC(0x00040349) void SX2Game_CreateModuleList() {
    GamePointers* gp = g_gamePointers;
    SX2LevelInfo* info = LevelInfo_000C1513(gp, gp->level, gp->loadpoint, 0);
    char list[256];
    StrCopy_000F6A10(list, "chicken2", sizeof(list));
    StrCopy_000F6A10(list + strlen(list), ":", sizeof(list) - strlen(list));
    if (g_allModules_0030B75C == 1)
        strcat(list, "all");
    else if (g_flag_002EEC64 == 0)
        strcat(list, info != NULL && info->modules != NULL ? info->modules : "core,shooting");
    if (!g_skipLevelLoad_002EEC50)
        g_gamePointers->m_184 = g_2EEC60;
    if (g_flag_002EEC64 == 0 || g_allModules_0030B75C != 0)
        gp->m_160 = new (SX2GAME_FILE, 0x623) SX2ModuleList(list, 0);
}

// Loads the level (through the resource manager in streaming mode), creates
// its collision world, aims the viewport at the start sector and creates the
// player (type 0xE) at the start position.
// PON_TEST: args=ptr ret=void use=gp use=dbg use=vp poke=0x409001BC:{0|0x40400000}
// PON_TEST: poke=0x002EEC64:{0|1} poke=0x0030FDE8:0x40410000 poke=0x4090013C:{0x40940000|0x40940000|0}
// PON_TEST: poke=0x40940064:{-1|0|3|-2} poke=0x40800314:{0|4|0|1} poke=0x40800418:{0|1}
// PON_TEST: stub=0x000B2155:{0x40420000|0} poke=0x002EEC50:{0|1}
PON_FUNC(0x0004047C) void SX2Game_LoadLevel(const char* name) {
    GamePointers* gp = g_gamePointers;
    gp->m_004 = 0;
    g_gamePointers->m_008 = 0.0f;
    g_2EF3D0 = 0x3500;
    g_2EF3D4 = 0x3000;
    if (gp->collisionWorld != NULL) {
        CollisionWorld_Destroy_001032DB(gp->collisionWorld);
        gp->collisionWorld = NULL;
    }
    if (g_flag_002EEC64 != 0)
        g_resourceManager_0030FDE8->Fn_0014A8B5(g_resourceManager_0030FDE8->Fn_0014F196(name, 0));
    else
        Level_Load_000C43E0(name, 1, false, 0, true, 0, false);
    gp->collisionWorld = CollisionWorld_Create_0010A5F9((SX2Level*)gp->m_13C);
    SX2Level* level = (SX2Level*)gp->m_13C;
    if (level != NULL && level->startSector == -1)
        level->startSector = 0;
    level = (SX2Level*)gp->m_13C;
    if (level != NULL)
        g_vp_002EEC5C->startSector = &level->sectors[level->startSector];
    level = (SX2Level*)gp->m_13C;
    if (level != NULL && level->startSector >= 0) {
        SX2GameActor* player;
        if (g_debugSettings->m_314 == 0) {
            player = SpawnActor_000B2155(0xE, level->startSector, &level->startPos, 1, 0, 0, NULL, 0);
            if (player != NULL)
                Actor_SetYaw_000ACA6C(player, ((SX2Level*)gp->m_13C)->startYaw, true, true);
            Actor_Fn_000AC56D(player, 1, true);
        } else if (g_debugSettings->m_314 == 4) {
            player = SpawnActor_000B2155(0xE, level->startSector, &level->startPos, 1, 0, 0, NULL, 0);
            if (player != NULL)
                Actor_SetYaw_000ACA6C(player, ((SX2Level*)gp->m_13C)->startYaw, true, true);
            Actor_Fn_000AC56D(player, 0x2B7D, true);
        }
    }
    if (g_debugSettings->m_418 != 0) {
        u8 saved = g_skipLevelLoad_002EEC50;
        g_skipLevelLoad_002EEC50 = 1;
        Level_Fn_000B1FE4((SX2Level*)gp->m_13C);
        g_skipLevelLoad_002EEC50 = saved;
    }
}

// ---- the game's RIM runner ---------------------------------------------------------------------
// Empty body: only the base destructor runs (MSVC also skipped the vptr store).
// PON_TEST: conv=thiscall ret=void
PON_FUNC(0x0004062C) CGameRimExecute::~CGameRimExecute() {
}

// Inline override that only calls the base (emitted with this file's vftable).
// PON_TEST: conv=thiscall args=ptr ret=void
PON_FUNC(0x00040631) void CGameRimExecute::Run(CRim* rim) {
    CRimExecute::Run(rim);
}

// ---- level and load point flags ----------------------------------------------------------------
// Sets the CSX3Player::m_flagsAC flags of the current level / load point and
// copies the flag set into the save game.
// PON_TEST: args=bool ret=void use=gp poke=0x002CF220:0x40200000
// PON_TEST: poke=0x40900120:{3|4|17|10|0} poke=0x40900124:{0|1|5|9|2}
PON_FUNC(0x00040636) void SX2Game_ApplyLoadpointFlags(bool skip) {
    if (skip)
        return;
    for (SX2LoadpointFlag* e = s_loadpointFlags; e < s_loadpointFlags + 25; e++) {
        if (e->level == g_gamePointers->level && e->loadpoint == g_gamePointers->loadpoint)
            g_pPlayer->m_flagsAC.Set(e->flag);
    }
    g_saveGame.flagsAC = g_pPlayer->m_flagsAC;
}

// At level 17, load point 5 (the end): flags 0x2A/0x2B, plus 0x2C/0x2F from
// difficulty 1, plus 0x2D/0x2E at difficulty 2 (hypothesis: completion rewards).
// PON_TEST: args=bool ret=void use=gp poke=0x40900120:{17|17|17|16} poke=0x40900124:{5|5|4|5}
// PON_TEST: poke=0x002EF598:{0|1|2|3|-1}
PON_FUNC(0x00040696) void SX2Game_ApplyEndingFlags(bool skip) {
    if (skip || g_gamePointers->level != 17 || g_gamePointers->loadpoint != 5)
        return;
    switch (g_difficulty_002EF598) {
    case 2:
        g_pPlayer->SetFlag98(0x2D);
        g_pPlayer->SetFlag98(0x2E);
        // fall through
    case 1:
        g_pPlayer->SetFlag98(0x2C);
        g_pPlayer->SetFlag98(0x2F);
        // fall through
    case 0:
        g_pPlayer->SetFlag98(0x2A);
        g_pPlayer->SetFlag98(0x2B);
        break;
    }
}

// The argument is not used (SaveGame_StoreLevelState passes the level index).
// PON_TEST: args=int ret=bool use=gp poke=0x40900120:{17|17|6|10|10|99|15} poke=0x40900124:{5|6|0|1|9|0|1}
PON_FUNC(0x00040713) u8 LoadpointKeepsWeapons(s32 unused) {
    s32 level = g_gamePointers->level;
    s32 loadpoint = g_gamePointers->loadpoint;
    if (level == 17 && loadpoint > 5)
        return false;
    for (s32 i = 0; i < 61; i++) {
        if (level == s_loadpointInfo[i].level && loadpoint == s_loadpointInfo[i].loadpoint)
            return s_loadpointInfo[i].keepsWeapons;
    }
    return false;
}

// The argument is not used (SaveGame_StoreLevelState passes the level index).
// PON_TEST: args=int ret=bool use=gp poke=0x40900120:{17|17|6|10|15|99|15} poke=0x40900124:{5|6|0|1|1|0|0}
PON_FUNC(0x0004075D) u8 LoadpointKeepsHealth(s32 unused) {
    s32 level = g_gamePointers->level;
    s32 loadpoint = g_gamePointers->loadpoint;
    if (level == 17 && loadpoint > 5)
        return false;
    for (s32 i = 0; i < 61; i++) {
        if (level == s_loadpointInfo[i].level && loadpoint == s_loadpointInfo[i].loadpoint)
            return s_loadpointInfo[i].keepsHealth;
    }
    return false;
}

// The progress value (CSX3Player::m_44) expected at the current level / load
// point; some load points accept the next value once the player reached it.
// Called by CSX3Player::ComputeValue44 (0x000481D9).
// PON_TEST: ret=int seeds=2048 poke=0x002CF220:0x40200000 poke=0x002EEC78:{0|1}
// PON_TEST: poke=0x40200044:{0|1|2|3|4|5|6|7|8|9|10|11|12|13|14|-1}
// PON_TEST: poke=0x002EEC54:{0x40900000|0x40910000|0x40920000|0x40930000|0x40940000|0x40950000|0x40960000|0x40970000|0x40980000|0x40990000|0x409A0000|0x409B0000|0x409C0000|0x409D0000|0x409E0000|0x409F0000|0x40A00000|0x40A10000}
// PON_TEST: poke=0x40900120:5 poke=0x40900124:0 poke=0x40910120:5 poke=0x40910124:1 poke=0x40920120:5 poke=0x40920124:2 poke=0x40930120:5 poke=0x40930124:5
// PON_TEST: poke=0x40940120:6 poke=0x40940124:0 poke=0x40950120:6 poke=0x40950124:2 poke=0x40960120:7 poke=0x40960124:0 poke=0x40970120:7 poke=0x40970124:1
// PON_TEST: poke=0x40980120:8 poke=0x40980124:0 poke=0x40990120:9 poke=0x40990124:0 poke=0x409A0120:10 poke=0x409A0124:4 poke=0x409B0120:11 poke=0x409B0124:0
// PON_TEST: poke=0x409C0120:17 poke=0x409C0124:6 poke=0x409D0120:3 poke=0x409D0124:0 poke=0x409E0120:5 poke=0x409E0124:3 poke=0x409F0120:6 poke=0x409F0124:1
// PON_TEST: poke=0x40A00120:8 poke=0x40A00124:1 poke=0x40A10120:12 poke=0x40A10124:0
PON_FUNC(0x000407A7) s32 LevelProgress() {
    s32 level = g_gamePointers->level;
    s32 loadpoint = g_gamePointers->loadpoint;
    s32 progress = 0;
    if (level == 17 && loadpoint > 5)
        return 15;
    for (SX2LoadpointInfo* e = s_loadpointInfo; e < s_loadpointInfo + 61; e++) {
        if (level == e->level && loadpoint == e->loadpoint)
            progress = e->progress;
    }
    if (level == 5) {
        if (loadpoint == 0) {
            s32 value = g_pPlayer->m_44;
            progress = value == 1;
            if (value == 0 && g_progressSeen_002EEC78)
                progress = 1;
            g_progressSeen_002EEC78 = 1;
            return progress;
        }
        if (loadpoint == 1) {
            progress = 1;
            if (g_pPlayer->m_44 == 1)
                progress = 2;
        } else if (loadpoint == 2) {
            progress = 2;
            if (g_pPlayer->m_44 == 2)
                progress = 3;
        } else if (loadpoint == 5) {
            progress = 3;
            if (g_pPlayer->m_44 == 3)
                progress = 4;
        }
    } else if (level == 6) {
        if (loadpoint == 0) {
            s32 value = g_pPlayer->m_44;
            progress = 4;
            if (value == 4)
                progress = 5;
            if (value == 5)
                return 6;
        } else if (loadpoint == 2) {
            progress = 6;
            if (g_pPlayer->m_44 == 6)
                progress = 7;
        }
    } else if (level == 7) {
        if (loadpoint == 0) {
            progress = 7;
            if (g_pPlayer->m_44 == 7)
                progress = 8;
        } else if (loadpoint == 1) {
            s32 value = g_pPlayer->m_44;
            progress = 8;
            if (value == 8)
                progress = 9;
            if (value == 9)
                progress = 10;
        }
    } else if (level == 8) {
        if (loadpoint == 0) {
            progress = 10;
            if (g_pPlayer->m_44 == 10)
                progress = 11;
        }
    } else if (level == 9) {
        if (loadpoint == 0) {
            progress = 11;
            if (g_pPlayer->m_44 == 11)
                progress = 12;
        }
    } else if (level == 10) {
        s32 value = g_pPlayer->m_44;
        progress = 12;
        if (value == 12)
            progress = 13;
        if (value == 13)
            progress = 14;
    } else if (level == 11) {
        if (loadpoint == 0) {
            progress = 14;
            if (g_pPlayer->m_44 == 14)
                progress = 15;
        }
    }
    return progress;
}

// ---- save game records of the level transitions ---------------------------------------------------
// Level records 18 (from level 9) and 20 (from level 11) are redirected to
// record 34 while CSX3Player's bits 24/28 are kept aside (m_178); entering
// level 11/12 load point 0 restores them. Hypothesis: a detour level.
// PON_TEST: args=ptr ret=void use=gp seeds=256 poke=0x40000100:{18|20|5|7}
// PON_TEST: poke=0x002EFCD8:{0|1} poke=0x40900120:{9|11|10|11|12|5} poke=0x40900124:{0|0|1}
// PON_TEST: poke=0x002F04D0:{0|0x1F|3} poke=0x002F04D4:{3|0|0x1F} poke=0x002EFCD0:int poke=0x002EFCD4:int
PON_FUNC(0x0004097E) void SaveGame_RedirectLevel(s32* levelIndex) {
    if (*levelIndex == 18) {
        if (g_saveGame.m_178 == 0) {
            if (g_gamePointers->level != 9 || g_gamePointers->loadpoint != 0)
                return;
            if (g_saveGame.m_970 == 0 || g_saveGame.m_970 == 0x1F) {
                g_saveGame.m_970 = 0;
                goto done;
            }
            g_saveGame.m_170 = 0;
            g_saveGame.m_178 = 1;
        }
        *levelIndex = 34;
    } else if (*levelIndex == 20) {
        if (g_saveGame.m_178 == 0) {
            if (g_gamePointers->level != 11 || g_gamePointers->loadpoint != 0)
                return;
            if (g_saveGame.m_974 == 0 || g_saveGame.m_974 == 0x1F) {
                g_saveGame.m_974 = 0;
                goto done;
            }
            g_saveGame.m_174 = 0;
            g_saveGame.m_178 = 1;
        }
        *levelIndex = 34;
    } else {
        if (g_saveGame.m_178 == 0)
            return;
        s32 level = g_gamePointers->level;
        if (level == 11 && g_gamePointers->loadpoint == 0) {
            g_saveGame.m_970 = g_saveGame.m_170;
            g_saveGame.m_178 = 0;
            return;
        }
        if (level == 12 && g_gamePointers->loadpoint == 0) {
            g_saveGame.m_974 = g_saveGame.m_174;
            g_saveGame.m_178 = 0;
            return;
        }
        if (level != 10 && level != 11)
            g_saveGame.m_178 = 0;
    }
done:
    if (g_saveGame.m_178 != 0)
        g_saveOnLoad_002EEC90 = 0;
}

// Stores the current level record (and the difficulty) in the save game,
// except on level 19, load point 1.
// PON_TEST: ret=void use=gp poke=0x002EED64:{-1|0|5|33} poke=0x40900120:{19|19|5} poke=0x40900124:{1|2|1}
// PON_TEST: poke=0x002EED60:0x40100000
PON_FUNC(0x00040A9C) void SaveGame_StoreLevel() {
    if (g_levelIndex_002EED64 == -1)
        return;
    if (g_gamePointers->level == 19 && g_gamePointers->loadpoint == 1)
        return;
    g_saveGame.m_19C = g_difficulty_002EF598;
    memcpy(&g_saveGame.levels[g_levelIndex_002EED64], g_levelSave_002EED60, sizeof(SaveGameLevelSpecific));
}

// Clears the current level record (no pending level) and resets the difficulty to 1.
// PON_TEST: ret=void poke=0x002EED60:0x40100000
PON_FUNC(0x00040AEA) void SaveGameLevel_Reset() {
    memset(g_levelSave_002EED60, 0, sizeof(SaveGameLevelSpecific));
    g_levelSave_002EED60->m_00 = -1;
    g_levelSave_002EED60->m_02 = -1;
    g_difficulty_002EF598 = 1;
}

// On level 19, load point 2: restores the difficulty and the record of the
// level to load (level2/loadpoint2 unless level2 is -1). Elsewhere a pending
// level moves to m_04/m_06.
// PON_TEST: args={3|5|1},{0|1},{-1|-1|7},int ret=void use=gp poke=0x40900120:{19|19|5} poke=0x40900124:{2|2|1}
// PON_TEST: poke=0x002EED60:0x40100000 poke=0x40100000:{0xFFFF|0x50005|0} stub=0x0003BBE8:{-1|0|3|50}
PON_FUNC(0x00040B1D) void SaveGame_RestoreLevel(s32 level, s32 loadpoint, s32 level2, s32 loadpoint2) {
    if (level2 != -1) {
        level = level2;
        loadpoint = loadpoint2;
    }
    if (g_gamePointers->level == 19 && g_gamePointers->loadpoint == 2) {
        if (level == 3 && loadpoint == 0)
            g_difficulty_002EF598 = 1;
        else
            g_difficulty_002EF598 = g_saveGame.m_19C;
        s32 index = LevelLookup_0003BBE8(level, loadpoint, 0);
        if (index >= 0)
            memcpy(g_levelSave_002EED60, &g_saveGame.levels[index], sizeof(SaveGameLevelSpecific));
    } else if (g_levelSave_002EED60->m_00 != -1) {
        g_levelSave_002EED60->m_04 = g_levelSave_002EED60->m_00;
        g_levelSave_002EED60->m_06 = g_levelSave_002EED60->m_02;
        g_levelSave_002EED60->m_00 = -1;
        g_levelSave_002EED60->m_02 = -1;
    }
}

// ---- viewport extras ---------------------------------------------------------------------------
// PON_TEST: conv=thiscall ret=ptr
PON_FUNC(0x00040BD0) SX2ViewExtras::SX2ViewExtras() {
}

// ---- pads ---------------------------------------------------------------------------------------
// PON_TEST: ret=void
PON_FUNC(0x00040C29) void SX2Game_ClearPadInput() {
    for (s32 i = 0; i < 2; i++) {
        g_padInput_002EED68[i].m_00 = 0;
        g_padInput_002EED68[i].m_08 = 0;
    }
    Pad_SavePrevious_0003A669(g_pads_00310188[0]);
    Pad_SavePrevious_0003A669(g_pads_00310188[1]);
}

// Turns pad `pad`'s input into the camera-relative input of a pad-controlled
// actor; without one (or with gamepointers flag 0x10) the input is cleared.
// PON_TEST: args=ptr,{0|1} ret=void use=gp use=dbg use=vp seeds=96 poke=0x002EECBC:{1|2|0}
// PON_TEST: poke=0x4000018A:{2|0|2|3} poke=0x40900000:{0|0x10|0} poke=0x408802AC:{0x40300000|0}
// PON_TEST: poke=0x408002FC:{0|1}
PON_FUNC(0x00040C5A) void SX2Game_UpdatePadInput(SX2GameActor* actor, s32 pad) {
    if (g_frameStep_002EECBC != 1)
        Pad_SavePrevious_0003A669(g_pads_00310188[pad]);
    if ((actor->flags8A & 2) && !(g_gamePointers->m_000 & 0x10)) {
        f32 actorYaw = Mat4_Heading_000680A4(&actor->ai->matrix);
        SX2CamBlender* blender = g_vp_002EEC5C->blender;
        x87 cameraYaw = blender != NULL ? Mat4_Heading_000680A4(&blender->m_08) + (x87)180.0f : (x87)0.0f;
        if (g_debugSettings->m_2FC != 0) {
            // A plain 16-float copy (the original copies with rep movsd, not
            // with Mat4's out-of-line copy constructor).
            struct Floats16 {
                f32 m[16];
            } camera = *(const Floats16*)&g_vp_002EEC5C->cameraMatrix;
            Mat4_InvertCamera_00068493((Mat4*)&camera);
            cameraYaw = Mat4_Heading_000680A4((Mat4*)&camera) + (x87)180.0f;
        }
        PadInput_Update_0008228F(g_pads_00310188[pad], &g_padInput_002EED68[pad], false, (f32)cameraYaw, actorYaw,
                                 actor->ai);
    } else {
        if (g_frameStep_002EECBC != 1)
            Pad_SavePrevious_0003A669(g_pads_00310188[pad]);
        memset(&g_padInput_002EED68[pad], 0, sizeof(SX2PadInput));
    }
}

// ---- frame timing -------------------------------------------------------------------------------
// Number of update steps for this frame (at most 3): below the target rate an
// extra step every frame (under 2/3 of it) or every second frame. *steps gets
// the same count; at other refresh rates than 60 Hz the returned count follows
// the accumulated frame time instead. Hypothesis: catch-up for slow frames.
// The final clamp of *steps is reachable only when `steps` aliases the frame
// time it adds to (0x002EECB0), as one test value does.
// PON_TEST: args=bool,{0x40000100|0x40000100|0x002EECB0} ret=int use=dbg use=vp seeds=128 poke=0x40800144:{0|0|0|1}
// PON_TEST: poke=0x002EECB4:{0x42700000|0x41F00000|0x42480000} poke=0x002EECCC:{0x41F00000|0x42700000|0x41A00000|0x42300000|0x7FC00000}
// PON_TEST: poke=0x002EECA4:{0x3C888889|0x3D088889|0x3D23D70A} poke=0x002EECA8:{0x42700000|0x42480000|0x7FC00000}
// PON_TEST: poke=0x002EECAC:int poke=0x002EECB8:{0|0x3F400000|0x3E800000|0x3F7FFFFF} poke=0x408802B0:float
PON_FUNC(0x00040D80) s32 SX2Game_FrameSteps(bool noCatchUp, s32* steps) {
    g_frameTimeAcc_002EECB0 = g_frameTime_002EECA4;
    *steps = 1;
    if (g_debugSettings->m_144 == 0 && g_targetFps_002EECB4 - 1.0f > g_fps_002EECCC && !noCatchUp) {
        if (g_targetFps_002EECB4 * 0.6666667f - 1.0f > g_fps_002EECCC) {
            g_frameTimeAcc_002EECB0 = g_frameTimeAcc_002EECB0 + g_frameTime_002EECA4;
            ++*steps;
        } else {
            g_halfSteps_002EECAC++;
            g_frameTimeAcc_002EECB0 = g_frameTime_002EECA4 * 0.5f + g_frameTimeAcc_002EECB0;
            if (g_halfSteps_002EECAC & 1)
                ++*steps;
        }
    }
    s32 count;
    if (g_refreshRate_002EECA8 == 60.0f) {
        count = *steps;
    } else {
        f32 t = g_frameTimeAcc_002EECB0 * 0.5f + g_stepFraction_002EECB8;
        count = (s32)t;
        g_stepFraction_002EECB8 = t - (f32)count;
    }
    if (count > 3)
        count = 3;
    if (*steps > 3)
        *steps = 3;
    g_2EECC8 = g_vp_002EEC5C->dt * 0.5f;
    g_2EECC4 = g_vp_002EEC5C->dt / g_frameTime_002EECA4 * g_frameTimeAcc_002EECB0 * 0.5f;
    return count;
}

// ---- weapon swooshes and attached effects ------------------------------------------------------
// Fades the 64 segments of a weapon's or projectile's swoosh trail and, unless
// the trail must not grow, adds a segment between its two bone points ("BRPs").
// mode 1 also lets fading segments sink. Returns -1 when there is nothing to draw.
// Ribbons: 0x40130000 (mixed), 0x40190000 (all 64 segments fading: overflow),
// 0x401A0000 (no segment fading).
// PON_TEST: args=ptr,{0|0|1} ret=int seeds=192 poke=0x40000538:{0|0x40100000} poke=0x4000053C:0x40110000
// PON_TEST: poke=0x40000244:0x40120000 poke=0x4012002C:{0xD0|0xDA|0xF4|0xF5|0x4A} poke=0x40000188:{0|0|4}
// PON_TEST: poke=0x40100070:{0x40130000|0x40190000|0x401A0000|0} poke=0x40110130:{0x40130000|0x40190000|0x401A0000|0}
// PON_TEST: poke=0x4013000C:5 poke=0x4019000C:5 poke=0x401A000C:5
// PON_TEST: stub=0x0012CEFC:{0x40140000|0x40140000|0} poke=0x401400C8:{8|40|1} poke=0x40130008:{0|4|-1}
// PON_TEST: stub=0x00049856:{1|0|1} stub=0x00049764:{1|0} poke=0x400004F4:{0x40150000|0x40150000|0}
// PON_TEST: poke=0x4015008A:{4|4|0} poke=0x40130010:{3|3|-1} poke=0x401A0010:3 poke=0x40150178:0x40160000
// PON_TEST: poke=0x401606D4:0x40170000 poke=0x40170034:0x40180000 poke=0x40180002:{7|7|3} poke=0x401601F4:{1|1|2}
// PON_TEST: poke=0x40160260:{0x43480000|0x42C80000} stub=0x000AF258:{1|1|1|0|1|0}
// PON_TEST: poke=0x40130620:{0x3F800000|0|0x3E800000} poke=0x40130630:{0|0x3F000000}
// PON_TEST: poke=0x40130640:{0x3F000000|0|0x7FC00000}
// PON_TEST: poke=0x40190620:0x3F000000 poke=0x40190630:0x3F000000 poke=0x40190640:0x3F000000 poke=0x40190650:0x3F000000 poke=0x40190660:0x3F000000 poke=0x40190670:0x3F000000
// PON_TEST: poke=0x40190680:0x3F000000 poke=0x40190690:0x3F000000 poke=0x401906A0:0x3F000000 poke=0x401906B0:0x3F000000 poke=0x401906C0:0x3F000000 poke=0x401906D0:0x3F000000
// PON_TEST: poke=0x401906E0:0x3F000000 poke=0x401906F0:0x3F000000 poke=0x40190700:0x3F000000 poke=0x40190710:0x3F000000 poke=0x40190720:0x3F000000 poke=0x40190730:0x3F000000
// PON_TEST: poke=0x40190740:0x3F000000 poke=0x40190750:0x3F000000 poke=0x40190760:0x3F000000 poke=0x40190770:0x3F000000 poke=0x40190780:0x3F000000 poke=0x40190790:0x3F000000
// PON_TEST: poke=0x401907A0:0x3F000000 poke=0x401907B0:0x3F000000 poke=0x401907C0:0x3F000000 poke=0x401907D0:0x3F000000 poke=0x401907E0:0x3F000000 poke=0x401907F0:0x3F000000
// PON_TEST: poke=0x40190800:0x3F000000 poke=0x40190810:0x3F000000 poke=0x40190820:0x3F000000 poke=0x40190830:0x3F000000 poke=0x40190840:0x3F000000 poke=0x40190850:0x3F000000
// PON_TEST: poke=0x40190860:0x3F000000 poke=0x40190870:0x3F000000 poke=0x40190880:0x3F000000 poke=0x40190890:0x3F000000 poke=0x401908A0:0x3F000000 poke=0x401908B0:0x3F000000
// PON_TEST: poke=0x401908C0:0x3F000000 poke=0x401908D0:0x3F000000 poke=0x401908E0:0x3F000000 poke=0x401908F0:0x3F000000 poke=0x40190900:0x3F000000 poke=0x40190910:0x3F000000
// PON_TEST: poke=0x40190920:0x3F000000 poke=0x40190930:0x3F000000 poke=0x40190940:0x3F000000 poke=0x40190950:0x3F000000 poke=0x40190960:0x3F000000 poke=0x40190970:0x3F000000
// PON_TEST: poke=0x40190980:0x3F000000 poke=0x40190990:0x3F000000 poke=0x401909A0:0x3F000000 poke=0x401909B0:0x3F000000 poke=0x401909C0:0x3F000000 poke=0x401909D0:0x3F000000
// PON_TEST: poke=0x401909E0:0x3F000000 poke=0x401909F0:0x3F000000 poke=0x40190A00:0x3F000000 poke=0x40190A10:0x3F000000 poke=0x401A0620:0 poke=0x401A0630:0
// PON_TEST: poke=0x401A0640:0 poke=0x401A0650:0 poke=0x401A0660:0 poke=0x401A0670:0 poke=0x401A0680:0 poke=0x401A0690:0
// PON_TEST: poke=0x401A06A0:0 poke=0x401A06B0:0 poke=0x401A06C0:0 poke=0x401A06D0:0 poke=0x401A06E0:0 poke=0x401A06F0:0
// PON_TEST: poke=0x401A0700:0 poke=0x401A0710:0 poke=0x401A0720:0 poke=0x401A0730:0 poke=0x401A0740:0 poke=0x401A0750:0
// PON_TEST: poke=0x401A0760:0 poke=0x401A0770:0 poke=0x401A0780:0 poke=0x401A0790:0 poke=0x401A07A0:0 poke=0x401A07B0:0
// PON_TEST: poke=0x401A07C0:0 poke=0x401A07D0:0 poke=0x401A07E0:0 poke=0x401A07F0:0 poke=0x401A0800:0 poke=0x401A0810:0
// PON_TEST: poke=0x401A0820:0 poke=0x401A0830:0 poke=0x401A0840:0 poke=0x401A0850:0 poke=0x401A0860:0 poke=0x401A0870:0
// PON_TEST: poke=0x401A0880:0 poke=0x401A0890:0 poke=0x401A08A0:0 poke=0x401A08B0:0 poke=0x401A08C0:0 poke=0x401A08D0:0
// PON_TEST: poke=0x401A08E0:0 poke=0x401A08F0:0 poke=0x401A0900:0 poke=0x401A0910:0 poke=0x401A0920:0 poke=0x401A0930:0
// PON_TEST: poke=0x401A0940:0 poke=0x401A0950:0 poke=0x401A0960:0 poke=0x401A0970:0 poke=0x401A0980:0 poke=0x401A0990:0
// PON_TEST: poke=0x401A09A0:0 poke=0x401A09B0:0 poke=0x401A09C0:0 poke=0x401A09D0:0 poke=0x401A09E0:0 poke=0x401A09F0:0
// PON_TEST: poke=0x401A0A00:0 poke=0x401A0A10:0
PON_FUNC(0x00040EC2) s32 Swoosh_Update(SX2GameActor* actor, s32 mode) {
    SX2Ribbon* ribbon;
    if (actor->fx438 == NULL) {
        if (actor->desc->type == 0xF4)
            return -1;
        ribbon = actor->fx43C->ribbon;
    } else {
        if (actor->desc->type == 0xF5)
            return -1;
        ribbon = actor->fx438->ribbon;
    }
    if (ribbon == NULL)
        return -1;
    SX2RibbonDef* def = RibbonDef_Find_0012CEFC(ribbon->defId);
    if (def == NULL)
        return -1;
    BOOL noNewSegment = FALSE;
    BOOL startFaded = FALSE;
    if (Weapon_IsGun(actor->desc->type, FALSE)) {
        SX2GameActor* owner = actor->owner;
        if (owner == NULL)
            return -1;
        if (!(owner->flags8A & 4))
            noNewSegment = TRUE;
        if (ribbon->anim >= 0 && mode == 0) {
            SX2AI* ai = owner->ai;
            if (ai != NULL && ai->anim != NULL && ai->anim->m_34 != NULL &&
                *(s16*)(ai->anim->m_34 + 2) != ribbon->anim && (ai->m_1F4 <= 1 || ai->m_260 > 180.0f))
                startFaded = TRUE;
        }
    } else if (!Weapon_IsBullet(actor->desc->type, FALSE)) {
        return -1;
    }
    if (actor->flags88 & 4)
        noNewSegment = TRUE;
    Vec3 a, b;
    if (!Actor_GetBrp_000AF258(actor, ribbon->brpA, &a, 0)) {
        RimTrace("BRPS ARE BROKEN: %s was expecting %d\n", actor->desc->name, ribbon->brpA);
        if (!Actor_GetBrp_000AF258(actor, 0, &a, 0))
            noNewSegment = TRUE;
    }
    if (!Actor_GetBrp_000AF258(actor, ribbon->brpB, &b, 0)) {
        RimTrace("BRPS ARE BROKEN: %s was expecting %d\n", actor->desc->name, ribbon->brpB);
        s32 last = *(u16*)(*(u8**)(actor->desc->m_48 + 0x40) + 0x40) - 1;
        if (!Actor_GetBrp_000AF258(actor, last, &b, 0))
            noNewSegment = TRUE;
    }
    s32 active = 0;
    s32 newIndex = 0;
    s32 frames = def->fadeFrames;
    if (ribbon->fadeFrames > 0)
        frames = ribbon->fadeFrames;
    if (frames >= 32)
        frames = 32;
    for (s32 i = 0; i < 64; i++) {
        Vec4* colour = &ribbon->colours[i];
        Vec4* fade = &ribbon->fades[i];
        if (colour->w > 0.0f) {
            active++;
            f32 step = 0.0f - 1.0f / (f32)frames;
            fade->x = fade->x - step;
            fade->z = fade->z - step;
            if (fade->x < 0.0f)
                fade->x = 0.0f;
            if (fade->z < 0.0f)
                fade->z = 0.0f;
            if (fade->x > 1.0f)
                fade->x = 1.0f;
            if (fade->z > 1.0f)
                fade->z = 1.0f;
            Vec4 d = def->endColour;
            d.x = (d.x - def->startColour.x) * step;
            d.y = (d.y - def->startColour.y) * step;
            d.z = (d.z - def->startColour.z) * step;
            d.w = (d.w - def->startColour.w) * step;
            colour->x = colour->x - d.x;
            colour->y = colour->y - d.y;
            colour->z = colour->z - d.z;
            colour->w = colour->w - d.w;
            Colour_Clamp(colour, 1.0f);
            if (mode == 1) {
                f32 drop = (1.0f - colour->w) * 15.0f;
                ribbon->segs[i].a.y = ribbon->segs[i].a.y - drop;
                ribbon->segs[i].b.y = ribbon->segs[i].b.y - drop;
            }
        } else if (!noNewSegment && newIndex == 0) {
            active++;
            ribbon->segs[i].a = a;
            ribbon->segs[i].b = b;
            newIndex = i + 1;
            fade->x = 0.0f;
            fade->y = 0.0f;
            fade->z = 0.0f;
            fade->w = 1.0f;
            colour->Copy_00038C0C(&def->startColour);
            if (startFaded == TRUE)
                colour->w = 0.0f;
        }
    }
    if (active >= 64) {
        RimTrace("SWOOSH not fading fast enough, buffer overflow\n");
        return -1;
    }
    if (newIndex >= active)
        newIndex = 0;
    if (active > 1)
        Swoosh_Draw_00167840(active, ribbon->segs, ribbon->colours, ribbon->fades, def, newIndex);
    return 0;
}

// Clears +0x178 of every effect of the manager at 0x0030F894.
// PON_TEST: ret=void poke=0x0030F894:0x40100000 stub=0x001305F3:{0x40110000|0}
// PON_TEST: poke=0x40110170:{0x40120000|0} poke=0x40120170:0 poke=0x40120178:{0|7} poke=0x40110178:{7|0}
PON_FUNC(0x0004134C) void SX2Game_ClearEffectLinks() {
    for (SX2Effect* e = g_effects_0030F894->First_001305F3(); e != NULL;) {
        SX2Effect* next = e->next;
        if (e->m_178 != NULL)
            e->m_178 = NULL;
        e = next;
    }
}

// Effects attached to actors: the player's aim-point markers (effect 0x3A5,
// red for the right hand, blue for the left) and the muzzle effects of weapon
// type 0xB2, the two effects of each actor's +0x438 block, the actor's twelve
// weaponFX effects, and for attached weapons (categories 0xD/0x11) their
// position, the laser sight effects 0x1AD7/0x1AD8 of types 0x170/0x171
// (hypothesis) and their other effects.
// PON_TEST: ret=void seeds=1024 use=gp use=dbg poke=0x002EED30:{0|0|0|1} poke=0x4090014C:0x40A00000
// PON_TEST: poke=0x40900144:{0x40A00000|0x40A00000|0} poke=0x40A00080:{0|0x40A10000} poke=0x40A10080:0 poke=0x40A103EC:0
// PON_TEST: poke=0x408002DC:{1|1|0} poke=0x4080031C:{1|0} poke=0x40A00420:{0x40B00000|0} poke=0x40A0041C:{0x40B10000|0}
// PON_TEST: poke=0x40B003E8:{1|0} poke=0x40B103E8:{1|1|0} poke=0x40A003E0:{0|1} poke=0x40A003E4:{0|1}
// PON_TEST: poke=0x40A0016C:0x40C00000 poke=0x40B0043C:0x40B20000 poke=0x40B1043C:0x40B20000 poke=0x40B20128:0x40B30000
// PON_TEST: poke=0x40A00144:0x40D00000 poke=0x40D0002C:{0xB2|0xB2|0x10} poke=0x40A0043C:{0x40E00000|0}
// PON_TEST: poke=0x40E00018:{3|-1} poke=0x40E0001A:{-1|5} poke=0x40E0001C:-1 poke=0x40E000A8:{0x40F00000|0}
// PON_TEST: poke=0x002EF590:0x40880000 poke=0x408802AC:0x40890000 stub=0x00054C97:{0|0x40F10000}
// PON_TEST: stub=0x00138049:{0x40F20000|0} poke=0x002EF3E0:0x00138049
// PON_TEST: poke=0x40A00438:{0x40F30000|0} poke=0x40F30000:{0x40F40000|0} poke=0x40F30004:{0x40F40000|0}
// PON_TEST: poke=0x40F40180:{0|1} poke=0x40F401AA:{-1|0} poke=0x40E00064:{0x40F40000|0} poke=0x40E00068:{0x40F40000|0}
// PON_TEST: poke=0x40A003EC:{0x41000000|0} poke=0x41000080:{0x41010000|0} poke=0x41010080:0
// PON_TEST: poke=0x41000088:{0|4|0} poke=0x41010088:{0|0|4} poke=0x4100043C:{0x41100000|0x41100000|0} poke=0x4101043C:0x41100000
// PON_TEST: poke=0x41000144:0x41200000 poke=0x41010144:0x41210000 poke=0x41200028:{0xD|0x11|1} poke=0x41210028:0x11
// PON_TEST: poke=0x4120002C:{0x170|0x171|0xBB|0x10} poke=0x4121002C:{0x171|0x170}
// PON_TEST: poke=0x410003F4:{0x41300000|0} poke=0x410103F4:0x41300000 poke=0x4130008A:{0|4} poke=0x41300088:{0|0x10}
// PON_TEST: poke=0x41300178:0x41310000 poke=0x413105D6:{8|0} poke=0x4130016C:0x41320000 poke=0x41320344:{1|0}
// PON_TEST: poke=0x413201B4:{0x41330000|0} stub=0x000AF083:{1|0} poke=0x4100008B:{2|2|0} out=0x00138049:7:{0x40F40000|0|0x40F40000}
// PON_TEST: poke=0x41100174:{0|0x40F40000} poke=0x41100178:{0x40F40000|0} poke=0x41100108:{0x40F40000|0}
// PON_TEST: poke=0x41100020:{2|-1} poke=0x41100022:-1 poke=0x411000B8:{0x40F40000|0}
PON_FUNC(0x00041375) void SX2Game_UpdateActorEffects() {
    if (g_platformFlags_002EED30 & 1)
        return;
    SX2GameActor* actor = (SX2GameActor*)g_gamePointers->m_14C;
    while (actor != NULL) {
        SX2GameActor* next = actor->next;
        if (actor == (SX2GameActor*)g_gamePointers->playerActor) {
            if (g_debugSettings->m_2DC != 0 && g_debugSettings->m_31C != 0) {
                SX2GameActor* weapon = actor->rightHand;
                if (weapon != NULL && weapon->m_3E8 != 0) {
                    Vec3* pos = &actor->brain->aimPoint;
                    Vec3 v;
                    if (actor->m_3E0 == 0) {
                        f32 dy = pos->y - actor->pos.y;
                        v.z = pos->z - actor->pos.z;
                        v.x = pos->x - actor->pos.x;
                        v.y = 0.0f;
                        v.Normalize_00023E46();
                        f32 range = *(f32*)(actor->rightHand->fx43C->weaponStats + 0x18);
                        v.x = actor->pos.x + v.x * range;
                        v.y = actor->pos.y + dy;
                        v.z = actor->pos.z + v.z * range;
                        pos = &v;
                    }
                    SX2Effect* e = g_pfnEffect_002EF3E0(0x3A5, pos, 0, 0, NULL, 0, NULL, NULL);
                    if (e != NULL) {
                        f32 size = actor->rightHand->fx43C->size * 0.04125f;
                        e->SetScale_00130474(size, size, 0);
                        Vec4 colour = {1.0f, 0.0f, 0.0f, 0.0f};
                        e->SetColour_0013051E(&colour, 1);
                    }
                }
                weapon = actor->leftHand;
                if (weapon != NULL && weapon->m_3E8 != 0) {
                    Vec3* pos = &actor->brain->aimPoint;
                    Vec3 v;
                    if (actor->m_3E4 == 0) {
                        f32 dy = pos->y - actor->pos.y;
                        v.z = pos->z - actor->pos.z;
                        v.x = pos->x - actor->pos.x;
                        v.y = 0.0f;
                        v.Normalize_00023E46();
                        f32 range = *(f32*)(actor->leftHand->fx43C->weaponStats + 0x18);
                        v.x = actor->pos.x + v.x * range;
                        v.y = actor->pos.y + dy;
                        v.z = actor->pos.z + v.z * range;
                        pos = &v;
                    }
                    SX2Effect* e = g_pfnEffect_002EF3E0(0x3A5, pos, 0, 0, NULL, 0, NULL, NULL);
                    if (e != NULL) {
                        f32 size = actor->leftHand->fx43C->size * 0.04125f;
                        e->SetScale_00130474(size, size, 0);
                        Vec4 colour = {0.0f, 0.0f, 1.0f, 0.0f};
                        e->SetColour_0013051E(&colour, 1);
                    }
                }
            }
            SX2WeaponFX* fx = actor->fx43C;
            if (fx != NULL && actor->desc->type == 0xB2) {
                Vec3 p = fx->offset;
                const Mat4* m = &actor->matrix;
                u8* camera = Blender_Find_00054C97(g_viewports_002EF590->blender, 0xC, false, 1.0f);
                if (camera != NULL)
                    m = (const Mat4*)(camera + 0xA5);
                p.x = m->m[12] + p.x;
                p.y = m->m[13] + p.y;
                p.z = m->m[14] + p.z;
                for (s32 i = 0; actor->fx43C->effectIds[i] != -1; i++) {
                    SX2Effect* e = actor->fx43C->effects[i];
                    if (e != NULL) {
                        e->SetMatrix_001303F6(m, 0);
                        actor->fx43C->effects[i]->SetPos_00130131(&p, 2);
                        actor->fx43C->effects[i]->SetSector_00130511(actor->sector);
                    }
                }
            }
        }
        if (actor->fx438 != NULL) {
            SX2Effect* e = actor->fx438->m_00;
            if (e != NULL && (e->m_180 == 0 || e->m_1AA == -1)) {
                e->SetMatrix_001303F6(&actor->matrix, 0);
                actor->fx438->m_00->SetPos_0012FF28(&actor->pos, 0);
                actor->fx438->m_00->SetSector_00130511(actor->sector);
            }
            e = actor->fx438->m_04;
            if (e != NULL && (e->m_180 == 0 || e->m_1AA == -1)) {
                e->SetMatrix_001303F6(&actor->matrix, 0);
                actor->fx438->m_04->SetPos_0012FF28(&actor->pos, 0);
                actor->fx438->m_04->SetSector_00130511(actor->sector);
            }
        }
        if (actor->fx43C != NULL) {
            for (s32 i = 0; i < 12; i++) {
                SX2Effect* e = actor->fx43C->m_64[i];
                if (e != NULL && (e->m_180 == 0 || e->m_1AA == -1)) {
                    e->SetPos_00130131(&actor->pos, 0);
                    actor->fx43C->m_64[i]->SetSector_00130511(actor->sector);
                }
            }
        }
        for (SX2GameActor* child = actor->children; child != NULL;) {
            SX2GameActor* childNext = child->next;
            if (child->flags88 & 4) {
                SX2WeaponFX* fx = child->fx43C;
                if (fx != NULL) {
                    if (fx->m_174 != NULL)
                        fx->m_174->Stop_0013054B(1);
                    if (child->fx43C->m_178 != NULL)
                        child->fx43C->m_178->Stop_0013054B(1);
                }
            } else if (child->fx43C != NULL &&
                       (child->desc->category == 0xD || child->desc->category == 0x11)) {
                SX2GameActor* owner = child->owner;
                if (owner != NULL && !(owner->flags8A & 4)) {
                    child->matrix = owner->matrix;
                    child->pos.x = owner->matrix.m[12];
                    child->pos.y = owner->matrix.m[13];
                    child->pos.z = owner->matrix.m[14];
                    child->pos.y = (f32)(Actor_EyeHeight_0002276B(owner) + (x87)child->pos.y);
                    child->matrix.m[13] = (f32)(Actor_EyeHeight_0002276B(owner) + (x87)child->matrix.m[13]);
                }
                SX2WeaponFX* fx = child->fx43C;
                Vec3 p;
                p.x = child->matrix.m[12] + fx->offset.x;
                p.y = child->matrix.m[13] + fx->offset.y;
                p.z = child->matrix.m[14] + fx->offset.z;
                s32 type = child->desc->type;
                if (type == 0x170 || type == 0x171) {
                    if (type == 0x170)
                        p.z = p.z - 40.0f;
                    else
                        p.z = p.z - 20.0f;
                    p.y = p.y + 5.0f;
                    owner = child->owner;
                    if (owner != NULL && !(owner->flags88 & 0x10) && (owner->ai->flags5D6 & 8)) {
                        if (fx->m_174 != NULL) {
                            fx->m_174->Stop_0013054B(1);
                            child->fx43C->m_174 = NULL;
                        }
                        if (child->fx43C->m_178 != NULL) {
                            child->fx43C->m_178->Stop_0013054B(1);
                            child->fx43C->m_178 = NULL;
                        }
                        bool keepLength = false;
                        Vec3 t;
                        if (Actor_UsesAimPoint_000AF083(child->owner)) {
                            SX2Brain* brain = child->owner->brain;
                            if (!brain->hasAimPoint)
                                goto effects;
                            t = brain->aimPoint;
                            if (child->flags8B & 2)
                                keepLength = true;
                        } else {
                            SX2GameActor* target = child->owner->brain->target;
                            if (target == NULL)
                                goto effects;
                            t = target->pos;
                            if (child->flags8B & 2)
                                keepLength = true;
                            t.y = (f32)(Actor_EyeHeight_0002276B(child->owner) + (x87)t.y);
                        }
                        {
                            Mat4 m;
                            m = child->matrix;
                            t.x = t.x - p.x;
                            t.y = t.y - p.y;
                            t.z = t.z - p.z;
                            if (!keepLength) {
                                t.Normalize_00023E46();
                                m.m[8] = t.x;
                                m.m[9] = t.y;
                                m.m[10] = t.z;
                            }
                            if (child->fx43C->m_174 == NULL)
                                g_pfnEffect_002EF3E0(0x1AD7, &p, 0, 0, &m, 0x48000000, child->owner->sector,
                                                     &child->fx43C->m_174);
                            if (child->fx43C->m_178 == NULL)
                                g_pfnEffect_002EF3E0(0x1AD8, &p, 0, 0, &m, 0x48000000, child->owner->sector,
                                                     &child->fx43C->m_178);
                        }
                        if (child->fx43C->m_174 != NULL) {
                            child->fx43C->m_174->SetPos_00130131(&p, 0);
                            child->fx43C->m_174->SetSector_00130511(child->owner->sector);
                        }
                        if (child->fx43C->m_178 != NULL) {
                            child->fx43C->m_178->SetPos_00130131(&p, 0);
                            child->fx43C->m_178->SetSector_00130511(child->owner->sector);
                        }
                    } else {
                        if (fx->m_174 != NULL)
                            fx->m_174->Stop_0013054B(1);
                        if (child->fx43C->m_178 != NULL)
                            child->fx43C->m_178->Stop_0013054B(1);
                    }
                }
            effects:
                for (s32 i = 0; i < 4; i++) {
                    SX2Effect* e = child->fx43C->m_108[i];
                    if (e != NULL && e->m_180 == 0 && e->m_1AA == -1) {
                        e->SetMatrix_001303F6(&child->matrix, 0);
                        child->fx43C->m_108[i]->SetPos_00130131(&p, 0);
                        child->fx43C->m_108[i]->SetSector_00130511(child->owner->sector);
                    }
                }
                for (s32 i = 4; child->fx43C->effectIds[i] != -1; i++) {
                    SX2Effect* e = child->fx43C->effects[i];
                    if (e != NULL) {
                        if (child->desc->type == 0xBB) {
                            e->SetMatrix_001303F6(&child->matrix, 0);
                            child->fx43C->effects[i]->SetPos_00130131(&p, 1);
                        } else {
                            e->SetMatrix_001303F6(&child->matrix, 0);
                            child->fx43C->effects[i]->SetPos_00130131(&p, 2);
                        }
                        child->fx43C->effects[i]->SetSector_00130511(child->owner->sector);
                    }
                }
            }
            child = childNext;
        }
        actor = next;
    }
}

// Updates the swooshes of every actor with a +0x438 block and of all their
// attached actors.
// PON_TEST: ret=void use=gp poke=0x002EED30:{0|1|0} poke=0x4090014C:{0x40A00000|0}
// PON_TEST: poke=0x40A00080:{0x40A10000|0} poke=0x40A10080:0 poke=0x40A00438:{0|1} poke=0x40A10438:{1|0}
// PON_TEST: poke=0x40A003EC:{0x40B00000|0} poke=0x40B00080:{0x40B10000|0} poke=0x40B10080:0 poke=0x40A103EC:0
PON_FUNC(0x00041D82) void SX2Game_UpdateSwooshes() {
    if (g_platformFlags_002EED30 & 1)
        return;
    SX2GameActor* actor = (SX2GameActor*)g_gamePointers->m_14C;
    while (actor != NULL) {
        SX2GameActor* next = actor->next;
        if (actor->fx438 != NULL)
            Swoosh_Update(actor, 0);
        for (SX2GameActor* child = actor->children; child != NULL;) {
            SX2GameActor* childNext = child->next;
            Swoosh_Update(child, 0);
            child = childNext;
        }
        actor = next;
    }
}

// True when the pause button (button 1 of pad 0, or of pad 1 in mode 3) was
// pressed or a pause is pending, and the game can be paused now.
// PON_TEST: ret=bool seeds=1024 use=gp use=dbg use=vp poke=0x40900000:{0|0|0|0|0x10} poke=0x408804C8:{0|0|0|0|1}
// PON_TEST: poke=0x002EED30:{0|0|0|0|0x20|2} poke=0x40900120:{19|5|5|19} poke=0x40900124:{1|2|1}
// PON_TEST: poke=0x40900164:{0|0|0|0|1} poke=0x0030ABAC:{0|0|0|1} poke=0x40880294:{2|0}
// PON_TEST: poke=0x40900144:{0x40A00000|0x40A00000|0x40A00000|0} poke=0x40800314:{3|0} poke=0x40A00088:{0|0|0x10}
// PON_TEST: poke=0x40A0016C:{0x40B00000|0x40B00000|0x40B00000|0} poke=0x40A00178:{0x40C00000|0x40C00000|0x40C00000|0}
// PON_TEST: poke=0x40B000B0:{0|0|0|1} poke=0x40C005D4:{0|0|0|0x200|0x400000} stub=0x0003A84C:{0|1|0}
// PON_TEST: poke=0x0031017D:{0|1}
PON_FUNC(0x00041DE0) bool SX2Game_PausePressed() {
    GamePointers* gp = g_gamePointers;
    if (gp->m_000 & 0x10)
        return false;
    if (g_vp_002EEC5C->m_4C8 != 0)
        return false;
    u8 flags = (u8)g_platformFlags_002EED30;
    if (flags & 0x20)
        return false;
    if (gp->level == 19 && gp->loadpoint == 1)
        return false;
    if (flags & 0xE)
        return false;
    if (gp->m_164 != 0)
        return false;
    if (g_cutscene_0030ABAC != 0 && !(g_vp_002EEC5C->cameraFlags & 2))
        return false;
    SX2GameActor* player = (SX2GameActor*)gp->playerActor;
    if (player == NULL)
        return false;
    if (g_debugSettings->m_314 != 3 && (player->flags88 & 0x10))
        return false;
    if (player->brain == NULL || player->ai == NULL)
        return false;
    if (player->brain->m_B0 & 1)
        return false;
    if (*(u32*)&player->ai->flags5D4 & 0x400200)
        return false;
    u8 pending = g_pausePending_0031017D;
    if (!Pad_IsPressed_0003A84C(g_pads_00310188[0], 1) &&
        (g_debugSettings->m_314 != 3 || !Pad_IsPressed_0003A84C(g_pads_00310188[1], 1)) && !pending)
        return false;
    g_pausePending_0031017D = 0;
    return true;
}

// Letterbox counter: 1 adds a user (the first one narrows the viewport to 3/4
// of the screen height), 0 removes one (the last one restores it), -1 resets.
// PON_TEST: args={1|0|-1|1|0|5} ret=int use=vp poke=0x002F20D0:{0|1|2|0|-3} poke=0x002EF590:0x40890000
// PON_TEST: poke=0x002EF250:{480|576|0x7FFFFFFF|-7}
PON_FUNC(0x00041EEC) s32 SX2Game_Letterbox(s32 op) {
    s32 height;
    if (op == -1) {
        s_letterbox = 0;
    } else if (op == 0) {
        if (s_letterbox <= 0)
            return s_letterbox;
        if (--s_letterbox != 0)
            return s_letterbox;
    } else {
        if (op != 1)
            return s_letterbox;
        if (s_letterbox++ != 0)
            return s_letterbox;
        g_vp_002EEC5C->m_4C4 = 0;
        g_vp_002EEC5C->m_4C8 = 1;
        height = (s32)((f32)g_screenHeight_002EF250 * 0.7498125f);
        g_viewports_002EF590->height = height;
        return s_letterbox;
    }
    g_vp_002EEC5C->m_4C4 = 0;
    g_vp_002EEC5C->m_4C8 = 0;
    height = g_screenHeight_002EF250;
    g_viewports_002EF590->height = height;
    return s_letterbox;
}

// Called from 0x000A8647 (another file).
// PON_TEST: ret=void
PON_FUNC(0x00041F7F) void SX2Game_Fn41F7F() {
    Fn_0015E20E();
}

// Per-frame viewport set-up: camera shake offset, fov, frustum and projection,
// then the sector visibility walk from the player's (or a free camera's)
// sector and the screen-rectangle planes of the visible sectors.
// PON_TEST: ret=void seeds=96 use=gp use=vp poke=0x408804BC:0x40890000 poke=0x40940000:0
// PON_TEST: poke=0x4094004C:{0|2|1|3} poke=0x4094009C:0x40950000 poke=0x40950000:int poke=0x409500F0:int
// PON_TEST: poke=0x40900144:{0x40A00000|0x40A00000|0} poke=0x40A001A0:0x40950000
// PON_TEST: poke=0x40880290:{0|0x40950000} poke=0x40880294:{0|1|2|3} stub=0x00045ECE:{0x40950000|0x409500F0}
// PON_TEST: poke=0x408802E4:{0|1|2|3} poke=0x408802EC:0x40950000 poke=0x408802F0:0x409500F0 poke=0x408802F4:0x40950000
// PON_TEST: poke=0x40950000:{0x10000|4|0x10004|0} poke=0x409500F0:{0x10000|0x10004} poke=0x40900000:{0|0x800}
PON_FUNC(0x00041F84) void SX2Game_UpdateViewport() {
    f32 scale = s_cameraShakeScale;
    g_vp_002EEC5C->cameraMatrix.m[12] = g_vp_002EEC5C->extras->m_94.m_18.x * scale + g_vp_002EEC5C->cameraMatrix.m[12];
    g_vp_002EEC5C->cameraMatrix.m[13] = g_vp_002EEC5C->extras->m_94.m_18.y * scale + g_vp_002EEC5C->cameraMatrix.m[13];
    g_vp_002EEC5C->cameraMatrix.m[14] = g_vp_002EEC5C->extras->m_94.m_18.z * scale + g_vp_002EEC5C->cameraMatrix.m[14];
    g_vp_002EEC5C->halfFov = g_vp_002EEC5C->fov * 0.5f;
    Viewport_SetFov_0004BCA5(g_vp_002EEC5C->halfFov, g_vp_002EEC5C, g_aspect_002EF270);
    Viewport_UpdateFrustum_0004BE58(g_vp_002EEC5C);
    Viewport_BuildProjection_0004BBE2(&g_vp_002EEC5C->proj, (f32)g_vp_002EEC5C->width, (f32)g_vp_002EEC5C->height,
                                      g_vp_002EEC5C->focal / g_safeScaleX_002EF260, g_vp_002EEC5C->farZ,
                                      g_aspect_002EF270);
    Mat4_Multiply(&g_vp_002EEC5C->cameraMatrix, &g_vp_002EEC5C->proj, &g_vp_002EEC5C->viewProj);
    SX2Sector* sector = Level()->sectors;
    for (s32 i = 0; i < Level()->sectorCount; i++) {
        sector->m_flags &= ~5u;
        sector++;
    }
    SX2GameActor* player = (SX2GameActor*)g_gamePointers->playerActor;
    if (player == NULL || Level()->sectorCount < 1) {
        g_vp_002EEC5C->visibleCount = 0;
    } else if (g_vp_002EEC5C->cameraSector == NULL) {
        g_vp_002EEC5C->startSector = player->sector;
        g_vp_002EEC5C->startSector =
            Vis_FindSector(g_vp_002EEC5C, g_vp_002EEC5C->startSector,
                           &((SX2GameActor*)g_gamePointers->playerActor)->m_0F0, &g_vp_002EEC5C->cameraPos, 0);
    } else {
        SX2Sector* found;
        if (!(g_vp_002EEC5C->cameraFlags & 1))
            found = Vis_FindSector(g_vp_002EEC5C, g_vp_002EEC5C->cameraSector, &g_vp_002EEC5C->cameraPos,
                                   &g_vp_002EEC5C->cameraPos2, 0);
        else
            found = Vis_FindSector(g_vp_002EEC5C, g_vp_002EEC5C->cameraSector, &g_vp_002EEC5C->cameraPos2,
                                   &g_vp_002EEC5C->cameraPos, 0);
        g_vp_002EEC5C->startSector = found;
        g_vp_002EEC5C->cameraSector = found;
        ((SX2GameActor*)g_gamePointers->playerActor)->sector->m_flags |= 1;
    }
    Vis_MarkSectors(g_vp_002EEC5C, Level()->sectors, Level()->sectorCount);
    for (u32 i = 0; i < g_vp_002EEC5C->visibleCount; i++) {
        SX2Sector* s = g_vp_002EEC5C->visible[i];
        u32 flags = s->m_flags;
        if ((!(flags & 4) || (g_gamePointers->m_000 & 0x800)) && (flags & 0x10000))
            Viewport_RectPlanes_0004C506(g_vp_002EEC5C, &s->rect.x, s->planes, g_aspect_002EF270);
    }
}

// ---- per-step updates --------------------------------------------------------------------------
// The two flags are passed through as whole words.
// PON_TEST: args=int,int ret=void
PON_FUNC(0x00042244) void SX2Game_StepPrePhysics(s32 firstStep, s32 lastStep) {
    Actors_Step_000B4989(true, firstStep, lastStep);
}

// PON_TEST: args=int,int ret=void
PON_FUNC(0x00042257) void SX2Game_StepPostPhysics(s32 firstStep, s32 lastStep) {
    Actors_Step_000B4989(false, firstStep, lastStep);
}

// ---- Louie (user interface) --------------------------------------------------------------------
// The twelve HUD items of a level; level 5, load point 2 replaces three.
// PON_TEST: args=ptr ret=void use=gp poke=0x40900120:{5|5|4} poke=0x40900124:{2|1|2}
PON_FUNC(0x0004226A) void SX2Game_GetHudItems(s32* items) {
    memcpy(items, s_hudItems, sizeof(s_hudItems));
    if (g_gamePointers->level == 5 && g_gamePointers->loadpoint == 2) {
        items[0] = 0x86;
        items[1] = 0x87;
        items[3] = 0x88;
    }
}

// Creates the HUD items on heap 0 (item 5 not in mode 4) and calls their slot 4.
// PON_TEST: ret=void use=gp use=dbg poke=0x40800314:{4|0} poke=0x40900120:{5|4} poke=0x40900124:2
// PON_TEST: poke=0x002EFB4C:0x40100000 stub=0x00145551:0x40110000 poke=0x40110000:0x40120000 poke=0x40120010:0x00138582
PON_FUNC(0x000422AC) void SX2Game_CreateHudItems() {
    s32 items[12];
    SX2Game_GetHudItems(items);
    for (s32 i = 0; i < 12; i++) {
        if (g_debugSettings->m_314 == 4 && items[i] == 5)
            continue;
        SXAlloc_SetThreadHeap(0, 0);
        LouieWidget* widget = g_louie_002EFB4C->Create_00145551(items[i], 0);
        SXAlloc_SetThreadHeap(-1, 1);
        widget->Activate();
    }
}

// Level 19, load point 2 (hypothesis: the menu level): creates items 0x85,
// 0x84 and 6 instead of the HUD.
// PON_TEST: ret=int use=gp poke=0x40900120:{19|19|5} poke=0x40900124:{2|1|2}
// PON_TEST: poke=0x002EFB4C:0x40100000 stub=0x00145551:0x40110000 poke=0x40110000:0x40120000 poke=0x40120010:0x00138582
PON_FUNC(0x0004230F) BOOL SX2Game_CreateMenuItems() {
    if (g_gamePointers->level != 19 || g_gamePointers->loadpoint != 2)
        return FALSE;
    s32 items[3] = {0x85, 0x84, 6};
    for (s32 i = 0; i < 3; i++)
        g_louie_002EFB4C->Create_00145551(items[i], 0)->Activate();
    return TRUE;
}

// Once per level (Louie +0x5F4): the menu or HUD items; an unarmed player gets
// 0x000F62DE(0) on Louie's +0x10 object.
// PON_TEST: ret=void seeds=256 use=gp use=dbg poke=0x408002E8:{1|1|0} poke=0x002EFB4C:0x40100000 poke=0x401005F4:{0|0|1}
// PON_TEST: stub=0x0004230F:{0|1} poke=0x40900144:{0x40A00000|0x40A00000|0} poke=0x40A00420:{0|0|0|1}
// PON_TEST: poke=0x40A0041C:{0|0|0|1} poke=0x40A0042C:{0|0|0|1} poke=0x40A00428:{0|0|0|1} stub=0x00144A1D:{0x40110000|0}
PON_FUNC(0x00042370) void SX2Game_InitLouie() {
    if (g_debugSettings->m_2E8 == 0 || g_louie_002EFB4C->m_5F4)
        return;
    if (!SX2Game_CreateMenuItems())
        SX2Game_CreateHudItems();
    g_louie_002EFB4C->m_5F4 = true;
    SX2GameActor* player = (SX2GameActor*)g_gamePointers->playerActor;
    if (player != NULL && player->rightHand == NULL && player->leftHand == NULL && player->queued42C == NULL &&
        player->queued428 == NULL) {
        LouieObject_000F62DE* obj = Louie_GetObject_00144A1D();
        if (obj != NULL)
            obj->Fn_000F62DE(0);
    }
}

// PON_TEST: args={0|1|3|-1} ret=void use=dbg poke=0x408002E8:{1|0} poke=0x002EFB4C:0x40100000 poke=0x401005F4:{1|0}
PON_FUNC(0x000423E9) void SX2Game_UpdateLouie(s32 steps) {
    for (; steps > 0; steps--) {
        if (g_debugSettings->m_2E8 != 0 && g_louie_002EFB4C->m_5F4)
            g_louie_002EFB4C->Update_00145C5D();
    }
}

// Unpausing: a paused flag 0x2000 leaves 0x8000 behind.
// PON_TEST: ret=void poke=0x002EEC54:{0x40900000|0} poke=0x40900000:{0x2000|0|0x12345678|0xFFFFFFFF}
PON_FUNC(0x00042419) void SX2Game_RestorePausedFlag() {
    GamePointers* gp = g_gamePointers;
    if (gp == NULL)
        return;
    if (gp->m_000 & 0x2000)
        gp->m_000 |= 0x8000;
    g_gamePointers->m_000 &= ~0x2000u;
}

// PON_TEST: args=ptr ret=void
PON_FUNC(0x0004243B) void SX2Game_ResetPlayerStatus(GamePointers* gp) {
    memset(&gp->m_3E8, 0, 0x24);
    gp->m_3F0[3] = 100000000;
    gp->m_3F0[0] = 100000000;
    gp->m_3F0[1] = 100000000;
}

// ---- frame time scaling -------------------------------------------------------------------------
// Blends the time scale towards its target and dt towards frameTime * scale
// (harmonically, over the remaining blend times); 10 while paused, 0.05 fixed.
// PON_TEST: ret=void seeds=1024 use=vp poke=0x002EECA4:{0x3C888889|0x3D088889|0x3D23D70A}
// PON_TEST: poke=0x408802C4:{0|0x3D088889|0x3F000000|0x7FC00000|0x3EAAAAAB} poke=0x408802BC:float
// PON_TEST: poke=0x408802C0:{0x3F800000|0x3E99999A|0x40000000|0x3F2AAAAB} poke=0x408802B4:float
// PON_TEST: poke=0x002EEC95:{0|0|0|1} poke=0x408802D4:{0|0|0|1} poke=0x408802B8:{0|0x3F000000|0x3C888889|0x7FC00000|0x3E19999A}
// PON_TEST: poke=0x408802B0:{0x3C888889|0x3D088889|0x3C888888|0|0x3F800000|0x3F9D70A4}
PON_FUNC(0x0004246C) void SX2Game_UpdateTimeScale() {
    SX2Viewport* vp = g_vp_002EEC5C;
    f32 frameTime = g_frameTime_002EECA4;
    if (vp->timeScaleBlendTime > frameTime) {
        f32 inv = 1.0f / vp->timeScale;
        vp->timeScale = 1.0f / ((1.0f / vp->timeScaleTarget - inv) / vp->timeScaleBlendTime * frameTime + inv);
        vp->timeScaleBlendTime = vp->timeScaleBlendTime - g_frameTime_002EECA4;
    } else {
        vp->timeScale = vp->timeScaleTarget;
        vp->timeScaleBlendTime = 0.0f;
    }
    f32 dt = vp->timeScale * vp->dtScale;
    if (g_paused_002EEC95) {
        vp->dt = 10.0f;
        vp->dtBlendTime = 0.0f;
        vp->m_4C0 = 1;
        vp->m_4B8 = 0;
        vp->m_484[0] = 0.0f;
        vp->m_484[1] = 0.0f;
        vp->m_484[2] = 0.0f;
        vp->m_484[3] = 0.0f;
        vp->m_484[4] = 0.0f;
        dt = 10.0f;
    } else if (dt > g_frameTime_002EECA4) {
        dt = g_frameTime_002EECA4;
    }
    if (vp->fixedDt) {
        dt = 0.05f;
        vp->dtBlendTime = 0.0f;
    }
    if (vp->dtBlendTime > g_frameTime_002EECA4 && !g_paused_002EEC95) {
        f32 inv = 1.0f / vp->dt;
        vp->dt = 1.0f / ((1.0f / dt - inv) / vp->dtBlendTime * g_frameTime_002EECA4 + inv);
        vp->dtBlendTime = vp->dtBlendTime - g_frameTime_002EECA4;
        if (vp->dt > g_frameTime_002EECA4)
            vp->dt = g_frameTime_002EECA4;
    } else {
        vp->dt = dt;
        vp->dtBlendTime = 0.0f;
    }
    f32 diff = vp->dt - g_frameTime_002EECA4;
    if (diff < 0.0001f && diff > -0.0001f)
        vp->dt = g_frameTime_002EECA4;
}

// ---- the player's status ------------------------------------------------------------------------
// Called every frame by 0x00026F80 with the game pointers.
// PON_TEST: args=ptr ret=void seeds=128 use=vp poke=0x40000104:{0|7} poke=0x40000244:{0x40A00000|0x40A00000|0}
// PON_TEST: poke=0x40A0016C:0x40B00000 poke=0x40A00178:0x40C00000 poke=0x40C00864:0x40D00000
// PON_TEST: poke=0x40D00028:{4|0|0x7FFFFFFF|-3} poke=0x40A003C0:{0x43000000|0x42C80000|0x7FC00000}
// PON_TEST: poke=0x40A003D4:{0x40000000|0|0x3F800000|0x7FC00000|0x3F9D70A4} poke=0x40A003D0:{0x43000000|0x41200000|0x42F6E979}
// PON_TEST: poke=0x40880288:0x40E00000 poke=0x40E002D4:{4|5|1} poke=0x40B001B4:{0|0x40F00000}
// PON_TEST: poke=0x40C005D4:{0|4} poke=0x40C00660:{0|1} poke=0x40B000D8:{2|0} poke=0x40F0016C:0x40F10000
// PON_TEST: poke=0x40F100B8:{0|0x100|0x21E18164|1}
PON_FUNC(0x000426A1) void SX2Game_UpdatePlayerStatus(GamePointers* gp) {
    if (gp->m_004 < 5) {
        SX2Game_ResetPlayerStatus(gp);
        g_2EEC84 = 0;
    }
    SX2GameActor* player = (SX2GameActor*)gp->playerActor;
    if (player == NULL)
        return;
    SX2Brain* brain = player->brain;
    gp->m_3EC = 0x80;
    f32 scale = (f32)*(s32*)(player->ai->m_864 + 0x28) * 255.0f;
    if (scale != 0.0f)
        gp->m_3ED = (u8)(s32)((x87)player->m_3C0 / (x87)scale);
    scale = player->m_3D4 * 255.0f;
    if (scale != 0.0f)
        gp->m_3EE = (u8)(s32)((x87)player->m_3D0 / (x87)scale);
    s32 mode = g_vp_002EEC5C->fightingCam->mode;
    if (mode == 4 || mode == 5)
        gp->m_3EF = 1;
    else
        gp->m_3EF = 0;
    for (s32 i = 0; i < 7; i++)
        gp->m_3F0[i]++;
    if (brain->target == NULL && (!(player->ai->flags5D4 & 4) || player->ai->m_660 == 0) && (brain->m_D8 & 2))
        Actor_Fn_00089D66(player, 2);
    if (brain->target != NULL) {
        gp->m_3F0[6] = 0;
        if (brain->target->brain->m_B8 & 0x100)
            gp->m_3F0[0] = 0;
        if (brain->target->brain->m_B8 & 0x21E18164)
            gp->m_3F0[1] = 0;
        if (player->ai->flags5D4 & 4)
            gp->m_3F0[2] = 0;
        if ((player->ai->flags5D4 & 4) && player->ai->m_660 != 0)
            gp->m_3F0[2] = 0;
    }
}

// ---- save game set-up ---------------------------------------------------------------------------
// PON_TEST: ret=void poke=0x002EFB00:0x00046B8A stub=0x00046B8A:{0x40100000}
PON_FUNC(0x0004284E) void SaveGameLevel_Create() {
    SaveGameLevelSpecific* save = (SaveGameLevelSpecific*)g_pfnAlloc(sizeof(SaveGameLevelSpecific), "SaveGameLevelSpecific");
    memset(save, 0, sizeof(SaveGameLevelSpecific));
    g_levelSave_002EED60 = save;
}

// A new save game: no level records, the first one pending at level 3,
// load point 0 (hypothesis: the first level), difficulty 1.
// PON_TEST: ret=void
PON_FUNC(0x00042878) void SaveGame_Init() {
    memset(&g_saveGame, 0, sizeof(SaveGame));
    g_saveGame.m_190 = -1;
    g_difficulty_002EF598 = 1;
    for (s32 i = 0; i < 51; i++) {
        g_saveGame.levels[i].m_00 = -1;
        g_saveGame.levels[i].m_02 = -1;
    }
    g_saveGame.levels[0].m_04 = 3;
    g_saveGame.levels[0].m_06 = 0;
    for (s32 i = 0; i < 300; i++)
        g_saveGame.nimSeen[i] = 0;
    for (s32 i = 0; i < 100; i++) {
        g_saveGame.m_650[i] = 0;
        g_saveGame.m_7E0[i] = 0;
    }
    g_saveGame.m_970 = 0;
    g_saveGame.m_974 = 0;
}

// Number of the current level / load point in the checkpoint table, 0 if none.
// PON_TEST: ret=int use=gp poke=0x40900120:{3|5|10|19|0|17|20} poke=0x40900124:{0|2|9|6|0|5|1}
PON_FUNC(0x000428FE) s32 SX2Game_CheckpointNumber() {
    for (u32 i = 0; i < 68; i++) {
        if (s_checkpoints[i].level == g_gamePointers->level && s_checkpoints[i].loadpoint == g_gamePointers->loadpoint)
            return s_checkpoints[i].number;
    }
    return 0;
}

// ---- RIM executors -------------------------------------------------------------------------------
// Creates the RIM runner and the command executors once (names: their debug
// names) and registers the executors with the runner under their class ids.
// PON_TEST: ret=void use=gp poke=0x40900410:{0|0|1} stub=0x00046D5B:{0x40100000|0x40110000|0}
PON_FUNC(0x0004293A) void SX2Game_CreateRimExecutors() {
    if (g_gamePointers->rimExecute != NULL)
        return;
    g_gamePointers->rimExecute = new (SX2GAME_FILE, 0x74E) CGameRimExecute;
    DebugSetName_00023ECD(g_gamePointers->rimExecute, "RimExecute");
    g_gamePointers->rimExeGlobal = (CRimExecuteClass*)new (SX2GAME_FILE, 0x750) CGameRimExeGlobal;
    DebugSetName_00023ECD(g_gamePointers->rimExeGlobal, "RimExeGlobal");
    g_gamePointers->rimExeGeom = (CRimExecuteClass*)new (SX2GAME_FILE, 0x752) CGameRimExeBgObj;
    DebugSetName_00023ECD(g_gamePointers->rimExeGeom, "RimExeGeom");
    g_gamePointers->rimExeGroup = (CRimExecuteClass*)new (SX2GAME_FILE, 0x754) CGameRimExeGroup;
    DebugSetName_00023ECD(g_gamePointers->rimExeGroup, "RimExeGroup");
    g_gamePointers->rimExeSound = (CRimExecuteClass*)new (SX2GAME_FILE, 0x756) CGameRimExeSound;
    DebugSetName_00023ECD(g_gamePointers->rimExeSound, "RimExeSound");
    g_gamePointers->rimExeAI = new (SX2GAME_FILE, 0x758) CGameRimExeAI;
    DebugSetName_00023ECD(g_gamePointers->rimExeAI, "RimExeAI");
    g_gamePointers->rimExeParticle = (CRimExecuteClass*)new (SX2GAME_FILE, 0x75A) CGameRimExeParticle;
    DebugSetName_00023ECD(g_gamePointers->rimExeParticle, "RimExeParticle");
    g_gamePointers->rimExeSpacewarp = (CRimExecuteClass*)new (SX2GAME_FILE, 0x75C) CGameRimExeSpacewarp;
    DebugSetName_00023ECD(g_gamePointers->rimExeSpacewarp, "RimExeSpacewarp");
    g_gamePointers->rimExeRim = (CRimExecuteClass*)new (SX2GAME_FILE, 0x75E) CGameRimExeRim;
    DebugSetName_00023ECD(g_gamePointers->rimExeRim, "RimExeRim");
    g_gamePointers->rimExeCamera = (CRimExecuteClass*)new (SX2GAME_FILE, 0x760) CGameRimExeCamera;
    DebugSetName_00023ECD(g_gamePointers->rimExeCamera, "RimExeCamera");
    g_gamePointers->rimExeLight = (CRimExecuteClass*)new (SX2GAME_FILE, 0x762) CGameRimExeLight;
    DebugSetName_00023ECD(g_gamePointers->rimExeLight, "RimExeLight");
    g_gamePointers->rimExeTrigger = (CRimExecuteClass*)new (SX2GAME_FILE, 0x764) CGameRimExeTrigger;
    DebugSetName_00023ECD(g_gamePointers->rimExeTrigger, "RimExeTrigger");
    g_gamePointers->rimExePathNode = (CRimExecuteClass*)new (SX2GAME_FILE, 0x766) CGameRimExePathNode;
    DebugSetName_00023ECD(g_gamePointers->rimExePathNode, "RimExePathNode");
    g_gamePointers->rimExecute->Register(0, g_gamePointers->rimExeGlobal);
    g_gamePointers->rimExecute->Register(3, g_gamePointers->rimExeGeom);
    g_gamePointers->rimExecute->Register(14, g_gamePointers->rimExeSound);
    g_gamePointers->rimExecute->Register(7, (CRimExecuteClass*)g_gamePointers->rimExeAI);
    g_gamePointers->rimExecute->Register(13, g_gamePointers->rimExeParticle);
    g_gamePointers->rimExecute->Register(17, g_gamePointers->rimExeSpacewarp);
    g_gamePointers->rimExecute->Register(15, g_gamePointers->rimExeRim);
    g_gamePointers->rimExecute->Register(12, g_gamePointers->rimExeCamera);
    g_gamePointers->rimExecute->Register(4, g_gamePointers->rimExeLight);
    g_gamePointers->rimExecute->Register(6, g_gamePointers->rimExeTrigger);
    g_gamePointers->rimExecute->Register(18, g_gamePointers->rimExeGroup);
    g_gamePointers->rimExecute->Register(8, g_gamePointers->rimExePathNode);
}

// PON_TEST: ret=void use=vp poke=0x408804C0:{0|1|5|-2}
PON_FUNC(0x00042E7B) void SX2Game_ResetCameraMode() {
    if (g_vp_002EEC5C->m_4C0 < 1)
        g_vp_002EEC5C->m_4C0 = 1;
    Fn_0011A571(false, true);
    SX2Game_Letterbox(-1);
}

// ---- level transitions --------------------------------------------------------------------------
// Records the player's state for the next level: flags, progress values, the
// item in hand, and (where the load point keeps them, or for `final`) health
// and the inventory items with their ammo.
// PON_TEST: args=bool ret=void seeds=256 use=gp poke=0x002EED64:{-1|5|7} poke=0x002EED60:0x40100000
// PON_TEST: poke=0x40900144:{0x40A00000|0x40A00000|0} poke=0x40A00420:{0x40B00000|0} poke=0x40B00144:{0x40C00000|0}
// PON_TEST: poke=0x40C00028:{0x1E|3} poke=0x002EFCD8:{0|1} poke=0x002CF220:0x40200000
// PON_TEST: poke=0x40900120:{19|10|11|10|5} poke=0x40900124:{1|9|7|0|1|2} poke=0x002EED4C:{11|3}
// PON_TEST: stub=0x0004075D:{0|1} stub=0x00040713:{0|1|1} poke=0x40A00440:0x40D00000
// PON_TEST: stub=0x0003B089:{0x40E00000|0|0x40E10000} poke=0x40E00148:{0|7} poke=0x40E10148:{9|0}
// PON_TEST: poke=0x40E10144:{0x40C00000|0} stub=0x0003B38F:0x40E20000
PON_FUNC(0x00042EA1) void SaveGame_StoreLevelState(bool final) {
    SX2Game_ApplyLoadpointFlags(final);
    SX2Game_ApplyEndingFlags(final);
    s32 levelIndex = g_levelIndex_002EED64;
    if (levelIndex == -1 && !final)
        return;
    SX2GameActor* player = (SX2GameActor*)g_gamePointers->playerActor;
    if (player == NULL)
        return;
    SX2GameActor* held = player->rightHand;
    if (held == NULL || (held->desc != NULL && held->desc->category == 0x1E))
        g_levelSave_002EED60->m_84 = 0;
    else
        g_levelSave_002EED60->m_84 = held->m_148;
    if (g_saveGame.m_178 != 0) {
        g_saveGame.m_170 = g_pPlayer->m_bits24;
        g_saveGame.m_174 = g_pPlayer->m_bits28;
    } else {
        g_saveGame.m_970 = g_pPlayer->m_bits24;
        g_saveGame.m_974 = g_pPlayer->m_bits28;
    }
    g_levelSave_002EED60->m_08 = g_pPlayer->m_40;
    g_levelSave_002EED60->m_0C = g_pPlayer->m_44;
    g_pPlayer->UpdateFlag24ForLevel();
    g_levelSave_002EED60->flags98 = g_pPlayer->m_flags98;
    g_saveGame.flagsAC = g_pPlayer->m_flagsAC;
    g_levelSave_002EED60->flagsC0 = g_pPlayer->m_flagsC0;
    Flags_Merge_0003A515(&g_saveGame.flags98All, g_pPlayer->m_flags98);
    GamePointers* gp = g_gamePointers;
    if (gp->level == 19 && gp->loadpoint == 1)
        return;
    if (gp->level == 10 && gp->loadpoint == 9)
        return;
    if (gp->level == 11 && gp->loadpoint == 7)
        return;
    player = (SX2GameActor*)gp->playerActor;
    for (s32 i = 0; i < 4; i++) {
        g_levelSave_002EED60->items1[i] = 0;
        g_levelSave_002EED60->ammo1[i] = 0;
        g_levelSave_002EED60->reserve1[i] = 0;
        g_levelSave_002EED60->items0[i] = 0;
        g_levelSave_002EED60->ammo0[i] = 0;
        g_levelSave_002EED60->reserve0[i] = 0;
    }
    g_levelSave_002EED60->m_80 = 0;
    if (g_gamePointers->level == 10 && g_nextLevel_002EED4C == 11) {
        g_levelSave_002EED60->m_7C = player->m_3C4;
        g_levelSave_002EED60->m_78 = player->m_3D0;
        g_levelSave_002EED60->m_82 = 1;
        return;
    }
    if (!LoadpointKeepsHealth(levelIndex) && final != 1)
        g_levelSave_002EED60->m_82 = 0;
    else
        g_levelSave_002EED60->m_82 = 1;
    g_levelSave_002EED60->m_7C = player->m_3C4;
    g_levelSave_002EED60->m_78 = player->m_3D0;
    if (!LoadpointKeepsWeapons(levelIndex) && final != 1)
        return;
    g_levelSave_002EED60->m_80 = 1;
    for (s32 i = 0; i < 4; i++) {
        SX2GameActor* item1 = player->inventory->GetItem_0003B089(player, i, true);
        SX2GameActor* item0 = player->inventory->GetItem_0003B089(player, i, false);
        if (item1 != NULL && item1->m_148 != 0) {
            g_levelSave_002EED60->items1[i] = item1->m_148;
            SX2WeaponFX* fx = Inventory_GetFX_0003B38F(g_pPlayer->m_inventory, item1);
            g_levelSave_002EED60->ammo1[i] = *(s16*)((u8*)fx + 0x9C);
            g_levelSave_002EED60->reserve1[i] = *(s16*)((u8*)fx + 0x9E);
        }
        if (item0 != NULL && item0->m_148 != 0) {
            s16 reserve;
            if (item0->desc != NULL && item0->desc->category == 0x1E && !final) {
                reserve = 0;
                g_levelSave_002EED60->items0[i] = 0;
                g_levelSave_002EED60->ammo0[i] = 0;
            } else {
                g_levelSave_002EED60->items0[i] = item0->m_148;
                SX2WeaponFX* fx = Inventory_GetFX_0003B38F(g_pPlayer->m_inventory, item0);
                g_levelSave_002EED60->ammo0[i] = *(s16*)((u8*)fx + 0x9C);
                reserve = *(s16*)((u8*)fx + 0x9E);
            }
            g_levelSave_002EED60->reserve0[i] = reserve;
        }
    }
}

// Holds (hold != 0) or releases the resource manager around the pause menu
// (hypothesis): waits for its lock, keeps the paused flag aside and polls the
// pads; releasing waits for button 1 or 8 of pad 0 first.
// PON_TEST: args={1|0|0|7} ret=void use=gp poke=0x002F20D4:{0|1|0x100|0x101}
// PON_TEST: poke=0x40900000:{0x2000|0|0xFFFFFFFF} stub=0x0016AACE:{0|1|1} stub=0x0003A84C:{0|1|0}
// PON_TEST: poke=0x002CEE08:{0x42424242|0}
PON_FUNC(0x00043246) void SX2Game_HoldStreaming(s32 hold) {
    SX2ResourceManager* rm = g_resourceManager_0030FDE8;
    if (hold != 0) {
        if (!s_streamingHeld) {
            while (!rm->TryLock_0016AACE(GetCurrentThreadId() == g_mainThreadId_002CEE08))
                Sleep(400);
        }
        u32 flags = g_gamePointers->m_000;
        s_wasPaused = (flags >> 13) & 1;
        if (s_wasPaused)
            g_gamePointers->m_000 = flags & ~0x2000u;
        Input_Poll_00161854(false);
        Input_Poll_00161854(false);
        Input_Poll_00161854(false);
        Input_Poll_00161854(false);
        s_streamingHeld = 1;
        return;
    }
    if (s_streamingHeld == 1) {
        Sleep(99);
        bool pressed = false;
        do {
            Input_Poll_00161854(true);
            Input_Update_0015610C();
            if (Pad_IsPressed_0003A84C(g_pads_00310188[0], 1) || Pad_IsPressed_0003A84C(g_pads_00310188[0], 8))
                pressed = true;
        } while (!pressed);
        rm->Unlock_0016AB06(GetCurrentThreadId() == g_mainThreadId_002CEE08);
    }
    if (s_wasPaused)
        g_gamePointers->m_000 |= 0x2000;
    s_wasPaused = 0;
    s_streamingHeld = 0;
}

// Deletes the RIM runner (its destructor runs) and the executors (freed only).
// PON_TEST: ret=void use=gp poke=0x40900410:{0|0x40100000} poke=0x40900414:{0|0x40110000} poke=0x40900424:{0x40120000|0}
PON_FUNC(0x0004334A) void SX2Game_FreeRimExecutors() {
    CGameRimExecute* runner = g_gamePointers->rimExecute;
    if (runner != NULL) {
        // Not a virtual destructor in the original either: ~CGameRimExecute
        // (0x0004062C) is called directly, then operator delete.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdelete-non-abstract-non-virtual-dtor"
        delete runner;
#pragma clang diagnostic pop
        g_gamePointers->rimExecute = NULL;
    }
#define FREE_EXECUTOR(field)                    \
    if (g_gamePointers->field != NULL) {        \
        operator delete(g_gamePointers->field); \
        g_gamePointers->field = NULL;           \
    }
    FREE_EXECUTOR(rimExeGlobal)
    FREE_EXECUTOR(rimExeGroup)
    FREE_EXECUTOR(rimExeGeom)
    FREE_EXECUTOR(rimExeSound)
    FREE_EXECUTOR(rimExeAI)
    FREE_EXECUTOR(rimExeParticle)
    FREE_EXECUTOR(rimExeSpacewarp)
    FREE_EXECUTOR(rimExeRim)
    FREE_EXECUTOR(rimExeCamera)
    FREE_EXECUTOR(rimExeLight)
    FREE_EXECUTOR(rimExeTrigger)
    FREE_EXECUTOR(rimExePathNode)
#undef FREE_EXECUTOR
}

// ---- engine start ---------------------------------------------------------------------------------
// "SX2FirstTimeEngine()": one-time set-up of the game layer: region, random
// seed, viewport, debug settings defaults, data tables, save game, sound
// (NP3), the menu level and the Louie interface.
// The seed comes from a structure the time callback fills; without the
// callback the original converts an uninitialised local, so srand's argument
// is not compared.
// PON_TEST: ret=void use=gp use=dbg use=vp use=pfn argmask=0x001F9A04:0:0 poke=0x40880288:0x40890000
// PON_TEST: poke=0x002EFB28:{0x00177E51|0} out=0x00177E51:0@8:float stub=0x000A7A55:{1|0|1}
// PON_TEST: stub=0x000D02FF:{1|0} stub=0x00149747:0x40100000 stub=0x0001B49B:0x40110000 stub=0x00046D5B:{0x40120000|0}
// PON_TEST: poke=0x002EA6D8:0x40130000
PON_FUNC(0x00043505) void SX2FirstTimeEngine() {
    Fn_000A923E();
    SX2Game_InitRegion();
    // The original leaves `time` uninitialised without the callback; zeroing
    // it keeps clang from treating that path as undefined.
    SX2TimeInfo time;
    time.seconds = 0.0f;
    if (g_pfnGetTime_002EFB28 != NULL)
        g_pfnGetTime_002EFB28(&time);
    srand((s32)time.seconds);
    while (!g_pfnReady_002EFAFC())
        ;
    g_pfnViewport_002EF28C(33.0f, 0.0f, 0.0f, 1.0f, 1.0f);
    FightingCam_FreeCollider_0004CAB7(g_vp_002EEC5C->fightingCam);
    memset(g_2EF658, 0, sizeof(g_2EF658));
    g_hintTimer_002EEC70 = 0;
    g_2EEC97 = 0;
    g_2EEC96 = 0;
    g_2EEC94 = 0;
    g_saveOnLoad_002EEC90 = 0;
    g_2EEC98 = 0;
    g_debugSettings->m_0B0 = 0;
    g_debugSettings->m_2DC = 1;
    g_debugSettings->m_2E0 = 1;
    g_debugSettings->m_2E8 = 1;
    g_debugSettings->m_2EC = 1;
    g_debugSettings->m_2E4 = 1;
    g_debugSettings->m_32C = 2;
    g_debugSettings->m_15C = 0;
    g_debugSettings->m_0D8 = -1;
    g_debugSettings->m_134 = 0;
    g_debugSettings->m_0DC = 20;
    g_debugSettings->m_124 = 1;
    g_debugSettings->m_128 = 1;
    g_debugSettings->m_160 = 0;
    g_debugSettings->m_12C = 1;
    g_debugSettings->m_130 = 1;
    g_debugSettings->m_1F8 = 1;
    g_debugSettings->m_330 = 1.3f;
    g_debugSettings->m_380 = 1.0f;
    g_debugSettings->m_150 = 1;
    g_debugSettings->m_158 = 1;
    g_debugSettings->m_2B8 = 1;
    g_debugSettings->m_154 = 1;
    g_debugSettings->m_1C0 = 1;
    g_debugSettings->m_2A0 = 1;
    g_debugSettings->m_208 = 1;
    g_debugSettings->m_20C = 1;
    g_debugSettings->m_210 = 1;
    g_loadLevel_002EFB54 = -1;
    g_loadLoadpoint_002EFB58 = -1;
    DebugHook3f_00023ECD(1.0f, 1.0f, 1.0f);
    g_vp_002EEC5C->gamePointers = g_gamePointers;
    SX2Game_SetTargetFps(false);
    Fn_000A5FB9(g_gamePointers);
    Fn_000C08EE(g_gamePointers);
    g_gamePointers->m_1D0 = 0;
    g_gamePointers->m_3D4 = -1;
    memset(g_gamePointers->m_1D8, 0, sizeof(g_gamePointers->m_1D8));
    RimTrace("LOADING EFFECT BINS\n");
    LoadEffectBins();
    LoadMoodSheet();
    LoadFightStrat();
    LoadFightStyles();
    g_difficultyTable_002D09B8.Load_0009F3EA();
    g_levelIndex_002EED64 = -1;
    SaveGameLevel_Create();
    SaveGame_Init();
    Fn_000AF59A();
    DebugHookGp_00023ECD(g_gamePointers);
    Fn_00082EBC();
    g_difficulty_002EF598 = 1;
    g_debugSettings->m_1D0 = 0;
    g_debugSettings->m_1D4 = 1;
    SX2Game_EnterLevel19();
    g_debugSettings->m_32C = 0;
    g_debugSettings->m_2DC = 1;
    g_debugSettings->m_2E0 = 1;
    g_debugSettings->m_2E8 = 1;
    g_debugSettings->m_2EC = 4;
    g_debugSettings->m_2E4 = 1;
    g_flag_002EEC64 = 1;
    if (g_debugSettings->m_2DC != 0)
        g_pfnParticlesInit_002EF394();
    SetXboxLanguage_00156CF7();
    if (!NP3()->Init_000D02FF(0.01f, g_language_002EF5A0))
        RimTrace("SX2FirstTimeEngine():  Failed to setup NP3!\n");
    Mixer_Get_00149747()->Fn_00149752(0);
    Fn_000675F0();
    Player_DebugHook_00023ECD(g_pPlayer);
    ScriptObjects_Get_0001B49B()->Fn_0001B500();
    g_rimRunTime_0030F7B4.Fn_0012CB3C();
    Fn_000BEAFD();
    g_louie_002EFB4C = new (SX2GAME_FILE, 0x5D3) Louie_002EFB4C;
    g_2EECA0 = 2;
}

// ---- level start ----------------------------------------------------------------------------------
// "InitLevel": per-level set-up before the level is loaded: level flags, the
// save game write of a pending level record, slots and sound mode of the level
// type, the RIM executors, the module list, viewport far planes, cameras,
// sound and the level's particle wad.
// PON_TEST: ret=bool seeds=256 use=gp use=dbg use=vp use=pfn poke=0x40900120:{19|19|5|10} poke=0x40900124:{1|1|-1|9|0}
// PON_TEST: poke=0x002EFB54:{10|11|3} poke=0x002EFB58:{9|7|0} poke=0x002EED60:{0x40100000|0}
// PON_TEST: stub=0x000C1513:{0x40110000|0x40110000|0} poke=0x40110018:{0|1} poke=0x002CF220:0x40200000 poke=0x4020004C:{0|1}
// PON_TEST: poke=0x408804C0:{0|2|5} poke=0x002EEC64:{0|0|1} poke=0x408002DC:{1|1|0}
// PON_TEST: poke=0x002EED64:{-1|5|34|0} poke=0x002EEC90:{1|0} poke=0x002EFB4C:0x40120000
// PON_TEST: poke=0x40110000:{0|3|4|1} poke=0x0030FDE8:{0x40130000|0} poke=0x40130038:{0x0001|0x0101|0x01000001|0}
// PON_TEST: poke=0x40900140:{0x40140000|0} poke=0x40140000:0x40150000 poke=0x40150050:0x00138582
// PON_TEST: poke=0x002EF590:{0x40880000|0x40890000} poke=0x40890480:0 poke=0x40880480:0
// PON_TEST: poke=0x40880288:0x408A0000 poke=0x408A0314:{0|1} poke=0x40110014:{0x00283D3C|0|0x00283C90}
// PON_TEST: stub=0x0012D015:{1|0|1} poke=0x4090040C:0x40160000
PON_FUNC(0x00043913) bool SX2Game_InitLevel() {
    memset(g_gamePointers->m_444, 0, 0x25C);
    GamePointers* gp = g_gamePointers;
    if (!(gp->level == 19 && gp->loadpoint == 1 &&
          ((g_loadLevel_002EFB54 == 10 && g_loadLoadpoint_002EFB58 == 9) ||
           (g_loadLevel_002EFB54 == 11 && g_loadLoadpoint_002EFB58 == 7))) &&
        g_levelSave_002EED60 != NULL) {
        g_levelSave_002EED60->m_88 = 0;
        gp = g_gamePointers;
    }
    g_platformFlags_002EED30 &= ~0x20u;
    g_2EED58 = 0;
    SX2LevelInfo* info = LevelInfo_000C1513(gp, gp->level, gp->loadpoint, 1);
    if (info != NULL && info->m_18 && g_pPlayer->m_checkpoint[0] == 0)
        g_platformFlags_002EED30 |= 0x20;
    g_2FBEA0 = 0;
    g_2FBEA4 = 0;
    if (g_vp_002EEC5C->m_4C0 < 2)
        g_vp_002EEC5C->m_4C0 = 2;
    Fn_000F5DBD();
    Fn_0003AC87();
    g_loadGamePending_002EED48 = 0;
    if (g_flag_002EEC64 == 0 && g_debugSettings->m_2DC != 0)
        g_pfnParticlesFree_002EF39C(0);
    memset(g_padInput_002EED68, 0, sizeof(g_padInput_002EED68));
    g_vp_002EEC5C->cameraSector = NULL;
    s32 level = g_gamePointers->level;
    s32 loadpoint = g_gamePointers->loadpoint;
    if (g_levelIndex_002EED64 != -1 && g_levelIndex_002EED64 < 34 && g_saveOnLoad_002EEC90 != 0) {
        g_saveGame.m_190 = g_levelIndex_002EED64;
        g_louie_002EFB4C->Save_00144831(&g_saveGame, sizeof(SaveGame));
    }
    g_saveOnLoad_002EEC90 = 0;
    info = LevelInfo_000C1513(g_gamePointers, level, loadpoint, 1);
    if (info != NULL) {
        g_debugSettings->m_314 = info->type;
        switch (info->type) {
        case 0:
        case 3:
            SX2Game_SetSlots(0);
            Fn_00155A97(1);
            break;
        case 4:
            SX2Game_SetSlots(0);
            Fn_00155A97(0xB);
            break;
        }
    }
    if (g_pfn_002EF2E4 != NULL)
        g_pfn_002EF2E4();
    SXAlloc_Sync();
    Fn_000A5F52(g_vp_002EEC5C);
    SX2ResourceManager* rm = g_resourceManager_0030FDE8;
    if (rm != NULL && rm->m_38 && !rm->m_3A && !rm->m_3B)
        SXAlloc_Sync();
    RimTrace("InitLevel Check Allocations:\n");
    DebugHook1_00023ECD(1);
    SX2Game_CreateRimExecutors();
    DebugHook_00023ECD();
    g_allModules_0030B75C = 0;
    SX2Game_CreateModuleList();
    Fn_000F5DB3(0);
    Fn_0003DE52();
    if (g_gamePointers->m_140 != NULL &&
        (g_flag_002EEC64 == 0 || (g_resourceManager_0030FDE8 != NULL && g_resourceManager_0030FDE8->m_38)))
        g_gamePointers->m_140->OnLevelInit();
    g_vp_002EEC5C->farZ = 10000.0f;
    for (SX2Viewport* vp = g_viewports_002EF590; vp != NULL; vp = vp->next)
        vp->farZ = 10000.0f;
    SX2Game_SetTargetFps(true);
    if (!g_vp_002EEC5C->fightingCam->m_314)
        FightingCam_Fn_0004F859(g_vp_002EEC5C->fightingCam);
    Blender_Fn_0004CF1A(g_vp_002EEC5C->blender);
    Blender_Fn_0005498E(g_vp_002EEC5C->blender, 0, 1.0f);
    if (g_debugSettings->m_2DC != 0)
        g_pfnParticlesInit_002EF394();
    SetXboxLanguage_00156CF7();
    NP3()->SetLanguage_000D00BE(g_language_002EF5A0);
    Fn_0006731F();
    if (g_flag_002EEC64 == 0) {
        if (g_gamePointers->loadpoint < 0 || info == NULL) {
            if (g_debugSettings->m_2DC != 0) {
                RimTrace("WARNING: NON SCRIPTED PFX LEVELS ALL USE TESTWAD.WAD\n");
                while (!g_pfnParticlesLoadWad_002EF3DC("unscripted", "unscripted", 0))
                    ;
            }
        } else if (info->pfxWad == NULL || _stricmp(info->pfxWad, "NONE") == 0) {
            if (g_debugSettings->m_2DC != 0) {
                RimTrace("ERROR: SCRIPTER DID NOT ASSIGN PFX WADS TO THIS LEVEL, USEING TESTWAD.WAD\n");
                while (!g_pfnParticlesLoadWad_002EF3DC("unscripted", "unscripted", 0))
                    ;
            }
        } else if (g_debugSettings->m_2DC != 0) {
            while (!g_pfnParticlesLoadWad_002EF3DC(info->pfxWad, info->pfxWad, 0))
                ;
        }
    }
    g_gamePointers->m_1B0 = 0;
    Fn_000A7284(0);
    *g_gamePointers->m_40C = 0;
    g_gamePointers->m_6BC = 0;
    g_debugSettings->m_1A8 = 1;
    g_debugSettings->m_0B0 = 0;
    Fn_0015D6F4();
    if (g_pfnLevelStart_002EF554 != NULL)
        g_pfnLevelStart_002EF554(g_gamePointers);
    if (g_pfn_002EF290 != NULL)
        g_pfn_002EF290(1);
    return true;
}

// "firstTimeGame": starts a level: resets per-level state, runs InitLevel and
// loads the level (unless g_skipLevelLoad_002EEC50), and creates the
// viewport's extras object on first use.
// PON_TEST: ret=bool use=gp use=vp use=pfn poke=0x002EF594:{0x40800000|0x40800000|0} poke=0x409001B8:0x40100000
// PON_TEST: poke=0x002EEC7C:{0|5|7} poke=0x002EED20:{5|7} poke=0x002EEC50:{0|1} stub=0x00043913:1
// PON_TEST: poke=0x408804BC:{0|0x40110000} stub=0x00046D5B:{0x40120000|0}
PON_FUNC(0x00043D51) bool SX2Game_FirstTimeGame() {
    g_2FBE08 = 0;
    g_2FBE09 = 0;
    g_halfSteps_002EECAC = 0;
    if (g_debugSettings != NULL)
        g_debugSettings->m_2FC = 0;
    Fn_0003AC64();
    GamePointers* gp = g_gamePointers;
    *(s32*)(gp->m_1B8 + 0x8) = 0;
    *(s32*)(gp->m_1B8 + 0x214) = 0;
    *(s32*)(gp->m_1B8 + 0x428) = 0;
    gp->m_1B0 = 0xF;
    if (g_2EEC7C != 0 && g_2EED20 != g_2EEC7C)
        DebugHook1_00023ECD(1);
    g_2EEC7C = g_2EED20;
    RimTrace("firstTimeGame:\n");
    memset(g_padInput_002EED68, 0, sizeof(g_padInput_002EED68));
    if (!g_skipLevelLoad_002EEC50)
        SX2Game_InitLevel();
    RimTrace("\nLoading Level...\n");
    g_pfn_002EF290(1);
    if (!g_skipLevelLoad_002EEC50)
        SX2Game_LoadLevel((const char*)g_debugSettings->m_348);
    g_platformFlags_002EED30 &= 0x10;
    g_debugSettings->m_1A8 = 1;
    g_debugSettings->m_0B0 = 0;
    DebugHook3f_00023ECD(g_2EF5C4, g_2EF5C8, g_2EF5CC);
    if (g_vp_002EEC5C->extras == NULL)
        g_vp_002EEC5C->extras = new (SX2GAME_FILE, 0xFDA) SX2ViewExtras;
    return true;
}

// ---- sound and pause ---------------------------------------------------------------------------
// PON_TEST: args={0|1|0|7},{0|1|0x100},{1|0|0x80000000} ret=void poke=0x002EA6D8:0x40100000
PON_FUNC(0x00043ECE) void SX2Game_SetSoundState(s32 a, s32 b, s32 c) {
    Sound_SetState_0015D663(a != 0, b != 0, c != 0);
    NP3_Ensure_00022E10();
    if (a == 0)
        g_np3_002EA6D8->Fn_000CC577(1, 0);
    else
        g_np3_002EA6D8->Fn_000CC55C(1);
}

// Pushes only one argument: SX2Game_SetSoundState reads the two arguments
// left on the stack by the call before (0 and 1) as its b and c.
// PON_TEST: ret=void stub=0x0015D6BE:{0|1}
PON_FUNC(0x00043F15) void SX2Game_RestoreSoundState() {
    SX2Game_SetSoundState(!Sound_GetState_0015D6BE(0, 1), 0, 1);
}

// Pause (counted; platform flag bit 0) and resume of the game and its sound.
// PON_TEST: args=int,int ret=void poke=0x002EA6D8:0x40100000 poke=0x002EED34:{0|1|-1}
PON_FUNC(0x00043F2D) void SX2Game_PauseFrame(s32 a, s32 b) {
    g_pauseCount_002EED34++;
    g_platformFlags_002EED30 |= 1;
    NP3()->Pause_000CF2E7(a, b);
}

// PON_TEST: args=int,int ret=void poke=0x002EA6D8:0x40100000 poke=0x002EED34:{0|1|2|-1}
PON_FUNC(0x00043F53) void SX2Game_ResumeFrame(s32 a, s32 b) {
    if (g_pauseCount_002EED34 > 0 && --g_pauseCount_002EED34 == 0)
        g_platformFlags_002EED30 &= ~1u;
    NP3()->Resume_000CC494(a, b);
}

// PON_TEST: ret=void poke=0x002EED30:{0|1|3|2}
PON_FUNC(0x00043F84) void SX2Game_TogglePause() {
    if (g_platformFlags_002EED30 & 1)
        SX2Game_ResumeFrame(0, 0);
    else
        SX2Game_PauseFrame(0, 0);
}

// The pause button: toggles the pause, or with the Louie HUD lets Louie handle it.
// PON_TEST: ret=void use=dbg stub=0x00041DE0:{0|1|1} poke=0x408002E8:{0|1} poke=0x002EFB4C:0x40100000
// PON_TEST: poke=0x4010000C:{0x40110000|0}
PON_FUNC(0x00043FA0) void SX2Game_CheckPause() {
    if (!SX2Game_PausePressed())
        return;
    if (g_debugSettings->m_2E8 == 0) {
        SX2Game_TogglePause();
        return;
    }
    if (g_louie_002EFB4C->m_0C != NULL)
        LouiePause_000F8664(g_louie_002EFB4C->m_0C);
}

// Fades the sound out for the pause: mix program 0x5D, five updates 33 ms apart.
// PON_TEST: ret=int poke=0x002EA6D8:0x40100000 poke=0x002EA6DC:0x40110000 poke=0x002EB6A4:0x40120000
PON_FUNC(0x00043FCE) s32 SX2Game_FadeOutSound() {
    SX2SoundEngine* np3 = NP3();
    SX2MixMan* mix = MixMan();
    SX2Timer* timer = Timer();
    mix->StartProgram_000D2F39(0x5D, -1, 0);
    for (s32 i = 5; i != 0; i--) {
        np3->Update_000CEFF0(1.0f, 1.0f);
        timer->SleepMicro_000F0405(0x8234);
    }
    return 1;
}

// PON_TEST: ret=int poke=0x002EA6DC:0x40110000
PON_FUNC(0x0004402C) s32 SX2Game_FadeInSound() {
    MixMan()->Fn_000D2FB5(0x5D, -1, 0);
    return 1;
}

// Pauses (fading the sound out and stopping the mixer channels) or unpauses.
// PON_TEST: args=bool ret=void use=gp poke=0x002EEC95:{0|1|0|2} poke=0x002EA6D8:0x40100000 stub=0x00149747:0x40110000
PON_FUNC(0x00044046) void SX2Game_SetPaused(bool pause) {
    if (pause) {
        if (!g_paused_002EEC95) {
            g_paused_002EEC95 = 1;
            SX2SoundEngine* np3 = NP3();
            Mixer_Get_00149747()->Fn_00148FDE(0, -1);
            Mixer_Get_00149747()->Fn_00149062(-1);
            SX2Game_FadeOutSound();
            np3->Fn_000CB82A(1);
            np3->Fn_000CB82A(3);
        }
        g_gamePointers->m_000 |= 0x2000;
        return;
    }
    if (g_paused_002EEC95 == 1) {
        NP3_Ensure_00022E10();
        SX2Game_FadeInSound();
    }
    SX2Game_RestorePausedFlag();
    g_paused_002EEC95 = 0;
}

// Pause/resume of the sound engine together with the frame (referenced by
// 0x000156C3 as a callback).
// PON_TEST: args={1|0|2} ret=void poke=0x002EA6D8:0x40100000
PON_FUNC(0x000440C9) void SX2Game_PauseWithSound(s32 pause) {
    NP3_Ensure_00022E10();
    if (pause == 1) {
        g_np3_002EA6D8->Fn_000CBD16();
        SX2Game_PauseFrame(0, 0);
    } else {
        g_np3_002EA6D8->Fn_000CBD77();
        SX2Game_ResumeFrame(0, 0);
    }
}

// Enters (0) or leaves (non-zero) a state with the sound stopped and the
// resource manager held (hypothesis: the dashboard/system menu).
// PON_TEST: args={0|1|0|5} ret=void poke=0x002EA6D8:0x40100000 poke=0x002F20D6:{0|1}
PON_FUNC(0x000440FC) void SX2Game_SuspendForMenu(s32 leave) {
    if (leave == 0) {
        if (!s_suspended) {
            NP3();
            g_np3_002EA6D8->Fn_000CBDE0();
            SX2Game_HoldStreaming(1);
            s_suspended = 1;
            return;
        }
    } else if (!s_suspended) {
        return;
    }
    SX2Game_HoldStreaming(0);
    s_suspended = 0;
    NP3();
    g_np3_002EA6D8->Fn_000CBDE5();
}

// Per-frame pause handling while a NIM script runs (hypothesis: skippable
// cutscenes): button 8 of pad 0 pauses once the script has been seen before or
// 45 frames passed; while paused the effects update and the extras are stepped.
// The harness counts this function's register saves (push ebx/esi after the
// first load) as two arguments of the argument-less SaveGame_RecordNim call;
// argmask excludes those words.
// PON_TEST: ret=void seeds=256 use=gp poke=0x40900144:{0x40A00000|0x40A00000|0} poke=0x0030F780:{0x40100000|0x40100000|0}
// PON_TEST: argmask=0x0003FA9A:0:0 argmask=0x0003FA9A:1:0
// PON_TEST: poke=0x40100004:{0|0x4000|0} poke=0x002EEC74:{0|0|1|5|-1} poke=0x002EEC95:{0|0|1|2}
// PON_TEST: poke=0x002EEC96:{0|1} stub=0x0003FA9A:{0|1} poke=0x40A00178:0x40B00000 poke=0x002EED30:{0|0|1}
// PON_TEST: poke=0x40A0008A:{0|2|2} poke=0x40900000:{0|0x10} stub=0x0003A84C:{0|1}
// PON_TEST: poke=0x002EF398:0x00166310 poke=0x002EEC5C:0x40880000 poke=0x408804BC:{0x40C00000|0}
PON_FUNC(0x00044154) void SX2Game_UpdatePause() {
    SX2GameActor* player = (SX2GameActor*)g_gamePointers->playerActor;
    if (player == NULL || g_nimRim_0030F780 == NULL || (Rim_Flags(g_nimRim_0030F780) >> 14 & 1)) {
        SX2Game_UpdateHint(0);
        g_2EEC96 = 0;
        if (g_paused_002EEC95) {
            SX2Game_SetPaused(false);
            SX2Game_UpdateTimeScale();
        }
        g_nimFrames_002EEC74 = 0;
    } else {
        g_hintTimer_002EEC70 = 0;
        if (g_nimFrames_002EEC74 == 0) {
            if (g_paused_002EEC95)
                goto counted;
            g_nimFrames_002EEC74 = 45;
        }
        if (g_nimFrames_002EEC74 > 0 && --g_nimFrames_002EEC74 == 0)
            g_nimFrames_002EEC74 = -1;
    counted:
        if (!g_2EEC96 && SaveGame_RecordNim())
            g_2EEC96 = 1;
        if (g_paused_002EEC95 == 1)
            player->ai->m_608 = 3;
        if (!(g_platformFlags_002EED30 & 1) &&
            (!(player->flags8A & 2) ||
             ((g_gamePointers->m_000 & 0x10) && !g_2EEC96 && g_nimFrames_002EEC74 == -1))) {
            if (Pad_IsPressed_0003A84C(g_pads_00310188[0], 8)) {
                SX2Game_SetPaused(true);
                Fn_0003AC87();
            }
        } else {
            if (!g_paused_002EEC95)
                return;
            SX2Game_SetPaused(false);
            SX2Game_UpdateTimeScale();
        }
    }
    if (g_paused_002EEC95) {
        g_pfnEffects_002EF398(1, 0, 10.0f);
        Fn_000A5C9D(g_gamePointers);
        for (s32 i = 10; i != 0; i--) {
            if (g_vp_002EEC5C->extras != NULL)
                ViewExtras_Step_000AB5CC(g_vp_002EEC5C->extras);
        }
    }
}

// ---- level unload ---------------------------------------------------------------------------------
// "SX2UNLOADLEVEL": stores the save game record of the level being left,
// then frees actors, cutscene, physics, resource manager, sounds, AI, navmesh,
// particles, RIM executors and Louie, and resets the per-level state.
// `freeAll` also releases the mixer's level items (and is passed to the
// particle system).
// PON_TEST: args=bool ret=void seeds=128 use=gp use=dbg use=vp use=pfn poke=0x002EA6D8:0x40100000
// PON_TEST: stub=0x00149747:0x40110000 poke=0x002EB6AC:{0|0x40120000} poke=0x0030FDE8:{0x40130000|0x40130000|0}
// PON_TEST: poke=0x40130038:{0|1|0x01000100|0x00010001} poke=0x002EFB54:{-1|-1|10|3} poke=0x002EFB58:{1|0}
// PON_TEST: poke=0x002EED4C:{5|17|19|11} poke=0x002EED50:{0|3|2} poke=0x40900120:{5|17|19|19} poke=0x40900124:{0|1|2}
// PON_TEST: stub=0x0003BBE8:{-1|5|40|0} poke=0x002EED60:0x40140000 poke=0x002CF220:0x40200000
// The actor list head points at the game pointers so that the stub of the
// actor free (0x000B4160) can clear the actor count through its argument.
// PON_TEST: poke=0x4090010C:{0|1|3} poke=0x4090014C:0x40900000 out=0x000B4160:0@0x10C:0
// PON_TEST: poke=0x40900154:{0|0x40150000} poke=0x40900110:{0|2|1}
// PON_TEST: poke=0x40150048:{0|0x40160000} poke=0x4015004C:{0x40160000|0} poke=0x40150050:{0x40160000|0}
// PON_TEST: poke=0x40160044:{1|0} poke=0x401500AC:0x40160000 poke=0x401500B0:{0|0x40160000} poke=0x401500B4:0
// PON_TEST: poke=0x002EFB4C:{0x40170000|0} poke=0x4090013C:{0|0x40180000} poke=0x002EEC64:{0|1}
// PON_TEST: poke=0x002EFB34:{0|0x40190000} poke=0x002EFB0C:0x0004696D poke=0x409001B8:0x401A0000
// PON_TEST: poke=0x408804BC:{0x401B0000|0} poke=0x40880288:{0x401C0000|0} poke=0x401C0314:{0|1}
// PON_TEST: poke=0x002EF558:{0|0x00023ECD} poke=0x40900140:{0|0x401D0000} poke=0x401D0000:0x401E0000
// PON_TEST: poke=0x401E0054:0x00138582 poke=0x401D0014:{0|1|2|5} poke=0x409001BC:{0|0x401F0000}
// PON_TEST: poke=0x40900170:{0|0x40210000} poke=0x4021008C:{0|0x40220000} poke=0x40210048:{0x40220000|0}
// PON_TEST: poke=0x002EED30:{0|2} poke=0x0030B75C:{0|1} poke=0x40900160:{0|0x40230000}
// PON_TEST: poke=0x4090040C:0x40240000 poke=0x40900410:0 stub=0x00118AAB:0x0030F770
PON_FUNC(0x000442BF) void SX2UnloadLevel(bool freeAll) {
    g_327174 = 0;
    g_32712C = 0;
    g_326FBC = 0;
    g_3271BC = 0;
    g_gamePointers->m_000 |= 0x2000;
    Fn_0014E755();
    NP3()->Fn_000CC42C();
    g_gamePointers->prevLevel = g_gamePointers->level;
    g_gamePointers->prevLoadpoint = g_gamePointers->loadpoint;
    g_2FBE08 = 0;
    g_2FBE09 = 0;
    Mixer_Get_00149747()->Fn_00148F78(0, -1, -1);
    Mixer_Get_00149747()->Fn_00148FDE(0, -1);
    Mixer_Get_00149747()->Fn_00149062(-1);
    Fn_000BEAFD();
    SX2Game_ResetCameraMode();
    g_nimRim_0030F780 = NULL;
    if (g_cutscene_002EB6AC != NULL) {
        delete g_cutscene_002EB6AC;
        g_cutscene_002EB6AC = NULL;
    }
    Fn_0003AC87();
    g_2EFAF4 = 0.0f;
    g_2EFAF0 = 0.0f;
    g_2EFAEC = 0.0f;
    g_2EFAE8 = 0.0f;
    if (g_resourceManager_0030FDE8 != NULL)
        g_resourceManager_0030FDE8->Fn_0014C1A3();
    g_slots_002EB778[0] = 0x4C;
    g_slots_002EB778[1] = 0x4C;
    g_slots_002EB778[2] = 0x4C;
    g_slots_002EB778[3] = 0x4C;
    g_slots_002EB778[4] = 0x4C;
    g_slots_002EB778[5] = 0x4C;
    g_slots_002EB778[6] = 0x4C;
    g_slots_002EB778[7] = 0x4C;
    SX2Game_SetTargetFps(false);
    RimTrace("FREEING ACTOR DATA!\n");
    if (g_pfn_002EF2E4 != NULL)
        g_pfn_002EF2E4();
    GamePointers* gp = g_gamePointers;
    RimTrace("FREEING CUTSCENE!\n");
    s32 levelIndex;
    if (g_loadLevel_002EFB54 == -1)
        levelIndex = LevelLookup_0003BBE8(g_nextLevel_002EED4C, g_nextLoadpoint_002EED50, 0);
    else
        levelIndex = LevelLookup_0003BBE8(g_loadLevel_002EFB54, g_loadLoadpoint_002EFB58, 0);
    if ((g_nextLevel_002EED4C == g_gamePointers->level && g_nextLoadpoint_002EED50 == g_gamePointers->loadpoint) ||
        (g_gamePointers->level == 19 && g_gamePointers->loadpoint == 2))
        levelIndex = -1;
    g_levelIndex_002EED64 = levelIndex;
    if (levelIndex == -1 || levelIndex >= 34 || (g_gamePointers->level == 19 && g_gamePointers->loadpoint == 1)) {
        if (g_gamePointers->level == 17 && g_nextLevel_002EED4C == 17 &&
            (g_nextLoadpoint_002EED50 == 0 || g_nextLoadpoint_002EED50 == 3))
            g_saveGame.flagsAC = g_pPlayer->m_flagsAC;
        g_saveOnLoad_002EEC90 = 0;
    } else {
        g_saveOnLoad_002EEC90 = 1;
        g_levelSave_002EED60->m_04 = (s16)g_nextLevel_002EED4C;
        g_levelSave_002EED60->m_06 = (s16)g_nextLoadpoint_002EED50;
        g_levelSave_002EED60->m_00 = (s16)g_loadLevel_002EFB54;
        g_levelSave_002EED60->m_02 = (s16)g_loadLoadpoint_002EFB58;
    }
    g_progressSeen_002EEC78 = 0;
    if (levelIndex == -1) {
        if (g_nextLevel_002EED4C == 19 && g_nextLoadpoint_002EED50 == 2)
            memset(g_levelSave_002EED60, 0, sizeof(SaveGameLevelSpecific));
    } else {
        SaveGame_StoreLevelState(false);
        SaveGame_RedirectLevel(&g_levelIndex_002EED64);
        SaveGame_StoreLevel();
    }
    g_pPlayer->Shutdown();
    RimTrace("FREE WEATHER SYSTEMS!\n");
    SX3WeatherSystem_FreeAll();
    RimTrace("FREE ANTIGRAV REGIONS!\n");
    Fn_00103D3E();
    RimTrace("FREEING ACTORS!\n");
    Actors_FreeAll_000B3E23(gp, 1);
    while (gp->actorCount != 0)
        Actor_Free_000B4160(gp->m_14C);
    gp->m_14C = NULL;
    NP3()->Update_000CEFF0(1.0f, 1.0f);
    Fn_0006B71A();
    if (freeAll && gp->m_154 != NULL) {
        Mixer_Get_00149747()->Fn_00149456(-1);
        u8* item = gp->m_154;
        for (s32 i = 0; i < gp->m_110; i++) {
            u8* a = *(u8**)(item + 0x48);
            if (a != NULL && (a[0x44] & 1))
                Fn_000ABB96(item);
            u8* b = *(u8**)(item + 0x4C);
            u8* c;
            if ((b != NULL && (b[0x44] & 1)) || ((c = *(u8**)(item + 0x50)) != NULL && (c[0x44] & 1)))
                Fn_000ABB96(item);
            item += 100;
        }
    }
    if (g_louie_002EFB4C != NULL)
        g_louie_002EFB4C->Fn_00145CF6();
    if (g_pfn_002EFB30 != NULL)
        g_pfn_002EFB30();
    SXAlloc_FreeAllPending();
    NP3()->Fn_000CF1EC();
    g_gamePointers->rimExecute->Fn_0012BCF9();
    Fn_000A5C9D(gp);
    Fn_000A5F52(g_vp_002EEC5C);
    if (gp->m_13C != NULL) {
        Level_Free_000C5124((SX2Level*)gp->m_13C);
        if (g_flag_002EEC64 == 0 || (g_resourceManager_0030FDE8 != NULL && !g_resourceManager_0030FDE8->m_39))
            gp->m_13C = NULL;
    }
    NP3()->Update_000CEFF0(1.0f, 1.0f);
    g_vp_002EEC5C->m_28C = -1.0f;
    Blender_Fn_0004CF2E(g_vp_002EEC5C->blender);
    g_cutscene_0030ABAC = 0;
    RimTrace("FREEING OTHER DATA!\n");
    gp->playerActor = NULL;
    if (g_2EFB34 != NULL)
        g_pfnFree(g_2EFB34);
    g_2EFB38 = 0;
    g_2EFB34 = NULL;
    *(s32*)(gp->m_1B8 + 8) = 0;
    g_vp_002EEC5C->cameraTarget = NULL;
    g_vp_002EEC5C->visibleCount = 0;
    if (g_vp_002EEC5C->extras != NULL)
        ViewExtras_Free_000AB617(g_vp_002EEC5C->extras);
    if (g_vp_002EEC5C->fightingCam != NULL && g_vp_002EEC5C->fightingCam->m_314)
        FightingCam_FreeCollider_0004CAB7(g_vp_002EEC5C->fightingCam);
    if (g_pfnLevelEnd_002EF558 != NULL)
        g_pfnLevelEnd_002EF558(gp);
    Fn_000A7220(1);
    ViewExtras_Set_000A9E2A(g_vp_002EEC5C->extras, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0);
    Fn_000A7284(0);
    GamePointers140* object = g_gamePointers->m_140;
    if (object != NULL) {
        if (object->m_14 > 1)
            object->m_14 = 1;
        SX2Game_SetSoundState(0, 0, 1);
        g_gamePointers->m_140->OnLevelUnload();
    }
    SX2Game_SetSoundState(0, 0, 0);
    Fn_000ACCE3();
    DebugHook1_00023ECD(0);
    RimTrace("FREEING PHYSICS!\n");
    if (gp->collisionWorld != NULL) {
        CollisionWorld_Destroy_001032DB(gp->collisionWorld);
        gp->collisionWorld = NULL;
    }
    if (gp->m_170 != NULL) {
        if (*(void**)(gp->m_170 + 0x8C) != NULL)
            g_pfnFree(*(void**)(gp->m_170 + 0x8C));
        if (*(void**)(gp->m_170 + 0x48) != NULL)
            g_pfnFree(*(void**)(gp->m_170 + 0x48));
        g_pfnFree(gp->m_170);
        gp->m_170 = NULL;
    }
    RimTrace("FREEING RESOURCE MANAGER!\n");
    SX2ResourceManager* rm = g_resourceManager_0030FDE8;
    if (rm != NULL && (g_flag_002EEC64 == 0 || (g_platformFlags_002EED30 & 2) || !rm->m_3A)) {
        rm->m_38 = true;
        g_resourceManager_0030FDE8->Free_0014E7DD();
    }
    RimTrace("FREEING SOUNDS!\n");
    Fn_000C87EE();
    Fn_000C7A25();
    RimTrace("CLEANING UP AI AI Schedled events\n");
    g_aiEvents_00303C50.Clear_000A5259();
    RimTrace("CLEANING UP AI POINTERS!\n");
    g_aiPointers_002FBEA8.Clear_0009CF04(0);
    RimTrace("FREEING NAVMESH MEMORY (AI allocated PolyMeshes, not streamed tables)\n");
    Fn_0009F519();
    RimTrace("FREEING PARTICLES!\n");
    if (g_debugSettings->m_2DC != 0)
        g_pfnParticlesFree_002EF39C(freeAll);
    g_2EED44 = 0;
    SX2Game_FreeRimExecutors();
    RimTrace("FREE LOUIE\n");
    if (g_flag_002EEC64 == 0 || (g_resourceManager_0030FDE8 != NULL && g_resourceManager_0030FDE8->m_38))
        g_louie_002EFB4C->Free_00144D3C();
    RimTrace("SX2UNLOADLEVEL COMPLETE\n");
    Fn_000F5DBD();
    if (g_flag_002EEC64 == 0 || g_allModules_0030B75C != 0) {
        SX2ModuleList* modules = (SX2ModuleList*)gp->m_160;
        if (modules != NULL) {
            delete modules;
            gp->m_160 = NULL;
        }
    }
    CGameRimDialogLoader::GetInstance()->DestroyInstance();
    gp->m_004 = 0;
    gp->m_008 = 0.0f;
    *gp->m_40C = 0;
    gp->m_6BC = 0;
    NP3()->Update_000CEFF0(1.0f, 1.0f);
    NP3()->Update_000CEFF0(1.0f, 1.0f);
    rm = g_resourceManager_0030FDE8;
    if ((g_flag_002EEC64 == 0 || (rm != NULL && rm->m_38)) && !rm->m_3B)
        SXAlloc_46A6C();
    g_levelsLoaded_002EEC68--;
    DebugHook_00023ECD();
}

// ---- the frame loop -------------------------------------------------------------------------------
// "SX2GameMain()": one frame of the game: level start on the first frame,
// frame steps, pause, RIM scripts, Louie, physics, the actor / camera /
// viewport steps (up to three per frame), sound and the disk manager.
// PON_TEST: ret=void seeds=256 use=dbg use=pfn poke=0x002EF590:0x40880000 poke=0x40880480:0 poke=0x4088047C:0x40900000
// PON_TEST: poke=0x002EEC8C:{1|0|2|1} stub=0x00043D51:{1|0} poke=0x002EFB40:0x00023ECD poke=0x002F20D7:{0|1}
// PON_TEST: stub=0x00040D80:{1|2|3|0} out=0x00040D80:1:{1|2|3|0} poke=0x40900004:{0|1|6|9} poke=0x002EED30:{0|0|1}
// PON_TEST: poke=0x408002EC:{1|1|0} poke=0x40900410:{0x40100000|0x40100000|0} poke=0x40100000:0x00283B3C
// PON_TEST: poke=0x002EEC18:{1|0|1} poke=0x002EEC19:{0|1} stub=0x0012B6FD:{0|1} poke=0x0030FDE8:{0x40110000|0}
// PON_TEST: poke=0x40110038:{1|0} poke=0x4090014C:{0x40A00000|0} poke=0x40A00080:{0|0x40A10000} poke=0x40A10080:0
// PON_TEST: poke=0x408804C8:{0|1} poke=0x409001BC:{0|0x40120000} poke=0x002EEC95:{0|1|0}
// PON_TEST: poke=0x002EEC64:{0|1} poke=0x002EFB4C:0x40130000 poke=0x40900144:{0x40A00000|0}
// PON_TEST: poke=0x40A00178:{0x40140000|0} poke=0x401405D5:{1|1|0} poke=0x408802B0:{0x3D088889|0x3C888889|0x7FC00000|0x3C000000}
// PON_TEST: poke=0x002EECA4:{0x3D088889|0x3C888889} poke=0x002EECB0:{0x3D088889|0x40000000|0x3E000000}
// PON_TEST: stub=0x000F4ECB:{1|0} poke=0x002EA6D8:0x40150000 stub=0x00149747:0x40160000
PON_FUNC(0x00044A41) void SX2GameMain() {
    g_vp_002EEC5C = g_viewports_002EF590;
    g_gamePointers = g_viewports_002EF590->gamePointers;
    if (g_levelFrame_002EEC8C == 0 && !SX2Game_FirstTimeGame())
        return;
    if (g_levelFrame_002EEC8C == 1 && g_pfnFirstFrame_002EFB40 != NULL)
        g_pfnFirstFrame_002EFB40(0);
    g_levelFrame_002EEC8C++;
    GamePointers* gp = g_gamePointers;
    s32 steps;
    s32 count = SX2Game_FrameSteps(s_noCatchUp, &steps);
    s_noCatchUp = 0;
    SX2Game_CheckPause();
    if (g_gamePointers->m_004 > 5)
        SX2Game_UpdatePause();
    if (g_gamePointers->m_004 == 0) {
        SX2Game_ResumeFrame(0, 0);
        count = 1;
        steps = 1;
        g_2EECC4 = g_2EECC8;
    }
    if (!(g_platformFlags_002EED30 & 1)) {
        Fn_000B48CB();
        g_gamePointers->m_1D4 = 0;
        if (gp->m_004 != 0 && !(g_platformFlags_002EED30 & 1)) {
            bool ran = false;
            if (g_debugSettings->m_2EC != 0 && g_gamePointers->rimExecute != NULL) {
                if (g_rpgActive_002EEC18) {
                    if (g_rpgFlag_002EEC19)
                        RpgInterface_Fn_0003ECF4(&g_rpgInterface_002EEC14);
                    else
                        RpgInterface_Fn_0003ED1A(&g_rpgInterface_002EEC14);
                }
                g_30A020 = 0;
                ran = g_gamePointers->rimExecute->Update();
            }
            if (g_resourceManager_0030FDE8 != NULL)
                g_resourceManager_0030FDE8->Fn_0014ECBF();
            if (ran) {
                for (SX2GameActor* a = (SX2GameActor*)g_gamePointers->m_14C; a != NULL; a = a->next)
                    a->m_108 = a->m_0F0;
            }
        }
        SX2Game_UpdateLouie(count);
        g_pfn_002EF290(g_vp_002EEC5C->m_4C8 == 0);
        if (g_gamePointers->collisionWorld != NULL)
            CollisionWorld_Step_0010592B(g_gamePointers->collisionWorld,
                                         g_paused_002EEC95 ? 0.06666667f : g_2EECC4 * 0.033333335f);
        g_lastStep_002EECC0 = 0;
        s32 last = count;
        if (steps > count)
            last = steps;
        g_frameStep_002EECBC = 1;
        if (last >= 1) {
            s32 firstA = last - count;
            s32 firstB = last - steps;
            do {
                bool a = true;
                if (g_frameStep_002EECBC > firstA) {
                    if (g_frameStep_002EECBC == last)
                        g_lastStep_002EECC0 = 1;
                } else {
                    a = false;
                }
                bool b = g_frameStep_002EECBC > firstB;
                if (a) {
                    g_aiPointers_002FBEA8.Fn_0009D593();
                    Fn_000B19EC();
                }
                if (b)
                    SX2Game_UpdateTimeScale();
                SX2Game_StepPrePhysics(a, b);
                if (b) {
                    Camera_Update_0004B2F8(&g_vp_002EEC5C->m_234);
                    SX2Game_UpdateViewport();
                }
                SX2Game_StepPostPhysics(a, b);
                if (b) {
                    Fn_000C77DD((SX2Level*)g_gamePointers->m_13C);
                    if (g_debugSettings->m_2DC != 0) {
                        Fn_000C0EB9((SX2Level*)g_gamePointers->m_13C);
                        Fn_000C0D1F((SX2Level*)g_gamePointers->m_13C);
                    }
                }
                g_frameStep_002EECBC++;
            } while (g_frameStep_002EECBC <= last);
        }
        if (g_flag_002EEC64 == 0)
            SX2Game_InitLouie();
        else if (g_resourceManager_0030FDE8 != NULL && g_resourceManager_0030FDE8->m_38)
            g_louie_002EFB4C->Fn_00144DD7();
        Fn_000C5BFF((SX2Level*)g_gamePointers->m_13C);
    } else {
        Camera_Update_0004B2F8(&g_vp_002EEC5C->m_234);
        SX2Game_UpdateViewport();
        SX2Game_UpdateLouie(count);
        if (g_gamePointers->m_004 < 2) {
            g_gamePointers->m_004++;
            g_gamePointers->m_008 = g_gamePointers->m_008 + 1.0f;
        }
    }
    Mixer_Get_00149747()->Fn_00148C1F();
    f32 scale = 1.0f;
    SX2GameActor* player = (SX2GameActor*)g_gamePointers->playerActor;
    if (player != NULL && player->ai != NULL && (player->ai->flags5D5 & 1))
        scale = g_vp_002EEC5C->dt / g_frameTime_002EECA4;
    f32 volume = g_frameTimeAcc_002EECB0 * 0.5f * scale;
    Fn_000B3DCE();
    if (0.5f > scale)
        scale = 0.5f;
    else if (scale > 1.0f)
        scale = 1.0f;
    if (0.5f > volume)
        volume = 0.5f;
    else if (volume > 1.0f)
        volume = 1.0f;
    NP3()->Update_000CEFF0(volume, scale);
    Fn_0002CD82();
    if (!g_diskMan_002EB708->Update_000F4ECB(1))
        RimTrace("SX2GameMain():  Failed to update DiskMan!\n");
    Fn_000A8647();
    DebugHookGp_00023ECD(g_gamePointers);
}

// The game's per-frame entry (called by main, 0x0015672D): engine start on the
// first frame, frame-rate bounds, the frame scale, pad and platform hooks, and
// SX2GameMain while the game state is 2.
// PON_TEST: ret=void use=pfn poke=0x002EEC88:{0|1|5} stub=0x00043505:0 poke=0x002EECCC:{0x42700000|0x41F00000|0x7FC00000}
// PON_TEST: poke=0x002F20D8:{0|0x42480000|0x4270CCCD} poke=0x002CEDD0:{0x43480000|0x41A00000|0x41F1999A} stub=0x0003FBB4:float
// PON_TEST: stub=0x0003A84C:{0|1} poke=0x002EF238:{2|3} stub=0x00044A41:0 poke=0x002EEC80:{0|1}
PON_FUNC(0x00044EC5) void SX2Game_Frame() {
    if (g_frameCount_002EEC88 == 0)
        SX2FirstTimeEngine();
    Fn_0003E0B3();
    g_pfnFrameStart_002EF3D8(1);
    f32 fps = g_fps_002EECCC;
    f32 maxFps = s_maxFps;
    if (fps > maxFps)
        maxFps = fps;
    f32 minFps = s_minFps;
    if (minFps > fps)
        minFps = fps;
    s_maxFps = maxFps - 0.05f;
    s_minFps = minFps + 0.05f;
    g_frameScale_002EED2C = SX2Game_FrameScale();
    if (Pad_IsPressed_0003A84C(g_pads_00310188[0], 5))
        Pad_Fn_0003A7E9(g_pads_00310188[0], 10);
    if (g_pfn_002EFB2C != NULL)
        g_pfn_002EFB2C();
    if (g_gameState_002EF238 == 2)
        SX2GameMain();
    if (g_2EEC80 && g_frameCount_002EEC88 != 0)
        g_frameCount_002EEC88++;
    g_pfnFrameEnd_002EF298(1);
    g_frameCount_002EEC88++;
}

// ---- sector visibility ----------------------------------------------------------------------------
// Follows the segment a -> b through the portals of `sector` (a in front of a
// portal, b behind it, the crossing point inside the portal's edges with 10
// units to spare), at most 64 sectors deep. Called from other files.
// Returns the sector it was given (it stays in EAX), or what the recursion
// returns; five callers in other files use the result (found by the Mac port).
// PON_TEST: args=ptr,ptr,ptr,{0|5|64|65} ret=ptr seeds=2048 poke=0x40200148:{1|2|3|0}
// PON_TEST: poke=0x40200174:0x40300000 poke=0x40300000:{-1|0|2} poke=0x4030009C:{1|-1}
// PON_TEST: poke=0x40100100:{0x3F9D70A4|0xC0000000|0x7FC00000} poke=0x40000100:{0xC0123456|0x3F800000}
// PON_TEST: poke=0x40100104:float poke=0x40100108:float poke=0x40000104:float poke=0x40000108:float
// PON_TEST: poke=0x40300038:{0x3F800000|0x3F3504F3} poke=0x4030003C:{0|0x3E4CCCCD} poke=0x40300040:{0|0x3F3504F3}
// PON_TEST: poke=0x40300044:{0|0x3F000000|0x3DCCCCCD}
// PON_TEST: poke=0x40300048:{0|0|0|0x3F800000|0x3F3504F3} poke=0x4030004C:{0|0|0|0x3E4CCCCD} poke=0x40300054:{0x41200000|0|0x41300000|0x41200000}
// PON_TEST: poke=0x40300064:{0|0x41300000|0x41200000} poke=0x40300058:{0|0x3F3504F3}
// PON_TEST: poke=0x40300050:{0|0|0|0x3F3504F3} poke=0x4030005C:0 poke=0x40300060:0 poke=0x40300068:0 poke=0x4030006C:0
// PON_TEST: poke=0x40300070:0 poke=0x40300078:0 poke=0x4030007C:0 poke=0x40300080:0
// PON_TEST: poke=0x40300074:{0|0x41300000|0x41200000} poke=0x40300084:{0|0x41300000|0x7FC00000|0x41200000}
// PON_TEST: poke=0x002EEC54:0x40900000 poke=0x4090013C:0x40940000 poke=0x4094009C:0x40950000
PON_FUNC(0x00044F93) SX2Sector* Vis_TraceSegment(const Vec3* a, const Vec3* b, SX2Sector* sector, s32 depth) {
    if (depth > 64)
        return sector;
    s32 count = sector->portalCount;
    if (count == 0)
        return sector;
    SX2Portal* p = sector->portals;
    for (; count > 0; count--, p++) {
        if (p->target < 0)
            continue;
        f32 db = b->x * p->plane.n.x + b->y * p->plane.n.y + b->z * p->plane.n.z + p->plane.d;
        if (!(db <= 0.0f))
            continue;
        f32 da = a->x * p->plane.n.x + p->plane.n.z * a->z + p->plane.n.y * a->y + p->plane.d;
        if (!(da > 0.0f))
            continue;
        f32 t = da / (da - db);
        f32 x = (b->x - a->x) * t + a->x;
        f32 y = (b->y - a->y) * t + a->y;
        f32 z = (b->z - a->z) * t + a->z;
        bool inside = true;
        for (s32 i = 0; i < 4 && inside; i++) {
            const Plane* e = &p->edges[i];
            inside = e->n.z * z + e->n.y * y + e->n.x * x + e->d <= 10.0f;
        }
        if (inside)
            return Vis_TraceSegment(a, b, &Level()->sectors[p->target], depth + 1);
    }
    return sector;
}

// True unless the sphere lies behind one of the planes: the viewport's near,
// side and far planes for the start sector (or none), else the near plane and
// the sector's four screen-rectangle planes. Called from other files.
// The harness counts the register saves (push esi/edi after the first loads)
// as two more arguments of the Plane_Dist calls; argmask excludes them.
// PON_TEST: args=ptr,ptr,float,ptr ret=bool seeds=128 poke=0x40000100:{0|0x40400000|0x40000100}
// PON_TEST: argmask=0x00023EAD:2:0 argmask=0x00023EAD:3:0
// PON_TEST: poke=0x403003E8:{0x40000100|0} poke=0x40000164:0x40500000 poke=0x40300060:{0|0x40000000}
PON_FUNC(0x00045180) bool Vis_SphereVisible(SX2Sector* sector, const Vec3* center, f32 radius, SX2Viewport* vp) {
    f32 limit;
    if (sector == NULL || sector == vp->startSector) {
        limit = -radius;
        if (!(Plane_Dist_00023EAD(center, &vp->worldPlanes[4]) > (x87)limit))
            return false;
        for (s32 i = 0; i < 4; i++) {
            if (!(Plane_Dist_00023EAD(center, &vp->worldPlanes[i]) > (x87)limit))
                return false;
        }
        return Plane_Dist_00023EAD(center, &vp->worldPlanes[5]) > (x87)limit;
    }
    const Plane* planes = sector->planes;
    limit = -radius;
    if (!(Plane_Dist_00023EAD(center, &vp->worldPlanes[4]) > (x87)limit))
        return false;
    for (s32 i = 0; i < 3; i++) {
        if (!(Plane_Dist_00023EAD(center, &planes[i]) > (x87)limit))
            return false;
    }
    return Plane_Dist_00023EAD(center, &planes[3]) > (x87)limit;
}

// Synchronises the door of a portal with the door on the other side (state,
// animation and open flags; the side that is open wins) and, while a solid
// door moves (10 frames from its start), pushes the actors of the other sector
// out of its way. False if the door's first object is in state `doorState`
// (the portal is closed, hypothesis).
// Fixture: portal 0x40200100 of sector 0x40100100 (doors 0x40300000, objects
// 0x40400000 with states 0x40500000/0x40510000), other sector 0x40950000
// (doors 0x40600000, objects 0x40700000 with states 0x40C00000/0x40C10000).
// PON_TEST: args=ptr,ptr,ptr ret=bool seeds=2048 use=gp poke=0x40200190:{0|0x10000|0xFFFF0000}
// PON_TEST: poke=0x40200194:{7|9} poke=0x40200198:{0x10000|0x1FFFF|0xFFFF0000|0x10000}
// PON_TEST: poke=0x4010016C:0x40300000 poke=0x40100168:0x40400000 poke=0x40100100:0
// PON_TEST: poke=0x4030007C:{0x40310000|0x40310000|0} poke=0x40300104:0x40310000 poke=0x40310000:0x00010000
// PON_TEST: poke=0x40300078:{2|2|1} poke=0x40300100:{2|1} poke=0x40300030:{0x01000000|0x01800400|0x01000000|0}
// PON_TEST: poke=0x403000B8:{0x01000000|0x01000000|0x800000|0x01800400|0x400} poke=0x40300033:{1|1|1|0} poke=0x40300048:0x3F800000
// PON_TEST: poke=0x40400064:{0x40500000|0x40500000|0} poke=0x404000F4:{0x40510000|0} poke=0x40400052:{4|4|4|0} poke=0x404000E2:{0|4}
// PON_TEST: poke=0x40500000:{0x70000|0x90000} poke=0x40500044:{0x40520000|0} poke=0x4050004C:{0x40530000|0x40530000|0x40530000|0}
// PON_TEST: poke=0x40510000:0x50000 poke=0x40510044:0x40520010 poke=0x4051004C:{0x40540000|0}
// PON_TEST: poke=0x40530000:{0x41000000|0x41000000|0x40A00000|0x42000000} poke=0x40530004:5 poke=0x4053000C:{0x140|0x240|0x40|0x400|0x40}
// PON_TEST: poke=0x40540000:{0x41000000|0} poke=0x4054000C:{0x100|0x200|0}
// PON_TEST: poke=0x4094009C:0x40950000 poke=0x40950000:0 poke=0x4095006C:0x40600000 poke=0x40950068:0x40700000
// PON_TEST: poke=0x40600078:{2|1} poke=0x4060007C:0x40610000 poke=0x40610000:0x00000001 poke=0x40600030:{0x800400|0}
// PON_TEST: poke=0x40600100:{2|1} poke=0x40600104:0x40610000 poke=0x406000B8:{0x800000|0x800000|0x800000|0}
// PON_TEST: poke=0x40700064:{0x40C00000|0} poke=0x407000F4:{0x40C10000|0x40C00000} poke=0x40700052:{4|0} poke=0x407000E2:{0|4}
// PON_TEST: poke=0x40C00000:0x30000 poke=0x40C00044:{0x40C20000|0} poke=0x40C0004C:{0x40C30000|0}
// PON_TEST: poke=0x40C10000:0x20000 poke=0x40C10044:0x40C20010 poke=0x40C1004C:{0x40C40000|0x40C40000|0}
// PON_TEST: poke=0x40C30000:{0x41000000|0x3F800000} poke=0x40C3000C:{0x100|0x200|0x400} poke=0x40C40000:0 poke=0x40C4000C:{0x100|0x100|0x200|0}
// PON_TEST: poke=0x4090014C:{0x40A00000|0x40A00000|0} poke=0x40A00080:{0x40A10000|0} poke=0x40A10080:0 poke=0x40900144:{0x40A10000|0}
// PON_TEST: poke=0x40A0016C:{0x40B00000|0x40B00000|0} poke=0x40A001A0:{0x40950000|0x40950000|0} poke=0x40B001B4:{0|1}
// PON_TEST: poke=0x40A1016C:0x40B00000 poke=0x40A101A0:0x40950000
// PON_TEST: poke=0x40400040:{0|0x3E4CCCCD} poke=0x40400044:{0|0x3F9D70A4} poke=0x40400048:{0|0xBDCCCCCD}
// PON_TEST: poke=0x4040004C:{0x41200000|0x3F800000|0x413CCCCD} poke=0x40300048:{0x3F800000|0x3F3504F3}
// PON_TEST: poke=0x40A00070:{0|0x40A00000|0x4048F5C3} poke=0x40A00074:{0|0x3F99999A} poke=0x40A00078:{0|0x41000000|0x40E33333}
// PON_TEST: poke=0x40A10070:0x40000000 poke=0x40A10074:0x3DCCCCCD poke=0x40A10078:0
PON_FUNC(0x000452DB) bool Vis_LinkDoor(SX2Viewport* vp, SX2Sector* sector, SX2Portal* portal) {
    SX2Door* door = &sector->doors[portal->door];
    if (door->objects == NULL)
        return true;
    SX2SectorObject* object = &sector->objects[door->objects[0]];
    SX2ObjState* state = object->state;
    if (state == NULL || state->m_44 == NULL)
        return true;
    bool closed = state->id == portal->doorState;
    if (portal->otherSector >= 0 && portal->otherDoor >= 0) {
        GamePointers* gp = g_gamePointers;
        SX2Sector* other = &((SX2Level*)gp->m_13C)->sectors[portal->otherSector];
        SX2Door* otherDoor = &other->doors[portal->otherDoor];
        SX2ObjAnim* anim;
        if ((object->flags52 & 4) && (door->flags & 0x01000000) && (anim = state->anim) != NULL && (anim->flags & 0x40)) {
            f32 start = (f32)anim->start;
            if (anim->time > start && start + 10.0f > anim->time) {
                Vec3 center = object->pos;
                f32 range = object->radius * 2.0f;
                SX2GameActor* actor = (SX2GameActor*)gp->m_14C;
                while (actor != NULL) {
                    SX2GameActor* next = actor->next;
                    if (actor != (SX2GameActor*)gp->playerActor && actor->brain != NULL && actor->sector == other) {
                        f32 dx = actor->matrix.m[12] - center.x;
                        f32 dz = actor->matrix.m[14] - center.z;
                        f32 dy = actor->matrix.m[13] - center.y;
                        f32 d2 = dz * dz + dy * dy + dx * dx;
                        f32 r2 = range * range;
                        if (r2 > d2) {
                            f32 push = (f32)sqrt((double)r2 - (double)d2);
                            if (actor->brain->target != NULL)
                                push = push * 2.0f;
                            Vec3 v;
                            v.x = door->pushDir.x * push;
                            v.y = door->pushDir.y * push;
                            v.z = door->pushDir.z * push;
                            Actor_Push_000AC5DF(actor, &v, 0, 0, 0);
                            gp = g_gamePointers;
                        }
                    }
                    actor = next;
                }
            }
        }
        if (door->objectCount == otherDoor->objectCount) {
            u32 flags = door->flags;
            bool fromOther = false;
            if (!(flags & 0x800400) && !(otherDoor->flags & 0x800400)) {
                door->flags = flags & ~0x100u;
                otherDoor->flags &= ~0x100u;
            } else {
                if (!(flags & 0x800400))
                    fromOther = true;
                door->flags = flags | 0x100;
                otherDoor->flags |= 0x100;
            }
            s32 n = door->objectCount;
            u16* otherIndex = otherDoor->objects;
            u16* index = door->objects;
            if (n > 0) {
                do {
                    SX2SectorObject* oo = &other->objects[*otherIndex++];
                    SX2ObjState* os = oo->state;
                    SX2SectorObject* to = &sector->objects[*index++];
                    SX2ObjState* ts = to->state;
                    if (!fromOther) {
                        if (to->flags52 & 4) {
                            Obj_Activate_000C3260(oo);
                            other->m_flags |= 0x80;
                        } else {
                            Obj_Deactivate_000C3295(oo);
                        }
                    } else {
                        if (oo->flags52 & 4) {
                            Obj_Activate_000C3260(to);
                            sector->m_flags |= 0x80;
                        } else {
                            Obj_Deactivate_000C3295(to);
                        }
                    }
                    if (ts != NULL && ts->m_44 != NULL && os != NULL && os->m_44 != NULL) {
                        if (!fromOther) {
                            os->id = ts->id;
                            *os->m_44 = *ts->m_44;
                        } else {
                            ts->id = os->id;
                            *ts->m_44 = *os->m_44;
                        }
                        SX2ObjAnim* ta = ts->anim;
                        SX2ObjAnim* oa = os->anim;
                        if (ta != NULL && oa != NULL) {
                            if (oa->time != ta->time)
                                oa->flags |= 0xC00;
                            if (!(door->flags & 0x800400) && (otherDoor->flags & 0x800400)) {
                                *(u32*)&ta->time = *(u32*)&oa->time;
                                ta->start = oa->start;
                                ta->m_06 = oa->m_06;
                                ta->m_08 = oa->m_08;
                                ta->flags = oa->flags;
                                ta->door = door;
                                u32 f = oa->flags;
                                if (f & 0x100)
                                    ta->flags = (ta->flags & ~0x100u) | 0x200;
                                else if (f & 0x200)
                                    ta->flags = (ta->flags & ~0x200u) | 0x100;
                            } else {
                                *(u32*)&oa->time = *(u32*)&ta->time;
                                oa->start = ta->start;
                                oa->m_06 = ta->m_06;
                                oa->m_08 = ta->m_08;
                                oa->flags = ta->flags;
                                oa->door = otherDoor;
                                u32 f = ta->flags;
                                if (f & 0x100)
                                    oa->flags = (oa->flags & ~0x100u) | 0x200;
                                else if (f & 0x200)
                                    oa->flags = (oa->flags & ~0x200u) | 0x100;
                            }
                            ta->flags |= 0x400;
                            oa->flags |= 0x400;
                        }
                    }
                } while (--n != 0);
            }
        }
    }
    return !closed;
}

// Breadth-first walk through the portals from `start`: each portal in front of
// the camera is projected and clipped; the sector behind it becomes visible
// with the clipped screen rectangle (intersected with the current one), or
// grows its rectangle when it was visible already. Door portals, portals the
// camera stands in, and very close portals pass the whole current rectangle.
// `first` marks the walk from the camera's sector (depth from the portals).
// PON_TEST: args=ptr,ptr,bool ret=void seeds=1024 use=gp poke=0x40000100:0 poke=0x400003EC:{0x40100100|0x40200000}
// PON_TEST: poke=0x40000380:{0|0x3E4CCCCD} poke=0x40000384:{0|0x3F9D70A4} poke=0x4000037C:{0|0xBF8CCCCD} poke=0x400003E4:{0|2}
// PON_TEST: poke=0x40000164:0x40500000 poke=0x40500000:0 poke=0x40500004:0 poke=0x40500008:0 poke=0x4050000C:0
// PON_TEST: poke=0x4000018C:0x43C80000 poke=0x40000164:0 poke=0x40000168:0 poke=0x400001A0:0x3F800000
// PON_TEST: poke=0x40100148:{1|2|0} poke=0x40100174:0x40300000 poke=0x401001A0:{0|0x40600000} poke=0x401001A4:{0|0x41100000}
// PON_TEST: poke=0x401001A8:{0x44200000|0x441B0000} poke=0x401001AC:{0x43F00000|0x43EB0000}
// PON_TEST: poke=0x40300000:{0|1|-1} poke=0x40300004:{0|0|1} poke=0x40300092:{0xFFFF|0} poke=0x4030008C:{3|0}
// PON_TEST: poke=0x40300038:{0|0x3E4CCCCD} poke=0x4030003C:{0|0x3DCCCCCD} poke=0x40300040:{0x3F800000|0x3F7AE148}
// PON_TEST: poke=0x40300044:{0x41A00000|0x3F800000|0xC0000000|0x43480000|0x7FC00000|0x41A33333}
// PON_TEST: poke=0x4030009C:{-1|0} poke=0x403000A0:{1|0} poke=0x4030012E:{0xFFFF|0}
// PON_TEST: poke=0x4094009C:0x40950000 poke=0x40950000:{0|1|0x100|5|0x101} poke=0x409500A0:{0|0x44000000}
// PON_TEST: poke=0x409500A4:{0|0x43000000} poke=0x409500A8:{0x44200000|0x42000000} poke=0x409500AC:{0x43F00000|0x42000000}
// PON_TEST: poke=0x40950048:0 poke=0x409500F0:{0|1} poke=0x409501E0:{0|1|4} poke=0x40950138:0
// PON_TEST: stub=0x0004BA67:{0x40600000|0} poke=0x40600000:0 poke=0x40600004:0
// PON_TEST: poke=0x40600008:{0x41200000|0xC1200000} poke=0x4060005C:{0x40610000|0} poke=0x40610008:0x41200000 poke=0x4061005C:0
// PON_TEST: poke=0x40610000:{0x3F800000|0xC3480000|0xC3480000|0xC3466666} poke=0x40610004:{0xC2C80000|0x3F800000|0x42C80000|0x42C9999A}
// PON_TEST: poke=0x002EF274:{0x3F800000|0x3FAAAAAB}
// PON_TEST: out=0x0004BD45:2@8:{0xBF800000|0x3F800000} out=0x0004BD45:2@0x2C:float out=0x0004BD45:2@0x30:float
// PON_TEST: argmask=0x00023EAD:2:0 argmask=0x00023EAD:3:0 argmask=0x00023EAD:4:0
PON_FUNC(0x00045739) void Vis_Walk(SX2Viewport* vp, SX2Sector* start, bool first) {
    SX2VisQueueEntry* queue = g_visQueue_002F20E0;
    queue[0].sector = start;
    // Read before the NULL test, as in the original.
    queue[0].rect = *(const Vec4*)((u32)start + 0xA0);
    queue[0].depth = -1;
    queue[1].sector = NULL;
    SX2VisQueueEntry* out = &queue[1];
    if (start == NULL)
        return;
    SX2VisQueueEntry* entry = queue;
    do {
        Vec4 rect = entry->rect;
        SX2Sector* sector = entry->sector;
        s32 count = sector->portalCount;
        entry++;
        if (count == 0)
            return;
        if (entry[-1].depth != 0 && count > 0) {
            SX2Portal* p = sector->portals;
            for (; count != 0; count--, p++) {
                if (p->target == -1 || (p->m_flags & 1))
                    continue;
                if ((x87)0.0f > Plane_Dist_00023EAD(&p->corners[0], &vp->worldPlanes[5]))
                    continue;
                SX2Sector* target = &Level()->sectors[p->target];
                bool door = false;
                if (p->door != -1) {
                    if (!Vis_LinkDoor(vp, sector, p))
                        continue;
                    door = true;
                }
                f32 dist = vp->cameraPos.z * p->plane.n.z + vp->cameraPos.y * p->plane.n.y +
                           p->plane.n.x * vp->cameraPos.x + p->plane.d;
                if (0.0f > dist && sector != vp->visible[0])
                    continue;
                ScreenVertex v0, v1, v2, v3;
                Viewport_ProjectPoint_0004BD45(vp, &p->corners[0], &v0);
                Viewport_ProjectPoint_0004BD45(vp, &p->corners[1], &v1);
                Viewport_ProjectPoint_0004BD45(vp, &p->corners[2], &v2);
                Viewport_ProjectPoint_0004BD45(vp, &p->corners[3], &v3);
                if (dist > 10.0f && 0.0f > v0.pos.z && 0.0f > v1.pos.z && 0.0f > v2.pos.z &&
                    (v1.sx - v2.sx) * (v0.sy - v1.sy) > (v1.sy - v2.sy) * (v0.sx - v1.sx))
                    continue;
                BOOL passed = FALSE;
                ClipVertex* poly = Clip_Quad_0004BA67(vp, &v0, &v1, &v2, &v3, &passed);
                f32 minX = 1e8f, minY = 1e8f, maxX = -1e8f, maxY = -1e8f;
                for (ClipVertex* c = poly; c != NULL; c = c->next) {
                    f32 rhw = 0.0f - vp->focal / c->pos.z;
                    c->rhw = rhw;
                    c->sx = rhw * g_aspectX_002EF274 * c->pos.x + vp->centerX;
                    f32 yr = c->pos.y * c->rhw;
                    if (minX > c->sx)
                        minX = c->sx;
                    f32 sy = vp->centerY - yr;
                    c->sy = sy;
                    if (c->sx > maxX)
                        maxX = c->sx;
                    if (minY > sy)
                        minY = sy;
                    if (sy > maxY)
                        maxY = sy;
                }
                bool inside = false;
                if (sector == vp->visible[0] &&
                    (x87)30.0f > Plane_Dist_00023EAD(&vp->cameraPos, &p->edges[0]) &&
                    (x87)30.0f > Plane_Dist_00023EAD(&vp->cameraPos, &p->edges[1]) &&
                    (x87)30.0f > Plane_Dist_00023EAD(&vp->cameraPos, &p->edges[2]) &&
                    (x87)30.0f > Plane_Dist_00023EAD(&vp->cameraPos, &p->edges[3]))
                    inside = true;
                if (!door && !(inside && 200.0f > dist)) {
                    if (2.0f >= dist && dist >= -2.0f && (sector == vp->visible[0] || poly != NULL))
                        goto passWhole;
                    if (poly == NULL) {
                        if (first && !(target->m_flags & 5)) {
                            target->m_flags |= 4;
                            vp->visible[vp->visibleCount++] = target;
                        }
                        continue;
                    }
                    if (rect.x > minX)
                        minX = rect.x;
                    if (rect.y > minY)
                        minY = rect.y;
                    if (maxX > rect.z)
                        maxX = rect.z;
                    if (maxY > rect.w)
                        maxY = rect.w;
                    if (minX > maxX || minY > maxY)
                        continue;
                    u32 flags = target->m_flags;
                    if ((flags & 1) && !(flags & 4)) {
                        bool grew = false;
                        if (target->rect.x > minX) {
                            target->rect.x = minX;
                            grew = true;
                        }
                        if (target->rect.y > minY) {
                            target->rect.y = minY;
                            grew = true;
                        }
                        if (maxX > target->rect.z) {
                            target->rect.z = maxX;
                            grew = true;
                        }
                        if (maxY > target->rect.w) {
                            target->rect.w = maxY;
                            grew = true;
                        }
                        if (!grew)
                            continue;
                        out->sector = target;
                        out->rect.Copy_00038C0C(&target->rect);
                    } else {
                        if (flags & 0x100)
                            continue;
                        target->rect.x = minX;
                        target->rect.y = minY;
                        target->rect.z = maxX;
                        target->rect.w = maxY;
                        if (!(flags & 4))
                            vp->visible[vp->visibleCount++] = target;
                        target->m_flags = (target->m_flags & ~4u) | 1;
                        out->sector = target;
                        out->rect.x = minX;
                        out->rect.y = minY;
                        out->rect.z = maxX;
                        out->rect.w = maxY;
                    }
                } else {
                passWhole:
                    if (target->m_flags & 1)
                        continue;
                    if (target->m_flags & 0x100)
                        continue;
                    target->rect = rect;
                    if (!(target->m_flags & 4))
                        vp->visible[vp->visibleCount++] = target;
                    u32 flags = (target->m_flags & ~4u) | 1;
                    target->m_flags = flags;
                    if (door && poly == NULL)
                        target->m_flags = flags | 4;
                    out->sector = target;
                    out->rect = rect;
                }
                out->depth = (first ? p->depth : entry[-1].depth) - 1;
                out++;
                out->sector = NULL;
            }
        }
        first = false;
    } while (entry->sector != NULL);
}

// Marks the sectors that stay visible regardless of the walk (flag 0x10 while
// the player's sector has flag 8, flag 0x8000, or a single-frame sector with
// gamepointers flag 0x800) with the first visible sector's rectangle and
// planes, and queues the others seen in the last 250 frames (linking their
// doors); counts the frames since each sector was visible.
// PON_TEST: args=ptr,ptr,{0|1|3} ret=void seeds=256 use=gp poke=0x40900144:{0x40A00000|0} poke=0x40A001A0:0x40300000
// PON_TEST: poke=0x40300000:{0|8} poke=0x40100100:{0|1|4|0x100|0x10|0x8000|0x10010} poke=0x40100108:{0|1|249|250}
// PON_TEST: poke=0x401001F0:{0|1|0x8000} poke=0x401001F8:{0|2} poke=0x401002E0:{0|0x10} poke=0x401002E8:{1|500}
// PON_TEST: poke=0x40900000:{0|0x800} poke=0x40000100:0 poke=0x400003EC:0x40100100 poke=0x40100164:0x40400000
// PON_TEST: poke=0x40100148:{0|1|2} poke=0x40100174:0x40500000 poke=0x40500090:{0xFFFF0000|0} poke=0x4050012C:{0|0xFFFF0000}
// PON_TEST: poke=0x40100238:{0|1} poke=0x40100264:0x40400100 poke=0x40100328:0
PON_FUNC(0x00045DB0) void Vis_MarkSectors(SX2Viewport* vp, SX2Sector* sectors, s32 count) {
    u32 playerFlag;
    if (g_gamePointers->playerActor == NULL)
        playerFlag = 1;
    else
        playerFlag = ((SX2GameActor*)g_gamePointers->playerActor)->sector->m_flags & 8;
    if (count <= 0)
        return;
    SX2Sector* s = sectors;
    s32 n = count;
    do {
        u32 flags = s->m_flags;
        if ((u16)flags & 0x105) {
            if (flags & 1)
                s->m_08 = 0;
        } else if ((playerFlag != 0 && (flags & 0x10)) || (flags & 0x8000) ||
                   ((g_gamePointers->m_000 & 0x800) && s->m_08 <= 1)) {
            s->m_flags = flags | 1;
            vp->visible[vp->visibleCount] = s;
            SX2Sector* first = vp->visible[0];
            vp->visibleCount++;
            s->rect.Copy_00038C0C(&first->rect);
            memcpy(s->planes, first->planes, 0x60);
        } else if (s->m_08 < 250) {
            s->m_flags = flags | 4;
            vp->visible[vp->visibleCount++] = s;
            s32 portals = s->portalCount;
            s->m_flags |= 0x80;
            SX2Portal* p = s->portals;
            if (portals > 0) {
                do {
                    if (p->door != -1)
                        Vis_LinkDoor(vp, s, p);
                    p++;
                } while (--portals != 0);
            }
        }
        s->m_08++;
        s++;
    } while (--n != 0);
}

// Finds the sector the camera is in: from `sector` (by default the player's,
// else the viewport's start sector) it follows the segment from -> to (the
// player to the camera) through the portals it crosses, 7 units behind them
// and inside their edges with 20 units to spare, then walks the portals from
// there (Vis_Walk). The sector found becomes the first visible one with the
// whole screen as its rectangle. Called with a free camera's sector too.
// PON_TEST: args=ptr,{0|0x40100100},ptr,ptr,{0|5|11} ret=ptr seeds=256 use=gp poke=0x40900144:{0x40A00000|0}
// PON_TEST: poke=0x40A001A0:0x40100100 poke=0x400003E8:0x40100100 poke=0x40000148:640 poke=0x4000014C:480
// PON_TEST: poke=0x40000164:0x439FC000 poke=0x40000168:0x436F8000 poke=0x400003D5:{0|0|1}
// PON_TEST: poke=0x40300108:{0xC1200000|0xC1233333|0} poke=0x40000384:{0xC1200000|0xC11CCCCD|0}
// PON_TEST: poke=0x40300100:float poke=0x40300104:float poke=0x4000037C:float poke=0x40000380:float
// PON_TEST: poke=0x40100148:{1|2|1|0} poke=0x40100174:0x40500000 poke=0x40500000:{0|-1|1} poke=0x4050009C:0
// PON_TEST: poke=0x40500038:{0|0x3DCCCCCD} poke=0x4050003C:{0|0x3E4CCCCD} poke=0x40500040:{0x3F800000|0x3F7AE148}
// PON_TEST: poke=0x40500044:{0|0x41200000|0x3DCCCCCD|0x7FC00000}
// PON_TEST: poke=0x40500048:{0|0x3F800000|0x3F3504F3} poke=0x40500054:{0|0x41F00000|0x41A00000} poke=0x40500064:{0|0x41F00000}
// PON_TEST: poke=0x40500074:{0|0x41F00000} poke=0x40500084:{0|0x41F00000|0x7FC00000}
// PON_TEST: poke=0x4094009C:0x40950000 poke=0x40950000:{0|0x100} poke=0x409500F0:{0|0x100}
// PON_TEST: stub=0x00113712:{1|1|0} out=0x00113712:3:{0|0x3F800000} out=0x00113712:3@4:{0|0x41000000}
// PON_TEST: out=0x00113712:3@8:{0x3F800000|0x42000000|0x3F9D70A4}
// PON_TEST: poke=0x40000148:{640|641} poke=0x4000014C:{480|479}
PON_FUNC(0x00045ECE) SX2Sector* Vis_FindSector(SX2Viewport* vp, SX2Sector* sector, const Vec3* from, const Vec3* to,
                                              s32 depth) {
    if (sector == NULL) {
        SX2GameActor* player = (SX2GameActor*)g_gamePointers->playerActor;
        if (player == NULL) {
            sector = vp->startSector;
        } else {
            sector = player->sector;
            from = &player->pos;
        }
        to = &vp->cameraPos;
    }
    vp->visibleCount = 1;
    vp->visible[0] = sector;
    sector->m_flags |= 1;
    s32 count = sector->portalCount;
    sector->rect.x = vp->centerX - (f32)vp->width * 0.5f;
    sector->rect.y = vp->centerY - (f32)vp->height * 0.5f;
    sector->rect.z = (f32)vp->width * 0.5f + vp->centerX;
    sector->rect.w = (f32)vp->height * 0.5f + vp->centerY;
    if (count == 0 || vp->noPortals)
        return sector;
    SX2Portal* p = sector->portals;
    for (; count > 0; count--, p++) {
        if (p->target == -1)
            continue;
        if (!(-7.0f > p->plane.n.z * to->z + p->plane.n.y * to->y + p->plane.n.x * to->x + p->plane.d))
            continue;
        Vec3 hit;
        if (!Plane_IntersectSegment(to, from, &p->plane, &hit))
            continue;
        bool inside = true;
        for (s32 i = 0; i < 4 && inside; i++) {
            const Plane* e = &p->edges[i];
            inside = 20.0f > e->n.z * hit.z + e->n.y * hit.y + e->n.x * hit.x + e->d;
        }
        if (!inside)
            continue;
        sector->m_flags &= ~1u;
        SX2Sector* next = &Level()->sectors[p->target];
        if (next->m_flags & 0x100)
            return next;
        if (depth > 10) {
            Vis_Walk(vp, next, true);
            return next;
        }
        SX2Sector* found = Vis_FindSector(vp, next, from, to, depth + 1);
        found->m_flags |= 1;
        return found;
    }
    Vis_Walk(vp, sector, true);
    return sector;
}

// "SG: LOAD GAME INITIALIZE": applies a loaded game's record to the level it
// was saved in: script values, the player's health values (percent of the
// maxima), the inventory (3 x 2 items with ammo; flag 0x8000 = in hand).
// PON_TEST: ret=bool seeds=512 use=gp use=vp poke=0x002EED5C:{0x40100000|0x40100000|0} poke=0x40100008:{0x1410|0x1414|0x2410}
// PON_TEST: poke=0x40900120:5 poke=0x40900124:{1|1|2} poke=0x002EED48:{0|0|1} poke=0x40A00244:0x40B00000
// PON_TEST: poke=0x40100004:0x14100000 poke=0x40100010:{0x00020000|0x00020064|0x01000032|0x000200FF|0x00020025|0x000200AD} poke=0x4010000C:{0|0x32000000|0x25000000|0xAD000000}
// PON_TEST: poke=0x40100014:0x40110000 stub=0x000C1513:0x40120000 poke=0x40120030:0x40130000 poke=0x40130004:0x40140000
// PON_TEST: poke=0x40140000:0x40150000 poke=0x40140004:0x40150010
// PON_TEST: poke=0x40B00024:{0x00023ECD|0} poke=0x40A003C4:float poke=0x40A003D4:float
// PON_TEST: poke=0x40A00420:{0|1} poke=0x40100018:{0x40160000|0} poke=0x40160000:{0x80030003|0x0002|0}
// PON_TEST: poke=0x40160004:{0x0301|0} poke=0x40160008:{0x8001|0} poke=0x40900154:0x40170000 poke=0x40A001A0:{0x40180000|0}
// PON_TEST: stub=0x000B1110:0x40190000 poke=0x40190144:0x401A0000 poke=0x401A0028:{0|1} poke=0x401A0024:{0x00023ECD|0}
// PON_TEST: poke=0x002CF220:0x40200000 stub=0x0003B1C0:{0|-1} poke=0x4019016C:0x401B0000 poke=0x4019043C:{0x401C0000|0}
PON_FUNC(0x00046152) bool SX2Game_LoadGameInitialize() {
    SX2LoadRecord* record = g_loadRecord_002EED5C;
    GamePointers* gp = g_gamePointers;
    if (record == NULL || gp->m_13C == NULL || gp->level != (s32)(record->where >> 10) ||
        gp->loadpoint != (s32)((record->where >> 4) & 0x3F))
        return false;
    RimTrace("SG: LOAD GAME INITIALIZE: %d,%d,%d\n", record->where >> 10, (record->where >> 4) & 0x3F,
             (record->where >> 2) & 3);
    SX2GameActor* player;
    if (g_loadGamePending_002EED48 == 0 && (player = (SX2GameActor*)gp->playerActor) != NULL) {
        if (record->valueCount != 0) {
            SX2LevelInfo* info =
                LevelInfo_000C1513(gp, record->scriptLevel >> 10, (record->scriptLevel >> 4) & 0x3F, 0);
            u32** values = *(u32***)(*(u8**)((u8*)info + 0x30) + 4);
            u32* source = record->values;
            for (s32 n = record->valueCount; n > 0; n--)
                **values++ = *source++;
        }
        if (player->desc->onLoad != NULL) {
            player->desc->onLoad(gp, player);
            player->loadCount++;
            player->loadTime = g_vp_002EEC5C->dt / g_frameTime_002EECA4 + player->loadTime;
        }
        if (record->health == 0)
            record->health = 100;
        if (record->focus == 0)
            record->focus = 100;
        player->m_3C0 = (f32)record->health * player->m_3C4 * 0.01f;
        x87 focus = (x87)(s32)record->focus * (x87)player->m_3D4 * (x87)0.01f * (x87)0.7;
        player->m_3D0 = (f32)focus;
        if (focus > (x87)player->m_3D4)
            *(u32*)&player->m_3D0 = *(u32*)&player->m_3D4;
        u16* items = record->items;
        if (player->rightHand != NULL)
            Actor_DropWeapon_000B58D2(player, 0);
        if (items != NULL) {
            for (s32 i = 3; i != 0; i--) {
                for (s32 j = 2; j != 0; j--) {
                    u16 id = items[0];
                    u8* entry = id != 0 ? g_gamePointers->m_154 + (id & 0x7FFF) * 100 : NULL;
                    if (entry != NULL) {
                        u32 team = player->sector != NULL ? player->sector->m_04 : 0;
                        SX2GameActor* item = SpawnItem_000B1110(id & 0x7FFF, team, &player->matrix, 0, 0, 0, 0, 0);
                        if (Inventory_Add_0003B1C0(g_pPlayer->m_inventory, player, item, 0) != -1 &&
                            item->desc->category != 1)
                            Actor_Fn_000B500B(item);
                        if (items[0] & 0x8000) {
                            bool rightHand = player->rightHand == NULL;
                            if (rightHand)
                                Actor_QueueWeapon_000B4F02(player, item, true);
                            else
                                Actor_QueueWeapon_000B4F02(player, item, false);
                            Actor_TakeWeapon_000B59FB(player, item, rightHand, 0, -1);
                            Actor_Fn_000B4D33(player, item, -1);
                            item->brain->m_58 = item->brain->m_54;
                        }
                        if (item->desc->onLoad != NULL) {
                            item->desc->onLoad(gp, item);
                            item->loadCount++;
                            item->loadTime = g_vp_002EEC5C->dt / g_frameTime_002EECA4 + item->loadTime;
                        }
                        if (item->fx43C != NULL) {
                            *(u16*)((u8*)item->fx43C + 0x9C) = ((u8*)items)[2];
                            *(u16*)((u8*)item->fx43C + 0x9E) = ((u8*)items)[3];
                        }
                    }
                    items += 2;
                }
            }
        }
    }
    g_gamePointers->loadGameRecord = g_loadRecord_002EED5C;
    g_loadRecord_002EED5C = NULL;
    g_loadGamePending_002EED48 = 0;
    return true;
}
